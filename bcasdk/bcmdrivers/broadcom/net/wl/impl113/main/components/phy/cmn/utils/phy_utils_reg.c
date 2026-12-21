/*
 * PHY utils - register access functions.
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: phy_utils_reg.c 877494 2026-08-17 21:04:17Z $
 */

#include <typedefs.h>
#include <bcmdefs.h>
#include <bcmdevs.h>
#include <osl.h>
#include <bcmutils.h>
#include <d11.h>

#include <wlc_phyreg_ac.h>
#include <phy_utils_reg.h>
#ifdef FAKECHAN
#include <phy_fake_reg.h>
#include <phy_dbg.h>
#endif /* FAKECHAN */
#include <hndsoc.h>
#include <phy_ac_info.h>
#if defined(PHY_DIRECT_ACCESS) || defined(RADIO_DIRECT_ACCESS)
#include <bcm_uma.h>
#endif /* PHY_DIRECT_ACCESS || RADIO_DIRECT_ACCESS */

#include <wlc_iocv_reg.h>

#include <pci_core.h>
#include <hndpci.h>
#include <pcicfg.h>

#include <sbchipc.h>
#include <hndchipc.h>

#define P1C_PHYREG_VIA_TABLE

/* PHY table access registers (FIFO-style, 0x000d-0x0011).
 * These registers have side effects (auto-increment, FIFO consume)
 * so debug readback must NOT be done on them.  However, normal
 * UMA direct writes/reads are safe -- the PHY table engine sees
 * the same AXI transaction as the indirect MAC path.
 */
#define PHY_IS_TABLE_REG(addr) \
	((addr) >= 0x000du && (addr) <= 0x0011u)

#ifdef PHY_DIRECT_ACCESS

#define PHY_DA_DEBUG			0

#if PHY_DA_DEBUG
static uint32 phy_da_read_count;
static uint32 phy_da_write_count;
static uint32 phy_da_mod_count;
static uint32 phy_da_mismatch_count;
#define PHY_DA_LOG_LIMIT		500
#endif /* PHY_DA_DEBUG */

#define PHY_IHRP_SPACE_OFFSET		0xE0000
#define PHY_IHRP_SPACE_OFFSET_REV141	0xF8000
#define PHY_IHRP_OFFSET_FOR_REV(corerev) \
	(D11REV_GE((corerev), 141) ? \
		PHY_IHRP_SPACE_OFFSET_REV141 : \
		PHY_IHRP_SPACE_OFFSET)
#define PHY_REG_COUNT			0x4000u
#define PHY_REG_WINDOW_SIZE \
	(PHY_REG_COUNT * sizeof(uint16))
#define PHY_DIRECT_BCAST_BIT		0x4000u
#define PHY_DIRECT_BCAST_END		0x8000u
#define PHY_DIRECT_CORE_OFFSET		0x200u

/* Set to 1 to route broadcast PHY reg writes via UMA direct
 * access.  Set to 0 to fall back to the indirect MAC path
 * for broadcast addresses (0x4000-0x7FFF).
 */
#define PHY_DIRECT_BCAST_ENABLE		1

#if PHY_DIRECT_BCAST_ENABLE
/*
 * Per-core (PATH) register address ranges for BCM6718A0 (phy_rev 139).
 * Extracted from:
 *   /projects/BCM6718/gallery_frontend_A0_hm1p5p4_TOP_ECO12/
 *   design/dot11acphy/doc/dot11acphy_regs.csv
 *
 * Broadcast writes to these registers must be replicated
 * to each core at base + core * 0x200.
 * Common registers (not in this table) are written once
 * at the base address only.
 *
 * WARNING: This table is chip-specific.  If a new PHY revision
 * changes the per-core register layout, this table must be
 * regenerated from the corresponding CSV.  A runtime ASSERT in
 * phy_utils_direct_access_init() guards against silent misuse
 * on an unsupported revision.
 *
 * TODO: Generate this table from the CSV at build time or
 * parameterize by phy_rev for multi-chip support.
 */
static const struct {
	uint16 start;
	uint16 end;
} phy_percore_ranges[] = {
	{0x0600, 0x060f}, {0x0629, 0x062c},
	{0x0630, 0x0653}, {0x0660, 0x0662},
	{0x0665, 0x0665}, {0x0670, 0x068d},
	{0x0690, 0x06ce}, {0x06d0, 0x076e},
	{0x0770, 0x077d}, {0x0780, 0x079d},
	{0x07a0, 0x07ff}, {0x0810, 0x081f},
	{0x0830, 0x0832}, {0x1600, 0x160f},
	{0x1620, 0x162b}, {0x1630, 0x163f},
	{0x1653, 0x1656}, {0x16b8, 0x16cb},
	{0x16d0, 0x16e8}, {0x16f0, 0x1712},
	{0x1720, 0x174f}, {0x1759, 0x175c},
	{0x1760, 0x1778}, {0x17a0, 0x17a4},
	{0x17b0, 0x17ce}, {0x17d0, 0x17d8},
	{0x1ea0, 0x1eaf}, {0x1ff0, 0x1ff6},
	{0x20b0, 0x20bd}, {0x20c0, 0x20c1},
	{0x20e0, 0x20ff}, {0x2108, 0x2108},
	{0x21b0, 0x21c9}, {0x2600, 0x260e},
	{0x2630, 0x2631}, {0x269d, 0x26ae},
	{0x26c0, 0x26cd}, {0x2700, 0x2702},
	{0x272b, 0x272f}, {0x275b, 0x275c},
	{0x2763, 0x277a}, {0x27d0, 0x27db},
	{0x29c0, 0x29cf}, {0x3451, 0x3451},
	{0x3476, 0x3480}, {0x3580, 0x358b},
	{0x3590, 0x3591}, {0x35a0, 0x35a6},
};

#define PHY_PERCORE_RANGE_COUNT \
	(sizeof(phy_percore_ranges) / \
	 sizeof(phy_percore_ranges[0]))

static bool
phy_is_percore_reg(uint16 addr)
{
	uint i;
	for (i = 0; i < PHY_PERCORE_RANGE_COUNT; i++) {
		if (addr < phy_percore_ranges[i].start)
			return FALSE;
		if (addr <= phy_percore_ranges[i].end)
			return TRUE;
	}
	return FALSE;
}
#endif /* PHY_DIRECT_BCAST_ENABLE */

/*
 * Consolidated direct-access helpers.
 * Each returns TRUE if the access was handled via UMA, FALSE to fall through
 * to the indirect MAC path.  Preconditions checked here:
 *   - UMA window is active (non-NULL)
 *   - PHY clock is running
 *   - Address is in the PHY register space (< 0x8000)
 * Table registers (0x000d-0x0011) are included; they are normal IHRP-mapped
 * registers.  Debug readback must still skip them (PHY_IS_TABLE_REG guard
 * in PHY_DA_DEBUG code) to avoid consuming FIFO data.
 */

static bool
phy_direct_read16(phy_info_t *pi, uint16 addr, uint16 *val_out)
{
	if (pi->phy_direct_window == NULL || !pi->sh->clk)
		return FALSE;

	if (addr < PHY_DIRECT_BCAST_BIT) {
		*val_out = uma_read16_wa(pi->phy_direct_window,
			addr * sizeof(uint16));
		return TRUE;
	}
#if PHY_DIRECT_BCAST_ENABLE
	if (addr < PHY_DIRECT_BCAST_END) {
		uint16 base = addr & ~PHY_DIRECT_BCAST_BIT;
		*val_out = uma_read16_wa(pi->phy_direct_window,
			base * sizeof(uint16));
		return TRUE;
	}
#endif /* PHY_DIRECT_BCAST_ENABLE */
	return FALSE;
}

static bool
phy_direct_write16(phy_info_t *pi, uint16 addr, uint16 val)
{
	if (pi->phy_direct_window == NULL || !pi->sh->clk)
		return FALSE;

	if (addr < PHY_DIRECT_BCAST_BIT) {
		uma_write16_wa(pi->phy_direct_window,
			addr * sizeof(uint16), val);
		return TRUE;
	}
#if PHY_DIRECT_BCAST_ENABLE
	if (addr < PHY_DIRECT_BCAST_END) {
		uint16 base = addr & ~PHY_DIRECT_BCAST_BIT;
		if (phy_is_percore_reg(base)) {
			uint8 core, ncores = pi->pubpi->phy_corenum;
			for (core = 0; core < ncores; core++) {
				uint16 ca = base + core * PHY_DIRECT_CORE_OFFSET;
				uma_write16_wa(pi->phy_direct_window,
					ca * sizeof(uint16), val);
			}
		} else {
			uma_write16_wa(pi->phy_direct_window,
				base * sizeof(uint16), val);
		}
		return TRUE;
	}
#endif /* PHY_DIRECT_BCAST_ENABLE */
	return FALSE;
}

/*
 * Read-modify-write via UMA.  Uses uma_mask16_wa which performs an atomic
 * RMW at the given address: result = (old & and_mask) | or_val.
 * For broadcast per-core registers, each core gets its own independent RMW
 * at its per-core address -- no cross-core corruption.
 */
static bool
phy_direct_mask16(phy_info_t *pi, uint16 addr,
	uint16 and_mask, uint16 or_val)
{
	if (pi->phy_direct_window == NULL || !pi->sh->clk)
		return FALSE;

	if (addr < PHY_DIRECT_BCAST_BIT) {
		uma_mask16_wa(pi->phy_direct_window,
			addr * sizeof(uint16), and_mask, or_val);
		return TRUE;
	}
#if PHY_DIRECT_BCAST_ENABLE
	if (addr < PHY_DIRECT_BCAST_END) {
		uint16 base = addr & ~PHY_DIRECT_BCAST_BIT;
		if (phy_is_percore_reg(base)) {
			uint8 core, ncores = pi->pubpi->phy_corenum;
			for (core = 0; core < ncores; core++) {
				uint16 ca = base + core * PHY_DIRECT_CORE_OFFSET;
				uma_mask16_wa(pi->phy_direct_window,
					ca * sizeof(uint16),
					and_mask, or_val);
			}
		} else {
			uma_mask16_wa(pi->phy_direct_window,
				base * sizeof(uint16),
				and_mask, or_val);
		}
		return TRUE;
	}
#endif /* PHY_DIRECT_BCAST_ENABLE */
	return FALSE;
}

#endif /* PHY_DIRECT_ACCESS */

#ifdef RADIO_DIRECT_ACCESS

#define RADIO_DA_DEBUG			0

#if RADIO_DA_DEBUG
static uint32 radio_da_read_count;
static uint32 radio_da_write_count;
static uint32 radio_da_mismatch_count;
#define RADIO_DA_LOG_LIMIT		500
#endif /* RADIO_DA_DEBUG */

/* 7 regions x 4 KB = 28 KB total */
#define RADIODIG_BASE_PA		0x28010000u
#define RADIODIG_REGION_SIZE		0x1000u
#define RADIODIG_REGION_COUNT		7u
#define RADIODIG_WINDOW_SIZE \
	(RADIODIG_REGION_COUNT * RADIODIG_REGION_SIZE)
#define RADIODIG_REG_SHIFT		9u	/* bits[15:9] = component */
#define RADIODIG_REG_IDX_MASK		0x1FFu

/* Convert encoded radio addr to UMA window byte offset */
#define RADIODIG_WA(addr) \
	((((addr) >> RADIODIG_REG_SHIFT) * RADIODIG_REGION_SIZE) + \
	 (((addr) & RADIODIG_REG_IDX_MASK) * sizeof(uint32)))

/*
 * Radio direct-access helpers.
 * Each returns TRUE if the access was handled via UMA, FALSE to fall through
 * to the indirect MAC path.  Radio registers are 32-bit on AXI but the
 * driver uses uint16; only the lower 16 bits carry data.
 */

static bool
radio_direct_read32(phy_info_t *pi, uint16 addr, uint32 *val_out)
{
	if (pi->radio_direct_window == NULL || !pi->sh->clk)
		return FALSE;

	*val_out = uma_read32_wa(pi->radio_direct_window, RADIODIG_WA(addr));
	return TRUE;
}

static bool
radio_direct_write32(phy_info_t *pi, uint16 addr, uint32 val)
{
	if (pi->radio_direct_window == NULL || !pi->sh->clk)
		return FALSE;

	uma_write32_wa(pi->radio_direct_window, RADIODIG_WA(addr), val);
	return TRUE;
}

#endif /* RADIO_DIRECT_ACCESS */

static void wlc_phy_conditional_assert(phy_info_t *pi);
/*
 * Coordinate with MAC before access PHY register.
 *
 * NOTE: When PHY_DIRECT_ACCESS is active and the UMA window is non-NULL,
 * the direct read/write/mask helpers bypass the indirect MAC path entirely,
 * so phyreg_enter/exit (and the wake override + depth tracking) are not
 * invoked for those accesses.  This is intentional -- direct IHRP access
 * does not require MAC coordination.
 */
void
phy_utils_phyreg_enter(phy_info_t *pi)
{
#ifdef STA
	/* track the nested enter calls */
	pi->phyreg_enter_depth++;
	if (pi->phyreg_enter_depth > 1)
		return;

	wlapi_bmac_ucode_wake_override_phyreg_set(pi->sh->physhim);
#endif
}

void
phy_utils_phyreg_exit(phy_info_t *pi)
{
#ifdef STA
	ASSERT(pi->phyreg_enter_depth > 0);
	pi->phyreg_enter_depth--;
	if (pi->phyreg_enter_depth > 0)
		return;

	wlapi_bmac_ucode_wake_override_phyreg_clear(pi->sh->physhim);
#endif
}

/* coordinate with MAC before access RADIO register */
void
phy_utils_radioreg_enter(phy_info_t *pi)
{
	wlapi_bmac_mctrl(pi->sh->physhim, MCTL_LOCK_RADIO, MCTL_LOCK_RADIO);

	/* allow any ucode radio reg access to complete */
	OSL_DELAY(10);
}

void
phy_utils_radioreg_exit(phy_info_t *pi)
{
	volatile uint16 dummy;

	/* allow our radio reg access to complete */
	dummy = R_REG(pi->sh->osh, D11_PHY_REG_0(pi));
	BCM_REFERENCE(dummy);

	pi->phy_wreg = 0;
	wlapi_bmac_mctrl(pi->sh->physhim, MCTL_LOCK_RADIO, 0);
}

#if defined(INV_ACCESS_CHECK)
/*
 * Skip-list for radio reg invalid-access detection.
 * Add (chipid, addr) pairs for regs that legitimately read as 0xFFFF
 * or have known write-readback mismatches (write-only fields, auto-clear bits).
 * Used by both the read-allones check and the write-verify check.
 * Terminate the list with chipid == 0.
 */
typedef struct { uint16 chipid; uint16 addr; } phy_utils_radio_skiplist_t;

static const phy_utils_radio_skiplist_t phy_utils_radio_skiplist[] = {
	/* { BCM6719_CHIP_ID, RADIO_REG_EXAMPLE }, */
	{ 0, 0 } /* sentinel */
};

static bool
phy_utils_radio_in_skiplist(const phy_utils_radio_skiplist_t *list,
	uint16 chipid, uint16 addr)
{
	int i;
	for (i = 0; list[i].chipid != 0; i++) {
		if (list[i].chipid == chipid && list[i].addr == addr)
			return TRUE;
	}
	return FALSE;
}
#endif /* INV_ACCESS_CHECK */

/* All radio regs other than idcode are less than 16bits, so
 * {read, write}_radio_reg access the low 16bits only.
 */
uint16
phy_utils_read_radioreg(phy_info_t *pi, uint16 addr)
{
	uint16 data = 0;

#ifndef BCMQT_PHYLESS
	wlc_phy_conditional_assert(pi);

	/* Check for valid radio address access */
	if (addr == INVALID_ADDRESS) {
		ASSERT(addr != INVALID_ADDRESS);
		return RADIO_REG_READ_FAIL;
	}

#ifdef FAKECHAN
	/* In pure fake mode, check virtual value (HW has stale data).
	 * In capture_with_write mode, skip -- HW is up to date.
	 */
	if (phy_fake_reg_is_enabled(pi) &&
	    !phy_fake_reg_is_capture_with_write(pi)) {
		uint16 virtual_val =
			phy_fake_reg_get_virtual_value(pi, addr, TRUE);
		if (virtual_val != PHY_FAKE_REG_INVALID_VALUE) {
			return virtual_val;
		}
		/* Fall through to hardware read */
		pi->fake_reg_info->last_read_from_hw = TRUE;
	}
#endif /* FAKECHAN */

#ifdef RADIO_DIRECT_ACCESS
	{
	uint32 uma_val;
	if (radio_direct_read32(pi, addr, &uma_val)) {
#if RADIO_DA_DEBUG
		{
		uint16 ind_val;
		uint16 saved_addr = addr;
		radio_da_read_count++;
		saved_addr |= pi->pubpi->radiooffset;
		W_REG(pi->sh->osh, D11_radioregaddr(pi), saved_addr);
		ind_val = (uint16)R_REG(pi->sh->osh, D11_radioregdata(pi));
		if ((uint16)uma_val != ind_val) {
			radio_da_mismatch_count++;
			if (radio_da_mismatch_count <= RADIO_DA_LOG_LIMIT) {
				printf("[RADIO_DA] READ MISMATCH #%u "
					"addr=0x%04x uma=0x%04x "
					"ind=0x%04x (rd#%u)\n",
					radio_da_mismatch_count, addr,
					(uint16)uma_val, ind_val,
					radio_da_read_count);
			}
		}
		if (radio_da_read_count <= 20 ||
		    (radio_da_read_count % 1000) == 0) {
			printf("[RADIO_DA] RD addr=0x%04x uma=0x%04x "
				"ind=0x%04x rd#%u mm#%u\n", addr,
				(uint16)uma_val, ind_val,
				radio_da_read_count,
				radio_da_mismatch_count);
		}
		}
#endif /* RADIO_DA_DEBUG */
		return (uint16)uma_val;
	}
	}
#endif /* RADIO_DIRECT_ACCESS */

	addr |= pi->pubpi->radiooffset;

	W_REG(pi->sh->osh, D11_radioregaddr(pi), addr);
	data = R_REG(pi->sh->osh, D11_radioregdata(pi));

	pi->phy_wreg = 0;	/* clear reg write metering */

#if defined(INV_ACCESS_CHECK)
	if (data == 0xFFFFu) {
		uint16 orig_addr = (uint16)(addr & ~pi->pubpi->radiooffset);
		if (!phy_utils_radio_in_skiplist(phy_utils_radio_skiplist,
		                                 (uint16)CHIPID(pi->sh->chip), orig_addr)) {
			PHY_ERROR(("wl%d: %s: INVALID RADIO READ addr=0x%04x returned 0xFFFF "
			           "chip=0x%04x radiorev=%u\n",
			           pi->sh->unit, __FUNCTION__, orig_addr,
			           CHIPID(pi->sh->chip), RADIOREV(pi->pubpi->radiorev)));
			ASSERT(0);
		}
	}
#endif /* INV_ACCESS_CHECK */

#endif /* BCMQT_PHYLESS */
	return data;
}

#if defined(BCMDBG_PHYREGS_TRACE)
uint16
phy_utils_read_radioreg_debug(phy_info_t *pi, uint16 addr, const char *reg_name)
{
	/* Check for valid radio address access */
	if (addr == INVALID_ADDRESS) {
		PHY_ERROR(("wl%d: Reg \""EF_CHAR16"\" invalid for radio rev %d\n", pi->sh->unit,
		          EF_B2C_SAFE_LEN_16(reg_name), RADIOREV(pi->pubpi->radiorev)));
		ASSERT(addr != INVALID_ADDRESS);
		return 0xffffU;
	}

	return phy_utils_read_radioreg(pi, addr);
}
#endif /* BCMDBG_PHYREGS_TRACE */

void
phy_utils_write_radioreg(phy_info_t *pi, uint16 addr, uint16 val)
{
#ifndef BCMQT_PHYLESS
	osl_t *osh;

	osh = pi->sh->osh;

	wlc_phy_conditional_assert(pi);

#ifdef FAKECHAN
	/* Check if fake register mode is enabled */
	if (phy_fake_reg_is_enabled(pi)) {
		uint16 orig_val;
		orig_val = phy_utils_read_radioreg(pi, addr);

		if (phy_fake_reg_is_capture_with_write(pi)) {
			phy_fake_reg_capture_radio_write(pi, addr, orig_val,
				val, NULL,
				phy_fake_reg_last_read_from_hw(pi));
			/* Don't return, allow HW write */
		} else {
			phy_fake_reg_capture_radio_write(pi, addr, orig_val,
				val, NULL,
				phy_fake_reg_last_read_from_hw(pi));
			return;
		}
	}
	if (phy_fake_reg_is_capture_radio_only(pi)) {
		/* Radio-only capture */
		phy_fake_reg_capture_radio_write(pi, addr,
			phy_utils_read_radioreg(pi, addr), val, NULL, TRUE);
	} else {
		/* vcocal_capture_mode: capture this write as is_vcocal without
		 * intercepting it (HW write still happens below). */
		phy_fake_reg_capture_radio_write(pi, addr, 0, val, NULL, TRUE);
	}
#endif /* FAKECHAN */

#ifdef RADIO_DIRECT_ACCESS
	if (radio_direct_write32(pi, addr, (uint32)val)) {
#if RADIO_DA_DEBUG
		radio_da_write_count++;
		{
		uint32 rb_val;
		rb_val = uma_read32_wa(pi->radio_direct_window, RADIODIG_WA(addr));
		if ((uint16)rb_val != val &&
		    radio_da_write_count <= RADIO_DA_LOG_LIMIT) {
			printf("[RADIO_DA] WR READBACK addr=0x%04x "
				"wrote=0x%04x rb=0x%04x wr#%u\n",
				addr, val, (uint16)rb_val,
				radio_da_write_count);
		}
		}
		if (radio_da_write_count <= 20 ||
		    (radio_da_write_count % 1000) == 0) {
			printf("[RADIO_DA] WR addr=0x%04x val=0x%04x wr#%u\n",
				addr, val, radio_da_write_count);
		}
#endif /* RADIO_DA_DEBUG */
		return;
	}
#endif /* RADIO_DIRECT_ACCESS */

	/* The nphy chips with with corerev 22 have the new i/f, the one with
	 * ssnphy (4319b0) does not.
	 */
	if (BUSTYPE(pi->sh->bustype) == PCI_BUS) {
		if (++pi->phy_wreg >= pi->phy_wreg_limit) {
			(void)R_REG(osh, D11_MACCONTROL(pi));
			pi->phy_wreg = 0;
		}
	}

	if (addr == INVALID_ADDRESS) {
		ASSERT(addr != INVALID_ADDRESS);
		return;
	}

	W_REG(osh, D11_radioregaddr(pi), addr);
	W_REG(osh, D11_radioregdata(pi), val);

#if defined(INV_ACCESS_CHECK)
	/* Write-verify: read back and compare with written value.
	 * An invalid reg is silently ignored on NIC (write has no effect).
	 * Use direct HW read (not phy_utils_read_radioreg) to avoid
	 * re-triggering the read-allones check above.
	 * Skip when val == 0: can't distinguish "reg cleared" from "reg absent".
	 */
	if (val != 0 &&
	    !phy_utils_radio_in_skiplist(phy_utils_radio_skiplist,
	                                 (uint16)CHIPID(pi->sh->chip), addr)) {
		uint16 rbk_addr = addr | pi->pubpi->radiooffset;
		uint16 rbk;
		W_REG(osh, D11_radioregaddr(pi), rbk_addr);
		rbk = R_REG(osh, D11_radioregdata(pi));
		if (rbk != val) {
			PHY_ERROR(("wl%d: %s: INVALID RADIO WRITE addr=0x%04x written=0x%04x "
			           "rbk=0x%04x chip=0x%04x radiorev=%u\n",
			           pi->sh->unit, __FUNCTION__, addr, val, rbk,
			           CHIPID(pi->sh->chip), RADIOREV(pi->pubpi->radiorev)));
			ASSERT(0);
		}
	}
#endif /* INV_ACCESS_CHECK */

#endif /* BCMQT_PHYLESS */
}

#if defined(BCMDBG_PHYREGS_TRACE)
void
phy_utils_write_radioreg_debug(phy_info_t *pi, uint16 addr, uint16 val, const char *reg_name)
{
	/* Check for valid radio address access */
	if (addr == INVALID_ADDRESS) {
		PHY_ERROR(("wl%d: Reg \""EF_CHAR16"\" invalid for radio rev %d\n", pi->sh->unit,
		          EF_B2C_SAFE_LEN_16(reg_name), RADIOREV(pi->pubpi->radiorev)));
		ASSERT(addr != INVALID_ADDRESS);
	} else {
		phy_utils_write_radioreg(pi, addr, val);
	}
}
#endif /* BCMDBG_PHYREGS_TRACE */

void
phy_utils_and_radioreg(phy_info_t *pi, uint16 addr, uint16 val)
{
	uint16 rval = phy_utils_read_radioreg(pi, addr);
	uint16 final_val = rval & val;

#ifdef FAKECHAN
	if (phy_fake_reg_is_enabled(pi)) {
		phy_fake_reg_capture_radio_mod(pi, addr, rval, final_val, NULL,
			phy_fake_reg_last_read_from_hw(pi));
		if (!phy_fake_reg_is_capture_with_write(pi))
			return;
	}
#endif /* FAKECHAN */

	phy_utils_write_radioreg(pi, addr, final_val);
}

void
phy_utils_or_radioreg(phy_info_t *pi, uint16 addr, uint16 val)
{
	uint16 rval = phy_utils_read_radioreg(pi, addr);
	uint16 final_val = rval | val;

#ifdef FAKECHAN
	if (phy_fake_reg_is_enabled(pi)) {
		phy_fake_reg_capture_radio_mod(pi, addr, rval, final_val, NULL,
			phy_fake_reg_last_read_from_hw(pi));
		if (!phy_fake_reg_is_capture_with_write(pi))
			return;
	}
#endif /* FAKECHAN */

	phy_utils_write_radioreg(pi, addr, final_val);
}

void
phy_utils_xor_radioreg(phy_info_t *pi, uint16 addr, uint16 mask)
{
	uint16 rval = phy_utils_read_radioreg(pi, addr);
	uint16 final_val = rval ^ mask;

#ifdef FAKECHAN
	if (phy_fake_reg_is_enabled(pi)) {
		phy_fake_reg_capture_radio_mod(pi, addr, rval, final_val, NULL,
			phy_fake_reg_last_read_from_hw(pi));
		if (!phy_fake_reg_is_capture_with_write(pi))
			return;
	}
#endif /* FAKECHAN */

	phy_utils_write_radioreg(pi, addr, final_val);
}

void
phy_utils_mod_radioreg(phy_info_t *pi, uint16 addr, uint16 mask, uint16 val)
{
	uint16 rval = phy_utils_read_radioreg(pi, addr);
	uint16 final_val = (rval & ~mask) | (val & mask);

#ifdef FAKECHAN
	if (phy_fake_reg_is_enabled(pi)) {
		phy_fake_reg_capture_radio_mod(pi, addr, rval, final_val, NULL,
			phy_fake_reg_last_read_from_hw(pi));
		if (!phy_fake_reg_is_capture_with_write(pi))
			return;
	}
#endif /* FAKECHAN */

	phy_utils_write_radioreg(pi, addr, final_val);
}

#if defined(BCMDBG_PHYREGS_TRACE)
void
phy_utils_mod_radioreg_debug(phy_info_t *pi, uint16 addr, uint16 mask, uint16 val,
	const char *reg_name)
{
	/* Check for valid radio address access */
	if (addr == INVALID_ADDRESS) {
		PHY_ERROR(("wl%d: Reg \""EF_CHAR16"\" invalid for radio rev %d\n", pi->sh->unit,
		          EF_B2C_SAFE_LEN_16(reg_name), RADIOREV(pi->pubpi->radiorev)));
		ASSERT(addr != INVALID_ADDRESS);
	} else {
		phy_utils_mod_radioreg(pi, addr, mask, val);
	}
}
#endif /* BCMDBG_PHYREGS_TRACE */

void
phy_utils_gen_radioreg(phy_info_t *pi, uint16 addr, uint16 mask, uint16 val,
	uint16* orig_reg_addr, uint16* orig_reg_data,
	uint16* updated_reg_addr, uint16* updated_reg_data)
{
	*orig_reg_addr = addr;
	*orig_reg_data = phy_utils_read_radioreg(pi, addr);

	*updated_reg_addr = addr;
	*updated_reg_data = ((*orig_reg_data) & ~mask) | (val & mask);
}

uint16
phy_utils_read_rfemreg(phy_info_t *pi, uint8 coremask, uint16 addr)
{

#ifdef PHY_RFEM
	uint8 core;

	if (pi->pubpi->phy_type == PHY_TYPE_AC) {
		FOREACH_CORE(pi, core) {
			if ((coremask >> core) & 0x1) {
				/* return the first core found */
				return phy_ac_rfem_read_reg(pi, core, addr);
			}
		}
	}
#endif /* PHY_RFEM */

	return 0;
}

void
phy_utils_write_rfemreg(phy_info_t *pi, uint8 coremask, uint16 addr, uint16 val)
{

#ifdef PHY_RFEM
	uint8 core;

	if (pi->pubpi->phy_type == PHY_TYPE_AC) {
		FOREACH_CORE(pi, core) {
			if ((coremask >> core) & 0x1) {
				phy_ac_rfem_write_reg(pi, core, addr, val);
			}
		}
	}
#endif /* PHY_RFEM */

}

uint16
phy_utils_read_rfemlut(phy_info_t *pi, uint8 coremask, uint8 tblnum, uint8 tblidx)
{

#ifdef PHY_RFEM
	uint8 core;

	if (pi->pubpi->phy_type == PHY_TYPE_AC) {
		FOREACH_CORE(pi, core) {
			if ((coremask >> core) & 0x1) {
				/* return the first core found */
				return phy_ac_rfem_read_lut(pi, core, tblnum, tblidx);
			}
		}
	}
#endif /* PHY_RFEM */

	return 0;
}

void
phy_utils_write_rfemlut(phy_info_t *pi, uint8 coremask, uint8 tblnum, uint8 tblidx, uint16 tbldata)
{

#ifdef PHY_RFEM
	uint8 core;

	if (pi->pubpi->phy_type == PHY_TYPE_AC) {
		FOREACH_CORE(pi, core) {
			if ((coremask >> core) & 0x1) {
				phy_ac_rfem_write_lut(pi, core, tblnum, tblidx, tbldata);
			}
		}
	}
#endif /* PHY_RFEM */
}

void
phy_utils_write_phychannelreg(phy_info_t *pi, uint val)
{
	wlc_phy_conditional_assert(pi);

	W_REG(pi->sh->osh, D11_PHY_REG_8(pi), (uint16)val);
}

uint16
phy_utils_read_phyreg(phy_info_t *pi, uint16 addr)
{
#ifdef P1C_PHYREG_VIA_TABLE
	uint32 tbl_val;
#else
	uint rval;
#if defined(DONGLEBUILD)
	volatile uint32 *r;
#else
	si_t *sih = (si_t*)pi->sh->sih;
	uint bar0win;
	uint org_bar0win;
#endif /* DONGLEBUILD */
#endif /* P1C_PHYREG_VIA_TABLE */
	wlc_phy_conditional_assert(pi);

#ifdef FAKECHAN
	/* In pure fake mode, check virtual value (HW has stale data).
	 * In capture_with_write mode, skip -- HW is up to date.
	 */
	if (phy_fake_reg_is_enabled(pi) &&
	    !phy_fake_reg_is_capture_with_write(pi)) {
		uint16 virtual_val =
			phy_fake_reg_get_virtual_value(pi, addr, FALSE);
		if (virtual_val != PHY_FAKE_REG_INVALID_VALUE) {
			return virtual_val;
		}
		/* Fall through to hardware read */
		pi->fake_reg_info->last_read_from_hw = TRUE;
	}
#endif /* FAKECHAN */

	ASSERT(addr != INVALID_ADDRESS);	/* Check for valid PHY address access */

	if (addr < 0xc000) {
		uint16 hw_val;
#ifdef PHY_DIRECT_ACCESS
		{
		uint16 uma_val;
		if (phy_direct_read16(pi, addr, &uma_val)) {
#if PHY_DA_DEBUG
			{
			uint16 ind_val;
			phy_da_read_count++;
			W_REG(pi->sh->osh, D11_PHY_REG_ADDR(pi), addr);
			pi->phy_wreg = 0;
			ind_val = (uint16)R_REG(pi->sh->osh,
			    D11_PHY_REG_DATA(pi));
			if (uma_val != ind_val) {
				phy_da_mismatch_count++;
				if (phy_da_mismatch_count <= PHY_DA_LOG_LIMIT) {
					printf("[PHY_DA] READ MISMATCH #%u "
					    "addr=0x%04x uma=0x%04x "
					    "ind=0x%04x (rd#%u)\n",
					    phy_da_mismatch_count, addr,
					    uma_val, ind_val,
					    phy_da_read_count);
				}
			}
			if (phy_da_read_count <= 20 ||
			    (phy_da_read_count % 1000) == 0) {
				printf("[PHY_DA] RD addr=0x%04x uma=0x%04x "
				    "ind=0x%04x rd#%u mm#%u\n", addr,
				    uma_val, ind_val, phy_da_read_count,
				    phy_da_mismatch_count);
			}
			}
#endif /* PHY_DA_DEBUG */
			return uma_val;
		}
		}
#endif /* PHY_DIRECT_ACCESS */
		W_REG(pi->sh->osh, D11_PHY_REG_ADDR(pi), addr);

		pi->phy_wreg = 0;	/* clear reg write metering */
		hw_val = (uint16)R_REG(pi->sh->osh, D11_PHY_REG_DATA(pi));
		return hw_val;
	} else { /* p1c phyreg read */
#ifdef P1C_PHYREG_VIA_TABLE
		wlc_phy_table_read_acphy(pi, ACPHY_TBL_ID_VASIPREGISTERS, 1, addr, 32, &tbl_val);
		return (uint16) tbl_val;
#else
#if defined(DONGLEBUILD)
		addr = addr & 0x3fff;
		r = (volatile uint32 *)((volatile char *)0x284f0000 + (addr<<1));
		rval = R_REG(pi->sh->osh, (volatile uint16*)r);
#else
		org_bar0win = OSL_PCI_READ_CONFIG(pi->sh->osh, 0x80, 4);
		bar0win = 0x284f0000 + ((addr & 0x3fff) << 1);
		si_backplane_access(sih, bar0win, sizeof(uint16), &rval, TRUE);
		OSL_PCI_WRITE_CONFIG(pi->sh->osh, 0x80, sizeof(uint32), org_bar0win);
#endif /* DONGLEBUILD */
		return (uint16) rval;
#endif /* P1C_PHYREG_VIA_TABLE */
	}
}

uint16
phy_utils_read_phyreg_p1c(phy_info_t *pi, uint16 addr)
{
#ifdef P1C_PHYREG_VIA_TABLE
	uint32 tbl_val;
#else
	uint rval;
#if defined(DONGLEBUILD)
	volatile uint32 *r;
#else
	si_t *sih = (si_t*)pi->sh->sih;
	uint bar0win;
	uint org_bar0win;
#endif /* DONGLEBUILD */
#endif /* P1C_PHYREG_VIA_TABLE */
	wlc_phy_conditional_assert(pi);

	ASSERT(addr != INVALID_ADDRESS);	/* Check for valid PHY address access */

	addr = addr | 0xc000;

	/* p1c phyreg read */
#ifdef P1C_PHYREG_VIA_TABLE
	wlc_phy_table_read_acphy(pi, ACPHY_TBL_ID_VASIPREGISTERS, 1, addr, 32, &tbl_val);
	return (uint16) tbl_val;
#else
#if defined(DONGLEBUILD)
	addr = addr & 0x3fff;
	r = (volatile uint32 *)((volatile char *)0x284f0000 + (addr<<1));
	rval = R_REG(pi->sh->osh, (volatile uint16*)r);
#else
	org_bar0win = OSL_PCI_READ_CONFIG(pi->sh->osh, 0x80, 4);
	bar0win = 0x284f0000 + ((addr & 0x3fff) << 1);
	si_backplane_access(sih, bar0win, sizeof(uint16), &rval, TRUE);
	OSL_PCI_WRITE_CONFIG(pi->sh->osh, 0x80, sizeof(uint32), org_bar0win);
#endif
	return (uint16) rval;
#endif /* P1C_PHYREG_VIA_TABLE */
}

#if defined(BCMDBG_PHYREGS_TRACE)
uint16
phy_utils_read_phyreg_debug(phy_info_t *pi, uint16 addr, const char *reg_name)
{
	/* Check for valid phy address access */
	if (addr == INVALID_ADDRESS) {
		PHY_ERROR(("wl%d: Reg \""EF_CHAR16"\" invalid for phy rev %d\n", pi->sh->unit,
		          EF_B2C_SAFE_LEN_16(reg_name), pi->pubpi->phy_rev));
		ASSERT(addr != INVALID_ADDRESS);
		return 0xffffU;
	}

	return phy_utils_read_phyreg(pi, addr);
}
#endif /* BCMDBG_PHYREGS_TRACE */

uint16
phy_utils_read_phyreg_wide(phy_info_t *pi)
{
	pi->phy_wreg = 0;	/* clear reg write metering */

	wlc_phy_conditional_assert(pi);

#ifdef PHY_DIRECT_ACCESS
	if (pi->phy_direct_window != NULL && pi->sh->clk) {
		return uma_read16_wa(pi->phy_direct_window,
			pi->tbl_data_wide * sizeof(uint16));
	}
#endif /* PHY_DIRECT_ACCESS */
	return (R_REG(pi->sh->osh, D11_PHY_REG_DATA(pi)));
}

void phy_utils_write_phyreg_array(phy_info_t *pi, const uint16* regp, int length)
{
	ASSERT(regp != NULL && length > 0);
	while (length-- > 0)
	{
		uint16 addr;
		uint16 access_type;
#if defined(DONGLEBUILD)
		access_type = *regp & PHY_RADIO_REG_MASK_TYPE;
		if (access_type != RADIO_REG_TYPE) {
			/* Broadcast bit is 14 for rev40 */
			addr = *regp++ & ~ 0x8000;
		} else {
			addr = *regp++ & ~ PHY_RADIO_REG_MASK_TYPE;
		}

#else
		access_type = *regp++ & PHY_RADIO_REG_MASK_TYPE;
		--length;
		if (access_type != RADIO_REG_TYPE) {
			/* Broadcast bit is 14 for rev40 */
			addr = *regp++ & ~ 0x8000;
		} else {
			addr = *regp++ & ~ PHY_RADIO_REG_MASK_TYPE;
		}
#endif /* DONGLEBUILD */
		switch (access_type)
		{
			case PHY_REG_MOD_TYPE:
				phy_utils_mod_phyreg(pi, addr, *regp, *(regp+1));
				++regp;
				--length;
				break;
			case PHY_REG_MOD_TYPE | RADIO_REG_TYPE:
				phy_utils_mod_radioreg(pi, addr, *regp, *(regp+1));
				++regp;
				--length;
				break;

			case PHY_REG_WRITE_TYPE:
				phy_utils_write_phyreg(pi, addr, *regp);
				break;

			case PHY_REG_WRITE_TYPE | RADIO_REG_TYPE:
				phy_utils_write_radioreg(pi, addr, *regp);
				break;

			case PHY_REG_AND_TYPE:
				phy_utils_and_phyreg(pi, addr, *regp);
				break;

			case PHY_REG_AND_TYPE | RADIO_REG_TYPE:
				phy_utils_and_radioreg(pi, addr, *regp);
				break;

			case PHY_REG_OR_TYPE:
				phy_utils_or_phyreg(pi, addr, *regp);
				break;

			case PHY_REG_OR_TYPE | RADIO_REG_TYPE:
				phy_utils_or_radioreg(pi, addr, *regp);
				break;

			default: ASSERT(0);
		}
		++regp;
		--length;
	}
}

void phy_utils_write_radioreg_array(phy_info_t *pi, uint16* regp, int length, uint8 core)
{
#define JTAG_SHIFT	9u	/* ensure it's the same as all the JTAG_<radio>_SHIFT defs */
#define JTAG_MASK	(0x1Fu << JTAG_SHIFT)	/* ensure it covers CR0/1/2, PLL0/1 IHR core bits */
#define JTAG_PLL0	(4u << JTAG_SHIFT)	/* ensure it's the same as JTAG_<radio>_PLL0 */
	uint16 *table = regp;
	int len = length;

	ASSERT(regp != NULL && length > 0 && core < PHY_CORE_MAX);

	/* modify table by changing all radio addresses based on core */
	while (length-- > 0)
	{
		uint16 access_type;

#if defined(DONGLEBUILD)
		/* *regp = addr | type */
		access_type = *regp & PHY_RADIO_REG_MASK_TYPE;
#else
		/* *regp = type */
		access_type = *regp++ & PHY_RADIO_REG_MASK_TYPE;
		--length;
		/* *regp = addr */
#endif /* DONGLEBUILD */
		if (access_type & RADIO_REG_TYPE) {
			uint8 core_val = core;

			if ((*regp & JTAG_MASK) >= JTAG_PLL0) {
				ASSERT(core < 2); /* PLL0 or PLL1 */
				/* read bit9-11 and update based on core. */
				core_val += (JTAG_PLL0 >> JTAG_SHIFT);
			}
			/* change register address based on core */
			*regp = (*regp & ~JTAG_MASK) | (core_val << JTAG_SHIFT);
		}
		++regp;

		switch (access_type)
		{
			/* an extra field is used for these types */
			case PHY_REG_MOD_TYPE:
			case PHY_REG_MOD_TYPE | RADIO_REG_TYPE:
				/* *regp = mask */
				++regp;
				--length;
				break;

			default:
				;
		}
		/* *regp = value */
		++regp;
		--length;
	}
	phy_utils_write_phyreg_array(pi, table, len);
}

void
phy_utils_write_phyreg(phy_info_t *pi, uint16 addr, uint16 val)
{
#ifdef BCMQT_PHYLESS
	return;
#else
#ifndef P1C_PHYREG_VIA_TABLE
#if defined(DONGLEBUILD)
	volatile uint32 *r;
#else
	uint rval;
	si_t *sih = (si_t*)pi->sh->sih;
	uint bar0win;
#endif /* DONGLEBUILD */
#endif /* P1C_PHYREG_VIA_TABLE */

	wlc_phy_conditional_assert(pi);

	ASSERT(addr != INVALID_ADDRESS);	/* Check for valid PHY address access */

#ifdef FAKECHAN
	/* Check if fake register mode is enabled */
	if (phy_fake_reg_is_enabled(pi)) {
		uint16 capture_addr = addr, read_addr = addr;
		bool is_broadcast = FALSE;
		/* Remove 0x4000 offset for broadcast registers */
		if (addr >= 0x4000 && addr < 0xc000) {
			capture_addr = addr & 0x3fff;
			read_addr = addr & 0x3fff;
			is_broadcast = TRUE;
		}

		bool safe_to_read = TRUE;
		uint16 orig_val = 0;

		/* Auto-incrementing table pointers should never be pre-read */
		if (PHY_IS_TABLE_REG(capture_addr)) {
			safe_to_read = FALSE;
		}

		if (safe_to_read || !phy_fake_reg_is_capture_with_write(pi)) {
			/* Read sets last_read_from_hw as a side-effect */
			orig_val = phy_utils_read_phyreg(pi, read_addr);
		}

		if (phy_fake_reg_is_capture_with_write(pi)) {
			phy_fake_reg_capture_write(pi, capture_addr,
				orig_val, val, NULL, is_broadcast,
				safe_to_read ? phy_fake_reg_last_read_from_hw(pi) : FALSE);
			/* Don't return, allow HW write */
		} else {
			phy_fake_reg_capture_write(pi, capture_addr,
				orig_val, val, NULL, is_broadcast,
				phy_fake_reg_last_read_from_hw(pi));
			return;
		}
	}
#endif /* FAKECHAN */

	if (addr < 0xc000) {
#ifdef PHY_DIRECT_ACCESS
		if (phy_direct_write16(pi, addr, val)) {
#if PHY_DA_DEBUG
			phy_da_write_count++;
			if (!PHY_IS_TABLE_REG(addr)) {
				uint16 rb_val;
				rb_val = uma_read16_wa(pi->phy_direct_window,
				    (addr & ~PHY_DIRECT_BCAST_BIT) *
				    sizeof(uint16));
				if (rb_val != val &&
				    phy_da_write_count <= PHY_DA_LOG_LIMIT) {
					printf("[PHY_DA] WR READBACK "
					    "addr=0x%04x wrote=0x%04x "
					    "rb=0x%04x wr#%u\n", addr, val,
					    rb_val, phy_da_write_count);
				}
			}
			if (phy_da_write_count <= 20 ||
			    (phy_da_write_count % 1000) == 0) {
				printf("[PHY_DA] WR addr=0x%04x "
				    "val=0x%04x wr#%u\n",
				    addr, val, phy_da_write_count);
			}
#endif /* PHY_DA_DEBUG */
			return;
		}
#endif /* PHY_DIRECT_ACCESS */
		if (BUSTYPE(pi->sh->bustype) == PCI_BUS) {
			if (++pi->phy_wreg >= pi->phy_wreg_limit) {
				pi->phy_wreg = 0;
				(void)R_REG(pi->sh->osh, D11_PHY_REG_0(pi));
			}
		}
		W_REG(pi->sh->osh, (volatile uint32 *)(uintptr)(D11_PHY_REG_ADDR(pi)),
			addr | ((uint32)val << 16));
	} else { /* p1c phyreg access */
#ifdef P1C_PHYREG_VIA_TABLE
		wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_VASIPREGISTERS, 1, addr, 32, &val);
#else
#if defined(DONGLEBUILD)
		addr = addr & 0x3fff;
		r = (volatile uint32 *)((volatile char *)0x284f0000 + (addr<<1));
		W_REG(pi->sh->osh, (volatile uint16*)r, val);
#else
		bar0win = 0x284f0000 + ((addr & 0x3fff) << 1);
		rval = (uint) val;
		si_backplane_access(sih, bar0win, sizeof(uint16), &rval, FALSE);
#endif /* DONGLEBUILD */
#endif /* P1C_PHYREG_VIA_TABLE */
	}
#endif /* !BCMQT_PHYLESS */
}

void
phy_utils_write_phyreg_p1c(phy_info_t *pi, uint16 addr, uint16 val)
{
#ifndef P1C_PHYREG_VIA_TABLE
#if defined(DONGLEBUILD)
	volatile uint32 *r;
#else
	uint rval;
	si_t *sih = (si_t*)pi->sh->sih;
	uint bar0win;
#endif /* DONGLEBUILD */
#endif /* P1C_PHYREG_VIA_TABLE */
	wlc_phy_conditional_assert(pi);

	ASSERT(addr != INVALID_ADDRESS);        /* Check for valid PHY address access */

	addr = addr | 0xc000;

#ifdef P1C_PHYREG_VIA_TABLE
	wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_VASIPREGISTERS, 1, addr, 32, &val);
#else
#if defined(DONGLEBUILD)
	addr = addr & 0x3fff;
	r = (volatile uint32 *)((volatile char *)0x284f0000 + (addr<<1));
	W_REG(pi->sh->osh, (volatile uint16*)r, val);
#else
	bar0win = 0x284f0000 + ((addr & 0x3fff) << 1);
	rval = (uint) val;
	si_backplane_access(sih, bar0win, sizeof(uint16), &rval, FALSE);
#endif
#endif /* P1C_PHYREG_VIA_TABLE */
}

#if defined(BCMDBG_PHYREGS_TRACE)
void
phy_utils_write_phyreg_debug(phy_info_t *pi, uint16 addr, uint16 val, const char *reg_name)
{
	/* Check for valid phy address access */
	if (addr == INVALID_ADDRESS) {
		PHY_ERROR(("wl%d: Reg \""EF_CHAR16"\" invalid for phy rev %d\n", pi->sh->unit,
		          EF_B2C_SAFE_LEN_16(reg_name), pi->pubpi->phy_rev));
		ASSERT(addr != INVALID_ADDRESS);
	} else {
		phy_utils_write_phyreg(pi, addr, val);
	}
}
#endif /* BCMDBG_PHYREGS_TRACE */

void
phy_utils_write_phyreg_wide(phy_info_t *pi, uint16 val)
{
	wlc_phy_conditional_assert(pi);

#ifdef PHY_DIRECT_ACCESS
	if (pi->phy_direct_window != NULL && pi->sh->clk) {
		uma_write16_wa(pi->phy_direct_window,
			pi->tbl_data_wide * sizeof(uint16), val);
		return;
	}
#endif /* PHY_DIRECT_ACCESS */
	W_REG(pi->sh->osh, D11_PHY_REG_DATA(pi), val);
}

void
phy_utils_and_phyreg(phy_info_t *pi, uint16 addr, uint16 val)
{
	/* Check for valid PHY address access */
	if (addr == INVALID_ADDRESS) {
		ASSERT(0);
		return;
	}
	wlc_phy_conditional_assert(pi);

#ifdef FAKECHAN
	if (phy_fake_reg_is_enabled(pi)) {
		uint16 orig_val;
		uint16 capture_addr = addr, read_addr = addr;
		bool is_broadcast = FALSE;
		if (addr >= 0x4000 && addr < 0xc000) {
			capture_addr = addr & 0x3fff;
			read_addr = addr & 0x3fff;
			is_broadcast = TRUE;
		}
		orig_val = phy_utils_read_phyreg(pi, read_addr);
		phy_fake_reg_capture_mod(pi, capture_addr,
			orig_val, orig_val & val, NULL, is_broadcast,
			phy_fake_reg_last_read_from_hw(pi));
		if (!phy_fake_reg_is_capture_with_write(pi))
			return;
	}
#endif /* FAKECHAN */

#ifdef PHY_DIRECT_ACCESS
	/* AND: and_mask = val, or_val = 0 */
	if (phy_direct_mask16(pi, addr, val, 0))
		return;
#endif /* PHY_DIRECT_ACCESS */

	W_REG(pi->sh->osh, D11_PHY_REG_ADDR(pi), addr);
	W_REG(pi->sh->osh, D11_PHY_REG_DATA(pi),
	    (uint16)(R_REG(pi->sh->osh, D11_PHY_REG_DATA(pi)) & val));
	pi->phy_wreg = 0;	/* clear reg write metering */
}

void
phy_utils_or_phyreg(phy_info_t *pi, uint16 addr, uint16 val)
{
	wlc_phy_conditional_assert(pi);

	/* Check for valid PHY address access */
	if (addr == INVALID_ADDRESS) {
		ASSERT(addr != INVALID_ADDRESS);
		return;
	}

#ifdef FAKECHAN
	/* Check if fake register mode is enabled */
	if (phy_fake_reg_is_enabled(pi)) {
		uint16 orig_val;
		uint16 final_val;
		uint16 capture_addr = addr, read_addr = addr;
		bool is_broadcast = FALSE;
		/* Remove 0x4000 offset for broadcast registers */
		if (addr >= 0x4000 && addr < 0xc000) {
			capture_addr = addr & 0x3fff;
			read_addr = addr & 0x3fff;
			is_broadcast = TRUE;
		}
		/* Read sets last_read_from_hw as a side-effect */
		orig_val = phy_utils_read_phyreg(pi, read_addr);
		final_val = orig_val | val;
		phy_fake_reg_capture_mod(pi, capture_addr,
			orig_val, final_val, NULL, is_broadcast,
			phy_fake_reg_last_read_from_hw(pi));
		if (!phy_fake_reg_is_capture_with_write(pi))
			return;
	}
#endif /* FAKECHAN */

#ifdef PHY_DIRECT_ACCESS
	/* OR: and_mask = 0xffff (preserve all), or_val = val */
	if (phy_direct_mask16(pi, addr, 0xffff, val))
		return;
#endif /* PHY_DIRECT_ACCESS */

	W_REG(pi->sh->osh, D11_PHY_REG_ADDR(pi), addr);
	W_REG(pi->sh->osh, D11_PHY_REG_DATA(pi),
	    (uint16)(R_REG(pi->sh->osh, D11_PHY_REG_DATA(pi)) | val));
	pi->phy_wreg = 0;	/* clear reg write metering */
}

void
phy_utils_mod_phyreg(phy_info_t *pi, uint16 addr, uint16 mask, uint16 val)
{
	wlc_phy_conditional_assert(pi);

	/* Check for valid PHY address access */
	if (addr == INVALID_ADDRESS) {
		ASSERT(addr != INVALID_ADDRESS);
		return;
	}

#ifdef FAKECHAN
	/* Check if fake register mode is enabled */
	if (phy_fake_reg_is_enabled(pi)) {
		uint16 orig_val;
		uint16 final_val;
		uint16 capture_addr = addr, read_addr = addr;
		bool is_broadcast = FALSE;
		/* Remove 0x4000 offset for broadcast registers */
		if (addr >= 0x4000 && addr < 0xc000) {
			capture_addr = addr & 0x3fff;
			read_addr = addr & 0x3fff;
			is_broadcast = TRUE;
		}
		/* Read sets last_read_from_hw as a side-effect */
		orig_val = phy_utils_read_phyreg(pi, read_addr);
		final_val = (orig_val & ~mask) | (val & mask);
		phy_fake_reg_capture_mod(pi, capture_addr,
			orig_val, final_val, NULL, is_broadcast,
			phy_fake_reg_last_read_from_hw(pi));
		if (!phy_fake_reg_is_capture_with_write(pi))
			return;
	}
#endif /* FAKECHAN */

#ifdef PHY_DIRECT_ACCESS
	{
	bool handled;
	if (mask == 0xffff)
		handled = phy_direct_write16(pi, addr, val);
	else
		handled = phy_direct_mask16(pi, addr, ~mask, (val & mask));
	if (handled) {
#if PHY_DA_DEBUG
		{
		uint16 rb_val;
		phy_da_mod_count++;
		rb_val = uma_read16_wa(pi->phy_direct_window,
		    (addr & ~PHY_DIRECT_BCAST_BIT) * sizeof(uint16));
		if (phy_da_mod_count <= 20 ||
		    (phy_da_mod_count % 1000) == 0) {
			printf("[PHY_DA] MOD addr=0x%04x mask=0x%04x "
			    "val=0x%04x rb=0x%04x mod#%u\n",
			    addr, mask, val, rb_val, phy_da_mod_count);
		}
		}
#endif /* PHY_DA_DEBUG */
		return;
	}
	}
#endif /* PHY_DIRECT_ACCESS */

	W_REG(pi->sh->osh, D11_PHY_REG_ADDR(pi), addr);

	/* Check for full-reg mask to avoid unnecessary R_REG */
	if (mask == 0xffff) {
		W_REG(pi->sh->osh, D11_PHY_REG_DATA(pi), val);
	} else {
		W_REG(pi->sh->osh, D11_PHY_REG_DATA(pi),
		    (uint16)((R_REG(pi->sh->osh, D11_PHY_REG_DATA(pi)) & ~mask) | (val & mask)));
	}
	pi->phy_wreg = 0;	/* clear reg write metering */
}

void
phy_utils_mod_phyreg_val(uint16 addr, uint16 mask, uint16 fieldval, uint16* val)
{
	/* Check for valid PHY address access */
	if (addr == INVALID_ADDRESS) {
		ASSERT(addr != INVALID_ADDRESS);
		return;
	}

	*val = (*val & ~mask) | (fieldval & mask);
}

void
phy_utils_mod_phyreg_p1c(phy_info_t *pi, uint16 addr, uint16 mask, uint16 val)
{
#ifdef P1C_PHYREG_VIA_TABLE
	uint32 tbl_val;
#else
	uint rval;
#if defined(DONGLEBUILD)
	volatile uint32 *r;
#else
	si_t *sih = (si_t*)pi->sh->sih;
	uint bar0win;
#endif /* DONGLEBUILD */
#endif /* P1C_PHYREG_VIA_TABLE */

	wlc_phy_conditional_assert(pi);

	/* Check for valid PHY address access */
	if (addr == INVALID_ADDRESS) {
		ASSERT(addr != INVALID_ADDRESS);
		return;
	}

#ifdef FAKECHAN
	/* Check if fake register mode is enabled */
	if (phy_fake_reg_is_enabled(pi)) {
		uint16 orig_val;
		uint16 final_val;
		uint16 p1c_addr = addr | 0xc000;
		/* Read sets last_read_from_hw as a side-effect */
		orig_val = phy_utils_read_phyreg(pi, p1c_addr);
		final_val = (orig_val & ~mask) | (val & mask);
		phy_fake_reg_capture_mod(pi, p1c_addr,
			orig_val, final_val, NULL, FALSE,
			phy_fake_reg_last_read_from_hw(pi));
		if (!phy_fake_reg_is_capture_with_write(pi))
			return;
	}
#endif /* FAKECHAN */

	addr = addr | 0xc000;

#ifdef P1C_PHYREG_VIA_TABLE
	wlc_phy_table_read_acphy(pi, ACPHY_TBL_ID_VASIPREGISTERS, 1, addr, 32, &tbl_val);
	tbl_val = ((tbl_val & ~mask) | (val & mask));
	wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_VASIPREGISTERS, 1, addr, 32, &tbl_val);
#else
#if defined(DONGLEBUILD)
	addr = addr & 0x3fff;
	r = (volatile uint32 *)((volatile char *)0x284f0000 + (addr<<1));
	rval = R_REG(pi->sh->osh, (volatile uint16*)r);
	rval = ((rval & ~mask) | (val & mask));
	W_REG(pi->sh->osh, (volatile uint16*)r, rval);
#else
	/* access the p1c phyregs with regbase */
	bar0win = 0x284f0000 + ((addr & 0x3fff) << 1);
	si_backplane_access(sih, bar0win, sizeof(uint16), &rval, TRUE);
	rval = ((rval & ~mask) | (val & mask));
	si_backplane_access(sih, bar0win, sizeof(uint16), &rval, FALSE);
#endif /* DONGLEBUILD */
#endif /* P1C_PHYREG_VIA_TABLEP1C_PHYREG_VIA_TABLE */
}

#if defined(BCMDBG_PHYREGS_TRACE)
void
phy_utils_mod_phyreg_p1c_debug(phy_info_t *pi, uint16 addr, uint16 mask, uint16 val,
	const char *reg_name)
{
	/* Check for valid phy address access */
	if (addr == INVALID_ADDRESS) {
		PHY_ERROR(("wl%d: Reg \""EF_CHAR16"\" invalid for phy rev %d\n", pi->sh->unit,
		          EF_B2C_SAFE_LEN_16(reg_name), pi->pubpi->phy_rev));
		ASSERT(addr != INVALID_ADDRESS);
	} else {
		phy_utils_mod_phyreg_p1c(pi, addr, mask, val);
	}
}
#endif /* BCMDBG_PHYREGS_TRACE */

#if defined(BCMDBG_PHYREGS_TRACE)
void
phy_utils_mod_phyreg_debug(phy_info_t *pi, uint16 addr, uint16 mask, uint16 val,
	const char *reg_name)
{
	/* Check for valid phy address access */
	if (addr == INVALID_ADDRESS) {
		PHY_ERROR(("wl%d: Reg \""EF_CHAR16"\" invalid for phy rev %d\n", pi->sh->unit,
		          EF_B2C_SAFE_LEN_16(reg_name), pi->pubpi->phy_rev));
		ASSERT(addr != INVALID_ADDRESS);
	} else {
		phy_utils_mod_phyreg(pi, addr, mask, val);
	}
}

void
phy_utils_mod_phyreg_val_debug(phy_info_t *pi, uint16 addr, uint16 mask,
				uint16 fieldval, uint16* val, const char *reg_name)
{
	/* Check for valid PHY address access */
	if (addr == INVALID_ADDRESS) {
		PHY_ERROR(("wl%d: Reg \""EF_CHAR16"\" invalid for phy rev %d\n", pi->sh->unit,
		          EF_B2C_SAFE_LEN_16(reg_name), pi->pubpi->phy_rev));
		ASSERT(addr != INVALID_ADDRESS);
		return;
	} else {
		phy_utils_mod_phyreg_val(addr, mask, fieldval, val);
	}
}
#endif /* BCMDBG_PHYREGS_TRACE */

void
phy_utils_gen_phyreg(phy_info_t *pi, uint16 addr, uint16 mask, uint16 val,
	uint16* orig_reg_addr, uint16* orig_reg_data,
	uint16* updated_reg_addr, uint16* updated_reg_data)
{
	*orig_reg_addr = addr;
	*orig_reg_data = phy_utils_read_phyreg(pi, addr);

	*updated_reg_addr = addr;
	*updated_reg_data = (((*orig_reg_data) & ~mask) | (val & mask));
}

/* Do the initial table address write given the phy specific table access register
 * locations, the table ID and offset to start read/write operations
 */
void
phy_utils_write_phytable_addr(phy_info_t *pi, uint tbl_id, uint tbl_offset,
				uint16 tblAddr, uint16 tblDataHi, uint16 tblDataLo)
{
	PHY_TRACE(("wl%d: %s ID %u offset %u\n", pi->sh->unit, __FUNCTION__, tbl_id, tbl_offset));

	phy_utils_write_phyreg(pi, tblAddr, (tbl_id << 10) | tbl_offset);

	pi->tbl_data_hi = tblDataHi;
	pi->tbl_data_lo = tblDataLo;
}

/* Write the given value to the phy table which has been set up with an earlier call
 * to phy_utils_write_phytable_addr()
 */
void
phy_utils_write_phytable_data(phy_info_t *pi, uint width, uint32 val)
{
	ASSERT((width == 8) || (width == 16) || (width == 32));

	PHY_TRACE(("wl%d: %s width %u val %u\n", pi->sh->unit, __FUNCTION__, width, val));

	if (width == 32) {
		/* width is 32-bit */
		phy_utils_write_phyreg(pi, pi->tbl_data_hi, (uint16)(val >> 16));
		phy_utils_write_phyreg(pi, pi->tbl_data_lo, (uint16)val);
	} else {
		/* width is 16-bit or 8-bit */
		phy_utils_write_phyreg(pi, pi->tbl_data_lo, (uint16)val);
	}
}

/* Takes the table name, list of entries, offset to load the table,
 * see xxxphyprocs.tcl, proc xxxphy_write_table
 */
void
phy_utils_write_phytable(phy_info_t *pi, const phytbl_info_t *ptbl_info, uint16 tblAddr,
	uint16 tblDataHi, uint16 tblDataLo)
{
	uint    idx;
	uint    tbl_id     = ptbl_info->tbl_id;
	uint    tbl_offset = ptbl_info->tbl_offset;
	uint	tbl_width = ptbl_info->tbl_width;
	const uint8  *ptbl_8b    = (const uint8  *)ptbl_info->tbl_ptr;
	const uint16 *ptbl_16b   = (const uint16 *)ptbl_info->tbl_ptr;
	const uint32 *ptbl_32b   = (const uint32 *)ptbl_info->tbl_ptr;

	ASSERT((tbl_width == 8) || (tbl_width == 16) ||
		(tbl_width == 32));

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	phy_utils_write_phyreg(pi, tblAddr, (tbl_id << 10) | tbl_offset);

	for (idx = 0; idx < ptbl_info->tbl_len; idx++) {
		if (tbl_width == 32) {
			/* width is 32-bit */
			phy_utils_write_phyreg(pi, tblDataHi, (uint16)(ptbl_32b[idx] >> 16));
			phy_utils_write_phyreg(pi, tblDataLo, (uint16)ptbl_32b[idx]);
		} else if (tbl_width == 16) {
			/* width is 16-bit */
			phy_utils_write_phyreg(pi, tblDataLo, ptbl_16b[idx]);
		} else {
			/* width is 8-bit */
			phy_utils_write_phyreg(pi, tblDataLo, ptbl_8b[idx]);
		}
	}
}

void
phy_utils_read_phytable(phy_info_t *pi, const phytbl_info_t *ptbl_info, uint16 tblAddr,
	uint16 tblDataHi, uint16 tblDataLo)
{
	uint    idx;
	uint    tbl_id     = ptbl_info->tbl_id;
	uint    tbl_offset = ptbl_info->tbl_offset;
	uint	tbl_width = ptbl_info->tbl_width;
	uint8  *ptbl_8b    = (uint8  *)(uintptr)ptbl_info->tbl_ptr;
	uint16 *ptbl_16b   = (uint16 *)(uintptr)ptbl_info->tbl_ptr;
	uint32 *ptbl_32b   = (uint32 *)(uintptr)ptbl_info->tbl_ptr;

	ASSERT((tbl_width == 8) || (tbl_width == 16) ||
		(tbl_width == 32) || (tbl_width == 64));

	phy_utils_write_phyreg(pi, tblAddr, (tbl_id << 10) | tbl_offset);

	for (idx = 0; idx < ptbl_info->tbl_len; idx++) {
		if (tbl_width == 32) {
			/* width is 32-bit */
			ptbl_32b[idx]  =  phy_utils_read_phyreg(pi, tblDataLo);
			ptbl_32b[idx] |= (phy_utils_read_phyreg(pi, tblDataHi) << 16);
		} else if (tbl_width == 16) {
			/* width is 16-bit */
			ptbl_16b[idx]  =  phy_utils_read_phyreg(pi, tblDataLo);
		} else {
			/* width is 8-bit */
			ptbl_8b[idx]   =  (uint8)phy_utils_read_phyreg(pi, tblDataLo);
		}
	}
}

/* Extended table write feature introduced with ACPHY */
/* Takes the table name, list of entries, offset to load the table,
 * see xxxphyprocs.tcl, proc xxxphy_write_table
 */
void
phy_utils_write_phytable_ext(phy_info_t *pi, const phytbl_info_t *ptbl_info, uint16 tblId,
	uint16 tblOffset, uint16 tblDataWide, uint16 tblDataHi, uint16 tblDataLo)
{
	uint    idx;
	uint 	idx48, idx60, word_idx;
	uint32  data32;
	uint16  data16;
	uint    tbl_id     = ptbl_info->tbl_id;
	uint    tbl_offset = ptbl_info->tbl_offset;
	uint	tbl_width = ptbl_info->tbl_width;
	const uint8  *ptbl_8b    = (const uint8  *)ptbl_info->tbl_ptr;
	const uint16 *ptbl_16b   = (const uint16 *)ptbl_info->tbl_ptr;
	const uint32 *ptbl_32b   = (const uint32 *)ptbl_info->tbl_ptr;
	ASSERT((tbl_width == 8) || (tbl_width == 16) || (tbl_width == 32) ||
		(tbl_width == 42) || (tbl_width == 48) || (tbl_width == 56) || (tbl_width == 60) ||
		(tbl_width == 64));

	PHY_TRACE(("wl%d: %s ID %u offset %u\n",
		pi->sh->unit, __FUNCTION__, tbl_id, tbl_offset));

	pi->tbl_data_wide = tblDataWide;
	phy_utils_write_phyreg(pi, tblId, (uint16) tbl_id);
	phy_utils_write_phyreg(pi, tblOffset, (uint16) tbl_offset);

	for (idx = 0; idx < ptbl_info->tbl_len; idx++) {
		switch (tbl_width) {
		case 56:
		case 60:
		case 64:
			/* width is 56/60/64 bits */
			idx60 = 2 * idx;
			for (word_idx = 0; word_idx < 2; word_idx++) {
				data32 = ptbl_32b[idx60+word_idx];

				data16 = (uint16) (data32 & 0xFFFF);
				if (word_idx == 0) {
					phy_utils_write_phyreg(pi,
					    tblDataWide, data16);
				} else {
					phy_utils_write_phyreg_wide(
					    pi, data16);
				}

				data16 =
				    (uint16) ((data32 >> 16) & 0xFFFF);
				phy_utils_write_phyreg_wide(pi, data16);
			}
			break;

		case 42:
		case 48:
			/* width is 48-bit */
			idx48 = 3 * idx;
			for (word_idx = 0; word_idx < 3; word_idx++) {
				if (word_idx == 0) {
					phy_utils_write_phyreg(pi,
					    tblDataWide,
					    (uint16)(ptbl_16b[
					    idx48 + word_idx]));
				} else {
					phy_utils_write_phyreg_wide(
					    pi,
					    (uint16)(ptbl_16b[
					    idx48 + word_idx]));
				}
			}
			break;

		case 32:
			/* width is 32-bit */
			phy_utils_write_phyreg(pi, tblDataHi, (uint16)(ptbl_32b[idx] >> 16));
			phy_utils_write_phyreg(pi, tblDataLo, (uint16)ptbl_32b[idx]);
			break;

		case 16:
			/* width is 16-bit */
			phy_utils_write_phyreg(pi, tblDataLo, ptbl_16b[idx]);
			break;

		case 8:
			/* width is 8-bit */
			phy_utils_write_phyreg(pi, tblDataLo, ptbl_8b[idx]);
		}
	}
}

/* Extended table read feature introduced with ACPHY */
void
phy_utils_read_phytable_ext(phy_info_t *pi, const phytbl_info_t *ptbl_info, uint16 tblId,
	uint16 tblOffset, uint16 tblDataWide, uint16 tblDataHi, uint16 tblDataLo)
{
	uint    idx;
	uint    idx48, idx60, word_idx;
	uint32  data32;
	uint16  data16;
	uint    tbl_id     = ptbl_info->tbl_id;
	uint    tbl_offset = ptbl_info->tbl_offset;
	uint	tbl_width = ptbl_info->tbl_width;
	uint8  *ptbl_8b    = (uint8  *)(uintptr)ptbl_info->tbl_ptr;
	uint16 *ptbl_16b   = (uint16 *)(uintptr)ptbl_info->tbl_ptr;
	uint32 *ptbl_32b   = (uint32 *)(uintptr)ptbl_info->tbl_ptr;

	ASSERT((tbl_width == 8) || (tbl_width == 16) ||
		(tbl_width == 32) || (tbl_width == 42) ||
		(tbl_width == 48) || (tbl_width == 56) ||
		(tbl_width == 60) || (tbl_width == 64));

	pi->tbl_data_wide = tblDataWide;
	phy_utils_write_phyreg(pi, tblId, (uint16) tbl_id);
	phy_utils_write_phyreg(pi, tblOffset, (uint16) tbl_offset);

	switch (tbl_width) {
	case 8:
		break;
	case 16:
	case 42:
	case 48:
		ASSERT(((uintptr)ptbl_16b & 0x1) == 0);
		break;
	case 32:
	case 56:
	case 60:
	case 64:
		ASSERT(((uintptr)ptbl_32b & 0x3) == 0); /* must be 4 bytes aligned */
		break;
	}

	for (idx = 0; idx < ptbl_info->tbl_len; idx++) {
		switch (tbl_width) {
		case 56:
		case 60:
		case 64:
			/* width is 56/60/64 bits */

			/* Here the data is accessed with a 32-bit pointer. The lowest 32-bit word
			   is at the lowest memory address.

			   The assumption is that the data buffer passed in is (2 * tbl_len)
			   where tbl_len is the number of table entries to write
			*/
			idx60 = 2 * idx;
			for (word_idx = 0; word_idx < 2; word_idx++) {
				if (word_idx == 0) {
					data16 = phy_utils_read_phyreg(pi, tblDataWide);
				} else {
					data16 = phy_utils_read_phyreg_wide(pi);
				}

				data32 = (uint32) phy_utils_read_phyreg_wide(pi);
				data32 = (data32 << 16) | (uint32)data16;
				ptbl_32b[idx60+word_idx] = data32;
			}

			break;
		case 42:
		case 48:
			/* width is 48-bit */

			/* Here the data is accessed with a 16-bit pointer. The lowest 16-bit word
			   is at the lowest memory address.

			   The assumption is that the data buffer passed in is (3 * tbl_len)
			   where tbl_len is the number of table entries to read
			*/
			idx48 = 3 * idx;
			for (word_idx = 0; word_idx < 3; word_idx++) {
				if (word_idx == 0) {
					ptbl_16b[idx48+word_idx] = phy_utils_read_phyreg(pi,
						tblDataWide);
				} else {
					ptbl_16b[idx48+word_idx] = phy_utils_read_phyreg_wide(pi);
				}
			}
			break;

		case 32:
			/* width is 32-bit */
			ptbl_32b[idx]  =  phy_utils_read_phyreg(pi, tblDataLo);
			ptbl_32b[idx] |= (phy_utils_read_phyreg(pi, tblDataHi) << 16);
			break;

		case 16:
			/* width is 16-bit */
			ptbl_16b[idx]  =  phy_utils_read_phyreg(pi, tblDataLo);
			break;

		case 8:
			/* width is 8-bit */
			ptbl_8b[idx]   =  (uint8)phy_utils_read_phyreg(pi, tblDataLo);
		}
	}
}

void
phy_utils_read_common_phytable(phy_info_t *pi, uint32 tbl_id,
	const void *tbl_ptr, uint32 tbl_len, uint32 tbl_width,
	uint32 tbl_offset,
	void (*tbl_rfunc)(phy_info_t *, phytbl_info_t *))
{
	phytbl_info_t tab;
	tab.tbl_id = tbl_id;
	tab.tbl_ptr = tbl_ptr;	/* ptr to buf */
	tab.tbl_len = tbl_len;			/* # values   */
	tab.tbl_width = tbl_width;			/* gain_val_tbl_rev3 */
	tab.tbl_offset = tbl_offset;		/* tbl offset */
	tbl_rfunc(pi, &tab);
}

void
phy_utils_write_common_phytable(phy_info_t *pi, uint32 tbl_id, const void *tbl_ptr,
	uint32 tbl_len, uint32 tbl_width, uint32 tbl_offset,
	void (*tbl_wfunc)(phy_info_t *, const phytbl_info_t *))
{

	phytbl_info_t tab;
	tab.tbl_id = tbl_id;
	tab.tbl_ptr = tbl_ptr;	/* ptr to buf */
	tab.tbl_len = tbl_len;			/* # values   */
	tab.tbl_width = tbl_width;			/* gain_val_tbl_rev3 */
	tab.tbl_offset = tbl_offset;		/* tbl offset */
	tbl_wfunc(pi, &tab);
}

/* Generic routines to read and write sets of phy regs */
/* Callers to make sure the clocks are on, memory for the save/restore space is valid */

typedef enum access_phy_or_radio {
	ACCESS_PHY = 0,
	ACCESS_RADIO = 1
} access_phy_or_radio;

/*
 * regs_bulkread - Table driven read of multiple PHY or RADIO registers
 *
 * Parameters:
 *   pi           - Phy Info for the call to read_XXX_reg()
 *   addrvals     - A series of uint16: addr1, value1, addr2, value2, ..., addrN, valueN
 *                  The register contents are written into the "valueX" elements.
 *   nregs        - Number of registers to read.
 *                  There are this many addresses *plus* this many values in the array parameter.
 *   which        - Whether reading PHY or RADIO registers
 */
static void
regs_bulkread(phy_info_t *pi, uint16 *addrvals, uint32 nregs, access_phy_or_radio which)
{
	/* Pointer to step through array of address/value pairs. */
	uint16 * reginfop = addrvals;

	/*
	 * Use a function pointer to choose between
	 * access PHY or RADIO registers.
	 */
	uint16 (*readfp)(phy_info_t*, uint16) = 0;

	if (which == ACCESS_PHY)
		readfp = phy_utils_read_phyreg;
	else
		readfp = phy_utils_read_radioreg;

	/*
	 * Read the registers using address from the array parameters,
	 * and store the results back into the array.
	 */
	while (reginfop < addrvals + (2 * nregs)) {
		reginfop[1] = readfp(pi, reginfop[0]);
		reginfop += 2;
	}
}

/*
 * regs_bulkwrite - Table driven write of multiple PHY registers
 *
 * Parameters:
 *   pi           - Phy Info for the call to phy_utils_read_phyreg()
 *   addrvals     - A series of uint16: addr1, value1, addr2, value2, ..., addrN, valueN
 *                  The register contents are written into the "valueX" elements.
 *   nregs        - Number of registers to read.
 *                  There are this many addresses *plus* this many values in the array parameter.
 *   which        - Whether reading phy or radio registers (0=phy, 1=radio)
 */
static void
regs_bulkwrite(phy_info_t *pi, const uint16 *addrvals, uint32 nregs, access_phy_or_radio which)
{
	/* Pointer to step through array of address/value pairs. */
	const uint16 *reginfop = addrvals;

	/*
	 * Use a function pointer to choose between
	 * accessing PHY or RADIO registers.
	 */
	void (*writefp)(phy_info_t*, uint16 addr, uint16 value) = 0;

	if (which == ACCESS_PHY)
		writefp = phy_utils_write_phyreg;
	else
		writefp = phy_utils_write_radioreg;

	while (reginfop < addrvals + (2 * nregs)) {
		writefp(pi, reginfop[0], reginfop[1]);
		reginfop += 2;
	}
}

void
phy_utils_bulkread_phyregs(phy_info_t *pi, uint16 *addrvals, uint32 nregs)
{
	regs_bulkread(pi, addrvals, nregs, ACCESS_PHY);
}

void
phy_utils_bulkwrite_phyregs(phy_info_t *pi, const uint16 *addrvals, uint32 nregs)
{
	regs_bulkwrite(pi, addrvals, nregs, ACCESS_PHY);
}

void
phy_utils_bulkread_radioregs(phy_info_t *pi, uint16 *addrvals, uint32 nregs)
{
	regs_bulkread(pi, addrvals, nregs, ACCESS_RADIO);
}

void
phy_utils_bulkwrite_radioregs(phy_info_t *pi, const uint16 *addrvals, uint32 nregs)
{
	regs_bulkwrite(pi, addrvals, nregs, ACCESS_RADIO);
}

void
phy_utils_bulkmod_phyregs(phy_info_t *pi, uint16 *regs, uint16 *mask, uint16 *val, uint32 nregs)
{
	uint32 i;

	for (i = 0; i < nregs; i++)
		phy_utils_mod_phyreg(pi, regs[i], mask[i], val[i]);
}

static void
wlc_phy_conditional_assert(phy_info_t *pi)
{
	BCM_REFERENCE(pi);

#ifdef CHECK_MACSUSPEND_REGACCESS
	ASSERT(!(R_REG(pi->sh->osh, D11_MACCONTROL(pi)) & MCTL_EN_MAC));
	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));
#endif
}

/* direct phy register read without pi structure
 * this can be used at preattach or so
 */
uint16
phy_utils_read_phyreg_nopi(prephy_info_t *pi, d11regs_t *regs, uint16 addr)
{
	W_REG(pi->sh->osh, D11_PHY_REG_ADDR_ALTBASE(regs, pi->regoffsets), addr);
	return (R_REG(pi->sh->osh, D11_PHY_REG_DATA_ALTBASE(regs, pi->regoffsets)));
}

/* direct phy register write without pi structure
 * this can be used at preattach or so
 */
void
phy_utils_write_phyreg_nopi(prephy_info_t *pi, d11regs_t *regs, uint16 addr, uint16 val)
{
	W_REG(pi->sh->osh,
		(volatile uint32 *)(uintptr)(D11_PHY_REG_ADDR_ALTBASE(regs, pi->regoffsets)),
		addr | (val << 16));
}

void
phy_utils_enable_ihrp(phy_info_t *pi)
{
#ifdef PHY_DIRECT_ACCESS
	uint corerev = pi->sh->corerev;
	struct uma_window *saved_win = pi->phy_direct_window;

	printf("[PHY_DA] enable_ihrp: ENTER corerev=%u clk=%d win=%p\n",
		corerev, pi->sh->clk, pi->phy_direct_window);

	/*
	 * Temporarily NULL the UMA window so that the clock-enable
	 * register writes below go through the indirect MAC path.
	 * IHRP is not accessible until these clocks are running.
	 * This is safe because PHY register access is single-threaded
	 * (protected by enter/exit and MAC suspend).
	 */
	pi->phy_direct_window = NULL;
#endif /* PHY_DIRECT_ACCESS */

	/* Step 1: Enable PHY clock (MAC register, not IHRP) */
	OR_REG(pi->sh->osh, D11_PSM_PHY_CTL(pi), (uint16)PHYCTL_PHYCLKEN_GE128);

	/* Step 2: Enable VASIP clock via dacClkCtrl.vasipClkEn */
	MOD_PHYREG(pi, dacClkCtrl, vasipClkEn, 1);
	ASSERT(READ_PHYREGFLD(pi, dacClkCtrl, vasipClkEn) != 0);

#ifdef PHY_DIRECT_ACCESS
	pi->phy_direct_window = saved_win;
	printf("[PHY_DA] enable_ihrp: clocks enabled, window restored\n");
#endif /* PHY_DIRECT_ACCESS */

	/* Step 3: Take NI700 PHY slave port out of reset */
	if (si_chiptype_is_nci(pi->sh->sih)) {
		uint32 reset_val = 0, phys_addr;

		/* Get first PHY slave port wrap address */
		phys_addr = si_get_nth_slave_wrapper(pi->sh->sih, ACPHY_CORE_ID, 0, 0);
		ASSERT(phys_addr);
		phys_addr += SI_NI700_CFGNI_IDM_RESET_CONTROL;
		si_backplane_access(pi->sh->sih, phys_addr,
			sizeof(reset_val), &reset_val, FALSE);
	}

#ifdef PHY_DIRECT_ACCESS
	printf("[PHY_DA] enable_ihrp: DONE\n");
#endif /* PHY_DIRECT_ACCESS */
}

#ifdef PHY_DIRECT_ACCESS
int
BCMATTACHFN(phy_utils_direct_access_init)(phy_info_t *pi)
{
	uint32 phy_ihrp_base_pa;
	uint corerev = pi->sh->corerev;

	printf("[PHY_DA] direct_access_init: ENTER corerev=%u clk=%d\n",
		corerev, pi->sh->clk);

	if (pi->sh->clk) {
		phy_utils_enable_ihrp(pi);
	} else {
		printf("[PHY_DA] direct_access_init: clk OFF, skip enable_ihrp\n");
	}

	phy_ihrp_base_pa = uma_get_core_pa(pi->sh->osh, ACPHY_CORE_ID, 0,
		CORE_SLAVE_PORT_0, CORE_BASE_ADDR_0,
		PHY_IHRP_OFFSET_FOR_REV(corerev));

	printf("[PHY_DA] direct_access_init: ihrp_base_pa=0x%08x offset=0x%x "
		"win_size=0x%lx\n", phy_ihrp_base_pa,
		PHY_IHRP_OFFSET_FOR_REV(corerev),
		(unsigned long)PHY_REG_WINDOW_SIZE);

	if (phy_ihrp_base_pa == 0) {
		printf("[PHY_DA] direct_access_init: FAILED - base_pa is 0\n");
		return BCME_ERROR;
	}

	/*
	 * TODO: For NIC builds, consider adding UMA_WINDOW_FLAG_PREFER_BAR
	 * to avoid per-access BAR0 window manipulation overhead.
	 * Current target (6718A0) is dongle-only so direct AXI is optimal.
	 */
	pi->phy_direct_window = uma_window_create(pi->sh->osh, phy_ihrp_base_pa,
		PHY_REG_WINDOW_SIZE, UMA_WINDOW_FLAG_WORD_SIZE_16,
		NULL, "PHY_REGS_DIRECT");

	if (pi->phy_direct_window == NULL) {
		printf("[PHY_DA] direct_access_init: FAILED - window NULL\n");
		return BCME_NOMEM;
	}

#if PHY_DIRECT_BCAST_ENABLE
	/*
	 * phy_percore_ranges[] is derived from BCM6718A0
	 * (phy_rev 139).  Catch misuse on future revisions.
	 */
	ASSERT(pi->pubpi->phy_rev == 139);
#endif /* PHY_DIRECT_BCAST_ENABLE */

	pi->phy_direct_access_enabled = TRUE;
	pi->phy_direct_window_saved = NULL;

	printf("[PHY_DA] direct_access_init: SUCCESS win=%p\n",
		pi->phy_direct_window);
	return BCME_OK;
}

void
BCMATTACHFN(phy_utils_direct_access_deinit)(phy_info_t *pi)
{
	struct uma_window *win = pi->phy_direct_window;

	if (win == NULL)
		win = pi->phy_direct_window_saved;
	if (win != NULL)
		uma_window_destroy(win);
	pi->phy_direct_window = NULL;
	pi->phy_direct_window_saved = NULL;
	pi->phy_direct_access_enabled = FALSE;
}

void
phy_utils_direct_access_enable(phy_info_t *pi, bool enable)
{
	if (enable && !pi->phy_direct_access_enabled) {
		pi->phy_direct_window = pi->phy_direct_window_saved;
		pi->phy_direct_window_saved = NULL;
		pi->phy_direct_access_enabled = TRUE;
		printf("[PHY_DA] runtime ENABLED win=%p\n",
			pi->phy_direct_window);
	} else if (!enable && pi->phy_direct_access_enabled) {
		pi->phy_direct_window_saved = pi->phy_direct_window;
		pi->phy_direct_window = NULL;
		pi->phy_direct_access_enabled = FALSE;
		printf("[PHY_DA] runtime DISABLED (saved win=%p)\n",
			pi->phy_direct_window_saved);
	}
}

bool
phy_utils_direct_access_is_enabled(phy_info_t *pi)
{
	return pi->phy_direct_access_enabled;
}
#endif /* PHY_DIRECT_ACCESS */

#ifdef RADIO_DIRECT_ACCESS
int
BCMATTACHFN(phy_utils_radio_direct_access_init)(phy_info_t *pi)
{
	uint32 radiodig_base_pa;

	printf("[RADIO_DA] radio_direct_access_init: ENTER corerev=%u clk=%d\n",
		pi->sh->corerev, pi->sh->clk);

	radiodig_base_pa = RADIODIG_BASE_PA;

	pi->radio_direct_window = uma_window_create(pi->sh->osh, radiodig_base_pa,
		RADIODIG_WINDOW_SIZE, 0, NULL, "RADIO_DIG_ALL");

	if (pi->radio_direct_window == NULL) {
		printf("[RADIO_DA] radio_direct_access_init: FAILED - window NULL\n");
		return BCME_NOMEM;
	}

	pi->radio_direct_window_saved = NULL;
	pi->radio_direct_access_enabled = TRUE;

	printf("[RADIO_DA] radio_direct_access_init: "
		"SUCCESS win=%p base=0x%08x size=0x%x\n",
		pi->radio_direct_window, radiodig_base_pa,
		(uint32)RADIODIG_WINDOW_SIZE);
	return BCME_OK;
}

void
BCMATTACHFN(phy_utils_radio_direct_access_deinit)(phy_info_t *pi)
{
	struct uma_window *win = pi->radio_direct_window;

	if (win == NULL)
		win = pi->radio_direct_window_saved;
	if (win != NULL)
		uma_window_destroy(win);
	pi->radio_direct_window = NULL;
	pi->radio_direct_window_saved = NULL;
	pi->radio_direct_access_enabled = FALSE;
}

void
phy_utils_radio_direct_access_enable(phy_info_t *pi, bool enable)
{
	if (enable && !pi->radio_direct_access_enabled) {
		pi->radio_direct_window = pi->radio_direct_window_saved;
		pi->radio_direct_window_saved = NULL;
		pi->radio_direct_access_enabled = TRUE;
		printf("[RADIO_DA] runtime ENABLED win=%p\n",
			pi->radio_direct_window);
	} else if (!enable && pi->radio_direct_access_enabled) {
		pi->radio_direct_window_saved = pi->radio_direct_window;
		pi->radio_direct_window = NULL;
		pi->radio_direct_access_enabled = FALSE;
		printf("[RADIO_DA] runtime DISABLED (saved win=%p)\n",
			pi->radio_direct_window_saved);
	}
}

bool
phy_utils_radio_direct_access_is_enabled(phy_info_t *pi)
{
	return pi->radio_direct_access_enabled;
}
#endif /* RADIO_DIRECT_ACCESS */

/* ---- Direct Access IOVAR support ---- */

#if defined(PHY_DIRECT_ACCESS) || defined(RADIO_DIRECT_ACCESS)

enum {
#ifdef PHY_DIRECT_ACCESS
	IOV_PHY_DIRECT_ACCESS = 1,
#endif /* PHY_DIRECT_ACCESS */
#ifdef RADIO_DIRECT_ACCESS
	IOV_RADIO_DIRECT_ACCESS = 2
#endif /* RADIO_DIRECT_ACCESS */
};

static const bcm_iovar_t phy_direct_access_iovars[] = {
#ifdef PHY_DIRECT_ACCESS
	{"phy_direct_access", IOV_PHY_DIRECT_ACCESS,
		0, 0, IOVT_BOOL, 0},
#endif /* PHY_DIRECT_ACCESS */
#ifdef RADIO_DIRECT_ACCESS
	{"radio_direct_access", IOV_RADIO_DIRECT_ACCESS,
		0, 0, IOVT_BOOL, 0},
#endif /* RADIO_DIRECT_ACCESS */
	{NULL, 0, 0, 0, 0, 0}
};

static int
phy_direct_access_doiovar(void *ctx, uint32 aid,
	void *p, uint plen, void *a, uint alen,
	uint vsize, struct wlc_if *wlcif)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	int32 int_val = 0;
	int32 *ret_int_ptr = (int32 *)a;

	BCM_REFERENCE(alen);
	BCM_REFERENCE(vsize);
	BCM_REFERENCE(wlcif);

	if (plen >= (uint)sizeof(int_val))
		bcopy(p, &int_val, sizeof(int_val));

	switch (aid) {
#ifdef PHY_DIRECT_ACCESS
	case IOV_GVAL(IOV_PHY_DIRECT_ACCESS):
		*ret_int_ptr =
			phy_utils_direct_access_is_enabled(pi) ? 1 : 0;
		break;
	case IOV_SVAL(IOV_PHY_DIRECT_ACCESS):
		phy_utils_direct_access_enable(pi,
			(int_val != 0) ? TRUE : FALSE);
		break;
#endif /* PHY_DIRECT_ACCESS */
#ifdef RADIO_DIRECT_ACCESS
	case IOV_GVAL(IOV_RADIO_DIRECT_ACCESS):
		*ret_int_ptr =
			phy_utils_radio_direct_access_is_enabled(pi) ?
			1 : 0;
		break;
	case IOV_SVAL(IOV_RADIO_DIRECT_ACCESS):
		phy_utils_radio_direct_access_enable(pi,
			(int_val != 0) ? TRUE : FALSE);
		break;
#endif /* RADIO_DIRECT_ACCESS */
	default:
		return BCME_UNSUPPORTED;
	}

	return BCME_OK;
}

#endif /* PHY_DIRECT_ACCESS || RADIO_DIRECT_ACCESS */

int
BCMATTACHFN(phy_direct_access_register_iovt)(phy_info_t *pi,
	wlc_iocv_info_t *ii)
{
#if defined(PHY_DIRECT_ACCESS) || defined(RADIO_DIRECT_ACCESS)
	wlc_iovt_desc_t iovd;
#if defined(WLC_PATCH_IOCTL)
	wlc_iov_disp_fn_t disp_fn = IOV_PATCH_FN;
	const bcm_iovar_t *patch_table = IOV_PATCH_TBL;
#else
	wlc_iov_disp_fn_t disp_fn = NULL;
	const bcm_iovar_t *patch_table = NULL;
#endif /* WLC_PATCH_IOCTL */

	ASSERT(ii != NULL);
	ASSERT(pi != NULL);

	wlc_iocv_init_iovd(phy_direct_access_iovars,
		NULL, NULL,
		phy_direct_access_doiovar, disp_fn, patch_table, pi,
		&iovd);

	return wlc_iocv_register_iovt(ii, &iovd);
#else
	BCM_REFERENCE(pi);
	BCM_REFERENCE(ii);
	return BCME_OK;
#endif /* PHY_DIRECT_ACCESS || RADIO_DIRECT_ACCESS */
}
