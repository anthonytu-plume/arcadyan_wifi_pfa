/*
   <:copyright-BRCM:2024:DUAL/GPL:standard

      Copyright (c) 2024 Broadcom 
      All Rights Reserved

   Unless you and Broadcom execute a separate written software license
   agreement governing use of this software, this software is licensed
   to you under the terms of the GNU General Public License version 2
   (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
   with the following added to such license:

      As a special exception, the copyright holders of this software give
      you permission to link this software with independent modules, and
      to copy and distribute the resulting executable under terms of your
      choice, provided that you also meet, for each linked independent
      module, the terms and conditions of the license of that module.
      An independent module is a module which is not derived from this
      software.  The special exception does not apply to any modifications
      of the software.

   Not withstanding the above, under no circumstances may you combine
   this software in any way with any other Broadcom software provided
   under a license other than the GPL, without Broadcom's express prior
   written consent.

   :>
 */

#include <linux/etherdevice.h>
#include <linux/version.h>
#include <net/pkt_cls.h>
#include <net/act_api.h>
#include <net/tc_act/tc_gact.h>
#include <net/tc_act/tc_police.h>
#include <linux/pkt_cls.h>
#include <linux/rhashtable.h>
#include "tc_int.h"
#include "bcm_tc.h"

#define TC_IF_STATIC_RULES_PRIO_MIN  50
#define TC_IC_PRIO_MAX 43

enum {
    TC_CHAIN_ID_IF =              BCM_TC_CHAIN_ID_IC_INGRESS_FILTER,
    TC_CHAIN_ID_IC_RX =           BCM_TC_CHAIN_ID_IC_RX,
    TC_CHAIN_ID_IC_PRIMARY =      BCM_TC_CHAIN_ID_IC_PRIMARY,
    TC_CHAIN_ID_IC_FLOW_MISS =    BCM_TC_CHAIN_ID_IC_FLOW_MISS,
    TC_CHAIN_ID_IC_FW =           BCM_TC_CHAIN_ID_IC_FW,
};

struct filter_action {
    rdpa_forward_action action;
    int reason;
    int iq_priority;
    union
    {
        int tc_policer_id;
        int tc_meter_id;
    };
};

static unsigned char tc_prio2filter_idx(unsigned char flower_index)
{
    if (!flower_index)
        return 0xFF;
    flower_index--;
#ifndef XRDP_RGEN6
    /* RDPA_FILTER_DNS no suppoted */
    if (flower_index > RDPA_FILTER_L2CP)
        flower_index--;
#endif
    if (flower_index >= RDPA_FILTER_MAX)
        return RDPA_FILTER_MAX;
    return flower_index;
}

static const struct
{
    int reason;
    int filter_idx;
} tc_reason_filter_map[] = {
    /* IF reasons */
    { rdpa_cpu_rx_reason_mld,              RDPA_FILTER_MLD },
    { rdpa_cpu_rx_reason_mcast,             RDPA_FILTER_MCAST },
    { rdpa_cpu_rx_reason_bcast,             RDPA_FILTER_BCAST },
    { rdpa_cpu_rx_reason_igmp,              RDPA_FILTER_IGMP },
    { rdpa_cpu_rx_reason_icmpv6,            RDPA_FILTER_ICMPV6 },
    { rdpa_cpu_rx_reason_mcast_control,     RDPA_FILTER_IP_MCAST_CONTROL },
    { rdpa_cpu_rx_reason_icmpv4,            RDPA_FILTER_ICMPV4 },
    { rdpa_cpu_rx_reason_icmpv4_echo_reply, RDPA_FILTER_ICMPV4_ECHO_REPLY },
    { rdpa_cpu_rx_reason_dhcp,              RDPA_FILTER_DHCP },
    { rdpa_cpu_rx_reason_hdr_err,           RDPA_FILTER_HDR_ERR },
    { rdpa_cpu_rx_reason_mcast_l2,          RDPA_FILTER_MCAST_L2 },
    { rdpa_cpu_rx_reason_mcast_ipv4,        RDPA_FILTER_MCAST_IPV4 },
    { rdpa_cpu_rx_reason_ip_frag,           RDPA_FILTER_IP_FRAG },
#if !defined(RDP_UFC)
    { rdpa_cpu_rx_reason_mac_spoofing,      RDPA_FILTER_MAC_SPOOFING },
#endif
    { rdpa_cpu_rx_reason_l2cp,              RDPA_FILTER_L2CP },
#if defined(XRDP_RGEN6)
    { rdpa_cpu_rx_reason_dns,               RDPA_FILTER_DNS },
#endif
    { rdpa_cpu_rx_reason_etype_udef_0,      RDPA_FILTER_ETYPE_UDEF_0 },
    { rdpa_cpu_rx_reason_etype_udef_1,      RDPA_FILTER_ETYPE_UDEF_1 },
    { rdpa_cpu_rx_reason_etype_udef_2,      RDPA_FILTER_ETYPE_UDEF_2 },
    { rdpa_cpu_rx_reason_etype_udef_3,      RDPA_FILTER_ETYPE_UDEF_3 },
    { rdpa_cpu_rx_reason_etype_pppoe_d,     RDPA_FILTER_ETYPE_PPPOE_D },
    { rdpa_cpu_rx_reason_etype_pppoe_s,     RDPA_FILTER_ETYPE_PPPOE_S },
    { rdpa_cpu_rx_reason_etype_arp,         RDPA_FILTER_ETYPE_ARP },
    { rdpa_cpu_rx_reason_etype_ptp_1588,    RDPA_FILTER_ETYPE_PTP_1588 },
    { rdpa_cpu_rx_reason_etype_802_1x,      RDPA_FILTER_ETYPE_802_1X },
    { rdpa_cpu_rx_reason_etype_802_1ag_cfm, RDPA_FILTER_ETYPE_802_1AG_CFM },
    { rdpa_cpu_rx_reason_mcast_ipv6,        RDPA_FILTER_MCAST_IPV6 },

    { rdpa_cpu_rx_reason_l4_ptp_1588,       RDPA_FILTER_L4_PTP_1588 },
    /* STATIC reasons -- trap-only, no filter_idx involved */
#if defined(RDP_UFC)
    { rdpa_cpu_rx_reason_hw_firewall_miss,   RDPA_FILTER_MAX },
#endif
    { rdpa_cpu_rx_reason_mcast_miss,         RDPA_FILTER_MAX },
    { rdpa_cpu_rx_reason_group_fwd_and_trap, RDPA_FILTER_MAX },
    { rdpa_cpu_rx_reason_group_exception,    RDPA_FILTER_MAX },
    { rdpa_cpu_rx_reason_ip_flow_miss_high,  RDPA_FILTER_MAX },
    { rdpa_cpu_rx_reason_udp_csum_0,         RDPA_FILTER_MAX },
    { rdpa_cpu_rx_reason_ip_flow_miss,       RDPA_FILTER_MAX },
    { rdpa_cpu_rx_reason_tcp_flags,          RDPA_FILTER_MAX },
    { rdpa_cpu_rx_reason_ttl_expired,        RDPA_FILTER_MAX },
    { rdpa_cpu_rx_reason_mtu_exceeded,       RDPA_FILTER_MAX },
    { rdpa_cpu_rx_reason_parser_error,       RDPA_FILTER_MAX },
};

static bool tc_reason_lookup(int reason, int *filter_idx)
{
    unsigned int i;

    for (i = 0; i < sizeof(tc_reason_filter_map) / sizeof(tc_reason_filter_map[0]); i++)
    {
        if (tc_reason_filter_map[i].reason == reason)
        {
            *filter_idx = tc_reason_filter_map[i].filter_idx;
            return true;
        }
    }
    return false;
}

static int tc_reason_to_filter_idx(int reason)
{
    int filter_idx;
    if (!tc_reason_lookup(reason, &filter_idx))
    {
        __logError("Cannot map reason %d\n", reason);
        return RDPA_FILTER_MAX;
    }
    return filter_idx;
}

static bool tc_reason_is_if(int reason)
{
    int filter_idx;
    return tc_reason_lookup(reason, &filter_idx) && filter_idx != RDPA_FILTER_MAX;
}

static bool tc_reason_is_static(int reason)
{
    int filter_idx;
    return tc_reason_lookup(reason, &filter_idx) && filter_idx == RDPA_FILTER_MAX;
}

static rdpa_traffic_dir tc_dev2rdpa_dir(struct net_device *dev)
{
    return ((is_netdev_wan(dev) || is_netdev_tc_all_ports(dev)) ? rdpa_dir_ds : rdpa_dir_us);
}

static int tc_update_rdpa_action(int chain_index, struct flow_action_entry *action, struct filter_action *a)
{
    switch (action->id)
    {
    case FLOW_ACTION_ACCEPT:
        a->action = rdpa_forward_action_skip;
        break;
    case FLOW_ACTION_DROP:
        a->action = rdpa_forward_action_drop;
        break;
    case FLOW_ACTION_TRAP:
        a->action = rdpa_forward_action_host;
        a->reason = action->rtrap.reason;
        break;
    case FLOW_ACTION_IQ_PRIO:
        a->iq_priority = action->iq_prio.priority;
        break;
    case FLOW_ACTION_POLICE:
    {
        u32 police_index;
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6, 18, 0))
        police_index = action->hw_index;
#else
        police_index = action->police.index;
#endif

        if (a->tc_policer_id != 0) /* A policer action was already processed. */
            return -1;

        if (chain_index == TC_CHAIN_ID_IC_FW)
        {
            if (tc_policer_id_get(police_index) < 0)
            {
                __logError("Policer %d does not exist\n", police_index);
                return -1;
            }
            a->tc_policer_id = police_index;
        }
        else
        {
            if (tc_meter_id_get(police_index) < 0)
            {
                __logError("Meter %d does not exist\n", police_index);
                return -1;
            }
            a->tc_meter_id = police_index;
        }
    }
    break;
    default:
        return -1;
    }

    return 0;
}

static bool tc_has_not_supported_keys(unsigned int keys)
{
    return keys &
        (BIT(FLOW_DISSECTOR_KEY_PORTS_RANGE) |
         BIT(FLOW_DISSECTOR_KEY_TIPC) |
         BIT(FLOW_DISSECTOR_KEY_GRE_KEYID) |
         BIT(FLOW_DISSECTOR_KEY_ENC_KEYID) |
         BIT(FLOW_DISSECTOR_KEY_ENC_IPV4_ADDRS) |
         BIT(FLOW_DISSECTOR_KEY_ENC_IPV6_ADDRS) |
         BIT(FLOW_DISSECTOR_KEY_ENC_CONTROL) |
         BIT(FLOW_DISSECTOR_KEY_ENC_PORTS) |
         BIT(FLOW_DISSECTOR_KEY_ENC_IP) |
         BIT(FLOW_DISSECTOR_KEY_ENC_OPTS) |
         BIT(FLOW_DISSECTOR_KEY_MPLS) |
         BIT(FLOW_DISSECTOR_KEY_MPLS_ENTROPY) |
         BIT(FLOW_DISSECTOR_KEY_CT) |
         BIT(FLOW_DISSECTOR_KEY_HASH));
}

static int tc_add_ic_rule(struct tc_entry *entry, unsigned long cookie)
{
    int rc;

    if (tc_runner_create_ic_object(entry->dir, &entry->cfg, &entry->flow, entry->meter_id))
    {
        rc = -1;
        goto leave;
    }

    entry->key = cookie;
    rc = rhashtable_insert_fast(&tc_entries_ht, &entry->ht_node, tc_entries_ht_params);
    if (rc)
        tc_runner_del_ic_rule(entry->dir, &entry->cfg, &entry->flow, entry->meter_id);

leave:
    __debug("Adding ic rule %s.\n", rc ? "failed" : "succeeded");
    return rc;
}

static int tc_del_rule(unsigned long cookie)
{
    struct tc_entry *entry;

    entry = rhashtable_lookup_fast(&tc_entries_ht, &cookie, tc_entries_ht_params);
    if (!entry)
        return 0;

    if (entry->type == TC_ENTRY_MIRROR)
        tc_del_mirror(entry);
    else if (entry->type == TC_ENTRY_IF_FILTER)
    {
        entry->filter_ctrl.enabled = 0;
        tc_runner_set_if_rule(entry->ingress_port, entry->filter_idx, &entry->filter_ctrl, entry->opaque,
            entry->meter_id);
    }
    else if (entry->type == TC_ENTRY_STATIC_REASON)
        tc_runner_set_static_reason_meter(entry->reason, -1);
    else
        tc_runner_del_ic_rule(entry->dir, &entry->cfg, &entry->flow, entry->meter_id);

    rhashtable_remove_fast(&tc_entries_ht, &entry->ht_node, tc_entries_ht_params);
    kfree(entry);
    return 0;
}

static int tc_update_ic_stats(int chain_index, unsigned long cookie, struct flow_stats *stats)
{
    int rc;
    struct tc_entry *entry;
    uint64_t bytes;
    uint64_t packets;

    if (chain_index == TC_CHAIN_ID_IF ||
        (chain_index != TC_CHAIN_ID_IC_RX &&
         chain_index != TC_CHAIN_ID_IC_PRIMARY &&
         chain_index != TC_CHAIN_ID_IC_FLOW_MISS))
    {
        return -EOPNOTSUPP;
    }

    entry = rhashtable_lookup_fast(&tc_entries_ht, &cookie, tc_entries_ht_params);
    if (!entry)
        return -ENOENT;

    rc = tc_runner_get_ic_rule_stats(entry->dir, &entry->cfg, &entry->flow, &bytes, &packets);
    if (!rc)
        flow_stats_update(stats, bytes, packets, 0, jiffies, FLOW_ACTION_HW_STATS_IMMEDIATE);

    return rc ? -1 : 0;
}

static int tc_add_if_rule(struct tc_entry *entry, unsigned long cookie)
{
    int rc;

    __debug("filter_idx %d, cookie 0x%X\n", entry->filter_idx, cookie);

    entry->key = cookie;
    rc = rhashtable_insert_fast(&tc_entries_ht, &entry->ht_node, tc_entries_ht_params);
    if (!rc)
    {
        entry->filter_ctrl.enabled = 1;
        rc = tc_runner_set_if_rule(entry->ingress_port, entry->filter_idx, &entry->filter_ctrl, entry->opaque,
            entry->meter_id);
        __debug("filter_idx %d, cookie 0x%X rc %d\n", entry->filter_idx, cookie, rc);
        if (rc)
            rhashtable_remove_fast(&tc_entries_ht, &entry->ht_node, tc_entries_ht_params);
    }

    return rc;
}

static int tc_add_static_reason_rule(struct tc_entry *entry, unsigned long cookie)
{
    int rc;

    entry->key = cookie;
    rc = rhashtable_insert_fast(&tc_entries_ht, &entry->ht_node, tc_entries_ht_params);
    if (!rc)
    {
        /* trap-only (no police action, meter_id == 0) actively clears any existing
         * reason->meter mapping rather than leaving it as-is.
         */
        rc = tc_runner_set_static_reason_meter(entry->reason, entry->meter_id != 0 ? entry->meter_id : -1);
        if (rc)
            rhashtable_remove_fast(&tc_entries_ht, &entry->ht_node, tc_entries_ht_params);
    }

    __debug("Adding static reason rule %s.\n", rc ? "failed" : "succeeded");
    return rc;
}

static int tc_del_if_rule(unsigned long cookie)
{
    struct tc_entry *entry;

    __debug("cookie 0x%X\n", cookie);
    entry = rhashtable_lookup_fast(&tc_entries_ht, &cookie, tc_entries_ht_params);
    if (entry)
    {
        entry->filter_ctrl.enabled = 0;
        tc_runner_set_if_rule(entry->ingress_port, entry->filter_idx, &entry->filter_ctrl, entry->opaque,
            entry->meter_id);

        rhashtable_remove_fast(&tc_entries_ht, &entry->ht_node, tc_entries_ht_params);
        kfree(entry);
    }

    return 0;
}

static int verify_fields(rdpa_ic_fields rule_mask, rdpa_ic_fields table_mask, rdpa_ic_fields f1_mask, rdpa_ic_fields f2_mask)
{
    if (((rule_mask & f1_mask) || (rule_mask & f2_mask)) ||
        ( (table_mask & f2_mask)))
        return -1;

    return 0;
}

static bool _tc_set_generic_rule(rdpa_ic_cfg_t *cfg, rdpa_ic_info_t *flow, rdpa_offset_t layer,
    uint32_t offset, uint32_t key, uint32_t mask)
{
    rdpa_ic_gen_rule_cfg_t *gen_rule_cfg;
    uint32_t *generic_key = NULL;
    uint32_t *generic_mask;
    bdmf_object_handle system_obj = NULL;
    rdpa_ic_fields all_table_masks = 0;
    
    if (!rdpa_system_get(&system_obj))
    {
        rdpa_system_ingress_class_all_tbl_fields_get(system_obj, cfg->generic_filter_location, (bdmf_number *)&all_table_masks);
        bdmf_put(system_obj);
    }
    else
    {
        all_table_masks = 0;
    }

    if (!verify_fields((cfg->field_mask), all_table_masks,
        RDPA_IC_MASK_GENERIC_1, RDPA_IC_MASK_DST_MAC))
    {
        cfg->field_mask |= RDPA_IC_MASK_GENERIC_1;
        generic_key = &flow->key.generic_key_1;
        generic_mask = &flow->key.generic_mask;
        gen_rule_cfg = &cfg->gen_rule_cfg1;
    }
    else if (!verify_fields((cfg->field_mask), all_table_masks,
        RDPA_IC_MASK_GENERIC_2, RDPA_IC_MASK_SRC_MAC))
    {
        cfg->field_mask |= RDPA_IC_MASK_GENERIC_2;
        generic_key = &flow->key.generic_key_2;
        generic_mask = &flow->key.generic_mask_2;
        gen_rule_cfg = &cfg->gen_rule_cfg2;
    }
#if defined(RDP_UFC)
    else if  (!verify_fields((cfg->field_mask), all_table_masks,
         RDPA_IC_MASK_GENERIC_3, RDPA_IC_MASK_SRC_IP))
    {
        cfg->field_mask |= RDPA_IC_MASK_GENERIC_3;
        generic_key = &flow->key.generic_key_3;
        generic_mask = &flow->key.generic_mask_3;
        gen_rule_cfg = &cfg->gen_rule_cfg3;
    }
    else if (!(verify_fields(cfg->field_mask, all_table_masks,
        RDPA_IC_MASK_GENERIC_4, RDPA_IC_MASK_DST_IP)))
    {
        cfg->field_mask |= RDPA_IC_MASK_GENERIC_4;
        generic_key = &flow->key.generic_key_4;
        generic_mask = &flow->key.generic_mask_4;
        gen_rule_cfg = &cfg->gen_rule_cfg4;
    }
#endif

    if (generic_key)
    {
        __debug("layer %d, offset %d, field_mask 0x%X, key 0x%X, mask 0x%X\n", (int)layer, offset,
            cfg->field_mask, key, mask);
        gen_rule_cfg->type = layer;
        gen_rule_cfg->offset = offset;
        *generic_key = key;
        *generic_mask = mask;
        return true;
    }

    return false;
}

static bool tc_set_generic_rule(rdpa_ic_cfg_t *cfg, rdpa_ic_info_t *flow, rdpa_offset_t layer,
    uint32_t offset, uint32_t key, uint32_t mask)
{
#if defined(CONFIG_CRDP)
/* In CRDP generic field offsets are required to be aligned to 4 bytes. */
#define CRDP_OFFSET_ALIGNMENT 4
#define BITS_PER_BYTE 8
    bool rc;
    uint32_t off = offset - (offset & (CRDP_OFFSET_ALIGNMENT - 1));

    if (off != offset)
    {
        uint32_t shift = BITS_PER_BYTE * (offset & (CRDP_OFFSET_ALIGNMENT - 1));
        uint32_t val = key >> shift;
        uint32_t msk = mask >> shift;

        __debug("Off-low %d, val 0x%08x, msk 0x%08x\n", off, val, msk);
        if (msk)
        {
            rc = _tc_set_generic_rule(cfg, flow, layer, off, val, msk);
            if (!rc)
                return rc;
        }

        off += CRDP_OFFSET_ALIGNMENT;
        val = key << (sizeof(key) * BITS_PER_BYTE - shift);
        msk = mask << (sizeof(mask) * BITS_PER_BYTE - shift);
        __debug("Off-high %d, val 0x%08x, msk 0x%08x\n", off, val, msk);
        if (msk)
            return _tc_set_generic_rule(cfg, flow, layer, off, val, msk);
        return 0;
    }
#endif
    if (mask)
        return _tc_set_generic_rule(cfg, flow, layer, offset, key, mask);
    return 0;
}

static int tc_parse_if_flower_filter(struct flow_cls_offload *f, int *filter_idx, rdpa_filter_ctrl_t *filter_ctrl, uint32_t *filter_opaque)
{
    uint16_t addr_type = 0;
    uint16_t ip_proto = 0;
    uint16_t etype = 0;

    __debug("dissector 0x%X\n", f->rule->match.dissector->used_keys);

    if (tc_has_not_supported_keys(f->rule->match.dissector->used_keys))
    {
        NL_SET_ERR_MSG_MOD(f->common.extack, "Key not supported");
        return -EOPNOTSUPP;
    }

    if (flow_rule_match_key(f->rule, FLOW_DISSECTOR_KEY_BASIC))
    {
        struct flow_match_basic match;

        flow_rule_match_basic(f->rule, &match);

        ip_proto = match.key->ip_proto;
        etype = ntohs(f->common.protocol);

        __debug("ip_proto %d, n_proto 0x%X\n", ip_proto, etype);

        switch (etype)
        {
        case ETH_P_ARP:
            *filter_idx = RDPA_FILTER_ETYPE_ARP;
            return 0;
        case ETH_P_PPP_DISC:
            *filter_idx = RDPA_FILTER_ETYPE_PPPOE_D;
            return 0;
        case ETH_P_PPP_SES:
            *filter_idx = RDPA_FILTER_ETYPE_PPPOE_S;
            return 0;
        case ETH_P_CFM:
            *filter_idx = RDPA_FILTER_ETYPE_802_1AG_CFM;
            return 0;
        case ETH_P_1588:
            *filter_idx = RDPA_FILTER_ETYPE_PTP_1588;
            return 0;
        case ETH_P_PAE:
            *filter_idx = RDPA_FILTER_ETYPE_802_1X;
            return 0;
        case ETH_P_IP:
            if (ip_proto == IPPROTO_IGMP)
            {
                *filter_idx = RDPA_FILTER_IGMP;
                return 0;
            }
            break;
        default:
            if (etype)
            {
                *filter_idx = tc_prio2filter_idx(f->common.prio);
                *filter_opaque = etype;
                return 0;
            }
        }
    }

    if (flow_rule_match_key(f->rule, FLOW_DISSECTOR_KEY_CONTROL))
    {
        struct flow_match_control match;

        flow_rule_match_control(f->rule, &match);

        __debug("thoff %d, addr_type %d, flags 0x%X\n", match.key->thoff, match.key->addr_type,
            match.key->flags);

        if (match.key->flags & FLOW_DIS_IS_FRAGMENT)
        {
            *filter_idx = RDPA_FILTER_IP_FRAG;
            return 0;
        }

        addr_type = match.key->addr_type;
    }

    if (addr_type == FLOW_DISSECTOR_KEY_IPV4_ADDRS)
    {
        static const uint32_t mcast_ctrl_addr = htonl(0xE0000000);
        static const uint32_t mcast_mask = 0xFFFFFFFF;
        struct flow_match_ipv4_addrs match;

        flow_rule_match_ipv4_addrs(f->rule, &match);

        __debug("src %pI4/%pI4, dst %pI4/%pI4\n", &match.key->src, &match.mask->src,
            &match.key->dst, &match.mask->dst);

        if (match.key->dst == mcast_ctrl_addr && match.mask->dst == mcast_mask)
        {
            *filter_idx = RDPA_FILTER_IP_MCAST_CONTROL;
            return 0;
        }

        if (match.key->dst & mcast_ctrl_addr)
        {
            *filter_idx = RDPA_FILTER_MCAST_IPV4;
            return 0;
        }
    }
    else if (addr_type == FLOW_DISSECTOR_KEY_IPV6_ADDRS)
    {
        uint32_t addr, mask;
        struct flow_match_ipv6_addrs match;

        flow_rule_match_ipv6_addrs(f->rule, &match);

        __debug("src %pI6/%pI6, dst %pI6/%pI6\n", &match.key->src, &match.mask->src,
            &match.key->dst, &match.mask->dst);

        addr = htonl(*(uint32_t *)&match.key->dst.in6_u.u6_addr32[0]);
        mask = htonl(*(uint32_t *)&match.mask->dst.in6_u.u6_addr32[0]);

        __debug("addr 0x%08X, mask 0x%08X\n", addr, mask);

        if((addr & mask & 0xFF02FFFF) >= 0xFF020000 )
        {
            *filter_idx = RDPA_FILTER_MCAST_IPV6;
            return 0;
        }
    }

    if (flow_rule_match_key(f->rule, FLOW_DISSECTOR_KEY_PORTS))
    {
        struct flow_match_ports match;
        uint16_t dst;

        flow_rule_match_ports(f->rule, &match);

        __debug("ip_proto %d, src %d, src mask 0x%X, dst %d, dst mask 0x%X\n", ip_proto,
            ntohs(match.key->src), ntohs(match.mask->src), ntohs(match.key->dst),
            ntohs(match.mask->dst));

        dst = ntohs(match.key->dst);
        if ((dst == 67 || dst == 68 || dst == 546 || dst == 547) && ip_proto == IPPROTO_UDP)
        {
            *filter_idx = RDPA_FILTER_DHCP;
            return 0;
        }
#if defined(XRDP_RGEN6)
        else if ((dst == 53 || ntohs(match.key->src) == 53) &&
            (ip_proto == IPPROTO_UDP || ip_proto == IPPROTO_TCP))
        {
            *filter_idx = RDPA_FILTER_DNS;
            return 0;
        }
#endif
        else if ((dst == 319 || dst == 320) && ip_proto == IPPROTO_UDP)
        {
            *filter_idx = RDPA_FILTER_L4_PTP_1588;
            return 0;
        }

        return -EOPNOTSUPP;
    }

    if (flow_rule_match_key(f->rule, FLOW_DISSECTOR_KEY_ICMP))
    {
        struct flow_match_icmp match;
        uint8_t type;

        flow_rule_match_icmp(f->rule, &match);

        type = match.key->type;

        __debug("icmp type %d, code %d, session %d\n", type, match.key->code, match.key->id);

        if (etype == ETH_P_IPV6)
        {
            if (type == 130 || type == 131 || type == 132)
                *filter_idx = RDPA_FILTER_MLD;
            else
                *filter_idx = RDPA_FILTER_ICMPV6;
            return 0;
        }
        else if (etype == ETH_P_IP)
        {
            if (type)
                *filter_idx = RDPA_FILTER_ICMPV4;
            else
                *filter_idx = RDPA_FILTER_ICMPV4_ECHO_REPLY;
            return 0;
        }
    }

    if (flow_rule_match_key(f->rule, FLOW_DISSECTOR_KEY_ETH_ADDRS))
    {
        static const char l2cp[] = { 0x01, 0x80, 0xC2, 0x00, 0x00 };
        static const char bcast[ETH_ALEN] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
        static const uint8_t mcast_l2_mask = 0x01;
        struct flow_match_eth_addrs match;

        flow_rule_match_eth_addrs(f->rule, &match);

        __debug("Src address %pM, mask %pM, Dst address %pM, mask %pM\n",
            &match.key->src, &match.mask->src, &match.key->dst, &match.mask->dst);
#if !defined(RDP_UFC)
        if (!memcmp(&match.key->src, &match.key->dst, sizeof(match.key->src)))
        {
            *filter_idx = RDPA_FILTER_MAC_SPOOFING;
            return 0;
        }
#endif

        if (!memcmp(&match.key->dst, &l2cp, sizeof(l2cp)) && ((match.key->dst[5] & 0xF0) == 0))
        {
            *filter_idx = RDPA_FILTER_L2CP;
            return 0;
        }

        if (!memcmp(&match.key->dst, &bcast, sizeof(match.key->dst)))
        {
            *filter_idx = RDPA_FILTER_BCAST;
            return 0;
        }

        if (match.key->dst[0] == mcast_l2_mask)
        {
            *filter_idx = RDPA_FILTER_MCAST_L2;
            return 0;
        }

        if (match.key->dst[0] & match.mask->dst[0] & mcast_l2_mask)
        {
            *filter_idx = RDPA_FILTER_MCAST;
            return 0;
        }
    }

    return -EOPNOTSUPP;
}

static int tc_parse_ic_flower_filter(struct flow_cls_offload *f, rdpa_ic_cfg_t *cfg, rdpa_ic_info_t *flow)
{
    uint16_t addr_type = 0;
#ifdef CONFIG_BCM_KF_ENHANCED_TC
    int num_of_vlans = 0;
#endif

    __debug("dissector 0x%X\n", f->rule->match.dissector->used_keys);

    if (tc_has_not_supported_keys(f->rule->match.dissector->used_keys))
    {
        NL_SET_ERR_MSG_MOD(f->common.extack, "Key not supported");
        return -EOPNOTSUPP;
    }

    if (flow_rule_match_key(f->rule, FLOW_DISSECTOR_KEY_MARK))
    {
        struct flow_match_mark match;

        flow_rule_match_mark(f->rule, &match);

        cfg->field_mask |= RDPA_IC_MASK_GEM_FLOW;
        flow->key.gem_flow = SKBMARK_GET_PORT((match.key->mark & match.mask->mark));
    }

    if (flow_rule_match_key(f->rule, FLOW_DISSECTOR_KEY_BASIC))
    {
        struct flow_match_basic match;

        flow_rule_match_basic(f->rule, &match);

        __debug("ip_proto %d, n_proto 0x%X\n", match.key->ip_proto, ntohs(match.key->n_proto));

        if (match.mask->ip_proto)
        {
            cfg->field_mask |= RDPA_IC_MASK_IP_PROTOCOL;
            flow->key.protocol = match.key->ip_proto;
        }
        /* Only set etype from basic.n_proto when the rule has no VLAN keys.
         * When VLAN/CVLAN keys are present, kernel sets basic.n_proto to the
         * outer TPID, not the payload ethertype. Etype is
         * then set from vlan_eth_type/cvlan_eth_type in the VLAN/CVLAN blocks.
         */
        if (match.mask->n_proto &&
            !flow_rule_match_key(f->rule, FLOW_DISSECTOR_KEY_VLAN) &&
            !flow_rule_match_key(f->rule, FLOW_DISSECTOR_KEY_CVLAN))
        {
            cfg->field_mask |= RDPA_IC_MASK_ETHER_TYPE;
            flow->key.etype = ntohs(match.key->n_proto);
        }
    }

    if (flow_rule_match_key(f->rule, FLOW_DISSECTOR_KEY_CONTROL))
    {
        struct flow_match_control match;

        flow_rule_match_control(f->rule, &match);

        __debug("thoff %d, addr_type %d, flags 0x%X\n", match.key->thoff, match.key->addr_type,
            match.key->flags);

        addr_type = match.key->addr_type;
    }

    if (addr_type == FLOW_DISSECTOR_KEY_IPV4_ADDRS)
    {
        const uint32_t m_all = 0xFFFFFFFF;
        struct flow_match_ipv4_addrs match;

        flow_rule_match_ipv4_addrs(f->rule, &match);

        __debug("src %pI4/%pI4, dst %pI4/%pI4\n", &match.key->src, &match.mask->src,
            &match.key->dst, &match.mask->dst);

        if (match.mask->src)
        {
            cfg->field_mask |= RDPA_IC_MASK_SRC_IP;
            flow->key.src_ip.family = bdmf_ip_family_ipv4;
            flow->key.src_ip.addr.ipv4 = ntohl(match.key->src);
            if (match.mask->src != m_all)
            {
                flow->key.src_ip_mask.family = bdmf_ip_family_ipv4;
                flow->key.src_ip_mask.addr.ipv4 = ntohl(match.mask->src);
            }
        }
        if (match.mask->dst)
        {
            cfg->field_mask |= RDPA_IC_MASK_DST_IP;
            flow->key.dst_ip.family = bdmf_ip_family_ipv4;
            flow->key.dst_ip.addr.ipv4 = ntohl(match.key->dst);
            if (match.mask->dst != m_all)
            {
                flow->key.dst_ip_mask.family = bdmf_ip_family_ipv4;
                flow->key.dst_ip_mask.addr.ipv4 = ntohl(match.mask->dst);
            }
        }
    }
    else if (addr_type == FLOW_DISSECTOR_KEY_IPV6_ADDRS)
    {
        const char m_all[16] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
        struct flow_match_ipv6_addrs match;

        flow_rule_match_ipv6_addrs(f->rule, &match);

        __debug("src %pI6/%pI6, dst %pI6/%pI6\n", &match.key->src, &match.mask->src,
            &match.key->dst, &match.mask->dst);

        if (memcmp(&match.mask->src, (char[16]){0}, sizeof(match.key->src)))
        {
            cfg->field_mask |= RDPA_IC_MASK_SRC_IP;
            flow->key.src_ip.family = bdmf_ip_family_ipv6;
            be32_to_cpu_array((u32 *)&flow->key.src_ip.addr.ipv6.data,
                (const __be32 *)&match.key->src, sizeof(match.key->src) / sizeof(u32));
            if (memcmp(&match.mask->src, m_all, sizeof(match.mask->src)))
            {
                flow->key.src_ip_mask.family = bdmf_ip_family_ipv6;
                be32_to_cpu_array((u32 *)&flow->key.src_ip_mask.addr.ipv6.data,
                    (const __be32 *)&match.mask->src, sizeof(match.mask->src) / sizeof(u32));
            }
        }
        if (memcmp(&match.mask->dst, (char[16]){0}, sizeof(match.key->dst)))
        {
            cfg->field_mask |= RDPA_IC_MASK_DST_IP;
            flow->key.dst_ip.family = bdmf_ip_family_ipv6;
            be32_to_cpu_array((u32 *)&flow->key.dst_ip.addr.ipv6.data,
                (const __be32 *)&match.key->dst, sizeof(match.key->dst) / sizeof(u32));
            if (memcmp(&match.mask->dst, m_all, sizeof(match.mask->dst)))
            {
                flow->key.dst_ip_mask.family = bdmf_ip_family_ipv6;
                be32_to_cpu_array((u32 *)&flow->key.dst_ip_mask.addr.ipv6.data,
                    (const __be32 *)&match.mask->dst, sizeof(match.mask->dst) / sizeof(u32));
            }
        }
    }

    if (flow_rule_match_key(f->rule, FLOW_DISSECTOR_KEY_PORTS))
    {
        struct flow_match_ports match;

        flow_rule_match_ports(f->rule, &match);

        __debug("src %d, src mask 0x%X, dst %d, dst mask 0x%X\n",
            ntohs(match.key->src), ntohs(match.mask->src), ntohs(match.key->dst),
            ntohs(match.mask->dst));

        if (ntohs(match.mask->src))
        {
            cfg->field_mask |= RDPA_IC_MASK_SRC_PORT;
            flow->key.src_port = ntohs(match.key->src);
        }
        if (ntohs(match.mask->dst))
        {
            cfg->field_mask |= RDPA_IC_MASK_DST_PORT;
            flow->key.dst_port = ntohs(match.key->dst);
        }
    }

    if (flow_rule_match_key(f->rule, FLOW_DISSECTOR_KEY_ETH_ADDRS))
    {
        static const uint8_t m_all[ETH_ALEN] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
#if defined(PARSER_BC_MC_SUPPORT)
        static const uint8_t mcast[ETH_ALEN] = { 0x01, 0, 0, 0, 0, 0 };
#endif
        struct flow_match_eth_addrs match;

        flow_rule_match_eth_addrs(f->rule, &match);

        __debug("Src address %pM, mask %pM, Dst address %pM, mask %pM\n",
            match.key->src, match.mask->src, match.key->dst, match.mask->dst);

        if (memcmp(match.mask->src, (char[ETH_ALEN]){0}, sizeof(match.mask->src)))
        {
            if (!memcmp(match.mask->src, m_all, sizeof(match.mask->src)))
            {
                cfg->field_mask |= RDPA_IC_MASK_SRC_MAC;
                memcpy(flow->key.src_mac.b, match.key->src, sizeof(match.key->src));
            }
            else
            {
                __debug("MAC src\n");
                if (!tc_set_generic_rule(cfg, flow, RDPA_OFFSET_L2, ETH_ALEN, *(uint32_t *)match.key->src,
                                         *(uint32_t *)match.mask->src) ||
                    !tc_set_generic_rule(cfg, flow, RDPA_OFFSET_L2, ETH_ALEN + 4, *(uint16_t *)&match.key->src[4],
                                         *(uint16_t *)&match.mask->src[4]))
                {
                    return BDMF_ERR_TOO_MANY;
                }
            }
        }
        if (memcmp(match.mask->dst, (char[ETH_ALEN]){0}, sizeof(match.mask->dst)))
        {
            if (!memcmp(match.mask->dst, m_all, sizeof(match.mask->dst)))
            {
#if defined(PARSER_BC_MC_SUPPORT)
                if (!memcmp(match.key->dst, m_all, sizeof(match.key->dst)))
                {
                    cfg->field_mask |= RDPA_IC_MASK_BC;
                    flow->key.bc = 1;
                }
                else
#endif
                {
                    cfg->field_mask |= RDPA_IC_MASK_DST_MAC;
                    memcpy(flow->key.dst_mac.b, match.key->dst, sizeof(match.key->dst));
                }
            }
            else
            {
#if defined(PARSER_BC_MC_SUPPORT)
                if (!memcmp(match.key->dst, mcast, sizeof(match.key->dst)) &&
                    !memcmp(match.mask->dst, mcast, sizeof(match.mask->dst)))
                {
                    cfg->field_mask |= RDPA_IC_MASK_MC;
                    flow->key.mc = 1;
                }
                else if (!memcmp(match.key->dst, (char[ETH_ALEN]){0}, sizeof(match.key->dst)) &&
                    !memcmp(match.mask->dst, mcast, sizeof(match.mask->dst)))
                {
                    cfg->field_mask |= RDPA_IC_MASK_MC;
                    flow->key.mc = 0;
                }
                else
#endif
                {
                    __debug("MAC dst\n");
                    if (!tc_set_generic_rule(cfg, flow, RDPA_OFFSET_L2, 0, *(uint32_t *)match.key->dst,
                                             *(uint32_t *)match.mask->dst) ||
                        !tc_set_generic_rule(cfg, flow, RDPA_OFFSET_L2, 4, *(uint16_t *)&match.key->dst[4],
                                             *(uint16_t *)&match.mask->dst[4]))
                    {
                        return BDMF_ERR_TOO_MANY;
                    }
                }
            }
        }
    }

#ifdef CONFIG_BCM_KF_ENHANCED_TC
    if (flow_rule_match_key(f->rule, FLOW_DISSECTOR_KEY_NUM_OF_VLANS))
    {
        struct flow_dissector_key_num_of_vlans *key = skb_flow_dissector_target(
            f->rule->match.dissector, FLOW_DISSECTOR_KEY_NUM_OF_VLANS, f->rule->match.key);

        num_of_vlans = key->num_of_vlans;
        __debug("num_of_vlans %d\n", num_of_vlans);

        cfg->field_mask |= RDPA_IC_MASK_NUM_OF_VLANS;
        flow->key.number_of_vlans = key->num_of_vlans;
    }
#endif

    /* Process outer VLAN (FLOW_DISSECTOR_KEY_VLAN) before inner (CVLAN) to match
     * kernel layering: kernel sets outer from protocol/eth_type, then inner from
     * cvlan_* attributes. Only keys with non-zero mask are specified by the rule.
     */
    if (flow_rule_match_key(f->rule, FLOW_DISSECTOR_KEY_VLAN))
    {
        struct flow_match_vlan match;

        flow_rule_match_vlan(f->rule, &match);

        __debug("vlan id %d, dei %d, prio %d, tci 0x%X, tpid %d, eth_type 0x%X\n",
            match.key->vlan_id, match.key->vlan_dei, match.key->vlan_priority,
            match.key->vlan_tci, match.key->vlan_tpid, match.key->vlan_eth_type);

        if (match.mask->vlan_id)
        {
            cfg->field_mask |= RDPA_IC_MASK_OUTER_VID;
            flow->key.outer_vid = match.key->vlan_id;
        }
        if (match.mask->vlan_dei)
        {
#if !defined(RDP_UFC)
            uint16_t key = htons(match.key->vlan_dei<<12);
            uint16_t mask = htons(1<<12);
            __debug("VLAN key 0x%x, mask 0x%x\n", key, mask);
            if (!tc_set_generic_rule(cfg, flow, RDPA_OFFSET_L2, 14, key, mask))
                return BDMF_ERR_TOO_MANY;
#else
            cfg->field_mask |= RDPA_IC_MASK_OUTER_CFI;
            flow->key.outer_cfi = match.key->vlan_dei;
#endif
        }
        if (match.mask->vlan_priority)
        {
            cfg->field_mask |= RDPA_IC_MASK_OUTER_PBIT;
            flow->key.outer_pbits = match.key->vlan_priority;
            flow->key.outer_pbits_mask = match.mask->vlan_priority;
        }
        if (match.mask->vlan_tpid)
        {
            cfg->field_mask |= RDPA_IC_MASK_OUTER_TPID;
            flow->key.outer_tpid = ntohs(match.key->vlan_tpid);
        }
        /* When num_of_vlans >= 1 and outer VLAN key has no tpid mask, kernel may
         * have set outer TPID from protocol (basic.n_proto). Use it when present.
         */
        else if (num_of_vlans >= 1 && flow_rule_match_key(f->rule, FLOW_DISSECTOR_KEY_BASIC))
        {
            struct flow_match_basic basic_match;

            flow_rule_match_basic(f->rule, &basic_match);
            if (basic_match.mask->n_proto)
            {
                cfg->field_mask |= RDPA_IC_MASK_OUTER_TPID;
                flow->key.outer_tpid = ntohs(basic_match.key->n_proto);
            }
        }
        if (match.mask->vlan_eth_type)
        {
            if (num_of_vlans == 2)
            {
                cfg->field_mask |= RDPA_IC_MASK_INNER_TPID;
                flow->key.inner_tpid = ntohs(match.key->vlan_eth_type);
            }
            else
            {
                cfg->field_mask |= RDPA_IC_MASK_ETHER_TYPE;
                flow->key.etype = ntohs(match.key->vlan_eth_type);
            }
        }
    }

    if (flow_rule_match_key(f->rule, FLOW_DISSECTOR_KEY_CVLAN))
    {
        struct flow_match_vlan match;

        flow_rule_match_cvlan(f->rule, &match);

        __debug("cvlan id %d, dei %d, prio %d, tci 0x%X, tpid %d, eth_type 0x%X\n",
            match.key->vlan_id, match.key->vlan_dei, match.key->vlan_priority,
            match.key->vlan_tci, match.key->vlan_tpid, match.key->vlan_eth_type);

        if (match.mask->vlan_id)
        {
            cfg->field_mask |= RDPA_IC_MASK_INNER_VID;
            flow->key.inner_vid = match.key->vlan_id;
        }
        if (match.mask->vlan_dei)
        {
#if !defined(RDP_UFC)
            uint16_t key = htons(match.key->vlan_dei<<12);
            uint16_t mask = htons(1<<12);
            __debug("CVLAN key 0x%x, mask 0x%x\n", key, mask);
            if (!tc_set_generic_rule(cfg, flow, RDPA_OFFSET_L2, 18, key, mask))
                return BDMF_ERR_TOO_MANY;
#else
            cfg->field_mask |= RDPA_IC_MASK_INNER_CFI;
            flow->key.inner_cfi = match.key->vlan_dei;
#endif
        }
        if (match.mask->vlan_priority)
        {
            cfg->field_mask |= RDPA_IC_MASK_INNER_PBIT;
            flow->key.inner_pbits = match.key->vlan_priority;
            flow->key.inner_pbits_mask = match.mask->vlan_priority;
        }
        if (match.mask->vlan_tpid)
        {
            cfg->field_mask |= RDPA_IC_MASK_INNER_TPID;
            flow->key.inner_tpid = ntohs(match.key->vlan_tpid);
        }
        if (match.mask->vlan_eth_type)
        {
            cfg->field_mask |= RDPA_IC_MASK_ETHER_TYPE;
            flow->key.etype = ntohs(match.key->vlan_eth_type);
        }
    }

    if (flow_rule_match_key(f->rule, FLOW_DISSECTOR_KEY_FLOW_LABEL))
    {
        struct flow_dissector_key_tags *key = skb_flow_dissector_target(
            f->rule->match.dissector, FLOW_DISSECTOR_KEY_FLOW_LABEL, f->rule->match.key);

        __debug("flow label 0x%X\n",key->flow_label);

        cfg->field_mask |= RDPA_IC_MASK_IPV6_FLOW_LABEL;
        flow->key.ipv6_flow_label = key->flow_label;
    }

    if (flow_rule_match_key(f->rule, FLOW_DISSECTOR_KEY_IP))
    {
        struct flow_match_ip match;

        flow_rule_match_ip(f->rule, &match);

        __debug("key (tos %d, ttl %d) mask (tos 0x%X, ttl 0x%X)\n",
            match.key->tos, match.key->ttl, match.mask->tos, match.mask->ttl);

        if (match.mask->tos)
        {
            /* TOS covers DSCP hence no specific option for RDPA_IC_MASK_DSCP */
            cfg->field_mask |= RDPA_IC_MASK_TOS;
            flow->key.tos = match.key->tos;
        }
        if (match.mask->ttl)
        {
            __debug("TTL key 0x%x\n", match.key->ttl);
            if (!tc_set_generic_rule(cfg, flow, RDPA_OFFSET_L3, 8, match.key->ttl, 0xFF))
                return BDMF_ERR_TOO_MANY;
        }
    }

    if (flow_rule_match_key(f->rule, FLOW_DISSECTOR_KEY_ICMP))
    {
        struct flow_match_icmp match;

        flow_rule_match_icmp(f->rule, &match);

        __debug("icmp type %d, code %d, session %d\n",
            match.key->type, match.key->code, match.key->id);

        if (!tc_set_generic_rule(cfg, flow, RDPA_OFFSET_L4, 0, match.key->code | (match.key->type << 8), 0xFFFF))
            return BDMF_ERR_TOO_MANY;
    }

    if (flow_rule_match_key(f->rule, FLOW_DISSECTOR_KEY_ARP))
    {
        struct flow_dissector_key_arp *mask= skb_flow_dissector_target(f->rule->match.dissector,
            FLOW_DISSECTOR_KEY_ARP, f->rule->match.mask);
        struct flow_dissector_key_arp *key = skb_flow_dissector_target(f->rule->match.dissector,
            FLOW_DISSECTOR_KEY_ARP, f->rule->match.key);

        __debug("arp sip 0x%X, tip 0x%X, op %d\n",
            (uint32_t)key->sip, (uint32_t)key->tip, key->op);

        if (mask->sip)
        {
            __debug("arp sip key 0x%x, mask 0x%x\n", key->sip, mask->sip);
            if (!tc_set_generic_rule(cfg, flow, RDPA_OFFSET_L3, 14, key->sip, 0xFFFFFFFF))
                return BDMF_ERR_TOO_MANY;
        }
        if (mask->tip)
        {
            __debug("arp tip key 0x%x, mask 0x%x\n", key->tip, mask->tip);
            if (!tc_set_generic_rule(cfg, flow, RDPA_OFFSET_L3, 24, key->tip, 0xFFFFFFFF))
                return BDMF_ERR_TOO_MANY;
        }
        if (mask->op)
        {
            __debug("arp op key 0x%x, mask 0x%x\n", key->op, mask->op);
            if (!tc_set_generic_rule(cfg, flow, RDPA_OFFSET_L3, 7, key->op, 0xFF))
                return BDMF_ERR_TOO_MANY;
        }
        if (memcmp(&mask->sha, (char[ETH_ALEN]){0}, sizeof(mask->sha)))
        {
            __debug("arp sha key 0x%08x/0x%04x, mask 0x%08x/0x04x\n",
                *((uint32_t *)&key->sha[0]), *((uint16_t *)&key->sha[4]),
                *((uint32_t *)&mask->sha[0]), *((uint16_t *)&mask->sha[4]));
            if (!tc_set_generic_rule(cfg, flow, RDPA_OFFSET_L3, 8, *((uint32_t *)&key->sha[0]), 0xFFFFFFFF))
                return BDMF_ERR_TOO_MANY;
            if (!tc_set_generic_rule(cfg, flow, RDPA_OFFSET_L3, 8+4, *((uint16_t *)&key->sha[4]), 0xFFFF))
                return BDMF_ERR_TOO_MANY;
        }
        if (memcmp(&mask->tha, (char[ETH_ALEN]){0}, sizeof(mask->tha)))
        {
            __debug("arp tha key 0x%08x/0x%04x, mask 0x%08x/0x04x\n",
                *((uint32_t *)&key->tha[0]), *((uint16_t *)&key->tha[4]),
                *((uint32_t *)&mask->tha[0]), *((uint16_t *)&mask->tha[4]));
            if (!tc_set_generic_rule(cfg, flow, RDPA_OFFSET_L3, 8, *((uint32_t *)&key->tha[0]), 0xFFFFFFFF))
                return BDMF_ERR_TOO_MANY;
            if (!tc_set_generic_rule(cfg, flow, RDPA_OFFSET_L3, 8+4, *((uint16_t *)&key->tha[4]), 0xFFFF))
                return BDMF_ERR_TOO_MANY;
        }
    }

    if (flow_rule_match_key(f->rule, FLOW_DISSECTOR_KEY_TCP))
    {
        struct flow_match_tcp match;

        flow_rule_match_tcp(f->rule, &match);

        __debug("flags 0x%X/0x%X\n", ntohs(match.key->flags), ntohs(match.mask->flags));

        if (!tc_set_generic_rule(cfg, flow, RDPA_OFFSET_L4, 12, match.key->flags, 0xFFF))
            return BDMF_ERR_TOO_MANY;
    }

    if (!cfg->field_mask)
        cfg->field_mask = RDPA_IC_MASK_ANY;

    return BDMF_ERR_OK;
}

static int tc_validate_filter_input(struct netlink_ext_ack *extack, unsigned int num_actions,
    u32 chain_index, u32 priority)
{
    __debug("num_actions %d, chain_idx %d, priority %d\n", num_actions, chain_index, priority);

    if (chain_index != TC_CHAIN_ID_IC_RX &&
        chain_index != TC_CHAIN_ID_IC_PRIMARY &&
        chain_index != TC_CHAIN_ID_IC_FLOW_MISS &&
        chain_index != TC_CHAIN_ID_IF)
    {
        NL_SET_ERR_MSG(extack, "Chain not supported");
        return -EOPNOTSUPP;
    }

    if (num_actions > 2 && chain_index == TC_CHAIN_ID_IF)
    {
        NL_SET_ERR_MSG(extack, "Up to 2 actions supported for chain");
        return -EOPNOTSUPP;
    }

    if (num_actions > 3 && chain_index != TC_CHAIN_ID_IF)
    {
        NL_SET_ERR_MSG(extack, "Up to 3 actions are supported for chain");
        return -EOPNOTSUPP;
    }

    /* For chain 1, whether prio must resolve to a valid rdpa_filter index depends on
     * whether the reason is IF- or STATIC-category, which isn't known until the
     * action list is parsed -- that check is done later, in
     * tc_alloc_and_initialize_filter_entry().
     */
    if (priority > TC_IC_PRIO_MAX && chain_index != TC_CHAIN_ID_IF)
    {
        NL_SET_ERR_MSG(extack, "Max priority supported exceeded");
        return -EOPNOTSUPP;
    }

    return 0;
}

static int tc_flow_actions_to_rdpa_action(int chain_index, int num_entries, struct flow_action_entry actions[],
    struct filter_action *action)
{
    int rc;
    int i;

    memset(action, 0, sizeof(*action));
    for (i = 0; i < num_entries; i++)
    {
        rc = tc_update_rdpa_action(chain_index, &actions[i], action);
        if (rc)
            return rc;
    }

    return 0;
}

#if defined(CONFIG_BCM_GDX_HW)
extern bcm_netdev_priv_info_get_cb_fn_t blog_gdx_dev_cb_fn;
#endif
static int tc_dev2ingress_port(struct flow_cls_offload *f, struct net_device *dev,
                               bdmf_object_handle *ingress_port_handle, rdpa_traffic_dir *dir)
{
    /* flower uses meta to pass indev device ifindex */
    if (flow_rule_match_key(f->rule, FLOW_DISSECTOR_KEY_META))
    {
#if defined(CONFIG_BCM_GDX_HW)
        int rc;
        struct net_device *indev;
        struct flow_match_meta match;
        bcm_netdev_priv_info_out_t info_out = {};

        if (!is_netdev_tc_all_ports(dev))
        {
            NL_SET_ERR_MSG(f->common.extack, "Must be bcmsw to configure GDX");
            return -EOPNOTSUPP;
        }

        flow_rule_match_meta(f->rule, &match);

        indev = dev_get_by_index(&init_net, match.key->ingress_ifindex);
        if (!indev || !is_netdev_hw_accel_gdx(indev))
            return -EOPNOTSUPP;

        if (!blog_gdx_dev_cb_fn)
        {
            NL_SET_ERR_MSG(f->common.extack, "GDX not configured");
            return -EOPNOTSUPP;
        }

        rc = blog_gdx_dev_cb_fn(indev, BCM_NETDEV_TO_RDPA_PORT_OBJ, &info_out);
        if (rc)
        {
            NL_SET_ERR_MSG(f->common.extack, "Failed to get gdx port");
            return -1;
        }

        *ingress_port_handle = info_out.bcm_netdev_to_rdpa_port_obj.rdpa_port_obj;
        *dir = tc_dev2rdpa_dir(indev);
        return 0;
#else
        return -EOPNOTSUPP;
#endif
    }

    *ingress_port_handle = tc_dev2rdpa_port_obj(dev);
    *dir = tc_dev2rdpa_dir(dev);
    return 0;
}

static int tc_alloc_and_initialize_filter_entry(struct netlink_ext_ack *extack, bdmf_object_handle ingress_port,
    rdpa_traffic_dir dir, uint32_t chain_index, struct filter_action *act_ent, uint16_t etype, uint32_t priority,
    struct tc_entry **entry)
{
    struct tc_entry *e;

    __debug("action %d (reason %d, iq_priority %d), chain_idx %d, etype 0x%04x, priority %d\n",
        (int)act_ent->action, act_ent->reason, act_ent->iq_priority, chain_index, etype, priority);

    if (act_ent->action == rdpa_forward_action_none ||
        (act_ent->action == rdpa_forward_action_skip && chain_index == TC_CHAIN_ID_IF))
    {
        NL_SET_ERR_MSG(extack, "Action not supported for chain");
        return -EOPNOTSUPP;
    }

    if (act_ent->tc_policer_id > 0 && act_ent->action != rdpa_forward_action_host)
    {
        NL_SET_ERR_MSG(extack, "Action policer is supported only with trap action");
        return -EOPNOTSUPP;
    }

    if (chain_index != TC_CHAIN_ID_IF && (act_ent->reason > 15 || act_ent->reason < 0))
    {
        NL_SET_ERR_MSG(extack, "Trap reason out of range");
        return -EINVAL;
    }

    e = kzalloc(sizeof(*e), GFP_KERNEL);
    if (!e)
        return -ENOMEM;

    e->dir = dir;
    e->ingress_port = ingress_port;
    e->type = TC_ENTRY_FILTER;

    if (chain_index == TC_CHAIN_ID_IF && act_ent->action == rdpa_forward_action_host &&
        tc_reason_is_static(act_ent->reason))
    {
        e->type = TC_ENTRY_STATIC_REASON;
        e->reason = act_ent->reason;
        e->meter_id = act_ent->tc_meter_id;
    }
    else if (chain_index == TC_CHAIN_ID_IF)
    {
        e->type = TC_ENTRY_IF_FILTER;
        e->filter_idx = RDPA_FILTER_MAX;
        e->filter_ctrl.action = act_ent->action;
        e->meter_id = act_ent->tc_meter_id;
    }
    else
    {
        switch (chain_index)
        {
        case TC_CHAIN_ID_IC_RX:
            e->cfg.generic_filter_location = RDPA_ALL_TRAFFIC_RX;
            break;
        case TC_CHAIN_ID_IC_PRIMARY:
            e->cfg.generic_filter_location = RDPA_ALL_TRAFFIC;
            break;
        case TC_CHAIN_ID_IC_FLOW_MISS:
            e->cfg.generic_filter_location = RDPA_FLOW_MISSED_TRAFFIC;
            break;
        }

        e->cfg.type = RDPA_IC_TYPE_GENERIC_FILTER;
        /* TC 1 priority is highest (range 1-TC_IC_PRIO_MAX). RDPA 0 priority is lowest */
        e->cfg.prty = TC_IC_PRIO_MAX - priority; 
        if (ingress_port)
        {
            e->flow.key.port_ingress_obj = ingress_port;
            e->cfg.field_mask |=  RDPA_IC_MASK_INGRESS_PORT;
        }
        if (etype != ETH_P_ALL)
        {
            e->flow.key.etype = etype;
            e->cfg.field_mask |=  RDPA_IC_MASK_ETHER_TYPE;
        }
        e->flow.result.action = act_ent->action;
        if (act_ent->action == rdpa_forward_action_host)
            e->flow.result.trap_reason = act_ent->reason + rdpa_cpu_rx_reason_udef_0;
        if (act_ent->iq_priority)
            e->flow.result.iq_priority = rdpa_iq_priority_high;

        e->meter_id = act_ent->tc_meter_id;
    }

    *entry = e;

    return 0;
}

static int tc_ingress_flower_replace(struct net_device *dev, struct flow_cls_offload *f)
{
    int rc;
    struct tc_entry *entry;
    int chain_index = f->common.chain_index;
    struct filter_action act_ent;
    bdmf_object_handle ingress_port;
    rdpa_traffic_dir dir;
    uint16_t etype = ntohs(f->common.protocol);

    __debug("chain_idx %d, etype 0x%x, prio %d, cookie 0x%X\n", chain_index,
        etype, f->common.prio, f->cookie);

#ifdef TC_BCM_SUPPORT_FLOWER_BASED_MIRROR
    rc = tc_handle_mirred(dev, f->rule, true, f->cookie, f->common.extack);
    if (rc != -EAGAIN)
        return rc;
#endif

    rc = tc_validate_filter_input(f->common.extack, f->rule->action.num_entries, chain_index, f->common.prio);
    rc = rc ? rc : tc_flow_actions_to_rdpa_action(chain_index, f->rule->action.num_entries,
        f->rule->action.entries, &act_ent);
    rc = rc ? rc : tc_dev2ingress_port(f, dev, &ingress_port, &dir);
    rc = rc ? rc : tc_alloc_and_initialize_filter_entry(f->common.extack, ingress_port, dir, chain_index,
        &act_ent, ETH_P_ALL, f->common.prio, &entry);
    if (rc)
        return rc;

    if (chain_index == TC_CHAIN_ID_IF)
    {
        if (entry->type == TC_ENTRY_STATIC_REASON)
        {
            NL_SET_ERR_MSG(f->common.extack, "Static reason requires matchall");
            kfree(entry);
            return -EOPNOTSUPP;
        }

        if (tc_prio2filter_idx(f->common.prio) == RDPA_FILTER_MAX)
        {
            NL_SET_ERR_MSG(f->common.extack, "Max priority supported exceeded");
            return -EOPNOTSUPP;
        }

        rc = tc_parse_if_flower_filter(f, &entry->filter_idx, &entry->filter_ctrl, &entry->opaque);
        if (!rc && entry->filter_idx != tc_prio2filter_idx(f->common.prio))
            rc = -EINVAL;
        rc = rc ? rc : tc_add_if_rule(entry, f->cookie);
        __debug("IF log rc %d\n", rc);
        if (!rc)
        {
            printk("Configuring Ingress Filters via flower on chain 1 is deprecated;\n"
                "use matchall with action rtrap <name> instead.\n"
                "Please checkout Application Notes for further information!\n");
        }
    }
    else
    {
        rc = tc_parse_ic_flower_filter(f, &entry->cfg, &entry->flow);
        rc = rc ? rc : tc_add_ic_rule(entry, f->cookie);
    }

    if (rc)
    {
        __debug("failed %d\n", rc);
        kfree(entry);
    }
    return rc;
}

static int tc_ingress_flower_destroy(struct net_device *dev, struct flow_cls_offload *f)
{
    __debug("chain_idx %d, cookie 0x%X\n", f->common.chain_index, f->cookie);

    if (f->common.chain_index == TC_CHAIN_ID_IF)
        return tc_del_if_rule(f->cookie);

    return tc_del_rule(f->cookie);
}

static int tc_ingress_matchall_replace(struct net_device *dev, struct tc_cls_matchall_offload *f)
{
    int rc;
    struct tc_entry *entry;
    int chain_index = f->common.chain_index;
    struct filter_action act_ent;
    uint16_t etype = ntohs(f->common.protocol);

    __debug("chain_idx %d, etype 0x%x, prio %d\n", chain_index, etype, f->common.prio);

    rc = tc_handle_mirred(dev, f->rule, true, f->cookie, f->common.extack);
    if (rc != -EAGAIN)
        return rc;

    /* Chain 0 is not offloaded by this driver. Return 0 so skip_sw guard filters can bind. */
    if (chain_index == 0)
        return 0;

    rc = tc_validate_filter_input(f->common.extack, f->rule->action.num_entries, chain_index, f->common.prio);
    if (rc)
        return rc;
    
    rc = tc_flow_actions_to_rdpa_action(chain_index, f->rule->action.num_entries, f->rule->action.entries, &act_ent);
    if (rc)
        return rc;

    if (chain_index == TC_CHAIN_ID_IF && !tc_reason_is_static(act_ent.reason) &&
        !tc_reason_is_if(act_ent.reason))
    {
        NL_SET_ERR_MSG(f->common.extack, "Invalid reason");
        return -EOPNOTSUPP;
    }

    rc = tc_alloc_and_initialize_filter_entry(f->common.extack, tc_dev2rdpa_port_obj(dev), tc_dev2rdpa_dir(dev),
        chain_index, &act_ent, etype, f->common.prio, &entry);
    if (rc)
        return rc;

    if (entry->type == TC_ENTRY_STATIC_REASON)
    {
        if (!is_netdev_tc_all_ports(dev) || etype != ETH_P_ALL)
        {
            NL_SET_ERR_MSG(f->common.extack, "Static reason requires bcmsw ingress, protocol all");
            kfree(entry);
            return -EOPNOTSUPP;
        }
        if (f->common.prio < TC_IF_STATIC_RULES_PRIO_MIN)
        {
            NL_SET_ERR_MSG(f->common.extack, "Prio must match must be 50+");
            kfree(entry);
            return -EINVAL;
        }
        rc = tc_add_static_reason_rule(entry, f->cookie);
    }
    else if (chain_index == TC_CHAIN_ID_IF)
    {
        int filter = tc_prio2filter_idx(f->common.prio);

        entry->filter_idx = tc_reason_to_filter_idx(act_ent.reason);
        if (entry->filter_idx == RDPA_FILTER_MAX)
        {
            NL_SET_ERR_MSG(f->common.extack, "Reason has no matching Ingress Filter");
            kfree(entry);
            return -EINVAL;
        }
        if (filter != entry->filter_idx)
        {
            NL_SET_ERR_MSG(f->common.extack, "Prio must match Ingress Filter");
            kfree(entry);
            return -EINVAL;
        }

        entry->opaque = etype;
        rc = tc_add_if_rule(entry, f->cookie);
    }
    else
    {
        if (!entry->cfg.field_mask)
            entry->cfg.field_mask = RDPA_IC_MASK_ANY;

        rc = tc_add_ic_rule(entry, f->cookie);
    }

    if (rc)
    {
        __debug("failed %d\n", rc);
        kfree(entry);
    }
    return rc;
}

static int tc_action_to_rdpa_action(int chain_index, struct tc_action *act, struct filter_action *a)
{
    if (is_tcf_gact_ok(act)) 
        a->action = rdpa_forward_action_skip;
    else if (is_tcf_gact_shot(act))
        a->action = rdpa_forward_action_drop;
    else if (is_tcf_gact_trap(act))
    {
        a->action = rdpa_forward_action_host;
        a->reason = 0;
    }
    else if (is_tcf_gact_rtrap(act))
    {
        a->action = rdpa_forward_action_host;
        a->reason = tcf_gact_rtrap_reason(act);
    }
    else if (is_tcf_gact_iq_prio(act))
        a->iq_priority = tcf_gact_iq_prio_priority(act) ?  rdpa_iq_priority_high :  rdpa_iq_priority_low;
#ifdef CONFIG_NET_CLS_ACT
    /* coverity[check_after_deref] */
    else if (act && act->ops && act->ops->id == TCA_ID_POLICE)
    {
        if (a->tc_policer_id >= 0) /* A policer action was already processed. */
            return -1;

        if (chain_index == TC_CHAIN_ID_IC_FW)
        {
            if (tc_policer_id_get(act->tcfa_index) < 0)
            {
                __logError("Policer %d does not exist\n", act->tcfa_index);
                return -1;
            }

            a->tc_policer_id = act->tcfa_index;
        }
        else
        {
            if (tc_meter_id_get(act->tcfa_index) < 0)
            {
                __logError("Meter %d does not exist\n", act->tcfa_index);
                return -1;
            }
            a->tc_meter_id = act->tcfa_index;
        }
    }
#endif /* CONFIG_NET_CLS_ACT */
    else
        return -1;

    return 0;
}

static int tc_actions_to_rdpa_action(int chain_index, int num_entries, struct tc_action **actions,
    struct filter_action *action)
{
    int rc;
    int i;

    memset(action, 0, sizeof(*action));
    for (i = 0; i < num_entries; i++)
    {
        struct tc_action * a = actions[i];
        rc = tc_action_to_rdpa_action(chain_index, a, action);
        if (rc)
        {
#if defined(CC_TC_DEBUG_ENABLE)
            if (!(a->ops && a->ops->id != TCA_ID_GACT))
            {
                struct tcf_gact *gact;
                gact = to_gact(a);
                __debug("unsupported gaction %X\n", gact->tcf_action);
            }
            else
            {
                __debug("unsupported action %i, num_entries %i\n", i, num_entries);
            }
#endif
            return rc;
        }
    }

    return 0;
}

static int tc_parse_u32_filter(struct tc_cls_u32_offload *f, rdpa_ic_cfg_t *cfg, rdpa_ic_info_t *flow)
{
    int i, off;
    __be32 val, m;
    rdpa_offset_t layer;
    uint16_t etype = ntohs(f->common.protocol);

    if (f->knode.mask == SKBMARK_PORT_M)
    {
        cfg->field_mask |= RDPA_IC_MASK_GEM_FLOW;
        flow->key.gem_flow = SKBMARK_GET_PORT(f->knode.val);
    }

    __debug("etype 0x%x\n", etype);

    switch (etype)
    {
    case ETH_P_IP:
    case ETH_P_IPV6:
        layer = RDPA_OFFSET_L3;
        break;
    default:
        layer = RDPA_OFFSET_L2;
        break;
    }

    for (i = 0; i < f->knode.sel->nkeys; i++)
    {
        off = f->knode.sel->keys[i].off;
        val = f->knode.sel->keys[i].val;
        m = f->knode.sel->keys[i].mask;
        __debug("u32 match val 0x%x, mask 0x%x, offset %d\n", val, m, off);
        if (m)
        {
            if (!tc_set_generic_rule(cfg, flow, layer, off, htonl(val), htonl(m)))
                return -ENODATA;
        }
    }

    if (!cfg->field_mask)
        cfg->field_mask = RDPA_IC_MASK_ANY;
    
    return 0;
}

static int tc_ingress_u32_replace(struct net_device *dev, struct tc_cls_u32_offload *f)
{
    int rc;
    struct tc_entry *entry;
    int chain_index = f->common.chain_index;
    struct filter_action act_ent;
	uint16_t etype = ntohs(f->common.protocol);

    __debug("chain_idx %d, etype 0x%x, prio %d\n", chain_index, etype, f->common.prio);

#ifdef TC_BCM_SUPPORT_U32_BASED_MIRROR
    rc = tc_handle_mirred_u32(dev, f);
    if (rc != -EAGAIN)
        return rc;
#endif

    rc = tc_validate_filter_input(f->common.extack, tcf_exts_num_actions(f->knode.exts),
        chain_index, f->common.prio);
    if (rc)
    {
        __debug("Validation failed (%d)\n", rc);
        return rc;
    }

    if (chain_index == TC_CHAIN_ID_IF)
    {
        NL_SET_ERR_MSG(f->common.extack, "Chain not supported");
        return -EOPNOTSUPP;
    }

    rc = tc_actions_to_rdpa_action(chain_index, tcf_exts_num_actions(f->knode.exts),
        f->knode.exts->actions, &act_ent);
    if (rc)
        return rc;

    rc = tc_alloc_and_initialize_filter_entry(f->common.extack, tc_dev2rdpa_port_obj(dev), tc_dev2rdpa_dir(dev),
        chain_index, &act_ent, etype, f->common.prio, &entry);
    if (rc)
    {
        __debug("Rule allocation failed (%d)\n", rc);
        return rc;
    }

    __debug("handle 0x%X, val %d, mask 0x%X, l_handle %d, fshift %d\n",
        (uint32_t)f->knode.handle, f->knode.val, f->knode.mask, f->knode.link_handle, f->knode.fshift);

    rc = tc_parse_u32_filter(f, &entry->cfg, &entry->flow);
    rc = rc ? rc : tc_add_ic_rule(entry, f->knode.handle);

    if (rc)
    {
        __debug("failed %d\n", rc);
        kfree(entry);
    }
    return rc;
}

static int tc_ingress_setup_block_cb(enum tc_setup_type type, void *type_data, void *cb_priv)
{
    __debug("ingress filter type %d\n", type);
    switch (type)
    {
    case TC_SETUP_CLSFLOWER:
    {
        struct flow_cls_offload *f = (struct flow_cls_offload *)type_data;
        __debug("filter command %d\n", f->command);
        switch (f->command)
        {
        case FLOW_CLS_REPLACE:
            return tc_ingress_flower_replace(cb_priv, f);
        case FLOW_CLS_DESTROY:
            return tc_ingress_flower_destroy(cb_priv, f);
        case FLOW_CLS_STATS:
            return tc_update_ic_stats(f->common.chain_index, f->cookie, &f->stats);
        default:
            return -EOPNOTSUPP;
        }
    }
    case TC_SETUP_CLSMATCHALL:
    {
        struct tc_cls_matchall_offload *f = (struct tc_cls_matchall_offload *)type_data;
        __debug("filter command %d\n", f->command);
        switch (f->command)
        {
        case TC_CLSMATCHALL_REPLACE:
            return tc_ingress_matchall_replace(cb_priv, f);
        case TC_CLSMATCHALL_DESTROY:
            return tc_del_rule(f->cookie);
        case TC_CLSMATCHALL_STATS:
            return tc_update_ic_stats(f->common.chain_index, f->cookie,
                &f->stats);
        default:
            return -EOPNOTSUPP;
        }
    }
    case TC_SETUP_CLSU32:
    {
        struct tc_cls_u32_offload *f = (struct tc_cls_u32_offload *)type_data;
        __debug("filter command %d\n", f->command);
        switch (f->command) 
        {
        case TC_CLSU32_NEW_KNODE:
        case TC_CLSU32_REPLACE_KNODE: 
            return tc_ingress_u32_replace(cb_priv, f);
        case TC_CLSU32_DELETE_KNODE:
            return tc_del_rule(f->knode.handle);

        case TC_CLSU32_NEW_HNODE:
        case TC_CLSU32_REPLACE_HNODE:
            __debug("handle 0x%X, prio %d, divisor %d\n",
                (uint32_t)f->hnode.handle, f->hnode.prio, f->hnode.divisor);
            return -EOPNOTSUPP;
        case TC_CLSU32_DELETE_HNODE:
            __debug("handle 0x%X, prio %d, divisor %d\n",
                (uint32_t)f->hnode.handle, f->hnode.prio, f->hnode.divisor);
            return -EOPNOTSUPP;
        default:
            return -EOPNOTSUPP;
        }
    }
    default:
        /* TC requires all offload callbacks not to fail in case of skip_sw is used otherwise it fails the call. */
        return 0;
    }
}

int tc_ingress_init(void)
{
    return 0;
}

void tc_ingress_exit(void)
{
}

static LIST_HEAD(ingress_block_cb_list);

int tc_ingress_setup_block(struct net_device *dev, void *type_data)
{
    __debug("Registering ingress TC (dev %s)\n", dev->name);

    return flow_block_cb_setup_simple(type_data, &ingress_block_cb_list,
                                      tc_ingress_setup_block_cb, dev, dev, true);
}
EXPORT_SYMBOL(tc_ingress_setup_block);
