/*
 * ACPHY PAPD CAL module interface (to other PHY modules).
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: phy_ac_papdcal.h 879570 2026-09-24 23:15:53Z $
 */

#ifndef _phy_ac_papdcal_h_
#define _phy_ac_papdcal_h_

#include <phy_api.h>
#include <phy_ac.h>
#include <phy_papdcal.h>
#include <phy_papdcal_iov.h>   /* MDPD_MAX_CAL_PWR_PT, MDPD_NUM_CAL_PHASES */

/* Define MDPD_CAL_DETAIL_TIMING to enable per-phase and per-subtask mDPD timing.
 * Off by default to save memory and avoid verbose dump_phycal output.
 */
// #define MDPD_CAL_DETAIL_TIMING

/* Detailed mDPD timing - accessed by dump_phycal only. Kept separate from
 * phycaltime_info_t (phy_ac_calmgr_iov.h) so that iovar struct stays minimal;
 * this one is driver-private, populated and owned entirely by papdcal
 * (ac/papdcal/phy_ac_papdcal.c).
 */
typedef struct mdpd_caltime_info {
#ifdef MDPD_CAL_DETAIL_TIMING
	/* mDPD per-phase timing [core][pwr_pt] in microseconds */
	uint32 mdpd_gainctrl[PHY_CORE_MAX][MDPD_MAX_CAL_PWR_PT];
	uint32 mdpd_rxeql_pretrain[PHY_CORE_MAX][MDPD_MAX_CAL_PWR_PT];
	uint32 mdpd_main_cal[PHY_CORE_MAX][MDPD_MAX_CAL_PWR_PT];
	uint32 mdpd_post_cal[PHY_CORE_MAX][MDPD_MAX_CAL_PWR_PT];
	/* mDPD subtask timing [phase_idx][core][pwr_pt]
	 * phase_idx: 0=GAINCTRL 1=PRETRAIN 2=MAIN_CAL 3=POST_CAL
	 */
	uint32 mdpd_mac_load[MDPD_NUM_CAL_PHASES][PHY_CORE_MAX][MDPD_MAX_CAL_PWR_PT];
	uint32 mdpd_samp_cap[MDPD_NUM_CAL_PHASES][PHY_CORE_MAX][MDPD_MAX_CAL_PWR_PT];
	uint32 mdpd_cal_cmd[MDPD_NUM_CAL_PHASES][PHY_CORE_MAX][MDPD_MAX_CAL_PWR_PT];
	/* IRQ handler and post-processing timing */
	uint32 mdpd_irq_handler_total;
	uint32 mdpd_irq_handler_count;
	uint32 mdpd_post_proc_total;
	uint32 mdpd_post_proc_count;
#endif /* MDPD_CAL_DETAIL_TIMING */
	/* mDPD per-core and total timing in microseconds */
	uint32 mdpd_core_total[PHY_CORE_MAX];
	uint32 mdpd_total;
} mdpd_caltime_info_t;

/* Detailed WBPAPD timing - accessed by dump_phycal only. Same ownership as
 * mdpd_caltime_info_t above.
 */
typedef struct papd_caltime_info {
	uint32 wbpapd_core[PHY_CORE_MAX];
	uint32 wbpapd_total;
} papd_caltime_info_t;

/* Global timing data - defined in ac/papdcal/phy_ac_papdcal.c, the only
 * writer. Reset via phy_ac_papdcal_reset_caltime().
 */
extern mdpd_caltime_info_t g_mdpd_caltime_info;
extern papd_caltime_info_t g_papd_caltime_info;

/* papd params */
#define PAPD_TX_ATTN_2G 0xFF
#define PAPD_TX_ATTN_5G 0xFF00
#define PAPD_TX_ATTN_5G_SHIFT 8
#define PAPD_RX_ATTN_2G 0xFF
#define PAPD_RX_ATTN_5G 0xFF00
#define PAPD_RX_ATTN_5G_SHIFT 8
#define PAPD_CAL_IDX_2G 0xFF
#define PAPD_CAL_IDX_5G 0xFF00
#define PAPD_CAL_IDX_5G_SHIFT 8
#define PAPD_BBMULT_2G 0xFF
#define PAPD_BBMULT_5G 0xFF00
#define PAPD_BBMULT_5G_SHIFT 8
#define TIA_GAIN_MODE_2G 0xFF
#define TIA_GAIN_MODE_5G 0xFF00
#define TIA_GAIN_MODE_5G_SHIFT 8
#define PAPD_EPS_OFFSET_2G 0xFFFF
#define PAPD_EPS_OFFSET_5G 0xFFFF0000
#define PAPD_EPS_OFFSET_5G_SHIFT 16
#define PAPD_CALREF_DB_2G 0xFF
#define PAPD_CALREF_DB_5G 0xFF00
#define PAPD_CALREF_DB_5G_SHIFT 8
#define PAPD_BUF_OFFSET_2G 0xFF
#define PAPD_BUF_OFFSET_5G 0xFF00
#define PAPD_BUF_OFFSET_5G_SHIFT 8
#define PAPD_FRACDELAY_OFFSET_2G 0xFF
#define PAPD_FRACDELAY_OFFSET_5G 0xFF00
#define PAPD_FRACDELAY_OFFSET_5G_SHIFT 8
#define WPAPD_MAC_PLAY_ROM_ADDR_43012B0 0x192f0
#define UINT16_LOW_NIBBLE_MASK  ((uint16) 0x000Fu)
#define SAMPLE_PLAY_START_PTR_HIGH_MASK   ((uint16) 0x0F00u)
#define SAMPLE_PLAY_START_PTR_HIGH_SHIFT  8u
#define SAMPLE_PLAY_STOP_PTR_HIGH_MASK    ((uint16) 0xF000u)
#define SAMPLE_PLAY_STOP_PTR_HIGH_SHIFT   12u

/* forward declaration */
typedef struct phy_ac_papdcal_info phy_ac_papdcal_info_t;

/* register/unregister ACPHY specific implementations to/from common */
phy_ac_papdcal_info_t *phy_ac_papdcal_register_impl(phy_info_t *pi,
	phy_ac_info_t *aci, phy_papdcal_info_t *mi);
void phy_ac_papdcal_unregister_impl(phy_ac_papdcal_info_t *info);

/* ************************************************************************* */
/* ************************************************************************* */
/* ************************************************************************* */
/* ************************************************************************* */
extern uint16 papd_gainctrl_pga[];
extern uint16 papd_gainctrl_calidx[];
extern int16 papd_gainctrl_bbmult[];

/* used for PAPD cal */
typedef struct _acphy_txgains {
	uint16 txlpf;
	uint16 txgm;
	uint16 pga;
	uint16 pad;
	uint16 ipa;
} acphy_txgains_t;

typedef struct _acphy_papdCalParams {
	uint8 core;
	uint16 startindex;
	uint16 stopindex;
	uint16 yrefindex;
	uint8 epsilon_table_id;
	uint16 num_iter;
	uint8 corr_shift;
	uint16 corr_time;
} acphy_papdCalParams_t;

#define ACPHY_PAPD_EPS_TBL_SIZE		128
#define WBPAPD_REGLIST_SIZE 11
/* PAPD MODE CONFIGURATION */
#define PAPD_LMS 0
#define PAPD_ANALYTIC 1
#define PAPD_ANALYTIC_WO_YREF 2
#define PAPD_WB 3

extern void wlc_phy_papd_calc_rfpwrlut(phy_info_t *pi, const uint16 *tx_pwrctrl_tbl,
                                       uint16 *rfpwrlut, uint8 band);
extern void wlc_phy_papd_dump_eps_trace_acphy(phy_info_t *pi, struct bcmstrbuf *b);
extern void wlc_phy_do_papd_cal_acphy(phy_info_t *pi, int8 cal_core, int8 pa_mode);
extern void wlc_phy_get_papd_cal_pwr_acphy(phy_info_t *pi, int8 *targetpwr, int8 *tx_idx,
                                           uint8 core);
extern uint16 phy_ac_papdcal_eps_table_size(phy_info_t *pi, uint8 core);
extern void wlc_phy_tssi_to_power_acphy(phy_info_t *pi);
extern bool wlc_phy_ac_papdcal_has_cck_tssi_war(phy_info_t *pi, uint8 core);
extern uint8 phy_ac_papd_cal_get_band(phy_info_t *pi);

/* APAPD_ARRAYSIZE = corr_end - startindex + 1 */
#define APAPD_ARRAYSIZE 76

bool phy_ac_papdcal_multiphase(phy_info_t *pi);
void phy_ac_papdcal_reset_caltime(void);
#ifdef PHY_MDPD
extern void phy_ac_mdpd_setup(phy_info_t *pi, bool gctrl, int8 cal_core);
extern void phy_ac_mdpd_comp_config_normal_tx_mode(phy_info_t *pi);
extern void phy_ac_mdpd_mac_play(phy_info_t *pi, bool start);
extern bool phy_ac_mdpd_cal_pstx_en(phy_info_t *pi);
extern void wlc_phy_mdpd_dump_calcoef_acphy(phy_info_t *pi, struct bcmstrbuf *b, uint8 core_sel);
extern bool phy_ac_mdpd_en(phy_info_t *pi);
extern bool phy_ac_mdpd_comp_en(phy_info_t *pi, int8 comp_en);
extern void phy_ac_mdpd_set_rf_delta_gain(phy_info_t *pi, const uint16 *tx_pwrctrl_tbl,
	uint16 *rfdgain);
extern void phy_ac_mdpd_comp_nonpkt_setup(phy_info_t *pi);

/* IRQ framework integration for mDPD cal done notification */
#define dot11acphy_mDPD_done_interrupt_MASK  0x8u  /* bit 3 of phy_irq_imr */
extern uint32 phy_ac_mdpd_cal_irq_handler(uint32 intstatus, void *cbdata);
extern void phy_ac_mdpd_intr_register(phy_info_t *pi);
extern bool phy_ac_papdcal_mdpd_async_in_flight(phy_info_t *pi);
#endif /* PHY_MDPD */
extern bool phy_ac_papdcal_wrapper(phy_info_t *pi, bool mphase, uint8 searchmode);

#ifdef PHYCAL_CACHING
void phy_ac_papdcal_save_cache(phy_ac_papdcal_info_t *papdcali, ch_calcache_t *ctx,
	int8 ci, int8 pwr_pt);
#endif /* PHYCAL_CACHING */
#endif /* _phy_ac_papdcal_h_ */
