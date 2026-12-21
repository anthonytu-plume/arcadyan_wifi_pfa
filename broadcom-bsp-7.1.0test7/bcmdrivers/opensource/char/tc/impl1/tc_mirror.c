/*
   <:copyright-BRCM:2026:DUAL/GPL:standard

      Copyright (c) 2026 Broadcom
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
#include <net/tc_act/tc_mirred.h>
#include <linux/pkt_cls.h>
#include <linux/rhashtable.h>
#include "tc_int.h"

static int tc_mirror_add(struct net_device *dev, struct net_device *mirror_dev,
                         bool is_rx, unsigned long cookie,
                         struct netlink_ext_ack *extack)
{
    bdmf_object_handle src_port, dst_port;
    rdpa_port_mirror_cfg_t mirror_cfg;
    struct tc_entry *entry;
    int rc;

    src_port = tc_dev2rdpa_port_obj(dev);
    dst_port = tc_dev2rdpa_port_obj(mirror_dev);
    if (!src_port || !dst_port)
    {
        NL_SET_ERR_MSG_MOD(extack, "Failed to get RDPA port object");
        return -ENODEV;
    }

    rc = rdpa_port_mirror_cfg_get(src_port, &mirror_cfg);
    if (rc)
    {
        NL_SET_ERR_MSG_MOD(extack, "Failed to get mirror cfg");
        return rc;
    }

    entry = kzalloc(sizeof(*entry), GFP_KERNEL);
    if (!entry)
        return -ENOMEM;

    entry->key = cookie;
    entry->type = TC_ENTRY_MIRROR;
    entry->src_port = src_port;
    entry->dst_port = dst_port;
    entry->is_rx = is_rx;

    rc = rhashtable_insert_fast(&tc_entries_ht, &entry->ht_node, tc_entries_ht_params);
    if (rc)
    {
        NL_SET_ERR_MSG_MOD(extack, "Failed to insert mirror entry");
        kfree(entry);
        return rc;
    }

    if (is_rx)
    {
        mirror_cfg.rx_dst_port = dst_port;
        mirror_cfg.rx_truncate_size = 0;
    }
    else
    {
        mirror_cfg.tx_dst_port = dst_port;
        mirror_cfg.tx_truncate_size = 0;
    }
    mirror_cfg.is_cntrl_disable = 0;

    rc = rdpa_port_mirror_cfg_set(src_port, &mirror_cfg);
    if (rc)
    {
        NL_SET_ERR_MSG_MOD(extack, "Failed to set mirror cfg");
        rhashtable_remove_fast(&tc_entries_ht, &entry->ht_node, tc_entries_ht_params);
        kfree(entry);
        return rc;
    }

    __debug("Mirror %s on %s -> %s ok\n", is_rx ? "rx" : "tx",
            dev->name, mirror_dev->name);
    return 0;
}

int tc_del_mirror(struct tc_entry *entry)
{
    rdpa_port_mirror_cfg_t mirror_cfg;
    int rc;

    rc = rdpa_port_mirror_cfg_get(entry->src_port, &mirror_cfg);
    if (!rc)
    {
        if (entry->is_rx)
            mirror_cfg.rx_dst_port = NULL;
        else
            mirror_cfg.tx_dst_port = NULL;
        rc = rdpa_port_mirror_cfg_set(entry->src_port, &mirror_cfg);
    }

    __debug("Mirror delete %s\n", rc ? "failed" : "ok");
    return rc;
}

/* RDPA supports only one mirror destination per direction per port, so only the
 * first mirred action in the list is processed. */
int tc_handle_mirred(struct net_device *dev, struct flow_rule *rule,
                     bool is_ingress_block, unsigned long cookie,
                     struct netlink_ext_ack *extack)
{
    struct flow_action *action = &rule->action;
    struct flow_action_entry *act;
    int i;

    flow_action_for_each(i, act, action)
    {
        switch (act->id)
        {
        case FLOW_ACTION_MIRRED:
        case FLOW_ACTION_MIRRED_INGRESS:
            break;
        default:
            continue;
        }

        if (!act->dev)
        {
            NL_SET_ERR_MSG_MOD(extack, "mirred action has no target device");
            return -EINVAL;
        }

        return tc_mirror_add(dev, act->dev, is_ingress_block, cookie, extack);
    }

    return -EAGAIN; /* flag that no mirroring action was taken and we need to check the actions again */
}

/* TC_BCM_SUPPORT_U32_BASED_MIRROR — Enable mirror offload via the u32 classifier.
 *
 * Usage:
 *   tc qdisc add dev eth1 handle 1: root prio
 *   tc filter add dev eth1 parent 1: protocol all u32 match u32 0 0 \
 *       action mirred egress mirror dev eth2
 *
 * Unlike flower/matchall, the u32 classifier does not support the skip_sw flag.
 * Without skip_sw, the rule executes in both software and hardware when offload
 * succeeds, which means mirrored packets may be duplicated — once by the kernel
 * act_mirred module and once by the RDPA hardware mirror.  For clean
 * hardware-only mirroring, prefer flower or matchall with skip_sw. */
#ifdef TC_BCM_SUPPORT_U32_BASED_MIRROR
int tc_handle_mirred_u32(struct net_device *dev,
                         struct tc_cls_u32_offload *f)
{
#ifdef CONFIG_NET_CLS_ACT
    struct netlink_ext_ack *extack = f->common.extack;
    int i;

    for (i = 0; i < tcf_exts_num_actions(f->knode.exts); i++)
    {
        struct tc_action *a = f->knode.exts->actions[i];
        struct net_device *mirror_dev;
        bool is_rx;

        if (!a || !a->ops || a->ops->id != TCA_ID_MIRRED)
            continue;

        if (is_tcf_mirred_egress_mirror(a)))
            is_rx = false;
        else if (is_tcf_mirred_ingress_mirror(a)))
            is_rx = true;
        else
            continue;

        mirror_dev = tcf_mirred_dev(a);
        if (!mirror_dev)
        {
            NL_SET_ERR_MSG_MOD(extack,
                               "mirred u32 action has no target device");
            return -EINVAL;
        }

        return tc_mirror_add(dev, mirror_dev, is_rx, f->knode.handle, extack);
    }
#endif
    return -EAGAIN;
}
#endif /* TC_BCM_SUPPORT_U32_BASED_MIRROR */
