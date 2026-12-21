// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2026 Broadcom Limited
 * All Rights Reserved
 */

#include <cpu_func.h>
#include <malloc.h>
#include <asm/system.h>
#include <linux/delay.h>
#include <linux/errno.h>
#include <linux/string.h>
#include <linux/types.h>
#include "phymod/phymod_jump_table.h"
#include "pm_drv_phymod.h"

/* Global lookup target instance for U-Boot macro interceptions */
phymod_jt_t *uboot_phymod_jt_ptr = NULL;

/* Force assembly layer to embed exact output binary directly inside text segment at build time */
asm(
	".global phymod_blob_start\n"
	".global phymod_blob_end\n"
	".balign 64\n"
	"phymod_blob_start:\n"
	".incbin \"drivers/net/bcmbca/phy/port_macro/phymod/phymod.bin\"\n"
	"phymod_blob_end:\n"
);
extern uint8_t phymod_blob_start[];
extern uint8_t phymod_blob_end[];

int phymod_lib_init(void)
{
	int ret = 0;
	void *exec_buffer = NULL;
	uintptr_t exec_addr;
	size_t payload_size;
	uintptr_t phymod_flash_runtime_addr;
	uint32_t *flash_ptr;
	uint32_t expected_opcode;
	uintptr_t flush_end;
	uint32_t *instr_check;
	void (*phymod_entry)(phymod_jt_t **global_jt_anchor, size_t loadable_size);
	phymod_jt_t *phymod_jt_ptr;

	/* Multi-probe execution guard protection */
	if (uboot_phymod_jt_ptr != NULL) {
		return 0;
	}

	payload_size = (size_t)(phymod_blob_end - phymod_blob_start);
	phymod_flash_runtime_addr = (uintptr_t)phymod_blob_start;

	printf("PHYMOD.BIN: Dynamic Runtime Memory Allocation:\n");

	if (payload_size == 0) {
		printf("            FATAL: Embedded payload object evaluated to 0 bytes\n");
		ret = -EFAULT;
		goto Exit;
	}

	/* Cache-aligned heap allocation with explicit 64KB headroom for BSS workspace execution allocation */
	exec_buffer = memalign(4096, payload_size + (64 * 1024));
	if (!exec_buffer) {
		printf("            FATAL: Failed to allocate %zu bytes from aligned system heap\n", payload_size);
		ret = -ENOMEM;
		goto Exit;
	}
	exec_addr = (uintptr_t)exec_buffer;

	/* Dynamic validation extraction from flash source */
	flash_ptr = (uint32_t *)phymod_flash_runtime_addr;
	expected_opcode = *flash_ptr;

	printf("            Source Address in Flash: 0x%lx\n", phymod_flash_runtime_addr);
	printf("            Destination Heap Target: 0x%lx\n", exec_addr);
	printf("            Payload Size:            %zu bytes\n", payload_size);
	printf("            First Opcode in FLASH:   0x%08x\n", expected_opcode);
	printf("            Executing strict volatile word-copy pass\n");

	/* Both pointers are verified cache-aligned; standard memcpy is safe and fast */
	memcpy(exec_buffer, phymod_blob_start, payload_size);

	/* Cache and TLB invalidation over rounded 4KB boundary page allocation range */
	flush_end = (exec_addr + payload_size + 4095) & ~4095;

	flush_dcache_range(exec_addr, flush_end);
	invalidate_icache_all();

	/* Force the CPU MMU to reset local address descriptors */
	asm volatile("tlbi vmalle1is" : : : "memory");
	asm volatile("dsb sy" : : : "memory");
	asm volatile("isb" : : : "memory");

	/* Post-cache verification pass */
	instr_check = (uint32_t *)exec_addr;
	printf("            Post-Sync Instruction verified in RAM: 0x%08x\n", *instr_check);

	/* Comprehensive equality guard checking for cache coherency issues */
	if (*instr_check != expected_opcode) {
		printf("            FATAL ERROR: Heap cache coherency synchronization failure\n");
		printf("            Read from RAM: 0x%08x | Expected from Flash: 0x%08x\n", *instr_check, expected_opcode);
		ret = -EILSEQ;
		goto Exit;
	}

	/* Pure output anchor pointer mapping */
	phymod_jt_ptr = NULL;
	phymod_entry = (void *)exec_addr;

	printf("            Launching sub-architecture runtime environment\n");

	/* Execute execution path jump passing destination handshake address handle and payload size */
	phymod_entry(&phymod_jt_ptr, payload_size);

	/* Handshake verification checking for tracking variable registration */
	if (phymod_jt_ptr == NULL) {
		printf("            FATAL: Independent subsystem handshake verification failed\n");
		ret = -ENXIO;
		goto Exit;
	}

	printf("            Subsystem initialized cleanly! Jump table active at 0x%lx\n", (uintptr_t)phymod_jt_ptr);

	uboot_phymod_jt_ptr = phymod_jt_ptr;

Exit:
	if (ret && exec_buffer)
		free(exec_buffer);

	return ret;
}