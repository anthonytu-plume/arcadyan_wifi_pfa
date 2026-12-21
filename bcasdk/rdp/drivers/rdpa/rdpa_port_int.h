/*
* <:copyright-BRCM:2014:proprietary:standard
*
*    Copyright (c) 2014 Broadcom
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
* :>
*/


#ifndef _RDPA_PORT_INT_H_
#define _RDPA_PORT_INT_H_

#include "bdmf_dev.h"
#include "bdmf_errno.h"
#include "rdpa_api.h"
#include "rdpa_int.h"
#include "rdpa_policer_ex.h"
#include "rdp_drv_bbh_tx.h"
#include "rdp_drv_bbh_rx.h"
#include "rdp_drv_rnr.h"

#include "rdd.h"
#include "rdd_data_structures_auto.h"
#include "rdp_platform.h"

extern const bdmf_attr_enum_table_t rdpa_physical_port_enum_table;

#define RDPA_PORT_MAX_MAC  8 /**< Max number of PORT MAC addresses */

#define EXCEPTION_RX_MIRROR (1 << 0)
#define EXCEPTION_PORT_FW_LOOPBACK (1 << 1)
#if (CHIP_VER < RDP_GEN_61)
#define EXCEPTION_PORT_WAN_GBE (1 << 2)
#endif
#if defined(GENERIC_CLASS_EXTRA_LKP)
#define EXCEPTION_PORT_GENERIC_CLASS_EXTRA_LKP_EN (1 << 3)
#endif
#define EXCEPTION_PORT_FLOW_CTRL (1 << 4)
#define EXCEPTION_PORT_DBG_EN (1 << 5)
#define EXCEPTION_PORT_RATE_LIMIT_ALL_TRAFFIC (1 << 6)
#define EXCEPTION_PORT_PROP_TAG_EN (1 << 7)

#if defined(CONFIG_DYNAMIC_LB_LAG_SUPPORT)
#define MAX_LAG_HASH_INDEX (CNTR12_CNTR_NUM - 1)
#endif

static inline uint32_t port_mapping_vport_get(rdpa_port_type type, uint32_t index);
extern uint32_t port_vport_mapping[rdpa_port_type__num_of][PROJ_DEFS_NUMBER_OF_VPORTS];
extern rdp_bbh_rx_id_t port_bbh_mapping[rdpa_port_type__num_of][PROJ_DEFS_NUMBER_OF_VPORTS];

extern rdpa_port_stat_t accumulative_port_stat[PROJ_DEFS_NUMBER_OF_VPORTS];
extern rdpa_port_debug_stat_t accumulative_port_debug_stat[PROJ_DEFS_NUMBER_OF_VPORTS];
extern rdpa_port_pkt_size_stat_t accumulate_port_pkt_size_stat[PROJ_DEFS_NUMBER_OF_VPORTS];

#define PORT_IS_WAN(_port)        ((_port)->is_wan)
#define PORT_IS_GPON(_port)       (((_port)->type == rdpa_port_gpon) || ((_port)->type == rdpa_port_xgpon) || ((_port)->type == rdpa_port_hsp))
#define PORT_IS_EPON(_port)       (((_port)->type == rdpa_port_epon) || ((_port)->type == rdpa_port_xepon))
#define PORT_IS_DSL(_port)        ((_port)->type == rdpa_port_dsl)
#define PORT_IS_EPON_AE(_port)    (((_port)->type == rdpa_port_epon_ae) || ((_port)->type == rdpa_port_emac_ae))
#define PORT_IS_EMAC(_port)       ((_port)->type == rdpa_port_emac)
#define PORT_IS_WLAN(_port)       ((_port)->type == rdpa_port_wlan)
#define PORT_IS_GDX(_port)        ((_port)->type == rdpa_port_gdx)
#define PORT_IS_CPU(_port)        ((_port)->type == rdpa_port_cpu)
#define PORT_IS_SPU(_port)        ((_port)->index == rdpa_cpu_spu)
#define PORT_IS_BOND(_port)       ((_port)->type == rdpa_port_bond)
#define PORT_IS_SF2_EMAC(_port)   ((_port)->type == rdpa_port_sf2_emac)
#if (CHIP_VER >= RDP_GEN_100)
    #define EMAC_ID_IS_AE(_emac_index)  ((_emac_index) == EMAC_ID_AE)
#elif defined(BBH_ID_AE_DEFINED)
    #define EMAC_ID_IS_AE(_emac_index)  (_emac_index == BBH_ID_AE)
#else
    #define EMAC_ID_IS_AE(_emac_index)  (0)
#endif

#define PORT_IS_GBE_WAN(_port)    (PORT_IS_WAN(_port) && PORT_IS_EMAC(_port))
#define PORT_IS_PON(_port)        (PORT_IS_GPON(_port) || PORT_IS_EPON(_port) || PORT_IS_EPON_AE(_port))
#define PORT_IS_PON_OR_DSL(_port) (PORT_IS_PON(_port) || PORT_IS_DSL(_port))
#define PORT_IS_CPU_BOUND(_port)  (PORT_IS_CPU(_port) || PORT_IS_WLAN(_port) || PORT_IS_GDX(_port))
#define PORT_IS_PHYSICAL(_port) (PORT_IS_GPON(_port) || PORT_IS_EPON(_port) || PORT_IS_DSL(_port) || PORT_IS_EPON_AE(_port) || PORT_IS_EMAC(_port))

#define PORT_OBJECT_VPORT_GET(_port) port_mapping_vport_get((_port)->type, (_port)->index)
#define PORT_OBJECT_BBH_ID_GET(_port) (port_bbh_mapping[(_port)->type][(_port)->index])
#define PORT_OBJECT_CHANNEL_GET(_port) (port_vport_mapping[(_port)->type][(_port)->index])

#if defined(BCM68375) || defined(BCM68565) || defined(BCM68565B0)
    #define IS_PORT_MERLIN_MUX_ETH0(type, index) (type == rdpa_port_emac && index == MERLIN_0_PORT)
    #define IS_PORT_MERLIN_MUX_PON(type, index) (type == rdpa_port_xgpon && (index == MERLIN_1_PORT || index == MERLIN_0_PORT))
#endif

/* port object private data */
typedef struct
{
    char name[IFNAMSIZ];  /**< port name */
    uint32_t index;       /**< port index */
    rdpa_port_type type;  /**< port type */
    bdmf_boolean is_wan;  /**< is wan port */
    net_device_handle_t handle; /**< enet index */
    rdpa_speed_type speed; /**< Ethernet speed for epon mode, must be set after /ref ae_enable */
    rdpa_port_dp_cfg_t cfg; /**< Logical configuration */
    rdpa_port_tm_cfg_t tm_cfg; /**< TM configuration */
    rdpa_ic_result_t default_cfg; /**< Default configuration */
    bdmf_boolean default_cfg_exist; /**< flag for post_init*/
    rdpa_port_flow_ctrl_t flow_ctrl; /**< Ingress emac flow control */
    rdpa_port_ingress_rate_limit_t ingress_rate_limit; /**< Ingress rate limit */
    int8_t rl_overhead;  /**< Rate limiter overhead to be added for every packet */
    bdmf_index def_flow_index;  /**index of def flow context configuration */
    rdpa_port_mirror_cfg_t mirror_cfg; /**< Port mirroring configuration */
    rdpa_port_bufmng_cfg_t bufmng_cfg; /**< buffer manager port configuration */
    rdpa_port_loopback_t  loopback_cfg; /* port loopbacks configuration */
    uint32_t max_pkt_size;  /*port max packet size*/
    bdmf_object_handle cpu_obj; /**< CPU object for exception/forwarding-through-cpu packets */
    bdmf_index cpu_meter[rdpa_port_meter_num]; /**< Index of per-port CPU meter. If set, supersedes per-reason meter configuration */
    uint32_t exception_flags;
    bdmf_object_handle bridge_obj; /**< Bridge object that is linked to port */
    rdpa_filter_ctrl_t ingress_filters[RDPA_FILTER_MAX]; /** Ingress filters per port */
    uint8_t ingress_filters_profile; /**< Profile ID for internal usage, \XRDP_LIMITED */
    bdmf_boolean enable; /* enable or disable port */
 #if !defined(RDP_UFC) && defined(BCM_PON_XRDP)
    uint32_t tunnel_termination_cnt; /* Ref counter for tunnel termination on port */
#endif
    rdpa_discard_prty pbit_to_dp_map[8]; /* Pbit to drop precedence configuration map */
    uint32_t pkt_size_stat_en; /**< enable debug statistics packets number per packet size \XRDP_LIMITED */
    bdmf_mac_t mac;
    bdmf_index mac_addr_idx;
    bdmf_index natc_tbl_id; /**< NATC table ID. Assign flows of this ingress_port to natc table ID */
    bdmf_object_handle pbit_to_q; /* linked pbit to queue table */
    bdmf_boolean port_destroy_with_pwr_down; /* after port destroy there will be power down */
} port_drv_priv_t;

/* we support only one mirror output port to all rx ports */
/* meanwhile for rx: mirroring enable from lan/wan ports to single lan port */
typedef struct
{
    uint32_t rx_ref_cntr; /* reference counter of rx mirrored ports */
    rdpa_port_mirror_cfg_t port_mirror_cfg; /* mirroring lan for rx/tx */
    uint32_t tx_ref_cntr; /* reference counter of tx mirrored ports  */
    int32_t tx_mirror_copy_to_ddr_prev[PROJ_DEFS_NUMBER_OF_VPORTS]; /* keeps last state of "copy_to_ddr", will be set after tx_mirror */
} mirroring_cfg_t;

typedef enum
{
    TX_MIRRORING,
    RX_MIRRORING
} port_mirror_type_t;

extern bdmf_fastlock port_fastlock;
extern struct bdmf_object *port_objects[];

/* FIXME: all defines should be removed */
typedef uint32_t rdd_vport_id_t;
#define RDPA_RDD_VPORT_ILLEGAL (RDD_VPORT_LAST + 1)

static inline int _rdpa_port_get_natc_tbl_id(rdd_vport_id_t index)
{
#if defined(CONFIG_PER_PORT_NATC_TBL)
    struct bdmf_object *mo;
    mo = port_objects[index];
    if (mo)
    {
        return ((port_drv_priv_t *)bdmf_obj_data(mo))->natc_tbl_id;
    }
#endif
    BDMF_TRACE_RET(BDMF_ERR_NOENT, "Invalid rdd_vport_id_t %d\n", index);
    return -1;
}

static inline int _rdpa_port_get_locked(rdd_vport_id_t index,
    port_drv_priv_t **port)
{
    struct bdmf_object *mo;
    if ((unsigned)index >= PROJ_DEFS_NUMBER_OF_VPORTS)
        return -1;
    bdmf_fastlock_lock(&port_fastlock);
    mo = port_objects[index];
    if (!mo)
    {
        bdmf_fastlock_unlock(&port_fastlock);
        return -1;
    }
    *port = (port_drv_priv_t *)bdmf_obj_data(mo);
    return 0;
}

static inline bdmf_object_handle _rdpa_port_get_linked_bridge(rdd_vport_id_t index)
{
    struct bdmf_object *mo;
    port_drv_priv_t *port;

    if ((unsigned)index >= PROJ_DEFS_NUMBER_OF_VPORTS)
        return NULL;
    mo = port_objects[index];
    if (!mo || mo->state == bdmf_state_deleted)
        return NULL;
    port = (port_drv_priv_t *)bdmf_obj_data(mo);
    return port->bridge_obj;
}

void update_port_tag_size(drv_rnr_prop_tag_size_t new_tag_size);
void update_broadcom_tag_size(void);

bdmf_boolean rdpa_vport_rx_mirrored(rdd_vport_id_t vport);
int rdpa_reconfigure_port_rx_mirroring(rdd_vport_id_t vport);

int rdpa_if_rdd_vport_to_rdpa_is_set(rdd_vport_id_t port);

int port_attr_max_pkt_size_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size);
int port_attr_max_pkt_size_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size);

#if (CHIP_VER < RDP_GEN_60)
bdmf_error_t rdpa_port_tm_discard_prty_cfg_ex(struct bdmf_object *mo, rdpa_port_tm_cfg_t *tm_cfg);
#endif

int port_attr_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size);
int port_attr_stat_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size);
int port_attr_pkt_size_stat_en_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size);

int port_attr_debug_stat_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size);
int port_attr_debug_stat_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size);
int port_attr_pkt_size_stat_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size);
int port_attr_pkt_size_stat_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size);

int port_attr_uninit_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size);

int port_attr_lag_stat_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size);
int port_attr_lag_hash_stat_get_next(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index *index);

int rdpa_port_lag_link_ex(port_drv_priv_t *lag_port);
void rdpa_port_lag_unlink_ex(port_drv_priv_t *lag_port);

bdmf_boolean is_tx_mirror_active(void);
int port_attr_def_flow_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size);
int port_attr_def_flow_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size);

int mirror_configure_rdd_config(port_drv_priv_t *port, rdpa_port_mirror_cfg_t *mirror_cfg, rdd_mirroring_cfg_t *rdd_mirroring_cfg);
int mirror_configure_tx(port_drv_priv_t *port, rdpa_port_mirror_cfg_t *mirror_cfg, rdd_mirroring_cfg_t *rdd_mirroring_cfg);
int mirror_configure_rx(port_drv_priv_t *port, rdpa_port_mirror_cfg_t *mirror_cfg, rdd_mirroring_cfg_t *rdd_mirroring_cfg);
int port_attr_rl_overhead_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size);
int port_attr_rl_overhead_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size);
int port_attr_loopback_write_ex(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size);
int port_flow_control_cfg_ex(port_drv_priv_t *port, rdpa_port_flow_ctrl_t *flow_ctrl);
int port_ingress_rate_limit_cfg_ex(port_drv_priv_t *port, rdpa_port_ingress_rate_limit_t *ingress_rate_limit);
bdmf_error_t common_timer_init(void);
int port_set_bbh_timer_clock_ex(port_drv_priv_t *port);
void port_sid_emac_cfg_ex(struct bdmf_object *mo);
int port_post_init_ex(struct bdmf_object *mo);
int port_attr_cpu_obj_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size);
int port_attr_cpu_meter_write_ex(struct bdmf_object *mo, rdpa_port_meter_t meter_type,
    bdmf_index meter_idx);
int port_attr_mac_write_ex(struct bdmf_object *mo, bdmf_mac_t *mac);

int rdpa_port_ingress_filters_init(struct bdmf_object *mo, port_drv_priv_t *port);

#if defined(RDP_PARSER_DOS_ATTACK_DETECT_ENABLE)
int rdpa_cfg_dos_attack_drop_disable_set_ex(port_drv_priv_t *port, rdpa_port_dp_cfg_t *cfg);
#endif

#if defined(GENERIC_CLASS_EXTRA_LKP)
void port_generic_class_extra_lkp_set_ex(port_drv_priv_t *port, int enable);
void port_generic_class_extra_lkp_ref_inc(struct bdmf_object *port_ingress_obj);
void port_generic_class_extra_lkp_ref_dec(struct bdmf_object *port_ingress_obj);
void port_generic_class_extra_lkp_on_port_create(struct bdmf_object *mo);
void port_generic_class_extra_lkp_on_port_teardown(struct bdmf_object *mo);
#endif
#if (CHIP_VER >= RDP_GEN_40) && !defined(BCM63158)
int rdpa_cfg_prop_tag_enable_set_ex(port_drv_priv_t *port, rdpa_port_dp_cfg_t *cfg);
#endif

int port_attr_pfc_tx_enable_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size);
int port_attr_pfc_tx_enable_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size);
int port_attr_pfc_tx_timer_read(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size);
int port_attr_pfc_tx_timer_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size);
int port_destroy_with_pwr_down_write(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size);


#if defined(CONFIG_BCM_RSS)
int rdpa_port_rss_enable_set_ex(port_drv_priv_t *port, bdmf_boolean rss_enable);
#endif
int rdpa_port_is_lan_set_ex(port_drv_priv_t *port, bdmf_boolean is_lan);
int rdpa_port_cfg_min_packet_size_get_ex(port_drv_priv_t *port, uint8_t *min_packet_size);
int rdpa_port_cfg_min_packet_size_set_ex(port_drv_priv_t *port, uint8_t min_packet_size);

uint32_t rdpa_port_rx_flow_index_get(rdd_vport_id_t vport, bdmf_boolean is_lan);
int __rdpa_port_max_pkt_size_get(struct bdmf_object *mo, uint16_t *max_pkt_size);


int port_attr_ingress_filter_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size);

int _rdpa_port_set_linked_bridge(rdd_vport_id_t index, bdmf_object_handle bridge_obj);
int _rdpa_port_set_linked_bridge_ex(struct bdmf_object *mo, bdmf_object_handle bridge_obj);

#if !defined(RDP_UFC) && defined(BCM_PON_XRDP)
void _port_set_tunnel_termination(struct bdmf_object *mo, bdmf_boolean enable);
#endif

int port_cfg_skip_mcast_whitelist_lkp_write_ex(port_drv_priv_t *port, bdmf_boolean skip_enable);
void port_destroy_ex(struct bdmf_object *mo);

int port_attr_pbit_to_dp_map_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size);

int rdpa_port_reconfig_rx_mirroring_ex(port_drv_priv_t *port);
bdmf_boolean vport_is_mirror_target(rdd_vport_id_t vport, bdmf_boolean is_rx);
int __rdpa_port_mirror_cfg_get(struct bdmf_object *mo, rdpa_port_mirror_cfg_t *cfg);

void rdpa_port_clear_all_accumulative_stats(rdd_vport_id_t vport);

struct bdmf_object *port_pbit_to_queue_get(struct bdmf_object *port);
void port_pbit_to_queue_set(struct bdmf_object *port, struct bdmf_object *table);

#define FFS(n, port) do { \
    port = ffs(n) - 1; \
    n &= ~(1L << port); \
} while (0)

static inline rdd_vport_id_t rdpa_port_get_next(rdd_vport_vector_t *ports)
{
    rdd_vport_id_t port;
    unsigned long low, high;

    if (!*ports)
        return RDPA_RDD_VPORT_ILLEGAL;

    high = *ports >> 32;
    low = *ports & 0xffffffff;
    if (low)
        FFS(low, port);
    else
    {
        FFS(high, port);
        port += 32;
    }
    *ports = ((unsigned long long)high << 32) | low;
    return port;
}


static inline uint32_t port_mapping_vport_get(rdpa_port_type type, uint32_t index)
{
    uint32_t vport;

    switch (type)
    {
#if defined(CONFIG_BCM_TCONT) || defined(EPON)
    case rdpa_port_gpon:
    case rdpa_port_xgpon:
    case rdpa_port_epon:
    case rdpa_port_epon_ae:
    case rdpa_port_emac_ae:
    case rdpa_port_xepon:
    case rdpa_port_hsp:
        BUG_ON(index != 0);
        vport = RDD_PON_WAN_VPORT;
        break;
#endif
#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    case rdpa_port_dsl:
        BUG_ON(index != 0);
        vport = RDD_DSL_WAN_VPORT;
        break;
#endif
    case rdpa_port_wlan:
        vport = index + RDD_WLAN0_VPORT;
        break;
    case rdpa_port_bond:
        vport = index + RDD_BOND0_VPORT;
        break;
    case rdpa_port_cpu:
        if (index == rdpa_cpu_pon)
            vport = RDD_CPU_CNTRL_VPORT;
        else if (index == rdpa_cpu_mirror)
            vport = RDD_CPU_MIRROR_VPORT;
        else
            vport = index + RDD_CPU0_VPORT;
        break;
#if defined(CONFIG_RUNNER_GDX_SUPPORT)
    case rdpa_port_gdx:
        vport = RDD_GDX_VPORT;
        break;
#endif

        /* Per-platform specific emac mappings */
    default:
        if ((unsigned)type >= rdpa_port_type__num_of || index >= PROJ_DEFS_NUMBER_OF_VPORTS)
            return PROJ_DEFS_NUMBER_OF_VPORTS;
        vport = port_vport_mapping[type][index]; /* XXX: Move to function, optimize */
        break;
    }

    return vport;
}

char *rdpa_port_descr(port_drv_priv_t *port);

rdpa_port_type rdpa_vport_to_type(rdd_vport_id_t vport);
bdmf_error_t port_tm_reconf(struct bdmf_object *mo, rdpa_port_tm_cfg_t *tm_cfg, bdmf_boolean post_init);
int port_attr_enable_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size);
int port_attr_bufmng_cfg_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size);
int port_attr_bufmng_cfg_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size);
int rdpa_port_get_egress_tm(struct bdmf_object *port_egress_obj, uint8_t wan_flow, bdmf_object_handle *p_egress_tm_obj);
int rdpa_port_find_queue_id(struct bdmf_object *port_egress_obj, int wan_flow, uint32_t queue_id, bdmf_object_handle *out_egress_tm, uint8_t *out_index);

#endif

