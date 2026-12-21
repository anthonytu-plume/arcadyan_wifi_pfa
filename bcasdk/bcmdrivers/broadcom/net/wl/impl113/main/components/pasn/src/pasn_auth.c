/*
 * PASN authentication exchange specific code.
 * - PASN Frame Construction and Processing
 * - PTKSA derivation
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
 * $Id: pasn_auth.c 879542 2026-09-24 16:43:11Z $
 */

#include "pasn_auth.h"
#include <pasn_pvt.h>
#include "wlc_txs.h"
#include <bcmendian.h>
#ifdef PASN_NOT_YET
#include <802.11wfa.h>
#include <frag.h>
#endif /* PASN_NOT_YET */

/* The ie data structure will be used to build/parse IEs.
 * For parsing functions:
 * auth_seq: Input. the seq of received auth frame.
 * status: Input/Output.
 *   Input. status code in received auth frame.
 *   Output. the status code as parsing result.
 * ie: Input. the data of ie.
 * ie_len: Input. the length of ie, including header size.
 * For building functions:
 * Building functions can be called to calculate the ie length, or
 * build the ie.
 * auth_seq: Input. the seq of auth frame to be transmitted.
 * status: Input, the auth status of tx auth frame to be transmitted.
 * When building function is called to calculate the length of ie:
 * ie: NULL to indicate the call is to calculate the length of ie.
 * ie_len: Output. the length of ie as calculation result.
 * When building function is called to build the ie:
 * ie: Output. buffer of the ie.
 * ie_len: Input/Output. the length of buffer. function will return
 *   used length.
 */
typedef struct pasn_ie_data {
	uint8 *ie;
	uint ie_len;
	uint16 status;
	uint8 auth_seq;
} pasn_ie_data_t;

#ifdef PASN_NOT_YET
const wlc_pmk_info_t *pasn_get_pmk_info(pasn_session_info_t *sn);
#endif /* PASN_NOT_YET */

#ifdef WL_OCV
#define pasn_oci_included(sn) FALSE
//static bool pasn_oci_included(pasn_session_info_t *sn);
#else
#define pasn_oci_included(sn) FALSE
#endif

//uint8 BCMRAMDATA(pasn_no_base_akm_pmk)[32u] = {'P', 'M', 'K', 'z', 0};
uint8 pasn_no_base_akm_pmk[32u] = {'P', 'M', 'K', 'z', 0};
#define PASN_AUTH2_MIC_PREFIXES_NUM	5u
#define PASN_AUTH3_MIC_PREFIXES_NUM	4u
#define PASN_PTK_PREFIXES_NUM	4u
#define PASN_PTK_PFX "PASN PTK Derivation"
#define PASN_COOKIE_PFX "PASN COMEBACK COOKIE"
#define PASN_COOKIE_LEN	40u
#define PASN_COOKIE_RAND_RATIO	5u

#define PASN_MAX_ACTIVE_SESSIONS	1u

/* temporary, to be removed once all relevant proj branches provide it */
#ifndef WLC_BSS_INFO_DUP
#define WLC_BSS_INFO_DUP(wlc, bi) wlc_bss_info_dup(wlc, bi)
#endif
/* temporary, to be removed once all relevant proj branches provide it */
#ifndef BCMWPA_RSN_IE_INFO_INIT
#define BCMWPA_RSN_IE_INFO_INIT(wlc, ie, rsn_info, dev_type, akm_type) \
	wlc_akm_create_and_parse_auth_ie(wlc, ie, rsn_info, dev_type, akm_type, FALSE)
#endif /* !BCMWPA_RSN_IE_INFO_INIT */
/* temporary, to be removed once all relevant proj branches provide it */
#ifdef PASN_NOT_YET
#ifndef wlc_bss_info_free_def
#define wlc_bss_info_free_def(osh, bi) wlc_bss_info_free(osh, bi)
#endif
#endif /* PASN_NOT_YET */

typedef uint32 rsn_akm_mask_t;
#ifdef PASN_NOT_YET
#ifdef PASN_DEBUG
static void
pasn_print_bn(char *title, const bn_t *b)
{
	int SZ = bn_get_len_bytes(b, BN_FMT_BE);
	uint8 out[SZ];

	bn_get(b, BN_FMT_BE, out, SZ);

	prhex(title, out, SZ);

	return;
}

static void
pasn_print_point(char *title, const ecg_elt_t *P)
{
	const bn_t *x, *y;
	ecg_t *ecg = ecg_elt_get_group(P);
	bool Ok;

	ecg_elt_get_xy(P, &x, &y);
	Ok = ecg_is_member(ecg, x, y);
	WL_PASN_INFO((" Point:%s\n", title));
	pasn_print_bn(" x", x);
	pasn_print_bn(" y", y);
	WL_PASN_INFO((" Ok = %d\n\n", Ok));
}
#endif /* PASN_DEBUG */

/** @brief The ephemeral private key is a random big number in {1, order-1}.
 * The function is to generate a random big number.
 *
 * @param[in] *ctx pointer to wlc_info_t
 * @param[in] *bnx pointer to bn_ctx_t
 * @param[in] bit_len bit length of the random big number
 * @return pointer to the generated random big number
 */
static bn_t*
pasn_rand_bn(void *ctx, bn_ctx_t *bnx, uint bit_len)
{
	int byte_len;
	bn_t *bn = NULL;
	/* bP-521 uses 66 bytes - suggest buffer of 68u */
	uint8 rand_buf[68u];
	wlc_info_t *wlc = (wlc_info_t *)ctx;

	byte_len = (bit_len + 7u) >> 3u;
	byte_len = MIN(byte_len, (int)sizeof(rand_buf));

	pasn_getrand(wlc, rand_buf, byte_len);

	bn = bn_alloc(bnx, BN_FMT_BE, rand_buf, byte_len);
	return bn;
}

/** @brief Free the memory allocated by crypto info of pasn session.
 *
 * @param[in] *wlc pointer to wlc_info_t
 * @param[in] *auth_state pointer to pasn_session_state_t
 * @return NULL
 */
static void
pasn_auth_state_free_crypto_info(wlc_info_t *wlc, pasn_session_state_t	*auth_state)
{
	pasn_session_crypto_info_t *crypto_info = NULL;

	if (auth_state == NULL || auth_state->crypto_info == NULL) {
		return;
	}
	crypto_info = auth_state->crypto_info;
	bn_free(&crypto_info->dhss);
	ecg_elt_free(&crypto_info->peer_public_key);
	ecg_elt_free(&crypto_info->public_key);
	bn_free(&crypto_info->private_key);
	bn_ctx_destroy(&crypto_info->bnx);
	ecg_free(&crypto_info->group);
	MFREE(wlc->osh, auth_state->crypto_info,
		sizeof(*auth_state->crypto_info));
	auth_state->crypto_info = NULL;
}

/** @brief Free the memory allocated by MIC info of pasn session.
 *
 * @param[in] *wlc pointer to wlc_info_t
 * @param[in] *auth_state pointer to pasn_session_state_t
 * @return NULL
 */
static void
pasn_auth_state_free_mic_info(wlc_info_t *wlc, pasn_session_state_t *auth_state)
{
	pasn_session_mic_info_t	*mic_info = NULL;
	if (auth_state == NULL || auth_state->mic_info == NULL) {
		return;
	}
	mic_info = auth_state->mic_info;
	if (mic_info->f1_auth != NULL) {
		MFREE(wlc->osh, mic_info->f1_auth, mic_info->f1_auth_len);
	}
	if (mic_info->rx_af_body != NULL) {
		MFREE(wlc->osh, mic_info->rx_af_body, mic_info->rx_af_body_len);
	}
	if (mic_info->rsn_ie != NULL) {
		MFREE(wlc->osh, mic_info->rsn_ie, mic_info->rsn_ie_len);
	}
	if (mic_info->rsnxe_ie != NULL) {
		MFREE(wlc->osh, mic_info->rsnxe_ie, mic_info->rsnxe_ie_len);
	}
	/* Auth frame memory will be freed by packet handler
	 * af_body just save the pointer.
	 */
	MFREE(wlc->osh, auth_state->mic_info, sizeof(*auth_state->mic_info));
	auth_state->mic_info = NULL;
}
#endif /* PASN_NOT_YET */

/** @brief Free the memory allocated by key info of pasn session.
 *
 * @param[in] *wlc pointer to wlc_info_t
 * @param[in] *auth_state pointer to pasn_session_state_t
 * @return NULL
 */
void
pasn_auth_state_free_key_info(wlc_info_t *wlc, pasn_session_state_t *auth_state)
{
	pasn_session_key_info_t	*key_info = NULL;
	if (auth_state == NULL || auth_state->key_info == NULL) {
		return;
	}
	key_info = auth_state->key_info;
#ifdef PASN_NOT_YET
	if (key_info->kck != NULL) {
		MFREE(wlc->osh, key_info->kck, key_info->kck_len);
	}
#endif /* PASN_NOT_YET */
	if (key_info->tk_len > 0) {
		MFREE(wlc->osh, key_info->tk, key_info->tk_len);
		key_info->tk_len = 0;
		key_info->tk = NULL;
	}
	if (key_info->ltf_keyseed_len > 0) {
		MFREE(wlc->osh, key_info->ltf_keyseed, key_info->ltf_keyseed_len);
		key_info->ltf_keyseed_len = 0;
		key_info->ltf_keyseed = NULL;
	}
	if (key_info->kdk_len > 0) {
		MFREE(wlc->osh, key_info->kdk, key_info->kdk_len);
		key_info->kdk_len = 0;
		key_info->kdk = NULL;
	}
	MFREE(wlc->osh, auth_state->key_info,
		sizeof(*auth_state->key_info));
	auth_state->key_info = NULL;
}

#ifdef PASN_NOT_YET
/** @brief Initialize local rsn info used by pasn session.
 *
 * @param[in] *sn pointer to pasn_session_info_t
 * @return BCME_OK or error code.
 */
static int
pasn_auth_state_init_rsn_info(pasn_session_info_t *sn)
{
	wlc_info_t *wlc = sn->cfg->wlc;
	pasn_session_state_t *auth_state = sn->auth_state;
	rsn_ie_info_t *rsn_info = NULL;
	int err = BCME_OK;
	ASSERT(auth_state);
	bcmwpa_rsn_ie_info_rel_ref(&auth_state->rsn_info, wlc->osh, FALSE);
	rsn_info = auth_state->rsn_info =
		(rsn_ie_info_t *)MALLOCZ(wlc->osh, sizeof(rsn_ie_info_t));
	if (rsn_info == NULL) {
		WL_PASN_ERR(("pasn_parse_ap_akms malloc failed\n"));
		err = BCME_NOMEM;
		goto done;
	}
	rsn_info->dev_type = DEV_STA;
	rsn_info->version = WPA2_VERSION;
	rsn_info->auth_ie_type = RSN_AUTH_IE;
	rsn_info->caps |= (RSN_CAP_MFPC | RSN_CAP_MFPR);
#ifdef WL_OCV
	/* STA to support OCVC by default.
	 * AP to be consistent with cfg ocv setting.
	 */
	rsn_info->caps |= RSN_CAP_OCVC;
	if (PASN_AP(sn) && !BSSCFG_IS_OCV(sn->cfg)) {
		rsn_info->caps &= ~RSN_CAP_OCVC;
	}
#endif /* WL_OCV */
	rsn_info->g_cipher = rsn_info->g_mgmt_cipher = WPA_CIPHER_TPK;
	rsn_info->sta_akm = RSN_AKM_NONE;
	rsn_info->ref_count = 1u;
	rsn_info->kck_len = PASN_KCK_LEN;

	/* copy rsnxe cap to session */
	rsn_info->rsnxe_cap = sn->config->rsnxe_cap;
	/* KDK len will be changed when parsing RSNXE for STA/AP */
	rsn_info->kdk_len = PASN_KDK_LEN;
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_auth_state_init_rsn_info failed with err %d\n", err));
	}
	return err;
}

/** @brief Initialize crypto info used by pasn session.
 * Generate ephemeral private and public key used by pasn session.
 *
 * @param[in] *ctx pointer to wlc_info_t
 * @param[in] *auth_state pointer to pasn_session_state_t
 * @return BCME_OK or error code.
 */
int
pasn_auth_state_init_crypto_info(wlc_info_t *wlc, pasn_session_state_t *auth_state)
{
	pasn_session_crypto_info_t *crypto_info = NULL;
	rsn_ie_info_t *rsn_info = auth_state->rsn_info;
	int err = BCME_OK;
	uint16 len_bits;	/* bits */
	ecg_type_t group_type;

	if (auth_state->crypto_info != NULL) {
		ASSERT(0);
		err = WL_PASN_E_AUTH_FAILURE;
		goto done;
	}

	/* Get group type from iana_id */
	group_type = ecg_type_from_iana_id(auth_state->group_id);
	if (group_type == ECG_NONE) {
		err = WL_PASN_E_CRYPTO_UNSUPPORTED_GROUP;
		goto done;
	}

	crypto_info = auth_state->crypto_info =
		(pasn_session_crypto_info_t *)MALLOCZ(wlc->osh, sizeof(*crypto_info));
	if (crypto_info == NULL) {
		WL_PASN_ERR(("pasn_auth_state_init_crypto_info allocate crypto_info failed\n"));
		err = BCME_NOMEM;
		goto done;
	}

	/* Allocate ECC group */
	if ((crypto_info->group = ecg_alloc(group_type,
	                       (ecg_alloc_fn_t)BCM_FUNC_PTR(wlc_get_mem),
	                       (ecg_free_fn_t)BCM_FUNC_PTR(wlc_free_mem),
	                       wlc)) == NULL) {
		WL_PASN_ERR(("pasn_auth_state_init_crypto_info allocate ECC group failed\n"));
		err = BCME_NOMEM;
		goto done;
	}
	/* Allocate a big number context required for EC functions */
	len_bits = ecg_get_bn_param(crypto_info->group, ECG_PARAM_BN_BIT_LEN, 0);
	if ((crypto_info->bnx = bn_ctx_alloc((bn_alloc_fn_t)BCM_FUNC_PTR(wlc_get_mem),
	                                     (bn_free_fn_t)BCM_FUNC_PTR(wlc_free_mem),
	                                     wlc,
	                                     len_bits)) == NULL) {
		WL_PASN_ERR(("pasn_auth_state_init_crypto_info allocate "
			"big number context failed\n"));
		err = BCME_NOMEM;
		goto done;
	}
	crypto_info->prime_len = ecg_get_bn_param(crypto_info->group, ECG_PARAM_BN_BYTE_LEN, 0);
	/* Allocate memory for public key. */
	if ((crypto_info->public_key = ecg_elt_alloc(crypto_info->group)) == NULL) {
		WL_PASN_ERR(("pasn_auth_state_init_crypto_info allocate public_key failed\n"));
		err = BCME_NOMEM;
		goto done;
	}
	/* Generate ephemeral private key and do scalar operation to get public key.
	 * returns 1(success) or 0(failure).
	 */
	if (!ecdh_gen_keys(crypto_info->group, crypto_info->public_key, &crypto_info->private_key,
		BCM_FUNC_PTR(pasn_rand_bn), (void*)wlc, crypto_info->bnx)) {
		err = WL_PASN_E_CRYPTO_FAILURE;
		WL_PASN_ERR(("pasn_auth_state_init_crypto_info ecdh_gen_keys failed\n"));
		goto done;
	}

#ifdef PASN_DEBUG
	pasn_print_bn("private key", crypto_info->private_key);
	pasn_print_point("public key", crypto_info->public_key);
#endif

	/* AKM should be determined */
	ASSERT(rsn_info->sta_akm != RSN_AKM_NONE);
	if (rsn_info->sta_akm == RSN_AKM_NONE) {
		err = WL_PASN_E_CRYPTO_HASH_TYPE_FAILURE;
		goto done;
	}

	/* In spec:
	 * When there is no Base AKM, the hash algorithm is selected
	 * based on the pairwise Cipher Suite provided in the RSNE
	 * provided by the AP in the second PASN frame. SHA-256 is
	 * used as the hash algorithm, except for the ciphers
	 * 00-0F-AC:9 and 00-0F-AC:10 for which SHA-384 is used.
	 */
	if (rsn_info->sta_akm != RSN_AKM_PASN) {
		crypto_info->hash_type = bcmwpa_rsn_akm_to_hash(rsn_info->sta_akm);
	} else {
		if (isset(&rsn_info->p_ciphers, WPA_CIPHER_AES_GCM256) ||
			isset(&rsn_info->p_ciphers, WPA_CIPHER_CCMP_256)) {
			crypto_info->hash_type = HASH_SHA384;
		} else {
			crypto_info->hash_type = HASH_SHA256;
		}
	}

	if (crypto_info->hash_type == HASH_SHA384) {
		rsn_info->mic_len = SHA2_SHA384_DIGEST_LEN / 2u;
	} else {
		/* HASH_SHA256 */
		rsn_info->mic_len = SHA2_SHA256_DIGEST_LEN / 2u;
	}

done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_auth_state_init_crypto_info failed with err %d\n", err));
	}
	return err;
}

/** @brief Initialize key info used by pasn session by given
 * PTK(KCK||TK||KDK) and PTK length.
 *
 * @param[in] *ctx pointer to wlc_info_t
 * @param[in] *auth_state pointer to pasn_session_state_t
 * @param[in] *ptk pointer to ptk to be instored in key info.
 * @param[in] ptk_len ptk length
 * @return BCME_OK or error code.
 */
static int
pasn_auth_state_init_key_info(wlc_info_t *wlc, pasn_session_state_t	*auth_state,
	uint8 *ptk, uint16 ptk_len)
{
	pasn_session_key_info_t *key_info = auth_state->key_info;
	uint16 kdk_len = auth_state->rsn_info->kdk_len;
	int err = BCME_OK;

	if (key_info != NULL) {
		ASSERT(0);
		err = WL_PASN_E_AUTH_FAILURE;
		goto done;
	}

	/* Validate ptk_len */
	if (ptk_len < (auth_state->rsn_info->kck_len + auth_state->rsn_info->tk_len + kdk_len)) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}

	if ((key_info = auth_state->key_info = MALLOCZ(wlc->osh,
		sizeof(*auth_state->key_info))) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}

	/* save KCK */
	if ((key_info->kck = MALLOCZ(wlc->osh, auth_state->rsn_info->kck_len)) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}
	key_info->kck_len = auth_state->rsn_info->kck_len;
	if ((err = memcpy_s(key_info->kck, key_info->kck_len,
		ptk, key_info->kck_len)) != BCME_OK) {
		goto done;
	}

	/* save TK */
	if ((key_info->tk = MALLOCZ(wlc->osh,
		auth_state->rsn_info->tk_len)) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}
	key_info->tk_len = auth_state->rsn_info->tk_len;
	if ((err = memcpy_s(key_info->tk, key_info->tk_len,
		&ptk[key_info->kck_len], key_info->tk_len)) != BCME_OK) {
		goto done;
	}

	if (!kdk_len) {
		/* Nothing to do */
		goto done;
	}

	/* save KDK */
	if ((key_info->kdk = MALLOCZ(wlc->osh, kdk_len)) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}
	key_info->kdk_len = kdk_len;
	if ((err = memcpy_s(key_info->kdk, key_info->kdk_len,
		&ptk[key_info->kck_len + key_info->tk_len],
		key_info->kdk_len)) != BCME_OK) {
		goto done;
	}
done:
	if (err != BCME_OK) {
		/* Err handler function will free auth_state memory */
		WL_PASN_ERR(("pasn_auth_state_init_key_info failed with err %d\n", err));
	}
	return err;
}
#endif /* PASN_NOT_YET */

/** @brief Free the memory allocated by external data info of pasn session.
 *
 * @param[in] *wlc pointer to wlc_info_t
 * @param[in] *auth_state pointer to pasn_session_state_t
 * @return NULL
 */
static void
pasn_auth_state_free_ext_data_info(wlc_info_t *wlc, pasn_session_state_t *auth_state)
{
	pasn_session_ext_data_info_t *ext_data_info = NULL;

	if (auth_state == NULL || auth_state->ext_data_info == NULL) {
		return;
	}
	ext_data_info = auth_state->ext_data_info;

	if (ext_data_info != NULL) {
		if (ext_data_info->ext_data != NULL) {
			MFREE(wlc->osh, ext_data_info->ext_data, ext_data_info->ext_data_len);
			ext_data_info->ext_data = NULL;
			ext_data_info->ext_data_len = 0;
		}
		if (ext_data_info->pmk != NULL) {
			MFREE(wlc->osh, ext_data_info->pmk, ext_data_info->pmk_len);
			ext_data_info->pmk = NULL;
			ext_data_info->pmk_len = 0;
		}
		if (ext_data_info->pmkid != NULL) {
			MFREE(wlc->osh, ext_data_info->pmkid, ext_data_info->pmkid_len);
			ext_data_info->pmkid = NULL;
			ext_data_info->pmkid_len = 0;
		}
		MFREE(wlc->osh, auth_state->ext_data_info, sizeof(*ext_data_info));
		auth_state->ext_data_info = NULL;
	}
}

/** @brief Reset pasn_session_auth_state to init phase.
 * Called by comeback state and auth state de-initialization.
 *
 * @param[in] *sn pointer to session
 * @return NULL
 */
void
pasn_auth_state_reset(pasn_session_info_t *sn)
{
	pasn_session_state_t *auth_state;
	wlc_info_t *wlc;

	if (sn->auth_state == NULL) {
		return;
	}
	wlc = sn->cfg->wlc;
	auth_state = sn->auth_state;

#ifdef PASN_NOT_YET
	if (PASN_EST_PMKSA(sn)) {
		WL_PASN_INFO(("call ext data handler to abort\n"));
		(void)pasn_session_request_ext_data(sn, FALSE, TRUE);
	}
#endif /* PASN_NOT_YET */

	auth_state->auth_retries = 0;
	auth_state->auth_seq = 0;
	//bcmwpa_rsn_ie_info_rel_ref(&auth_state->rsn_info, wlc->osh, FALSE);
	//bcmwpa_rsn_ie_info_rel_ref(&auth_state->peer_rsn_info, wlc->osh, FALSE);
	//pasn_auth_state_free_crypto_info(wlc, auth_state);
	//pasn_auth_state_free_mic_info(wlc, auth_state);
	pasn_auth_state_free_ext_data_info(wlc, auth_state);
	//wlc_bss_info_free_def(wlc->osh, &sn->auth_state->target_bss);
}

/** @brief PASN authentication is done successfully, free unused memory
 *
 * @param[in] *wlc pointer to wlc_info_t
 * @param[in] *auth_state pointer to pasn_session_state_t
 * @return NULL
 */
void
pasn_auth_state_cleanup(wlc_info_t *wlc, pasn_session_state_t *auth_state)
{
	if (auth_state == NULL) {
		return;
	}
#ifdef PASN_NOT_YET
	pasn_auth_state_free_crypto_info(wlc, auth_state);
	pasn_auth_state_free_mic_info(wlc, auth_state);
#endif /* PASN_NOT_YET */
	pasn_auth_state_free_ext_data_info(wlc, auth_state);
	if (auth_state->cookie != NULL) {
		MFREE(wlc->osh, auth_state->cookie, auth_state->cookie_len);
		auth_state->cookie = NULL;
		auth_state->cookie_len = 0;
	}
}

#ifdef PASN_NOT_YET
/** @brief Lookup the pmk info of peer.
 *
 * @param[in] *sn pointer to session
 * @return pmk info pointer
 */
const wlc_pmk_info_t *
pasn_get_pmk_info(pasn_session_info_t *sn)
{
	int idx;
	wlc_pmk_info_t pmk_info_in = {0};
	const wlc_pmk_info_t *pmk_info_out = NULL;
	wlc_info_t *wlc = sn->cfg->wlc;
	wlc_bsscfg_t *cfg = NULL;

	//FOREACH_ALL_WLC_BSS(wlc, idx, cfg)
	FOREACH_BSS(wlc, idx, cfg) {
		/* Get PMKID corresponding to the peer from local DB */
		pmk_info_in.peer_mac = &(sn->config->peer_addr);
		pmk_info_out = wlc_pmk_get_info(cfg, &pmk_info_in, WLC_PMK_MAC_MASK);
		if (pmk_info_out && pmk_info_out->pmkid && pmk_info_out->pmkid_len) {
			WL_PASN_INFO(("pasn_get_pmk_info: pmk found for session[%d].\n", sn->sid));
			break;
		}
		pmk_info_out = NULL;
	}
	return pmk_info_out;
}

/** @brief validate the PMKID and PMKID count in peer's RSNIE
 *
 * @param[in] *sn pointer to session
 * @param[in] *rsn_ie_info_t pointer to peer rsn info
 * @return BCME_OK or error code.
 */
static int
pasn_check_wpa2ie_pmkid(pasn_session_info_t *sn, rsn_ie_info_t *peer_rsn_info)
{
	const uint8* pmkid = NULL;
	uint16 pmkid_len = 0;
	int pmkids_offset;
	bool found_pmkid = FALSE;
	int i;
	int status = DOT11_SC_INVALID_PMKID;
	uint8 err_at = 0;

	/* PMKID is not expected in RSN IE of AP's bcn/probe resp. */
	if (peer_rsn_info->dev_type == DEV_AP) {
		if (peer_rsn_info->pmkid_count) {
			err_at = 1;
		} else {
			status = DOT11_SC_SUCCESS;
		}
		goto done;
	}

	/* Expect PMKID peer when the policy is using cached PMK. */
	if (PASN_USE_PMKSA(sn) && !peer_rsn_info->pmkid_count) {
		err_at = 2;
		goto done;
	}

	if (PASN_NAN(sn) && PASN_USE_PMKSA(sn)) {
		/* pmkid verification is done in NAN module
		 * Do basic check in PASN.
		 */
		WL_PASN_INFO(("pasn_check_wpa2ie_pmkid: Skip PMKID verification.\n"));
		status = DOT11_SC_SUCCESS;
		goto done;
	}

	if (PASN_USE_PMKSA(sn)) {
		const wlc_pmk_info_t *pmk_info = pasn_get_pmk_info(sn);
		if (!pmk_info) {
			WL_PASN_ERR(("pasn_check_wpa2ie_pmkid: no peer PMKID in DB\n"));
			err_at = 3;
			goto done;
		}
		pmkid = pmk_info->pmkid;
		pmkid_len = WPA2_PMKID_LEN;
	} else if (PASN_EST_PMKSA(sn)) {
		/* PMKID is not expected in RSN IE of the first PASN authentication frame. */
	    if (sn->auth_state->auth_seq == PASN_AUTH_1) {
			if (peer_rsn_info->pmkid_count) {
				err_at = 4;
			} else {
				status = DOT11_SC_SUCCESS;
			}
			goto done;
		}
		/* PMKID is not available on local */
		if (!sn->auth_state->ext_data_info ||
			!sn->auth_state->ext_data_info->pmkid ||
			!sn->auth_state->ext_data_info->pmkid_len) {
			err_at = 5;
			goto done;
		}
		pmkid = sn->auth_state->ext_data_info->pmkid;
		pmkid_len = sn->auth_state->ext_data_info->pmkid_len;
	} else {
		/* PMKID is not expected in RSN IE if no PMKSA is used. */
		if (peer_rsn_info->pmkid_count) {
			err_at = 6;
		} else {
			status = DOT11_SC_SUCCESS;
		}
		goto done;
	}

	/* compare local DB PMKID with PMKIDs present in OTA Frame */
	pmkids_offset = peer_rsn_info->pmkids_offset;
	for (i = 0; i < peer_rsn_info->pmkid_count; i++) {
		if ((pmkid_len == WPA2_PMKID_LEN) &&
			(memcmp(pmkid, ((const uint8*)(peer_rsn_info->rsn_ie) + pmkids_offset),
				WPA2_PMKID_LEN) == 0))
		//if (bcm_match_buffers(pmkid, pmkid_len,
		//	((const uint8*)(peer_rsn_info->rsn_ie) + pmkids_offset), WPA2_PMKID_LEN))
		{
			WL_PASN_INFO(("pasn_check_wpa2ie_pmkid PMKID is valid.\n"));
			found_pmkid = TRUE;
			break;
		} else {
			pmkids_offset += WPA2_PMKID_LEN;
		}
	}

	if (found_pmkid == TRUE) {
		status = DOT11_SC_SUCCESS;
	} else {
		err_at = 7;
	}

done:
	if (status != DOT11_SC_SUCCESS) {
		WL_PASN_ERR(("pasn_check_wpa2ie_pmkid invalid pmkid and count."
			" err_at %d\n", err_at));
	}
	return status;
}

/** @brief Initialize RSNXE capability. Not applicable to AP.
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code.
 */
static int
pasn_non_ap_set_sae_rsnxe_cap(pasn_session_info_t *sn)
{
	rsn_ie_info_t *pasn_rsn_info;
	wlc_sae_config_info_t sae_config = {0};
	int err = BCME_OK;

	/* AP inherits rsnxe_cap from bsscfg */
	if (!PASN_AP(sn)) {
		err = wlc_pasn_get_sae_config(sn->cfg->wlc->pasn, sn->cfg, &sae_config);
		if (err != BCME_OK) {
			goto done;
		}
		pasn_rsn_info = sn->auth_state->rsn_info;
		if (sae_config.pwe & SAE_PWE_H2E) {
			STATIC_ASSERT(sizeof(pasn_rsn_info->rsnxe_cap)*NBBY >
				DOT11_EXT_RSN_CAP_SAE_H2E);
			setbit(&pasn_rsn_info->rsnxe_cap, DOT11_EXT_RSN_CAP_SAE_H2E);
		}
#ifdef WL_SAE_PK
		if (sae_config.pk) {
			STATIC_ASSERT(sizeof(pasn_rsn_info->rsnxe_cap)*NBBY >
				DOT11_EXT_RSN_CAP_SAE_PK);
			setbit(&pasn_rsn_info->rsnxe_cap, DOT11_EXT_RSN_CAP_SAE_PK);
		}
#endif /* WL_SAE_PK */
	}
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_non_ap_set_sae_rsnxe_cap failed with err %d\n", err));
	}
	return err;
}
#endif /* PASN_NOT_YET */

/** @brief Determine the base AKM to be used to derive PMKSA and complete configuration.
 * 1. The base AKM is advertised in Peer's RSN IE.
 * 2. ext_data_handler for the base AKM is registered to support
 * the tunneling.
 *
 * @param[in] *sn pointer to session
 * @param[in] base_akms mask of supported base AKMs
 * @return BCME_OK or error code.
 */
static int
pasn_setup_pmksa_prep(pasn_session_info_t *sn, rsn_akm_mask_t base_akms)
{
	uint i = 0;
	uint16 akm_type = RSN_AKM_NONE;
	pasn_ext_data_handler_t *data_hdl = NULL;
	int err = BCME_OK;

	/* Go through the list to select akm type */
	for (i = 0; i < sn->pasn_info->max_num_hdls; i++) {
		if (sn->pasn_info->ext_data_hdl[i]) {
#ifdef PASN_NOT_YET
			//if ((base_akms & BCM_BIT(sn->pasn_info->ext_data_hdl[i]->akm)) &&
			//	sn->pasn_info->ext_data_hdl[i])
#endif /* PASN_NOT_YET */
			if ((base_akms == sn->pasn_info->ext_data_hdl[i]->akm) &&
				sn->pasn_info->ext_data_hdl[i]) {
				akm_type = sn->pasn_info->ext_data_hdl[i]->akm;
				data_hdl = sn->pasn_info->ext_data_hdl[i];
				break;
			}
		}
	}

	if (akm_type == RSN_AKM_NONE) {
		err = BCME_NOTFOUND;
		goto done;
	}

	ASSERT(sn->auth_state->ext_data_info == NULL);

	/* Good to setup external data handling context */
	//if (sn->auth_state->ext_data_info == NULL)
	if ((sn->auth_state->ext_data_info =
		(pasn_session_ext_data_info_t *)MALLOCZ(PASN_OSH(sn),
		sizeof(*sn->auth_state->ext_data_info))) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}

	sn->auth_state->ext_data_info->data_hdl = data_hdl;
	sn->flags |= WL_PASN_SESSION_FLAG_TUNNELED_AKM;
#ifdef PASN_NOT_YET
	sn->auth_state->rsn_info->sta_akm = akm_type;
	sn->flags &= ~WL_PASN_SESSION_FLAG_CACHED_PMK;
#endif /* PASN_NOT_YET */

	WL_PASN_INFO(("pasn_setup_pmksa_prep AKM %d\n", akm_type));
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_setup_pmksa_prep failed with err %d\n", err));
	}
	return err;
}

#ifdef PASN_NOT_YET
/** @brief Determine the authentication policy(Auth/No Auth) to be used
 * based on:
 * 1. Base akm advertised in peer RSN IE.
 * 2. Authentication policy supported by local.
 *
 * @param[in] *sn pointer to session
 * @param[in] *peer_rsn_info pointer to peer rsn info
 * @return DOT11_SC_SUCCESS or other status code.
 */
static uint16
pasn_check_policy(pasn_session_info_t *sn, rsn_ie_info_t *peer_rsn_info)
{
	rsn_akm_mask_t base_akms;
	rsn_ie_info_t *pasn_rsn_info = sn->auth_state->rsn_info;
	const wlc_pmk_info_t *pmk_info = NULL;
	uint16 status = DOT11_SC_FAILURE;

	base_akms = peer_rsn_info->akms & PASN_BASE_AKM_MASK;

	/* If at least one BASE AKM is advertised by AP, PASN leverages a cached PMK
	 * for a Base AKM, or establishs a PMKSA via PASN exchange.
	 */
	if (base_akms) {
		WL_PASN_INFO(("pasn_check_policy base_akms :0x%x\n", base_akms));
		if (sn->config->policy & (WL_PASN_POLICY_USE_PMKSA | WL_PASN_POLICY_SETUP_PMKSA)) {
			pmk_info = pasn_get_pmk_info(sn);
			if (((PASN_RESPONDER(sn) && (peer_rsn_info->pmkid_count != 0)) ||
				PASN_INITIATOR(sn)) && pmk_info &&
				isset(&base_akms, pmk_info->akm)) {
				/* PASN leverages a cached PMK to derive PTKSA */
				sn->flags &= ~WL_PASN_SESSION_FLAG_TUNNELED_AKM;
				sn->flags |= WL_PASN_SESSION_FLAG_CACHED_PMK;
				pasn_rsn_info->sta_akm = pmk_info->akm;
				sn->auth_state->key_lifetime_sec = MIN(pmk_info->time_left,
					PASN_MS_TO_SEC(sn->config->key_lifetime_ms));
				status = DOT11_SC_SUCCESS;
			} else if ((pmk_info == NULL) &&
				(peer_rsn_info->pmkid_count != 0)) {
				/* PMKID is included in peer's RSN IE, but
				 * is not in local database, reject peer with
				 * INVALID PMKID status code.
				 */
				WL_PASN_ERR(("pasn_check_policy peer PMKID mismatch\n"));
				status = DOT11_SC_INVALID_PMKID;
			} else if (sn->config->policy & WL_PASN_POLICY_SETUP_PMKSA) {
				/* PASN to determine the base AKM */
				if (pasn_setup_pmksa_prep(sn, base_akms) == BCME_OK) {
					status = DOT11_SC_SUCCESS;
				}
			}
		}
	}

	/* PASN PTKSA will be derived without PMKSA. */
	if ((status != DOT11_SC_SUCCESS) &&
		(status != DOT11_SC_INVALID_PMKID) &&
		(sn->config->policy & WL_PASN_POLICY_ALLOW_NO_PMKSA) &&
		isset(&base_akms, RSN_AKM_PASN)) {
		sn->flags &= ~(WL_PASN_SESSION_FLAG_CACHED_PMK | WL_PASN_SESSION_FLAG_TUNNELED_AKM);
		pasn_rsn_info->sta_akm = RSN_AKM_PASN;
		status = DOT11_SC_SUCCESS;
	}
	return status;
}

/** @brief Verify if base akm/pasn akm coordinate with local policy.
 * Get external data handler based on akm.
 * This function will valiate AKM in AP's beacon and in PASN auth frames.
 * There might be several akms advertised in AP's beacon,
 * meanwhile only one akm(base akm) is included in PASN auth frames.
 *
 * @param[in] *sn pointer to session
 * @param[in] *peer_rsn_info pointer to peer rsn info
 * @return DOT11_SC_SUCCESS or other status code.
 */
static uint16
pasn_check_akms(pasn_session_info_t *sn, rsn_ie_info_t *peer_rsn_info)
{
	rsn_ie_info_t *pasn_rsn_info = sn->auth_state->rsn_info;
	uint16 status = DOT11_SC_INVALID_AKMP;

	ASSERT(pasn_rsn_info != NULL);

	/* Don't start PASN exchange if AP doesn't advertise PASN akm in its beacon. */
	if (!isset(&peer_rsn_info->akms, RSN_AKM_PASN) && peer_rsn_info->dev_type == DEV_AP) {
		WL_PASN_ERR(("PASN AKM (0x%x) is not advertised by AP.\n",
			peer_rsn_info->akms));
		goto done;
	}

	/* local has picked up base AKM, check if peer matches. */
	if (pasn_rsn_info->sta_akm != RSN_AKM_NONE) {
		if (pasn_rsn_info->sta_akm == peer_rsn_info->sta_akm) {
			status = DOT11_SC_SUCCESS;
		}
		goto done;
	}
	status = pasn_check_policy(sn, peer_rsn_info);
done:
	if (status != DOT11_SC_SUCCESS) {
		WL_PASN_ERR(("pasn_check_akms failed with status %d\n", status));
	} else {
		WL_PASN_ERR(("pasn_check_akms sta akm %d flags 0x%x\n",
			pasn_rsn_info->sta_akm, sn->flags));
	}
	return status;

}

/** @brief Verify peer's pairwise cipher.
 *
 * @param[in] *sn pointer to session
 * @param[in] *peer_rsn_info pointer to peer rsn info
 * @return DOT11_SC_SUCCESS or other status code.
 */
static uint16
pasn_check_p_ciphers(pasn_session_info_t *sn, rsn_ie_info_t *peer_rsn_info)
{
	rsn_ie_info_t *pasn_rsn_info = sn->auth_state->rsn_info;
	uint32 p_ciphers;
	uint16 status = DOT11_SC_INVALID_PAIRWISE_CIPHER;

	/* local has picked up pairwise cipher, check if peer matches. */
	if (pasn_rsn_info->sta_cipher != WPA_CIPHER_NONE) {
		if (pasn_rsn_info->sta_cipher == peer_rsn_info->sta_cipher) {
			status = DOT11_SC_SUCCESS;
		}
		goto done;
	}

	if (peer_rsn_info->dev_type == DEV_AP) {
		p_ciphers = peer_rsn_info->p_ciphers;
	} else {
		p_ciphers = BCM_BIT(peer_rsn_info->sta_cipher);
	}
	if (WSEC_AES_ENABLED(sn->config->wsec) && (p_ciphers & WPA_UNICAST_AES_MASK)) {
		if ((isset(&p_ciphers, WPA_CIPHER_AES_GCM256)) &&
			(isset(&sn->config->cur_algos, CRYPTO_ALGO_AES_GCM256))) {
			pasn_rsn_info->sta_cipher = WPA_CIPHER_AES_GCM256;
			sn->auth_state->ucipher = CRYPTO_ALGO_AES_GCM256;
		} else if ((isset(&p_ciphers, WPA_CIPHER_AES_GCM)) &&
			(isset(&sn->config->cur_algos, CRYPTO_ALGO_AES_GCM))) {
			pasn_rsn_info->sta_cipher = WPA_CIPHER_AES_GCM;
			sn->auth_state->ucipher = CRYPTO_ALGO_AES_GCM;
		} else {
			pasn_rsn_info->sta_cipher = WPA_CIPHER_AES_CCM;
			sn->auth_state->ucipher = CRYPTO_ALGO_AES_CCM;
		}
		status = DOT11_SC_SUCCESS;
	}
done:
	if (status != DOT11_SC_SUCCESS) {
		WL_PASN_ERR(("pasn_check_p_ciphers failed with status %d\n", status));
	}
	return status;
}

/** @brief Parse peer's RSNIE.
 *
 * @param[in] *sn pointer to session
 * @param[in] *peer_rsn_info pointer to peer rsn info
 * @return DOT11_SC_SUCCESS or other status code.
 */
static uint16
pasn_parse_peer_rsn_info(pasn_session_info_t *sn, rsn_ie_info_t *peer_rsn_info)
{
	rsn_ie_info_t *pasn_rsn_info;
	uint16 status = DOT11_SC_SUCCESS;
	int err_at = 0;

	if (peer_rsn_info->parse_status != BCME_OK) {
		status = DOT11_SC_INVALID_RSNIE;
		err_at = 1;
		goto done;
	}
	if (!(peer_rsn_info->auth_ie_type & RSN_AUTH_IE)) {
		err_at = 2;
		goto done;
	}
	/* Validates RSNE to ensure the AKM,
	 * Pairwise Cipher, MFPC and MFPR capabilities, No Pairwise bit,
	 * and Group Ciphers fields (of length 0) are set as expected.
	 * Otherwise processing status is set appropriately.
	 */
	/* Allocate pasn rsn info when:
	 * STA is going to start PASN exchange.
	 * AP receives the first PASN auth frame from STA.
	 */
	if ((PASN_STA(sn) && peer_rsn_info->dev_type == DEV_AP) ||
		PASN_RESPONDER(sn)) {
		/* init and configure session rsn info */
		if (pasn_auth_state_init_rsn_info(sn) != BCME_OK) {
			status = DOT11_SC_FAILURE;
			err_at = 3;
			goto done;
		}
		/* NON-AP: configure rsnxe sae related info based on fw capabilities */
		if (!PASN_AP(sn) &&
			pasn_non_ap_set_sae_rsnxe_cap(sn) != BCME_OK) {
			status = DOT11_SC_FAILURE;
			err_at = 4;
			goto done;
		}
	}
	pasn_rsn_info = sn->auth_state->rsn_info;
	ASSERT(pasn_rsn_info);
	if ((status = pasn_check_akms(sn, peer_rsn_info)) != DOT11_SC_SUCCESS) {
		err_at = 5;
		goto done;
	}

	if ((status = pasn_check_p_ciphers(sn, peer_rsn_info)) != DOT11_SC_SUCCESS) {
		err_at = 6;
		goto done;
	}

	/* Validation required by RSN IE in PASN auth frame.
	 * RSN IE in PASN auth frame has dev_type as DEV_STA,
	 * DEV_AP implies the peer RSN IE is in AP's bcn/probe resp.
	 */
	if (peer_rsn_info->dev_type != DEV_AP) {
		if (WLC_MFP_ENAB(sn->cfg->wlc->pub)) {
			if ((peer_rsn_info->caps & (RSN_CAP_MFPR | RSN_CAP_MFPC)) !=
				(RSN_CAP_MFPR | RSN_CAP_MFPC)) {
				status = DOT11_SC_INVALID_RSNIE_CAP;
				err_at = 7;
				goto done;
			}
		} else {
			/* Unexpected. PASN requires MFP. */
			status = DOT11_SC_FAILURE;
			err_at = 8;
			goto done;
		}

		/* Fail if OCVC in PASN auth RSN IE conflicts with OCVC in AP beacon RSN IE. */
		if (PASN_STA(sn) &&
			(peer_rsn_info->caps & RSN_CAP_OCVC) !=
			(RSN_INFO_GET_FROM_BI(sn->auth_state->target_bss)->caps & RSN_CAP_OCVC)) {
			status = DOT11_SC_INVALID_RSNIE_CAP;
			err_at = 9;
			goto done;
		}

		if (peer_rsn_info->caps & RSN_CAP_NOPAIRWISE) {
			status = DOT11_SC_INVALID_RSNIE_CAP;
			err_at = 10;
			goto done;
		}

		if (peer_rsn_info->g_cipher != WPA_CIPHER_TPK ||
			peer_rsn_info->g_mgmt_cipher != WPA_CIPHER_TPK) {
			status = DOT11_SC_INVALID_GROUP_CIPHER;
			err_at = 11;
			goto done;
		}

		/* For setup_pmksa on Initiator, pmkid is derived after processing
		 * tunneled data, postpone the validation after data_wait.
		 */
		if (((PASN_STA(sn) && (peer_rsn_info->dev_type != DEV_AP)) ||
			PASN_NAN_INITIATOR(sn)) && PASN_EST_PMKSA(sn)) {
			if (peer_rsn_info->pmkid_count) {
				WL_PASN_INFO(("pasn_parse_peer_rsn_info: "
					"postpone PMKID verification.\n"));
				status = DOT11_SC_SUCCESS;
			} else {
				status = DOT11_SC_INVALID_PMKID;
				err_at = 12;
				goto done;
			}
		} else if ((status = pasn_check_wpa2ie_pmkid(sn,
			peer_rsn_info)) != DOT11_SC_SUCCESS) {
			err_at = 13;
			goto done;
		}

		if (pasn_rsn_info->sta_cipher == WPA_CIPHER_AES_GCM256 ||
			pasn_rsn_info->sta_cipher == WPA_CIPHER_CCMP_256) {
			pasn_rsn_info->tk_len = EAPOL_WPA_TEMP_ENCR_KEY_MAX_LEN;
		} else {
			pasn_rsn_info->tk_len = EAPOL_WPA_TEMP_ENCR_KEY_MAX_LEN / 2u;
		}
	}

done:
	if (status != DOT11_SC_SUCCESS) {
		WL_PASN_ERR(("pasn_parse_peer_rsn_info failed with status %d err_at %d\n",
			status, err_at));
	}
	return status;
}
#endif  /* PASN_NOT_YET */

/** @brief Parses AP's RSN IE and generate ephemeral keys
 * prior to initiate the PASN exchange.
 *
 * @param[in] *sn pointer to session
 * @param[in] *bi pointer to bss info of AP
 * @return BCME_OK or err code.
 */
int
pasn_process_ap_info(pasn_session_info_t *sn, wlc_bss_info_t *bi)
{
	int err = BCME_OK;

	ASSERT(PASN_STA(sn));

	ASSERT(sn->auth_state->target_bss == NULL);
	if ((sn->auth_state->target_bss = WLC_BSS_INFO_DUP(sn->cfg->wlc, bi)) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}

#ifdef PASN_NOT_YET
	if ((status = pasn_parse_peer_rsn_info(sn, RSN_INFO_GET_FROM_BI(bi))) != DOT11_SC_SUCCESS) {
		err = BCME_UNSUPPORTED;
		goto done;
	}

	if ((sn->auth_state->rsn_info->sta_akm == RSN_AKM_SAE_PSK) &&
		PASN_EST_PMKSA(sn) &&
		!(isset(&RSN_INFO_GET_FROM_BI(bi)->rsnxe_cap, DOT11_EXT_RSN_CAP_SAE_H2E) &&
		isset(&sn->auth_state->rsn_info->rsnxe_cap, DOT11_EXT_RSN_CAP_SAE_H2E))) {
		WL_PASN_ERR(("H2E is not supported on AP when base AKM is SAE_PSK\n"));
		err = BCME_UNSUPPORTED;
		goto done;
	}

	RSN_INFO_GET_FROM_BI(sn->auth_state->target_bss)->sta_akm =
	        sn->auth_state->rsn_info->sta_akm;
	RSN_INFO_GET_FROM_BI(sn->auth_state->target_bss)->sta_cipher =
	        sn->auth_state->ucipher;
#endif /* PASN_NOT_YET */

done:
	return err;
}

#ifdef PASN_NOT_YET
#define NAN_BASE_AKMS	(BCM_BIT(RSN_AKM_SAE_PSK))
/** @brief Unlike STA/AP mode, NAN initiator will determine AKM and rsn_info
 * prior to initiate the PASN exchange per NAN configuration .
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or err code.
 */
int
pasn_nan_initiator_setup_rsn_info(pasn_session_info_t *sn)
{
	int err = BCME_OK;
	rsn_ie_info_t *pasn_rsn_info;
	const wlc_pmk_info_t *pmk_info = NULL;
	rsn_akm_mask_t base_akms = NAN_BASE_AKMS;

	ASSERT(PASN_NAN(sn));

	/* init and configure session rsn info */
	if ((err = pasn_auth_state_init_rsn_info(sn)) != BCME_OK) {
		goto done;
	}
	pasn_rsn_info = sn->auth_state->rsn_info;

	/* determine AKM based on policy */
	if (sn->config->policy & (WL_PASN_POLICY_USE_PMKSA | WL_PASN_POLICY_SETUP_PMKSA)) {
		/* PASN to determine the base AKM */
		pmk_info = pasn_get_pmk_info(sn);
		if (pmk_info && (isset(&base_akms, pmk_info->akm))) {
			/* PASN leverages a cached PMK to derive PTKSA */
			sn->flags &= ~WL_PASN_SESSION_FLAG_TUNNELED_AKM;
			sn->flags |= WL_PASN_SESSION_FLAG_CACHED_PMK;
			pasn_rsn_info->sta_akm = pmk_info->akm;
		} else if (sn->config->policy & WL_PASN_POLICY_SETUP_PMKSA) {
			/* failure is allowed because fw may pick AKM_PASN */
			(void)pasn_setup_pmksa_prep(sn, NAN_BASE_AKMS);
		}
	}
	/* PASN PTKSA will be derived without PMKSA. */
	if ((pasn_rsn_info->sta_akm == RSN_AKM_NONE) &&
		(sn->config->policy & WL_PASN_POLICY_ALLOW_NO_PMKSA)) {
		sn->flags &= ~(WL_PASN_SESSION_FLAG_CACHED_PMK | WL_PASN_SESSION_FLAG_TUNNELED_AKM);
		pasn_rsn_info->sta_akm = RSN_AKM_PASN;
	}

	if (pasn_rsn_info->sta_akm == RSN_AKM_SAE_PSK) {
		if ((err = pasn_non_ap_set_sae_rsnxe_cap(sn)) != BCME_OK) {
			goto done;
		}
	} else if (pasn_rsn_info->sta_akm == RSN_AKM_NONE) {
		err = WL_PASN_E_AUTH_PASN_AKM_NOT_SUPPORTED;
		goto done;
	}

	/* Determine unicast cipher based on algo configuration */
	ASSERT(WSEC_AES_ENABLED(sn->config->wsec));
	if (isset(&sn->config->cur_algos, CRYPTO_ALGO_AES_GCM256)) {
		pasn_rsn_info->sta_cipher = WPA_CIPHER_AES_GCM256;
		sn->auth_state->ucipher = CRYPTO_ALGO_AES_GCM256;
		pasn_rsn_info->tk_len = EAPOL_WPA_TEMP_ENCR_KEY_MAX_LEN;
	} else if (isset(&sn->config->cur_algos, CRYPTO_ALGO_AES_GCM)) {
		pasn_rsn_info->sta_cipher = WPA_CIPHER_AES_GCM;
		sn->auth_state->ucipher = CRYPTO_ALGO_AES_GCM;
		pasn_rsn_info->tk_len = EAPOL_WPA_TEMP_ENCR_KEY_MAX_LEN / 2;
	} else {
		pasn_rsn_info->sta_cipher = WPA_CIPHER_AES_CCM;
		sn->auth_state->ucipher = CRYPTO_ALGO_AES_CCM;
		pasn_rsn_info->tk_len = EAPOL_WPA_TEMP_ENCR_KEY_MAX_LEN / 2;
	}

done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_save_f1_auth failed with err %d\n", err));
	}
	return err;
}

/** @brief Save RSN IE data in 2nd PASN authentiation frame for MIC computation.
 * NAN only .
 *
 * @param[in] *sn pointer to session
 * @param[in] *ie rsn ie data in second pasn authentication frame.
 * @param[in] ie_len length of rsn ie data
 * @return BCME_OK or err code.
 */
static int
pasn_mic_save_rsn_ie(pasn_session_info_t *sn, uint8 *ie, uint ie_len)
{
	pasn_session_mic_info_t *mic_info = sn->auth_state->mic_info;
	int err = BCME_OK;
	ASSERT(mic_info != NULL);
	if (mic_info->rsn_ie != NULL) {
		MFREE(PASN_OSH(sn), mic_info->rsn_ie, mic_info->rsn_ie_len);
	}
	mic_info->rsn_ie_len = ie_len;
	if ((mic_info->rsn_ie = MALLOCZ(PASN_OSH(sn), mic_info->rsn_ie_len)) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}
	if ((err = memcpy_s(&mic_info->rsn_ie[0], mic_info->rsn_ie_len,
		ie, ie_len)) != BCME_OK) {
		goto done;
	}
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_mic_save_rsn_ie failed with err %d\n", err));
	}
	return err;
}

/** @brief Save RSNXE IE data in 2nd PASN authentiation frame for MIC computation.
 * NAN only .
 *
 * @param[in] *sn pointer to session
 * @param[in] *ie rsnxe ie data in second pasn authentication frame.
 * @param[in] ie_len length of rsnxe ie data
 * @return BCME_OK or err code.
 */
static int
pasn_mic_save_rsnxe_ie(pasn_session_info_t *sn, uint8 *ie, uint ie_len)
{
	pasn_session_mic_info_t *mic_info = sn->auth_state->mic_info;
	int err = BCME_OK;
	ASSERT(mic_info != NULL);
	if (mic_info->rsnxe_ie != NULL) {
		MFREE(PASN_OSH(sn), mic_info->rsnxe_ie, mic_info->rsnxe_ie_len);
	}
	mic_info->rsnxe_ie_len = ie_len;
	if ((mic_info->rsnxe_ie = MALLOCZ(PASN_OSH(sn), mic_info->rsnxe_ie_len)) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}
	if ((err = memcpy_s(&mic_info->rsnxe_ie[0], mic_info->rsnxe_ie_len,
		ie, ie_len)) != BCME_OK) {
		goto done;
	}
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_mic_save_rsnxe_ie failed with err %d\n", err));
	}
	return err;
}

/** @brief Get F1 auth by hashing the first PASN frame body for MIC computation of PASN third frame.
 *
 * @param[in] *wlc pointer to wlc info
 * @param[in] *auth_state pointer of session auth state.
 * @param[in] *body pointer to first PASN frame body
 * @param[in] body_len length of first PASN frame body
 * @return BCME_OK or err code.
 */
static int
pasn_mic_save_f1_auth(wlc_info_t *wlc, pasn_session_state_t *auth_state,
	uint8 *body, uint body_len)
{
	pasn_session_crypto_info_t	*crypto_info = auth_state->crypto_info;
	pasn_session_mic_info_t	*mic_info = auth_state->mic_info;
	sha2_ctx_t ctx;
	int err = BCME_OK;

	ASSERT(crypto_info);
	ASSERT(mic_info);

	/* f1_auth is not null if retransmit frame */
	if (mic_info->f1_auth != NULL) {
		MFREE(wlc->osh, mic_info->f1_auth,
			mic_info->f1_auth_len);
	}

	if (crypto_info->hash_type == HASH_SHA384) {
		mic_info->f1_auth_len = SHA2_SHA384_DIGEST_LEN;
	} else {
		/* HASH_SHA256 */
		mic_info->f1_auth_len = SHA2_SHA256_DIGEST_LEN;
	}

	if ((mic_info->f1_auth = MALLOCZ(wlc->osh, mic_info->f1_auth_len)) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}

	if ((err = sha2_init(&ctx, crypto_info->hash_type)) != BCME_OK) {
		goto done;
	}
	sha2_update(&ctx, body, body_len);
	sha2_final(&ctx, mic_info->f1_auth, mic_info->f1_auth_len);

done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_save_f1_auth failed with err %d\n", err));
	}
	return err;
}

/** @brief MIC related processing.
 * 1. Initialize MIC info pointer of session when building/parsing first auth frame
 * 2. save auth frame body when building/parsing 2nd/3rd auth frame.
 *
 * @param[in] *wlc pointer to wlc info
 * @param[in] *auth_state pointer of session auth state.
 * @param[in] auth_seq pasn frame auth sequence.
 * @param[in] *body pointer to 2nd/3rd PASN frame body
 * @param[in] body_len length of 2nd/3rd PASN frame body
 * @return BCME_OK or err code.
 */
static int
pasn_rx_save_mic_info(wlc_info_t *wlc, pasn_session_state_t *auth_state, uint16 auth_seq,
	uint8 *body, uint body_len)
{
	pasn_session_mic_info_t *mic_info = auth_state->mic_info;
	int err = BCME_OK;

	if (auth_seq == PASN_AUTH_1) {
		/* It will be freed in mic_info free function. */
		if (!mic_info) {
			if ((mic_info = auth_state->mic_info =
				(pasn_session_mic_info_t *)MALLOCZ(wlc->osh,
				sizeof(*auth_state->mic_info))) == NULL) {
				err = BCME_NOMEM;
				goto done;
			}
		}
		if ((err = pasn_mic_save_f1_auth(wlc, auth_state, body, body_len)) != BCME_OK) {
			goto done;
		}
	} else {
		/* For STA, save received auth seq 2 frame body pointer for mic validation.
		 * For AP, save received auth seq 3 frame body pointer for mic validation.
		 */
		ASSERT(!mic_info->rx_af_body && !mic_info->rx_af_body_len);
		if ((mic_info->rx_af_body = MALLOCZ(wlc->osh, body_len)) == NULL) {
			err = BCME_NOMEM;
			goto done;
		}
		mic_info->rx_af_body_len = body_len;
		if ((err = memcpy_s(mic_info->rx_af_body, mic_info->rx_af_body_len,
			body, body_len)) != BCME_OK) {
			mic_info->rx_af_body_len = 0;
			goto done;
		}
	}

done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_rx_save_mic_info failed with err %d\n", err));
	}
	return err;
}
#endif /* PASN_NOT_YET */

/** @brief Check if new pasn session is allowed.
 *
 * @param[in] *pasn_info pointer to pasn common info
 * @return TRUE if allowed, else FALSE.
 */
bool
pasn_allow_new_sessions(pasn_cmn_info_t *pasn_info)
{
	if (pasn_info->num_active_sessions > PASN_MAX_ACTIVE_SESSIONS) {
		return FALSE;
	}
	return TRUE;
}

#ifdef PASN_NOT_YET
/** @brief consolidate necessary info passed by ie management
 * to pasn_ie_data_t so that pasn can call common function to calc
 * IE length and build IE.
 *
 * @param[in] *ctx pointer to pasn common info
 * @param[in] *ft pointer to wlc_iem_ft_cbparm_t
 * @param[in] *buf pointer to ie buffer pointer
 * @param[in] buf_len length of ie buffer
 * @param[out] data pointer to pasn ie data structure.
 * @return pointer to session
 */
static pasn_session_info_t *
pasn_write_ie_prep(void *ctx, wlc_iem_ft_cbparm_t *ft, uint8 *buf,
	int buf_len, pasn_ie_data_t *data)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)ctx;
	pasn_session_info_t *sn = NULL;

	if (ft == NULL || pasn_info == NULL) {
		goto done;
	}
	sn = pasn_session_find(pasn_info, ft->pasn.sid);
	if (sn == NULL || IS_SN_FREE(sn)) {
		goto done;
	}
	bzero(data, sizeof(*data));
	data->auth_seq = ft->pasn.seq;
	data->ie = buf;
	data->ie_len = buf_len;
	data->status = ft->pasn.status;

done:
	return sn;
}

/** @brief Internal function to calc/build RSN IE of PASN auth frame.
 *
 * @param[in] *sn pointer to session
 * @param[in] *data pointer to pasn ie data structure.
 * @return BCME_OK or error code
 */
static int
pasn_build_rsn_ie(pasn_session_info_t *sn, pasn_ie_data_t *data)
{
	bcm_tlv_t *rsn_ie = NULL;
	int remain_len = 0;
	int ie_len = 0;
	bool is_write = ((data->ie) != NULL);
	int err = BCME_OK;

	rsn_ie_info_t *rsn_info = NULL;
	wpa_suite_mcast_t *mcast;
	wpa_suite_ucast_t *ucast;
	wpa_suite_auth_key_mgmt_t *mgmt;
	wpa_suite_t *bip;
	const wlc_pmk_info_t *pmk_info;
	uint8 *cap;

	rsn_info = sn->auth_state->rsn_info;

	if (is_write) {
		rsn_ie = (bcm_tlv_t *)(data->ie);
		remain_len = data->ie_len;
		rsn_ie->id = DOT11_MNG_RSN_ID;
		rsn_ie->data[0] = rsn_info->version;
		rsn_ie->data[1] = 0;
	}
	ie_len = WPA2_VERSION_LEN + BCM_TLV_HDR_SIZE;

	/* copy multicast cipher */
	if (is_write) {
		mcast = (wpa_suite_mcast_t *)(data->ie + ie_len);
		if ((err = memcpy_s(mcast->oui, data->ie_len - ie_len,
			WPA2_OUI, WPA2_OUI_LEN)) != BCME_OK) {
			goto done;
		}
		mcast->type = (uint8)rsn_info->g_cipher;
	}
	ie_len += sizeof(wpa_suite_mcast_t);

	/* select unicast cipher */
	if (is_write) {
		ucast = (wpa_suite_ucast_t *)(data->ie + ie_len);
		if ((err = memcpy_s(ucast->list[0].oui, data->ie_len - ie_len,
			WPA2_OUI, WPA2_OUI_LEN)) != BCME_OK) {
			goto done;
		}
		ucast->count.low = 1u;
		ucast->count.high = 0u;
		ucast->list[0].type = rsn_info->sta_cipher;
	}
	ie_len += (OFFSETOF(wpa_suite_ucast_t, list) + sizeof(wpa_suite_t));

	/* copy authenticated key management  */
	if (is_write) {
		mgmt = (wpa_suite_auth_key_mgmt_t *)(data->ie + ie_len);
		ASSERT(rsn_info->sta_akm);
		mgmt->count.low = 1u;
		mgmt->count.high = 0u;
		if ((err = memcpy_s(mgmt->list[0].oui, data->ie_len - ie_len,
			WPA2_OUI, WPA2_OUI_LEN)) != BCME_OK) {
			goto done;
		}
		mgmt->list[0].type = rsn_info->sta_akm;
	}
	ie_len += (OFFSETOF(wpa_suite_ucast_t, list) + sizeof(wpa_suite_t));

	/* WPA capabilities */
	if (is_write) {
		cap = (uint8 *)(data->ie + ie_len);
		cap[0] = rsn_info->caps & 0xff;
		cap[1] = (rsn_info->caps >> 8) & 0xff;
	}
	ie_len += RSN_CAP_LEN;

	/* initialize pmkid_count to 0 */
	if (is_write) {
		rsn_info->pmkid_count = 0;
		htol16_ua_store(rsn_info->pmkid_count, (uint8 *)(data->ie + ie_len));
	}
	/* write pmkid if any */
	if (PASN_USE_PMKSA(sn)) {
		pmk_info = pasn_get_pmk_info(sn);
		if (pmk_info && rsn_info->sta_akm == pmk_info->akm) {
			WL_PASN_INFO(("pasn_build_rsn_ie local akm %d pmk akm %d\n",
				rsn_info->sta_akm, pmk_info->akm));
			rsn_info->pmkid_count = 1u;
			if (is_write) {
				htol16_ua_store(rsn_info->pmkid_count,
					(uint8 *)(data->ie + ie_len));
				err = memcpy_s(data->ie + ie_len + WPA2_PMKID_COUNT_LEN,
					remain_len - ie_len - WPA2_PMKID_COUNT_LEN,
					pmk_info->pmkid, WPA2_PMKID_LEN);
				if (err != BCME_OK) {
					goto done;
				}
			}
			ie_len += WPA2_PMKID_LEN;
		} else {
			rsn_info->pmkid_count = 0;
		}
	} else if (PASN_EST_PMKSA(sn) &&
		sn->auth_state->ext_data_info &&
		sn->auth_state->ext_data_info->pmkid &&
		sn->auth_state->ext_data_info->pmkid_len) {
		pasn_session_ext_data_info_t *ext_data_info =
			sn->auth_state->ext_data_info;
		rsn_info->pmkid_count = 1u;
		if (is_write) {
			htol16_ua_store(rsn_info->pmkid_count,
				(uint8 *)(data->ie + ie_len));
			err = memcpy_s(data->ie + ie_len + WPA2_PMKID_COUNT_LEN,
				remain_len - ie_len - WPA2_PMKID_COUNT_LEN,
				ext_data_info->pmkid, ext_data_info->pmkid_len);
			if (err != BCME_OK) {
				goto done;
			}
		}
		ie_len += ext_data_info->pmkid_len;
	}
	ie_len += WPA2_PMKID_COUNT_LEN;

	/* write group mgmt cipher */
	if (is_write) {
		bip = (wpa_suite_t*)(data->ie + ie_len);
		if ((err = memcpy_s(&bip->oui[0], WPA2_OUI_LEN,
			WPA2_OUI, WPA2_OUI_LEN)) != BCME_OK) {
			goto done;
		}
		bip->type = rsn_info->g_mgmt_cipher;
	}
	ie_len += WPA_SUITE_LEN;

	/* fill in length */
	if (is_write) {
		rsn_ie->len = ie_len - BCM_TLV_HDR_SIZE;
		remain_len = data->ie_len - ie_len;
		ASSERT(remain_len >= 0);
	}
	data->ie_len = ie_len;
	/* save rsn ie for MIC computation */
	if (is_write && (data->auth_seq == PASN_AUTH_2) &&
		PASN_NAN_RESPONDER(sn)) {
		err = pasn_mic_save_rsn_ie(sn, data->ie, data->ie_len);
	}
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_build_rsn_ie failed with err %d auth_seq %d"
			" is_write %d ie_len %d\n",	err, data->auth_seq, is_write, ie_len));
	}
	return err;
}

//#if 0
/** @brief RSN IE length calculation Function registered to ie management.
 *
 * @param[in] *ctx pointer to pasn common info
 * @param[in] *calc pointer to wlc_iem_cb_data_t.
 * @return BCME_OK or error code
 */
static uint
pasn_calc_rsn_ie_len(void *ctx, wlc_iem_cb_data_t *calc)
{
	wlc_iem_ft_cbparm_t *ft = calc->cbparm->ft;
	pasn_session_info_t *sn = NULL;
	pasn_ie_data_t data;
	uint ie_len = 0;

	sn = pasn_write_ie_prep(ctx, ft, NULL, 0, &data);
	if (sn && (((ft->pasn.seq == PASN_AUTH_1) ||
		(ft->pasn.seq == PASN_AUTH_2)) &&
		(ft->pasn.status == DOT11_SC_SUCCESS))) {
		if (pasn_build_rsn_ie(sn, &data) == BCME_OK) {
			ie_len = data.ie_len;
		}
	}

	return ie_len;
}

/** @brief RSN IE building Function registered to ie management.
 *
 * @param[in] *ctx pointer to pasn common info
 * @param[in] *build pointer to wlc_iem_cb_data_t.
 * @return BCME_OK or error code
 */
static int
pasn_write_rsn_ie(void *ctx, wlc_iem_cb_data_t *build)
{
	wlc_iem_ft_cbparm_t *ft = build->cbparm->ft;
	pasn_session_info_t *sn = NULL;
	pasn_ie_data_t data;
	int err = BCME_OK;

	sn = pasn_write_ie_prep(ctx, ft, build->buf, build->buf_len, &data);
	if (sn && (((ft->pasn.seq == PASN_AUTH_1) ||
		(ft->pasn.seq == PASN_AUTH_2)) &&
		(ft->pasn.status == DOT11_SC_SUCCESS))) {
		err = pasn_build_rsn_ie(sn, &data);
	}

	return err;
}

/** @brief RSN IE parsing Function registered to ie management.
 *
 * @param[in] *ctx pointer to pasn common info
 * @param[in] *data pointer to wlc_iem_parse_data_t.
 * @return BCME_OK or error code
 */
static int
pasn_parse_rsn_ie(void *ctx, wlc_iem_parse_data_t *data)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)ctx;
	wlc_iem_ft_pparm_t *ft = data->pparm->ft;
	pasn_session_info_t *sn;
	bool ie_found = FALSE;
	int err = WL_PASN_E_AUTH_INVALID_RSNIE;
	uint16 status = DOT11_SC_INVALID_RSNIE;

	if (ft == NULL || pasn_info == NULL) {
		goto done;
	}
	if ((data->ie != NULL) && (data->ie_len != 0)) {
		ie_found = TRUE;
	}
	if (((ft->pasn.seq == PASN_AUTH_1) ||
		(ft->pasn.seq == PASN_AUTH_2)) &&
		(ft->pasn.status == DOT11_SC_SUCCESS) && !ie_found) {
		/* Expect IE but not found */
		goto done;
	} else if (!ie_found) {
		err = BCME_OK;
		goto done;
	}

	sn = pasn_session_find(pasn_info, ft->pasn.sid);
	if (sn == NULL || IS_SN_FREE(sn)) {
		goto done;
	}

	//bcmwpa_rsn_ie_info_rel_ref(&sn->auth_state->peer_rsn_info, sn->cfg->wlc->osh, FALSE);

	if ((err = BCMWPA_RSN_IE_INFO_INIT(sn->cfg->wlc,
		(const bcm_tlv_t *)data->ie, &sn->auth_state->peer_rsn_info,
		DEV_STA, RSN_AUTH_IE)) != BCME_OK) {
		goto done;
	}

	if ((status = pasn_parse_peer_rsn_info(sn,
		sn->auth_state->peer_rsn_info)) != DOT11_SC_SUCCESS) {
		err = WL_PASN_E_AUTH_INVALID_RSNIE;
		goto done;
	}
	err = BCME_OK;
	status = DOT11_SC_SUCCESS;

	if (PASN_NAN(sn) && PASN_USE_PMKSA(sn)) {
		rsn_ie_info_t *peer_rsn_info = sn->auth_state->peer_rsn_info;
		if (peer_rsn_info->pmkid_count) {
			ft->pasn.pmkid = peer_rsn_info->rsn_ie + peer_rsn_info->pmkids_offset;
#ifdef PASN_DEBUG
			prhex("pmksa", ft->pasn.pmkid, WPA2_PMKID_LEN);
#endif /* PASN_DEBUG */
		}
	}

	if (ft->pasn.seq == PASN_AUTH_2 && PASN_NAN_INITIATOR(sn)) {
		err = pasn_mic_save_rsn_ie(sn, data->ie, data->ie_len);
	}
done:
	if (err != BCME_OK) {
		if (ft != NULL) {
			ft->pasn.status = status;
		}
		WL_PASN_ERR(("pasn_parse_rsn_ie failed with status %d err %d\n", status, err));
	}
	return err;
}

/** @brief AP only.
 * PASN Comeback Cookies are an opaque sequence of octets to the client.
 * They are generated and validated by the AP by an implementation dependent scheme.
 *
 * @param[in] *sn pointer to session
 * @param[out] *cookie_randbytes pointer to cookie buffer.
 * @return BCME_OK or error code
 */
static int
pasn_generate_cookie(pasn_session_info_t *sn, uint8 *cookie_randbytes)
{
	wlc_info_t *wlc = sn->cfg->wlc;
	uint cookie_rand_len = 0;
	int err = BCME_OK;

	BCM_REFERENCE(wlc);
	if (!PASN_RESPONDER(sn)) {
		ASSERT(0);
		err = BCME_NOTAP;
		goto done;
	}
	if (sn->auth_state->cookie != NULL) {
		MFREE(wlc->osh, sn->auth_state->cookie, sn->auth_state->cookie_len);
	}
	if ((sn->auth_state->cookie = MALLOCZ(wlc->osh, PASN_COOKIE_LEN)) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}
	sn->auth_state->cookie_len = PASN_COOKIE_LEN;

	cookie_rand_len = sn->auth_state->cookie_len / PASN_COOKIE_RAND_RATIO;
	if (cookie_randbytes == NULL) {
		/* cookie_randbytes has 8 bytes */
		pasn_getrand(sn->cfg->wlc, sn->auth_state->cookie, cookie_rand_len);
	} else {
		if ((err = memcpy_s(sn->auth_state->cookie, sn->auth_state->cookie_len,
			cookie_randbytes, cookie_rand_len)) != BCME_OK) {
			goto done;
		}
	}

	err = bcm_generate_cookie(HASH_SHA256, sn->pasn_info->secret_randbytes,
		sizeof(sn->pasn_info->secret_randbytes), (uint8 *)PASN_COOKIE_PFX,
		(sizeof(PASN_COOKIE_PFX) - 1u), &sn->config->local_addr, cookie_rand_len,
		sn->auth_state->cookie, sn->auth_state->cookie_len);
#ifdef PASN_DEBUG
	prhex("generate_cookie", sn->auth_state->cookie,
		sn->auth_state->cookie_len);
#endif

done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_generate_cookie failed with err %d\n", err));
	}
	return err;
}

static int
pasn_validate_cookie(pasn_session_info_t *sn, uint8 *cookie, uint8 cookie_len)
{
	int err = BCME_OK;
	if (cookie_len != PASN_COOKIE_LEN) {
		err =  BCME_BADLEN;
		goto done;
	}
	if (!sn->auth_state->cookie) {
		if ((err = pasn_generate_cookie(sn, cookie)) != BCME_OK) {
			goto done;
		}
	}
	if ((sn->auth_state->cookie_len != cookie_len) ||
		bcmp(sn->auth_state->cookie, cookie, cookie_len)) {
		err = WL_PASN_E_AUTH_COOKIE_MISMATCH;
		goto done;
	}
#ifdef PASN_DEBUG
	prhex("local_cookie", sn->auth_state->cookie,
		sn->auth_state->cookie_len);
	prhex("peer_cookie", cookie, cookie_len);
#endif /* PASN_DEBUG */
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_validate_cookie failed with err %d\n", err));
	}
	return err;
}

/** @brief build group id and public key fields of PASN parameters IE.
 *
 * @param[in] *auth_state pointer to session auth state
 * @param[in] pk_compressed compress public key or not
 * @param[in] *buf pointer to ie buffer pointer
 * @param[in] buf_len length of ie buffer
 * @return BCME_OK or error code
 */
static int
pasn_build_params_group_and_key(pasn_session_state_t *auth_state, bool pk_compressed,
	uint8 *buf, int *buf_len)
{
	int err = BCME_OK;
	pasn_session_crypto_info_t *crypto_info = auth_state->crypto_info;
	pasn_params_group_key_t *gk_info = NULL;
	uint key_len = 0;

	(void)ecg_elt_write_rfc5480(crypto_info->public_key, pk_compressed,
			NULL, &key_len);
	/* return length */
	if (buf == NULL) {
		*buf_len = key_len + sizeof(*gk_info);
		goto done;
	}
	if (*buf_len < (int)sizeof(*gk_info)) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}
	*buf_len -= sizeof(*gk_info);
	gk_info = (pasn_params_group_key_t *)(buf);
	gk_info->group_id = auth_state->group_id;
	gk_info->len = key_len;
	if (*buf_len < gk_info->len) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}
	if (ecg_elt_write_rfc5480(crypto_info->public_key, pk_compressed,
		&gk_info->key[0], (uint*)buf_len) != BCM_ECG_E_OK) {
		err = WL_PASN_E_AUTH_PK_BUFTOOSHORT;
		goto done;
	}
	*buf_len -= gk_info->len;
done:
	return err;
}

/** @brief validate peer's public key.
 *
 * @param[in] *crypto_info pointer to session crypto info
 * @param[in] *key pointer to public key field
 * @param[in] len length of public key field
 * @return BCME_OK or error code
 */
static int
pasn_validate_peer_public_key(pasn_session_crypto_info_t *crypto_info, uint8 *key, uint8 len)
{
	ecg_elt_t *peer_public_key = NULL;
	int err = BCME_OK;

	ASSERT(crypto_info != NULL);

	if ((peer_public_key = ecg_elt_alloc(crypto_info->group)) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}
	/* len and key will be validated. */
	if ((ecg_elt_init_rfc5480(peer_public_key, key, len)) != BCM_ECG_E_OK) {
		err = WL_PASN_E_CRYPTO_INVALID_PUBLIC_KEY;
		goto done;
	}

	crypto_info->peer_public_key = peer_public_key;
done:
	if (err != BCME_OK) {
		ecg_elt_free(&peer_public_key);
		WL_PASN_ERR(("pasn_validate_peer_public_key failed with err %d.\n", err));
	}
	return err;
}

/** @brief DHss is the shared secret derived from the PASN ephemeral key
 * exchange encoded as an octet string.
 * This function is to generate the DHss in big number format.
 * It will be transferred to octet string when deriving PTKSA.
 *
 * @param[in] *crypto_info pointer to session crypto info
 * @return BCME_OK or error code
 */
static int
pasn_generate_DHss(pasn_session_crypto_info_t *crypto_info)
{
	int err = BCME_OK;

	if (crypto_info->dhss) {
		bn_free(&crypto_info->dhss);
	}
	if ((crypto_info->dhss = bn_alloc(crypto_info->bnx,
		BN_FMT_BE, 0, crypto_info->prime_len)) == NULL) {
		WL_PASN_ERR(("pasn_generate_DHss bn_alloc failed.\n"));
		err = BCME_NOMEM;
		goto done;
	}
	if ((ecdh_gen_secret(crypto_info->group, crypto_info->private_key,
			crypto_info->peer_public_key, crypto_info->dhss)) != BCM_ECG_E_OK) {
		err = WL_PASN_E_CRYPTO_DHSS_FAILURE;
		goto done;
	}
#ifdef PASN_DEBUG
	pasn_print_bn("dhss", crypto_info->dhss);
#endif
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_generate_DHss failed with err %d.\n", err));
	}
	return err;
}

/** @brief After parsing the group id and key field in PASN params element,
 * Initiator: Validate peer's public key and generate DHss.
 * Responder: Check group id, generate local private key and public key,
 *     Validate peer's public key and generate DHss.
 *
 * @param[in] *sn pointer to session
 * @param[in] *buf pointer to IE buffer containing group id and public key
 * @param[in] buf_len length of IE buffer
 * @param[in] *parsed_ie_len pointer to parsed data length
 * @return BCME_OK or error code
 */
static uint16
pasn_parse_params_group_and_key(pasn_session_info_t *sn, uint8 *buf,
	uint buf_len, uint *parsed_ie_len)
{
	pasn_params_group_key_t *gk_info = NULL;
	uint i = 0;
	int err = BCME_OK;
	uint16 status = DOT11_SC_FAILURE;

	if (buf_len < sizeof(*gk_info)) {
		err = BCME_BADLEN;
		goto done;
	}
	gk_info = (pasn_params_group_key_t *)buf;

	if (buf_len < (sizeof(*gk_info) + gk_info->len)) {
		WL_PASN_INFO(("pasn_parse_params_group_and_key buf_len %d len %zu\n",
			buf_len, sizeof(*gk_info) + gk_info->len));
		err = BCME_BADLEN;
		goto done;
	}
	*parsed_ie_len += sizeof(*gk_info) + gk_info->len;

	if (!sn->auth_state->crypto_info) {
		ASSERT(PASN_RESPONDER(sn));
		if (ecg_type_from_iana_id(gk_info->group_id) == ECG_NONE) {
			status = DOT11_SC_INVALID_FINITE_CYCLIC_GRP;
			err = BCME_UNSUPPORTED;
			goto done;
		}
		sn->auth_state->group_id = ECG_NONE;
		for (i = 0; i < ARRAYSIZE(sn->config->cc_group_list); i++) {
			if (gk_info->group_id == sn->config->cc_group_list[i]) {
				sn->auth_state->group_id = gk_info->group_id;
				break;
			}
		}
		if (sn->auth_state->group_id == ECG_NONE) {
			status = DOT11_SC_INVALID_FINITE_CYCLIC_GRP;
			err = BCME_NOTFOUND;
			goto done;
		}
		if ((err = pasn_auth_state_init_crypto_info(sn->cfg->wlc,
			sn->auth_state)) != BCME_OK) {
			goto done;
		}
	} else {
		/* For STA:
		 * AP should not change group id during exchange.
		 */
		ASSERT(PASN_INITIATOR(sn));
		if (gk_info->group_id != sn->auth_state->group_id) {
			status = DOT11_SC_INVALID_FINITE_CYCLIC_GRP;
			err = BCME_UNSUPPORTED;
			goto done;
		}
	}
	if ((err = pasn_validate_peer_public_key(sn->auth_state->crypto_info, gk_info->key,
			gk_info->len)) != BCME_OK) {
		goto done;
	}

	if ((err = pasn_generate_DHss(sn->auth_state->crypto_info))
		!= BCME_OK) {
		goto done;
	}

	status = DOT11_SC_SUCCESS;
done:
	if (err != BCME_OK) {
		sn->status = err;
		WL_PASN_ERR(("pasn_parse_params_group_and_key failed with"
			" status %d err %d \n", status, err));
	}
	return status;
}

const struct {
	rsn_akm_t akm;
	uint8 wd_format;
} pasn_akm_to_wd_format_tbl [] = {
	{RSN_AKM_SAE_PSK, PASN_WRAPPED_SAE_DATA},
	{RSN_AKM_FILS_SHA256, PASN_WRAPPED_FILS_DATA},
	{RSN_AKM_FILS_SHA384, PASN_WRAPPED_FILS_DATA},
	{RSN_AKM_FBT_1X, PASN_WRAPPED_FBT_DATA},
	{RSN_AKM_FBT_PSK, PASN_WRAPPED_FBT_DATA},
	{RSN_AKM_FBT_SHA384_1X, PASN_WRAPPED_FBT_DATA},
	{RSN_AKM_FBT_SHA384_PSK, PASN_WRAPPED_FBT_DATA}
};

/** @brief convert akm to wrapped data format
 *
 * @param[in] wd_akm akm
 * @return wrapped data format
 */
static uint8
pasn_get_params_wd_format_by_akm(rsn_akm_t wd_akm)
{
	uint8 wd_format = PASN_WRAPPED_NO_DATA;
	uint i = 0;

	for (i = 0; i < ARRAYSIZE(pasn_akm_to_wd_format_tbl); i++)
	{
		if (pasn_akm_to_wd_format_tbl[i].akm == wd_akm) {
			wd_format = pasn_akm_to_wd_format_tbl[i].wd_format;
			break;
		}
	}
	return wd_format;
}

/** @brief Internal function to calc/build PASN parameters IE of PASN auth frame.
 *
 * @param[in] *sn pointer to session
 * @param[in] *data pointer to pasn ie data structure.
 * @return BCME_OK or error code
 */
static int
pasn_build_params_ie(pasn_session_info_t *sn, pasn_ie_data_t *data)
{
	dot11_pasn_params_ie_t *params_ie = NULL;
	int auth_seq = 0;
	int remain_len = 0;
	int ie_len = 0;
	bool is_write = (data->ie != NULL);
	int err = BCME_OK;

	auth_seq = data->auth_seq;

	ie_len = sizeof(dot11_pasn_params_ie_t);
	if (is_write) {
		remain_len = data->ie_len;
		params_ie = (dot11_pasn_params_ie_t *)(data->ie);
		params_ie->id = 0xffu;
		params_ie->id_ext = DOT11_PASN_PARAMS_EXT_ID;
		if (PASN_EST_PMKSA(sn)) {
			pasn_session_ext_data_info_t *ext_data_info =
				sn->auth_state->ext_data_info;
			ASSERT(ext_data_info && ext_data_info->data_hdl);
			params_ie->wd_format =
				pasn_get_params_wd_format_by_akm(ext_data_info->data_hdl->akm);
			if (params_ie->wd_format == PASN_WRAPPED_NO_DATA) {
				err = BCME_NOTFOUND;
				goto done;
			}
		} else {
			params_ie->wd_format = PASN_WRAPPED_NO_DATA;
		}
	}

	/* As of now comeback and cookie will be applicable to PASN INFRA only */
	if ((PASN_AP(sn) && (data->status == DOT11_SC_ASSOC_TRY_LATER) &&
		(auth_seq == PASN_AUTH_2)) ||
		(PASN_STA(sn) && sn->auth_state->cookie &&
		auth_seq == PASN_AUTH_1)) {
		pasn_params_cbinfo_field_t *cb_info = NULL;
		uint8 *cookie;
		uint8 *cookie_len;

		if (is_write) {
			params_ie->ctrl |= PASN_PARAMS_CTRL_CBINFO_PRESENT;
			cb_info = (pasn_params_cbinfo_field_t *)(data->ie + ie_len);
			if (PASN_AP(sn)) {
				cb_info->ap_cbinfo.after_tu =
					PASN_MS_TO_TU(sn->auth_state->comeback_after_ms);
				WL_PASN_INFO(("Ask STA to come back after %d TU %d ms\n",
					cb_info->ap_cbinfo.after_tu,
					sn->auth_state->comeback_after_ms));
				cookie = &cb_info->ap_cbinfo.cookie[0];
				cookie_len = &cb_info->ap_cbinfo.cookie_len;
			} else {
				cookie = &cb_info->sta_cbinfo.cookie[0];
				cookie_len = &cb_info->sta_cbinfo.cookie_len;
			}
		}
		if (PASN_AP(sn)) {
			ie_len += sizeof(cb_info->ap_cbinfo);
		} else {
			ie_len += sizeof(cb_info->sta_cbinfo);
		}

		if (is_write) {
			/* cookie is allocated at ie len calculation. */
			ASSERT(sn->auth_state->cookie && sn->auth_state->cookie_len);
			err = memcpy_s(cookie, remain_len - ie_len,
				sn->auth_state->cookie, sn->auth_state->cookie_len);
			if (err != BCME_OK) {
				goto done;
			}
			*cookie_len = sn->auth_state->cookie_len;
		} else if (PASN_AP(sn) && !sn->auth_state->cookie) {
			/* generate cookie at length calculation. */
			err = pasn_generate_cookie(sn, NULL);
			if (err != BCME_OK) {
				goto done;
			}
		}
		ie_len += sn->auth_state->cookie_len;
	}

	/* Public key info should not be present in the third auth frame */
	if (auth_seq != PASN_AUTH_3 && data->status != DOT11_SC_ASSOC_TRY_LATER) {
		int gk_len = 0;
		if (is_write) {
			remain_len -= ie_len;
			params_ie->ctrl |= PASN_PARAMS_CTRL_GROUP_KEY_PRESENT;
			/* public key in PASN parameters element will be compressed.
			 * Add a flag for it if it is configurable.
			 */
			if ((err = pasn_build_params_group_and_key(sn->auth_state,
				TRUE, data->ie + ie_len, &remain_len))
				!= BCME_OK) {
				goto done;
			}
			gk_len = ((pasn_params_group_key_t *)(data->ie + ie_len))->len +
				sizeof(pasn_params_group_key_t);
		} else {
			(void)pasn_build_params_group_and_key(sn->auth_state,
				TRUE, NULL, &gk_len);
		}
		ie_len += gk_len;
	}
	if (is_write) {
		ASSERT(remain_len >= 0);
		/* id and len are excluded. */
		params_ie->len = ie_len - BCM_TLV_HDR_SIZE;
	}
	data->ie_len = ie_len;

done:
	if (err != BCME_OK) {
		WL_PASN_INFO(("pasn_build_params_ie failed with err %d auth_seq %d"
			" is_write %d ie_len %d\n",	err, auth_seq, is_write, ie_len));
	}
	return err;
}

/** @brief PASN parameters IE length calculation Function registered to ie management.
 *
 * @param[in] *ctx pointer to pasn common info
 * @param[in] *calc pointer to wlc_iem_cb_data_t.
 * @return BCME_OK or error code
 */
static uint
pasn_calc_params_ie_len(void *ctx, wlc_iem_cb_data_t *calc)
{
	wlc_iem_ft_cbparm_t *ft = calc->cbparm->ft;
	pasn_session_info_t *sn = NULL;
	pasn_ie_data_t data;
	uint ie_len = 0;

	sn = pasn_write_ie_prep(ctx, ft, NULL, 0, &data);
	if (sn && (((ft->pasn.seq == PASN_AUTH_2) &&
		(ft->pasn.status == DOT11_SC_ASSOC_TRY_LATER)) ||
		(ft->pasn.status == DOT11_SC_SUCCESS))) {
		if (pasn_build_params_ie(sn, &data) == BCME_OK) {
			ie_len = data.ie_len;
		}
	}

	return ie_len;
}

/** @brief PASN parameters IE building Function registered to ie management.
 *
 * @param[in] *ctx pointer to pasn common info
 * @param[in] *build pointer to wlc_iem_cb_data_t.
 * @return BCME_OK or error code
 */
static int
pasn_write_params_ie(void *ctx, wlc_iem_cb_data_t *build)
{
	wlc_iem_ft_cbparm_t *ft = build->cbparm->ft;
	pasn_session_info_t *sn = NULL;
	pasn_ie_data_t data;
	int err = BCME_OK;

	sn = pasn_write_ie_prep(ctx, ft, build->buf, build->buf_len, &data);
	if (sn && (((ft->pasn.seq == PASN_AUTH_2) &&
		(ft->pasn.status == DOT11_SC_ASSOC_TRY_LATER)) ||
		(ft->pasn.status == DOT11_SC_SUCCESS))) {
		err = pasn_build_params_ie(sn, &data);
	}

	return err;
}

/** @brief PASN parameters IE parsing Function registered to ie management.
 *
 * @param[in] *ctx pointer to pasn common info
 * @param[in] *data pointer to wlc_iem_parse_data_t.
 * @return BCME_OK or error code
 */
static int
pasn_parse_params_ie(void *ctx, wlc_iem_parse_data_t *data)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)ctx;
	wlc_iem_ft_pparm_t *ft = data->pparm->ft;
	pasn_session_info_t *sn;
	bool ie_found = FALSE;
	dot11_pasn_params_ie_t *params_ie = NULL;
	uint parsed_ie_len;
	int auth_seq;
	int err = BCME_BAD_IE_DATA;
	uint16 status = DOT11_SC_FAILURE;
	if (ft == NULL || pasn_info == NULL) {
		goto done;
	}
	if ((data->ie != NULL) && (data->ie_len != 0)) {
		ie_found = TRUE;
	}
	if ((((ft->pasn.seq == PASN_AUTH_2) &&
		(ft->pasn.status == DOT11_SC_ASSOC_TRY_LATER)) ||
		(ft->pasn.status == DOT11_SC_SUCCESS)) && !ie_found) {
		/* Expect IE but not found */
		goto done;
	} else if (!ie_found) {
		err = BCME_OK;
		goto done;
	}

	sn = pasn_session_find(pasn_info, ft->pasn.sid);
	if (sn == NULL || IS_SN_FREE(sn)) {
		goto done;
	}

	if (data->ie_len < sizeof(dot11_pasn_params_ie_t)) {
		goto done;
	}
	params_ie = (dot11_pasn_params_ie_t *)data->ie;
	auth_seq = ft->pasn.seq;

	WL_PASN_INFO(("pasn_parse_params_ie ++ auth seq %d status %d\n",
		auth_seq, ft->pasn.status));

	parsed_ie_len = sizeof(*params_ie);
	if (params_ie->ctrl & PASN_PARAMS_CTRL_CBINFO_PRESENT) {
		if (PASN_AP(sn) && auth_seq == PASN_AUTH_1) {
			/* comeback after field should not be present in comeback field
			 * from a non-AP STA.
			 * --------------------------
			 * | Cookie length | Cookie |
			 * --------------------------
			 *	1	            Variable
			 */
			uint8 cookie_len = *(data->ie + parsed_ie_len);
			uint8 *cookie = (data->ie + parsed_ie_len + sizeof(cookie_len));
			parsed_ie_len += sizeof(cookie_len) + cookie_len;
			if (params_ie->len < (parsed_ie_len - BCM_TLV_HDR_SIZE)) {
				goto done;
			}
			err = pasn_validate_cookie(sn, cookie, cookie_len);
			if (err != BCME_OK) {
				goto done;
			}
		} else if (PASN_STA(sn) && auth_seq == PASN_AUTH_2 &&
			ft->pasn.status == DOT11_SC_ASSOC_TRY_LATER) {
			/*
			 * -------------------------------------------
			 * | Comeback After | Cookie length | Cookie |
			 * -------------------------------------------
			 *	2	            1				Variable
			 */
			/* Comeback After subfield may be 0 indicating that the operation
			 * may be retried with the Cookie of non-zero length that shall be present.
			 */
			pasn_params_cbinfo_field_t *cb_info =
				(pasn_params_cbinfo_field_t *)(data->ie + sizeof(*params_ie));
			parsed_ie_len += sizeof(cb_info->ap_cbinfo) + cb_info->ap_cbinfo.cookie_len;
			if (parsed_ie_len != (params_ie->len + BCM_TLV_HDR_SIZE)) {
				err = BCME_BADLEN;
				goto done;
			}
			sn->auth_state->comeback_after_ms =
				PASN_TU_TO_MS(cb_info->ap_cbinfo.after_tu);
			WL_PASN_INFO(("STA : retry after %d TU %d ms\n",
				cb_info->ap_cbinfo.after_tu, sn->auth_state->comeback_after_ms));
			if (sn->auth_state->cookie != NULL) {
				MFREE(PASN_OSH(sn), sn->auth_state->cookie,
						sn->auth_state->cookie_len);
			}
			sn->auth_state->cookie_len = 0;
			sn->auth_state->cookie =
				MALLOCZ(PASN_OSH(sn), cb_info->ap_cbinfo.cookie_len);
			if (sn->auth_state->cookie == NULL) {
				err = BCME_NOMEM;
				goto done;
			}
			sn->auth_state->cookie_len = cb_info->ap_cbinfo.cookie_len;
			if ((err = memcpy_s(sn->auth_state->cookie, sn->auth_state->cookie_len,
				&cb_info->ap_cbinfo.cookie[0], cb_info->ap_cbinfo.cookie_len))
				!= BCME_OK) {
				goto done;
			}
			/* Done with PASN params ie if status code is try later */
			goto done;
		} else {
			WL_PASN_ERR(("pasn_parse_params_ie: invalid comeback info.\n"));
			goto done;
		}
	}
	if (params_ie->ctrl & PASN_PARAMS_CTRL_GROUP_KEY_PRESENT) {
		if (auth_seq != PASN_AUTH_3) {
			WL_PASN_INFO(("pasn_parse_params_ie parsed_ie_len %d params_ie_len %d\n",
				parsed_ie_len, params_ie->len));
			status = pasn_parse_params_group_and_key(sn, data->ie + parsed_ie_len,
				(params_ie->len + BCM_TLV_HDR_SIZE - parsed_ie_len),
				&parsed_ie_len);
			if (status != DOT11_SC_SUCCESS) {
				err = sn->status;
				goto done;
			}
		} else {
			WL_PASN_ERR(("pasn_parse_params_ie: invalid group id and key info.\n"));
			goto done;
		}
	}
	if (params_ie->wd_format != PASN_WRAPPED_NO_DATA) {
		bool expected = FALSE;
		if (PASN_EST_PMKSA(sn)) {
			pasn_session_ext_data_info_t *ext_data_info =
				sn->auth_state->ext_data_info;
			ASSERT(ext_data_info && ext_data_info->data_hdl);
			if (params_ie->wd_format ==
				pasn_get_params_wd_format_by_akm(ext_data_info->data_hdl->akm)) {
				expected = TRUE;
			}
		}
		if (!expected) {
			err = BCME_UNSUPPORTED;
			WL_PASN_ERR(("pasn_parse_params_ie: invalid wrapped data format.\n"));
			goto done;
		}
	}

	if (parsed_ie_len != (params_ie->len + BCM_TLV_HDR_SIZE)) {
		goto done;
	}
	err = BCME_OK;
	status = DOT11_SC_SUCCESS;
done:
	if (err != BCME_OK) {
		if (ft) {
			ft->pasn.status = status;
		}
		WL_PASN_ERR(("pasn_parse_params_ie failed with status %d err %d\n", status, err));
	}
	return err;
}

/** @brief Wrapped data IE parsing Function registered to ie management.
 *
 * @param[in] *ctx pointer to pasn common info
 * @param[in] *data pointer to wlc_iem_parse_data_t.
 * @return BCME_OK or error code
 */
static int
pasn_parse_wrapped_data_ie(void *ctx, wlc_iem_parse_data_t *data)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)ctx;
	wlc_iem_ft_pparm_t *ft = data->pparm->ft;
	pasn_session_info_t *sn;
	bool ie_found = FALSE;
	int err = BCME_BAD_IE_DATA;
	uint16 status = DOT11_SC_FAILURE;
	uint data_len = 0;
	uint out_len = 0;

	fils_wrapped_data_element_t *wd_ie = NULL;
	pasn_session_ext_data_info_t *ext_data_info = NULL;

	if (ft == NULL || pasn_info == NULL) {
		goto done;
	}
	if ((data->ie != NULL) && (data->ie_len != 0)) {
		ie_found = TRUE;
	}
	if (ft->pasn.status != DOT11_SC_SUCCESS) {
		if (!ie_found) {
			err = BCME_OK;
		}
		goto done;
	}
	sn = pasn_session_find(pasn_info, ft->pasn.sid);
	if (sn == NULL || IS_SN_FREE(sn)) {
		goto done;
	}

	if (!PASN_EST_PMKSA(sn)) {
		if (ie_found) {
			err = BCME_UNSUPPORTED;
		} else {
			err = BCME_OK;
		}
		goto done;
	}
	if (!ie_found || data->ie_len < sizeof(fils_wrapped_data_element_t)) {
		goto done;
	}
	wd_ie = (fils_wrapped_data_element_t *)data->ie;
	WL_PASN_INFO(("pasn_parse_wrapped_data_ie id %d id_ext %d len %d\n",
		wd_ie->elementid, wd_ie->element_id_ext, wd_ie->length));
	if (wd_ie->length < 1u) {
		goto done;
	}
	/* to get the data length after de-fragmentation */
	bcm_tlv_dot11_frag_tot_data_len(data->ie, data->ie_len, EXTID_MNG_WRAPPED_DATA_ID,
		TRUE, NULL, &data_len);

	ext_data_info = sn->auth_state->ext_data_info;
	if (ext_data_info->ext_data != NULL) {
		MFREE(PASN_OSH(sn), ext_data_info->ext_data, ext_data_info->ext_data_len);
	}
	if ((ext_data_info->ext_data =
		MALLOCZ(PASN_OSH(sn), data_len)) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}
	ext_data_info->ext_data_len = data_len;
	out_len = data->ie_len - BCM_TLV_HDR_SIZE - 1u;
	if ((err = bcm_tlv_dot11_defrag(data->ie, data->ie_len, EXTID_MNG_WRAPPED_DATA_ID,
		TRUE, ext_data_info->ext_data, &out_len, NULL)) != BCME_OK) {
		goto done;
	}
	err = BCME_OK;
	status = DOT11_SC_SUCCESS;
#ifdef PASN_DEBUG
	prhex("wrapped_data", ext_data_info->ext_data,
		ext_data_info->ext_data_len);
#endif /* PASN_DEBUG */
done:
	if (err != BCME_OK) {
		if (ft) {
			ft->pasn.status = status;
		}
		WL_PASN_ERR(("pasn_parse_wrapped_data_ie failed with"
			" status %d err %d\n", status, err));
	}
	return err;
}

/** @brief Internal function to calc/build wrapped data IE of PASN auth frame.
 *
 * @param[in] *sn pointer to session
 * @param[in] *data pointer to pasn ie data structure.
 * @return BCME_OK or error code
 */
static int
pasn_build_wrapped_data_ie(pasn_session_info_t *sn, pasn_ie_data_t *data)
{
	pasn_session_ext_data_info_t *ext_data_info =
		sn->auth_state->ext_data_info;
	int err = BCME_OK;

	if (!PASN_EST_PMKSA(sn)) {
		data->ie_len = 0;
		goto done;
	}
	ASSERT(ext_data_info && ext_data_info->ext_data && ext_data_info->ext_data_len);
	if (!ext_data_info || !ext_data_info->ext_data || !ext_data_info->ext_data_len) {
		err = BCME_UNSUPPORTED;
		goto done;
	}

	if ((err = bcm_tlv_dot11_frag(EXTID_MNG_WRAPPED_DATA_ID, TRUE, ext_data_info->ext_data,
		ext_data_info->ext_data_len, data->ie, &data->ie_len)) != BCME_OK) {
		WL_PASN_ERR(("pasn_build_wrapped_data_ie err %d ie_len %d\n", err, data->ie_len));
		goto done;
	}

done:
	WL_PASN_INFO(("pasn_build_wrapped_data_ie err %d auth_seq %d"
		" is_write %d ie_len %d\n",	err, data->auth_seq, (data->ie != NULL),
		data->ie_len));
	return err;
}

/** @brief Wrapped data IE length calculation Function registered to ie management.
 *
 * @param[in] *ctx pointer to pasn common info
 * @param[in] *calc pointer to wlc_iem_cb_data_t.
 * @return BCME_OK or error code
 */
static uint
pasn_calc_wrapped_data_ie_len(void *ctx, wlc_iem_cb_data_t *calc)
{
	wlc_iem_ft_cbparm_t *ft = calc->cbparm->ft;
	pasn_session_info_t *sn = NULL;
	pasn_ie_data_t data;
	uint ie_len = 0;

	sn = pasn_write_ie_prep(ctx, ft, NULL, 0, &data);
	if (sn && ((ft->pasn.status == DOT11_SC_SUCCESS) &&
		(pasn_build_wrapped_data_ie(sn, &data) == BCME_OK))) {
		ie_len = data.ie_len;
	}

	return ie_len;
}

/** @brief Wrapped data IE building Function registered to ie management.
 *
 * @param[in] *ctx pointer to pasn common info
 * @param[in] *build pointer to wlc_iem_cb_data_t.
 * @return BCME_OK or error code
 */
static int
pasn_write_wrapped_data_ie(void *ctx, wlc_iem_cb_data_t *build)
{
	wlc_iem_ft_cbparm_t *ft = build->cbparm->ft;
	pasn_session_info_t *sn = NULL;
	pasn_ie_data_t data;
	int err = BCME_OK;

	sn = pasn_write_ie_prep(ctx, ft, build->buf, build->buf_len, &data);
	if (sn && (ft->pasn.status == DOT11_SC_SUCCESS)) {
		err = pasn_build_wrapped_data_ie(sn, &data);
	}

	return err;
}

/** @brief Timeout interval IE parsing Function registered to ie management.
 *
 * @param[in] *ctx pointer to pasn common info
 * @param[in] *data pointer to wlc_iem_parse_data_t.
 * @return BCME_OK or error code
 */
static int
pasn_parse_tie(void *ctx, wlc_iem_parse_data_t *data)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)ctx;
	wlc_iem_ft_pparm_t *ft = data->pparm->ft;
	pasn_session_info_t *sn;
	int err = BCME_BAD_IE_DATA;
	uint16 status = DOT11_SC_FAILURE;
	dot11_timeout_ie_t *tie;

	if (ft == NULL || pasn_info == NULL) {
		goto done;
	}
	if ((data->ie == NULL) || (data->ie_len == 0)) {
		/* TIE is optional */
		err = BCME_OK;
		goto done;
	}

	if (!(((ft->pasn.seq == PASN_AUTH_1) ||
		(ft->pasn.seq == PASN_AUTH_2)) &&
		(ft->pasn.status == DOT11_SC_SUCCESS))) {
		goto done;
	}

	sn = pasn_session_find(pasn_info, ft->pasn.sid);
	if (sn == NULL || IS_SN_FREE(sn) || PASN_NAN(sn)) {
		goto done;
	}

	WL_PASN_INFO(("pasn_parse_tie ++ auth seq %d\n", ft->pasn.seq));

	if (data->ie_len != sizeof(dot11_timeout_ie_t)) {
		err = BCME_BADLEN;
		goto done;
	}
	tie = (dot11_timeout_ie_t *)data->ie;
	if (tie->len != (sizeof(dot11_timeout_ie_t) - BCM_TLV_HDR_SIZE)) {
		goto done;
	}

	if (tie->type == TIE_TYPE_KEY_LIEFTIME) {
		sn->auth_state->key_lifetime_sec = MIN(tie->value,
			PASN_MS_TO_SEC(sn->config->key_lifetime_ms));
	}

	err = BCME_OK;
	status = DOT11_SC_SUCCESS;

done:
	if (err != BCME_OK) {
		if (ft) {
			ft->pasn.status = status;
		}
		WL_PASN_ERR(("pasn_parse_tie failed with status %d err %d\n", status, err));
	}
	return err;
}

/** @brief Internal function to calc/build Timeout Interval IE of PASN auth frame.
 *
 * @param[in] *sn pointer to session
 * @param[in] *data pointer to pasn ie data structure.
 * @return BCME_OK or error code
 */
static int
pasn_build_tie(pasn_session_info_t *sn, pasn_ie_data_t *data)
{
	int remain_len = 0;
	int ie_len = 0;
	bool is_write = (data->ie != NULL);
	int err = BCME_OK;

	dot11_timeout_ie_t *tie;

	ie_len = sizeof(dot11_timeout_ie_t);
	if (is_write) {
		tie = (dot11_timeout_ie_t *)data->ie;
		remain_len = data->ie_len;
		tie->id = DOT11_MNG_FT_TI_ID;
		tie->type = TIE_TYPE_KEY_LIEFTIME;
		tie->value = htol32(sn->auth_state->key_lifetime_sec);
		tie->len = ie_len - TLV_HDR_LEN;
		remain_len -= ie_len;
		ASSERT(remain_len >= 0);
	}
	data->ie_len = ie_len;

	WL_PASN_INFO(("pasn_build_tie err %d is_write %d ie_len %d\n",
		err, is_write, ie_len));
	return err;
}

/** @brief Check if Timeout Interval IE is needed.
 *
 * @param[in] *sn, pointer to session
 * @param[in] *ft pointer to wlc_iem_ft_cbparm_t
 * @return TRUE to include TIE, else FALSE
 */
static bool
pasn_tie_included(pasn_session_info_t *sn, wlc_iem_ft_cbparm_t *ft)
{
	bool ret = FALSE;
	if (!sn || PASN_NAN(sn) || (ft->pasn.status != DOT11_SC_SUCCESS)) {
		goto done;
	}

	switch (ft->pasn.seq) {
		case PASN_AUTH_1:
		case PASN_AUTH_2:
			ret = TRUE;
			break;
		default:
			break;
	}
done:
	return ret;
}

/** @brief Timeout Interval IE length calculation Function registered to ie management.
 *
 * @param[in] *ctx pointer to pasn common info
 * @param[in] *calc pointer to wlc_iem_cb_data_t.
 * @return BCME_OK or error code
 */
static uint
pasn_calc_tie_len(void *ctx, wlc_iem_cb_data_t *calc)
{
	wlc_iem_ft_cbparm_t *ft = calc->cbparm->ft;
	pasn_session_info_t *sn = NULL;
	pasn_ie_data_t data;
	uint ie_len = 0;

	sn = pasn_write_ie_prep(ctx, ft, NULL, 0, &data);
	if (pasn_tie_included(sn, ft)) {
		if (pasn_build_tie(sn, &data) == BCME_OK) {
			ie_len = data.ie_len;
		}
	}

	return ie_len;
}

/** @brief Timeout Interval IE building Function registered to ie management.
 *
 * @param[in] *ctx pointer to pasn common info
 * @param[in] *build pointer to wlc_iem_cb_data_t.
 * @return BCME_OK or error code
 */
static int
pasn_write_tie(void *ctx, wlc_iem_cb_data_t *build)
{
	wlc_iem_ft_cbparm_t *ft = build->cbparm->ft;
	pasn_session_info_t *sn = NULL;
	pasn_ie_data_t data;
	int err = BCME_OK;

	sn = pasn_write_ie_prep(ctx, ft, build->buf, build->buf_len, &data);
	if (pasn_tie_included(sn, ft)) {
		err = pasn_build_tie(sn, &data);
	}

	return err;
}

/** @brief Internal function to calc/build RSNXE IE of PASN auth frame.
 *
 * @param[in] *sn pointer to session
 * @param[in] *data pointer to pasn ie data structure.
 * @return BCME_OK or error code
 */
static int
pasn_build_rsnxe_ie(pasn_session_info_t *sn, pasn_ie_data_t *data)
{
	int remain_len = 0;
	int ie_len = 0;
	bool is_write = (data->ie != NULL);
	uint32 rsnxe_cap = sn->auth_state->rsn_info->rsnxe_cap;
	uint i, cap_len = 0;
	int err = BCME_OK;

	BCM_REFERENCE(remain_len);

	if (!rsnxe_cap) {
		data->ie_len = 0;
		goto done;
	}

	WL_PASN_INFO(("pasn_build_rsnxe_ie ++ auth seq %d data ie_len %d rsnxe_cap 0x%8x\n",
		data->auth_seq, data->ie_len, rsnxe_cap));

	for (i = sizeof(rsnxe_cap); i > 0; i--) {
		if ((rsnxe_cap >> ((i-1)*NBBY)) != 0) {
			break;
		}
	}

	cap_len = i;

	ie_len = OFFSETOF(dot11_rsnxe_t, cap) + cap_len;
	if (cap_len > 1u) {
		RSNXE_SET_CAP_LENGTH(rsnxe_cap, cap_len - 1u);
	}

	if (is_write) {
		if (bcm_write_tlv_safe(DOT11_MNG_RSNXE_ID,
			(uint8 *)&rsnxe_cap,
			cap_len,
			data->ie, data->ie_len) == data->ie) {
			err = BCME_BUFTOOSHORT;
			goto done;
		}
		remain_len = data->ie_len - ie_len;
		ASSERT(remain_len >= 0);
	}
	data->ie_len = ie_len;

	/* save rsnxe ie for MIC computation */
	if (is_write && (data->auth_seq == PASN_AUTH_2) &&
		PASN_NAN_RESPONDER(sn)) {
		err = pasn_mic_save_rsnxe_ie(sn, data->ie, data->ie_len);
	}

done:
	WL_PASN_INFO(("pasn_build_rsnxe_ie err %d is_write %d ie_len %d\n", err, is_write, ie_len));
	return err;
}

/** @brief RSNXE IE length calculation Function registered to ie management.
 *
 * @param[in] *ctx pointer to pasn common info
 * @param[in] *calc pointer to wlc_iem_cb_data_t.
 * @return BCME_OK or error code
 */
static uint
pasn_calc_rsnxe_ie_len(void *ctx, wlc_iem_cb_data_t *calc)
{
	wlc_iem_ft_cbparm_t *ft = calc->cbparm->ft;
	pasn_session_info_t *sn = NULL;
	pasn_ie_data_t data;
	uint ie_len = 0;

	sn = pasn_write_ie_prep(ctx, ft, NULL, 0, &data);
	if (sn && (((ft->pasn.seq == PASN_AUTH_1) ||
		(ft->pasn.seq == PASN_AUTH_2)) &&
		(ft->pasn.status == DOT11_SC_SUCCESS))) {
		if (pasn_build_rsnxe_ie(sn, &data) == BCME_OK) {
			ie_len = data.ie_len;
		}
	}

	return ie_len;
}

/** @brief RSNXE IE building Function registered to ie management.
 *
 * @param[in] *ctx pointer to pasn common info
 * @param[in] *build pointer to wlc_iem_cb_data_t.
 * @return BCME_OK or error code
 */
static int
pasn_write_rsnxe_ie(void *ctx, wlc_iem_cb_data_t *build)
{
	wlc_iem_ft_cbparm_t *ft = build->cbparm->ft;
	pasn_session_info_t *sn = NULL;
	pasn_ie_data_t data;
	int err = BCME_OK;

	sn = pasn_write_ie_prep(ctx, ft, build->buf, build->buf_len, &data);
	if (sn && (((ft->pasn.seq == PASN_AUTH_1) ||
		(ft->pasn.seq == PASN_AUTH_2)) &&
		(ft->pasn.status == DOT11_SC_SUCCESS))) {
		err = pasn_build_rsnxe_ie(sn, &data);
	}

	return err;
}

/** @brief RSNXE IE parsing Function registered to ie management.
 *
 * @param[in] *ctx pointer to pasn common info
 * @param[in] *data pointer to wlc_iem_parse_data_t.
 * @return BCME_OK or error code
 */
static int
pasn_parse_rsnxe_ie(void *ctx, wlc_iem_parse_data_t *data)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)ctx;
	wlc_iem_ft_pparm_t *ft = data->pparm->ft;
	pasn_session_info_t *sn;
	rsn_ie_info_t *rsn_info;
	rsn_ie_info_t *peer_rsn_info;
	int err = BCME_BAD_IE_DATA;
	bool needs_h2e = FALSE, ie_found = FALSE;
	uint16 status = DOT11_SC_FAILURE;

	dot11_rsnxe_t *rsnxe_ie;
	if (ft == NULL || pasn_info == NULL) {
		goto done;
	}
	sn = pasn_session_find(pasn_info, ft->pasn.sid);
	if (sn == NULL || IS_SN_FREE(sn)) {
		goto done;
	}
	rsn_info = sn->auth_state->rsn_info;
	peer_rsn_info = sn->auth_state->peer_rsn_info;
	if ((sn->auth_state->rsn_info->sta_akm == RSN_AKM_SAE_PSK) &&
		PASN_EST_PMKSA(sn) &&
		isset(&rsn_info->rsnxe_cap, DOT11_EXT_RSN_CAP_SAE_H2E)) {
		needs_h2e = TRUE;
	}

	if ((data->ie != NULL) && (data->ie_len != 0)) {
		ie_found = TRUE;
	}

	/* RSNXE is expected in successful first and second auth frame */
	if (!(((ft->pasn.seq == PASN_AUTH_1) ||
		(ft->pasn.seq == PASN_AUTH_2)) &&
		(ft->pasn.status == DOT11_SC_SUCCESS))) {
		if (!ie_found) {
			err = BCME_OK;
		}
		goto done;
	}

	/* RSNXE is mandatory if SAE is the base AKM */
	if (!ie_found) {
		if (!needs_h2e) {
			err = BCME_OK;
		}
		goto done;
	}

	if (data->ie_len < sizeof(dot11_rsnxe_t)) {
		err = BCME_BADLEN;
		goto done;
	}
	if (!IS_RSNXE_VALID(data->ie)) {
		goto done;
	}
	rsnxe_ie = (dot11_rsnxe_t *)data->ie;

	if (needs_h2e &&
		!wpa_rsnxe_cap_isset(rsnxe_ie->cap, DOT11_EXT_RSN_CAP_SAE_H2E)) {
		WL_PASN_INFO(("H2E must be supported by peer if tunneling SAE.\n"));
		goto done;
	}

	if (PASN_STA_AP(sn)) {
		/* KDK should be generated if local and peer advertise
		 * DOT11_EXT_RSN_CAP_SECURE_LTF
		 */
		if (wpa_rsnxe_cap_isset(rsnxe_ie->cap, DOT11_EXT_RSN_CAP_SECURE_LTF) &&
			isset(&rsn_info->rsnxe_cap, DOT11_EXT_RSN_CAP_SECURE_LTF)) {
			rsn_info->kdk_len = PASN_KDK_LEN;
			WL_PASN_INFO(("pasn_parse_rsnxe_ie: generate KDK by SLTF support\n"));
		} else {
			rsn_info->kdk_len = 0;
		}
	}

	if (wpa_rsnxe_cap_isset(rsnxe_ie->cap, DOT11_EXT_RSN_CAP_SAE_H2E)) {
		setbit(&peer_rsn_info->rsnxe_cap, DOT11_EXT_RSN_CAP_SAE_H2E);
	}
	if (wpa_rsnxe_cap_isset(rsnxe_ie->cap, DOT11_EXT_RSN_CAP_SAE_PK)) {
		setbit(&peer_rsn_info->rsnxe_cap, DOT11_EXT_RSN_CAP_SAE_PK);
	}
	if (wpa_rsnxe_cap_isset(rsnxe_ie->cap, DOT11_EXT_RSN_CAP_SECURE_LTF)) {
		setbit(&peer_rsn_info->rsnxe_cap, DOT11_EXT_RSN_CAP_SECURE_LTF);
	}
	if (wpa_rsnxe_cap_isset(rsnxe_ie->cap, DOT11_EXT_RSN_CAP_URNM_MFPR_X20)) {
		setbit(&peer_rsn_info->rsnxe_cap, DOT11_EXT_RSN_CAP_URNM_MFPR_X20);
	}
	if (wpa_rsnxe_cap_isset(rsnxe_ie->cap, DOT11_EXT_RSN_CAP_URNM_MFPR)) {
		setbit(&peer_rsn_info->rsnxe_cap, DOT11_EXT_RSN_CAP_URNM_MFPR);
	}

	/* save rsnxe ie for MIC computation */
	if (ft->pasn.seq == PASN_AUTH_2 && PASN_NAN_INITIATOR(sn)) {
		err = pasn_mic_save_rsnxe_ie(sn, data->ie, data->ie_len);
	}
	err = BCME_OK;
	status = DOT11_SC_SUCCESS;
done:
	if (err != BCME_OK) {
		if (ft) {
			ft->pasn.status = status;
		}
		WL_PASN_ERR(("pasn_parse_rsnxe_ie failed with status %d err %d\n", status, err));
	}
	return err;
}

/** @brief compute MIC of second PASN auth frame
 *
 * @param[in] *sn pointer to session
 * @param[out] *mic pointer to MIC buffer.
 * @param[in] mic_len length of MIC in octets.
 * @return BCME_OK or error code
 */
static int
pasn_build_mic_ie_auth2(pasn_session_info_t *sn, uint8 *mic, uint16 mic_len)
{
	pasn_session_crypto_info_t	*crypto_info = sn->auth_state->crypto_info;
	pasn_session_mic_info_t	*mic_info = sn->auth_state->mic_info;
	pasn_session_key_info_t	*key_info = sn->auth_state->key_info;
	int err = BCME_OK;
	bcm_const_xlvp_t pfx[PASN_AUTH2_MIC_PREFIXES_NUM];
	int npfx = 0;

	ASSERT(mic_info);
	ASSERT(key_info);
	ASSERT(crypto_info);

	/* STA/AP: HMAC-HASH (KCK, BSSID||SPA||Beacon RSNE||Beacon RSNXE||Frame Data) */
	/* NAN: HMAC-HASH (KCK, BSSID||SPA||F2 RSNE||F2 RSNXE||Frame Data) */
	pfx[npfx].len = ETHER_ADDR_LEN;
	pfx[npfx++].data = PASN_RESPONDER(sn) ? &sn->config->local_addr.octet[0] :
		&sn->config->peer_addr.octet[0];

	pfx[npfx].len = ETHER_ADDR_LEN;
	pfx[npfx++].data = PASN_INITIATOR(sn) ? &sn->config->local_addr.octet[0] :
		&sn->config->peer_addr.octet[0];

	if (PASN_STA_AP(sn)) {
		rsn_ie_info_t *ap_rsn_info = PASN_STA(sn) ?
			RSN_INFO_GET_FROM_BI(sn->auth_state->target_bss) :
			RSN_INFO_GET_FROM_CFG(sn->cfg);
		pfx[npfx].len = ap_rsn_info->rsn_ie_len;
		pfx[npfx++].data = ap_rsn_info->rsn_ie;
		pfx[npfx].len = ap_rsn_info->rsnxe_len;
		pfx[npfx++].data = ap_rsn_info->rsnxe;
	} else {
		pfx[npfx].len = mic_info->rsn_ie_len;
		pfx[npfx++].data = mic_info->rsn_ie;
		pfx[npfx].len = mic_info->rsnxe_ie_len;
		pfx[npfx++].data = mic_info->rsnxe_ie;
	}
	pfx[npfx].len = mic_info->af_body_len;
	pfx[npfx++].data = mic_info->af_body;

	err = hmac_sha2(crypto_info->hash_type, key_info->kck, key_info->kck_len,
		pfx, npfx, NULL, 0, mic, mic_len);

	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_build_mic_ie_auth2 failed with err %d\n", err));
	}
	return err;
}

/** @brief compute MIC of third PASN auth frame
 *
 * @param[in] *sn pointer to session
 * @param[out] *mic pointer to MIC buffer.
 * @param[in] mic_len length of MIC in octets.
 * @return BCME_OK or error code
 */
static int
pasn_build_mic_ie_auth3(pasn_session_info_t *sn, uint8 *mic, uint16 mic_len)
{
	pasn_session_crypto_info_t	*crypto_info = sn->auth_state->crypto_info;
	pasn_session_mic_info_t *mic_info = sn->auth_state->mic_info;
	pasn_session_key_info_t *key_info = sn->auth_state->key_info;
	bcm_const_xlvp_t pfx[PASN_AUTH3_MIC_PREFIXES_NUM];
	int npfx = 0;
	uint8 *f1_hash = NULL;
	uint16 f1_hash_len = 0;
	int err = BCME_OK;

	ASSERT(mic_info);
	ASSERT(key_info);
	ASSERT(crypto_info);

	/* HMAC-HASH (KCK, SPA||BSSID||F1 Auth||Frame Data) */
	pfx[npfx].len = ETHER_ADDR_LEN;
	pfx[npfx++].data = PASN_INITIATOR(sn) ? &sn->config->local_addr.octet[0] :
		&sn->config->peer_addr.octet[0];

	pfx[npfx].len = ETHER_ADDR_LEN;
	pfx[npfx++].data = PASN_RESPONDER(sn) ? &sn->config->local_addr.octet[0] :
		&sn->config->peer_addr.octet[0];

	pfx[npfx].len = mic_info->f1_auth_len;
	pfx[npfx++].data = mic_info->f1_auth;

	pfx[npfx].len = mic_info->af_body_len;
	pfx[npfx++].data = mic_info->af_body;

	err = hmac_sha2(crypto_info->hash_type, key_info->kck, key_info->kck_len,
		pfx, npfx, NULL, 0, mic, mic_len);

	if (f1_hash != NULL) {
		MFREE(PASN_OSH(sn), f1_hash, f1_hash_len);
	}
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_build_mic_ie_auth3 failed with err %d\n", err));
	}
	return err;
}

/** @brief Internal function to calc/build MIC IE of PASN auth frame.
 *
 * @param[in] *sn pointer to session
 * @param[in] data pointer to pasn ie data structure.
 * @return BCME_OK or error code
 */
static int
pasn_build_mic_ie(pasn_session_info_t *sn, pasn_ie_data_t *data)
{
	rsn_ie_info_t *rsn_info = sn->auth_state->rsn_info;
	bool is_write = (data->ie != NULL);
	int err = BCME_OK;
	uint8 *mic;
	mic_ie_t *mic_ie;
	uint ie_len = 0;

	ie_len = sizeof(mic_ie_t) + rsn_info->mic_len;

	if (is_write) {
		mic_ie = (mic_ie_t *)data->ie;
		mic = mic_ie->mic;
		mic_ie->id = DOT11_MNG_MIC_ID;
		mic_ie->len = rsn_info->mic_len;
		if (data->auth_seq == PASN_AUTH_2) {
			err = pasn_build_mic_ie_auth2(sn, mic, rsn_info->mic_len);
		} else {
			err = pasn_build_mic_ie_auth3(sn, mic, rsn_info->mic_len);
		}
		if (err != BCME_OK) {
			goto done;
		}
		ASSERT(data->ie_len >= ie_len);
#ifdef PASN_WFA_CTT
		if (PASN_SN_IN_TEST_INVALID_MIC(sn)) {
			/* Invalidate MIC */
			mic_ie->mic[0] = ~mic_ie->mic[0];
		}
#endif /* PASN_WFA_CTT */
	}
	data->ie_len = ie_len;

done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_build_mic_ie failed with err %d auth_seq %d"
			" is_write %d ie_len %d\n", err, data->auth_seq, is_write, ie_len));
	}
	return err;
}

/** @brief MIC IE length calculation Function registered to ie management.
 *
 * @param[in] *sn pointer to session
 * @param[in] *calc pointer to wlc_iem_cb_data_t.
 * @return BCME_OK or error code
 */
static uint
pasn_calc_mic_ie_len(pasn_session_info_t *sn)
{
	pasn_ie_data_t data;

	bzero(&data, sizeof(data));
	data.auth_seq = sn->auth_state->auth_seq;
	data.ie = NULL;
	data.ie_len = 0;
	data.status = sn->auth_status;

	if ((pasn_build_mic_ie(sn, &data)) == BCME_OK) {
		return data.ie_len;
	}
	return 0;
}

/** @brief MIC IE building Function registered to ie management.
 *
 * @param[in] *sn pointer to session
 * @param[in] *build pointer to wlc_iem_cb_data_t.
 * @return BCME_OK or error code
 */
static int
pasn_write_mic_ie(pasn_session_info_t *sn, uint8 *buf, uint buf_len)
{
	pasn_ie_data_t data;

	bzero(&data, sizeof(data));
	data.auth_seq = sn->auth_state->auth_seq;
	data.ie = buf;
	data.ie_len = buf_len;
	data.status = sn->auth_status;
	return pasn_build_mic_ie(sn, &data);
}

/** @brief MIC IE parsing Function registered to ie management.
 *
 * @param[in] *ctx pointer to pasn common info
 * @param[in] *data pointer to wlc_iem_parse_data_t.
 * @return BCME_OK or error code
 */
static int
pasn_parse_mic_ie(void *ctx, wlc_iem_parse_data_t *data)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)ctx;
	wlc_iem_ft_pparm_t *ft = data->pparm->ft;
	pasn_session_info_t *sn;
	bool ie_found = FALSE;
	rsn_ie_info_t *rsn_info;
	int err = BCME_MICERR;
	uint16 status = DOT11_SC_FAILURE;
	mic_ie_t *peer_mic_ie;

	if (ft == NULL || pasn_info == NULL) {
		goto done;
	}
	if ((data->ie != NULL) && (data->ie_len != 0)) {
		ie_found = TRUE;
	}
	if (!(((ft->pasn.seq == PASN_AUTH_2) ||
		(ft->pasn.seq == PASN_AUTH_3)) &&
		(ft->pasn.status == DOT11_SC_SUCCESS))) {
		if (!ie_found) {
			err = BCME_OK;
		}
		goto done;
	} else if (!ie_found) {
		goto done;
	}

	sn = pasn_session_find(pasn_info, ft->pasn.sid);
	if (sn == NULL || IS_SN_FREE(sn)) {
		goto done;
	}

	rsn_info = sn->auth_state->rsn_info;
	peer_mic_ie = (mic_ie_t *)data->ie;
	if (data->ie_len != (peer_mic_ie->len + BCM_TLV_HDR_SIZE)) {
		err = BCME_BADLEN;
		goto done;
	}
	if (rsn_info->mic_len != peer_mic_ie->len) {
		err = BCME_BADLEN;
		goto done;
	}
	err = BCME_OK;
	status = DOT11_SC_SUCCESS;
	/* Function validates the length.
	 * The MIC will be verified after key is derived.
	 */
done:
	if (err != BCME_OK) {
		if (ft) {
			ft->pasn.status = status;
		}
		WL_PASN_ERR(("pasn_parse_mic_ie failed with status %d err %d\n", status, err));
	}
	return err;
}

#ifdef WL_OCV
/** @brief Check if OCI IE should be included in PASN auth frame.
 *
 * @param[in] *sn pointer to session
 * @return TRUE if IE should be included else FALSE
 */
static bool
pasn_oci_included(pasn_session_info_t *sn)
{
	rsn_ie_info_t *rsn_info = sn->auth_state->rsn_info;
	rsn_ie_info_t *peer_rsn_info;
	if (PASN_NAN(sn)) {
		return FALSE;
	}

	peer_rsn_info = PASN_STA(sn) ? RSN_INFO_GET_FROM_BI(sn->auth_state->target_bss) :
	sn->auth_state->peer_rsn_info;
	return wpa_check_ocv_caps(rsn_info->caps, peer_rsn_info->caps);
}
#endif /* WL_OCV */

/** @brief Internal function to calc/build OCI IE of PASN auth frame.
 *
 * @param[in] *sn pointer to session
 * @param[in] *data pointer to pasn ie data structure.
 * @return BCME_OK or error code
 */
static int
pasn_build_oci_ie(pasn_session_info_t *sn, pasn_ie_data_t *data)
{
	int err = BCME_OK;
	bool is_write = (data->ie != NULL);
	uint ie_len = 0;

	if (!pasn_oci_included(sn)) {
		data->ie_len = 0;
		goto done;
	}

#ifdef WL_OCV
	ie_len = WPA_OCV_OCI_IE_SIZE;
	if (is_write) {
		err = wpa_add_oci_ie(sn->config->chanspec, data->ie, data->ie_len);
		if (err != BCME_OK) {
			goto done;
		}
		ASSERT(data->ie_len >= ie_len);
	}
#else
	err = BCME_UNSUPPORTED;
#endif /* WL_OCV */
	data->ie_len = ie_len;

done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_build_oci_ie failed with err %d auth_seq %d"
			" is_write %d ie_len %d\n", err, data->auth_seq, is_write, ie_len));
	}
	return err;
}

/** @brief OCI IE length calculation Function registered to ie management.
 *
 * @param[in] *ctx pointer to pasn common info
 * @param[in] *calc pointer to wlc_iem_cb_data_t.
 * @return BCME_OK or error code
 */
static uint
pasn_calc_oci_ie_len(void *ctx, wlc_iem_cb_data_t *calc)
{
	wlc_iem_ft_cbparm_t *ft = calc->cbparm->ft;
	pasn_session_info_t *sn = NULL;
	pasn_ie_data_t data;
	uint ie_len = 0;

	sn = pasn_write_ie_prep(ctx, ft, NULL, 0, &data);
	if (sn && ((ft->pasn.status == DOT11_SC_SUCCESS) &&
		(pasn_build_oci_ie(sn, &data) == BCME_OK))) {
		ie_len = data.ie_len;
	}

	return ie_len;
}

/** @brief MIC IE building Function registered to ie management.
 *
 * @param[in] *ctx pointer to pasn common info
 * @param[in] *build pointer to wlc_iem_cb_data_t.
 * @return BCME_OK or error code
 */
static int
pasn_write_oci_ie(void *ctx, wlc_iem_cb_data_t *build)
{
	wlc_iem_ft_cbparm_t *ft = build->cbparm->ft;
	pasn_session_info_t *sn = NULL;
	pasn_ie_data_t data;
	int err = BCME_OK;

	sn = pasn_write_ie_prep(ctx, ft, build->buf, build->buf_len, &data);
	if (sn && (ft->pasn.status == DOT11_SC_SUCCESS)) {
		err = pasn_build_oci_ie(sn, &data);
	}

	return err;
}

/** @brief OCI IE parsing Function registered to ie management.
 *
 * @param[in] *ctx pointer to pasn common info
 * @param[in] *data pointer to wlc_iem_parse_data_t.
 * @return BCME_OK or error code
 */
static int
pasn_parse_oci_ie(void *ctx, wlc_iem_parse_data_t *data)
{
	pasn_cmn_info_t *pasn_info = (pasn_cmn_info_t *)ctx;
	wlc_iem_ft_pparm_t *ft = data->pparm->ft;
	pasn_session_info_t *sn;
	bool ie_found = FALSE;
	int err = BCME_BAD_IE_DATA;
	uint16 status = DOT11_SC_OCI_MISMATCH;
	if (ft == NULL || pasn_info == NULL) {
		goto done;
	}
	if ((data->ie != NULL) && (data->ie_len != 0)) {
		ie_found = TRUE;
	}
	sn = pasn_session_find(pasn_info, ft->pasn.sid);
	if (sn == NULL || IS_SN_FREE(sn)) {
		goto done;
	}
	if (ft->pasn.status != DOT11_SC_SUCCESS || !pasn_oci_included(sn)) {
		if (!ie_found || !pasn_oci_included(sn)) {
			err = BCME_OK;
		}
		goto done;
	} else if (!ie_found) {
		goto done;
	}

#ifdef WL_OCV
	if (data->ie_len != WPA_OCV_OCI_IE_SIZE) {
		err = BCME_BADLEN;
		goto done;
	}
	err = wpa_validate_oci_ie(sn->config->chanspec, data->ie, data->ie_len);
#else
	err = BCME_UNSUPPORTED;
#endif /* WL_OCV */

	if (err != BCME_OK) {
		goto done;
	}
	status = DOT11_SC_SUCCESS;
done:
	if (err != BCME_OK) {
		if (ft) {
			ft->pasn.status = status;
		}
		WL_PASN_ERR(("pasn_parse_oci_ie failed with status %d err %d\n", status, err));
	}
	return err;
}

/** @brief Accessor for akm_pmk array
 *
 * @param[out] *akm_pmk_arr_len pointer to array length.
 * @return pointer of the array
 */
static uint8*
BCMRAMFN(pasn_get_akm_pmk_info)(uint *akm_pmk_arr_len)
{
	*akm_pmk_arr_len = ARRAYSIZE(pasn_no_base_akm_pmk);
	return pasn_no_base_akm_pmk;
}

#ifdef PASN_NOT_YET
/** @brief Derive PTKSA, it is done after:
 * Responder: the first PASN frame has been processed.
 * Initiator: the second PASN frame has been processed.
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
static int
pasn_derive_key(pasn_session_info_t *sn)
{
	rsn_ie_info_t *rsn_info = sn->auth_state->rsn_info;
	pasn_session_crypto_info_t	*crypto_info = sn->auth_state->crypto_info;
	int err = BCME_OK;
	const uint8  *pmk;
	bcm_const_xlvp_t pfx[PASN_PTK_PREFIXES_NUM];
	int npfx = 0;
	rsn_akm_t sta_akm = rsn_info->sta_akm;
	uint8 *ptk = NULL;
	uint8 *dhss = NULL;

	const wlc_pmk_info_t *pmk_info = NULL;

	/* retrieve PMKSA */
	if (sta_akm != RSN_AKM_PASN) {
		if (PASN_EST_PMKSA(sn)) {
			ASSERT(sn->auth_state->ext_data_info);
			pmk = sn->auth_state->ext_data_info->pmk;
			rsn_info->pmk_len = sn->auth_state->ext_data_info->pmk_len;
		} else {
			pmk_info = pasn_get_pmk_info(sn);

			if (pmk_info &&	sta_akm == pmk_info->akm) {
				pmk = pmk_info->pmk;
				rsn_info->pmk_len = pmk_info->pmk_len;
			} else {
				/* Unexpected. */
				err = WL_PASN_E_AUTH_NO_PMKSA;
				goto done;
			}
		}
	} else {
		uint len;
		pmk = pasn_get_akm_pmk_info(&len);
		rsn_info->pmk_len = len;
	}

	if (!pmk || !rsn_info->pmk_len) {
		WL_PASN_ERR(("pasn_derive_key: session(%d) NO PMKSA!", sn->sid));
		err = WL_PASN_E_AUTH_NO_PMKSA;
		goto done;
	}
#ifdef PASN_DEBUG
	prhex("PMK", pmk, rsn_info->pmk_len);
#endif
	WL_PASN_INFO(("pasn_derive_key pmk_len %d sta_akm %d\n",
		rsn_info->pmk_len, sta_akm));
	/* derive PTKSA */
	/* STA/AP:
	 * KCK || TK || KDK = KDF-HASH-NNN (PMK, "PASN PTK Derivation",
	 * SPA || BSSID || DHss)
	 * NAN:
	 * KCK || TK || KDK = KDF-HASH-NNN (NPK, "PASN PTK Derivation",
	 * Pairing Initiator NMI || Pairing Responder NMI || DHss)
	 */
	pfx[npfx].len = sizeof(PASN_PTK_PFX) - 1u;
	pfx[npfx++].data = (uint8 *)PASN_PTK_PFX;

	pfx[npfx].len = ETHER_ADDR_LEN;
	pfx[npfx++].data = PASN_INITIATOR(sn) ? &sn->config->local_addr.octet[0] :
		&sn->config->peer_addr.octet[0];

	pfx[npfx].len = ETHER_ADDR_LEN;
	pfx[npfx++].data = PASN_RESPONDER(sn) ? &sn->config->local_addr.octet[0] :
		&sn->config->peer_addr.octet[0];

	if ((dhss = MALLOCZ(PASN_OSH(sn), crypto_info->prime_len)) == NULL) {
		err = BCME_NOMEM;
		goto done;
	};

	(void)bn_get(crypto_info->dhss, BN_FMT_BE, dhss, crypto_info->prime_len);
	pfx[npfx].len = crypto_info->prime_len;
	pfx[npfx++].data = dhss;

	rsn_info->ptk_len = rsn_info->kck_len + rsn_info->tk_len + rsn_info->kdk_len;

	if ((ptk = MALLOCZ(PASN_OSH(sn), rsn_info->ptk_len)) == NULL) {
		err = BCME_NOMEM;
		goto done;
	};

	if ((err = hmac_sha2_n(crypto_info->hash_type, pmk, rsn_info->pmk_len,
		pfx, npfx, NULL, 0, ptk, rsn_info->ptk_len)) != BCME_OK) {
		goto done;
	}

#ifdef PASN_DEBUG
	prhex("PTK", ptk, rsn_info->ptk_len);
#endif

	if ((err = pasn_auth_state_init_key_info(sn->cfg->wlc, sn->auth_state,
		ptk, rsn_info->ptk_len)) != BCME_OK) {
		goto done;
	}
done:
	if (dhss != NULL) {
		MFREE(PASN_OSH(sn), dhss, crypto_info->prime_len);
	}
	if (ptk != NULL) {
		MFREE(PASN_OSH(sn), ptk, rsn_info->ptk_len);
	}
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_derive_key failed with err %d\n", err));
	}
	return err;
}
#endif /* PASN_NOT_YET */

/** @brief validate the MIC in the second and third auth frame
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
static int
pasn_check_mic(pasn_session_info_t *sn)
{
	pasn_session_mic_info_t *mic_info = sn->auth_state->mic_info;
	rsn_ie_info_t *rsn_info = sn->auth_state->rsn_info;
	int err = BCME_OK;
	uint8 *peer_mic = NULL, *mic = NULL;
	uint8 peer_mic_len = 0;
	bcm_tlv_t *mic_tlv;

	/* to be used in build_mic_ie function */
	mic_info->af_body = mic_info->rx_af_body;
	mic_info->af_body_len = mic_info->rx_af_body_len;

	/* Retrieve the MIC field from received auth frame */
	mic_tlv = bcm_parse_tlvs(mic_info->af_body, mic_info->af_body_len, DOT11_MNG_MIC_ID);
	if (!mic_tlv) {
		err = BCME_IE_NOTFOUND;
		goto done;
	}
	/* length has been validated in pasn_parse_mic_ie */
	ASSERT(rsn_info->mic_len == mic_tlv->len);

	/* save peer mic */
	if ((peer_mic = MALLOCZ(PASN_OSH(sn), rsn_info->mic_len)) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}
	peer_mic_len = rsn_info->mic_len;
	if ((err = memcpy_s(peer_mic, peer_mic_len, mic_tlv->data, peer_mic_len)) != BCME_OK) {
		goto done;
	}

	/* clear mic field in mic ie for mic computation */
	bzero(&mic_tlv->data[0], peer_mic_len);
	/* mic parsing function has validated the length */
	if ((mic = MALLOCZ(PASN_OSH(sn), peer_mic_len)) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}

	if (sn->auth_state->auth_seq == PASN_AUTH_2) {
		err = pasn_build_mic_ie_auth2(sn, mic, peer_mic_len);
	} else {
		err = pasn_build_mic_ie_auth3(sn, mic, peer_mic_len);
	}
	/* restore back mic field */
	(void)memcpy_s(&mic_tlv->data[0], peer_mic_len, mic, peer_mic_len);

	if (err == BCME_OK) {
		/* constant-time compare of OTA-supplied MIC vs computed MIC */
		uint8 diff = 0;
		uint8 i;
		for (i = 0; i < peer_mic_len; i++) {
			diff |= (mic[i] ^ peer_mic[i]);
		}
		if (diff != 0) {
			err = BCME_MICERR;
			goto done;
		}
	}
done:
	if (peer_mic != NULL) {
		MFREE(PASN_OSH(sn), peer_mic, peer_mic_len);
	}
	if (mic != NULL) {
		MFREE(PASN_OSH(sn), mic, peer_mic_len);
	}
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_check_mic failed with err %d\n", err));
	}
	return err;
}
#endif /* PASN_NOT_YET */

/** @brief Check if valid to transmit pasn auth frame
 *
 * @param[in] *sn pointer to session
 * @return TRUE if valid, else FALSE
 */
static bool
is_valid_tx(pasn_session_info_t *sn)
{
	bool valid = TRUE;
	uint8 auth_seq = sn->auth_state->auth_seq;
	wl_pasn_session_state_t state = sn->state;

	if (!(PASN_INITIATOR(sn) && (state == WL_PASN_STATE_INIT ||
		state == WL_PASN_STATE_SCHED_WAIT ||
		state == WL_PASN_STATE_DATA_WAIT_1 ||
		state == WL_PASN_STATE_DATA_WAIT_3 ||
		state == WL_PASN_STATE_WAIT_AUTH_2 ||
		state == WL_PASN_STATE_WAIT_ACK_1 ||
		state == WL_PASN_STATE_WAIT_ACK_3)) &&
		!(PASN_RESPONDER(sn) &&	(state == WL_PASN_STATE_INIT ||
		state == WL_PASN_STATE_SCHED_WAIT ||
		state == WL_PASN_STATE_WAIT_ACK_2 ||
		state == WL_PASN_STATE_DATA_WAIT_2))) {
		valid = FALSE;
	}

	if ((auth_seq) < PASN_AUTH_1 || (auth_seq) > PASN_AUTH_3) {
		valid = FALSE;
	} else if (PASN_INITIATOR(sn) && (auth_seq != PASN_AUTH_1 && auth_seq != PASN_AUTH_3)) {
		valid = FALSE;
	} else if (PASN_RESPONDER(sn) && (auth_seq != PASN_AUTH_2)) {
		valid = FALSE;
	}
	return valid;
}

#ifdef PASN_NOT_YET
/** @brief Necessary processing post PASN auth frame parsing
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
static int
pasn_post_rx(pasn_session_info_t *sn)
{
	uint8 auth_seq = sn->auth_state->auth_seq;
	int err = BCME_OK;

	if (auth_seq == PASN_AUTH_1) {
		/* Responder to derive PTK. */
		if ((err = pasn_derive_key(sn)) != BCME_OK) {
			goto done;
		}
	} else if (auth_seq == PASN_AUTH_2) {
		/* Free comeback cookie if any */
		if (sn->auth_state->cookie != NULL) {
			MFREE(PASN_OSH(sn), sn->auth_state->cookie,
				sn->auth_state->cookie_len);
			sn->auth_state->cookie = NULL;
		}
		sn->auth_state->cookie_len = 0;
		sn->auth_state->comeback_after_ms = 0;
		/* Initiator to derive PTK. */
		if ((err = pasn_derive_key(sn)) != BCME_OK) {
			goto done;
		}
		/* Initiator to validate mic in the second auth frame. */
		if ((err = pasn_check_mic(sn)) != BCME_OK) {
			goto done;
		}
	} else {
		/* Responder to validate mic in the third auth frame. */
		if ((err = pasn_check_mic(sn)) != BCME_OK) {
			goto done;
		}
	}
done:
	return err;
}
#endif /* PASN_NOT_YET */

/** @brief Parse received PASN authentication frames.
 *
 * @param[in] *sn pointer to session
 * @param[in] *body pointer to auth frame body
 * @param[in] body_len length of auth frame body
 * @return BCME_OK or error code
 */
int
pasn_parse_auth(pasn_session_info_t *sn,
	uint8 *body, uint body_len)
{
	struct dot11_auth *auth = (struct dot11_auth *) body;
	uint16 auth_seq;
	uint16 auth_status = DOT11_SC_SUCCESS;
	bool comeback = FALSE;
#ifdef PASN_NOT_YET
	wlc_iem_upp_t upp;
	wlc_iem_ft_pparm_t ftpparm;
	wlc_iem_pparm_t pparm;
#endif /* PASN_NOT_YET */
	int err = BCME_OK;
	pasn_session_ext_data_info_t *ext_data_info = NULL;

	auth_seq = ltoh16(auth->seq);
	auth_status = ltoh16(auth->status);

	sn->auth_state->auth_retries = 0;

	if (auth_seq == PASN_AUTH_1 && !pasn_allow_new_sessions(sn->pasn_info)) {
		if (PASN_AP(sn)) {
			PASN_SN_UPD_AUTH_STS(sn, DOT11_SC_ASSOC_TRY_LATER);
			WL_PASN_INFO(("Ask STA to come back later "MACF"\n",
				ETHERP_TO_MACF(&sn->config->peer_addr)));
			goto processed;
		}
#ifdef PASN_NOT_YET
		else {
			/* NAN responder to fail the session */
			err = BCME_NORESOURCE;
			goto done;
		}
#endif /* PASN_NOT_YET */
	}
	if (auth_seq == PASN_AUTH_2 && auth_status == DOT11_SC_ASSOC_TRY_LATER) {
		if (PASN_STA(sn)) {
			comeback = TRUE;
		}
#ifdef PASN_NOT_YET
		else {
			/* NAN initiator doesn't support comeback */
			err = BCME_NORESOURCE;
			goto done;
		}
#endif /* PASN_NOT_YET */
	}
#ifdef PASN_NOT_YET
	body += sizeof(struct dot11_auth);
	body_len -= sizeof(struct dot11_auth);

	/* prepare IE mgmt calls */
	wlc_iem_parse_upp_init(sn->cfg->wlc->iemi, &upp);
	bzero(&ftpparm, sizeof(ftpparm));
	ftpparm.pasn.sid = sn->sid;
	ftpparm.pasn.seq = auth_seq;
	ftpparm.pasn.status = auth_status;
	bzero(&pparm, sizeof(pparm));
	pparm.ft = &ftpparm;

	/* parse IEs */
	if ((err = wlc_ier_parse_frame(sn->pasn_info->ier_hdl, sn->cfg, FC_AUTH,
			&upp, &pparm, body, body_len)) != BCME_OK) {
		sn->auth_status = ftpparm.pasn.status;
		if (sn->auth_status != DOT11_SC_SUCCESS) {
			goto processed;
		} else {
			goto done;
		}
	}
#endif /* PASN_NOT_YET */

	if (auth_seq == PASN_AUTH_1 && auth_status == DOT11_SC_SUCCESS) {
		if ((err = pasn_setup_pmksa_prep(sn, RSN_AKM_PASN)) != BCME_OK) {
				goto done;
		}
	}
	ext_data_info = sn->auth_state->ext_data_info;
	if (ext_data_info == NULL) {
		err = BCME_DATA_NOTFOUND;
		goto done;
	}

	if (ext_data_info->ext_data) {
		MFREE(PASN_OSH(sn), ext_data_info->ext_data, ext_data_info->ext_data_len);
	}
	if ((ext_data_info->ext_data =
		MALLOCZ(PASN_OSH(sn), body_len)) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}
	ext_data_info->ext_data_len = body_len;
	memcpy(ext_data_info->ext_data, body, body_len);

	if (comeback) {
		PASN_SN_UPD_AUTH_STS(sn, DOT11_SC_ASSOC_TRY_LATER);
		goto processed;
	}

#ifdef PASN_NOT_YET
	body -= sizeof(struct dot11_auth);
	body_len += sizeof(struct dot11_auth);
	if ((err = pasn_rx_save_mic_info(sn->cfg->wlc, sn->auth_state,
		auth_seq, body, body_len)) != BCME_OK) {
		err = BCME_NOMEM;
		goto done;
	}

	/* For tunneling security data exchange:
	 * STA processes tunneled data to setup up PMKSA prior to derive PTKSA and validate MIC.
	 * AP is ready to validate MIC.
	 */
	if (!PASN_EST_PMKSA(sn) || (PASN_EST_PMKSA(sn) &&
		(PASN_RESPONDER(sn) && (auth_seq == PASN_AUTH_3)))) {
		if ((err = pasn_post_rx(sn)) != BCME_OK) {
			goto done;
		}
	}
#endif /* PASN_NOT_YET */

	/* Delete the wait_auth timer since the rx frame is valid */
	pasn_session_stop_timer(sn);

	PASN_SN_UPD_AUTH_STS(sn, auth_status);

processed:
	err = pasn_session_change_state(sn);
#ifdef PASN_NOT_YET
	if (err == BCME_MICERR) {
		WL_PASN_ERR(("Session(%d) state(%d). Invalid MIC, discard the frame"
			" and continue waiting.\n", sn->sid, sn->state));
		PASN_SN_SET_AUTH_SEQ(sn, auth_seq - 1u);
		err = BCME_OK;
	}
#endif /* PASN_NOT_YET */
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_parse_auth failed with err %d\n", err));
	}
	return err;
}

/** @brief process tx status of PASN auth frame.
 *
 * @param[in] *sn pointer to session
 * @param[in] txstatus tx status
 * @return NULL
 */
void
pasn_tx_complete(pasn_session_info_t *sn, uint txstatus)
{
	int err = BCME_OK;
	if (sn->state != WL_PASN_STATE_WAIT_ACK_1 &&
		sn->state != WL_PASN_STATE_WAIT_ACK_2 &&
		sn->state != WL_PASN_STATE_WAIT_ACK_3) {
		WL_PASN_ERR(("pasn_tx_complete:id(%d) unexpected state %d\n",
			sn->sid, sn->state));
		return;
	}

	ASSERT(sn->auth_state);
	/* no ack */
	if (!(txstatus & TX_STATUS_ACK_RCV)) {
		WL_PASN_ERR(("pasn_tx_complete:id(%d) no ack state %d\n",
			sn->sid, sn->state));
		sn->status = WL_PASN_E_AUTH_NO_ACK;
	} else {
		WL_PASN_INFO(("pasn_tx_complete:id(%d) ACKed\n", sn->sid));
	}

	if ((err = pasn_session_change_state(sn)) != BCME_OK) {
		pasn_session_stop(sn, err);
	}
	return;
}

/** @brief Construct and transmit PASN auth frame.
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
int
pasn_tx_auth(pasn_session_info_t *sn)
{
	void *pkt = NULL;
	uint8 *body;
	uint body_len = 0;
	wlc_info_t *wlc;
	uint8 auth_seq = sn->auth_state->auth_seq;
	uint8 auth_status = sn->auth_status;
	struct ether_addr *bssid;
	pasn_session_ext_data_info_t *ext_data_info;
#ifdef PASN_NOT_YET
	wlc_txq_info_t *qi;
	struct dot11_auth *auth;
	bool comeback = FALSE;
	wlc_iem_ft_cbparm_t ftcbparm;
	wlc_iem_cbparm_t cbparm;
	uint8 mic_len = 0;
	ratespec_t rate;
#endif /* PASN_NOT_YET */
	int err = BCME_OK;

	/* wrapped data */
	ext_data_info = sn->auth_state->ext_data_info;
	ASSERT(ext_data_info != NULL);

	body_len = ext_data_info->ext_data_len;

	ASSERT(body_len != 0);

	WL_PASN_INFO(("pasn_tx_auth, session id %d state %d auth_seq %d auth_status %d\n",
		sn->sid, sn->state, auth_seq, auth_status));

	/* For slotted BSS, update slice pointer as per current scb avialability */
#ifdef PASN_NOT_YET
	if (PASN_NAN(sn)) {
		err = pasn_session_slotbss_update_bsscfg(sn);
		if (err != BCME_OK) {
			goto done;
		}
	}
#endif /* PASN_NOT_YET */
	wlc = sn->cfg->wlc;

	if (!wlc->pub->up) {
		err = BCME_NOTUP;
		goto done;
	}
	if (!is_valid_tx(sn)) {
		WL_PASN_ERR(("pasn_tx_auth: Unexpected tx.\n"));
		err = WL_PASN_E_AUTH_TX_INVALID;
		goto done;
	}

	if (auth_seq == PASN_AUTH_2 && auth_status == DOT11_SC_ASSOC_TRY_LATER) {
		WL_PASN_ERR(("pasn_tx_auth: ask STA to come back later\n"));
#ifdef PASN_NOT_YET
		comeback = TRUE;
#endif /* PASN_NOT_YET */
	}

#ifdef PASN_NOT_YET
	/* frame type specific IE mgmt callback param */
	bzero(&ftcbparm, sizeof(ftcbparm));
	ftcbparm.pasn.sid = sn->sid;
	ftcbparm.pasn.seq = auth_seq;
	ftcbparm.pasn.status = auth_status;
	/* IE mgmt callback param */
	bzero(&cbparm, sizeof(cbparm));
	cbparm.ft = &ftcbparm;

	body_len += wlc_ier_calc_len(sn->pasn_info->ier_hdl, sn->cfg, FC_AUTH, &cbparm);
	body_len += sizeof(struct dot11_auth);

	/* MIC IE is the last IE in 2nd and 3rd auth frames */
	if (((auth_seq == PASN_AUTH_2) ||
		(auth_seq == PASN_AUTH_3)) &&
		(auth_status == DOT11_SC_SUCCESS)) {
		mic_len = pasn_calc_mic_ie_len(sn);
		body_len += mic_len;
	}
#endif /* PASN_NOT_YET */

	bssid = PASN_RESPONDER(sn) ? &sn->config->local_addr : &sn->config->peer_addr;
#ifdef PASN_NOT_YET
	if (BSSCFG_NAN(sn->cfg)) {
		rate = LEGACY_RSPEC(WLC_RATE_6M);
		bssid = &sn->cfg->current_bss->BSSID;
	} else {
		rate = wlc_lowest_band_rspec(wlc->band);
	}
#endif /* PASN_NOT_YET */
	/* allocate a packet */
	pkt = wlc_frame_get_mgmt(wlc, FC_AUTH, &sn->config->peer_addr, &sn->config->local_addr,
		bssid, body_len, &body);
	if (pkt == NULL) {
		WL_PASN_ERR(("pasn_tx_auth: pkt alloc failed\n"));
		err = BCME_NOMEM;
		goto done;
	}
	/* fill auth rsp */
	memcpy(body, ext_data_info->ext_data, body_len);
#ifdef PASN_DEBUG
	prhex("Auth frame ", body, body_len);
#endif /* PASN_DEBUG */
#ifdef PASN_NOT_YET
	/* save auth body pointer for computing MIC in current frame */
	if (auth_seq != PASN_AUTH_1 && !comeback) {
		sn->auth_state->mic_info->af_body = body;
		sn->auth_state->mic_info->af_body_len = body_len;
	}

	auth = (struct dot11_auth *)body;
	auth->alg = htol16((uint16)DOT11_AUTH_PASN);
	auth->seq = htol16((uint16)auth_seq);
	auth->status = htol16((uint16)(auth_status));
	body += sizeof(struct dot11_auth);
	body_len -= sizeof(struct dot11_auth);

	if ((err = wlc_ier_build_frame(sn->pasn_info->ier_hdl, sn->cfg, FC_AUTH,
		&cbparm, body, body_len)) != BCME_OK) {
		goto done;
	}

	if (mic_len != 0) {
		if ((err = pasn_write_mic_ie(sn, (body + body_len - mic_len),
			mic_len)) != BCME_OK) {
			goto done;
		}
	}
#endif /* PASN_NOT_YET */

	/* Don't register cb for frames with failure status code,
	 * including come back frame.
	 */
	if (auth_status == DOT11_SC_SUCCESS &&
		wlc_pcb_fn_register(wlc->pcb, pasn_tx_cpl_cb(),
		(void *)(uintptr)sn->sid, pkt) != BCME_OK) {
		PKTFREE(wlc->osh, pkt, TRUE);
		WL_PASN_ERR(("pasn_tx_auth: pkt pcb register failed\n"));
		err = BCME_NOMEM;
		goto done;
	}
#ifdef PASN_NOT_YET
	/* revisit */
	if (PASN_AP(sn)) {
		qi = sn->cfg->wlcif->qi;
	}
	else {
		qi = wlc->active_queue;
	}
	ASSERT(qi != NULL);

	if (!wlc_queue_80211_frag(wlc, pkt, qi, NULL, sn->cfg, 0, NULL,
		rate)) {
		WL_PASN_ERR(("pasn_tx_auth: wlc_queue_80211_frag failed\n"));
		err = BCME_BUSY;
		goto done;
	}
#endif /* PASN_NOT_YET */
	if (!wlc_queue_80211_frag(wlc, pkt, NULL, NULL, FALSE, NULL,
		WLC_LOWEST_BAND_RSPEC(wlc->band))) {
		WL_PASN_ERR(("pasn_tx_auth: wlc_queue_80211_frag failed\n"));
		err = BCME_BUSY;
		goto done;
	}

	if (auth_status != DOT11_SC_SUCCESS) {
		err = WL_PASN_E_AUTH_FAILURE;
		/* caller will termination the session. */
		goto done;
	}

	body -= sizeof(struct dot11_auth);
	body_len += sizeof(struct dot11_auth);

#ifdef PASN_NOT_YET
	if (auth_seq == PASN_AUTH_1) {
		if ((err = pasn_mic_save_f1_auth(sn->cfg->wlc, sn->auth_state,
			body, body_len)) != BCME_OK) {
			goto done;
		}
	}
#endif /* PASN_NOT_YET */
#ifdef PASN_DEBUG
	prhex("pasn_tx", body, body_len);
#endif /* PASN_DEBUG */
done:
	if (err != BCME_OK) {
		WL_PASN_ERR(("pasn_tx_auth, auth_seq %d failed with err %d\n", auth_seq, err));
	}
	return err;
}

#define PASN_SAE_TIMEOUT_MS	1000
#ifdef PASN_NOT_YET
static int pasn_auth_process_sae_ext_data_rsp(pasn_session_info_t *sn,
	wlc_pasn_ext_data_rsp_info_t* rsp_info);
#endif /* PASN_NOT_YET */
static int pasn_auth_process_extapp_data_rsp(pasn_session_info_t *sn,
	wlc_pasn_ext_data_rsp_info_t* rsp_info);

typedef int (*ext_data_rsp_func_t)(pasn_session_info_t *sn, wlc_pasn_ext_data_rsp_info_t* rsp_info);
struct pasn_ext_data_rsp_handler {
	uint8	akm;
	uint16	timeout_ms; /* timeout waiting for response. */
	ext_data_rsp_func_t fn;
};
//static const struct pasn_ext_data_rsp_handler BCMRAMDATA(pasn_ext_data_rsp_tbl[]) = {
static const struct pasn_ext_data_rsp_handler pasn_ext_data_rsp_tbl[] = {
	{RSN_AKM_PASN, PASN_SAE_TIMEOUT_MS, pasn_auth_process_extapp_data_rsp}
#ifdef PASN_NOT_YET
	{RSN_AKM_SAE_PSK, PASN_SAE_TIMEOUT_MS, pasn_auth_process_sae_ext_data_rsp},
	{RSN_AKM_FILS_SHA256, 0, NULL},
	{RSN_AKM_FILS_SHA384, 0, NULL},
	{RSN_AKM_FBT_1X, 0, NULL},
	{RSN_AKM_FBT_PSK, 0, NULL},
	{RSN_AKM_FBT_SHA384_1X, 0, NULL},
	{RSN_AKM_FBT_SHA384_PSK, 0, NULL}
#endif /* PASN_NOT_YET */
};

/** @brief get pointer of external data handler table
 *
 * @return table pointer
 */
static const struct pasn_ext_data_rsp_handler*
BCMRAMFN(pasn_get_ext_data_rsp_handler)(void)
{
	return pasn_ext_data_rsp_tbl;
}

/** @brief get size of external data handler table
 *
 * @return table size
 */
static uint
BCMRAMFN(pasn_get_ext_data_rsp_handler_count)(void)
{
	return ARRAYSIZE(pasn_ext_data_rsp_tbl);
}

/** @brief Pass external data to corresponding handler based on akm
 *
 * @param[in] *sn pointer to session
 * @param[in] *rsp_info pointer to pasn external data response info
 * @return BCME_OK or error code
 */
int
pasn_auth_process_ext_data_rsp(pasn_session_info_t *sn,
	wlc_pasn_ext_data_rsp_info_t* rsp_info)
{
	pasn_session_ext_data_info_t *ext_data_info = NULL;
	const struct pasn_ext_data_rsp_handler* rsp_tbl =
		pasn_get_ext_data_rsp_handler();
	int err = BCME_UNSUPPORTED;
	int i = 0;

	if (!PASN_EST_PMKSA(sn)) {
		goto done;
	}
	ext_data_info = sn->auth_state->ext_data_info;
	ASSERT(ext_data_info && ext_data_info->data_hdl);
	for (i = 0; i < (int)pasn_get_ext_data_rsp_handler_count(); i++)
	{
		if (rsp_tbl[i].akm == ext_data_info->data_hdl->akm) {
			if (rsp_tbl[i].fn) {
				err = rsp_tbl[i].fn(sn, rsp_info);
			}
			break;
		}
	}
done:
	return err;
}

/** @brief get external module responding timeout
 *
 * @param[in] akm akm used
 * @return timeout value in milliseconds
 */
uint16
pasn_auth_get_ext_data_timeout(uint8 akm)
{
	const struct pasn_ext_data_rsp_handler* rsp_tbl = pasn_get_ext_data_rsp_handler();
	uint16 timeout_ms = 0;
	int i = 0;

	for (i = 0; i < (int)pasn_get_ext_data_rsp_handler_count(); i++)
	{
		if (rsp_tbl[i].akm == akm) {
			timeout_ms = rsp_tbl[i].timeout_ms;
			break;
		}
	}

	return timeout_ms;
}

/** @brief Proceed when data from sae module is processed
 * 1. request more data if necessary.
 * 2. switch context to internal timer when data is ready to construct pasn frame.
 *
 * @param[in] *sn pointer to session
 * @return BCME_OK or error code
 */
static int
pasn_auth_sae_ext_data_ready(pasn_session_info_t *sn)
{
	uint8 auth_seq = sn->auth_state->auth_seq;
	int err = BCME_OK;

	BCM_REFERENCE(auth_seq);
	if (sn->status != BCME_OK) {
		ASSERT(0);
		goto done;
	}

	switch (sn->state) {
	case WL_PASN_STATE_DATA_WAIT_1:
	{
		/* Ready to send next auth frame */
		pasn_session_start_timer(sn, PASN_SN_TIMER_EXT_DATA_READY, 0, FALSE);
		break;
	}
	case WL_PASN_STATE_DATA_WAIT_2:
#ifdef SAE_DEFER_STA
	{
		pasn_session_ext_data_info_t *ext_data_info =
			sn->auth_state->ext_data_info;
		if (ext_data_info->data_hdl->akm == RSN_AKM_SAE_PSK &&
			(!ext_data_info->pmk || !ext_data_info->pmk_len ||
			!ext_data_info->pmkid || !ext_data_info->pmkid_len)) {
			WL_PASN_INFO(("PASN: call ext data handler to construct"
				" SAE CONFIRM msg\n"));
			if ((err = pasn_session_request_ext_data(sn, TRUE, FALSE)) != BCME_OK) {
				goto done;
			}
			break;
		}
	}
#endif /* SAE_DEFER_STA */
	/* fall through */
	case WL_PASN_STATE_DATA_WAIT_3:
		ASSERT(auth_seq == PASN_AUTH_1 ||
			auth_seq == PASN_AUTH_2);
#ifdef PASN_NOT_YET
		if ((err = pasn_post_rx(sn)) != BCME_OK) {
			goto done;
		}

		/* STA to validate PMKID. */
		if (PASN_INITIATOR(sn) && (auth_seq == PASN_AUTH_2) &&
			PASN_EST_PMKSA(sn)) {
			sn->auth_status = pasn_check_wpa2ie_pmkid(sn,
				sn->auth_state->peer_rsn_info);
		}
#endif /* PASN_NOT_YET */

		/* Ready to send next auth frame */
		pasn_session_start_timer(sn, PASN_SN_TIMER_EXT_DATA_READY, 0, FALSE);
		break;
	default:
		err = WL_PASN_E_INVALID_STATE;
		break;
	}
done:
	return err;
}

#ifdef PASN_NOT_YET
/** @brief Process SAE commit/confirm message and pmk/pmkid from sae module.
 *
 * @param[in] *sn pointer to session
 * @param[in] *rsp_info pointer to pasn external data response info
 * @return BCME_OK or error code
 */
static int
pasn_auth_process_sae_ext_data_rsp(pasn_session_info_t *sn, wlc_pasn_ext_data_rsp_info_t* rsp_info)
{
	struct dot11_auth *auth = NULL;
	uint16 auth_alg, auth_seq, auth_status;
	pasn_session_ext_data_info_t *ext_data_info =
		sn->auth_state->ext_data_info;
	int err = BCME_OK;
	BCM_REFERENCE(auth_alg);
	if (rsp_info->status != BCME_OK) {
		/* error */
		err = rsp_info->status;
		WL_PASN_ERR(("pasn_auth_process_sae_ext_data_rsp err %d returned\n", err));
		goto done;
	}

	if (!rsp_info->data || !rsp_info->data_len) {
		err = WL_PASN_E_AUTH_WRAPPED_DATA_ERROR;
		goto done;
	}
	auth = (struct dot11_auth *)rsp_info->data;
	auth_alg = ltoh16(auth->alg);
	auth_seq = ltoh16(auth->seq);
	auth_status = ltoh16(auth->status);
	WL_PASN_INFO(("pasn_auth_process_sae_ext_data_rsp auth_alg %d auth_seq %d auth_status %d\n",
		auth_alg, auth_seq, auth_status));
	ASSERT(auth_alg == DOT11_SAE);
	sn->status = BCME_OK;
	pasn_session_stop_timer(sn);

	if (PASN_INITIATOR(sn)) {
		if (auth_seq == 1u) {
			ASSERT(!ext_data_info->ext_data && !ext_data_info->ext_data_len);
			ext_data_info->ext_data = rsp_info->data;
			ext_data_info->ext_data_len = rsp_info->data_len;
#ifdef PASN_DEBUG
			prhex("ext_data_rsp", ext_data_info->ext_data,
			ext_data_info->ext_data_len);
#endif /* PASN_DEBUG */
		} else if (auth_seq == 2u) {
			if (ext_data_info->ext_data != NULL) {
				MFREE(PASN_OSH(sn), ext_data_info->ext_data,
					ext_data_info->ext_data_len);
			}
			ext_data_info->ext_data = rsp_info->data;
			ext_data_info->ext_data_len = rsp_info->data_len;
#ifdef PASN_DEBUG
			prhex("ext_data", ext_data_info->ext_data, ext_data_info->ext_data_len);
#endif /* PASN_DEBUG */
			ASSERT(!ext_data_info->pmk && !ext_data_info->pmk_len &&
			!ext_data_info->pmkid && !ext_data_info->pmkid_len);
			if (!rsp_info->pmk || !rsp_info->pmk_len ||
				!rsp_info->pmkid || !rsp_info->pmkid_len) {
				err = WL_PASN_E_AUTH_WRAPPED_DATA_ERROR;
				goto done;
			}
			ext_data_info->pmk = rsp_info->pmk;
			ext_data_info->pmk_len = rsp_info->pmk_len;
			ext_data_info->pmkid = rsp_info->pmkid;
			ext_data_info->pmkid_len = rsp_info->pmkid_len;
#ifdef PASN_DEBUG
			prhex("ext_pmk", ext_data_info->pmk, ext_data_info->pmk_len);
			prhex("ext_pmkid", ext_data_info->pmkid, ext_data_info->pmkid_len);
#endif /* PASN_DEBUG */
		} else {
			err = WL_PASN_E_SAE_UNEXPECTED_MSG;
			goto done;
		}
	} else if (PASN_RESPONDER(sn)) {
		if (auth_seq == 1u) {
			/* anti_clgging tokens is not supported */
			if (auth_status == DOT11_SC_ANTICLOG_TOCKEN_REQUIRED) {
				err = WL_PASN_E_SAE_COMMIT_REJECTED;
				WL_PASN_ERR(("PASN AP: SAE rejects commit, fail the session\n"));
				goto done;
			}
			/* Save SAE COMMIT msg. */
			if (ext_data_info->ext_data != NULL) {
				MFREE(PASN_OSH(sn), ext_data_info->ext_data,
					ext_data_info->ext_data_len);
			}
			ext_data_info->ext_data = rsp_info->data;
			ext_data_info->ext_data_len = rsp_info->data_len;
#ifndef SAE_DEFER_STA
			/* Don't trigger ext data ready timer, wait for CONFIRM msg */
			pasn_session_start_timer(sn, PASN_SN_TIMER_EXT_DATA_TIMEOUT,
				ext_data_info->data_hdl->timeout_ms, FALSE);
			goto done;
#endif /* SAE_DEFER_STA */
		} else if (auth_seq == 2u) {
			uint8 *data = NULL;
			uint16 data_len = 0;
			uint16 offset = 0;

			/*
			 * -------------------------------------------------------
			 * | COMMIT Len | COMMIT msg | CONFIRM Len | CONFIRM msg |
			 * -------------------------------------------------------
			 *	2			 Variable     2			    Variable
			 */
			data_len = ext_data_info->ext_data_len + rsp_info->data_len + 4u;
			if ((data = MALLOCZ(PASN_OSH(sn), data_len)) == NULL) {
				err = BCME_NOMEM;
				goto done;
			}

			*(uint16 *)data = htol16(ext_data_info->ext_data_len);
			offset += 2u;

			if ((err = memcpy_s(data + offset, data_len - offset,
				ext_data_info->ext_data, ext_data_info->ext_data_len)) != BCME_OK) {
				goto done;
			}
			offset += ext_data_info->ext_data_len;

			*(uint16 *)(data + offset) = htol16(rsp_info->data_len);
			offset += 2u;

			if ((err = memcpy_s(data + offset, data_len - offset,
				rsp_info->data, rsp_info->data_len)) != BCME_OK) {
				goto done;
			}

			if (ext_data_info->ext_data != NULL) {
				MFREE(PASN_OSH(sn), ext_data_info->ext_data,
					ext_data_info->ext_data_len);
			}
			ext_data_info->ext_data = data;
			ext_data_info->ext_data_len = data_len;
#ifdef PASN_DEBUG
			prhex("all_ext_data_rsp", ext_data_info->ext_data,
			ext_data_info->ext_data_len);
#endif /* PASN_DEBUG */

			ASSERT(!ext_data_info->pmk && !ext_data_info->pmk_len &&
			!ext_data_info->pmkid && !ext_data_info->pmkid_len);
			if (!rsp_info->pmk || !rsp_info->pmk_len ||
				!rsp_info->pmkid || !rsp_info->pmkid_len) {
				err = WL_PASN_E_AUTH_WRAPPED_DATA_ERROR;
				goto done;
			}
			ext_data_info->pmk = rsp_info->pmk;
			ext_data_info->pmk_len = rsp_info->pmk_len;
			ext_data_info->pmkid = rsp_info->pmkid;
			ext_data_info->pmkid_len = rsp_info->pmkid_len;
#ifdef PASN_DEBUG
			prhex("ext_pmk", ext_data_info->pmk, ext_data_info->pmk_len);
			prhex("ext_pmkid", ext_data_info->pmkid, ext_data_info->pmkid_len);
#endif /* PASN_DEBUG */
		} else {
			err = WL_PASN_E_SAE_UNEXPECTED_MSG;
			goto done;
		}
	}
	err = pasn_auth_sae_ext_data_ready(sn);

done:
	return err;
}
#endif /* PASN_NOT_YET */

/** @brief Process SAE commit/confirm message and pmk/pmkid from sae module.
 *
 * @param[in] *sn pointer to session
 * @param[in] *rsp_info pointer to pasn external data response info
 * @return BCME_OK or error code
 */
static int
pasn_auth_process_extapp_data_rsp(pasn_session_info_t *sn, wlc_pasn_ext_data_rsp_info_t* rsp_info)
{
	struct dot11_auth *auth = NULL;
	uint16 auth_alg, auth_seq, auth_status;
	pasn_session_ext_data_info_t *ext_data_info =
		sn->auth_state->ext_data_info;
	int err = BCME_OK;

	BCM_REFERENCE(auth_alg);
	BCM_REFERENCE(auth_status);

	if (rsp_info->status != BCME_OK) {
		/* error */
		err = rsp_info->status;
		/* Send failure response to peer */
		WL_PASN_ERR(("pasn_auth_process_sae_ext_data_rsp err %d returned\n", err));
	}

	if (!rsp_info->data || !rsp_info->data_len) {
		err = WL_PASN_E_AUTH_WRAPPED_DATA_ERROR;
		goto done;
	}
	auth = (struct dot11_auth *)rsp_info->data;
	auth_alg = ltoh16(auth->alg);
	auth_seq = ltoh16(auth->seq);
	auth_status = ltoh16(auth->status);
	WL_PASN_INFO(("pasn_auth_process_sae_ext_data_rsp auth_alg %d auth_seq %d auth_status %d\n",
		auth_alg, auth_seq, auth_status));
	ASSERT(auth_alg == DOT11_AUTH_PASN);
	sn->status = BCME_OK;
	pasn_session_stop_timer(sn);

	if (PASN_INITIATOR(sn)) {
		if (auth_seq == 1u) {
			ASSERT(!ext_data_info->ext_data && !ext_data_info->ext_data_len);
			ext_data_info->ext_data = rsp_info->data;
			ext_data_info->ext_data_len = rsp_info->data_len;
#ifdef PASN_DEBUG
			prhex("ext_data_rsp", ext_data_info->ext_data,
			ext_data_info->ext_data_len);
#endif /* PASN_DEBUG */
		} else if (auth_seq == 3u) {
			if (ext_data_info->ext_data != NULL) {
				MFREE(PASN_OSH(sn), ext_data_info->ext_data,
					ext_data_info->ext_data_len);
			}
			ext_data_info->ext_data = rsp_info->data;
			ext_data_info->ext_data_len = rsp_info->data_len;
#ifdef PASN_DEBUG
			prhex("ext_data", ext_data_info->ext_data, ext_data_info->ext_data_len);
#endif /* PASN_DEBUG */
#ifdef PASN_NOT_YET
			ASSERT(!ext_data_info->pmk && !ext_data_info->pmk_len &&
			!ext_data_info->pmkid && !ext_data_info->pmkid_len);
			if (!rsp_info->pmk || !rsp_info->pmk_len ||
				!rsp_info->pmkid || !rsp_info->pmkid_len) {
				err = WL_PASN_E_AUTH_WRAPPED_DATA_ERROR;
				goto done;
			}
			ext_data_info->pmk = rsp_info->pmk;
			ext_data_info->pmk_len = rsp_info->pmk_len;
			ext_data_info->pmkid = rsp_info->pmkid;
			ext_data_info->pmkid_len = rsp_info->pmkid_len;
#ifdef PASN_DEBUG
			prhex("ext_pmk", ext_data_info->pmk, ext_data_info->pmk_len);
			prhex("ext_pmkid", ext_data_info->pmkid, ext_data_info->pmkid_len);
#endif /* PASN_DEBUG */
#endif /* PASN_NOT_YET */
		} else {
			err = WL_PASN_E_SAE_UNEXPECTED_MSG;
			goto done;
		}
	} else
	if (PASN_RESPONDER(sn)) {
#ifdef PASN_NOT_YET
		if (auth_seq == 1u) {
			/* anti_clgging tokens is not supported */
			if (auth_status == DOT11_SC_ANTICLOG_TOCKEN_REQUIRED) {
				err = WL_PASN_E_SAE_COMMIT_REJECTED;
				WL_PASN_ERR(("PASN AP: SAE rejects commit, fail the session\n"));
				goto done;
			}
			/* Save SAE COMMIT msg. */
			if (ext_data_info->ext_data != NULL) {
				MFREE(PASN_OSH(sn), ext_data_info->ext_data,
					ext_data_info->ext_data_len);
			}
			ext_data_info->ext_data = rsp_info->data;
			ext_data_info->ext_data_len = rsp_info->data_len;
#ifndef SAE_DEFER_STA
			/* Don't trigger ext data ready timer, wait for CONFIRM msg */
			pasn_session_start_timer(sn, PASN_SN_TIMER_EXT_DATA_TIMEOUT,
				ext_data_info->data_hdl->timeout_ms, FALSE);
			goto done;
#endif /* SAE_DEFER_STA */
		} else
#endif /* PASN_NOT_YET */
		if (auth_seq == 2u) {
			uint8 *data = NULL;
			uint16 data_len = 0;

			data_len = rsp_info->data_len;
			if ((data = MALLOCZ(PASN_OSH(sn), data_len)) == NULL) {
				err = BCME_NOMEM;
				goto done;
			}

			memcpy(data, rsp_info->data, data_len);

			if (rsp_info->data_len) {
				MFREE(PASN_OSH(sn), rsp_info->data, data_len);
			}

			if (ext_data_info->ext_data != NULL) {
				MFREE(PASN_OSH(sn), ext_data_info->ext_data,
					ext_data_info->ext_data_len);
			}
			ext_data_info->ext_data = data;
			ext_data_info->ext_data_len = data_len;
#ifdef PASN_DEBUG
			prhex("all_ext_data_rsp", ext_data_info->ext_data,
			ext_data_info->ext_data_len);
#endif /* PASN_DEBUG */

#ifdef PASN_NOT_YET
			ASSERT(!ext_data_info->pmk && !ext_data_info->pmk_len &&
			!ext_data_info->pmkid && !ext_data_info->pmkid_len);
			if (!rsp_info->pmk || !rsp_info->pmk_len ||
				!rsp_info->pmkid || !rsp_info->pmkid_len) {
				err = WL_PASN_E_AUTH_WRAPPED_DATA_ERROR;
				goto done;
			}
			ext_data_info->pmk = rsp_info->pmk;
			ext_data_info->pmk_len = rsp_info->pmk_len;
			ext_data_info->pmkid = rsp_info->pmkid;
			ext_data_info->pmkid_len = rsp_info->pmkid_len;
#ifdef PASN_DEBUG
			prhex("ext_pmk", ext_data_info->pmk, ext_data_info->pmk_len);
			prhex("ext_pmkid", ext_data_info->pmkid, ext_data_info->pmkid_len);
#endif /* PASN_DEBUG */
#endif /* PASN_NOT_YET */
		} else {
			err = WL_PASN_E_SAE_UNEXPECTED_MSG;
			goto done;
		}
	}
	err = pasn_auth_sae_ext_data_ready(sn);

done:
	return err;
}

#ifdef PASN_NOT_YET
/* STA/AP PASN
 * Authentication 1:
 * order	id
 * 11	DOT11_MNG_RSN_ID
 * 14	DOT11_MNG_FT_TI_ID
 * XX	DOT11_MNG_RSNXE_ID,
 * 20	DOT11_MNG_FILS_WRAPPED_DATA
 * XX	DOT11_MNG_OCI_ID
 * 41	DOT11_MNG_PASN_PARAMS

 * Authentication 2:
 * order    id
 * 11   DOT11_MNG_RSN_ID
 * 14   DOT11_MNG_FT_TI_ID
 * XX   DOT11_MNG_RSNXE_ID,
 * 20   DOT11_MNG_FILS_WRAPPED_DATA
 * XX   DOT11_MNG_OCI_ID
 * 41   DOT11_MNG_PASN_PARAMS
 * XX   DOT11_MNG_MIC_ID

 * Authentication 3:
 * order    id
 * 20   DOT11_MNG_FILS_WRAPPED_DATA,
 * XX   DOT11_MNG_OCI_ID
 * 41   DOT11_MNG_PASN_PARAMS
 * XX   DOT11_MNG_MIC_ID

 * Authentication 2 comeback
 * 41   DOT11_MNG_PASN_PARAMS
 */

/* NAN PASN
 * Authentication 1:
 * order	id
 * 11	DOT11_MNG_RSN_ID
 * XX   NAN_IE_ID
 * XX	DOT11_MNG_RSNXE_ID,
 * 20	DOT11_MNG_FILS_WRAPPED_DATA
 * 41	DOT11_MNG_PASN_PARAMS

 * Authentication 2:
 * order    id
 * 11   DOT11_MNG_RSN_ID
 * XX   NAN_IE_ID
 * XX   DOT11_MNG_RSNXE_ID,
 * 20   DOT11_MNG_FILS_WRAPPED_DATA
 * 41   DOT11_MNG_PASN_PARAMS
 * XX   DOT11_MNG_MIC_ID

 * Authentication 3:
 * order    id
 * 20   DOT11_MNG_FILS_WRAPPED_DATA,
 * 41   DOT11_MNG_PASN_PARAMS
 * XX   DOT11_MNG_MIC_ID

 * Authentication 2 comeback
 * 41   DOT11_MNG_PASN_PARAMS
 */
/** @brief PASN frame construction and processing function registration
 *
 * @param[in] *wlc pointer to wlc info
 * @param[in] *pasn_info pointer to pasn common info
 * @return BCME_OK or error code
 */
int
BCMATTACHFN(pasn_auth_attach)(wlc_info_t *wlc, pasn_cmn_info_t *pasn_info)
{
	wlc_ier_reg_t *ier_pasn = NULL;
	int err;

	/* create IE registry */
	if ((pasn_info->ier_hdl = ier_pasn = wlc_ier_create_registry(wlc->ieri,
		WLC_IER_PASN, PASN_IE_CB_MAX, PASN_IE_CB_MAX)) == NULL) {
		err = BCME_NOMEM;
		WL_PASN_ERR(("wl%d: pash_auth_attach: wlc_ier_create_registry failed\n",
			wlc->pub->unit));
		goto fail;
	}
	/* register calc/build callbacks */
	if ((err = wlc_ier_add_build_fn(ier_pasn, DOT11_MNG_RSN_ID,
			pasn_calc_rsn_ie_len, pasn_write_rsn_ie, pasn_info)) != BCME_OK) {
		goto fail;
	}
	if ((err = wlc_ier_add_build_fn(ier_pasn, DOT11_MNG_FT_TI_ID,
			pasn_calc_tie_len, pasn_write_tie, pasn_info)) != BCME_OK) {
		goto fail;
	}
	if ((err = wlc_ier_add_build_fn(ier_pasn, DOT11_MNG_FILS_WRAPPED_DATA,
			pasn_calc_wrapped_data_ie_len, pasn_write_wrapped_data_ie,
			pasn_info)) != BCME_OK) {
		goto fail;
	}
	if ((err = wlc_ier_add_build_fn(ier_pasn, DOT11_MNG_PASN_PARAMS,
			pasn_calc_params_ie_len, pasn_write_params_ie,
			pasn_info)) != BCME_OK) {
		goto fail;
	}
	if ((err = wlc_ier_add_build_fn(ier_pasn, DOT11_MNG_RSNXE_ID,
			pasn_calc_rsnxe_ie_len, pasn_write_rsnxe_ie, pasn_info)) != BCME_OK) {
		goto fail;
	}
	if ((err = wlc_ier_add_build_fn(ier_pasn, DOT11_MNG_OCI_ID,
			pasn_calc_oci_ie_len, pasn_write_oci_ie, pasn_info)) != BCME_OK) {
		goto fail;
	}

	/* register parse callbacks */
	if ((err = wlc_ier_add_parse_fn(ier_pasn, DOT11_MNG_RSN_ID,
			pasn_parse_rsn_ie, pasn_info)) != BCME_OK) {
		goto fail;
	}

	if ((err = wlc_ier_add_parse_fn(ier_pasn, DOT11_MNG_FT_TI_ID,
			pasn_parse_tie, pasn_info)) != BCME_OK) {
		goto fail;
	}
	if ((err = wlc_ier_add_parse_fn(ier_pasn, DOT11_MNG_FILS_WRAPPED_DATA,
			pasn_parse_wrapped_data_ie, pasn_info)) != BCME_OK) {
		goto fail;
	}
	if ((err = wlc_ier_add_parse_fn(ier_pasn, DOT11_MNG_PASN_PARAMS,
			pasn_parse_params_ie, pasn_info)) != BCME_OK) {
		goto fail;
	}
	if ((err = wlc_ier_add_parse_fn(ier_pasn, DOT11_MNG_RSNXE_ID,
			pasn_parse_rsnxe_ie, pasn_info)) != BCME_OK) {
		goto fail;
	}
	if ((err = wlc_ier_add_parse_fn(ier_pasn, DOT11_MNG_MIC_ID,
			pasn_parse_mic_ie, pasn_info)) != BCME_OK) {
		goto fail;
	}
	if ((err = wlc_ier_add_parse_fn(ier_pasn, DOT11_MNG_OCI_ID,
			pasn_parse_oci_ie, pasn_info)) != BCME_OK) {
		goto fail;
	}

fail:
	if (err != BCME_OK) {
		WL_PASN_ERR(("wl%d: pash_auth_attach: wlc_ier_add_build/parse_fn"
			" failed with err %d\n", wlc->pub->unit, err));
	}
	return err;
}
#endif /* PASN_NOT_YET */

static uint32
pasn_auth_get_ucipher(uint32 hapd_cipher)
{
	uint32 ucipher;

	if (isset(&hapd_cipher, WPA_CIPHER_AES_GCM256)) {
		ucipher = CRYPTO_ALGO_AES_GCM256;
	} else if (isset(&hapd_cipher, WPA_CIPHER_CCMP_256)) {
		ucipher = CRYPTO_ALGO_AES_CCM256;
	} else if (isset(&hapd_cipher, WPA_CIPHER_AES_CCM)) {
		ucipher = CRYPTO_ALGO_AES_CCM;
	} else if (isset(&hapd_cipher, WPA_CIPHER_AES_GCM)) {
		ucipher = CRYPTO_ALGO_AES_GCM;
	} else {
		ucipher = CRYPTO_ALGO_OFF;
		WL_PASN_ERR(("%s: Invalid cipher from user space:%d\n", __FUNCTION__, hapd_cipher));
	}
	return ucipher;
}

int
pasn_auth_scb_install_kdk(wlc_info_t *wlc, struct scb *scb, wl_pasn_key_info_t *key_info)
{
	int err = BCME_OK;
	uint32 hapd_cipher;
	sha2_hash_type_t hash_type;

	hapd_cipher = pasn_auth_get_ucipher(key_info->cipher);

	hash_type = HASH_SHA256;

	err = pasn_plumb_key(wlc, scb, key_info->tk, 0,
		hapd_cipher, key_info->kdk, key_info->kdk_len, hash_type);
	if (err != BCME_OK) {
		WL_PASN_ERR(("%s: pasn_plumb_key failed for assoc STA "MACF" err %d\n",
			__FUNCTION__, ETHERP_TO_MACF(&key_info->peer_addr), err));
	}

	return err;
}

/** @brief Set key info used by pasn session by given
 * TK, LTF Key Seed, Session ID, peer addr, local addr
 *
 * @param[in] *ctx pointer to wlc_info_t
 * @param[in] *auth_state pointer to pasn_session_state_t
 * @param[in] *key_info pointer to wl_pasn_key_info_t
 * @return BCME_OK or error code.
 */
int
pasn_auth_state_set_key_info(wlc_info_t *wlc,  pasn_cmn_info_t *pasn_info,
	pasn_session_state_t *auth_state, wl_pasn_key_info_t *key_info)
{
	pasn_session_key_info_t *session_key_info;
	int err = BCME_OK;
	pasn_session_info_t *sn;
	struct scb *scb;

	if (auth_state == NULL) {
		WL_PASN_ERR(("pasn_auth_state_set_key_info: auth_state is NULL\n"));
		err = BCME_NOTREADY;
		goto done;
	}
	session_key_info = auth_state->key_info;

	if ((session_key_info != NULL) && (key_info->tk_len != 0)) {
		ASSERT(0);
		err = WL_PASN_E_AUTH_FAILURE;
		goto done;
	}

	sn = pasn_session_find(pasn_info, key_info->sid);
	if (sn == NULL) {
		WL_PASN_ERR(("pasn_auth_state_set_key_info session not found\n"));
		goto done;
	}

	if ((session_key_info != NULL) && (key_info->tk_len == 0)) {
		scb = wlc_scbfind_dualband(wlc, sn->cfg, &sn->config->peer_addr);
		if (scb) {
			WL_PASN_INFO(("%s:%d clr pasn authenticated \n", __func__, __LINE__));
			SCB_CLR_PASN_AUTHENTICATED(scb);
		}
		/* a MIC error */
		pasn_session_delete(sn, WL_PASN_E_AUTH_FRAME_CORRUPTED);
		goto done;
	}

	if (key_info->tk_len > WPA_TK_MAX_LEN ||
	    key_info->ltf_keyseed_len > WPA_LTF_KEYSEED_MAX_LEN ||
	    key_info->kdk_len > WPA_KDK_MAX_LEN) {
		WL_PASN_ERR(("pasn_auth_state_set_key_info: invalid key length\n"));
		err = BCME_BADLEN;
		goto done;
	}

	if ((session_key_info = auth_state->key_info = MALLOCZ(wlc->osh,
		sizeof(*auth_state->key_info))) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}

	/* save TK */
	if ((session_key_info->tk = MALLOCZ(wlc->osh, key_info->tk_len)) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}
	session_key_info->tk_len = key_info->tk_len;
	memcpy(session_key_info->tk, key_info->tk, key_info->tk_len);

	/* save LTF */
	if (key_info->ltf_keyseed_len > 0) {
		if ((session_key_info->ltf_keyseed = MALLOCZ(wlc->osh,
				key_info->ltf_keyseed_len)) == NULL) {
			err = BCME_NOMEM;
			goto done;
		}
		session_key_info->ltf_keyseed_len = key_info->ltf_keyseed_len;
		memcpy(session_key_info->ltf_keyseed, key_info->ltf_keyseed,
				key_info->ltf_keyseed_len);
	}

	/* save KDK */
	if (key_info->kdk_len > 0) {
		if ((session_key_info->kdk = MALLOCZ(wlc->osh, key_info->kdk_len)) == NULL) {
			err = BCME_NOMEM;
			goto done;
		}
		session_key_info->kdk_len = key_info->kdk_len;
		memcpy(session_key_info->kdk, key_info->kdk, key_info->kdk_len);
	}

	sn->auth_state->ucipher = pasn_auth_get_ucipher(key_info->cipher);

	if ((sn->state == WL_PASN_STATE_WAIT_KEY_PLUMB) ||
		(sn->state == WL_PASN_STATE_WAIT_AUTH_3) ||
		(sn->state == WL_PASN_STATE_WAIT_ACK_2)) {
			if (sn->state == WL_PASN_STATE_WAIT_ACK_2) {
				sn->key_plumbed = TRUE;
			}
			else {
				pasn_session_stop_timer(sn);
				/* Invoke state change from timer call
				 * back as with Ext data ready
				 */
				pasn_session_start_timer(sn, PASN_SN_TIMER_EXT_KEY_READY, 0, FALSE);
			}
	} else if (sn->state == WL_PASN_STATE_WAIT_ACK_3 ||
			sn->state == WL_PASN_STATE_SCHED_WAIT) {
		sn->key_plumbed = TRUE;
	}
done:
	if (err != BCME_OK) {
		/* Err handler function will free auth_state memory */
		WL_PASN_ERR(("pasn_auth_state_set_key_info failed with err %d\n", err));
	}
	return err;
}

/** @brief Determine the base AKM to be used to derive PMKSA and complete configuration.
 * 1. The base AKM is advertised in Peer's RSN IE.
 * 2. ext_data_handler for the base AKM is registered to support
 * the tunneling.
 *
 * @param[in] *sn pointer to session
 * @param[in] base_akms mask of supported base AKMs
 * @return BCME_OK or error code.
 */
int
pasn_setup_pmksa_extdata_initiator(pasn_session_info_t *sn,
		rsn_akm_mask_t base_akms)
{
	return pasn_setup_pmksa_prep(sn, base_akms);
}
