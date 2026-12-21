// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2019, softathome
 */

#ifndef USE_HOSTCC
#include <malloc.h>
#include <memalign.h>
#include <bcm_secure.h>
#include <linux/compiler.h>
#endif
#include <image.h>
#include <uboot_aes.h>

#ifndef USE_HOSTCC
/*
 * Zero a buffer and prevent the compiler from dead-store-eliminating the wipe.
 * barrier_data() forces the memset to be committed to the DRAM stack frame.
 */
static inline void secure_wipe(void *buf, size_t len)
{
	memset(buf, 0, len);
	barrier_data(buf);
}
#endif

int image_aes_decrypt(struct image_cipher_info *info,
		      const void *cipher, size_t cipher_len,
		      void **data, size_t *size)
{
#ifndef USE_HOSTCC
	unsigned char key_exp[AES256_EXPAND_KEY_LENGTH];
	unsigned int aes_blocks, key_len = info->cipher->key_len;
	const void *key, *iv;
#ifdef CONFIG_SMC_BASED
	int ret, iv_len = info->cipher->iv_len, enc_key_len = key_len + iv_len + AES_BLOCK_LENGTH;

	ALLOC_CACHE_ALIGN_BUFFER(u8, key_data, enc_key_len);

	memcpy(key_data, info->key, enc_key_len);
	ret = bcm_sec_smc_aes_decrypt(key_data, key_data, enc_key_len, info->key_cypher);
	if (ret) {
		printf("ERROR: Failed to decrypt key, err %d\n", ret);

		/* Scrub BEK key material from stack before pre-OS -> OS handoff */
		secure_wipe(key_data, enc_key_len);
		return -1;
	}
	key = key_data;
	iv = key_data + key_len;
#else
	key = info->key;
	iv = info->iv;
#endif

	*data = (void*)cipher;
	*size = info->size_unciphered;

	memcpy(&key_exp[0], key, key_len);

	/* First we expand the key. */
	aes_expand_key((u8 *)key, key_len, key_exp);

	/* Calculate the number of AES blocks to encrypt. */
	aes_blocks = DIV_ROUND_UP(cipher_len, AES_BLOCK_LENGTH);

	aes_cbc_decrypt_blocks(key_len, key_exp, (u8 *)iv,
			       (u8 *)cipher, *data, aes_blocks);

	/* Scrub BEK key material from stack before pre-OS -> OS handoff */
	secure_wipe(key_exp, sizeof(key_exp));
#ifdef CONFIG_SMC_BASED
	secure_wipe(key_data, enc_key_len);
#endif
#endif

	return 0;
}
