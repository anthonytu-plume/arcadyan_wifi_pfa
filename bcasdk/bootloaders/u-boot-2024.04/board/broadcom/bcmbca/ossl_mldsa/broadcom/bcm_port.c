// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright 2025 Broadcom Ltd.
 */

#include "stdio.h"
#include "openssl/types.h"
#include "crypto/evp.h"
#include "evp/evp_local.h"
#include "ml_dsa_key.h"
#include "sha3.h"

EVP_MD_CTX *EVP_MD_CTX_new(void)
{
	return NULL;
}

void EVP_MD_CTX_free(EVP_MD_CTX *p)
{
}

int bcm_shake_xof(EVP_MD_CTX *ctx, const EVP_MD *md, const u8 *in, size_t in_len,
		  u8 *out, size_t out_len)
{
	int ret = 0;
	KECCAK1600_CTX *keccak = (KECCAK1600_CTX *)(void *)md;

	ossl_sha3_reset(keccak);
	keccak->md_size = out_len / 8;
	ret = (ossl_sha3_update(keccak, in, in_len) == 1 &&
	       ossl_sha3_squeeze(keccak, out, out_len) == 1);
	return ret;
}

int bcm_shake_xof_2(EVP_MD_CTX *ctx, const EVP_MD *md, const u8 *in1, size_t in1_len,
		    const u8 *in2, size_t in2_len, u8 *out, size_t out_len)
{
	int ret = 0;
	KECCAK1600_CTX *keccak = (KECCAK1600_CTX *)(void *)md;

	ossl_sha3_reset(keccak);
	keccak->md_size = out_len / 8;
	ret = (ossl_sha3_update(keccak, in1, in1_len) == 1 &&
	       ossl_sha3_update(keccak, in2, in2_len) == 1 &&
	       ossl_sha3_squeeze(keccak, out, out_len) == 1);
	return ret;
}

int bcm_shake_xof_3(EVP_MD_CTX *ctx, const EVP_MD *md, const u8 *in1, size_t in1_len,
		    const u8 *in2, size_t in2_len,
		    const u8 *in3, size_t in3_len, u8 *out, size_t out_len)
{
	int ret = 0;
	KECCAK1600_CTX *keccak = (KECCAK1600_CTX *)(void *)md;

	ossl_sha3_reset(keccak);
	keccak->md_size = out_len / 8;
	ret = (ossl_sha3_update(keccak, in1, in1_len) == 1 &&
	       ossl_sha3_update(keccak, in2, in2_len) == 1 &&
	       ossl_sha3_update(keccak, in3, in3_len) == 1 &&
	       ossl_sha3_squeeze(keccak, out, out_len) == 1);
	return ret;
}

int bcm_sec_mldsa_verify(u8 *signed_obj, u32 sz, u8 *sig, u32 sig_sz, u8 *pk, u32 pk_sz)
{
	int rc = -1;
	ML_DSA_KEY *pubk = ossl_ml_dsa_key_new(NULL, NULL, EVP_PKEY_ML_DSA_87);

	if (!pubk)
		goto err;
	if (ossl_ml_dsa_pk_decode(pubk, pk, pk_sz) == 0)
		goto err;
	if (ossl_ml_dsa_verify(pubk, 0, signed_obj, sz,
			       NULL, 0, 1, sig, sig_sz) == 1) {
		rc = 0;
	}
err:
	if (pubk)
		ossl_ml_dsa_key_free(pubk);
	if (rc)
		printf("ERROR - MLDSA87 authentication failed\n");
	return rc;
}
