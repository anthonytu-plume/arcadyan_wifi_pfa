/*
 * <:copyright-BRCM:2019:DUAL/GPL:standard
 *
 *    Copyright (c) 2019 Broadcom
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

#include <arm.h>
#include <console.h>
#include <drivers/gic.h>
#include <bcm_drivers/bcm_uart.h>
#include <drivers/tzc400.h>
#include <initcall.h>
#include <keep.h>
#include <kernel/misc.h>
#include <kernel/panic.h>
#include <kernel/tee_time.h>
#include <mm/core_memprot.h>
#include <mm/core_mmu.h>
#include <platform_config.h>
#include <sm/psci.h>
#include <stdint.h>
#include <string.h>
#include <tee/entry_fast.h>
#include <tee/entry_std.h>
#include <trace.h>
#include <drivers/pl011.h>
#include <kernel/tee_common_otp.h>
#include <kernel/user_access.h>
#include <kernel/boot.h>
#include <libfdt.h>
#include <kernel/dt.h>
#include <tee/tee_svc.h>
#include <optee_key.h>
#include <drivers/serial8250_uart.h>
#include <tee_version.h>
#include <ba_svc.h>
#include "optee_genutil_bcmstdlib_s.h"
#if defined(ARM32)
#include <arm32.h>
extern void _start(void);
uint32_t nsec_secondary_entry;
#endif

extern void powerOn(int cpuNum, void *physBootAddr);

TEE_Result tee_rpmb_key_gen(uint8_t *, uint32_t);
static void main_misc_init(void);
static void init_secure_key(void);

static struct optee_key_t optee_key[OPTEE_MAX_KEY];
struct bcm_uart_data console_data;
struct pl011_data pl011_console_data;
struct serial8250_uart_data serial8250_console_data;

/* Map memory regions needed for core to access them */
register_phys_mem(MEM_AREA_IO_SEC, CONSOLE_UART_BASE, BCM_UART_REG_SIZE << 1);
register_phys_mem(MEM_AREA_IO_SEC, BOOT_LOOKUP_BASE, BOOT_LOOKUP_SIZE);
register_phys_mem(MEM_AREA_IO_SEC, GIC_BASE, GIC_DIST_REG_SIZE << 2);
register_phys_mem(MEM_AREA_IO_SEC, RANGE_CHK_PHYS_BASE, RANGE_CHK_PHYS_SIZE);
#ifdef CFG_PL310
register_phys_mem(MEM_AREA_IO_SEC, PL310_BASE, PL310_MAP_SIZE);
#endif
#ifdef GT_BASE
register_phys_mem(MEM_AREA_IO_SEC, GT_BASE, GT_REG_SIZE);
#endif
#ifdef SYSTEM_WITH_SMC
register_phys_mem(MEM_AREA_IO_SEC, DQM_BASE, DQM_SIZE);
#endif

void main_misc_init(void)
{
	/* Configure secure memory region */
#ifndef SYSTEM_WITH_SMC
	volatile vaddr_t range_base;
	int range, port, lock, lock_bits = 0;

#if RANGE_CHK_VERSION==1
	int i;
        int const max_range_checker = 16;

	range_base = (vaddr_t)phys_to_virt(RANGE_CHK_PHYS_BASE, MEM_AREA_IO_SEC, RANGE_CHK_PHYS_SIZE);
	/* Find first available range checker */
	for (i = 0; i < max_range_checker; i++) {
		if (*(uint32_t *)(range_base + RANGE_CHK_END_ADDR_OFFSET(i)) == 0)
			break;
	}

	if ((max_range_checker - i) < 2) {
		MSG("ERROR: DDR Range checkers not available\n");
		while(1);
	}
	/* Configure secure region for ATF */
	*(uint32_t*)(range_base + RANGE_CHK_CONTROL_OFFSET(i)) = RANGE_CHK_CONTROL_SEC_RW;
	*(uint32_t*)(range_base + RANGE_CHK_START_ADDR_OFFSET(i)) = CFG_ATF_AREA_ADDR >> 12;
	*(uint32_t*)(range_base + RANGE_CHK_END_ADDR_OFFSET(i)) = (CFG_ATF_AREA_ADDR + CFG_ATF_AREA_SIZE - 1) >> 12;
	/* Configure secure region for OPTEE */
	*(uint32_t*)(range_base + RANGE_CHK_CONTROL_OFFSET(i+1)) = RANGE_CHK_CONTROL_SEC_RW;
	*(uint32_t*)(range_base + RANGE_CHK_START_ADDR_OFFSET(i+1)) = CFG_OPTEE_AREA_ADDR >> 12;
	*(uint32_t*)(range_base + RANGE_CHK_END_ADDR_OFFSET(i+1)) = (CFG_OPTEE_AREA_ADDR + CFG_OPTEE_CORE_SIZE - 1) >> 12;
	/* Enable ranges for all the access ports */
	for (range = i; range < i + 2; range++) {
#else
	range_base = (vaddr_t)phys_to_virt(RANGE_CHK_PHYS_BASE, MEM_AREA_IO_SEC, RANGE_CHK_PHYS_SIZE);

#if (CFG_OPTEE_AREA_SIZE == 0x00F00000)
	/* Configure 16MB secure region that would include 752KB ATF 256KB of PMC and 15MB OPTEE */
	*(uint32_t*)(range_base + RANGE_CHK_BASE_OFFSET(1)) = RANGE_CHK_BASE_1_VAL;
	*(uint32_t*)(range_base + RANGE_CHK_CONTROL_OFFSET(1)) = RANGE_CHK_CONTROL_SEC_RW;
	/* Configure 1MB non-secure shared space for OPTEE */
	*(uint32_t*)(range_base + RANGE_CHK_BASE_OFFSET(2)) = RANGE_CHK_BASE_2_VAL;
	*(uint32_t*)(range_base + RANGE_CHK_CONTROL_OFFSET(2)) = RANGE_CHK_CONTROL_ALL_RW;
	/* Configure 256KB non-secure region for PMC */
	*(uint32_t*)(range_base + RANGE_CHK_BASE_OFFSET(3)) = RANGE_CHK_BASE_3_VAL;
	*(uint32_t*)(range_base + RANGE_CHK_CONTROL_OFFSET(3)) = RANGE_CHK_CONTROL_ALL_RW;
	/* Configure unused (0x0000-0x4000) 16K as non-secure */
	*(uint32_t*)(range_base + RANGE_CHK_BASE_OFFSET(4)) = RANGE_CHK_BASE_4_VAL;
	*(uint32_t*)(range_base + RANGE_CHK_CONTROL_OFFSET(4)) = RANGE_CHK_CONTROL_ALL_RW;
	/* Enable ranges for all the access ports */
	for (range = 1; range <= 4; range++) {
#elif (CFG_OPTEE_AREA_SIZE == 0x00500000)
	/* Configure secure region that would include 752KB ATF 256KB of PMC and 5MB OPTEE */
	*(uint32_t*)(range_base + RANGE_CHK_BASE_OFFSET(1)) = RANGE_CHK_BASE_1_VAL;
	*(uint32_t*)(range_base + RANGE_CHK_CONTROL_OFFSET(1)) = RANGE_CHK_CONTROL_SEC_RW;
	*(uint32_t*)(range_base + RANGE_CHK_BASE_OFFSET(2)) = RANGE_CHK_BASE_2_VAL;
	*(uint32_t*)(range_base + RANGE_CHK_CONTROL_OFFSET(2)) = RANGE_CHK_CONTROL_SEC_RW;
	*(uint32_t*)(range_base + RANGE_CHK_BASE_OFFSET(3)) = RANGE_CHK_BASE_3_VAL;
	*(uint32_t*)(range_base + RANGE_CHK_CONTROL_OFFSET(3)) = RANGE_CHK_CONTROL_SEC_RW;
	/* Configure 256KB non-secure region for PMC */
	*(uint32_t*)(range_base + RANGE_CHK_BASE_OFFSET(4)) = RANGE_CHK_BASE_4_VAL;
	*(uint32_t*)(range_base + RANGE_CHK_CONTROL_OFFSET(4)) = RANGE_CHK_CONTROL_ALL_RW;
	/* Configure unused (0x0000-0x4000) 16K as non-secure */
	*(uint32_t*)(range_base + RANGE_CHK_BASE_OFFSET(5)) = RANGE_CHK_BASE_5_VAL;
	*(uint32_t*)(range_base + RANGE_CHK_CONTROL_OFFSET(5)) = RANGE_CHK_CONTROL_ALL_RW;
	/* Enable ranges for all the access ports */
	for (range = 1; range <= 5; range++) {
#endif
#endif
		for (port = 0; port < RANGE_CHK_SRC_PORT_COUNT; port++)
			*(uint32_t*)(range_base + RANGE_CHK_SRC_PORT_OFFSET(range, port)) = RANGE_CHK_UBUS_EN;
	}
#if RANGE_CHK_VERSION==1
	*(uint32_t*)(range_base + RANGE_CHK_ACCESS_OFFSET) = RANGE_CHK_ACCESS_SECURE;
#else
	for ( lock = 1; lock < range; lock++ )
		lock_bits |= RANGE_CHK_LOCK(lock);

	*(uint32_t*)(range_base + RANGE_CHK_ACCESS_OFFSET) = lock_bits | RANGE_CHK_LOCK_EN;
#endif
#endif /* SYSTEM_WITH_SMC */

#ifdef SYSTEM_WITH_SMC
	bcm_itc_rpc_init();
#endif

	init_secure_key();
}

void boot_primary_init_intc(void)
{
	paddr_t gicc_base;
	paddr_t gicd_base;

	main_misc_init();

#if defined(ARM32)
	write_nsacr(read_nsacr() | NSACR_NS_SMP | NSACR_NS_L2ERR);
#endif
	gicc_base = (paddr_t)(GIC_BASE + GICC_OFFSET);
	gicd_base = (paddr_t)(GIC_BASE + GICD_OFFSET);

	if (!gicc_base || !gicd_base)
		panic();

	/* GIC configuration is initialized in ARM-TF */
	gic_init(gicc_base, gicd_base);
}

void boot_secondary_init_intc(void)
{
  	paddr_t gicc_base;
	paddr_t gicd_base;
	gicc_base = (paddr_t)(GIC_BASE + GICC_OFFSET);
	gicd_base = (paddr_t)(GIC_BASE + GICD_OFFSET);

	if (!gicc_base || !gicd_base)
		panic();

	gic_init(gicc_base, gicd_base);

#if defined(ARM32)
	write_nsacr(read_nsacr() | NSACR_NS_SMP | NSACR_NS_L2ERR);
#endif
}

#ifdef SYSTEM_WITH_SMC
TEE_Result tee_otp_get_ta_enc_key(uint32_t key_type __maybe_unused,
	uint8_t *buffer, size_t len)
{
	int ret = TEE_ERROR_GENERIC;
	size_t secret_len = SECRET_KEY_MAX_LENGTH;

	uint8_t *secret = (uint8_t *)memalign(64, ROUNDUP(secret_len, 64));
	if (!secret) {
	  	panic("Secret key (tenc) allocation failure");
	}

	ret = bcm_rpc_sec_get_secret((uint8_t *)secret, &secret_len, (const uint8_t *)"tenc");
	if (TEE_SUCCESS == ret) {
		if (secret_len > len)
			secret_len = len;
		memcpy_s(buffer, len, secret, secret_len);
	}

	free(secret);
	secret = NULL;

	return ret;
}
#else
TEE_Result tee_otp_get_ta_enc_key(uint32_t key_type __maybe_unused,
					 uint8_t *buffer, size_t len)
{
  	int i = 0;

	for (i = 0; i <  OPTEE_MAX_KEY; i++) {
		if (optee_key[i].key_len >= len && strstr(optee_key[i].key_name, "ta_enc")) {
			(void) memcpy_s(buffer, len, optee_key[i].key, len);
			return TEE_SUCCESS;
		}
	}
	return TEE_ERROR_ITEM_NOT_FOUND;
}
#endif

#ifdef SYSTEM_WITH_SMC
TEE_Result tee_otp_get_hw_unique_key(struct tee_hw_unique_key *hwkey)
{
	int ret = TEE_ERROR_GENERIC;
	size_t secret_len = SECRET_KEY_MAX_LENGTH;

	uint8_t *secret = (uint8_t *)memalign(64, ROUNDUP(secret_len, 64));
	if (!secret) {
	  	panic("Secret key (hwky) allocation failure");
	}

	ret = bcm_rpc_sec_get_secret((uint8_t *)secret, &secret_len, (const uint8_t *)"hwky");
	if (TEE_SUCCESS == ret) {
		if (secret_len > sizeof(hwkey->data))
			secret_len = sizeof(hwkey->data);
		memcpy_s((uint8_t *)(hwkey->data), sizeof(hwkey->data), secret, secret_len);
	}

	free(secret);
	secret = NULL;

	return ret;
}
#else
TEE_Result tee_otp_get_hw_unique_key(struct tee_hw_unique_key *hwkey)
{
	int i = 0;
	size_t len = sizeof(hwkey->data);

	for (i = 0; i <  OPTEE_MAX_KEY; i++) {
		if (optee_key[i].key_len >= len && strstr(optee_key[i].key_name, "hwkey")) {
			(void) memcpy_s(&hwkey->data[0], len, optee_key[i].key, len);
			return TEE_SUCCESS;
		}
	}

#if defined(SECURE_BOOT)
	return TEE_ERROR_ITEM_NOT_FOUND;
#else
	/* In test mode when hwkey is not configured,
	   use key with zero value and return success
	*/
	memset(&hwkey->data[0], 0, len);
	return TEE_SUCCESS;
#endif
}
#endif

#ifdef SYSTEM_WITH_SMC
TEE_Result tee_rpmb_key_gen(uint8_t *key, uint32_t len)
{
	int ret = TEE_ERROR_GENERIC;
	size_t secret_len = SECRET_KEY_MAX_LENGTH;

	uint8_t *secret = (uint8_t *)memalign(64, ROUNDUP(secret_len, 64));
	if (!secret) {
	  	panic("Secret key (rpmb) allocation failure");
	}

	ret = bcm_rpc_sec_get_secret((uint8_t *)secret, &secret_len, (const uint8_t *)"rpmb");
	if (TEE_SUCCESS == ret) {
		if (secret_len > len)
			secret_len = len;
		memcpy_s(key, len, secret, secret_len);
	}

	free(secret);
	secret = NULL;

	return ret;
}
#else
TEE_Result tee_rpmb_key_gen(uint8_t *key, uint32_t len)
{
	int i = 0;

	for (i = 0; i <  OPTEE_MAX_KEY; i++) {
		if (optee_key[i].key_len >= len && strstr(optee_key[i].key_name, "rpmb")) {
			(void) memcpy_s(key, len, optee_key[i].key, len);
			return TEE_SUCCESS;
		}
	}

	memset(key, 0, len);
	return TEE_ERROR_ITEM_NOT_FOUND;
}
#endif

#define MAX_NAME_LEN 256

TEE_Result syscall_get_sec_key(const char *name, void *key, size_t *len)
{
	TEE_Result res;
	char k_name[MAX_NAME_LEN];
	size_t k_len;
#ifdef SYSTEM_WITH_SMC
	uint8_t *k_key;
#else
	int i = 0;
#endif

	res = copy_from_user(k_name, name, sizeof(k_name));
	if (res != TEE_SUCCESS) {
		return res;
	}
	k_name[sizeof(k_name) - 1] = '\0';

	res = copy_from_user(&k_len, len, sizeof(k_len));
	if (res != TEE_SUCCESS) {
		return res;
	}

	if (!k_len || ROUNDUP(k_len, 64) < k_len)
		return TEE_ERROR_BAD_PARAMETERS;

#ifdef SYSTEM_WITH_SMC
	k_key = (uint8_t *)memalign(64, ROUNDUP(k_len, 64));
	if (!k_key) {
		return TEE_ERROR_OUT_OF_MEMORY;
	}

	res = bcm_rpc_sec_get_secret((uint8_t *)k_key, &k_len, (const uint8_t *)k_name);
	if (res == TEE_SUCCESS) {
		res = copy_to_user(key, k_key, k_len);
		if (res == TEE_SUCCESS) {
			res = copy_to_user(len, &k_len, sizeof(k_len));
		}
		memset(k_key, 0, k_len);
	}
	free(k_key);
	if (res == TEE_SUCCESS) {
		return TEE_SUCCESS;
	}
#else
	for (i = 0; i < OPTEE_MAX_KEY; i++) {
		if (optee_key[i].key_len && !strcmp(optee_key[i].key_name, k_name)) {
			if (k_len > optee_key[i].key_len) {
				k_len = optee_key[i].key_len;
			}
			res = copy_to_user(key, (void*)optee_key[i].key, k_len);
			if (res == TEE_SUCCESS) {
				res = copy_to_user(len, &k_len, sizeof(k_len));
			}
			return res;
		}
	}
#endif

	return TEE_ERROR_NO_DATA;
}

void plat_console_init(void)
{
	struct serial_chip *console_chip;
#if defined(PLATFORM_FLAVOR_6856) || \
    defined(PLATFORM_FLAVOR_6858)
	bcm_uart_init(&console_data, CONSOLE_UART_BASE + CONSOLE_UART_OFFSET);
	console_chip = &console_data.chip;
#elif  defined(PLATFORM_FLAVOR_68880) || \
       defined(PLATFORM_FLAVOR_68850) || \
       defined(PLATFORM_FLAVOR_68375) || \
       defined(PLATFORM_FLAVOR_6837)  || \
	   defined(PLATFORM_FLAVOR_68565)
	serial8250_uart_init(&serial8250_console_data, CONSOLE_UART_BASE + CONSOLE_UART_OFFSET, 0, 0);
	console_chip = &serial8250_console_data.chip;
#else
	pl011_init(&pl011_console_data, CONSOLE_UART_BASE + CONSOLE_UART_OFFSET, 0, 0);
	console_chip = &pl011_console_data.chip;
#endif
	register_serial_console(console_chip);
}

#ifdef IT_CONSOLE_UART
static enum itr_return console_itr_cb(struct itr_handler *h __unused)
{
#if defined(PLATFORM_FLAVOR_6856) || \
    defined(PLATFORM_FLAVOR_6858)
	struct serial_chip *cons = &console_data.chip;
#elif  defined(PLATFORM_FLAVOR_68880) || \
       defined(PLATFORM_FLAVOR_68850) || \
       defined(PLATFORM_FLAVOR_68375) || \
       defined(PLATFORM_FLAVOR_6837)  || \
	   defined(PLATFORM_FLAVOR_68565)
	struct serial_chip *cons = &serial8250_console_data.chip;
#else
	struct serial_chip *cons = &pl011_console_data.chip;
#endif

	while (cons->ops->have_rx_data(cons)) {
		int ch __maybe_unused = cons->ops->getchar(cons);

		DMSG("cpu %zu: got 0x%x", get_core_pos(), ch);
	}
	return ITRR_HANDLED;
}

static struct itr_handler console_itr = {
	.it = IT_CONSOLE_UART,
	.flags = ITRF_TRIGGER_LEVEL,
	.handler = console_itr_cb,
};
KEEP_PAGER(console_itr);

static TEE_Result init_console_itr(void)
{
	itr_add(&console_itr);
	itr_enable(IT_CONSOLE_UART);
	return TEE_SUCCESS;
}
driver_init(init_console_itr);
#endif

#if defined(ARM32)
void init_sec_mon(unsigned long nsec_entry)
{
	struct sm_nsec_ctx *nsec_ctx;

	/* Initialize secure monitor */
	nsec_ctx = sm_get_nsec_ctx();
	nsec_ctx->mon_lr = nsec_entry;
	nsec_ctx->mon_spsr = CPSR_MODE_SVC | CPSR_I | CPSR_F | CPSR_A;
}
#endif

static void extract_key(void *fdt, int offset, struct optee_key_t *key, bool secure)
{
  	const char* key_name;
	const char* dtb_key;
	int len;

  	/* Copy key name from DTB */
	len = 0;
  	key_name = fdt_get_name(fdt, offset, &len);
	if ( !key_name || !len )
	  	panic("Invalid Key name");

	key->key_name = malloc(len + 1);
	if ( !key->key_name )
	  	panic("Key name allocation failure");
	(void) memcpy_s((void*)key->key_name, len, key_name, len);
	key->key_name[len] = 0;

	/* Copy key from DTB */
	len = 0;
	dtb_key = fdt_getprop(fdt, offset, "value", &len);
	if ( !dtb_key || !len )
		panic("Invalid Key size");

	key->key = malloc(len);
	if ( !key->key )
		panic("Key allocation failure");
	(void) memcpy_s(key->key, len, dtb_key, len);

	/* Erase secure key from DTB memory */
	if (secure)
		memset((void*)dtb_key, 0, len);

	key->key_len = len;
	MSG("Obtained %s key\n", key_name);
}

static void init_secure_key(void)
{
	const char* key_name;
	const char* attr;
	static char key_loaded = 0;
	int len, offset, ndepth, i = 0;
	void *fdt;

	if (key_loaded)
		return;

	MSG("OPTEE Version %s\n", optee_version);
#ifdef LOG_EARLY_TA
	MSG("EARLY TA\n");
	while (strlen(optee_early_ta[i])) {
		MSG("%s\n", optee_early_ta[i]);
		i++;
	}
#endif
	i = 0;
	memset((void*)optee_key, 0, sizeof(optee_key));

	fdt = get_external_dt();
	if (!fdt)
		panic("Failed to access DTB");

	offset = fdt_path_offset(fdt, "/trust");
	if (offset < 0)
		return;
	offset = fdt_next_node(fdt, offset, &ndepth);
	while (offset >= 0 && ndepth == 1) {
		attr = fdt_getprop(fdt, offset, "permission", &len);
		if (!attr)
			break;
		if (!strcmp(attr, "secure")) {
			if ( i < OPTEE_MAX_KEY ) {
				extract_key(fdt, offset, &optee_key[i], true);
				i++;
			}
			fdt_del_node(fdt, offset);
			continue;
		}
		len = 0;
		key_name = fdt_get_name(fdt, offset, &len);
		if ( !len )
			panic("Invalid Key name");
		if (!key_name)
			break;
		if (strstr(key_name, "rpmb")) {
			if ( i < OPTEE_MAX_KEY ) {
			  	extract_key(fdt, offset, &optee_key[i], false);
				i++;
			}
		}
		offset = fdt_next_node(fdt, offset, &ndepth);
	}
	key_loaded = 1;
	MSG("Loaded %d keys\n", i);
}
