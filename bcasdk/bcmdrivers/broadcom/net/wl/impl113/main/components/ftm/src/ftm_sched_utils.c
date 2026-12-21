/*
 * FTM scheduler helper functions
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
 * $Id: ftm_sched_utils.c 846945 2024-10-25 15:13:47Z $
 */

#include "ftm.h"
#include "ftm_pvt.h"
#include "ftm_mc_burst.h"
#include "ftm_sched_utils.h"

int
ftm_ext_sched_timeslot_available(ftm_session_t *sn, uint64 duration_ms,
	chanspec_t chanspec, const struct ether_addr *peer)
{
	wlc_ftm_info_t *ftm;
	uint64 burst_duration;
	wlc_bsscfg_t *bsscfg;
	int err = BCME_OK;
	uint8 err_at = 0;
	ASSERT(FTM_VALID_SESSION(sn));
	ftm = (wlc_ftm_info_t *) sn->ftm;

	bsscfg = sn->bsscfg;
	ASSERT(bsscfg);
	BCM_REFERENCE(bsscfg);
	BCM_REFERENCE(err_at);

	burst_duration = FTM_INTVL2MSEC(&FTM_COMMON_BURST_CONFIG(sn)->duration);
	/* check if the provided duration is sufficient for the burst on initiator ..
	 * best effort on responder with the available sched duration
	 */
	if (sn->ftm_state->flags & FTM_SESSION_ON_CHAN) {
		goto done;
	}
	if (FTM_SESSION_IS_INITIATOR(sn) && (duration_ms < burst_duration)) {
		err = WL_FTM_E_NOAVAIL;
		err_at = 1;
		goto done;
	} else {
		FTM_LOG(ftm, "wl%d: ftm_ext_sched_timeslot_available: "
			"ext sched duration %u.%u\n",
			FTM_UNIT(ftm), FTM_LOG_TSF_ARG(duration_ms));

		/* set chanspec to the one provided */
		/* TODO: revisit for 5G ranging */
		sn->config->cmn_burst->chanspec = chanspec;
		{
			/* update duration and timeout..use avail duration */
			FTM_INIT_INTVL(&sn->config->cmn_burst->timeout, duration_ms,
				WL_FTM_TMU_MILLI_SEC);
			sn->ftm_state->burst_time_left =
				FTM_INTVL2USEC(&sn->config->cmn_burst->timeout);
			if (duration_ms > FTM_PARAMS_BURSTTMO_MAX_MSEC) {
				duration_ms = FTM_PARAMS_BURSTTMO_MAX_MSEC;
			}
			FTM_INIT_INTVL(&sn->config->cmn_burst->duration, duration_ms,
				WL_FTM_TMU_MILLI_SEC);
		}

		err = ftm_session_validate_chanspec(ftm, sn);
		if (err != BCME_OK) {
			err_at = 2;
			goto done;
		}

		/* on channel, indicate ready */
		sn->ftm_state->flags |= FTM_SESSION_ON_CHAN;
		sn->ftm_state->flags &= ~FTM_SESSION_SCHED_WAIT;
		err = ftm_fsm_session_ready(sn);
		if (err != BCME_OK) {
			err_at = 4;
			goto done;
		}
	}

done:
	if (err != BCME_OK) {
		(void)ftm_fsm_session_stop(sn, err);
	}
	FTM_LOG_STATUS(ftm, err, "wl%d: ftm_ext_sched_timeslot_available: "
			"err_at %d status %d burst_dur %u.%u avail_dur %u.%u\n",
			FTM_UNIT(ftm), err_at, err, FTM_LOG_TSF_ARG(burst_duration),
			FTM_LOG_TSF_ARG(duration_ms));
	return err;
}

int
ftm_ext_sched_timeslot_unavailable(ftm_session_t *sn)
{
	wlc_ftm_info_t *ftm = sn->ftm;
	int err = BCME_OK;

	sn->ftm_state->flags &= ~FTM_SESSION_ON_CHAN;
	err = ftm_fsm_session_off_chan(sn);
	if (err != BCME_OK) {
		(void)ftm_fsm_session_stop(sn, err);
	}

	FTM_LOG_STATUS(ftm, err, "wl%d: ftm_ext_sched_timeslot_unavailable: "
		"status %d\n", FTM_UNIT(ftm), err);
	return err;
}
