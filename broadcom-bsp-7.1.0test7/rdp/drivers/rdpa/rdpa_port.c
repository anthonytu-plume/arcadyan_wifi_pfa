/*
* <:copyright-BRCM:2013-2015:proprietary:standard
*
*    Copyright (c) 2013-2015 Broadcom
*    All Rights Reserved
*
*  This program is the proprietary software of Broadcom and/or its
*  licensors, and may only be used, duplicated, modified or distributed pursuant
*  to the terms and conditions of a separate, written license agreement executed
*  between you and Broadcom (an "Authorized License").  Except as set forth in
*  an Authorized License, Broadcom grants no license (express or implied), right
*  to use, or waiver of any kind with respect to the Software, and Broadcom
*  expressly reserves all rights in and to the Software and all intellectual
*  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*
*  Except as expressly set forth in the Authorized License,
*
*  1. This program, including its structure, sequence and organization,
*     constitutes the valuable trade secrets of Broadcom, and you shall use
*     all reasonable efforts to protect the confidentiality thereof, and to
*     use this information only in connection with your use of Broadcom
*     integrated circuit products.
*
*  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*     PERFORMANCE OF THE SOFTWARE.
*
*  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*     LIMITED REMEDY.
 :>
*/

/*
 * rdpa_port.c
 *
 *  Created on: Aug 23, 2012
 *  Author: igort
 */


#include <bdmf_dev.h>
#include "rdpa_api.h"
#include "rdpa_int.h"
#include "rdpa_rdd_inline.h"
#include "rdd.h"
#include "rdpa_port_int.h"
#include "rdp_drv_rnr.h"
#include "rdpa_rdd_map.h"
#include "rdd_runner_proj_defs.h"

#include "rdd_defs.h"
#include "xrdp_drv_qm_ag.h"
#include "rdp_drv_qm.h"
#include "rdd_init.h"
#include "rdp_common.h"
#include "rdpa_filter_ex.h"
#include "rdpa_egress_tm_inline.h"

#include "rdpa_cpu_ex.h"
#if (CHIP_VER < RDP_GEN_100) /* CRDP-TODO SWBCACPE-71601 */
#ifdef BUFFER_CONGESTION_MGT
#include "rdd_buffer_congestion_mgt.h"
#endif
#endif
#include "rdpa_tcont_ex.h"
#include "rdpa_llid_ex.h"
#if (CHIP_VER >= RDP_GEN_100)
#include "rdpa_egress_tm_ex.h"
#include "drv_tm_tree.h"
#endif

extern dpi_params_t *p_dpi_cfg;

#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
uint64_t lag_hash_table_g[MAX_LAG_HASH_INDEX];
#endif

typedef struct {
    rdpa_filter filter_id;
    rdpa_cpu_reason reason;
} filter_to_reason_t;

/* Make sure the mapping of filter_2_reason contains all reasons from rdpa_filter
 * and is consistent with the firmware implementation
 */
static filter_to_reason_t filter_2_reason[] =
{
    { RDPA_FILTER_DHCP, rdpa_cpu_rx_reason_dhcp },
    { RDPA_FILTER_IGMP, rdpa_cpu_rx_reason_igmp },
    { RDPA_FILTER_MLD, rdpa_cpu_rx_reason_mld},
    { RDPA_FILTER_ICMPV6, rdpa_cpu_rx_reason_icmpv6 },
    { RDPA_FILTER_ETYPE_UDEF_0, rdpa_cpu_rx_reason_etype_udef_0 },
    { RDPA_FILTER_ETYPE_UDEF_1, rdpa_cpu_rx_reason_etype_udef_1 },
    { RDPA_FILTER_ETYPE_UDEF_2, rdpa_cpu_rx_reason_etype_udef_2 },
    { RDPA_FILTER_ETYPE_UDEF_3, rdpa_cpu_rx_reason_etype_udef_3 },
    { RDPA_FILTER_ETYPE_PPPOE_D, rdpa_cpu_rx_reason_etype_pppoe_d },
    { RDPA_FILTER_ETYPE_PPPOE_S, rdpa_cpu_rx_reason_etype_pppoe_s },
    { RDPA_FILTER_ETYPE_ARP, rdpa_cpu_rx_reason_etype_arp },
    { RDPA_FILTER_ETYPE_802_1X, rdpa_cpu_rx_reason_etype_802_1x },
    { RDPA_FILTER_ETYPE_802_1AG_CFM, rdpa_cpu_rx_reason_etype_802_1ag_cfm },
    { RDPA_FILTER_ETYPE_PTP_1588, rdpa_cpu_rx_reason_etype_ptp_1588 },
    { RDPA_FILTER_L4_PTP_1588, rdpa_cpu_rx_reason_etype_ptp_1588 },
    { RDPA_FILTER_MCAST_IPV4, rdpa_cpu_rx_reason_mcast_ipv4 },
    { RDPA_FILTER_MCAST_IPV6, rdpa_cpu_rx_reason_mcast_ipv6 },
    { RDPA_FILTER_MCAST_L2, rdpa_cpu_rx_reason_mcast_l2 },
    { RDPA_FILTER_MCAST, rdpa_cpu_rx_reason_mcast },
    { RDPA_FILTER_BCAST, rdpa_cpu_rx_reason_bcast },
    { RDPA_FILTER_HDR_ERR, rdpa_cpu_rx_reason_hdr_err },
    { RDPA_FILTER_IP_FRAG, rdpa_cpu_rx_reason_ip_frag },
#if !defined(RDP_UFC)
    { RDPA_FILTER_MAC_SPOOFING, rdpa_cpu_rx_reason_mac_spoofing },
#endif
    { RDPA_FILTER_IP_MCAST_CONTROL, rdpa_cpu_rx_reason_mcast_control },
    { RDPA_FILTER_L2CP, rdpa_cpu_rx_reason_l2cp },
#if defined(RDP_UFC)
    { RDPA_FILTER_DNS, rdpa_cpu_rx_reason_dns },
#endif
    { RDPA_FILTER_ICMPV4, rdpa_cpu_rx_reason_icmpv4 },
    { RDPA_FILTER_ICMPV4_ECHO_REPLY, rdpa_cpu_rx_reason_icmpv4_echo_reply },
};

int port_attr_def_flow_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size);
int port_attr_def_flow_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size);

static const bdmf_attr_enum_table_t rdpa_rl_traffic_fields_enum_table =
{
    .type_name = "traffic_types", .help = "Rate Limit Traffic Types",
    .values = {
        {"broadcast", RDPA_RATE_LIMIT_BROADCAST},
        {"multicast", RDPA_RATE_LIMIT_MULTICAST},
        {"unknown_da", RDPA_RATE_LIMIT_UNKNOWN_DA},
        {"all_traffic", RDPA_RATE_LIMIT_ALL_TRAFFIC},
        {NULL, 0}
    }
};

/* "is_empty" attribute "read" callback */
static int port_attr_attr_is_empty_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    int rc = 0;

    *(bdmf_boolean *)val = 1;
    if (port->tm_cfg.sched)
    {
        rc = egress_tm_is_empty_on_channel(port->tm_cfg.sched, (bdmf_boolean *)val);
        BDMF_TRACE_DBG("port is_empty = %d\n", *(bdmf_boolean *)val);
        return rc;
    }
    return 0;
}

/* "mac" attribute "write" callback */
static int port_attr_mac_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_mac_t *mac = (bdmf_mac_t *)val;

    memcpy(&port->mac, mac, sizeof(bdmf_mac_t));
    return 0;
}

/***************************************************************************
 * port object type
 **************************************************************************/
DEFINE_BDMF_FASTLOCK(port_fastlock);

/* Protects port_objects[] against concurrent port_post_init()/port_destroy() (port create/
 * destroy, e.g. during a dynamic WAN mode switch) racing a lookup from the CPU-RX hot path
 * (see rdpa_port_handle_get_by_vport() below). Kept separate from port_fastlock, which guards
 * unrelated, potentially longer-held config paths and must not be taken from the RX hot path. */
DEFINE_BDMF_FASTLOCK(port_objects_lock);

struct bdmf_object *port_objects[PROJ_DEFS_NUMBER_OF_VPORTS] = {};

/* Return port_type of vport */
rdpa_port_type rdpa_vport_to_type(rdd_vport_id_t vport)
{
    port_drv_priv_t *port;

    if (!port_objects[vport])
        return rdpa_port_type_none;

    port = (port_drv_priv_t *)bdmf_obj_data(port_objects[vport]);
    return port->type;
}

rdpa_system_init_cfg_t *sys_init_cfg;
rdpa_port_stat_t accumulative_port_stat[PROJ_DEFS_NUMBER_OF_VPORTS] = {};
rdpa_port_debug_stat_t  accumulative_port_debug_stat[PROJ_DEFS_NUMBER_OF_VPORTS];
rdpa_port_pkt_size_stat_t accumulate_port_pkt_size_stat[PROJ_DEFS_NUMBER_OF_VPORTS];

void rdpa_port_clear_all_accumulative_stats(rdd_vport_id_t vport)
{
    /* clean accumulative data of port */
    memset(&accumulative_port_stat[vport], 0, sizeof(rdpa_port_stat_t));
    memset(&accumulative_port_debug_stat[vport], 0, sizeof(rdpa_port_debug_stat_t));
    memset(&accumulate_port_pkt_size_stat[vport], 0, sizeof(rdpa_port_pkt_size_stat_t));
}

static int port_attr_ingress_filter_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_filter_ctrl_t *ctrl = (rdpa_filter_ctrl_t *)val;
    int rc;

    rc = ingress_filter_ctrl_cfg_validate(index, (void *)val);
    if (rc)
        return rc;
    rc = port_attr_ingress_filter_write_ex(mo, ad, index, val, size);
    if (rc)
        return rc;

    memcpy(&port->ingress_filters[index], ctrl, sizeof(rdpa_filter_ctrl_t));

    return 0;
}

#define COMPILE_TIME_ASSERT(cond)       ({ __attribute__((unused)) int dummy_var = 1/(cond); })

/** This optional callback is called at object init time
 * before initial attributes are set.
 * If function returns error code !=0, object creation is aborted
 */
static int port_pre_init(struct bdmf_object *mo)
{
    int i;
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    sys_init_cfg = (rdpa_system_init_cfg_t *)_rdpa_system_init_cfg_get();

    COMPILE_TIME_ASSERT((int)RDD_VPORT_MAX < (int)PROJ_DEFS_NUMBER_OF_VPORTS);

    port->index = 0;
    port->type = rdpa_port_type_none;
    port->default_cfg_exist = 0;
    port->speed = rdpa_speed_none;
    port->mac_addr_idx = BDMF_INDEX_UNASSIGNED;
    port->pbit_to_q = NULL;
    port->rl_overhead = 0;
    port->port_destroy_with_pwr_down = 0;

    /* disable dos attack drops by default */
    port->cfg.dos_attack_drop_disable = 0;
    port->cfg.min_packet_size = 0;
    port->cfg.prop_tag_enable = 0;
    port->max_pkt_size = 0;
#if defined(CONFIG_RNR_RSS)
    port->cfg.rss_enable = 0;
#endif

    memset(&port->flow_ctrl.src_address, 0, sizeof(bdmf_mac_t));

    /* Disable port mirroring */
    port->mirror_cfg.rx_dst_port = NULL;
    port->mirror_cfg.tx_dst_port = NULL;
    port->mirror_cfg.rx_gem = -1;

    port->def_flow_index = BDMF_INDEX_UNASSIGNED;

    /* port loopback */
    port->loopback_cfg.type = rdpa_loopback_type_none;
    port->loopback_cfg.op = rdpa_loopback_op_none;
    port->loopback_cfg.wan_flow = BDMF_INDEX_UNASSIGNED;
    port->loopback_cfg.queue = BDMF_INDEX_UNASSIGNED;

    /* Ingress QOS*/
    port->tm_cfg.discard_prty = rdpa_discard_prty_low;
    port->tm_cfg.sched = NULL;
    port->bridge_obj = NULL;

    /* Ingress filters */
    memset(port->ingress_filters, 0, sizeof(port->ingress_filters));

    port->ingress_filters_profile = INVALID_PROFILE_IDX;

    for (i = 0; i < rdpa_port_meter_num; i++)
        port->cpu_meter[i] = BDMF_INDEX_UNASSIGNED;

    port->enable = 1;

    for (i = 0; i < 8; i++)
        port->pbit_to_dp_map[i] = rdpa_discard_prty_low;

    port->natc_tbl_id = -1;

    return 0;
}

int rdpa_port_ingress_filters_init(struct bdmf_object *mo, port_drv_priv_t *port)
{
    int rc = 0, i;
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);
    rdpa_filter_ctrl_t ingress_filters_init_ctrl[RDPA_FILTER_MAX] = {};

    for (i = 0; i < RDPA_FILTER_MAX; i++)
    {
        if (!port->ingress_filters[i].enabled)
            continue;
        rc = ingress_filter_entry_set((rdpa_filter)i, mo, ingress_filters_init_ctrl,
            &port->ingress_filters[i], &port->ingress_filters_profile);
        if (rc)
            break;
    }

    if (port->ingress_filters_profile == INVALID_PROFILE_IDX)
        rdd_ingress_filter_vport_to_profile_set(vport, port->ingress_filters_profile);

    return rc;
}

char *rdpa_port_descr(port_drv_priv_t *port)
{
    static char descr[128];

    snprintf(descr, 128, "%s (type=%s, index=%d)", port->name,
        bdmf_attr_get_enum_text_hlp(&rdpa_port_type_enum_table, port->type), port->index);
    return descr;
}

extern int system_post_init_wan(rdpa_port_type port_type, rdpa_emac wan_emac, rdpa_speed_type speed);
#if (CHIP_VER < RDP_GEN_100)
extern int system_post_init_port_cfg_switch(m_port_cfg_t port_cfg);
#endif

static int set_egress_tm_to_rdd(struct bdmf_object *mo, rdpa_port_tm_cfg_t *tm_cfg)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    int16_t channel;
    int rc = 0;

    /* Clear or assign ? */
    if (!PORT_IS_PON(port) || PORT_IS_EPON_AE(port))
    {
        channel = port_mapping_channel_get(port->type, port->index);
        if (tm_cfg->sched)
        {
            rc = _rdpa_egress_tm_channel_set(tm_cfg->sched, mo, port->type, channel);
            rc = rc ? rc : _rdpa_egress_tm_enable_set(tm_cfg->sched, 1, 0);
        }
        else if (port->tm_cfg.sched)
        {
            rc = _rdpa_egress_tm_channel_set(port->tm_cfg.sched, NULL, port->type, channel);
        }
    }
#ifdef CONFIG_BCM_TCONT
    else if (PORT_IS_GPON(port))
    {
        /* Assign egress_tm on all TCONTs */
        bdmf_type_handle tcont_drv = rdpa_tcont_drv();
        bdmf_object_handle tcont_obj = NULL;
        bdmf_boolean mgmt;

        while ((tcont_obj = bdmf_get_next(tcont_drv, tcont_obj, NULL)))
        {
            /* OMCI management tcont should stay with default configuration*/
            rdpa_tcont_management_get(tcont_obj, &mgmt);
            if (mgmt == 1)
                continue;
            rc = rc ? rc : rdpa_tcont_egress_tm_set(tcont_obj, tm_cfg->sched);
        }
    }
#endif
#ifdef EPON
    else if (PORT_IS_EPON(port))
    {
        /* Assign egress_tm on all data LLIDs */
        bdmf_type_handle llid_drv = rdpa_llid_drv();
        bdmf_object_handle llid_obj = NULL;
        rdpa_llid_type type = rdpa_llid_control_only; 
        bdmf_boolean fec_overhead = 0;
        bdmf_boolean sci_overhead = 0;
        bdmf_boolean q_802_1ae = 0;

        while ((llid_obj = bdmf_get_next(llid_drv, llid_obj, NULL)))
        {
            rdpa_llid_type_get(llid_obj, &type);
            if (type == rdpa_llid_control_only)
            {                
                rc = rdpa_llid_fec_overhead_get(llid_obj, &fec_overhead);
                rc = rc ? rc : rdpa_llid_sci_overhead_get(llid_obj, &sci_overhead);
                rc = rc ? rc : rdpa_llid_q_802_1ae_get(llid_obj, &q_802_1ae);
                break;
            }
        }
        if (llid_obj)
            bdmf_put(llid_obj);
        llid_obj = NULL;

        while ((llid_obj = bdmf_get_next(llid_drv, llid_obj, NULL)))
        {
            rdpa_llid_type_get(llid_obj, &type);
            if (type == rdpa_llid_data_only)
            {
                rc = rc ? rc : rdpa_llid_egress_tm_set(llid_obj, tm_cfg->sched);
                /* Data LLID should inherit parameters from control LLID */
                rc = rc ? rc : rdpa_llid_fec_overhead_set(llid_obj, fec_overhead);
                rc = rc ? rc : rdpa_llid_sci_overhead_set(llid_obj, sci_overhead);
                rc = rc ? rc : rdpa_llid_q_802_1ae_set(llid_obj, q_802_1ae);
                rc = rc ? rc : rdpa_llid_data_enable_set(llid_obj, 1);
            }
        }
    }
#endif

    return rc;
}

bdmf_error_t port_tm_reconf(struct bdmf_object *mo, rdpa_port_tm_cfg_t *tm_cfg, bdmf_boolean post_init)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_error_t rc = BDMF_ERR_OK;

    /* discard_prty in port is deprecated in 'c' platforms, supported only in 4GEN */
#if (CHIP_VER < RDP_GEN_60)
    if (port->tm_cfg.discard_prty != tm_cfg->discard_prty)
    {
        rc = rdpa_port_tm_discard_prty_cfg_ex(mo, tm_cfg);
        if (rc)
            return rc;
    }
#endif

    /* No change -> return OK */
    if (port->tm_cfg.sched == tm_cfg->sched && !post_init)
        return 0;

    /* egress_tm attribute can only be set on WAN port if it is GbE or we are
       in car_tcont_autoassign mode
    */
    if (PORT_IS_PON(port) && !PORT_IS_EPON_AE(port))
    {
        if (!rdpa_is_car_mode() && tm_cfg->sched)
        {
            BDMF_TRACE_RET_OBJ(BDMF_ERR_NOT_SUPPORTED, mo,
                "Egress TM modify is supported on GbE WAN port or in CAR mode for PON\n");
        }
    }

    rc = set_egress_tm_to_rdd(mo, tm_cfg);
    if (rc)
        return rc;

    /* Re-assign sched */
    port->tm_cfg.sched = tm_cfg->sched;

    return rc;
}

/** This optional callback is called at object init time
 * after initial attributes are set.
 * Its work is:
 * - make sure that all necessary attributes are set and make sense
 * - allocate dynamic resources if any
 * - assign object name if not done in pre_init
 * - finalise object creation
 * If function returns error code !=0, object creation is aborted
 */
#if ((defined(CONFIG_CRDP) || defined(BCM68565B0)) && !defined(RDP_SIM) && !defined(CONFIG_BCM_QEMU_SIM))
extern uint32_t dt_ports_speed_get(uint32_t *ports_speeds);

/* DT/PHY link rate in Mbit/s -> rdpa_speed_type; rdpa_speed_none when the rate is unknown
 * (0, i.e. a DT "detect"/SFP port) or has no rdpa_speed_type counterpart (10M, 100G). */
static rdpa_speed_type mbps_to_rdpa_speed(uint32_t mbps)
{
    switch (mbps)
    {
    case 100:   return rdpa_speed_100m;
    case 1000:  return rdpa_speed_1g;
    case 2500:  return rdpa_speed_2_5g;
    case 5000:  return rdpa_speed_5g;
    case 10000: return rdpa_speed_10g;
    case 25000: return rdpa_speed_25g;
    case 50000: return rdpa_speed_50g;
    default:    return rdpa_speed_none;
    }
}
#endif

static int port_post_init(struct bdmf_object *mo)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    int rc = 0;
    uint8_t min_packet_size;
    rdd_vport_id_t vport;


#if ((defined(CONFIG_CRDP) || defined(BCM68565B0)) && !defined(RDP_SIM) && !defined(CONFIG_BCM_QEMU_SIM))
    if (port->type == rdpa_port_emac)
    {
        /* DT reg values are unique per port macro; convert back to the channel
         * index the rest of the code expects using the platform-specific mapping. */
        if (port->index < PORT_REG_NUM)
        {
            if (port->speed == rdpa_speed_none)
            {
                uint32_t port_speeds[PORT_REG_NUM] = {};

                if (!dt_ports_speed_get(port_speeds))
                    port->speed = mbps_to_rdpa_speed(port_speeds[port->index]);
            }

            port->index = port_reg_to_lan_index(port->index);
        }

#if defined(CONFIG_CRDP)
        if (port->index == 6)
        {
            port->type = rdpa_port_emac_ae;
            port->index = 0;
            port->is_wan = 1;
        }
#endif
    }
#endif

    vport = PORT_OBJECT_VPORT_GET(port);

    if (vport >= PROJ_DEFS_NUMBER_OF_VPORTS)
    {
        BDMF_TRACE_RET(BDMF_ERR_RANGE, "Port %s vport index out of range\n", rdpa_port_descr(port));
    }

    if (port_objects[vport])
    {
        BDMF_TRACE_RET(BDMF_ERR_ALREADY, "Port %s is already configured\n", rdpa_port_descr(port));
    }


#if !defined(RDP_SIM) && defined(BCM_PON_XRDP)
    /* For autosenced ports LAN+WAN_GBE - should call port enable explicitly */
    if (PORT_IS_EMAC(port))
        port->enable = 0;
    else
        port->enable = 1;
#else
    port->enable = 1;
#endif

#if defined(BCM68375) || defined(BCM68565) || defined(BCM68565B0)
    /* 68375 68565 dynamic port switch feature:
     * 68375 68565 has 2 ports (MERLIN0/1) that can be either type PON or Ethernet
     * The ports can be switched dynamically without reboot.
     * If new port is MERLIN0 type etherenet (IS_PORT_MERLIN_MUX_ETH0) - switch configuration to ETH.
     * If new port is MERLIN0/1 configured as PON (IS_PORT_MERLIN_MUX_PON) - switch configuration to PON.
     * Otherwise - no need to switch configuration. */
    if (IS_PORT_MERLIN_MUX_ETH0(port->type, port->index))
        system_post_init_port_cfg_switch(PORT_CFG_ETH);
    else if (IS_PORT_MERLIN_MUX_PON(port->type, port->index))
        system_post_init_port_cfg_switch(PORT_CFG_PON);
#endif 

    if (PORT_IS_WAN(port))
    {
        if (PORT_IS_PON(port))
            p_dpi_cfg->active_pon_ports_count++;

        rc = system_post_init_wan(port->type, port->index, port->speed);
        if (rc)
        {
            port_objects[vport] = NULL;
            BDMF_TRACE_RET(BDMF_ERR_PARM, "system_post_init_wan failed: %s!\n", rdpa_port_descr(port));
        }
        if (IS_RDPA_WAN_TYPE_EPON(port->type) || IS_RDPA_WAN_TYPE_GPON(port->type))
            port->cfg.skip_mcast_whitelist_lkp = 0;
        else
            port->cfg.skip_mcast_whitelist_lkp = 1;

        if (port->type == rdpa_port_xepon)
            p_dpi_cfg->xepon_on = 1;
        else
            p_dpi_cfg->xepon_on = 0;

        rc = update_fpm_budget();
        if (rc)
        {
            BDMF_TRACE_RET(BDMF_ERR_PARM, "update_fpm_budget failed: %s!\n", rdpa_port_descr(port));
        }
    }
    else
    {
        port->cfg.skip_mcast_whitelist_lkp = 1;
    }

    /* update object according to BBH configuration */
    rc = rdpa_port_cfg_min_packet_size_get_ex(port, &min_packet_size);
    if (rc)
    {
        port->cfg.min_packet_size = 0;
    }
    else
    {
        port->cfg.min_packet_size = min_packet_size;
    }

    /* From this point on do cleanup in destroy if there is error in the rest of post_init */
    bdmf_fastlock_lock(&port_objects_lock);
    port_objects[vport] = mo;
    bdmf_fastlock_unlock(&port_objects_lock);

    /* set object name */
    snprintf(mo->name, sizeof(mo->name), "port/name=%s", port->name);

#if (CHIP_VER < RDP_GEN_100)
    /* Clear counters */
    memset(&accumulative_port_stat[vport], 0, sizeof(rdpa_port_stat_t));

    if (rdpa_is_ext_switch_mode(port->type))
    {
        /* SF2 port */
        update_broadcom_tag_size();
    }

    /* Enable scheduling/policing */
    if (port->tm_cfg.sched)
    {
        rc = port_tm_reconf(mo, &port->tm_cfg, 1);
        if (rc)
            BDMF_TRACE_RET_OBJ(rc, mo, "Failed to configure tm settings\n");
    }

    rdpa_port_is_lan_set_ex(port, !port->is_wan);
    rc = port_post_init_ex(mo);

#if defined(RDP_PARSER_DOS_ATTACK_DETECT_ENABLE)
    if (!rc)
    {
        rc = rdpa_cfg_dos_attack_drop_disable_set_ex(port, &port->cfg);
    }
#endif

#if (CHIP_VER >= RDP_GEN_40) && !defined(BCM63158)
    if (!rc)
    {
        rc = rdpa_cfg_prop_tag_enable_set_ex(port, &port->cfg);
    }
#endif

#else

#if defined(RDP_PARSER_DOS_ATTACK_DETECT_ENABLE)
    if (!rc)
    {
        rc = rdpa_cfg_dos_attack_drop_disable_set_ex(port, &port->cfg);
    }
#endif

    rc = port_post_init_ex(mo);
#endif

    return rc;
}

static void port_destroy(struct bdmf_object *mo)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);

    if (vport >= PROJ_DEFS_NUMBER_OF_VPORTS)
        return;

    if (port_objects[vport] != mo)
        return;

    /* Unpublish this port before tearing down any of its state (RDD/HW config below can take a
     * while). This closes the window where a concurrent CPU-RX lookup
     * (rdpa_port_handle_get_by_vport(), used by rdpa_cpu_rx_params_parse()) could otherwise
     * observe a port that is already mid-teardown, e.g. during a dynamic WAN mode switch. */
    bdmf_fastlock_lock(&port_objects_lock);
    port_objects[vport] = NULL;
    bdmf_fastlock_unlock(&port_objects_lock);

    if (PORT_IS_PON(port))
        p_dpi_cfg->active_pon_ports_count--;

    /* Disable scheduling/policing and destroy */
    if (port->tm_cfg.sched)
    {
        bdmf_object_handle sched = port->tm_cfg.sched;
        rdpa_port_tm_cfg_t dummy_tm_cfg = {};
        port_tm_reconf(mo, &dummy_tm_cfg, 0);
        bdmf_destroy(sched);
    }

    port_destroy_ex(mo);

    port->enable = 0;
}

static int port_attr_index_write_val_to_s(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val, char *sbuf, uint32_t size)
{
    int rc;
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);

    rc = snprintf(sbuf, size, "%d", port->index);

    if (bdmf_global_trace_level == bdmf_trace_level_debug)
    {
        size -= rc;
        sbuf += rc;
        rc = snprintf(sbuf, 64, " (debug info: vport=%d)", PORT_OBJECT_VPORT_GET(port));
    }
    return 0;
}

static int port_attr_name_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);

    memcpy(port->name, (char *)val, IFNAMSIZ);
    snprintf(mo->name, sizeof(mo->name), "port/name=%s", port->name);
    return 0;
}

static int port_attr_index_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t port_index = *(uint32_t *)val;

    port->index = port_index;
    return 0;
}

static int port_attr_type_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_port_type port_type = *(rdpa_port_type *)val;

    port->type = port_type;

    if ((port->type != rdpa_port_epon_ae) && (IS_RDPA_WAN_TYPE_EPON(port->type) || IS_RDPA_WAN_TYPE_GPON(port->type)))
        port->cfg.skip_mcast_whitelist_lkp = 0;
    else
        port->cfg.skip_mcast_whitelist_lkp = 1;

#if defined(EPON) && defined(BUFFER_CONGESTION_MGT)
    /* avoid the combination of buffer congestion management and EPON US as it will mess up the ghost reporting */
    if (PORT_IS_EPON(port))
    {
        rdd_buffer_congestion_mgt_enable(FPM_US_UG, 0);
    }
#endif

    return 0;
}

static int port_attr_is_wan_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_boolean is_wan = *(bdmf_boolean *)val;

    if (mo->state == bdmf_state_active)
        rdpa_port_is_lan_set_ex(port, !is_wan);

    port->is_wan = is_wan;

    return 0;
}

/* "rss_enable" attribute "write" callback */
/* "cfg" attribute "write" callback */
static int port_attr_cfg_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_port_dp_cfg_t *cfg = (rdpa_port_dp_cfg_t *)val;
    bdmf_error_t rc = BDMF_ERR_OK;

    bdmf_fastlock_lock(&port_fastlock);

#if defined(CONFIG_RNR_RSS)
    if (cfg->rss_enable)
    {
#if defined(CONFIG_BCM_RSS)
        if ((PORT_IS_CPU_BOUND(port) || PORT_IS_SPU(port)))
#endif
        {
            bdmf_fastlock_unlock(&port_fastlock);
            BDMF_TRACE_RET(BDMF_ERR_NOT_SUPPORTED, "RSS is not supported on port %s\n", rdpa_port_descr(port));
        }
    }
#endif

    if (mo->state == bdmf_state_active)
    {
        rc = rdpa_port_cfg_min_packet_size_set_ex(port, cfg->min_packet_size);
        if (rc)
        {
            if (rc == BDMF_ERR_NOT_SUPPORTED)
            {
                /* no BBH_ID -> keep original value */
                cfg->min_packet_size = port->cfg.min_packet_size;
            }
            else
            {
                bdmf_fastlock_unlock(&port_fastlock);
                BDMF_TRACE_RET(rc, "Min packet size fail. port: %s ; min_packet_size: %d\n", rdpa_port_descr(port),
                    cfg->min_packet_size);
            }
        }

#if defined(RDP_PARSER_DOS_ATTACK_DETECT_ENABLE)
        rc = rdpa_cfg_dos_attack_drop_disable_set_ex(port, cfg);
        if (rc)
        {
            bdmf_fastlock_unlock(&port_fastlock);
            BDMF_TRACE_RET(rc, "Failed to %s DOS attack drop\n", cfg->dos_attack_drop_disable ? "disable" : "enable");
        }
#endif



#if (CHIP_VER >= RDP_GEN_40) && !defined(BCM63158)
        rc = rdpa_cfg_prop_tag_enable_set_ex(port, cfg);
        if (rc)
        {
            bdmf_fastlock_unlock(&port_fastlock);
            BDMF_TRACE_RET(rc, "Failed to %s proprietary tag\n", cfg->prop_tag_enable ? "enable" : "disable");
        }
#endif

#if defined(CONFIG_BCM_RSS)
        rc = rdpa_port_rss_enable_set_ex(port, cfg->rss_enable);
        if (rc)
        {
            bdmf_fastlock_unlock(&port_fastlock);
            BDMF_TRACE_RET(rc, "Failed to %s RSS enable\n", cfg->rss_enable ? "enable" : "disable");
        }
#endif

        if (PORT_IS_EMAC(port) || PORT_IS_WAN(port))
        {
            int bbh_id = PORT_OBJECT_BBH_ID_GET(port);

            if (bbh_id != BBH_RX_ID_INVALID)
            {
#if (CHIP_VER < RDP_GEN_100) /* not exist in gen 100+*/
                rc = ag_drv_bbh_rx_general_configuration_crcomitdis_set(bbh_id,
                    cfg->bbh_rx_crc_omit_disable);
                if (rc)
                {
                    bdmf_fastlock_unlock(&port_fastlock);
                    BDMF_TRACE_RET(rc, "Failed to configure BBH %d RX CRC omit disable %d\n",
                        bbh_id, cfg->bbh_rx_crc_omit_disable);
                }
#endif
            }
            else
            {
                bdmf_fastlock_unlock(&port_fastlock);
                BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Unexpected BBH_ID for port %s\n", port->name);
            }
        }
    }


    port_cfg_skip_mcast_whitelist_lkp_write_ex(port, cfg->skip_mcast_whitelist_lkp);

    /* Save configuration */
    port->cfg = *cfg;

    bdmf_fastlock_unlock(&port_fastlock);
    return rc;
}

int port_attr_enable_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_boolean enable = *(bdmf_boolean *)val;
    bdmf_boolean flush_permit = 1;
    int rc = 0;

    if (mo->state == bdmf_state_active && port->tm_cfg.sched)
    {
        if (port->type == rdpa_port_xepon || port->type == rdpa_port_epon)
            flush_permit = 0;
        rc = _rdpa_egress_tm_enable_set(port->tm_cfg.sched, enable, flush_permit);
        if (rc < 0)
            return rc;
    }
    port->enable = enable;
    return 0;
}

#if !defined(RDP_UFC) && defined(BCM_PON_XRDP)
void _port_set_tunnel_termination(struct bdmf_object *mo, bdmf_boolean enable)
{
    port_drv_priv_t *port;
    rdd_vport_id_t vport;

    /* Tunnel termination is per port */
    if (!mo)
        return;

    port = (port_drv_priv_t *)bdmf_obj_data(mo);
    vport = PORT_OBJECT_VPORT_GET(port);

    if (enable)
    {
        port->tunnel_termination_cnt++;
    }
    else
    {
        if (port->tunnel_termination_cnt)
            port->tunnel_termination_cnt--;

        if (port->tunnel_termination_cnt)
            enable = 1;
    }

    RDD_VPORT_CFG_ENTRY_TUNNEL_TERMINATION_WRITE_G(enable, RDD_VPORT_CFG_TABLE_ADDRESS_ARR, vport);
}
#endif

/* "tm_cfg" attribute "write" callback */
static int port_attr_tm_cfg_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_port_tm_cfg_t *tm_cfg = (rdpa_port_tm_cfg_t *)val;
    bdmf_object_handle cur_sched = port->tm_cfg.sched;
    int rc = 0;

#if (CHIP_VER >= RDP_GEN_100)
    /* In CRDP, it is forbiden to overwrite the root egress_tm of a port                                 */
    /* First, the old egress_tm must be removed, and only after, the new egress_tm assigned to that port */
    if ((cur_sched && tm_cfg->sched) && (cur_sched != tm_cfg->sched))
    {
        bdmf_session_print(NULL, " port_attr_tm_cfg_write    : bdmf_object %22s (&mo  = 0x%8x) - [port:tm_cfg]_sched = [ 0x%8x 0x%8x ] [ %22s %22s ] - Port root exists - ALARM\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF),
            (uint32_t)((uint64_t)cur_sched&0xFFFFFFFF), (uint32_t)((uint64_t)tm_cfg->sched&0xFFFFFFFF),
            (cur_sched)->name, (tm_cfg->sched)->name);
        return BDMF_ERR_NOT_SUPPORTED;
    }
#if 0
    else
    {
        bdmf_session_print(NULL, " port_attr_tm_cfg_write    : bdmf_object %22s (&mo  = 0x%8x) - [port:tm_cfg]_sched = [ 0x%8x 0x%8x ] [ %22s %22s ]\n",
            mo->name, (uint32_t)((uint64_t)mo&0xFFFFFFFF),
            (uint32_t)((uint64_t)cur_sched&0xFFFFFFFF), (uint32_t)((uint64_t)tm_cfg->sched&0xFFFFFFFF),
            (cur_sched ? (cur_sched)->name : "------------------"), ((tm_cfg->sched) ? (tm_cfg->sched)->name : "------------------"));
    }
#endif
#endif

    /* If we are during object destroy, object state might not be active. */
    if (mo->state != bdmf_state_init)
    {
        rc = port_tm_reconf(mo, tm_cfg, 0);
        if (rc < 0)
            return rc;
    }

    replace_ownership(cur_sched, tm_cfg->sched, mo);
    port->tm_cfg.sched = tm_cfg->sched;
    port->tm_cfg.discard_prty = tm_cfg->discard_prty;

    rc = port_attr_enable_write(mo, ad, index, &port->enable, size);

    return rc;
}

/* "flow_control" attribute "write" callback */
static int port_attr_flow_control_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_port_flow_ctrl_t *flow_ctrl = (rdpa_port_flow_ctrl_t *)val;
    int rc;

#if defined(BCM6858) || defined(BCM6856) || defined(BCM6846)
    if (PORT_IS_EPON_AE(port))
    {
        BDMF_TRACE_RET(BDMF_ERR_PARM, "For AE port use instead -ingress_rate_limit- attribute");
    }
#endif

    rc = port_flow_control_cfg_ex(port, flow_ctrl);
    if (rc)
    {
        BDMF_TRACE_RET(rc, "Failed to configure flow control for port %s\n", rdpa_port_descr(port));
    }

    return rc;
}

/* "flow_control" attribute "write" callback */
static int port_attr_ingress_rate_limit_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
#if (CHIP_VER < RDP_GEN_100) /* TODO - change to 60?, is this feature used in gen60? */
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_port_ingress_rate_limit_t *ingress_rate_limit = (rdpa_port_ingress_rate_limit_t *)val;
    int rc;

    rc = port_ingress_rate_limit_cfg_ex(port, ingress_rate_limit);
    if (rc)
    {
        BDMF_TRACE_RET(rc, "Failed to configure ingress rate limit for port %s\n", rdpa_port_descr(port));
    }

    return rc;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

static int port_attr_rl_overhead_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
    return port_attr_rl_overhead_read_ex(mo, ad, index, val, size);
}

static int port_attr_rl_overhead_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    return port_attr_rl_overhead_write_ex(mo, ad, index, val, size);
}

/*******************************************************************************************
 * mirror_validate_dst_port - Validate mirror destination port
 * @dst_port_obj: Destination port object
 * @is_rx: True for RX mirror, false for TX mirror
 *
 * Common validation for both RX and TX mirror destination ports.
 * Returns: 0 on success, error code otherwise
 *******************************************************************************************/
static int mirror_validate_dst_port(bdmf_object_handle dst_port_obj, bdmf_boolean is_rx)
{
    port_drv_priv_t *dst_port;
    const char *dir = is_rx ? "RX" : "TX";

    if (!dst_port_obj)
        return 0;

    if (dst_port_obj->drv != rdpa_port_drv())
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Incorrect %s destination: only PORT object allowed\n", dir);

    dst_port = (port_drv_priv_t *)bdmf_obj_data(dst_port_obj);

    /* Warn about AQM queues */
    if (egress_tm_if_has_aqm_queues(dst_port->tm_cfg.sched))
        BDMF_TRACE_ERR("Warning: %s destination port has AQM enabled, packets may drop\n", dir);

    if (is_rx)
    {
        /* RX-specific validations */
        if (PORT_IS_WLAN(dst_port))
            BDMF_TRACE_RET(BDMF_ERR_NOT_SUPPORTED, "RX destination port cannot be WLAN\n");

        if (PORT_IS_CPU(dst_port))
        {
            if (!(_rdpa_system_cfg_get()->options & (1 << rdpa_cpu_mirroring_option)))
#if defined(CONFIG_CPU_TX_MIRROR)
                if (PORT_OBJECT_VPORT_GET(dst_port) != RDD_CPU_MIRROR_VPORT)
#endif
                    BDMF_TRACE_RET(BDMF_ERR_NOT_SUPPORTED, "RX destination port cannot be CPU\n");
        }

        if (PORT_IS_GDX(dst_port))
            BDMF_TRACE_RET(BDMF_ERR_NOT_SUPPORTED, "RX destination port cannot be GDX\n");
    }
    else
    {
        /* TX-specific validations */
        if (PORT_IS_CPU_BOUND(dst_port))
        {
#if defined(CONFIG_CPU_TX_MIRROR)
            if (PORT_OBJECT_VPORT_GET(dst_port) != RDD_CPU_MIRROR_VPORT)
#endif
                BDMF_TRACE_RET(BDMF_ERR_NOT_SUPPORTED, "TX destination port cannot be CPU/WLAN/GDX\n");
        }
    }

    return 0;
}

#if defined(SCORE_SUPPORT)
extern bdmf_boolean is_score_qstat_active(void);
#endif

/* "mirror_cfg" attribute "write" callback */
static int port_attr_mirror_cfg_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_port_mirror_cfg_t *new_mirror = (rdpa_port_mirror_cfg_t *)val;
    rdd_mirroring_cfg_t rdd_mirroring_cfg;
    int rc;

#if defined(SCORE_SUPPORT)
    /* QSTAT uses the TX mirroring infrastructure and thus cannot operate while TX mirroring is working */
    if (new_mirror->tx_dst_port && is_score_qstat_active())
    {
        BDMF_TRACE_RET(BDMF_ERR_NOT_SUPPORTED, "TX Mirroring is not supported when QSTAT is active\n");
    }
#endif

    /* Source port validation */
    if (PORT_IS_CPU(port) || PORT_IS_GDX(port))
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Cannot mirror CPU/GDX port\n");

    /* Validate RX destination and truncate size */
    rc = mirror_validate_dst_port(new_mirror->rx_dst_port, 1);
    if (rc)
        return rc;
    if (new_mirror->rx_truncate_size && new_mirror->rx_truncate_size < RDPA_MIN_PKT_SIZE_NOCRC)
        BDMF_TRACE_RET(BDMF_ERR_NOT_SUPPORTED, "RX truncate size must be 0 or >= %d\n", RDPA_MIN_PKT_SIZE_NOCRC);

    /* Validate TX destination and truncate size */
    rc = mirror_validate_dst_port(new_mirror->tx_dst_port, 0);
    if (rc)
        return rc;
    if (new_mirror->tx_truncate_size && new_mirror->tx_truncate_size < RDPA_MIN_PKT_SIZE_NOCRC)
        BDMF_TRACE_RET(BDMF_ERR_NOT_SUPPORTED, "TX truncate size must be 0 or >= %d\n", RDPA_MIN_PKT_SIZE_NOCRC);

    /* Validate rx_gem */
#if defined(RDP_UFC) && defined(CONFIG_BCM_TCONT)
    if (new_mirror->rx_gem != -1)
    {
        if (new_mirror->rx_gem < -1 || new_mirror->rx_gem >= RDPA_MAX_GEM_FLOW)
        {
            BDMF_TRACE_ERR("Error: rx_gem must be between 0 and %d (or -1 to disable)\n", RDPA_MAX_GEM_FLOW - 1);
            new_mirror->rx_gem = -1;
        }
        if (!PORT_IS_WAN(port) || !PORT_IS_GPON(port))
        {
            BDMF_TRACE_ERR("Error: rx_gem is only supported on WAN GPON/XGPON ports\n");
            new_mirror->rx_gem = -1;
        }
    }
#else
    if (new_mirror->rx_gem != -1)
    {
        BDMF_TRACE_ERR("Error: rx_gem is not supported on this platform\n");
        new_mirror->rx_gem = -1;
    }
#endif

    /* Apply configuration */
    if (mo->state == bdmf_state_active)
    {
        rc = mirror_configure_rdd_config(port, new_mirror, &rdd_mirroring_cfg);
        if (rc)
            BDMF_TRACE_RET(rc, "Failed to configure RDD mirroring config\n");
        
        rc = mirror_configure_tx(port, new_mirror, &rdd_mirroring_cfg);
        if (rc)
            BDMF_TRACE_RET(rc, "Failed to configure TX mirroring\n");
        
        rc = mirror_configure_rx(port, new_mirror, &rdd_mirroring_cfg);
        if (rc)
            BDMF_TRACE_RET(rc, "Failed to configure RX mirroring\n");
    }

    memcpy(&port->mirror_cfg, new_mirror, sizeof(rdpa_port_mirror_cfg_t));
    return 0;
}


/* "bufmng_cfg" attribute "read" callback */
int port_attr_bufmng_cfg_read(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
#if defined(BUFMNG_HW_RUNNER_SUPPORT)
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_port_bufmng_cfg_t *bufmng_cfg = (rdpa_port_bufmng_cfg_t *)val;
    int radio_idx;

    if (PORT_IS_WLAN(port))
    {
        radio_idx = port->index;
        BUG_ON((radio_idx < 0) | (radio_idx >= 4));

        bufmng_cfg->norm_prio_tokens_rsv = p_dpi_cfg->bufmng_port_reservation.wlan_norm_rsv_fpm_tokens[radio_idx];
        bufmng_cfg->high_prio_tokens_rsv = p_dpi_cfg->bufmng_port_reservation.wlan_high_rsv_fpm_tokens[radio_idx];
        bufmng_cfg->norm_prio_tokens_max = p_dpi_cfg->bufmng_port_reservation.wlan_norm_max_fpm_tokens[radio_idx];
        bufmng_cfg->high_prio_tokens_max = p_dpi_cfg->bufmng_port_reservation.wlan_high_max_fpm_tokens[radio_idx];
    }
    else if (PORT_IS_CPU(port))
    {
        bufmng_cfg->norm_prio_tokens_rsv = p_dpi_cfg->bufmng_port_reservation.cpu_norm_rsv_fpm_tokens;
        bufmng_cfg->high_prio_tokens_rsv = p_dpi_cfg->bufmng_port_reservation.cpu_high_rsv_fpm_tokens;
        bufmng_cfg->norm_prio_tokens_max = p_dpi_cfg->bufmng_port_reservation.cpu_norm_max_fpm_tokens;
        bufmng_cfg->high_prio_tokens_max = p_dpi_cfg->bufmng_port_reservation.cpu_high_max_fpm_tokens;
    }
    else
    {
        return BDMF_ERR_NOT_SUPPORTED;
    }

    return BDMF_ERR_OK;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

/* "bufmng_cfg" attribute "write" callback */
int port_attr_bufmng_cfg_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
#if defined(BUFMNG_HW_RUNNER_SUPPORT)
    int rc = BDMF_ERR_OK;

    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_port_bufmng_cfg_t *bufmng_cfg = (rdpa_port_bufmng_cfg_t *)val;
    int radio_idx;

    if (PORT_IS_WLAN(port))
    {
        radio_idx = port->index;
        BUG_ON((radio_idx < 0) | (radio_idx >= 4));

        p_dpi_cfg->bufmng_port_reservation.wlan_norm_rsv_fpm_tokens[radio_idx] = bufmng_cfg->norm_prio_tokens_rsv;
        p_dpi_cfg->bufmng_port_reservation.wlan_high_rsv_fpm_tokens[radio_idx] = bufmng_cfg->high_prio_tokens_rsv;
        p_dpi_cfg->bufmng_port_reservation.wlan_norm_max_fpm_tokens[radio_idx] = bufmng_cfg->norm_prio_tokens_max;
        p_dpi_cfg->bufmng_port_reservation.wlan_high_max_fpm_tokens[radio_idx] = bufmng_cfg->high_prio_tokens_max;
    }
    else if (PORT_IS_CPU(port))
    {
        p_dpi_cfg->bufmng_port_reservation.cpu_norm_rsv_fpm_tokens = bufmng_cfg->norm_prio_tokens_rsv;
        p_dpi_cfg->bufmng_port_reservation.cpu_high_rsv_fpm_tokens = bufmng_cfg->high_prio_tokens_rsv;
        p_dpi_cfg->bufmng_port_reservation.cpu_norm_max_fpm_tokens = bufmng_cfg->norm_prio_tokens_max;
        p_dpi_cfg->bufmng_port_reservation.cpu_high_max_fpm_tokens = bufmng_cfg->high_prio_tokens_max;
    }
    else
    {
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Port bufmng supported only for CPU and WLAN ports\n");
    }

    rc = update_fpm_budget();

    if (rc)
        BDMF_TRACE_RET(rc, "Failed to configure port buffer management\n");

    port->bufmng_cfg.norm_prio_tokens_rsv = bufmng_cfg->norm_prio_tokens_rsv;
    port->bufmng_cfg.high_prio_tokens_rsv = bufmng_cfg->high_prio_tokens_rsv;
    port->bufmng_cfg.norm_prio_tokens_max = bufmng_cfg->norm_prio_tokens_max;
    port->bufmng_cfg.high_prio_tokens_max = bufmng_cfg->high_prio_tokens_max;

    return rc;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}


/* "loopback" attribute "read" callback */
static int port_attr_loopback_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_port_loopback_t *lb_req = (rdpa_port_loopback_t *)val;

    lb_req->type = port->loopback_cfg.type;

    /* if the type is none, the operation is irrelevant */
    lb_req->op = (port->loopback_cfg.type == rdpa_loopback_type_none) ?
        rdpa_loopback_op_none : port->loopback_cfg.op;
    lb_req->wan_flow = port->loopback_cfg.wan_flow;
    lb_req->queue = port->loopback_cfg.queue;

    return 0;
}

/* "loopback" attribute "write" callback */
static int port_attr_loopback_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    return port_attr_loopback_write_ex(mo, ad, index, val, size);
}

int rdpa_port_is_created(rdd_vport_id_t vport)
{
    if (vport < PROJ_DEFS_NUMBER_OF_VPORTS)
    {
        if (port_objects[vport] && port_objects[vport]->state == bdmf_state_active)
        {
            return 1;
        }
    }
    return 0;
}

static int port_attr_speed_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_speed_type new_speed = *(rdpa_speed_type *)val;

    if (port->type == rdpa_port_epon_ae)
    {
#if !defined(AE_PAUSE_FRAME_HANDLE)
        qm_epon_overhead_ctrl epon_counter_cfg = {};

        ag_drv_qm_epon_overhead_ctrl_get(&epon_counter_cfg);
        if ((new_speed == rdpa_speed_1g) || (new_speed == rdpa_speed_2_5g))
            epon_counter_cfg.epon_line_rate = 0;
        else
            epon_counter_cfg.epon_line_rate = 1;
        ag_drv_qm_epon_overhead_ctrl_set(&epon_counter_cfg);

#else
        qm_epon_overhead_ctrl epon_counter_cfg = {};
        uint16_t pause_time_quanta; /* (512[bits]*4096 (for best accuracy 15bit span)+0.5speed(round_factor))/speed[bits/usec] */

        ag_drv_qm_epon_overhead_ctrl_get(&epon_counter_cfg);

        if (new_speed == rdpa_speed_100m)
        {
            epon_counter_cfg.epon_line_rate = 0;
            pause_time_quanta = ((512<<DIRECT_FLOW_PAUSE_TIME_QUANTA_SHIFT_FACTOR)+50)/100;
        }
        else if (new_speed == rdpa_speed_1g)
        {
            epon_counter_cfg.epon_line_rate = 0;
            pause_time_quanta = ((512<<DIRECT_FLOW_PAUSE_TIME_QUANTA_SHIFT_FACTOR)+500)/1000;
        }
        else if (new_speed == rdpa_speed_2_5g)
        {
            epon_counter_cfg.epon_line_rate = 0;
            pause_time_quanta = ((512<<DIRECT_FLOW_PAUSE_TIME_QUANTA_SHIFT_FACTOR)+1250)/2500;
        }
        else if (new_speed == rdpa_speed_5g)
        {
            epon_counter_cfg.epon_line_rate = 0;
            pause_time_quanta = ((512<<DIRECT_FLOW_PAUSE_TIME_QUANTA_SHIFT_FACTOR)+2500)/5000;
        }
        else /* rdpa_speed_10g */
        {
            epon_counter_cfg.epon_line_rate = 1;
            pause_time_quanta = ((512<<DIRECT_FLOW_PAUSE_TIME_QUANTA_SHIFT_FACTOR)+5000)/10000;
        }

        ag_drv_qm_epon_overhead_ctrl_set(&epon_counter_cfg);

        RDD_PAUSE_QUANTA_ENTRY_TIME_UNIT_WRITE_G(pause_time_quanta, RDD_DIRECT_FLOW_PAUSE_QUANTA_ADDRESS_ARR, 0);
        RDD_PAUSE_QUANTA_ENTRY_IGNORE_WRITE_G(0, RDD_DIRECT_FLOW_PAUSE_QUANTA_ADDRESS_ARR, 0);
#endif
    }

    port->speed = new_speed;
    return 0;
}

static int bond_link_update_lookup_port(struct bdmf_object *bond_obj, struct bdmf_object *link_obj)
{
    port_drv_priv_t *link_port = (port_drv_priv_t *)bdmf_obj_data(link_obj);
    bdmf_link_handle link;
    rdd_vport_id_t min_vport_id = PROJ_DEFS_NUMBER_OF_VPORTS; /* Start with the maximum */
    rdd_vport_id_t ingress_port;
    uint8_t xx_lookup_port;

    /* Go over all linked objects to find the lowest vport value to be the port registered in the flow */
    if (PORT_OBJECT_VPORT_GET(link_port) < min_vport_id)
        min_vport_id = PORT_OBJECT_VPORT_GET(link_port);

    link = bdmf_get_next_us_link(bond_obj, NULL);
    while (link)
    {
        struct bdmf_object *local_link_mo = bdmf_us_link_to_object(link);
        port_drv_priv_t *local_link_port = (port_drv_priv_t *)bdmf_obj_data(local_link_mo);

        if (PORT_OBJECT_VPORT_GET(local_link_port) < min_vport_id)
            min_vport_id = PORT_OBJECT_VPORT_GET(local_link_port);

        link = bdmf_get_next_us_link(bond_obj, link);
    }

    /* Set the lowest rdpa_if/Bridge_port value as lookup port */
    xx_lookup_port = (uint8_t)min_vport_id;

    ingress_port = PORT_OBJECT_VPORT_GET(link_port);

    rdd_ag_processing_vport_to_lookup_port_mapping_table_set(ingress_port, xx_lookup_port);

    link = bdmf_get_next_us_link(bond_obj, NULL);
    while (link)
    {
        struct bdmf_object *local_link_mo = bdmf_us_link_to_object(link);
        port_drv_priv_t *local_link_port = (port_drv_priv_t *)bdmf_obj_data(local_link_mo);
        ingress_port = PORT_OBJECT_VPORT_GET(local_link_port);
        rdd_ag_processing_vport_to_lookup_port_mapping_table_set(ingress_port, xx_lookup_port);
        link = bdmf_get_next_us_link(bond_obj, link);
    }
    return 0;
}

static int bond_unlink_update_lookup_port(struct bdmf_object *bond_obj, struct bdmf_object *link_obj)
{
    port_drv_priv_t *link_port = (port_drv_priv_t *)bdmf_obj_data(link_obj);
    bdmf_link_handle link;
    rdd_vport_id_t min_vport_id = PROJ_DEFS_NUMBER_OF_VPORTS; /* Start with the maximum */
    rdd_vport_id_t ingress_port;
    uint8_t xx_lookup_port;

    /* Go over all linked objects to find the lowest vport value
     * DO NOT include the object to be removed but restore its lookup port */
    ingress_port = PORT_OBJECT_VPORT_GET(link_port);
    rdd_lookup_ports_mapping_table_restore(ingress_port);

    link = bdmf_get_next_us_link(bond_obj, NULL);
    while (link)
    {
        struct bdmf_object *local_link_mo = bdmf_us_link_to_object(link);
        port_drv_priv_t *local_link_port = (port_drv_priv_t *)bdmf_obj_data(local_link_mo);
        if (link_obj != local_link_mo && /* Skip the node to be removed */
            PORT_OBJECT_VPORT_GET(local_link_port) < min_vport_id)
        {
            min_vport_id = local_link_port->index;
        }

        link = bdmf_get_next_us_link(bond_obj, link);
    }

    /* if no port left to update, exit */
    if (min_vport_id == PROJ_DEFS_NUMBER_OF_VPORTS)
        return 0;

    /* Set the lowest rdpa_if/Bridge_port value as lookup port */
    xx_lookup_port = (uint8_t)min_vport_id;

    /* Go over all linked objects to set/update the lookup port */
    link = bdmf_get_next_us_link(bond_obj, NULL);
    while (link)
    {
        struct bdmf_object *local_link_mo = bdmf_us_link_to_object(link);
        port_drv_priv_t *local_link_port = (port_drv_priv_t *)bdmf_obj_data(local_link_mo);
        if (link_obj != local_link_mo) /* Skip the node to be removed */
        {
            ingress_port = PORT_OBJECT_VPORT_GET(local_link_port);
            rdd_ag_processing_vport_to_lookup_port_mapping_table_set(ingress_port, xx_lookup_port);
        }

        link = bdmf_get_next_us_link(bond_obj, link);
    }
    return 0;
}

static int is_bonding_lan_wan_port(struct bdmf_object *bond_obj, struct bdmf_object *link_obj, int *switch_port)
{
    /* Below logic is to find if this group is bonding LAN & WAN ports together
       In general, only LAN or only WAN ports should be bonded together. */
    port_drv_priv_t *link_port = (port_drv_priv_t *)bdmf_obj_data(link_obj);
    bdmf_link_handle link;
    int is_wan = 0;
    int is_lan = 0;

    if (PORT_IS_WAN(link_port))
        is_wan = 1;
    else if (PORT_IS_EMAC(link_port) || PORT_IS_SF2_EMAC(link_port))
    {
        is_lan = 1;
    }

    /* Go over all upstream links */
    link = bdmf_get_next_us_link(bond_obj, NULL);

    while (link)
    {
        struct bdmf_object *local_link_mo = bdmf_us_link_to_object(link);
        port_drv_priv_t *local_link_port = (port_drv_priv_t *)bdmf_obj_data(local_link_mo);

        if (is_lan && PORT_IS_WAN(local_link_port))
        {
            is_wan = 1;
            break;
        }
        else if (is_wan &&
                 ((PORT_IS_EMAC(local_link_port) ||
                   PORT_IS_SF2_EMAC(local_link_port)) &&
                  !PORT_IS_WAN(local_link_port)))
        {
            is_lan = 1;
            break;
        }

        link = bdmf_get_next_us_link(bond_obj, link);
    }
    return is_lan & is_wan;
}

static int bond_link_port(struct bdmf_object *bond_obj, struct bdmf_object *link_obj)
{
    /* NOTE : When this function is called, the bonding object is not modified yet,
       i.e. the object to be added is NOT linked with bonding object */
    int err = 0;
    int switch_port = -1;
    if (is_bonding_lan_wan_port(bond_obj, link_obj, &switch_port))
    {
        return BDMF_ERR_NOT_SUPPORTED;
    }

    if (!err)
        err = bond_link_update_lookup_port(bond_obj, link_obj);

    return err;
}
static int bond_unlink_port(struct bdmf_object *bond_obj, struct bdmf_object *link_obj)
{
    /* NOTE : When this function is called, the bonding object is not modified yet,
       i.e. the object to be removed is still linked with bonding object */
    int err = 0;
    int switch_port = -1;
    if (is_bonding_lan_wan_port(bond_obj, link_obj, &switch_port))
    {
        return BDMF_ERR_NOT_SUPPORTED;
    }

    if (!err)
        err = bond_unlink_update_lookup_port(bond_obj, link_obj);

    return err;
}

/** Called when switch port is linked to lag port
    or bond ports is linked to any port */
static int port_attr_link_port(struct bdmf_object *sw_obj, struct bdmf_object *lag_obj,
    const char *link_attrs)
{
    port_drv_priv_t *sw_port = (port_drv_priv_t *)bdmf_obj_data(sw_obj);

    if (sw_port->type == rdpa_port_bond)
    {
        return bond_link_port(sw_obj, lag_obj);
    }

    /* linking of port to bridge or qos mapper is done in their link function */
    if (sw_obj->drv != rdpa_port_drv() || lag_obj->drv != rdpa_port_drv())
        return 0;

    if (rdpa_is_ext_switch_mode(sw_port->type))
        BDMF_TRACE_RET_OBJ(BDMF_ERR_PARM, sw_obj, "Error: lag and external switch can't work together\n");

    return 0;
}

/** Called when switch port is unlinked from lag port
    or bond ports is unlinked from any port */
static void port_attr_unlink_port(struct bdmf_object *sw_obj, struct bdmf_object *lag_obj)
{
    port_drv_priv_t *sw_port = (port_drv_priv_t *)bdmf_obj_data(sw_obj);

    if (sw_port->type == rdpa_port_bond)
    {
        bond_unlink_port(sw_obj, lag_obj);
        return;
    }

    /* unlinking of port to bridge or qos mapper is done in their link function */
    if (sw_obj->drv != rdpa_port_drv() || lag_obj->drv != rdpa_port_drv())
        return;
}

static int port_attr_ingress_filter_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    return ingress_filter_ctrl_cfg_read(port->ingress_filters, index, val);
}

static int port_attr_cpu_meter_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_index *meter_idx = val;

    if (!cpu_meter_is_configured(port->cpu_meter[index]))
        return BDMF_ERR_NOENT;

    *meter_idx = port->cpu_meter[index];
    return BDMF_ERR_OK;
}

static int port_attr_cpu_meter_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_index meter_idx = val ? *(bdmf_index *)val : BDMF_INDEX_UNASSIGNED;
    bdmf_error_t rc;

    if (meter_idx != BDMF_INDEX_UNASSIGNED)
    {
        if (!cpu_meter_is_configured(meter_idx))
        {
            BDMF_TRACE_RET_OBJ(BDMF_ERR_NOENT, mo,
                "CPU meter %ld is not configured\n", meter_idx);
        }
    }

    rc = port_attr_cpu_meter_write_ex(mo, index, meter_idx);
    if (rc)
    {
        BDMF_TRACE_RET_OBJ(rc, mo,
            "Can't provision per-port CPU meter %ld\n", meter_idx);
    }
    port->cpu_meter[index] = meter_idx;

    return 0;
}

static int port_attr_ingress_filter_get_next(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index *index)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    return ingress_filter_ctrl_cfg_get_next(port->ingress_filters, index);
}

/* port_dp aggregate type */
struct bdmf_aggr_type port_dp_type =
{
    .name = "port_dp", .struct_name = "rdpa_port_dp_cfg_t",
    .help = "Data path port configuration",
    .size = sizeof(rdpa_port_dp_cfg_t),
    .fields = (struct bdmf_attr[])
    {
        {
            .name = "min_packet_size",
            .help = "Minimum packet size",
            .type = bdmf_attr_number,
            .size = sizeof(uint8_t),
            .offset = offsetof(rdpa_port_dp_cfg_t, min_packet_size)
        },
        {
            .name = "skip_mcast_whitelist_lkp",
            .help = "Skip MCAST whitelist lookup (READ ONLY)",
            .type = bdmf_attr_boolean,
            .size = sizeof(bdmf_boolean),
            .offset = offsetof(rdpa_port_dp_cfg_t, skip_mcast_whitelist_lkp),
            .flags = BDMF_ATTR_READ
        },
        {
            .name = "dos_attack_drop_disable",
            .help = "disable DOS attack packet drop",
            .type = bdmf_attr_boolean,
            .size = sizeof(bdmf_boolean),
            .offset = offsetof(rdpa_port_dp_cfg_t, dos_attack_drop_disable)
        },
        {
            .name = "prop_tag_enable",
            .help = "enable proprietary tag",
            .type = bdmf_attr_boolean,
            .size = sizeof(bdmf_boolean),
            .offset = offsetof(rdpa_port_dp_cfg_t, prop_tag_enable)
        },
        {
            .name = "bbh_rx_crc_omit_disable",
            .help = "Disable ommit of CRC from BBH RX",
            .type = bdmf_attr_boolean,
            .size = sizeof(bdmf_boolean),
            .offset = offsetof(rdpa_port_dp_cfg_t, bbh_rx_crc_omit_disable)
        },
#ifdef CONFIG_RNR_RSS
        {
            .name = "rss_enable",
            .help = "enable receive side scaling (RSS)",
            .type = bdmf_attr_boolean,
            .size = sizeof(bdmf_boolean),
            .offset = offsetof(rdpa_port_dp_cfg_t, rss_enable)
        },
#endif
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(port_dp_type);

/* port_tm aggregate type */
struct bdmf_aggr_type port_tm_type =
{
    .name = "port_tm", .struct_name = "rdpa_port_tm_cfg_t",
    .help = "Port TM configuration",
    .size = sizeof(rdpa_port_tm_cfg_t),
    .fields = (struct bdmf_attr[])
    {
        {
            .name = "egress_tm",
            .help = "Egress scheduler",
            .type = bdmf_attr_object,
            .ts.ref_type_name = "egress_tm",
            .size = sizeof(bdmf_object_handle),
            .offset = offsetof(rdpa_port_tm_cfg_t, sched),
        },
        {
            .name = "discard_prty",
            .help = "Ingress QOS priority",
            .type = bdmf_attr_enum, .ts.enum_table = &rdpa_disc_prty_enum_table,
            .size = sizeof(rdpa_discard_prty),
            .offset = offsetof(rdpa_port_tm_cfg_t, discard_prty),
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(port_tm_type);

/* port_stat aggregate type */
struct bdmf_aggr_type port_stat_type =
{
    .name = "port_stat",
    .struct_name = "rdpa_port_stat_t",
    .help = "Port statistics",
    .extra_flags = BDMF_ATTR_UNSIGNED,
    .size = sizeof(rdpa_port_stat_t),
    .fields = (struct bdmf_attr[])
    {
        {
            .name = "rx_valid_pkt",
            .help = "Received valid packets",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_stat_t, rx_valid_pkt)
        },
        {
            .name = "rx_crc_error_pkt",
            .help = "Received CRC error packets",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_stat_t, rx_crc_error_pkt)
        },
        {
            .name = "rx_discard_1",
            .help = "RX discard 1",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_stat_t, rx_discard_1)
        },
        {
            .name = "rx_discard_2",
            .help = "RX discard 2",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_stat_t, rx_discard_2)
        },
        {
            .name = "bbh_drop_1",
            .help = "BBH drop 1",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_stat_t, bbh_drop_1)
        },
        {
            .name = "bbh_drop_2",
            .help = "BBH drop 2",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_stat_t, bbh_drop_2)
        },
        {
            .name = "bbh_drop_3",
            .help = "BBH drop 3",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_stat_t, bbh_drop_3)
        },
        {
            .name = "rx_discard_max_length",
            .help = "Oversize packets discard",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_stat_t, rx_discard_max_length)
        },
        {
            .name = "rx_discard_min_length",
            .help = "Undersize packets discard",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_stat_t, rx_discard_min_length)
        },
        {
            .name = "tx_valid_pkt",
            .help = "Valid transmitted packets",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_stat_t, tx_valid_pkt)
        },
        {
            .name = "tx_discard",
            .help = "TX packets discarded (TX FIFO full or tx error)",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_stat_t, tx_discard)
        },
        {
            .name = "discard_pkt",
            .help = "Filtered discard packets",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_stat_t, discard_pkt)
        },
        {
            .name = "rx_bytes",
            .help = "Received valid bytes",
            .size = sizeof(uint64_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_stat_t, rx_valid_bytes)
        },
        {
            .name = "tx_bytes",
            .help = "Sent valid bytes",
            .size = sizeof(uint64_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_stat_t, tx_valid_bytes)
        },
        {
            .name = "rx_frag_discard",
            .help = "FTTdp only: G.9991 rx fragment reassembly drop counter",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_stat_t, rx_frag_discard)
        },
        {
            .name = "tx_ecn_pkt",
            .help = "ECN remarked packet counter",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_stat_t, tx_ecn_pkt)
        },
        {
            .name = "tx_ecn_bytes",
            .help = "ECN remarked bytes counter",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_stat_t, tx_ecn_bytes)
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(port_stat_type);

/* port_debug_stat aggregate type */
struct bdmf_aggr_type port_debug_stat_type =
{
    .name = "port_debug_stat",
    .struct_name = "rdpa_port_debug_stat_t",
    .help = "Port debug statistics",
    .extra_flags = BDMF_ATTR_UNSIGNED,
    .size = sizeof(rdpa_port_debug_stat_t),
    .fields = (struct bdmf_attr[])
    {
        {
            .name = "bbh_rx_crc_err_ploam_drop",
            .help = "PLOAMs drops due to CRC error",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_debug_stat_t, bbh_rx_crc_err_ploam_drop)
        },
        {
            .name = "bbh_rx_third_flow_drop",
            .help = "Drop due to third flow error",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_debug_stat_t, bbh_rx_third_flow_drop)
        },
        {
            .name = "bbh_rx_sop_after_sop_drop",
            .help = "SOP received after SOP drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_debug_stat_t, bbh_rx_sop_after_sop_drop)
        },
        {
            .name = "bbh_rx_no_sbpm_bn_ploam_drop",
            .help = "No more buffers in SRAM pool drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_debug_stat_t, bbh_rx_no_sbpm_bn_ploam_drop)
        },
        {
            .name = "bbh_rx_no_sdma_cd_drop",
            .help = "No SDMA/CD drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_debug_stat_t, bbh_rx_no_sdma_cd_drop)
        },
        {
            .name = "bbh_rx_ploam_no_sdma_cd_drop",
            .help = "No SDMA/CD for PLOAM drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_debug_stat_t, bbh_rx_ploam_no_sdma_cd_drop)
        },
        {
            .name = "bbh_rx_ploam_disp_cong_drop",
            .help = "Dispatcher congestion error for PLOAM drop",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_debug_stat_t, bbh_rx_ploam_disp_cong_drop)
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(port_debug_stat_type);

/* port_pkt_size_stat aggregate type */
struct bdmf_aggr_type port_pkt_size_stat_type =
{
    .name = "port_pkt_size_stat",
    .struct_name = "rdpa_port_pkt_size_stat_t",
    .help = "Port RX/TX statistics per packet size",
    .extra_flags = BDMF_ATTR_UNSIGNED,
    .size = sizeof(rdpa_port_pkt_size_stat_t),
    .fields = (struct bdmf_attr[])
    {
        {
            .name = "RxPkts64Octets",
            .help = "64 RX Octets packets number",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_pkt_size_stat_t, rx_pkts_64_octets)
        },
        {
            .name = "RxPkts65to127Octets",
            .help = "65 to 127 RX Octets packets number",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_pkt_size_stat_t, rx_pkts_65to127_octets)
        },
        {
            .name = "RxPkts128to255Octets",
            .help = "128 to 255 RX Octets packets number",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_pkt_size_stat_t, rx_pkts_128to255_octets)
        },
        {
            .name = "RxPkts256to511Octets",
            .help = "256 to 511 RX Octets packets number",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_pkt_size_stat_t, rx_pkts_256to511_octets)
        },
        {
            .name = "RxPkts512to1023Octets",
            .help = "512 to 1023 RX Octets packets number",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_pkt_size_stat_t, rx_pkts_512to1023_octets)
        },
        {
            .name = "RxPkts1024to1522Octets",
            .help = "1024 to 1522 RX Octets packets number",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_pkt_size_stat_t, rx_pkts_1024to1522_octets)
        },
        {
            .name = "RxPkts1523toMTUOctets",
            .help = "11523 to MTU RX Octets packets number",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_pkt_size_stat_t, rx_pkts_1523tomtu_octets)
        },
        {
            .name = "TxPkts64Octets",
            .help = "64 Octets TX packets number",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_pkt_size_stat_t, tx_pkts_64_octets)
        },
        {
            .name = "TxPkts65to127Octets",
            .help = "65 to 127 Octets TX packets number",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_pkt_size_stat_t, tx_pkts_65to127_octets)
        },
        {
            .name = "TxPkts128to255Octets",
            .help = "128 to 255 Octets TX packets number",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_pkt_size_stat_t, tx_pkts_128to255_octets)
        },
        {
            .name = "TxPkts256to511Octets",
            .help = "256 to 511 TX Octets packets number",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_pkt_size_stat_t, tx_pkts_256to511_octets)
        },
        {
            .name = "TxPkts512to1023Octets",
            .help = "512 to 1023 TX Octets packets number",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_pkt_size_stat_t, tx_pkts_512to1023_octets)
        },
        {
            .name = "TxPkts1024to1518Octets",
            .help = "1024 to 1518 Octets TX packets number",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_pkt_size_stat_t, tx_pkts_1024to1518_octets)
        },
        {
            .name = "TxPkts1519toMTUOctets",
            .help = "1519 to MTU Octets TX packets number",
            .size = sizeof(uint32_t),
            .type = bdmf_attr_number,
            .offset = offsetof(rdpa_port_pkt_size_stat_t, tx_pkts_1519tomtu_octets)
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(port_pkt_size_stat_type);

/* port_flow_control aggregate type */
struct bdmf_aggr_type port_flow_control_type =
{
    .name = "port_flow_control",
    .struct_name = "rdpa_port_flow_ctrl_t",
    .help = "Port flow control configuration",
    .extra_flags = BDMF_ATTR_UNSIGNED,
    .size = sizeof(rdpa_port_flow_ctrl_t),
    .fields = (struct bdmf_attr[])
    {
        {
            .name = "rate",
            .help = " limit rate [bits/sec]",
            .type = bdmf_attr_number,
            .size = sizeof(bdmf_rate_t),
            .offset = offsetof(rdpa_port_flow_ctrl_t, rate)
        },
        {
            .name = "burst_size",
            .help = "(MBS) specifies maximal burst size in bytes, Maximal size is 2^24-1.",
            .type = bdmf_attr_number,
            .min_val = 0,
            .size = sizeof(uint32_t),
            .offset = offsetof(rdpa_port_flow_ctrl_t, mbs)
        },
        {
            .name = "fc_thresh",
            .help = "Flow control threshold (FCT) [bytes], value must be smaller than 1/2MBS",
            .type = bdmf_attr_number,
            .min_val = 0,
            .size = sizeof(uint32_t),
            .offset = offsetof(rdpa_port_flow_ctrl_t, threshold)
        },
        {
            .name = "src_address",
            .help = "Flow control mac source address for pause packets",
            .type = bdmf_attr_ether_addr,
            .size = sizeof(bdmf_mac_t),
            .offset = offsetof(rdpa_port_flow_ctrl_t, src_address)
        },
        {
            .name = "ingress_congestion",
            .help = "Flow control enable/disable in case of ingress congestion",
            .type = bdmf_attr_boolean,
            .size = sizeof(bdmf_boolean),
            .offset = offsetof(rdpa_port_flow_ctrl_t, ingress_congestion)
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(port_flow_control_type);

/* port_flow_control aggregate type */
struct bdmf_aggr_type port_ingress_rate_limit_type =
{
    .name = "port_ingress_rate_limit",
    .struct_name = "rdpa_port_ingress_rate_limit_t",
    .help = "Port ingress rate limit configuration",
    .extra_flags = BDMF_ATTR_UNSIGNED,
    .size = sizeof(rdpa_port_ingress_rate_limit_t),
    .fields = (struct bdmf_attr[])
    {
        {   .name = "traffic_types",
            .help = "Flow Control Traffic Types",
            .type = bdmf_attr_enum_mask,
            .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
            .ts.enum_table = &rdpa_rl_traffic_fields_enum_table,
            .size = sizeof(rdpa_ingress_rate_limit_traffic),
            .offset = offsetof(rdpa_port_ingress_rate_limit_t , traffic_types),
        },
        {
            .name = "policer",
            .help = " referenced policer for ingress rate limit values",
            .type = bdmf_attr_object,
            .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
            .size = sizeof(bdmf_object_handle),
            .offset = offsetof(rdpa_port_ingress_rate_limit_t, policer)
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(port_ingress_rate_limit_type);

/* port_mirror_cfg aggregate type */
struct bdmf_aggr_type port_mirror_cfg_type =
{
    .name = "port_mirror_cfg",
    .struct_name = "rdpa_port_mirror_cfg_t",
    .help = "Port mirroring configuration",
    .size = sizeof(rdpa_port_mirror_cfg_t),
    .fields = (struct bdmf_attr[])
    {
        {
            .name = "rx_dst_port",
            .help = "RX destination port mirroring",
            .type = bdmf_attr_object,
            .size = sizeof(bdmf_object_handle),
            .offset = offsetof(rdpa_port_mirror_cfg_t, rx_dst_port)
        },
        {
            .name = "tx_dst_port",
            .help = "TX destination port mirroring",
            .type = bdmf_attr_object,
            .size = sizeof(bdmf_object_handle),
            .offset = offsetof(rdpa_port_mirror_cfg_t, tx_dst_port)
        },
        {
            .name = "rx_truncate_size",
            .help = "RX destination port mirroring packet truncate size",
            .type = bdmf_attr_number,
            .size = sizeof(uint16_t),
#ifdef CONFIG_MIRROR_MAX_PKT_SIZE
            .max_val = 2048,
#else
            .max_val = 0,
#endif
            .min_val = 0,
            .disable_val = 0,
            .offset = offsetof(rdpa_port_mirror_cfg_t, rx_truncate_size)
        },
        {
            .name = "tx_truncate_size",
            .help = "TX destination port mirroring packet truncate size",
            .type = bdmf_attr_number,
            .size = sizeof(uint16_t),
#ifdef CONFIG_MIRROR_MAX_PKT_SIZE
            .max_val = 2048,
#else
            .max_val = 0,
#endif
            .disable_val = 0,
            .offset = offsetof(rdpa_port_mirror_cfg_t, tx_truncate_size)
        },
        {
            .name = "ctrl_mirr_disable",
            .help = "Disable mirroring of GPON/EPON control packets",
            .type = bdmf_attr_boolean,
            .size = sizeof(uint32_t),
            .offset = offsetof(rdpa_port_mirror_cfg_t, is_cntrl_disable)
        },
        {
            .name = "rx_gem",
            .help = "Specific GEM flow to mirror on WAN GPON/XGPON ports (-1 = all)",
            .type = bdmf_attr_number,
            .size = sizeof(int16_t),
            .min_val = -1,
            .max_val = RDPA_MAX_GEM_FLOW - 1,
            .disable_val = -1,
            .flags = BDMF_ATTR_HAS_DISABLE,
            .offset = offsetof(rdpa_port_mirror_cfg_t, rx_gem)
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(port_mirror_cfg_type);

/* port_bufmng_cfg aggregate type */
struct bdmf_aggr_type port_bufmng_cfg_type =
{
    .name = "port_bufmng_cfg",
    .struct_name = "rdpa_port_bufmng_cfg_t",
    .help = "Port buffer manager configuration",
    .size = sizeof(rdpa_port_bufmng_cfg_t),
    .fields = (struct bdmf_attr[])
    {
        {
            .name = "high_prio_tokens_rsv",
            .help = "FPM tokens reserved for high priority packets",
            .type = bdmf_attr_number,
            .size = sizeof(uint32_t),
            .offset = offsetof(rdpa_port_bufmng_cfg_t, high_prio_tokens_rsv)
        },
        {
            .name = "norm_prio_tokens_rsv",
            .help = "FPM tokens reserved for normal priority packets",
            .type = bdmf_attr_number,
            .size = sizeof(uint32_t),
            .offset = offsetof(rdpa_port_bufmng_cfg_t, norm_prio_tokens_rsv)
        },
        {
            .name = "norm_prio_tokens_max",
            .help = "Max FPM tokens for normal priority packets (0=unlimited)",
            .type = bdmf_attr_number,
            .size = sizeof(uint32_t),
            .offset = offsetof(rdpa_port_bufmng_cfg_t, norm_prio_tokens_max)
        },
        {
            .name = "high_prio_tokens_max",
            .help = "Max FPM tokens for high priority packets (0=unlimited)",
            .type = bdmf_attr_number,
            .size = sizeof(uint32_t),
            .offset = offsetof(rdpa_port_bufmng_cfg_t, high_prio_tokens_max)
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(port_bufmng_cfg_type);

/* 'rdpa_loopback type': Enumeration table */
static const bdmf_attr_enum_table_t rdpa_lb_type_enum_table =
{
    .type_name = "rdpa_lb_type_enum_table",
    .help = "Loopback type",
    .values =
    {
        { "none", rdpa_loopback_type_none },
        { "fw", rdpa_loopback_type_fw },
        { "mac", rdpa_loopback_type_mac },
        { "phy", rdpa_loopback_type_phy },
        { NULL, 0 }
    }
};

/* 'rdpa_loopback operation': Enumeration table */
static const bdmf_attr_enum_table_t rdpa_lb_operation_enum_table =
{
    .type_name = "rdpa_lb_operation_enum_table",
    .help = "Loopback operation",
    .values =
    {
        { "none", rdpa_loopback_op_none },
        { "local", rdpa_loopback_op_local },
        { "remote", rdpa_loopback_op_remote },
        { NULL, 0 }
    }
};

/* 'port_loopback_type' */
struct bdmf_aggr_type port_loopback_conf =
{
    .name = "port_loopback_conf",
    .struct_name = "rdpa_port_loopback_t",
    .help = "Port loopback configuration",
    .size = sizeof(rdpa_port_loopback_t),
    .fields = (struct bdmf_attr[])
    {
        {
            .name = "type",
            .help = "Loopback type",
            .type = bdmf_attr_enum,
            .ts.enum_table = &rdpa_lb_type_enum_table,
            .size = sizeof(rdpa_loopback_type),
            .offset = offsetof(rdpa_port_loopback_t, type)
        },
        {
            .name = "op",
            .help = "Operation",
            .type = bdmf_attr_enum,
            .ts.enum_table = &rdpa_lb_operation_enum_table,
            .size = sizeof(rdpa_loopback_op),
            .offset = offsetof(rdpa_port_loopback_t, op)
        },
        {
            .name = "wan_flow",
            .help = "GEM/LLID for WAN-WAN loopback",
            .type = bdmf_attr_number,
            .size = sizeof(int32_t),
            .offset = offsetof(rdpa_port_loopback_t, wan_flow)
        },
        {
            .name = "queue",
            .help = "Queue id for firmware loopback",
            .type = bdmf_attr_number,
            .size = sizeof(int32_t),
            .offset = offsetof(rdpa_port_loopback_t, queue)
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(port_loopback_conf);

static int is_cfg_visible(struct bdmf_object *mo, struct bdmf_attr *ad, const void *val,
        struct bdmf_aggr_type *aggr, struct bdmf_attr *field)
{
    if (!strcmp(field->name, "sal") || !strcmp(field->name, "dal"))
        return 0;
    else
        return 1;
}

/* Get the primary egress TM associated with a port */
int rdpa_port_get_egress_tm(struct bdmf_object *port_egress_obj, uint8_t wan_flow, bdmf_object_handle *p_egress_tm_obj)
{
    port_drv_priv_t *port;

    *p_egress_tm_obj = NULL;

    if (port_egress_obj == NULL)
        return BDMF_ERR_PARM;

    port = (port_drv_priv_t *)bdmf_obj_data(port_egress_obj);

    if (PORT_IS_EMAC(port) || PORT_IS_EPON_AE(port) ||
        (PORT_IS_PON(port) && (rdpa_is_car_mode())))
    {
        /* Port --> primary Egress TM */
        *p_egress_tm_obj =  port->tm_cfg.sched;
    }
#if defined(CONFIG_BCM_TCONT)
    else if (PORT_IS_GPON(port))
    {
        int tcont_id, gem, rc;

        /* GEM --> TCONT --> primary Egress TM */

        gem = wan_flow;
        rc = rdpa_gem_flow_id_to_tcont_id(gem, &tcont_id);
        if (rc)
            return rc;

        rc = __rdpa_tcont_id_get_egress_tm(tcont_id, p_egress_tm_obj);
        if (rc)
            return rc;
    }
#endif
#if defined(EPON)
    else if (PORT_IS_EPON(port))
    {
        int llid_id, rc;

        /* LLID --> primary Egress TM */

        llid_id = wan_flow;
        rc = rdpa_llid_id_get_egress_tm(llid_id, p_egress_tm_obj);
        if (rc)
            return rc;
    }
#endif
    else
    {
        /* Unhandled case */
        return BDMF_ERR_PARM;
    }

    return BDMF_ERR_OK;
}

/* Get the queue_id associated with a port. On ports with tconts/llids search the scope of the gem/llid (wan_flow).
 * The result can reside on a subsidiary egress TM, which is hence also supplied as an output.
 */
int rdpa_port_find_queue_id(struct bdmf_object *port_egress_obj, int wan_flow, uint32_t queue_id, bdmf_object_handle *out_egress_tm, uint8_t *out_index)
{
    bdmf_object_handle egress_tm_obj;
    int rc;

    *out_egress_tm = NULL;
    *out_index = 0;

    /* Port --> primary Egress TM */
    rc = rdpa_port_get_egress_tm(port_egress_obj, wan_flow, &egress_tm_obj);
    if (rc)
        return rc;

    /* primary Egress TM --> actual Egress TM + queue index */
    return rdpa_egress_tm_find_queue_id(egress_tm_obj, queue_id, out_egress_tm, out_index);
}

int rdpa_port_get_hw_queue_info(bdmf_object_handle port_egress_obj, uint8_t wan_flow, uint16_t queue_id, uint8_t is_service_queue,
                                bdmf_object_handle *p_egress_tm_obj, uint8_t *queue_index, uint16_t *hw_queue_id)
{
    port_drv_priv_t *port;
    int rc;

#if !defined(CONFIG_CRDP) /* comment out until support is enabled */
    if (is_service_queue)
    {
        int sched_id, channel = RDPA_DS_SERVICE_Q_CHANNEL;
        int _hw_queue_id = -1;

        *p_egress_tm_obj = egress_tm_svcq_get();
        *queue_index = egress_tm_svcq_queue_index_get(queue_id);
        rc = _rdpa_egress_tm_dir_channel_queue_to_rdd(rdpa_dir_ds, &channel, queue_id, &sched_id, &_hw_queue_id);
        *hw_queue_id = (uint16_t)_hw_queue_id;
    }
    else
#endif
    {
        if (!port_egress_obj)
        {
            BDMF_TRACE_RET(BDMF_ERR_PARM, "null port object\n");
        }

        port = (port_drv_priv_t *)bdmf_obj_data(port_egress_obj);

        if (PORT_IS_WAN(port))
        {
            rc = rdpa_egress_tm_wan_port_queue_to_rdd(port->type, port->index, wan_flow, queue_id, hw_queue_id);
        }
        else
        {
            rc = rdpa_egress_tm_lan_port_queue_to_rdd(port->type, port->index, queue_id, hw_queue_id);
        }
        if (rc)
        {
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "unable to obtain unique queue identifier for "
                           "port_name %s port_type %d port_index %d wan_flow %d queue_id %d. rc %d\n",
                           port->name, port->type, port->index, wan_flow, queue_id, rc);
        }

        rc = rdpa_port_find_queue_id(port_egress_obj, wan_flow, queue_id, p_egress_tm_obj, queue_index);
        BDMF_TRACE_DBG("Found queue info of port_name %s port_type %d port_index %d wan_flow %d queue_id %d to be hw_queue_id %d\n",
                        port->name, port->type, port->index, wan_flow, queue_id, *hw_queue_id);
    }

    return rc;
}

int rdpa_port_filter_to_reason(bdmf_object_handle port_obj, rdpa_filter filter_id)
{
    int i;
    for (i = 0; i < sizeof(filter_2_reason) / sizeof(filter_2_reason[0]); i++)
    {
        if (filter_2_reason[i].filter_id == filter_id)
            return filter_2_reason[i].reason;
    }
    return -1;
}

/* Object attribute descriptors */
static struct bdmf_attr port_attrs[] =
{
    {
        .name = "name", .help = "Port name", .type = bdmf_attr_string,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG | BDMF_ATTR_KEY | BDMF_ATTR_MANDATORY,
        .size = IFNAMSIZ, .offset = offsetof(port_drv_priv_t, name),
        .write = port_attr_name_write,
    },
    {
        .name = "index", .help = "Port index", .type = bdmf_attr_number,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG | BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED,
        .size = sizeof(uint32_t), .offset = offsetof(port_drv_priv_t, index),
        .write = port_attr_index_write, .val_to_s = port_attr_index_write_val_to_s,
    },
    {
        .name = "is_wan", .help = "Is WAN",
        .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .offset = offsetof(port_drv_priv_t, is_wan),
        .write = port_attr_is_wan_write,
    },
    {
        .name = "type", .help = "port type", .type = bdmf_attr_enum,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG,
        .ts.enum_table = &rdpa_port_type_enum_table, .size = sizeof(bdmf_attr_enum), .offset = offsetof(port_drv_priv_t, type),
        .write = port_attr_type_write,
    },
    {
        .name = "handle", .help = "enet handle", .type = bdmf_attr_number,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG | BDMF_ATTR_HEX_FORMAT  | BDMF_ATTR_UNSIGNED,
        .size = sizeof(net_device_handle_t), .offset = offsetof(port_drv_priv_t, handle),
    },
    {
        .name = "speed",
        .help = "Active Ethernet Speed",
        .type = bdmf_attr_enum,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .ts.enum_table = &rdpa_speed_type_enum_table,
        .size = sizeof(bdmf_attr_enum),
        .offset = offsetof(port_drv_priv_t, speed),
        .write = port_attr_speed_write,
    },
    {
        .name = "cfg", .help = "Logical port configuration", .type = bdmf_attr_aggregate,
        .ts.aggr_type_name = "port_dp", .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .size = sizeof(rdpa_port_dp_cfg_t), .offset = offsetof(port_drv_priv_t, cfg),
        .write = port_attr_cfg_write, .is_field_visible = is_cfg_visible
    },
    {
        .name = "tm_cfg", .help = "TM configuration", .type = bdmf_attr_aggregate, .ts.aggr_type_name = "port_tm",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .size = sizeof(rdpa_port_tm_cfg_t), .offset = offsetof(port_drv_priv_t, tm_cfg),
        .write = port_attr_tm_cfg_write
    },
    {
        /* This atrribute is not needed for 6888_DPU that works via flow cache rather than PRV.
           port_attr_def_flow_write returns UNSUPPORTED if OPERATION_MODE_PRV is not defined */
        .name = "def_flow",
        .help = "DS default flow classification. Wifi: last default flow will be applied for all wifi ports",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG | BDMF_ATTR_NO_NULLCHECK,
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "classification_result",
        .write = port_attr_def_flow_write, .read = port_attr_def_flow_read
    },
    {
        .name = "stat", .help = "Port statistics", .type = bdmf_attr_aggregate, .ts.aggr_type_name = "port_stat",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_STAT,
        .read = port_attr_stat_read, .write = port_attr_stat_write_ex
    },
    {
        .name = "debug_stat", .help = "Port debug statistics", .type = bdmf_attr_aggregate, .ts.aggr_type_name = "port_debug_stat",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_STAT | BDMF_ATTR_NO_AUTO_GEN,
        .read = port_attr_debug_stat_read_ex, .write = port_attr_debug_stat_write_ex
    },
    {
        .name = "pkt_size_stat", .help = "Port RX/TX statistics per packet size", .type = bdmf_attr_aggregate, .ts.aggr_type_name = "port_pkt_size_stat",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_STAT | BDMF_ATTR_NO_AUTO_GEN,
        .read = port_attr_pkt_size_stat_read_ex, .write = port_attr_pkt_size_stat_write_ex
    },
    {
        .name = "flow_control", .help = "The port flow control", .type = bdmf_attr_aggregate,
        .ts.aggr_type_name = "port_flow_control", .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .size = sizeof(rdpa_port_flow_ctrl_t), .offset = offsetof(port_drv_priv_t, flow_ctrl),
        .write = port_attr_flow_control_write
    },
    {
        .name = "ingress_rate_limit", .help = "Port ingress rate limiting", .type = bdmf_attr_aggregate,
        .ts.aggr_type_name = "port_ingress_rate_limit", .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .size = sizeof(rdpa_port_ingress_rate_limit_t), .offset = offsetof(port_drv_priv_t, ingress_rate_limit),
        .write = port_attr_ingress_rate_limit_write
    },
    {
        .name = "rl_overhead", .help = "Rate limit overhead - will be added to packet len before rate limit",
        .type = bdmf_attr_number, .size = sizeof(int8_t), .max_val = TM_PCK_MODE_OVH_MAX_VAL, .min_val = TM_PCK_MODE_OVH_MIN_VAL,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .offset = offsetof(port_drv_priv_t, rl_overhead),
        .write = port_attr_rl_overhead_write , .read = port_attr_rl_overhead_read
    },
    {
        .name = "mirror_cfg", .help = "Port mirroring configuration", .type = bdmf_attr_aggregate,
        .ts.aggr_type_name = "port_mirror_cfg", .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .size = sizeof(rdpa_port_mirror_cfg_t), .offset = offsetof(port_drv_priv_t, mirror_cfg),
        .write = port_attr_mirror_cfg_write
    },
    {
        .name = "bufmng_cfg", .help = "Port buffer management configuration", .type = bdmf_attr_aggregate,
        .ts.aggr_type_name = "port_bufmng_cfg", .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .size = sizeof(rdpa_port_bufmng_cfg_t), .offset = offsetof(port_drv_priv_t, bufmng_cfg),
        .read = port_attr_bufmng_cfg_read, .write = port_attr_bufmng_cfg_write
    },
    /* loopbacks */
    {
        .name = "loopback", .help = "Port loopbacks", .ts.aggr_type_name = "port_loopback_conf",
        .type = bdmf_attr_aggregate, .size = sizeof(rdpa_port_loopback_t),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .write = port_attr_loopback_write, .read = port_attr_loopback_read
    },
    {
        .name = "max_pkt_size", .help = "Port maximal packet size",
        .type = bdmf_attr_number, .min_val = RDPA_MIN_PKT_SIZE, .size = sizeof(uint32_t),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .write = port_attr_max_pkt_size_write, .read = port_attr_max_pkt_size_read
    },
    {
        .name = "cpu_obj", .help = "CPU object for exception/forwarding-through-cpu packets",
        .type = bdmf_attr_object, .ts.ref_type_name = "cpu", .size = sizeof(bdmf_object_handle),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .offset = offsetof(port_drv_priv_t, cpu_obj),
        .write = port_attr_cpu_obj_write_ex
    },
    {
        .name = "pbit_to_queue", .help = "Handle to linked pbit to queue object",
        .type = bdmf_attr_object, .size = sizeof(bdmf_object_handle),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_CONFIG ,
        .offset = offsetof(port_drv_priv_t, pbit_to_q),
    },
    {
        .name = "cpu_meter", .help = "Index of per-port CPU meter",
        .array_size = rdpa_port_meter_num,
        .index_type = bdmf_attr_enum, .index_ts.enum_table = &rdpa_port_meters_table,
        .type = bdmf_attr_number, .size = sizeof(bdmf_index),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .min_val = BDMF_INDEX_UNASSIGNED, .max_val = RDPA_CPU_MAX_METERS - 1,
        .read = port_attr_cpu_meter_read, .write = port_attr_cpu_meter_write,
    },
    {
        .name = "ingress_filter", .help = "Ingress filter configuration per Port object",
        .array_size = RDPA_FILTER_MAX,
        .index_type = bdmf_attr_enum, .index_ts.enum_table = &rdpa_filter_enum_table,
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "filter_ctrl",
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .read = port_attr_ingress_filter_read, .write = port_attr_ingress_filter_write,
        .get_next = port_attr_ingress_filter_get_next
    },
    {    .name = "enable", .help = "Enable object",
        .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .offset = offsetof(port_drv_priv_t, enable),
        .write = port_attr_enable_write
    },
    {   .name = "is_empty", .help = "check if PORT is empty ",
        .flags = BDMF_ATTR_READ ,
        .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
        .read = port_attr_attr_is_empty_read
    },
    {   .name = "uninit", .help = "Port uninit: disable port and flush port related packets",
        .size = sizeof(bdmf_boolean), .flags = BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG | BDMF_ATTR_NOLOCK,
        .type = bdmf_attr_boolean,
        .write = port_attr_uninit_ex,
    },
    {   .name = "mac", .help = "PORT MAC address ",
        .type = bdmf_attr_ether_addr,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .size = sizeof(bdmf_mac_t),
        .offset = offsetof(port_drv_priv_t, mac),
        .write = port_attr_mac_write
    },
    {
        .name = "pkt_size_stat_en", .help = "Enable debug statistics", .type = bdmf_attr_boolean,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .size = sizeof(bdmf_boolean), .offset = offsetof(port_drv_priv_t, pkt_size_stat_en),
        .write = port_attr_pkt_size_stat_en_write_ex
    },
    { .name = "pbit_to_dp_map", .help = "Pbit to Discard Priority map for Ingress QoS (low/high)",
        .type = bdmf_attr_enum, .ts.enum_table = &rdpa_disc_prty_enum_table,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .array_size = 8,
        .size = sizeof(rdpa_discard_prty), .offset = offsetof(port_drv_priv_t, pbit_to_dp_map),
        .write = port_attr_pbit_to_dp_map_write_ex
    },
    {   .name = "pfc_tx_enable", .help = "reserved", .type = bdmf_attr_boolean,
        .size = sizeof(uint32_t),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE,
        .read = port_attr_pfc_tx_enable_read,
        .write = port_attr_pfc_tx_enable_write
    },
    {   .name = "pfc_tx_timer", .help = "reserved", .type = bdmf_attr_number,
        .size = sizeof(uint32_t),
        .array_size = 8,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE,
        .read = port_attr_pfc_tx_timer_read,
        .write = port_attr_pfc_tx_timer_write
    },
    {
        .name = "natc_tbl_id", .help = "NATC table ID",
        .type = bdmf_attr_number, .size = sizeof(bdmf_index),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_NO_AUTO_GEN,
        .offset = offsetof(port_drv_priv_t, natc_tbl_id),
    },
    {
        .name = "lag_hash_stat", .help = "LAG hash tx bytes statistics",
        .type = bdmf_attr_number, .size = sizeof(uint64_t),
        .array_size = 256,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_STAT,
        .read = port_attr_lag_stat_read,
        .get_next = port_attr_lag_hash_stat_get_next,
    },
    {   .name = "port_destroy_with_pwr_down", .help = "after port destroy, power will be down",
        .size = sizeof(bdmf_boolean), .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .type = bdmf_attr_boolean, .offset = offsetof(port_drv_priv_t, port_destroy_with_pwr_down),
        .write = port_destroy_with_pwr_down_write
    },
    BDMF_ATTR_LAST
};

static int port_drv_init(struct bdmf_type *drv);
static void port_drv_exit(struct bdmf_type *drv);

struct bdmf_type port_drv =
{
    .name = "port",
    .parent = "system",
    .description = "Physical or Virtual Interface",
    .drv_init = port_drv_init,
    .drv_exit = port_drv_exit,
    .pre_init = port_pre_init,
    .post_init = port_post_init,
    .destroy = port_destroy,
    .link_up = port_attr_link_port,
    .unlink_up = port_attr_unlink_port,
    .extra_size = sizeof(port_drv_priv_t),
    .aattr = port_attrs,
    .flags = BDMF_DRV_FLAG_MUXUP | BDMF_DRV_FLAG_MUXDOWN,
    .max_objs = PROJ_DEFS_NUMBER_OF_VPORTS,
};
DECLARE_BDMF_TYPE(rdpa_port, port_drv);

extern int (*f_rdpa_port_filter_to_reason)(bdmf_object_handle port_obj, rdpa_filter filter_id);

#if defined(BDMF_DRIVER_GPL_LAYER) && defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
extern int (*f_rdpa_lag_hash_stat_get)(uint32_t hash_idx, uint64_t *tx_bytes);
#endif

extern int (*f_rdpa_port_get_hw_queue_info)(bdmf_object_handle port_egress_obj, uint8_t wan_flow, uint16_t queue_id, uint8_t is_service_queue,
                                            bdmf_object_handle *p_egress_tm_obj, uint8_t *queue_index, uint16_t *hw_queue_id);

/* Init/exit module. Cater for GPL layer */
static int port_drv_init(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_port_drv = rdpa_port_drv;
    f_rdpa_port_get = rdpa_port_get;
#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
    f_rdpa_lag_hash_stat_get = rdpa_lag_hash_stat_get;
#endif
    f_rdpa_port_get_hw_queue_info = rdpa_port_get_hw_queue_info;
    f_rdpa_port_filter_to_reason = rdpa_port_filter_to_reason;
#endif
    return 0;
}

static void port_drv_exit(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_port_drv = NULL;
    f_rdpa_port_get = NULL;
#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
    f_rdpa_lag_hash_stat_get = NULL;
#endif
    f_rdpa_port_get_hw_queue_info = NULL;
#endif
}

bdmf_boolean rdpa_port_get_by_type(rdpa_port_type port_type)
{
    struct bdmf_object *mo = NULL;
    port_drv_priv_t *port = NULL;
    int i;


    for (i = RDD_VPORT_FIRST; i < PROJ_DEFS_NUMBER_OF_VPORTS; i++)
    {
        if (!port_objects[i])
            continue;
        mo = port_objects[i];
        port = (port_drv_priv_t *)bdmf_obj_data(mo);
        if (port->type == port_type)
            return 1;
    }
    return 0;
}

bdmf_object_handle rdpa_port_get_by_type_and_index(rdpa_port_type port_type, uint32_t index)
{
    struct bdmf_object *mo = NULL;
    port_drv_priv_t *port = NULL;
    int i;


    for (i = RDD_VPORT_FIRST; i < PROJ_DEFS_NUMBER_OF_VPORTS; i++)
    {
        if (!port_objects[i])
            continue;
        mo = port_objects[i];
        port = (port_drv_priv_t *)bdmf_obj_data(mo);
        if (port->type == port_type && port->index == index)
            return mo;
    }
    return NULL;
}

int __rdpa_port_mirror_cfg_get(struct bdmf_object *mo, rdpa_port_mirror_cfg_t *cfg)
{
    port_drv_priv_t *port;

    if (!mo)
        return BDMF_ERR_NOENT;
    port = (port_drv_priv_t *)bdmf_obj_data(mo);
    *cfg = port->mirror_cfg;
    return 0;
}

bdmf_boolean rdpa_is_epon_ae_mode(void)
{
    return rdpa_port_get_by_type(rdpa_port_epon_ae);
}

/*setter and getter for pbit to queue table accociated with the port */
void port_pbit_to_queue_set(struct bdmf_object *port, struct bdmf_object *table)
{
    port_drv_priv_t *port_prv  = (port_drv_priv_t *)bdmf_obj_data(port);
    port_prv->pbit_to_q = table;
}

struct bdmf_object *port_pbit_to_queue_get(struct bdmf_object *port)
{
    port_drv_priv_t *port_prv = (port_drv_priv_t *)bdmf_obj_data(port);
    return port_prv->pbit_to_q;
}

#if defined(CONFIG_RUNNER_GDX_SUPPORT)
bdmf_boolean rdpa_port_is_port_gdx(struct bdmf_object *mo)
{
    port_drv_priv_t *port;

    if (!mo)
        return 0;

    port = (port_drv_priv_t *)bdmf_obj_data(mo);
    if (PORT_OBJECT_VPORT_GET(port) == RDD_GDX_VPORT)
        return 1;
    return 0;
}

bdmf_object_handle rdpa_port_object_gdx_get()
{
    return (bdmf_object_handle)port_objects[RDD_GDX_VPORT];
}
#endif

#if defined(GENERIC_CLASS_EXTRA_LKP)
/* Rules with non-NULL port_ingress_obj: refcount per vport */
static uint32_t generic_class_extra_lkp_ref[PROJ_DEFS_NUMBER_OF_VPORTS];
/* Rules with NULL port_ingress_obj: apply to every port that exists at add/delete time */
static uint32_t generic_class_extra_lkp_global_rules;

static void port_generic_class_extra_lkp_hw_sync_vport(rdd_vport_id_t vport)
{
    struct bdmf_object *mo;
    port_drv_priv_t *port;
    int on;

    if (vport >= PROJ_DEFS_NUMBER_OF_VPORTS)
        return;
    mo = port_objects[vport];
    if (!mo)
        return;
    port = (port_drv_priv_t *)bdmf_obj_data(mo);
    on = (generic_class_extra_lkp_ref[vport] > 0 || generic_class_extra_lkp_global_rules > 0);
    port_generic_class_extra_lkp_set_ex(port, on);
}

static void port_generic_class_extra_lkp_hw_sync_all_ports(void)
{
    int i;

    for (i = RDD_VPORT_FIRST; i < PROJ_DEFS_NUMBER_OF_VPORTS; i++)
        port_generic_class_extra_lkp_hw_sync_vport((rdd_vport_id_t)i);
}

void port_generic_class_extra_lkp_ref_inc(struct bdmf_object *port_ingress_obj)
{
    if (port_ingress_obj)
    {
        port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(port_ingress_obj);
        rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);

        if (vport >= PROJ_DEFS_NUMBER_OF_VPORTS)
        {
            BDMF_TRACE_ERR("generic_class_extra_lkp: invalid vport %u\n", (unsigned)vport);
            return;
        }
        generic_class_extra_lkp_ref[vport]++;
        port_generic_class_extra_lkp_hw_sync_vport(vport);
    }
    else
    {
        generic_class_extra_lkp_global_rules++;
        port_generic_class_extra_lkp_hw_sync_all_ports();
    }
}

void port_generic_class_extra_lkp_ref_dec(struct bdmf_object *port_ingress_obj)
{
    if (port_ingress_obj)
    {
        port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(port_ingress_obj);
        rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);

        if (vport >= PROJ_DEFS_NUMBER_OF_VPORTS)
        {
            BDMF_TRACE_ERR("generic_class_extra_lkp: invalid vport %u\n", (unsigned)vport);
            return;
        }
        if (!generic_class_extra_lkp_ref[vport])
        {
            BDMF_TRACE_ERR("generic_class_extra_lkp: ref underflow vport %u\n", (unsigned)vport);
            return;
        }
        generic_class_extra_lkp_ref[vport]--;
        port_generic_class_extra_lkp_hw_sync_vport(vport);
    }
    else
    {
        if (!generic_class_extra_lkp_global_rules)
        {
            BDMF_TRACE_ERR("generic_class_extra_lkp: global rule underflow\n");
            return;
        }
        generic_class_extra_lkp_global_rules--;
        port_generic_class_extra_lkp_hw_sync_all_ports();
    }
}

void port_generic_class_extra_lkp_on_port_create(struct bdmf_object *mo)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);

    if (vport >= PROJ_DEFS_NUMBER_OF_VPORTS)
        return;

    /* Defensive: new port must not inherit per-port rule count from a recycled vport */
    generic_class_extra_lkp_ref[vport] = 0;
    port_generic_class_extra_lkp_hw_sync_vport(vport);
}

void port_generic_class_extra_lkp_on_port_teardown(struct bdmf_object *mo)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);

    if (vport >= PROJ_DEFS_NUMBER_OF_VPORTS)
        return;

    if (generic_class_extra_lkp_ref[vport])
    {
        BDMF_TRACE_INFO("port vport %u destroyed with generic_class_extra_lkp ref %u "
            "(ingress_class flows using this port should be removed first)\n",
            (unsigned)vport, (unsigned)generic_class_extra_lkp_ref[vport]);
    }
    generic_class_extra_lkp_ref[vport] = 0;
    port_generic_class_extra_lkp_set_ex(port, 0);
}
#endif

bdmf_object_handle rdpa_port_wan_object_get(void)
{
    struct bdmf_object *mo = NULL;
    port_drv_priv_t *port = NULL;
    int i;

    for (i = RDD_VPORT_FIRST; i < PROJ_DEFS_NUMBER_OF_VPORTS; i++)
    {
        if (!port_objects[i])
            continue;
        mo = port_objects[i];
        port = (port_drv_priv_t *)bdmf_obj_data(mo);
        if (PORT_IS_PON(port))
            return port_objects[i];
    }
    return NULL;
}

bdmf_object_handle rdpa_port_epon_object_get(void)
{
    struct bdmf_object *mo = NULL;
    port_drv_priv_t *port = NULL;
    int i;

    for (i = RDD_VPORT_FIRST; i < PROJ_DEFS_NUMBER_OF_VPORTS; i++)
    {
        if (!port_objects[i])
            continue;
        mo = port_objects[i];
        port = (port_drv_priv_t *)bdmf_obj_data(mo);
        if (PORT_IS_EPON(port))
            return port_objects[i];
    }
    return NULL;
}

rdpa_port_type rdpa_vport_to_port_type(rdd_vport_id_t vport)
{
    struct bdmf_object *mo = NULL;
    port_drv_priv_t *port = NULL;

    if (!port_objects[vport])
        return 0;
    mo = port_objects[vport];

    port = (port_drv_priv_t *)bdmf_obj_data(mo);
    return port->type;
}

bdmf_object_handle _port_obj_get_by_vport(rdd_vport_id_t vport)
{
    if (vport >= PROJ_DEFS_NUMBER_OF_VPORTS)
    {
        /* Rate-limited: this is reachable per-packet from the CPU-RX hot path
         * (rdpa_port_handle_get_by_vport() -> rdpa_cpu_rx_params_parse()), so an unbounded
         * printk here could flood the log if a bad vport recurs, e.g. across many packets
         * already queued when it first appears. */
        BDMF_TRACE_ERR_RATELIMITED("invalid vport %u (max %u)\n",
            (unsigned)vport, (unsigned)PROJ_DEFS_NUMBER_OF_VPORTS - 1);
        return NULL;
    }

    /* Can return NULL if port doesnt exist */
    return (bdmf_object_handle)port_objects[vport];
}

/* Race-safe accessor for callers outside a single-threaded/config context, in particular the
 * CPU-RX hot path (rdpa_cpu_rx_params_parse() -> here, for every received packet). Resolves a
 * hardware vport straight to the owning port's netdevice handle, holding port_objects_lock across
 * both the port_objects[] lookup and the read of the port's data, so a concurrent
 * port_post_init()/port_destroy() (e.g. a PON port being torn down or rebuilt during a dynamic
 * WAN mode switch) can never be observed mid-transition: the port is either fully there or not
 * there at all from this function's point of view, never a dangling/partial object.
 * Returns BDMF_ERR_OK and sets *handle on success, or BDMF_ERR_NOENT if there is currently no
 * port for this vport (also covers an out-of-range vport). */
int rdpa_port_handle_get_by_vport(rdd_vport_id_t vport, uint32_t *handle)
{
    bdmf_object_handle port_obj;
    int rc = BDMF_ERR_NOENT;

    bdmf_fastlock_lock(&port_objects_lock);
    port_obj = _port_obj_get_by_vport(vport);
    if (port_obj)
    {
        port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(port_obj);
        *handle = port->handle;
        rc = BDMF_ERR_OK;
    }
    bdmf_fastlock_unlock(&port_objects_lock);

    return rc;
}

char *rdpa_port_dev_name_get(rdd_vport_id_t vport)
{
    bdmf_object_handle port_obj;
    port_drv_priv_t *port;

    if (!port_objects[vport])
        return 0;

    port_obj = port_objects[vport];

    port = (port_drv_priv_t *)bdmf_obj_data(port_obj);
    return port->name;
}

bdmf_boolean rdpa_port_is_wan(rdd_vport_id_t vport)
{
    bdmf_object_handle port_obj;
    port_drv_priv_t *port;

    if (!port_objects[vport])
        return 0;

    port_obj = port_objects[vport];

    port = (port_drv_priv_t *)bdmf_obj_data(port_obj);
    return PORT_IS_WAN(port);
}

/**************************************************
 * rdpa_vport_rx_mirrored - return 1 if port is mirrored
 **************************************************/
bdmf_boolean rdpa_vport_rx_mirrored(rdd_vport_id_t vport)
{
    bdmf_object_handle port_obj;
    port_drv_priv_t *port;
    if (!port_objects[vport])
        return 0;

    port_obj = port_objects[vport];

    port = (port_drv_priv_t *)bdmf_obj_data(port_obj);
    return (port->mirror_cfg.rx_dst_port != NULL);
}

/**
 * vport_is_mirror_target - Check if vport is a mirror target (RX or TX)
 * @vport: Virtual port ID to check
 * @is_rx: True (RX_MIRRORING) to check RX mirroring, false (TX_MIRRORING) for TX
 *
 * Returns: 1 if port is a target of mirroring, 0 otherwise
 */
bdmf_boolean vport_is_mirror_target(rdd_vport_id_t vport, bdmf_boolean is_rx)
{
    bdmf_object_handle port_obj;
    port_drv_priv_t *tmp_port;
    bdmf_object_handle mirror_dst;
    int i;

    if (!port_objects[vport])
        return 0;

    port_obj = port_objects[vport];

    for (i = RDD_VPORT_FIRST; i < PROJ_DEFS_NUMBER_OF_VPORTS; i++)
    {
        if (!port_objects[i] || i == vport)
            continue;

        tmp_port = (port_drv_priv_t *)bdmf_obj_data(port_objects[i]);
        mirror_dst = is_rx ? tmp_port->mirror_cfg.rx_dst_port : tmp_port->mirror_cfg.tx_dst_port;

        if (mirror_dst == port_obj)
            return 1;
    }

    return 0;
}

/********************************************************
 * rdpa_reconfigure_port_rx_mirroring - reconfigure
 *                        rx mirroring again for the port
 * Input: index - port index
 * Output: 0 - succeed
 *        else - error
 ********************************************************/
int rdpa_reconfigure_port_rx_mirroring(rdd_vport_id_t vport)
{
    bdmf_object_handle port_obj;
    port_drv_priv_t *port = NULL;

    port_obj = port_objects[vport];

    port = (port_drv_priv_t *)bdmf_obj_data(port_obj);

    return rdpa_port_reconfig_rx_mirroring_ex(port);
}

/*
 * Internal functions
 */
int _rdpa_port_set_linked_bridge(rdd_vport_id_t index, bdmf_object_handle bridge_obj)
{
#if defined(BCM_PON_XRDP) && !defined(RDP_UFC)
    port_drv_priv_t *port;
    struct bdmf_object *mo;
    int rc;

    mo = port_objects[index];
    port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rc = _rdpa_port_set_linked_bridge_ex(mo, bridge_obj);
    if (!rc)
        port->bridge_obj = bridge_obj;

    return rc;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

/***************************************************************************
 * Functions declared in auto-generated header
 **************************************************************************/

/** Get port object by name
 * \param[in] _index_       Object key
 * \param[out] port_obj     Object handle
 * \return  0=OK or error <0
 */
int rdpa_port_get(const char *_dev_name, bdmf_object_handle *port_obj)
{
    struct bdmf_object *mo;
    port_drv_priv_t *port;
    int i;

    for (i = 0; i < PROJ_DEFS_NUMBER_OF_VPORTS; i++)
    {
        mo = port_objects[i];
        if (!mo)
        {
            continue;
        }
        port = (port_drv_priv_t *)bdmf_obj_data(mo);
        if (!memcmp(port->name, _dev_name, strlen(_dev_name)+1))
        {
            bdmf_get(mo);
            *port_obj = mo;
            return 0;
        }
    }
    return BDMF_ERR_NOENT;
}
