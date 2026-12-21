/*
* <:copyright-BRCM:2025:proprietary:gpon
* 
*    Copyright (c) 2025 Broadcom 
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


#ifndef _HSP_RX_PROPRIETARY_AG_H_
#define _HSP_RX_PROPRIETARY_AG_H_

#include "access_macros.h"
#include "bdmf_interface.h"
#ifdef USE_BDMF_SHELL
#include "bdmf_shell.h"
#endif
#include "rdp_common.h"


/**************************************************************************************************/
/* psync_tol_sync: sync_psync_tol_sync - PSync tolerance in sync state                            */
/* psync_tol_other: sync_psync_tol_other - PSync tolerance in states other than sync              */
/* sfc_msb_mask: sync_sfc_msb_mask - Mask MSB of superframe counter                               */
/* xgd_disable_hunt: xgd_disable_hunt - Disable hunt mode in XGEM delineator - if cell delineatio */
/*                   n is lost, whole XGTC frame is discarded                                     */
/* xgd_strict_idle_pli: xgd_strict_idle_pli - Strict handling of idles: if PLI %% 4 != 0, XGEM fr */
/*                      ame is considered invalid                                                 */
/* sync_psync_src: sync_psync_src - Source of PSYNC indication                                    */
/**************************************************************************************************/
typedef struct
{
    uint8_t psync_tol_sync;
    uint8_t psync_tol_other;
    bdmf_boolean sfc_msb_mask;
    bdmf_boolean xgd_disable_hunt;
    bdmf_boolean xgd_strict_idle_pli;
    uint8_t sync_psync_src;
} hsp_rx_proprietary_sync_cfg;


/**************************************************************************************************/
/* fec_type: dbg_fec_type - FEC type detected                                                     */
/* sync_state: dbg_sync_state - Frame synchronizer state                                          */
/* pipe_empty: dbg_pipe_empty - Data pipeline empty indication                                    */
/* fec_ind_on_cnt: fec_ind_on_cnt - FEC indication on count                                       */
/* fec_ind_off_cnt: fec_ind_off_cnt - FEC indication off count                                    */
/**************************************************************************************************/
typedef struct
{
    uint8_t fec_type;
    uint8_t sync_state;
    bdmf_boolean pipe_empty;
    uint8_t fec_ind_on_cnt;
    uint8_t fec_ind_off_cnt;
} hsp_rx_proprietary_dbg_genstat;


/**************************************************************************************************/
/* xgem_enc_style: xgem_enc_style - XGEM AES counter style                                        */
/* disable_hecfix_sync: disable_hecfix_sync - Disable HEC correction for SFC, PON-ID and prop acc */
/*                      ess                                                                       */
/* disable_hecfix_xgtch: disable_hecfix_xgtch - Disable HEC correction for XGTC header fields - H */
/*                       Lend and BWMAPs                                                          */
/* disable_hecfix_xgemh: disable_hecfix_xgemh - Disable HEC correction for XGEM headers           */
/* disable_hecdet_sync: disable_hecdet_sync - Disable HEC detection for SFC, PON-ID and prop acce */
/*                      ss (all structures are considered valid)                                  */
/* disable_hecdet_xgtch: disable_hecdet_xgtch - Disable HEC detection for XGTC header fields - HL */
/*                       end and BWMAPs (all structures are considered valid)                     */
/* disable_hecdet_xgemh: disable_hecdet_xgemh - Disable HEC detection for XGEM headers (all struc */
/*                       tures are considered valid)                                              */
/* xgem_del_resync_proc: xgem_del_resync_proc - First XGEM to process after sync re-acquire       */
/* bwmap_data_mask: bwmap_data_mask - Force reserved bits in BWMAP record to zero at TX interface */
/*                   (only applies in 14 bit mode)                                                */
/* bwmap_14bit_mode: bwmap_14bit_mode - Use 14 bit mode for StartTime and GrantSize               */
/* hlend_bip_force: hlend_bip_force - Force BIP mode                                              */
/* hlend_bip_state: hlend_bip_state - BIP state (applicable when hlend_bip_force is set)          */
/* bwmap_series_fwi_ignore: bwmap_series_fwi_ignore - Ignore FWI bit on burst series              */
/* hecmode_sync: hec_mode_sync - HEC correction type for SFC, PON-ID and prop access              */
/* hecmode_xgtch: hec_mode_xgtch - HEC correction type for XGTC header fields - HLend and BWMAPs  */
/* hecmode_xgemh: hec_mode_xgemh - HEC correction type for XGEM headers                           */
/* hlend_hsp_trailer_force: hlend_hsp_trailer_force - Force Trailer/BIP in HSP0=No Trailer in HSP */
/*                           mode (default)1=Last word of XGTC is reserved for Trailer (not for X */
/*                          GEM Data)                                                             */
/* disable_hsp_sync_msmt_cnt_clr: disable_hsp_sync_msmt_cnt_clr - =0 to Enable clearing the Sync  */
/*                                mismatch cntr on good first CW of LDPC=1 to disable clearing th */
/*                                e Sync cntr on good first CW of LDPC.This feature is relevant o */
/*                                nly for HSO 50G mode, keeping at Frame Sync mode when LDPC corr */
/*                                ects PSBd errors.                                               */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean xgem_enc_style;
    bdmf_boolean disable_hecfix_sync;
    bdmf_boolean disable_hecfix_xgtch;
    bdmf_boolean disable_hecfix_xgemh;
    bdmf_boolean disable_hecdet_sync;
    bdmf_boolean disable_hecdet_xgtch;
    bdmf_boolean disable_hecdet_xgemh;
    bdmf_boolean xgem_del_resync_proc;
    bdmf_boolean bwmap_data_mask;
    bdmf_boolean bwmap_14bit_mode;
    bdmf_boolean hlend_bip_force;
    bdmf_boolean hlend_bip_state;
    bdmf_boolean bwmap_series_fwi_ignore;
    bdmf_boolean hecmode_sync;
    bdmf_boolean hecmode_xgtch;
    bdmf_boolean hecmode_xgemh;
    bdmf_boolean hlend_hsp_trailer_force;
    bdmf_boolean disable_hsp_sync_msmt_cnt_clr;
} hsp_rx_proprietary_chicken;


/**************************************************************************************************/
/* fec_bit_pos1: FEC_BIT_POS1 - Bit position in OC structure (without HEC) which indicates FEC on */
/*               /off statusValid values: 0-50                                                    */
/* fec_on_val1: FEC_ON_VAL1 - Bit value which indicates FEC on                                    */
/* fec_comp_en1: FEC_COMP_EN1 - Enable comparator (AND relationship)                              */
/* fec_bit_pos2: FEC_BIT_POS2 - Bit position in OC structure (without HEC) which indicates FEC on */
/*               /off statusValid values: 0-50                                                    */
/* fec_on_val2: FEC_ON_VAL2 - Bit value which indicates FEC on                                    */
/* fec_comp_en2: FEC_COMP_EN2 - Enable comparator (AND relationship)                              */
/* fectype_stability_thr: FECTYPE_STABILITY_THR - FEC type stability threshold(0 = feature disabl */
/*                        ed, acquisition is only done before sync)                               */
/* oc_source: OC_SOURCE - OC structure source for comparison                                      */
/* allow_otf_change: ALLOW_OTF_CHANGE - Allow FEC type changes while data is processed (for FEC s */
/*                   tability mode only; normally not enabled)                                    */
/* fec_off_val1: FEC_OFF_VAL1 - Bit value which indicates FEC off                                 */
/* fec_off_val2: FEC_OFF_VAL2 - Bit value which indicates FEC off                                 */
/**************************************************************************************************/
typedef struct
{
    uint8_t fec_bit_pos1;
    bdmf_boolean fec_on_val1;
    bdmf_boolean fec_comp_en1;
    uint8_t fec_bit_pos2;
    bdmf_boolean fec_on_val2;
    bdmf_boolean fec_comp_en2;
    uint8_t fectype_stability_thr;
    bdmf_boolean oc_source;
    bdmf_boolean allow_otf_change;
    bdmf_boolean fec_off_val1;
    bdmf_boolean fec_off_val2;
} hsp_rx_proprietary_ngpon2_fec_params;


/**************************************************************************************************/
/* proc_enable: proc_enable - Enable processing of AMCC grant                                     */
/* amcc_series_cond: amcc_series_cond - Add AMCC grant as a negative condition for burst series   */
/* first_only: first_only - AMCC grant is only handled when it is the first allocation in a bandw */
/*             idth map                                                                           */
/* flags: flags - AMCC flags (DBRu, PLOAMu) value                                                 */
/* comp_flags: comp_flags - Compare flags (DBRu, PLOAMu) for AMCC access (otherwise, these bits a */
/*             re ignored)                                                                        */
/* allocid: AllocID - AllocID                                                                     */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean proc_enable;
    bdmf_boolean amcc_series_cond;
    bdmf_boolean first_only;
    uint8_t flags;
    uint8_t comp_flags;
    uint16_t allocid;
} hsp_rx_proprietary_amcc_grant_params2;

bdmf_error_t ag_drv_hsp_rx_proprietary_sync_cfg_set(const hsp_rx_proprietary_sync_cfg *sync_cfg);
bdmf_error_t ag_drv_hsp_rx_proprietary_sync_cfg_get(hsp_rx_proprietary_sync_cfg *sync_cfg);
bdmf_error_t ag_drv_hsp_rx_proprietary_fec_force_set(uint8_t state, uint8_t type, bdmf_boolean ignore);
bdmf_error_t ag_drv_hsp_rx_proprietary_fec_force_get(uint8_t *state, uint8_t *type, bdmf_boolean *ignore);
bdmf_error_t ag_drv_hsp_rx_proprietary_access_set(bdmf_boolean enable, bdmf_boolean record, bdmf_boolean force_bip, uint16_t allocid);
bdmf_error_t ag_drv_hsp_rx_proprietary_access_get(bdmf_boolean *enable, bdmf_boolean *record, bdmf_boolean *force_bip, uint16_t *allocid);
bdmf_error_t ag_drv_hsp_rx_proprietary_dbg_vect_set(uint16_t select);
bdmf_error_t ag_drv_hsp_rx_proprietary_dbg_vect_get(uint16_t *select);
bdmf_error_t ag_drv_hsp_rx_proprietary_dbg_genstat_get(hsp_rx_proprietary_dbg_genstat *dbg_genstat);
bdmf_error_t ag_drv_hsp_rx_proprietary_plp_cfg_set(bdmf_boolean relaxed_ploams_per_frame);
bdmf_error_t ag_drv_hsp_rx_proprietary_plp_cfg_get(bdmf_boolean *relaxed_ploams_per_frame);
bdmf_error_t ag_drv_hsp_rx_proprietary_pm_bip_err_get(uint32_t *cnt);
bdmf_error_t ag_drv_hsp_rx_proprietary_chicken_set(const hsp_rx_proprietary_chicken *chicken);
bdmf_error_t ag_drv_hsp_rx_proprietary_chicken_get(hsp_rx_proprietary_chicken *chicken);
bdmf_error_t ag_drv_hsp_rx_proprietary_ponid_mask_msb_set(uint32_t mask);
bdmf_error_t ag_drv_hsp_rx_proprietary_ponid_mask_msb_get(uint32_t *mask);
bdmf_error_t ag_drv_hsp_rx_proprietary_ponid_mask_lsb_set(uint32_t mask);
bdmf_error_t ag_drv_hsp_rx_proprietary_ponid_mask_lsb_get(uint32_t *mask);
bdmf_error_t ag_drv_hsp_rx_proprietary_idle_portid_set(uint16_t idle_portid);
bdmf_error_t ag_drv_hsp_rx_proprietary_idle_portid_get(uint16_t *idle_portid);
bdmf_error_t ag_drv_hsp_rx_proprietary_ngpon2_fec_params_set(const hsp_rx_proprietary_ngpon2_fec_params *ngpon2_fec_params);
bdmf_error_t ag_drv_hsp_rx_proprietary_ngpon2_fec_params_get(hsp_rx_proprietary_ngpon2_fec_params *ngpon2_fec_params);
bdmf_error_t ag_drv_hsp_rx_proprietary_amcc_grant_params_set(uint16_t starttime, uint16_t grantsize);
bdmf_error_t ag_drv_hsp_rx_proprietary_amcc_grant_params_get(uint16_t *starttime, uint16_t *grantsize);
bdmf_error_t ag_drv_hsp_rx_proprietary_amcc_grant_params2_set(const hsp_rx_proprietary_amcc_grant_params2 *amcc_grant_params2);
bdmf_error_t ag_drv_hsp_rx_proprietary_amcc_grant_params2_get(hsp_rx_proprietary_amcc_grant_params2 *amcc_grant_params2);
bdmf_error_t ag_drv_hsp_rx_proprietary_k_table1_set(uint8_t d1, uint8_t k1, uint8_t d2, uint8_t k2);
bdmf_error_t ag_drv_hsp_rx_proprietary_k_table1_get(uint8_t *d1, uint8_t *k1, uint8_t *d2, uint8_t *k2);
bdmf_error_t ag_drv_hsp_rx_proprietary_k_table2_set(uint8_t d1, uint8_t k1, uint8_t d2, uint8_t k2);
bdmf_error_t ag_drv_hsp_rx_proprietary_k_table2_get(uint8_t *d1, uint8_t *k1, uint8_t *d2, uint8_t *k2);
bdmf_error_t ag_drv_hsp_rx_proprietary_unexpected_k_get(uint16_t *cnt);
bdmf_error_t ag_drv_hsp_rx_proprietary_ploam_use_default_key_set(uint32_t key_select);
bdmf_error_t ag_drv_hsp_rx_proprietary_ploam_use_default_key_get(uint32_t *key_select);
bdmf_error_t ag_drv_hsp_rx_proprietary_tod_max_diff_secs_set(uint8_t value);
bdmf_error_t ag_drv_hsp_rx_proprietary_tod_max_diff_secs_get(uint8_t *value);
bdmf_error_t ag_drv_hsp_rx_proprietary_debug_bus_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_rx_proprietary_cap_width_set(uint8_t value);
bdmf_error_t ag_drv_hsp_rx_proprietary_cap_width_get(uint8_t *value);



#endif

