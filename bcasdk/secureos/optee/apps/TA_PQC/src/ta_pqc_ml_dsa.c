/*
 * <:copyright-BRCM:2026:DUAL/GPL:standard
 *
 *    Copyright (c) 2026 Broadcom
 *    All Rights Reserved
 *
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 *
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 *
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 *
 * :>
 */

#include <tee_internal_api.h>
#include <tee_internal_api_extensions.h>

#include <crypto/ml_dsa.h>
#include <openssl/evp.h>

#include "ta_pqc.h"
#include "ta_pqc_ml_dsa.h"
#include "ta_pqc_storage.h"

#define ML_DSA_RAND_BYTES 32

/*
 * Persisted private key objects are stored as:
 *   [1 byte: TA_PQC_ML_DSA_VARIANT_*][encoded private key, params->sk_len]
 * so SIGN can recover the variant a key was generated with without the
 * caller needing to supply it again.
 */
#define VARIANT_TAG_LEN 1

static int variant_to_evp_type(uint32_t variant, int *evp_type)
{
	switch (variant) {
	case TA_PQC_ML_DSA_VARIANT_44:
		*evp_type = EVP_PKEY_ML_DSA_44;
		return 1;
	case TA_PQC_ML_DSA_VARIANT_65:
		*evp_type = EVP_PKEY_ML_DSA_65;
		return 1;
	case TA_PQC_ML_DSA_VARIANT_87:
		*evp_type = EVP_PKEY_ML_DSA_87;
		return 1;
	default:
		return 0;
	}
}

static const ML_DSA_PARAMS *get_params(int evp_type, uint32_t variant)
{
	const ML_DSA_PARAMS *params = ossl_ml_dsa_params_get(evp_type);
	size_t expect_pub;
	size_t expect_sig;

	switch (variant) {
	case TA_PQC_ML_DSA_VARIANT_44:
		expect_pub = TA_PQC_ML_DSA_44_PUBKEY_BYTES;
		expect_sig = TA_PQC_ML_DSA_44_SIG_BYTES;
		break;
	case TA_PQC_ML_DSA_VARIANT_65:
		expect_pub = TA_PQC_ML_DSA_65_PUBKEY_BYTES;
		expect_sig = TA_PQC_ML_DSA_65_SIG_BYTES;
		break;
	case TA_PQC_ML_DSA_VARIANT_87:
		expect_pub = TA_PQC_ML_DSA_87_PUBKEY_BYTES;
		expect_sig = TA_PQC_ML_DSA_87_SIG_BYTES;
		break;
	default:
		return NULL;
	}

	/*
	 * These are fixed FIPS 204 constants; the shared header hardcodes
	 * them for the client's benefit. Cross-check against the linked
	 * openssl's own idea of them so a future mismatch fails loudly
	 * instead of silently corrupting buffers.
	 */
	if (!params ||
	    params->pk_len != expect_pub ||
	    params->sig_len != expect_sig) {
		EMSG("ML-DSA params mismatch against ta_pqc.h constants for variant %"PRIu32,
		     variant);
		return NULL;
	}

	return params;
}

TEE_Result ta_pqc_ml_dsa_genkey(uint32_t variant, const void *key_id,
				size_t key_id_len, void *pubkey_out,
				size_t *pubkey_out_len)
{
	int evp_type;
	const ML_DSA_PARAMS *params;
	ML_DSA_KEY *key = NULL;
	uint8_t *prvbuf = NULL;
	TEE_ObjectHandle obj = TEE_HANDLE_NULL;
	TEE_Result res = TEE_ERROR_GENERIC;
	/* See ta_pqc_ml_kem.c: objectID must be TA-owned, not a raw param. */
	uint8_t local_key_id[TA_PQC_KEY_ID_MAX_LEN];

	if (!variant_to_evp_type(variant, &evp_type))
		return TEE_ERROR_BAD_PARAMETERS;

	params = get_params(evp_type, variant);
	if (!params)
		return TEE_ERROR_GENERIC;

	if (!key_id_len || key_id_len > TA_PQC_KEY_ID_MAX_LEN)
		return TEE_ERROR_BAD_PARAMETERS;

	if (*pubkey_out_len < params->pk_len)
		return TEE_ERROR_SHORT_BUFFER;

	TEE_MemMove(local_key_id, key_id, key_id_len);

	if (ta_pqc_object_exists(local_key_id, key_id_len) == TEE_SUCCESS) {
		EMSG("PQC ML-DSA genkey: key ID already in use");
		return TEE_ERROR_BAD_STATE;
	}

	key = ossl_ml_dsa_key_new(NULL, NULL, evp_type);
	if (!key)
		return TEE_ERROR_OUT_OF_MEMORY;

	if (!ossl_ml_dsa_generate_key(key)) {
		EMSG("PQC ML-DSA genkey: ossl_ml_dsa_generate_key failed");
		res = TEE_ERROR_GENERIC;
		goto out;
	}

	TEE_MemMove(pubkey_out, ossl_ml_dsa_key_get_pub(key), params->pk_len);

	prvbuf = TEE_Malloc(VARIANT_TAG_LEN + params->sk_len,
			   TEE_MALLOC_FILL_ZERO);
	if (!prvbuf) {
		res = TEE_ERROR_OUT_OF_MEMORY;
		goto out;
	}
	prvbuf[0] = (uint8_t)variant;
	TEE_MemMove(prvbuf + VARIANT_TAG_LEN, ossl_ml_dsa_key_get_priv(key),
		   params->sk_len);

	res = TEE_CreatePersistentObject(TEE_STORAGE_PRIVATE, local_key_id,
					 key_id_len,
					 TEE_DATA_FLAG_ACCESS_READ |
					 TEE_DATA_FLAG_ACCESS_WRITE |
					 TEE_DATA_FLAG_ACCESS_WRITE_META,
					 TEE_HANDLE_NULL, prvbuf,
					 VARIANT_TAG_LEN + params->sk_len,
					 &obj);
	if (res != TEE_SUCCESS) {
		EMSG("PQC ML-DSA genkey: failed to persist private key: %#"PRIx32,
		     res);
		goto out;
	}

	TEE_CloseObject(obj);
	*pubkey_out_len = params->pk_len;
	res = TEE_SUCCESS;

out:
	if (prvbuf) {
		TEE_MemFill(prvbuf, 0, VARIANT_TAG_LEN + params->sk_len);
		TEE_Free(prvbuf);
	}
	ossl_ml_dsa_key_free(key);

	return res;
}

TEE_Result ta_pqc_ml_dsa_sign(const void *key_id, size_t key_id_len,
			     const void *msg, size_t msg_len,
			     void *sig_out, size_t *sig_out_len)
{
	int evp_type;
	const ML_DSA_PARAMS *params = NULL;
	ML_DSA_KEY *key = NULL;
	TEE_ObjectHandle obj = TEE_HANDLE_NULL;
	uint8_t *skbuf = NULL;
	uint8_t variant_tag = 0;
	uint8_t rnd[ML_DSA_RAND_BYTES];
	size_t read_len = 0;
	size_t sig_len = 0;
	TEE_Result res = TEE_ERROR_GENERIC;
	/* See ta_pqc_ml_kem.c: objectID must be TA-owned, not a raw param. */
	uint8_t local_key_id[TA_PQC_KEY_ID_MAX_LEN];

	if (!key_id_len || key_id_len > TA_PQC_KEY_ID_MAX_LEN)
		return TEE_ERROR_BAD_PARAMETERS;

	if (msg_len > TA_PQC_ML_DSA_MSG_MAX_LEN)
		return TEE_ERROR_EXCESS_DATA;

	TEE_MemMove(local_key_id, key_id, key_id_len);

	res = TEE_OpenPersistentObject(TEE_STORAGE_PRIVATE, local_key_id,
				       key_id_len,
				       TEE_DATA_FLAG_ACCESS_READ, &obj);
	if (res != TEE_SUCCESS)
		return TEE_ERROR_ITEM_NOT_FOUND;

	res = TEE_ReadObjectData(obj, &variant_tag, VARIANT_TAG_LEN,
				 &read_len);
	if (res != TEE_SUCCESS || read_len != VARIANT_TAG_LEN ||
	    !variant_to_evp_type(variant_tag, &evp_type)) {
		EMSG("PQC ML-DSA sign: failed to read persisted key's variant tag");
		res = TEE_ERROR_CORRUPT_OBJECT;
		goto out;
	}

	params = get_params(evp_type, variant_tag);
	if (!params) {
		res = TEE_ERROR_GENERIC;
		goto out;
	}

	if (*sig_out_len < params->sig_len) {
		res = TEE_ERROR_SHORT_BUFFER;
		goto out;
	}

	skbuf = TEE_Malloc(params->sk_len, TEE_MALLOC_FILL_ZERO);
	if (!skbuf) {
		res = TEE_ERROR_OUT_OF_MEMORY;
		goto out;
	}

	res = TEE_ReadObjectData(obj, skbuf, params->sk_len, &read_len);
	if (res != TEE_SUCCESS || read_len != params->sk_len) {
		EMSG("PQC ML-DSA sign: failed to read persisted private key");
		res = TEE_ERROR_CORRUPT_OBJECT;
		goto out;
	}

	key = ossl_ml_dsa_key_new(NULL, NULL, evp_type);
	if (!key) {
		res = TEE_ERROR_OUT_OF_MEMORY;
		goto out;
	}

	if (!ossl_ml_dsa_sk_decode(key, skbuf, params->sk_len)) {
		EMSG("PQC ML-DSA sign: corrupt persisted private key");
		res = TEE_ERROR_CORRUPT_OBJECT;
		goto out;
	}

	TEE_GenerateRandom(rnd, sizeof(rnd));

	if (!ossl_ml_dsa_sign(key, 0 /* msg_is_mu */, msg, msg_len,
			     NULL, 0 /* context */, rnd, sizeof(rnd),
			     1 /* encode: FIPS 204 pure signature */,
			     sig_out, &sig_len, *sig_out_len)) {
		EMSG("PQC ML-DSA sign: ossl_ml_dsa_sign failed");
		res = TEE_ERROR_GENERIC;
		goto out;
	}

	*sig_out_len = sig_len;
	res = TEE_SUCCESS;

out:
	TEE_MemFill(rnd, 0, sizeof(rnd));
	if (skbuf) {
		TEE_MemFill(skbuf, 0, params->sk_len);
		TEE_Free(skbuf);
	}
	ossl_ml_dsa_key_free(key);
	if (obj != TEE_HANDLE_NULL)
		TEE_CloseObject(obj);

	return res;
}

TEE_Result ta_pqc_ml_dsa_verify(uint32_t variant, const void *pubkey,
			       size_t pubkey_len, const void *msg,
			       size_t msg_len, const void *sig,
			       size_t sig_len, uint32_t *valid)
{
	int evp_type;
	const ML_DSA_PARAMS *params;
	ML_DSA_KEY *key = NULL;
	TEE_Result res = TEE_ERROR_GENERIC;

	*valid = 0;

	if (!variant_to_evp_type(variant, &evp_type))
		return TEE_ERROR_BAD_PARAMETERS;

	params = get_params(evp_type, variant);
	if (!params)
		return TEE_ERROR_GENERIC;

	if (pubkey_len != params->pk_len)
		return TEE_ERROR_BAD_PARAMETERS;

	if (sig_len != params->sig_len)
		return TEE_ERROR_BAD_PARAMETERS;

	if (msg_len > TA_PQC_ML_DSA_MSG_MAX_LEN)
		return TEE_ERROR_EXCESS_DATA;

	key = ossl_ml_dsa_key_new(NULL, NULL, evp_type);
	if (!key)
		return TEE_ERROR_OUT_OF_MEMORY;

	if (!ossl_ml_dsa_pk_decode(key, pubkey, pubkey_len)) {
		EMSG("PQC ML-DSA verify: bad public key encoding");
		res = TEE_ERROR_BAD_FORMAT;
		goto out;
	}

	*valid = ossl_ml_dsa_verify(key, 0 /* msg_is_mu */, msg, msg_len,
				    NULL, 0 /* context */,
				    1 /* encode: FIPS 204 pure signature */,
				    sig, sig_len) ? 1 : 0;
	res = TEE_SUCCESS;

out:
	ossl_ml_dsa_key_free(key);

	return res;
}

TEE_Result ta_pqc_ml_dsa_deletekey(const void *key_id, size_t key_id_len)
{
	if (!key_id_len || key_id_len > TA_PQC_KEY_ID_MAX_LEN)
		return TEE_ERROR_BAD_PARAMETERS;

	return ta_pqc_delete_object(key_id, key_id_len);
}
