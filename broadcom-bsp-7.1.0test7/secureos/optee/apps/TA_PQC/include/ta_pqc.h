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
#ifndef TA_PQC_H
#define TA_PQC_H

/* Generated with uuidgen */
#define TA_PQC_UUID { 0xe8d26436, 0xda9f, 0x4aed, \
		      { 0x89, 0x3e, 0x5e, 0xed, 0xb6, 0x25, 0xff, 0x3f} }

/*
 * ML-KEM (FIPS 203) variant selector, for the "variant" param of GENKEY and
 * ENCAP. DECAP and GETKEY need no variant input: DECAP reads it back from
 * what GENKEY persisted alongside the private key, and GETKEY's shared
 * secret is always 32 bytes regardless of variant.
 */
#define TA_PQC_ML_KEM_VARIANT_512		0
#define TA_PQC_ML_KEM_VARIANT_768		1
#define TA_PQC_ML_KEM_VARIANT_1024		2

/*
 * ML-KEM (FIPS 203) fixed sizes per variant, in bytes. These are constants
 * of the algorithm, not something negotiated at runtime, so the client can
 * size its buffers ahead of any call, based on which variant it is about
 * to request. The TA cross-checks them against ossl_ml_kem_get_vinfo() at
 * runtime before using them. The shared secret size does not vary by
 * variant.
 */
#define TA_PQC_ML_KEM_512_PUBKEY_BYTES		800
#define TA_PQC_ML_KEM_512_CTEXT_BYTES		768
#define TA_PQC_ML_KEM_768_PUBKEY_BYTES		1184
#define TA_PQC_ML_KEM_768_CTEXT_BYTES		1088
#define TA_PQC_ML_KEM_1024_PUBKEY_BYTES	1568
#define TA_PQC_ML_KEM_1024_CTEXT_BYTES		1568
#define TA_PQC_ML_KEM_SHARED_SECRET_BYTES	32

/*
 * ML-DSA (FIPS 204) variant selector, for the "variant" param of GENKEY and
 * VERIFY. SIGN needs no variant input: it reads it back from what GENKEY
 * persisted alongside the private key.
 */
#define TA_PQC_ML_DSA_VARIANT_44		0
#define TA_PQC_ML_DSA_VARIANT_65		1
#define TA_PQC_ML_DSA_VARIANT_87		2

/*
 * ML-DSA (FIPS 204) fixed sizes per variant, in bytes. Like the ML-KEM
 * sizes above, these are algorithm constants; the TA cross-checks them
 * against ossl_ml_dsa_params_get() at runtime. Private key sizes are not
 * listed here since they never need to leave the TA - internal code reads
 * them straight off ML_DSA_PARAMS.
 */
#define TA_PQC_ML_DSA_44_PUBKEY_BYTES		1312
#define TA_PQC_ML_DSA_44_SIG_BYTES		2420
#define TA_PQC_ML_DSA_65_PUBKEY_BYTES		1952
#define TA_PQC_ML_DSA_65_SIG_BYTES		3309
#define TA_PQC_ML_DSA_87_PUBKEY_BYTES		2592
#define TA_PQC_ML_DSA_87_SIG_BYTES		4627

/*
 * Cap on the message size TA_PQC_CMD_ML_DSA_SIGN/VERIFY will process in one
 * call. ossl_ml_dsa_sign()/verify() themselves handle arbitrary-length
 * messages, but the TA's heap (TA_DATA_SIZE) is small, so an unbounded
 * caller-supplied length is a resource-exhaustion risk worth capping.
 */
#define TA_PQC_ML_DSA_MSG_MAX_LEN		4096

/* Caller-chosen name identifying a persisted keypair; arbitrary bytes. */
#define TA_PQC_KEY_ID_MAX_LEN			64

/* TA-generated opaque id identifying a persisted shared secret. */
#define TA_PQC_SECRET_ID_LEN			16

/*
 * Caller-chosen name identifying a platform-provisioned key, used by
 * GETKEY as the wrapping key (KEK) for the shared secret it returns.
 * Arbitrary bytes, NUL-terminated by the TA before use.
 */
#define TA_PQC_KEK_NAME_MAX_LEN		64

/*
 * TA_PQC_CMD_ML_KEM_GENKEY - generate an ML-KEM keypair and persist it
 *
 * param[0] (memref in)  key ID: caller-chosen name for the new keypair,
 *                        1..TA_PQC_KEY_ID_MAX_LEN bytes. Fails if a key
 *                        with this ID already exists.
 * param[1] (memref out) encoded public key. Buffer must be at least as
 *                        large as the requested variant's *_PUBKEY_BYTES;
 *                        actual size is written back.
 * param[2] (value in)   a: TA_PQC_ML_KEM_VARIANT_*. The private key is
 *                        tagged with this variant when persisted, so
 *                        DECAP can recover it automatically.
 */
#define TA_PQC_CMD_ML_KEM_GENKEY	0

/*
 * TA_PQC_CMD_ML_KEM_ENCAP - encapsulate against a public key
 *
 * The shared secret never leaves the TEE in the clear: it is persisted
 * internally and only its opaque id is returned. Retrieve it (encrypted)
 * with TA_PQC_CMD_ML_KEM_GETKEY.
 *
 * Unlike GENKEY/DECAP, ENCAP has no persisted state to read a variant
 * back from - the public key is supplied directly by the caller - so it
 * must be told the variant explicitly.
 *
 * param[0] (memref in)  encoded public key (as returned by GENKEY), sized
 *                        per the requested variant's *_PUBKEY_BYTES.
 * param[1] (memref out) ciphertext. Buffer must be at least as large as
 *                        the requested variant's *_CTEXT_BYTES; actual
 *                        size is written back.
 * param[2] (memref out) secret id, TA_PQC_SECRET_ID_LEN bytes.
 * param[3] (value in)   a: TA_PQC_ML_KEM_VARIANT_*, matching the supplied
 *                        public key.
 */
#define TA_PQC_CMD_ML_KEM_ENCAP		1

/*
 * TA_PQC_CMD_ML_KEM_DECAP - decapsulate with a persisted private key
 *
 * Like ENCAP, the recovered shared secret never leaves the TEE in the
 * clear: it is persisted internally and only its opaque id is returned.
 * Retrieve it (encrypted) with TA_PQC_CMD_ML_KEM_GETKEY. No variant param
 * needed - the TA reads it back from what GENKEY persisted under key_id.
 *
 * param[0] (memref in)  key ID, as passed to GENKEY.
 * param[1] (memref in)  ciphertext, sized per the variant key_id was
 *                        generated with.
 * param[2] (memref out) secret id, TA_PQC_SECRET_ID_LEN bytes.
 */
#define TA_PQC_CMD_ML_KEM_DECAP		2

/*
 * TA_PQC_CMD_ML_KEM_GETKEY - retrieve a shared secret persisted by ENCAP
 * or DECAP
 *
 * Callable by any caller, TA or normal-world client alike - the secret is
 * never returned in the clear. The TA looks up the named platform key and
 * uses it as an AES-ECB-NOPAD key to encrypt the secret before it leaves
 * the TA; only the recipient of the matching KEK can recover the
 * plaintext. TA_PQC_ML_KEM_SHARED_SECRET_BYTES (32) is a whole number of
 * AES blocks, so the ciphertext is the same size as the secret.
 *
 * param[0] (memref in)  secret id, as returned by ENCAP or DECAP,
 *                        TA_PQC_SECRET_ID_LEN bytes.
 * param[1] (memref in)  KEK name, 1..TA_PQC_KEK_NAME_MAX_LEN bytes,
 *                        identifying a platform-provisioned 128 or
 *                        256-bit key.
 * param[2] (memref out) shared secret, encrypted under the named KEK,
 *                        TA_PQC_ML_KEM_SHARED_SECRET_BYTES bytes.
 */
#define TA_PQC_CMD_ML_KEM_GETKEY	3

/*
 * TA_PQC_CMD_ML_DSA_GENKEY - generate an ML-DSA keypair and persist it
 *
 * Same philosophy as ML-KEM GENKEY: the private key never leaves the TA.
 * It is persisted under key_id, tagged with the requested variant so SIGN
 * can recover it automatically; only key_id (which the caller chose) and
 * the public key are returned.
 *
 * Note: key_id is a flat namespace shared with ML-KEM GENKEY's persisted
 * keys - reusing the same key_id string for both an ML-KEM and an ML-DSA
 * key (or across two different variants) will collide (the second GENKEY
 * call fails with TEE_ERROR_BAD_STATE).
 *
 * param[0] (memref in)  key ID: caller-chosen name for the new keypair,
 *                        1..TA_PQC_KEY_ID_MAX_LEN bytes. Fails if a key
 *                        with this ID already exists.
 * param[1] (memref out) encoded public key. Buffer must be at least as
 *                        large as the requested variant's *_PUBKEY_BYTES;
 *                        actual size is written back.
 * param[2] (value in)   a: TA_PQC_ML_DSA_VARIANT_*.
 */
#define TA_PQC_CMD_ML_DSA_GENKEY	4

/*
 * TA_PQC_CMD_ML_DSA_SIGN - sign a message with a persisted private key
 *
 * No variant param needed - the TA reads it back from what GENKEY
 * persisted under key_id.
 *
 * param[0] (memref in)  key ID, as passed to ML_DSA_GENKEY.
 * param[1] (memref in)  message to sign, 0..TA_PQC_ML_DSA_MSG_MAX_LEN
 *                        bytes.
 * param[2] (memref out) signature. Buffer must be at least as large as
 *                        the variant key_id was generated with; actual
 *                        size is written back.
 */
#define TA_PQC_CMD_ML_DSA_SIGN		5

/*
 * TA_PQC_CMD_ML_DSA_VERIFY - verify a message/signature against a public
 * key
 *
 * Takes the encoded public key directly (as returned by GENKEY) rather
 * than a key ID - unlike SIGN, this needs no access to anything persisted
 * in the TA, so any caller holding a public key can verify with it. Since
 * there is no persisted state to read a variant back from, the caller
 * must supply it explicitly, matching the given public key.
 *
 * param[0] (memref in)     encoded public key, sized per the given
 *                           variant's *_PUBKEY_BYTES.
 * param[1] (memref in)     message, 0..TA_PQC_ML_DSA_MSG_MAX_LEN bytes.
 * param[2] (memref in)     signature, sized per the given variant's
 *                           *_SIG_BYTES.
 * param[3] (value in/out)  a (in): TA_PQC_ML_DSA_VARIANT_*, matching the
 *                           supplied public key/signature.
 *                           b (out): 1 if the signature is valid, 0
 *                           otherwise. TEE_SUCCESS is returned either
 *                           way; only malformed input (bad sizes, bad
 *                           variant, corrupt public key encoding) yields
 *                           an error TEE_Result.
 */
#define TA_PQC_CMD_ML_DSA_VERIFY	6

/*
 * TA_PQC_CMD_ML_KEM_DELETEKEY - delete a persisted object (keypair OR secret)
 *
 * Despite the name, this is not limited to deleting keys: GENKEY key_ids and
 * ENCAP/DECAP secret_ids all live in the same flat TEE_STORAGE_PRIVATE
 * namespace under the hood, and this command just deletes whatever object
 * is stored under the id it's given - a key_id (up to
 * TA_PQC_KEY_ID_MAX_LEN bytes) or a secret_id (TA_PQC_SECRET_ID_LEN bytes)
 * both work, since the latter is well within the former's length limit.
 * Also shares its implementation with TA_PQC_CMD_ML_DSA_DELETEKEY (same
 * namespace); provided as two commands only for API symmetry with the rest
 * of the per-algorithm command set.
 *
 * param[0] (memref in)  object id: a key_id (as passed to GENKEY) or a
 *                        secret_id (as returned by ENCAP/DECAP).
 */
#define TA_PQC_CMD_ML_KEM_DELETEKEY	7

/*
 * TA_PQC_CMD_ML_DSA_DELETEKEY - delete a persisted object (keypair OR secret)
 *
 * See TA_PQC_CMD_ML_KEM_DELETEKEY - identical behavior, same shared
 * namespace covering both algorithms' key_ids and ML-KEM's secret_ids.
 *
 * param[0] (memref in)  object id: a key_id (as passed to GENKEY) or a
 *                        secret_id (as returned by ML-KEM's ENCAP/DECAP).
 */
#define TA_PQC_CMD_ML_DSA_DELETEKEY	8

#endif /* TA_PQC_H */
