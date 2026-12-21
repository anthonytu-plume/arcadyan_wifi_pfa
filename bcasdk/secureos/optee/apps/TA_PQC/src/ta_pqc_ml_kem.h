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
#ifndef TA_PQC_ML_KEM_H
#define TA_PQC_ML_KEM_H

#include <tee_internal_api.h>

/*
 * Generate an ML-KEM keypair for the given TA_PQC_ML_KEM_VARIANT_*,
 * persist the private key (tagged with variant) under key_id in secure
 * storage, and return the encoded public key.
 *
 * *pubkey_out_len is the caller's buffer capacity on entry; on success it
 * is set to the number of bytes actually written.
 */
TEE_Result ta_pqc_ml_kem_genkey(uint32_t variant, const void *key_id,
				size_t key_id_len, void *pubkey_out,
				size_t *pubkey_out_len);

/*
 * Encapsulate against an encoded public key of the given
 * TA_PQC_ML_KEM_VARIANT_*. The resulting shared secret is persisted
 * internally, never copied out; only its opaque id is returned via
 * secret_id_out (fixed TA_PQC_SECRET_ID_LEN bytes). *ctext_out_len and
 * *secret_id_out_len are buffer capacities on entry, actual lengths on
 * success.
 */
TEE_Result ta_pqc_ml_kem_encap(uint32_t variant, const void *pubkey_in,
			       size_t pubkey_in_len, void *ctext_out,
			       size_t *ctext_out_len, void *secret_id_out,
			       size_t *secret_id_out_len);

/*
 * Decapsulate a ciphertext using the private key persisted under key_id.
 * No variant parameter is needed - it is read back from what
 * ta_pqc_ml_kem_genkey() persisted alongside the private key. As with
 * ta_pqc_ml_kem_encap(), the recovered secret is persisted internally and
 * only its opaque id (fixed TA_PQC_SECRET_ID_LEN bytes) is returned via
 * secret_id_out. *secret_id_out_len is a buffer capacity on entry, actual
 * length on success.
 */
TEE_Result ta_pqc_ml_kem_decap(const void *key_id, size_t key_id_len,
			       const void *ctext_in, size_t ctext_in_len,
			       void *secret_id_out, size_t *secret_id_out_len);

/*
 * Retrieve a shared secret previously persisted by ta_pqc_ml_kem_encap() or
 * ta_pqc_ml_kem_decap(), encrypted under the platform key named by
 * kek_name so the plaintext secret never leaves the TA.
 * *secret_out_len is a buffer capacity on entry, actual length on success.
 */
TEE_Result ta_pqc_ml_kem_getkey(const void *secret_id, size_t secret_id_len,
				const void *kek_name, size_t kek_name_len,
				void *secret_out, size_t *secret_out_len);

/*
 * Deletes the persisted object under key_id. Despite the name, key_id need
 * not be a keypair id - it's just an object id in the flat
 * TEE_STORAGE_PRIVATE namespace shared by ML-KEM/ML-DSA key_ids and
 * ML-KEM's secret_ids (from encap()/decap()) alike, so this also works to
 * delete a secret_id (TA_PQC_SECRET_ID_LEN <= TA_PQC_KEY_ID_MAX_LEN, so the
 * length check below never rejects one). Shares its implementation with
 * ta_pqc_ml_dsa_deletekey() - see there.
 */
TEE_Result ta_pqc_ml_kem_deletekey(const void *key_id, size_t key_id_len);

#endif /* TA_PQC_ML_KEM_H */
