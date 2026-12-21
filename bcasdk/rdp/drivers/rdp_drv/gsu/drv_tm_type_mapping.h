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


#ifndef TM_TYPE_MAPPING_H
#define TM_TYPE_MAPPING_H

#include "rdp_drv_olt_cpe_compat.h"
#include "drv_tm_typedef.h"
#ifdef ONU
typedef bdmf_boolean    bcmgsu_bool;
typedef bdmf_boolean    bcmos_bool;
#else
typedef bcmos_bool      bcmgsu_bool;
#endif
#define BCMGSU_TRUE     (bcmgsu_bool)1
#define BCMGSU_FALSE    (bcmgsu_bool)0

/* ONU GSU types definitions and equivalence */

/*****************************************************************************************************/
/* Regular Scheduler input group configuration - SP0/SP1 have maximum 8 inputs/priorities            */
/* Reduced, Wide and Ultra-Wide schedulers do not have programmable sp0, dwrr0, sp1 and dwrr1 groups */
/*****************************************************************************************************/
typedef struct tm_input_group_cfg
{
    int16_t             dwrr0_offset;          /* Index of the first dwrr0 group input. If group disabled, stop index to be equal to start index (sp1_offset   = dwrr0_offset)   */
    int16_t             dwrr1_offset;          /* Index of the first dwrr1 group input. If group disabled, stop index to be equal to start index (dwrr1_end    = dwrr1_offset)   */
    int16_t             sp1_offset;            /* Index of the first sp1   group input. If group disabled, stop index to be equal to start index (dwrr1_offset = sp1_offset  )   */
    int16_t             dwrr1_end;             /* Index of the last  dwrr1 group input + 1.                                                                                      */
} tm_input_group_cfg;

/** TM input group parameters/macro's */
#define TM_INPUT_GROUP_CFG_DEFAULT                      ((tm_input_group_cfg){-1, -1, -1, -1})
#define TM_INPUT_GROUP_CFG_REDUCED_1_INPUT              ((tm_input_group_cfg){ 0,  1,  1,  1})
#define TM_INPUT_GROUP_CFG_REDUCED_2_INPUTS             ((tm_input_group_cfg){ 0,  2,  2,  2})

#ifdef ONU

/** TM scheduling element (node or queue) output scheduling params */
typedef int8_t   tm_priority;
typedef uint16_t tm_weight;
typedef int8_t   tm_pck_mode_ovh;

#define TM_PCK_MODE_OVH_MAX_VAL                          31
#define TM_PCK_MODE_OVH_MIN_VAL                          -32
#define TM_PCK_MODE_OVH_PACKET_MODE                     (tm_pck_mode_ovh)-128
#define TM_PCK_MODE_OVH_MIN_OVH                         (tm_pck_mode_ovh)TM_PCK_MODE_OVH_MIN_VAL
#define TM_PCK_MODE_OVH_NULL_OVH                        (tm_pck_mode_ovh)0
#define TM_PCK_MODE_OVH_MAX_OVH                         (tm_pck_mode_ovh)TM_PCK_MODE_OVH_MAX_VAL
#define TM_PCK_MODE_OVH_DEFAULT_OVH                     (tm_pck_mode_ovh)127

typedef struct
{
    tm_priority         priority;       /**< strict priority (0 = highest priority, -1 = internal highest priority value) */
    tm_weight           weight;         /**< DWRR weight */
} tm_sched_params;

/* Constants associated with tm_sched_params. */
#define TM_SCHED_PARAMS_PRIORITY_DEFAULT                (tm_priority)127
#define TM_SCHED_PARAMS_PRIORITY_MIN                    (tm_priority)RDP_TM_SCHED_PRIORITY_SP0_BASE
#define TM_SCHED_PARAMS_PRIORITY_MAX                    (tm_priority)RDP_TM_SCHED_PRIORITY_DWRR1
#define TM_SCHED_PARAMS_WEIGHT_DEFAULT                  (tm_weight)1U
#define TM_SCHED_PARAMS_WEIGHT_MIN                      (tm_weight)1U
#define TM_SCHED_PARAMS_WEIGHT_MAX                      (tm_weight)512U

/** TM shaping parameters (for CIR/PIR or EIR) */
typedef struct
{
    bcmgsu_bool     enable;             /**< Enable TM shaping */
    uint32_t        rate;               /**< shaping rate (kbps) */
    uint32_t        burst_size;         /**< max burst size (byte) */
    uint32_t        actual_rate;        /**< actual shaping rate (kbps) */
    uint32_t        actual_burst_size;  /**< actual max burst size (byte) */
} tm_shaping;

/* Constants associated with tm_shaping. */
#define TM_SHAPING_ENABLE_DEFAULT                       BCMGSU_FALSE
/* #define TM_SHAPING_BURST_SIZE_DEFAULT                   4294967295UL */
#define TM_SHAPING_BURST_SIZE_DEFAULT                   0xFFFFFFFF

/** TM scheduler node type */
typedef enum
{
    TM_SCHED_NODE_TYPE__BEGIN         = 0,
    TM_SCHED_NODE_TYPE_GENERIC_NODE   = 0,  /**< TM scheduler generic node */
    TM_SCHED_NODE_TYPE_REDUCED_NODE   = 1,  /**< TM scheduler reduced node */
    TM_SCHED_NODE_TYPE_REGULAR_NODE   = 2,  /**< TM scheduler regular node */
    TM_SCHED_NODE_TYPE_WIDE_NODE      = 3,  /**< TM scheduler wide node */
    TM_SCHED_NODE_TYPE_ULTRAWIDE_NODE = 4,  /**< TM scheduler ultrawide node */
    TM_SCHED_NODE_TYPE__NUM_OF,             /**< Constant to use for sizing arrays - note that enum may have holes. */
} tm_sched_node_type;

#define OBJECT_ONE_TO_ONE       0
#define QUEUE_ONE_TO_ONE        OBJECT_ONE_TO_ONE
#define QUEUE_DUAL_RATE         1
#define QUEUE_BOTH_QM           2
#define QUEUE_L4S               3
#define QUEUE_L4S_BOTH_QM       4
#define QUEUE_SERVICE_Q         5

#define L4S_QSET_SIZE           2
/* SERVICE_Q_QSET_SIZE defined in project_data_structures.xml */

/* Constants associated with bcmgsu_sched_cfg_data. */
#define TM_SCHED_CFG_DATA_NUM_HP_INPUTS_DEFAULT         65535U
#define TM_SCHED_CFG_DATA_NUM_HP_INPUTS_MIN             1U

typedef enum
{
    TM_QUEUE_AQM_TYPE__BEGIN      = 0,
    TM_QUEUE_AQM_TYPE_NONE        = 0,  /**< None */
    TM_QUEUE_AQM_TYPE_PI2         = 1,  /**< Pi2 single queue */
    TM_QUEUE_AQM_TYPE_L4S         = 2,  /**< L4S managed pair of queues - ONU: Low latency queue (second one) of the L4S queue pair */
    TM_QUEUE_AQM_TYPE_WRED        = 3,  /**< WRED queue */
    TM_QUEUE_AQM_TYPE_PI2_CLASSIC = 4,  /**< ONU: Pi2 classic for the first queue of the L4S queue pair */
    TM_QUEUE_AQM_TYPE__NUM_OF,          /**< Constant to use for sizing arrays - note that enum may have holes. */
} tm_queue_aqm_type;

#define BCMGSU_FIELD_SET(_s_ptr, _s_type, _f_name, _field_value) \
    do \
    { \
        (_s_ptr)->_f_name = (_field_value); \
    } while(0)


typedef enum
{
    TMGROUP_FIRST = RDD_VPORT_FIRST,

    TMGROUP_LAN0 = RDD_LAN0_VPORT,
    TMGROUP_LAN1 = RDD_LAN1_VPORT,
    TMGROUP_LAN2 = RDD_LAN2_VPORT,
    TMGROUP_LAN3 = RDD_LAN3_VPORT,
    TMGROUP_LAN4 = RDD_LAN4_VPORT,
    TMGROUP_LAN_FIRST = TMGROUP_LAN0,
    TMGROUP_LAN_LAST  = TMGROUP_LAN4,
    TMGROUP_WAN0 = RDD_WAN0_VPORT,
    TMGROUP_CPU0 = RDD_CPU0_VPORT,

    /* TM-specific VPORTs */
    TMGROUP_SERVICE_Q = RDD_VPORT_LAST+1,

    TMGROUP_LAST = TMGROUP_SERVICE_Q,
    TMGROUP_SIZE = TMGROUP_LAST + 1,
    TMGROUP_NONE = TMGROUP_LAST + 1,
} tmgroup_id_e;

typedef enum
{
    EGRESS_PORT_PROFILE_NNI_50GBPS = 0,
    EGRESS_PORT_PROFILE_NNI_100GBPS = 1,
    EGRESS_PORT_PROFILE_NNI_200GBPS = 2,
    EGRESS_PORT_PROFILE_NNI_400GBPS = 3,
    FIRST_DS_EGRESS_PORT_PROFILE = 4,
    EGRESS_PORT_PROFILE_PON_10GBPS = 4,
    EGRESS_PORT_PROFILE_PON_25GBPS = 5,
    EGRESS_PORT_PROFILE_PON_50GBPS = 6,
    EGRESS_PORT_PROFILE_PON_10GBPS_2X_RESOURCES = 7,
    EGRESS_PORT_PROFILE_PON_50GBPS_2X_RESOURCES = 8,
    EGRESS_PORT_PROFILE_PON_10GBPS_4X_RESOURCES = 9,
    EGRESS_PORT_PROFILE_PON_50GBPS_4X_RESOURCES = 10,
    LAST_DS_EGRESS_PORT_PROFILE = 10,
    EGRESS_PORT_PROFILE_TRAP = 11,
    EGRESS_PORT_PROFILE_TRAP_2X_RESOURCES = 12,
    EGRESS_PORT_PROFILE_TRAP_4X_RESOURCES = 13,
    EGRESS_PORT_PROFILE_REPROC = 14,
    EGRESS_PORT_PROFILE_PMA_10 = 15,
    EGRESS_PORT_PROFILE_MIRROR = 16,
    EGRESS_PORT_PROFILE_UNUSED = 17,
    EGRESS_PORT_PROFILE__NUM_OF = 18
} egress_port_profile_id_e;



typedef enum
{
    PORT_STATE_NOT_AVAILABLE_RDP_SYSTEM = 0, /* default value - set when a phy rdp_port is not available based on rdp_system.ports_profile */
    PORT_STATE_NOT_AVAILABLE_RESOURCE =   1, /* set when a phy rdp_port hw resource allocation or constraint makes the tree unavailable for another port */
    PORT_STATE_NOT_CONFIGURED =           2, /* set when an rdp_port is available, but not yet configured */
    PORT_STATE_CONFIGURED =               3, /* set when rdp_port has been configured */
} port_state_e;


typedef struct
{
    uint8_t tmgroup_id;
    uint8_t is_phy;
    uint8_t multi_root;
    uint8_t bbh_tx_chan_id;
    uint8_t bbh_tx_local_port_id;
    uint8_t gsu_id;
    egress_port_profile_id_e egress_default_port_profile_id;
} phy_tmgroup_egress_map_s;



typedef enum
{
    BCMOLT_RDP_MAC_TYPE_E_GPON = 0, /**< 1G PON */
    BCMOLT_RDP_MAC_TYPE_E_XGPON = 1, /**< 10G XG-PON/XGS-PON */
    BCMOLT_RDP_MAC_TYPE_E_GSPON = 2, /**< 25G GS-PON */
    BCMOLT_RDP_MAC_TYPE_E_HSP = 3, /**< 50G HSP */
    BCMOLT_RDP_MAC_TYPE_E_EPON = 4, /**< all EPON modes */
    BCMOLT_RDP_MAC_TYPE_E_NNI = 5, /**< For 50-400Gbps NNI */
    BCMOLT_RDP_MAC_TYPE_E_XFI = 6, /**< 10G XFI */
    BCMOLT_RDP_MAC_TYPE_E_AE = 7, /**< Active Ethernet */
    BCMOLT_RDP_MAC_TYPE_E_REPROC = 8, /**< Internal (reproc ports) */
    BCMOLT_RDP_MAC_TYPE_E_QM = 9, /**< Internal (QM ports) */
    BCMOLT_RDP_MAC_TYPE_E_SYSPORT = 10, /**< Internal (system ports) */
    BCMOLT_RDP_MAC_TYPE_E_ONU = 11, /**< ONU HSP */
    BCMOLT_RDP_MAC_TYPE_E_ONU_TX = 12, /**< ONU HSP (TX/US only) */
    BCMOLT_RDP_MAC_TYPE_E_GEPON = 13, /**< 25G GEPON */
    BCMOLT_RDP_MAC_TYPE_E_NOT_SET = 255, /**< Not set */
} bcmolt_rdp_mac_type_e;

#else

/* OLT GSU types definitions and equivalence */

#include "bcmolt_api_model_api_structs.h"

/** TM scheduling element (node or queue) output scheduling params */
typedef bcmolt_rdp_tm_priority          tm_priority;
typedef bcmolt_rdp_tm_weight            tm_weight;
typedef bcmolt_rdp_tm_sched_params      tm_sched_params;
typedef bcmolt_rdp_tm_pck_mode_ovh      tm_pck_mode_ovh;

#define TM_SCHED_PARAMS_PRIORITY_DEFAULT                BCMOLT_RDP_TM_SCHED_PARAMS_PRIORITY_DEFAULT
#define TM_SCHED_PARAMS_PRIORITY_MIN                    BCMOLT_RDP_TM_SCHED_PARAMS_PRIORITY_MIN
#define TM_SCHED_PARAMS_PRIORITY_MAX                    BCMOLT_RDP_TM_SCHED_PARAMS_PRIORITY_MAX
#define TM_SCHED_PARAMS_WEIGHT_DEFAULT                  BCMOLT_RDP_TM_SCHED_PARAMS_WEIGHT_DEFAULT
#define TM_SCHED_PARAMS_WEIGHT_MIN                      BCMOLT_RDP_TM_SCHED_PARAMS_WEIGHT_MIN
#define TM_SCHED_PARAMS_WEIGHT_MAX                      BCMOLT_RDP_TM_SCHED_PARAMS_WEIGHT_MAX
#define TM_PCK_MODE_OVH_PACKET_MODE                     BCMOLT_RDP_TM_PCK_MODE_OVH_PACKET_MODE
#define TM_PCK_MODE_OVH_MIN_OVH                         BCMOLT_RDP_TM_PCK_MODE_OVH_MIN_OVH
#define TM_PCK_MODE_OVH_NULL_OVH                        BCMOLT_RDP_TM_PCK_MODE_OVH_NULL_OVH
#define TM_PCK_MODE_OVH_MAX_OVH                         BCMOLT_RDP_TM_PCK_MODE_OVH_MAX_OVH
#define TM_PCK_MODE_OVH_DEFAULT_OVH                     BCMOLT_RDP_TM_PCK_MODE_OVH_DEFAULT_OVH

/** TM scheduler node type */
typedef bcmolt_rdp_tm_sched_node_type   tm_sched_node_type;

#define TM_SCHED_NODE_TYPE__BEGIN                       BCMOLT_RDP_TM_SCHED_NODE_TYPE__BEGIN
#define TM_SCHED_NODE_TYPE_GENERIC_NODE                 BCMOLT_RDP_TM_SCHED_NODE_TYPE_GENERIC_NODE
#define TM_SCHED_NODE_TYPE_REDUCED_NODE                 BCMOLT_RDP_TM_SCHED_NODE_TYPE_REDUCED_NODE
#define TM_SCHED_NODE_TYPE_REGULAR_NODE                 BCMOLT_RDP_TM_SCHED_NODE_TYPE_REGULAR_NODE
#define TM_SCHED_NODE_TYPE_WIDE_NODE                    BCMOLT_RDP_TM_SCHED_NODE_TYPE_WIDE_NODE
#define TM_SCHED_NODE_TYPE_ULTRAWIDE_NODE               BCMOLT_RDP_TM_SCHED_NODE_TYPE_ULTRAWIDE_NODE
#define TM_SCHED_NODE_TYPE__NUM_OF                      BCMOLT_RDP_TM_SCHED_NODE_TYPE__NUM_OF

/** TM shaping parameters (for CIR/PIR or EIR) */
typedef bcmolt_rdp_tm_shaping           tm_shaping;

/* Constants associated with tm_shaping. */
#define TM_SHAPING_ENABLE_DEFAULT                       BCMOLT_RDP_TM_SHAPING_ENABLE_DEFAULT
#define TM_SHAPING_BURST_SIZE_DEFAULT                   BCMOLT_RDP_TM_SHAPING_BURST_SIZE_DEFAULT

/* Constants associated with bcmgsu_sched_cfg_data. */
#define TM_SCHED_CFG_DATA_NUM_HP_INPUTS_DEFAULT         BCMOLT_RDP_TM_SCHED_CFG_DATA_NUM_HP_INPUTS_DEFAULT
#define TM_SCHED_CFG_DATA_NUM_HP_INPUTS_MIN             BCMOLT_RDP_TM_SCHED_CFG_DATA_NUM_HP_INPUTS_MIN

/** TM queue AQM type */
typedef bcmolt_rdp_tm_queue_aqm_type    tm_queue_aqm_type;

#define TM_QUEUE_AQM_TYPE__BEGIN                        BCMOLT_RDP_TM_QUEUE_AQM_TYPE__BEGIN
#define TM_QUEUE_AQM_TYPE_NONE                          BCMOLT_RDP_TM_QUEUE_AQM_TYPE_NONE
#define TM_QUEUE_AQM_TYPE_PI2                           BCMOLT_RDP_TM_QUEUE_AQM_TYPE_PI2
#define TM_QUEUE_AQM_TYPE_L4S                           BCMOLT_RDP_TM_QUEUE_AQM_TYPE_L4S
#define TM_QUEUE_AQM_TYPE_WRED                          BCMOLT_RDP_TM_QUEUE_AQM_TYPE_WRED
#define TM_QUEUE_AQM_TYPE_PI2_CLASSIC                   BCMOLT_RDP_TM_QUEUE_AQM_TYPE__NUM_OF
#define TM_QUEUE_AQM_TYPE__NUM_OF                       (BCMOLT_RDP_TM_QUEUE_AQM_TYPE__NUM_OF + 1)

#define BCMGSU_FIELD_SET                                BCMOLT_FIELD_SET

#endif

typedef struct
{
    tm_sched_node_type type;
    uint32_t           db_node_id;
    uint32_t           parent_db_node_id;
    uint16_t           root_id;
    tm_pck_mode_ovh    pck_overhead;
    tm_input_group_cfg group_cfg;
    tm_sched_params    sched_params[2];
    tm_shaping         shaping[2];
} tm_sched_config;

typedef struct
{
    int                queue_id;
    uint32_t           parent_db_node_id;
    tm_sched_params   *sched_params;            /* Pointer to 2 positions */
    tm_shaping        *shaping;                 /* Pointer to 2 positions */
    int                wred_profile_index;
    int                res_profile_index;       /* buffer reservation profile for queue_context */
    tm_queue_aqm_type  rdp_aqm_type;
} tm_queue_config;

#endif


