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


#include <bdmf_dev.h>
#include "rdpa_api.h"
#include "rdpa_int.h"
#include "rdd_init.h"
#include "rdpa_rdd_inline.h"
#include "rdpa_egress_tm_inline.h"
#include "rdpa_port_int.h"
#include "rdpa_cpu_ex.h"
#include "rdpa_egress_tm_ex.h"
#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
#include "rdpa_xtm_ex.h"
#endif
#include "rdpa_ingress_class_int.h"
#include "rdd.h"
#include "rdp_drv_bbh_tx.h"
#include "rdp_drv_bbh_rx.h"
#include "rdp_drv_xpm.h"
#include "rdp_drv_rnr.h"
#include "rdp_drv_qm.h"
#include "data_path_init_common.h"
#include "rdp_drv_cnpl.h"
#include "rdp_drv_dis_reor.h"
#include "rdd_data_structures_auto.h"
#include "rdd_runner_proj_defs.h"
#include "rdp_drv_proj_cntr.h"
#include "rdd_scheduling.h"
#include "rdd_common.h"
#include "rdd_mirroring.h"
#include "rdd_cpu_rx.h"
#include "rdd_ag_processing.h"
#include "rdd_ag_cpu_rx.h"
#include "rdpa_filter_ex.h"
#ifdef FLOW_CTRL_SUPPORT
#include "rdp_drv_policer.h"
#if !defined(HW_POLICER_ONLY)
#include "rdd_ag_timer_common.h"
#endif
#endif
#ifdef DCL_SUPPORT
#include "rdp_drv_dcl.h"
#endif

#if defined(SCORE_SUPPORT)
extern bdmf_boolean is_score_qstat_active(void);
#if (CHIP_VER >= RDP_GEN_100)
int configure_tx_mirroring_for_wired_qstat(bdmf_boolean enable);
#endif
#endif

#if defined(BUFMNG_HW_RUNNER_SUPPORT)
/* Convert number of fixed-size buffers to FPM tokens.
 * Scans pools high-to-low to find the smallest pool that fits buf_size_bytes,
 * then multiplies by that pool's token multiplier (no division needed). */
static uint32_t _port_bufs_to_tokens(uint32_t n_bufs, uint32_t buf_size_bytes)
{
    int pool_id;

    for (pool_id = 3; pool_id > 0; pool_id--)
    {
        if (buf_size_bytes <= (uint32_t)drv_xpm_get_buf_size_by_pool(pool_id))
            break;
    }
    return n_bufs * drv_xpm_get_token_num_by_pool(pool_id);
}
#endif

static void _port_cpu_obj_set(port_drv_priv_t *port, struct bdmf_object *cpu_obj);
static void port_rx_exception_cfg(port_drv_priv_t *port, uint32_t flag, bdmf_boolean is_set);

#define BBH_TIMER_MIN (BBH_FREQUENCY / 1000) /* freq * 1ms */

#define FW_LOOPBACK_EN(cfg_ptr) ((cfg_ptr)->op == rdpa_loopback_op_local && (cfg_ptr)->type == rdpa_loopback_type_fw)

#include "rdd_ghost_reporting.h"
extern bdmf_object_handle dhd_helper_obj[RDPA_MAX_DHD_OFFL_RADIOS];
extern dpi_params_t *p_dpi_cfg;

#if !defined(RDP_UFC)
extern rdd_vport_id_t rx_flow_to_vport[RX_FLOW_CONTEXTS_NUMBER];
#endif

#define _OFFSET_(name) offsetof(rdpa_port_stat_t, name) /* find offset of variable in structure rdpa_port_stat_t*/
#define _OFFSET_DBG_(name) offsetof(rdpa_port_debug_stat_t, name) /* find offset of variable in structure rdpa_port_debug_stat_t*/
#define _OFFSET_PKT_SZ_(name) offsetof(rdpa_port_pkt_size_stat_t, name) /* find offset of variable in structure rdpa_port_pkt_size_stat_t*/

#if (CHIP_VER < RDP_GEN_100)

static bdmf_boolean global_mac_addr_idx_is_set[RDPA_PORT_MAX_MAC] = {1, 0, 0, 0, 0, 0, 0, 0}; /* Index 0 is saved to default MAC addr 00:00:00:00:00:00 */

static int read_stat_from_hw(port_drv_priv_t *port, rdd_vport_pm_counters_t *rdd_port_counters,
                             bbh_rx_counters_t *bbh_rx_counters, bbh_tx_counters_t *bbh_tx_counters, bbh_id_e *bbh_id);

extern tm_qtm_ctl_t *egress_tm_qtm_ctl_get(struct bdmf_object *mo, tm_channel_t *channel);

#else
#include "drv_tm_tree.h"
#define TX_MIRRORS_TCONTS_OFFSET 8 /* mirror_port offset of the first TCONT index in the TX mirror */
#endif

/* Mirror queue constants */
#define MIRROR_INVALID_QUEUE (MAX_TX_QUEUES__NUM_OF + 1)
#define MIRROR_QUEUE_IS_VALID(q) ((q) <= MAX_TX_QUEUES__NUM_OF)

static mirroring_cfg_t mirroring_cfg = { .rx_ref_cntr = 0, .tx_ref_cntr = 0,
    .port_mirror_cfg.rx_dst_port = NULL, .port_mirror_cfg.tx_dst_port = NULL,
    .port_mirror_cfg.rx_gem = -1 };

/* Forward declaration for internal helper function */
static int mirror_resolve_dst_queue(port_drv_priv_t *src_port, bdmf_object_handle dst_port_obj, uint16_t *qm_queue);

#if defined(RDP_UFC)
static inline int vport_cfg_entry__from_vport__get(rdd_vport_id_t vport, rdd_vport_cfg_entry_t *vport_cfg_entry_p)
{
    int rc = rdd_ag_processing_vport_cfg_entry_get(vport, vport_cfg_entry_p);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Failed to get vport_cfg_entry for vport=%d\n", vport);

    return rc;
}

static inline int vport_cfg__cntr_id__from_vport__get(rdd_vport_id_t vport, uint32_t *cntr_id_p)
{
    rdd_vport_cfg_entry_t vport_cfg_entry = {};

    int rc = vport_cfg_entry__from_vport__get(vport, &vport_cfg_entry);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Failed to get vport_cfg_entry for vport=%d\n", vport);

    *cntr_id_p = vport_cfg_entry.cntr_id;

    return rc;
}
#endif

#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
extern uint64_t lag_hash_table_g[MAX_LAG_HASH_INDEX];
#endif

#if (CHIP_VER < RDP_GEN_100)

#if defined(BCM_PON_XRDP) && !defined(RDP_UFC)
static int _pbit_to_dp_map_rdd_set(port_drv_priv_t *port);
#endif

#else
static rdpa_egress_tm_agg_ddr_saved_t *tx_mirror_queue_agg_ddr_saved;
static uint32_t tx_mirror_q_prev_refcnt;
#endif

bdmf_boolean is_tx_mirror_active(void)
{
    return (mirroring_cfg.tx_ref_cntr > 0);
}

static inline void mirror_set_dst_vport(rdd_mirroring_cfg_t *rdd_cfg, uint16_t queue,
    bdmf_object_handle dst_port_obj, bdmf_boolean is_rx)
{
    if (MIRROR_QUEUE_IS_VALID(queue))
    {
        port_drv_priv_t *dst_port = (port_drv_priv_t *)bdmf_obj_data(dst_port_obj);
        rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(dst_port);
        
        if (is_rx)
            rdd_cfg->rx_dst_vport = vport;
        else
            rdd_cfg->tx_dst_vport = vport;
    }
}

/*************************************************************************************
 * mirror_configure_rdd_config - Initialize and configure RDD mirroring structure
 * @port: Source port for mirroring
 * @mirror_cfg: Mirror configuration with destination ports
 * @rdd_mirroring_cfg: RDD mirroring config to initialize and configure
 *
 * Initializes default values, sets up port-specific configuration, and resolves
 * destination queues and vports for both RX and TX mirroring.
 * Returns: 0 on success, error code otherwise
 *************************************************************************************/
int mirror_configure_rdd_config(port_drv_priv_t *port, rdpa_port_mirror_cfg_t *mirror_cfg,
    rdd_mirroring_cfg_t *rdd_mirroring_cfg)
{
    int rc;

    /* Initialize with invalid/default values */
    rdd_mirroring_cfg->rx_dst_queue = MIRROR_INVALID_QUEUE;
    rdd_mirroring_cfg->tx_dst_queue = MIRROR_INVALID_QUEUE;
    rdd_mirroring_cfg->rx_dst_vport = 0;
    rdd_mirroring_cfg->tx_dst_vport = 0;
#if defined(RDP_UFC) && defined(CONFIG_BCM_TCONT)
    rdd_mirroring_cfg->rx_gem_en = 0;
    rdd_mirroring_cfg->rx_gem = 0;

    if (mirror_cfg->rx_dst_port && PORT_IS_WAN(port) && PORT_IS_GPON(port) && (mirror_cfg->rx_gem != -1))
    {
        rdd_mirroring_cfg->rx_gem_en = 1;
        rdd_mirroring_cfg->rx_gem = (uint16_t)mirror_cfg->rx_gem;
    }
#endif

#if (CHIP_VER < RDP_GEN_100)/* CRDP-TODO SWBCACPE-71598 */
    /* Configure BBH queue ID for non-WLAN ports */
    if (PORT_IS_WLAN(port))
    {
        rdd_mirroring_cfg->src_tx_bbh_queue_id = (uint32_t)-1;
        rdd_mirroring_cfg->tx_mirror_type = MIRROR_OF_WLAN;
        rdd_mirroring_cfg->wlan_radio_idx = port->index;
    }
    else
    {
#if defined(MULTIPLE_BBH_TX_LAN)
        uint8_t bbh_queue = port_mapping_bbh_queue_get(port->type, port->index);
        rdd_mirroring_cfg->src_tx_bbh_queue_id = rdd_bbh_queue_to_bbh_queue_desc_mapping_get(port->type, port->index, bbh_queue);
        rdd_mirroring_cfg->core_id = port_mapping_tx_runner_core_get(port->type, port->index);
#else
        rdd_mirroring_cfg->src_tx_bbh_queue_id = PORT_OBJECT_BBH_ID_GET(port);
#endif
        rdd_mirroring_cfg->wlan_radio_idx = -1;
        
        /* Determine mirror type based on port type */
        if (PORT_IS_EMAC(port) && !EMAC_ID_IS_AE(port->index))
            rdd_mirroring_cfg->tx_mirror_type = MIRROR_OF_LAN;
        else
            rdd_mirroring_cfg->tx_mirror_type = MIRROR_OF_WAN;
    }
#endif

    /* Resolve RX and TX destination queues */
    rc = mirror_resolve_dst_queue(port, mirror_cfg->rx_dst_port, &rdd_mirroring_cfg->rx_dst_queue);
    if (rc)
        return rc;
    
    rc = mirror_resolve_dst_queue(port, mirror_cfg->tx_dst_port, &rdd_mirroring_cfg->tx_dst_queue);
    if (rc)
        return rc;

    /* Set destination vports if queues are valid */
    mirror_set_dst_vport(rdd_mirroring_cfg, rdd_mirroring_cfg->rx_dst_queue, mirror_cfg->rx_dst_port, 1);
    mirror_set_dst_vport(rdd_mirroring_cfg, rdd_mirroring_cfg->tx_dst_queue, mirror_cfg->tx_dst_port, 0);

#ifdef CONFIG_MIRROR_MAX_PKT_SIZE
    rdd_mirroring_cfg->tx_truncate_size = mirror_cfg->tx_truncate_size;
#endif

    return 0;
}

#if defined(BCM63158)
#define PORT_IS_AE_158(_bb_rx_id) ((_bb_rx_id == BB_ID_RX_10G) || (_bb_rx_id == BB_ID_RX_2P5))
#endif

uint32_t rdpa_port_rx_flow_index_get(rdd_vport_id_t vport, bdmf_boolean is_lan)
{
    uint32_t rx_flow = 0;
    port_drv_priv_t *port;

    if (!port_objects[vport])
        return rdpa_port_type_none;

    port = (port_drv_priv_t *)bdmf_obj_data(port_objects[vport]);

    if (PORT_IS_PON_OR_DSL(port))
        return rx_flow; /* XXX: Should be GEM for GPON? */

#if  CHIP_VER >= RDP_GEN_62
    rx_flow = vport;
#else
    if (PORT_IS_CPU_BOUND(port))
    {
        rx_flow = BB_ID_CPU0 + vport - RDD_CPU0_VPORT;
    }
    else
    {
        if (PORT_IS_SF2_EMAC(port))
            rx_flow = vport;
        else
            rx_flow = port_mapping_bb_rx_id_get(port->type, port->index);
    }
#if defined(BCM63158)
    if (PORT_IS_AE_158(rx_flow))
        is_lan = 0;
#endif

    if (is_lan)
        rx_flow += RDD_NUM_OF_RX_WAN_FLOWS;
#endif

    return rx_flow;
}

#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
static void port_lag_alloc_hash(port_drv_priv_t *port)
{
    int i;
    uint32_t cntr_id;

    /* Init team lag hash counters table for lag object */
    for (i = 0; i < MAX_LAG_HASH_INDEX; i++)
    {
        rdpa_cntr_id_alloc(CNTR_GROUP_LAG_HASH, &cntr_id);
        lag_hash_table_g[cntr_id] = 0;
    }
}

static void port_lag_del_hash(port_drv_priv_t *port)
{
    int i;

    for (i = 0; i < MAX_LAG_HASH_INDEX; i++)
    {
        rdpa_cntr_id_dealloc(CNTR_GROUP_LAG_HASH, NONE_CNTR_SUB_GROUP_ID, i);
        lag_hash_table_g[i] = 0;
    }
}
#endif

#if (CHIP_VER < RDP_GEN_100)

/* this function is mostly used for ETH/CPU ports only.  The only time it's
 * used for PON port is in provision mode.  (Never used for DSL port.) */
static uint32_t rdpa_port_tx_counter_entry_get(port_drv_priv_t *port)
{
#ifdef TM_CORE_LOAD_BALANCING
    rdpa_traffic_dir dir = rdpa_dir_ds;

    if (!PORT_IS_CPU_BOUND(port) && !PORT_IS_BOND(port))
        dir = (rdpa_traffic_dir)port_mapping_tm_index_get(port->type, port->index);

    /* PON and DSL port statistics are from BBH_RX/TX, they don't allocate
     * CNPL counter. The returned value is not going to be used. */
    if (PORT_IS_PON_OR_DSL(port))
       return RDD_TM_FLOW_CNTR_TABLE_SIZE - 1;

    if (dir == rdpa_dir_ds)
        return RDD_TM_FLOW_CNTR_TABLE_SIZE + PORT_OBJECT_VPORT_GET(port);
    else
        return RDD_US_TM_FLOW_CNTR_ETH_OFFSET + PORT_OBJECT_VPORT_GET(port);
#else
    if (PORT_IS_PON_OR_DSL(port))
        return 0;
#if defined(BCM63158)
    else if (PORT_IS_AE_158(port_mapping_bb_rx_id_get(port->type, port->index)))
        return RDD_US_TM_FLOW_CNTR_ETH_OFFSET;
#endif
    return RDD_TM_FLOW_CNTR_TABLE_SIZE + PORT_OBJECT_VPORT_GET(port);
#endif
}


static inline void rdpa_port_clear_octets_counters(rdd_vport_id_t vport)
{
#if defined(BCM_PON_XRDP)
    int i;

    for (i = 0; i < RDD_US_TM_TX_OCTETS_COUNTERS_TABLE_SIZE; i++)
        rdd_ag_us_tm_tx_octets_counters_table_packets_set(i, 0);

    memset(&accumulate_port_pkt_size_stat[vport], 0, sizeof(rdpa_port_pkt_size_stat_t));
#endif
}

#endif

static int port__tx_rx_cntr__alloc(port_drv_priv_t *port)
{
    uint32_t cntr_id;
    int rc = 0;
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);
#if CHIP_VER < RDP_GEN_62
    bdmf_index flow_index = rdpa_port_rx_flow_index_get(vport, !PORT_IS_PON_OR_DSL(port));
    RX_FLOW_ENTRY_STRUCT rx_flow_entry = {};
#endif

#if !defined(RDP_UFC)
#if defined(BCM_PON_XRDP)

    rx_flow_to_vport[flow_index] = vport;

#endif /*if !defined(BCM_DSL_XRDP)*/
#endif /*if !defined(RDP_UFC)*/

    rdpa_cntr_id_alloc(CNTR_GROUP_RX_FLOW, &cntr_id);

#if defined(RDP_UFC)
    rdd_ag_processing_vport_cfg_table_cntr_id_set(vport, cntr_id);
#endif /*if defined(RDP_UFC)*/

#if CHIP_VER < RDP_GEN_62
    rx_flow_entry.flow_dest = FLOW_DEST_ETH_ID;
    rx_flow_entry.virtual_port = vport;

#if !defined(RDP_UFC)
    rx_flow_entry.cntr_id = cntr_id;
    rx_flow_entry.is_lan = !PORT_IS_WAN(port); /* The name of is_lan bit is confusing. The bit is set for
        packets coming from LAN or CPU (WiFi), i.e. is_lan bit means !WAN that is not the same as rdpa_if_is_lan. */
#endif

    rdd_rx_flow_entry_set(flow_index, &rx_flow_entry);

    rdpa_cntr_id_alloc(CNTR_GROUP_TX_FLOW, &cntr_id);
    rdd_tm_flow_cntr_cfg(rdpa_port_tx_counter_entry_get(port), cntr_id);
#endif /*if CHIP_VER < RDP_GEN_62*/
    return rc;
}

#if (CHIP_VER < RDP_GEN_100)

#if CHIP_VER < RDP_GEN_62
static void multi_channel_port__init_rx_flows(rdd_vport_id_t port_index)
{
#if defined(BCM_PON_XRDP) || defined(BCM63158) || defined(BCM6813)
    RX_FLOW_ENTRY_STRUCT rx_flow_entry = {};
    uint32_t i;
#endif

#if defined(BCM_PON_XRDP)
    /* update all rx_flow to vport 0 incase of wan port */

    for (i = 0; i < RDD_NUM_OF_RX_WAN_FLOWS; i++)
    {
        rdd_rx_flow_entry_get(i, &rx_flow_entry);
        rx_flow_entry.virtual_port = RDD_WAN0_VPORT;
#if !defined(RDP_UFC)
        rx_flow_entry.is_lan = 0;
#endif

        rdd_rx_flow_entry_set(i, &rx_flow_entry);
    }
#elif defined(BCM63158) || defined(BCM6813)
    /* for 6813 and 63158 only, set up default virtual port for PON flows */
    for (i = RDD_WAN_FLOW_PON_START; i < RDD_WAN_FLOW_PON_END; i++)
    {
#ifdef BCM63158
        /* skip the following 2 flows */
        if ((i == RDD_WAN_FLOW_AE10_START) ||
            (i == RDD_WAN_FLOW_AE2P5_START))
            continue;
#endif
        rdd_rx_flow_entry_get(i, &rx_flow_entry);
        rx_flow_entry.virtual_port = RDD_PON_WAN_VPORT;
#if !defined(RDP_UFC)
        rx_flow_entry.is_lan = 0;
#endif
        rdd_rx_flow_entry_set(i, &rx_flow_entry);
    }
#endif
}
#endif /*if CHIP_VER < RDP_GEN_62*/

extern rdpa_system_init_cfg_t *sys_init_cfg;

#if defined(CONFIG_CPU_TX_MIRROR)
static int32_t _tx_mirror_to_cpu;
int32_t rdpa_port_get_cpu_tx_mirror_sts(void);

int32_t rdpa_port_get_cpu_tx_mirror_sts(void)
{
    return _tx_mirror_to_cpu;
}

static void _tx_mirror_set_agg_to_wan_queues(port_drv_priv_t *port, tx_mirror_agg_t *mirror_agg)
{
    uint32_t idx, rc = 0;
    qm_q_context q_cfg;

    if (mirror_agg->if_change_agg)
    {
        _tx_mirror_to_cpu = mirror_agg->dont_agg_val;
        for (idx = drv_qm_get_us_start(); idx <= drv_qm_get_us_end(); idx++)
        {
            rc = drv_qm_queue_get_config(idx, &q_cfg);
            q_cfg.aggregation_disable = mirror_agg->dont_agg_val;
            rc = rc ? rc : drv_qm_queue_config(idx, &q_cfg);
        }
        /* TODO if needed: if (PORT_IS_EPON(port) || PORT_IS_EPON_AE(port))
        {
            for (idx = drv_qm_get_us_epon_start(); idx <= drv_qm_get_us_epon_end(); idx++)
            {
                rc = drv_qm_queue_get_config(idx, &q_cfg);
                q_cfg.aggregation_disable = mirror_agg->dont_agg_val;
                rc = rc ? rc : drv_qm_queue_config(idx, &q_cfg);
            }
        }*/
    }
}
#endif

static void _tx_mirror_set_copy_to_ddr(port_drv_priv_t *port, bdmf_boolean force_copy, tx_mirror_agg_t *mirror_agg)
{
    int channel;
    int rc, rdpa_queue;
    uint8_t num_queues, qid;
    qm_q_context queue_cfg = {};
    uint32_t is_epon_wan = 0;
    tm_drv_priv_t *tm = NULL;
#if defined(MULTIPLE_BBH_TX_LAN) || (defined(RDP_UFC) && defined(BCM_DSL_XRDP))
    tm_qtm_ctl_t *qtm_ctl;
    tm_channel_t *egress_tm_channel_first;
#else
     int rc_id;
#endif

    if (!(PORT_IS_EMAC(port)))
    {
#ifdef US_BYPASS_DDR_COPY
        if (PORT_IS_WAN(port))
        {
            for (qid = drv_qm_get_us_start(); qid <= drv_qm_get_us_end(); qid++)
            {
                rc = drv_qm_queue_get_config(qid, &queue_cfg);
                if (rc)
                {
                    BDMF_TRACE_INFO("Failed to get queue %d config for mirroring, err: %d\n", qid, rc);
                    continue;
                }
                
                if (force_copy)
                {
                    /* Force copy to DDR for mirroring */
                    queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_COPY_TO_DDR;
                }
                else
                {
                    /* Restore to WAN profile (bypass DDR) */
                    queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_WAN;
                }
                
                rc = drv_qm_queue_config(qid, &queue_cfg);
                if (rc)
                {
                    BDMF_TRACE_ERR("Failed to configure queue %d for mirroring, err: %d\n", qid, rc);
                }
            }
            return;
        }
#endif
        return; /* operation is needed for EMAC port only */
    }

#if defined(MULTIPLE_BBH_TX_LAN) || (defined(RDP_UFC) && defined(BCM_DSL_XRDP))
    if (port->tm_cfg.sched)
    {
        egress_tm_channel_first = egress_tm_channel_get_first(port->tm_cfg.sched);
        if (egress_tm_channel_first)
        {
            tm = (tm_drv_priv_t *)bdmf_obj_data(port->tm_cfg.sched);
            channel = (int)tm->index;
            qtm_ctl = egress_tm_qtm_ctl_get(port->tm_cfg.sched, egress_tm_channel_first);
            rc = rdpa_egress_tm_num_queues_get(port->tm_cfg.sched, &num_queues);
        }
        else
        {
            rc = BDMF_ERR_INTERNAL;
        }
    }
    else
        rc = BDMF_ERR_NOENT;
#else
    channel = (int)PORT_OBJECT_VPORT_GET(port);
    rc = rdpa_egress_tm_num_queues_get(port->tm_cfg.sched, &num_queues);
#endif

    if (rc)
    {
        BDMF_TRACE_ERR("can't locate tm with port index = %d\n", port->index);
        return;
    }

    if (channel < 0 || channel >= PROJ_DEFS_NUMBER_OF_VPORTS)
    {
        BDMF_TRACE_ERR("invalid channel %d for port = %s\n", channel, rdpa_port_descr(port));
        return;
    }

    if (PORT_IS_EPON(port) || (PORT_IS_EPON_AE(port) && PORT_IS_WAN(port)))
        is_epon_wan = 1;
    else if (port->tm_cfg.sched)
    {
        _rdpa_egress_tm_enable_set(port->tm_cfg.sched, 0, 1); /* disable and flush queues */
        tm = (tm_drv_priv_t *)bdmf_obj_data(port->tm_cfg.sched);
    }
    else
    {
        BDMF_TRACE_ERR("can't find egress_tm for port = %s\n", rdpa_port_descr(port));
        return;
    }

    for (qid = 0; qid < num_queues; qid++)
    {
#if defined(MULTIPLE_BBH_TX_LAN) || (defined(RDP_UFC) && defined(BCM_DSL_XRDP))
        rdpa_queue = tm->queue_cfg[qid].queue_id;
        if (qtm_ctl->hash_entry[qid].rdp_queue_index != -1)
        {
            rdpa_queue =  qtm_ctl->hash_entry[qid].rdp_queue_index;
        }
        else
            continue;
#else
        
        {
            /* TODO fix me, tm is not set if it epon_AE, may be bug*/
            rc = _rdpa_egress_tm_channel_queue_to_rdd(rdpa_dir_ds, channel, tm->queue_cfg[qid].queue_id, &rc_id, &rdpa_queue);

            if (rc)
                continue;
        }
#endif
        if (mirroring_cfg.tx_mirror_copy_to_ddr_prev[channel] == -1)
        {
            rc = drv_qm_queue_get_config(rdpa_queue, &queue_cfg);
            if (rc)
            {
                BDMF_TRACE_ERR("Failed to get drv_qm_queue_get_config qid: %d, err: %d\n", rdpa_queue, rc);
                continue;
            }
#if CHIP_VER < RDP_GEN_62
            mirroring_cfg.tx_mirror_copy_to_ddr_prev[channel] = (int)queue_cfg.copy_to_ddr;
#else
            mirroring_cfg.tx_mirror_copy_to_ddr_prev[channel] = queue_cfg.copy_dec_profile == QM_COPY_DEC_PROFILE_COPY_TO_DDR;
#endif
        }
        if (force_copy)
        {
            force_copy_ddr_on_queue(rdpa_queue, force_copy, is_epon_wan, mirror_agg);
        }
        else /* return previous mirror configuration */
        {
            force_copy_ddr_on_queue(rdpa_queue, mirroring_cfg.tx_mirror_copy_to_ddr_prev[channel], is_epon_wan, mirror_agg);
        }
    }
    if (!force_copy)
        mirroring_cfg.tx_mirror_copy_to_ddr_prev[channel] = -1;
    if (!is_epon_wan && port->tm_cfg.sched)
        _rdpa_egress_tm_enable_set(port->tm_cfg.sched, 1, 0); /* enable queues */
}

#endif



#if (CHIP_VER < RDP_GEN_100)

int port_post_init_ex(struct bdmf_object *mo)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_port_mirror_cfg_t *mirror_cfg = &port->mirror_cfg;
    rdp_bbh_rx_id_t bbh_id = PORT_OBJECT_BBH_ID_GET(port);
    int rc = 0;
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);

    rdd_lookup_ports_mapping_table_set(vport, vport);

#if defined(BCM63158)
    /* Physical port id for external switch */
    if (rdpa_is_ext_switch_mode(port->type))
    {
        rc = rdd_broadcom_switch_ports_mapping_table_config(vport);
        if (rc)
            BDMF_TRACE_RET_OBJ(rc, mo, "rdd_broadcom_switch_ports_mapping_table_config failed\n");
    }
#endif

    /* Configure rx mac flow */
#if CHIP_VER >= RDP_GEN_62
    if (PORT_IS_EMAC(port))
        ag_drv_bbh_rx_mac_flow_set(PORT_OBJECT_BBH_ID_GET(port), vport);
#endif

    if ((PORT_IS_EMAC(port) || PORT_IS_WAN(port)) && bbh_id != BBH_RX_ID_INVALID)
        (void)ag_drv_bbh_rx_general_configuration_crcomitdis_get(bbh_id, &port->cfg.bbh_rx_crc_omit_disable);

    rdd_ag_processing_vport_cfg_table_mcast_whitelist_skip_set(vport, port->cfg.skip_mcast_whitelist_lkp);
#if defined(CONFIG_BCM_RSS)
    rc = rdpa_port_rss_enable_set_ex(port, port->cfg.rss_enable);
    if (rc)
        BDMF_TRACE_RET_OBJ(rc, mo, "Failed to set RSS enable on port %s\n", rdpa_port_descr(port));
#endif

    rc = rdpa_port_ingress_filters_init(mo, port);

      /* Update rx_flow_table or vport_cfg_table entry for the port. */
    if (!PORT_IS_PON_OR_DSL(port))
    {
        /* lan port / GBE port / AE port / CPU (WiFi) port */
        port__tx_rx_cntr__alloc(port);
    }
    else
    {
#if defined(RDP_UFC)
        uint32_t cntr_id;
        rdpa_cntr_id_alloc(CNTR_GROUP_RX_FLOW, &cntr_id);
        rdd_ag_processing_vport_cfg_table_cntr_id_set(vport, cntr_id);
#endif
#if CHIP_VER < RDP_GEN_62
        multi_channel_port__init_rx_flows(vport);
#endif
    }
#if defined(RDP_UFC)
    rdd_ag_processing_vport_cfg_table_bb_rx_id_set(vport, 
            port_mapping_bb_rx_id_get(port->type, port->index));
#endif

#if defined(BCM_PON_XRDP) || defined(BCM6813)
    if (PORT_IS_PON(port))
    {
        rdd_bb_id  bb_dest = 0;
        int i;

#if defined(BCM6813)
        int bbh_queue_wan_start = RDD_US_CHANNEL_OFFSET_TCONT, bbh_queue_wan_end = RDD_US_CHANNEL_OFFSET_TCONT_END + 1;
#else
        int bbh_queue_wan_start = 0, bbh_queue_wan_end = RDD_US_TM_BBH_QUEUE_TABLE_SIZE;
#endif
        if (port->type == rdpa_port_epon)
            bb_dest = BB_ID_TX_PON_ETH_STAT;
        else
            bb_dest = BB_ID_TX_PON_ETH_PD;

        for (i = bbh_queue_wan_start; i < bbh_queue_wan_end; i++)
        {
#if defined(TM_C_CODE)
            BBH_QUEUE_DESCRIPTOR_STRUCT bbh_queue_descriptor = {};
            rdd_bbh_queue_to_bbh_queue_desc_mapping_set(port->type, port->index, i);
            bbh_queue_descriptor.bb_destination = bb_dest;
            rdd_bbh_queue_descriptor_set(TM_PON_DSL_AE, i, &bbh_queue_descriptor);
#else
            RDD_BBH_QUEUE_DESCRIPTOR_BB_DESTINATION_WRITE_G(bb_dest, RDD_US_TM_BBH_QUEUE_TABLE_ADDRESS_ARR, i);
#endif            
        }
    }
#endif

#if defined(TM_C_CODE) && defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    if (PORT_IS_DSL(port))
    {
        rdd_bb_id  bb_dest = BB_ID_TX_DSL;
        int i;
        int bbh_queue_wan_start = RDD_US_CHANNEL_OFFSET_DSL, bbh_queue_wan_end = RDD_US_CHANNEL_OFFSET_DSL_END + 1;

        for (i = bbh_queue_wan_start; i < bbh_queue_wan_end; i++)
        {
            rdd_bbh_queue_to_bbh_queue_desc_mapping_set(port->type, port->index, i);
            RDD_BBH_QUEUE_DESCRIPTOR_BB_DESTINATION_WRITE_G(bb_dest, RDD_US_TM_BBH_QUEUE_TABLE_ADDRESS_ARR, i);
        }
    }
#endif

    if (PORT_IS_EMAC(port))
    {
#if defined(TM_C_CODE)
        uint8_t bbh_queue_rel_index;

        bbh_queue_rel_index = rdd_bbh_queue_to_bbh_queue_desc_mapping_set(port->type, port->index, port_mapping_bbh_queue_get(port->type, port->index));
#if defined(BCM6888) || defined(BCM6837) || defined(BCM68375) || defined(BCM68565) || defined(BCM68565B0)
        if (EMAC_ID_IS_AE(port->index))
        {
            /* handling special case of AE to US core, set all queues to same bb id*/
            int i;
            for (i = 0; i < RDD_US_TM_BBH_QUEUE_TABLE_SIZE; i++)
            {
                RDD_BBH_QUEUE_DESCRIPTOR_BB_DESTINATION_WRITE(port_mapping_bb_tx_id_get(port->type, port->index),
                    (uint8_t *)RDD_US_TM_BBH_QUEUE_TABLE_PTR(port_mapping_tx_runner_core_get(port->type, port->index)) + (i * sizeof(BBH_QUEUE_DESCRIPTOR_STRUCT)));

                /* configure "bbh_qid" */
                RDD_BBH_QUEUE_DESCRIPTOR_HW_BBH_QID_WRITE(port_mapping_bbh_queue_get(port->type, port->index),
                    (uint8_t *)RDD_US_TM_BBH_QUEUE_TABLE_PTR(port_mapping_tx_runner_core_get(port->type, port->index)) + (i * sizeof(BBH_QUEUE_DESCRIPTOR_STRUCT)));

                RDD_BBH_QUEUE_DESCRIPTOR_VPORT_WRITE(port_mapping_vport_get(port->type, port->index),
                    (uint8_t *)RDD_US_TM_BBH_QUEUE_TABLE_PTR(port_mapping_tx_runner_core_get(port->type, port->index)) + (i * sizeof(BBH_QUEUE_DESCRIPTOR_STRUCT)));
            }
        }
        else
#endif
        {
            uint8_t *tm_bbh_queue_table_ptr;

#if defined(TM_CORE_LOAD_BALANCING)
            if ((rdpa_traffic_dir)port_mapping_tm_index_get(port->type, port->index) == rdpa_dir_us)
                tm_bbh_queue_table_ptr = (uint8_t *)RDD_US_TM_BBH_QUEUE_TABLE_PTR(port_mapping_tx_runner_core_get(port->type, port->index));
            else
                tm_bbh_queue_table_ptr = (uint8_t *)RDD_DS_TM_BBH_QUEUE_TABLE_PTR(port_mapping_tx_runner_core_get(port->type, port->index));
#else
            tm_bbh_queue_table_ptr = (uint8_t *)RDD_DS_TM_BBH_QUEUE_TABLE_PTR(port_mapping_tx_runner_core_get(port->type, port->index));
#endif

            RDD_BBH_QUEUE_DESCRIPTOR_BB_DESTINATION_WRITE(port_mapping_bb_tx_id_get(port->type, port->index),
                tm_bbh_queue_table_ptr + (bbh_queue_rel_index*sizeof(BBH_QUEUE_DESCRIPTOR_STRUCT)));

            /* configure "bbh_qid" */
            RDD_BBH_QUEUE_DESCRIPTOR_HW_BBH_QID_WRITE(port_mapping_bbh_queue_get(port->type, port->index),
                tm_bbh_queue_table_ptr + (bbh_queue_rel_index*sizeof(BBH_QUEUE_DESCRIPTOR_STRUCT)));

            RDD_BBH_QUEUE_DESCRIPTOR_VPORT_WRITE(port_mapping_vport_get(port->type, port->index),
                tm_bbh_queue_table_ptr + (bbh_queue_rel_index*sizeof(BBH_QUEUE_DESCRIPTOR_STRUCT)));
        }
#else
        if (port_mapping_tm_index_get(port->type, port->index) == rdpa_dir_us)
        {
            RDD_BBH_QUEUE_DESCRIPTOR_BB_DESTINATION_WRITE_G(port_mapping_bb_tx_id_get(port->type, port->index), RDD_US_TM_BBH_QUEUE_TABLE_ADDRESS_ARR,
                port_mapping_bbh_queue_get(port->type, port->index));
            RDD_BBH_QUEUE_DESCRIPTOR_HW_BBH_QID_WRITE_G(port_mapping_bbh_queue_get(port->type, port->index), RDD_US_TM_BBH_QUEUE_TABLE_ADDRESS_ARR,
                port_mapping_bbh_queue_get(port->type, port->index));
        }
        else
        {
            RDD_BBH_QUEUE_DESCRIPTOR_BB_DESTINATION_WRITE_G(port_mapping_bb_tx_id_get(port->type, port->index), RDD_DS_TM_BBH_QUEUE_TABLE_ADDRESS_ARR, port->index);
            RDD_BBH_QUEUE_DESCRIPTOR_HW_BBH_QID_WRITE_G(port_mapping_bbh_queue_get(port->type, port->index), RDD_DS_TM_BBH_QUEUE_TABLE_ADDRESS_ARR, port->index);
        }
#endif
    }

    /* tx_flow configuration */
    if (PORT_IS_EPON_AE(port))
    {
        rdd_tx_flow_enable(0, rdpa_dir_us, 1);
    }
    else
    {
        rdd_tx_flow_enable(vport, rdpa_dir_ds, 1);
        if (PORT_IS_EMAC(port))
        {
#if (CHIP_VER < RDP_GEN_61) && !defined(BCM63158)
            /* Set the WAN GBE exception for PON assembly FW projects. The BCM63158 has a dedicated WAN GBE port. */
            if (PORT_IS_WAN(port))
                port_rx_exception_cfg(port, EXCEPTION_PORT_WAN_GBE, 1);
#endif
        }
#if defined(CONFIG_RUNNER_SPU_OFFLOAD)
        if (port->index == rdpa_cpu_spu)
        {
            rdd_tx_flow_enable(vport, rdpa_dir_us, 1);
        }
#endif
    }

#if ((!defined(TM_C_CODE)) && (!defined(TM_CORE_LOAD_BALANCING)))
    if (PORT_IS_WAN(port))
        rc = rc ? rc : rdd_us_budget_allocation_timer_set();
#endif

    if (!rc)
        _port_cpu_obj_set(port, port->cpu_obj);

    if (!rc && (mirror_cfg->rx_dst_port || mirror_cfg->tx_dst_port))
    {
        BDMF_TRACE_RET(BDMF_ERR_PARM, "set mirror at port init is not supported\n");
    }

#if defined(BCM_PON_XRDP) && !defined(RDP_UFC)
    if (!rc)
        rc = _pbit_to_dp_map_rdd_set(port);
#endif

#if defined(CONFIG_PER_PORT_NATC_TBL)
    if (port->natc_tbl_id == -1)
    {
        /* Assign wan ports to NATC_table_0,
           rest of ports to NATC_table_1, including lan, wlan, cpu */
#ifdef CONFIG_UNIFIED_FLOW_NATC_TBL
        port->natc_tbl_id = -1; /* this field not in use anymore  for GEN6*/
#else
        if (PORT_IS_WAN(port))
            port->natc_tbl_id = NATC_TBL_IDX_DS;
        else
            port->natc_tbl_id = NATC_TBL_IDX_US;
        rdd_ag_processing_vport_cfg_table_natc_tbl_id_set(vport, port->natc_tbl_id);
#endif  
    }
#endif

#if defined(BUFMNG_HW_RUNNER_SUPPORT)
    if (PORT_IS_CPU(port))
    {
        rdpa_port_bufmng_cfg_t bufmng_cfg = {};

        bufmng_cfg.norm_prio_tokens_rsv = _port_bufs_to_tokens(CPU_RX_PORT_NORM_RSV_BUFS, CPU_RX_MAX_BUF_SIZE);
        bufmng_cfg.high_prio_tokens_rsv = _port_bufs_to_tokens(CPU_RX_PORT_HIGH_RSV_BUFS, CPU_RX_MAX_BUF_SIZE);
        bufmng_cfg.norm_prio_tokens_max = _port_bufs_to_tokens(CPU_RX_PORT_NORM_MAX_BUFS, CPU_RX_MAX_BUF_SIZE);
        bufmng_cfg.high_prio_tokens_max = _port_bufs_to_tokens(CPU_RX_PORT_HIGH_MAX_BUFS, CPU_RX_MAX_BUF_SIZE);
        port_attr_bufmng_cfg_write(mo, NULL, 0, &bufmng_cfg, 0);
    }
    if (PORT_IS_WLAN(port))
    {
        rdpa_port_bufmng_cfg_t bufmng_cfg = {};

        p_dpi_cfg->num_of_wlan_ports++;
        bufmng_cfg.norm_prio_tokens_rsv = _port_bufs_to_tokens(WLAN_PORT_NORM_RSV_BUFS, WLAN_MAX_BUF_SIZE);
        bufmng_cfg.high_prio_tokens_rsv = _port_bufs_to_tokens(WLAN_PORT_HIGH_RSV_BUFS, WLAN_MAX_BUF_SIZE);
        bufmng_cfg.norm_prio_tokens_max = _port_bufs_to_tokens(WLAN_PORT_NORM_MAX_BUFS, WLAN_MAX_BUF_SIZE);
        bufmng_cfg.high_prio_tokens_max = _port_bufs_to_tokens(WLAN_PORT_HIGH_MAX_BUFS, WLAN_MAX_BUF_SIZE);
        port_attr_bufmng_cfg_write(mo, NULL, 0, &bufmng_cfg, 0);
    }
#endif

#ifdef DISPATCHER_UNIFIED_MULTICAST_BBMSG
    /* viq is configured only for BBH ports ; wifi/cpu viq is used hard coded in FW */
    if (PORT_IS_EMAC(port) || PORT_IS_PON_OR_DSL(port) || PORT_IS_WLAN(port))
    {
        uint8_t viq;

        if (!(PORT_IS_WLAN(port)))
        {
#ifdef MULTIPLE_BBH_TX_LAN
            viq = port_mapping_viq_get(port->type, port->index);
#else
            /* ToDo: configure port_mapping viq in data_path_init.c */
            viq = bbh_id;
#endif
        }
        else 
        {
          viq = DISP_REOR_VIQ_CPU_TX_FORWARD;
        }

#if defined(RDP_UFC)
        rdd_ag_processing_vport_cfg_table_viq_set(vport, viq);
#else
        rdd_ag_processing_vport_cfg_ex_table_viq_set(vport, viq);
#endif
#ifdef CONFIG_BCM_TCONT
        /* configure GPON exclusive VIQ */
        if (PORT_IS_PON(port))
            GROUP_MWRITE_8(RDD_DIRECT_FLOW_WAN_VIQ_EXCLUSIVE_ADDRESS_ARR, 0, DISP_REOR_VIQ_BBH_PON_RX_EXCL);
#endif
    }
#endif


    rdpa_port_clear_all_accumulative_stats(vport);

    /* temporaly till tx mirroring sbpm packets will be supported */
    mirroring_cfg.tx_mirror_copy_to_ddr_prev[vport] = -1; /* -1 - prev value is not set */

#ifndef RDP_SIM
    /* clear HW counters by read section - not supported by simulator (socket not connected yet)*/
    {
        bbh_rx_counters_t bbh_rx_counters = {};
        bbh_tx_counters_t bbh_tx_counters = {};
        rdd_vport_pm_counters_t rdd_port_counters = {};
        bbh_id_e bbh_id_tx;

        if (PORT_OBJECT_BBH_ID_GET(port) != BBH_RX_ID_INVALID)
        {
            /* clear hw port counters by clear on read*/
            read_stat_from_hw(port, &rdd_port_counters, &bbh_rx_counters, &bbh_tx_counters, &bbh_id_tx);
        }
    }
#endif

    /* enable BBH Rx */
    if (bbh_id != BBH_RX_ID_INVALID)
    {
#if defined(BCM63158)
        if ((bbh_id >= BBH_ID_0) && (bbh_id <= BBH_ID_2))
        {
            /* for SF2, we need to enable all 3 BBH_RX */
            ag_drv_bbh_rx_general_configuration_enable_set(BBH_ID_0, 1, 1);
            ag_drv_bbh_rx_general_configuration_enable_set(BBH_ID_1, 1, 1);
            ag_drv_bbh_rx_general_configuration_enable_set(BBH_ID_2, 1, 1);
        }
        else
#endif
        ag_drv_bbh_rx_general_configuration_enable_set(bbh_id, 1, 1);
    }

#if defined(RDP_UFC)
    rdd_ag_processing_vport_cfg_table_is_lan_set(vport, !port->is_wan);
#endif

#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
    if (PORT_IS_BOND(port))
        port_lag_alloc_hash(port);
#endif

#if defined(GENERIC_CLASS_EXTRA_LKP)
    if (!rc)
        port_generic_class_extra_lkp_on_port_create(mo);
#endif

    return rc;
}

#endif /* (CHIP_VER < RDP_GEN_100) */

#if defined(RDP_PARSER_DOS_ATTACK_DETECT_ENABLE)
int rdpa_cfg_dos_attack_drop_disable_set_ex(port_drv_priv_t *port, rdpa_port_dp_cfg_t *cfg)
{
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);
    int rc;

    rc = rdd_ag_processing_vport_cfg_ex_table_dos_attack_drop_disable_set(vport, cfg->dos_attack_drop_disable);
    if (rc)
        BDMF_TRACE_RET(rc, "Failed to set vport_cfg for dos_attack_drop_disable_set, vport=%d\n", vport);

    return rc;
}
#endif


#if (CHIP_VER >= RDP_GEN_40) && !defined(BCM63158)
int rdpa_cfg_prop_tag_enable_set_ex(port_drv_priv_t *port, rdpa_port_dp_cfg_t *cfg)
{
    rdd_vport_id_t rdd_port = PORT_OBJECT_VPORT_GET(port);
    int rc;

    BDMF_TRACE_DBG("PATCH: port %d, vport %d. set tag %d\n", port->index, rdd_port, cfg->prop_tag_enable);

    rc = rdd_ag_processing_vport_cfg_ex_table_prop_tag_enable_set(rdd_port, cfg->prop_tag_enable);
    if (rc)
        BDMF_TRACE_RET(rc, "Failed to set vport_cfg for prop_tag_enable_set, vport=%d\n", rdd_port);

    port_rx_exception_cfg(port, EXCEPTION_PORT_PROP_TAG_EN, cfg->prop_tag_enable);

    return rc;
}
#endif

void update_port_tag_size(drv_rnr_prop_tag_size_t new_tag_size)
{
    rnr_quad_parser_core_configuration_prop_tag_cfg prop_cfg = {};
    uint8_t i;

    /* TODO: should be to all profiles? */
    prop_cfg.size_profile_0 = new_tag_size;
    prop_cfg.size_profile_1 = new_tag_size;
    prop_cfg.size_profile_2 = new_tag_size;

    /* TODO: should be for all rnr quads? */
    for (i = 0; i < NUM_OF_RNR_QUADS; ++i)
        ag_drv_rnr_quad_parser_core_configuration_prop_tag_cfg_set(i, &prop_cfg);
}

void update_broadcom_tag_size(void)
{
    rnr_quad_parser_core_configuration_prop_tag_cfg prop_cfg = {};
    uint8_t i;

    /* profile 1 is upstream */
    prop_cfg.size_profile_1 = 4;

    for (i = 0; i < NUM_OF_RNR_QUADS; ++i)
        ag_drv_rnr_quad_parser_core_configuration_prop_tag_cfg_set(i, &prop_cfg);
}


int __rdpa_port_max_pkt_size_get(struct bdmf_object *mo, uint16_t *max_pkt_size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    uint8_t min_pkt_size;
    rdp_bbh_rx_id_t bbh_id;

    bbh_id = PORT_OBJECT_BBH_ID_GET(port);
    if (bbh_id == BBH_RX_ID_INVALID)
        return BDMF_ERR_INTERNAL;

    /* Since we assume that all selections will have same configuration, enough to read only first selection */
#if (CHIP_VER < RDP_GEN_100)
    drv_bbh_rx_pkt_size_get(bbh_id, 0, &min_pkt_size, max_pkt_size);
#else
    drv_bbh_rx_pkt_size_get(bbh_id, &min_pkt_size, max_pkt_size);
#endif

    return 0;
}

int port_attr_max_pkt_size_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
    uint16_t max_pkt_size;
    int rc;

    rc = __rdpa_port_max_pkt_size_get(mo, &max_pkt_size);
    if (!rc)
        *(uint32_t *)val = max_pkt_size;

    return rc;
}

#if !defined(BCM6885)
int port_attr_max_pkt_size_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t max_pkt_size = *(uint32_t *)val;
    uint16_t tmp;
    uint8_t min_pkt_size;
    rdp_bbh_rx_id_t bbh_id;
    int rc = 0;

    bbh_id = PORT_OBJECT_BBH_ID_GET(port);

    if (bbh_id == BBH_RX_ID_INVALID)
        return BDMF_ERR_INTERNAL;

#if (CHIP_VER < RDP_GEN_100)
    drv_bbh_rx_pkt_size_get(bbh_id, 0, &min_pkt_size, &tmp);
    rc = drv_bbh_rx_pkt_size_set(bbh_id, 0, min_pkt_size, (uint16_t)max_pkt_size);
#else
    drv_bbh_rx_pkt_size_get(bbh_id, &min_pkt_size, &tmp);
    rc = drv_bbh_rx_pkt_size_set(bbh_id, min_pkt_size, (uint16_t)max_pkt_size);
#endif

    return rc ? BDMF_ERR_INTERNAL : BDMF_ERR_OK;
}
#else
/* In Redwood the maxpkt register is shared by all of the BBH RX's ports. We hence configure
 * it to the largest port's value. This is a CRDP HW bug that should be resolved in future 
 * platforms.
 * CRDP TODO: verify this is indeed fix on future CRDP platforms
 */
int port_attr_max_pkt_size_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t max_pkt_size = *(uint32_t *)val;
    uint16_t tmp;
    uint8_t min_pkt_size;
    rdd_bbh_rx bbh_rx;
    int rc = 0;

    bbh_rx = (rdd_bbh_rx)PORT_OBJECT_BBH_ID_GET(port);
    if ((bbh_rx != BBH_RX_LAN) && (bbh_rx != BBH_RX_WAN))
        return BDMF_ERR_INTERNAL;

    /* Use a shadow value per port and after each update recalculate the largest value to configure.
     * Relevant only for LAN ports.
     */
    if (bbh_rx == BBH_RX_LAN)
    {
        bdmf_object_handle next_port_obj = NULL;
        port_drv_priv_t *next_port;

        /* Save the per-port configuration in the software shadow */
        port->max_pkt_size = max_pkt_size;

        /* Find the maximum MTU across all ports sharing this BBH_RX block */
        while ((next_port_obj = bdmf_get_next(rdpa_port_drv(), next_port_obj, NULL)) != NULL)
        {
            next_port = (port_drv_priv_t *)bdmf_obj_data(next_port_obj);
            if (((rdd_bbh_rx)PORT_OBJECT_BBH_ID_GET(next_port) == BBH_RX_LAN))
            {
                if (next_port->max_pkt_size > max_pkt_size)
                max_pkt_size = next_port->max_pkt_size;
            }
        }
    }

    /* Write the aggregated maximum to the hardware */
    drv_bbh_rx_pkt_size_get(bbh_rx, &min_pkt_size, &tmp);
    rc = drv_bbh_rx_pkt_size_set(bbh_rx, min_pkt_size, (uint16_t)max_pkt_size);

    return rc ? BDMF_ERR_INTERNAL : BDMF_ERR_OK;
}
#endif

#if (CHIP_VER < RDP_GEN_60)
bdmf_error_t rdpa_port_tm_discard_prty_cfg_ex(struct bdmf_object *mo, rdpa_port_tm_cfg_t *tm_cfg)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);

    BDMF_TRACE_DBG("Going to rdpa_port_tm_discard_prty_cfg_ex, port index=%d, vport=%d discard priority=%d\n", (int)port->index, vport, (int)tm_cfg->discard_prty);

    RDD_VPORT_CFG_ENTRY_DISCARD_PRTY_WRITE_G(tm_cfg->discard_prty, RDD_VPORT_CFG_TABLE_ADDRESS_ARR, vport);
    port->tm_cfg.discard_prty = tm_cfg->discard_prty;
    return BDMF_ERR_OK;
}
#endif

#if (CHIP_VER < RDP_GEN_100)
#if !defined(BCM_DSL_XRDP)
static int read_stat_from_hw__wan(port_drv_priv_t *port, rdd_vport_pm_counters_t *rdd_port_counters,
    bbh_rx_counters_t *bbh_rx_counters, bbh_tx_counters_t *bbh_tx_counters)
{
#if defined(RDP_UFC)
    uint32_t cntr_id = RX_FLOW_CNTR_GROUP_INVLID_CNTR;
    uint64_t cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};
#endif
    int rc = 0;
    bbh_id_e bbh_id = BBH_TX_WAN_ID;
    uint16_t cntr_wan_drop_pkt;

    /* read wan0 drop counter */
#if defined(RDP_UFC)
    rc = vport_cfg__cntr_id__from_vport__get(RDD_WAN0_VPORT, &cntr_id);
    if (!rc)
    {
        rc = drv_cntr_counter_read(CNTR_GROUP_RX_FLOW, cntr_id, cntr_arr);
    }
#else
    rc = drv_cntr_various_counter_get(COUNTER_RX_WAN_PORT_DROP, &cntr_wan_drop_pkt);
#endif
    if (rc)
    {
        BDMF_TRACE_ERR("Could not read DROP_GROUP_RX_WAN_PORT counter for flow. rc: %d\n", rc);
        cntr_wan_drop_pkt = 0; /* this will keep the counter value */
                               /* as last known accumulative one*/
    }
#if defined(RDP_UFC)
    else
    {
#if (CHIP_VER < RDP_GEN_62) 
        cntr_wan_drop_pkt = cntr_arr[2];
#else
    cntr_wan_drop_pkt = cntr_arr[0];
#endif
    }
#endif

    /* Read bbh tx counters in bytes */
    ag_drv_bbh_tx_debug_counters_srambyte_get(bbh_id, &(bbh_tx_counters->srambyte));
    ag_drv_bbh_tx_debug_counters_ddrbyte_get(bbh_id, &(bbh_tx_counters->ddrbyte));

    rdd_port_counters->rx_drop_pkt = cntr_wan_drop_pkt;

    return rc;
}
#endif /*!defined(BCM_DSL_XRDP)*/

static int read_stat_from_hw__lan(port_drv_priv_t *port, rdd_vport_pm_counters_t *rdd_port_counters,
    bbh_rx_counters_t *bbh_rx_counters, bbh_tx_counters_t *bbh_tx_counters, bbh_id_e *bbh_id)
{
    uint32_t flow_index = 0, tx_cntr_entry_index;
    uint32_t cntr_id = RX_FLOW_CNTR_GROUP_INVLID_CNTR;
    uint64_t cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);
    int rc = 0;
#if (CHIP_VER >= RDP_GEN_62) 
    int bbh_queue;
#else
    *bbh_id  = -1;
#endif

#if defined(RDP_UFC)
    rc = vport_cfg__cntr_id__from_vport__get(vport, &cntr_id);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Failed to get cntr_id for port_index %d\n", vport);
#else /*if defined(RDP_UFC)*/
    flow_index = rdpa_port_rx_flow_index_get(vport, !PORT_IS_PON_OR_DSL(port));
    rc = rdd_rx_flow_cntr_id_get(flow_index, &cntr_id);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Could get counter id flow %d. err: %d\n", flow_index, rc);
#endif /*NOT if defined(RDP_UFC)*/
    /* RX PM counters */
    if (cntr_id == RX_FLOW_CNTR_GROUP_INVLID_CNTR)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "can't get counter id. RX flow index - %d\n", flow_index);

    rc = drv_cntr_counter_read(CNTR_GROUP_RX_FLOW, cntr_id, cntr_arr);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Could not read CNTR counters for flow %d. err: %d\n", flow_index, rc);

#if (CHIP_VER < RDP_GEN_62) 
    rdd_port_counters->rx_packets = (uint32_t)cntr_arr[0];
    rdd_port_counters->rx_bytes = cntr_arr[1];
    rdd_port_counters->rx_drop_pkt = (uint32_t)cntr_arr[2];
#else
    rdd_port_counters->rx_drop_pkt = (uint32_t)cntr_arr[0];
#endif

    /* TX PM counters */
    tx_cntr_entry_index = rdpa_port_tx_counter_entry_get(port);
    cntr_id = rdd_tm_flow_cntr_id_get(tx_cntr_entry_index);
#if (CHIP_VER < RDP_GEN_62)
    if (cntr_id == TX_FLOW_CNTR_GROUP_INVLID_CNTR)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "can't get counter id. TX flow index - %d\n", tx_cntr_entry_index);

    rc = drv_cntr_counter_read(CNTR_GROUP_TX_FLOW, cntr_id, cntr_arr);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Could not read CNTR counters for entry %d. err: %d\n", tx_cntr_entry_index, rc);
#endif
#if (CHIP_VER >= RDP_GEN_62) 
    if (PORT_IS_EMAC(port))
    {
        /* in gen 62, we dont have flow, use bbh tx counters instead of CNPL*/
        *bbh_id = port_mapping_bbh_tx_id_get(rdpa_port_emac, port->index);
        bbh_queue = port_mapping_bbh_queue_get(rdpa_port_emac, port->index);
        rc = ag_drv_bbh_tx_debug_counters_unifiedpkt_get(*bbh_id, bbh_queue, &(rdd_port_counters->tx_packets));
        rc = rc ? rc : ag_drv_bbh_tx_debug_counters_unifiedbyte_get(*bbh_id, bbh_queue,  (uint32_t *)&(rdd_port_counters->tx_bytes));
        rc = rc ? rc : ag_drv_bbh_tx_debug_counters_get(*bbh_id, &(bbh_tx_counters->debug_cntrs));
        if (*bbh_id < RDPA_BBH_TX_BLOCK_MAX)
        {
            accum_bbh_tx_block[*bbh_id].sram_pkt += bbh_tx_counters->debug_cntrs.srampkt;
            accum_bbh_tx_block[*bbh_id].ddr_pkt  += bbh_tx_counters->debug_cntrs.ddrpkt;
        }
    }
#else
    rdd_port_counters->tx_bytes = cntr_arr[1];
    rdd_port_counters->tx_packets = (uint32_t)cntr_arr[0];
#endif

    return rc;
}

static int read_stat_from_hw(port_drv_priv_t *port, rdd_vport_pm_counters_t *rdd_port_counters,
    bbh_rx_counters_t *bbh_rx_counters, bbh_tx_counters_t *bbh_tx_counters, bbh_id_e *bbh_id)
{
    int rc = 0;
    *bbh_id = PORT_OBJECT_BBH_ID_GET(port);

    
    if (PORT_IS_CPU_BOUND(port))
    {
        *bbh_id = -1;
        return 0;
    }

    if (*bbh_id != BBH_RX_ID_INVALID)
        drv_bbh_rx_get_stat(*bbh_id, bbh_rx_counters);

    if (PORT_IS_PON_OR_DSL(port))
    {
        bbh_id_e bbh_id_wan;
#if defined(BCM_DSL_XRDP)
        if (port->type == rdpa_port_dsl)
            bbh_id_wan = BBH_TX_ID_DSL;
        else
            bbh_id_wan = BBH_TX_ID_PON;
#else
         bbh_id_wan = BBH_TX_WAN_ID;
         rc = read_stat_from_hw__wan(port, rdd_port_counters, bbh_rx_counters, bbh_tx_counters);
#endif /* BCM_DSL_XRDP */
        ag_drv_bbh_tx_debug_counters_get(bbh_id_wan, &(bbh_tx_counters->debug_cntrs));
        if (bbh_id_wan < RDPA_BBH_TX_BLOCK_MAX)
        {
            accum_bbh_tx_block[bbh_id_wan].sram_pkt += bbh_tx_counters->debug_cntrs.srampkt;
            accum_bbh_tx_block[bbh_id_wan].ddr_pkt  += bbh_tx_counters->debug_cntrs.ddrpkt;
#if defined(BCM_DSL_XRDP)
#if defined(BCM6813)
            {
                uint32_t hw_byte = 0;
                if (ag_drv_bbh_tx_debug_counters_txsrambyte_get(bbh_id_wan, &hw_byte) == BDMF_ERR_OK)
                    accum_bbh_tx_block[bbh_id_wan].sram_byte += hw_byte;
                if (ag_drv_bbh_tx_debug_counters_txddrbyte_get(bbh_id_wan, &hw_byte) == BDMF_ERR_OK)
                    accum_bbh_tx_block[bbh_id_wan].ddr_byte += hw_byte;
            }
#else
            {
                uint32_t hw_byte = 0;
                if (ag_drv_bbh_tx_debug_counters_srambyte_get(bbh_id_wan, &hw_byte) == BDMF_ERR_OK)
                    accum_bbh_tx_block[bbh_id_wan].sram_byte += hw_byte;
                if (ag_drv_bbh_tx_debug_counters_ddrbyte_get(bbh_id_wan, &hw_byte) == BDMF_ERR_OK)
                    accum_bbh_tx_block[bbh_id_wan].ddr_byte += hw_byte;
            }
#endif
#else
            accum_bbh_tx_block[bbh_id_wan].sram_byte += bbh_tx_counters->srambyte;
            accum_bbh_tx_block[bbh_id_wan].ddr_byte  += bbh_tx_counters->ddrbyte;
#endif
        }
        *bbh_id = bbh_id_wan;
    }
    else if (!PORT_IS_CPU_BOUND(port))
    {
        rc = read_stat_from_hw__lan(port, rdd_port_counters, bbh_rx_counters, bbh_tx_counters, bbh_id);
    }

    return rc;
}

/* "debug_stat" attribute "read" callback */
int port_attr_debug_stat_read_ex(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    rdpa_port_debug_stat_t *stat = (rdpa_port_debug_stat_t *)val;
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdp_bbh_rx_id_t bbh_id = PORT_OBJECT_BBH_ID_GET(port);
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);
    bbh_rx_pm_counters pm_counters = {};
    bbh_rx_error_pm_counters error_pm_counters = {};
    int rc, rc_to_ret = 0;

    memset(stat, 0, sizeof(rdpa_port_debug_stat_t));

    if (bbh_id == BBH_RX_ID_INVALID || vport >= PROJ_DEFS_NUMBER_OF_VPORTS)
    {
        return BDMF_ERR_NOT_SUPPORTED;
    }

    rc = ag_drv_bbh_rx_error_pm_counters_get(bbh_id, &error_pm_counters);
    if (rc == BDMF_ERR_OK)
    {
        rdpa_common_update_cntr_results_uint32(&stat->bbh_rx_crc_err_ploam_drop, &accumulative_port_debug_stat[vport].bbh_rx_crc_err_ploam_drop,
                                               error_pm_counters.crc_err_ploam);
        rdpa_common_update_cntr_results_uint32(&stat->bbh_rx_third_flow_drop, &accumulative_port_debug_stat[vport].bbh_rx_third_flow_drop,
                                               error_pm_counters.third_flow);
        rdpa_common_update_cntr_results_uint32(&stat->bbh_rx_sop_after_sop_drop, &accumulative_port_debug_stat[vport].bbh_rx_sop_after_sop_drop,
                                               error_pm_counters.sop_after_sop);
        rdpa_common_update_cntr_results_uint32(&stat->bbh_rx_no_sbpm_bn_ploam_drop, &accumulative_port_debug_stat[vport].bbh_rx_no_sbpm_bn_ploam_drop,
                                               error_pm_counters.no_sbpm_bn_ploam);
    }
    else
    {
    	rc_to_ret = rc;
    	BDMF_TRACE_ERR("Failed to read bbh_rx_error_pm_counters stats rc: %d\n", rc);
    }

    rc = ag_drv_bbh_rx_pm_counters_get(bbh_id, &pm_counters);
    if (rc == BDMF_ERR_OK)
    {
        rdpa_common_update_cntr_results_uint32(&stat->bbh_rx_no_sdma_cd_drop, &accumulative_port_debug_stat[vport].bbh_rx_no_sdma_cd_drop,
                                               pm_counters.no_sdma_cd);
        rdpa_common_update_cntr_results_uint32(&stat->bbh_rx_ploam_no_sdma_cd_drop, &accumulative_port_debug_stat[vport].bbh_rx_ploam_no_sdma_cd_drop,
                                               pm_counters.ploam_no_sdma_cd);
        rdpa_common_update_cntr_results_uint32(&stat->bbh_rx_ploam_disp_cong_drop, &accumulative_port_debug_stat[vport].bbh_rx_ploam_disp_cong_drop,
                                               pm_counters.ploam_disp_cong);
    }
    else
    {
    	rc_to_ret = rc;
    	BDMF_TRACE_ERR("Failed to read bbh_rx_pm_counters stats rc: %d\n", rc);
    }

    return rc_to_ret;
}

/* "debug_stat" attribute "write" callback */
int port_attr_debug_stat_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);

    if (vport >= PROJ_DEFS_NUMBER_OF_VPORTS)
        return BDMF_ERR_RANGE;

    memset(&accumulative_port_debug_stat[vport], 0, sizeof(rdpa_port_debug_stat_t));
    return BDMF_ERR_OK;
}

int port_attr_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    rdpa_port_stat_t *stat = (rdpa_port_stat_t *)val;
    bbh_rx_counters_t bbh_rx_counters = {};
    bbh_tx_counters_t bbh_tx_counters = {};
    rdd_vport_pm_counters_t rdd_port_counters = {};
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);
    int rc = 0;
    rdpa_stat_1way_t q_stat = {};
    rdpa_stat_t tx_discard = {};
    int rc_id, rdpa_queue;
    uint8_t num_queues;
    uint32_t qid, tx_discard_diff;
    bbh_id_e bbh_id_tx = -1;
    memset(stat, 0, sizeof(rdpa_port_stat_t));

    bbh_tx_counters.ddrbyte = 0;
    bbh_tx_counters.debug_cntrs.ddrpkt = 0;
    rc = read_stat_from_hw(port, &rdd_port_counters, &bbh_rx_counters, &bbh_tx_counters, &bbh_id_tx);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "can't clear PM port counters port:%s , vport: %d, error = %d\n",
            rdpa_port_descr(port), vport, rc);

    rdpa_common_update_cntr_results_uint32(&stat->rx_discard_min_length, &accumulative_port_stat[vport].rx_discard_min_length, bbh_rx_counters.pm_counters.too_short);
    rdpa_common_update_cntr_results_uint32(&stat->rx_discard_max_length, &accumulative_port_stat[vport].rx_discard_max_length, bbh_rx_counters.pm_counters.too_long);

    rdpa_common_update_cntr_results_uint32(&stat->rx_discard_2, &accumulative_port_stat[vport].rx_discard_2, bbh_rx_counters.pm_counters.no_sbpm_sbn);
    rdpa_common_update_cntr_results_uint32(&stat->bbh_drop_2, &accumulative_port_stat[vport].bbh_drop_2, bbh_rx_counters.pm_counters.no_sdma_cd);

    rdpa_common_update_cntr_results_uint32(&stat->bbh_drop_3, &accumulative_port_stat[vport].bbh_drop_3, bbh_rx_counters.pm_counters.disp_cong);

    /* do not display crc errors on port_stat in case of wan port EPON */
    if (PORT_IS_WAN(port) && PORT_IS_EPON(port))
    {
        rdpa_common_update_cntr_results_uint32(&stat->rx_crc_error_pkt, &accumulative_port_stat[vport].rx_crc_error_pkt, 0);
    }
    else
    {
        rdpa_common_update_cntr_results_uint32(&stat->rx_crc_error_pkt, &accumulative_port_stat[vport].rx_crc_error_pkt, bbh_rx_counters.pm_counters.crc_err);
    }

    rdpa_common_update_cntr_results_uint32(&stat->discard_pkt, &accumulative_port_stat[vport].discard_pkt, rdd_port_counters.rx_drop_pkt);
    rdpa_common_update_cntr_results_uint32(&stat->tx_discard, &accumulative_port_stat[vport].tx_discard, 0);

#if !defined(BCM_DSL_XRDP) || defined(RDP_UFC)
    if (PORT_IS_PON_OR_DSL(port))
    {
        rdpa_common_update_cntr_results_uint32(&stat->rx_valid_pkt, &accumulative_port_stat[vport].rx_valid_pkt, bbh_rx_counters.pm_counters.inpkt);

#if (CHIP_VER >= RDP_GEN_62)
        rdpa_common_update_cntr_results_uint64(&stat->rx_valid_bytes, &accumulative_port_stat[vport].rx_valid_bytes, bbh_rx_counters.pm_counters.inbyte);
#endif

        rdpa_common_update_cntr_results_uint32(&stat->tx_valid_pkt, &accumulative_port_stat[vport].tx_valid_pkt,
                                               (bbh_tx_counters.debug_cntrs.ddrpkt + bbh_tx_counters.debug_cntrs.srampkt));

        rdpa_common_update_cntr_results_uint64(&stat->tx_valid_bytes, &accumulative_port_stat[vport].tx_valid_bytes,
                                               (bbh_tx_counters.srambyte + bbh_tx_counters.ddrbyte));

       if (rdpa_is_epon_ae_mode() || PORT_IS_GBE_WAN(port))
       {
#if (CHIP_VER < RDP_GEN_62)
            rdpa_common_update_cntr_results_uint64(&stat->rx_valid_bytes, &accumulative_port_stat[vport].rx_valid_bytes, rdd_port_counters.rx_bytes);
#else
            rdpa_common_update_cntr_results_uint64(&stat->rx_valid_bytes, &accumulative_port_stat[vport].rx_valid_bytes, bbh_rx_counters.pm_counters.inbyte);
#endif
       }
    }
#else
    if (PORT_IS_PON_OR_DSL(port))
    {
        rdpa_common_update_cntr_results_uint32(&stat->rx_valid_pkt, &accumulative_port_stat[vport].rx_valid_pkt, bbh_rx_counters.pm_counters.inpkt);

        rdpa_common_update_cntr_results_uint32(&stat->tx_valid_pkt, &accumulative_port_stat[vport].tx_valid_pkt,
                                               (bbh_tx_counters.debug_cntrs.ddrpkt + bbh_tx_counters.debug_cntrs.srampkt));
    }
#endif
    else
    {
#if CHIP_VER >= RDP_GEN_62
        rdpa_common_update_cntr_results_uint32(&stat->rx_valid_pkt, &accumulative_port_stat[vport].rx_valid_pkt, bbh_rx_counters.pm_counters.inpkt);
        rdpa_common_update_cntr_results_uint64(&stat->rx_valid_bytes, &accumulative_port_stat[vport].rx_valid_bytes, bbh_rx_counters.pm_counters.inbyte);
#else
        rdpa_common_update_cntr_results_uint32(&stat->rx_valid_pkt, &accumulative_port_stat[vport].rx_valid_pkt, rdd_port_counters.rx_packets);
        rdpa_common_update_cntr_results_uint64(&stat->rx_valid_bytes, &accumulative_port_stat[vport].rx_valid_bytes, rdd_port_counters.rx_bytes);
#endif

        rdpa_common_update_cntr_results_uint32(&stat->tx_valid_pkt, &accumulative_port_stat[vport].tx_valid_pkt, rdd_port_counters.tx_packets);
        rdpa_common_update_cntr_results_uint64(&stat->tx_valid_bytes, &accumulative_port_stat[vport].tx_valid_bytes, rdd_port_counters.tx_bytes);
    }

#ifdef XRDP_DUALQ_L4S
    rdpa_common_update_cntr_results_uint32(&stat->tx_ecn_pkt, &accumulative_port_stat[vport].tx_ecn_pkt, bbh_tx_counters.debug_cntrs.ecnpkt);

    rdpa_common_update_cntr_results_uint32(&stat->tx_ecn_bytes, &accumulative_port_stat[vport].tx_ecn_bytes, bbh_tx_counters.debug_cntrs.ecnbytes);
#endif

    /* obtaining port->tx_discard from sum of egress_tm->queues->discard */
    if (PORT_IS_EMAC(port))
    {
        rc = rdpa_egress_tm_num_queues_get(port->tm_cfg.sched, &num_queues);
        if (rc)
        {
            BDMF_TRACE_INFO("can't locate tm with port index = %d\n", port->index);
            return BDMF_ERR_INTERNAL;
        }

        memset(&tx_discard, 0, sizeof(rdpa_stat_t));
        for (qid = 0; qid < num_queues; qid++)
        {
            rc = _rdpa_egress_tm_lan_port_queue_to_rdd(port->type, port->index, qid, &rc_id, &rdpa_queue);

            if (!rc)
                rc = _rdpa_egress_tm_tx_queue_drop_stat_read(rdpa_queue, &q_stat);
            if (!rc)
            {
                /* Add up all possible tm_queues belong to this port */
                /* The tm_queue drop stat is accumulated at RDPA egress_tm level */
                tx_discard.packets += q_stat.discarded.packets;
            }
        }

        if (drv_cntr_get_cntr_non_accumulative())
        {
            tx_discard_diff = tx_discard.packets;
        }
        else
        {
            tx_discard_diff = tx_discard.packets -
                              accumulative_port_stat[vport].tx_discard_prev;
            accumulative_port_stat[vport].tx_discard_prev = tx_discard.packets;
        }

        if (PORT_IS_GBE_WAN(port))
        {
            tx_discard_diff += ((bbh_id_tx == (bbh_id_e)-1) ? 0 : drv_bbh_tx_drop_cnt_get(bbh_id_tx));
        }

        rdpa_common_update_cntr_results_uint32(&stat->tx_discard, &accumulative_port_stat[vport].tx_discard, tx_discard_diff);
    }
#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    else if (PORT_IS_DSL(port))
    {
        rc = rdpa_xtm_txdrop_stats_get(&tx_discard);
        if (!rc)
        {
            if (drv_cntr_get_cntr_non_accumulative())
            {
                tx_discard_diff = tx_discard.packets;
            }
            else
            {
                tx_discard_diff = tx_discard.packets -
                                  accumulative_port_stat[vport].tx_discard_prev;
                accumulative_port_stat[vport].tx_discard_prev = tx_discard.packets;
            }
        }
        else
        {
            tx_discard_diff = 0;
        }
        rdpa_common_update_cntr_results_uint32(&stat->tx_discard, &accumulative_port_stat[vport].tx_discard,
                tx_discard_diff + ((bbh_id_tx == (bbh_id_e)-1) ? 0 : drv_bbh_tx_drop_cnt_get(bbh_id_tx)));
    }
#endif

    return BDMF_ERR_OK;
}

/* "stat" attribute "write" callback */
int port_attr_stat_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    int rc = 0;
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);
    uint32_t tx_discard_prev_save;
    
    /* check vport is in range */
    if (vport >= PROJ_DEFS_NUMBER_OF_VPORTS)
        return BDMF_ERR_RANGE;
        
    /* clear the accumulative stat for port */
    tx_discard_prev_save = accumulative_port_stat[vport].tx_discard_prev;
    memset(&accumulative_port_stat[vport], 0, sizeof(rdpa_port_stat_t));
    accumulative_port_stat[vport].tx_discard_prev = tx_discard_prev_save;
    return rc;
}

/* "pkt_size_stat" attribute "read" callback */
#if defined(CONFIG_RNR_OCTETS_COUNTERS)
int port_attr_pkt_size_stat_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_port_pkt_size_stat_t *stat = (rdpa_port_pkt_size_stat_t *)val;
    uint64_t cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};
    uint32_t u32_tmp;
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);

    memset(stat, 0, sizeof(rdpa_port_pkt_size_stat_t));

    /*do not show counters if feature not enable*/
    if (PORT_IS_EMAC(port) || !port->pkt_size_stat_en)
        return BDMF_ERR_NOT_SUPPORTED;

    if (vport >= PROJ_DEFS_NUMBER_OF_VPORTS)
        return BDMF_ERR_RANGE;


    /* TX counters are not clear on read meanwhile in SRAM*/
    drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_RX_64_OCTETS_PKTS, cntr_arr);
    rdpa_common_update_cntr_results_uint32(&stat->rx_pkts_64_octets, &accumulate_port_pkt_size_stat[vport].rx_pkts_64_octets, (uint32_t)cntr_arr[0]);

    drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_RX_65_TO_127_OCTETS_PKTS, cntr_arr);
    rdpa_common_update_cntr_results_uint32(&stat->rx_pkts_65to127_octets, &accumulate_port_pkt_size_stat[vport].rx_pkts_65to127_octets, (uint32_t)cntr_arr[0]);

    drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_RX_128_TO_255_OCTETS_PKTS, cntr_arr);
    rdpa_common_update_cntr_results_uint32(&stat->rx_pkts_128to255_octets, &accumulate_port_pkt_size_stat[vport].rx_pkts_128to255_octets, (uint32_t)cntr_arr[0]);

    drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_RX_256_TO_511_OCTETS_PKTS, cntr_arr);
    rdpa_common_update_cntr_results_uint32(&stat->rx_pkts_256to511_octets, &accumulate_port_pkt_size_stat[vport].rx_pkts_256to511_octets, (uint32_t)cntr_arr[0]);

    drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_RX_512_TO_1023_OCTETS_PKTS, cntr_arr);
    rdpa_common_update_cntr_results_uint32(&stat->rx_pkts_512to1023_octets, &accumulate_port_pkt_size_stat[vport].rx_pkts_512to1023_octets, (uint32_t)cntr_arr[0]);

    drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_RX_1024_TO_1522_OCTETS_PKTS, cntr_arr);
    rdpa_common_update_cntr_results_uint32(&stat->rx_pkts_1024to1522_octets, &accumulate_port_pkt_size_stat[vport].rx_pkts_1024to1522_octets, (uint32_t)cntr_arr[0]);

    drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_RX_1523_TO_MTU_OCTETS_PKTS, cntr_arr);
    rdpa_common_update_cntr_results_uint32(&stat->rx_pkts_1523tomtu_octets, &accumulate_port_pkt_size_stat[vport].rx_pkts_1523tomtu_octets, (uint32_t)cntr_arr[0]);

    rdd_ag_us_tm_tx_octets_counters_table_packets_get(1, &u32_tmp);
    accumulate_port_pkt_size_stat[vport].tx_pkts_64_octets = u32_tmp;

    rdd_ag_us_tm_tx_octets_counters_table_packets_get(2, &u32_tmp);
    accumulate_port_pkt_size_stat[vport].tx_pkts_65to127_octets = u32_tmp;

    rdd_ag_us_tm_tx_octets_counters_table_packets_get(3, &u32_tmp);
    accumulate_port_pkt_size_stat[vport].tx_pkts_128to255_octets = u32_tmp;

    rdd_ag_us_tm_tx_octets_counters_table_packets_get(4, &u32_tmp);
    accumulate_port_pkt_size_stat[vport].tx_pkts_256to511_octets = u32_tmp;

    rdd_ag_us_tm_tx_octets_counters_table_packets_get(5, &u32_tmp);
    accumulate_port_pkt_size_stat[vport].tx_pkts_512to1023_octets = u32_tmp;

    rdd_ag_us_tm_tx_octets_counters_table_packets_get(6, &u32_tmp);
    accumulate_port_pkt_size_stat[vport].tx_pkts_1024to1518_octets = u32_tmp;

    rdd_ag_us_tm_tx_octets_counters_table_packets_get(7, &u32_tmp);
    accumulate_port_pkt_size_stat[vport].tx_pkts_1519tomtu_octets = u32_tmp;

    if (drv_cntr_get_cntr_non_accumulative())
    {
        int i;
        for (i = 0; i < RDD_US_TM_TX_OCTETS_COUNTERS_TABLE_SIZE; i++)
            rdd_ag_us_tm_tx_octets_counters_table_packets_set(i, 0);
    }

    memcpy(stat, &accumulate_port_pkt_size_stat[vport], sizeof(rdpa_port_pkt_size_stat_t));

    return BDMF_ERR_OK;
}

/* "pkt_size_stat" attribute "write" callback */
int port_attr_pkt_size_stat_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);

    if (vport >= PROJ_DEFS_NUMBER_OF_VPORTS)
        return BDMF_ERR_RANGE;

    memset(&accumulate_port_pkt_size_stat[vport], 0, sizeof(rdpa_port_pkt_size_stat_t));

    if (PORT_IS_PON_OR_DSL(port))
        rdpa_port_clear_octets_counters(vport);
    return BDMF_ERR_OK;
}
#else /* CONFIG_RNR_OCTETS_COUNTERS */
int port_attr_pkt_size_stat_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    rdpa_port_pkt_size_stat_t *stat = (rdpa_port_pkt_size_stat_t *)val;
    
    memset(stat, 0, sizeof(rdpa_port_pkt_size_stat_t));
    return BDMF_ERR_OK;
}

/* "pkt_size_stat" attribute "write" callback */
int port_attr_pkt_size_stat_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size)
{
    return BDMF_ERR_OK;
}
#endif
#endif

#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
static int read_lag_hash_stat_from_hw(uint32_t hash_idx, uint32_t *rdd_lag_hash_counter)
{
    int rc = 0;
    uint64_t cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};

    /* hash_idx is the counter id */
    rc = drv_cntr_counter_read(CNTR_GROUP_LAG_HASH, hash_idx, cntr_arr);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Could not read CNTR counters for hash %d. err: %d\n", hash_idx, rc);

    *rdd_lag_hash_counter = (uint32_t)cntr_arr[0];

    return rc;
}

int rdpa_lag_hash_stat_get(uint32_t hash_idx, uint64_t *tx_bytes)
{
    int rc = 0;
    uint32_t rdd_lag_hash_counter = 0;

    rc = read_lag_hash_stat_from_hw(hash_idx, &rdd_lag_hash_counter);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "can't read lag hash counters for hash %d error = %d\n", hash_idx, rc);

    lag_hash_table_g[hash_idx] += rdd_lag_hash_counter;
    *tx_bytes = lag_hash_table_g[hash_idx];

    return BDMF_ERR_OK;
}
#endif

int port_attr_lag_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
    int rc = 0;
    uint64_t *lag_hash_bytes = (uint64_t *)val;
    uint32_t hash_idx = (uint32_t)index;
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);

    if (!PORT_IS_BOND(port))
        return BDMF_ERR_NORES;

    rc = rdpa_lag_hash_stat_get(hash_idx, lag_hash_bytes);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "can't read lag hash counters for hash %d error = %d\n", hash_idx, rc);

    return BDMF_ERR_OK;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

int port_attr_lag_hash_stat_get_next(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index)
{
#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
    int i = (int)*index;

    for (i = i + 1; i < MAX_LAG_HASH_INDEX; i++)
    {
        if (lag_hash_table_g[i])
        {
            *index = i;
            return 0;
        }
    }

    return BDMF_ERR_NO_MORE;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

static int port_get_first_valid_queue(port_drv_priv_t *port, uint32_t *queue_id)
{
    bdmf_object_handle egress_tm = port->tm_cfg.sched;
    rdpa_tm_level_type level;
    rdpa_tm_queue_cfg_t queue_cfg;
    bdmf_number egress_tm_index;
    int i, rc;

    if (!egress_tm)
    {
        BDMF_TRACE_RET(BDMF_ERR_NOENT, "Egress TM not configured for mirror destination port (%d)\n", (int)port->index);
    }

    rc = rdpa_egress_tm_level_get(egress_tm, &level);
    if (rc)
        return rc;
        
    if (level == rdpa_tm_level_egress_tm)
    {
        BDMF_TRACE_RET(BDMF_ERR_NOT_SUPPORTED,
            "Mirroring not supported for port (%d) with two level scheduling\n", (int)port->index);
    }

    rc = rdpa_egress_tm_index_get(egress_tm, &egress_tm_index);
    if (rc)
    {
        BDMF_TRACE_RET(rc, "No egress TM configured for mirror destination port (%d)\n", (int)port->index);
    }
    /* Find first configured queue */
    for (i = 0; i < RDPA_DFT_NUM_EGRESS_QUEUES; i++)
    {
        rc = rdpa_egress_tm_queue_cfg_get(egress_tm, i, &queue_cfg);
        if (rc)
            continue;
            
        if (queue_cfg.queue_id != BDMF_INDEX_UNASSIGNED)
        {
            *queue_id = queue_cfg.queue_id;
            return BDMF_ERR_OK;
        }
    }

    return BDMF_ERR_NOENT;
}

/****************************************************************************************************
 * mirror_resolve_dst_queue - Resolve destination QM queue for mirroring
 * @src_port: Source port being mirrored
 * @dst_port_obj: Destination port object (can be NULL to disable)
 * @qm_queue: Output QM queue number
 *
 * Validates destination port and resolves the QM queue for mirrored packets.
 * Returns: 0 on success, error code otherwise
 ****************************************************************************************************/
static int mirror_resolve_dst_queue(port_drv_priv_t *src_port, bdmf_object_handle dst_port_obj,
    uint16_t *qm_queue)
{
    port_drv_priv_t *dst_port;
    uint32_t queue_id;
    int rc, rc_id, rdd_queue = 0;

    /* No destination port means disable mirroring */
    if (!dst_port_obj)
    {
        *qm_queue = MIRROR_INVALID_QUEUE;
        return 0;
    }

    dst_port = (port_drv_priv_t *)bdmf_obj_data(dst_port_obj);

    /* Validate destination port */
    if (PORT_OBJECT_VPORT_GET(src_port) == PORT_OBJECT_VPORT_GET(dst_port))
    {
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Mirror destination port (%d) same as source\n", 
            PORT_OBJECT_VPORT_GET(src_port));
    }

    if (dst_port->is_wan || PORT_IS_WLAN(dst_port))
    {
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Mirror destination %s cannot be WAN or WLAN\n",
            rdpa_port_descr(dst_port));
    }
    /* CPU port has fixed queue */
    if (PORT_IS_CPU(dst_port))
    {
        *qm_queue = 0;
        return 0;
    }

    /* For other ports, find first valid queue and convert to RDD queue */
    rc = port_get_first_valid_queue(dst_port, &queue_id);
    if (rc)
    {
        BDMF_TRACE_RET(rc, "No valid queue for mirror destination %s\n", rdpa_port_descr(dst_port));
    }
    rc = _rdpa_egress_tm_lan_port_queue_to_rdd(dst_port->type, dst_port->index, queue_id, &rc_id, &rdd_queue);
    if (rc)
    {
        BDMF_TRACE_RET(rc, "Failed to get RDD queue for mirror destination %s\n", rdpa_port_descr(dst_port));
    }
    *qm_queue = (uint16_t)rdd_queue;

    return 0;
}

#if (CHIP_VER < RDP_GEN_100)
#ifdef DCL_SUPPORT
extern void tm_dcl_set_overhead_rl_support(tm_identifier_e tm_id);
#endif
int port_attr_rl_overhead_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);
    int8_t rl_overhead = *(int8_t *)val;

    /* processing cores, in DSL also us cores*/
    RDD_VPORT_TO_RL_OVERHEAD_ENTRY_RL_OVERHEAD_WRITE_G(rl_overhead, RDD_VPORT_TO_RL_OVERHEAD_TABLE_ADDRESS_ARR, vport);

#if defined(RDP_UFC)    
    /* ds cores in 'c' code*/
    RDD_VPORT_TO_RL_OVERHEAD_ENTRY_RL_OVERHEAD_WRITE_G(rl_overhead, RDD_DS_TM_VPORT_TO_RL_OVERHEAD_TABLE_ADDRESS_ARR, vport);
#endif

#ifdef DCL_SUPPORT
    /* TODO, currently set to  1 if used at least 1 time for all cores, it should improve to support overhead remove and per port later*/
    
    if (rl_overhead != 0)
    {
        tm_identifier_e tm_id;
        tm_id = port_mapping_tm_identity_get(port->type, port->index);
        tm_dcl_set_overhead_rl_support(tm_id);
    }
#endif

#ifndef BCM_DSL_XRDP
        if ((PORT_IS_PON(port)) || (PORT_IS_EMAC(port) && EMAC_ID_IS_AE(port->index)))
        {
            RDD_VPORT_TO_RL_OVERHEAD_ENTRY_RL_OVERHEAD_WRITE_G(rl_overhead, RDD_PON_TM_VPORT_TO_RL_OVERHEAD_TABLE_ADDRESS_ARR, 0); 
        }

#endif
    return BDMF_ERR_OK;
}

int port_attr_rl_overhead_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    int rc = BDMF_ERR_OK;
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);

    RDD_VPORT_TO_RL_OVERHEAD_ENTRY_RL_OVERHEAD_READ_G(*(int8_t *)val, RDD_VPORT_TO_RL_OVERHEAD_TABLE_ADDRESS_ARR, vport);
    return rc;
}
#else
int port_attr_rl_overhead_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);
    int8_t rl_overhead = *(int8_t *)val;

    port->rl_overhead = rl_overhead;

    if (rdpa_port_is_created(vport))
        tm_tree_set_pck_overhead(vport, rl_overhead, 0);    /* Write packet_overhead to HW gsu (on the fly) */

    return BDMF_ERR_OK;
}

int port_attr_rl_overhead_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    int rc = BDMF_ERR_OK;
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);

    *(int8_t *)val = port->rl_overhead;

    return rc;
}
#endif

/**************************************************************************************
 * mirror_configure_rx_port - Configure RX mirroring on a specific port
 * @port: Port to configure
 * @enable: Enable/disable mirroring
 * @is_cntrl_disable: Disable control packet mirroring for WAN
 * @rx_truncate_size: Truncate mirrored packets to this size (0 = no truncation)
 **************************************************************************************/
static void mirror_configure_rx_port(port_drv_priv_t *port, bdmf_boolean enable, 
    uint32_t is_cntrl_disable, uint16_t rx_truncate_size)
{
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);

    rdd_rx_mirroring_cfg(vport, enable, rx_truncate_size);
    port_rx_exception_cfg(port, EXCEPTION_RX_MIRROR, enable);
    
    /* WAN ports need additional direct mirroring configuration */
    if (PORT_IS_WAN(port))
        rdd_rx_mirroring_direct_cfg(is_cntrl_disable ? 0 : enable);
}

int port_attr_loopback_write_ex(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_port_loopback_t *lb_req = (rdpa_port_loopback_t *)val;
    int rc_id, qm_queue, channel, rc = 0;
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);

    if (lb_req->op == rdpa_loopback_op_remote)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Remote loopback not supported\n");

    if (lb_req->type == rdpa_loopback_type_mac || lb_req->type == rdpa_loopback_type_phy)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "RDPA supports only firmware based loopback\n");

    if (lb_req->type == port->loopback_cfg.type && lb_req->op == port->loopback_cfg.op &&
        lb_req->queue == port->loopback_cfg.queue)
        return 0;

    if (PORT_IS_PON_OR_DSL(port))
    {
        rc = _rdpa_egress_tm_wan_flow_queue_to_rdd(port->type, port->index, lb_req->wan_flow, lb_req->queue, &channel, &rc_id, &qm_queue);
        if (!rc)
            rdd_loopback_wan_flow_set(lb_req->wan_flow);
    }
    else
    {
        rc = _rdpa_egress_tm_lan_port_queue_to_rdd(port->type, port->index, lb_req->queue, &rc_id, &qm_queue);
    }
    if (rc)
       BDMF_TRACE_RET(rc, "Invalid queue ID\n");

    rdd_loopback_queue_set(vport, qm_queue);
    rdd_loopback_cfg(vport, FW_LOOPBACK_EN(lb_req));

    port_rx_exception_cfg(port, EXCEPTION_PORT_FW_LOOPBACK, FW_LOOPBACK_EN(lb_req));

    /* save in private data */
    port->loopback_cfg.type = lb_req->type;
    port->loopback_cfg.op = lb_req->op;
    port->loopback_cfg.queue = lb_req->queue;
    port->loopback_cfg.wan_flow = lb_req->wan_flow;

    return 0;
}

int port_attr_pfc_tx_enable_read(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
#if defined(CONFIG_RUNNER_PFC_TX)
    uint8_t *v = val;
    rdd_ag_us_tm_pfc_tx_enable_get(v);
    return 0;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

int port_attr_pfc_tx_enable_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
#if defined(CONFIG_RUNNER_PFC_TX)
    uint8_t v = *(uint8_t *)val;
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdp_bbh_rx_id_t bbh_id = PORT_OBJECT_BBH_ID_GET(port);
    int rc = 0, i;

    rc = ag_drv_bbh_rx_exc_en_set(bbh_id, v);
    rc = rc ? rc : ag_drv_bbh_rx_pfc_en_set(bbh_id, v);

    rc = rc ? : rdd_ag_us_tm_pfc_tx_enable_set(v);
    /* Clear PFC status if it is disable, to cover current no timer limitation */
    if (v == 0)
    {
        for (i = 0; i < 8; i++)
            rc = rc ? rc : rdd_ag_us_tm_pfc_tx_status_table_set(i, 0);
    }
    return rc;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

int port_attr_pfc_tx_timer_read(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
#if defined(CONFIG_RUNNER_PFC_TX)
    uint32_t *v = val;
    int rc;

    rc = rdd_ag_us_tm_pfc_tx_status_table_get(index, v);
    return rc;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

int port_attr_pfc_tx_timer_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
#if defined(CONFIG_RUNNER_PFC_TX)
    uint32_t *v = (uint32_t *)val;
    int rc;

    rc = rdd_ag_us_tm_pfc_tx_status_table_set(index, *v);

    return rc;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

#if (CHIP_VER < RDP_GEN_100)
int port_destroy_with_pwr_down_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);

    port->port_destroy_with_pwr_down = *(uint32_t *)val;

    return 0;
}

int port_ingress_rate_limit_cfg_ex(port_drv_priv_t *port, rdpa_port_ingress_rate_limit_t *ingress_rate_limit)
{
#if !defined(BCM_DSL_XRDP) && !defined(RDP_UFC)
    bdmf_error_t rc = 0;
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);
    policer_drv_priv_t *policer;

    /* When policer deleted all rate limit values initialized */
    if (!ingress_rate_limit->policer)
    {
        port->ingress_rate_limit.policer = NULL;
        port->ingress_rate_limit.traffic_types = 0;
        rc = rdd_ag_processing_vport_cfg_ex_table_rate_limit_multicast_set(vport, 0);
        rc = rc ? rc : rdd_ag_processing_vport_cfg_ex_table_rate_limit_broadcast_set(vport, 0);
        rc = rc ? rc : rdd_ag_processing_vport_cfg_ex_table_rate_limit_unknown_da_set(vport, 0);
        rc = rc ? rc : rdd_ag_processing_vport_cfg_ex_table_rate_limit_all_traffic_set(vport, 0);
        port_rx_exception_cfg(port, EXCEPTION_PORT_RATE_LIMIT_ALL_TRAFFIC, 0);
        return rc;
    }

    policer = (policer_drv_priv_t *)bdmf_obj_data(ingress_rate_limit->policer);
    if (policer->cfg.type != rdpa_tm_policer_single_token_bucket)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Only single bucket policer type allowed in port ingress_rate_limit!\n");

    if ((ingress_rate_limit->traffic_types) & RDPA_RATE_LIMIT_MASK_UNKNOWN_DA)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Ingress rate limit on unknown DA traffic type is not supported in FC mode!\n");

    /* Write the policer index to VPORT_CFG table */
    rc = rdd_ag_processing_vport_cfg_ex_table_policer_idx_set(vport, policer->hw_index);
    /* Write the traffic types to VPORT_CFG table */
    rc = rc ? rc : rdd_ag_processing_vport_cfg_ex_table_rate_limit_broadcast_set(vport,
                    ((ingress_rate_limit->traffic_types) & RDPA_RATE_LIMIT_MASK_BROADCAST) >> RDPA_RATE_LIMIT_BROADCAST);
    rc = rc ? rc : rdd_ag_processing_vport_cfg_ex_table_rate_limit_multicast_set(vport,
                    ((ingress_rate_limit->traffic_types) & RDPA_RATE_LIMIT_MASK_MULTICAST) >> RDPA_RATE_LIMIT_MULTICAST);
    rc = rc ? rc : rdd_ag_processing_vport_cfg_ex_table_rate_limit_unknown_da_set(vport,
                    ((ingress_rate_limit->traffic_types) & RDPA_RATE_LIMIT_MASK_UNKNOWN_DA) >> RDPA_RATE_LIMIT_UNKNOWN_DA);
    rc = rc ? rc : rdd_ag_processing_vport_cfg_ex_table_rate_limit_all_traffic_set(vport,
                    ((ingress_rate_limit->traffic_types) & RDPA_RATE_LIMIT_MASK_ALL_TRAFFIC) >> RDPA_RATE_LIMIT_ALL_TRAFFIC);
    port_rx_exception_cfg(port, EXCEPTION_PORT_RATE_LIMIT_ALL_TRAFFIC,
                            ((ingress_rate_limit->traffic_types) & RDPA_RATE_LIMIT_MASK_ALL_TRAFFIC) >> RDPA_RATE_LIMIT_ALL_TRAFFIC);

    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_PARM, " Write ingress rate limit configuration failed!\n");
    /* Save configuration */
    port->ingress_rate_limit.traffic_types = ingress_rate_limit->traffic_types;
    port->ingress_rate_limit.policer = ingress_rate_limit->policer;

    return rc;
#else
    BDMF_TRACE_RET(BDMF_ERR_NOT_SUPPORTED, "Ingress rate limit is not supported on this platform\n");
#endif
}
#endif

int port_set_bbh_timer_clock_ex(port_drv_priv_t *port)
{
    rdp_bbh_rx_id_t bbh_id = PORT_OBJECT_BBH_ID_GET(port);

#if (CHIP_VER >= RDP_GEN_100) 
    uint32_t channel = PORT_OBJECT_CHANNEL_GET(port);
#endif

    if (bbh_id == BBH_RX_ID_INVALID)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "port to bbh_id failed\n");
#if (CHIP_VER < RDP_GEN_100)
    if (ag_drv_bbh_rx_flow_ctrl_timer_set(bbh_id, (uint32_t)BBH_TIMER_MIN))
#else
    if (ag_drv_bbh_rx_flow_ctrl_timer_set(bbh_id, channel, (uint16_t)BBH_TIMER_MIN))
#endif
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Flow control timer configuration failed\n");
#if (CHIP_VER >= RDP_GEN_60)
#if (CHIP_VER < RDP_GEN_100)
    if (ag_drv_bbh_rx_flow_ctrl_rnr_en_set(bbh_id, 1))
#else
    if (ag_drv_bbh_rx_flow_ctrl_rnr_en_set(bbh_id, channel, 1))
#endif
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Flow control runner enable failed\n");
#endif
    return 0;
}

#if defined(POLICER_SUPPORT)
static int rdd_vport_ingress_rate_limit_set(rdd_vport_id_t vport, int enable)
{
#if defined(RDP_UFC)
    return rdd_ag_processing_vport_cfg_ex_table_ingress_rate_limit_set(vport, enable);
#else
    return rdd_ag_processing_vport_cfg_table_flow_control_set(vport, enable);
#endif
}
#endif

int port_flow_control_cfg_ex(port_drv_priv_t *port, rdpa_port_flow_ctrl_t *flow_ctrl)
{
    bdmf_error_t rc = BDMF_ERR_OK;
#if !defined(BCM_DSL_XRDP) || defined(RDP_UFC)
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);
    rdp_bbh_rx_id_t bbh_id = PORT_OBJECT_BBH_ID_GET(port);

#if (CHIP_VER >= RDP_GEN_100) 
    uint32_t channel = PORT_OBJECT_CHANNEL_GET(port);
#endif

    if (PORT_IS_EMAC(port))
    {
        {
            rc = rdd_ag_processing_vport_cfg_table_congestion_flow_control_set(vport, flow_ctrl->ingress_congestion);
        }
    }
    rc = (bbh_id == BBH_RX_ID_INVALID) ? BDMF_ERR_INTERNAL : rc;

    if (flow_ctrl->ingress_congestion)
    {
#ifdef FLOW_CTRL_SUPPORT
        /* disable rate limit flow control */
        port_rx_exception_cfg(port, EXCEPTION_PORT_FLOW_CTRL, 0);
#endif
        if (PORT_IS_EMAC(port))
        {
#if (CHIP_VER < RDP_GEN_100)
#if (CHIP_VER >= RDP_GEN_60)
            rc = rc ? rc : ag_drv_bbh_rx_flow_ctrl_rnr_en_set(bbh_id, 1);
#endif
            rc = rc ? rc : ag_drv_bbh_rx_flow_ctrl_timer_set(bbh_id, (uint32_t)((BBH_FREQUENCY / 1000000) * 20));  /* 20 usec */
#else
            rc = rc ? rc : ag_drv_bbh_rx_flow_ctrl_rnr_en_set(bbh_id, channel, 1);
            rc = rc ? rc : ag_drv_bbh_rx_flow_ctrl_timer_set(bbh_id, channel, (uint32_t)((BBH_FREQUENCY / 1000000) * 20));  /* 20 usec */
#endif
        }
    }
    else
    {
        if (PORT_IS_EMAC(port))
        {
#if (CHIP_VER < RDP_GEN_100)
#if (CHIP_VER >= RDP_GEN_60)
            rc = rc ? rc : ag_drv_bbh_rx_flow_ctrl_rnr_en_set(bbh_id, 0);
#endif
            rc = rc ? rc : ag_drv_bbh_rx_flow_ctrl_timer_set(bbh_id, (uint32_t)(0x1000));   /* reset value */
#else
            rc = rc ? rc : ag_drv_bbh_rx_flow_ctrl_rnr_en_set(bbh_id, channel, 0);
            rc = rc ? rc : ag_drv_bbh_rx_flow_ctrl_timer_set(bbh_id, channel, (uint32_t)(0x1000));  /* reset value */
#endif
        }
    }
#endif

    /* Save configuration */
    port->flow_ctrl.ingress_congestion = flow_ctrl->ingress_congestion;

#ifdef FLOW_CTRL_SUPPORT /* flow control not relevant for 63158 chip */
    if (!flow_ctrl->ingress_congestion) {
#if !defined(HW_POLICER_ONLY)
       uint8_t emacs_flow_ctrl_vec;
#else
       policer_cfg_t policer_cfg = {};
       drv_policers_operation_mode_t policer_state;
#endif

       /* Flow Ctrl */
       if (flow_ctrl->rate > 0)
       {
           port_rx_exception_cfg(port, EXCEPTION_PORT_FLOW_CTRL, 1);
           rc = rc ? rc : rdd_vport_ingress_rate_limit_set(vport, 1);
           /* config BBH timer due to rate */
           rc = rc ? rc : port_set_bbh_timer_clock_ex(port);
#if !defined(HW_POLICER_ONLY)
           rc = rc ? rc : rdd_ag_processing_emac_flow_ctrl_rate_set(port->index, flow_ctrl->rate);
           rc = rc ? rc : rdd_ag_processing_emac_flow_ctrl_max_burst_size_set(port->index, flow_ctrl->mbs);
           rc = rc ? rc : rdd_ag_processing_emac_flow_ctrl_threshold_set(port->index, flow_ctrl->threshold);
           rc = rc ? rc : rdd_ag_timer_common_emac_flow_ctrl_budget_budget_set(port->index, drv_policer_rate_to_alloc(flow_ctrl->rate));
           /* In low rates (<10Mbps) need to add budget remainder for policing accuracy */
           if (flow_ctrl->rate < 10000000)
           {
               rc = rc ? rc : rdd_ag_timer_common_fw_policer_budget_remainder_set(port->index, drv_fw_policer_budget_remainder_get(flow_ctrl->rate));
           }
           /* clear the counter */
           rc = rc ? rc : drv_cntr_counter_clr(CNTR_GROUP_EMAC_FLOW_CTRL, port->index);
           /* wake up timer for periodic flow ctrl task if wasn't already waked up and update the vector*/
           rc = rc ? rc : rdd_ag_timer_common_emac_flow_ctrl_vector_get(&emacs_flow_ctrl_vec);
           if (!rc)
           {
               if (!emacs_flow_ctrl_vec)
                   rc = rc ? rc : common_timer_init();
               emacs_flow_ctrl_vec = emacs_flow_ctrl_vec | (1 << port->index);
           }
           rc = rc ? rc : rdd_ag_timer_common_emac_flow_ctrl_vector_set(emacs_flow_ctrl_vec);
           /* Write emac number to SRAM */
#if !defined(RDP_UFC)
           rc = rc ? rc : rdd_ag_processing_vport_cfg_ex_table_emac_idx_set(vport, port->index);
#else
           rc = rc ? rc : rdd_ag_processing_vport_cfg_table_emac_idx_set(vport, port->index);
#endif
#else
           /* check and set policer state  */
           policer_state = drv_policer_state_get();

           switch (policer_state)
           {
           case drv_policers_policers_only:
                BDMF_TRACE_RET(BDMF_ERR_PARM, "cannot assign flow control! all policers are occupied\n");

                break;

           case drv_policers_not_initiated:
           case drv_policers_hybrid_mode_ready:
                drv_policer_flow_control_group_init();
                drv_policer_state_set(drv_policers_hybrid_mode_operated);
                break;

            default:
                break;
           }
           /* Write the policer index to VPORT_CFG_EX table. */
#if (CHIP_VER < RDP_GEN_100)
           rc = rc ? rc : rdd_ag_processing_vport_cfg_ex_table_emac_idx_set(vport, port->index);
            policer_cfg.index = port->index;
#else
           if (vport >= CNPL_POLICER_FLOW_CONTROL_NUM)
               BDMF_TRACE_RET(BDMF_ERR_PARM, "vport %d exceeds flow-control policer count %d\n",
                   (int)vport, CNPL_POLICER_FLOW_CONTROL_NUM);
           rc = rc ? rc : rdd_ag_processing_vport_cfg_ex_table_emac_idx_set(vport, (uint8_t)vport);
           policer_cfg.index = vport + CNPL_POLICER_FLOW_CONTROL_OFFSET;

#endif
           policer_cfg.is_dual = 0;
           policer_cfg.is_fc = 1;
           policer_cfg.committed_burst_size = flow_ctrl->mbs;
           policer_cfg.commited_rate = flow_ctrl->rate;
           /* threshold cannot be negative */
           if (flow_ctrl->mbs >= flow_ctrl->threshold)
           {
               policer_cfg.fc_threshold = flow_ctrl->mbs - flow_ctrl->threshold;
           }
           else
           {
               policer_cfg.fc_threshold = 0;
           }

           rc = rc ? rc : drv_cnpl_flow_control_policer_set(&policer_cfg, port->flow_ctrl.mbs);
           port->flow_ctrl.mbs = flow_ctrl->mbs;
#endif
       }
       else
       {
           /* Reset flow ctrl configuration */
           port_rx_exception_cfg(port, EXCEPTION_PORT_FLOW_CTRL, 0);
           rc = rc ? rc : rdd_vport_ingress_rate_limit_set(vport, 0);
#if !defined(HW_POLICER_ONLY)
           rc = rc ? rc : rdd_ag_timer_common_emac_flow_ctrl_vector_get(&emacs_flow_ctrl_vec);
           if (!rc)
               emacs_flow_ctrl_vec = emacs_flow_ctrl_vec & (0xFF ^ (1 << port->index));
           rc = rc ? rc : rdd_ag_timer_common_emac_flow_ctrl_vector_set(emacs_flow_ctrl_vec);
           rc = rc ? rc : rdd_ag_timer_common_emac_flow_ctrl_budget_budget_set(port->index, 0);
           rc = rc ? rc : rdd_ag_timer_common_fw_policer_budget_remainder_set(port->index, 0);
#else

#if (CHIP_VER < RDP_GEN_100)
           policer_cfg.index = port->index;
#else
           policer_cfg.index = vport + CNPL_POLICER_FLOW_CONTROL_OFFSET;
#endif
           policer_cfg.is_dual = 0;
           policer_cfg.is_fc = 1;
           policer_cfg.committed_burst_size = port->flow_ctrl.mbs;
           policer_cfg.commited_rate = port->flow_ctrl.rate;
           policer_cfg.fc_threshold = port->flow_ctrl.threshold;
           rc = rc ? rc : drv_cnpl_policer_clr(&policer_cfg);
           port->flow_ctrl.mbs = 0;
#endif
       }
       if (rc)
           BDMF_TRACE_RET(BDMF_ERR_PARM, " Write flow control configuration failed!\n");
       /* Save configuration */
       port->flow_ctrl.rate = flow_ctrl->rate;
#if !defined(HW_POLICER_ONLY)
       port->flow_ctrl.mbs = flow_ctrl->mbs;
#endif       
       port->flow_ctrl.threshold = flow_ctrl->threshold;
    }
#endif
    return rc;
}

int port_attr_cpu_meter_write_ex(struct bdmf_object *mo, rdpa_port_meter_t meter_type,
    bdmf_index meter_idx)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);

    if (vport >= PROJ_DEFS_NUMBER_OF_VPORTS)
    {
        BDMF_TRACE_RET_OBJ(BDMF_ERR_INTERNAL, mo, "Can't translate to vport\n");
    }

    return rdd_cpu_reason_per_port_set(meter_type, meter_idx, vport);
}

#if !defined(BCM_DSL_XRDP) && !defined(HW_POLICER_ONLY)
bdmf_error_t common_timer_init(void)
{
    TIMER_COMMON_TIMER_VALUE_STRUCT *entry;
    bdmf_error_t rc = BDMF_ERR_OK;

    entry = RDD_TIMER_COMMON_TIMER_VALUE_PTR(get_runner_idx(timer_common_runner_image));
    RDD_BYTES_2_BITS_WRITE(TIMER_COMMON_PERIOD, entry);

    /* Make sure the timer configured before the cpu weakeup */
    WMB();

    rc = ag_drv_rnr_regs_cfg_cpu_wakeup_set(get_runner_idx(timer_common_runner_image), TIMER_COMMON_THREAD_NUMBER);
    return rc;
}
#endif

int rdpa_port_lag_link_ex(port_drv_priv_t *lag_port)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

void rdpa_port_lag_unlink_ex(port_drv_priv_t *lag_port)
{
    /* XXX: Temporary not supported */
}

#if (CHIP_VER < RDP_GEN_100)
int _rdpa_port_set_linked_bridge_ex(struct bdmf_object *mo, bdmf_object_handle bridge_obj)
{
    return BDMF_ERR_OK;
}
#endif

int rdpa_port_cfg_min_packet_size_set_ex(port_drv_priv_t *port, uint8_t min_packet_size)
{
    uint8_t min_packet_size_tmp;
    uint16_t max_packet_size;
    rdp_bbh_rx_id_t bbh_id = PORT_OBJECT_BBH_ID_GET(port);
    int rc;

    if (bbh_id == BBH_RX_ID_INVALID)
    {
        BDMF_TRACE_DBG("Can't set min packet size; Illegal BBH_ID; port - %s!\n", rdpa_port_descr(port));
    }
#if (CHIP_VER < RDP_GEN_100)
    rc = drv_bbh_rx_pkt_size_get(bbh_id, 0, &min_packet_size_tmp, &max_packet_size);
#else
    rc = drv_bbh_rx_pkt_size_get(bbh_id, &min_packet_size_tmp, &max_packet_size);
#endif
    if (rc)
    {
        BDMF_TRACE_DBG("Can't get min packet size; port - %s!\n", rdpa_port_descr(port));
    }
#if (CHIP_VER < RDP_GEN_100)
    rc = drv_bbh_rx_pkt_size_set(bbh_id, 0, min_packet_size, max_packet_size);
#else
    rc = drv_bbh_rx_pkt_size_set(bbh_id, min_packet_size, max_packet_size);
#endif
    if (rc)
    {
        BDMF_TRACE_DBG("Can't set min packet size; port - %s!\n", rdpa_port_descr(port));
    }
    return BDMF_ERR_OK;
}



#if (CHIP_VER >= RDP_GEN_100)
/* Allocate the shared save-state table on first enable, free it on last disable; refcounted
 * since several ports' mirror sessions can share it concurrently. */
static bdmf_boolean _tx_mirror_agg_ddr_prepare(bdmf_boolean enable)
{
    if (enable)
    {
        if (!tx_mirror_queue_agg_ddr_saved)
        {
            tx_mirror_queue_agg_ddr_saved = (rdpa_egress_tm_agg_ddr_saved_t *)
                bdmf_alloc(sizeof(rdpa_egress_tm_agg_ddr_saved_t) * MAX_TX_QUEUES__NUM_OF);
            if (!tx_mirror_queue_agg_ddr_saved)
            {
                BDMF_TRACE_ERR("Failed to allocate tx_mirror_queue_agg_ddr_saved\n");
                return 0;
            }
            memset(tx_mirror_queue_agg_ddr_saved, 0,
                sizeof(rdpa_egress_tm_agg_ddr_saved_t) * MAX_TX_QUEUES__NUM_OF);
        }
        tx_mirror_q_prev_refcnt++;
        return 1;
    }

    if (!tx_mirror_queue_agg_ddr_saved || !tx_mirror_q_prev_refcnt)
        return 0;
    tx_mirror_q_prev_refcnt--;
    return 1;
}

static void _tx_mirror_agg_ddr_finish(bdmf_boolean enable)
{
    if (!enable && !tx_mirror_q_prev_refcnt)
    {
        bdmf_free(tx_mirror_queue_agg_ddr_saved);
        tx_mirror_queue_agg_ddr_saved = NULL;
    }
}

/* Force/restore aggregation-disable + force-copy-to-DDR on one absolute QM queue index,
 * shared by the WAN and LAN scopes below via tx_mirror_queue_agg_ddr_saved[]. */
static void _tx_mirror_set_agg_and_ddr_copy_one(uint16_t q, bdmf_boolean enable)
{
    qm_q_context q_cfg;

    if (ag_drv_qm_q_context_get(q, &q_cfg) != BDMF_ERR_OK)
        return;

    if (enable)
    {
        if (!tx_mirror_queue_agg_ddr_saved[q].valid)
        {
            tx_mirror_queue_agg_ddr_saved[q].valid = 1;
            tx_mirror_queue_agg_ddr_saved[q].aggregation_disable = q_cfg.aggregation_disable;
            tx_mirror_queue_agg_ddr_saved[q].copy_dec_profile = q_cfg.copy_dec_profile;
        }
        q_cfg.aggregation_disable = 1;
        q_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_COPY_TO_DDR;
    }
    else
    {
        if (tx_mirror_queue_agg_ddr_saved[q].valid)
        {
            q_cfg.aggregation_disable = tx_mirror_queue_agg_ddr_saved[q].aggregation_disable;
            q_cfg.copy_dec_profile = tx_mirror_queue_agg_ddr_saved[q].copy_dec_profile;
        }
        else
        {
            q_cfg.aggregation_disable = 0;
            q_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_LOW;
        }
        /* Reset the sentinel so a later mirror session on this queue re-captures fresh state */
        tx_mirror_queue_agg_ddr_saved[q].valid = 0;
    }
    ag_drv_qm_q_context_set(q, &q_cfg);
}

/* Force/restore aggregation_disable + copy-to-DDR across every US-direction QM queue
 * system-wide, not just the mirrored port's own queues (mirrors _tx_mirror_set_agg_to_wan_queues()) */
static void _tx_mirror_set_agg_and_ddr_copy(uint16_t q_start, uint16_t q_end, bdmf_boolean enable)
{
    uint16_t q;

    if (!_tx_mirror_agg_ddr_prepare(enable))
        return;

    for (q = q_start; q <= q_end; q++)
        _tx_mirror_set_agg_and_ddr_copy_one(q, enable);

    _tx_mirror_agg_ddr_finish(enable);
}

/* Force/restore aggregation-disable + force-copy-to-DDR on a LAN port's own queues, resolved
 * via egress_tm (tm_global_get_phy_port_qm_global_q_base() doesn't match queue_cfg[] here) */
static void _tx_mirror_set_agg_and_ddr_copy_port_queues(port_drv_priv_t *port, bdmf_boolean enable)
{
    bdmf_object_handle sched = port->tm_cfg.sched;
    tm_drv_priv_t *tm;
    uint8_t i;

    if (!sched)
        return;

    if (!_tx_mirror_agg_ddr_prepare(enable))
        return;

    tm = (tm_drv_priv_t *)bdmf_obj_data(sched);

    for (i = 0; i < tm->num_queues; i++)
    {
        uint32_t qm_q_idx;

        if (tm->queue_cfg[i].queue_id == BDMF_INDEX_UNASSIGNED)
            continue;
        if (egress_tm_get_qm_q(sched, i, &qm_q_idx) != BDMF_ERR_OK)
            continue;
        if (qm_q_idx >= MAX_TX_QUEUES__NUM_OF)
            continue;

        _tx_mirror_set_agg_and_ddr_copy_one((uint16_t)qm_q_idx, enable);
    }

    _tx_mirror_agg_ddr_finish(enable);
}

/* Helper function to configure TX mirror RDD settings */
static int _configure_tx_mirror_rdd(port_drv_priv_t *port, rdpa_port_mirror_cfg_t *mirror_cfg,
                                     rdd_vport_id_t tx_vport, bdmf_boolean enable)
{
    int rc = BDMF_ERR_OK;
    rdd_vport_id_t rx_vport = PORT_OBJECT_VPORT_GET(port);
    uint8_t mirror_mode = enable ? MIRROR_MODE_ALL : MIRROR_MODE_DISABLED;

    if (rx_vport >= PROJ_DEFS_NUMBER_OF_VPORTS)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Port %s has invalid vport %d\n", rdpa_port_descr(port), rx_vport);

    /* Based on tx_vport alone (not gated by enable): on disable this is the vport being un-mirrored
     * from, and it must be checked too - tm_global_get_qm_base_address() below dereferences the
     * vport's TM/QM tree without a NULL check, and CPU vports have no such tree. */
    bdmf_boolean is_cpu = (tx_vport >= RDD_CPU0_VPORT) && (tx_vport <= RDD_CPU_MIRROR_VPORT);
    uint16_t queue_idx = is_cpu ? QM_QUEUE_CPU_RX_NORMAL : tm_global_get_qm_base_address(tx_vport, 0);
    uint16_t truncate_size = enable ? mirror_cfg->tx_truncate_size : 0;

    /* The tx_ref_cntr is used in is_tx_mirror_active(), so keep it updated.
     * Decrement before disable */
    if (!enable && mirroring_cfg.tx_ref_cntr > 0)
        mirroring_cfg.tx_ref_cntr--;

    /* Force copy-to-DDR on truncate to a non-CPU destination (EH patching requires DDR); the
     * CPU-mirror case is handled below by _tx_mirror_set_agg_and_ddr_copy() instead */
    if (enable ? (!is_cpu && truncate_size) : (mirroring_cfg.tx_mirror_copy_to_ddr_prev[rx_vport] != -1))
    {
        uint32_t qm_global_q_base;
        uint16_t qm_num_queues;

        if (tm_global_get_phy_port_qm_global_q_base(rx_vport, 0, &qm_global_q_base, &qm_num_queues) == 0)
        {
            uint16_t q;

            for (q = 0; q < qm_num_queues; q++)
            {
                uint16_t rdp_q_idx = (uint16_t)(qm_global_q_base + q);
                qm_q_context q_cfg;


                if (ag_drv_qm_q_context_get(rdp_q_idx, &q_cfg) != BDMF_ERR_OK)
                    continue;

                if (enable)
                {
                    if (mirroring_cfg.tx_mirror_copy_to_ddr_prev[rx_vport] == -1)
                        mirroring_cfg.tx_mirror_copy_to_ddr_prev[rx_vport] = (int32_t)q_cfg.copy_dec_profile;
                    q_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_COPY_TO_DDR;
                }
                else
                {
                    q_cfg.copy_dec_profile = (mirroring_cfg.tx_mirror_copy_to_ddr_prev[rx_vport] >= 0) ?
                        (uint8_t)mirroring_cfg.tx_mirror_copy_to_ddr_prev[rx_vport] : QM_COPY_DEC_PROFILE_LOW;
                }
                ag_drv_qm_q_context_set(rdp_q_idx, &q_cfg);
            }
            if (!enable)
                mirroring_cfg.tx_mirror_copy_to_ddr_prev[rx_vport] = -1;
        }
    }

    /* Mirroring to CPU also disables aggregation and forces copy-to-DDR: system-wide for a
     * WAN mirrored port, on the port's own queues only for LAN */
    if (is_cpu)
    {
        if (PORT_IS_WAN(port))
            _tx_mirror_set_agg_and_ddr_copy(drv_qm_get_us_start(), drv_qm_get_us_end(), enable);
        else
            _tx_mirror_set_agg_and_ddr_copy_port_queues(port, enable);
    }

    if (!PORT_IS_PON_OR_DSL(port))
    {
        rc = rdd_tx_mirroring_cfg(rx_vport, 0, rx_vport, mirror_mode, queue_idx, is_cpu, truncate_size);
    }
    else
    {
        int tcont_idx;
        for (tcont_idx = 0; tcont_idx <= CRDP_TM_DEFS_TCONT_ID_MIRROR_MAX; tcont_idx++)
        {
            rc = rc ? rc : rdd_tx_mirroring_cfg(rx_vport, tcont_idx, TX_MIRRORS_TCONTS_OFFSET + tcont_idx, mirror_mode,
                                    queue_idx, is_cpu, truncate_size);
        }
    }

    /* Increment after successful enable */
    if (rc == 0 && enable)
        mirroring_cfg.tx_ref_cntr++;

    return rc;
}

#if defined(SCORE_SUPPORT)
static int _configure_tx_mirroring_for_wired_qstat(port_drv_priv_t *port, bdmf_boolean enable)
{
    int rc = BDMF_ERR_OK;
    rdd_vport_id_t rx_vport = PORT_OBJECT_VPORT_GET(port);
    uint8_t mirror_mode = enable ? MIRROR_MODE_SELECTIVE : MIRROR_MODE_DISABLED;

    if (port->type == rdpa_port_emac)
    {
        rc = rdd_tx_mirroring_cfg(rx_vport, 0, rx_vport, mirror_mode, QM_QUEUE_DATA_TRACE, 0, 0);
    }
    else /* PON port */
    {
        int tcont_idx;

        for (tcont_idx = 0; tcont_idx <= CRDP_TM_DEFS_TCONT_ID_MIRROR_MAX; tcont_idx++)
        {
            rc = rc ? rc : rdd_tx_mirroring_cfg(rx_vport, tcont_idx, TX_MIRRORS_TCONTS_OFFSET + tcont_idx, mirror_mode, QM_QUEUE_DATA_TRACE, 0, 0);
        }
    }

    return rc;
}

/* QSTAT uses TX Mirroring infrastructure to send a copy of the transmitted packet to the data trace queue.
 * When enabling or disabling QSTAT this function should be called to configure the TX Mirroring infrastructure
 * for wired QSTAT. QSTAT and Mirroring must not be enabled simultaneously.
 */
int configure_tx_mirroring_for_wired_qstat(bdmf_boolean enable)
{
    struct bdmf_object *mo;
    port_drv_priv_t *port;
    int i, rc;

    for (i = RDD_VPORT_FIRST; i < PROJ_DEFS_NUMBER_OF_VPORTS; i++)
    {
        mo = port_objects[i];

        if (!mo)
            continue;

        port = (port_drv_priv_t *)bdmf_obj_data(mo);

        /* Wired QSTAT is applicable for PON and EMAC ports only */
        if ((port->type != rdpa_port_emac) && (!PORT_IS_PON(port)))
            continue;

        rc = _configure_tx_mirroring_for_wired_qstat(port, enable);
        if (rc)
            goto _configure_wired_qstat_abort;
    }

    return 0;

_configure_wired_qstat_abort:

    if (enable)
    {
        /* failed to enable wired QSTAT TX Mirroring, disable what was enabled */
        for (i--; i >= RDD_VPORT_FIRST; i--)
        {
            mo = port_objects[i];

            if (!mo)
                continue;

            port = (port_drv_priv_t *)bdmf_obj_data(mo);

            if ((port->type != rdpa_port_emac) && (!PORT_IS_PON(port)))
                continue;

            _configure_tx_mirroring_for_wired_qstat(port, 0);
        }
        BDMF_TRACE_ERR("Failed to enable wired QSTAT TX Mirroring\n");
    }
    else
    {
        BDMF_TRACE_ERR("Failed to disable wired QSTAT TX Mirroring\n");
    }

    return rc;
}
#endif
#endif

/**
 * mirror_update_ref_counter - Update mirror reference counter for port change
 * @port: Source port
 * @new_dst_port: New destination port
 * @is_rx: True for RX mirror, false for TX mirror
 *
 * Returns: 0 if update allowed, error if not allowed
 */
static int mirror_update_ref_counter(port_drv_priv_t *port, bdmf_object_handle new_dst_port, bdmf_boolean is_rx)
{
    bdmf_object_handle *cfg_dst_port = is_rx ? &mirroring_cfg.port_mirror_cfg.rx_dst_port : &mirroring_cfg.port_mirror_cfg.tx_dst_port;
    bdmf_object_handle port_dst = is_rx ? port->mirror_cfg.rx_dst_port : port->mirror_cfg.tx_dst_port;
    uint32_t *ref_cntr = is_rx ? &mirroring_cfg.rx_ref_cntr : &mirroring_cfg.tx_ref_cntr;
    const char *dir = is_rx ? "RX" : "TX";

    bdmf_boolean already_mirrored = (*cfg_dst_port == new_dst_port);
    bdmf_boolean mirror_active = (*ref_cntr != 0);

    if (already_mirrored || !mirror_active)
    {
        (*ref_cntr)++;
        return 0;
    }

    /* Check if we can switch to a new port */
    if (*ref_cntr == 1 && *cfg_dst_port == port_dst)
        return 0;

    BDMF_TRACE_RET(BDMF_ERR_PARM, "Cannot change already configured %s mirror port %s\n", dir,
        ((port_drv_priv_t *)bdmf_obj_data(*cfg_dst_port))->name);
}


/**
 * mirror_configure_tx - Configure TX mirroring for a port (enable or disable)
 * @port: Source port
 * @new_port_mirror: New mirror configuration (NULL tx_dst_port disables mirroring)
 * @rdd_mirroring_cfg: RDD mirroring config
 *
 * Handles both enabling and disabling TX mirroring based on configuration.
 * Returns: 0 on success, error code otherwise
 */
int mirror_configure_tx(port_drv_priv_t *port, rdpa_port_mirror_cfg_t *new_port_mirror,
    rdd_mirroring_cfg_t *rdd_mirroring_cfg)
{
    int rc = BDMF_ERR_OK;
    bdmf_boolean dst_port_changed = (port->mirror_cfg.tx_dst_port != new_port_mirror->tx_dst_port);
#if (CHIP_VER < RDP_GEN_100) /* CRDP-TODO SWBCACPE-71598 */
    tx_mirror_agg_t mirror_agg = {};
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);
    int wlan_radio_idx = PORT_IS_WLAN(port) ? (int)port->index : -1;
#else
    port_drv_priv_t *tx_port;
    rdd_vport_id_t tx_vport;
#endif

    /* No change needed */
    if (!dst_port_changed && port->mirror_cfg.tx_truncate_size == new_port_mirror->tx_truncate_size)
        return BDMF_ERR_OK;

#if (CHIP_VER < RDP_GEN_100)

    if (vport >= PROJ_DEFS_NUMBER_OF_VPORTS)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Port %s has invalid vport %d\n", rdpa_port_descr(port), vport);

    /* Handle disabling existing TX mirror */
    if (!new_port_mirror->tx_dst_port && port->mirror_cfg.tx_dst_port)
    {
        if (!port->mirror_cfg.tx_dst_port)
        {
            BDMF_TRACE_RET(BDMF_ERR_PARM, "Port %s not configured for TX mirroring\n", rdpa_port_descr(port));
        }

        BUG_ON(mirroring_cfg.tx_ref_cntr == 0);
        mirroring_cfg.tx_ref_cntr--;
        
        rdd_mirroring_set_tx_src_en(PORT_IS_EMAC(port), wlan_radio_idx, 
            PORT_OBJECT_BBH_ID_GET(port), ALL_DS_CORES, 0);

#if defined(CONFIG_CPU_TX_MIRROR)
        if (mirroring_cfg.port_mirror_cfg.tx_dst_port)
        {
            port_drv_priv_t *mirror_port = (port_drv_priv_t *)bdmf_obj_data(mirroring_cfg.port_mirror_cfg.tx_dst_port);
            if (PORT_OBJECT_VPORT_GET(mirror_port) == RDD_CPU_MIRROR_VPORT)
            {
                mirror_agg.if_change_agg = 1;
                mirror_agg.dont_agg_val = 0;
                if (PORT_IS_WAN(port))
                    _tx_mirror_set_agg_to_wan_queues(port, &mirror_agg);
            }
        }
#endif

        if (!mirroring_cfg.tx_ref_cntr)
        {
            rdd_mirror_tx_disable();
            rdd_tx_mirroring_cfg(rdd_mirroring_cfg, vport, 0, 0);
            mirroring_cfg.port_mirror_cfg.tx_dst_port = NULL;
        }

#ifdef US_BYPASS_DDR_COPY
        if (mirroring_cfg.tx_mirror_copy_to_ddr_prev[vport] != -1)
        {
            _tx_mirror_set_copy_to_ddr(port, 0, &mirror_agg);
        }
#else  
        if (mirroring_cfg.tx_mirror_copy_to_ddr_prev[vport] != -1 && !PORT_IS_WAN(port))
        {
            _tx_mirror_set_copy_to_ddr(port, 0, &mirror_agg);
        }
#endif
    }
    /* Handle enabling new TX mirror */
    else if (new_port_mirror->tx_dst_port)
    {
        if (dst_port_changed)
        {
            rc = mirror_update_ref_counter(port, new_port_mirror->tx_dst_port, TX_MIRRORING);
            if (rc)
                return rc;
        }

        /* Apply enable configuration */
        if (mirroring_cfg.tx_ref_cntr)
        {
            rdd_tx_mirroring_cfg(rdd_mirroring_cfg, vport, 1, new_port_mirror->tx_truncate_size);
            mirroring_cfg.port_mirror_cfg.tx_dst_port = new_port_mirror->tx_dst_port;
            rdd_mirroring_set_tx(rdd_mirroring_cfg);

#if defined(CONFIG_CPU_TX_MIRROR)
            if (rdd_mirroring_cfg->tx_dst_vport == RDD_CPU_MIRROR_VPORT)
            {
                mirror_agg.dont_agg_val = 1;
                mirror_agg.if_change_agg = 1;
                if (PORT_IS_WAN(port))
                    _tx_mirror_set_agg_to_wan_queues(port, &mirror_agg);
            }
#endif
            _tx_mirror_set_copy_to_ddr(port, 1, &mirror_agg);
        }
    }

#ifdef DCL_SUPPORT
    tm_dcl_tx_mirror_set();
#endif
    return rc;

#else /* CHIP_VER >= RDP_GEN_100 */
    /* Disable existing mirror if destination changed */
    if (dst_port_changed && port->mirror_cfg.tx_dst_port)
    {
        tx_port = (port_drv_priv_t *)bdmf_obj_data(port->mirror_cfg.tx_dst_port);
        tx_vport = PORT_OBJECT_VPORT_GET(tx_port);
        rc = _configure_tx_mirror_rdd(port, &port->mirror_cfg, tx_vport, 0);
    }

    /* Enable new mirror */
    if (new_port_mirror->tx_dst_port)
    {
        tx_port = (port_drv_priv_t *)bdmf_obj_data(new_port_mirror->tx_dst_port);
        tx_vport = PORT_OBJECT_VPORT_GET(tx_port);
        rc = _configure_tx_mirror_rdd(port, new_port_mirror, tx_vport, 1);
    }

    return rc;
#endif
}

/**
 * mirror_configure_rx - Configure RX mirroring for a port (enable or disable)
 * @port: Source port
 * @new_port_mirror: New mirror configuration (NULL rx_dst_port disables mirroring)
 * @rdd_mirroring_cfg: RDD mirroring config
 *
 * Handles both enabling and disabling RX mirroring based on configuration.
 * Returns: 0 on success, error code otherwise
 */
int mirror_configure_rx(port_drv_priv_t *port, rdpa_port_mirror_cfg_t *new_port_mirror,
    rdd_mirroring_cfg_t *rdd_mirroring_cfg)
{
    int rc;
    bdmf_boolean dst_port_changed;
    bdmf_boolean cntrl_disable_changed;
    bdmf_boolean truncate_size_changed;
    bdmf_boolean cfg_changed;

    /* Calculate what changed */
    dst_port_changed = (port->mirror_cfg.rx_dst_port != new_port_mirror->rx_dst_port);
    cntrl_disable_changed = (new_port_mirror->is_cntrl_disable != port->mirror_cfg.is_cntrl_disable) && PORT_IS_WAN(port);
    truncate_size_changed = (new_port_mirror->rx_truncate_size != port->mirror_cfg.rx_truncate_size);
#if defined(RDP_UFC) && defined(CONFIG_BCM_TCONT)
    bdmf_boolean rx_gem_changed = (new_port_mirror->rx_gem != port->mirror_cfg.rx_gem) && PORT_IS_WAN(port) && PORT_IS_GPON(port);
#else
    bdmf_boolean rx_gem_changed = 0;
#endif
    cfg_changed = new_port_mirror->rx_dst_port && (cntrl_disable_changed || truncate_size_changed || rx_gem_changed);

    /* If only settings changed (not destination), reconfigure and return */
    if (!dst_port_changed)
    {
        if (cfg_changed)
        {
            mirror_configure_rx_port(port, 1, new_port_mirror->is_cntrl_disable, new_port_mirror->rx_truncate_size);
            if (rx_gem_changed && mirroring_cfg.rx_ref_cntr)
            {
#if defined(RDP_UFC) && defined(CONFIG_BCM_TCONT)
                mirroring_cfg.port_mirror_cfg.rx_gem = new_port_mirror->rx_gem;
#endif
                rdd_mirroring_set_rx(rdd_mirroring_cfg);
            }
        }
        return BDMF_ERR_OK;
    }

    /* Handle disabling RX mirror */
    if (!new_port_mirror->rx_dst_port && port->mirror_cfg.rx_dst_port)
    {
        if (!port->mirror_cfg.rx_dst_port)
        {
            BDMF_TRACE_RET(BDMF_ERR_PARM, "Port %s not configured for RX mirroring\n", rdpa_port_descr(port));
        }

        BUG_ON(mirroring_cfg.rx_ref_cntr == 0);
        mirroring_cfg.rx_ref_cntr--;
        mirror_configure_rx_port(port, 0, 0, 0);
        
        if (!mirroring_cfg.rx_ref_cntr)
        {
            mirroring_cfg.port_mirror_cfg.rx_dst_port = NULL;
            mirroring_cfg.port_mirror_cfg.rx_gem = -1;
        }
    }
    /* Handle enabling new RX mirror */
    else if (new_port_mirror->rx_dst_port)
    {
        rc = mirror_update_ref_counter(port, new_port_mirror->rx_dst_port, RX_MIRRORING);
        if (rc)
            return rc;

        /* Apply port configuration */
        mirror_configure_rx_port(port, 1, new_port_mirror->is_cntrl_disable, new_port_mirror->rx_truncate_size);

        /* Update global config and RDD if mirroring is active */
        if (mirroring_cfg.rx_ref_cntr)
        {
            mirroring_cfg.port_mirror_cfg.rx_dst_port = new_port_mirror->rx_dst_port;
            mirroring_cfg.port_mirror_cfg.rx_gem = new_port_mirror->rx_gem;
            rdd_mirroring_set_rx(rdd_mirroring_cfg);
        }
    }

    return BDMF_ERR_OK;
}

int port_attr_def_flow_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

int port_attr_def_flow_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

static void _delete_mirrors_from_all_ports(bdmf_boolean is_rx_mirror)
{
    bdmf_object_handle next_port_obj = NULL;
    port_drv_priv_t *next_port;
    rdd_mirroring_cfg_t rdd_mirroring_cfg;
    rdpa_port_mirror_cfg_t disable_cfg = {};
    disable_cfg.rx_gem = -1;

    while (1)
    {
        next_port_obj = bdmf_get_next(rdpa_port_drv(), next_port_obj, NULL);
        if (!next_port_obj)
            break;

        next_port = (port_drv_priv_t *)bdmf_obj_data(next_port_obj);
        if (is_rx_mirror)
        {
           if (next_port->mirror_cfg.rx_dst_port)
           {
               /* Configure RDD and call RX configure with NULL dst_port to disable */
               mirror_configure_rdd_config(next_port, &disable_cfg, &rdd_mirroring_cfg);
               mirror_configure_rx(next_port, &disable_cfg, &rdd_mirroring_cfg);
               next_port->mirror_cfg.rx_dst_port = NULL;
               next_port->mirror_cfg.rx_gem = -1;
           }
        }
        else
        {
           if (next_port->mirror_cfg.tx_dst_port)
           {
               /* Configure RDD and call TX configure with NULL dst_port to disable */
               mirror_configure_rdd_config(next_port, &disable_cfg, &rdd_mirroring_cfg);
               mirror_configure_tx(next_port, &disable_cfg, &rdd_mirroring_cfg);
               next_port->mirror_cfg.tx_dst_port = NULL;
           }
        }
    }
    if (is_rx_mirror)
    {
        mirroring_cfg.port_mirror_cfg.rx_dst_port = NULL;
        mirroring_cfg.port_mirror_cfg.rx_gem = -1;
    }
    else
        mirroring_cfg.port_mirror_cfg.tx_dst_port = NULL;
}

int rdpa_port_reconfig_rx_mirroring_ex(port_drv_priv_t *port)
{
    rdd_mirroring_cfg_t rdd_mirroring_cfg;
    int rc;

    rc = mirror_configure_rdd_config(port, &(port->mirror_cfg), &rdd_mirroring_cfg);
    if (!rc)
    {
        mirror_configure_rx_port(port, (port->mirror_cfg.rx_dst_port != NULL), port->mirror_cfg.is_cntrl_disable, port->mirror_cfg.rx_truncate_size);

        if (port->mirror_cfg.rx_dst_port)
            rdd_mirroring_set_rx(&rdd_mirroring_cfg);
    }
    return rc;
}

#if (CHIP_VER < RDP_GEN_100)

#if defined(BCM_PON_XRDP) && !defined(RDP_UFC)
static int _pbit_to_dp_map_rdd_set(port_drv_priv_t *port)
{
    int i;
    uint8_t map = 0;
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);

    for (i = 0; i < 8; i++)
    {
        if (port->pbit_to_dp_map[i] == rdpa_discard_prty_high)
            map |= (1 << i);
    }
    return rdd_ag_processing_vport_pbit_to_discard_prio_vector_set(vport, map);
}
#endif

int port_attr_pbit_to_dp_map_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
#if defined(BCM_PON_XRDP) && !defined(RDP_UFC)
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_discard_prty dp = *(rdpa_discard_prty *)val;

    port->pbit_to_dp_map[index] = dp;
    if (mo->state == bdmf_state_active)
        return _pbit_to_dp_map_rdd_set(port);

    return 0;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

int port_attr_mac_write_ex(struct bdmf_object *mo, bdmf_mac_t *mac)
{
    return BDMF_ERR_OK;
}
extern void drv_sbpm_free_prefetch_buffers_per_bbh_rx(int bbh_id);


/* "port_destroy" driver callback */
void port_destroy_ex(struct bdmf_object *mo)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdd_vport_cfg_entry_t vport_cfg_entry;
    int i;

    uint8_t cntr_id = RX_FLOW_CNTR_GROUP_INVLID_CNTR;
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);

#if !defined(RDP_UFC)
    bdmf_index flow_index = rdpa_port_rx_flow_index_get(vport, !PORT_IS_PON_OR_DSL(port));
    RX_FLOW_ENTRY_STRUCT rx_flow_entry = {};
#endif

#ifndef RDP_SIM
    bbh_rx_counters_t bbh_rx_counters = {};
    bbh_tx_counters_t bbh_tx_counters = {};
    rdd_vport_pm_counters_t rdd_port_counters = {};

    if (PORT_OBJECT_BBH_ID_GET(port) != BBH_RX_ID_INVALID)
    {
        /* clear hw port counters by clear on read*/
        bbh_id_e bbh_id_tx;
        read_stat_from_hw(port, &rdd_port_counters, &bbh_rx_counters, &bbh_tx_counters, &bbh_id_tx);
    }
#endif

#if defined(GENERIC_CLASS_EXTRA_LKP)
    port_generic_class_extra_lkp_on_port_teardown(mo);
#endif

    /* dealloc rx flow counter */
    if (!PORT_IS_PON_OR_DSL(port))
    {
#if defined(RDP_UFC)
            rdd_ag_processing_vport_cfg_table_cntr_id_get(vport, &cntr_id);
#else
            rdd_rx_flow_entry_get(flow_index, &rx_flow_entry);
            cntr_id = rx_flow_entry.cntr_id;
#endif /*if defined(RDP_UFC)*/
    }
    else
    {
#if defined(RDP_UFC)
        rdd_ag_processing_vport_cfg_table_cntr_id_get(vport, &cntr_id);
#endif
    }

    if (cntr_id != RX_FLOW_CNTR_GROUP_INVLID_CNTR)
    {
        drv_cntr_counter_dealloc(CNTR_GROUP_RX_FLOW, cntr_id);
    }


#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
    if (PORT_IS_BOND(port))
        port_lag_del_hash(port);
#endif

    /* unconfigure ingress filters */
    for (i = 0; i < RDPA_FILTER_MAX; i++)
    {
        rdpa_filter_ctrl_t ctrl = {};

        if (!port->ingress_filters[i].enabled)
            continue;
        ingress_filter_entry_set((rdpa_filter)i, mo, port->ingress_filters, &ctrl,
            &port->ingress_filters_profile);
    }

    /* delete ingress_filter profile */
    rdpa_filter_obj_delete_notify_ex(mo);
    /* Delete ingress filters */
    memset(port->ingress_filters, 0, sizeof(port->ingress_filters));
    port->ingress_filters_profile = INVALID_PROFILE_IDX;

#if defined(GHOST_REPORTING_TIMER_INTERVAL_IN_USEC) && defined(EPON)
    if (PORT_IS_PON(port))
    {
        /* disable ghost reporting task */
        rdd_ghost_reporting_set_disable(1);

        if (PORT_IS_EPON(port))
        {
            uint8_t bbh_queue = 0;
    
            /* reset the BBH TX ingress and egress counters, after a delay to avoid a race */
            bdmf_usleep(GHOST_REPORTING_TIMER_INTERVAL_IN_USEC);
            RDD_BYTE_1_BITS_WRITE_G(0, RDD_BBH_TX_INGRESS_COUNTER_TABLE_ADDRESS_ARR, bbh_queue);
            RDD_BYTE_1_BITS_WRITE_G(0, RDD_BBH_TX_EGRESS_REPORT_COUNTER_TABLE_ADDRESS_ARR, bbh_queue);
        }
    }
#endif

    memset(&vport_cfg_entry, 0, sizeof(rdd_vport_cfg_entry_t));

    if (PORT_IS_PHYSICAL(port))
    {
        /* reset vport and vport_ex contexts */
        rdd_ag_processing_vport_cfg_entry_set(vport, &vport_cfg_entry);
#if !defined(RDP_UFC) && !defined(BCM_DSL_XRDP) /* 4GEN PON */
        rdd_ag_processing_vport_cfg_ex_table_set(vport, 0, 0, INVALID_PROFILE_IDX, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
#endif
    }

    if (port->mac_addr_idx != BDMF_INDEX_UNASSIGNED && global_mac_addr_idx_is_set[port->mac_addr_idx] == 1)
    {
        global_mac_addr_idx_is_set[port->mac_addr_idx] = 0;
    }

    /* Reset flow ctrl configuration */
    port_rx_exception_cfg(port, 0xffffffff, 0);
#if defined(POLICER_SUPPORT)
    if (PORT_IS_PHYSICAL(port))
        rdd_vport_ingress_rate_limit_set(vport, 0);
#endif

#if !defined(HW_POLICER_ONLY) && defined(FLOW_CTRL_SUPPORT)
    {
        uint8_t emacs_flow_ctrl_vec;

        rdd_ag_timer_common_emac_flow_ctrl_vector_get(&emacs_flow_ctrl_vec);
        emacs_flow_ctrl_vec = emacs_flow_ctrl_vec & (0xFF ^ (1 << port->index));
        rdd_ag_timer_common_emac_flow_ctrl_vector_set(emacs_flow_ctrl_vec);
    }
#endif
#if !defined(RDP_UFC) && !defined(BCM_DSL_XRDP) /* 4GEN PON */
    if (PORT_IS_PON(port))
    {
        uint32_t bbh_table_index = 0;
        uint32_t ingress_counter, egress_counter;

        RDD_BBH_QUEUE_DESCRIPTOR_INGRESS_COUNTER_READ_G(ingress_counter, RDD_US_TM_BBH_QUEUE_TABLE_ADDRESS_ARR, bbh_table_index);
        RDD_BYTE_1_BITS_READ_G(egress_counter, RDD_US_TM_WAN_0_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS_ARR, bbh_table_index);

        /* should be good enough for PON and AE, as only 1st value gets overwrtten */
        RDD_BYTE_1_BITS_WRITE_G(ingress_counter, RDD_BACKUP_BBH_INGRESS_COUNTERS_TABLE_ADDRESS_ARR, 0);
        RDD_BYTE_1_BITS_WRITE_G(egress_counter, RDD_BACKUP_BBH_EGRESS_COUNTERS_TABLE_ADDRESS_ARR, 0);
    }
#endif
    /* disable tx flow */
    if (!PORT_IS_PON_OR_DSL(port))
        rdd_tx_flow_enable(PORT_OBJECT_VPORT_GET(port), rdpa_dir_ds, 0);

#if (CHIP_VER >= RDP_GEN_100)
    if (PORT_IS_CPU_BOUND(port) == 0)
    {
        /* disable egress data path */
        data_path_set_crdp_port_cfg(vport, port->speed, port->type, IS_TX, UNCONFIGURE_DISABLE);
    }
#endif

#if defined(MULTIPLE_BBH_TX_LAN)
    if (PORT_IS_PHYSICAL(port))
    {
        rdd_bbh_queue_to_bbh_queue_desc_mapping_clr(port->type, port->index, port_mapping_bbh_queue_get(port->type, port->index));                                   
    }
#endif

    /* clean mirroring configuration if was set*/
    if (port->mirror_cfg.rx_dst_port || port->mirror_cfg.tx_dst_port)
    {
        rdd_mirroring_cfg_t rdd_mirroring_cfg;
        rdpa_port_mirror_cfg_t disable_mirror = {0};
        disable_mirror.rx_gem = -1;
        
        mirror_configure_rdd_config(port, &disable_mirror, &rdd_mirroring_cfg);
        
        if (port->mirror_cfg.rx_dst_port)
        {
            mirror_configure_rx(port, &disable_mirror, &rdd_mirroring_cfg);
            port->mirror_cfg.rx_dst_port = NULL;
            port->mirror_cfg.rx_gem = -1;
        }
        
        if (port->mirror_cfg.tx_dst_port)
        {
            mirror_configure_tx(port, &disable_mirror, &rdd_mirroring_cfg);
            port->mirror_cfg.tx_dst_port = NULL;
        }
    }

    if (mirroring_cfg.port_mirror_cfg.rx_dst_port)
    {
        port_drv_priv_t *rx_mirror_port = (port_drv_priv_t *)bdmf_obj_data(mirroring_cfg.port_mirror_cfg.rx_dst_port);

        /* check if deleted port is rx mirroring one*/
        if (port->index == rx_mirror_port->index)
        {
            _delete_mirrors_from_all_ports(1);
        }
    }

#if (CHIP_VER < RDP_GEN_100)
    if (mirroring_cfg.port_mirror_cfg.tx_dst_port)
    {
        port_drv_priv_t *tx_mirror_port = (port_drv_priv_t *)bdmf_obj_data(mirroring_cfg.port_mirror_cfg.tx_dst_port);

        /* check if deleted port is tx mirroring one*/
        if (port->index == tx_mirror_port->index)
        {
            _delete_mirrors_from_all_ports(0);
        }
    }
#endif

    mirroring_cfg.tx_mirror_copy_to_ddr_prev[PORT_OBJECT_VPORT_GET(port)] = -1; /* -1 - prev value is not set */

#if CHIP_VER >= RDP_GEN_62
    /* store GBE counters for dynamic WAN handling*/
    if ((port->is_wan) && (port->type == rdpa_port_emac))
        rdd_wan_bbh_queue_store_counters();
#endif



    if (PORT_IS_PHYSICAL(port))
        rdpa_port_clear_all_accumulative_stats(vport);

/* port sbpm prefetch release, knonw to be required in 6888,6837,68375,68565*/
    if ((PORT_IS_PHYSICAL(port)) && (port->port_destroy_with_pwr_down == 1))
    {
        drv_sbpm_free_prefetch_buffers_per_bbh_rx(PORT_OBJECT_BBH_ID_GET(port));
    }
}

int port_attr_pkt_size_stat_en_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size)
{
#if defined(BCM_PON_XRDP)
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    int rc;
    bdmf_boolean pkt_size_stat_en, pkt_size_stat_en_prev;

    if (PORT_IS_EMAC(port))
        BDMF_TRACE_RET(BDMF_ERR_NOT_SUPPORTED, "Supported only for WAN non GBE port\n");

#if defined(RDP_UFC)
    rc = rdd_ag_processing_vport_cfg_table_port_dbg_stat_en_get(PORT_OBJECT_VPORT_GET(port), &pkt_size_stat_en_prev);
#else
    rc = rdd_ag_processing_vport_cfg_ex_table_port_dbg_stat_en_get(PORT_OBJECT_VPORT_GET(port), &pkt_size_stat_en_prev);
#endif

    if (rc)
        return rc;

    if (!pkt_size_stat_en_prev && *(bdmf_boolean *)val)
        rdpa_port_clear_octets_counters(PORT_OBJECT_VPORT_GET(port));

    pkt_size_stat_en = *(bdmf_boolean *)val;
    port_rx_exception_cfg(port, EXCEPTION_PORT_DBG_EN, pkt_size_stat_en);
#if defined(RDP_UFC)
    rc = rdd_ag_processing_vport_cfg_table_port_dbg_stat_en_set(PORT_OBJECT_VPORT_GET(port), pkt_size_stat_en);
#else
    rc = rdd_ag_processing_vport_cfg_ex_table_port_dbg_stat_en_set(PORT_OBJECT_VPORT_GET(port), pkt_size_stat_en);
#endif
    RDD_TX_EXCEPTION_ENTRY_DBG_STAT_EN_WRITE_G(pkt_size_stat_en, RDD_TX_EXCEPTION_ADDRESS_ARR, 0);
    port->pkt_size_stat_en = pkt_size_stat_en;

#ifdef DCL_SUPPORT
    tm_dcl_pkt_size_stat_set(pkt_size_stat_en);
#endif

    return rc;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}


/* "port_attr_uninit_ex" attribute "write" callback */
int port_attr_uninit_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
#if defined(BCM_PON_XRDP)
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    int rc = 0;
    bdmf_boolean port_empty = 1;
    rdp_bbh_rx_id_t bbh_id;

     /* function called before starting destroying a port and egress Tm*/
     /* disable BBH Rx for port*/
     bbh_id = PORT_OBJECT_BBH_ID_GET(port);
     if (bbh_id != BBH_RX_ID_INVALID)
     {
         ag_drv_bbh_rx_general_configuration_enable_set(bbh_id, 0, 0);
     }

     /*  wait Xms to packets in the system to be processed */
     bdmf_msleep(100);

     /* validate system is clean */
     if (port->tm_cfg.sched)
     {
        rc = egress_tm_is_empty_on_channel(port->tm_cfg.sched, &port_empty);
        BDMF_TRACE_DBG("port is_empty = %d\n", port_empty);
     }

     if (rc)
        return rc;

     if (port_empty)
        return 0;
     else
        return BDMF_ERR_INTERNAL;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

#else /* RDP_GEN_100 - CRDP implementations */

/* ============================================================================
 * CRDP Port Statistics Implementation
 *
 * CRDP (BCM6885 / PON_6885_FC) has a different BBH RX hardware architecture
 * compared to XRDP:
 *   - BBH RX is multi-port (8 channels per BBH RX block)
 *   - PM counter registers use per-channel arrays: e.g. pm_counters_inpkt[2]
 *   - Counter APIs differ: ag_drv_bbh_rx_pm_counters_inpkt_get(bbh_id, 0, &inpkt)
 *     instead of XRDP's ag_drv_bbh_rx_pm_counters_get(bbh_id, &pm_counters)
 *   - CRDP also has PON RMON counters (r64, r127, r255, etc.) in BBH RX
 *   - CRDP does NOT have the XRDP-style bbh_rx_error_pm_counters (crc_err_ploam,
 *     third_flow, sop_after_sop, no_sbpm_bn_ploam) as a single struct
 *   - CRDP uses RDP_UFC (Unified Flow Classification) so counter IDs come from
 *     vport_cfg__cntr_id__from_vport__get()
 *   - BBH TX counters are not yet available via the same XRDP-style debug_counters API
 *
 * The CNPL counter infrastructure (drv_cntr_counter_read with CNTR_GROUP_RX_FLOW)
 * is shared between XRDP and CRDP.
 * ============================================================================ */

/* "stat" attribute "read" callback (CRDP implementation).
 * Reads port statistics from CRDP BBH RX,TX PM counters and CNPL flow counters.
 *
*/

int port_attr_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    rdpa_port_stat_t *stat = (rdpa_port_stat_t *)val;
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);
    rdp_bbh_rx_id_t bbh_id = PORT_OBJECT_BBH_ID_GET(port);
    int rc = 0;
    uint32_t cntr_id = RX_FLOW_CNTR_GROUP_INVLID_CNTR;
    uint64_t cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};

    memset(stat, 0, sizeof(rdpa_port_stat_t));

    if (PORT_IS_CPU_BOUND(port))
        return BDMF_ERR_OK;

    if (vport >= PROJ_DEFS_NUMBER_OF_VPORTS)
        return BDMF_ERR_RANGE;

    /* --- BBH RX counters--- */
    if (bbh_id != BBH_RX_ID_INVALID)
    {
        uint32_t tooshort = 0, toolong = 0, crcerror = 0;
        uint32_t inpkt = 0, inbyte = 0, fcdrop = 0;

        ag_drv_bbh_rx_pm_counters_tooshort_get(bbh_id, port->index, &tooshort);
        rdpa_common_update_cntr_results_uint32(&stat->rx_discard_min_length, &accumulative_port_stat[vport].rx_discard_min_length, tooshort);

        ag_drv_bbh_rx_pm_counters_toolong_get(bbh_id, port->index, &toolong);
        rdpa_common_update_cntr_results_uint32(&stat->rx_discard_max_length, &accumulative_port_stat[vport].rx_discard_max_length, toolong);

        ag_drv_bbh_rx_pm_counters_crcerror_get(bbh_id, port->index, &crcerror);
        if (!(PORT_IS_WAN(port) && PORT_IS_EPON(port)))
        {
            rdpa_common_update_cntr_results_uint32(&stat->rx_crc_error_pkt, &accumulative_port_stat[vport].rx_crc_error_pkt, crcerror);
        }

        ag_drv_bbh_rx_pm_counters_inpkt_get(bbh_id, port->index, &inpkt);
        rdpa_common_update_cntr_results_uint32(&stat->rx_valid_pkt, &accumulative_port_stat[vport].rx_valid_pkt, inpkt);

        ag_drv_bbh_rx_pm_counters_inbyte_get(bbh_id, port->index, &inbyte);
        rdpa_common_update_cntr_results_uint64(&stat->rx_valid_bytes, &accumulative_port_stat[vport].rx_valid_bytes, inbyte);

        ag_drv_bbh_rx_pm_counters_fcdrop_get(bbh_id, port->index, &fcdrop);
        rdpa_common_update_cntr_results_uint32(&stat->bbh_drop_2, &accumulative_port_stat[vport].bbh_drop_2, fcdrop);
    }

    /* --- CNPL RX flow drop counter (UFC path) --- */
    rc = vport_cfg__cntr_id__from_vport__get(vport, &cntr_id);
    if (!rc && cntr_id != RX_FLOW_CNTR_GROUP_INVLID_CNTR)
    {
        rc = drv_cntr_counter_read(CNTR_GROUP_RX_FLOW, cntr_id, cntr_arr);
        if (!rc)
        {
            /* In UFC/GEN>=62, cntr_arr[0] is the drop counter */
            rdpa_common_update_cntr_results_uint32(&stat->discard_pkt, &accumulative_port_stat[vport].discard_pkt, (uint32_t)cntr_arr[0]);
        }
    }

    /* --- BBH TX counters--- */
    if (bbh_id != BBH_RX_ID_INVALID)
    {
        uint32_t tx_pkt = 0, tx_bytes = 0;
        /* note - works well as in gen 100 bbh index for LAN WAN is the same for RX and TX*/

        if (bbh_id == BBHTX_ID_WAN)
        {
            /* WAN: aggregate sram0+sram1+ddr block counters (same approach as GEN < 100).
             * Also accumulate into accum_bbh_tx_block so bbhtx block stat is consistent. */
            uint32_t sram0 = 0, sram1 = 0, ddr = 0;
            ag_drv_crdp_egr_bbh_tx_debug_counters_sram0pkt_get(BBHTX_ID_WAN, &sram0);
            ag_drv_crdp_egr_bbh_tx_debug_counters_sram1pkt_get(BBHTX_ID_WAN, &sram1);
            ag_drv_crdp_egr_bbh_tx_debug_counters_ddrpkt_get(BBHTX_ID_WAN, &ddr);
            tx_pkt = sram0 + sram1 + ddr;
            accum_bbh_tx_block[BBHTX_ID_WAN].sram_pkt += (uint64_t)sram0 + sram1;
            accum_bbh_tx_block[BBHTX_ID_WAN].ddr_pkt  += ddr;

            sram0 = 0; sram1 = 0; ddr = 0;
            ag_drv_crdp_egr_bbh_tx_debug_counters_txsram0byte_get(BBHTX_ID_WAN, &sram0);
            ag_drv_crdp_egr_bbh_tx_debug_counters_txsram1byte_get(BBHTX_ID_WAN, &sram1);
            ag_drv_crdp_egr_bbh_tx_debug_counters_txddrbyte_get(BBHTX_ID_WAN, &ddr);
            tx_bytes = sram0 + sram1 + ddr;
            accum_bbh_tx_block[BBHTX_ID_WAN].sram_byte += (uint64_t)sram0 + sram1;
            accum_bbh_tx_block[BBHTX_ID_WAN].ddr_byte  += ddr;
        }
        else
        {
            ag_drv_crdp_egr_bbh_tx_debug_counters_unifiedpkt_get(bbh_id, port->index, &tx_pkt);
            ag_drv_crdp_egr_bbh_tx_debug_counters_unifiedbyte_get(bbh_id, port->index, &tx_bytes);
            /* LAN (PORTM) BBH TX DMA-reads an 8-byte EH prepended to each packet in DDR and the
             * UNIFIEDBYTE counter counts those EH bytes too. Subtract them so that tx_valid_bytes
             * reflects the actual payload bytes sent to the MAC. */

             tx_bytes -= (uint32_t)(sizeof(EH_EGR_STRUCT) * tx_pkt);
        }
        rdpa_common_update_cntr_results_uint32(&stat->tx_valid_pkt, &accumulative_port_stat[vport].tx_valid_pkt, tx_pkt);
        rdpa_common_update_cntr_results_uint64(&stat->tx_valid_bytes, &accumulative_port_stat[vport].tx_valid_bytes, tx_bytes);
    }

    return BDMF_ERR_OK;
}

/* "stat" attribute "write" callback (CRDP implementation).
 * Clears the software accumulation of port stats. Same logic as XRDP. */
int port_attr_stat_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);
    uint32_t tx_discard_prev_save;

    if (vport >= PROJ_DEFS_NUMBER_OF_VPORTS)
        return BDMF_ERR_RANGE;

    tx_discard_prev_save = accumulative_port_stat[vport].tx_discard_prev;
    memset(&accumulative_port_stat[vport], 0, sizeof(rdpa_port_stat_t));
    accumulative_port_stat[vport].tx_discard_prev = tx_discard_prev_save;
    return BDMF_ERR_OK;
}

/* "debug_stat" attribute "read" callback (CRDP implementation).
 * Reads BBH RX debug/error PM counters.
 *
 * CRDP BBH RX does not have the same error_pm_counters struct as XRDP
 * (crc_err_ploam, third_flow, sop_after_sop, no_sbpm_bn_ploam).
 * Instead, CRDP provides per-channel PM counters via individual APIs:
 *
 * Note: Some XRDP-specific debug fields (third_flow, sop_after_sop, no_sbpm_bn_ploam,
 * ploam_no_sdma_cd, ploam_disp_cong) do not have direct CRDP equivalents and remain 0. */
int port_attr_debug_stat_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

/* "debug_stat" attribute "write" callback (CRDP implementation). */
int port_attr_debug_stat_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

/* "pkt_size_stat" attribute "read" callback (CRDP implementation).
 * CRDP BBH RX has PON RMON counters (r64, r127, r255, r511, r1023, r1518, r2047) and
 * BBH TX has the mirroring PON TMON counters (t64, t127, t255, t511, t1023, t1518, t2047).
 * Both are cleared on read, so results are accumulated in software like other counters. */
int port_attr_pkt_size_stat_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_port_pkt_size_stat_t *stat = (rdpa_port_pkt_size_stat_t *)val;
    rdp_bbh_rx_id_t bbh_id = PORT_OBJECT_BBH_ID_GET(port);
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);

    memset(stat, 0, sizeof(rdpa_port_pkt_size_stat_t));

    if (PORT_IS_EMAC(port) || !port->pkt_size_stat_en)
        return BDMF_ERR_NOT_SUPPORTED;

    if (vport >= PROJ_DEFS_NUMBER_OF_VPORTS)
        return BDMF_ERR_RANGE;

    if (bbh_id != (rdp_bbh_rx_id_t)BBH_RX_WAN)
        return BDMF_ERR_NOT_SUPPORTED;

    /* Read CRDP BBH RX PON RMON counters for RX packet size distribution */
    {
        uint32_t r64 = 0, r127 = 0, r255 = 0, r511 = 0, r1023 = 0, r1518 = 0, r2047 = 0;

        ag_drv_bbh_rx_pon_rmon_counters_r64_get(bbh_id, &r64);
        ag_drv_bbh_rx_pon_rmon_counters_r127_get(bbh_id, &r127);
        ag_drv_bbh_rx_pon_rmon_counters_r255_get(bbh_id, &r255);
        ag_drv_bbh_rx_pon_rmon_counters_r511_get(bbh_id, &r511);
        ag_drv_bbh_rx_pon_rmon_counters_r1023_get(bbh_id, &r1023);
        ag_drv_bbh_rx_pon_rmon_counters_r1518_get(bbh_id, &r1518);
        ag_drv_bbh_rx_pon_rmon_counters_r2047_get(bbh_id, &r2047);

        rdpa_common_update_cntr_results_uint32(&stat->rx_pkts_64_octets, &accumulate_port_pkt_size_stat[vport].rx_pkts_64_octets, r64);
        rdpa_common_update_cntr_results_uint32(&stat->rx_pkts_65to127_octets, &accumulate_port_pkt_size_stat[vport].rx_pkts_65to127_octets, r127);
        rdpa_common_update_cntr_results_uint32(&stat->rx_pkts_128to255_octets, &accumulate_port_pkt_size_stat[vport].rx_pkts_128to255_octets, r255);
        rdpa_common_update_cntr_results_uint32(&stat->rx_pkts_256to511_octets, &accumulate_port_pkt_size_stat[vport].rx_pkts_256to511_octets, r511);
        rdpa_common_update_cntr_results_uint32(&stat->rx_pkts_512to1023_octets, &accumulate_port_pkt_size_stat[vport].rx_pkts_512to1023_octets, r1023);
        rdpa_common_update_cntr_results_uint32(&stat->rx_pkts_1024to1522_octets, &accumulate_port_pkt_size_stat[vport].rx_pkts_1024to1522_octets, r1518);
        rdpa_common_update_cntr_results_uint32(&stat->rx_pkts_1523tomtu_octets, &accumulate_port_pkt_size_stat[vport].rx_pkts_1523tomtu_octets, r2047);
    }

    /* Read CRDP BBH TX PON TMON counters for TX packet size distribution */
    {
        uint32_t t64 = 0, t127 = 0, t255 = 0, t511 = 0, t1023 = 0, t1518 = 0, t2047 = 0;

#if CHIP_VER >= RDP_GEN_101
        /* TMON counters are per channel [0..7]; sum all channels (clear-on-read) */
        uint8_t ch;
        uint32_t v;
        for (ch = 0; ch < 8; ch++)
        {
            ag_drv_crdp_egr_bbh_tx_pon_tmon_counters_t64_get(BBHTX_ID_WAN, ch, &v);   t64 += v;
            ag_drv_crdp_egr_bbh_tx_pon_tmon_counters_t127_get(BBHTX_ID_WAN, ch, &v);  t127 += v;
            ag_drv_crdp_egr_bbh_tx_pon_tmon_counters_t255_get(BBHTX_ID_WAN, ch, &v);  t255 += v;
            ag_drv_crdp_egr_bbh_tx_pon_tmon_counters_t511_get(BBHTX_ID_WAN, ch, &v);  t511 += v;
            ag_drv_crdp_egr_bbh_tx_pon_tmon_counters_t1023_get(BBHTX_ID_WAN, ch, &v); t1023 += v;
            ag_drv_crdp_egr_bbh_tx_pon_tmon_counters_t1518_get(BBHTX_ID_WAN, ch, &v); t1518 += v;
            ag_drv_crdp_egr_bbh_tx_pon_tmon_counters_t2047_get(BBHTX_ID_WAN, ch, &v); t2047 += v;
        }
#else
        ag_drv_crdp_egr_bbh_tx_pon_tmon_counters_t64_get(BBHTX_ID_WAN, &t64);
        ag_drv_crdp_egr_bbh_tx_pon_tmon_counters_t127_get(BBHTX_ID_WAN, &t127);
        ag_drv_crdp_egr_bbh_tx_pon_tmon_counters_t255_get(BBHTX_ID_WAN, &t255);
        ag_drv_crdp_egr_bbh_tx_pon_tmon_counters_t511_get(BBHTX_ID_WAN, &t511);
        ag_drv_crdp_egr_bbh_tx_pon_tmon_counters_t1023_get(BBHTX_ID_WAN, &t1023);
        ag_drv_crdp_egr_bbh_tx_pon_tmon_counters_t1518_get(BBHTX_ID_WAN, &t1518);
        ag_drv_crdp_egr_bbh_tx_pon_tmon_counters_t2047_get(BBHTX_ID_WAN, &t2047);
#endif

        rdpa_common_update_cntr_results_uint32(&stat->tx_pkts_64_octets, &accumulate_port_pkt_size_stat[vport].tx_pkts_64_octets, t64);
        rdpa_common_update_cntr_results_uint32(&stat->tx_pkts_65to127_octets, &accumulate_port_pkt_size_stat[vport].tx_pkts_65to127_octets, t127);
        rdpa_common_update_cntr_results_uint32(&stat->tx_pkts_128to255_octets, &accumulate_port_pkt_size_stat[vport].tx_pkts_128to255_octets, t255);
        rdpa_common_update_cntr_results_uint32(&stat->tx_pkts_256to511_octets, &accumulate_port_pkt_size_stat[vport].tx_pkts_256to511_octets, t511);
        rdpa_common_update_cntr_results_uint32(&stat->tx_pkts_512to1023_octets, &accumulate_port_pkt_size_stat[vport].tx_pkts_512to1023_octets, t1023);
        rdpa_common_update_cntr_results_uint32(&stat->tx_pkts_1024to1518_octets, &accumulate_port_pkt_size_stat[vport].tx_pkts_1024to1518_octets, t1518);
        rdpa_common_update_cntr_results_uint32(&stat->tx_pkts_1519tomtu_octets, &accumulate_port_pkt_size_stat[vport].tx_pkts_1519tomtu_octets, t2047);
    }

    memcpy(stat, &accumulate_port_pkt_size_stat[vport], sizeof(rdpa_port_pkt_size_stat_t));

    return BDMF_ERR_OK;
}

/* "pkt_size_stat" attribute "write" callback (CRDP implementation).
 * Clears the software accumulation of per-packet-size stats. */
int port_attr_pkt_size_stat_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);

    if (vport >= PROJ_DEFS_NUMBER_OF_VPORTS)
        return BDMF_ERR_RANGE;

    memset(&accumulate_port_pkt_size_stat[vport], 0, sizeof(rdpa_port_pkt_size_stat_t));
    return BDMF_ERR_OK;
}

        
int port_attr_uninit_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)        
{
    /* P2 (P1?) SWBCACPE-71703 */
    return BDMF_ERR_NOT_SUPPORTED;
} 

/* "pkt_size_stat_en" attribute "write" callback (CRDP implementation).
 * Enables/disables per-packet-size debug statistics.
 * On CRDP, the BBH RX PON RMON counters are always running in hardware,
 * so this mainly controls the software-side enable flag. */
int port_attr_pkt_size_stat_en_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_boolean pkt_size_stat_en = *(bdmf_boolean *)val;

    if (PORT_IS_EMAC(port))
        BDMF_TRACE_RET(BDMF_ERR_NOT_SUPPORTED, "Supported only for WAN non GBE port\n");

    /* Clear accumulated counters when transitioning from disabled to enabled */
    if (!port->pkt_size_stat_en && pkt_size_stat_en)
    {
        rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);
        memset(&accumulate_port_pkt_size_stat[vport], 0, sizeof(rdpa_port_pkt_size_stat_t));
    }

    port->pkt_size_stat_en = pkt_size_stat_en;
    return BDMF_ERR_OK;
}

int port_destroy_with_pwr_down_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    /* P3 */
    return BDMF_ERR_NOT_SUPPORTED;
}


int port_attr_pbit_to_dp_map_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

/* CRDP port destroy - reverse of port_post_init_ex for CHIP_VER >= RDP_GEN_100.
 * Called from port_destroy() in rdpa_port.c after the egress TM has been
 * unbound and destroyed.  Tears down, in order:
 *   1. Generic-class extra-lookup (if compiled in)
 *   2. RX-flow counter deallocation
 *   3. Ingress filter unconfiguration / profile deletion
 *   4. TX-flow disable (LAN ports)
 *   5. Egress data-path + TM-tree HW resources (non-CPU-bound ports)
 *   6. TX/RX mirror cleanup
 *   7. Accumulative stats reset
 */
void port_destroy_ex(struct bdmf_object *mo)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);
    uint32_t cntr_id = RX_FLOW_CNTR_GROUP_INVLID_CNTR;
    int i;

#if defined(GENERIC_CLASS_EXTRA_LKP)
    port_generic_class_extra_lkp_on_port_teardown(mo);
#endif

    /* Dealloc RX flow counter */
    vport_cfg__cntr_id__from_vport__get(vport, &cntr_id);
    if (cntr_id != RX_FLOW_CNTR_GROUP_INVLID_CNTR)
        drv_cntr_counter_dealloc(CNTR_GROUP_RX_FLOW, cntr_id);

    /* Unconfigure ingress filters */
    for (i = 0; i < RDPA_FILTER_MAX; i++)
    {
        rdpa_filter_ctrl_t ctrl = {};

        if (!port->ingress_filters[i].enabled)
            continue;
        ingress_filter_entry_set((rdpa_filter)i, mo, port->ingress_filters, &ctrl,
            &port->ingress_filters_profile);
    }

    /* Delete ingress filter profile and reset state */
    rdpa_filter_obj_delete_notify_ex(mo);
    memset(port->ingress_filters, 0, sizeof(port->ingress_filters));
    port->ingress_filters_profile = INVALID_PROFILE_IDX;

    /* Disable TX flow for LAN ports */
    if (!PORT_IS_PON_OR_DSL(port) && !PORT_IS_BOND(port))
        rdd_tx_flow_enable(vport, rdpa_dir_ds, 0);

    /* For non-CPU-bound ports: disable egress data path and release TM tree HW resources
     * Bond ports are virtual with no real BBH/TM, so skip for them */
    if (PORT_IS_CPU_BOUND(port) == 0 && !PORT_IS_BOND(port))
    {
        data_path_set_crdp_port_cfg(vport, port->speed, port->type, IS_TX, UNCONFIGURE_DISABLE);
#ifndef ONU
        /* ONU/CPE builds: GSU HW resources are released by egress_tm_object_cfg_hw_clear()
         * called from egress_tm_destroy() when bdmf_destroy(sched) runs in port_destroy(). */
        if (!PORT_IS_CPU(port))
            tm_tree_clear(vport);
#endif
    }

    /* Clean mirroring configuration if set */
    if (port->mirror_cfg.rx_dst_port || port->mirror_cfg.tx_dst_port)
    {
        rdd_mirroring_cfg_t rdd_mirroring_cfg;
        rdpa_port_mirror_cfg_t disable_mirror = {};
        disable_mirror.rx_gem = -1;

        mirror_configure_rdd_config(port, &disable_mirror, &rdd_mirroring_cfg);

        if (port->mirror_cfg.rx_dst_port)
        {
            mirror_configure_rx(port, &disable_mirror, &rdd_mirroring_cfg);
            port->mirror_cfg.rx_dst_port = NULL;
            port->mirror_cfg.rx_gem = -1;
        }

        if (port->mirror_cfg.tx_dst_port)
        {
            mirror_configure_tx(port, &disable_mirror, &rdd_mirroring_cfg);
            port->mirror_cfg.tx_dst_port = NULL;
        }
    }

    /* If this port was the global RX mirror destination, remove all RX mirrors */
    if (mirroring_cfg.port_mirror_cfg.rx_dst_port)
    {
        port_drv_priv_t *rx_mirror_port = (port_drv_priv_t *)bdmf_obj_data(mirroring_cfg.port_mirror_cfg.rx_dst_port);

        if (port->index == rx_mirror_port->index)
            _delete_mirrors_from_all_ports(1);
    }

    mirroring_cfg.tx_mirror_copy_to_ddr_prev[vport] = -1;

    rdpa_port_clear_all_accumulative_stats(vport);
#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
    if (PORT_IS_BOND(port))
        port_lag_del_hash(port);
#endif
}

int port_post_init_ex(struct bdmf_object *mo)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_port_mirror_cfg_t *mirror_cfg = &port->mirror_cfg;
    rdp_bbh_rx_id_t bbh_id = PORT_OBJECT_BBH_ID_GET(port);
    int rc = 0;
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);

    rdd_lookup_ports_mapping_table_set(vport, vport);

    rdd_ag_processing_vport_cfg_table_mcast_whitelist_skip_set(vport, port->cfg.skip_mcast_whitelist_lkp);
#if defined(CONFIG_BCM_RSS)
    rc = rdpa_port_rss_enable_set_ex(port, port->cfg.rss_enable);
    if (rc)
        BDMF_TRACE_RET_OBJ(rc, mo, "Failed to set RSS enable on port %s\n", rdpa_port_descr(port));
#endif

    rc = rdpa_port_ingress_filters_init(mo, port);

#if defined(RDP_UFC)
    rdd_ag_processing_vport_cfg_table_bb_rx_id_set(vport,
            port_mapping_bb_rx_id_get(port->type, port->index));
#endif

    /* Allocate a unique per-port RX-flow (drop) counter and store its id in the vport_cfg_table - */
    if (!PORT_IS_PON_OR_DSL(port))
    {
        /* lan port / GBE port / AE port / CPU (WiFi) port */
        port__tx_rx_cntr__alloc(port);
    }
    else
    {
        uint32_t cntr_id;
        rdpa_cntr_id_alloc(CNTR_GROUP_RX_FLOW, &cntr_id);
        rdd_ag_processing_vport_cfg_table_cntr_id_set(vport, cntr_id);
    }

    /* XXX: Should be moved to port speed write function? */
    /* Bond ports are virtual with no real BBH/TM hardware, skip data-path init for them */
    if (PORT_IS_CPU_BOUND(port) == 0 && !PORT_IS_BOND(port))
    {
        /* For info: */
        /*    port->type  = rdpa_port_emac;  */
        /*    port->speed = rdpa_speed_none; */

        if (port->speed == rdpa_speed_none)
            port->speed = (port->type == rdpa_port_hsp || port->type == rdpa_port_emac_ae) ?
                          rdpa_speed_50g : rdpa_speed_10g;
        
        /* configure rx/ingress data path (including PMA50 port in case of NNI) */

        /* we only configure TX */
        rc = data_path_set_crdp_port_cfg(vport, port->speed, port->type, IS_TX, CONFIGURE_ENABLE);

        rdd_tx_flow_enable(vport, rdpa_dir_ds, 1); /* required for CPU_TX */
        if (!PORT_IS_CPU(port)) /* Shouldn't it be bypassed for service queue too? */
            rc = rc ? rc : tm_tree_set_tree_and_hw_cfg(vport, port->type, port->speed, port->rl_overhead);
        if (rc)
        {
            BDMF_TRACE_RET(rc, "Failed to set port_post_init_ex %d\n", rc);
        }
    }
#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
    if (PORT_IS_BOND(port))
        port_lag_alloc_hash(port);
#endif

    if (!rc)
        _port_cpu_obj_set(port, port->cpu_obj);

    if (!rc && (mirror_cfg->rx_dst_port || mirror_cfg->tx_dst_port))
    {
        BDMF_TRACE_RET(BDMF_ERR_PARM, "set mirror at port init is not supported\n");
    }

#if defined(BUFMNG_HW_RUNNER_SUPPORT)
    if (PORT_IS_CPU(port))
    {
        rdpa_port_bufmng_cfg_t bufmng_cfg = {};

        bufmng_cfg.norm_prio_tokens_rsv = _port_bufs_to_tokens(CPU_RX_PORT_NORM_RSV_BUFS, CPU_RX_MAX_BUF_SIZE);
        bufmng_cfg.high_prio_tokens_rsv = _port_bufs_to_tokens(CPU_RX_PORT_HIGH_RSV_BUFS, CPU_RX_MAX_BUF_SIZE);
        bufmng_cfg.norm_prio_tokens_max = _port_bufs_to_tokens(CPU_RX_PORT_NORM_MAX_BUFS, CPU_RX_MAX_BUF_SIZE);
        bufmng_cfg.high_prio_tokens_max = _port_bufs_to_tokens(CPU_RX_PORT_HIGH_MAX_BUFS, CPU_RX_MAX_BUF_SIZE);
        port_attr_bufmng_cfg_write(mo, NULL, 0, &bufmng_cfg, 0);
    }

    if (PORT_IS_WLAN(port))
    {
        rdpa_port_bufmng_cfg_t bufmng_cfg = {};

        p_dpi_cfg->num_of_wlan_ports++;
        bufmng_cfg.norm_prio_tokens_rsv = _port_bufs_to_tokens(WLAN_PORT_NORM_RSV_BUFS, WLAN_MAX_BUF_SIZE);
        bufmng_cfg.high_prio_tokens_rsv = _port_bufs_to_tokens(WLAN_PORT_HIGH_RSV_BUFS, WLAN_MAX_BUF_SIZE);
        bufmng_cfg.norm_prio_tokens_max = _port_bufs_to_tokens(WLAN_PORT_NORM_MAX_BUFS, WLAN_MAX_BUF_SIZE);
        bufmng_cfg.high_prio_tokens_max = _port_bufs_to_tokens(WLAN_PORT_HIGH_MAX_BUFS, WLAN_MAX_BUF_SIZE);
        port_attr_bufmng_cfg_write(mo, NULL, 0, &bufmng_cfg, 0);
    }
#endif

    /* Enable scheduling/policing */
    if (port->tm_cfg.sched)
    {
        /* Set tm_identity as egress_tm no more floating */
        rdpa_egress_tm_dir_identity_set(port->tm_cfg.sched);

        rc = port_tm_reconf(mo, &port->tm_cfg, 1);
        if (rc)
            BDMF_TRACE_RET_OBJ(rc, mo, "Failed to configure tm settings\n");

        rc = _rdpa_egress_tm_object_cfg(port->tm_cfg.sched);
        /* rc = rc ? rc : egress_tm_enable_set(port->tm_cfg.sched, 1, 0); */
        if (rc)
            BDMF_TRACE_RET_OBJ(rc, port->tm_cfg.sched, "Failed to configure tm settings\n");
    }

    rdpa_port_clear_all_accumulative_stats(vport);

    mirroring_cfg.tx_mirror_copy_to_ddr_prev[vport] = -1;

    /* clear HW counters by read ? not supported by simulator */
    if (bbh_id != BBH_RX_ID_INVALID)
    {
        uint32_t inpkt = 0, inbyte = 0, tooshort = 0;
        uint32_t toolong = 0, crcerror = 0, totaldrop = 0, fcdrop = 0;

        ag_drv_bbh_rx_pm_counters_inpkt_get(bbh_id, port->index, &inpkt);
        ag_drv_bbh_rx_pm_counters_inbyte_get(bbh_id, port->index, &inbyte);
        ag_drv_bbh_rx_pm_counters_tooshort_get(bbh_id, port->index, &tooshort);
        ag_drv_bbh_rx_pm_counters_toolong_get(bbh_id, port->index, &toolong);
        ag_drv_bbh_rx_pm_counters_crcerror_get(bbh_id, port->index, &crcerror);
        ag_drv_bbh_rx_pm_counters_totaldrop_get(bbh_id, port->index, &totaldrop);
        ag_drv_bbh_rx_pm_counters_fcdrop_get(bbh_id, port->index, &fcdrop);
    }

#if defined(RDP_UFC)
    rdd_ag_processing_vport_cfg_table_is_lan_set(vport, !port->is_wan);
#endif

#if defined(GENERIC_CLASS_EXTRA_LKP)
    if (!rc)
        port_generic_class_extra_lkp_on_port_create(mo);
#endif

    return rc;
}
#endif /* (CHIP_VER < RDP_GEN_100) */


static void port_rx_exception_cfg(port_drv_priv_t *port, uint32_t flag, bdmf_boolean is_set)
{
#if !defined(RDP_UFC)
    uint32_t rx_flow_id, max_num_of_flows;
#endif

    if (is_set)
        port->exception_flags |= flag;
    else
        port->exception_flags &= ~flag;

#if defined(RDP_UFC)
    rdd_vport_cfg_exception_cfg(PORT_OBJECT_VPORT_GET(port), port->exception_flags ? 1 : 0);
#else
    if (PORT_IS_PON_OR_DSL(port))
        max_num_of_flows = RDD_MAX_RX_WAN_FLOW;
    else
        max_num_of_flows = RX_FLOW_CONTEXTS_NUMBER;

    for (rx_flow_id = 0; rx_flow_id < max_num_of_flows; rx_flow_id++)
    {
        if (rx_flow_to_vport[rx_flow_id] == PORT_OBJECT_VPORT_GET(port))
        {
            rdd_rx_flow_exception_cfg(rx_flow_id, port->exception_flags ? 1 : 0);
        }
    }
#endif
}

#if defined(GENERIC_CLASS_EXTRA_LKP)
void port_generic_class_extra_lkp_set_ex(port_drv_priv_t *port, int enable)
{
    port_rx_exception_cfg(port, EXCEPTION_PORT_GENERIC_CLASS_EXTRA_LKP_EN, enable);
}
#endif

int rdpa_port_is_lan_set_ex(port_drv_priv_t *port, bdmf_boolean is_lan)
{
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);
#if defined(RDP_UFC)
    rdd_ag_processing_vport_cfg_table_is_lan_set(vport, is_lan);
#else
    bdmf_index flow_index = rdpa_port_rx_flow_index_get(vport, !PORT_IS_PON_OR_DSL(port));
    RX_FLOW_ENTRY_STRUCT rx_flow_entry = {};

    rdd_rx_flow_entry_get(flow_index, &rx_flow_entry);
    rx_flow_entry.is_lan = is_lan;
    rdd_rx_flow_entry_set(flow_index, &rx_flow_entry);
#endif

    return BDMF_ERR_OK;
}

#if defined(CONFIG_BCM_RSS)
int rdpa_port_rss_enable_set_ex(port_drv_priv_t *port, bdmf_boolean rss_enable)
{
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);

    rdd_ag_processing_vport_cfg_table_rss_enable_set(vport, rss_enable ? 1 : 0);

    return BDMF_ERR_OK;
}
#endif

int rdpa_port_cfg_min_packet_size_get_ex(port_drv_priv_t *port, uint8_t *min_packet_size)
{
    uint16_t max_packet_size;
    rdp_bbh_rx_id_t bbh_id = PORT_OBJECT_BBH_ID_GET(port);
    int rc;

    if (bbh_id == BBH_RX_ID_INVALID)
    {
        BDMF_TRACE_DBG("Can't get min packet size; Illegal BBH_ID; port - %s!\n", rdpa_port_descr(port));
    }
#if (CHIP_VER < RDP_GEN_100)
    rc = drv_bbh_rx_pkt_size_get(bbh_id, 0, min_packet_size, &max_packet_size);
#else
    rc = drv_bbh_rx_pkt_size_get(bbh_id, min_packet_size, &max_packet_size);
#endif
    if (rc)
    {
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Can't get min packet size; port - %s!\n", rdpa_port_descr(port));
    }
    return BDMF_ERR_OK;
}

int port_attr_ingress_filter_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_filter_ctrl_t *ctrl = (rdpa_filter_ctrl_t *)val;

    if (mo->state == bdmf_state_active)
    {
        return ingress_filter_entry_set((rdpa_filter)index, mo, port->ingress_filters, ctrl,
            &port->ingress_filters_profile);
    }
    return 0;
}

static void _port_cpu_obj_set(port_drv_priv_t *port, struct bdmf_object *cpu_obj)
{
    uint8_t cpu_obj_idx = (uint8_t)BDMF_INDEX_UNASSIGNED;

    if (cpu_obj)
    {
        cpu_drv_priv_t *cpu_data = (cpu_drv_priv_t *)bdmf_obj_data(cpu_obj);
        cpu_obj_idx = (uint8_t)cpu_data->index;
    }


    rdd_cpu_vport_cpu_obj_set(PORT_OBJECT_VPORT_GET(port), cpu_obj_idx);
}

int port_attr_cpu_obj_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size)
{
    port_drv_priv_t *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_object_handle cpu_obj = *(bdmf_object_handle *)val;

    if (mo->state != bdmf_state_init)
    {
        /* VPORT is already set, configure */
        _port_cpu_obj_set(port, cpu_obj);
    }
    port->cpu_obj = cpu_obj;
    return 0;
}

int port_cfg_skip_mcast_whitelist_lkp_write_ex(port_drv_priv_t *port, bdmf_boolean skip_enable)
{
    rdd_vport_id_t vport = PORT_OBJECT_VPORT_GET(port);

    rdd_ag_processing_vport_cfg_table_mcast_whitelist_skip_set(vport, skip_enable);

    return 0;
}
