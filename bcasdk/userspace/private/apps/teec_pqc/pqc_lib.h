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
#include <tee_client_api.h>

/* Must match apps/TA_PQC/include/ta_pqc.h */
#define TA_PQC_UUID { 0xe8d26436, 0xda9f, 0x4aed, \
		      { 0x89, 0x3e, 0x5e, 0xed, 0xb6, 0x25, 0xff, 0x3f} }

#define TA_PQC_ML_KEM_VARIANT_512		0
#define TA_PQC_ML_KEM_VARIANT_768		1
#define TA_PQC_ML_KEM_VARIANT_1024		2

#define TA_PQC_ML_KEM_512_PUBKEY_BYTES		800
#define TA_PQC_ML_KEM_512_CTEXT_BYTES		768
#define TA_PQC_ML_KEM_768_PUBKEY_BYTES		1184
#define TA_PQC_ML_KEM_768_CTEXT_BYTES		1088
#define TA_PQC_ML_KEM_1024_PUBKEY_BYTES	1568
#define TA_PQC_ML_KEM_1024_CTEXT_BYTES		1568
#define TA_PQC_ML_KEM_SHARED_SECRET_BYTES	32

#define TA_PQC_ML_DSA_VARIANT_44		0
#define TA_PQC_ML_DSA_VARIANT_65		1
#define TA_PQC_ML_DSA_VARIANT_87		2

#define TA_PQC_ML_DSA_44_PUBKEY_BYTES		1312
#define TA_PQC_ML_DSA_44_SIG_BYTES		2420
#define TA_PQC_ML_DSA_65_PUBKEY_BYTES		1952
#define TA_PQC_ML_DSA_65_SIG_BYTES		3309
#define TA_PQC_ML_DSA_87_PUBKEY_BYTES		2592
#define TA_PQC_ML_DSA_87_SIG_BYTES		4627
#define TA_PQC_ML_DSA_MSG_MAX_LEN		4096

#define TA_PQC_KEY_ID_MAX_LEN			64
#define TA_PQC_SECRET_ID_LEN			16
#define TA_PQC_KEK_NAME_MAX_LEN		64

#define TA_PQC_CMD_ML_KEM_GENKEY	0
#define TA_PQC_CMD_ML_KEM_ENCAP		1
#define TA_PQC_CMD_ML_KEM_DECAP		2
#define TA_PQC_CMD_ML_KEM_GETKEY	3
#define TA_PQC_CMD_ML_DSA_GENKEY	4
#define TA_PQC_CMD_ML_DSA_SIGN		5
#define TA_PQC_CMD_ML_DSA_VERIFY	6
#define TA_PQC_CMD_ML_KEM_DELETEKEY	7
#define TA_PQC_CMD_ML_DSA_DELETEKEY	8

/*****************************************************************************
*  FUNCTION:   PQC_KemGenKey
*
*  PURPOSE:    Generate an ML-KEM keypair for the given
*              TA_PQC_ML_KEM_VARIANT_*; the private key is persisted
*              inside the TEE under key_id, never returned to the caller.
*
*  PARAMETERS: sess           - [IN]  Pointer to the open session
*              variant        - [IN]  TA_PQC_ML_KEM_VARIANT_*
*              key_id         - [IN]  Caller-chosen name for the new
*                                     keypair, 1..TA_PQC_KEY_ID_MAX_LEN bytes
*              key_id_len     - [IN]  Length of key_id
*              pubkey_out     - [OUT] Buffer to hold the encoded public key
*              pubkey_out_len - [IN/OUT] Buffer capacity in, actual length
*                                        written out
*
*  RETURNS:    TEEC_SUCCESS on success, error code otherwise
*
*****************************************************************************/
TEEC_Result PQC_KemGenKey(TEEC_Session *sess, uint32_t variant,
		       const void *key_id, size_t key_id_len,
		       void *pubkey_out, size_t *pubkey_out_len);

/*****************************************************************************
*  FUNCTION:   PQC_KemEncap
*
*  PURPOSE:    Encapsulate against an ML-KEM public key of the given
*              TA_PQC_ML_KEM_VARIANT_*. The resulting shared secret is
*              persisted inside the TEE; only its opaque id is returned.
*              Retrieve the secret itself with PQC_KemGetKey, which is
*              restricted to TA callers and will therefore fail here.
*
*  PARAMETERS: sess             - [IN]  Pointer to the open session
*              variant          - [IN]  TA_PQC_ML_KEM_VARIANT_*, matching
*                                       pubkey_in
*              pubkey_in        - [IN]  Encoded public key, as returned by
*                                       PQC_KemGenKey
*              pubkey_in_len    - [IN]  Length of pubkey_in
*              ctext_out        - [OUT] Buffer to hold the ciphertext
*              ctext_out_len    - [IN/OUT] Buffer capacity in, actual
*                                          length written out
*              secret_id_out    - [OUT] Buffer to hold the opaque secret id
*              secret_id_out_len- [IN/OUT] Buffer capacity in, actual
*                                          length written out
*
*  RETURNS:    TEEC_SUCCESS on success, error code otherwise
*
*****************************************************************************/
TEEC_Result PQC_KemEncap(TEEC_Session *sess, uint32_t variant,
		      const void *pubkey_in, size_t pubkey_in_len,
		      void *ctext_out, size_t *ctext_out_len,
		      void *secret_id_out, size_t *secret_id_out_len);

/*****************************************************************************
*  FUNCTION:   PQC_KemDecap
*
*  PURPOSE:    Decapsulate a ciphertext using the private key persisted
*              under key_id. As with PQC_KemEncap, the recovered secret is
*              persisted inside the TEE; only its opaque id is returned.
*
*  PARAMETERS: sess             - [IN]  Pointer to the open session
*              key_id           - [IN]  Same key_id passed to PQC_KemGenKey
*              key_id_len       - [IN]  Length of key_id
*              ctext_in         - [IN]  Ciphertext, as returned by PQC_KemEncap
*              ctext_in_len     - [IN]  Length of ctext_in
*              secret_id_out    - [OUT] Buffer to hold the opaque secret id
*              secret_id_out_len- [IN/OUT] Buffer capacity in, actual
*                                          length written out
*
*  RETURNS:    TEEC_SUCCESS on success, error code otherwise
*
*****************************************************************************/
TEEC_Result PQC_KemDecap(TEEC_Session *sess, const void *key_id,
		      size_t key_id_len, const void *ctext_in,
		      size_t ctext_in_len, void *secret_id_out,
		      size_t *secret_id_out_len);

/*****************************************************************************
*  FUNCTION:   PQC_KemGetKey
*
*  PURPOSE:    Retrieve a shared secret previously persisted by PQC_KemEncap
*              or PQC_KemDecap. The secret is never returned in the clear:
*              the TA looks up the named key and uses it to AES-ECB-NOPAD
*              encrypt the secret before returning it. Only whoever holds
*              the matching KEK can recover the plaintext.
*
*  PARAMETERS: sess           - [IN]  Pointer to the open session
*              secret_id      - [IN]  Opaque id, as returned by PQC_KemEncap
*                                     or PQC_KemDecap
*              secret_id_len  - [IN]  Length of secret_id
*              kek_name       - [IN]  Name of the key to encrypt the secret
*                                     under, 1..TA_PQC_KEK_NAME_MAX_LEN bytes
*              kek_name_len   - [IN]  Length of kek_name
*              secret_out     - [OUT] Buffer to hold the encrypted secret
*              secret_out_len - [IN/OUT] Buffer capacity in, actual length
*                                        written out
*
*  RETURNS:    TEEC_SUCCESS on success, error code otherwise
*
*****************************************************************************/
TEEC_Result PQC_KemGetKey(TEEC_Session *sess, const void *secret_id,
		       size_t secret_id_len, const void *kek_name,
		       size_t kek_name_len, void *secret_out,
		       size_t *secret_out_len);

/*****************************************************************************
*  FUNCTION:   PQC_DsaGenKey
*
*  PURPOSE:    Generate an ML-DSA keypair for the given
*              TA_PQC_ML_DSA_VARIANT_*; the private key is persisted
*              inside the TEE under key_id, never returned to the caller.
*
*  PARAMETERS: sess           - [IN]  Pointer to the open session
*              variant        - [IN]  TA_PQC_ML_DSA_VARIANT_*
*              key_id         - [IN]  Caller-chosen name for the new
*                                     keypair, 1..TA_PQC_KEY_ID_MAX_LEN bytes
*              key_id_len     - [IN]  Length of key_id
*              pubkey_out     - [OUT] Buffer to hold the encoded public key
*              pubkey_out_len - [IN/OUT] Buffer capacity in, actual length
*                                        written out
*
*  RETURNS:    TEEC_SUCCESS on success, error code otherwise
*
*****************************************************************************/
TEEC_Result PQC_DsaGenKey(TEEC_Session *sess, uint32_t variant,
			  const void *key_id, size_t key_id_len,
			  void *pubkey_out, size_t *pubkey_out_len);

/*****************************************************************************
*  FUNCTION:   PQC_DsaSign
*
*  PURPOSE:    Sign msg using the private key persisted under key_id. No
*              variant is passed - the TA reads it back from what
*              PQC_DsaGenKey persisted.
*
*  PARAMETERS: sess        - [IN]  Pointer to the open session
*              key_id      - [IN]  Same key_id passed to PQC_DsaGenKey
*              key_id_len  - [IN]  Length of key_id
*              msg         - [IN]  Message to sign
*              msg_len     - [IN]  Length of msg,
*                                  0..TA_PQC_ML_DSA_MSG_MAX_LEN
*              sig_out     - [OUT] Buffer to hold the signature
*              sig_out_len - [IN/OUT] Buffer capacity in, actual length
*                                     written out
*
*  RETURNS:    TEEC_SUCCESS on success, error code otherwise
*
*****************************************************************************/
TEEC_Result PQC_DsaSign(TEEC_Session *sess, const void *key_id,
			size_t key_id_len, const void *msg, size_t msg_len,
			void *sig_out, size_t *sig_out_len);

/*****************************************************************************
*  FUNCTION:   PQC_DsaVerify
*
*  PURPOSE:    Verify sig over msg using the given encoded public key of
*              the given TA_PQC_ML_DSA_VARIANT_*.
*
*  PARAMETERS: sess     - [IN]  Pointer to the open session
*              variant  - [IN]  TA_PQC_ML_DSA_VARIANT_*, matching pubkey
*              pubkey   - [IN]  Encoded public key
*              pubkey_len - [IN] Length of pubkey
*              msg      - [IN]  Message
*              msg_len  - [IN]  Length of msg
*              sig      - [IN]  Signature
*              sig_len  - [IN]  Length of sig
*              valid    - [OUT] 1 if the signature is valid, 0 otherwise
*
*  RETURNS:    TEEC_SUCCESS if the call itself succeeded (check *valid for
*              the actual verify result), error code on malformed input
*
*****************************************************************************/
TEEC_Result PQC_DsaVerify(TEEC_Session *sess, uint32_t variant,
			  const void *pubkey, size_t pubkey_len,
			  const void *msg, size_t msg_len,
			  const void *sig, size_t sig_len,
			  uint32_t *valid);

/*****************************************************************************
*  FUNCTION:   PQC_KemDeleteKey
*
*  PURPOSE:    Delete a persisted object - despite the name, not limited to
*              keypairs. key_id and ML-KEM's secret_id (from PQC_KemEncap/
*              PQC_KemDecap) live in the same flat namespace, and this
*              deletes whatever is stored under the id it's given, so it
*              works equally well to delete a secret_id
*              (TA_PQC_SECRET_ID_LEN <= TA_PQC_KEY_ID_MAX_LEN). Identical
*              behavior to PQC_DsaDeleteKey.
*
*  PARAMETERS: sess       - [IN]  Pointer to the open session
*              key_id     - [IN]  A key_id (as passed to PQC_KemGenKey/
*                                 PQC_DsaGenKey) or a secret_id (as
*                                 returned by PQC_KemEncap/PQC_KemDecap)
*              key_id_len - [IN]  Length of key_id
*
*  RETURNS:    TEEC_SUCCESS on success, error code otherwise
*
*****************************************************************************/
TEEC_Result PQC_KemDeleteKey(TEEC_Session *sess, const void *key_id,
			     size_t key_id_len);

/*****************************************************************************
*  FUNCTION:   PQC_DsaDeleteKey
*
*  PURPOSE:    Delete a persisted object. Identical behavior to
*              PQC_KemDeleteKey - see there for the shared namespace note
*              (also covers ML-KEM's secret_ids, not just key_ids).
*
*  PARAMETERS: sess       - [IN]  Pointer to the open session
*              key_id     - [IN]  A key_id (as passed to PQC_KemGenKey/
*                                 PQC_DsaGenKey) or a secret_id (as
*                                 returned by PQC_KemEncap/PQC_KemDecap)
*              key_id_len - [IN]  Length of key_id
*
*  RETURNS:    TEEC_SUCCESS on success, error code otherwise
*
*****************************************************************************/
TEEC_Result PQC_DsaDeleteKey(TEEC_Session *sess, const void *key_id,
			     size_t key_id_len);
