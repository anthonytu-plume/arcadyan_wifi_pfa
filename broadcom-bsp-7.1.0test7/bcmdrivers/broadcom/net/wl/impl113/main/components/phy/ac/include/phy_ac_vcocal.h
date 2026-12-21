/*
 * ACPHY VCO CAL module interface (to other PHY modules).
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
 * $Id: phy_ac_vcocal.h 878070 2026-08-27 01:09:23Z $
 */

#ifndef _phy_ac_vcocal_h_
#define _phy_ac_vcocal_h_

#include <phy_api.h>
#include <phy_ac.h>
#include <phy_vcocal.h>

/* PLL Boost, states for pll_boost_state */
#define PLL_NOT_BOOSTED	0
#define PLL_NEEDS_BOOST	1
#define PLL_BOOSTED	2

/* forward declaration */
typedef struct phy_ac_vcocal_info phy_ac_vcocal_info_t;

/* register/unregister ACPHY specific implementations to/from common */
phy_ac_vcocal_info_t *phy_ac_vcocal_register_impl(phy_info_t *pi,
	phy_ac_info_t *aci, phy_vcocal_info_t *mi);
void phy_ac_vcocal_unregister_impl(phy_ac_vcocal_info_t *info);

extern void phy_ac_vcocal_set_boost_needed(phy_info_t *pi);

/* ************************************************************************* */
/* ************************************************************************* */
/* ************************************************************************* */
/* ************************************************************************* */

extern void wlc_phy_20712_radio_vcocal_11be(phy_info_t *pi, uint8 cal_mode, bool VCO_Gain_cal,
	uint8 logen_mode);
extern void wlc_phy_20712_radio_vcocal_11be_scan(phy_info_t *pi, uint8 cal_mode, bool VCO_Gain_cal,
	uint8 logen_mode);
extern void wlc_phy_20713_radio_vcocal_11be(phy_info_t *pi, uint8 cal_mode, bool VCO_Gain_cal);
extern void wlc_phy_20714_radio_vcocal_11be(phy_info_t *pi, uint8 cal_mode, bool VCO_Gain_cal);
extern void wlc_phy_20715_radio_vcocal_11be(phy_info_t *pi, uint8 cal_mode, bool VCO_Gain_cal);
extern void wlc_phy_20718_radio_vcocal_11be(phy_info_t *pi, uint8 cal_mode, bool VCO_Gain_cal,
	uint8 logen_mode);
extern void wlc_phy_20718_radio_vcocal_11be_scan(phy_info_t *pi, uint8 cal_mode, bool VCO_Gain_cal,
	uint8 logen_mode);
extern void wlc_phy_20719_radio_vcocal_11bn(phy_info_t *pi, uint8 cal_mode, bool VCO_Gain_cal,
	uint8 logen_mode);
extern void wlc_phy_20719_radio_vcocal_11bn_scan(phy_info_t *pi, uint8 cal_mode, bool VCO_Gain_cal,
	uint8 logen_mode);
extern void wlc_phy_20730_radio_vcocal_11bn(phy_info_t *pi, uint8 cal_mode, bool VCO_Gain_cal);
extern void wlc_phy_20732_radio_vcocal_11bn(phy_info_t *pi, uint8 cal_mode, bool VCO_Gain_cal);
extern void wlc_phy_20733_radio_vcocal_11bn(phy_info_t *pi, uint8 cal_mode, bool VCO_Gain_cal);
extern void wlc_phy_20734_radio_vcocal_11bn(phy_info_t *pi, uint8 cal_mode, bool VCO_Gain_cal);

extern void wlc_phy_30719_radio_vcocal_11be(phy_info_t *pi);
extern void wlc_phy_30719_radio_vcocal_11be_scan(phy_info_t *pi);
extern void wlc_phy_30730_radio_vcocal_11be(phy_info_t *pi);
extern void wlc_phy_30732_radio_vcocal_11be(phy_info_t *pi);
extern void wlc_phy_30732_radio_vcocal_11be_scan(phy_info_t *pi);
extern void wlc_phy_30734_radio_vcocal_11be(phy_info_t *pi);
extern void wlc_phy_20735_radio_vcocal_11bn(phy_info_t *pi, uint8 cal_mode, bool VCO_Gain_cal,
	uint8 logen_mode);
extern void wlc_phy_20735_radio_vcocal_11bn_scan(phy_info_t *pi, uint8 cal_mode, bool VCO_Gain_cal,
	uint8 logen_mode);

extern bool wlc_phy_radio20712_vcocal_isdone(phy_info_t *pi, bool set_delay, uint8 logen_mode);
extern bool wlc_phy_radio20713_vcocal_isdone(phy_info_t *pi, bool set_delay);
extern void wlc_phy_radio20714_vcocal_isdone(phy_info_t *pi, bool set_delay);
extern bool wlc_phy_radio20715_vcocal_isdone(phy_info_t *pi, bool set_delay);
extern bool wlc_phy_radio20718_vcocal_isdone(phy_info_t *pi, bool set_delay, uint8 logen_mode);
extern bool wlc_phy_radio20719_vcocal_isdone(phy_info_t *pi, bool set_delay, uint8 logen_mode);
extern bool wlc_phy_radio20730_vcocal_isdone(phy_info_t *pi, bool set_delay);
extern bool wlc_phy_radio20732_vcocal_isdone(phy_info_t *pi, bool set_delay);
extern bool wlc_phy_radio20733_vcocal_isdone(phy_info_t *pi, bool set_delay);
extern bool wlc_phy_radio20734_vcocal_isdone(phy_info_t *pi, bool set_delay);
extern bool wlc_phy_radio30719_vcocal_isdone(phy_info_t *pi, bool set_delay, uint8 logen_mode);
extern bool wlc_phy_radio30730_vcocal_isdone(phy_info_t *pi, bool set_delay, uint8 logen_mode);
extern bool wlc_phy_radio30732_vcocal_isdone(phy_info_t *pi, bool set_delay, uint8 logen_mode);
extern bool wlc_phy_radio30734_vcocal_isdone(phy_info_t *pi, bool set_delay, uint8 logen_mode);
extern bool wlc_phy_radio20735_vcocal_isdone(phy_info_t *pi, bool set_delay, uint8 logen_mode);
extern void wlc_phy_radio20735_vcocal_health_check(phy_info_t *pi);

extern bool phy_ac_vcocal_wrapper(phy_info_t *pi, bool mphase, uint8 searchmode);

/* 20712 vco cal */
#define VCO_CAL_MODE_20712              0
/* 20713 vco cal */
#define VCO_CAL_MODE_20713              0
/* 20714 vco cal */
#define VCO_CAL_MODE_20714              0
/* 20715 vco cal */
#define VCO_CAL_MODE_20715              0
/* 20718 vco cal */
#define VCO_CAL_MODE_20718              0
/* 20719 vco cal */
#define VCO_CAL_MODE_20719              0
/* 20730 vco cal */
#define VCO_CAL_MODE_20730              0
/* 20732 vco cal - TCL 20732_vco_cal_11be treats mode <= 5 as a cold start */
#define VCO_CAL_MODE_20732              0
/* 20733 vco cal - TCL 20733_vco_cal_11be treats mode <= 5 as a cold start */
#define VCO_CAL_MODE_20733              0
/* 20734 vco cal */
#define VCO_CAL_MODE_20734              0
/* 30719 vco cal */
#define VCO_CAL_MODE_30719              0
/* 30730 vco cal */
#define VCO_CAL_MODE_30730              0
/* 20735 vco cal */
#define VCO_CAL_MODE_20735              0

void phy_ac_vcocal_singlephase(phy_info_t *pi);

#endif /* _phy_ac_vcocal_h_ */
