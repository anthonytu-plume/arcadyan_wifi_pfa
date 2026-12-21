/*
 * HND SiliconBackplane PMU support.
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
 * $Id: hndpmu.h 879640 2026-09-26 07:42:39Z $
 */

#ifndef _hndpmu_h_
#define _hndpmu_h_

#include <typedefs.h>
#include <osl_decl.h>
#include <siutils.h>
#include <sbchipc.h>

#define PMUREGADDR(pmur, member) (&(pmur)->member)

/* uses this enum instead of 'magic' values when writing to register pllcontrol_addr */
enum pmu_pll_ctrl_reg_e {
	PMU_PLL_CTRL_REG0	= 0,
	PMU_PLL_CTRL_REG1	= 1,
	PMU_PLL_CTRL_REG2	= 2,
	PMU_PLL_CTRL_REG3	= 3,
	PMU_PLL_CTRL_REG4	= 4,
	PMU_PLL_CTRL_REG5	= 5,
	PMU_PLL_CTRL_REG6	= 6,
	PMU_PLL_CTRL_REG7	= 7,
	PMU_PLL_CTRL_REG8	= 8,
	PMU_PLL_CTRL_REG9	= 9,
	PMU_PLL_CTRL_REG10	= 10,
	PMU_PLL_CTRL_REG11	= 11,
	PMU_PLL_CTRL_REG12	= 12,
	PMU_PLL_CTRL_REG13	= 13,
	PMU_PLL_CTRL_REG14	= 14,
	PMU_PLL_CTRL_REG15	= 15
};

enum si_pmu_clk_e {
	SI_PMU_CLK_XTAL = 0,
	SI_PMU_CLK_ILP,
	SI_PMU_CLK_ALP,
	SI_PMU_CLK_CPU,
	SI_PMU_CLK_MEM,
	SI_PMU_CLK_BACKPLANE
};

/* 1MHz lpo enable */
#ifdef BCM_FASTLPO
	#define FASTLPO_ENAB()	(TRUE)
#else
	#define FASTLPO_ENAB()	(FALSE)
#endif

extern void si_pmu_init(si_t *sih, osl_t *osh);
extern void si_pmu_chip_init(si_t *sih, osl_t *osh);
extern void si_pmu_pll_init(si_t *sih, osl_t *osh, uint32 xtalfreq);
extern void si_pmu_res_init(si_t *sih, osl_t *osh);
extern void si_pmu_swreg_init(si_t *sih, osl_t *osh);

/** returns [Hz] units */
extern uint32 si_pmu_get_clock(si_t *sih, osl_t *osh, enum si_pmu_clk_e clk_type);

extern void si_pmu_ilp_clock_set(uint32 cycles);

extern void si_pmu_set_ldo_voltage(si_t *sih, osl_t *osh, uint8 ldo, uint8 voltage);
extern uint16 si_pmu_fast_pwrup_delay(si_t *sih, osl_t *osh);
extern void si_pmu_pllupd(si_t *sih);
extern void si_pmu_spuravoid(si_t *sih, osl_t *osh, uint8 spuravoid);
extern bool si_pmu_is_otp_powered(si_t *sih, osl_t *osh);
extern uint32 si_pmu_measure_alpclk(si_t *sih, osl_t *osh);

extern uint32 si_pmu_chipcontrol(si_t *sih, uint reg, uint32 mask, uint32 val);
#define si_pmu_regcontrol si_pmu_vreg_control /* prevents build err because of usage in PHY */
extern uint32 si_pmu_vreg_control(si_t *sih, uint reg, uint32 mask, uint32 val);

extern int si_pmu_openloop_cal(si_t *sih, uint16 currtemp);

#ifndef WLTEST
extern int si_pmu_min_res_otp_pu_set(si_t *sih, osl_t *osh, bool on);
#endif /* !WLTEST */

extern uint32 si_pmu_pllcontrol(si_t *sih, enum pmu_pll_ctrl_reg_e reg, uint32 mask, uint32 val);

extern void si_pmu_otp_power(si_t *sih, osl_t *osh, bool on, uint32* min_res_mask);

extern int si_pmu_wait_for_steady_state(si_t *sih, osl_t *osh);
extern bool si_pmu_mac_rsrc_req_aux_present(si_t *sih);
extern void si_pmu_set_mac_rsrc_req(si_t *sih, int macunit);

extern uint32 si_pmu_get_res_state(si_t *sih);
extern bool si_pmu_is_slice_powered(si_t *sih, uint slice, uint32 *res_state);

/* 6719 PMU res_state bitmask for slice1 power domain (bits 19-22) */
#define PMU_RES_STATE_6719_SC1_MASK \
	((1u << RES6719_SR_CLK_STABLE_SC1) | \
	 (1u << RES6719_SR_SAVE_SC1) | \
	 (1u << RES6719_SR_SLEEP_SC1) | \
	 (1u << RES6719_WL_CORE_RDY_SC1))

/* 6719 PMU res_state bitmask for slice0 power domain (bits 16-18) */
#define PMU_RES_STATE_6719_SC0_MASK \
	((1u << RES6719_SR_CLK_STABLE) | \
	 (1u << RES6719_SR_SAVE) | \
	 (1u << RES6719_SR_SLEEP))

extern void si_pmu_fis_setup(si_t *sih);
extern void si_pmu_fis_res_table_setup(si_t *sih);
extern void si_pmu_fis_watchdog_timer_setup(si_t *sih, uint32 timer_val);
extern void si_pmu_fis_trigger_by_pmu(si_t *sih);
extern void si_pmu_fis_reset_fis_status(si_t *sih);
extern bool si_pmu_fis_is_fis_done_bit(si_t *sih);
extern void si_pmu_fis_reg_dump(si_t *sih);
extern void si_pmu_fis_save_res_masks(si_t *sih, uint32 *min_mask, uint32 *max_mask);
extern int si_pmu_fis_restore_res_masks(si_t *sih, uint32 min_mask, uint32 max_mask);

#endif /* _hndpmu_h_ */
