/**
 * @File
 * @brief
 * TxBF/Sounding stall detection health check module.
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
 * $Id: wlc_hc_sounding.c 879349 2026-09-21 08:19:32Z $
 */

#include <wlc_cfg.h>
#include <bcmendian.h>
#include <wlioctl.h>
#include <bcmevent.h>
#include <wlc.h>
#include <wlc_dbg.h>
#include <wl_export.h>
#include <wlc_ap.h>
#include <wlc_bmac.h>
#include <wlc_hc_sounding.h>
#include <wlc_txcfg.h>
#include <wlc_txbf.h>

#if defined(HEALTH_CHECK) && !defined(HEALTH_CHECK_DISABLED)
#if defined(WL_BEAMFORMING) && defined(WL_HC_SOUNDING)

/* Health-Check module's heartbeat (1,000 ms) running on top of wlc_watchdog() */
#define HEALTHCHECK_HB_MS 1000

static int
wlc_sounding_health_check(wlc_info_t *wlc, wl_hc_sounding_log_t *ptxstall_log);

static int
wlc_hc_sounding_cb(uint8 *buffer, uint16 length, void *context,	int16 *bytes_written, uint8 *unit);

static int
wlc_hc_sounding_event_mask(void *context, bool get, uint32 *evt_bits);

/** Allocate, init and return the wlc_sounding_info */
wlc_sounding_info_t *
BCMATTACHFN(wlc_sounding_attach)(wlc_info_t *wlc)
{
	osl_t *osh = wlc->osh;
	wlc_sounding_info_t *sounding;
	wlc_sounding_counters_t *counters;

	/* alloc parent sounding structure */
	sounding = (wlc_sounding_info_t *)MALLOCZ(osh, sizeof(*sounding));

	if (sounding == NULL) {
		WL_ERROR(("[%s] Fail to alloc sounding_info\n", __FUNCTION__));
		return NULL;
	}

	counters = (wlc_sounding_counters_t *)MALLOCZ(osh, sizeof(*counters));
	if (counters == NULL) {
		goto fail;
	}
	sounding->counters = counters;
	sounding->wlc = wlc;

	/* Initialize default parameters */
	sounding->stall_threshold_consecutive = WLC_SOUNDING_THRESHOLD;
	sounding->stall_threshold_total = WLC_SOUNDING_THRESHOLD_TOTAL;

	sounding->flags = WLC_SOUNDING_FLAGS_CFG_DEFAULTS;

	sounding->enabled = (uint8) (sounding->flags & WLC_SOUNDING_FLAGS_CFG_ENABLE_MASK);
	sounding->trap_dump = (uint8) (sounding->flags & WLC_SOUNDING_FLAGS_CFG_TRAP_MASK);

	if (!wlc_hchk_module_register(wlc,
		wlc_hc_sounding_cb, wlc_hc_sounding_event_mask, wlc,
		WL_HC_DD_SOUNDING, sizeof(wl_hc_sounding_info_t))) {
			goto fail;
	}

	sounding->event_mask = 1; /* There is single global event as of now. */

	return sounding;

fail:
	if (counters) {
		MFREE(osh, counters, sizeof(*counters));
	}

	if (sounding) {
		sounding->counters = NULL;
		MFREE(osh, sounding, sizeof(*sounding));
	}
	return NULL;
}

/**
 * Detach the sounding as module.
 */
void
BCMATTACHFN(wlc_sounding_detach)(wlc_sounding_info_t *sounding_info)
{
	wlc_info_t *wlc;
	osl_t *osh;

	if (sounding_info == NULL) {
		return;
	}

	wlc = sounding_info->wlc;
	osh = wlc->osh;
	if (sounding_info->counters) {
		MFREE(osh, sounding_info->counters, sizeof(*sounding_info->counters));
		sounding_info->counters = NULL;
	}

	MFREE(osh, sounding_info, sizeof(*sounding_info));
	wlc->sounding = NULL;
}

/** Reset counters */
int
wlc_hc_sounding_reset_cntrs(wlc_info_t *wlc)
{
	wlc_sounding_info_t *sounding;
	wlc_sounding_counters_t *counters;

	ASSERT(wlc);

	sounding = wlc->sounding;

	if ((sounding == NULL) || (sounding->counters == NULL)) {
		return BCME_NOTREADY;
	}

	counters = sounding->counters;
	bzero(counters, sizeof(*counters));

	return BCME_OK;
}

/** Set dump_cleared flag */
void
wlc_hc_sounding_set_dumpclear(wlc_info_t *wlc)
{
	wlc_sounding_info_t *sounding;

	ASSERT(wlc);

	sounding = wlc->sounding;

	if ((sounding == NULL) || (sounding->counters == NULL)) {
		return;
	}

	sounding->counters->dump_cleared = TRUE;
}

/**
 * 1. TxBF has been requested and beamformed packets have been sent out (i.e., bfm cnt is increased)
 * 2. But no sounding (NDPA/NDP) frames were sent out.
 */
static uint
wlc_hc_sounding_upd_stats(wlc_sounding_info_t *sounding)
{
	wlc_info_t *wlc = sounding->wlc;
	wlc_txbf_info_t *txbf = wlc->txbf;
	wlc_sounding_counters_t *counters = sounding->counters;
	wlc_sounding_d11_counters_t *prev_d11_cnts = &counters->d11_cnts;
	uint16 prev_imp_used_tot = counters->imp_used_tot;
	uint16 prev_imp_low_tot = counters->imp_low_tot;
	wlc_sounding_d11_counters_t d11_cnts = {0};
	uint err_no = 0; /* # of erros, if any */

	if (!wlc->clk)
		return err_no;

	if (counters->dump_cleared) {
		counters->dump_cleared = FALSE;
		memset(prev_d11_cnts, 0, sizeof(*prev_d11_cnts));
		return err_no;
	}

	if (sounding->flags & WLC_SOUNDING_FLAGS_DBG_TRACE_MASK) {
		WL_ERROR(("[%s] Pre stats: txndpa = %d, txndp = %d, txbfpoll = %d, "
			"rxsfucast = %d, txbfm = %d, exprxsf = %d, imp_used_tot = %d, "
			"imp_low_tot = %d\n",
			__FUNCTION__,
			prev_d11_cnts->txndpa, prev_d11_cnts->txndp, prev_d11_cnts->txbfpoll,
			prev_d11_cnts->rxsfucast, prev_d11_cnts->txbfm, prev_d11_cnts->exprxsf,
			prev_imp_used_tot, prev_imp_low_tot));
	}

	d11_cnts.txndpa = wlc_read_shm(wlc, M_TXNDPA_CNT(wlc)),
	d11_cnts.txndp = wlc_read_shm(wlc, M_TXNDP_CNT(wlc)),
	d11_cnts.txbfpoll = wlc_read_shm(wlc, M_TXBFPOLL_CNT(wlc));
	d11_cnts.txbfm = wlc_read_shm(wlc, M_TXBFM_CNT(wlc));
	d11_cnts.rxsfucast = wlc_read_shm(wlc, M_RXSFUCAST_CNT(wlc));
	d11_cnts.exprxsf = wlc_read_shm(wlc, M_NDPAUSR_CNT(wlc));
	counters->imp_used_tot = wlc_txbf_get_imp_used_tot(txbf);
	counters->imp_low_tot = wlc_txbf_get_imp_low_tot(txbf);

	if (sounding->flags & WLC_SOUNDING_FLAGS_DBG_TRACE_MASK) {
		WL_ERROR(("[%s] New stats: txndpa = %d, txndp = %d, txbfpoll = %d, "
				"rxsfucast = %d, txbfm = %d, exprxsf = %d, imp_used_tot = %d, "
				"imp_low_tot = %d\n",
				__FUNCTION__,
				d11_cnts.txndpa, d11_cnts.txndp, d11_cnts.txbfpoll,
				d11_cnts.rxsfucast, d11_cnts.txbfm, d11_cnts.exprxsf,
				counters->imp_used_tot, counters->imp_low_tot));
	}

	/* Reset stall consecutive counter first, if increased (i.e. different from previous) */
	if ((prev_d11_cnts->txndpa != d11_cnts.txndpa) ||
		(prev_imp_used_tot != counters->imp_used_tot) ||
		(prev_imp_low_tot != counters->imp_low_tot)) {
		counters->snd_stall_consecutive = 0;
	}

	/* Update sounding stall (consecutive & total) counters in case detected */
	if (((prev_d11_cnts->txbfm != d11_cnts.txbfm) &&
		(prev_d11_cnts->txndpa == d11_cnts.txndpa)) &&
		(prev_imp_used_tot == counters->imp_used_tot) &&
		(prev_imp_low_tot == counters->imp_low_tot)) {
		counters->snd_stall_consecutive++;
		counters->snd_stall_total++;
		err_no++;

		/* Skip error message if consecutive stall counter == 1 */
		if (counters->snd_stall_consecutive > WLC_SOUNDING_MIN_STALL_CNT) {
			WL_ERROR(("[SND] stall detected:"
				"txndpa(%d)(rsn %x %x %x %x), txbfm(%d -> %d),"
				"imp_used(%d -> %d),"
				"imp_low(%d -> %d),"
				"consecutive stall = %d, total stall = %d\n",
				d11_cnts.txndpa,
				wlc_read_shm(wlc, M_NONDPA_RSN0_CNT(wlc)),
				wlc_read_shm(wlc, M_NONDPA_RSN1_CNT(wlc)),
				wlc_read_shm(wlc, M_NONDPA_RSN2_CNT(wlc)),
				wlc_read_shm(wlc, M_NONDPA_RSN3_CNT(wlc)),
				prev_d11_cnts->txbfm, d11_cnts.txbfm,
				prev_imp_used_tot, counters->imp_used_tot,
				prev_imp_low_tot, counters->imp_low_tot,
				counters->snd_stall_consecutive, counters->snd_stall_total));
			/* temp for debug */
			if (MLO_ENAB(wlc->pub)) {
				uint16 agg_icf, trg_icf, snd_icf;

				agg_icf = wlc_read_shm(wlc, M_AICF_CNT(wlc));
				trg_icf = wlc_read_shm(wlc, M_TICF_CNT(wlc));
				snd_icf = wlc_read_shm(wlc, M_SICF_CNT(wlc));

				if (D11REV_GE(wlc->pub->corerev, 141)) {
					WL_ERROR(("wl%d: %x %x %x %x %x\n",
						wlc->pub->unit,
						wlc_read_shmx(wlc, MX_SNDREQ_NDPASEQ(wlc)),
						wlc_read_shmx(wlc, MX_MUSNDRSP_CNT(wlc)),
						wlc_read_shmx(wlc, MX_MUSNDSUPR_CNT(wlc)),
						wlc_read_shm(wlc, M_TXMURTS_CNT(wlc)),
						wlc_read_shm(wlc, M_MURTS_CTSRXCNT(wlc))));
				} else {
					WL_ERROR(("wl%d: %x %x %x %x %x\n",
						wlc->pub->unit,
						wlc_read_shmx(wlc, MX_SNDREQ_NDPASEQ(wlc)),
						wlc_read_shmx(wlc, MX_MUSNDRSP_CNT(wlc)),
						wlc_read_shmx(wlc, MX_MUSNDSUPR_CNT(wlc)),
						wlc_read_shm(wlc, M_TXMURTS_CNT(wlc)),
						wlc_read_shm(wlc, M_MURTS_CTSRXCNT(wlc))));
				}
				WL_ERROR(("ICF fail/tx: DL=%u/%u TRG=%u/%u SND=%u/%u "
					"retx lmt: DL=%u, TRG=%u SND=%u\n",
					wlc_read_shm(wlc, M_MLO_AICFRRSP_CNT(wlc)), agg_icf,
					wlc_read_shm(wlc, M_MLO_TICFRRSP_CNT(wlc)), trg_icf,
					wlc_read_shm(wlc, M_MLO_SICFRRSP_CNT(wlc)), snd_icf,
					wlc_read_shm(wlc, M_MLO_AICFRETX_LMTCNT(wlc)),
					wlc_read_shm(wlc, M_MLO_TICFRETX_LMTCNT(wlc)),
					wlc_read_shm(wlc, M_MLO_SICFRETX_LMTCNT(wlc))));
			}
		}
	}

	memcpy(prev_d11_cnts, &d11_cnts, sizeof(d11_cnts));

	return err_no;
}

/** Checking if the scheduled sounding period is valid for health-check or not
 * Return FALSE if dsiabled OR period is too long (>= HC HB 1000 ms) when scheduled
 * Return TRUE, otherwise.
*/
static bool
wlc_hc_sounding_check_period(wlc_txbf_info_t *txbf, wlc_sounding_info_t *sounding)
{
	uint16 sounding_period;

	/* For MU, disabled when set to either 0x0 or 0xffff
	*  Sounding period validity check: [1:65534] ms / 1 ms unit
	*/
	sounding_period = wlc_txbf_get_mu_sounding_period(txbf);
	if (((sounding_period == 0) || (sounding_period == 0xffff)) ||
		(sounding_period >= HEALTHCHECK_HB_MS)) {
		if (sounding->flags & WLC_SOUNDING_FLAGS_DBG_TRACE_MASK) {
			WL_ERROR(("[%s] MU - Skip HC: sounding_period = %d (ms)\n",
					__FUNCTION__, sounding_period));
		}
		return FALSE;
	}

	/* For SU, disabled only when set to 0xffff(BF_SOUND_PERIOD_DISABLED)
	*  Sounding period validity check: [5:1024] ms / 32 us unit
	*/
	sounding_period = wlc_txbf_get_sounding_period(txbf);
	if ((sounding_period == BF_SOUND_PERIOD_DISABLED) ||
		(sounding_period >= HEALTHCHECK_HB_MS)) {
		if (sounding->flags & WLC_SOUNDING_FLAGS_DBG_TRACE_MASK) {
			WL_ERROR(("[%s] SU - Skip HC: sounding_period = %d (ms)\n",
					__FUNCTION__, sounding_period));
		}
		return FALSE;
	}

	return TRUE;
}

static void
wlc_hc_sounding_check_murts(wlc_sounding_info_t *sounding)
{
	wlc_info_t *wlc = sounding->wlc;
	wlc_sounding_counters_t *counters = sounding->counters;
	uint16 agg_icf, trg_icf, snd_icf;
	uint16 agg_icr, trg_icr, snd_icr;
	uint16 tx, succ, fail;
	uint8 fail_pcnt;

	agg_icf = wlc_read_shm(wlc, M_AICF_CNT(wlc));
	trg_icf = wlc_read_shm(wlc, M_TICF_CNT(wlc));
	snd_icf = wlc_read_shm(wlc, M_SICF_CNT(wlc));
	agg_icr = wlc_read_shm(wlc, M_AICR_CNT(wlc));
	trg_icr = wlc_read_shm(wlc, M_TICR_CNT(wlc));
	snd_icr = wlc_read_shm(wlc, M_SICR_CNT(wlc));

	// Check for MURTS data stall if counters changed
	tx =  agg_icf;
	succ = agg_icr;
	fail = wlc_read_shm(wlc, M_MLO_AICFRRSP_CNT(wlc));
	if (tx &&
		(agg_icf != counters->hc_cnts.agg_icf) &&
		(tx != counters->hc_cnts.data_stall_tx) &&
		(fail != counters->hc_cnts.data_stall_fail)) {
		fail_pcnt = 100 - PERCENT_CLIP(tx, succ);
		if (fail_pcnt > 90) {
			WL_ERROR(("%s: Data %u/%u(%u%%)\n", __FUNCTION__,
				tx, fail, fail_pcnt));
		}
	}
	// Save current data stall cnts
	counters->hc_cnts.agg_icf = agg_icf;
	counters->hc_cnts.data_stall_tx = tx;
	counters->hc_cnts.data_stall_fail = fail;

	// Check for MURTS trigger stall if counters changed
	tx = trg_icf;
	succ = trg_icr;
	fail = wlc_read_shm(wlc, M_MLO_TICFRRSP_CNT(wlc));
	if (tx &&
		(trg_icf != counters->hc_cnts.trg_icf) &&
		(tx != counters->hc_cnts.trg_stall_tx) &&
		(fail != counters->hc_cnts.trg_stall_fail)) {
		fail_pcnt = 100 - PERCENT_CLIP(tx, succ);
		if (fail_pcnt > 90) {
			WL_ERROR(("%s: Trigger %u/%u(%u%%)\n", __FUNCTION__,
				tx, fail, fail_pcnt));
		}
	}
	// Save current trigger stall cnts
	counters->hc_cnts.trg_icf = trg_icf;
	counters->hc_cnts.trg_stall_tx = tx;
	counters->hc_cnts.trg_stall_fail = fail;

	// Check for MURTS sounding stall if counters changed
	tx = snd_icf;
	succ = snd_icr;
	fail = wlc_read_shm(wlc, M_MLO_SICFRRSP_CNT(wlc));
	if (tx &&
		(snd_icf != counters->hc_cnts.snd_icf) &&
		(tx != counters->hc_cnts.snd_stall_tx) &&
		(fail != counters->hc_cnts.snd_stall_fail)) {
		fail_pcnt = 100 - PERCENT_CLIP(tx, succ);
		if (fail_pcnt > 90) {
			WL_ERROR(("%s: Sounding %u/%u(%u%%)\n", __FUNCTION__,
				tx, fail, fail_pcnt));
		}
	}
	// Save current sounding stall cnts
	counters->hc_cnts.snd_icf = snd_icf;
	counters->hc_cnts.snd_stall_tx = tx;
	counters->hc_cnts.snd_stall_fail = fail;
}

/** Soudning health check.
 * Check out sounding conditions and triggers fatal error if malfunctioin is detected
 */
static int
wlc_sounding_health_check(wlc_info_t *wlc, wl_hc_sounding_log_t *psounding_log)
{
	wlc_sounding_info_t *sounding;
	wlc_sounding_counters_t *counters;
	wlc_txbf_info_t *txbf;
	uint8 txbf_mode;
	uint16 assoc_cnt;
	uint32 stall_threshold;
	int rt_sts = WL_HEALTH_CHECK_STATUS_OK;

	ASSERT(wlc);

	if (!TXBF_ENAB(wlc->pub)) {

		WL_TRACE(("[%s] Beamforming is not supported!\n", __FUNCTION__));

		return WL_HEALTH_CHECK_STATUS_OK;
	}

	sounding = wlc->sounding;

	/* Skip if disabled */
	if (sounding->enabled == WLC_SOUNDING_FLAGS_CFG_DISABLE) {

		WL_TRACE(("[%s] Sounding disabled\n", __FUNCTION__));
		return WL_HEALTH_CHECK_STATUS_OK;
	}

	if (sounding->flags & WLC_SOUNDING_FLAGS_DBG_FORCE_MASK) {
		if (sounding->trap_dump == WLC_SOUNDING_FLAGS_CFG_TRAP_ASSERT) {
			ASSERT(0);
		} else if (sounding->trap_triggered == FALSE) { /* WLC_SOUNDING_FLAGS_TRAP_EVENT */
			sounding->trap_triggered = TRUE;
			return WL_HEALTH_CHECK_STATUS_TRAP;
		}
	}

	/* Skip health check if not needed -
	* e.g., either TxBF is disabled or no joined STAs is there
	*/
	txbf = wlc->txbf;
	if (wlc_txbf_get_bfr_cap(txbf) == 0) {
		WL_TRACE(("[%s] TxBF is not enabled\n", __FUNCTION__));
		return WL_HEALTH_CHECK_STATUS_OK;
	}

	if (wlc_hc_sounding_check_period(txbf, sounding) != TRUE) {
		WL_TRACE(("[%s] check period false\n", __FUNCTION__));
		return HEALTH_CHECK_STATUS_OK;
	}

	txbf_mode = wlc_txbf_get_txbf_tx(txbf);
	assoc_cnt = wlc_ap_stas_associated(wlc->ap);
	if ((TXBF_OFF == txbf_mode) || (assoc_cnt == 0)) {
		WL_TRACE(("[%s] Skip sounding HC: mode = 0x%x, assoc_cnt = %d\n",
			__FUNCTION__, txbf_mode, assoc_cnt));
		return WL_HEALTH_CHECK_STATUS_OK;
	}

	if (MLO_ENAB(wlc->pub)) {
		wlc_hc_sounding_check_murts(sounding);
	}

	stall_threshold = sounding->stall_threshold_consecutive;
	counters = sounding->counters;
	if (wlc_hc_sounding_upd_stats(sounding) == 0) {
		return WL_HEALTH_CHECK_STATUS_OK;
	}

	/* Triggering trap if stall counters exceeds the configured threshold
	* which has been set to non-zero value
	*/
	if (stall_threshold > 0) {
		if (counters->murts_stall_consecutive > stall_threshold) {
			WL_ERROR(("[%s] Consecutive stall detected. Triggering trap\n"
					"murts_stall_consecutive = %d\n", __FUNCTION__,
					counters->murts_stall_consecutive));
			if (sounding->trap_dump == WLC_SOUNDING_FLAGS_CFG_TRAP_ASSERT) {
				ASSERT(0);
			} else if (sounding->trap_triggered == FALSE) {
				sounding->trap_triggered = TRUE;
				rt_sts |= WL_HEALTH_CHECK_STATUS_TRAP;
			}
		}
		if (counters->snd_stall_consecutive > stall_threshold) {
			WL_ERROR(("[%s] Consecutive stall detected. Triggering trap\n"
					"snd_stall_consecutive = %d\n", __FUNCTION__,
					counters->snd_stall_consecutive));
			if (sounding->trap_dump == WLC_SOUNDING_FLAGS_CFG_TRAP_ASSERT) {
				ASSERT(0);
			} else if (sounding->trap_triggered == FALSE) {
				sounding->trap_triggered = TRUE;
				rt_sts |= WL_HEALTH_CHECK_STATUS_TRAP;
			}
		}
	}

	stall_threshold = sounding->stall_threshold_total;
	if (stall_threshold > 0) {
		if (counters->snd_stall_total > stall_threshold) {
			WL_ERROR(("[%s] Total stall detected. Triggering trap\n"
				"snd_stall_total = %d\n", __FUNCTION__, counters->snd_stall_total));

			if (sounding->trap_dump == WLC_SOUNDING_FLAGS_CFG_TRAP_ASSERT) {
				ASSERT(0);
			} else if (sounding->trap_triggered == FALSE) {
				sounding->trap_triggered = TRUE;
				rt_sts |= WL_HEALTH_CHECK_STATUS_TRAP;
			}
		}
	}

	return rt_sts;
}

static void
wlc_hc_sounding_update_flags(wlc_sounding_info_t *sounding)
{

	uint32 value = sounding->flags;

	/* Update the module's state varialbles (i.e. b[0:7]) only.
	*  Other fields (i.e. b[8:15]) are referenced directly.
	*/
	if (!(value & WLC_SOUNDING_FLAGS_DBG_MASK)) {

		sounding->enabled = (uint8) (value & WLC_SOUNDING_FLAGS_CFG_ENABLE_MASK);
		sounding->trap_dump = (uint8) (value & WLC_SOUNDING_FLAGS_CFG_TRAP_MASK);

		WL_ERROR(("[%s] enabled = 0x%x, trap_dump = 0x%x\n", __FUNCTION__,
				sounding->enabled, sounding->trap_dump));
	}
}

int32
wlc_sounding_params(wlc_sounding_info_t *sounding, bool set, int param, int value)
{
	int32 ret = BCME_OK;

	if (set) {
		switch (param) {
			case WLC_SOUNDING_IOV_STALL_THRESHOLD:
				sounding->stall_threshold_consecutive = (uint32)value;
				break;

			case WLC_SOUNDING_IOV_STALL_THRESHOLD_TOTAL:
				sounding->stall_threshold_total = (uint32)value;
				break;

			case WLC_SOUNDING_IOV_STALL_FLAGS:
				sounding->flags = (uint32)value;
				wlc_hc_sounding_update_flags(sounding);
				break;

			default:
				WL_ERROR(("[%s] Wrong param: %d\n", __FUNCTION__, param));
				ret = BCME_BADARG;
				break;
		}
	} else {
		switch (param) {
			case WLC_SOUNDING_IOV_STALL_THRESHOLD:
				ret = (int32)sounding->stall_threshold_consecutive;
				break;

			case WLC_SOUNDING_IOV_STALL_THRESHOLD_TOTAL:
				ret = (int32)sounding->stall_threshold_total;
				break;

			case WLC_SOUNDING_IOV_STALL_FLAGS:
				ret = (int32)sounding->flags;
				break;

			default:
				WL_ERROR(("[%s] Wrong param: %d\n", __FUNCTION__, param));
				ret = BCME_BADARG;
				break;
		}
	}
	return ret;
}

/** Sounding health event mask.
 * Valid values: [ON/OFF].
 */
static int
wlc_hc_sounding_event_mask(void *context, bool get, uint32 *evt_bits)
{
	wlc_info_t *wlc = (wlc_info_t*)context;

	if (get) {
		*evt_bits = wlc->sounding->event_mask;
	} else {
		wlc->sounding->event_mask = *evt_bits;
	}

	return BCME_OK;
}

/** Sounding health event callback function.
 * - Detect the sounding stall (i.e., call wlc_sounding_health_check()).
 * - Prepare report and send error/success back to HC framework.
 * - HC framework will send the error event+report to the host.
 */
static int
wlc_hc_sounding_cb(uint8 *buffer, uint16 length, void *context, int16 *bytes_written, uint8 *unit)
{
	int rc = WL_HEALTH_CHECK_STATUS_OK;
	wlc_info_t *wlc = (wlc_info_t*)context;
	wl_hc_sounding_info_t *psounding_hc_info;
	wl_hc_sounding_log_t *psounding_hc_log;

	if ((buffer == NULL) || (length < sizeof(wl_hc_sounding_info_t))) {
		WL_ERROR(("[%s] Could not run sounding HC, buffer[IN:0x%px] short size\n",
				__FUNCTION__, buffer));
		return WL_HEALTH_CHECK_STATUS_OK;
	}

	/* Reset the buffer */
	memset(buffer, 0, length);
	*bytes_written = 0;

	psounding_hc_info = (wl_hc_sounding_info_t *)buffer;
	psounding_hc_log = &(psounding_hc_info->sounding_log[0]);

	/* Run sounding health check */
	rc = wlc_sounding_health_check(wlc, psounding_hc_log);
	if (rc == WL_HEALTH_CHECK_STATUS_OK) {
		return WL_HEALTH_CHECK_STATUS_OK;
	}

	*unit = WLCWLUNIT(wlc);

	if (wlc->sounding->event_mask == 0) {
		rc |= WL_HEALTH_CHECK_STATUS_NOEVENT;
	}
	return rc;
}

/** Sounding health configuration set.
 */
int
wlc_hc_sounding_set(void *ctx, const uint8 *buf, uint16 type, uint16 len)
{
	struct wlc_hc_ctx *hc_ctx = ctx;
	wlc_info_t *wlc = hc_ctx->wlc;
	int32 val;
	int err = BCME_OK;
	int id;

	val = ((const int32 *)buf)[0];
	val = ltoh32(val);

	switch (type) {
	case WL_HC_SND_XTLV_ID_VAL_STALL_THRESHOLD:
		id = WLC_SOUNDING_IOV_STALL_THRESHOLD;
		break;
	case WL_HC_SND_XTLV_ID_VAL_STALL_THRESHOLD_TOTAL:
		id = WLC_SOUNDING_IOV_STALL_THRESHOLD_TOTAL;
		break;
	case WL_HC_SND_XTLV_ID_VAL_STALL_FLAGS:
		id = WLC_SOUNDING_IOV_STALL_FLAGS;
		break;
	default:
		err = BCME_BADOPTION;
		break;
	}

	if (err == BCME_OK) {
		wlc_sounding_params(wlc->sounding, TRUE, id, val);
	}

	return err;
}

/** Sounding health configuration get.
 */
int
wlc_hc_sounding_get(wlc_info_t *wlc, wlc_if_t *wlcif, bcm_xtlv_t *params, void *out, uint o_len)
{
	bcm_xtlv_t *hc_snd;
	bcm_xtlvbuf_t tbuf;
	uint32 val;
	int err = BCME_OK;
	/* local list for params copy, or for request of all attributes */
	uint16 req_id_list[] = {
		WL_HC_SND_XTLV_ID_VAL_STALL_THRESHOLD,
		WL_HC_SND_XTLV_ID_VAL_STALL_THRESHOLD_TOTAL,
		WL_HC_SND_XTLV_ID_VAL_STALL_FLAGS,
	};
	uint i, req_id_count;
	uint16 val_id;

	/* The input params are expected to be in the same memory as the
	 * output buffer, so save the parameter list.
	 */

	/* size (in elements) of the req buffer */
	req_id_count = ARRAYSIZE(req_id_list);

	err = wlc_hc_unpack_idlist(params, req_id_list, &req_id_count);
	if (err) {
		return err;
	}

	/* start formatting the output buffer */

	/* HC container XTLV comes first */
	if (o_len < BCM_XTLV_HDR_SIZE) {
		return BCME_BUFTOOSHORT;
	}

	hc_snd = out;
	hc_snd->id = htol16(WL_HC_XTLV_ID_CAT_SOUNDING);
	/* fill out hc_tx->len when the sub-tlvs are formatted */

	/* adjust len for the hc_tx header */
	o_len -= BCM_XTLV_HDR_SIZE;

	/* bcm_xtlv_buf_init() takes length up to uint16 */
	o_len = MIN(o_len, 0xFFFF);

	err = bcm_xtlv_buf_init(&tbuf, hc_snd->data, (uint16)o_len, BCM_XTLV_OPTION_ALIGN32);
	if (err) {
		return err;
	}

	/* walk the requests and write the value to the 'out' buffer */
	for (i = 0; !err && i < req_id_count; i++) {
		val_id = req_id_list[i];
		int id;

		switch (val_id) {
		case WL_HC_SND_XTLV_ID_VAL_STALL_THRESHOLD:
			id = WLC_SOUNDING_IOV_STALL_THRESHOLD;
			break;
		case WL_HC_SND_XTLV_ID_VAL_STALL_THRESHOLD_TOTAL:
			id = WLC_SOUNDING_IOV_STALL_THRESHOLD_TOTAL;
			break;
		case WL_HC_SND_XTLV_ID_VAL_STALL_FLAGS:
			id = WLC_SOUNDING_IOV_STALL_FLAGS;
			break;
		default:
			return BCME_BADOPTION; /* unknown attribute ID */
		}
		val = wlc_sounding_params(wlc->sounding, FALSE, id, 0);

		/* pack an XTLV with the single value */
		err = bcm_xtlv_put32(&tbuf, val_id, &val, 1);
	}

	if (!err) {
		/* now we can fill out the container XTLV length */
		hc_snd->len = htol16(bcm_xtlv_buf_len(&tbuf));
	}

	return err;
}
#endif /* deinfed(WL_BEAMFORMING) && defined(WL_HC_SOUNDING) */
#endif /* defined(HEALTH_CHECK) && !defined(HEALTH_CHECK_DISABLED) */
