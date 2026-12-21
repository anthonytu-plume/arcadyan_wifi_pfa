/*
 * ACPHY RADIO control module interface (to other PHY modules).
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
 * $Id: phy_ac_radio.h 878814 2026-09-10 15:46:12Z $
 */

#ifndef _phy_ac_radio_h_
#define _phy_ac_radio_h_

#include <phy_api.h>
#include <phy_ac.h>
#include <phy_radio.h>

#include "phy_type_radio.h"

#include <wlc_phytbl_20712.h>
#include <wlc_phytbl_20713.h>
#include <wlc_phytbl_20714.h>
#include <wlc_phytbl_20715.h>
#include <wlc_phytbl_20718.h>
#include <wlc_phytbl_20719.h>
#include <wlc_phytbl_20730.h>
#include <wlc_phytbl_20732.h>
#include <wlc_phytbl_20733.h>
#include <wlc_phytbl_20734.h>
#include <wlc_phytbl_30719.h>
#include <wlc_phytbl_30730.h>
#include <wlc_phytbl_20735.h>
#ifdef ATE_BUILD
#include <wl_ate.h>
#endif /* ATE_BUILD */

typedef enum {
	ACPHY_LPMODE_NONE = -1,
	ACPHY_LPMODE_NORMAL_SETTINGS,
	ACPHY_LPMODE_LOW_PWR_SETTINGS_1,
	ACPHY_LPMODE_LOW_PWR_SETTINGS_2
} acphy_lp_modes_t;

typedef struct _acphy_pmu_core1_off_radregs_t {
	bool   is_orig;
	uint16 pll_xtalldo1[PHY_CORE_MAX];
	uint16 pll_xtal_ovr1[PHY_CORE_MAX];
	uint16 pll_cp1[PHY_CORE_MAX];
	uint16 vreg_cfg[PHY_CORE_MAX];
	uint16 vreg_ovr1[PHY_CORE_MAX];
	uint16 pmu_op[PHY_CORE_MAX];
	uint16 pmu_cfg4[PHY_CORE_MAX];
	uint16 logen_cfg2[PHY_CORE_MAX];
	uint16 logen_ovr1[PHY_CORE_MAX];
	uint16 logen_cfg3[PHY_CORE_MAX];
	uint16 logen_ovr2[PHY_CORE_MAX];
	uint16 clk_div_cfg1[PHY_CORE_MAX];
	uint16 clk_div_ovr1[PHY_CORE_MAX];
	uint16 spare_cfg2[PHY_CORE_MAX];
	uint16 auxpga_ovr1[PHY_CORE_MAX];
	uint16 tx_top_2g_ovr_east[PHY_CORE_MAX];
} acphy_pmu_core1_off_radregs_t;

typedef struct _acphy_pmu_mimo_lp_opt_radregs_t {
	bool   is_orig;
	uint16 pll_xtalldo1[PHY_CORE_MAX];
	uint16 pll_xtal_ovr1[PHY_CORE_MAX];
	uint16 pmu_op[PHY_CORE_MAX];
	uint16 pmu_ovr[PHY_CORE_MAX];
	uint16 pmu_cfg4[PHY_CORE_MAX];
} acphy_pmu_mimo_lp_opt_radregs_t;

typedef enum {
	PLL_2G,
	PLL_5G
} radio_pll_sel_t;

typedef struct phy_ac_radio_data {
	/* this data is shared between radio , chanmgr and rxspur */
	int fc; /* Center Freq */
	/* this data is shared between radio and chanmgr */
	uint8	rcal_value;
	uint16	rccal_gmult;
	uint16	rccal_gmult_rc;
	uint16	rccal_cmult_rc;
	uint8	rccal_dacbuf;
	uint8	minipmu_calcode;
	uint16	vcro_adc_scale[3][PHY_CORE_MAX];
	int16	vcro_adc_scale_tssifrac[PHY_CORE_MAX];
	uint8	vcodivmode;
	uint8	srom_txnospurmod2g; /* 2G Tx spur optimization */
	uint8	srom_txnospurmod5g; /* 5G Tx spur optimization (Only used in ac radio) */
	/* this data is shared between radio , chanmgr and misc */
	uint8	dac_mode;
	/* this data is shared between radio and dsi */
	int8	use_5g_pll_for_2g; /* Parameter to indicate Use 5G PLL for 2G */
	/* this data is shared only by ac radio iovar */
	uint8	acphy_lp_status;
	uint8	iddq_en; /* enable radio IDDQ on radio-off, set via 'iddq_en' iovar */
	/* this data is shared between radio, calmgr and vcocal */
	radio_pll_sel_t pll_sel; /* Parameter to indicate PLL used */
	/* Parameter to set the DAC frequency on phy_maj44 main slice-20MHz */
	uint8	dac_clk_x2_mode;
	bool	keep_pad_on;
	uint32	ResidualRB;
} phy_ac_radio_data_t;

/* module private states */
struct phy_ac_radio_info {
	phy_info_t *pi;
	phy_ac_info_t *aci;
	phy_radio_info_t *ri;
	phy_ac_radio_data_t *data; /* shared data */
	acphy_pmu_core1_off_radregs_t *pmu_c1_off_info_orig;
	acphy_pmu_mimo_lp_opt_radregs_t *pmu_lp_opt_orig;
	void	*chan_info_tbl;
	uint32	chan_info_tbl_len;
	uint32	rccal_dacbuf_cmult;
	uint16	rccal_adc_gmult;
	uint8	rccal_adc_rc;
	uint8	prev_subband;
	uint16	RFP_afediv_cfg1_ovr_orig[2];
	uint16	RFP_afediv_cfg2_ovr_orig_afecal[2];
	uint16  RFP_pll_vco2_orig[2];
	uint16	RFP_afediv_reg3_orig[2];
	uint16	RFP_afediv_reg0_orig[2];
	uint16	RFP_afediv_reg4_orig[2];
	uint16	RFP_afediv_reg5_orig[2];
	uint16	RFP_afediv_reg8_orig_afecal[2];
	uint16	RFP_afediv_reg9_orig_afecal[2];
	uint16	RFP_afediv_reg10_orig_afecal[2];
	uint16	RFP_afediv_reg12_orig_afecal[2];
	uint16	RFP_afediv_cfg1_ovr_orig_afecal[2];
	uint16	RFP_afediv_reg3_orig_afecal[2];
	uint16	RFP_afediv_reg0_orig_afecal[2];
	uint16	RFP_afediv_reg4_orig_afecal[2];
	uint16	RFP_afediv_reg5_orig_afecal[2];
	uint16	RFP_afediv_reg2_orig_afecal[2];
	uint16	RFP_misc_3[2];
	uint16	RFP_misc_8[2];
	uint16	RFP_lo5g_1[2];
	uint16	RFP_misc_ovr_0[2];
	uint16	RFP_afediv_0;
	uint16	RFP_afediv_1[2];
	uint16	RFP_afediv_ovr_0[2];
	uint16	RFP_afediv_3[2];
	uint16	RFP_afediv_4;
	uint16	RFP_afediv_5[2];
	uint16	RFP_pll2g_42;
	uint16	RFP_pll2g_ovr_1;
	uint16	RFP_loopback_3;
	uint16	RFP_loopback_7;
	uint16	RFP_afe_cfg1_ovr1_orig_afecal[PHY_CORE_MAX];
	uint16	RFP_afe_cfg1_ovr2_orig_afecal[PHY_CORE_MAX];
	uint16	RFP_rxadc_cfg0_orig_afecal[PHY_CORE_MAX];
	uint16	RFP_rxadc_cfg10_orig_afecal[PHY_CORE_MAX];
	uint16	RFP_rxadc_cfg30_orig_afecal[PHY_CORE_MAX];
	uint16	RFP_txdac_reg6_orig_afecal[PHY_CORE_MAX];
	uint16	RFP_txdac_reg10_orig_afecal[PHY_CORE_MAX];
	uint16	RFP_txdac_reg7_orig_afecal[PHY_CORE_MAX];
	uint16	RFP_txdac_reg0_orig_afecal[PHY_CORE_MAX];
	uint16	RFP_txdac_reg1_orig_afecal[PHY_CORE_MAX];
	uint16	RFP_txdac_reg3_orig_afecal[PHY_CORE_MAX];
	uint16 RFP_lpf_reg5_orig_afecal[PHY_CORE_MAX];
	uint16 RFP_tx2g_mix_reg0_orig_afecal[PHY_CORE_MAX];
	uint16 RFP_tx2g_mix_reg4_orig_afecal[PHY_CORE_MAX];
	uint16 RFP_tx2g_cfg1_ovr_orig_afecal[PHY_CORE_MAX];

	uint16	RFP_lpf_reg7_orig_afecal[PHY_CORE_MAX];
	uint16	RFP_lpf_ovr1_orig_afecal[PHY_CORE_MAX];
	uint16	RFP_lpf_ovr2_orig_afecal[PHY_CORE_MAX];
	uint16	RFP_rxadc_cfg1_orig_afecal[PHY_CORE_MAX];
	uint16	RFP_rxadc_cfg2_orig_afecal[PHY_CORE_MAX];
	uint16	RFP_rxadc_cfg3_orig_afecal[PHY_CORE_MAX];
	uint16	RFP_rxadc_cfg5_orig_afecal[PHY_CORE_MAX];
	uint16	RF_readoverrides[PHY_CORE_MAX];
	uint16	RFP_readoverrides[2];
	/* std params */
	uint16	rxRfctrlCoreRxPus0;
	uint16	rxRfctrlOverrideRxPus0;
	uint16	afeRfctrlCoreAfeCfg10;
	uint16	afeRfctrlCoreAfeCfg20;
	uint16	afeRfctrlOverrideAfeCfg0;
	uint16	txRfctrlCoreTxPus0;
	uint16	txRfctrlOverrideTxPus0;
	uint16	radioRfctrlCmd;
	uint16	radioRfctrlCoreGlobalPus;
	uint16	radioRfctrlOverrideGlobalPus;
	uint8	xtal_xcore_rout;
	/* To select the low power mode */
	uint8	acphy_lp_mode;
	uint8	acphy_prev_lp_mode;
	acphy_lp_modes_t	lpmode_2g;
	acphy_lp_modes_t	lpmode_5g;
	union {
		struct pll_config_20712_tbl_s *pll_conf_20712;
		struct pll_config_20713_tbl_s *pll_conf_20713;
		struct pll_config_20714_tbl_s *pll_conf_20714;
		struct pll_config_20715_tbl_s *pll_conf_20715;
		struct pll_config_20718_tbl_s *pll_conf_20718;
		struct pll_config_20719_tbl_s *pll_conf_20719;
		struct pll_config_20730_tbl_s *pll_conf_20730;
		struct pll_config_20732_tbl_s *pll_conf_20732;
		struct pll_config_20733_tbl_s *pll_conf_20733;
		struct pll_config_20734_tbl_s *pll_conf_20734;
		struct pll_config_30719_tbl_s *pll_conf_30719;
		struct pll_config_30730_tbl_s *pll_conf_30730;
		struct pll_config_20735_tbl_s *pll_conf_20735;
	};
	uint8	maincore_on_pll1;
	int32	wbcal_afediv_ratio; /* bit 0-5: nad, bit 8-13: nda */
	uint8	wbcal_afediv_160m_rev;
	uint8	ilna_epapd_attn_protect;

	/* Need to make tiapu = 1 for FF(-40) rxiqcal stability, +1 for coverity */
	uint16 tia_cfg1_ovr[PHY_CORE_MAX+1], tia_reg7[PHY_CORE_MAX+1];

	/* VCRO ADC setup save/restore for calmgr (CompactRF 30719/30730) */
	uint16 vcro_8_save[PHY_CORE_MAX];   /* 30719: VCRO_8 register */
	uint16 vcro_6_save[PHY_CORE_MAX];   /* 30730: VCRO_6 register */
	uint16 vcro_ovr_0_save[PHY_CORE_MAX]; /* VCRO_OVR_0 register */

	/* RFSEQ state save/restore for normal rate TSSI (CompactRF) */
	uint16 vcro_tssi_rfseq_bundle_40[6]; /* RFSeqBundle 40,41 */
	uint16 vcro_tssi_rfseq_0[16];        /* RFSeq 0 */
	uint16 vcro_tssi_rfseq_600;          /* RFSeq 600 */
	uint16 vcro_tssi_afediv_tssi_mode;

	/* PLL-global AFE divider save/restore for TXIQCAL/RXIQCAL (20719) */
	uint16 RFP_afediv_cfg10_ovr_save;
	uint16 RFP_afediv_cfg11_ovr_save;
	uint16 RFP_afediv_reg4_save;
	uint16 RFP_afediv_reg200_save;
	uint16 RFP_afediv_reg300_save;

	/* PLL-global AFE divider save/restore for RXIQCAL (20735) */
	uint16 RFP_afediv_cfg1_ovr_rxiqcal_save;
	uint16 RFP_afediv_cfg2_ovr_rxiqcal_save;
	uint16 RFP_afediv_reg2_rxiqcal_save;
	uint16 RFP_afediv_reg0_rxiqcal_save;
	uint16 RFP_afediv_reg3_rxiqcal_save;

	/* P1C (core3/PLL1) RXADC BW setup save/restore (20719) */
	bool   rxadc_bw_p1c_saved;
	uint16 RF3_rxadc_cfg0_bw_p1c_save;
	uint16 RF3_rxadc_cfg1_bw_p1c_save;
	uint16 RF3_rxadc_cfg4_bw_p1c_save;
	uint16 RF3_rxadc_cfg40_bw_p1c_save;
	uint16 RF3_afe_cfg1_ovr2_bw_p1c_save;
	uint16 RFP1_afediv_reg4_bw_p1c_save;
	uint16 RFP1_afediv_reg300_bw_p1c_save;
	uint16 RFP1_afediv_cfg10_ovr_bw_p1c_save;

	uint32 *cache_eps_tbl;
	/* add other variable size variables here at the end */
};

/* forward declaration */
typedef struct phy_ac_radio_info phy_ac_radio_info_t;

/* register/unregister ACPHY specific implementations to/from common */
phy_ac_radio_info_t *phy_ac_radio_register_impl(phy_info_t *pi,
	phy_ac_info_t *aci, phy_radio_info_t *ri);
void phy_ac_radio_unregister_impl(phy_ac_radio_info_t *info);

/* inter-module data API */
phy_ac_radio_data_t *phy_ac_radio_get_data(phy_ac_radio_info_t *radioi);

/* query and parse idcode */
uint32 phy_ac_radio_query_idcode(phy_info_t *pi);
void phy_ac_radio_parse_idcode(phy_info_t *pi, uint32 idcode);
/* ************************************************************************* */
/* ************************************************************************* */
/* ************************************************************************* */
/* ************************************************************************* */
void wlc_phy_lp_mode(phy_ac_radio_info_t *ri, int8 lp_mode);
int wlc_phy_get_recip_LO_div_phase(phy_info_t *pi);
void wlc_phy_force_lpvco_2G(phy_info_t *pi, int8 force_lpvco_2G);
extern void wlc_acphy_get_radio_loft(phy_info_t *pi, uint8 *ei0,
	uint8 *eq0, uint8 *fi0, uint8 *fq0);
extern void wlc_acphy_set_radio_loft(phy_info_t *pi, uint8, uint8, uint8, uint8);
void wlc_phy_radio_vco_opt(phy_info_t *pi, uint8 vco_mode);
void wlc_phy_radio_afecal(phy_info_t *pi);
extern bool phy_ac_afecal_wrapper(phy_info_t *pi, bool mphase, uint8 searchmode);
void wlc_phy_radio20712_afe_cal_main(phy_info_t *pi);
void wlc_phy_radio20713_afe_cal_main(phy_info_t *pi);
void wlc_phy_radio20714_afe_cal_main(phy_info_t *pi);
void wlc_phy_radio20715_afe_cal_main(phy_info_t *pi);
void wlc_phy_radio20718_afe_cal_main(phy_info_t *pi, int8 mdpd_bw_ovr);
void wlc_phy_radio20735_afe_cal_main(phy_info_t *pi, int8 mdpd_bw_ovr);
void wlc_phy_radio20712_adc_offset_gain_cal(phy_info_t *pi, bool wbcal, int8 cal_core);
void wlc_phy_radio20718_adc_offset_gain_cal(phy_info_t *pi, bool wbcal, int8 cal_core,
	uint8 mdpd_bw_ovr);
void wlc_phy_radio20735_adc_offset_gain_cal(phy_info_t *pi, bool wbcal, int8 cal_core,
	uint8 mdpd_bw_ovr);

extern int wlc_phy_chan2freq_20712(phy_info_t *pi, chanspec_t chanspec,
	const chan_info_radio20712_rffe_t **chan_info);
extern int wlc_phy_chan2freq_20713(phy_info_t *pi, chanspec_t chanspec,
	const chan_info_radio20713_rffe_t **chan_info);
extern int wlc_phy_chan2freq_20714(phy_info_t *pi, chanspec_t chanspec,
	const chan_info_radio20714_rffe_t **chan_info);
extern int wlc_phy_chan2freq_20715(phy_info_t *pi, chanspec_t chanspec,
	const chan_info_radio20715_rffe_t **chan_info);
extern int wlc_phy_chan2freq_20718(phy_info_t *pi, chanspec_t chanspec,
	const chan_info_radio20718_rffe_t **chan_info);
extern int wlc_phy_chan2freq_20719(phy_info_t *pi, chanspec_t chanspec,
	const chan_info_radio20719_rffe_t **chan_info);
extern int wlc_phy_chan2freq_20730(phy_info_t *pi, chanspec_t chanspec,
	const chan_info_radio20730_rffe_t **chan_info);
extern int wlc_phy_chan2freq_20734(phy_info_t *pi, chanspec_t chanspec,
	const chan_info_radio20734_rffe_t **chan_info);
extern int wlc_phy_chan2freq_30719(phy_info_t *pi, chanspec_t chanspec,
	const chan_info_radio30719_pll_t **chan_info);
extern int wlc_phy_chan2freq_30730(phy_info_t *pi, chanspec_t chanspec,
	const chan_info_radio30730_pll_t **chan_info);
extern int wlc_phy_chan2freq_20735(phy_info_t *pi, chanspec_t chanspec,
	const chan_info_radio20735_rffe_t **chan_info);

#if (defined(BCMDBG) && defined(DBG_PHY_IOV)) || defined(BCMDBG_PHYDUMP)
extern int phy_ac_radio_dump_dmesg(phy_info_t *pi);
#endif

extern void wlc_phy_radio20712_tx2cal_normal_adc_rate(phy_info_t *pi, bool use_ovr,
	bool is_lowrate_mode);
extern void wlc_phy_radio20713_tx2cal_normal_adc_rate(phy_info_t *pi, bool use_ovr,
	bool is_lowrate_mode);
extern void wlc_phy_radio20714_tx2cal_normal_adc_rate(phy_info_t *pi, bool use_ovr,
	bool is_lowrate_mode);
extern void wlc_phy_radio20715_tx2cal_normal_adc_rate(phy_info_t *pi, bool use_ovr,
	bool is_lowrate_mode);
extern void wlc_phy_radio20718_tx2cal_normal_adc_rate(phy_info_t *pi, bool use_ovr,
	bool is_lowrate_mode);
extern void wlc_phy_radio20735_tx2cal_normal_adc_rate(phy_info_t *pi, bool use_ovr,
	bool is_lowrate_mode);

extern void wlc_phy_radio20712_hssmpl_buffer_setup(phy_info_t *pi, uint16 p,
	uint16 q, uint16 max_val, int8 core);
extern void wlc_phy_radio20713_hssmpl_buffer_setup(phy_info_t *pi, uint16 p,
	uint16 q, uint16 max_val);
extern void wlc_phy_radio20715_hssmpl_buffer_setup(phy_info_t *pi, uint16 p,
	uint16 q, uint16 max_val);
extern void wlc_phy_radio20718_hssmpl_buffer_setup(phy_info_t *pi, uint16 p,
	uint16 q, uint16 max_val, int8 core, uint8 mdpd_bw_ovr);
extern void wlc_phy_radio20735_hssmpl_buffer_setup(phy_info_t *pi, uint16 p,
	uint16 q, uint16 max_val, int8 core, uint8 mdpd_bw_ovr);

extern void wlc_phy_radio20712_hs_loopback(phy_info_t *pi, bool swap_ab, uint16 DepthCount,
	bool wbcal);
extern void wlc_phy_radio20713_hs_loopback(phy_info_t *pi, bool swap_ab, uint16 DepthCount);
extern void wlc_phy_radio20715_hs_loopback(phy_info_t *pi, bool swap_ab, uint16 DepthCount);
extern void wlc_phy_radio20718_hs_loopback(phy_info_t *pi, bool swap_ab, uint16 DepthCount,
	bool wbcal);
extern void wlc_phy_radio20735_hs_loopback(phy_info_t *pi, bool swap_ab, uint16 DepthCount,
	bool wbcal);

extern void wlc_phy_radio20712_afe_div_ratio(phy_info_t *pi, uint8 use_ovr, chanspec_t chanspec_sc,
	uint8 sc_mode, bool wbcal_duallane_mode, uint8 dac_rate_mode, bool wbcal);
extern void wlc_phy_radio20713_afe_div_ratio(phy_info_t *pi, uint8 use_ovr, chanspec_t chanspec_sc,
	uint8 sc_mode, bool wbcal_duallane_mode, uint8 dac_rate_mode, bool wbcal);
extern void wlc_phy_radio20714_afe_div_ratio(phy_info_t *pi, uint8 use_ovr, chanspec_t chanspec_sc,
	uint8 dac_rate_mode, bool wbcal);
extern void wlc_phy_radio20715_afe_div_ratio(phy_info_t *pi, uint8 use_ovr, chanspec_t chanspec_sc,
	uint8 sc_mode, bool wbcal_duallane_mode, uint8 dac_rate_mode, bool wbcal);
extern void wlc_phy_radio20718_afe_div_ratio(phy_info_t *pi, uint8 use_ovr, chanspec_t chanspec_sc,
	uint8 sc_mode, bool wbcal_duallane_mode, uint8 dac_rate_mode, bool wbcal);

extern void wlc_phy_radio20712_set_tx_notch(phy_info_t *pi);
extern void wlc_phy_radio20713_set_tx_notch(phy_info_t *pi);
extern void wlc_phy_radio20715_set_tx_notch(phy_info_t *pi);
extern void wlc_phy_radio20718_set_tx_notch(phy_info_t *pi);

extern void wlc_phy_radio20712_txdac_bw_setup(phy_info_t *pi, uint8 bwIdx);
extern void wlc_phy_radio20713_txdac_bw_setup(phy_info_t *pi, uint8 bwIdx);
extern void wlc_phy_radio20714_txdac_bw_setup(phy_info_t *pi, uint8 bwIdx);
extern void wlc_phy_radio20715_txdac_bw_setup(phy_info_t *pi, uint8 bwIdx);
extern void wlc_phy_radio20718_txdac_bw_setup(phy_info_t *pi, uint8 bwIdx);
//extern void wlc_phy_radio20735_txdac_bw_setup(phy_info_t *pi, uint8 bwIdx);
extern void wlc_phy_radio20712_rxadc_bw_setup(phy_info_t *pi, uint8 bwIdx);
extern void wlc_phy_radio20713_rxadc_bw_setup(phy_info_t *pi, uint8 bwIdx);
extern void wlc_phy_radio20714_rxadc_bw_setup(phy_info_t *pi, uint8 bwIdx);
extern void wlc_phy_radio20715_rxadc_bw_setup(phy_info_t *pi, uint8 bwIdx);
extern void wlc_phy_radio20712_rxadc_bw_setup_p1c(phy_info_t *pi, chanspec_t chanspec);
extern void wlc_phy_radio20718_rxadc_bw_setup(phy_info_t *pi, uint8 bwIdx, bool mdpd);
//extern void wlc_phy_radio20735_rxadc_bw_setup(phy_info_t *pi, uint8 bwIdx, bool mdpd);
extern void wlc_phy_radio20718_rxadc_bw_setup_p1c(phy_info_t *pi, chanspec_t chanspec);
//extern void wlc_phy_radio20735_rxadc_bw_setup_p1c(phy_info_t *pi, chanspec_t chanspec);

/* Cleanup Chanspec */
extern void chanspec_setup_radio(phy_info_t *pi);
extern void chanspec_tune_radio(phy_info_t *pi);

extern void wlc_phy_chanspec_radio20712_setup(phy_info_t *pi, chanspec_t chanspec,
        uint8 toggle_logen_reset, uint8 pllcore, int8 rfcore, uint8 logen_mode);
extern void wlc_phy_chanspec_radio20713_setup(phy_info_t *pi, chanspec_t chanspec,
        uint8 toggle_logen_reset);
extern void wlc_phy_chanspec_radio20714_setup(phy_info_t *pi, chanspec_t chanspec,
        uint8 toggle_logen_reset);
extern void wlc_phy_chanspec_radio20715_setup(phy_info_t *pi, chanspec_t chanspec,
        uint8 toggle_logen_reset);
extern void wlc_phy_chanspec_radio20718_setup(phy_info_t *pi, chanspec_t chanspec,
        uint8 toggle_logen_reset, uint8 pllcore, int8 rfcore, uint8 logen_mode);
//extern void wlc_phy_chanspec_radio20735_setup(phy_info_t *pi, chanspec_t chanspec,
//        uint8 toggle_logen_reset, uint8 pllcore, int8 rfcore, uint8 logen_mode);

extern void wlc_phy_radio20712_sel_logen_mode(phy_info_t *pi, uint8 mode);
extern void wlc_phy_radio20713_sel_logen_mode(phy_info_t *pi, uint8 mode);
extern void wlc_phy_radio20714_sel_logen_mode(phy_info_t *pi, uint8 mode);
extern void wlc_phy_radio20715_sel_logen_mode(phy_info_t *pi, uint8 mode);
extern void wlc_phy_radio20718_sel_logen_mode(phy_info_t *pi, uint8 mode);
//extern void wlc_phy_radio20735_sel_logen_mode(phy_info_t *pi, uint8 mode);

extern void wlc_phy_radio20712_pu_rx_core(phy_info_t *pi, uint core, uint fc, bool restore);
extern void wlc_phy_radio20718_pu_rx_core(phy_info_t *pi, uint core, uint fc, bool restore);
//extern void wlc_phy_radio20735_pu_rx_core(phy_info_t *pi, uint core, uint fc, bool restore);

extern void wlc_phy_radio20712_powerup_RFPll(phy_info_t *pi, uint core, bool pwrup);
extern void wlc_phy_radio20713_powerup_RFPll(phy_info_t *pi, bool pwrup);
extern void wlc_phy_radio20714_powerup_RFPll(phy_info_t *pi, bool pwrup);
extern void wlc_phy_radio20715_powerup_RFPll(phy_info_t *pi, bool pwrup);
extern void wlc_phy_radio20718_powerup_RFPll(phy_info_t *pi, uint core, bool pwrup);
//extern void wlc_phy_radio20735_powerup_RFPll(phy_info_t *pi, uint core, bool pwrup);

extern void wlc_phy_radio20712_pll_logen_pu_sel(phy_info_t *pi, uint8 mode_p1c, uint8 pll_core);
extern void wlc_phy_radio20713_pll_logen_pu(phy_info_t *pi, bool pwrup);
extern void wlc_phy_radio20714_pll_logen_pu(phy_info_t *pi, bool pwrup);
extern void wlc_phy_radio20715_pll_logen_pu(phy_info_t *pi, bool pwrup);
extern void wlc_phy_radio20718_pll_logen_pu_sel(phy_info_t *pi, uint8 mode_p1c, uint8 pll_core);
extern void wlc_phy_radio20719_pll_logen_pu(phy_info_t *pi, bool pwrup);
extern void wlc_phy_radio20732_pll_logen_pu(phy_info_t *pi, bool pwrup);
extern void wlc_phy_radio20733_pll_logen_pu(phy_info_t *pi, bool pwrup);
extern void wlc_phy_radio20734_pll_logen_pu(phy_info_t *pi, bool pwrup);
extern void wlc_phy_radio20735_pll_logen_pu_sel(phy_info_t *pi, uint8 mode_p1c, uint8 pll_core);

extern void wlc_phy_radio20712_logen_core_setup(phy_info_t *pi, chanspec_t chanspec_sc,
	bool zwdfs, bool restore);
extern void wlc_phy_radio20713_logen_core_setup(phy_info_t *pi, chanspec_t chanspec_sc,
	bool restore);
extern void wlc_phy_radio20715_logen_core_setup(phy_info_t *pi, chanspec_t chanspec_sc,
	bool restore);
extern void wlc_phy_radio20718_logen_core_setup(phy_info_t *pi, chanspec_t chanspec_sc,
	bool zwdfs, bool restore);
//extern void wlc_phy_radio20735_logen_core_setup(phy_info_t *pi, chanspec_t chanspec_sc,
//	bool zwdfs, bool restore);

extern void wlc_phy_logen_2g_sync_20712(phy_info_t *pi, bool p1c_mode);
extern void wlc_phy_logen_2g_sync_20713(phy_info_t *pi);
extern void wlc_phy_logen_2g_sync_20714(phy_info_t *pi);
extern void wlc_phy_logen_2g_sync_20715(phy_info_t *pi);
extern void wlc_phy_logen_2g_sync_20718(phy_info_t *pi, bool p1c_mode);
extern void wlc_phy_logen_2g_sync_20730(phy_info_t *pi);
extern void wlc_phy_logen_2g_sync_20734(phy_info_t *pi);
extern void wlc_phy_logen_2g_sync_30730(phy_info_t *pi);
extern void wlc_phy_logen_2g_sync_30734(phy_info_t *pi);
extern void wlc_phy_logen_2g_sync_20735(phy_info_t *pi, bool p1c_mode);

extern void wlc_phy_radio20712_afediv_control(phy_info_t *pi, uint8 mode);
extern void wlc_phy_radio20718_afediv_control(phy_info_t *pi, uint8 mode);
//extern void wlc_phy_radio20735_afediv_control(phy_info_t *pi, uint8 mode);

extern void wlc_phy_radio20712_afediv_pu(phy_info_t *pi, uint8 pll_core, bool pwrup);
extern void wlc_phy_radio20718_afediv_pu(phy_info_t *pi, uint8 pll_core, bool pwrup);
extern void wlc_phy_radio20735_afediv_pu(phy_info_t *pi, uint8 pll_core, bool pwrup);

extern void wlc_phy_radio20712_refdoubler_delay_cal(phy_info_t *pi);
extern void wlc_phy_radio20713_refdoubler_delay_cal(phy_info_t *pi);
extern void wlc_phy_radio20714_refdoubler_delay_cal(phy_info_t *pi);
extern void wlc_phy_radio20715_refdoubler_delay_cal(phy_info_t *pi);
extern void wlc_phy_radio20718_refdoubler_delay_cal(phy_info_t *pi);
extern void wlc_phy_radio20719_refdoubler_delay_cal(phy_info_t *pi);
extern void wlc_phy_radio20735_refdoubler_delay_cal(phy_info_t *pi);

extern void wlc_phy_radio20712_duallane_dacclk_resync(phy_info_t *pi, int pll_idx);
extern void wlc_phy_radio20713_duallane_dacclk_resync(phy_info_t *pi);
extern void wlc_phy_radio20714_duallane_dacclk_resync(phy_info_t *pi);
extern void wlc_phy_radio20715_duallane_dacclk_resync(phy_info_t *pi);
extern void wlc_phy_radio20718_duallane_dacclk_resync(phy_info_t *pi, int pll_idx);
extern void wlc_phy_radio20719_duallane_dacclk_resync(phy_info_t *pi, int pll_idx);
extern void wlc_phy_radio20735_duallane_dacclk_resync(phy_info_t *pi, int pll_idx);
extern void wlc_phy_radio_duallane_dacclk_resync(phy_info_t *pi, int pll_idx);

extern void wlc_phy_radio20712_opamp_bias_setup(phy_info_t *pi);
extern void wlc_phy_radio20714_opamp_bias_setup(phy_info_t *pi);
extern void wlc_phy_radio20718_opamp_bias_setup(phy_info_t *pi);

extern void wlc_phy_radio20712_vco2afeclk_remove(phy_info_t *pi);
extern void wlc_phy_radio20712_vco2afeclk(phy_info_t *pi, uint8 vco_dac_div, uint8 vco_adc_div1);
extern void wlc_phy_radio20718_vco2afeclk_remove(phy_info_t *pi);
extern void wlc_phy_radio20735_vco2afeclk_remove(phy_info_t *pi);
extern void wlc_phy_radio20718_vco2afeclk(phy_info_t *pi, uint8 vco_dac_div, uint8 vco_adc_div1);
extern void wlc_phy_radio20735_vco2afeclk(phy_info_t *pi, uint8 vco_dac_div, uint8 vco_adc_div1);

/* Obtain DAC rate for different modes */
uint16 wlc_phy_get_dac_rate_from_mode(phy_info_t *pi, uint8 dac_rate_mode);
void wlc_phy_dac_rate_mode_acphy(phy_info_t *pi, uint8 dac_rate_mode);

void phy_ac_radio_cal_init(phy_info_t *pi);
void phy_ac_radio_cal_reset(phy_info_t *pi);
int phy_ac_get_wbcal_afediv_ratio(phy_ac_radio_info_t *radioi, int32 *ret_val);
int phy_ac_set_wbcal_afediv_ratio(phy_ac_radio_info_t *radioi, int32 set_val);
extern void wlc_phy_radio_set_AvVmid(phy_info_t *pi, uint8 Av, uint8 Vref, uint8 Attn, uint8 core);

void phy_ac_radio_set_pll_chargepump(phy_info_t *pi, bool boost);
#endif /* _phy_ac_radio_h_ */
