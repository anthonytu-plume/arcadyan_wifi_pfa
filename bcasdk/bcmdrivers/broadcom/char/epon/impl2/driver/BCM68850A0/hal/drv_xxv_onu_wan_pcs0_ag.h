/*
   Copyright (c) 2026 Broadcom Corporation
   All Rights Reserved

    <:label-BRCM:2026:DUAL/GPL:standard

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

#ifndef _DRV_XXV_ONU_WAN_PCS0_AG_H_
#define _DRV_XXV_ONU_WAN_PCS0_AG_H_

#include "access_macros.h"
#if !defined(_CFE_)
#include "bdmf_interface.h"
#else
#include "bdmf_data_types.h"
#include "bdmf_errno.h"
#endif
#ifdef USE_BDMF_SHELL
#include "bdmf_shell.h"
#endif
typedef struct
{
    bdmf_boolean int_no_sbd_in_gnt_window;
    bdmf_boolean int_no_ebd_after_sbd_in_window;
    bdmf_boolean intxxvpcsrxtestpsudoerr;
    bdmf_boolean intxxvpcsrxtestpsudolock;
    bdmf_boolean int_onu_index_detect;
    bdmf_boolean int_unassign_detect;
    bdmf_boolean int_max_time_expired;
    bdmf_boolean int_cwb_input_ovrn;
    bdmf_boolean int_cwb_ts_fifo_ovrn;
    bdmf_boolean int_frmr_ts_fifo_ovrn;
    bdmf_boolean int_frmr_inbuf_ovrn;
    bdmf_boolean int_frmr_lock_cm;
    bdmf_boolean int_frmr_lock_bm;
} wan_pcs0_xxv_pcs_rx_int;

typedef struct
{
    bdmf_boolean int_no_sbd_in_gnt_window_mask;
    bdmf_boolean int_no_ebd_after_sbd_in_window_mask;
    bdmf_boolean intxxvpcsrxtestpsudoerrmask;
    bdmf_boolean intxxvpcsrxtestpsudolockmask;
    bdmf_boolean int_onu_index_detect_mask;
    bdmf_boolean int_unassign_detect_mask;
    bdmf_boolean int_max_time_expired_mask;
    bdmf_boolean int_cwb_input_ovrn_mask;
    bdmf_boolean int_cwb_ts_fifo_ovrn_mask;
    bdmf_boolean int_frmr_ts_fifo_ovrn_mask;
    bdmf_boolean int_frmr_inbuf_ovrn_mask;
    bdmf_boolean int_frmr_lock_cm_mask;
    bdmf_boolean int_frmr_lock_bm_mask;
} wan_pcs0_xxv_pcs_rx_int_mask;

typedef struct
{
    uint8_t cfg_bm_sbd_codeword_window;
    bdmf_boolean cfg_bm_sbd_codeword_window_en;
    bdmf_boolean cfg_bm_force_lock;
    bdmf_boolean cfg_bm_force_unlock;
    uint8_t cfg_bm_ebd_hamming_dist;
    uint8_t cfg_bm_sbd_hamming_dist;
} wan_pcs0_xxv_pcs_rx_bm_frmr_ctrl;

typedef struct
{
    uint8_t cfg_bm_ebd_hunt_cnt;
    bdmf_boolean cfg_bm_lock_once_per_burst;
    bdmf_boolean cfg_bm_sob_hunt_be_dis;
    bdmf_boolean cfg_bm_sob_hunt_win_en;
    uint8_t cfg_bm_sob_hunt_max;
    uint8_t cfg_bm_sob_hunt_min;
} wan_pcs0_xxv_pcs_rx_bm_frmr_burst_timers;

typedef struct
{
    bdmf_boolean cfgminipg4;
    bdmf_boolean cfg3badcwdisable;
    bdmf_boolean cfgdiffdecode;
    uint8_t cfgrxpcsmode;
    bdmf_boolean cfgpcsrx64b66bdecbypas;
    bdmf_boolean cfgpcsrxdscrambypas;
    bdmf_boolean cfgrs528decodedisable;
    bdmf_boolean cfgtxrxloopback;
    bdmf_boolean cfglinebitswap;
    bdmf_boolean cfgbitswap;
} wan_pcs0_xxv_pcs_rx_ae_pcs_ctl;

typedef struct
{
    uint8_t cfgsyncoutcnt;
    uint8_t cfgsyncincnt;
    uint16_t cfgforcesyncpos;
    bdmf_boolean cfgfastlock;
    bdmf_boolean cfgrapidlock;
    bdmf_boolean cfgforceresync;
    bdmf_boolean cfgforcesync;
} wan_pcs0_xxv_pcs_rx_ae_sync_ctl;

typedef struct
{
    uint8_t cfgpcsrx64b66btdlay;
    uint8_t cfgpcsrx64b66btmask1;
    uint8_t cfgpcsrx64b66btmask0;
    uint8_t cfgpcsrx64b66bsmask1;
    uint8_t cfgpcsrx64b66bsmask0;
} wan_pcs0_xxv_pcs_rx_ae_decode_chk;

typedef struct
{
    bdmf_boolean llssramsecflag;
    bdmf_boolean llsrxmsgoverflow;
    bdmf_boolean llsrxmsgnotempty;
    bdmf_boolean lowber;
    bdmf_boolean highber;
    bdmf_boolean intrsoutunderflow;
    bdmf_boolean intrsoutoverflow;
    bdmf_boolean intrsfrmrunderflow;
    bdmf_boolean intrsfrmroverflow;
    bdmf_boolean xxvpcsrx64b66bdeccwlk;
    bdmf_boolean xxvpcsrxtwostop;
    bdmf_boolean xxvpcsrxtwostart;
    bdmf_boolean xxvpcsrx64b66bipgdet;
    bdmf_boolean xxvpcsrx64b66bdecerr;
    bdmf_boolean ecc_err_ram;
    bdmf_boolean fec_error;
    bdmf_boolean frmr66unlocked;
    bdmf_boolean frmr66unlockededge;
    bdmf_boolean frmr66locked;
    bdmf_boolean frmr66lockededge;
    bdmf_boolean frmrrsoutunlock;
    bdmf_boolean frmrrsoutunlockedge;
    bdmf_boolean frmrrsoutlock;
    bdmf_boolean frmrrsoutlockedge;
    bdmf_boolean frmrrsinunlock;
    bdmf_boolean frmrrsinunlockedge;
    bdmf_boolean frmrrsinlock;
    bdmf_boolean frmrrsinlockedge;
} wan_pcs0_xxv_pcs_rx_ae_interupt;

typedef struct
{
    bdmf_boolean llssramsecflagmask;
    bdmf_boolean llsrxmsgoverflowmask;
    bdmf_boolean llsrxmsgnotemptymask;
    bdmf_boolean lowbermask;
    bdmf_boolean highbermask;
    bdmf_boolean intrsoutunderflowmask;
    bdmf_boolean intrsoutoverflowmask;
    bdmf_boolean intrsfrmrunderflowmask;
    bdmf_boolean intrsfrmroverflowmask;
    bdmf_boolean xxvpcsrx64b66bdeccwlkmask;
    bdmf_boolean xxvpcsrxtwostopmask;
    bdmf_boolean xxvpcsrxtwostartmask;
    bdmf_boolean xxvpcsrx64b66bipgdetmask;
    bdmf_boolean xxvpcsrx64b66bdecerrmask;
    bdmf_boolean ecc_err_rammask;
    bdmf_boolean fec_errormask;
    bdmf_boolean frmr66unlockedmask;
    bdmf_boolean frmr66unlockededgemask;
    bdmf_boolean frmr66lockedmask;
    bdmf_boolean frmr66lockededgemask;
    bdmf_boolean frmrrsoutunlockmask;
    bdmf_boolean frmrrsoutunlockedgemask;
    bdmf_boolean frmrrsoutlockmask;
    bdmf_boolean frmrrsoutlockedgemask;
    bdmf_boolean frmrrsinunlockmask;
    bdmf_boolean frmrrsinunlockedgemask;
    bdmf_boolean frmrrsinlockmask;
    bdmf_boolean frmrrsinlockedgemask;
} wan_pcs0_xxv_pcs_rx_ae_int_mask;

typedef struct
{
    bdmf_boolean int_ldpc_encoder;
    bdmf_boolean intparitymissalign;
    bdmf_boolean intdapagbunderflow;
    bdmf_boolean intdapagboverflow;
    bdmf_boolean intfecgbunderflow;
    bdmf_boolean intfecgboverflow;
    bdmf_boolean intoutlbgbunderflow;
    bdmf_boolean intoutlbgboverflow;
    bdmf_boolean intoutgbunderflow;
    bdmf_boolean intoutgboverflow;
    bdmf_boolean link_fault;
    bdmf_boolean int_xcode_4x66_1x257_invld_sh;
    bdmf_boolean laseroutdis;
    bdmf_boolean laseroutdisedge;
    bdmf_boolean laserouten;
    bdmf_boolean laseroutenedge;
} wan_pcs0_xxv_pcs_tx_interupt;

typedef struct
{
    bdmf_boolean int_ldpc_encoder_mask;
    bdmf_boolean intparitymissalignmask;
    bdmf_boolean intdapagbunderflowmask;
    bdmf_boolean intdapagboverflowmask;
    bdmf_boolean intfecgbunderflowmask;
    bdmf_boolean intfecgboverflowmask;
    bdmf_boolean intoutlbgbunderflowmask;
    bdmf_boolean intoutlbgboverflowmask;
    bdmf_boolean intoutgbunderflowmask;
    bdmf_boolean intoutgboverflowmask;
    bdmf_boolean link_faultmask;
    bdmf_boolean int_xcode_4x66_1x257_invld_shmask;
    bdmf_boolean laseroutdismask;
    bdmf_boolean laseroutdisedgemask;
    bdmf_boolean laseroutenmask;
    bdmf_boolean laseroutenedgemask;
} wan_pcs0_xxv_pcs_tx_int_mask;

typedef struct
{
    uint8_t cfgbitalignout;
    bdmf_boolean cfgcl49orderdis;
    bdmf_boolean cfgldpcoutendianflip;
    bdmf_boolean cfgldpcinendianflip;
    bdmf_boolean cfgdiffencode;
    uint8_t pcssm;
    bdmf_boolean cfgfullldpccw;
    bdmf_boolean cfgshortlaseron;
    uint8_t cfgtxpcsmode;
    bdmf_boolean cfgenrmtfaultdet;
    bdmf_boolean cfglaseroff;
    bdmf_boolean cfglaseron;
    bdmf_boolean cfgrxtx64bloopback;
    bdmf_boolean cfgscrdisable;
    bdmf_boolean cfg10gup;
    bdmf_boolean cfgolt;
} wan_pcs0_xxv_pcs_tx_ctl;

typedef struct
{
    bdmf_boolean llstxdone;
    bdmf_boolean cfgllstxrpt;
    bdmf_boolean cfgllssubtractoffset;
    bdmf_boolean cfgllsusets64;
    bdmf_boolean cfgllsusets48;
    bdmf_boolean cfgllsppsen;
    bdmf_boolean cfgllstsupdate;
    uint8_t cfgllsctcidlehdr;
    uint8_t cfgllsctcidletshdr;
    uint8_t cfgllsctcprehdr;
    uint8_t cfgllsctcpretshdr;
    uint8_t cfgllsorderedsettx;
    bdmf_boolean cfgllsamcctx;
    bdmf_boolean cfgllstimestamptx;
    bdmf_boolean cfgllstxpre;
    bdmf_boolean cfgllstxpreodd;
    bdmf_boolean cfgllstxidle;
    bdmf_boolean cfgllstxalways;
} wan_pcs0_xxv_pcs_tx_lls_ctrl;

typedef struct
{
    bdmf_boolean llsmsgrxdatavld;
    bdmf_boolean llsmsgrxtsvld;
    bdmf_boolean llsrxmsgempty;
    bdmf_boolean llsrxmsgfull;
    bdmf_boolean cfgllsorderedsetrx;
    bdmf_boolean cfgllsamccrx;
    bdmf_boolean cfgllstimestampenrx;
    bdmf_boolean cfgllsmsgack;
} wan_pcs0_xxv_pcs_rx_lls_ctrl;

typedef struct
{
    uint8_t cfg_rogue_onu_index;
    uint8_t cfg_rogue_onu_hamming;
    uint8_t cfg_rogue_onu_pattern;
    bdmf_boolean cfg_rogue_onu_index_slot_en;
    bdmf_boolean cfg_rogue_onu_unassigned_en;
} wan_pcs0_xxv_pcs_rx_bm_frmr_rogue_onu_detect;

bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_soft_reset_set(bdmf_boolean xxv_pcs_rx_common_rst_n, bdmf_boolean xxv_pcs_tx_rst_n, bdmf_boolean xxv_pcs_rx_ae_rst_n, bdmf_boolean xxv_pcs_rx_rst_n);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_soft_reset_get(bdmf_boolean *xxv_pcs_rx_common_rst_n, bdmf_boolean *xxv_pcs_tx_rst_n, bdmf_boolean *xxv_pcs_rx_ae_rst_n, bdmf_boolean *xxv_pcs_rx_rst_n);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_int_set(const wan_pcs0_xxv_pcs_rx_int *xxv_pcs_rx_int);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_int_get(wan_pcs0_xxv_pcs_rx_int *xxv_pcs_rx_int);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_int_mask_set(const wan_pcs0_xxv_pcs_rx_int_mask *xxv_pcs_rx_int_mask);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_int_mask_get(wan_pcs0_xxv_pcs_rx_int_mask *xxv_pcs_rx_int_mask);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_common_frmr_ctrl_set(bdmf_boolean cfg_cm_persist_fail_dis, bdmf_boolean cfg_rx_10g_loopback_mode, bdmf_boolean cfg_rx_use_cm_framer, bdmf_boolean cfg_rx_diff_dec);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_common_frmr_ctrl_get(bdmf_boolean *cfg_cm_persist_fail_dis, bdmf_boolean *cfg_rx_10g_loopback_mode, bdmf_boolean *cfg_rx_use_cm_framer, bdmf_boolean *cfg_rx_diff_dec);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_ctrl_set(const wan_pcs0_xxv_pcs_rx_bm_frmr_ctrl *xxv_pcs_rx_bm_frmr_ctrl);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_ctrl_get(wan_pcs0_xxv_pcs_rx_bm_frmr_ctrl *xxv_pcs_rx_bm_frmr_ctrl);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_burst_timers_set(const wan_pcs0_xxv_pcs_rx_bm_frmr_burst_timers *xxv_pcs_rx_bm_frmr_burst_timers);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_burst_timers_get(wan_pcs0_xxv_pcs_rx_bm_frmr_burst_timers *xxv_pcs_rx_bm_frmr_burst_timers);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_cm_frmr_ctrl_set(bdmf_boolean cfg_cm_force_unlock, uint16_t cfg_cm_sync_pattern, uint8_t cfg_cm_hamming_dist, uint8_t cfg_cm_match_target);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_cm_frmr_ctrl_get(bdmf_boolean *cfg_cm_force_unlock, uint16_t *cfg_cm_sync_pattern, uint8_t *cfg_cm_hamming_dist, uint8_t *cfg_cm_match_target);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_cwb_ctrl_set(uint16_t cfg_max_ldpc_latency);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_cwb_ctrl_get(uint16_t *cfg_max_ldpc_latency);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_dscram_ctl_set(bdmf_boolean cfgcl49ordersetdis, bdmf_boolean cfgcl49poncodedis);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_dscram_ctl_get(bdmf_boolean *cfgcl49ordersetdis, bdmf_boolean *cfgcl49poncodedis);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_dscram_seed_0_set(uint32_t cfgscrburstseed_0);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_dscram_seed_0_get(uint32_t *cfgscrburstseed_0);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_dscram_seed_1_set(uint32_t cfgscrburstseed_1);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_dscram_seed_1_get(uint32_t *cfgscrburstseed_1);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_xcode_ctrl_set(bdmf_boolean cfg_rx_xcode_dis_scr_sh_btf);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_xcode_ctrl_get(bdmf_boolean *cfg_rx_xcode_dis_scr_sh_btf);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_start_cnt_set(uint32_t xxvpcsrx64b66bdecstartcnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_start_cnt_get(uint32_t *xxvpcsrx64b66bdecstartcnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_dec_err_cnt_set(uint32_t xxvpcsrx64b66bdecerrcnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_dec_err_cnt_get(uint32_t *xxvpcsrx64b66bdecerrcnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_stop_cnt_set(uint32_t xxvpcsrx64b66bdecstopcnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_64b66b_stop_cnt_get(uint32_t *xxvpcsrx64b66bdecstopcnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_pcs_ctl_set(const wan_pcs0_xxv_pcs_rx_ae_pcs_ctl *xxv_pcs_rx_ae_pcs_ctl);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_pcs_ctl_get(wan_pcs0_xxv_pcs_rx_ae_pcs_ctl *xxv_pcs_rx_ae_pcs_ctl);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_sync_ctl_set(const wan_pcs0_xxv_pcs_rx_ae_sync_ctl *xxv_pcs_rx_ae_sync_ctl);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_sync_ctl_get(wan_pcs0_xxv_pcs_rx_ae_sync_ctl *xxv_pcs_rx_ae_sync_ctl);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_sync_status_get(uint8_t *frmr66aligment, uint16_t *frmrrsaligment);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_sym_alarm_set(bdmf_boolean cfgsermask, uint32_t cfgserthresh);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_sym_alarm_get(bdmf_boolean *cfgsermask, uint32_t *cfgserthresh);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_sym_err_set(uint32_t fec_dec_sym_err_cnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_sym_err_get(uint32_t *fec_dec_sym_err_cnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_bit_err_set(uint32_t fec_dec_bit_err_cnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_bit_err_get(uint32_t *fec_dec_bit_err_cnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_unc_err_set(uint32_t fec_dec_unc_cw);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_unc_err_get(uint32_t *fec_dec_unc_cw);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_cor_err_set(uint32_t fec_dec_cor_cw);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_fec_cor_err_get(uint32_t *fec_dec_cor_cw);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_decode_chk_set(const wan_pcs0_xxv_pcs_rx_ae_decode_chk *xxv_pcs_rx_ae_decode_chk);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_decode_chk_get(wan_pcs0_xxv_pcs_rx_ae_decode_chk *xxv_pcs_rx_ae_decode_chk);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_interupt_set(const wan_pcs0_xxv_pcs_rx_ae_interupt *xxv_pcs_rx_ae_interupt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_interupt_get(wan_pcs0_xxv_pcs_rx_ae_interupt *xxv_pcs_rx_ae_interupt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_int_mask_set(const wan_pcs0_xxv_pcs_rx_ae_int_mask *xxv_pcs_rx_ae_int_mask);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_ae_int_mask_get(wan_pcs0_xxv_pcs_rx_ae_int_mask *xxv_pcs_rx_ae_int_mask);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_interupt_set(const wan_pcs0_xxv_pcs_tx_interupt *xxv_pcs_tx_interupt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_interupt_get(wan_pcs0_xxv_pcs_tx_interupt *xxv_pcs_tx_interupt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_int_mask_set(const wan_pcs0_xxv_pcs_tx_int_mask *xxv_pcs_tx_int_mask);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_int_mask_get(wan_pcs0_xxv_pcs_tx_int_mask *xxv_pcs_tx_int_mask);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ctl_set(const wan_pcs0_xxv_pcs_tx_ctl *xxv_pcs_tx_ctl);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ctl_get(wan_pcs0_xxv_pcs_tx_ctl *xxv_pcs_tx_ctl);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ctl_2_set(bdmf_boolean cfglegacysob, uint16_t cfgoutlatency, uint16_t cfginlatency);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ctl_2_get(bdmf_boolean *cfglegacysob, uint16_t *cfgoutlatency, uint16_t *cfginlatency);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_frame_set(bdmf_boolean cfgldpcfrmhdrinv, uint16_t cfgldpcfrmhdr);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_frame_get(bdmf_boolean *cfgldpcfrmhdrinv, uint16_t *cfgldpcfrmhdr);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_laser_delay_set(uint16_t cfglaseroffdly, uint16_t cfglaserondly);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_laser_delay_get(uint16_t *cfglaseroffdly, uint16_t *cfglaserondly);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_1_set(uint32_t cfgtxbiterrormask_1);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_1_get(uint32_t *cfgtxbiterrormask_1);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_2_set(uint32_t cfgtxbiterrormask_2);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_2_get(uint32_t *cfgtxbiterrormask_2);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_3_set(uint16_t cfgtxbiterroroffset, uint8_t cfgtxbiterrormask_3);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_3_get(uint16_t *cfgtxbiterroroffset, uint8_t *cfgtxbiterrormask_3);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_4_set(uint32_t cfgtxbiterrorrate);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ber_inject_4_get(uint32_t *cfgtxbiterrorrate);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sync_cnt_set(uint16_t cfgsp2cnt, uint16_t cfgsp1cnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sync_cnt_get(uint16_t *cfgsp2cnt, uint16_t *cfgsp1cnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_cnt_set(uint16_t cfgebdcnt, uint16_t cfgsp3cnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_cnt_get(uint16_t *cfgebdcnt, uint16_t *cfgsp3cnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_1_set(uint32_t cfgsp1_1);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_1_get(uint32_t *cfgsp1_1);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_2_set(uint32_t cfgsp1_2);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_2_get(uint32_t *cfgsp1_2);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_3_set(uint32_t cfgsp1_3);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_3_get(uint32_t *cfgsp1_3);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_4_set(uint32_t cfgsp1_4);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_4_get(uint32_t *cfgsp1_4);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_5_set(uint32_t cfgsp1_5);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_5_get(uint32_t *cfgsp1_5);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_6_set(uint32_t cfgsp1_6);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_6_get(uint32_t *cfgsp1_6);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_7_set(uint32_t cfgsp1_7);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_7_get(uint32_t *cfgsp1_7);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_8_set(uint32_t cfgsp1_8);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_8_get(uint32_t *cfgsp1_8);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_9_set(bdmf_boolean cfgsp1_inv, bdmf_boolean cfgsp1_9);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp1_9_get(bdmf_boolean *cfgsp1_inv, bdmf_boolean *cfgsp1_9);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_1_set(uint32_t cfgsp2_1);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_1_get(uint32_t *cfgsp2_1);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_2_set(uint32_t cfgsp2_2);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_2_get(uint32_t *cfgsp2_2);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_3_set(uint32_t cfgsp2_3);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_3_get(uint32_t *cfgsp2_3);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_4_set(uint32_t cfgsp2_4);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_4_get(uint32_t *cfgsp2_4);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_5_set(uint32_t cfgsp2_5);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_5_get(uint32_t *cfgsp2_5);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_6_set(uint32_t cfgsp2_6);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_6_get(uint32_t *cfgsp2_6);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_7_set(uint32_t cfgsp2_7);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_7_get(uint32_t *cfgsp2_7);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_8_set(uint32_t cfgsp2_8);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_8_get(uint32_t *cfgsp2_8);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_9_set(bdmf_boolean cfgsp2_inv, bdmf_boolean cfgsp2_9);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_sp2_9_get(bdmf_boolean *cfgsp2_inv, bdmf_boolean *cfgsp2_9);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_1_set(uint32_t cfgbd_1);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_1_get(uint32_t *cfgbd_1);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_2_set(uint32_t cfgbd_2);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_2_get(uint32_t *cfgbd_2);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_3_set(uint32_t cfgbd_3);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_3_get(uint32_t *cfgbd_3);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_4_set(uint32_t cfgbd_4);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_4_get(uint32_t *cfgbd_4);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_5_set(uint32_t cfgbd_5);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_5_get(uint32_t *cfgbd_5);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_6_set(uint32_t cfgbd_6);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_6_get(uint32_t *cfgbd_6);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_7_set(uint32_t cfgbd_7);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_7_get(uint32_t *cfgbd_7);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_8_set(uint32_t cfgbd_8);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_8_get(uint32_t *cfgbd_8);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_9_set(bdmf_boolean cfgbd_inv, bdmf_boolean cfgbd_9);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_bd_9_get(bdmf_boolean *cfgbd_inv, bdmf_boolean *cfgbd_9);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_1_set(uint32_t cfgebd_1);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_1_get(uint32_t *cfgebd_1);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_2_set(uint32_t cfgebd_2);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_2_get(uint32_t *cfgebd_2);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_3_set(uint32_t cfgebd_3);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_3_get(uint32_t *cfgebd_3);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_4_set(uint32_t cfgebd_4);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_4_get(uint32_t *cfgebd_4);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_5_set(uint32_t cfgebd_5);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_5_get(uint32_t *cfgebd_5);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_6_set(uint32_t cfgebd_6);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_6_get(uint32_t *cfgebd_6);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_7_set(uint32_t cfgebd_7);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_7_get(uint32_t *cfgebd_7);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_8_set(uint32_t cfgebd_8);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_8_get(uint32_t *cfgebd_8);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_9_set(bdmf_boolean cfgebd_inv, bdmf_boolean cfgebd_9);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ebd_9_get(bdmf_boolean *cfgebd_inv, bdmf_boolean *cfgebd_9);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_1_set(uint32_t cfgibi_1);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_1_get(uint32_t *cfgibi_1);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_2_set(uint32_t cfgibi_2);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_2_get(uint32_t *cfgibi_2);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_3_set(uint32_t cfgibi_3);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_3_get(uint32_t *cfgibi_3);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_4_set(uint32_t cfgibi_4);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_4_get(uint32_t *cfgibi_4);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_5_set(uint32_t cfgibi_5);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_5_get(uint32_t *cfgibi_5);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_6_set(uint32_t cfgibi_6);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_6_get(uint32_t *cfgibi_6);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_7_set(uint32_t cfgibi_7);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_7_get(uint32_t *cfgibi_7);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_8_set(uint32_t cfgibi_8);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_8_get(uint32_t *cfgibi_8);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_9_set(bdmf_boolean cfgibi_inv, bdmf_boolean cfgibi_9);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_ibi_9_get(bdmf_boolean *cfgibi_inv, bdmf_boolean *cfgibi_9);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_1_set(uint32_t cfgmarker_1);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_1_get(uint32_t *cfgmarker_1);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_2_set(uint32_t cfgmarker_2);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_2_get(uint32_t *cfgmarker_2);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_3_set(uint32_t cfgmarker_3);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_3_get(uint32_t *cfgmarker_3);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_4_set(uint32_t cfgmarker_4);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_4_get(uint32_t *cfgmarker_4);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_5_set(uint32_t cfgmarker_5);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_5_get(uint32_t *cfgmarker_5);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_6_set(uint32_t cfgmarker_6);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_6_get(uint32_t *cfgmarker_6);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_7_set(uint32_t cfgmarker_7);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_7_get(uint32_t *cfgmarker_7);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_8_set(uint32_t cfgmarker_8);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_8_get(uint32_t *cfgmarker_8);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_9_set(bdmf_boolean cfgmarker_9);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_marker_9_get(bdmf_boolean *cfgmarker_9);
bdmf_error_t ag_drv_wan_pcs0_xxv_ldpc_ctl_set(bdmf_boolean cfg_xxv_ldpc_enc_bypass_full_itlvr, bdmf_boolean cfg_xxv_ldpc_enc_bypass_user_ditlvr);
bdmf_error_t ag_drv_wan_pcs0_xxv_ldpc_ctl_get(bdmf_boolean *cfg_xxv_ldpc_enc_bypass_full_itlvr, bdmf_boolean *cfg_xxv_ldpc_enc_bypass_user_ditlvr);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_spare_0_set(uint32_t cfg_xxv_pcs_spare_regs_0);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_spare_0_get(uint32_t *cfg_xxv_pcs_spare_regs_0);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_spare_1_set(uint32_t cfg_xxv_pcs_spare_regs_1);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_spare_1_get(uint32_t *cfg_xxv_pcs_spare_regs_1);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_frmr_status_get(uint8_t *rx_frmr_alignment);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_sdb_cnt_set(uint32_t sbd_found_cnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_sdb_cnt_get(uint32_t *sbd_found_cnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_edb_cnt_set(uint32_t ebd_found_cnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_edb_cnt_get(uint32_t *ebd_found_cnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_frmr_cnt_set(uint16_t ldpc_persist_decode_fail_cnt, uint16_t be_term_cnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_frmr_cnt_get(uint16_t *ldpc_persist_decode_fail_cnt, uint16_t *be_term_cnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_fec_cnt_set(uint16_t ldpc_fail_cnt, uint16_t ldpc_pass_cnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_fec_cnt_get(uint16_t *ldpc_fail_cnt, uint16_t *ldpc_pass_cnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_ctrl_set(const wan_pcs0_xxv_pcs_tx_lls_ctrl *xxv_pcs_tx_lls_ctrl);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_ctrl_get(wan_pcs0_xxv_pcs_tx_lls_ctrl *xxv_pcs_tx_lls_ctrl);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_data0_set(uint32_t cfgllsmsgdata0);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_data0_get(uint32_t *cfgllsmsgdata0);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_data1_set(uint32_t cfgllsmsgdata1);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_data1_get(uint32_t *cfgllsmsgdata1);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_rate_set(uint16_t cfgllsmsgrate);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_rate_get(uint16_t *cfgllsmsgrate);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_offset_low_set(uint32_t cfgllsoffset_low);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_offset_low_get(uint32_t *cfgllsoffset_low);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_offset_high_set(uint32_t cfgllsoffset_high);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_offset_high_get(uint32_t *cfgllsoffset_high);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_timestamp_get(uint16_t *timestamptx, uint16_t *timestamprx);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_tx_ts64_low_get(uint32_t *timestamptxts_l);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_tx_ts64_high_get(uint32_t *timestamptxts_h);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_rx_ts64_low_get(uint32_t *timestamprxts_l);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_lls_rx_ts64_high_get(uint32_t *timestamprxts_h);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_lls_ctrl_set(const wan_pcs0_xxv_pcs_rx_lls_ctrl *xxv_pcs_rx_lls_ctrl);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_lls_ctrl_get(wan_pcs0_xxv_pcs_rx_lls_ctrl *xxv_pcs_rx_lls_ctrl);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_lls_data0_get(uint32_t *llsmsgrxdata0);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_lls_data1_get(uint32_t *llsmsgrxdata1);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_ctl_set(bdmf_boolean cfgxxvpcstxtestgenvlddis, bdmf_boolean cfgxxvpcstxtestgenen);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_ctl_get(bdmf_boolean *cfgxxvpcstxtestgenvlddis, bdmf_boolean *cfgxxvpcstxtestgenen);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_sh_set(uint8_t cfgxxvpcstxtestgensh);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_sh_get(uint8_t *cfgxxvpcstxtestgensh);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_seed_low_set(uint32_t cfgxxvpcstxtestgenseedlow);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_seed_low_get(uint32_t *cfgxxvpcstxtestgenseedlow);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_seed_high_set(uint32_t cfgxxvpcstxtestgenseedhigh);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_seed_high_get(uint32_t *cfgxxvpcstxtestgenseedhigh);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_data_low_set(uint32_t cfgxxvpcstxtestgendatalow);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_data_low_get(uint32_t *cfgxxvpcstxtestgendatalow);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_data_high_set(uint32_t cfgxxvpcstxtestgendatahigh);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_tx_test_gen_data_high_get(uint32_t *cfgxxvpcstxtestgendatahigh);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_ctl_set(bdmf_boolean cfgxxvpcsrxtestpsudodeten);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_ctl_get(bdmf_boolean *cfgxxvpcsrxtestpsudodeten);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_psudo_stat_get(bdmf_boolean *xxvrxxtestpsudotype, bdmf_boolean *xxvrxxtestpsudolock);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_psudo_err_cnt_set(uint32_t xxvrxxtestpsudoerrcnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_psudo_err_cnt_get(uint32_t *xxvrxxtestpsudoerrcnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat_sh_set(uint8_t cfgxxvpcsrxtestpsudodetpatsh);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat_sh_get(uint8_t *cfgxxvpcsrxtestpsudodetpatsh);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat1_low_set(uint32_t cfgxxvpcsrxtestpsudodetpat1low);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat1_low_get(uint32_t *cfgxxvpcsrxtestpsudodetpat1low);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat1_high_set(uint32_t cfgxxvpcsrxtestpsudodetpat1high);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat1_high_get(uint32_t *cfgxxvpcsrxtestpsudodetpat1high);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat2_low_set(uint32_t cfgxxvpcsrxtestpsudodetpat2low);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat2_low_get(uint32_t *cfgxxvpcsrxtestpsudodetpat2low);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat2_high_set(uint32_t cfgxxvpcsrxtestpsudodetpat2high);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_test_psudo_pat2_high_get(uint32_t *cfgxxvpcsrxtestpsudodetpat2high);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_err0_inject_cnt_set(uint32_t xxvpcserr0injectcnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_err0_inject_cnt_get(uint32_t *xxvpcserr0injectcnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_err1_inject_cnt_set(uint32_t xxvpcserr1injectcnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_err1_inject_cnt_get(uint32_t *xxvpcserr1injectcnt);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_rogue_onu_detect_set(const wan_pcs0_xxv_pcs_rx_bm_frmr_rogue_onu_detect *xxv_pcs_rx_bm_frmr_rogue_onu_detect);
bdmf_error_t ag_drv_wan_pcs0_xxv_pcs_rx_bm_frmr_rogue_onu_detect_get(wan_pcs0_xxv_pcs_rx_bm_frmr_rogue_onu_detect *xxv_pcs_rx_bm_frmr_rogue_onu_detect);

#ifdef USE_BDMF_SHELL
bdmfmon_handle_t ag_drv_wan_pcs0_cli_init(bdmfmon_handle_t driver_dir);
#endif


#endif

