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

#include <crypto/ml_kem.h>
#include <openssl/obj_mac.h>

#include "ta_pqc.h"
#include "ta_pqc_ml_kem.h"
#include "ta_pqc_storage.h"

/* Platform-provided: looks up a provisioned key by name. */
TEE_Result utee_get_sec_key(const char *name, void *key, size_t *len);

/*
 * Persisted private key objects are stored as:
 *   [1 byte: TA_PQC_ML_KEM_VARIANT_*][encoded private key, vinfo->prvkey_bytes]
 * so DECAP can recover the variant a key was generated with without the
 * caller needing to supply it again.
 */
#define VARIANT_TAG_LEN 1

static int variant_to_evp_type(uint32_t variant, int *evp_type)
{
	switch (variant) {
	case TA_PQC_ML_KEM_VARIANT_512:
		*evp_type = EVP_PKEY_ML_KEM_512;
		return 1;
	case TA_PQC_ML_KEM_VARIANT_768:
		*evp_type = EVP_PKEY_ML_KEM_768;
		return 1;
	case TA_PQC_ML_KEM_VARIANT_1024:
		*evp_type = EVP_PKEY_ML_KEM_1024;
		return 1;
	default:
		return 0;
	}
}

static const ML_KEM_VINFO *get_vinfo(int evp_type, uint32_t variant)
{
	const ML_KEM_VINFO *vinfo = ossl_ml_kem_get_vinfo(evp_type);
	size_t expect_pub;
	size_t expect_ct;

	switch (variant) {
	case TA_PQC_ML_KEM_VARIANT_512:
		expect_pub = TA_PQC_ML_KEM_512_PUBKEY_BYTES;
		expect_ct = TA_PQC_ML_KEM_512_CTEXT_BYTES;
		break;
	case TA_PQC_ML_KEM_VARIANT_768:
		expect_pub = TA_PQC_ML_KEM_768_PUBKEY_BYTES;
		expect_ct = TA_PQC_ML_KEM_768_CTEXT_BYTES;
		break;
	case TA_PQC_ML_KEM_VARIANT_1024:
		expect_pub = TA_PQC_ML_KEM_1024_PUBKEY_BYTES;
		expect_ct = TA_PQC_ML_KEM_1024_CTEXT_BYTES;
		break;
	default:
		return NULL;
	}

	/*
	 * These are fixed FIPS 203 constants; the shared header hardcodes
	 * them for the client's benefit. Cross-check against the linked
	 * openssl's own idea of them so a future mismatch fails loudly
	 * instead of silently corrupting buffers.
	 */
	if (!vinfo ||
	    vinfo->pubkey_bytes != expect_pub ||
	    vinfo->ctext_bytes != expect_ct) {
		EMSG("ML-KEM vinfo mismatch against ta_pqc.h constants for variant %"PRIu32,
		     variant);
		return NULL;
	}

	return vinfo;
}

/*
 * Fill id[TA_PQC_SECRET_ID_LEN] with a random value not already in use as
 * a persistent object id in TEE_STORAGE_PRIVATE.
 */
static void gen_unique_secret_id(uint8_t id[TA_PQC_SECRET_ID_LEN])
{
	do {
		TEE_GenerateRandom(id, TA_PQC_SECRET_ID_LEN);
	} while (ta_pqc_object_exists(id, TA_PQC_SECRET_ID_LEN) == TEE_SUCCESS);
}

TEE_Result ta_pqc_ml_kem_genkey(uint32_t variant, const void *key_id,
				size_t key_id_len, void *pubkey_out,
				size_t *pubkey_out_len)
{
	int evp_type;
	const ML_KEM_VINFO *vinfo;
	ML_KEM_KEY *key = NULL;
	uint8_t *prvbuf = NULL;
	TEE_ObjectHandle obj = TEE_HANDLE_NULL;
	TEE_Result res = TEE_ERROR_GENERIC;
	/*
	 * TEE_*PersistentObject()'s objectID argument must point into
	 * TA-private memory - key_id here is the raw invocation parameter
	 * buffer (shared, non-secure memory), which core's
	 * vm_check_access_rights() rejects with TEE_ERROR_ACCESS_DENIED.
	 * libutee's TEE_OpenPersistentObject()/TEE_CreatePersistentObject()
	 * wrappers panic on any result outside a small allow-list that does
	 * not include ACCESS_DENIED, so this must be copied to a TA-owned
	 * buffer first, not passed through directly.
	 */
	uint8_t local_key_id[TA_PQC_KEY_ID_MAX_LEN];

	if (!variant_to_evp_type(variant, &evp_type))
		return TEE_ERROR_BAD_PARAMETERS;

	vinfo = get_vinfo(evp_type, variant);
	if (!vinfo)
		return TEE_ERROR_GENERIC;

	if (!key_id_len || key_id_len > TA_PQC_KEY_ID_MAX_LEN)
		return TEE_ERROR_BAD_PARAMETERS;

	if (*pubkey_out_len < vinfo->pubkey_bytes)
		return TEE_ERROR_SHORT_BUFFER;

	TEE_MemMove(local_key_id, key_id, key_id_len);

	if (ta_pqc_object_exists(local_key_id, key_id_len) == TEE_SUCCESS) {
		EMSG("PQC genkey: key ID already in use");
		return TEE_ERROR_BAD_STATE;
	}

	key = ossl_ml_kem_key_new(NULL, NULL, evp_type);
	if (!key)
		return TEE_ERROR_OUT_OF_MEMORY;

	prvbuf = TEE_Malloc(VARIANT_TAG_LEN + vinfo->prvkey_bytes,
			   TEE_MALLOC_FILL_ZERO);
	if (!prvbuf) {
		res = TEE_ERROR_OUT_OF_MEMORY;
		goto out;
	}
	prvbuf[0] = (uint8_t)variant;

	if (!ossl_ml_kem_genkey(pubkey_out, vinfo->pubkey_bytes, key)) {
		EMSG("PQC genkey: ossl_ml_kem_genkey failed");
		res = TEE_ERROR_GENERIC;
		goto out;
	}

	if (!ossl_ml_kem_encode_private_key(prvbuf + VARIANT_TAG_LEN,
					    vinfo->prvkey_bytes, key)) {
		EMSG("PQC genkey: encode_private_key failed");
		res = TEE_ERROR_GENERIC;
		goto out;
	}

	res = TEE_CreatePersistentObject(TEE_STORAGE_PRIVATE, local_key_id,
					 key_id_len,
					 TEE_DATA_FLAG_ACCESS_READ |
					 TEE_DATA_FLAG_ACCESS_WRITE |
					 TEE_DATA_FLAG_ACCESS_WRITE_META,
					 TEE_HANDLE_NULL, prvbuf,
					 VARIANT_TAG_LEN + vinfo->prvkey_bytes,
					 &obj);
	if (res != TEE_SUCCESS) {
		EMSG("PQC genkey: failed to persist private key: %#"PRIx32,
		     res);
		goto out;
	}

	TEE_CloseObject(obj);
	*pubkey_out_len = vinfo->pubkey_bytes;
	res = TEE_SUCCESS;

out:
	if (prvbuf) {
		TEE_MemFill(prvbuf, 0, VARIANT_TAG_LEN + vinfo->prvkey_bytes);
		TEE_Free(prvbuf);
	}
	ossl_ml_kem_key_free(key);

	return res;
}

TEE_Result ta_pqc_ml_kem_encap(uint32_t variant, const void *pubkey_in,
			       size_t pubkey_in_len, void *ctext_out,
			       size_t *ctext_out_len, void *secret_id_out,
			       size_t *secret_id_out_len)
{
	int evp_type;
	const ML_KEM_VINFO *vinfo;
	ML_KEM_KEY *key = NULL;
	TEE_ObjectHandle obj = TEE_HANDLE_NULL;
	uint8_t secret[TA_PQC_ML_KEM_SHARED_SECRET_BYTES];
	uint8_t secret_id[TA_PQC_SECRET_ID_LEN];
	TEE_Result res = TEE_ERROR_GENERIC;

	if (!variant_to_evp_type(variant, &evp_type))
		return TEE_ERROR_BAD_PARAMETERS;

	vinfo = get_vinfo(evp_type, variant);
	if (!vinfo)
		return TEE_ERROR_GENERIC;

	if (pubkey_in_len != vinfo->pubkey_bytes)
		return TEE_ERROR_BAD_PARAMETERS;

	if (*ctext_out_len < vinfo->ctext_bytes ||
	    *secret_id_out_len < TA_PQC_SECRET_ID_LEN)
		return TEE_ERROR_SHORT_BUFFER;

	key = ossl_ml_kem_key_new(NULL, NULL, evp_type);
	if (!key)
		return TEE_ERROR_OUT_OF_MEMORY;

	if (!ossl_ml_kem_parse_public_key(pubkey_in, pubkey_in_len, key)) {
		EMSG("PQC encap: bad public key encoding");
		res = TEE_ERROR_BAD_FORMAT;
		goto out;
	}

	if (!ossl_ml_kem_encap_rand(ctext_out, vinfo->ctext_bytes,
				   secret, sizeof(secret), key)) {
		EMSG("PQC encap: ossl_ml_kem_encap_rand failed");
		res = TEE_ERROR_GENERIC;
		goto out;
	}

	/*
	 * The secret stays inside the TEE: persist it and hand back only an
	 * opaque id. TA_PQC_CMD_ML_KEM_GETKEY is the only way to read it
	 * back out, and it is restricted to TA callers.
	 */
	gen_unique_secret_id(secret_id);

	res = TEE_CreatePersistentObject(TEE_STORAGE_PRIVATE, secret_id,
					 sizeof(secret_id),
					 TEE_DATA_FLAG_ACCESS_READ |
					 TEE_DATA_FLAG_ACCESS_WRITE |
					 TEE_DATA_FLAG_ACCESS_WRITE_META,
					 TEE_HANDLE_NULL, secret,
					 sizeof(secret), &obj);
	if (res != TEE_SUCCESS) {
		EMSG("PQC encap: failed to persist shared secret: %#"PRIx32,
		     res);
		goto out;
	}

	TEE_CloseObject(obj);
	TEE_MemMove(secret_id_out, secret_id, sizeof(secret_id));
	*ctext_out_len = vinfo->ctext_bytes;
	*secret_id_out_len = sizeof(secret_id);
	res = TEE_SUCCESS;

out:
	TEE_MemFill(secret, 0, sizeof(secret));
	ossl_ml_kem_key_free(key);

	return res;
}

TEE_Result ta_pqc_ml_kem_getkey(const void *secret_id, size_t secret_id_len,
				const void *kek_name, size_t kek_name_len,
				void *secret_out, size_t *secret_out_len)
{
	TEE_ObjectHandle obj = TEE_HANDLE_NULL;
	TEE_ObjectHandle kek_obj = TEE_HANDLE_NULL;
	TEE_OperationHandle op = TEE_HANDLE_NULL;
	TEE_Attribute attr = { };
	uint8_t secret[TA_PQC_ML_KEM_SHARED_SECRET_BYTES];
	uint8_t kek[32];
	size_t kek_len = sizeof(kek);
	size_t read_len = 0;
	size_t out_len = 0;
	size_t fin_len = 0;
	TEE_Result res = TEE_ERROR_GENERIC;
	/* See comment in ta_pqc_ml_kem_genkey(): objectID must be TA-owned. */
	uint8_t local_secret_id[TA_PQC_SECRET_ID_LEN];
	char local_kek_name[TA_PQC_KEK_NAME_MAX_LEN + 1];

	if (secret_id_len != TA_PQC_SECRET_ID_LEN)
		return TEE_ERROR_BAD_PARAMETERS;

	if (!kek_name_len || kek_name_len > TA_PQC_KEK_NAME_MAX_LEN)
		return TEE_ERROR_BAD_PARAMETERS;

	if (*secret_out_len < TA_PQC_ML_KEM_SHARED_SECRET_BYTES)
		return TEE_ERROR_SHORT_BUFFER;

	TEE_MemMove(local_secret_id, secret_id, secret_id_len);
	TEE_MemMove(local_kek_name, kek_name, kek_name_len);
	local_kek_name[kek_name_len] = '\0';

	res = TEE_OpenPersistentObject(TEE_STORAGE_PRIVATE, local_secret_id,
				       secret_id_len,
				       TEE_DATA_FLAG_ACCESS_READ, &obj);
	if (res != TEE_SUCCESS)
		return TEE_ERROR_ITEM_NOT_FOUND;

	res = TEE_ReadObjectData(obj, secret, sizeof(secret), &read_len);
	if (res != TEE_SUCCESS || read_len != sizeof(secret)) {
		EMSG("PQC getkey: failed to read persisted secret");
		res = TEE_ERROR_CORRUPT_OBJECT;
		goto out;
	}

	res = utee_get_sec_key(local_kek_name, kek, &kek_len);
	if (res != TEE_SUCCESS) {
		EMSG("PQC getkey: failed to retrieve KEK \"%s\": %#"PRIx32,
		     local_kek_name, res);
		goto out;
	}

	if (kek_len != 16 && kek_len != 32) {
		EMSG("PQC getkey: invalid KEK length %zu (expected 16 or 32)",
		     kek_len);
		res = TEE_ERROR_BAD_FORMAT;
		goto out;
	}

	res = TEE_AllocateTransientObject(TEE_TYPE_AES, kek_len * 8, &kek_obj);
	if (res != TEE_SUCCESS) {
		EMSG("PQC getkey: failed to allocate KEK object: %#"PRIx32,
		     res);
		goto out;
	}

	TEE_InitRefAttribute(&attr, TEE_ATTR_SECRET_VALUE, kek, kek_len);
	res = TEE_PopulateTransientObject(kek_obj, &attr, 1);
	if (res != TEE_SUCCESS) {
		EMSG("PQC getkey: failed to populate KEK object: %#"PRIx32,
		     res);
		goto out;
	}

	res = TEE_AllocateOperation(&op, TEE_ALG_AES_ECB_NOPAD,
				    TEE_MODE_ENCRYPT, kek_len * 8);
	if (res != TEE_SUCCESS) {
		EMSG("PQC getkey: failed to allocate cipher operation: %#"PRIx32,
		     res);
		goto out;
	}

	res = TEE_SetOperationKey(op, kek_obj);
	if (res != TEE_SUCCESS) {
		EMSG("PQC getkey: failed to set operation key: %#"PRIx32,
		     res);
		goto out;
	}

	/*
	 * TA_PQC_ML_KEM_SHARED_SECRET_BYTES (32) is two whole AES blocks, so
	 * ECB-NOPAD needs no padding and the ciphertext is exactly the same
	 * size as the secret.
	 */
	TEE_CipherInit(op, NULL, 0);
	out_len = *secret_out_len;
	res = TEE_CipherUpdate(op, secret, sizeof(secret), secret_out,
			       &out_len);
	if (res != TEE_SUCCESS) {
		EMSG("PQC getkey: failed to encrypt secret: %#"PRIx32, res);
		goto out;
	}

	fin_len = *secret_out_len - out_len;
	res = TEE_CipherDoFinal(op, NULL, 0, (uint8_t *)secret_out + out_len,
				&fin_len);
	if (res != TEE_SUCCESS) {
		EMSG("PQC getkey: failed to finalize encryption: %#"PRIx32,
		     res);
		goto out;
	}

	*secret_out_len = out_len + fin_len;
	res = TEE_SUCCESS;

out:
	TEE_MemFill(secret, 0, sizeof(secret));
	TEE_MemFill(kek, 0, sizeof(kek));
	if (op != TEE_HANDLE_NULL)
		TEE_FreeOperation(op);
	if (kek_obj != TEE_HANDLE_NULL)
		TEE_FreeTransientObject(kek_obj);
	TEE_CloseObject(obj);

	return res;
}

TEE_Result ta_pqc_ml_kem_decap(const void *key_id, size_t key_id_len,
			       const void *ctext_in, size_t ctext_in_len,
			       void *secret_id_out, size_t *secret_id_out_len)
{
	int evp_type;
	const ML_KEM_VINFO *vinfo = NULL;
	ML_KEM_KEY *key = NULL;
	TEE_ObjectHandle obj = TEE_HANDLE_NULL;
	TEE_ObjectHandle secret_obj = TEE_HANDLE_NULL;
	uint8_t *prvbuf = NULL;
	uint8_t variant_tag = 0;
	uint8_t secret[TA_PQC_ML_KEM_SHARED_SECRET_BYTES];
	uint8_t secret_id[TA_PQC_SECRET_ID_LEN];
	/* See comment in ta_pqc_ml_kem_genkey(): objectID must be TA-owned. */
	uint8_t local_key_id[TA_PQC_KEY_ID_MAX_LEN];
	size_t read_len = 0;
	TEE_Result res = TEE_ERROR_GENERIC;

	if (!key_id_len || key_id_len > TA_PQC_KEY_ID_MAX_LEN)
		return TEE_ERROR_BAD_PARAMETERS;

	if (*secret_id_out_len < TA_PQC_SECRET_ID_LEN)
		return TEE_ERROR_SHORT_BUFFER;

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
		EMSG("PQC decap: failed to read persisted key's variant tag");
		res = TEE_ERROR_CORRUPT_OBJECT;
		goto out;
	}

	vinfo = get_vinfo(evp_type, variant_tag);
	if (!vinfo) {
		res = TEE_ERROR_GENERIC;
		goto out;
	}

	if (ctext_in_len != vinfo->ctext_bytes) {
		res = TEE_ERROR_BAD_PARAMETERS;
		goto out;
	}

	prvbuf = TEE_Malloc(vinfo->prvkey_bytes, TEE_MALLOC_FILL_ZERO);
	if (!prvbuf) {
		res = TEE_ERROR_OUT_OF_MEMORY;
		goto out;
	}

	res = TEE_ReadObjectData(obj, prvbuf, vinfo->prvkey_bytes, &read_len);
	if (res != TEE_SUCCESS || read_len != vinfo->prvkey_bytes) {
		EMSG("PQC decap: failed to read persisted private key");
		res = TEE_ERROR_CORRUPT_OBJECT;
		goto out;
	}

	key = ossl_ml_kem_key_new(NULL, NULL, evp_type);
	if (!key) {
		res = TEE_ERROR_OUT_OF_MEMORY;
		goto out;
	}

	if (!ossl_ml_kem_parse_private_key(prvbuf, vinfo->prvkey_bytes,
					   key)) {
		EMSG("PQC decap: corrupt persisted private key");
		res = TEE_ERROR_CORRUPT_OBJECT;
		goto out;
	}

	if (!ossl_ml_kem_decap(secret, sizeof(secret),
			      ctext_in, ctext_in_len, key)) {
		EMSG("PQC decap: ossl_ml_kem_decap failed");
		res = TEE_ERROR_GENERIC;
		goto out;
	}

	/*
	 * As in ta_pqc_ml_kem_encap(): the secret stays inside the TEE,
	 * persisted under a fresh id that is all the caller gets back.
	 */
	gen_unique_secret_id(secret_id);

	res = TEE_CreatePersistentObject(TEE_STORAGE_PRIVATE, secret_id,
					 sizeof(secret_id),
					 TEE_DATA_FLAG_ACCESS_READ |
					 TEE_DATA_FLAG_ACCESS_WRITE |
					 TEE_DATA_FLAG_ACCESS_WRITE_META,
					 TEE_HANDLE_NULL, secret,
					 sizeof(secret), &secret_obj);
	if (res != TEE_SUCCESS) {
		EMSG("PQC decap: failed to persist shared secret: %#"PRIx32,
		     res);
		goto out;
	}

	TEE_CloseObject(secret_obj);
	TEE_MemMove(secret_id_out, secret_id, sizeof(secret_id));
	*secret_id_out_len = sizeof(secret_id);
	res = TEE_SUCCESS;

out:
	TEE_MemFill(secret, 0, sizeof(secret));
	if (prvbuf) {
		TEE_MemFill(prvbuf, 0, vinfo->prvkey_bytes);
		TEE_Free(prvbuf);
	}
	ossl_ml_kem_key_free(key);
	if (obj != TEE_HANDLE_NULL)
		TEE_CloseObject(obj);

	return res;
}

TEE_Result ta_pqc_ml_kem_deletekey(const void *key_id, size_t key_id_len)
{
	if (!key_id_len || key_id_len > TA_PQC_KEY_ID_MAX_LEN)
		return TEE_ERROR_BAD_PARAMETERS;

	return ta_pqc_delete_object(key_id, key_id_len);
}
