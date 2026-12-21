// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2026 Broadcom Limited
 * All Rights Reserved
 */

#ifndef __PHYMOD_JUMP_TABLE_H__
#define __PHYMOD_JUMP_TABLE_H__

#include <linux/types.h>
#include <phymod/phymod.h>
#include <phymod/phymod_definitions.h>
#include <phymod/phymod_dispatch.h>
#include <phymod/phymod_diagnostics_dispatch.h>

/* =========================================================================
 * TYPE DEFINITIONS & FORWARD DECLARATIONS
 * ========================================================================= */
typedef unsigned short err_code_t;

/* Low-level Merlin7 core access functions */
err_code_t merlin7_tsc_acc_mwr_reg_u8(phymod_access_t *pa, uint16_t addr, uint16_t mask, uint8_t shift, uint8_t val);
err_code_t merlin7_lane_hard_soft_reset_release(phymod_access_t *pa, uint32_t enable);
err_code_t merlin7_tsc_display_config(phymod_access_t *pa);
err_code_t merlin7_tsc_display_state(phymod_access_t *pa);
err_code_t merlin7_tsc_display_diag_data(phymod_access_t *pa, uint16_t mode);

/* Low-level Blackhawk7 core access functions */
err_code_t blackhawk7_l8p2_acc_mwr_reg_u8(phymod_access_t *pa, uint16_t addr, uint16_t mask, uint8_t shift, uint8_t val);
err_code_t blackhawk7_l8p2_lane_hard_soft_reset_release(phymod_access_t *pa, uint32_t enable);
err_code_t blackhawk7_l8p2_display_config(phymod_access_t *pa);
err_code_t blackhawk7_l8p2_display_state(phymod_access_t *pa);
err_code_t blackhawk7_l8p2_display_diag_data(phymod_access_t *pa, uint16_t mode);

/* =========================================================================
 * INTER-ARCHITECTURE JUMP TABLE STRUCTURE PACKING
 * ========================================================================= */
#pragma pack(push, 8)
typedef struct phymod_jt {
	/* Main SDK dispatch function pointer matrix */
	__dispatch__phymod_core_init_f						f_phymod_core_init;
	__dispatch__phymod_phy_init_f						f_phymod_phy_init;
	__dispatch__phymod_port_enable_set_f				f_phymod_port_enable_set;
	__dispatch__phymod_phy_interface_config_set_f		f_phymod_phy_interface_config_set;
	__dispatch__phymod_phy_speed_config_set_f			f_phymod_phy_speed_config_set;
	__dispatch__phymod_phy_link_status_get_f			f_phymod_phy_link_status_get;
	__dispatch__phymod_phy_media_type_tx_get_f			f_phymod_phy_media_type_tx_get;
	__dispatch__phymod_phy_tx_taps_default_get_f		f_phymod_phy_tx_taps_default_get;
	__dispatch__phymod_phy_lane_config_default_get_f	f_phymod_phy_lane_config_default_get;
	__dispatch__phymod_phy_power_set_f					f_phymod_phy_power_set;
	__dispatch__phymod_phy_serdes_power_set_f			f_phymod_phy_serdes_power_set;
	__dispatch__phymod_phy_loopback_set_f				f_phymod_phy_loopback_set;
	__dispatch__phymod_phy_loopback_get_f				f_phymod_phy_loopback_get;
	__dispatch__phymod_phy_tx_get_f						f_phymod_phy_tx_get;
	__dispatch__phymod_phy_tx_set_f						f_phymod_phy_tx_set;
	__dispatch__phymod_phy_prbs_config_set_f			f_phymod_phy_prbs_config_set;
	__dispatch__phymod_phy_prbs_enable_set_f			f_phymod_phy_prbs_enable_set;
	__dispatch__phymod_phy_prbs_status_get_f			f_phymod_phy_prbs_status_get;
	__dispatch__phymod_phy_interrupt_enable_set_f		f_phymod_phy_interrupt_enable_set;
	__dispatch__phymod_phy_interrupt_enable_get_f		f_phymod_phy_interrupt_enable_get;
	__dispatch__phymod_timesync_tx_info_get_f			f_phymod_timesync_tx_info_get;

	/* Infrastructure initialization utilities */
	int (*f_phymod_ts_fifo_status_t_init)(phymod_ts_fifo_status_t* status);
	int (*f_phymod_bus_t_init)(phymod_bus_t* bus);
	int (*f_phymod_core_access_t_init)(phymod_core_access_t* core);
	int (*f_phymod_phy_access_t_init)(phymod_phy_access_t* phy);
	int (*f_phymod_core_status_t_init)(phymod_core_status_t* status);
	int (*f_phymod_phy_speed_config_t_init)(phymod_phy_speed_config_t* speed_config);

	/* Base profile type managers */
	int (*f_phymod_core_init_config_t_init)(phymod_core_init_config_t *config);
	int (*f_phymod_phy_init_config_t_init)(phymod_phy_init_config_t *config);
	int (*f_phymod_phy_inf_config_t_init)(phymod_phy_inf_config_t *config);

	/* Merlin7 hardware translation layer hooks */
	err_code_t (*f_merlin7_tsc_acc_mwr_reg_u8)(phymod_access_t *pa, uint16_t addr, uint16_t mask, uint8_t shift, uint8_t val);
	err_code_t (*f_merlin7_lane_hard_soft_reset_release)(phymod_access_t *pa, uint32_t enable);
	err_code_t (*f_merlin7_tsc_display_config)(phymod_access_t *pa);
	err_code_t (*f_merlin7_tsc_display_state)(phymod_access_t *pa);
	err_code_t (*f_merlin7_tsc_display_diag_data)(phymod_access_t *pa, uint16_t mode);

	/* Blackhawk7 hardware translation layer hooks */
	err_code_t (*f_blackhawk7_l8p2_acc_mwr_reg_u8)(phymod_access_t *pa, uint16_t addr, uint16_t mask, uint8_t shift, uint8_t val);
	err_code_t (*f_blackhawk7_l8p2_lane_hard_soft_reset_release)(phymod_access_t *pa, uint32_t enable);
	err_code_t (*f_blackhawk7_l8p2_display_config)(phymod_access_t *pa);
	err_code_t (*f_blackhawk7_l8p2_display_state)(phymod_access_t *pa);
	err_code_t (*f_blackhawk7_l8p2_display_diag_data)(phymod_access_t *pa, uint16_t mode);
} phymod_jt_t;
#pragma pack(pop)

#ifndef COMPILING_PHYMOD_BIN

/* =========================================================================
 * NATIVE U-BOOT TRACKING & HIGH-SPEED INLINE TRANSLATION OVERRIDES
 * This entire segment vanishes when building the standalone library image
 * ========================================================================= */
extern phymod_jt_t *uboot_phymod_jt_ptr;

/* Inline execution wrappers mapping host driver paths directly to U-Boot jump vectors */
static inline int wrapper_phymod_core_init(const phymod_core_access_t* c, const phymod_core_init_config_t* i, const phymod_core_status_t* s) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_core_init) ? uboot_phymod_jt_ptr->f_phymod_core_init(c, i, s) : -1; }
static inline int wrapper_phymod_phy_init(const phymod_phy_access_t* p, const phymod_phy_init_config_t* i) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_phy_init) ? uboot_phymod_jt_ptr->f_phymod_phy_init(p, i) : -1; }
static inline int wrapper_phymod_port_enable_set(const phymod_phy_access_t* p, uint32_t e) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_port_enable_set) ? uboot_phymod_jt_ptr->f_phymod_port_enable_set(p, e) : -1; }
static inline int wrapper_phymod_phy_interface_config_set(const phymod_phy_access_t* p, uint32_t f, const phymod_phy_inf_config_t* c) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_phy_interface_config_set) ? uboot_phymod_jt_ptr->f_phymod_phy_interface_config_set(p, f, c) : -1; }
static inline int wrapper_phymod_phy_speed_config_set(const phymod_phy_access_t* p, const phymod_phy_speed_config_t* s, const phymod_phy_pll_state_t* o, phymod_phy_pll_state_t* n) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_phy_speed_config_set) ? uboot_phymod_jt_ptr->f_phymod_phy_speed_config_set(p, s, o, n) : -1; }
static inline int wrapper_phymod_phy_link_status_get(const phymod_phy_access_t* p, uint32_t* l) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_phy_link_status_get) ? uboot_phymod_jt_ptr->f_phymod_phy_link_status_get(p, l) : -1; }
static inline int wrapper_phymod_phy_media_type_tx_get(const phymod_phy_access_t* p, phymod_media_typed_t m, phymod_tx_t* t) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_phy_media_type_tx_get) ? uboot_phymod_jt_ptr->f_phymod_phy_media_type_tx_get(p, m, t) : -1; }
static inline int wrapper_phymod_phy_tx_taps_default_get(const phymod_phy_access_t* p, phymod_phy_signalling_method_t m, phymod_tx_t* t) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_phy_tx_taps_default_get) ? uboot_phymod_jt_ptr->f_phymod_phy_tx_taps_default_get(p, m, t) : -1; }
static inline int wrapper_phymod_phy_lane_config_default_get(const phymod_phy_access_t* p, phymod_phy_signalling_method_t m, phymod_firmware_lane_config_t* l) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_phy_lane_config_default_get) ? uboot_phymod_jt_ptr->f_phymod_phy_lane_config_default_get(p, m, l) : -1; }
static inline int wrapper_phymod_phy_power_set(const phymod_phy_access_t* p, const phymod_phy_power_t* pw) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_phy_power_set) ? uboot_phymod_jt_ptr->f_phymod_phy_power_set(p, pw) : -1; }
static inline int wrapper_phymod_phy_serdes_power_set(const phymod_phy_access_t* p, phymod_power_option_t o, phymod_power_mode_t m) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_phy_serdes_power_set) ? uboot_phymod_jt_ptr->f_phymod_phy_serdes_power_set(p, o, m) : -1; }
static inline int wrapper_phymod_phy_loopback_set(const phymod_phy_access_t* p, phymod_loopback_mode_t l, uint32_t e) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_phy_loopback_set) ? uboot_phymod_jt_ptr->f_phymod_phy_loopback_set(p, l, e) : -1; }
static inline int wrapper_phymod_phy_loopback_get(const phymod_phy_access_t* p, phymod_loopback_mode_t l, uint32_t* e) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_phy_loopback_get) ? uboot_phymod_jt_ptr->f_phymod_phy_loopback_get(p, l, e) : -1; }
static inline int wrapper_phymod_phy_tx_get(const phymod_phy_access_t* p, phymod_tx_t* t) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_phy_tx_get) ? uboot_phymod_jt_ptr->f_phymod_phy_tx_get(p, t) : -1; }
static inline int wrapper_phymod_phy_tx_set(const phymod_phy_access_t* p, const phymod_tx_t* t) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_phy_tx_set) ? uboot_phymod_jt_ptr->f_phymod_phy_tx_set(p, t) : -1; }

static inline int wrapper_phymod_phy_prbs_config_set(const phymod_phy_access_t* p, uint32_t f, const phymod_prbs_t* c) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_phy_prbs_config_set) ? uboot_phymod_jt_ptr->f_phymod_phy_prbs_config_set(p, f, c) : -1; }
static inline int wrapper_phymod_phy_prbs_enable_set(const phymod_phy_access_t* p, uint32_t f, uint32_t e) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_phy_prbs_enable_set) ? uboot_phymod_jt_ptr->f_phymod_phy_prbs_enable_set(p, f, e) : -1; }
static inline int wrapper_phymod_phy_prbs_status_get(const phymod_phy_access_t* p, uint32_t f, phymod_prbs_status_t* s) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_phy_prbs_status_get) ? uboot_phymod_jt_ptr->f_phymod_phy_prbs_status_get(p, f, s) : -1; }

static inline int wrapper_phymod_phy_interrupt_enable_set(const phymod_phy_access_t* p, phymod_interrupt_type_t t, uint32_t e) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_phy_interrupt_enable_set) ? uboot_phymod_jt_ptr->f_phymod_phy_interrupt_enable_set(p, t, e) : -1; }
static inline int wrapper_phymod_phy_interrupt_enable_get(const phymod_phy_access_t* p, phymod_interrupt_type_t t, uint32_t* e) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_phy_interrupt_enable_get) ? uboot_phymod_jt_ptr->f_phymod_phy_interrupt_enable_get(p, t, e) : -1; }
static inline int wrapper_phymod_timesync_tx_info_get(const phymod_phy_access_t* p, phymod_ts_fifo_status_t* t) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_timesync_tx_info_get) ? uboot_phymod_jt_ptr->f_phymod_timesync_tx_info_get(p, t) : -1; }

static inline int wrapper_phymod_ts_fifo_status_t_init(phymod_ts_fifo_status_t* s) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_ts_fifo_status_t_init) ? uboot_phymod_jt_ptr->f_phymod_ts_fifo_status_t_init(s) : -1; }
static inline int wrapper_phymod_bus_t_init(phymod_bus_t* b) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_bus_t_init) ? uboot_phymod_jt_ptr->f_phymod_bus_t_init(b) : -1; }
static inline int wrapper_phymod_core_access_t_init(phymod_core_access_t* c) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_core_access_t_init) ? uboot_phymod_jt_ptr->f_phymod_core_access_t_init(c) : -1; }
static inline int wrapper_phymod_phy_access_t_init(phymod_phy_access_t* p) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_phy_access_t_init) ? uboot_phymod_jt_ptr->f_phymod_phy_access_t_init(p) : -1; }
static inline int wrapper_phymod_core_status_t_init(phymod_core_status_t* s) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_core_status_t_init) ? uboot_phymod_jt_ptr->f_phymod_core_status_t_init(s) : -1; }
static inline int wrapper_phymod_phy_speed_config_t_init(phymod_phy_speed_config_t* c) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_phy_speed_config_t_init) ? uboot_phymod_jt_ptr->f_phymod_phy_speed_config_t_init(c) : -1; }
static inline int wrapper_phymod_core_init_config_t_init(phymod_core_init_config_t *c) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_core_init_config_t_init) ? uboot_phymod_jt_ptr->f_phymod_core_init_config_t_init(c) : -1; }
static inline int wrapper_phymod_phy_init_config_t_init(phymod_phy_init_config_t *c) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_phy_init_config_t_init) ? uboot_phymod_jt_ptr->f_phymod_phy_init_config_t_init(c) : -1; }
static inline int wrapper_phymod_phy_inf_config_t_init(phymod_phy_inf_config_t *c) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_phymod_phy_inf_config_t_init) ? uboot_phymod_jt_ptr->f_phymod_phy_inf_config_t_init(c) : -1; }

static inline err_code_t wrapper_merlin7_tsc_acc_mwr_reg_u8(phymod_access_t *pa, uint16_t a, uint16_t m, uint8_t sh, uint8_t v) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_merlin7_tsc_acc_mwr_reg_u8) ? uboot_phymod_jt_ptr->f_merlin7_tsc_acc_mwr_reg_u8(pa, a, m, sh, v) : -1; }
static inline err_code_t wrapper_merlin7_lane_hard_soft_reset_release(phymod_access_t *pa, uint32_t r) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_merlin7_lane_hard_soft_reset_release) ? uboot_phymod_jt_ptr->f_merlin7_lane_hard_soft_reset_release(pa, r) : -1; }
static inline err_code_t wrapper_merlin7_tsc_display_config(phymod_access_t *pa) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_merlin7_tsc_display_config) ? uboot_phymod_jt_ptr->f_merlin7_tsc_display_config(pa) : -1; }
static inline err_code_t wrapper_merlin7_tsc_display_state(phymod_access_t *pa) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_merlin7_tsc_display_state) ? uboot_phymod_jt_ptr->f_merlin7_tsc_display_state(pa) : -1; }
static inline err_code_t wrapper_merlin7_tsc_display_diag_data(phymod_access_t *pa, uint16_t m) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_merlin7_tsc_display_diag_data) ? uboot_phymod_jt_ptr->f_merlin7_tsc_display_diag_data(pa, m) : -1; }

static inline err_code_t wrapper_blackhawk7_l8p2_acc_mwr_reg_u8(phymod_access_t *pa, uint16_t a, uint16_t m, uint8_t sh, uint8_t v) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_blackhawk7_l8p2_acc_mwr_reg_u8) ? uboot_phymod_jt_ptr->f_blackhawk7_l8p2_acc_mwr_reg_u8(pa, a, m, sh, v) : -1; }
static inline err_code_t wrapper_blackhawk7_l8p2_lane_hard_soft_reset_release(phymod_access_t *pa, uint32_t r) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_blackhawk7_l8p2_lane_hard_soft_reset_release) ? uboot_phymod_jt_ptr->f_blackhawk7_l8p2_lane_hard_soft_reset_release(pa, r) : -1; }
static inline err_code_t wrapper_blackhawk7_l8p2_display_config(phymod_access_t *pa) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_blackhawk7_l8p2_display_config) ? uboot_phymod_jt_ptr->f_blackhawk7_l8p2_display_config(pa) : -1; }
static inline err_code_t wrapper_blackhawk7_l8p2_display_state(phymod_access_t *pa) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_blackhawk7_l8p2_display_state) ? uboot_phymod_jt_ptr->f_blackhawk7_l8p2_display_state(pa) : -1; }
static inline err_code_t wrapper_blackhawk7_l8p2_display_diag_data(phymod_access_t *pa, uint16_t m) { return (uboot_phymod_jt_ptr && uboot_phymod_jt_ptr->f_blackhawk7_l8p2_display_diag_data) ? uboot_phymod_jt_ptr->f_blackhawk7_l8p2_display_diag_data(pa, m) : -1; }

/* Redirection multiplexers forcing U-Boot driver calls into the wrapper layer */
#define phymod_core_init								wrapper_phymod_core_init
#define phymod_phy_init									wrapper_phymod_phy_init
#define phymod_port_enable_set							wrapper_phymod_port_enable_set
#define phymod_phy_interface_config_set					wrapper_phymod_phy_interface_config_set
#define phymod_phy_speed_config_set						wrapper_phymod_phy_speed_config_set
#define phymod_phy_link_status_get						wrapper_phymod_phy_link_status_get
#define phymod_phy_media_type_tx_get					wrapper_phymod_phy_media_type_tx_get
#define phymod_phy_tx_taps_default_get					wrapper_phymod_phy_tx_taps_default_get
#define phymod_phy_lane_config_default_get				wrapper_phymod_phy_lane_config_default_get
#define phymod_phy_power_set							wrapper_phymod_phy_power_set
#define phymod_phy_serdes_power_set						wrapper_phymod_phy_serdes_power_set
#define phymod_phy_loopback_set							wrapper_phymod_phy_loopback_set
#define phymod_phy_loopback_get							wrapper_phymod_phy_loopback_get
#define phymod_phy_tx_get								wrapper_phymod_phy_tx_get
#define phymod_phy_tx_set								wrapper_phymod_phy_tx_set
#define phymod_phy_prbs_config_set						wrapper_phymod_phy_prbs_config_set
#define phymod_phy_prbs_enable_set						wrapper_phymod_phy_prbs_enable_set
#define phymod_phy_prbs_status_get						wrapper_phymod_phy_prbs_status_get
#define phymod_phy_interrupt_enable_set					wrapper_phymod_phy_interrupt_enable_set
#define phymod_phy_interrupt_enable_get					wrapper_phymod_phy_interrupt_enable_get
#define phymod_timesync_tx_info_get						wrapper_phymod_timesync_tx_info_get
#define phymod_core_init_config_t_init					wrapper_phymod_core_init_config_t_init
#define phymod_phy_init_config_t_init					wrapper_phymod_phy_init_config_t_init
#define phymod_phy_inf_config_t_init					wrapper_phymod_phy_inf_config_t_init
#define phymod_ts_fifo_status_t_init					wrapper_phymod_ts_fifo_status_t_init
#define phymod_bus_t_init								wrapper_phymod_bus_t_init
#define phymod_core_access_t_init						wrapper_phymod_core_access_t_init
#define phymod_phy_access_t_init						wrapper_phymod_phy_access_t_init
#define phymod_core_status_t_init						wrapper_phymod_core_status_t_init
#define phymod_phy_speed_config_t_init					wrapper_phymod_phy_speed_config_t_init

#define merlin7_tsc_acc_mwr_reg_u8						wrapper_merlin7_tsc_acc_mwr_reg_u8
#define merlin7_lane_hard_soft_reset_release			wrapper_merlin7_lane_hard_soft_reset_release
#define merlin7_tsc_display_config						wrapper_merlin7_tsc_display_config
#define merlin7_tsc_display_state						wrapper_merlin7_tsc_display_state
#define merlin7_tsc_display_diag_data					wrapper_merlin7_tsc_display_diag_data

#define blackhawk7_l8p2_acc_mwr_reg_u8					wrapper_blackhawk7_l8p2_acc_mwr_reg_u8
#define blackhawk7_l8p2_lane_hard_soft_reset_release	wrapper_blackhawk7_l8p2_lane_hard_soft_reset_release
#define blackhawk7_l8p2_display_config					wrapper_blackhawk7_l8p2_display_config
#define blackhawk7_l8p2_display_state					wrapper_blackhawk7_l8p2_display_state
#define blackhawk7_l8p2_display_diag_data				wrapper_blackhawk7_l8p2_display_diag_data

#endif /* !COMPILING_PHYMOD_BIN */

/* =========================================================================
 * WORKSPACE INITIALIZATION HANDSHAKE INTERFACE
 * ========================================================================= */
void phymod_isolated_lib_init(phymod_jt_t **global_jt_anchor, size_t loadable_size);

#endif /* __PHYMOD_JUMP_TABLE_H__ */
