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
#include "xrdp_autogens.h"
#include "rdp_drv_bbh_tx_common.h"




#include "rdp_drv_olt_cpe_compat.h"
#include "xrdp_drv_crdp_ds_cmn_bbh_tx_ag.h"
#include "drv_tm_common_structs_and_defines.h"
#include "drv_tm_type_mapping.h"
#include "xrdp_drv_crdp_egr_bbh_tx_ag.h"

#define BBHTX_MAC_TYPE_GPON       0
#define BBHTX_MAC_TYPE_XGPON_OLT  1
#define BBHTX_MAC_TYPE_REPROC     2
#define BBHTX_MAC_TYPE_EPON_OLT   3
#define BBHTX_MAC_TYPE_QM         4
#define BBHTX_MAC_TYPE_NNI        5
#define BBHTX_MAC_TYPE_TRAP_GPON  6
#define BBHTX_MAC_TYPE_TRAP_EPON  7
#define BBHTX_MAC_TYPE_AE         8
#define BBHTX_MAC_TYPE_HSP_ONU    9
#define BBHTX_MAC_TYPE_XGPON_ONU 10
#define BBHTX_MAC_TYPE_EPON_1G_10G_ONU 11
#define BBHTX_MAC_TYPE_EPON_25G_ONU 12
    
#define BBHTX_MAC_TYPE_UNKNOWN 255


#define BBHTX_MULTIBBHCFG_DEFAULT_MODE 0
#define BBHTX_SECONDARY_CHANNEL_MODE 3
#define BBH_TX_BLOCK_COUNT 3

#define BBHTX_LANS_FE_SIZE_0  0x200
#define BBHTX_LANS_FE_SIZE_1  0x100
#define BBHTX_LANS_FE_SIZE_2  0x80
#define BBHTX_LANS_FE_SIZE_3  0x80
#define BBHTX_LANS_FE_SIZE_4  0x80

#define BBHTX_LANS_FE_PD_SIZE_0  0x100
#define BBHTX_LANS_FE_PD_SIZE_1  0x80
#define BBHTX_LANS_FE_PD_SIZE_2  0x40
#define BBHTX_LANS_FE_PD_SIZE_3  0x40
#define BBHTX_LANS_FE_PD_SIZE_4  0x40

#define BBHTX_PON_FE_SIZE_GROUP_0_7 512
#define BBHTX_PON_FE_PD_SIZE_GROUP_0_7 511
#define BBHTX_PON_FE_SIZE_GROUP_8_39 72
#define BBHTX_PON_FE_PD_SIZE_GROUP_8_39 72

#define BBHTX_REP_FE_SIZE_0  0x200
#define BBHTX_REP_FE_SIZE_1  0x200
#define BBHTX_REP_FE_SIZE_2  0x100

#define BBHTX_REP_FE_PD_SIZE_0  0x100
#define BBHTX_REP_FE_PD_SIZE_1  0x100
#define BBHTX_REP_FE_PD_SIZE_2  0x80

#define WAN_PROFILE_0_7 0
#define WAN_PROFILE_8_39 1
  

/******************************************************************************/
/*                                                                            */
/* Functions prototypes                                                       */
/*                                                                            */
/******************************************************************************/

bcmos_errno drv_bbh_tx_init(dpi_params_t *dpi_params, const uint8_t *num_ports_per_bbh);
bcmos_errno drv_bbh_tx_common_pdrnrcfg(int abs_bbh_tx_chan_idx, int local_bbh_tx_port_idx, tm_hw_info* hw_info, int gsu_idx, rdpa_speed_type port_speed, bcmos_bool multi_tcont, bcmos_bool reset);
bcmos_errno drv_bbh_tx_port_configure(int abs_bbh_tx_chan_idx, int local_bbh_tx_port_idx, uint8_t channel_group_idx, rdpa_speed_type port_speed, bcmolt_rdp_mac_type_e mac_type, bcmos_bool reset, bcmos_bool full);
bcmos_errno drv_bbh_tx_cli_sanity_get(bcmcli_session *session, const bcmcli_cmd_parm parm[], uint16_t nParms);
bcmos_errno drv_bbh_tx_common_pdrnrcfg_nogsu(int abs_bbh_tx_chan_idx, int local_bbh_tx_port_idx, int rnr_abs_index, bcmos_bool reset, int task_idx, int sram_address_abs);
bcmos_errno drv_bbh_tx_cpu_interface_cfg(int abs_bbh_tx_chan_idx, int local_bbh_tx_port_idx, int gsu_idx);
bcmos_errno drv_bbh_tx_pdrnrcfg_absq(int abs_bbh_tx_chan_idx, int local_bbh_tx_port_idx, int rnr_bb_id, bcmos_bool reset, int task_idx, int sram_address_abs);
bcmos_errno drv_bbh_tx_pdrnrcfg_cso(int abs_bbh_tx_chan_idx, int local_bbh_tx_port_idx, int rnr_bb_id, bcmos_bool reset, int task_idx, int sram_address_abs);
bcmos_errno drv_bbh_tx_common_mirrorcfg(int abs_bbh_tx_chan_idx, int local_bbh_tx_port_idx, int idx);
bcmos_errno drv_bbh_tx_common_mirrorcfg_enable_wakeup(int abs_bbh_tx_chan_idx, int local_bbh_tx_port_idx, bcmos_bool enable_wakeup);
bcmos_errno drv_bbh_tx_reset_tcont_credits(int tcont_index);

#define drv_bbh_tx_common_mirrorcfg_egress(abs_bbh_tx_chan_idx, local_bbh_tx_port_idx, mirport_idx) drv_bbh_tx_common_mirrorcfg(abs_bbh_tx_chan_idx, local_bbh_tx_port_idx, mirport_idx)

  
int drv_bbh_tx_config_clock_autogate(bdmf_boolean auto_gate, uint8_t timer_val, bdmf_boolean keep_alive, bdmf_boolean wan_enabled);

#ifdef USE_BDMF_SHELL

typedef enum
{
    PDSEL,              /**< pd_array_sel - rd from the PD FIFO */
    PDVSEL,             /**< pd_valid_array_sel - rd from the PD valid array */
    PDEMPTYSEL,         /**< pd_empty_array_sel - rd from the PD empty array */
    PDFULLSEL,          /**< pd_full_array_sel - rd from the PD Full array */
    PDBEMPTYSEL,        /**< pd_below_empty_array_sel - rd from the PD beliow empty array */
    PDFFWKPSEL,         /**< pd_full_for_wakeup_array_sel - rd from the PD full for wakeup empty array */ 
    FBN_0_SEL,          /**< first_BN_0_array_sel */
    FBNV_0_SEL,         /**< first_BN_0_valid_array_sel */
    FBNEMPTY_0_SEL,     /**< first_BN_0_empty_array_sel	 */
    FBNFULL_0_SEL,      /**< first_BN_0_full_array_sel */
    GETNEXT_0_SEL,      /**< get_next_0_array_sel */
    GETNEXTV_0_SEL,     /**< get_next_0_valid_array_sel */
    GETNEXTEMPTY_0_SEL, /**< get_next_0_empty_array_sel */
    GETNEXTFULL_0_SEL,   /**< get_next_full_array_sel - get_next_0_full_array_sel */
    FPM_0_FIFO_sel,      /**< FPM_0_SEL */
    SBPM_0_SEL,          /**< SBPM_0_FIFO_sel */
    FBNV_1_SEL,          /**< first_BN_1_valid_array_sel */
    FBNEMPTY_1_SEL,      /**< first_BN_1_empty_array_sel */
    FBNFULL_1_SEL,       /**< first_BN_1_full_array_sel */
    GETNEXT_1_SEL,       /**< get_next_1_array_sel */
    GETNEXTV_1_SEL,      /**< get_next_1_valid_array_sel */
    GETNEXTEMPTY_1_SEL,  /**< get_next_1_empty_array_sel */
    GETNEXTFULL_1_SEL,   /**< get_next_1_full_array_sel */
    FPM_1_SEL,     /**< FPM_1_FIFO_sel */
    SBPM_1_SEL,      /**< SBPM_1_FIFO_sel */
    FBN_1_SEL,           /**< first_BN_1_array_sel */
} bbh_tx_indirect_debug_registers_t;

void drv_bbh_tx_cli_init(bdmfmon_handle_t driver_dir);
void drv_bbh_tx_cli_exit(bdmfmon_handle_t driver_dir);
#endif

#ifdef __cplusplus
}
#endif

#endif
