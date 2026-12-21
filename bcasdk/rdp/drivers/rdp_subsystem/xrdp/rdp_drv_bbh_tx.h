/*
    <:copyright-BRCM:2015:DUAL/GPL:standard

       Copyright (c) 2015 Broadcom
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

#ifndef DRV_BBH_TX_H_INCLUDED
#define DRV_BBH_TX_H_INCLUDED

#ifdef __cplusplus
extern "C"
{
#endif


/*****************************************************************************/
/*                                                                           */
/* Include files                                                             */
/*                                                                           */
/*****************************************************************************/
#include "xrdp_drv_bbh_tx_ag.h"
#include "rdp_drv_bbh_tx_common.h"

#ifndef XRDP_BBH_PER_LAN_PORT
#ifdef BCM63158
#define BBH_TX_BLOCK_COUNT BBH_TX_ID_NUM
#define BBH_TX_WAN_ID      BBH_TX_ID_PON
#define BBH_TX_DS_ID       BBH_TX_LAN
#elif CHIP_VER >= RDP_GEN_60
#define BBH_TX_BLOCK_COUNT BBH_TX_ID_NUM
#if !defined(BCM6888) && !defined(BCM68880) && !defined(BCM6837) && !defined(BCM68375) && !defined(BCM68565) && !defined(BCM68565B0) && !defined(BCM6885) && !defined(BCM33943)
#define BBH_TX_DS_ID       BBH_TX_ID_LAN
#endif
#if defined(BCM_PON_XRDP) || defined(BCM6813)
#define BBH_TX_WAN_ID      BBH_TX_ID_PON
#else
#define BBH_TX_WAN_ID      BBH_TX_ID_DSL
#endif
#else
#define BBH_TX_BLOCK_COUNT 2
#define BBH_TX_WAN_ID      1
#define BBH_TX_DS_ID       0
#endif
#else
#define BBH_TX_BLOCK_COUNT BBH_ID_NUM
#define BBH_TX_WAN_ID      BBH_ID_PON
#endif

/* size of each one of FIFOs 0-7 is 2.5K - value is /8 */
#if (CHIP_VER < RDP_GEN_62 || defined(BCM6837))

#define BBH_TX_LAN_FE_FIFO_SIZE 319
#define BBH_TX_LAN_FE_FIFO_BASE_0 0
#define BBH_TX_LAN_FE_FIFO_BASE_1 (BBH_TX_LAN_FE_FIFO_BASE_0 + BBH_TX_LAN_FE_FIFO_SIZE + 1)
#define BBH_TX_LAN_FE_FIFO_BASE_2 (BBH_TX_LAN_FE_FIFO_BASE_1 + BBH_TX_LAN_FE_FIFO_SIZE + 1)
#define BBH_TX_LAN_FE_FIFO_BASE_3 (BBH_TX_LAN_FE_FIFO_BASE_2 + BBH_TX_LAN_FE_FIFO_SIZE + 1)
#define BBH_TX_LAN_FE_FIFO_BASE_4 (BBH_TX_LAN_FE_FIFO_BASE_3 + BBH_TX_LAN_FE_FIFO_SIZE + 1)
#define BBH_TX_LAN_FE_FIFO_BASE_5 (BBH_TX_LAN_FE_FIFO_BASE_4 + BBH_TX_LAN_FE_FIFO_SIZE + 1)
#if CHIP_VER >= RDP_GEN_62
#define BBH_TX_LAN_FE_FIFO_BASE_6 (BBH_TX_LAN_FE_FIFO_BASE_5 + BBH_TX_LAN_FE_FIFO_SIZE + 1)
#define BBH_TX_LAN_FE_FIFO_BASE_7 (BBH_TX_LAN_FE_FIFO_BASE_6 + BBH_TX_LAN_FE_FIFO_SIZE + 1)
#else
#define BBH_TX_LAN_FE_FIFO_BASE_6 0
#define BBH_TX_LAN_FE_FIFO_BASE_7 0
#endif

/* size of each one of FIFOs 0-7 is 40 PDs */
#define BBH_TX_LAN_FE_PD_FIFO_SIZE 39
#define BBH_TX_LAN_FE_PD_FIFO_BASE_0 0
#define BBH_TX_LAN_FE_PD_FIFO_BASE_1 (BBH_TX_LAN_FE_PD_FIFO_BASE_0 + BBH_TX_LAN_FE_PD_FIFO_SIZE + 1)
#define BBH_TX_LAN_FE_PD_FIFO_BASE_2 (BBH_TX_LAN_FE_PD_FIFO_BASE_1 + BBH_TX_LAN_FE_PD_FIFO_SIZE + 1)
#define BBH_TX_LAN_FE_PD_FIFO_BASE_3 (BBH_TX_LAN_FE_PD_FIFO_BASE_2 + BBH_TX_LAN_FE_PD_FIFO_SIZE + 1)
#define BBH_TX_LAN_FE_PD_FIFO_BASE_4 (BBH_TX_LAN_FE_PD_FIFO_BASE_3 + BBH_TX_LAN_FE_PD_FIFO_SIZE + 1)
#define BBH_TX_LAN_FE_PD_FIFO_BASE_5 (BBH_TX_LAN_FE_PD_FIFO_BASE_4 + BBH_TX_LAN_FE_PD_FIFO_SIZE + 1)
#if CHIP_VER >= RDP_GEN_62
#define BBH_TX_LAN_FE_PD_FIFO_BASE_6 (BBH_TX_LAN_FE_PD_FIFO_BASE_5 + BBH_TX_LAN_FE_PD_FIFO_SIZE + 1)
#define BBH_TX_LAN_FE_PD_FIFO_BASE_7 (BBH_TX_LAN_FE_PD_FIFO_BASE_6 + BBH_TX_LAN_FE_PD_FIFO_SIZE + 1)
#else
#define BBH_TX_LAN_FE_PD_FIFO_BASE_6 0
#define BBH_TX_LAN_FE_PD_FIFO_BASE_7 0
#endif

#endif

/* BBH TX fifo size in bytes */
#define BBH_TX_FIFO_BYTES_LAN_LIMIT      4096
#define BBH_TX_FIFO_BYTES_WAN_1G_LIMIT   2048
#define BBH_TX_FIFO_BYTES_WAN_10G_LIMIT  8192
/* Threshold for BBH TX wakeup, the value is in 8-bytes resolution */
#define BBH_TX_FIFO_BYTES_THRESHOLD          75/100
#define BBH_TX_FIFO_BYTES_THRESHOLD_LAN      (BBH_TX_FIFO_BYTES_LAN_LIMIT * BBH_TX_FIFO_BYTES_THRESHOLD)/8
#define BBH_TX_FIFO_BYTES_THRESHOLD_WAN_1G   (BBH_TX_FIFO_BYTES_WAN_1G_LIMIT * BBH_TX_FIFO_BYTES_THRESHOLD)/8
#define BBH_TX_FIFO_BYTES_THRESHOLD_WAN_10G  (BBH_TX_FIFO_BYTES_WAN_10G_LIMIT * BBH_TX_FIFO_BYTES_THRESHOLD)/8

/* Maximal PD prefetch byte threshold, in 32 byte resolution */
#define DRV_BBH_TX_MAXIMAL_PD_PREFETCH_BYTE_THRESHOLD_IN_32_BYTE               ( 4095 )

#define LAN_QUEUE_PAIRS 4
/* TX threshold should be 2K. value is in 8B resolution */
#define LAN_TX_THRESHOLD 256


typedef struct
{
    bdmf_boolean stop_len_err;
    bdmf_boolean cmp_width;
} epon_cfg_t;


typedef enum
{
    PDSEL,            /**< pd_array_sel - rd from the PD FIFO */
    PDVSEL,           /**< pd_valid_array_sel - rd from the PD valid array */
    PDEMPTYSEL,       /**< pd_empty_array_sel - rd from the PD empty array */
    PDFULLSEL,        /**< pd_full_array_sel - rd from the PD Full array */
    PDBEMPTYSEL,      /**< pd_below_empty_array_sel - rd from the PD beliow empty array */
    PDFFWKPSEL,       /**< pd_full_for_wakeup_array_sel - rd from the PD full for wakeup empty array */
    FBNSEL,           /**< first_BN_array_sel - rd from the first BN array */
    FBNVSEL,          /**< first_BN_valid_array_sel - rd from the first BN valid array */
    FBNEMPTYSEL,      /**< first_BN_empty_array_sel - rd from the first BN empty array */
    FBNFULLSEL,       /**< first_BN_full_array_sel - rd from the first BN full array */
    GETNEXTSEL,       /**< get_next_array_sel - rd from the first Get Next array */
    GETNEXTVSEL,      /**< get_next_valid_array_sel - rd from the get_next valid array */
    GETNEXTEMPTYSEL,  /**< get_next_empty_array_sel - rd from the get next empty array */
    GETNEXTFULLSEL,   /**< get_next_full_array_sel - rd from the get next full array */
    GPNCNTXTSEL,      /**< gpon_context_array_sel - rd from the gpon context array */
    BPMSEL,           /**< BPM_FIFO_sel - rd from the BPM FIFO */
    BPMFSEL,          /**< BPM_FLUSH_FIFO_sel - rd from the BPM FLUSH FIFO */
    SBPMSEL,          /**< SBPM_FIFO_sel - rd from the SBPM FIFO */
    SBPMFSEL,         /**< SBPM_FLUSH_FIFO_sel - rd from the SBPM FLUSH FIFO */
    STSSEL,           /**< sts_array_sel - rd from the STS FIFO */
    STSVSEL,          /**< sts_valid_array_sel - rd from the STS valid array */
    STSEMPTYSEL,      /**< sts_empty_array_sel - rd from the STS empty array */
    STSFULLSEL,       /**< sts_full_array_sel - rd from the STS Full array */
    STSBEMPTYSEL,     /**< sts_below_empty_array_sel - rd from the STS beliow empty array */
    STSFFWKPSEL,      /**< sts_full_for_wakeup_array_sel - rd from the STS full for wakeup empty array */
    MSGSEL,           /**< msg_array_sel - rd from the MSG FIFO */
    MSGVSEL,          /**< msg_valid_array_sel - rd from the msg valid array */
    EPNREQSEL,        /**< epon_request_FIFO_sel - rd from the epon request FIFO */
    DATASEL,          /**< DATA_FIFO_sel - rd from the DATA FIFO (SRAM and DDR) */
    REORDERSEL,       /**< reorder_FIFO_sel - rd from the reorder FIFO */
    TSINFOSEL,        /**< Timestamp_info_FIFO_sel - rd from the Timestamp Info FIFO */
    MACTXSEL          /**< MAC_TX_FIFO_sel - rd from the MAC TX FIFO. */
} bbh_tx_indirect_debug_registers_t;


/******************************************************************************/
/*                                                                            */
/* Functions prototypes                                                       */
/*                                                                            */
/******************************************************************************/
int drv_bbh_tx_configuration_set(uint8_t bbh_id, bbh_tx_config *config);
int drv_bbh_tx_configuration_get(uint8_t bbh_id, bbh_tx_config *config);
int drv_bbh_tx_wan_queue_cfg_set(uint8_t bbh_id, pd_queue_cfg_t *wan_queue_cfg);
int drv_bbh_tx_config_clock_autogate(bdmf_boolean auto_gate, uint8_t timer_val, bdmf_boolean keep_alive, bdmf_boolean wan_enabled);
int drv_bbh_tx_read_indirect_debug_register(uint8_t bbh_id, bbh_tx_indirect_debug_registers_t debug_sel, uint32_t addr, uint32_t *data);
bdmf_error_t drv_bbh_tx_common_configurations_q2rnr_set_lan(uint8_t bbh_id, uint8_t q_2_rnr_index, bdmf_boolean q0, bdmf_boolean q1);
bdmf_error_t drv_bbh_tx_common_configurations_q2rnr_get_lan(uint8_t bbh_id_tx, uint8_t q_2_rnr_index, bdmf_boolean *q0, bdmf_boolean *q1);

#ifndef XRDP_BBH_PER_LAN_PORT
bdmf_error_t ag_drv_bbh_tx_common_configurations_perqtask_get(uint8_t bbh_id_tx, bbh_tx_common_configurations_perqtask *common_configurations_perqtask);
#endif

#ifdef USE_BDMF_SHELL
int drv_bbh_tx_cli_sanity_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms);
void drv_bbh_tx_cli_init(bdmfmon_handle_t driver_dir);
void drv_bbh_tx_cli_exit(bdmfmon_handle_t driver_dir);
#endif

bdmf_error_t drv_bbh_tx_common_configurations_q2rnr_set_wan(uint8_t bbh_id, uint8_t q_2_rnr_index, bdmf_boolean q0, bdmf_boolean q1);
bdmf_error_t drv_bbh_tx_common_configurations_q2rnr_get_wan(uint8_t bbh_id_tx, uint8_t q_2_rnr_index, bdmf_boolean *q0, bdmf_boolean *q1);
uint32_t drv_bbh_tx_drop_cnt_get(bbh_id_e bbh_id);

#ifdef __cplusplus
}
#endif

#endif
