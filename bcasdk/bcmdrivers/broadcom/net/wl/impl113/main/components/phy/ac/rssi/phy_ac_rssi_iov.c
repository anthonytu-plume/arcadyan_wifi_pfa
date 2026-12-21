/*
 * ACPHY RSSICompute module implementation - iovar handlers & registration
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
 * $Id: phy_ac_rssi_iov.c 872131 2026-05-08 20:45:21Z $
 */

#include <phy_ac_rssi_iov.h>
#include <phy_ac_rssi.h>
#include <wlc_iocv_reg.h>
#include <phy_ac_info.h>
#include <bcmlimits.h>

/* iovar ids */
enum {
	IOV_PHY_RSSI_CAL_REV = 1,
	IOV_PHY_RSSI_QDB_EN = 2,
	IOV_PHY_RXGAIN_RSSI = 3,
	IOV_PHY_ULOFDMA_STATS = 4,
	IOV_PHY_TRACKED_FREQ = 5,
	IOV_PHY_ULOFDMA_RSSI_CAL_DIS = 6,
	IOV_PHY_SBRSSI_TRIG = 7,
	IOV_PHY_SBRSSI_TH = 8,
	IOV_PHY_SBRSSI_PUNCTSB = 9,
	IOV_PHY_SBRSSI_PUNCTSB_OVRD = 10,
	IOV_PHY_SBRSSI_PERIOD = 11,
	IOV_PHY_SBRSSI_RATIO = 12
};

static const bcm_iovar_t phy_ac_rssi_iovars[] = {
	{"rssi_cal_rev", IOV_PHY_RSSI_CAL_REV,
	(0), 0, IOVT_INT16, 0},
	{"rssi_qdb_en", IOV_PHY_RSSI_QDB_EN,
	(IOVF_SET_UP | IOVF_GET_UP | IOVF_MFG), 0, IOVT_INT16, 0},
	{"rxg_rssi", IOV_PHY_RXGAIN_RSSI, (IOVF_SET_UP | IOVF_GET_UP | IOVF_MFG), 0, IOVT_INT16, 0},
	{"phy_ulofdma_stats", IOV_PHY_ULOFDMA_STATS, (0), 0, IOVT_INT16, 0},
	{"phy_tracked_freq", IOV_PHY_TRACKED_FREQ, (0), 0, IOVT_INT16, 0},
	{"phy_ulofdma_rssi_cal_dis", IOV_PHY_ULOFDMA_RSSI_CAL_DIS, (0), 0, IOVT_INT16, 0},
	{"phy_sbrssi_trig", IOV_PHY_SBRSSI_TRIG, (IOVF_GET_UP), 0, IOVT_BUFFER,
	sizeof(wl_sbrssi_stats_t)},
	{"phy_sbrssi_punc_th", IOV_PHY_SBRSSI_TH, (0), 0, IOVT_INT16, 0},
	{"phy_sbrssi_punctsb", IOV_PHY_SBRSSI_PUNCTSB, (0), 0, IOVT_UINT16, 0},
	{"phy_sbrssi_punctsb_ovrd", IOV_PHY_SBRSSI_PUNCTSB_OVRD, (0), 0, IOVT_INT32, 0},
	{"phy_sbrssi_period", IOV_PHY_SBRSSI_PERIOD, (0), 0, IOVT_UINT16, 0},
	{"phy_sbrssi_ratio", IOV_PHY_SBRSSI_RATIO, (0), 0, IOVT_UINT16, 0},
	{NULL, 0, 0, 0, 0, 0}
};

#include <wlc_patch.h>

static int
phy_ac_rssi_doiovar(void *ctx, uint32 aid,
	void *p, uint plen, void *a, uint alen, uint vsize, struct wlc_if *wlcif)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	int32 int_val = 0;
	int err = BCME_OK;
	int32 *ret_int_ptr = (int32 *)a;
	phy_ac_rssi_info_t *rssii = pi->u.pi_acphy->rssii;
	phy_ac_rssi_data_t *data = phy_ac_rssi_get_data(rssii);
	phy_sbrssi_stats_t *sbrssi_stats = &data->sbrssi_stats;
	if (plen >= (uint)sizeof(int_val))
		bcopy(p, &int_val, sizeof(int_val));

	switch (aid) {
		case IOV_SVAL(IOV_PHY_RSSI_CAL_REV):
			err = phy_ac_rssi_set_cal_rev(rssii, (bool) int_val);
			break;

		case IOV_GVAL(IOV_PHY_RSSI_CAL_REV):
			*ret_int_ptr = data->rssi_cal_rev;
			break;

		case IOV_SVAL(IOV_PHY_RSSI_QDB_EN):
			err = phy_ac_rssi_set_qdb_en(rssii, (bool) int_val);
			break;

		case IOV_GVAL(IOV_PHY_RSSI_QDB_EN):
			*ret_int_ptr = data->rssi_qdB_en;
			break;

		case IOV_SVAL(IOV_PHY_RXGAIN_RSSI):
			err = phy_ac_rssi_set_cal_rxgain(rssii, (bool) int_val);
			break;

		case IOV_GVAL(IOV_PHY_RXGAIN_RSSI):
			*ret_int_ptr = data->rxgaincal_rssical;
			break;

		case IOV_GVAL(IOV_PHY_ULOFDMA_STATS):
			if (alen < sizeof(wl_ulofdma_per_user_rxstats_t)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			bcopy(&data->per_user_stats, a, sizeof(wl_ulofdma_per_user_rxstats_t));
			break;

		case IOV_GVAL(IOV_PHY_TRACKED_FREQ):
			if (alen < sizeof(wl_tracked_freq_offset_t)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			bcopy(&data->tracked_freq_stats, a, sizeof(wl_tracked_freq_offset_t));
			break;

		case IOV_SVAL(IOV_PHY_ULOFDMA_RSSI_CAL_DIS):
			data->per_user_stats.ulofdma_rssi_cal_disable = int_val;
			break;

		case IOV_GVAL(IOV_PHY_ULOFDMA_RSSI_CAL_DIS):
			*ret_int_ptr = data->per_user_stats.ulofdma_rssi_cal_disable;
			break;

		case IOV_SVAL(IOV_PHY_SBRSSI_TRIG):
			err = phy_ac_rssi_subbandintf_enable(pi, (uint8) int_val);
			break;

		case IOV_GVAL(IOV_PHY_SBRSSI_TRIG):
			err = phy_ac_rssi_subbandintf_readback(pi, 1);
			if (err == BCME_OK) {
				*ret_int_ptr = sbrssi_stats->sbrssi_trig_mode;
				bcopy(&data->sbrssi_stats, a, sizeof(wl_sbrssi_stats_t));
			} else {
				*ret_int_ptr = err;
			}
			break;
		case IOV_SVAL(IOV_PHY_SBRSSI_TH):
			sbrssi_stats->sbrssi_th = int_val;
			break;
		case IOV_GVAL(IOV_PHY_SBRSSI_TH):
			*ret_int_ptr = sbrssi_stats->sbrssi_th;
			break;
		case IOV_SVAL(IOV_PHY_SBRSSI_PUNCTSB):
			sbrssi_stats->punct_sb = int_val;
			break;
		case IOV_GVAL(IOV_PHY_SBRSSI_PUNCTSB):
			*ret_int_ptr = sbrssi_stats->punct_sb;
			break;
		case IOV_SVAL(IOV_PHY_SBRSSI_PUNCTSB_OVRD):
			/* -1 turns off the RSSI subchannel puncturing override */
			if (int_val <= BCM_UINT16_MAX || int_val == -1) {
				sbrssi_stats->punct_sb_ovrd = int_val;
			} else {
				err = BCME_RANGE;
			}
			break;
		case IOV_GVAL(IOV_PHY_SBRSSI_PUNCTSB_OVRD):
			*ret_int_ptr = sbrssi_stats->punct_sb_ovrd;
			break;
		case IOV_SVAL(IOV_PHY_SBRSSI_PERIOD):
			sbrssi_stats->sbrssi_update_period = int_val;
			break;
		case IOV_GVAL(IOV_PHY_SBRSSI_PERIOD):
			*ret_int_ptr = sbrssi_stats->sbrssi_update_period;
			break;
		case IOV_SVAL(IOV_PHY_SBRSSI_RATIO):
			sbrssi_stats->sbrssi_ratio = int_val;
			break;
		case IOV_GVAL(IOV_PHY_SBRSSI_RATIO):
			*ret_int_ptr = sbrssi_stats->sbrssi_ratio;
			break;
		default:
			err = BCME_UNSUPPORTED;
			break;
	}

	return err;
}

/* register iovar table to the system */
int
BCMATTACHFN(phy_ac_rssi_register_iovt)(phy_info_t *pi, wlc_iocv_info_t *ii)
{
	wlc_iovt_desc_t iovd;
#if defined(WLC_PATCH_IOCTL)
	wlc_iov_disp_fn_t disp_fn = IOV_PATCH_FN;
	const bcm_iovar_t *patch_table = IOV_PATCH_TBL;
#else
	wlc_iov_disp_fn_t disp_fn = NULL;
	const bcm_iovar_t* patch_table = NULL;
#endif /* WLC_PATCH_IOCTL */

	ASSERT(ii != NULL);

	wlc_iocv_init_iovd(phy_ac_rssi_iovars,
	                   NULL, NULL,
	                   phy_ac_rssi_doiovar, disp_fn, patch_table, pi,
	                   &iovd);

	return wlc_iocv_register_iovt(ii, &iovd);
}
