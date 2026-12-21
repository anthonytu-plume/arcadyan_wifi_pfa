/*
 * sha2x.h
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
 * $Id: sha2x.h 832789 2023-11-13 17:21:24Z $
 */

/*
 * This file defines API for 64-bit sha FIPS 180-4. Used for internal implementation
 */

#ifndef _SHA2X_H_
#define _SHA2X_H_

#include <typedefs.h>
#ifdef BCMDRIVER
#include <osl.h>
#else
#include <stddef.h>
#endif

#include <sha2.h>

#define SHA2X_BLOCK_SZ 128

struct sha2x_context {
    sha2_hash_type_t hash_type;
    uint64 state[8];
    uint8 block[SHA2X_BLOCK_SZ];
    uint32 len;
    uint64 ctr[2];
};
typedef struct sha2x_context sha2x_context_t;

int sha2x_init(void *ctx, sha2_hash_type_t hash_type);
void sha2x_update(void *ctx, const uint8 *data, int data_len);
void sha2x_final(void *ctx, uint8 *digest, int digest_len);

#endif /* _SHA2X_H_ */
