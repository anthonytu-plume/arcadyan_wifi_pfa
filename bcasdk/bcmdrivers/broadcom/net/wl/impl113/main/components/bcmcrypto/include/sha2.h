/*
 * sha2.h
 *
 * Copyright (C) 2026, Broadcom. All Rights Reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
 * SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 *
 * <<Broadcom-WL-IPTag/Open:>>
 *
 * $Id: sha2.h 832789 2023-11-13 17:21:24Z $
 */

/*
 * This header defines the API for SHA1/SHA2 FIPS 180-2/180-4
 */

#ifndef _SHA2_H_
#define _SHA2_H_

#include <typedefs.h>
#ifdef BCMDRIVER
#include <osl.h>
#else
#include <stddef.h>
#endif
#include <bcmtlv.h>

#define SHA2_MAX_BLOCK_SZ 128
#define SHA2_MAX_DIGEST_LEN 64		/* SHA384..SHA512 */
#define SHA2_MAX_CONTEXT_SZ 224		/* ROUNDUP(sizeof(sha2x_context_t), 8) */

/* digest length constants */
#define SHA2_SHA1_DIGEST_LEN 20
#define SHA2_SHA256_DIGEST_LEN 32
#define SHA2_SHA384_DIGEST_LEN 48

typedef enum {
	HASH_NONE		= 0,
	HASH_SHA1       = 1,
	HASH_SHA256     = 2,
	HASH_SHA384     = 3,
	HASH_SHA512     = 4,
	HASH_SHA512_224 = 5,
	HASH_SHA512_256 = 6,
	HASH_MD5        = 7,	/* not really based, for uniformity and hmac */
	HASH_SHA2_MAX           /* place holder, not used */
} sha2_hash_type_t;

struct sha2_ctx {
	sha2_hash_type_t hash_type;
	const struct sha2_hash_impl_entry *impl;
	void *impl_ctx;
	uint64 buf[SHA2_MAX_CONTEXT_SZ >> 3];
};
typedef struct sha2_ctx sha2_ctx_t;

/* initialize a context, return BCME_ status */
int  sha2_init(sha2_ctx_t *ctx, sha2_hash_type_t hash_type);

/* update the context w/ data */
void sha2_update(sha2_ctx_t *ctx, const uint8 *data, int data_len);

/* finalize; digest_len is in/out, if specified output is limited
 * to the specified value, and returns length written
 */
void sha2_final(sha2_ctx_t *ctx, uint8* digest, int digest_len);

/* one shot compute sha2 */
int sha2(sha2_hash_type_t hash_type,
	const bcm_const_xlvp_t *prefixes, int num_prefixes,
	const uint8 *data, int data_len, uint8 *digest, int digest_len);

/* return digest length of the hash function */
int sha2_digest_len(sha2_hash_type_t hash_type);

/* internal block size used by the hash function */
int sha2_block_size(sha2_hash_type_t hash_type);

/* hmac support */
int hmac_sha2(sha2_hash_type_t hash_type, const uint8 *key, int key_len,
	const bcm_const_xlvp_t *prefixes, int num_prefixes,
	const uint8 *data, int data_len, uint8 *digest, int digest_len);

struct hmac_sha2_ctx {
	uint8 opad[SHA2_MAX_BLOCK_SZ];
	sha2_ctx_t sha2_ctx;
};

typedef struct hmac_sha2_ctx hmac_sha2_ctx_t;

/* initialize hmac context */
int hmac_sha2_init(hmac_sha2_ctx_t *ctx, sha2_hash_type_t hash_type,
	const uint8 *key, int key_len);

/* update hmac context with data */
void hmac_sha2_update(hmac_sha2_ctx_t *ctx, const uint8 *data, int data_len);

/* finalize hmac context, digest_len is in/out to allow output trunication */
void hmac_sha2_final(hmac_sha2_ctx_t *ctx, uint8 *digest, int digest_len);

/* arbitrary length hash using prefixes */
int hmac_sha2_n(sha2_hash_type_t hash_type, const uint8 *key, int key_len,
	const bcm_const_xlvp_t *prefixes, int num_prefixes,
    const uint8 *data, int data_len, uint8 *out, int out_len);

/* rfc 5295 version of kdf, also supports HKDF-Expand from rfc 5869 */
int kdf5295(sha2_hash_type_t hash_type,
	const uint8 *key, int key_len, const char *label,
    const uint8 *info, int info_len, uint8 *out, int out_len);

#endif /* _SHA2_H_ */
