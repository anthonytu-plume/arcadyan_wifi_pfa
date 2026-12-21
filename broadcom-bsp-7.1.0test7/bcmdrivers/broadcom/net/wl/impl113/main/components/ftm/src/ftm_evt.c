/*
 * Proxd FTM method implementation - event support. See twiki FineTimingMeasurement.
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
 * $Id: ftm_evt.c 848242 2024-11-18 16:40:06Z $
 */

#include "ftm.h"
#include "ftm_pvt.h"
#include "ftm_iov.h"
#include <wlc_ftm.h>

static void
ftm_event_signal(wlc_ftm_info_t *ftm, wl_ftm_event_type_t event_type, ftm_session_t *sn,
	wl_proxd_tlv_t *tlvs, uint32 tlvs_len)
{
	wlc_ftm_event_data_t evd;
	ftm_info_cmn_t *ftm_cmn = ftm->ftm_cmn;

	bzero(&evd, sizeof(evd));
	evd.ftm = ftm;
	evd.session = sn;
	evd.event_type = event_type;
	evd.sid = sn != NULL ? sn->sid : WL_PROXD_SESSION_ID_GLOBAL;
	evd.status = sn != NULL ? sn->status : BCME_OK;
	evd.tlvs = tlvs;
	evd.tlvs_len = tlvs_len;
	(void)bcm_notif_signal(ftm_cmn->h_notif, &evd);
}

static int
ftm_send_event(wlc_ftm_info_t *ftm,  wl_ftm_event_type_t event_type,
	ftm_session_t *sn, uint16 *tlv_ids, uint16 num_tlv_ids,
	ftm_iov_tlv_digest_t *dig, wlc_bsscfg_t *bsscfg, const struct ether_addr *addr,
	wl_ftm_status_t status, uint event_len, wl_ftm_event_t *event)
{
	int err = BCME_OK;
	wl_ftm_session_id_t sid;
	wlc_bsscfg_t *evt_bsscfg = NULL;

	sid = sn != NULL ? sn->sid : WL_PROXD_SESSION_ID_GLOBAL;
	ftm_init_event(ftm->pd, event_type, WL_PROXD_METHOD_FTM, sid, event);
	event_len -= OFFSETOF(wl_ftm_event_t, tlvs); /* skip over event header */
	/* TODO: EXCAST typecat to (int *) has to be removed
	 * once uint changes are made in ftm_iov_pack
	 */
	err = ftm_iov_pack(ftm, event_len, event->tlvs, tlv_ids, num_tlv_ids, dig,
		(int *)&event_len);
	if (err != BCME_OK) {
		FTM_ERR(("wl%d: ftm_send_event: status %d packing event %d"
			" data for session id %d\n",
			FTM_UNIT(ftm), err, event_type, sid));
		goto done;
	}

	/* send mac event */
	event_len += OFFSETOF(wl_ftm_event_t, tlvs); /* put the event header back */
	evt_bsscfg = (sn && sn->event_bsscfg) ? sn->event_bsscfg : bsscfg;
	proxd_send_event(ftm->pd, evt_bsscfg, status, addr, event, event_len);

done:
	return err;
}

/*
	allocate and send an event with info->data which has already been packed
		in XTLV format
	Note, variables XTLVs may be provided in 'info->data'. Also, 'info->data_len'
	should include num_xtlvs headers + all XTLVs data.
*/
static int
ftm_send_event_xtlv(wlc_ftm_info_t *ftm, ftm_session_t *sn, wlc_bsscfg_t *bsscfg,
	ftm_notify_info_t *info, wl_ftm_event_t **out_event)
{
	int len;
	wl_ftm_event_t *event;

	/* data is already in XTLV format */
	len = FTM_EVENT_ALLOC_SIZE(info->data_len, 0); /* xtlv hdr included */
	*out_event = event = MALLOCZ(FTM_OSH(ftm), len);
	if (event == (wl_ftm_event_t *) NULL) {
		return BCME_NOMEM;
	}

	ftm_init_event(ftm->pd, info->event_type, WL_PROXD_METHOD_FTM,
		sn != NULL ? sn->sid : WL_PROXD_SESSION_ID_GLOBAL, event);
	memcpy(event->tlvs, info->data, info->data_len);
	event->len += info->data_len;

	proxd_send_event(ftm->pd, bsscfg, BCME_OK, info->addr, event, len);
	return BCME_OK;
}

static int
ftm_event(wlc_ftm_info_t *ftm, wlc_bsscfg_t *bsscfg, ftm_notify_info_t *info)
{
	int err = BCME_OK;
	wl_ftm_event_t *event = NULL;
	int len = 0;
	uint16 tlv_ids[3];
	uint16 num_tlvs = 0;
	ftm_iov_tlv_digest_t *dig;
#ifdef WL_FTM_RANGE
	int tlvs_len;
#endif /* WL_FTM_RANGE */

	ASSERT(info);

	dig = ftm_iov_dig_init(ftm, NULL);
	if (!WL_FTM_EVENT_ENABLED(ftm->ftm_cmn->event_mask, info->event_type)) {
		FTM_LOG(ftm, "wl%d: ftm_event: masked event %d, mask 0x%08x\n", FTM_UNIT(ftm),
			info->event_type, ftm->ftm_cmn->event_mask);
		goto done;
	}

	switch (info->event_type) {
	case WL_FTM_EVENT_FTM_REQ:
	case WL_FTM_EVENT_LMR_FRAME:
		ASSERT(info->data);
		ASSERT(info->data_len != 0);
		if (info->event_type == WL_FTM_EVENT_FTM_REQ) {
			tlv_ids[num_tlvs++] = WL_FTM_TLV_ID_FTM_REQ;
			dig->tlv_data.out.ftm_req = info->data;
			dig->tlv_data.out.ftm_req_len = info->data_len;
		} else {
			tlv_ids[num_tlvs++] = WL_FTM_TLV_ID_LMR_FRAME;
			dig->tlv_data.out.lmr = info->data;
			dig->tlv_data.out.lmr_len = info->data_len;
		}

		tlv_ids[num_tlvs++] = WL_FTM_TLV_ID_CHANSPEC;
		tlv_ids[num_tlvs++] = WL_FTM_TLV_ID_RATESPEC;

		dig->tlv_data.config.chanspec = &info->chanspec;
		dig->tlv_data.config.ratespec = &info->ratespec;

		len = ALIGN_SIZE(info->data_len, 4) + ALIGN_SIZE(sizeof(chanspec_t), 4) +
			ALIGN_SIZE(sizeof(ratespec_t), 4);
		len = FTM_EVENT_ALLOC_SIZE(len, num_tlvs);
		event = MALLOCZ(FTM_OSH(ftm), len);
		if (!event) {
			err = BCME_NORESOURCE;
			break;
		}

		err = ftm_send_event(ftm, info->event_type, NULL,
			tlv_ids, num_tlvs, dig, bsscfg, info->addr, BCME_OK, len, event);
		break;

	case WL_FTM_EVENT_VS_INITIATOR_RPT: /* data already a set of xtlvs */
		err = ftm_send_event_xtlv(ftm, (ftm_session_t *) NULL, bsscfg, info, &event);
		if (event != NULL)
			len = ltoh16(event->len);
		goto done;
#ifdef WL_FTM_RANGE
	case WL_FTM_EVENT_RANGING:
		len = ftm_ranging_get_event_len(info->rctx, info->event_type);
		event = MALLOCZ(FTM_OSH(ftm), len);
		if (!event) {
			err = BCME_NORESOURCE;
			break;
		}

		ftm_init_event(ftm->pd, info->event_type, WL_PROXD_METHOD_FTM,
			WL_PROXD_SESSION_ID_GLOBAL, event);
		err = ftm_ranging_pack_tlvs(info->rctx, info->event_type,
			len - OFFSETOF(wl_ftm_event_t, tlvs), (uint8 *)event->tlvs, &tlvs_len);
		if (err != BCME_OK)
			break;
		proxd_send_event(ftm->pd, bsscfg, BCME_OK, info->addr, event,
			tlvs_len + OFFSETOF(wl_ftm_event_t, tlvs));
		break;
#endif /* WL_FTM_RANGE */
	default:
		err = BCME_UNSUPPORTED;
		break;
	}

	if (err != BCME_OK)
		goto done;

done:
	if (event != NULL)
		MFREE(FTM_OSH(ftm), event, len);
	return err;
}

/**
 * @brief get TLV length for given FTM TLV ID
 *
 * calculate TLV length including header and data of given TLV ID.
 * FTM TLV alignment is considered in the function.
 *
 * @param[in] *sn    ftm session pointer
 * @param[in] tlv_id FTM TLV ID
 * @return           length of TLV
 */
static uint32
ftm_event_get_tlv_len(ftm_session_t *sn, uint16 tlv_id)
{
	ftm_session_state_t *sst = sn->ftm_state;
	uint16 num_rtt, data_len = 0u;

	if (FTM_SESSION_IS_RTT_DETAIL(sn) && sst) {
		num_rtt = sst->num_rtt;
	} else {
		num_rtt = 0u;
	}

	switch (tlv_id) {
	case WL_FTM_TLV_ID_SESSION_STATUS:
		data_len = sizeof(wl_proxd_ftm_session_status_t);
		break;
	case WL_FTM_TLV_ID_RTT_RESULT_V2:
		/* rtt[0] is the avg_rtt */
		data_len = sizeof(wl_proxd_rtt_result_t);
		data_len += num_rtt * sizeof(wl_proxd_rtt_sample_t);
		break;
	case FTM_AZ_RTT_SAMPLE_TLV_ID:
		data_len = sizeof(wl_ftm_az_rtt_sample_t);
		break;
	case FTM_AZ_RTT_RESULT_TLV_ID:
		data_len = OFFSETOF(wl_ftm_az_rtt_result_t, rtt_samples);
		data_len += num_rtt * sizeof(wl_ftm_az_rtt_sample_t);
		break;
	default:
		/* unknown TLV ID for session event data */
		ASSERT(0);
		return 0u;
	}

	return BCM_XTLV_SIZE_FOR_TLVS(data_len, 1, FTM_XTLV_OPTIONS);
}

typedef union ftm_session_event_data {
		wl_proxd_ftm_session_status_t status;
		wl_proxd_rtt_result_t rtt;
		wl_ftm_az_rtt_result_t az_rtt;
} ftm_session_event_data_t;

static int
ftm_session_event(wlc_ftm_info_t *ftm, wlc_bsscfg_t *bsscfg, ftm_session_t *sn,
	ftm_notify_info_t *info)
{
	wl_ftm_event_t *event = NULL;
	wl_ftm_event_type_t event_type;
	ftm_session_event_data_t u;
	ftm_session_state_t *sst;
	ftm_iov_tlv_digest_t *dig;
	uint16 tlv_ids[1]; /* for now, only one TLV for a event */
	int idx, num_tlvs = 0;
	uint32 tlvs_len = 0u, evt_len = 0u;
	int err = BCME_OK;

	ASSERT(info);
	bzero(&u, sizeof(u));
	if (!sn || !sn->ftm_state) {
		ASSERT(0);
		err = BCME_NORESOURCE;
		goto done;
	}
	sst = sn->ftm_state;

	event_type = info->event_type;
	if (!WL_FTM_EVENT_ENABLED(sn->config->cmn_config->event_mask, event_type)) {
		FTM_LOG(ftm, "wl%d: ftm_session_event: session %d, masked event %d,"
			" mask 0x%08x\n",
			FTM_UNIT(ftm), sn->sid, event_type, sn->config->cmn_config->event_mask);
		goto done;
	}

	dig = ftm_iov_dig_init(ftm, sn);

	switch (event_type) {
#ifdef WL_FTM_11K
	case WL_FTM_EVENT_LCI_MEAS_REP:
		tlv_ids[num_tlvs++] = WL_FTM_TLV_ID_LCI;
		dig->tlv_data.out.lci_rep = info->data;
		dig->tlv_data.out.lci_rep_len = info->data_len;
		break;

	case WL_FTM_EVENT_CIVIC_MEAS_REP:
		tlv_ids[num_tlvs++] = WL_FTM_TLV_ID_CIVIC;
		dig->tlv_data.out.civic_rep = info->data;
		dig->tlv_data.out.civic_rep_len = info->data_len;
		break;
#endif /* WL_FTM_11K */

	case WL_FTM_EVENT_BURST_END:
		if (FTM_SESSION_TYPE_TB_NTB(sn)) {
			/* RTT sample from the current measurement */
			if ((sst->rtt_status == WL_FTM_E_OK) && (sst->num_rtt > 0u) &&
					sst->rtt.az && (sst->num_rtt <= sst->max_rtt)) {
				tlv_ids[num_tlvs++] = FTM_AZ_RTT_SAMPLE_TLV_ID;
				dig->az_rtt_sample = &sst->rtt.az[sst->num_rtt - 1u];
			}
		} else if (FTM_SESSION_IS_INITIATOR(sn)) {
			tlv_ids[num_tlvs++] = WL_FTM_TLV_ID_RTT_RESULT_V2;
			err = ftm_get_session_result(ftm, sn, &u.rtt, 0); /* no detail here */
			if (err != BCME_OK) {
				goto done;
			}
			/*
			 * Update 'u.rtt.num_rtt' here, so that ftm_iov_pack_rtt_result()
			 * will pack with RTT details in ftm_send_event() call path
			 */
			if (FTM_SESSION_IS_RTT_DETAIL(sn)) {
				u.rtt.num_rtt = sst->num_rtt;
			}
			dig->tlv_data.out.rtt_result.mc = &u.rtt;
		}
		break;

	case WL_FTM_EVENT_SESSION_END:
#ifdef FTM_11AZ
		if (FTM_11AZ_ENAB(ftm->wlc->pub) && FTM_SESSION_TYPE_TB_NTB(sn)) {
			wl_ftm_az_rtt_result_t *az_rp = &u.az_rtt;

			/* get az RTT result (no trailiing samples) */
			err = ftm_az_get_session_result(sn, az_rp);
			if (err != WL_FTM_E_OK) {
				goto done;
			}
			tlv_ids[num_tlvs++] = FTM_AZ_RTT_RESULT_TLV_ID;
			dig->tlv_data.out.rtt_result.az = az_rp;
		}
#endif /* FTM_11AZ */
		break;

	default:
		break;
	}

	/* append session status if no tlv id is specified */
	if (num_tlvs == 0) {
		tlv_ids[num_tlvs++] = WL_FTM_TLV_ID_SESSION_STATUS;
		err = ftm_get_session_status(ftm, sn, &u.status);
		if (err != BCME_OK) {
			goto done;
		}
		dig->tlv_data.out.session_status = &u.status;
	}

	/* calculate total length of TLVs */
	for (idx = 0; idx < num_tlvs; idx++) {
		uint16 tlv_id = tlv_ids[idx];
#ifdef WL_FTM_11K
		if ((tlv_id == WL_FTM_TLV_ID_LCI) || (tlv_id == WL_FTM_TLV_ID_CIVIC)) {
			/* lci/civic report */
			ASSERT(info->data);
			ASSERT(info->data_len > 0u);
			tlvs_len += ALIGN_SIZE(info->data_len, sizeof(uint32));
		} else
#endif /* WL_FTM_11K */
		{
			tlvs_len += ftm_event_get_tlv_len(sn, tlv_id);
		}
	}

	/* alloc event buffer */
	evt_len = OFFSETOF(wl_proxd_event_t, tlvs) + tlvs_len;
	event = MALLOCZ(FTM_OSH(ftm), evt_len);
	if (!event) {
		err = BCME_NORESOURCE;
		goto done;
	}

	ftm_send_event(ftm, event_type, sn, tlv_ids, num_tlvs,
		dig, bsscfg, info->addr, sn->status, evt_len, event);

	/* notify to internal modules with tlvs only */
	ftm_event_signal(ftm, info->event_type, sn, event->tlvs, tlvs_len);

done:
	if (event) {
		MFREE(FTM_OSH(ftm), event, evt_len);
	}
	return err;
}

/* send notification of a received frame */
void
ftm_notify_rx_ftmr(ftm_proto_ftmr_ai_t *ai)
{
	ftm_notify_info_t notify_info;
	ftm_session_t *sn = ai->sn;
	wlc_ftm_info_t *ftm = sn->ftm;
	wl_proxd_event_type_t evt = WL_FTM_EVENT_FTM_REQ;
	chanspec_t rx_cspec = D11RXHDR_ACCESS_VAL(&ai->wrxh->rxhdr, RxChan);
	FTM_INIT_SESSION_NOTIFY_INFO(&notify_info, sn,
	&ai->hdr->sa, evt, rx_cspec, ai->rspec, (const uint8 *)ai->req, ai->req_len);
	ftm_notify(ftm, sn->bsscfg, FTM_NOTIF_EVENT_TYPE, &notify_info);
}

#ifdef FTM_11AZ
void
ftm_notify_rx_lmr(ftm_proto_lmr_ai_t *ai)
{
	ftm_notify_info_t notify_info;
	ftm_session_t *sn = ai->sn;
	wlc_ftm_info_t *ftm = sn->ftm;
	wl_proxd_event_type_t evt = WL_FTM_EVENT_LMR_FRAME;
	chanspec_t rx_cspec = D11RXHDR_ACCESS_VAL(&ai->wrxh->rxhdr, RxChan);
	FTM_INIT_SESSION_NOTIFY_INFO(&notify_info, sn, &ai->hdr->sa, evt, rx_cspec,
	ai->rspec, (const uint8 *)ai->lmr, ai->lmr_len);
	ftm_notify(ftm, sn->bsscfg, FTM_NOTIF_EVENT_TYPE, &notify_info);
}
#endif /* FTM_11AZ */

void
ftm_notify(wlc_ftm_info_t *ftm, wlc_bsscfg_t *bsscfg,
	ftm_notify_t notif, ftm_notify_info_t *info)
{
	int err = BCME_OK;
	ftm_session_t *sn = NULL;

	ASSERT(FTM_VALID(ftm));

	BCM_REFERENCE(err);
	BCM_REFERENCE(info);

	if (bsscfg == NULL) {
		bsscfg = ftm->wlc->primary_bsscfg;
	}

	switch (notif) {
	case FTM_NOTIF_BSS_UP: /* fall through */
	case FTM_NOTIF_BSS_DOWN:
		if (!FTM_BSSCFG_FTM_ENABLED(ftm, bsscfg))
			break;
		if (notif == FTM_NOTIF_BSS_DOWN) {
			ftm_free_sessions(ftm, bsscfg, TRUE);
		} else {
			/* initialize default device address used by FTM */
			if (ETHER_ISNULLADDR(&ftm->ftm_cmn->dev_addr) &&
			    ftm->wlc->primary_bsscfg) {
				memcpy(&ftm->ftm_cmn->dev_addr,
				        &bsscfg->cur_etheraddr, ETHER_ADDR_LEN);
			}
		}
		break;
	case FTM_NOTIF_EVENT_TYPE:
		ASSERT(info);
		sn = info->sn;
		if (FTM_VALID_SESSION_STATE(sn) && FTM_VALID_SESSION(sn)) {
			if ((sn->bsscfg != bsscfg) || !info->addr ||
				(eacmp(&sn->config->cmn_burst->peer_mac, info->addr))) {
				err = WL_FTM_E_MISMATCH;
				break;
			}
			ftm_proto_notify(ftm, sn, info->event_type);
			err = ftm_session_event(ftm, bsscfg, sn, info);
		} else {
			err = ftm_event(ftm, bsscfg, info);
			ftm_event_signal(ftm, info->event_type, NULL, NULL, 0);
		}
		break;
	case FTM_NOTIF_NONE: /* fall through */
	default:
		err = BCME_UNSUPPORTED;
		break;
	}

	FTM_LOG_STATUS(ftm, err,
	        "wl%d: ftm_notify: bss index %d notif %d status %d\n", FTM_UNIT(ftm),
	        WLC_BSSCFG_IDX(bsscfg), notif, err);
}

/*
* This Pub API is used to update/setup BSSCFG that is
* to be used for sending out FTM events for the given session sid.
*/

int
wlc_ftm_set_session_event_bsscfg(wlc_ftm_info_t * ftm, wl_ftm_session_id_t sid,
	wlc_bsscfg_t * event_cfg)
{
	int err = BCME_OK;
	ftm_session_t *sn;
	sn = ftm_find_session_by_sid(ftm, sid);
	if (!sn) {
		err = WL_FTM_E_INVALID_SESSION;
		goto done;
	}
	sn->event_bsscfg = event_cfg;
done:
	FTM_LOG_STATUS(ftm, err, "wl%d: wlc_ftm_set_session_event_bsscfg:"
			" set event bsscfg for sid %d status %d\n",
			FTM_UNIT(ftm), sid, err);
	return err;

}

#ifdef WL_FTM_RANGE
int
wlc_ftm_event_register(wlc_ftm_info_t *ftm, wl_proxd_event_mask_t events,
	wlc_ftm_event_callback_t cb, void *cb_ctx)
{
	int err;

	ftm_info_cmn_t *ftm_cmn = ftm->ftm_cmn;
	ASSERT(FTM_VALID(ftm));
	BCM_REFERENCE(events);
	err = bcm_notif_add_interest(ftm_cmn->h_notif, (bcm_notif_client_callback)cb,
		cb_ctx);

	FTM_LOG_STATUS(ftm, err, "wl%d: wlc_ftm_event_register: status %d for events 0x%08x\n",
		FTM_UNIT(ftm), err, events);
	return err;
}

int
wlc_ftm_event_unregister(wlc_ftm_info_t *ftm,
	wlc_ftm_event_callback_t cb, void *cb_ctx)
{
	int err;
	ftm_info_cmn_t *ftm_cmn = ftm->ftm_cmn;
	ASSERT(FTM_VALID(ftm));
	err = bcm_notif_remove_interest(ftm_cmn->h_notif, (bcm_notif_client_callback)cb,
		cb_ctx);

	FTM_LOG_STATUS(ftm, err,
		"wl%d: wlc_ftm_event_unregister: status %d\n", FTM_UNIT(ftm), err);
	return err;
}
#endif /* WL_FTM_RANGE */
