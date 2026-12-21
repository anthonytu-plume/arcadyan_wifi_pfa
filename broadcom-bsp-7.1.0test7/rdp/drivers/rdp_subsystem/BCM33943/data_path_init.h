/*
* <:copyright-BRCM:2015:proprietary:standard
*
*    Copyright (c) 2015 Broadcom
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

#ifndef _DATA_PATH_INIT_
#define _DATA_PATH_INIT_



#ifdef __cplusplus
extern "C" {
#endif
#include "rdp_drv_olt_cpe_compat.h"
#include "bdmf_data_types.h"
#include "rdp_drv_dis_reor.h"
#include "xrdp_autogens.h"
#include "drv_tm_type_mapping.h"
#include "drv_tm_common.h"

#include "packing.h"
#include "rdd_data_structures_auto.h"
#include "drv_tm_common_structs_and_defines.h"
#include "drv_tm_type_mapping.h"
#include "rdpa_types.h"
#include "rdp_drv_qm.h"


#define INVALID_GSU_ID                           (255)
#define INVALID_BBH_ID                           (255)
#define IS_PHY_VPORT(tmgroup_id)    (data_path_vport_is_physical_port(tmgroup_id))
#define IS_MULTI_ROOT(tmgroup_id)   (data_path_vport_is_multi_root(tmgroup_id))

#define MAX_PROTECTION_MEMBERS (2)
#define MAX_LAG_MEMBERS        (8)
#define MAX_NUM_MEMBERS        (MAX_PROTECTION_MEMBERS*MAX_LAG_MEMBERS)

/* defines for conveniently passing arguments to data_path_set_crdp_port_cfg() */
/* bdmf_boolean enable, bdmf_boolean disable, bdmf_boolean configure, bdmf_boolean unconfigure */
#define CONFIGURE_NO_ENABLE BDMF_FALSE, BDMF_FALSE, BDMF_TRUE, BDMF_FALSE
#define CONFIGURE_ENABLE    BDMF_TRUE, BDMF_FALSE, BDMF_TRUE, BDMF_FALSE
#define ENABLE_NO_CONFIGURE BDMF_TRUE, BDMF_FALSE, BDMF_FALSE, BDMF_FALSE
#define UNCONFIGURE_NO_DISABLE BDMF_FALSE, BDMF_FALSE, BDMF_FALSE, BDMF_TRUE
#define UNCONFIGURE_DISABLE    BDMF_FALSE, BDMF_TRUE, BDMF_FALSE, BDMF_TRUE
#define DISABLE_NO_UNCONFIGURE BDMF_FALSE, BDMF_TRUE, BDMF_FALSE, BDMF_FALSE
/* tx argument mapping */
#define IS_TX BDMF_TRUE
#define IS_RX BDMF_FALSE
/* reset argument mapping */
#define IS_ENABLE BDMF_FALSE
#define IS_DISABLE BDMF_TRUE

#define PD_FIFO_SIZE_DEFAULT            (qm_pd_fifo_size_4)
#define RNR_TX_PD_ARRAY_SIZE_DEFAULT    (16)
#define PD_FIFO_MEM_GROUPING_DEFAULT    (1)

#define PROPRIETARY_TAG_OFFSET             0
#define ETHER_TYPE_OFFSET                 12

/* EPON OAM: 0x8809, ethertype only -- matches XRDP's EPON_CONTROL_PATTERN behavior
 * (BCM6837/data_path_init.h), which uses a single combined MPCP+OAM rule with no
 * requirement on anything past the ethertype; direct_flow.c does the MPCP-vs-OAM
 * split in firmware from the real ethertype.  */
#define PATTERN_EPON_OAM_DATA        0x88090000
#define PATTERN_EPON_OAM_MASK        0xFFFF0000

/* MPCP: 0x8808/Sub-type 0..65535 */
#define PATTERN_MPCP_DATA            0x88080000
#define PATTERN_MPCP_MASK            0xFFFF0000

#define PON_PATTERN_MATCH_MASK ((1 << BBH_RX_PATTERN_MATCH_IDX_0) | (1 << BBH_RX_PATTERN_MATCH_IDX_1))
#define NO_PATTERN_MATCH_MASK (0)

typedef enum
{
    BBH_RX_PATTERN_MATCH_PROFILE_ID_0 = 0,
    BBH_RX_PATTERN_MATCH_PROFILE_ID_FIRST = BBH_RX_PATTERN_MATCH_PROFILE_ID_0,
    BBH_RX_PATTERN_MATCH_PROFILE_ID_1 = 1,
    BBH_RX_PATTERN_MATCH_PROFILE_ID_2 = 2,
    BBH_RX_PATTERN_MATCH_PROFILE_ID_LAST = BBH_RX_PATTERN_MATCH_PROFILE_ID_2,
    BBH_RX_PATTERN_MATCH_PROFILE_ID_NOT_SET = 255
} bbh_rx_pattern_match_profile_id_e;



bdmf_error_t data_path_pre_init(void);
rdpa_port_type data_path_vport_port_type_get(tmgroup_id_e tmgroup_id);
void data_path_vport_port_type_set(tmgroup_id_e tmgroup_id, rdpa_port_type port_type);
void data_path_vport_port_state_set(tmgroup_id_e tmgroup_id, port_state_e port_state);
bdmf_boolean data_path_vport_is_physical_port(tmgroup_id_e tmgroup_id);
bdmf_boolean data_path_vport_is_multi_root(tmgroup_id_e tmgroup_id);
bdmf_boolean data_path_vport_is_valid(tmgroup_id_e tmgroup_id);
bdmf_boolean data_path_vport_is_configured(tmgroup_id_e tmgroup_id);
tmgroup_id_e data_path_get_vport_id_parent(tmgroup_id_e tmgroup_id);
tmgroup_id_e data_path_get_vport_id_master(tmgroup_id_e tmgroup_id);


bdmf_error_t data_path_set_crdp_port_cfg(tmgroup_id_e vport_id, rdpa_speed_type port_speed, rdpa_port_type port_type, /*bdmf_boolean has_proprietary_tag, */bdmf_boolean tx, bdmf_boolean enable, bdmf_boolean disable, bdmf_boolean configure, bdmf_boolean unconfigure);


bdmf_error_t data_path_get_vport_member_list(tmgroup_id_e tmgroup_id, uint32_t *list_size, tmgroup_id_e list[], bdmf_boolean report_phy_members, bdmf_boolean eligible_state_used_only);


uint8_t data_path_get_bbh_tx_chan_id_by_vport_id(tmgroup_id_e tmgroup_id);
uint8_t data_path_get_bbh_tx_local_port_id_by_vport_id(tmgroup_id_e tmgroup_id);

/* TM */
uint16_t data_path_get_port_target_pd_size(tmgroup_id_e tmgroup_id, rdpa_speed_type port_speed);
uint8_t  data_path_get_gsu_id_by_vport_id(tmgroup_id_e tmgroup_id);
uint32_t data_path_get_vport_id_by_gsu_id(const int gsu_id);

uint32_t data_path_get_max_aggr_size_by_vport_id(tmgroup_id_e tmgroup_id);

egress_port_profile_id_e data_path_get_default_profile_id_by_gsu_idx(const int gsu_idx);
egress_port_profile_id_e data_path_get_profile_id_by_vport_id_and_port_speed(const tmgroup_id_e tmgroup_id, rdpa_speed_type port_speed, bdmf_boolean half_density);



    
uint32_t data_path_init_fiber(rdd_mac_type mac_type, rdpa_speed_type speed);
uint32_t data_path_init_gbe(rdpa_emac wan_emac);
int set_ug_thresholds(uint8_t ug_idx, uint32_t fpm_max_thr, uint32_t reserved_packet_buffer);
uint32_t fpm_get_dqm_extra_fpm_tokens(void);

/* ubus */
/* Interrupts: use UBUS responder bridge */
#define ag_drv_ubus_slv_rnr_intr_ctrl_isr_set ag_drv_crdp_rcg_ubus_responder_brdg_rnr_intr_ctrl_isr_set
#define ag_drv_ubus_slv_rnr_intr_ctrl_isr_get ag_drv_crdp_rcg_ubus_responder_brdg_rnr_intr_ctrl_isr_get
#define UBUS_SLV_BLOCK CRDP_ACC_UBUS_RESP_BRDG_BLOCK
#define UBUS_SLV_RNR_INTR_CTRL_ITR_REG_OFFSET CRDP_ACC_UBUS_RESP_BRDG_RNR_INTR_CTRL_ITR_REG_OFFSET
#define UBUS_SLV_RNR_INTR_CTRL_ITR_REG CRDP_ACC_UBUS_RESP_BRDG_RNR_INTR_CTRL_ITR_REG

/*
 * Runner profiling: ALL_RNR_CMN[0-2] each contain rcq_common_regs_runner_profiling which
 * generates the profiling_on signal used by use_internal_trigger=1 to gate rnr_core_cntrs.
 * ALL_RNR_CMN instances map to runner quads:
 *   instance 0: covers TM runners 10-11 (2 TM)
 *   instance 1: covers processing runners 0-7
 *   instance 2: covers processing runners 8-9
 *   (10 PP + 2 TM = 12 total runners)
 * 
 * CRDP_PROFILING_CMN_INST_COUNT = 3 covers all 12 runners (instance 0 TM/EGR, instances 1-2 processing).
 */
#define CRDP_PROFILING_CMN_INST_COUNT  3  /* ALL_RNR_CMN instances 0 (EGR/TM), 1 (RCG0), 2 (RCG1) */

static inline int crdp_ubus_slv_profiling_cycle_num_set(uint32_t cycles)
{
    int i, rc = BDMF_ERR_OK;
    for (i = 0; i < CRDP_PROFILING_CMN_INST_COUNT && !rc; i++)
        rc = ag_drv_all_rnr_cmn_rcq_common_regs_runner_profiling_profiling_cycle_num_set(i, cycles);
    return rc;
}

static inline int crdp_ubus_slv_profiling_cfg_set(bdmf_boolean counter_enable, bdmf_boolean profiling_start,
                                                   bdmf_boolean manual_stop_mode, bdmf_boolean do_manual_stop)
{
    int i, rc = BDMF_ERR_OK;
    for (i = 0; i < CRDP_PROFILING_CMN_INST_COUNT && !rc; i++)
        rc = ag_drv_all_rnr_cmn_rcq_common_regs_runner_profiling_profiling_cfg_set(i, counter_enable,
                                                                                   profiling_start,
                                                                                   manual_stop_mode,
                                                                                   do_manual_stop);
    return rc;
}

static inline int crdp_ubus_slv_profiling_status_get(bdmf_boolean *profiling_on, uint32_t *cycles_counter)
{
    return ag_drv_all_rnr_cmn_rcq_common_regs_runner_profiling_profiling_status_get(0, profiling_on,
                                                                                    cycles_counter);
}

#define ag_drv_ubus_slv_profiling_cycle_num_set crdp_ubus_slv_profiling_cycle_num_set
#define ag_drv_ubus_slv_profiling_cfg_set       crdp_ubus_slv_profiling_cfg_set
#define ag_drv_ubus_slv_profiling_status_get    crdp_ubus_slv_profiling_status_get


#define xrdp_usleep(_a) bdmf_usleep(_a)
#define xrdp_msleep(_a) bdmf_msleep(_a)
#define DPI_TRACE(fmt, args...)
#define xrdp_memset memset
#define xrdp_memcpy memcpy
#define xrdp_alloc(_a) bdmf_alloc(_a)

#if !defined(ARRAY_SIZE)
#define ARRAY_SIZE(x) (sizeof(x)/sizeof((x)[0]))
#endif

/* includes */
#include "bdmf_data_types.h"
#include "rdp_common.h"
#include "rdp_platform.h"
#include "rdd_init.h"

#ifdef CONFIG_BRCM_QEMU
#define QEMU_LOG bdmf_trace
#else
#define QEMU_LOG(...) do{ } while ( 0 )
#endif

/* functions */
int data_path_init(dpi_params_t *dpi_params);

/* NATC helpers */
uint32_t data_path_init_natc_tbl_en_mask_get(void);
int data_path_natc_init(uint8_t natc_id, dpi_params_t *p_dpi_cfg);

/* call SMC to turn on rnr cores*/
uint32_t runner_enable(void);
int runner_init(void);
uint32_t data_path_init_gbe(rdpa_emac wan_emac);

#ifdef __cplusplus
}
#endif
#endif /*_DATA_PATH_INIT_*/

