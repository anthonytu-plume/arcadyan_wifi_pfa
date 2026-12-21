/*
 * ACPHY Calibration Manager module - internal declarations shared between
 * phy_ac_calmgr.c (legacy cal dispatch, attach/wd/iovar glue) and
 * phy_ac_calmgr_modular.c (table-driven modular cal path).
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
 * $Id$
 */

#ifndef _phy_ac_calmgr_int_h_
#define _phy_ac_calmgr_int_h_

#include <phy_ac_calmgr.h>

#define CTS2SELF_DURATION_SINGLESHOT	29000

#define PHY_DISABLE_CAL_VCO  0x01
#define PHY_DISABLE_CAL_TXIQ 0x02
#define PHY_DISABLE_CAL_RXIQ 0x04
#define PHY_DISABLE_CAL_DC   0x08
#define PHY_DISABLE_CAL_TSSI 0x10
#define PHY_DISABLE_CAL_PAPD 0x20
#define PHY_DISABLE_CAL_TXGAIN_TBL 0x40
/* AFE/VCRO ADC scaling cal for IS_VCRO chips (phy_rev >= 140) only */
#define PHY_DISABLE_CAL_AFE  0x80
#define PHY_DISABLE_CAL_RFEM_TEMP 0x100
#define PHY_DISABLE_CAL_PADROOP 0x200

enum PHYCAL_TYPES {
	PHYCAL_CTS2SELF = 0,
	PHYCAL_VCO,
	PHYCAL_AFE,
	PHYCAL_TXIQ,
	PHYCAL_TXIQ_PRERX,
	PHYCAL_TSSI,
	PHYCAL_TXGAIN,
	PHYCAL_DC,
	PHYCAL_RXIQ,
	PHYCAL_PADROOP,
	PHYCAL_PAPD,
	PHYCAL_RFEM_TEMP,
	// Insert here

	PHYCAL_MAX
};

struct multiphase_caltimes {
	uint16 vco;
	uint16 afe;
	uint16 dc;
	uint16 tssi;
	uint16 tx;
	uint16 rx;
};

/*
 * Table-driven cal dispatch (see PHYCAL_TYPES).
 *
 * Each entry pairs a cal type with the wrapper that runs it
 * (phy_ac_calmgr_call_cal_wrappers, in phy_ac_calmgr_modular.c) and the
 * temperature-delta state used to trigger it opportunistically
 * (phy_ac_calmgr_tempdelta_cals). In multiphase mode, every cal gets a
 * cts2self before it; in singleshot mode, cts2self is only issued where
 * PHYCAL_CTS2SELF is explicitly placed in singleshot_cals[] (see
 * phy_ac_calmgr_modular_cal_setup()).
 *
 * If temp_directcall is set, once tempdelta_for_cal is exceeded on a
 * temperature change, phy_ac_calmgr_tempdelta_cals() calls fn() on that cal
 * directly, bypassing dispatch entirely - rather than going through the
 * (always-singleshot) path other tempdelta_for_cal cals take. That's
 * independent of whether the cal is also listed in
 * singleshot_cals[]/multiphase_cals[] for periodic full-cal dispatch
 * (PHYCAL_RFEM_TEMP, the only current user, happens not to be).
 */
typedef struct {
	bool (*fn)(phy_info_t *, bool, uint8);
	int16 temp_lastcal;
	uint16 disable_mask;
	uint8 tempdelta_for_cal; /* 0: Disabled */
	bool temp_directcall;
} phy_ac_calmgr_cals_t;

/*
 * Modular cal path state - the tables and control flags used by
 * phy_ac_calmgr_modular_cal_setup()/phy_ac_calmgr_singleshot_modular()/
 * phy_ac_calmgr_multiphase_modular()/phy_ac_calmgr_tempdelta_cals() in
 * phy_ac_calmgr_modular.c. Kept as its own struct, separate from the
 * legacy cal-dispatch fields in phy_ac_calmgr_info, so the newer
 * table-driven mechanism doesn't get mixed in with the older one.
 */
typedef struct {
	phy_ac_calmgr_cals_t cals[PHYCAL_MAX];
	uint16 singleshot_cals[PHYCAL_MAX];
	uint16 multiphase_phases[PHYCAL_MAX];
	uint16 multiphase_cals[PHYCAL_MAX];
	uint8 num_cals, num_singleshot, num_multiphase;
	bool partial_cal, modular_cals;
	uint16 partial_cal_disable_mask;
	calmgr_wdfreq_t tempcal_wdfreq;
} phy_ac_calmgr_modular_info_t;

/* module private states */
struct phy_ac_calmgr_info {
	phy_info_t *pi;
	phy_ac_info_t *aci;
	phy_calmgr_info_t *cmn_info;
	struct multiphase_caltimes cal_times;
	/* cals  - Local copy of phyrxchains & EnTx bits before overwrite */
	uint8 enRx;
	uint8 enTx;
	int16 idac_i;
	int16 idac_q;
	uint8 tx_pwr_ctrl_state;
	/* READOVERRIDES saved per-core for radios 20712/20718 across
	 * phy_ac_calmgr_init_cals()/phy_ac_calmgr_clean() - see comments there.
	 */
	uint16 save_ReadOverrides[PHY_CORE_MAX];
	uint32 cal_phase_id;
	uint32 start_time;
	bool enIndxCap;
	bool fullcal;
	bool disable_cal;
	uint16 disable_mask;
	uint8 wd_dc_monitor_en;  /* Enable WD DC monitoring feature */
	uint32 dc_recal_timeout;  /* Timeout after DC recalibration (in seconds) */
	uint32 dc_monitor_last_time;  /* Last time non-CAC DC monitoring ran (in seconds) */

	phy_ac_calmgr_modular_info_t modular;

	uint32 dc_initgain_last_time;  /* Last time DC initgain cal ran (in seconds) */
};

/* Defined in phy_ac_calmgr.c, called from both the legacy multiphase state
 * machine there and phy_ac_calmgr_multiphase_modular() below - everything
 * done once, on entry to a fresh multiphase sequence.
 */
void phy_ac_calmgr_multiphase_init(phy_info_t *pi);

/* Defined in phy_ac_calmgr_modular.c, called from phy_ac_calmgr.c's cal
 * dispatch (phy_ac_calmgr_register_impl, wlc_phy_cals_acphy, phy_ac_calmgr_wd).
 */
void phy_ac_calmgr_modular_cal_setup(phy_info_t *pi, phy_ac_calmgr_info_t *ci);
void phy_ac_calmgr_reset_caltime(phy_ac_calmgr_info_t *ci, bool mphase);
void phy_ac_calmgr_singleshot_modular(phy_info_t *pi, uint8 searchmode,
                                      acphy_cal_result_t *accal);
void phy_ac_calmgr_multiphase_modular(phy_info_t *pi, uint8 searchmode);
void phy_ac_calmgr_tempdelta_cals(phy_info_t *pi);

#endif /* _phy_ac_calmgr_int_h_ */
