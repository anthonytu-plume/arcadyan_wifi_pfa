// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2026 Broadcom Limited
 * All Rights Reserved
 */

#define PHYMOD_EXPORT_PLANE
#include <stdarg.h>
#include <phymod_jump_table.h>
#include "phymod_got_cookie.h"

/* =========================================================================
 * STANDALONE PROTOTYPES
 * Explicitly declare memory primitives to satisfy strict compiler checking
 * ========================================================================= */
void *memset(void *s, int c, size_t n);
void *memcpy(void *dest, const void *src, size_t n);

/* =========================================================================
 * GLOBAL WORKSPACE REGISTRY
 * ========================================================================= */
phymod_jt_t *phymod_jt_ptr = NULL;
phymod_jt_t phymod_production_jt;

/* =========================================================================
 * CORE LIBRARY INITIALIZATION ENTRY POINT
 * ========================================================================= */
__attribute__((section(".text.first")))
void phymod_isolated_lib_init(phymod_jt_t **global_jt_anchor, size_t loadable_size)
{
	uintptr_t base_offset;
	size_t exact_words;
	size_t max_runtime_limit;
	uintptr_t *scan;
	uintptr_t *got_start = NULL;
	uintptr_t *got_end = NULL;
	extern uint8_t __bss_start[];
	extern uint8_t __bss_end[];
	size_t bss_size;
	extern __phymod__dispatch__t__ phymod_tsce7_driver;
	extern __phymod__dispatch__t__ phymod_tscbh_gen2_driver;
	extern __phymod__dispatch__t__* __phymod__dispatch__[];
	size_t total_slots = sizeof(__phymod__dispatch__t__) / sizeof(void *);
	uintptr_t *entry;
	volatile uintptr_t *handshake_gate;

	/* Enforce compile-time structure verification to catch unexpected upstream SDK modifications */
	_Static_assert(sizeof(__phymod__dispatch__t__) % sizeof(void *) == 0,
		"FATAL: Dispatch structure layout violates pure pointer matrix alignment constraints");

	/* Ensure we have a valid output pointer destination from the host */
	if (global_jt_anchor == NULL)
		return;

	/* Calculate active RAM execution offset via PC-relative addressing */
	__asm__ volatile (
		"adr %0, phymod_isolated_lib_init\n\t"
		: "=r" (base_offset)
	);

	/* Determine scanning and relocation limits completely through functional parameters */
	exact_words = loadable_size / 8;
	max_runtime_limit = loadable_size + (64 * 1024);

	/* =========================================================================
	 * STEP 1: SYMBOL-FREE COOKIE SCANNING PASS
	 * Resolves table space boundaries entirely through local registers
	 * ========================================================================= */
	scan = (uintptr_t *)base_offset;
	for (size_t idx = 0; idx < exact_words; idx++) {
		if (scan[idx] == (uintptr_t)PHYMOD_GOT_BEGIN_COOKIE) {
			got_start = &scan[idx + 1];
		}
		if (scan[idx] == (uintptr_t)PHYMOD_GOT_END_COOKIE) {
			got_end = &scan[idx];
			break;
		}
	}

	/* Enforce strict safety gate aborting early if metadata signatures are missing */
	if (got_start == NULL || got_end == NULL) {
		return;
	}

	/* Execute the relocation pass across the discovered table range boundaries */
	while (got_start < got_end) {
		uintptr_t value = *got_start;
		if (value > 0 && value < max_runtime_limit) {
			*got_start = value + base_offset;
		}
		got_start++;
	}

	/* =========================================================================
	 * STEP 2: SAFE BSS ZERO-INITIALIZATION PASS
	 * The GOT is now live and symbols are safe for clearing uninitialized data
	 * ========================================================================= */
	bss_size = (uintptr_t)__bss_end - (uintptr_t)__bss_start;
	if (bss_size > 0) {
		memset(__bss_start, 0, bss_size);
	}

	/* =========================================================================
	 * STEP 3: DEEP STRUCTURAL TREE-WALK RELOCATION
	 * Lower bound raised to 4096 to safely ignore enums, counters, and small flags
	 * ========================================================================= */

	/* Relocate TSCE7 driver table */
	entry = (uintptr_t *)&phymod_tsce7_driver;
	for (size_t i = 0; i < total_slots; i++) {
		if (entry[i] >= 4096 && entry[i] < max_runtime_limit && (entry[i] & 0x3) == 0) {
			entry[i] += base_offset;
		}
	}

	/* Relocate TSCBH Gen2 lane driver table */
	entry = (uintptr_t *)&phymod_tscbh_gen2_driver;
	for (size_t i = 0; i < total_slots; i++) {
		if (entry[i] >= 4096 && entry[i] < max_runtime_limit && (entry[i] & 0x3) == 0) {
			entry[i] += base_offset;
		}
	}

	/* Sweep and rebase the master registry lookup array elements */
	for (size_t i = 0; i < phymodDispatchTypeCount; i++) {
		uintptr_t dispatch_table_ptr = (uintptr_t)__phymod__dispatch__[i];
		if (dispatch_table_ptr >= 4096 && dispatch_table_ptr < max_runtime_limit && (dispatch_table_ptr & 0x3) == 0) {
			__phymod__dispatch__[i] = (__phymod__dispatch__t__ *)(dispatch_table_ptr + base_offset);
		}
	}

	__phymod__dispatch__[phymodDispatchTypeTsce7]      = &phymod_tsce7_driver;
	__phymod__dispatch__[phymodDispatchTypeTscbh_gen2] = &phymod_tscbh_gen2_driver;

	/* =========================================================================
	 * STEP 4: POPULATE PRODUCTION JUMP TABLE
	 * ========================================================================= */
	phymod_production_jt.f_phymod_core_init                     = phymod_core_init;
	phymod_production_jt.f_phymod_phy_init                      = phymod_phy_init;
	phymod_production_jt.f_phymod_port_enable_set               = phymod_port_enable_set;
	phymod_production_jt.f_phymod_phy_interface_config_set      = phymod_phy_interface_config_set;
	phymod_production_jt.f_phymod_phy_speed_config_set          = phymod_phy_speed_config_set;
	phymod_production_jt.f_phymod_phy_link_status_get           = phymod_phy_link_status_get;
	phymod_production_jt.f_phymod_phy_media_type_tx_get         = phymod_phy_media_type_tx_get;
	phymod_production_jt.f_phymod_phy_tx_taps_default_get       = phymod_phy_tx_taps_default_get;
	phymod_production_jt.f_phymod_phy_lane_config_default_get   = phymod_phy_lane_config_default_get;
	phymod_production_jt.f_phymod_phy_power_set                 = phymod_phy_power_set;
	phymod_production_jt.f_phymod_phy_serdes_power_set          = phymod_phy_serdes_power_set;
	phymod_production_jt.f_phymod_phy_loopback_set              = phymod_phy_loopback_set;
	phymod_production_jt.f_phymod_phy_loopback_get              = phymod_phy_loopback_get;
	phymod_production_jt.f_phymod_phy_tx_get                    = phymod_phy_tx_get;
	phymod_production_jt.f_phymod_phy_tx_set                    = phymod_phy_tx_set;
	phymod_production_jt.f_phymod_phy_prbs_config_set           = phymod_phy_prbs_config_set;
	phymod_production_jt.f_phymod_phy_prbs_enable_set           = phymod_phy_prbs_enable_set;
	phymod_production_jt.f_phymod_phy_prbs_status_get           = phymod_phy_prbs_status_get;
	phymod_production_jt.f_phymod_phy_interrupt_enable_set      = phymod_phy_interrupt_enable_set;
	phymod_production_jt.f_phymod_phy_interrupt_enable_get      = phymod_phy_interrupt_enable_get;
	phymod_production_jt.f_phymod_timesync_tx_info_get          = phymod_timesync_tx_info_get;

	phymod_production_jt.f_phymod_ts_fifo_status_t_init         = phymod_ts_fifo_status_t_init;
	phymod_production_jt.f_phymod_bus_t_init                    = phymod_bus_t_init;
	phymod_production_jt.f_phymod_core_access_t_init            = phymod_core_access_t_init;
	phymod_production_jt.f_phymod_phy_access_t_init             = phymod_phy_access_t_init;
	phymod_production_jt.f_phymod_core_status_t_init            = phymod_core_status_t_init;
	phymod_production_jt.f_phymod_phy_speed_config_t_init       = phymod_phy_speed_config_t_init;

	phymod_production_jt.f_phymod_core_init_config_t_init       = phymod_core_init_config_t_init;
	phymod_production_jt.f_phymod_phy_init_config_t_init        = phymod_phy_init_config_t_init;
	phymod_production_jt.f_phymod_phy_inf_config_t_init         = phymod_phy_inf_config_t_init;

	phymod_production_jt.f_merlin7_tsc_acc_mwr_reg_u8           = merlin7_tsc_acc_mwr_reg_u8;
	phymod_production_jt.f_merlin7_lane_hard_soft_reset_release = merlin7_lane_hard_soft_reset_release;
	phymod_production_jt.f_merlin7_tsc_display_config           = merlin7_tsc_display_config;
	phymod_production_jt.f_merlin7_tsc_display_state            = merlin7_tsc_display_state;
	phymod_production_jt.f_merlin7_tsc_display_diag_data        = merlin7_tsc_display_diag_data;

	phymod_production_jt.f_blackhawk7_l8p2_acc_mwr_reg_u8       = blackhawk7_l8p2_acc_mwr_reg_u8;
	phymod_production_jt.f_blackhawk7_l8p2_lane_hard_soft_reset_release = blackhawk7_l8p2_lane_hard_soft_reset_release;
	phymod_production_jt.f_blackhawk7_l8p2_display_config       = blackhawk7_l8p2_display_config;
	phymod_production_jt.f_blackhawk7_l8p2_display_state        = blackhawk7_l8p2_display_state;
	phymod_production_jt.f_blackhawk7_l8p2_display_diag_data    = blackhawk7_l8p2_display_diag_data;

	phymod_jt_ptr = &phymod_production_jt;

	/* Write the live table RAM location directly into the handshake anchor */
	handshake_gate = (volatile uintptr_t *)global_jt_anchor;
	*handshake_gate = (uintptr_t)&phymod_production_jt;

	/* Hardware memory barrier ensuring global visibility across architectures */
	__asm__ volatile ("dmb sy" : : : "memory");
}
