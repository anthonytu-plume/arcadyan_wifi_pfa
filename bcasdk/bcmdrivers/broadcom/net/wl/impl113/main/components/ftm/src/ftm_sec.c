/*
 * Proxd FTM method security support. See twiki FineTimingMeasurement.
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
 * $Id: ftm_sec.c 879424 2026-09-22 21:34:34Z $
 */
#include "ftm_pvt.h"
#include "ftm_vs.h"
#include "wlc_keymgmt.h"
#include <sha2.h>

#ifdef WL_FTM_SECURITY

/* sltf key generation */
#define SLTF_KEYSEED_COOKIE		"Secure LTF key seed"
#define SLTF_KEYSEED_PFX_COOKIE_NUM	1u

#define SLTF_KEYS_EXPANSION_COOKIE	"Secure LTF Expansion"
#define SLTF_KEYS_PFX_COOKIE_NUM	2u
#define SLTF_KEYS_LEN			(FTM_SLTF_SAC_LEN + FTM_SLTF_KEY_LEN * 2) /* 272-bits */

#ifdef WL_PASN
static int
ftm_sec_start_pasn(ftm_session_t *sn)
{
	int err = BCME_OK;
	wlc_pasn_session_params_t params;
	wlc_info_t *wlc = sn->ftm->wlc;
	ftm_burst_t *burst;
	wl_ftm_session_flags_t sn_flags = 0u;

	burst = sn->config->cmn_burst;
	bzero(&params, sizeof(params));

	/* note: only initiator starts pasn */
	params.sid = PASN_SID_FTM_START + sn->sid;
	params.chanspec = burst->chanspec;
	params.cfg = sn->bsscfg;
	params.peer_addr = burst->peer_mac;
	params.local_addr = burst->cur_ether_addr;

	/* pasn override the policy (from user config) */
	params.flags = WLC_PASN_PARAM_FLAG_DEFAULT_PMKSA_POLICY;
	if (sn->ftm_state->flags & FTM_SESSION_LOCAL_RNM_MFPR) {
		params.flags |= WLC_PASN_PARAM_FLAG_RNM_MFPR;
	}

	/* get type specific sltf configuration from session */
	err = ftm_session_get_config_flags(sn, FTM_USER, &sn_flags);
	if (err != BCME_OK) {
		goto done;
	}
	if (sn_flags & WL_FTM_SESSION_FLAG_SEC_LTF_SUPPORTED) {
		params.flags |= WLC_PASN_PARAM_FLAG_SECURE_LTF_SUPPORTED;
	}

	/* start pasn */
	err = wlc_pasn_auth_start(wlc->pasn, &params);
	switch (err) {
		case BCME_OK:
		case WL_PASN_E_SESSION_IN_PROGRESS:
			err = WL_FTM_E_NOT_READY; /* okay, but not ready */
			break;
		case WL_PASN_E_PTK_EXISTS:
			err = BCME_OK;	/* have key */
			break;
		default:
			break;
	}

done:
	FTM_LOGSEC(sn->ftm, "wl%d.%d: ftm_sec_start_pasn: session idx %d status %d\n",
		FTM_UNIT(sn->ftm), WLC_BSSCFG_IDX(sn->bsscfg), sn->idx, err);
	return err;
}

static void
ftm_sec_pasn_cb(void *ctx, pasn_notif_data_t *evd)
{
	int err = BCME_OK;
	wlc_ftm_info_t *ftm = (wlc_ftm_info_t *)ctx;
	ftm_session_t *sn;
	wl_ftm_session_id_t sid;

	if (evd->event.len < sizeof (wl_pasn_event_t)) {
		err = BCME_BADLEN;
		goto done;
	}

	if (evd->event.sid < PASN_SID_FTM_START || evd->event.sid > PASN_SID_FTM_END) {
		goto done;
	}

	sid = evd->event.sid - PASN_SID_FTM_START;
	sn = ftm_find_session_by_sid(ftm, sid);
	if (!sn) {
		goto done;
	}

	switch (evd->event.type) {
	case WL_PASN_EVENT_DESTROYED:
		err = WL_FTM_E_CANCELED;
		break;
	case WL_PASN_EVENT_DONE:
		if (evd->status != BCME_OK) {
			err = evd->status;
		}
		break;
	default:
		break;
	}

	if (err != BCME_OK) {
		(void)ftm_fsm_session_stop(sn, err);
	} else {
		(void)ftm_fsm_session_ready(sn);
	}

done:
	FTM_LOGSEC(ftm, "wl%d: : ftm_sec_pasn_cb status %d\n",
		FTM_UNIT(ftm), err);
}
#endif /* WL_PASN */

/** @brief deinit sec entities in ftm scb cubby
 *
 * free up security entities in FTM scb cubby such as SLTF key
 *
 * @param[in]     *ftm     wlc_ftm_info_t ptr
 * @param[in,out] *ftm_scb FTM scb cubby
 * @return                 None
 */
void
ftm_sec_deinit_scb(wlc_ftm_info_t *ftm, ftm_scb_t *ftm_scb)
{
	if (ftm_scb) {
		if (ftm_scb->sltf_key && ftm_scb->sltf_key_len) {
			/* free SLTF keyseed */
			MFREE(FTM_OSH(ftm), ftm_scb->sltf_key, ftm_scb->sltf_key_len);
			ftm_scb->sltf_key_len = 0u;
		}
	}
}

/* FTM security module generates sltf-keyseed for the supplied hash type(AKM
 * dependent) and store it in SCB cubby of FTM
 */
static int
ftm_sec_generate_stlf_keyseed(ftm_scb_t *ftm_scb, kdk_notify_info_t *ki)
{
	bcm_const_xlvp_t pfx[SLTF_KEYSEED_PFX_COOKIE_NUM] = {{0}};
	uint npfx = 0;
	int err = BCME_OK;

	pfx[npfx].len = sizeof(SLTF_KEYSEED_COOKIE) - 1u;
	pfx[npfx++].data = (uint8 *)SLTF_KEYSEED_COOKIE;
	err = hmac_sha2(ki->kdk_hash_type, ki->kdk, ki->kdk_len, pfx, npfx,
		NULL, 0, ftm_scb->sltf_key, ftm_scb->sltf_key_len);
#if defined(DEBUG_SLTF_INFO)
	prhex("sltf_keyseed", ftm_scb->sltf_key, ftm_scb->sltf_key_len);
#endif /* DEBUG_SLTF_INFO */
	return err;
}

/* handle both generation and removal of sltf keyseed */
static int
ftm_sec_update_stlf_keyseed(wlc_ftm_info_t *ftm, scb_t *scb, kdk_notify_info_t *ki)
{
	ftm_scb_t *ftm_scb;
	int err = BCME_OK;

	ftm_scb = FTM_SCB(ftm, scb);
	if (ftm_scb) {
		/* free sltf key if kdk is removed */
		if (ftm_scb->sltf_key) {
			MFREE(ftm->wlc->osh, ftm_scb->sltf_key, ftm_scb->sltf_key_len);
			ftm_scb->sltf_key_len = 0;
			ftm_scb->sltf_key = NULL;
		}
	}
	if (!ki->kdk) {
		if (ftm_scb) {
			ftm_scb->sltf_key_len = 0;
			ftm_scb->flags &= ~FTM_SCB_FLAG_SLTF_KEY_VALID;
		}
		goto done;
	}

	/* lazy allocation */
	ftm_scb = ftm_scb_alloc(ftm, scb, NULL);
	if (!ftm_scb) {
		err = BCME_NOMEM;
		goto done;
	}

	if ((ftm_scb->sltf_key = MALLOCZ(FTM_OSH(ftm), ki->kdk_len)) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}
	ftm_scb->sltf_key_len = ki->kdk_len;

	/* generate sltf keyseed - resets sltf_counter when new keyseed is generated */
	err = ftm_sec_generate_stlf_keyseed(ftm_scb, ki);
	if (err != BCME_OK) {
		goto done;
	}
	ftm_scb->flags |= FTM_SCB_FLAG_SLTF_KEY_VALID;
	ftm_scb->sltf_hash_type = ki->kdk_hash_type;
done:
	FTM_LOGSEC(ftm, "wl%d: ftm_sec_update_stlf_keyseed: status %d\n",
		FTM_UNIT(ftm), err);
	return err;
}

/* KDK update call back function */
static void
ftm_sec_kdk_update(void *ctx, wlc_keymgmt_event_data_t *notif_data)
{
	wlc_ftm_info_t *ftm = (wlc_ftm_info_t *)ctx;
	scb_t *scb = NULL;
	kdk_notify_info_t *ki;
	int err = BCME_OK;

	BCM_REFERENCE(err);
	ASSERT(notif_data);
	if (notif_data != NULL) {
		ki = (kdk_notify_info_t *)notif_data->data;
		if (ki != NULL) {
			if ((scb = wlc_scbfind(ftm->wlc, notif_data->bsscfg,
				ki->peer_addr)) == NULL) {
				err = BCME_NOTFOUND;
				goto done;
			}
			err = ftm_sec_update_stlf_keyseed(ftm, scb, ki);
		}
	}
done:
	FTM_LOGSEC(ftm, "wl%d: : ftm_sec_kdk_update status %d\n",
		FTM_UNIT(ftm), err);
}

/**
 * @brief check whether session supports SLTF
 *
 * test SLTF support capability of local and peer device.
 * a session support SLTF when both local and peer device support it.
 *
 * @param[in] *sn session pointer
 * @return        TRUE if both local and peer support SLTF
 */
bool
ftm_sec_is_sltf_supported_session(ftm_session_t *sn)
{
	wl_ftm_session_flags_t sn_flags;
	bool supported = FALSE;

	if (!FTM_SESSION_TYPE_TB_NTB(sn)) {
		goto done;
	}

	if (ftm_session_get_config_flags(sn, FTM_USER, &sn_flags) == WL_FTM_E_OK) {
		if ((sn_flags & WL_FTM_SESSION_FLAG_SEC_LTF_SUPPORTED) &&
				(sn->ftm_state->flags & FTM_SESSION_PEER_SLTF_SUPPORT)) {
			/* both local and peer support SLTF */
			supported = TRUE;
		}
	}

done:
	return supported;
}

/**
 * @brief check kdk availability
 *
 * This function checks for kdk readiness by evaluating local and peer sltf support
 * in assoicated and un-associated cases.
 *
 * @param[in] *sn session pointer
 *
 * @return        WL_FTM_E_OK or error code
 */
int
ftm_sec_check_kdk_ready(ftm_session_t *sn)
{
	wlc_info_t *wlc = sn->ftm->wlc;
	int err = WL_FTM_E_OK;

	if (ftm_sec_is_sltf_supported_session(sn)) {
		/* check KDK ready */
		if (sn->scb) {
			kdk_hash_type_t kdk_hash_type;
			uint16 kdk_len;
			scb_t *scb = sn->scb;

			/* check KDK */
			kdk_hash_type = wlc_keymgmt_get_kdk_hash_type(wlc->keymgmt,
				scb->bsscfg, &scb->ea);
			kdk_len = wlc_keymgmt_get_kdk_len(wlc->keymgmt, scb->bsscfg, &scb->ea);
			if ((kdk_hash_type == HASH_NONE) || (kdk_len == 0u)) {
				err = WL_FTM_E_KDK_NOT_READY;
			}
		} else {
			/* not associated nor pasn established? */
			err = WL_FTM_E_NO_SCB;
		}
	}

	return err;
}

/**
 * @brief ensure sltf keyseed readiness.
 *
 * check for availability of sltf keyseed. If unavailable and kdk still exists, regenerate keyseed
 *
 * @param[in] *sn session pointer
 *
 * @return        WL_FTM_E_OK or error code
 */
int
ftm_sec_prep_sltf_keyseed(ftm_session_t *sn)
{
	wlc_ftm_info_t *ftm = sn->ftm;
	wlc_info_t *wlc = sn->ftm->wlc;
	ftm_scb_t *ftm_scb;
	kdk_notify_info_t ki;
	uint8 *kdk = NULL;
	scb_t *scb = sn->scb;
	int err = WL_FTM_E_OK;

	/* check key seed */
	if (scb) {
		ftm_scb = ftm_scb_alloc(ftm, scb, NULL);
		if (!ftm_scb) {
			err = BCME_NORESOURCE;
			goto done;
		}
		/* if sltf keyseed is valid, continue on generating sltf keys */
		if (FTM_SCB_SLTF_KEY_VALID(ftm_scb)) {
			goto done;
		} else { /* check for KDK */
			err = ftm_sec_check_kdk_ready(sn);
			if (err != WL_FTM_E_OK) {
				err = WL_FTM_E_KDK_NOT_READY;
				goto done;
			} else { /* regenrate key seed */
				ki.kdk_hash_type = wlc_keymgmt_get_kdk_hash_type(wlc->keymgmt,
					scb->bsscfg, &scb->ea);
				ki.kdk_len = wlc_keymgmt_get_kdk_len(wlc->keymgmt,
					scb->bsscfg, &scb->ea);
				if ((kdk = MALLOCZ(wlc->osh, ki.kdk_len)) == NULL) {
					err = BCME_NOMEM;
					goto done;
				}
				err = wlc_keymgmt_get_kdk(wlc->keymgmt,
					scb->bsscfg,  &scb->ea, kdk);
				if (err != WL_FTM_E_OK) {
					goto done;
				}
				ki.kdk = kdk;
				err = ftm_sec_update_stlf_keyseed(ftm, scb,
					(kdk_notify_info_t *)&ki);
				if (err != WL_FTM_E_OK) {
					goto done;
				}
			}
		}
	} else {
		err = WL_FTM_E_NO_SCB;
		goto done;
	}
done:
	if (kdk) {
		MFREE(wlc->osh, kdk, ki.kdk_len);
	}
	FTM_LOGSEC(ftm, "wl%d: : ftm_sec_prep_sltf_keyseed status %d\n", FTM_UNIT(ftm), err);
	return err;
}

int
ftm_sec_check_rx_policy(wlc_ftm_info_t *ftm, ftm_session_t *sn,
	const dot11_management_header_t *hdr)
{
	uint16 fc;
	uint8 cat;
	int err = WL_FTM_E_SEC_POLICY;

	fc = ltoh16(hdr->fc);
	if (fc & FC_WEP) { /* protected frame */
		/* before we can use iv_len, we need to update it based on whether
		 * we have a key. we must have a key or we would not have received this
		 * encrypted frame. check if the key is ready and if not, fail the check.
		 * and then use the iv_len to determine the category and enforce policy.
		 */
		err = ftm_sec_key_ready(sn);
		if (err != BCME_OK) {
			goto done;
		}

		cat = *(((const uint8 *)(hdr + 1)) + sn->ftm_state->iv_len);
		if (!FTM_SESSION_SECURE(sn) ||
			((cat != DOT11_ACTION_CAT_PFT) && (cat != DOT11_ACTION_CAT_PDPA))) {
			goto done;
		}
	} else {  /* unprotected frame, no iv */
		cat = *(const uint8 *)(hdr + 1);
		if (FTM_SESSION_SECURE(sn) || (cat != DOT11_ACTION_CAT_PUBLIC)) {
			goto done;
		}
	}

	err = BCME_OK;

done:
	FTM_LOGSEC(ftm, "wl%d.%d: ftm_sec_check_rx_policy: session idx %d status %d\n",
		FTM_UNIT(ftm), WLC_BSSCFG_IDX(sn->bsscfg), sn->idx, err);
	return err;
}

/** @brief  utility function to get sltf info
 *
 * @param[in] *sn session pointer
 *
 * @return        Pointer to sltf info or NULL
 */
static ftm_sltf_info_t*
ftm_sec_get_sltf_info(ftm_session_t *sn)
{
	return sn->ftm_state->sltf_info;
}

/** @brief  utility function to get sltf key info for a given key info index
 *
 * @param[in] *sn      session pointer
 * @param[in] idx      index of SLTF key info
 * @param[in,out] *err status code
 *
 * @return             Pointer to desired sltf key info or NULL
 */
ftm_sltf_key_info_t*
ftm_sec_get_sltf_key_info(ftm_session_t *sn, ftm_sltf_key_info_index_t idx, int *err)
{
	ftm_sltf_info_t *si = ftm_sec_get_sltf_info(sn);

	if (!si) {
		*err = WL_FTM_E_NO_SLTF_INFO;
		goto fail;
	}

	if (idx >= si->num_keys) {
		*err = WL_FTM_E_BAD_KEY_INFO_IDX;
		goto fail;
	}

	*err = WL_FTM_E_OK;
	return &si->sltf_key_info[idx];

fail:
	return NULL;
}

/** @brief  utility function to get sltf validation sac for a given key info index
 *
 * @param[in] *sn      session pointer
 * @param[in] idx      index of SLTF key info
 * @param[in,out] *err status code
 *
 * @return             SAC pointer
 */
const uint8*
ftm_sec_get_sltf_sac(ftm_session_t *sn, ftm_sltf_key_info_index_t idx, int *err)
{
	ftm_sltf_key_info_t *ki;

	ki = ftm_sec_get_sltf_key_info(sn, idx, err);
	if (ki && (*err == WL_FTM_E_OK)) {
		return (const uint8 *)ki->sac;
	}
	return NULL;
}

/** @brief  utility function to fill sltf validation sac into the passed buffer
 *
 * @param[in] *sn      session pointer
 * @param[in] idx      index of SLTF key info
 * @param[in,out] *buf write sac info the buffer
 * @param[in] buf_len  buffer len
 *
 * @return             WL_FTM_E_OK or error code
 */
int
ftm_sec_fill_sltf_sac(ftm_session_t *sn, ftm_sltf_key_info_index_t idx,
	uint8 *buf, uint buf_len)
{
	int err = WL_FTM_E_OK;
	ftm_sltf_key_info_t *ki = NULL;

	if (buf_len != DOT11_FTM_SLTF_PARAMS_SAC_LEN) {
		err = BCME_BADLEN;
		goto done;
	}

	ki = ftm_sec_get_sltf_key_info(sn, idx, &err);
	if (err != WL_FTM_E_OK) {
		goto done;
	}
	if (memcpy_s(buf, buf_len,
			ki->sac, sizeof(ki->sac)) != BCME_OK) {
		err = BCME_BADLEN;
		goto done;
	}

done:
	FTM_LOGSEC(sn->ftm, "ftm_sec_fill_sltf_sac: ki->flags: 0x%04x, err = %d\n",
		ki ? ki->flags : 0u, err);
	return err;
}

/** @brief  utility function to fill sltf counter into the passed buffer
 *
 * @param[in] *sn      session pointer
 * @param[in] idx      index of SLTF key info
 * @param[in,out] *buf write sltf counter info the buffer
 * @param[in] buf_len  buffer len
 *
 * @return             WL_FTM_E_OK or error code
 */
int
ftm_sec_fill_sltf_counter(ftm_session_t *sn, ftm_sltf_key_info_index_t idx,
	uint8 *buf, uint buf_len)
{
	int err = WL_FTM_E_OK;
	ftm_sltf_key_info_t *ki = NULL;

	ki = ftm_sec_get_sltf_key_info(sn, idx, &err);
	if (err != WL_FTM_E_OK) {
		goto done;
	}

	if (buf_len != DOT11_FTM_SLTF_PARAMS_SLTF_COUNTER_LEN) {
		err = BCME_BADLEN;
		goto done;
	}
	ftm_htol48_ua_store(ki->sltf_counter, buf);

done:
	FTM_LOGSEC(sn->ftm, "ftm_sec_fill_sltf_counter: SLTF counter: %llu, err = %d\n",
		ki ? ki->sltf_counter : 0u, err);
	return err;
}

/** @brief  utility function to check integrity of sltf counter
 * should be processed at ISTA end only
 *
 * @param[in] *sn      session pointer
 * @param[in] idx      index of SLTF key info*
 * @param[in] *buf     sltf_counter received from FTM/LMR frame
 * @param[in] buf_len  buffer len
 *
 * @return             WL_FTM_E_OK or error code
 */
int
ftm_sec_validate_sltf_counter(ftm_session_t *sn, ftm_sltf_key_info_index_t idx,
	const uint8 *buf, uint buf_len)
{
	ftm_sltf_key_info_t *ki = NULL;
	ftm_scb_t *ftm_scb;
	uint64 rx_sltf_counter;
	int err = WL_FTM_E_OK;

	ki = ftm_sec_get_sltf_key_info(sn, idx, &err);
	if (err != WL_FTM_E_OK) {
		goto done;
	}

	if (buf_len != DOT11_FTM_SLTF_PARAMS_SLTF_COUNTER_LEN) {
		err = BCME_BADLEN;
		goto done;
	}
	rx_sltf_counter = ftm_ltoh48_ua(buf);

	FTM_LOGSEC(sn->ftm, "wl%d: ftm_sec_validate_sltf_counter: "
		"RX SLTF counter: %llu, SLTF counter: %llu\n",
		FTM_UNIT(sn->ftm), rx_sltf_counter, ki->sltf_counter);

	/*
	 * Validate counter with the last generated key info
	 * if matched, store this validated counter in scb context
	 */
	if (memcmp(&rx_sltf_counter, &ki->sltf_counter,
			DOT11_FTM_SLTF_PARAMS_SLTF_COUNTER_LEN) != 0) {
		if (rx_sltf_counter < ki->sltf_counter) {  /* check for replayed counter */
			FTM_ERR(("wl%d: ftm_sec_validate_sltf_counter: "
				"RX counter %llu >= scb counter %llu\n", FTM_UNIT(sn->ftm),
				rx_sltf_counter, ki->sltf_counter));
			err = WL_FTM_E_INVALID_SLTF_COUNTER;
			goto done;
		}
		/*
		 * TODO: (sltf_counter > ftm_scb->sltf_counter)
		 * generated not in sync, need to re-generate and update keys
		 */
	}

	/* Update scb's counter with validated counter */
	ftm_scb = FTM_SCB(sn->ftm, sn->scb);
	ftm_scb->sltf_counter = ki->sltf_counter;

done:
	return err;
}

/** @brief  utility function to validate sltf sac - validation sac or measurment sac
 *
 * @param[in] *sn      pointer to session
 * @param[in,out] *buf SAC received from FTM/LMR frame
 * @param[in] buf_len  buffer len
 *
 * @return   WL_FTM_E_OK or error code
 */
int
ftm_sec_validate_sltf_sac(ftm_session_t *sn, ftm_sltf_key_info_index_t idx,
	ftm_sac_type_t sac_type, const uint8 *buf, uint buf_len)
{
	ftm_sltf_key_info_t *ki = NULL;
	int err = WL_FTM_E_OK;

	if (buf_len != DOT11_FTM_SLTF_PARAMS_SAC_LEN) {
		err = BCME_BADLEN;
		goto done;
	}
	ki = ftm_sec_get_sltf_key_info(sn, idx, &err);
	if (err != WL_FTM_E_OK) {
		goto done;
	}

#ifdef PROXR_CTT
	printf("[CE] %s: RX SAC: %02x %02x, SAC: %02x %02x\n",
		(sac_type == FTM_SAC_TYPE_VALIDATION) ? "Validation" : "Measurement",
		buf[0], buf[1], ki->sac[0], ki->sac[1]);
#endif /* PROXR_CTT */

	if (!memcmp(buf, ki->sac, DOT11_FTM_SLTF_PARAMS_SAC_LEN)) {
		/* SAC validated */
		if (sac_type == FTM_SAC_TYPE_VALIDATION) {
			ki->flags |= FTM_SLTF_KEYS_VALID_SAC;
		} else {
			ki->flags |= FTM_SLTF_KEYS_MEAS_SAC;
		}
	} else {
		/* SAC mismatch */
		if (sac_type == FTM_SAC_TYPE_VALIDATION) {
			err = WL_FTM_E_VALID_SAC_MISMATCH;
		} else {
			err = WL_FTM_E_MEAS_SAC_MISMATCH;
		}
	}

done:
	FTM_LOGSEC(sn->ftm, "ftm_sec_validate_sltf_sac: idx: %u, type: %u, err = %d\n",
		idx, sac_type, err);
	return err;
}

/** @brief  secure LTF key generation function
 *
 * SAC, rSTA and iSTA sltf_keys for constructing LMR/FTM frames
 * Secure-LTF-bits-I2R = KDF-Hash-Length(Secure-LTF-Key-Seed, "Secure LTF Expansion",
 * SAC || Secure-LTF-Counter)
 * Length is equal to 272 (bits)
 * SAC = L(SAC-and-LTF-Keys, 0, 16)
 * ista-ltf-key = L(SAC-and-LTF-Keys, 16, 128)
 * rsta-ltf-key = L(SAC-and-LTF-Keys, 144, 128)
 *
 * @param[in] *ftm_scb ftm scb cubby that holds secure ltf key seed information
 * @param[in,out]  *ki pointer to sltf key info to copy generated key data
 *
 * @return   status code
 */
int
ftm_sec_generate_sltf_keys(ftm_scb_t *ftm_scb, ftm_sltf_key_info_t *ki)
{
	bcm_const_xlvp_t pfx[SLTF_KEYS_PFX_COOKIE_NUM] = {{0}};
	uint npfx = 0;
	uint8 sltf_cntr_temp[FTM_SLTF_COUNTER_LEN] = {0};
	uint8 sltf_keys[SLTF_KEYS_LEN] = {0};
	int err = BCME_OK;

	pfx[npfx].len = sizeof(SLTF_KEYS_EXPANSION_COOKIE) - 1u;
	pfx[npfx++].data = (uint8 *)SLTF_KEYS_EXPANSION_COOKIE;

	pfx[npfx].len = FTM_SLTF_COUNTER_LEN;
	/* Store the high order bytes first */
	ftm_swap48_ua_store(ki->sltf_counter, sltf_cntr_temp);
	pfx[npfx++].data = sltf_cntr_temp;

	/* Generate sltf keys */
	err = hmac_sha2_n(ftm_scb->sltf_hash_type, ftm_scb->sltf_key, ftm_scb->sltf_key_len,
		pfx, npfx, NULL, 0, sltf_keys, sizeof(sltf_keys));
	if (err == BCME_OK) {
#ifdef PROXR_CTT
		prhex("[CE] SLTF Keyseed", (const uint8 *)ftm_scb->sltf_key,
			ftm_scb->sltf_key_len);
		printf("  Key expension cookie: \"%s\"\n", SLTF_KEYS_EXPANSION_COOKIE);
		printf("  SLTF counter: 0x%04x%08x\n", (uint32)(ki->sltf_counter >> 32),
			(uint32)(ki->sltf_counter & 0xffffffff));
		prhex("[CE] SLTF keys", (const uint8 *)sltf_keys, sizeof(sltf_keys));
#endif /* PROXR_CTT */
		/* sac */
		if ((err = memcpy_s(ki->sac, FTM_SLTF_SAC_LEN, sltf_keys,
			FTM_SLTF_SAC_LEN)) != BCME_OK) {
			goto done;
		}
		/* key generation sac failure */
		if (ltoh16_ua(ki->sac) == 0) {
			err = WL_FTM_E_VALID_SAC_GEN_FAIL;
			goto done;
		}
		/* ista_ltf_key */
		if ((err = memcpy_s(ki->ista_ltf_key, FTM_SLTF_KEY_LEN,
			sltf_keys + FTM_SLTF_SAC_LEN, FTM_SLTF_KEY_LEN)) != BCME_OK) {
			goto done;
		}
		/* rsta_ltf_key */
		if ((err = memcpy_s(ki->rsta_ltf_key, FTM_SLTF_KEY_LEN,
			sltf_keys + (FTM_SLTF_SAC_LEN + FTM_SLTF_KEY_LEN),
			FTM_SLTF_KEY_LEN)) != BCME_OK) {
			goto done;
		}
#if defined(DEBUG_SLTF_INFO)
		FTM_PRINTF(("SEC:counter %llx\n", ki->sltf_counter));
		prhex("SEC:SAC", ki->sac, FTM_SLTF_SAC_LEN);
		prhex("SEC:ista", ki->ista_ltf_key, FTM_SLTF_KEY_LEN);
		prhex("SEC:rsta", ki->rsta_ltf_key, FTM_SLTF_KEY_LEN);
#endif /* DEBUG_SLTF_INFO */
	}
done:
	return err;
}

/** @brief  Generate initial set of keys from RSTA and ISTA
 *
 * rsta: requires keys for filling sltf ie params of FTM frame
 * ista: requires keys to write to hardware
 *
 * @param[in] *sn     pointer to session
 * @param[in] *params sltf counter required for generation of keys at ISTA end
 *
 * @return            status code
 */
int
ftm_sec_generate_initial_sltf_key_info(ftm_session_t *sn, const dot11_ftm_sltf_params_t *params)
{
	ftm_scb_t *ftm_scb;
	ftm_sltf_key_info_t *ki = NULL;
	int err = WL_FTM_E_OK;

	err = ftm_sec_prep_sltf_keyseed(sn);
		if (err != WL_FTM_E_OK) {
		goto done;
	}

	ki = ftm_sec_get_sltf_key_info(sn, FTM_SLTF_KEY_INFO_NEXT_IDX, &err);
	if (err != WL_FTM_E_OK) {
		goto done;
	}

	if (sn->scb) {
		ftm_scb = FTM_SCB(sn->ftm, sn->scb);
	} else {
		err = WL_FTM_E_NO_SCB;
		goto done;
	}

	/* rsta */
	if (FTM_SESSION_IS_TARGET(sn)) {
		/* use incremented SCB counter */
		ki->sltf_counter = ++(ftm_scb->sltf_counter);
	}
	/* ista */
	else if (FTM_SESSION_IS_INITIATOR(sn)) {
		/* reject non-monotonic SLTF counter from RSTA (replay) */
		if (ftm_ltoh48_ua(params->sltf_counter) <= ftm_scb->sltf_counter) {
			err = BCME_REPLAY;
			goto done;
		}
		ftm_scb->sltf_counter = ftm_ltoh48_ua(params->sltf_counter);
		/* copy scb's to key info to generate key */
		ki->sltf_counter = ftm_scb->sltf_counter;
	}

	/* GENERATE */
	err = ftm_sec_generate_sltf_keys(ftm_scb, ki);
	if (err) {
		goto done;
	}

	/* succesful key generation */
	ki->flags |= FTM_SLTF_KEYS_VALID;

done:
	FTM_LOGSEC(sn->ftm,
		"wl%d.%d: ftm_sec_generate_initial_sltf_key_info: session idx %d status %d\n",
		FTM_UNIT(sn->ftm), WLC_BSSCFG_IDX(sn->bsscfg), sn->idx, err);
	return err;
}

/** @brief  Generate next set of keys
 *
 * should be called only at preparation for next measurement
 *
 * @param[in] *sn pointer to session
 *
 * @return        status code
 */
int
ftm_sec_generate_next_sltf_key_info(ftm_session_t *sn)
{
	ftm_scb_t *ftm_scb;
	ftm_sltf_key_info_t *ki = NULL;
	int err = WL_FTM_E_OK;

	err = ftm_sec_prep_sltf_keyseed(sn);
	if (err != WL_FTM_E_OK) {
		goto done;
	}

	ki = ftm_sec_get_sltf_key_info(sn, FTM_SLTF_KEY_INFO_NEXT_IDX, &err);
	if (err != WL_FTM_E_OK) {
		goto done;
	}

	if (sn->scb) {
		ftm_scb = FTM_SCB(sn->ftm, sn->scb);
		bzero(ki, sizeof(*ki)); /* clear next key */

		if (FTM_SESSION_IS_TARGET(sn)) {
			/* use incremented SCB counter */
			ki->sltf_counter = ++(ftm_scb->sltf_counter);
		} else {
			/* take SCB counter reference and increment +1 */
			ki->sltf_counter = ftm_scb->sltf_counter + 1;
		}
		err = ftm_sec_generate_sltf_keys(ftm_scb, ki);
		if (err) {
			goto done;
		}
		/* key generation is succesful */
		ki->flags |= FTM_SLTF_KEYS_VALID;
		if (FTM_DBG_SEC_ON(sn->ftm)) {
			FTM_LOGSEC(sn->ftm,
				"wl%d.%d: ftm_sec_generate_next_sltf_key_info:"
				" session idx %d cntr %llx ki->flags %x\n",
				FTM_UNIT(sn->ftm), WLC_BSSCFG_IDX(sn->bsscfg), sn->idx,
				ki->sltf_counter, ki->flags);
		}
	} else {
		err = WL_FTM_E_NO_SCB;
	}
done:
	FTM_LOGSEC(sn->ftm,
		"wl%d.%d: ftm_sec_generate_next_sltf_key_info: session idx %d status %d\n",
		FTM_UNIT(sn->ftm), WLC_BSSCFG_IDX(sn->bsscfg), sn->idx, err);
	return err;
}

static void
ftm_sec_km_cb(void *ctx, wlc_keymgmt_event_data_t *evd)
{
	wlc_ftm_info_t *ftm = (wlc_ftm_info_t *)ctx;
	wlc_key_info_t ki = {0};
	ftm_session_t *sn = NULL;
	ftm_session_state_t *sst;

	switch (evd->event) {
	case WLC_KEYMGMT_EVENT_KDK_UPDATE:
		(void)ftm_sec_kdk_update(ftm, evd);
		break;
	case WLC_KEYMGMT_EVENT_KEY_UPDATED:
	case WLC_KEYMGMT_EVENT_KEY_DESTROY:
		(void)wlc_key_get_info(evd->key, &ki);
		sn = ftm_find_session_by_peer(ftm, &ki.addr, WL_FTM_SESSION_FLAG_SECURE);
		break;
	default:
		break;
	}
	if (!sn) {
		goto done;
	}

	sst = sn->ftm_state;
	if (ki.algo == CRYPTO_ALGO_OFF) {
		if (FTM_SESSION_SECURE(sn) && !(sst->flags & FTM_SESSION_KEY_WAIT)) {
			ftm_fsm_session_stop(sn, WL_FTM_E_SEC_NOKEY); /* key lost */
		}
	} else {
		ftm_fsm_session_ready(sn);	/* key available */
	}

done:;
}

int
BCMATTACHFN(ftm_sec_notif_register)(wlc_ftm_info_t *ftm)
{
	wlc_info_t *wlc = ftm->wlc;
	int err;

#ifdef WL_PASN
	/* register pasn notification callback */
	if (PASN_ENAB(wlc->pub)) {
		/* register only once since pasn noticiation list is common across slices */
		err = wlc_pasn_notif_register(wlc->pasn, 0u,
			(ftm_sec_pasn_cb), ftm);
		if (err != BCME_OK) {
			goto done;
		}
	}
#endif /* WL_PASN */

	/* register keymgmt noficiation callback */
	err = wlc_keymgmt_event_register(wlc->keymgmt,
		WLC_KEYMGMT_EVENT_KEY_UPDATED,
		(ftm_sec_km_cb), (void *)ftm);

#ifdef WL_PASN
done:
#endif /* WL_PASN */
	return err;
}

void
BCMATTACHFN(ftm_sec_notif_unregister)(wlc_ftm_info_t *ftm)
{
	wlc_info_t *wlc = ftm->wlc;

#ifdef WL_PASN
	if (PASN_ENAB(wlc->pub)) {
		(void)wlc_pasn_notif_unregister(wlc->pasn,
			(ftm_sec_pasn_cb), ftm);
	}
#endif /* WL_PASN */

	if (wlc->keymgmt) {
		(void)wlc_keymgmt_event_unregister(wlc->keymgmt,
			WLC_KEYMGMT_EVENT_KEY_UPDATED,
			(ftm_sec_km_cb), (void*)ftm);
	}
}

/* initialize session security. note: FTM_SESSION_SECURE(sn) is
 * also initialized from rx(ftmr) or iov. we can update it, but
 * not downgrade it.
 * A session is secure if
 * - the bsscfg is secure
 * or
 * - a key exists (TB/NTB)
 * or
 * - RNM MFP protection is required.
 */
int
ftm_sec_init_session(ftm_session_t *sn)
{
	int err = BCME_OK;
	bool bss_secure;
	bool set_sec = FALSE;

	bss_secure = FTM_BSSCFG_SECURE(sn->ftm, sn->bsscfg);

	/* if bss is secure, all 11az sessions are secure */
	if (bss_secure && FTM_SESSION_TYPE_TB_NTB(sn)) {
		set_sec = TRUE;
		goto done;
	}

	if (FTM_SESSION_TYPE_TB_NTB(sn)) {
		/* tb/ntb security applies if there is a key */
		if (sn->scb && SCB_MFP(sn->scb)) {
			wlc_key_info_t key_info = {0};

			(void)wlc_keymgmt_get_tx_key(sn->ftm->wlc->keymgmt,
				sn->scb, sn->bsscfg, &key_info);
			if (key_info.algo != CRYPTO_ALGO_OFF) {
				set_sec = TRUE;
				goto done;
			}
		}
	}

	set_sec = (sn->ftm_state->flags & FTM_SESSION_LOCAL_RNM_MFPR) != 0;

done:
	if (err == BCME_OK) {
		if (FTM_SST_FL2_ISSET(sn->ftm_state, UNPROTECTED_AZ_FTMR_BW20)) {
			/* Allow unsecured session for unprotected FTMR with ranging BW20
			 * unless URNM-MFPR is mandated for all BWs.
			 */
#ifdef WL_FTM_SECURITY
			bool urnm_mfpr = wpa_rsnxe_cap_isset(sn->bsscfg->ext_rsn_cap,
				DOT11_EXT_RSN_CAP_URNM_MFPR);
			bool urnm_mfpr_x20 = wpa_rsnxe_cap_isset(sn->bsscfg->ext_rsn_cap,
				DOT11_EXT_RSN_CAP_URNM_MFPR_X20);

			if (urnm_mfpr && !urnm_mfpr_x20) {
				if (set_sec) {
					FTM_COMMON_CONFIG(sn)->flags |= WL_FTM_SESSION_FLAG_SECURE;
				}
			} else {
				FTM_COMMON_CONFIG(sn)->flags &= ~WL_FTM_SESSION_FLAG_SECURE;
			}
#else
			FTM_COMMON_CONFIG(sn)->flags &= ~WL_FTM_SESSION_FLAG_SECURE;
#endif /* WL_FTM_SECURITY */
		} else if (set_sec) {
			FTM_COMMON_CONFIG(sn)->flags |= WL_FTM_SESSION_FLAG_SECURE;
		}
#ifdef LOCR2_CTT
		WL_PRINT(("[CE] ftm_sec_init_session: WL_FTM_SESSION_FLAG_SECURE: %u\n",
			!!(FTM_COMMON_CONFIG(sn)->flags & WL_FTM_SESSION_FLAG_SECURE)));
#endif /* LOCR2_CTT */
	}

	FTM_LOG(sn->ftm, "%s: err:%d set_sec:%d secure_session:%d \n",
		__FUNCTION__, err, set_sec, FTM_SESSION_SECURE(sn));

	return err;
}

int
ftm_sec_stop_session(ftm_session_t *sn)
{
	int ret = WL_FTM_E_OK;
#ifdef MFP
	wlc_info_t *wlc = sn->bsscfg->wlc;
#endif /* MFP */

	if (!FTM_SESSION_SECURE(sn) || !BSSCFG_INFRA_STA_OR_AP(sn->bsscfg)) {
		goto end;
	}

	switch (sn->status) {
		/* Currently this error code is used on exhausting max retry attempts */
		case WL_FTM_E_TIMEOUT:
		/* Fall through */

		case WL_FTM_E_OFF_CHAN:
#ifdef MFP
			/* Trigger SA query if peer is not responding.
			 *
			 * RSTA is not expected to come here if it cannot
			 * decrypt the FTMR, but RSTA can come here if peer
			 * does not ACK FTMs.
			 */
			if (FTM_SESSION_NEG_STARTED(sn) && !FTM_SESSION_NEG_DONE(sn)) {
				wlc_mfp_start_sa_query(wlc->mfp, sn->bsscfg, sn->scb);
			}
#endif /* MFP */
			break;

		default:
			break;
	}

end:
	FTM_LOG(sn->ftm, "wl%d: ftm_sec_stop_session: status: %d, is_session_secure: %d\n",
		FTM_UNIT(sn->ftm), sn->status, FTM_SESSION_SECURE(sn));
	return ret;
}

static bool
ftm_sec_need_pasn(ftm_session_t *sn)
{
	bool need = FALSE;

	/* no pasn initiation on rsta */
	if (!FTM_SESSION_IS_INITIATOR(sn)) {
		goto done;
	}

	if (!ftm_session_is_associated_peer(sn)) {
		ftm_session_state_t *sst = sn->ftm_state;
		bool peer_mfpr = (sst->flags & FTM_SESSION_PEER_RNM_MFPR) != 0;
		bool local_mfpr = (sst->flags & FTM_SESSION_LOCAL_RNM_MFPR) != 0;
		need = peer_mfpr || local_mfpr;
	}

done:
	return need;
}

static wlc_key_t *
ftm_sec_get_key_info(ftm_session_t *sn, wlc_key_info_t *ki)
{
	wlc_key_t *scb_key = NULL;

	if (!sn->scb) {
		/* look for scb for peer mac */
		sn->scb = ftm_get_bss_scb(sn->bsscfg, &sn->user_config->cmn_burst->peer_mac);
		FTM_INFO(("%s: sid %d sn->scb = %p\n",
			__FUNCTION__, sn->sid, sn->scb));
	}

	if (sn->scb) {
		wlc_keymgmt_t *km = sn->ftm->wlc->keymgmt;
		scb_key = wlc_keymgmt_get_tx_key(km, sn->scb, sn->bsscfg, ki);
	}
	return scb_key;
}

int ftm_sec_key_ready(ftm_session_t *sn)
{
	wlc_key_info_t ki = {0, };
	int err = BCME_OK;
	bool ista = FTM_SESSION_IS_INITIATOR(sn);

#ifdef LOCR2_CTT
	if (ista && ftm_is_test_mode_flags_set(sn->ftm, WL_FTM_TEST_MODE_FLAG_NOMFP)) {
		WL_PRINT(("[CE] ftm_sec_key_ready: WL_FTM_TEST_MODE_FLAG_NOMFP "
			"clears WL_FTM_SESSION_FLAG_SECURE\n"));
		FTM_COMMON_CONFIG((sn))->flags &= ~WL_FTM_SESSION_FLAG_SECURE;
		goto done;
	}
#endif /* LOCR2_CTT */

	/* check for key */
	(void)ftm_sec_get_key_info(sn, &ki);

	if (ki.algo != CRYPTO_ALGO_OFF) {
		/* cache iv/icv len for tb/ntb use */
		sn->ftm_state->iv_len = ki.iv_len;
		sn->ftm_state->icv_len = ki.icv_len;
		err = WL_FTM_E_OK;
		goto done;
	}

	/* make no attempt to setup key on target */
	if (!ista) {
		err = WL_FTM_E_SEC_NOKEY;
		goto done;
	}

	if (sn->ftm_state->sched_res & FTM_SESSION_KEY_WAIT) {
		/* already scheduled */
		err = WL_FTM_E_NOT_READY;
		goto done;
	}

#ifdef LOCR2_CTT
	if (ftm_is_test_mode_flags_set(sn->ftm, WL_FTM_TEST_MODE_FLAG_NOMFP)) {
		WL_PRINT(("[CE] ftm_sec_key_ready: WL_FTM_TEST_MODE_FLAG_NOMFP "
			"clears WL_FTM_SESSION_FLAG_SECURE\n"));
		FTM_COMMON_CONFIG((sn))->flags &= ~WL_FTM_SESSION_FLAG_SECURE;
		goto done;
	}
#endif /* LOCR2_CTT */

	/* need to schedule key setup if required and not already scheduled.
	 * note that PASN is scheduled if ranging to a different peer than
	 * the AP the STA is associated with.
	*/
	if (ftm_sec_need_pasn(sn)) {
		FTM_COMMON_CONFIG(sn)->flags |= WL_FTM_SESSION_FLAG_SECURE;
#ifdef WL_PASN
		if (BSSCFG_IS_PASN(sn->bsscfg)) {
			err = ftm_sec_start_pasn(sn);
		} else
#endif /* WL_PASN */
		{
			err = BCME_UNSUPPORTED;
		}

		if (err != WL_FTM_E_NOT_READY) {
			goto done; /* have keys or error */
		}
	}

	/* without pasn or pasn is in progress */
	sn->ftm_state->sched_res |= FTM_SESSION_KEY_WAIT;
	err = WL_FTM_E_NOT_READY;

done:
	if (err == BCME_OK) { /* done waiting */
		sn->ftm_state->flags &= ~FTM_SESSION_KEY_WAIT;
	}
	return err;
}

/* check for a key and encrypt the frame when applicable */
int
ftm_sec_prep_tx_mpdu(ftm_session_t *sn, void *pkt)
{
	int err = BCME_OK;
	wlc_key_t *scb_key = NULL;
	wlc_key_info_t ki = {0, };

	/* check for key */
	scb_key = ftm_sec_get_key_info(sn, &ki);
	if (ki.algo == CRYPTO_ALGO_OFF) {
		goto done;
	}
	err = wlc_key_prep_tx_mpdu(scb_key, pkt, NULL);
	if (err != BCME_OK) {
		goto done;
	}
done:
	return err;
}
#endif /* WL_FTM_SECURITY */
