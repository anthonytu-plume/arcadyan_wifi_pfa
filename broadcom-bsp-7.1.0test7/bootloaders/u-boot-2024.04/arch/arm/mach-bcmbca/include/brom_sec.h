/* SPDX-License-Identifier: GPL-2.0+
 *
 *  Copyright 2023 Broadcom Ltd.
 */

#ifndef _BROM_SEC_H
#define _BROM_SEC_H

#include <config.h>

typedef enum _bcm_sec_arch_ver_ { 
	SEC_ARCH_VER1 = 0x1,
	SEC_ARCH_VER2 = 0x2,
	SEC_ARCH_VER3 = 0x3,
	SEC_ARCH_VER4 = 0x4,
	SEC_ARCH_VER5 = 0x5,
	SEC_ARCH_VER5D3 = 0x6,
	SEC_ARCH_VER5D4 = 0x7,
}bcm_sec_arch_ver_t;

int bcm_sec_boot_ver(bcm_sec_arch_ver_t *ver);

#if defined  (CONFIG_BRCM_SEC_GEN3V)

#define BCM_SECBT_AES_EK_MAX_LEN	BCM_SECBT_AES_CBC256_EK_LEN
#define	BCM_SECBT_CRED_AES_LEN	(bcm_sec_arch_ver() >= SEC_ARCH_VER3 ? BCM_SECBT_AES_CBC256_EK_LEN :\
				(bcm_sec_arch_ver() == SEC_ARCH_VER2 ? BCM_SECBT_AES_CBC192_EK_LEN :\
				BCM_SECBT_AES_CBC128_EK_LEN))
#define	BCM_SECBT_CRED_MOD_LEN		bcm_sec_cred_mod_len()
#define	BCM_SECBT_SIG_LEN		bcm_sec_sig_len()
#define AES_EXPAND_KEY_MAX_LEN		AES256_EXPAND_KEY_LENGTH
static inline bcm_sec_arch_ver_t bcm_sec_arch_ver(void)
{
#if defined(CONFIG_TPL_BUILD) || defined(CONFIG_SPL_BUILD)
	return *((u32 *)CFG_SYS_SEC_VER_ADDR) >> 24;
#else
	{
		bcm_sec_arch_ver_t ver = SEC_ARCH_VER1;

		bcm_sec_boot_ver(&ver);
		return ver;
	}
#endif
}

static inline u32 bcm_sec_sig_len(void)
{
	bcm_sec_arch_ver_t v = bcm_sec_arch_ver();

	switch (v) {
	case SEC_ARCH_VER2:
		return BCM_SECBT_RSA3072_MOD_LEN;
	case SEC_ARCH_VER3:
		return BCM_SECBT_RSA4096_MOD_LEN;
	case SEC_ARCH_VER4:
		return ECDSAP256_SIG_BYTES;
	case SEC_ARCH_VER5:
		return MLDSA87_SIG_BYTES;
	case SEC_ARCH_VER5D3:
		return MLDSA87_SIG_BYTES + BCM_SECBT_RSA4096_MOD_LEN;
	case SEC_ARCH_VER5D4:
		return MLDSA87_SIG_BYTES + ECDSAP256_SIG_BYTES;
	default:
		break;
	}
	return BCM_SECBT_RSA2048_MOD_LEN;
}

static inline u32 bcm_sec_cred_mod_len(void)
{
	bcm_sec_arch_ver_t v = bcm_sec_arch_ver();

	switch (v) {
	case SEC_ARCH_VER2:
		return BCM_SECBT_RSA3072_MOD_LEN;
	case SEC_ARCH_VER3:
		return BCM_SECBT_RSA4096_MOD_LEN;
	case SEC_ARCH_VER4:
		return BCM_SECBT_ECDSAP256_PUB_LEN;
	case SEC_ARCH_VER5:
		return BCM_SECBT_MLDSA87_PUB_LEN;
	case SEC_ARCH_VER5D3:
		return BCM_SECBT_MLDSA87_PUB_LEN + BCM_SECBT_RSA4096_MOD_LEN;
	case SEC_ARCH_VER5D4:
		return BCM_SECBT_MLDSA87_PUB_LEN + BCM_SECBT_ECDSAP256_PUB_LEN;
	default:
		break;
	}
	return BCM_SECBT_RSA2048_MOD_LEN;
}

struct bcm_secbt_auth_args {
	u8	manu[BCM_SECBT_PUB_MAX_LEN]  __aligned(4);
};

struct bcm_secbt_encr_args {
	uint8_t	bek[BCM_SECBT_AES_EK_MAX_LEN];
	uint8_t	biv[BCM_SECBT_AES_CBC_IV_LEN*2];
};

typedef struct __bcm_secbt_args{
	struct bcm_secbt_encr_args	encr;
	struct bcm_secbt_auth_args	auth __attribute__ ((aligned (4)));
} bcm_secbt_args_t;

#else

#define AES_EXPAND_KEY_MAX_LEN		AES128_EXPAND_KEY_LENGTH 
#define BCM_SECBT_AES_EK_MAX_LEN	BCM_SECBT_AES_CBC128_EK_LEN
#define	BCM_SECBT_CRED_AES_LEN		BCM_SECBT_AES_CBC128_EK_LEN
#define	BCM_SECBT_CRED_MOD_LEN		BCM_SECBT_RSA2048_MOD_LEN
#define	BCM_SECBT_SIG_LEN		BCM_SECBT_RSA2048_MOD_LEN

struct bcm_secbt_auth_args {
        uint8_t manu[BCM_SECBT_RSA_MOD_MAX_LEN] __attribute__ ((aligned (4)));
        uint8_t oper[BCM_SECBT_RSA_MOD_MAX_LEN] __attribute__ ((aligned (4)));
};

struct bcm_secbt_encr_args {
        uint8_t bek[BCM_SECBT_AES_EK_MAX_LEN];
        uint8_t iek[BCM_SECBT_AES_EK_MAX_LEN];
        uint8_t biv[BCM_SECBT_AES_CBC_IV_LEN];
        uint8_t iiv[BCM_SECBT_AES_CBC_IV_LEN];
};

typedef struct __bcm_secbt_args{
        struct bcm_secbt_auth_args      auth __attribute__ ((aligned (4)));
        struct bcm_secbt_encr_args      encr;
} bcm_secbt_args_t;

static inline bcm_sec_arch_ver_t bcm_sec_arch_ver(void)
{
	return SEC_ARCH_VER1;
}

#endif

static inline u32 bcm_secbt_auth_algo(void)
{
	bcm_sec_arch_ver_t v = bcm_sec_arch_ver();

	switch (v) {
	case SEC_ARCH_VER1:
	case SEC_ARCH_VER2:
	case SEC_ARCH_VER3:
		return bcm_auth_algo_rsa;
	case SEC_ARCH_VER4:
		return bcm_auth_algo_ecdsa;
	case SEC_ARCH_VER5:
		return bcm_auth_algo_mldsa;
	case SEC_ARCH_VER5D3:
		return bcm_auth_algo_mldsa_rsa;
	case SEC_ARCH_VER5D4:
		return bcm_auth_algo_mldsa_ecdsa;
	default:
		break;
	}
	return bcm_auth_algo_rsa;
}

#endif
