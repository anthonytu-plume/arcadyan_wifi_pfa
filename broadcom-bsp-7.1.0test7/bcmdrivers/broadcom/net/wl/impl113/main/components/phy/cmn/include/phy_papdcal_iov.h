/*
 * PAPD CAL module internal interface - iovar table registration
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
 * $Id: phy_papdcal_iov.h 879631 2026-09-25 22:24:23Z $
 */

#ifndef _phy_papdcal_iov_t_
#define _phy_papdcal_iov_t_

#include <phy_api.h>

#ifdef PHY_MDPD
/* Maximum number of mDPD calibration power points */
#define MDPD_MAX_CAL_PWR_PT  6
/* Number of active mDPD cal phases:
 *   0 = MDPD_GAINCTRL, 1 = MDPD_RXEQL_PRETRAIN, 2 = MDPD_MAIN_CAL, 3 = MDPD_POST_CAL
 */
#define MDPD_NUM_CAL_PHASES  4

/* Struct for taking int8 numbers for 6 power points */
typedef struct {
	int8 pwrpt[MDPD_MAX_CAL_PWR_PT];
} phy_mdpd_int8_6val_t;

/* Struct for taking int8 numbers for 4 values */
typedef struct {
	int8 val[4];
} phy_mdpd_int8_4val_t;

/* Struct for taking int8 numbers for 3 values */
typedef struct {
	int8 val[3];
} phy_mdpd_int8_3val_t;

/* iovar ids */
#endif /* PHY_MDPD */

enum {
	IOV_PHY_ENABLE_EPA_DPD_2G = 1,
	IOV_PHY_ENABLE_EPA_DPD_5G = 2,
	IOV_PHY_PACALIDX0 = 3,
	IOV_PHY_PACALIDX1 = 4,
	IOV_PHY_PACALIDX = 5,
	IOV_PHY_PAPDBBMULT = 6,
	IOV_PHY_PAPDEXTRAEPSOFFSET = 7,
	IOV_PHY_PAPDTIAGAIN = 8,
	IOV_PAPDCOMP_DISABLE = 9,
	IOV_PAPD_EN_WAR = 10,
	IOV_PHY_SKIPPAPD = 11,
	IOV_PHY_PAPD_ENDEPS = 12,
	IOV_PHY_PAPD_EPSTBL = 13,
	IOV_PHY_PAPD_DUMP = 14,
	IOV_PHY_PAPD_ABORT = 15,
	IOV_PHY_EPACAL2GMASK = 16,
	// IOV_PHY_WFD_LL_ENABLE = 17,
	IOV_PHY_WBPAPD_GCTRL = 18,
	IOV_PHY_WBPAPD_MULTITBL = 19,
	IOV_PHY_WBPAPD_SAMPCAPT = 20,
	IOV_PHY_PEAK_PSD_LIMIT = 21,
	IOV_PHY_WBPAPD_TRAINING_BW = 22,
	IOV_PHY_WBPAPD_BM_PROTECT = 23,
	IOV_PHY_PAPD_320MWAR = 24,
	IOV_PHY_PAPD_REFDB = 25,
	IOV_PHY_PAPD_TARGETSTOPIDX = 26,
	IOV_PHY_PAPD_BUFOFFSET = 27,
	IOV_PHY_PAPD_TARGETPEAKRX = 28,
	IOV_PHY_PAPD_EPSSMOOTHEN = 29,
	IOV_PHY_PAPD_TEMPADJUST = 30,
	IOV_PHY_PAPD_EPSREADJ = 31,
	IOV_PHY_PAPD_EPSSMOOTH_PARAMS = 32,
	IOV_PHY_PAPDEXTRAEPS_CORE = 33,
	IOV_PHY_PAPDEXTRAEPSPA1_CORE = 34,
	IOV_PHY_MDPD_EN = 35,
	IOV_PHY_MDPD_EN_OVRD = 36,
	IOV_PHY_MDPD_NUM_PWRPT = 37,
	IOV_PHY_MDPD_MODE = 38,
	IOV_PHY_MDPD_RXEQLEN = 39,
	IOV_PHY_MDPD_BLFLTMODE = 40,
	IOV_PHY_MDPD_CALIDX = 41,
	IOV_PHY_MDPD_PAMODE_THRES = 42,
	IOV_PHY_MDPD_TIAGAIN = 43,
	IOV_PHY_MDPD_DELTAGAIN = 44,
	IOV_PHY_MDPD_RXEQLNOISE = 45,
	IOV_PHY_MDPD_RXEQLPRETRAIN = 46,
	IOV_PHY_MDPD_POSTCAL = 47,
	IOV_PHY_MDPD_WFMODE = 48,
	IOV_PHY_MDPD_GCTRLIDX = 49,
	IOV_PHY_MDPD_Z2THRESH = 50,
	IOV_PHY_MDPD_Z3THRESH = 51,
	IOV_PHY_MDPD_PRETRAIN_PERPT = 52,
	IOV_PHY_MDPD_PRETRAIN_CALIDX = 53,
	IOV_PHY_MDPD_PRETRAIN_TIAGAIN = 54,
	IOV_PHY_MDPD_PWRBP_CORE = 55,
	IOV_PHY_MDPD_PWRBPIDX = 56,
	IOV_PHY_MDPD_PWRBP_MODE = 57,
	IOV_PHY_MDPD_CALCOREMASK = 58,
	IOV_PHY_MDPD_GCTRLEN_OVRD = 59,
	IOV_PHY_MDPD_TARGETPEAKAMAM = 60,
	IOV_PHY_MDPD_IRQ_EN_OVRD = 61,
	IOV_PHY_MDPD_SKIP_MAINCAL_OVRD = 62,
	IOV_PHY_MDPD_GAIN_DRIFT_OVRD = 63,
	IOV_PHY_MDPD_BASEINDEX_FACTOR = 64,
	IOV_PHY_MDPD_GAINDROOP_DEGREE = 65,
	IOV_PHY_MDPD_GAIN_DRIFT_READJ = 66,
	IOV_PHY_POSTFARROW_SPB = 67,
	IOV_PHY_MDPD_PSTX = 68,
	IOV_PHY_MDPD_ALIGN_RXEQL_FSM = 69,
	IOV_PHY_MDPD_LP_ATTN = 70,
	IOV_PHY_MDPD_DEBOOSTSTART = 71
};

/* register iovar table/handlers */
int phy_papdcal_register_iovt(phy_info_t *pi, wlc_iocv_info_t *ii);

#endif /* _phy_papdcal_iov_t_ */
