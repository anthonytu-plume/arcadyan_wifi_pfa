/*
 * Proxd FTM MSCH scheduler support. See twiki FineTimingMeasurement.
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
 * $Id: ftm_msch.c 868101 2026-02-19 05:55:31Z $
 */

#include "wlc.h"
#include "wlc_sta.h"
#include "ftm.h"
#include "ftm_pvt.h"
#include "ftm_mc_burst.h"
#include "ftm_hal.h"

#define FTM_SCHD_DELAY		100u	/* in us */
#define FTM_PHY_CAL_MAX_DUR	50000u	/* in us */
#define FTM_MIN_SLOT_DUR	30000u	/* in us */
#define FTM_SCHED_DELAY_EXP_ADJ_US 6000u /* in us */

static int ftm_msch_process_evt(ftm_session_t *sn, uint32 type);

/** ftm msch callback */
static int
ftm_msch_cb(void *handler_ctx, wlc_msch_cb_info_t *cb_info)
{
	int err = BCME_OK;
	ftm_session_t *sn = (ftm_session_t *)handler_ctx;
	ftm_session_state_t *sst;
	wlc_ftm_info_t *ftm;
	uint64 now;
	bool ista;

	if (!FTM_VALID_SESSION_STATE(sn) || !FTM_VALID_SESSION(sn) || !FTM_VALID(sn->ftm)) {
		FTM_ERR(("%s: Invalid session, ignore cb\n", __FUNCTION__));
		goto exit;
	}

	if (ftm_is_reinit_in_prog(sn->ftm) ||
		(BSSCFG_AP(sn->bsscfg) && !sn->bsscfg->up)) {
		FTM_ERR(("%s: ftm_is_reinit_in_prog, ignore cb\n", __FUNCTION__));
		goto exit;
	}

	sst = sn->ftm_state;
	ftm = sn->ftm;
	BCM_REFERENCE(now);

	ista = FTM_SESSION_IS_INITIATOR(sn);
	now = ftm_get_cur_time_us(ftm);
	FTM_LOGSCHED(ftm, "ftm_msch_cb: wl%d idx %d sid %d type 0x%x "
		"now %u.%u burst start %u.%u\n",
		FTM_UNIT(ftm), sn->idx, sn->sid, cb_info->type,
		FTM_LOG_TSF_ARG(now), FTM_LOG_TSF_ARG(sst->burst_start));

	if ((cb_info->type & MSCH_CT_PRE_ONCHAN)) {
		/* clear flags for next burst slot */
		sst->flags &= ~FTM_SESSION_SLOT_STARTED;

		if (ista && (ftm->wlc->home_chanspec != sn->config->cmn_burst->chanspec)) {
			if (wlc_excursion_active(ftm->wlc)) {
				FTM_ERR(("%s: wl%d: sn->idx %d excursion already active\n",
					__FUNCTION__, FTM_UNIT(sn->ftm), sn->idx));
				sn->excursion = FALSE;
				err = WL_FTM_E_SCHED_FAIL;
				goto done;
			}
			sn->excursion = TRUE;
			err = wlc_excursion_start(ftm->wlc, NULL, 0);
			if (err != BCME_OK) {
				FTM_ERR(("%s: wl%d: sn->idx %d excursion start failed \n",
					__FUNCTION__, FTM_UNIT(sn->ftm), sn->idx));
				sn->excursion = FALSE;
				goto done;
			}
			FTM_INFO(("%s: wl%d: sn->idx %d: excursion start: home 0x%x burst 0x%x\n",
				__FUNCTION__, FTM_UNIT(sn->ftm), sn->idx,
				ftm->wlc->home_chanspec, sn->config->cmn_burst->chanspec));
		}
	}

	if ((cb_info->type & MSCH_CT_ON_CHAN)) {
		ftm_sched_upd_param_t sched_param;
		bool ftm1_sent;

		ftm1_sent = (sn->ftm_state->flags & FTM_SESSION_FTM1_SENT) != 0;
		bzero(&sched_param, sizeof(sched_param));
		/* Phy calibration performed as part of txqueue start or channel switch may take
		 * some time. Adjust the slot end time (either increase or decrease based on phy cal
		 * duration)
		 */
		sched_param.duration = FTM_INTVL2USEC(&sn->config->cmn_burst->duration);
		if (ista && !ftm1_sent) {
			/* allow few retries of ista iftmr */
			sched_param.duration  = MAX(sched_param.duration, FTM_MIN_SLOT_DUR);
		}
		sched_param.mask = FTM_SCHD_UPD_END_TIME;
		if (sn->sched->sched_upd) {
			sn->sched->sched_upd(sn, &sched_param);
		}
	} else if ((cb_info->type & MSCH_CT_SLOT_END) ||
		(cb_info->type & MSCH_CT_REQ_END)) {
		sst->flags &= ~FTM_SESSION_STATE_BURST_REQ;
		sst->flags &= ~FTM_SESSION_STATE_MSCH_SCHEDULED;
		sst->flags &= ~FTM_SESSION_SLOT_STARTED;

		if (cb_info->type & MSCH_CT_REQ_END) {
			if (sn->config->cmn_burst->sched_hdl) {
				sn->config->cmn_burst->sched_hdl = NULL;
			}
		}

		err = ftm_fsm_session_off_chan(sn);
		sst->flags &= ~FTM_SESSION_ON_CHAN;

		if (sst->flags & FTM_SESSION_QUIET_CHSPEC) {
			FTM_INFO(("wl%d: %s set quiet bit on chanspec 0x%x\n",
				FTM_UNIT(ftm), __FUNCTION__, cb_info->chanspec));
			wlc_set_quiet_chanspec(ftm->wlc->cmi, cb_info->chanspec);
			sst->flags &= ~FTM_SESSION_QUIET_CHSPEC;
		}

		if (sn->excursion) {
			wlc_info_t *wlc = ftm->wlc;
			uint pkt_count = TXPKTPENDGET(wlc, WLC_EXCURSION_FIFO);

			/* Check if FTM_SESSION_TX_PENDING flag is set with packets on FIFO
			 * This indicates TX complete callback never arrived (stuck packet)
			 */
			if ((sst->flags & FTM_SESSION_TX_PENDING) && (pkt_count > 0)) {
				FTM_ERR(("wl%d: %s: idx %d sid %d FTM TX STUCK DETECTED with %u "
					"packets on excursion FIFO\n",
					FTM_UNIT(ftm), __FUNCTION__, sn->idx, sn->sid, pkt_count));

				sst->flags &= ~FTM_SESSION_TX_PENDING;

				/* Remove pkt callback */
				ftm_proto_stop_session(sn, sn->status);

				FTM_ERR(("wl%d: %s: MSCH callback type=0x%x,"
					"Pkt callback removed,TX_PENDING flag cleared\n",
					FTM_UNIT(ftm), __FUNCTION__, cb_info->type));
			}

			wlc_excursion_end(ftm->wlc);
			sn->excursion = FALSE;
			FTM_INFO(("%s: wl%d: sn->idx %d ===== excursion end ===== \n",
				__FUNCTION__, FTM_UNIT(sn->ftm), sn->idx));
		}
	} else if (!(cb_info->type & MSCH_CT_SLOT_START)) {
		FTM_LOGSCHED(ftm, "ftm_msch_cb: wl%d Unknown event %d\n",
			FTM_UNIT(ftm), cb_info->type);
	}

	err = ftm_msch_process_evt(sn, cb_info->type);

done:
	if (err != BCME_OK) {
		FTM_ERR(("%s: wl%d: sn->idx %d failed; stopping session\n",
			__FUNCTION__, FTM_UNIT(sn->ftm), sn->idx));
		err = ftm_fsm_session_stop(sn, err);
	}

exit:
	return err;
}

/*
 * Called from detach to stop FTM scheduling.
 */
static int
ftm_msch_sched_end(ftm_session_t *sn, wl_ftm_status_t status)
{
	int err = BCME_OK;
	wlc_ftm_info_t *ftm = NULL;
	ftm_session_state_t *sst = NULL;
	uint64 now;
	chanspec_t sn_chspec;
	BCM_REFERENCE(now);

	ASSERT(FTM_VALID_SESSION(sn));

	ftm = sn->ftm;
	now = ftm_get_cur_time_us(ftm);

	sst = sn->ftm_state;
	if (sn->config->cmn_burst->sched_hdl) {
		if (sst->flags & FTM_SESSION_STATE_MSCH_SCHEDULED) {
			/* check for sta on chan as cfg is shared */
			if (sst->flags & FTM_SESSION_QUIET_CHSPEC) {
				sn_chspec = sn->config->cmn_burst->chanspec;
				FTM_INFO(("wl%d: %s set quiet bit on chanspec 0x%x\n",
					FTM_UNIT(ftm), __FUNCTION__, sn_chspec));
				wlc_set_quiet_chanspec(ftm->wlc->cmi, sn_chspec);
				sst->flags &= ~FTM_SESSION_QUIET_CHSPEC;
			}

			if (sn->excursion) {
				wlc_excursion_end(ftm->wlc);
				sn->excursion = FALSE;
				FTM_INFO(("%s: wl%d: sn->idx %d ===== excursion end ===== \n",
					__FUNCTION__, FTM_UNIT(sn->ftm), sn->idx));
			}

			wlc_msch_timeslot_unregister(sn->ftm->wlc->msch_info,
				(wlc_msch_req_handle_t **)&sn->config->cmn_burst->sched_hdl);
			sst->flags &= ~FTM_SESSION_STATE_MSCH_SCHEDULED;
			sn->config->cmn_burst->sched_hdl = NULL;
		}
		sst->flags &= ~FTM_SESSION_ON_CHAN;
	}
	sst->flags &= ~FTM_SESSION_STATE_BURST_REQ;
	sst->flags &= ~FTM_SESSION_SLOT_STARTED;

	if (sn->excursion) {
		wlc_excursion_end(ftm->wlc);
		sn->excursion = FALSE;
		FTM_INFO(("%s: wl%d: sn->idx %d ===== excursion end ===== \n",
			__FUNCTION__, FTM_UNIT(sn->ftm), sn->idx));
	}

	FTM_LOG_STATUS(ftm, err, "wl%d: %s: sid %d status %d time %u.%u\n",
		FTM_UNIT(ftm), __FUNCTION__, sn->sid, err, FTM_LOG_TSF_ARG(now));
	return err;
}

static int
ftm_msch_timeslot_request(ftm_session_t *sn, uint32 type, uint64 now,
	wlc_msch_req_param_t *req, ftm_time_t *start_time_out)
{
	int err = BCME_OK;
	wlc_ftm_info_t *ftm = sn->ftm;
	chanspec_t chanspec;
	uint64 start_time;
	uint64 msch_exp;
	bool ftm1_sent;
	bool ista;
	bool non_asap;
	bool is_tb;
	ftm_session_state_t *sst = NULL;

	ftm1_sent = (sn->ftm_state->flags & FTM_SESSION_FTM1_SENT) != 0;
	ista = FTM_SESSION_IS_INITIATOR(sn);
	non_asap = (FTM_SESSION_TYPE_MC(sn) && !FTM_SESSION_MC_IS_ASAP(sn));
	is_tb = FTM_SESSION_TYPE_TB(sn);
	sst = sn->ftm_state;
	chanspec = sn->config->cmn_burst->chanspec;
	start_time = sn->ftm_state->delay_exp;

	if ((ftm1_sent || ista) && !non_asap && !is_tb) {
		/* we can be a little flexbile on start if ftm1 is already sent or
		 * on ista. we can wait for the next possible slot.
		 */
		msch_exp = wlc_msch_query_timeslot(ftm->wlc->msch_info, 0, 0);

		/* Many logs in between this point and actual MSCH schedule could
		 * make schedule TSF to be in the past.
		 * add a small buffer to target time.
		 */
		msch_exp += FTM_SCHD_DELAY;
		start_time = MAX(start_time, msch_exp);
	}

	if (!ista && non_asap) {
		/* Wake up early for non-ASAP target not to miss triggers */
		start_time -= FTM_SCHED_DELAY_EXP_ADJ_US;
		FTM_LOGSCHED(ftm, "%s: Wake up %d usec early to not miss non-ASAP trigger \n",
			__FUNCTION__, FTM_SCHED_DELAY_EXP_ADJ_US);
	}

	/* ensure start time is not in the past */
	start_time = MAX(start_time, (now + 300u));
	req->priority = MSCH_RP_CONNECTION;

	/* if ista or the ftm1 has been sent, fix both start and duration,
	 * unless we need to schedule too soon (not clear why this
	 * is needed)
	 */
	if (ista) {
		req->req_type = MSCH_RT_BOTH_FIXED;
	} else {
		req->req_type = ftm1_sent ? MSCH_RT_BOTH_FIXED : MSCH_RT_START_FLEX;
	}

	/* be flexible on a retry if a slot is skipped */
	if ((type & MSCH_CT_SLOT_SKIP) || (start_time <= (now + 5000u))) {
		req->req_type = MSCH_RT_START_FLEX;
	}

	if (non_asap || is_tb) {
		/* Non-ASAP is not flexible, try to avoid missing trigger;
		 * TB also not flexible.
		 */
		req->req_type = MSCH_RT_BOTH_FIXED;
	}

	req->duration = FTM_INTVL2USEC(&sn->config->cmn_burst->duration);
	if (ftm_hal_is_phycal_required(sn)) {
		req->duration += FTM_PHY_CAL_MAX_DUR;
	}

	if (ista && !ftm1_sent) {
		/* allow few retries of ista iftmr */
		req->duration = MAX(req->duration, FTM_MIN_SLOT_DUR);
	}

	req->start_time_h = (uint32)(start_time >> 32u);
	req->start_time_l = (uint32)start_time;
	err = wlc_msch_timeslot_register(ftm->wlc->msch_info, &chanspec, 1u,
		(ftm_msch_cb), (void *)sn, req,
		(wlc_msch_req_handle_t **)&sn->config->cmn_burst->sched_hdl, CHANSW_PROXD);

	if (err == BCME_OK) {
		if (wlc_radar_chanspec(ftm->wlc->cmi, chanspec) &&
			wlc_is_quiet_chanspec(ftm->wlc->cmi, chanspec)) {
			/* clear the quiet bit on our channel and un-quiet */
			FTM_INFO(("wl%d: %s clear quiet bit on chanspec 0x%x\n",
				FTM_UNIT(ftm), __FUNCTION__, chanspec));
			wlc_clr_quiet_chanspec(ftm->wlc->cmi, chanspec);
			sst->flags |= FTM_SESSION_QUIET_CHSPEC;
		}
	} else {
		FTM_ERR(("wl%u: %s: wlc_msch_timeslot_register err %d change to SCHED_FAIL\n",
			ftm->wlc->pub->unit, __FUNCTION__, err));
		err = WL_FTM_E_SCHED_FAIL;
	}

	FTM_LOGSCHED(ftm, "msch_reg: sid:%d, err:%d, dur:%u, start:%u.%u, now:%u.%u\n",
		sn->sid, err, req->duration, FTM_LOG_TSF_ARG(start_time), FTM_LOG_TSF_ARG(now));

	*start_time_out = start_time;
	return err;
}

#define FTM_MSCH_MAX_DELAY	10000u
static int
ftm_msch_begin(ftm_session_t *sn, uint32 type)
{
	int err = BCME_OK;
	ftm_session_state_t *sst;
	ftm_time_t now;
	ftm_time_t start_time = 0u;
	wlc_ftm_info_t *ftm = sn->ftm;
	wlc_msch_req_param_t req_param = {0};
	bool ftm1_sent;
	bool ista;

	BCM_REFERENCE(start_time);

	ftm1_sent = (sn->ftm_state->flags & FTM_SESSION_FTM1_SENT) != 0;
	ista = FTM_SESSION_IS_INITIATOR(sn);

	now = ftm_get_cur_time_us(ftm);
	sst = sn->ftm_state;

	/* if the burst has already been scheduled ignore */
	if (sst->flags & FTM_SESSION_STATE_BURST_REQ) {
		return err;
	}

	err = ftm_msch_timeslot_request(sn, type, now, &req_param, &start_time);
	if (err != BCME_OK) {
		goto done;
	}

	/* scheduled burst expiration time */
	sst->burst_exp = start_time + req_param.duration;
	sst->flags |= FTM_SESSION_STATE_MSCH_SCHEDULED;
	if (sst->flags & FTM_SESSION_FTM1_RCVD) {
		sst->flags |= FTM_SESSION_STATE_BURST_REQ;
	}

	/* rsta needs to send iftm response within 10ms */
	if (!ftm1_sent && !ista) {
		uint32 delay = (uint32)(start_time - sst->delay_exp);
		err = (delay > FTM_MSCH_MAX_DELAY) ? WL_FTM_E_SCHED_FAIL : BCME_OK;
	}

	if (err != BCME_OK) {
		(void)ftm_msch_sched_end(sn, err);
	}
done:
	FTM_LOGSCHED(ftm,
		"wl%d: ftm_msch_timeslot_request: type %d sn idx %d sid %d "
		"now %u.%u start %u.%u, duration %u end %u.%u status %d\n",
		FTM_UNIT(ftm), req_param.req_type, sn->idx, sn->sid,
		FTM_LOG_TSF_ARG(now),
		FTM_LOG_TSF_ARG(start_time), req_param.duration,
		FTM_LOG_TSF_ARG(start_time + req_param.duration), err);
	return err;
}

/* check if a slot needs to be scheduled and if not scheduled,
 * schedule it. return WL_FTM_E_NOT_READY so ftm fsm knows to
 * wait. this ready method is used to ensure schedule readiness
 * at the start of each burst and/or negotiation.
 * note: ftm currently uses msch time as a reference (local tsf)
 */
static int
ftm_msch_sched_ready(ftm_session_t *sn)
{
	int err = BCME_OK;
	wlc_bsscfg_t *bsscfg = sn->bsscfg;
	wlc_ftm_info_t *ftm = sn->ftm;

	ASSERT(FTM_VALID_SESSION(sn));
	ASSERT(bsscfg);

	BCM_REFERENCE(bsscfg);
	BCM_REFERENCE(ftm);

	FTM_LOG_STATUS(ftm, err, "wl%d: %s: status %d idx %d flags 0x%x sid %d\n",
	        FTM_UNIT(ftm), __FUNCTION__, err, sn->idx, sn->ftm_state->flags, sn->sid);

	if (sn->ftm_state->parent_tb_sn != NULL) {
		/* already scheduled with parent session */
		err = WL_FTM_E_NOT_READY;
		goto done;
	}

	if (sn->ftm_state->flags & FTM_SESSION_SCHED_WAIT) {
		if (sn->ftm_state->sched_res & FTM_SESSION_SCHED_WAIT) {
			/* already scheduled */
			err = WL_FTM_E_NOT_READY;
			goto done;
		}
	} else {
		/* not waiting for slot, ready to go */
		goto done;
	}

	err = ftm_msch_begin(sn, 0u);
	if (err != BCME_OK) {
		goto done;
	}

	sn->ftm_state->sched_res |= FTM_SESSION_SCHED_WAIT;
	err = WL_FTM_E_NOT_READY;
done:
	FTM_LOG_STATUS(ftm, err, "wl%d: ftm_msch_sched_ready: status %d sn idx %d sid %d\n",
		FTM_UNIT(ftm), err, sn->idx, sn->sid);
	return err;
}

/* Callback to handle msch events */
static int
ftm_msch_process_evt(ftm_session_t *sn, uint32 type)
{
	int err = BCME_OK;

	ASSERT(FTM_VALID_SESSION(sn));

	FTM_LOG(sn->ftm, "wl%d: ftm_msch_process_evt: type 0x%x sid %d\n",
	        FTM_UNIT(sn->ftm), type, sn->sid);

	/* NOTE: if there are two msch running and waiting for the same
	 * channel, they will both receive an ON_CHAN event when the earliest slot
	 * starts. We need to check both conditions.
	 *
	 */
	if (type & MSCH_CT_SLOT_START) {
		sn->ftm_state->flags |= FTM_SESSION_SLOT_STARTED;
	}

	if (type & MSCH_CT_ON_CHAN) {
		sn->ftm_state->flags |= FTM_SESSION_ON_CHAN;
		sn->config->cmn_burst->sched_start_time = ftm_get_cur_time_us(sn->ftm);
	}

	if ((sn->ftm_state->flags & FTM_SESSION_ON_CHAN) &&
		(sn->ftm_state->flags & FTM_SESSION_SLOT_STARTED)) {
		sn->ftm_state->flags &= ~FTM_SESSION_SCHED_WAIT;
		err = ftm_fsm_session_ready(sn);
		goto done;
	}

	if (type & MSCH_CT_SLOT_SKIP) {
		/* reschedule skipped slot. not sure if is needed in all cases
		 * since the burst may have expired (wrt duration) by this time
		 * but we will let higher layers handle it...
		 */
		sn->ftm_state->flags &= ~FTM_SESSION_STATE_MSCH_SCHEDULED;
		err = ftm_msch_begin(sn, type);
		goto done;
	}

done:
	return err;
}

#define WLC_MSCH_CHSPEC_CHNG_START_TIME_US (2000)

static int
ftm_msch_sched_update(ftm_session_t *sn, ftm_sched_upd_param_t *upd_params)
{
	wlc_info_t *wlc = sn->ftm->wlc;
	wlc_msch_req_param_t req;
	uint32 msch_upd_mask = 0u;
	int err = WL_FTM_E_OK;

	bzero(&req, sizeof(req));

	/* update start time */
	if (upd_params->mask & FTM_SCHD_UPD_START_TIME) {
		uint64 start_time;

		if (upd_params->start_time == 0u) {
			/* ASAP */
			start_time = msch_future_time(wlc->msch_info,
				//wlc_msch_get_prep_dur(wlc->msch_info));
				WLC_MSCH_CHSPEC_CHNG_START_TIME_US);
		} else {
			start_time = upd_params->start_time;
		}
		req.start_time_l = (uint32)(start_time & 0xFFFFFFFFU);
		req.start_time_h = (uint32)(start_time >> 32u);
		msch_upd_mask |= MSCH_UPDATE_START_TIME;
	}

	/* update end time (duration) */
	if (upd_params->mask & FTM_SCHD_UPD_END_TIME) {
		/* Slot update that increases end time may not always guaranteed. It depends on
		 * next higher priority entity's start time.
		 */
		req.duration = upd_params->duration;
		msch_upd_mask |= MSCH_UPDATE_END_TIME;
	}

	/* request msch schedule update */
	err = wlc_msch_timeslot_update(wlc->msch_info,
		(wlc_msch_req_handle_t *)sn->config->cmn_burst->sched_hdl,
		&req, msch_upd_mask);

	return err;
}

static const ftm_sched_t ftm_msch_sched_methods = {
	ftm_msch_sched_ready,
	ftm_msch_sched_end,
	ftm_msch_sched_update
};

/*
 * export msch scheduler.
 */
const ftm_sched_t*
ftm_get_msch_sched(void)
{
	return &ftm_msch_sched_methods;
}
