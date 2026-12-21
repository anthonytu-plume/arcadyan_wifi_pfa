/*
 * RSSICompute module implementation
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
 * $Id: phy_rssi.c 873180 2026-05-27 01:13:47Z $
 */

#include <phy_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <bcmutils.h>
#include <bcmendian.h>
#include <phy_dbg.h>
#include <wlc_phy_shim.h>
#include <phy_mem.h>
#include <phy_rssi_api.h>
#include "phy_type_rssi.h"
#include "phy_rssi_cfg.h"
#include <phy_rssi.h>
#include <phy_ac_info.h>
#include "phy_ac_pllconfig_20712.h"
#include "phy_ac_pllconfig_20718.h"
#include <bcmdevs.h>

#if defined(BCMDBG)
/* Prototype for toolchains / trees where wlc_phy_shim.h omits this decl. */
extern char *wlapi_get_dump_args(wlc_phy_shim_info_t *physhim);
#endif

/* rssi moving average window */
typedef struct {
	uint16  win_sz;
	int8  *rssi0_buffer;
	int8  *rssi1_buffer;
	int8  rssi0_avg;
	int8  rssi1_avg;
	int8  rssi0_index;
	int8  rssi1_index;
/* leave these arrays here at the end */
	int8 rssi0[RSSI_MA_WIN_SZ];
	int8 rssi1[RSSI_MA_WIN_SZ];
} phy_rssi_ma_t;

/* module private states */
struct phy_rssi_info {
	phy_info_t 		*pi;
	phy_type_rssi_fns_t 	*fns;
	phy_rssi_ma_t 		*ma;
	bool 			do_ma;
};

/* module private states memory layout */
typedef struct {
	phy_rssi_info_t info;
	phy_type_rssi_fns_t fns;
/* could postpone the ma allocation until it is enabled... */
	phy_rssi_ma_t ma;
/* add other variable size variables here at the end */
} phy_rssi_mem_t;

/* local function declaration */
static void phy_rssi_do_ma(phy_rssi_info_t *info, wlc_d11rxhdr_t *wrxh);
#if defined(BCMDBG)
static int phy_rssi_dump(void *ctx, struct bcmstrbuf *b);
static int phy_poll_rssi(void *ctx, struct bcmstrbuf *b);
#endif

/* attach/detach */
phy_rssi_info_t *
BCMATTACHFN(phy_rssi_attach)(phy_info_t *pi)
{
	phy_rssi_info_t *info;
	phy_rssi_ma_t *ma;

	PHY_TRACE(("%s\n", __FUNCTION__));

	/* allocate attach info storage */
	if ((info = phy_malloc(pi, sizeof(phy_rssi_mem_t))) == NULL) {
		PHY_ERROR(("%s: phy_malloc failed\n", __FUNCTION__));
		goto fail;
	}
	info->pi = pi;
	info->fns = &((phy_rssi_mem_t *)info)->fns;

	/* init moving average window */
	ma = &((phy_rssi_mem_t *)info)->ma;
	ma->win_sz = RSSI_MA_WIN_SZ;
	ma->rssi0_buffer = ma->rssi0;
	ma->rssi1_buffer = ma->rssi1;
	info->ma = ma;

#if defined(BCMDBG)
	/* register dump callback */
	phy_dbg_add_dump_fns(pi, "phyrssi", phy_rssi_dump, NULL, info);
	phy_dbg_add_dump_fns(pi, "pollrssi", phy_poll_rssi, NULL, info);
#endif

	return info;

	/* error */
fail:
	phy_rssi_detach(info);
	return NULL;
}

void
BCMATTACHFN(phy_rssi_detach)(phy_rssi_info_t *info)
{
	phy_info_t *pi;

	PHY_TRACE(("%s\n", __FUNCTION__));

	if (info == NULL) {
		PHY_INFORM(("%s: null rssi module\n", __FUNCTION__));
		return;
	}

	pi = info->pi;

	phy_mfree(pi, info, sizeof(phy_rssi_mem_t));
}

/* register phy type specific implementations */
int
BCMATTACHFN(phy_rssi_register_impl)(phy_rssi_info_t *ri, phy_type_rssi_fns_t *fns)
{
	PHY_TRACE(("%s\n", __FUNCTION__));

	*ri->fns = *fns;
	return BCME_OK;
}

void
BCMATTACHFN(phy_rssi_unregister_impl)(phy_rssi_info_t *ri)
{
	PHY_TRACE(("%s\n", __FUNCTION__));
}

/* enable moving average */
int
BCMATTACHFN(phy_rssi_enable_ma)(phy_rssi_info_t *ri, bool enab)
{
	PHY_TRACE(("%s: enab %d\n", __FUNCTION__, enab));

	ri->do_ma = enab;
	return BCME_OK;
}

void phy_ac_align_sniffer_compute_offset(phy_info_t *pi, d11rxhdr_t *rxh)
{
	uint32 total;
	bool   pos_freq, is_div4_channel;
	int32 pll_wild_base_offset = 0;
	int32 tracked_freq_offsetHz;
	uint16 fc;

	if (pi->u.pi_acphy->sniffer_aligner.enabled &&
		pi->u.pi_acphy->sniffer_aligner.active) {
		//printf("\nSniffer Aligner matched packets \n");

		total = PRXS_TRACKED_FREQ(pi->sh->corerev, rxh);
		pos_freq = TRUE;
		if (total > (1 << 20)) {
			total = (1 << 21) - total;
			pos_freq = FALSE;
		}

		tracked_freq_offsetHz = ((int32) total * 4883) >> 13;

		if (ACMAJORREV_133_139(pi->pubpi->phy_rev)) {
			fc = wf_channel2mhz(CHSPEC_CHANNEL(pi->radio_chanspec),
					CHSPEC_IS2G(pi->radio_chanspec) ? WF_CHAN_FACTOR_2_4_G
					: CHSPEC_IS5G(pi->radio_chanspec) ? WF_CHAN_FACTOR_5_G
					: WF_CHAN_FACTOR_6_G);
			if (ACMAJORREV_133(pi->pubpi->phy_rev)) {
				is_div4_channel = wlc_phy_radio20712_pll_div4(pi, fc);
			} else { /* ACMAJORREV_139 */
				is_div4_channel = wlc_phy_radio20718_pll_div4(pi, fc);
			}
			if (is_div4_channel) {
				pll_wild_base_offset = (int32)(total * 5208) / 1000000;
			} else if ((fc > 2000) && (fc <= 3000)) {
				pll_wild_base_offset = (int32)(total * 6510) / 500000;
			} else if ((fc > 3000) && (fc <= 5905)) {
				pll_wild_base_offset = (int32)(total * 5959) / 1000000;
			} else if ((fc > 5905) && (fc <= 9000)) {
				pll_wild_base_offset = (int32)(total * 4883) / 1000000;
			}
		} else {
			pll_wild_base_offset = 0;
		}
		if (!pos_freq) {
			pll_wild_base_offset = -pll_wild_base_offset;
			tracked_freq_offsetHz = -tracked_freq_offsetHz;
		}
		/* printf("\nTotal = %d, Hz= %d, wildbase_oofset = %d \n",total,
				tracked_freq_offsetHz, pll_wild_base_offset);
		*/
		pi->u.pi_acphy->sniffer_aligner.wild_base_offset = pll_wild_base_offset;
		pi->u.pi_acphy->sniffer_aligner.active = FALSE;
	}
}

/* compute RSSI based on rxh and other info, save result in wrxh */
int8 BCMFASTPATH
_phy_rssi_compute_rssi(phy_info_t *pi, wlc_d11rxhdr_t *wrxh, d11rxhdr_t *rxh)
{
	uint8 core;
	phy_rssi_info_t *info = pi->rssii;
	phy_type_rssi_fns_t *fns = info->fns;

	PHY_TRACE(("%s\n", __FUNCTION__));

	if (ISSIM_ENAB(pi->sh->sih)) {
		goto end;
	}

	/* non-last MPDU in AMSDU. No valid phy status. */
	if (!D11PHYRXSTS_GE129_IS_VALID(wrxh, rxh, pi->sh->corerev)) {
		/* RSSI is loaded into AvbRxTimeL[15:8] */
		wrxh->rssi = rxh->ge129.AvbRxTimeL >> 8;
		wrxh->rssi_qdb = 0;
		FOREACH_CORE(pi, core) {
			wrxh->rxpwr[core] = wrxh->rssi;
		}
		return wrxh->rssi;
	}

	/* redirect the request to PHY type specific implementation */
	ASSERT(fns->compute != NULL);
	(fns->compute)(fns->ctx, wrxh, rxh);

	if (fns->ulofdma_per_user_rxstats != NULL)
		(fns->ulofdma_per_user_rxstats)(fns->ctx, wrxh, rxh);

	if (fns->tracked_freq_offset != NULL)
		(fns->tracked_freq_offset)(fns->ctx, rxh);

	/* getting moving average of rssi values */
	if (info->do_ma)
		phy_rssi_do_ma(info, wrxh);

	return wrxh->rssi;

	/* abnormal exit path */
end:
	wrxh->rssi = WLC_RSSI_INVALID;
	wrxh->rssi_qdb = 0;

	return WLC_RSSI_INVALID;
}

int8
phy_rssi_get_rssi(phy_info_t *pi, const uint8 core)
{
	phy_rssi_info_t *info = pi->rssii;
	phy_type_rssi_fns_t *fns = info->fns;
	int8 rssi = 0x80;
	if (fns->get_rssi != NULL) {
		rssi = (fns->get_rssi)(fns->ctx, core);
	}
	return rssi;
}

static void
phy_rssi_do_ma(phy_rssi_info_t *info, wlc_d11rxhdr_t *wrxh)
{
	phy_rssi_ma_t *ma = info->ma;
	int16 sz = (int16)ma->win_sz;
	int16 rssi0_avg, rssi1_avg;
	int16 ctr;

	PHY_TRACE(("%s\n", __FUNCTION__));

	/* Compute RSSI for 16 samples per core */
	ma->rssi0_buffer[ma->rssi0_index] = (int8)wrxh->rxpwr[0];
	ma->rssi1_buffer[ma->rssi1_index] = (int8)wrxh->rxpwr[1];
	ma->rssi0_index++;
	ma->rssi1_index++;
	/* average over 16 values/packets */
	ma->rssi1_index %= sz;
	ma->rssi0_index %= sz;
	rssi0_avg = 0;
	rssi1_avg = 0;
	for (ctr = 0; ctr < sz; ctr++) {
		rssi0_avg += ma->rssi0_buffer[ctr];
		rssi1_avg += ma->rssi1_buffer[ctr];
	}
	rssi0_avg /= sz;
	rssi1_avg /= sz;
	ma->rssi0_avg = (int8) rssi0_avg;
	ma->rssi1_avg = (int8) rssi1_avg;
}

/* compare rssi at antenna */
uint8
phy_rssi_compare_ant(phy_rssi_info_t *ri)
{
	phy_rssi_ma_t *ma = ri->ma;
	int8 rssi1, rssi0;
	uint8 chainmap;

	PHY_TRACE(("%s\n", __FUNCTION__));

	rssi1 = ma->rssi1_avg;
	rssi0 = ma->rssi0_avg;

	if (rssi1 >= rssi0) {
		chainmap = 2;
	} else {
		chainmap = 1;
	}

	return chainmap;
}

/* init gain err table */
void
phy_rssi_init_gain_err(phy_rssi_info_t *ri)
{
	phy_type_rssi_fns_t *fns = ri->fns;

	PHY_TRACE(("%s\n", __FUNCTION__));

	if (fns->init_gain_err == NULL)
		return;

	(fns->init_gain_err)(fns->ctx);
}

/* This function returns shared_ant info.
 * boardflags2 denote which core is shared [core0/1]
 */
int
wlc_phy_sharedant_acphy(phy_info_t *pi)
{
	if (PHYCORENUM(pi->pubpi->phy_corenum) > 1 &&
		(BOARDFLAGS(GENERIC_PHY_INFO(pi)->boardflags2) & BFL2_BT_SHARE_ANT0) == 0) {
			return PHY_CORE_1;
	}
	return PHY_CORE_0;
}

#if defined(BCMDBG)
static int
phy_rssi_dump(void *ctx, struct bcmstrbuf *b)
{
	phy_rssi_info_t *info = (phy_rssi_info_t *)ctx;
	phy_type_rssi_fns_t *fns = info->fns;

	if (info->ma != NULL) {
		phy_rssi_ma_t *ma = info->ma;
		uint i;

		bcm_bprintf(b, "average: %u\n", info->do_ma);
		bcm_bprintf(b, "win_sz: %u\n", ma->win_sz);
		bcm_bprintf(b, "rssi0_avg: %d rssi1_avg: %d\n", ma->rssi0_avg, ma->rssi1_avg);
		bcm_bprintf(b, "rssi0_index: %d rssi1_index: %d\n",
		            ma->rssi0_index, ma->rssi1_index);
		bcm_bprintf(b, "rssi0:");
		for (i = 0; i < ARRAYSIZE(ma->rssi0); i ++)
			bcm_bprintf(b, " %d", ma->rssi0[i]);
		bcm_bprintf(b, "\n");
		bcm_bprintf(b, "rssi1:");
		for (i = 0; i < ARRAYSIZE(ma->rssi1); i ++)
			bcm_bprintf(b, " %d", ma->rssi1[i]);
		bcm_bprintf(b, "\n");
	}

	if (fns->dump == NULL)
		return BCME_UNSUPPORTED;

	return (fns->dump)(fns->ctx, b);
}

static int
phy_poll_rssi(void *ctx, struct bcmstrbuf *b)
{
	phy_rssi_info_t *info = (phy_rssi_info_t *)ctx;
	phy_type_rssi_fns_t *fns = info->fns;
	phy_info_t *pi = info->pi;
	uint n_avg = 1;
	char *args;

	if (fns->poll_rssi == NULL)
		return BCME_UNSUPPORTED;

	args = wlapi_get_dump_args(pi->sh->physhim);
	if (args != NULL && args[0] != '\0') {
		n_avg = (uint)bcm_strtoul(args, NULL, 0);
		if (n_avg == 0)
			n_avg = 1;
		else if (n_avg > 1024)
			n_avg = 1024;
	}

	return (fns->poll_rssi)(fns->ctx, b, n_avg);
}
#endif

#if defined(WLTEST)
void
wlc_phy_pkteng_rxstats_update(phy_info_t *pi, uint8 statidx)
{
	phy_type_rssi_fns_t *fns = pi->rssii->fns;

	PHY_TRACE(("%s\n", __FUNCTION__));

	if (fns->update_pkteng_rxstats != NULL) {
		(fns->update_pkteng_rxstats)(fns->ctx, statidx);
	} else {
		PHY_INFORM(("%s: No phy specific function\n", __FUNCTION__));
	}
}

int
wlc_phy_pkteng_stats_get(phy_rssi_info_t *rssii, void *a, int alen, int8 *gain_correct)
{
	phy_type_rssi_fns_t *fns = rssii->fns;
	phy_info_t *pi = rssii->pi;
	wl_pkteng_stats_t stats;
	uint16 hi, lo;

	if (!pi->sh->up) {
		return BCME_NOTUP;
	}

	PHY_INFORM(("Pkteng Stats Called\n"));

	bzero(&stats, sizeof(stats));

	/* Read with guard against carry */
	do {
		hi = wlapi_bmac_read_shm(pi->sh->physhim, M_MFGTEST_FRMCNT_HI(pi));
		lo = wlapi_bmac_read_shm(pi->sh->physhim, M_MFGTEST_FRMCNT_LO(pi));
	} while (hi != wlapi_bmac_read_shm(pi->sh->physhim, M_MFGTEST_FRMCNT_HI(pi)));

	stats.lostfrmcnt = (hi << 16) | lo;

	if (fns->get_pkteng_stats != NULL) {
		return (fns->get_pkteng_stats)(fns->ctx, a, alen, stats, gain_correct);
	} else {
		PHY_INFORM(("%s: No phy specific function\n", __FUNCTION__));
		return BCME_UNSUPPORTED;
	}
}
#endif

int
phy_rssi_set_gain_delta_2g(phy_rssi_info_t *rssii, uint32 aid, int8 *deltaValues)
{
	phy_type_rssi_fns_t *fns = rssii->fns;
	PHY_TRACE(("%s\n", __FUNCTION__));

	if (fns->set_gain_delta_2g != NULL) {
		return (fns->set_gain_delta_2g)(fns->ctx, aid, deltaValues);
	} else {
		PHY_INFORM(("%s: No phy specific function\n", __FUNCTION__));
		return BCME_UNSUPPORTED;
	}
}

int
phy_rssi_get_gain_delta_2g(phy_rssi_info_t *rssii, uint32 aid, int8 *deltaValues)
{
	phy_type_rssi_fns_t *fns = rssii->fns;
	PHY_TRACE(("%s\n", __FUNCTION__));

	if (fns->get_gain_delta_2g != NULL) {
		return (fns->get_gain_delta_2g)(fns->ctx, aid, deltaValues);
	} else {
		PHY_INFORM(("%s: No phy specific function\n", __FUNCTION__));
		return BCME_UNSUPPORTED;
	}
}

int
phy_rssi_set_gain_delta_5g(phy_rssi_info_t *rssii, uint32 aid, int8 *deltaValues)
{
	phy_type_rssi_fns_t *fns = rssii->fns;
	PHY_TRACE(("%s\n", __FUNCTION__));

	if (fns->set_gain_delta_5g != NULL) {
		return (fns->set_gain_delta_5g)(fns->ctx, aid, deltaValues);
	} else {
		PHY_INFORM(("%s: No phy specific function\n", __FUNCTION__));
		return BCME_UNSUPPORTED;
	}
}

int
phy_rssi_get_gain_delta_5g(phy_rssi_info_t *rssii, uint32 aid, int8 *deltaValues)
{
	phy_type_rssi_fns_t *fns = rssii->fns;
	PHY_TRACE(("%s\n", __FUNCTION__));

	if (fns->get_gain_delta_5g != NULL) {
		return (fns->get_gain_delta_5g)(fns->ctx, aid, deltaValues);
	} else {
		PHY_INFORM(("%s: No phy specific function\n", __FUNCTION__));
		return BCME_UNSUPPORTED;
	}
}

int
phy_rssi_set_gain_delta_2gb(phy_rssi_info_t *rssii, uint32 aid, int8 *deltaValues)
{
	phy_type_rssi_fns_t *fns = rssii->fns;
	PHY_TRACE(("%s\n", __FUNCTION__));

	if (fns->set_gain_delta_2gb != NULL) {
		return (fns->set_gain_delta_2gb)(fns->ctx, aid, deltaValues);
	} else {
		PHY_INFORM(("%s: No phy specific function\n", __FUNCTION__));
		return BCME_UNSUPPORTED;
	}
}

int
phy_rssi_get_gain_delta_2gb(phy_rssi_info_t *rssii, uint32 aid, int8 *deltaValues)
{
	phy_type_rssi_fns_t *fns = rssii->fns;
	PHY_TRACE(("%s\n", __FUNCTION__));

	if (fns->get_gain_delta_2gb != NULL) {
		return (fns->get_gain_delta_2gb)(fns->ctx, aid, deltaValues);
	} else {
		PHY_INFORM(("%s: No phy specific function\n", __FUNCTION__));
		return BCME_UNSUPPORTED;
	}
}

int
phy_rssi_set_cal_freq_2g(phy_rssi_info_t *rssii, int8 *nvramValues)
{
	phy_type_rssi_fns_t *fns = rssii->fns;
	PHY_TRACE(("%s\n", __FUNCTION__));

	if (fns->set_cal_freq_2g != NULL) {
		return (fns->set_cal_freq_2g)(fns->ctx, nvramValues);
	} else {
		PHY_INFORM(("%s: No phy specific function\n", __FUNCTION__));
		return BCME_UNSUPPORTED;
	}
}

int
phy_rssi_get_cal_freq_2g(phy_rssi_info_t *rssii, int8 *nvramValues)
{
	phy_type_rssi_fns_t *fns = rssii->fns;
	PHY_TRACE(("%s\n", __FUNCTION__));

	if (fns->get_cal_freq_2g != NULL) {
		return (fns->get_cal_freq_2g)(fns->ctx, nvramValues);
	} else {
		PHY_INFORM(("%s: No phy specific function\n", __FUNCTION__));
		return BCME_UNSUPPORTED;
	}
}
