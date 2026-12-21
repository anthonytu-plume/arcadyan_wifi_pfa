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


#ifndef _HSP_TX_CFG_AG_H_
#define _HSP_TX_CFG_AG_H_

#include "access_macros.h"
#include "bdmf_interface.h"
#ifdef USE_BDMF_SHELL
#include "bdmf_shell.h"
#endif
#include "rdp_common.h"


/**************************************************************************************************/
/* scrmblr_en: Scrambler_enable - Enable the upstream scrambler operation. This register can be u */
/*             pdated only when TX is disabled.                                                   */
/* bip_en: BIP32_enable - Enable BIP32 generation for upstream traffic. This register can be upda */
/*         ted only when TX is disabled.                                                          */
/* fec_en: FEC_enable - Enable the upstream FEC encoder unit operation. FEC will be applied to th */
/*         e upstream burst only if the FEC_enable is set and the FEC is also enabled by the sele */
/*         cted profile.This register can be updated only when TX is disabled.                    */
/* misc_trans_en: Misc_transmission_enable - Enable TX independent transmission according to acce */
/*                ss configured by host. This register can be updated only when TX is disabled. F */
/*                or more information regarding misc accesses, refer to registers MISC_ALLOC_CFG_ */
/*                0 and MISC_ALLOC_CFG_1                                                          */
/* misc_data_en: Misc_data_enable - Enable TX independent data according to access configured by  */
/*               host. This register can be updated only when TX is disabled. For more informatio */
/*               n regarding misc data, refer to registers MISC_DATA_CFG abd MISC_PD_CFG          */
/* enc_en: encrypt_enable - If this bit isnt reset then encryption is applied according to the en */
/*         c bit in the Packet descriptor.                                                        */
/* upto_15: free_entries - Select if the ONU-TX FIFO availability (check PD FIFO and TX FIFOs 128 */
/*          bytes chunks)- 0 to 7, 8_or_more- 0 to 14, 15_or_more                                 */
/* use_gnt_smaller_then_min_pyld_len: use_gnt_smaller_then_min_pyld_len - If set and the followin */
/*                                    g conditions fulfilled,  data XGEM will be sent:Available p */
/*                                    ackets data >=  (Available XGTC payload minus the two XGEM  */
/*                                    SAR header words) even if smaller than XGEM_payload_min_len */
/*                                    gth.                                                        */
/* prbs_gen: PRBS_GEN - Configures the data output of the MAC to be PRBS                          */
/* rate_qual_en: rate_qual_en - Enables multi rate mode                                           */
/* rate_div_fact: rate_div_factor - 0 - div rate by 21 - div rate by 4                            */
/* chng_to50g: change_t0_50g - When set in multirate mode, will change to 50G                     */
/* s: Spare - reserved                                                                            */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean scrmblr_en;
    bdmf_boolean bip_en;
    bdmf_boolean fec_en;
    bdmf_boolean misc_trans_en;
    bdmf_boolean misc_data_en;
    bdmf_boolean enc_en;
    bdmf_boolean upto_15;
    bdmf_boolean use_gnt_smaller_then_min_pyld_len;
    bdmf_boolean prbs_gen;
    bdmf_boolean rate_qual_en;
    uint8_t rate_div_fact;
    bdmf_boolean chng_to50g;
    uint32_t s;
} hsp_tx_cfg_func_en;


/**************************************************************************************************/
/* dv_pol: DV_polarity - DV output polarity. This bit determines whether the bit pattern specifie */
/*         d for DV signal is inverted or not.                                                    */
/* dv_const: dv_const - constant DV                                                               */
/* dv_setup_len: DV_setup_length - length of the DV setup in words.The DV during the setup period */
/*                is composed of (DV_SETUP_LEN-1) DV words of DV_POL followed by one DV setup wor */
/*               d is according to the DV_HOLD_PAT_SRC and DV_POL configuartion.                  */
/* dv_hold_len: DV_hold_length - length of the DV hold in words.The first DV word is according to */
/*               the DV_HOLD_PAT_SRC and DV_POL and the (DV_HOLD_LEN-1) following DV words are ac */
/*              cording to the DV_POL.                                                            */
/* dv_setup_pat_src: DV_setup_pattern_source - Select the DV pattern from the DV_SETUP_PAT regist */
/*                   er and according to the polarity configuration or only acording to the DV_po */
/*                   larity                                                                       */
/* dv_hold_pat_src: DV_hold_pattern_source - Select the DV pattern from the DV_HOLD_PAT register  */
/*                  and according to the polarity configuration or only acording to the DV_polari */
/*                  ty                                                                            */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean dv_pol;
    bdmf_boolean dv_const;
    uint8_t dv_setup_len;
    uint8_t dv_hold_len;
    bdmf_boolean dv_setup_pat_src;
    bdmf_boolean dv_hold_pat_src;
} hsp_tx_cfg_dv_cfg;


/**************************************************************************************************/
/* occupy: OCCUPIED - The number of valid PLOAMs entries in the PLOAM 0 FIFO                      */
/* rd_adr: rd_adress - The address that then next PLOAM0 will be read from                        */
/* wr_adr: wr_adress - The address that then next PLOAM0 will be written to                       */
/* af: almost_full - Set when the FIFO has space for one more PLOAM                               */
/* f: full - FIFO full indication                                                                 */
/* ae: almost_empty - Set when the FIFO has only one valid PLOAM in it                            */
/* e: empty - Set when the FIFO is empty                                                          */
/**************************************************************************************************/
typedef struct
{
    uint8_t occupy;
    uint8_t rd_adr;
    uint8_t wr_adr;
    bdmf_boolean af;
    bdmf_boolean f;
    bdmf_boolean ae;
    bdmf_boolean e;
} hsp_tx_cfg_plm_0_stat;


/**************************************************************************************************/
/* big_brst_filt_en: burst_too_big_filter_enable - If this bit is set all the access that cause t */
/*                   he accumulate grant sizes of the burst to exceeds frame size (9720) will not */
/*                    be executed.                                                                */
/* big_grnt_filt_en: grant_too_big_filter_enable - When this bit is set access with grant size bi */
/*                   gger then 9718 will not be executed.                                         */
/* too_many_accs_filt_en: too_many_access_filter_enable - If this bit is set all the access that  */
/*                        fallows the 16th access of a burst will not be executed                 */
/* not_first_accs_plm_filt_en: not_first_access_ploam_filter_enable - PLOAM indication can be set */
/*                              only in the first access of a burst.If a PLOAM bit is set in any  */
/*                             other burst access and this bit is set, that access will be filter */
/*                             ed.                                                                */
/* late_accs_filt_en: late_access_filter_enable - If an access is read by the ONU-TX and its star */
/*                    t time already passed and this bit is set, the access and all the fallowing */
/*                     burst access will not be executed.                                         */
/* wrng_gnt_size_filt_en: wrong_grant_size_filter_enable - Accesses with grat size of 2 or 3 are  */
/*                        illegal. When this bit is set such access will be filter, not be execut */
/*                        ed.                                                                     */
/* prof_filt_en: profile_filter_enable - If this bit is set every access that its profile_en bit  */
/*               isnt set, will not be executed.                                                  */
/* trim_too_big_grnt_en: trim_too_big_grant_enable - When this bit is set, the allocation which c */
/*                       rosses 9718 is truncated at 9718.Next allocations are discarded.         */
/* start_time_filt_en: start_time_too_big_filter_enable - When this bit is set access with start  */
/*                     time bigger then 9719 will not be executed.                                */
/* hsp_acc_gt_1p5frame_flt_en: access_grater_than_1p5_frame_filter_enable - Filter Accesses which */
/*                              their start_time+total_grant_size is bigger than 1.5 frames       */
/* too_many_frm_accs_filt_en: too_many_access_in_frame_filter_enable - If this bit is set all the */
/*                             access that fallows the 512th access of a frame will not be execut */
/*                            ed                                                                  */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean big_brst_filt_en;
    bdmf_boolean big_grnt_filt_en;
    bdmf_boolean too_many_accs_filt_en;
    bdmf_boolean not_first_accs_plm_filt_en;
    bdmf_boolean late_accs_filt_en;
    bdmf_boolean wrng_gnt_size_filt_en;
    bdmf_boolean prof_filt_en;
    bdmf_boolean trim_too_big_grnt_en;
    bdmf_boolean start_time_filt_en;
    bdmf_boolean hsp_acc_gt_1p5frame_flt_en;
    bdmf_boolean too_many_frm_accs_filt_en;
} hsp_tx_cfg_af_err_filt;


/**************************************************************************************************/
/* tcont_0_dbr_cnt_flush: TCONT_0_DBR_CNT_FLUSH - T-CONT 0 DBR counter flush                      */
/* tcont_1_dbr_cnt_flush: TCONT_1_DBR_CNT_FLUSH - T-CONT 1 DBR counter flush                      */
/* tcont_2_dbr_cnt_flush: TCONT_2_DBR_CNT_FLUSH - T-CONT 2 DBR counter flush                      */
/* tcont_3_dbr_cnt_flush: TCONT_3_DBR_CNT_FLUSH - T-CONT 3 DBR counter flush                      */
/* tcont_4_dbr_cnt_flush: TCONT_4_DBR_CNT_FLUSH - T-CONT 4 DBR counter flush                      */
/* tcont_5_dbr_cnt_flush: TCONT_5_DBR_CNT_FLUSH - T-CONT 5 DBR counter flush                      */
/* tcont_6_dbr_cnt_flush: TCONT_6_DBR_CNT_FLUSH - T-CONT 6 DBR counter flush                      */
/* tcont_7_dbr_cnt_flush: TCONT_7_DBR_CNT_FLUSH - T-CONT 7 DBR counter flush                      */
/* tcont_8_dbr_cnt_flush: TCONT_8_DBR_CNT_FLUSH - T-CONT 8 DBR counter flush                      */
/* tcont_9_dbr_cnt_flush: TCONT_9_DBR_CNT_FLUSH - T-CONT 9 DBR counter flush                      */
/* tcont_10_dbr_cnt_flush: TCONT_10_DBR_CNT_FLUSH - T-CONT 10 DBR counter flush                   */
/* tcont_11_dbr_cnt_flush: TCONT_11_DBR_CNT_FLUSH - T-CONT 11 DBR counter flush                   */
/* tcont_12_dbr_cnt_flush: TCONT_12_DBR_CNT_FLUSH - T-CONT 12 DBR counter flush                   */
/* tcont_13_dbr_cnt_flush: TCONT_13_DBR_CNT_FLUSH - T-CONT 13 DBR counter flush                   */
/* tcont_14_dbr_cnt_flush: TCONT_14_DBR_CNT_FLUSH - T-CONT 14 DBR counter flush                   */
/* tcont_15_dbr_cnt_flush: TCONT_15_DBR_CNT_FLUSH - T-CONT 15 DBR counter flush                   */
/* tcont_16_dbr_cnt_flush: TCONT_16_DBR_CNT_FLUSH - T-CONT 16 DBR counter flush                   */
/* tcont_17_dbr_cnt_flush: TCONT_17_DBR_CNT_FLUSH - T-CONT 17 DBR counter flush                   */
/* tcont_18_dbr_cnt_flush: TCONT_18_DBR_CNT_FLUSH - T-CONT 18 DBR counter flush                   */
/* tcont_19_dbr_cnt_flush: TCONT_19_DBR_CNT_FLUSH - T-CONT 19 DBR counter flush                   */
/* tcont_20_dbr_cnt_flush: TCONT_20_DBR_CNT_FLUSH - T-CONT 20 DBR counter flush                   */
/* tcont_21_dbr_cnt_flush: TCONT_21_DBR_CNT_FLUSH - T-CONT 21 DBR counter flush                   */
/* tcont_22_dbr_cnt_flush: TCONT_22_DBR_CNT_FLUSH - T-CONT 22 DBR counter flush                   */
/* tcont_23_dbr_cnt_flush: TCONT_23_DBR_CNT_FLUSH - T-CONT 23 DBR counter flush                   */
/* tcont_24_dbr_cnt_flush: TCONT_24_DBR_CNT_FLUSH - T-CONT 24 DBR counter flush                   */
/* tcont_25_dbr_cnt_flush: TCONT_25_DBR_CNT_FLUSH - T-CONT 25 DBR counter flush                   */
/* tcont_26_dbr_cnt_flush: TCONT_26_DBR_CNT_FLUSH - T-CONT 26 DBR counter flush                   */
/* tcont_27_dbr_cnt_flush: TCONT_27_DBR_CNT_FLUSH - T-CONT 27 DBR counter flush                   */
/* tcont_28_dbr_cnt_flush: TCONT_28_DBR_CNT_FLUSH - T-CONT 28 DBR counter flush                   */
/* tcont_29_dbr_cnt_flush: TCONT_29_DBR_CNT_FLUSH - T-CONT 29 DBR counter flush                   */
/* tcont_30_dbr_cnt_flush: TCONT_30_DBR_CNT_FLUSH - T-CONT 30 DBR counter flush                   */
/* tcont_31_dbr_cnt_flush: TCONT_31_DBR_CNT_FLUSH - T-CONT 31 DBR counter flush                   */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tcont_0_dbr_cnt_flush;
    bdmf_boolean tcont_1_dbr_cnt_flush;
    bdmf_boolean tcont_2_dbr_cnt_flush;
    bdmf_boolean tcont_3_dbr_cnt_flush;
    bdmf_boolean tcont_4_dbr_cnt_flush;
    bdmf_boolean tcont_5_dbr_cnt_flush;
    bdmf_boolean tcont_6_dbr_cnt_flush;
    bdmf_boolean tcont_7_dbr_cnt_flush;
    bdmf_boolean tcont_8_dbr_cnt_flush;
    bdmf_boolean tcont_9_dbr_cnt_flush;
    bdmf_boolean tcont_10_dbr_cnt_flush;
    bdmf_boolean tcont_11_dbr_cnt_flush;
    bdmf_boolean tcont_12_dbr_cnt_flush;
    bdmf_boolean tcont_13_dbr_cnt_flush;
    bdmf_boolean tcont_14_dbr_cnt_flush;
    bdmf_boolean tcont_15_dbr_cnt_flush;
    bdmf_boolean tcont_16_dbr_cnt_flush;
    bdmf_boolean tcont_17_dbr_cnt_flush;
    bdmf_boolean tcont_18_dbr_cnt_flush;
    bdmf_boolean tcont_19_dbr_cnt_flush;
    bdmf_boolean tcont_20_dbr_cnt_flush;
    bdmf_boolean tcont_21_dbr_cnt_flush;
    bdmf_boolean tcont_22_dbr_cnt_flush;
    bdmf_boolean tcont_23_dbr_cnt_flush;
    bdmf_boolean tcont_24_dbr_cnt_flush;
    bdmf_boolean tcont_25_dbr_cnt_flush;
    bdmf_boolean tcont_26_dbr_cnt_flush;
    bdmf_boolean tcont_27_dbr_cnt_flush;
    bdmf_boolean tcont_28_dbr_cnt_flush;
    bdmf_boolean tcont_29_dbr_cnt_flush;
    bdmf_boolean tcont_30_dbr_cnt_flush;
    bdmf_boolean tcont_31_dbr_cnt_flush;
} hsp_tx_cfg_dbr_flsh_31_0;


/**************************************************************************************************/
/* tcont_32_dbr_cnt_flush: TCONT_32_DBR_CNT_FLUSH - T-CONT 22 DBR counter flush                   */
/* tcont_33_dbr_cnt_flush: TCONT_33_DBR_CNT_FLUSH - T-CONT 23 DBR counter flush                   */
/* tcont_34_dbr_cnt_flush: TCONT_34_DBR_CNT_FLUSH - T-CONT 24 DBR counter flush                   */
/* tcont_35_dbr_cnt_flush: TCONT_35_DBR_CNT_FLUSH - T-CONT 25 DBR counter flush                   */
/* tcont_36_dbr_cnt_flush: TCONT_36_DBR_CNT_FLUSH - T-CONT 26 DBR counter flush                   */
/* tcont_37_dbr_cnt_flush: TCONT_37_DBR_CNT_FLUSH - T-CONT 27 DBR counter flush                   */
/* tcont_38_dbr_cnt_flush: TCONT_38_DBR_CNT_FLUSH - T-CONT 28 DBR counter flush                   */
/* tcont_39_dbr_cnt_flush: TCONT_39_DBR_CNT_FLUSH - T-CONT 29 DBR counter flush                   */
/**************************************************************************************************/
typedef struct
{
    bdmf_boolean tcont_32_dbr_cnt_flush;
    bdmf_boolean tcont_33_dbr_cnt_flush;
    bdmf_boolean tcont_34_dbr_cnt_flush;
    bdmf_boolean tcont_35_dbr_cnt_flush;
    bdmf_boolean tcont_36_dbr_cnt_flush;
    bdmf_boolean tcont_37_dbr_cnt_flush;
    bdmf_boolean tcont_38_dbr_cnt_flush;
    bdmf_boolean tcont_39_dbr_cnt_flush;
} hsp_tx_cfg_dbr_flsh_39_32;

bdmf_error_t ag_drv_hsp_tx_cfg_onu_tx_en_set(bdmf_boolean transmitter_enable, uint8_t standard, uint8_t speed);
bdmf_error_t ag_drv_hsp_tx_cfg_onu_tx_en_get(bdmf_boolean *transmitter_enable, uint8_t *standard, uint8_t *speed);
bdmf_error_t ag_drv_hsp_tx_cfg_func_en_set(const hsp_tx_cfg_func_en *func_en);
bdmf_error_t ag_drv_hsp_tx_cfg_func_en_get(hsp_tx_cfg_func_en *func_en);
bdmf_error_t ag_drv_hsp_tx_cfg_dat_pol_set(bdmf_boolean tx_data_out_polarity);
bdmf_error_t ag_drv_hsp_tx_cfg_dat_pol_get(bdmf_boolean *tx_data_out_polarity);
bdmf_error_t ag_drv_hsp_tx_cfg_tx_rng_dly_set(uint32_t tx_word_delay, uint8_t tx_frame_delay, uint8_t tx_bit_delay);
bdmf_error_t ag_drv_hsp_tx_cfg_tx_rng_dly_get(uint32_t *tx_word_delay, uint8_t *tx_frame_delay, uint8_t *tx_bit_delay);
bdmf_error_t ag_drv_hsp_tx_cfg_dv_cfg_set(const hsp_tx_cfg_dv_cfg *dv_cfg);
bdmf_error_t ag_drv_hsp_tx_cfg_dv_cfg_get(hsp_tx_cfg_dv_cfg *dv_cfg);
bdmf_error_t ag_drv_hsp_tx_cfg_dv_setup_pat_set(uint32_t value);
bdmf_error_t ag_drv_hsp_tx_cfg_dv_setup_pat_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_cfg_dv_hold_pat_set(uint32_t value);
bdmf_error_t ag_drv_hsp_tx_cfg_dv_hold_pat_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_cfg_dat_pat_cfg_set(bdmf_boolean dv_off_dat_pat_type, bdmf_boolean idl_xgm_dat_pat_type, uint8_t setup_len, uint8_t hold_len);
bdmf_error_t ag_drv_hsp_tx_cfg_dat_pat_cfg_get(bdmf_boolean *dv_off_dat_pat_type, bdmf_boolean *idl_xgm_dat_pat_type, uint8_t *setup_len, uint8_t *hold_len);
bdmf_error_t ag_drv_hsp_tx_cfg_dat_pat_set(uint32_t value);
bdmf_error_t ag_drv_hsp_tx_cfg_dat_pat_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_cfg_dat_setup_pat_set(uint32_t dat_setup_pat_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_cfg_dat_setup_pat_get(uint32_t dat_setup_pat_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_cfg_dat_hold_pat_set(uint32_t dat_hold_pat_table, uint32_t value);
bdmf_error_t ag_drv_hsp_tx_cfg_dat_hold_pat_get(uint32_t dat_hold_pat_table, uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_cfg_tcont_to_onu_id_map_set(uint32_t tcont_to_onu_id_map_table, uint8_t onu_id);
bdmf_error_t ag_drv_hsp_tx_cfg_tcont_to_onu_id_map_get(uint32_t tcont_to_onu_id_map_table, uint8_t *onu_id);
bdmf_error_t ag_drv_hsp_tx_cfg_tcont_flush_set(uint8_t flsh_q, bdmf_boolean flsh_en, bdmf_boolean flsh_imm);
bdmf_error_t ag_drv_hsp_tx_cfg_tcont_flush_get(uint8_t *flsh_q, bdmf_boolean *flsh_en, bdmf_boolean *flsh_imm);
bdmf_error_t ag_drv_hsp_tx_cfg_onu_id_to_plm_map_set(uint32_t onu_id_to_plm_map_table, uint16_t onu_id, uint8_t plm_num, uint8_t flbk_plm_num);
bdmf_error_t ag_drv_hsp_tx_cfg_onu_id_to_plm_map_get(uint32_t onu_id_to_plm_map_table, uint16_t *onu_id, uint8_t *plm_num, uint8_t *flbk_plm_num);
bdmf_error_t ag_drv_hsp_tx_cfg_tx_fifo_grp_cfg_set(uint32_t tx_fifo_grp_cfg_table, uint16_t base, uint16_t size);
bdmf_error_t ag_drv_hsp_tx_cfg_tx_fifo_grp_cfg_get(uint32_t tx_fifo_grp_cfg_table, uint16_t *base, uint16_t *size);
bdmf_error_t ag_drv_hsp_tx_cfg_tx_fifo_q_cfg_set(uint32_t tx_fifo_q_cfg_table, uint16_t base, uint16_t size);
bdmf_error_t ag_drv_hsp_tx_cfg_tx_fifo_q_cfg_get(uint32_t tx_fifo_q_cfg_table, uint16_t *base, uint16_t *size);
bdmf_error_t ag_drv_hsp_tx_cfg_pd_q_cfg_set(uint32_t pd_q_cfg_table, uint16_t base, uint16_t size);
bdmf_error_t ag_drv_hsp_tx_cfg_pd_q_cfg_get(uint32_t pd_q_cfg_table, uint16_t *base, uint16_t *size);
bdmf_error_t ag_drv_hsp_tx_cfg_pd_grp_cfg_set(uint32_t pd_grp_cfg_table, uint16_t base);
bdmf_error_t ag_drv_hsp_tx_cfg_pd_grp_cfg_get(uint32_t pd_grp_cfg_table, uint16_t *base);
bdmf_error_t ag_drv_hsp_tx_cfg_dbr_cfg_set(bdmf_boolean dbr_src);
bdmf_error_t ag_drv_hsp_tx_cfg_dbr_cfg_get(bdmf_boolean *dbr_src);
bdmf_error_t ag_drv_hsp_tx_cfg_dbr_set(uint32_t dbr_table, uint32_t bufocc);
bdmf_error_t ag_drv_hsp_tx_cfg_dbr_get(uint32_t dbr_table, uint32_t *bufocc);
bdmf_error_t ag_drv_hsp_tx_cfg_xgem_pyld_min_len_set(uint16_t value);
bdmf_error_t ag_drv_hsp_tx_cfg_xgem_pyld_min_len_get(uint16_t *value);
bdmf_error_t ag_drv_hsp_tx_cfg_tcont_to_cnt_grp_map_set(uint8_t grp_0_q_num, uint8_t grp_1_q_num, uint8_t grp_2_q_num, uint8_t grp_3_q_num);
bdmf_error_t ag_drv_hsp_tx_cfg_tcont_to_cnt_grp_map_get(uint8_t *grp_0_q_num, uint8_t *grp_1_q_num, uint8_t *grp_2_q_num, uint8_t *grp_3_q_num);
bdmf_error_t ag_drv_hsp_tx_cfg_plm_cfg_set(uint32_t plm_cfg_table, bdmf_boolean prsstnt, bdmf_boolean valid, bdmf_boolean sw_en, bdmf_boolean use_def);
bdmf_error_t ag_drv_hsp_tx_cfg_plm_cfg_get(uint32_t plm_cfg_table, bdmf_boolean *prsstnt, bdmf_boolean *valid, bdmf_boolean *sw_en, bdmf_boolean *use_def);
bdmf_error_t ag_drv_hsp_tx_cfg_rogue_onu_ctrl_set(bdmf_boolean rogue_level_clr, bdmf_boolean rogue_diff_clr, bdmf_boolean rogue_dv_sel);
bdmf_error_t ag_drv_hsp_tx_cfg_rogue_onu_ctrl_get(bdmf_boolean *rogue_level_clr, bdmf_boolean *rogue_diff_clr, bdmf_boolean *rogue_dv_sel);
bdmf_error_t ag_drv_hsp_tx_cfg_rogue_level_time_set(uint32_t window_size);
bdmf_error_t ag_drv_hsp_tx_cfg_rogue_level_time_get(uint32_t *window_size);
bdmf_error_t ag_drv_hsp_tx_cfg_rogue_diff_time_set(uint16_t window_size);
bdmf_error_t ag_drv_hsp_tx_cfg_rogue_diff_time_get(uint16_t *window_size);
bdmf_error_t ag_drv_hsp_tx_cfg_xgem_hdr_opt_set(uint32_t value);
bdmf_error_t ag_drv_hsp_tx_cfg_xgem_hdr_opt_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_cfg_plm_0_stat_get(hsp_tx_cfg_plm_0_stat *plm_0_stat);
bdmf_error_t ag_drv_hsp_tx_cfg_line_rate_set(uint8_t value);
bdmf_error_t ag_drv_hsp_tx_cfg_line_rate_get(uint8_t *value);
bdmf_error_t ag_drv_hsp_tx_cfg_start_offset_set(uint16_t value);
bdmf_error_t ag_drv_hsp_tx_cfg_start_offset_get(uint16_t *value);
bdmf_error_t ag_drv_hsp_tx_cfg_frame_length_minus_1_set(uint32_t value);
bdmf_error_t ag_drv_hsp_tx_cfg_frame_length_minus_1_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_cfg_idle_xgem_pyld_len_set(uint16_t value);
bdmf_error_t ag_drv_hsp_tx_cfg_idle_xgem_pyld_len_get(uint16_t *value);
bdmf_error_t ag_drv_hsp_tx_cfg_af_err_filt_set(const hsp_tx_cfg_af_err_filt *af_err_filt);
bdmf_error_t ag_drv_hsp_tx_cfg_af_err_filt_get(hsp_tx_cfg_af_err_filt *af_err_filt);
bdmf_error_t ag_drv_hsp_tx_cfg_dying_gasp_set(bdmf_boolean dg);
bdmf_error_t ag_drv_hsp_tx_cfg_dying_gasp_get(bdmf_boolean *dg);
bdmf_error_t ag_drv_hsp_tx_cfg_fragmentation_disable_set(bdmf_boolean frgment_dis);
bdmf_error_t ag_drv_hsp_tx_cfg_fragmentation_disable_get(bdmf_boolean *frgment_dis);
bdmf_error_t ag_drv_hsp_tx_cfg_xgtc_header_ind_7_2_set(bdmf_boolean cross_alloc_id, uint8_t bits_7_2);
bdmf_error_t ag_drv_hsp_tx_cfg_xgtc_header_ind_7_2_get(bdmf_boolean *cross_alloc_id, uint8_t *bits_7_2);
bdmf_error_t ag_drv_hsp_tx_cfg_dbr_flsh_31_0_set(const hsp_tx_cfg_dbr_flsh_31_0 *dbr_flsh_31_0);
bdmf_error_t ag_drv_hsp_tx_cfg_dbr_flsh_31_0_get(hsp_tx_cfg_dbr_flsh_31_0 *dbr_flsh_31_0);
bdmf_error_t ag_drv_hsp_tx_cfg_dbr_flsh_39_32_set(const hsp_tx_cfg_dbr_flsh_39_32 *dbr_flsh_39_32);
bdmf_error_t ag_drv_hsp_tx_cfg_dbr_flsh_39_32_get(hsp_tx_cfg_dbr_flsh_39_32 *dbr_flsh_39_32);
bdmf_error_t ag_drv_hsp_tx_cfg_nxt_hsp_fec_set(uint16_t sfc, uint8_t nxt_fec_type);
bdmf_error_t ag_drv_hsp_tx_cfg_nxt_hsp_fec_get(uint16_t *sfc, uint8_t *nxt_fec_type);
bdmf_error_t ag_drv_hsp_tx_cfg_cur_hsp_fec_set(uint8_t fec_type);
bdmf_error_t ag_drv_hsp_tx_cfg_cur_hsp_fec_get(uint8_t *fec_type);
bdmf_error_t ag_drv_hsp_tx_cfg_bw_map_11_set(uint32_t value);
bdmf_error_t ag_drv_hsp_tx_cfg_bw_map_11_get(uint32_t *value);
bdmf_error_t ag_drv_hsp_tx_cfg_tcont_25g_set(uint8_t first_25g_tcont, uint8_t second_25g_tcont);
bdmf_error_t ag_drv_hsp_tx_cfg_tcont_25g_get(uint8_t *first_25g_tcont, uint8_t *second_25g_tcont);


#endif

