/* SPDX-License-Identifier: GPL-2.0+
 *
 *  Copyright 2019 Broadcom Ltd.
 */

#include <asm/arch/ddr.h>
#include <linux/types.h>
#include <linux/sizes.h>
#include <stdlib.h>
#include <config.h>
#include <log.h>
#include <string.h>
#include <serial.h>
#include <wdt.h>
#include "spl_ddrinit.h"
#include "ddrinit_dpfe.h"
#include "boot_blob.h"
#include "tpl_params.h"
#ifdef CONFIG_ARMV7_LPAE
#include "mmu_map_v7.h"

/* virtual testing address for the upper SDRAM */
#define VIRT_SDRAM_2_ADDR 0xa0000000
#endif

typedef int (*load_dpfe_seg_fun)(dpfe_seg_param *param);
typedef int (*load_mhs_info_fun)(dpfe_param *param, u32 mcb_sel);

/*
This is a stub function for jtag load.
cmm script will have a breakpoint, stop here and load the next stage of the dpfe
*/
static int load_dpfe_segment_stub(dpfe_seg_param* param)
{
static int last_seg=0;

	/* cmm script sets this to 1 when it reaches the last stage of dpfe */
	return last_seg;
}

static u32 dpfe_get_ddr_magic(u32 mcb_sel)
{
	u32 magic = 0;

	if (BP_DDR_IS_DDR3(mcb_sel))
		magic = DPFE_DDR3_TABLE_MAGIC;
#if defined(CONFIG_BCMBCA_DDR4)
	else if (BP_DDR_IS_DDR4(mcb_sel))
		magic = DPFE_DDR4_TABLE_MAGIC;
#endif
#if defined(CONFIG_BCMBCA_LPDDR4)
	else if (BP1_DDR_IS_LPDDR4(mcb_sel) || BP1_DDR_IS_LPDDR4X(mcb_sel))
		magic = DPFE_LPDDR4_TABLE_MAGIC;
#endif
#if defined(CONFIG_BCMBCA_LPDDR5)
	else if (BP1_DDR_IS_LPDDR5(mcb_sel))
		magic = DPFE_LPDDR5_TABLE_MAGIC;
#endif
#if defined(CONFIG_BCMBCA_DDR5)
	else if (BP_DDR_IS_DDR5(mcb_sel))
		magic = DPFE_DDR5_TABLE_MAGIC;
#endif
	return magic;
}

static int load_dpfe_mhs_info_stub(dpfe_param *param, u32 mcb_sel)
{
	static int rc;

	printf("%s: %p\n", __func__, param->mhs_buf);
	goto temp_label;
temp_label:

	/* cmm script loads the binary */
	return rc;
}
static int load_dpfe_mhs_info(dpfe_param *param, u32 mcb_sel)
{
	int rc = -1;
	u32 magic = 0;
	u32 *ver;

	magic = dpfe_get_ddr_magic(mcb_sel) | DPFE_MHS_INFO_TAG;
	if (param->mhs_buf && param->mhs_size)
		rc = load_boot_blob(magic, 0, param->mhs_buf, &param->mhs_size);

	ver = (u32 *)param->mhs_buf;
	/* mask off the version info which is not used currently */
	*ver = *ver & ~DPFE_MHS_INFO_VER_MASK;

	return rc;
}

static int load_dpfe_segment(dpfe_seg_param *param)
{
	int last_seg = -1, rc;
	int size = param->buf_size;
	u32 magic = 0;

	magic = dpfe_get_ddr_magic(param->mcb_sel) | param->seg_id;

	if (param->seg_buf && param->buf_size) {
		rc = load_boot_blob(magic, param->seg_id, param->seg_buf, &size);
		if (rc == BOOT_BLOB_NOT_IN_HASTTBL) { /* seg id not in has table. try with last seg id flag */
			size = param->buf_size;
			rc = load_boot_blob(magic|0x80, param->seg_id|0x80, param->seg_buf, &size);
			if (rc == BOOT_BLOB_SUCCESS)
				last_seg = 1;
			else
				last_seg = rc;
		} else
			last_seg = rc;
	}
	debug("load_dpfe_segment %d return %d\n", param->seg_id, last_seg);
	return last_seg;
}


/* return 1 if there is alias, 0 no alias.  memsize in MB */
static int memc_alias_test(uint32_t memsize)
{
	volatile uint32_t *base_addr;
	volatile uint32_t *test_addr;
	uint64_t test_size, total_size;
	uint32_t data;
#ifdef CONFIG_ARMV7_LPAE
	phys_addr_t pa;
#endif
	int ret = 0;

	total_size = ((uint64_t) (memsize)) << 20;
	base_addr = (volatile uint32_t *)((uintptr_t) CFG_SYS_SDRAM_BASE);

	for (test_size = 256; test_size < total_size;
	     test_size = test_size << 1) {
		test_addr =
		    (volatile uint32_t *)((uintptr_t) base_addr +
					  (uintptr_t) test_size);
#if defined(CFG_PHYS_SDRAM_2)
		/* if we are over the lower memory region from 0 to 2GB, we shift to the upper memory region */
		if (test_size >= CFG_PHYS_SDRAM_1_SIZE) {
#ifdef CONFIG_ARMV7_LPAE
			pa = (phys_addr_t)(uintptr_t)base_addr + test_size + CFG_PHYS_SDRAM_1_SIZE;
			test_addr = (volatile uint32_t *)VIRT_SDRAM_2_ADDR;
			map_section((u32)test_addr, pa, MMU_SECTION_SIZE, SECTION_ATTR_DEVICE);
#else
			test_addr =
			    (volatile uint32_t *)((uintptr_t) test_addr +
						  CFG_PHYS_SDRAM_1_SIZE);
#endif
		}
#endif

		data = *test_addr;
		*base_addr = 0;
		*test_addr = 0xaa55beef;
		if (*base_addr == *test_addr) {
			printf("alias detected at 0x%p\n", test_addr);
			ret = 1;
		}

		/* check base addr and make sure it does not get overriden */
		if (*base_addr != 0x0) {
			printf("alias test at 0x%p corrupted base 0x%x 0x%x\n",
			       test_addr, *base_addr, *test_addr);
			ret = 1;
		}
		*test_addr = data;

#if defined(CFG_PHYS_SDRAM_2)
		if (test_size >= CFG_PHYS_SDRAM_1_SIZE) {
#ifdef CONFIG_ARMV7_LPAE
			unmap_section((u32)test_addr, pa, MMU_SECTION_SIZE);
#endif
		}
#endif
		if (ret)
			break;
	}

	return ret;
}

/* For each TEST_INTERVAL, test and verify the first TEST_SIZE range */
#define MEM_TEST_INTERVAL			SZ_1G
#define MEM_TEST_SIZE				SZ_4K
#define MEM_TEST_LAST_RANGE
//#define MEM_TEST_VERBOSE
//#define MEM_TEST_LOOP
#define MEM_TEST_ABORT_KEY			'a'
/* Needed when test large size */
//#define MEM_TEST_STOP_WDT

#if MEM_TEST_INTERVAL > SZ_1G
#error "MEM_TEST_INTERVAL must not exceed 1GB!"
#endif
#if MEM_TEST_SIZE > MEM_TEST_INTERVAL
#error "MEM_TEST_SIZE must not exceed MEM_TEST_INTERVAL!"
#endif

#define IS_ADDR_IN_PAGETBL_RANGE(addr) \
	(((uintptr_t)(addr) >= CFG_SYS_PAGETBL_BASE) && \
	 ((uintptr_t)(addr) < CFG_SYS_PAGETBL_BASE+CFG_SYS_PAGETBL_SIZE))

#ifdef CONFIG_ARMV7_LPAE
static int map_test_range(u32 va, phys_addr_t pa, u32 size, int map)
{
	if ((va & (MMU_SECTION_SIZE - 1)) || (pa & (MMU_SECTION_SIZE - 1)) || (size & (MMU_SECTION_SIZE - 1))) {
		printf("Invalid va 0x%x or pa 0x%llx or size 0x%x address\n", va, (u64)pa, size);
		return -1;
	}

#if defined(MEM_TEST_VERBOSE)
	printf("%s pa 0x%016llx <-> va 0x%08x size 0x%08x\n", map ? "map" : "unmap", (u64)pa, va, size);
#endif
	while ((int)size > 0) {
		if (map)
			map_section(va, pa, MMU_SECTION_SIZE, SECTION_ATTR_DEVICE);
		else
			unmap_section(va, pa, MMU_SECTION_SIZE);
		va += MMU_SECTION_SIZE;
		pa += MMU_SECTION_SIZE;
		size -= MMU_SECTION_SIZE;
	}

	return 0;
}
#endif

static int memory_test_check_abort(char abort_key)
{
#if defined(MEM_TEST_LOOP)
	if (serial_tstc() && serial_getc() == abort_key)
		return 1;
#endif
	return 0;
}

static int memory_test_range(uint32_t *addr, uint32_t size)
{
	uint32_t *temp;
	int i, ret = 0;
	u32 data = 0;

#if defined(MEM_TEST_VERBOSE)
	printf("Testing memory range 0x%016llx size 0x%08x...", (u64)(uintptr_t)addr, size);
#endif

	for (temp = addr, i = 0; i < size/sizeof(uint32_t); i++) {
		if(IS_ADDR_IN_PAGETBL_RANGE(temp))
			temp++;
		else
			*temp++ = i;
	}

	for (temp = addr, i = 0; i < size/sizeof(uint32_t); i++) {
		if(IS_ADDR_IN_PAGETBL_RANGE(temp))
			temp++;
		else {
			data = *temp++;
			if (data != i)
				break;
		}
	}

	if (i != size/sizeof(uint32_t)) {
		printf("Memory test failed at 0x%p read back 0x%x expected 0x%x\n",
		       addr + i, data, i);
		ret = -1;
	}

#if defined(MEM_TEST_VERBOSE)
	if (!ret)
		printf("PASS\n");
#endif

	return ret;
}

/* return 1 if there is error, 0 no error.  memsize in MB */
static int memc_memory_test(uint32_t memsize)
{
	uint32_t *addr;
	int ret = 0;
	u64 total_size, interval_size, lower_size;
#ifdef CONFIG_ARMV7_LPAE
	phys_addr_t pa;
	u32 map_size;
#endif
#if defined(MEM_TEST_LOOP)
	int loop = 0;
#endif

#if defined(MEM_TEST_STOP_WDT) && defined(CONFIG_WATCHDOG)
	wdt_stop_all();
	printf("watchdog stopped\n");
#endif

#if defined(MEM_TEST_LOOP)
	printf("Testing %dMB memory in loops..\n",  memsize);
test_start:
	printf("Loop %d press %c key to stop after test loop is done\n",
	       loop, MEM_TEST_ABORT_KEY);
#endif

	total_size = ((uint64_t) (memsize)) << 20;
	interval_size = MEM_TEST_INTERVAL;

	if (total_size > CFG_PHYS_SDRAM_1_SIZE)
		lower_size = CFG_PHYS_SDRAM_1_SIZE;
	else
		lower_size = total_size;

	if (interval_size > lower_size)
		interval_size = lower_size;

	addr = (uint32_t *)CFG_SYS_SDRAM_BASE;
	while ((uintptr_t)addr < lower_size) {
		/* coverity[var_deref_model] - CID 47257 */
		ret |= memory_test_range(addr, MEM_TEST_SIZE);
		addr = (void *)addr + interval_size;
		if (memory_test_check_abort(MEM_TEST_ABORT_KEY))
			goto test_done;
	}

#if defined(MEM_TEST_LAST_RANGE)
	/* test the last range in the lower ddr range */
	addr = (void *)addr - MEM_TEST_SIZE;
	/* coverity[var_deref_model] - CID 47257 */
	ret |= memory_test_range(addr, MEM_TEST_SIZE);
	if (memory_test_check_abort(MEM_TEST_ABORT_KEY))
		goto test_done;
#endif

#if defined(CFG_PHYS_SDRAM_2)
	if (total_size > CFG_PHYS_SDRAM_1_SIZE) {
#ifdef CONFIG_ARMV7_LPAE
		pa = CFG_PHYS_SDRAM_2;
		addr = (uint32_t *)VIRT_SDRAM_2_ADDR;
		if (MEM_TEST_SIZE & (MMU_SECTION_SIZE - 1))
			map_size = ((MEM_TEST_SIZE / MMU_SECTION_SIZE) + 1) * MMU_SECTION_SIZE;
		else
			map_size = MEM_TEST_SIZE;
#else
		addr = (uint32_t *)CFG_PHYS_SDRAM_2;
#endif
		total_size -= CFG_PHYS_SDRAM_1_SIZE;
		while ((int64_t)total_size) {
#ifdef CONFIG_ARMV7_LPAE
			map_test_range((u32)addr, pa, map_size, 1);
#endif
			ret |= memory_test_range(addr, MEM_TEST_SIZE);
			total_size -= interval_size;
#ifdef CONFIG_ARMV7_LPAE
			map_test_range((u32)addr, pa, map_size, 0);
			pa += interval_size;
#else
			addr = (void *)addr + interval_size;
#endif
			if (memory_test_check_abort(MEM_TEST_ABORT_KEY))
				goto test_done;
		}

#if defined(MEM_TEST_LAST_RANGE)
		/* test the last range in the ddr */
#ifdef CONFIG_ARMV7_LPAE
		pa -= map_size;
		map_test_range((u32)addr, pa, map_size, 1);
		addr = (void *)addr + (map_size - MEM_TEST_SIZE);
#else
		addr = (void *)addr - MEM_TEST_SIZE;
#endif
		ret |= memory_test_range(addr, MEM_TEST_SIZE);
#ifdef CONFIG_ARMV7_LPAE
		addr = (void *)addr - (map_size - MEM_TEST_SIZE);
		map_test_range((u32)addr, pa, map_size, 0);
#endif
#endif
	}
#endif

#if defined(MEM_TEST_LOOP)
	if (!memory_test_check_abort(MEM_TEST_ABORT_KEY))
		goto test_start;
#endif

test_done:
	if (!ret)
		printf("DDR test done successfully\n");
	else {
		ret = -2;
	}

	return ret;
}


int ddr_init_dpfe(ddr_init_param * ddrinit_params)
{
	uint32_t memcfg, ddr_size;
	int is_safemode, ret;
	uint8_t *seg_buf = NULL;
	int seg_id, last_seg;
	dpfe_seg_param seg_params;
	dpfe_param dpfe_params;
	dpfe_func run_dpfe;
	load_dpfe_seg_fun load_dpfe_segment_p = load_dpfe_segment;
	load_mhs_info_fun load_mhs_info_fun_p = load_dpfe_mhs_info;
	u8 mhs_buf[DPFE_MAX_MHS_INFO_SIZE];

	memset(&dpfe_params, 0x0, sizeof(dpfe_param));
	if (IS_JTAG_LOADED(boot_params))
	{
		load_dpfe_segment_p = load_dpfe_segment_stub;
		load_mhs_info_fun_p = load_dpfe_mhs_info_stub;
	}

	is_safemode = ddrinit_params->safe_mode;
	memcfg = ddrinit_params->mcb_sel;

	seg_buf = (void *)ddrinit_params->dpfe_segbuf;
	run_dpfe = (dpfe_func)ddrinit_params->dpfe_stdalone;

	dpfe_params.mcb = (uint32_t *) ddrinit_params->mcb;
#ifdef CONFIG_BCMBCA_DDRC_SCRAMBLER
	dpfe_params.seed = ddrinit_params->seed;
	dpfe_params.scramble_enable = ddrinit_params->scramble_enable;
	dpfe_params.unscram_addr = ddrinit_params->unscram_addr;
	dpfe_params.unscram_size = ddrinit_params->unscram_size;
#endif
	dpfe_params.ddr_size = &ddr_size;
	dpfe_params.seg_param = &seg_params;
	dpfe_params.dpfe_option = 0;

	if (is_safemode)
		dpfe_params.dpfe_option |= DPFE_OPTION_SAFEMODE;

	seg_id = last_seg = 0;
	dpfe_params.dpfe_option |= DPFE_OPTION_SEG_FIRST;

	memset(mhs_buf, 0x0, DPFE_MAX_MHS_INFO_SIZE);
	dpfe_params.mhs_buf = mhs_buf;
	dpfe_params.mhs_size = DPFE_MAX_MHS_INFO_SIZE;
	if (load_mhs_info_fun_p(&dpfe_params, memcfg) < 0) {
		printf("failed to load dpfe mhs info!\n");
		return -1;
	}

	seg_params.seg_buf = seg_buf;
	seg_params.mcb_sel = memcfg;
	seg_params.buf_size = CONFIG_DPFE_SEGSIZE;;
  
	while (!last_seg) {
		seg_params.seg_id = seg_id;
		last_seg = load_dpfe_segment_p(&seg_params);
		if (last_seg < 0) {
			printf("failed to load dpfe segment %d!\n", seg_id);
			return -1;
		}
		if (last_seg)
			dpfe_params.dpfe_option |= DPFE_OPTION_SEG_LAST;

		ret = run_dpfe(&dpfe_params);
		if (ret < 0) {
			return -1;
		}

		if (ret > 0) {
			printf("shmoo finish early at segment %d!\n", seg_id);
			break;
		}

		dpfe_params.dpfe_option &= ~DPFE_OPTION_SEG_MASK;
		seg_id++;
	}

	/* make sure configure register write are really carried over to target block */
	__asm__ __volatile__("dsb	sy");
	__asm__ __volatile__("isb");


	/* get the ddr size in mega bytes */
	if (ddrinit_params->ddr_size != NULL)
		*ddrinit_params->ddr_size = ddr_size;

#if defined(STOP_AFTER_DDR_INIT)
	printf("DDR init done ddr_size: %dMB\n", ddr_size);
	printf("press any key to continue\n");
	while (!serial_tstc())
		;
	printf("continue to memory test\n");
#endif

	/* Make sure it is configured size is not larger the actual size */
	if (is_safemode == 0) {
		if (memc_alias_test(ddr_size)) {
			printf
			    ("\nMemory alias detected. Probably wrong memory size is specified or memory subsystem not working\n");
			return -3;
		}
	}

	if ((ret = memc_memory_test(ddr_size)))
		return ret;

	return ret;
}
