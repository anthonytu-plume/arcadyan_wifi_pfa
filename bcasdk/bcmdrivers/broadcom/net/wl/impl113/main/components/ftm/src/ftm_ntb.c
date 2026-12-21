/*
 * FTM NTB method support.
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
 * $Id: ftm_ntb.c 866784 2026-01-23 18:36:24Z $
 */

#include "ftm_pvt.h"
#include "ftm_hal_sn.h"
#include "ftm_tb_ntb.h"
#include "ftm_tunables.h"

/* Helper structure to allocate NTB and TB/NTB config as a contiguous block */
typedef struct ntb_cfg_alloc_block {
	ftm_ntb_session_config_t ntb_config;
	ftm_tb_ntb_session_config_t tb_ntb_config;
} ntb_cfg_alloc_block_t;

static const ftm_session_methods_t *ftm_ntb_get_methods(void);
static const ftm_session_hal_methods_t*ftm_ntb_get_hal_methods(void);
static const ftm_iov_methods_t *ftm_ntb_get_iovar_methods(void);

enum ftm_ntb_meas_timeout_type {
	FTM_NTB_MEAS_TIMEOUT_ISTA		= 0u, /* start a measurement as NTB ISTA */
	FTM_NTB_MEAS_TIMEOUT_RSTA		= 1u, /* wait for a measurement as NTB RSTA */
	FTM_NTB_MEAS_TIMEOUT_RSTA_SOUNDING	= 2u  /* received NDPA as NTB RSTA */
};
typedef uint8 ftm_ntb_meas_timeout_type_t;
static int ftm_ntb_schedule_meas_timeout(ftm_session_t *sn, ftm_ntb_meas_timeout_type_t type);

static int ftm_ntb_start_meas_ista(ftm_session_t *sn);
static int ftm_ntb_start_meas_rsta(ftm_session_t *sn);

#ifdef FTM_11AZ_FRAMES_DEBUG
static void ftm_ntb_dump_config(wlc_ftm_info_t *ftm, ftm_ntb_session_config_t *ntb_config);
static void ftm_ntb_dump_ndpa(wlc_ftm_info_t *ftm, const dot11_ranging_ndpa_t *ndpa);
#else /* !FTM_11AZ_FRAMES_DEBUG */
#define ftm_ntb_dump_config(...)
#define ftm_ntb_dump_ndpa(...)
#endif /* !FTM_11AZ_FRAMES_DEBUG */

#ifdef FTM_11AZ_BYPASS_FTM
static int ftm_ntb_bypass_ftm_process_ftm(ftm_proto_ftm_ai_t *ai);
#endif /* FTM_11AZ_BYPASS_FTM */

/*
 * NTB specific config/session alloc and free functions
 */

/* allocate type specific config for NTB session */
static ftm_ntb_session_config_t*
ftm_ntb_alloc_config(wlc_ftm_info_t *ftm, ftm_session_t *sn)
{
	ftm_ntb_session_config_t *cfg;
	uint cfg_sz = sizeof(ntb_cfg_alloc_block_t);

	if (sn) {
		sn->config_type_size = cfg_sz;
	}

	cfg = MALLOCZ(FTM_OSH(ftm), cfg_sz);
	if (cfg) {
		/* set common config pointer */
		cfg->tb_ntb_config = &((ntb_cfg_alloc_block_t *)cfg)->tb_ntb_config;
	}

	return cfg;
}

/* copy NTB session config from src to dst */
static void
ftm_ntb_copy_config(ftm_ntb_session_config_t *src, ftm_ntb_session_config_t * dst)
{
	/* copy ntb specific params */
	*dst = *src;
	/* reset pointer to common config */
	dst->tb_ntb_config = &((ntb_cfg_alloc_block_t *)dst)->tb_ntb_config;
	/* copy common config */
	*dst->tb_ntb_config = *src->tb_ntb_config;
}

/* allocate and initialize NTB default configuration */
int
BCMATTACHFN(ftm_ntb_init_default_config)(wlc_ftm_info_t *ftm)
{
	ftm_info_cmn_t *ftm_cmn = ftm->ftm_cmn;
	ftm_config_t *def_cfg = ftm_cmn->def_config[FTM_TYPE_IDX(NTB)];
	ftm_ntb_session_config_t *ntb_def_cfg;
	int err = WL_FTM_E_OK;

	ASSERT(def_cfg && def_cfg->cmn_config && def_cfg->cmn_burst);
	ASSERT(def_cfg->type_config == NULL); /* not initialized yet */

	ntb_def_cfg = ftm_ntb_alloc_config(ftm, NULL);
	if (!ntb_def_cfg) {
		err = BCME_NOMEM;
		goto done;
	}
	def_cfg->type_config = (ftm_type_config_t *)ntb_def_cfg;
	ntb_def_cfg->iovar_fn = ftm_ntb_get_iovar_methods();

	/* initialize TB/NTB common config */
	ftm_tb_ntb_init_default_config(ftm, ntb_def_cfg->tb_ntb_config);

	/* initialize NTB specific config */
	FTM_INIT_INTVL(&ntb_def_cfg->min_delta, FTM_NTB_SN_DEFAULT_MIN_DELTA_US,
		WL_FTM_TMU_MICRO_SEC);
	FTM_INIT_INTVL(&ntb_def_cfg->max_delta, FTM_NTB_SN_DEFAULT_MAX_DELTA_MS,
		WL_FTM_TMU_MILLI_SEC);
	ntb_def_cfg->tb_ntb_config->flags |= FTM_NTB_SN_DEFAULT_FLAGS;

	/* override common default configuration */

	/* initialize number of measurement.
	 * NTB session performs single measurement per burst.
	 * schedule n+1 burst for additional measurement regarding delayed LMR
	 */
	def_cfg->cmn_burst->num_meas = FTM_TB_NTB_SN_DEFAULT_NUM_MEAS;
	def_cfg->cmn_config->num_burst = def_cfg->cmn_burst->num_meas + 1u;

	/* session continue to next measurement after a measurement timeout.
	 * session will be stopped after consecutive timeouts
	 */
	def_cfg->cmn_config->flags |= WL_FTM_SESSION_FLAG_CONT_ON_BURST_ERR;

	/* IFTMR/IFTM retry delay */
	FTM_INIT_INTVL(&def_cfg->cmn_burst->retry_intvl,
		FTM_AZ_TUNABLE(ftm, iftm_retry_delay), WL_FTM_TMU_MICRO_SEC);

done:
	ftm_ntb_dump_config(ftm, ntb_def_cfg);
	return err;
}

/* free NTB default configuration */
void
BCMATTACHFN(ftm_ntb_free_default_config)(wlc_ftm_info_t *ftm)
{
	ftm_config_t *def_cfg = ftm->ftm_cmn->def_config[FTM_TYPE_IDX(NTB)];
	ftm_ntb_session_config_t *ntb_def_cfg;

	if (def_cfg) {
		ntb_def_cfg = (ftm_ntb_session_config_t *)def_cfg->type_config;
		if (ntb_def_cfg) {
			/* free default config with ntb_cfg_alloc_block_t as size */
			MFREE(ftm->wlc->osh, ntb_def_cfg, sizeof(ntb_cfg_alloc_block_t));
		}
		MFREE(ftm->wlc->osh, def_cfg, sizeof(*def_cfg));
	}
}

/* free type specific config/state of NTB session */
static void
ftm_ntb_free_session(ftm_session_t *sn)
{
	wlc_ftm_info_t *ftm = sn->ftm;
	ftm_ntb_session_config_t *cfg;
	uint cfg_sz = sizeof(ntb_cfg_alloc_block_t);

	if (sn->config && sn->config->type_config) {
		cfg = (ftm_ntb_session_config_t *)sn->config->type_config;
		MFREE(FTM_OSH(ftm), cfg, cfg_sz);
		sn->config->type_config = NULL;
	}

	if (sn->user_config && sn->user_config->type_config) {
		cfg = (ftm_ntb_session_config_t *)sn->user_config->type_config;
		MFREE(FTM_OSH(ftm), cfg, cfg_sz);
		sn->user_config->type_config = NULL;
	}

	/* deinit session state */
	ftm_tb_ntb_deinit_session_state(sn);
}

/* allocate and initialize session config/methods for NTB session */
int
ftm_ntb_create_session(ftm_session_t *sn)
{
	wlc_ftm_info_t *ftm = sn->ftm;
	ftm_config_t *def_cfg = ftm->ftm_cmn->def_config[FTM_TYPE_IDX(NTB)];
	ftm_ntb_session_config_t *ntb_cfg;
	int err = WL_FTM_E_OK;

	*sn->user_config->cmn_config = *def_cfg->cmn_config;
	*sn->user_config->cmn_burst = *def_cfg->cmn_burst;

	/* alloc user config */
	if (!sn->user_config->type_config) {
		ntb_cfg = ftm_ntb_alloc_config(ftm, sn);
		if (!ntb_cfg) {
			err = BCME_NOMEM;
			goto done;
		}
		sn->user_config->type_config = (ftm_type_config_t *)ntb_cfg;
	}
	/* copy default config to user config */
	ftm_ntb_copy_config((ftm_ntb_session_config_t *)def_cfg->type_config,
		(ftm_ntb_session_config_t *)sn->user_config->type_config);

	/* alloc current config */
	if (!sn->config->type_config) {
		ntb_cfg = ftm_ntb_alloc_config(ftm, sn);
		if (!ntb_cfg) {
			err = BCME_NOMEM;
			goto done;
		}
		sn->config->type_config = (ftm_type_config_t *)ntb_cfg;
	}

	/* type specific method */
	sn->methods = ftm_ntb_get_methods();
	sn->hal_methods = ftm_ntb_get_hal_methods();

	/* get scheduler */
	err = ftm_resolve_scheduler(sn);
	if (err != WL_FTM_E_OK) {
		goto done;
	}

	/* init type specific counter */
	err = ftm_tb_ntb_init_az_counters(sn);
	if (err != WL_FTM_E_OK) {
		goto done;
	}

	/* NTB session created */
	sn->ftm_type = WL_FTM_TYPE_NTB;
	sn->config->cmn_config->flags |= WL_FTM_SESSION_FLAG_NTB;

done:
	if (err != WL_FTM_E_OK) {
		/* clean up partial allocation */
		ftm_ntb_free_session(sn);
	}
	FTM_LOG(sn->ftm, "ftm_ntb_create_session: sid:%u, err = %d\n", sn->sid, err);
	return err;
}

/*
 * NTB specific build routines for element/sub-element/action frames
 */

/* get NTB specific frame length required to build FTMR/FTM and NDPA frame */
static uint
ftm_ntb_get_frame_info(ftm_session_t *sn, ftm_frame_type_t type,
	dot11_action_frmhdr_t *acthdr)
{
	uint len = 0;

	if (type == FTM_FRAME_TYPE_NDPA) {
		ASSERT(FTM_SESSION_IS_INITIATOR(sn));
		len = sizeof(dot11_ctl_header_t) +
			sizeof(dot11_ranging_ndpa_t) +
			FTM_NDPA_STA_INFO_SIZE;
		if (FTM_SN_CFG_SLTF_SECURED(sn)) {
			len += FTM_NDPA_STA_INFO_SIZE;
		}
	} else {
		len = ftm_tb_ntb_get_frame_info(sn, type, acthdr);

		if (((type == FTM_FRAME_TYPE_FTM_REQ) &&
				!(sn->ftm_state->flags & FTM_SESSION_FTM1_RCVD)) ||
				(type == FTM_FRAME_TYPE_FTM)) {
			len += sizeof(dot11_ftm_ntb_subelmt_t);
		}
	}
	return len;
}

/* fill NTB specific sub-element of ranging params element */
static int
ftm_ntb_fill_ranging_ntb_subelmt(ftm_session_t *sn, uint8 *buf, uint16 buf_len, uint16 *out_len)
{
	ftm_ntb_session_config_t *ntb_config = FTM_NTB_SN_CFG(sn, FTM_CURRENT);
	dot11_ftm_ntb_subelmt_t *subelmt = (dot11_ftm_ntb_subelmt_t *)buf;
	int err = WL_FTM_E_OK;

	if (buf_len < sizeof(*subelmt)) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}

	subelmt->id = RANGING_PARAMS_NTB_SUB_ELT_ID;
	subelmt->len = DOT11_FTM_NTB_SUBELMT_FIXED_SIZE;

	/* time between measurements */
	FTM_SET_TLV_DATA(subelmt, SUBELMT_NTB_MIN_DELTA_MEAS,
		FTM_INTVL2USEC(&ntb_config->min_delta) / 100u); /* in 100 us unit */
	FTM_SET_TLV_DATA(subelmt, SUBELMT_NTB_MAX_DELTA_MEAS,
		FTM_INTVL2MSEC(&ntb_config->max_delta) / 10u); /* in 10 ms unit */
	/* TODO: R2I/I2R TX Power */

	*out_len = sizeof(*subelmt);

done:
	return err;
}

/* fill ranging params element for NTB session */
static int
ftm_ntb_fill_ranging_params(ftm_session_t *sn, int req_err,
	uint8 *buf, uint16 buf_len, uint16 *out_len)
{
	dot11_ftm_ranging_params_t *params = (dot11_ftm_ranging_params_t *)buf;
	uint16 len;
	int err = WL_FTM_E_OK;

	/* fill fixed fields of ranging params element */
	err = ftm_tb_ntb_fill_ranging_params(sn, req_err, params, buf_len, &len);
	if (err != WL_FTM_E_OK) {
		goto done;
	}
	buf += len;
	buf_len -= len;
	*out_len = len;

	/* fill NTB specific sub-element */
	err = ftm_ntb_fill_ranging_ntb_subelmt(sn, buf, buf_len, &len);
	if (err != WL_FTM_E_OK) {
		goto done;
	}
	params->len += len; /* len of appended sub-element */
	buf += len;
	buf_len -= len;
	*out_len += len;

	/* fill NTB SLTF sub-element */
	err = ftm_tb_ntb_fill_sltf_subelmt(sn, buf, buf_len, &len);
	if (err != WL_FTM_E_OK) {
		goto done;
	}
	params->len += len; /* len of appended sub-element */
	*out_len += len;

	/* TODO: fill vendor specific sub-element */

done:
	return err;
}

/* fill contents of FTMR frame as NTB ISTA session */
static int
ftm_ntb_fill_ftmr(ftm_session_t *sn, void *pkt, uint8 *body, uint body_len,
	ratespec_t *ratespec)
{
	wlc_ftm_info_t *ftm = sn->ftm;
	dot11_ftm_req_t *ftm_req;
	uint16 len;
	int err = WL_FTM_E_OK;

	if (sn->ftm_state->flags & FTM_SESSION_FTM1_SENT) {
		/* FTMR/terminate does NOT use this method */
		FTM_INFO(("wl%d: %s: sid:%u FTMR retry \n", FTM_UNIT(ftm),
			__FUNCTION__, sn->sid));
	}

	/* FTMR fixed params */
	ftm_req = (dot11_ftm_req_t *)body;
	ftm_req->trigger = DOT11_PUB_ACTION_FTM_REQ_TRIGGER_START;
	body += sizeof(*ftm_req);
	body_len -= sizeof(*ftm_req);

	/* zero out after FTMR fixed params */
	bzero(body, body_len);

#ifdef WL_FTM_11K
	/* LCI, Civic request */
	ftm_proto_fill_lci_req(sn, &body, &body_len);
	ftm_proto_fill_civic_req(sn, &body, &body_len);
#endif /* WL_FTM_11K */

	/* fill ranging params element including sub-elements */
	err = ftm_ntb_fill_ranging_params(sn, WL_FTM_E_OK, body, body_len, &len);
	if (err != WL_FTM_E_OK) {
		goto done;
	}
	ASSERT(body_len == len);

	/* default to 0 so ftm_tx will resolve accordingly */
	*ratespec = 0u;

	if (FTM_DBG_PKT_ON(ftm)) {
		prhex("FTMR", PKTDATA(FTM_OSH(ftm), pkt), PKTLEN(FTM_OSH(ftm), pkt));
	}

done:
	FTM_LOG_STATUS(ftm, err, "wl%d: ftm_ntb_fill_ftmr: sid:%u, err = %d\n",
		FTM_UNIT(ftm), sn->sid, err);
	return err;
}

/* fill contents of FTM frame as NTB RSTA session */
static int
ftm_ntb_fill_ftm(ftm_session_t *sn, void *pkt, int req_err, uint8 *body, uint body_len,
	ratespec_t *ratespec)
{
	wlc_ftm_info_t *ftm = sn->ftm;
	dot11_ftm_t *ftm_rsp;
	uint16 len;
	int err = WL_FTM_E_OK;

	ASSERT(body_len >= sizeof(*ftm_rsp));

	if (sn->ftm_state->flags & FTM_SESSION_FTM1_SENT) {
		/* FTM/terminate does NOT use this method */
		err = WL_FTM_E_BAD_STATE;
		goto done;
	}

	/* FTM fixed params */
	ftm_rsp = (dot11_ftm_t *)body;
	bzero(&ftm_rsp->dialog, sizeof(dot11_ftm_t) - OFFSETOF(dot11_ftm_t, dialog));
	/* TODO: revisit dialog token in FTM from RSTA */
	ftm_rsp->dialog = 1;
	body += sizeof(*ftm_rsp);
	body_len -= sizeof(*ftm_rsp);

	/* zero out after FTM fixed params */
	bzero(body, body_len);

#ifdef WL_FTM_11K
	/* LCI, Civic report */
	ftm_proto_fill_lci(ftm, sn, &body, &body_len);
	ftm_proto_fill_civic(ftm, sn, &body, &body_len);
#endif /* WL_FTM_11K */

#ifdef WL_FTM_TSF_SYNC
	/* FTM sync info comes before ranging params */
	err = ftm_proto_add_tsync(sn, &body, &body_len);
	if (err != WL_FTM_E_OK) {
		goto done;
	}
#endif /* WL_FTM_TSF_SYNC */

	/* fill ranging params element including sub-elements */
	err = ftm_ntb_fill_ranging_params(sn, req_err, body, body_len, &len);
	if (err != WL_FTM_E_OK) {
		goto done;
	}
	body += len;
	body_len -= len;

	/* fill secure LTF params element */
	if (FTM_SN_CFG_SLTF_SECURED(sn)) {
		err = ftm_tb_ntb_fill_sltf_params(sn, FTM_FRAME_TYPE_FTM, body, body_len, &len);
		if (err != WL_FTM_E_OK) {
			goto done;
		}
		body_len -= len;
	}
	ASSERT(body_len == 0u);

	if (FTM_DBG_PKT_ON(ftm)) {
		prhex("FTM", PKTDATA(FTM_OSH(ftm), pkt), PKTLEN(FTM_OSH(ftm), pkt));
	}

#ifdef WL_FTM_SECURITY
	if (ftm_rsp->category != DOT11_ACTION_CAT_PUBLIC) {
		/* prep MPDU of FTM before LMR to keep PN in order */
		err = ftm_sec_prep_tx_mpdu(sn, pkt);
		if (err != WL_FTM_E_OK) {
			goto done;
		}
		if (FTM_DBG_PKT_ON(ftm)) {
			prhex("FTM enc", PKTDATA(FTM_OSH(ftm), pkt), PKTLEN(FTM_OSH(ftm), pkt));
		}
	}
#endif /* WL_FTM_SECURITY */

	/* get ready for the 1st measurement */
	if (req_err == WL_FTM_E_OK) {
		ftm_session_az_state_t *az_sst = FTM_SESSION_AZ_STATE(sn);

		if (az_sst->meas_ready & FTM_AZ_MEAS(ACTIVE)) {
			/* ISTA might miss FTM and retransmit FTMR
			 * clear measurement state before starting measurement
			 */
			err = ftm_tb_ntb_clear_meas_state(sn);
			if (err != WL_FTM_E_OK) {
				goto done;
			}
		}

		/* prep measurement only if negotiation is successful */
		az_sst->meas_timeout_cnt = 0u;
		err = ftm_ntb_start_meas_rsta(sn);
	}

	/* default to 0 so ftm_tx will resolve accordingly */
	*ratespec = 0u;

done:
	FTM_LOG_STATUS(sn->ftm, err, "wl%d: ftm_ntb_fill_ftm: sid:%u, err = %d\n",
		FTM_UNIT(sn->ftm), sn->sid, err);
	return err;
}

/* calculate NDPA frame duration (for entire TXOP) */
static uint16
ftm_ntb_calc_ndpa_duration(ftm_session_t *sn, uint nltf, bool i2r_lmr)
{
	ftm_session_state_t *sst = sn->ftm_state;
	uint16 sifs = SIFS_DURATION; /* per band SIFS? */
	uint16 dur, lmr_dur;
	uint mac_frm_len;

	/* Calculate duration of TXOP including NDPs/LMRs including SIFSs */

	/* duration for 1 SIFS after NDPA (Not including durtation of NDPA PPDU) */
	dur = sifs;

	/* duration for ranging NDP (I2R NDP + R2I NDP + 2 x SIFS) */
	dur += (FTM_HE_RANGING_NDP_DURATION_CTE + sifs) * 2u;
	dur += FTM_RANGING_NDP_DURATION_FACTOR * nltf;

	/* duration for R2I LMR */
	mac_frm_len = ftm_ntb_get_frame_info(sn, FTM_FRAME_TYPE_LMR, NULL);
	mac_frm_len += DOT11_MGMT_HDR_LEN + DOT11_FCS_LEN;
	mac_frm_len += sst->iv_len + sst->icv_len;
	lmr_dur = ftm_tb_ntb_calc_lmr_frame_time(sn, mac_frm_len, FTM_LMR_RSPEC);
	if (i2r_lmr) {
		/* duration for 1 SIFS + I2R LMR */
		lmr_dur += sifs + lmr_dur;
	}
	dur += lmr_dur;

	return dur;
}

/**
 * @brief fill NDPA STA info (AID == 2043)
 *
 * fill ranging NDPA STA info field with AID11 is equal to 2008.
 * STA info carry the SAC for NTB SLTF measurement.
 *
 * @param[in] *sn      ftm session pointer
 * @param[in] *buf     buffer to fill in STA info
 * @param[in] buf_len  length of buffer
 * @return             WL_FTM_E_OK or error code
 */
static int
ftm_ntb_fill_ndpa_sta_info_aid_2043(ftm_session_t *sn, uint8 *buf, uint16 buf_len)
{
	const uint8 *sac;
	int err = WL_FTM_E_OK;

	BCM_REFERENCE(err);

	if (buf_len < FTM_NDPA_STA_INFO_SIZE) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}

#ifdef WL_FTM_SECURITY
	sac = ftm_sec_get_sltf_sac(sn, FTM_SLTF_KEY_INFO_CURR_IDX, &err);
	if (err != WL_FTM_E_OK) {
		goto done;
	}
#endif /* WL_FTM_SECURITY */

	/* fill STA info (AID == 2043) */
	FTM_SET_BUF_VAL(buf, NDPA_STA_INFO_AID, FTM_NDPA_STA_INFO_SAC_AID2043);
	FTM_SET_BUF_VAL(buf, NDPA_STA_INFO_SAC, ltoh16_ua(sac));
	FTM_SET_BUF_VAL(buf, NDPA_STA_INFO_DISAMB, FTM_NDPA_STA_INFO_DISAMB);

done:
	return WL_FTM_E_OK;
}

/* fill NDPA frame as NTB ISTA */
static int
ftm_ntb_fill_ndpa(ftm_session_t *sn, uint8 *body, uint16 body_len, uint16 *out_len)
{
	ftm_tb_ntb_session_config_t *tb_ntb_cfg = FTM_TB_NTB_CMN_CFG(sn, FTM_CURRENT);
	ftm_session_az_state_t *az_sst = FTM_SESSION_AZ_STATE(sn);
	dot11_ctl_header_t *hdr;
	dot11_ranging_ndpa_t *ndpa;
	uint8 *sta_info;
	uint16 nltf, tot_len;
	uint8 i2r_nsts, r2i_nsts, i2r_rep, r2i_rep;
	int err = WL_FTM_E_OK;

	/* 802.11 header + NDPA body */
	tot_len = sizeof(*hdr) + OFFSETOF(dot11_ranging_ndpa_t, sta_info);
	if (body_len < tot_len) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}
	hdr = (dot11_ctl_header_t *)body;
	ndpa = (dot11_ranging_ndpa_t *)(body + sizeof(*hdr));

	/* calculate # of LTF */
	i2r_rep = tb_ntb_cfg->max_i2r_rep;
	r2i_rep = tb_ntb_cfg->max_r2i_rep;
	if (tb_ntb_cfg->format_bw <= FTM_BW_80) {
		i2r_nsts = tb_ntb_cfg->max_i2r_sts_leq_80;
		r2i_nsts = tb_ntb_cfg->max_r2i_sts_leq_80;
	} else {
		i2r_nsts = tb_ntb_cfg->max_i2r_sts_gt_80;
		r2i_nsts = tb_ntb_cfg->max_r2i_sts_gt_80;
	}
	nltf = (i2r_nsts * FTM_REP_CFG_TO_MULTIPLIER(i2r_rep)) +
			(r2i_nsts * FTM_REP_CFG_TO_MULTIPLIER(r2i_rep));

	/* NDPA ctrl frame header */
	hdr->fc = FC_CTL_NDPA;
	hdr->durid = ftm_ntb_calc_ndpa_duration(sn, nltf,
		(tb_ntb_cfg->flags & WL_FTM_SESSION_FLAG_INITIATOR_RPT) ? TRUE : FALSE);
	hdr->ra = sn->config->cmn_burst->peer_mac;
	hdr->ta = sn->config->cmn_burst->cur_ether_addr;

	/* Sounding dialog token */
	az_sst->sounding_token++;
	if (az_sst->sounding_token > FTM_SOUNDING_DIALOG_TOKEN_MAX) {
		az_sst->sounding_token = 0u;
	}
	ndpa->dialog_token = (az_sst->sounding_token << DOT11_NPDA_TOKEN_SHIFT) |
		DOT11_NDPA_TYPE_RANGING;
	sta_info = ndpa->sta_info;

	/* STA info per STA */
	err = ftm_tb_ntb_fill_ndpa_sta_info_aid_lt2008(sn,
		sta_info, (body_len - tot_len),
		i2r_nsts, r2i_nsts, i2r_rep, r2i_rep);
	if (err != WL_FTM_E_OK) {
		goto done;
	}
	tot_len += FTM_NDPA_STA_INFO_SIZE;
	sta_info += FTM_NDPA_STA_INFO_SIZE;

	if (FTM_SN_CFG_SLTF_SECURED(sn)) {
		/* STA info for NTB SLTF SAC */
		err = ftm_ntb_fill_ndpa_sta_info_aid_2043(sn, sta_info, (body_len - tot_len));
		if (err != WL_FTM_E_OK) {
			goto done;
		}
		tot_len += FTM_NDPA_STA_INFO_SIZE;
	}

	*out_len = tot_len;

	ftm_ntb_dump_ndpa(sn->ftm, (const dot11_ranging_ndpa_t *)ndpa);

done:
	if (err != WL_FTM_E_OK) {
		FTM_LOG_STATUS(sn->ftm, err, "wl%d: ftm_ntb_fill_ndpa: failed = %d\n",
			FTM_UNIT(sn->ftm), err);
	}
	return err;
}

/*
 * NTB specific parse/process routines for element/sub-element/frames
 */

/* parse NTB specific sub-element */
static int
ftm_ntb_parse_ranging_ntb_subelmt(ftm_ntb_session_config_t *ntb_config,
	const dot11_ftm_ntb_subelmt_t *subelmt)
{
	int err = WL_FTM_E_OK;

	if (subelmt->len < DOT11_FTM_NTB_SUBELMT_FIXED_SIZE) {
		err = WL_FTM_E_IE_BADLEN;
		goto done;
	}

	/* Min time between measurement */
	FTM_INIT_INTVL(&ntb_config->min_delta,
		FTM_GET_TLV_DATA64(subelmt, SUBELMT_NTB_MIN_DELTA_MEAS) * 100u,
		WL_FTM_TMU_MICRO_SEC);
	/* Max time between measurement */
	FTM_INIT_INTVL(&ntb_config->max_delta,
		FTM_GET_TLV_DATA64(subelmt, SUBELMT_NTB_MAX_DELTA_MEAS) * 10u,
		WL_FTM_TMU_MILLI_SEC);
	/* TODO: R2I/I2R Tx Power fields */

done:
	return err;
}

/* parse ranging params element and update config */
static int
ftm_ntb_parse_ranging_params(ftm_ntb_session_config_t *ntb_config,
	const uint8 *body, uint16 body_len, uint8 *status)
{
	const dot11_ftm_ranging_params_t *params;
	const bcm_tlv_t *tlv;
	const uint8 *subelmts;
	uint8 subelmts_len;
	int err = WL_FTM_E_OK;

	/* find ranging parameters element */
	tlv = ftm_parse_tlvs_dot11_subelmt(body, body_len, EXT_MNG_RANGING_PARAMS_ID, TRUE,
		DOT11_FTM_RANGING_PARAMS_MIN_LEN, &subelmts, &subelmts_len);
	if (!tlv) {
		/* ranging params element not found */
		err = WL_FTM_E_IE_NOTFOUND;
		goto done;
	}

	params = (const dot11_ftm_ranging_params_t *)tlv;
	if (params->len < DOT11_FTM_RANGING_PARAMS_MIN_LEN) {
		/* too short for ranging params */
		err = WL_FTM_E_IE_BADLEN;
		goto done;
	}

	if (status) {
		/* status field of ranging params */
		*status = FTM_GET_EXT_TLV_DATA(params, RNG_STATUS);
	}

	/* parse TB/NTB common part of ranging params */
	err = ftm_tb_ntb_parse_ranging_params(ntb_config->tb_ntb_config, params);
	if (err != WL_FTM_E_OK) {
		goto done;
	}

	if (!subelmts || (subelmts_len < TLV_HDR_LEN)) {
		/* no sub-element */
		err = WL_FTM_E_IE_NOTFOUND;
		goto done;
	}

	/* find NTB specific sub-element */
	tlv = bcm_parse_tlvs_dot11(subelmts, subelmts_len,
		RANGING_PARAMS_NTB_SUB_ELT_ID, FALSE);
	if (tlv) {
		/* parse NTB specific sub-element */
		err = ftm_ntb_parse_ranging_ntb_subelmt(ntb_config,
			(const dot11_ftm_ntb_subelmt_t *)tlv);
	} else {
		/* no NTB specific sub-element */
		err = WL_FTM_E_IE_NOTFOUND;
	}
	if (err != WL_FTM_E_OK) {
		goto done;
	}

	/* find SLTF sub-element */
	tlv = bcm_parse_tlvs_dot11(subelmts, subelmts_len,
		RANGING_PARAMS_SLTF_SUB_ELT_ID, FALSE);
	if (tlv) {
		/* parse SLTF sub-element */
		err = ftm_tb_ntb_parse_ranging_sltf_subelmt(ntb_config->tb_ntb_config,
			(const dot11_ftm_sltf_subelmt_t *)tlv);
	}

	/* TODO: parse vendor specific sub-element */

done:
	return err;
}

/* process FTMR by validating peer config against local */
static int
ftm_ntb_validate_ftmr(ftm_session_t *sn, ftm_ntb_session_config_t *ntb_config,
	ftm_ntb_session_config_t *peer_ntb_config)
{
	int err;

	/* TB/NTB common process */
	err = ftm_tb_ntb_process_ftmr(sn, ntb_config->tb_ntb_config,
		peer_ntb_config->tb_ntb_config);
	if (err != WL_FTM_E_OK) {
		goto done;
	}

	/* NTB specific process */
	if (FTM_INTVL2MSEC(&peer_ntb_config->min_delta) >
			FTM_INTVL2MSEC(&ntb_config->max_delta)) {
		/* min delta of peer(ISTA) is larger than max delta of local(RSTA) */
		err = WL_FTM_E_INCAPABLE;
		goto done;
	}
	if ((FTM_INTVL2MSEC(&peer_ntb_config->min_delta) >
			FTM_INTVL2MSEC(&ntb_config->min_delta))) {
		/* adjust min delta to match the peer's */
		FTM_INIT_INTVL(&ntb_config->min_delta,
			FTM_INTVL2USEC(&peer_ntb_config->min_delta),
			WL_FTM_TMU_MICRO_SEC);
	}

done:
	ftm_ntb_dump_config(sn->ftm, ntb_config);
	return err;
}

/* handle RX FTMR from NTB ISTA as RSTA */
static int
ftm_ntb_process_ftmr(ftm_proto_ftmr_ai_t *ai)
{
	ftm_session_t *sn = ai->sn;
	ftm_ntb_session_config_t *ntb_config;
	ftm_ntb_session_config_t *peer_ntb_config;
	ntb_cfg_alloc_block_t peer_config;
	const uint8 *body = (const uint8 *)ai->req;
	uint16 body_len = ai->req_len;
	int err = WL_FTM_E_OK;

	ASSERT(sn);

	/* pass over the FTMR fixed parameters */
	body += sizeof(dot11_ftm_req_t);
	body_len -= sizeof(dot11_ftm_req_t);

	ntb_config = FTM_NTB_SN_CFG(sn, FTM_CURRENT);
	peer_ntb_config = (ftm_ntb_session_config_t *)&peer_config;
	peer_ntb_config->tb_ntb_config = &peer_config.tb_ntb_config;

	/* configure session as target role */
	sn->config->cmn_config->flags |= WL_FTM_SESSION_FLAG_TARGET;
	sn->config->cmn_config->flags |= WL_FTM_SESSION_FLAG_NTB;
	sn->config->cmn_config->flags &= ~WL_FTM_SESSION_FLAG_INITIATOR;
	sn->config->cmn_config->flags |= WL_FTM_SESSION_FLAG_AUTO_BURST;
	sn->config->cmn_burst->peer_mac = ai->hdr->sa;
	sn->config->cmn_burst->cur_ether_addr = ai->hdr->da;
	sn->config->cmn_burst->bssid = ai->hdr->bssid;
	sn->config->cmn_burst->chanspec =
		D11RXHDR_ACCESS_VAL(&ai->wrxh->rxhdr, RxChan);

	/* reset current config of session with user config */
	ftm_ntb_copy_config(FTM_NTB_SN_CFG(sn, FTM_USER), ntb_config);

	/* init format-bw */
	err = ftm_tb_ntb_init_format_bw_from_chanspec(sn);
	if (err != WL_FTM_E_OK) {
		goto done;
	}

	/* parse ranging params of FTMR and update peer config */
	err = ftm_ntb_parse_ranging_params(peer_ntb_config, body, body_len, NULL);
	if (err != WL_FTM_E_OK) {
		goto done;
	}
	ftm_ntb_dump_config(sn->ftm, peer_ntb_config);

	/* Check whether FTMR is unprotected and ranging BW20 */
	if (ftm_tb_ntb_is_unprotected_ftmr_x20(ai->hdr,
			peer_ntb_config->tb_ntb_config)) {
#ifdef LOCR2_CTT
		WL_PRINT(("[CE] ftm_ntb_process_ftmr: UNPROTECTED_AZ_FTMR_BW20\n"));
#endif /* LOCR2_CTT */
		FTM_SST_FL2_SET(sn->ftm_state, UNPROTECTED_AZ_FTMR_BW20);
	}

	/* received FTMR */
	sn->ftm_state->flags |= FTM_SESSION_FTM1_RCVD;

	/* validate peer config against local config */
	err = ftm_ntb_validate_ftmr(sn, ntb_config, peer_ntb_config);
	if (err != WL_FTM_E_OK) {
		goto done;
	}

done:
	FTM_LOG_STATUS(sn->ftm, err, "wl%d: ftm_ntb_process_ftmr: status %d\n",
		FTM_UNIT(sn->ftm), err);
	return err;
}

#ifndef FTM_11AZ_BYPASS_FTM
/* Process FTM by validating peer config against local */
static int
ftm_ntb_validate_ftm(ftm_session_t *sn, ftm_ntb_session_config_t *ntb_config,
	ftm_ntb_session_config_t *peer_ntb_config)
{
	wl_ftm_session_flags_t saved_flags;
	int err;

	/* TB/NTB common process */
	err = ftm_tb_ntb_process_ftm(sn, ntb_config->tb_ntb_config,
		peer_ntb_config->tb_ntb_config);
	if (err != WL_FTM_E_OK) {
		goto done;
	}

	/* NTB specific process */
	if (FTM_INTVL2MSEC(&peer_ntb_config->max_delta) <
			FTM_INTVL2MSEC(&ntb_config->min_delta)) {
		/* max delta of peer(RSTA) is smaller than min delta of local(ISTA) */
		err = WL_FTM_E_INCAPABLE;
		goto done;
	}

	/* Save non-negotiable flags */
	saved_flags = ntb_config->tb_ntb_config->flags & FTM_TB_NTB_NON_NEGOTIABLE_CMN_CFG_MASK;

	/* Params from peer(RSTA) are consistent with local(ISTA)
	 * adopt peer's params in the response(FTM)
	 */
	ftm_ntb_copy_config(peer_ntb_config, ntb_config);

	/* Restore non-negotiable flags */
	ntb_config->tb_ntb_config->flags &= ~FTM_TB_NTB_NON_NEGOTIABLE_CMN_CFG_MASK;
	ntb_config->tb_ntb_config->flags |= saved_flags;

done:
	ftm_ntb_dump_config(sn->ftm, ntb_config);
	return err;
}

/* Handle RX FTM from NTB RSTA as ISTA */
static int
ftm_ntb_process_ftm(ftm_proto_ftm_ai_t *ai)
{
	ftm_session_t *sn = ai->sn;
	ftm_session_az_state_t *az_sst = FTM_SESSION_AZ_STATE(sn);
	ftm_session_state_t *sst = sn->ftm_state;
	ntb_cfg_alloc_block_t peer_config;
	ftm_ntb_session_config_t *peer_ntb_config;
	ftm_ntb_session_config_t *ntb_config;
	const uint8 *body = (const uint8 *)ai->ftm;
	uint16 body_len = ai->ftm_len;
	uint8 rx_dialog, status;
	int err = WL_FTM_E_OK;
	uint8 err_at = 0;

	BCM_REFERENCE(err_at);

	ntb_config = FTM_NTB_SN_CFG(sn, FTM_CURRENT);
	peer_ntb_config = (ftm_ntb_session_config_t *)&peer_config;
	peer_ntb_config->tb_ntb_config = &peer_config.tb_ntb_config;

	/* do not process FTM frame if FTM slot is not onchan */
	if (!ftm_session_is_onchan(sn) || FTM_SST_FL_ISSET(sst, CANCELED)) {
		err = WL_FTM_E_TIMEOUT;
		err_at = 1u;
		goto done;
	}

	/* Dialog token of RX FTM from RSTA */
	rx_dialog = ((const dot11_ftm_t *)body)->dialog;

	if (sst->flags & FTM_SESSION_FTM1_RCVD) {
		if (rx_dialog == 0u) {
			/* RSTA initiated termination frame */
			err = WL_FTM_E_REMOTE_CANCEL; /* peer canceled */
			FTM_SST_FL_SET(sst, CANCELED);
			FTM_LOG(ai->sn->ftm, "%s session id %d REMOTE CANCEL TIMEOUT:%d\n",
				__FUNCTION__, ai->sn->sid, 2*NTB_CSI_TIMEOUT_US);
			/* Delay for processing and sync up if still out of sync */
			OSL_DELAY(2*NTB_CSI_TIMEOUT_US);
			ftm_hal_sync_wr_rd_idx(sn);
		} else if (sst->dialog != rx_dialog) {
			/* FTM can be received only once */
			err = WL_FTM_E_PROTO;
		} else {
			/* Duplicate RX FTM. discard here.
			 * RX path does NOT discard duplicate FTM(measurement) frames.
			 */
		}
		err_at = 2u;
		goto done;
	}

	/* NTB session starts measurement by sending NDPA after receiving FTM frame.
	 * If ack is lost for FTM req frame, consider FTM rx as ACK and remove pkt clbk
	 * registered for FTM request frame.
	*/
	if (sn->ftm_state->flags & FTM_SESSION_TX_PENDING) {
		sn->ftm_state->flags &= ~FTM_SESSION_TX_PENDING;
		ftm_proto_stop_session(sn, WL_FTM_E_OK);
	}

	/* Pass over the FTM fixed parameters */
	body += sizeof(dot11_ftm_t);
	body_len -= sizeof(dot11_ftm_t);

	/* Parse ranging params of FTM and update peer config */
	err = ftm_ntb_parse_ranging_params(peer_ntb_config, body, body_len, &status);
	if (err != WL_FTM_E_OK) {
		err_at = 3u;
		goto done;
	}

	/* Check status in ranging params */
	if (status != FTM_PARAMS_STATUS_SUCCESSFUL) {
		/* session will be stopped */
		switch (status) {
		case FTM_PARAMS_STATUS_INCAPABLE:
			err = WL_FTM_E_REMOTE_INCAPABLE;
			break;
		case FTM_PARAMS_STATUS_FAILED:
			err = WL_FTM_E_REMOTE_FAIL;
			break;
		default:
			err = WL_FTM_E_PROTO;
			break;
		}
		err_at = 4u;
		goto done;
	}

	/* Received FTM */
	sst->flags |= FTM_SESSION_FTM1_RCVD;
	/* Save dialog token from RSTA */
	sst->dialog = rx_dialog;

	ftm_ntb_dump_config(sn->ftm, peer_ntb_config);

	/* Validate peer config against local config */
	err = ftm_ntb_validate_ftm(sn, ntb_config, peer_ntb_config);
	if (err != WL_FTM_E_OK) {
		err_at = 5u;
		goto done;
	}

#ifdef WL_FTM_SECURITY
	/* Process sltf element */
	if (FTM_SN_CFG_SLTF_SECURED(sn)) {
		const bcm_tlv_t *tlv;

		/* Find SLTF params element */
		tlv = bcm_parse_tlvs_dot11(body, body_len, EXT_MNG_SLTF_PARAMS_ID, TRUE);
		if (!tlv) {
			err = WL_FTM_E_IE_NOTFOUND;
			goto done;
		}

		/* Parse secure LTF params IE */
		err = ftm_tb_ntb_parse_sltf_params(sn, (const dot11_ftm_sltf_params_t*)tlv);
		if (err != WL_FTM_E_OK) {
			goto done;
		}

		/* Generate initial set of sltf keys */
		err = ftm_sec_generate_initial_sltf_key_info(sn,
			(const dot11_ftm_sltf_params_t*)tlv);
		if (err != WL_FTM_E_OK) {
			goto done;
		}
		/* Validate sltf params - validation SAC */
		err = ftm_sec_validate_sltf_sac(sn,
			FTM_SLTF_KEY_INFO_NEXT_IDX, FTM_SAC_TYPE_VALIDATION,
			((const dot11_ftm_sltf_params_t*)tlv)->validation_sac,
			sizeof(((const dot11_ftm_sltf_params_t*)tlv)->validation_sac));
		if (err != WL_FTM_E_OK) {
			/* Validation SAC mismatch for initial measurement */
			goto done;
		}
	}
#endif /* WL_FTM_SECURITY */

	/* Start initial measurement as NTB ISTA */
	az_sst->meas_timeout_cnt = 0u;
	err = ftm_ntb_start_meas_ista(sn);
	if (err != WL_FTM_E_OK) {
		goto done;
	}

done:
	FTM_LOG_STATUS(sn->ftm, err, "wl%d: ftm_ntb_process_ftm: sid:%u, err = %d err_at:%d \n",
		FTM_UNIT(sn->ftm), sn->sid, err, err_at);
	return err;
}
#endif /* !FTM_11AZ_BYPASS_FTM */

/* RX NDPA frame indicates start of sounding sequence
 * schedule CSI timeout for subsequnt NDP exchange
 */
static int
ftm_ntb_process_ndpa(ftm_session_t *sn, ftm_ndpa_frame_info_t *fi)
{
	ftm_session_state_t *sst = sn->ftm_state;
	ftm_session_az_state_t *az_sst = NULL;
	ftm_ranging_bw_t bw;
	int err = WL_FTM_E_OK;
	int core;

	if (!FTM_VALID_SESSION_STATE(sn) || !FTM_VALID_SESSION(sn) || !FTM_VALID(sn->ftm)) {
		err = WL_FTM_E_BAD_STATE;
		goto done;
	}

	az_sst = FTM_SESSION_AZ_STATE(sn);
	if (az_sst == NULL) {
		err = WL_FTM_E_BAD_STATE;
		goto done;
	}

	if (!FTM_SESSION_AZ_PHY_HOLD(az_sst) || FTM_SST_FL_ISSET(sst, CANCELED)) {
		err = BCME_BUSY;
		goto done;
	}

	/* Do not process NDPA frame if FTM slot is not onchan */
	if (!ftm_session_is_onchan(sn) && (sn->ftm_state->meas_cnt != 0u)) {
		/* First RSTA measurement phase does not use msch. */
		err = WL_FTM_E_TIMEOUT;
		goto done;
	}

	/* Record start of sounding sequence as NTB RSTA */
	az_sst->sounding_start = ftm_get_cur_time_us(sn->ftm);

	/* Set measurement state NDPA */
	err = ftm_tb_ntb_set_meas_state_ready(sn, FTM_AZ_MEAS(NDPA));
	if (err != WL_FTM_E_OK) {
		goto done;
	}

	/* Schedule CSI timeout */
	err = ftm_hal_set_wait_csi(sn, FTM_AZ_TUNABLE(sn->ftm, ntb_csi_tmo));
	if (err != WL_FTM_E_OK) {
		goto done;
	}

	/* Get sounding dialog token from RX NDPA */
	sst->cur_tsinfo->tx_id = (fi->ndpa->dialog_token >> DOT11_NPDA_TOKEN_SHIFT);

	/* adjust measurement timeout on NDPA RX */
	err = ftm_ntb_schedule_meas_timeout(sn, FTM_NTB_MEAS_TIMEOUT_RSTA_SOUNDING);
	if (err != WL_FTM_E_OK) {
		goto done;
	}

	/* Validate ranging bandwidth of RX NDPA signaled from the peer */
	bw = ftm_tb_ntb_get_rx_ndpa_bw(sn->ftm, fi->wrxh);
	if (bw > FTM_FMT_RANGING_BW(FTM_TB_NTB_CMN_CFG(sn, FTM_CURRENT)->format_bw)) {
		/* Signaled ranging BW is wider than negotiated */
		err = WL_FTM_E_INVALID_BW;
	}

	/* Copy the cumulative rssi from wrxh to the cur_rssi */
	for (core = 0u; core < MIN(sizeof(az_sst->cur_rssi), FTM_RSSI_ANT_MAX); core++) {
		az_sst->cur_rssi.rssi[core] = fi->wrxh->rssi;
	}
	if (FTM_SN_CFG_SLTF_SECURED(sn)) {
		const uint8 *sta_info;
		uint8 sac[FTM_SLTF_SAC_LEN];

		/* Find STA info with AID 2043 */
		sta_info = ftm_tb_ntb_get_ndpa_sta_info(fi->ndpa,
			fi->ndpa_len, FTM_NDPA_STA_INFO_SAC_AID2043);
		if (sta_info) {
			uint16 sac_ota = FTM_GET_BUF_VAL64(sta_info, NDPA_STA_INFO_SAC);
			sac[0] = sac_ota & 0xff;
			sac[1] = sac_ota >> 8u;
#ifdef PROXR_CTT
			prhex("[CE] RX NDPA STA info AID 2043",
				sta_info, FTM_NDPA_STA_INFO_SIZE);
			printf("  SAC: %02x %02x, Disambiguation: %u\n", sac[0], sac[1],
				FTM_GET_BUF_VAL(sta_info, NDPA_STA_INFO_DISAMB));
#endif /* PROXR_CTT */
			/* Validate SAC in NDPA for current measurement */
			err = ftm_sec_validate_sltf_sac(sn, FTM_SLTF_KEY_INFO_CURR_IDX,
				FTM_SAC_TYPE_VALIDATION, (const uint8 *)sac, sizeof(sac));
		} else {
			err = WL_FTM_E_NO_STA_INFO;
		}
	}

done:
	FTM_LOG(sn->ftm, "wl%d: %s sid %u status = %d rssi:%d\n",
			FTM_UNIT(sn->ftm), __FUNCTION__, sn->sid, err, fi->wrxh->rssi);
	if (err != WL_FTM_E_OK) {
		FTM_ERR(("wl%d: %s: sid %u status = %d \n",
				FTM_UNIT(sn->ftm), __FUNCTION__, sn->sid, err));

		ftm_hal_sync_wr_rd_idx(sn);
		(void)ftm_fsm_session_stop(sn, err);
	}
	return err;
}

/*
 * NTB specific session init/start functions
 */

/* initialize NTB session. copy user config to current config */
static int
ftm_ntb_init_session(ftm_session_t *sn)
{
	wlc_ftm_info_t *ftm = sn->ftm;
	bool ista = FTM_SESSION_IS_INITIATOR(sn);
	bool local_mfpr = FALSE;
	int err;

	/* init TB/NTB specific session state */
	err = ftm_tb_ntb_init_session_state(sn);
	if (err != WL_FTM_E_OK) {
		goto done;
	}

#ifdef WL_FTM_SECURITY
	local_mfpr = wpa_rsnxe_cap_isset(sn->bsscfg->ext_rsn_cap,
		DOT11_EXT_RSN_CAP_RANGE_PMF_REQUIRED);
#endif /* WL_FTM_SECURITY */

	/* on ista, bsscfg policy overrides session setting if mfp is required.
	 * if it is not required, session setting will be used i.e. some unassociated
	 * sessions can be protected and some unprotected.  on rsta, set rnm mfpr based
	 * on local policy - it cannot be overridden (easily). note that this setting
	 * is used during security init for the session to require session secure or not.
	 */
	if (local_mfpr) {
		sn->ftm_state->flags |= FTM_SESSION_LOCAL_RNM_MFPR;
	}

	if (ista) {
		/* copy user config to current for ISTA */
		ftm_ntb_copy_config(FTM_NTB_SN_CFG(sn, FTM_USER),
			FTM_NTB_SN_CFG(sn, FTM_CURRENT));
		/* init format-bw */
		err = ftm_tb_ntb_init_format_bw_from_chanspec(sn);
		if (err != WL_FTM_E_OK) {
			goto done;
		}

#ifdef FTM_11AZ_BYPASS_FTM
		ftm_tb_ntb_init_bypass_ftm(sn);
#endif /* FTM_11AZ_BYPASS_FTM */
	}

	/* NTB session perform one measurement per burst.
	 * burst is nothing but the internal MSCH scheduling unit for NTB session.
	 * n+1 burst needs to be scheduled regarding delayed LMR
	 */
	sn->config->cmn_config->num_burst = sn->config->cmn_burst->num_meas + 1u;

	/* initial burst gets scheduled before negotiation
	 * schedule burst ASAP for initial FTM negotiation + a measurement
	 * also initial burst may include phy calibaraion time for unassociated case
	 */
	ftm_tb_ntb_set_burst_params(sn, ftm_get_cur_time_us(ftm),
		FTM_AZ_TUNABLE(sn->ftm, ntb_iftm_nego_sched_dur) +
		FTM_AZ_TUNABLE(sn->ftm, ntb_meas_sched_dur));

	/* type specific validation */
	err = ftm_tb_ntb_validate_session(sn);

done:
	FTM_LOG_STATUS(ftm, err, "wl%d: ftm_ntb_init_session: sid:%u, err = %d\n",
		FTM_UNIT(ftm), sn->sid, err);
	return err;
}

/**
 * @brief NTB session start
 *
 * NTB specific implementation of methods->start()
 * This function is getting called for start of every burst
 *
 * @param[in] *sn session pointer
 *
 * @return        WL_FTM_E_OK or error code
 */
static int
ftm_ntb_session_start(ftm_session_t *sn)
{
	bool ista = FTM_SESSION_IS_INITIATOR(sn);
	int err = WL_FTM_E_OK;

	if (!FTM_NTB_ENABLED(sn->ftm->ftm_cmn->config_flags)) {
		err = WL_FTM_E_INCAPABLE;
		goto done;
	}

	if (!FTM_SESSION_NEG_DONE(sn)) {
		/* initial burst includes IFTM negotiation + 1st measurement */
		err = ftm_tb_ntb_session_start(sn);
	} else {
		if (ista) {
			/* check pending user stop */
			if (ftm_tb_ntb_process_pending_user_stop(sn)) {
				/* async stop is posted. */
				goto done;
			}

			/* start subsequent measurement as NTB ISTA */
			err = ftm_ntb_start_meas_ista(sn);
		} else {
			/* prep and wait for subsequent measurement as NTB RSTA */
			err = ftm_ntb_start_meas_rsta(sn);
		}
	}

done:
	FTM_LOG_STATUS(sn->ftm, err, "wl%d: ftm_ntb_session_start: sid:%u, err = %d\n",
		FTM_UNIT(sn->ftm), sn->sid, err);
	return err;
}

/*
 * NTB specific measurement functions
 */

#ifdef LOCR2_CTT
/* For checking NDPA TX backoff delay in WFA Lab */
static uint32 g_ndpa_tx_enq_time_us = 0u;
static uint32 g_ndpa_tx_delay_max_us = 0u;

static void
ftm_ntb_set_ndpa_enq_time(wlc_ftm_info_t *ftm)
{
	g_ndpa_tx_enq_time_us = ftm_get_cur_time_us(ftm);
}

static void
ftm_ntb_calc_ndpa_tx_delay(wlc_ftm_info_t *ftm)
{
	uint32 cur_us, dur_us;

	cur_us = ftm_get_cur_time_us(ftm);
	if (cur_us > g_ndpa_tx_enq_time_us) {
		dur_us = cur_us - g_ndpa_tx_enq_time_us;
	} else {
		dur_us = 0xffffffffu - (g_ndpa_tx_enq_time_us - cur_us);
	}

	if (dur_us > g_ndpa_tx_delay_max_us) {
		g_ndpa_tx_delay_max_us = dur_us;
	}

	/* For checking NDPA tx delay due to OTA congestion */
	printf("[CE] ftm_ntb_calc_ndpa_tx_delay: %u.%u ms (max: %u.%u ms)\n",
		dur_us / 1000u, dur_us % 1000u, g_ndpa_tx_delay_max_us / 1000u,
		g_ndpa_tx_delay_max_us % 1000u);
}
#endif /* LOCR2_CTT */

/* NDPA TX status indicates start of sounding sequence
 * schedule CSI timeout for subsequent NDP exchange
 */
void
ftm_ntb_ndpa_tx_complete(wlc_info_t *wlc, uint txstatus, void *arg, void *pkt)
{
	ftm_session_t *sn = (ftm_session_t *)arg;
	ftm_session_az_state_t *az_sst = NULL;
	bool skip_csi_proc = FALSE;
	int err = WL_FTM_E_OK;

	if (ftm_is_reinit_in_prog(sn->ftm) ||
		(BSSCFG_AP(sn->bsscfg) && !sn->bsscfg->up)) {
		/* Do not process txstatus if reinit is in progress */
		FTM_LOG(sn->ftm, "wl%d: ftm_ntb_ndpa_tx_complete: ignore txstatus as reinit"
				"in progress \n", FTM_UNIT(sn->ftm));
		return;
	}

	/* NDPA is No Ack frame, no need to check TX_STATUS_ACK_RCV
	 * TODO: uCode may support Phy TX error in txs later.
	 */
	if (!FTM_VALID_SESSION_STATE(sn) || !FTM_VALID_SESSION(sn)) {
		err = WL_FTM_E_INVALID_SESSION;
		goto done;
	}

	az_sst = FTM_SESSION_AZ_STATE(sn);
	if (az_sst == NULL) {
		err = WL_FTM_E_BAD_STATE;
		goto done;
	}

	/* record start of sounding sequence as NTB ISTA */
	az_sst->sounding_start = ftm_get_cur_time_us(sn->ftm);

	FTM_LOG(sn->ftm, "%s: sid:%u, txstatus:0x%08x, err = %d\n",
		__FUNCTION__, sn->sid, txstatus, err);

	/* set measurement state NDPA */
	err = ftm_tb_ntb_set_meas_state_ready(sn, FTM_AZ_MEAS(NDPA));
	if (err != WL_FTM_E_OK) {
		goto done;
	}

	/* schedule CSI timeout */
	if ((err = ftm_hal_set_wait_csi(sn, FTM_AZ_TUNABLE(sn->ftm,
			ntb_csi_tmo))) != BCME_OK) {
		goto done;
	}

	if ((sn->ftm_state->burst_num + 1u) >= FTM_COMMON_CONFIG(sn)->num_burst) {
		if (!FTM_SST_FL2_ISSET(sn->ftm_state, PEER_IMM_LMR_SUPPORT)) {
			/* Ignore csi processing for last burst if peer is using delayed LMR */
			skip_csi_proc = TRUE;
		}
	}

	if (skip_csi_proc) {
		/* Ignore csi processing for current measurement */
		ftm_hal_set_csi_proc_skip(sn);
	}

done:
	if (err != WL_FTM_E_OK) {
		FTM_LOG_STATUS(sn->ftm, err, "ftm_ntb_ndpa_tx_complete: sid:%u, "
			"txstatus:0x%08x, failed = %d\n", sn->sid, txstatus, err);
		(void)ftm_tb_ntb_meas_done(sn, err);
	}
}

/* start measurement by sending NDPA frame as NTB ISTA */
static int
ftm_ntb_start_meas_ista(ftm_session_t *sn)
{
	ftm_tb_ntb_session_config_t *tb_ntb_config = FTM_TB_NTB_CMN_CFG(sn, FTM_CURRENT);
	ftm_session_az_state_t *az_sst = FTM_SESSION_AZ_STATE(sn);
	ftm_session_state_t *sst = sn->ftm_state;
	wlc_ftm_info_t *ftm = sn->ftm;
	wlc_info_t *wlc = ftm->wlc;
	wlc_pkttag_t * pkttag;
	ratespec_t ndpa_rspec;
	uint8 *pkt = NULL;
	uint8 *body;
	uint body_len;
	uint16 len = 0u;
	int err = WL_FTM_E_OK;

	/* do not send NDPA frame if FTM slot is not onchan */
	if (!ftm_session_is_onchan(sn) || !FTM_SESSION_AZ_PHY_HOLD(az_sst) ||
		FTM_SST_FL_ISSET(sst, CANCELED)) {
		err = WL_FTM_E_TIMEOUT;
		goto done;
	}

	body_len = ftm_ntb_get_frame_info(sn, FTM_FRAME_TYPE_NDPA, NULL);
	if ((pkt = (uint8 *)wlc_frame_get_ctl(ftm->wlc, body_len)) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}

	pkttag = WLPKTTAG(pkt);
	pkttag->flags = WLF_TX_RANGING_FRM; /* NDPA is part of 11az sounding sequence */
	body = PKTDATA(ftm->wlc->osh, pkt);
	bzero(body, body_len);

	/* rspec for TX NDPA (L-OFDM 6M)
	 * set BW based on format-bw parameter instead of chanspec
	 */
	ndpa_rspec = OFDM_RSPEC(WLC_RATE_6M);
	PKTSETPRIO(pkt, MAXPRIO);

	if (tb_ntb_config->format_bw == FTM_BW_40) {
		ndpa_rspec = (ndpa_rspec & ~WL_RSPEC_BW_MASK) | WL_RSPEC_BW_40MHZ;
	} else if (tb_ntb_config->format_bw == FTM_BW_80) {
		ndpa_rspec = (ndpa_rspec & ~WL_RSPEC_BW_MASK) | WL_RSPEC_BW_80MHZ;
	} else if (tb_ntb_config->format_bw > FTM_BW_80) {
		ndpa_rspec = (ndpa_rspec & ~WL_RSPEC_BW_MASK) | WL_RSPEC_BW_160MHZ;
	}
	FTM_LOG(ftm, "ftm_ntb_start_meas_ista: NDPA ratespec 0x%08x\n", ndpa_rspec);

	/* prepare sltf keys before the start of measurement */
	if (FTM_SN_CFG_SLTF_SECURED(sn)) {
		err = ftm_tb_ntb_prepare_sltf_keys(sn);
		if (err != WL_FTM_E_OK) {
			goto done;
		}
	}

	/* Fill NDPA frame body */
	err = ftm_ntb_fill_ndpa(sn, body, body_len, &len);
	if (err != WL_FTM_E_OK) {
		goto done;
	}
	ASSERT(body_len == len);

	/* prepare LMR and configure ranging params to HW
	 * Should be done before NDPA frame enqueue
	 */
	err = ftm_tb_ntb_prep_meas(sn);
	if (err != WL_FTM_E_OK) {
		goto done;
	}

	/* set current sounding dialog token in TX NDPA to cur_tsinfo */
	sst->cur_tsinfo->tx_id = az_sst->sounding_token;

	WLPKTTAGSCBSET(wlc, pkt, (sn->excursion ? wlc->band->proxd_scb : sn->scb));

	err = wlc_pcb_fn_register(ftm->wlc->pcb, ftm_ntb_ndpa_tx_complete, sn, pkt);
	if (err != BCME_OK) {
		FTM_ERR(("wl%d: %s: wlc_pcb_fn_register failed\n", wlc->pub->unit, __FUNCTION__));
		err = WL_FTM_E_ERROR;
		goto done;
	}
	if (!ftm_tx(ftm->wlc, pkt, sn->bsscfg, ndpa_rspec, WL_FTM_E_OK)) {
		err = BCME_ERROR;
	}
	pkt = NULL; /* ftm_tx() consumed pkt */
#ifdef LOCR2_CTT
	ftm_ntb_set_ndpa_enq_time(ftm);
#endif /* LOCR2_CTT */

	if (err == WL_FTM_E_OK) {
		/* schedule measurement timeout */
		err = ftm_ntb_schedule_meas_timeout(sn, FTM_NTB_MEAS_TIMEOUT_ISTA);
	}

done:
	/* In case of multi-burst, we can continue with next burst even if failures
	 * are seen in sending NDPA.
	 */
	if (err != WL_FTM_E_OK) {
		if ((sst->burst_num + 1u) < (FTM_COMMON_CONFIG(sn)->num_burst)) {
			FTM_LOG(ftm, "wl%d: %s:%u, err %d burst_num:%d, but continue next burst \n",
				FTM_UNIT(ftm), __FUNCTION__, sn->sid, err, sst->burst_num);
			err = WL_FTM_E_OK;
		}
	}
	FTM_LOG(ftm, "wl%d: ftm_ntb_start_meas_ista: sid:%u, status %d burst_num:%d \n",
		FTM_UNIT(ftm), sn->sid, err, sst->burst_num);
	if (pkt) {
		PKTFREE(ftm->wlc->osh, pkt, TRUE);
	}
	return err;
}

/* wait for measurement(receiving NDPA frame) as NTB RSTA */
static int
ftm_ntb_start_meas_rsta(ftm_session_t *sn)
{
	int err = WL_FTM_E_OK;

	/* prepare sltf keys before the start of measurement */
	if (FTM_SN_CFG_SLTF_SECURED(sn)) {
		err = ftm_tb_ntb_prepare_sltf_keys(sn);
		if (err != WL_FTM_E_OK) {
			goto done;
		}
	}

	/* Prepare LMR and configure ranging params to HW
	 * Should be done before receiving NDPA frame
	 */
	err = ftm_tb_ntb_prep_meas(sn);
	if (err != WL_FTM_E_OK) {
		goto done;
	}

	/* schedule measurement timeout */
	err = ftm_ntb_schedule_meas_timeout(sn, FTM_NTB_MEAS_TIMEOUT_RSTA);

done:
	FTM_LOG(sn->ftm, "wl%d: ftm_ntb_start_meas_rsta: sid:%u, status %d\n",
		FTM_UNIT(sn->ftm), sn->sid, err);
	return err;
}

/**
 * @brief schedule measurement timeout
 *
 * this function schedule measurement timeout for each measurement
 * and update start time of measurement as well.
 * measurement timeout value is calculated based on given type
 *
 * @param[in] *sn  session pointer
 * @param[in] type type of measurement timeout
 *
 * @return         WL_FTM_E_OK or error code
 */
static int
ftm_ntb_schedule_meas_timeout(ftm_session_t *sn, ftm_ntb_meas_timeout_type_t type)
{
	ftm_session_az_state_t *az_sst = FTM_SESSION_AZ_STATE(sn);
	ftm_time_t now;
	uint32 timeout_us;
	int err = WL_FTM_E_OK;

	/* get current time */
	now = ftm_get_cur_time_us(sn->ftm);

	switch (type) {
	case FTM_NTB_MEAS_TIMEOUT_ISTA:
		/* measurement timeout as NTB ISTA (scheduled after NDPA TX) */
		timeout_us = FTM_AZ_TUNABLE(sn->ftm, ntb_meas_tmo) +
			FTM_AZ_TUNABLE(sn->ftm, csi_processing_tmo);

		/* update measurement start time and clear sounding start time */
		az_sst->meas_start = now;
		az_sst->sounding_start = 0u;
		break;
	case FTM_NTB_MEAS_TIMEOUT_RSTA:
	{
		ftm_ntb_session_config_t *ntb_config = FTM_NTB_SN_CFG(sn, FTM_CURRENT);

		/* measurement timeout as NTB RSTA (scheduled after waiting for NDPA RX) */
		if (sn->ftm_state->meas_cnt == 0u) {
			/* relaxed timeout for 1st measurement right after IFTM exchange */
			timeout_us = FTM_AZ_TUNABLE(sn->ftm, ntb_rsta_1st_meas_tmo);
		} else if (az_sst->sounding_start) {
			/* possible NDPA RX window (max delta - min delta) */
			timeout_us = (FTM_INTVL2USEC(&ntb_config->max_delta)
				- FTM_INTVL2USEC(&ntb_config->min_delta));
		} else {
			/* last measurement lost RX NDPA, use max delta as timeout */
			timeout_us = FTM_INTVL2USEC(&ntb_config->max_delta);
		}
		timeout_us += FTM_AZ_TUNABLE(sn->ftm, csi_processing_tmo);

		/* update measurement start time and clear sounding start time */
		az_sst->meas_start = now;
		az_sst->sounding_start = 0u;
		break;
	}
	case FTM_NTB_MEAS_TIMEOUT_RSTA_SOUNDING:
		/* adjust measurement timeout (scheduled after NDPA received)
		 * RSTA measurement timeout with possible NDPA window
		 * (max delta - min delta) is too long.
		 */
		timeout_us = FTM_AZ_TUNABLE(sn->ftm, ntb_meas_tmo) +
			FTM_AZ_TUNABLE(sn->ftm, csi_processing_tmo);
		break;
	default:
		err = BCME_BADARG;
		goto done;
	}

	/* schedule timeout */
	ftm_tb_ntb_schedule_meas_timeout(sn, timeout_us);

done:
	return err;
}

/**
 * @brief set schedule params of next burst
 *
 * NTB specific implementation of methods->next_burst_delay() which updates
 * schedule parameters of next burst for subsequent measurement.
 * called by @ref fsm_sn_evh_next_burst.
 *
 * @param[in] *sn session pointer
 *
 * @return        WL_FTM_E_OK or error code
 */
static int
ftm_ntb_set_next_burst_schedule(ftm_session_t *sn)
{
	ftm_ntb_session_config_t *ntb_config = FTM_NTB_SN_CFG(sn, FTM_CURRENT);
	ftm_session_az_state_t *az_sst = FTM_SESSION_AZ_STATE(sn);
	bool ista = FTM_SESSION_IS_INITIATOR(sn);
	ftm_time_t now, sched, elapse = 0u;
	uint32 duration_us;

	/* get current time */
	now = ftm_get_cur_time_us(sn->ftm);

	/* extra duration to relax measurement window */
	duration_us = FTM_AZ_TUNABLE(sn->ftm, ntb_meas_sched_extra_dur);

	if (az_sst->sounding_start) {
		/* NDPA transmitted or received on the last measurement
		 * calculate next measurement time based on sounding start time
		 */

		/* time elapsed since NDPA */
		elapse = now - az_sst->sounding_start;
		/* start time of next measurement window */
		sched = now + ((ftm_time_t)FTM_INTVL2USEC(&ntb_config->min_delta) - elapse);

		if (ista) {
			/* later than min delta as NTB ISTA */
			sched += FTM_AZ_TUNABLE(sn->ftm, ntb_meas_sched_extra_dur);
			duration_us += FTM_AZ_TUNABLE(sn->ftm, ntb_meas_sched_dur);
		} else {
			/* earlier than min delta as NTB RSTA */
			sched -= FTM_AZ_TUNABLE(sn->ftm, ntb_meas_sched_extra_dur);
			duration_us += (FTM_INTVL2USEC(&ntb_config->max_delta)
				- FTM_INTVL2USEC(&ntb_config->min_delta));
		}
	} else {
		/* NDPA was not exchanged on the last measurement
		 * ISTA: schedule next measurement on last start + min delta
		 * RSTA: schedule next measurement right away
		 */

		if (ista) {
			/* time elapsed since last measurement start */
			elapse = now - az_sst->meas_start;
			sched = now + ((ftm_time_t)FTM_INTVL2USEC(&ntb_config->min_delta) - elapse);
			duration_us += FTM_AZ_TUNABLE(sn->ftm, ntb_meas_sched_dur);
		} else {
			/* schedule ASAP with duration as max delta */
			sched = now;
			duration_us += FTM_INTVL2USEC(&ntb_config->max_delta);
		}
	}

	/* set burst parameters for next measurement */
	ftm_tb_ntb_set_burst_params(sn, sched, duration_us);

	FTM_LOG(sn->ftm, "wl%d: ftm_ntb_set_next_burst_schedule: sid:%u, sched:%u ms\n",
		FTM_UNIT(sn->ftm), sn->sid, (uint32)FTM_MICRO2MILLI(sched));
	return WL_FTM_E_OK;
}

/*
 * NTB specific iovar functions
 */

/* update NTB configuration from iovar config dig */
static int
ftm_ntb_iov_session_config_from_dig(wlc_ftm_info_t *ftm, ftm_config_t *config,
	const ftm_iov_tlv_digest_t *tlv_dig, wlc_bsscfg_t *bsscfg)
{
	ftm_ntb_session_config_t *ntb_cfg = (ftm_ntb_session_config_t *)config->type_config;
	ftm_tb_ntb_session_config_t *tb_ntb_cfg = ntb_cfg->tb_ntb_config;
	const ftm_iov_tlv_config_digest_t *dig;
	uint cnt = 0u;
	int err = WL_FTM_E_OK;

	dig = &tlv_dig->tlv_data.config;

	/* check option flag mask */
	if (dig->session_or_type_flags) {
		wl_ftm_session_mask_t mask = ltoh64_ua(dig->session_flags_mask);
		if (mask & ~(FTM_COMMON_CONFIG_MASK | FTM_NTB_CONFIG_MASK)) {
			/* some specified option is not supported by this type */
			err = BCME_UNSUPPORTED;
			goto done;
		}
	}

	/* TB/NTB common configurations */
	err = ftm_tb_ntb_iov_session_config_from_dig(ftm, config->sn,
		tb_ntb_cfg, dig, bsscfg, &cnt);
	if (err != WL_FTM_E_OK) {
		goto done;
	}

	/* min time between measurement */
	if (dig->burst_ftm_sep) {
		err = ftm_iov_parse_intvl(dig->burst_ftm_sep, &ntb_cfg->min_delta);
		if (err == WL_FTM_E_OK) {
			cnt++;
		} else {
			goto done;
		}
	}

	/* max time between measurement */
	if (dig->burst_timeout) {
		err = ftm_iov_parse_intvl(dig->burst_timeout, &ntb_cfg->max_delta);
		if (err == WL_FTM_E_OK) {
			cnt++;
		} else {
			goto done;
		}
	}

done:
	FTM_LOGIOV(ftm, "wl%d: ftm_iov_ntb_session_config_from_dig: exiting with status %d,"
		" updated %u fields from dig %p\n",
		FTM_UNIT(ftm), err, cnt, OSL_OBFUSCATE_BUF(tlv_dig));
	return err;
}

/* update TB iovar config dig from configuration */
static int
ftm_ntb_iov_session_config_to_dig(wlc_ftm_info_t *ftm, ftm_config_t *config,
	ftm_iov_tlv_digest_t *tlv_dig, uint *tlv_ids_offset)
{
	/* NTB specific params(min/max delta) are reported as burst_ftm_sep and burst_timeout */
	return ftm_tb_ntb_iov_session_config_to_dig(ftm, config, tlv_dig, tlv_ids_offset);
}

static int
ftm_ntb_iov_tune_set(wlc_ftm_info_t *ftm, ftm_tune_params_t *tunep,
	const ftm_iov_tlv_digest_t *dig)
{
	return BCME_UNSUPPORTED;
}

static int
ftm_ntb_iov_tune_get(wlc_ftm_info_t *ftm, ftm_tune_params_t *tunep,
	ftm_iov_tlv_digest_t *dig)
{
	return BCME_UNSUPPORTED;
}

static void
ftm_ntb_iov_pack(const ftm_iov_tlv_digest_t *dig, uint8 **buf,
	const uint8 *data, int len)
{
	return;
}

static uint16
ftm_ntb_iov_get_len(const ftm_iov_tlv_digest_t *dig,
	const ftm_iov_tlv_dig_info_t *tlv_info)
{
	return 0u;
}

/* NTB session specific methods table */
static const ftm_session_methods_t ftm_ntb_methods = {
	ftm_ntb_session_start,
	ftm_tb_ntb_session_stop,
	ftm_ntb_fill_ftmr,
	ftm_ntb_fill_ftm,
	NULL,	/* tx complete */
	ftm_ntb_process_ftmr,
#ifdef FTM_11AZ_BYPASS_FTM
	ftm_ntb_bypass_ftm_process_ftm,
#else
	ftm_ntb_process_ftm,
#endif /* FTM_11AZ_BYPASS_FTM */
	ftm_tb_ntb_process_lmr,
	ftm_ntb_get_frame_info,
	NULL,	/* get ftmr params */
	ftm_tb_ntb_burst_cancel,
	ftm_tb_ntb_process_probe_resp,
	ftm_ntb_init_session,
	ftm_ntb_set_next_burst_schedule,
	ftm_ntb_free_session,
	NULL,	/* burst_notif */
	ftm_ntb_process_ndpa,
	NULL,	/* process_trigger */
	ftm_tb_ntb_request_burst_resource,
	ftm_tb_ntb_release_burst_resource
};

static const ftm_session_methods_t*
BCMRAMFN(ftm_ntb_get_methods)(void)
{
	return &ftm_ntb_methods;
}

/* NTB session specific HAL methods table */
static const ftm_session_hal_methods_t ftm_ntb_hal_methods = {
	ftm_tb_ntb_get_hal_ranging_params,
	ftm_tb_ntb_get_hal_sltf_params,
	ftm_tb_ntb_set_meas_state_ready,
	ftm_tb_ntb_notify_csi_result
};

static const ftm_session_hal_methods_t*
BCMRAMFN(ftm_ntb_get_hal_methods)(void)
{
	return &ftm_ntb_hal_methods;
}

/* NTB session specific iovar methods table */
static const ftm_iov_methods_t ftm_ntb_iovar_methods = {
	ftm_ntb_iov_session_config_from_dig,
	ftm_ntb_iov_session_config_to_dig,
	ftm_ntb_iov_tune_set,
	ftm_ntb_iov_tune_get,
	ftm_ntb_iov_pack,
	ftm_ntb_iov_get_len,
	ftm_tb_ntb_iov_session_stop
};

static const ftm_iov_methods_t*
BCMRAMFN(ftm_ntb_get_iovar_methods)(void)
{
	return &ftm_ntb_iovar_methods;
}

#ifdef FTM_11AZ_FRAMES_DEBUG
static void
ftm_ntb_dump_config(wlc_ftm_info_t *ftm, ftm_ntb_session_config_t *ntb_cfg)
{
	if (!ntb_cfg) {
		return;
	}

	/* TB/NTB common config */
	ftm_tb_ntb_dump_config(ftm, ntb_cfg->tb_ntb_config);

	/* NTB specific config */
	FTM_LOG(ftm, "min measurement interval %u us\n", FTM_INTVL2USEC(&ntb_cfg->min_delta));
	FTM_LOG(ftm, "max measurement interval %u ms\n", FTM_INTVL2MSEC(&ntb_cfg->max_delta));
}

static void
ftm_ntb_dump_ndpa(wlc_ftm_info_t *ftm, const dot11_ranging_ndpa_t *ndpa)
{
	FTM_LOG(ftm, "NDPA dialog token %d\n", (ndpa->dialog_token) >> 2);

	/* dump STA Info */
	FTM_LOG(ftm, "STA info R2I number of streams %d\n",
	FTM_GET_BUF_VAL(ndpa->sta_info, NDPA_STA_INFO_R2I_NSTS));
	FTM_LOG(ftm, "STA info I2R number of streams %d\n",
	FTM_GET_BUF_VAL(ndpa->sta_info, NDPA_STA_INFO_I2R_NSTS));
	FTM_LOG(ftm, "STA info R2I number of repetitions %d\n",
	FTM_GET_BUF_VAL(ndpa->sta_info, NDPA_STA_INFO_R2I_REP));
	FTM_LOG(ftm, "STA info I2R number of  repetitions %d\n",
	FTM_GET_BUF_VAL(ndpa->sta_info, NDPA_STA_INFO_I2R_REP));
	FTM_LOG(ftm, "STA info disambiguation %d\n",
	FTM_GET_BUF_VAL(ndpa->sta_info, NDPA_STA_INFO_DISAMB));
}
#endif /* FTM_11AZ_FRAMES_DEBUG */

#ifdef FTM_11AZ_BYPASS_FTM
/* Fake RSTA configuration */
#define BYPASS_FTM_NTB_BSS_COLOR	0x8u

/**
 * @brief NTB specific dummy FTM RX handler for bypassing FTM
 *
 * Getting called as methods->process_ftm() implementation in NTB module.
 * update pre-defined RSTA specific parameters to the local config
 * and invoke start measurement function.
 *
 * @param[in] *ai action frame info pointer
 * @return        WL_FTM_E_OK or error code
 */
static int
ftm_ntb_bypass_ftm_process_ftm(ftm_proto_ftm_ai_t *ai)
{
	ftm_session_t *sn = ai->sn;
	ftm_ntb_session_config_t *ntb_cfg = FTM_NTB_SN_CFG(sn, FTM_CURRENT);
	ftm_session_state_t *sst = sn->ftm_state;
	ftm_session_az_state_t *az_sst = FTM_SESSION_AZ_STATE(sn);
	int err = 0;

	WL_PRINT(("[FTM_11AZ_BYPASS_FTM] wl%d: ftm_ntb_bypass_ftm_process_ftm\n",
		FTM_UNIT(sn->ftm)));

	/* Since there is no FTM from the RSTA, use local configuration as negotiated parmeter
	 * without parsing ranging parameters from the peer.
	 * Use predefined value for parameter belong to RSTA such as BSS color
	 */

	/* set FTM1 received flag without actual FTM RX */
	sst->flags |= FTM_SESSION_FTM1_RCVD;

	/* BSS color of RSTA */
	ntb_cfg->tb_ntb_config->bss_color = BYPASS_FTM_NTB_BSS_COLOR;

	ftm_ntb_dump_config(sn->ftm, ntb_cfg);

	/* start initial measurement as NTB ISTA */
	az_sst->meas_timeout_cnt = 0u;
	err = ftm_ntb_start_meas_ista(sn);

	FTM_LOG_STATUS(sn->ftm, err, "wl%d: ftm_ntb_bypass_ftm_process_ftm: sid:%u, err = %d\n",
		FTM_UNIT(sn->ftm), sn->sid, err);
	return err;
}
#endif /* !FTM_11AZ_BYPASS_FTM */
