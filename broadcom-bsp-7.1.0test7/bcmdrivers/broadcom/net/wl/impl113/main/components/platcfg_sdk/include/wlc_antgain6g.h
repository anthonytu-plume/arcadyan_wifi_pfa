/*
 * 6GHz antenna gain feature interface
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
 */
#ifndef _wlc_antgain6g_h
#define _wlc_antgain6g_h

#include <wlc_types.h>

#ifdef WL_ANTGAIN6G_4X4
#define WL_MAX_ANTS	4u
/* 6GHz directional gain values in qdB */
typedef struct wlc_antgain6g_dir_gain {
	int8    dg1chain;				/* 1-chain dir gain */
	uint8	num_ants;				/* number of antennas */
	int8    dgchains_corr[WL_MAX_ANTS - 1];		/* 2,3,4-chains dir gain */
	int8    dgchains_uncorr[WL_MAX_ANTS - 1];	/* 2,3,4-chains */
} wlc_antgain6g_dir_gain_t;
#else
/* 6GHz directional gain values in qdB */
typedef struct wlc_antgain6g_dir_gain {
	int8	dg1chain;		/* 1-chain dir gain */
	int8	dg2chain_corr;		/* 2-chain dir gain: correlated signals */
	int8	dg2chain_uncorr;	/* 2-chain dir gain: uncorrelate signals */
} wlc_antgain6g_dir_gain_t;
#endif /* WL_ANTGAIN6G_4X4 */

wlc_antgain6g_info_t* wlc_antgain6g_attach(wlc_info_t *wlc);
void wlc_antgain6g_detach(wlc_antgain6g_info_t *antgain6g);
bool wlc_antgain6g_data_loaded(wlc_info_t *wlc);
int wlc_antgain6g_get_dir_gain_qdb(wlc_info_t *wlc, chanspec_t chanspec,
	wlc_antgain6g_dir_gain_t *dg);
#ifdef WL_ANTGAIN6G_ROUTER
int wlc_antgain6g_get_dir_gain_qdb_for_txchain(wlc_info_t *wlc, chanspec_t chanspec,
	bool correlated, uint8 txchains);
#endif /* WL_ANTGAIN6G_ROUTER */
#endif /* _wlc_antgain6g_h */
