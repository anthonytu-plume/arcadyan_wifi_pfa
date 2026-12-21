/*
 * ACPHY RFEM (WSD) module - SROM20 register-sequencer support.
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
 * $Id: phy_ac_rfem_srom.c 874415 2026-06-16 23:23:10Z $
 */

#include <phy_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <phy_mem.h>
#include <phy_utils_var.h>

#ifdef PHY_RFEM

#include "phy_ac_rfem_int.h"

static const char BCMATTACHDATA(rstr_rfem_sb_cfg)[] = "rfem_sb_cfg";
static const char BCMATTACHDATA(rstr_rfemreg_master_en)[] = "rfemreg_master_en";
static const char BCMATTACHDATA(rstr_rfem_percore_cfg)[] = "rfem_percore_cfg";
static const char BCMATTACHDATA(rstr_rfemreg2g_cfg)[] = "rfemreg2g_cfg";
static const char BCMATTACHDATA(rstr_rfemreg5g_cfg)[] = "rfemreg5g_cfg";
static const char BCMATTACHDATA(rstr_rfemreg6g_cfg)[] = "rfemreg6g_cfg";
static const char BCMATTACHDATA(rstr_rfem2g_percore_regAddr01)[] = "rfem2g_percore_regAddr01";
static const char BCMATTACHDATA(rstr_rfem5g_percore_regAddr01)[] = "rfem5g_percore_regAddr01";
static const char BCMATTACHDATA(rstr_rfem6g_percore_regAddr01)[] = "rfem6g_percore_regAddr01";
static const char BCMATTACHDATA(rstr_rfem2g_percore_regAddr23)[] = "rfem2g_percore_regAddr23";
static const char BCMATTACHDATA(rstr_rfem5g_percore_regAddr23)[] = "rfem5g_percore_regAddr23";
static const char BCMATTACHDATA(rstr_rfem6g_percore_regAddr23)[] = "rfem6g_percore_regAddr23";
static const char BCMATTACHDATA(rstr_rfem5g_reg)[] = "rfem5g_reg";
static const char BCMATTACHDATA(rstr_rfem6g_reg)[] = "rfem6g_reg";
static const char BCMATTACHDATA(rstr_rfem2g_sb_regAddr)[] = "rfem2g_sb_regAddr";
static const char BCMATTACHDATA(rstr_rfem5g_sb_regAddr)[] = "rfem5g_sb_regAddr";
static const char BCMATTACHDATA(rstr_rfem6g_sb_regAddr)[] = "rfem6g_sb_regAddr";
/* per-core subband value array variable names for regs 0-1 (rfem01_core{c}_sb[0..21]) */
static const char * const BCMATTACHDATA(rstr_rfem01_core_sb)[PHY_CORE_MAX] = {
	"rfem01_core0_sb", "rfem01_core1_sb", "rfem01_core2_sb", "rfem01_core3_sb"
};
/* per-core subband value array variable names for regs 2-3 (rfem23_core{c}_sb[0..21]) */
static const char * const BCMATTACHDATA(rstr_rfem23_core_sb)[PHY_CORE_MAX] = {
	"rfem23_core0_sb", "rfem23_core1_sb", "rfem23_core2_sb", "rfem23_core3_sb"
};
/* per-subband tuning value array variable names (rfem_sb{N}_Val[0..15]) */
static const char * const BCMATTACHDATA(rstr_rfem_sb_Val)[RFEM_NUM_SB] = {
	"rfem_sb0_Val",  "rfem_sb1_Val",  "rfem_sb2_Val",  "rfem_sb3_Val",
	"rfem_sb4_Val",  "rfem_sb5_Val",  "rfem_sb6_Val",  "rfem_sb7_Val",
	"rfem_sb8_Val",  "rfem_sb9_Val",  "rfem_sb10_Val", "rfem_sb11_Val",
	"rfem_sb12_Val", "rfem_sb13_Val", "rfem_sb14_Val", "rfem_sb15_Val",
	"rfem_sb16_Val", "rfem_sb17_Val", "rfem_sb18_Val", "rfem_sb19_Val",
	"rfem_sb20_Val", "rfem_sb21_Val"
};

static void BCMATTACHFN(phy_ac_rfem_upd_regs_from_srom)(phy_info_t *pi,
    phy_ac_rfem_band_t *rfem, rfem_srom_info_t *srom, uint8 band);
static void BCMATTACHFN(phy_ac_rfem_upd_tune_from_srom)(phy_info_t *pi,
    phy_ac_rfem_info_t *ac_info, phy_ac_rfem_band_t *rfem);

void
BCMATTACHFN(phy_ac_rfem_srom_band_init)(phy_info_t *pi, phy_ac_rfem_info_t *ac_info,
                                         phy_ac_rfem_band_t *rfem,
                                         rfem_srom_info_t *srom, uint8 band)
{
	uint8 c, bw;

	rfem->srom.num_sb_regs = 0;
	rfem->srom.sb_regaddr = NULL;
	rfem->srom.percore_numregs = 0;

	rfem->srom.pref_len = 0;
	rfem->srom.prefregs = NULL;
	rfem->srom.rffe_regs.len = 0;
	rfem->srom.rffe_regs.addrs = NULL;

	for (bw = 0; bw < RFEM_MAX_BW_NUM; bw++) {
		rfem->srom.tune_val_tbl[bw].len = 0;
		rfem->srom.tune_val_tbl[bw].vals = NULL;
	}

	for (c = 0; c < PHY_CORE_MAX; c++)
		for (bw = 0; bw < RFEM_MAX_BW_NUM; bw++) {
			rfem->srom.percore_vals[c][bw].len = 0;
			rfem->srom.percore_vals[c][bw].vals = NULL;
		}

	phy_ac_rfem_upd_regs_from_srom(pi, rfem, srom, band);
	phy_ac_rfem_upd_tune_from_srom(pi, ac_info, rfem);
}

void
BCMATTACHFN(phy_ac_rfem_srom_release_ptrs)(phy_info_t *pi, phy_ac_rfem_band_t *rfem)
{
	uint8 c, bw;

	if (rfem->srom.sb_regaddr != NULL) {
		phy_mfree(pi, rfem->srom.sb_regaddr, rfem->srom.num_sb_regs * sizeof(uint8));
		rfem->srom.sb_regaddr = NULL;
	}

	if (rfem->srom.prefregs != NULL) {
		phy_mfree(pi, rfem->srom.prefregs,
		          sizeof(*rfem->srom.prefregs) * rfem->srom.pref_len);
		rfem->srom.prefregs = NULL;
	}

	if (rfem->srom.rffe_regs.addrs != NULL) {
		phy_mfree(pi, rfem->srom.rffe_regs.addrs,
		          sizeof(*rfem->srom.rffe_regs.addrs) * rfem->srom.rffe_regs.len);
		rfem->srom.rffe_regs.addrs = NULL;
	}

	for (bw = 0; bw < RFEM_MAX_BW_NUM; bw++) {
		if (rfem->srom.tune_val_tbl[bw].vals != NULL) {
			phy_mfree(pi, rfem->srom.tune_val_tbl[bw].vals,
			          sizeof(*rfem->srom.tune_val_tbl[bw].vals) *
			          rfem->srom.tune_val_tbl[bw].len);
			rfem->srom.tune_val_tbl[bw].vals = NULL;
		}
	}

	for (c = 0; c < PHY_CORE_MAX; c++)
		for (bw = 0; bw < RFEM_MAX_BW_NUM; bw++)
			if (rfem->srom.percore_vals[c][bw].vals != NULL) {
				phy_mfree(pi, rfem->srom.percore_vals[c][bw].vals,
				          rfem->srom.percore_vals[c][bw].len * sizeof(uint8));
				rfem->srom.percore_vals[c][bw].vals = NULL;
			}
}

/* Read and parse SROM20 register-sequencer config:
 *   rfemreg_cfg{2g,5g,6g}: bits[5:0]=num_sb_regs, bits[11:6]=num_common_regs.
 *   rfem_percore_cfg:   per-band percore_numregs and percore_cfg (see phy_rfem.h).
 *   rfem_sb_cfg[0..21]:    bits[7:0]=end_chan, bits[9:8]=band (0=2G/1=5G/2=6G),
 *                          bits[14:10]=BW mask (b0=20 .. b4=320 MHz).
 * All fields default to 0; 0xffff entries are invalid/unused.
 * Parsed results are stored in pi->sromi->rfem_srom{2g,5g,6g} and ac_info->sb_info[].
 */
void
BCMATTACHFN(phy_ac_rfem_get_srom_tune)(phy_ac_rfem_info_t *ac_info)
{
	phy_info_t *pi = ac_info->pi;
	rfem_sb_info_t *sbi;
	uint16 cfg, tune_en;
	uint8 sb, en2g, en5g, en6g;

	/* mark all subbands invalid */
	for (sb = 0; sb < RFEM_NUM_SB; sb++)
		ac_info->sb_info[sb].valid = FALSE;

	if (SROMREV(pi->sh->sromrev) < 20) return;

	/* rfemreg_master_en: per-band processing enables (default 0xffff = all enabled).
	 * Extract one nibble per band; bit0=common_regs, bit1=per_sb, bit2=percore.
	 */
	tune_en = (uint16)PHY_GETINTVAR_DEFAULT_SLICE(pi, rstr_rfemreg_master_en, 0xffffu);
	en2g = (uint8)((tune_en >> RFEMREG_MASTER_EN_2G_SHIFT) & RFEMREG_MASTER_EN_NIBBLE);
	en5g = (uint8)((tune_en >> RFEMREG_MASTER_EN_5G_SHIFT) & RFEMREG_MASTER_EN_NIBBLE);
	en6g = (uint8)((tune_en >> RFEMREG_MASTER_EN_6G_SHIFT) & RFEMREG_MASTER_EN_NIBBLE);

	/* parse rfemreg_cfg per band (num_sb_regs and num_common_regs only) */
	cfg = (uint16)PHY_GETINTVAR_DEFAULT_SLICE(pi, rstr_rfemreg2g_cfg, RFEM_INVALID);
	if (cfg != RFEM_INVALID) {
		if (en2g & RFEMREG_EN_SB)
			pi->sromi->rfem_srom2g.num_sb_regs =
				(uint8)(cfg & RFEMREG_CFG_NSBREGS_MASK);
		if (en2g & RFEMREG_EN_CMN_REG)
			pi->sromi->rfem_srom2g.num_common_regs =
				(uint8)((cfg & RFEMREG_CFG_NCMNREGS_MASK) >>
			                RFEMREG_CFG_NCMNREGS_SHIFT);
	}

	cfg = (uint16)PHY_GETINTVAR_DEFAULT_SLICE(pi, rstr_rfemreg5g_cfg, RFEM_INVALID);
	if (cfg != RFEM_INVALID) {
		if (en5g & RFEMREG_EN_SB)
			pi->sromi->rfem_srom5g.num_sb_regs =
				(uint8)(cfg & RFEMREG_CFG_NSBREGS_MASK);
		if (en5g & RFEMREG_EN_CMN_REG)
			pi->sromi->rfem_srom5g.num_common_regs =
				(uint8)((cfg & RFEMREG_CFG_NCMNREGS_MASK) >>
			                RFEMREG_CFG_NCMNREGS_SHIFT);
	}

	cfg = (uint16)PHY_GETINTVAR_DEFAULT_SLICE(pi, rstr_rfemreg6g_cfg, RFEM_INVALID);
	if (cfg != RFEM_INVALID) {
		if (en6g & RFEMREG_EN_SB)
			pi->sromi->rfem_srom6g.num_sb_regs =
				(uint8)(cfg & RFEMREG_CFG_NSBREGS_MASK);
		if (en6g & RFEMREG_EN_CMN_REG)
			pi->sromi->rfem_srom6g.num_common_regs =
				(uint8)((cfg & RFEMREG_CFG_NCMNREGS_MASK) >>
			                RFEMREG_CFG_NCMNREGS_SHIFT);
	}

	/* parse rfem_percore_cfg: percore_numregs and percore_cfg for all three bands */
	cfg = (uint16)PHY_GETINTVAR_DEFAULT_SLICE(pi, rstr_rfem_percore_cfg, RFEM_INVALID);
	if (cfg != RFEM_INVALID) {
		if (en2g & RFEMREG_EN_PERCORE) {
			pi->sromi->rfem_srom2g.percore_numregs =
				(uint8)(cfg & RFEMREG_PERCORE_NREGS2G_MASK);
			pi->sromi->rfem_srom2g.percore_cfg     =
				(uint8)((cfg & RFEMREG_PERCORE_CFG2G_MASK) >>
				        RFEMREG_PERCORE_CFG2G_SHIFT);
		}
		if (en5g & RFEMREG_EN_PERCORE) {
			pi->sromi->rfem_srom5g.percore_numregs =
				(uint8)((cfg & RFEMREG_PERCORE_NREGS5G_MASK) >>
				        RFEMREG_PERCORE_NREGS5G_SHIFT);
			pi->sromi->rfem_srom5g.percore_cfg     =
				(uint8)((cfg & RFEMREG_PERCORE_CFG5G_MASK) >>
				        RFEMREG_PERCORE_CFG5G_SHIFT);
		}
		if (en6g & RFEMREG_EN_PERCORE) {
			pi->sromi->rfem_srom6g.percore_numregs =
				(uint8)((cfg & RFEMREG_PERCORE_NREGS6G_MASK) >>
				        RFEMREG_PERCORE_NREGS6G_SHIFT);
			pi->sromi->rfem_srom6g.percore_cfg     =
				(uint8)((cfg & RFEMREG_PERCORE_CFG6G_MASK) >>
				        RFEMREG_PERCORE_CFG6G_SHIFT);
		}
	}

	/* parse rfem_sb_cfg subband table */
	for (sb = 0; sb < RFEM_NUM_SB; sb++) {
		sbi = &ac_info->sb_info[sb];

		cfg = (uint16)PHY_GETINTVAR_ARRAY_DEFAULT_SLICE(pi, rstr_rfem_sb_cfg,
		                                                sb, RFEM_INVALID);
		if (cfg == RFEM_INVALID)
			continue;

		sbi->valid    = TRUE;
		sbi->end_chan = (uint8)(cfg & RFEM_SB_ENDCH_MASK);
		sbi->band     = (uint8)((cfg & RFEM_SB_BAND_MASK) >> RFEM_SB_BAND_SHIFT);
		sbi->bw_mask  = (uint8)((cfg & RFEM_SB_BWMASK_MASK) >> RFEM_SB_BWMASK_SHIFT);
	}
}

static void
BCMATTACHFN(phy_ac_rfem_upd_regs_from_srom)(phy_info_t *pi, phy_ac_rfem_band_t *rfem,
                                             rfem_srom_info_t *srom, uint8 band)
{
	uint8 i;

	/* any SROM data for this band makes the device valid */
	if (srom->num_sb_regs > 0 || srom->num_common_regs > 0 || srom->percore_numregs > 0)
		rfem->data_vld = TRUE;

	/* per-core register addresses (rfem{2g,5g,6g}_percore_regAddr01/23, SROM20+) */
	if (srom->percore_numregs > 0) {
		const char *rstr_percore01, *rstr_percore23;
		uint16 val;

		ASSERT(srom->percore_numregs <= 4u);

		if (band == 2) {
			rstr_percore01 = rstr_rfem2g_percore_regAddr01;
			rstr_percore23 = rstr_rfem2g_percore_regAddr23;
		} else if (band == 5) {
			rstr_percore01 = rstr_rfem5g_percore_regAddr01;
			rstr_percore23 = rstr_rfem5g_percore_regAddr23;
		} else {
			rstr_percore01 = rstr_rfem6g_percore_regAddr01;
			rstr_percore23 = rstr_rfem6g_percore_regAddr23;
		}

		val = (uint16)PHY_GETINTVAR_DEFAULT_SLICE(pi, rstr_percore01, RFEM_INVALID);
		rfem->srom.percore_regaddr[0] = (uint8)(val & 0x00ffu);
		rfem->srom.percore_regaddr[1] = (uint8)(val >> 8);

		if (srom->percore_numregs > 2u) {
			val = (uint16)PHY_GETINTVAR_DEFAULT_SLICE(pi, rstr_percore23, RFEM_INVALID);
			rfem->srom.percore_regaddr[2] = (uint8)(val & 0x00ffu);
			rfem->srom.percore_regaddr[3] = (uint8)(val >> 8);
		}

		rfem->srom.percore_numregs = srom->percore_numregs;
	}

	/* subband register addresses (rfem{2g,5g,6g}_sb_regAddr, SROM20+)
	 * Each SROM word holds two 8-bit addrs; unpacked as sequential bytes in sb_regaddr.
	 */
	if (srom->num_sb_regs > 0) {
		const char *rstr_sb_regAddr;
		uint16 val;

		rfem->srom.sb_regaddr = phy_malloc(pi, srom->num_sb_regs * sizeof(uint8));
		if (rfem->srom.sb_regaddr != NULL) {
			rfem->srom.num_sb_regs = srom->num_sb_regs;

			if (band == 2)
				rstr_sb_regAddr = rstr_rfem2g_sb_regAddr;
			else if (band == 5)
				rstr_sb_regAddr = rstr_rfem5g_sb_regAddr;
			else
				rstr_sb_regAddr = rstr_rfem6g_sb_regAddr;

			for (i = 0; i < srom->num_sb_regs / 2u; i++) {
				val = (uint16)PHY_GETINTVAR_ARRAY_DEFAULT_SLICE(
					pi, rstr_sb_regAddr, i, RFEM_INVALID);
				rfem->srom.sb_regaddr[2*i]     = (uint8)(val & 0x00ffu);
				rfem->srom.sb_regaddr[2*i + 1] = (uint8)(val >> 8);
			}

			if (srom->num_sb_regs & 1u) {
				val = (uint16)PHY_GETINTVAR_ARRAY_DEFAULT_SLICE(
					pi, rstr_sb_regAddr, i, RFEM_INVALID);
				rfem->srom.sb_regaddr[2*i] = (uint8)(val & 0x00ffu);
			}
		}
	}

	/* common register writes - 5G and 6G only
	 * bits[7:0]=address, bits[15:8]=value, applied to all cores at init after ROM prefregs.
	 * Stored in srom_prefregs so ROM prefregs are always applied first.
	 */
	if (srom->num_common_regs > 0 && band != 2) {
		const char *rstr_common_reg = (band == 5) ? rstr_rfem5g_reg : rstr_rfem6g_reg;

		rfem->srom.prefregs = phy_malloc(pi,
		    srom->num_common_regs * sizeof(rfem_prefregs_t));
		if (rfem->srom.prefregs != NULL) {
			rfem->srom.pref_len = srom->num_common_regs;
			for (i = 0; i < srom->num_common_regs; i++) {
				uint16 val = (uint16)PHY_GETINTVAR_ARRAY_DEFAULT_SLICE(
					pi, rstr_common_reg, i, RFEM_INVALID);
				rfem->srom.prefregs[i].address = (uint16)(val & 0x00ffu);
				rfem->srom.prefregs[i].init    = (uint16)(val >> 8);
			}
		}
	}
}

static uint8
BCMATTACHFN(phy_ac_rfem_collect_matching_sbs)(const rfem_sb_info_t *sb_info,
                                               uint8 rfem_band_idx, uint8 bw,
                                               uint8 *matching_sbs)
{
	uint8 sb, num_matching = 0;

	for (sb = 0; sb < RFEM_NUM_SB; sb++) {
		const rfem_sb_info_t *sbi = &sb_info[sb];
		if (!sbi->valid) continue;
		if (sbi->band != rfem_band_idx) continue;
		if (!((sbi->bw_mask >> bw) & 1u)) continue;
		matching_sbs[num_matching++] = sb;
	}
	return num_matching;
}

static void
BCMATTACHFN(phy_ac_rfem_upd_tune_from_srom)(phy_info_t *pi, phy_ac_rfem_info_t *ac_info,
                                             phy_ac_rfem_band_t *rfem)
{
	rfem_srom_info_t *srom = phy_ac_rfem_get_band_srom(pi, rfem->band);
	uint8 num_sb_regs = srom->num_sb_regs;
	uint8 rfem_band_idx;
	uint8 bw, k;
	uint8 matching_sbs[RFEM_NUM_SB];
	uint8 num_matching;

	if (num_sb_regs == 0 && rfem->srom.percore_numregs == 0) return;

	/* map rfem->band (2/5/6) to RFEM_SB_BAND_* (0/1/2) */
	if (rfem->band == 2)
		rfem_band_idx = RFEM_SB_BAND_2G;
	else if (rfem->band == 5)
		rfem_band_idx = RFEM_SB_BAND_5G;
	else
		rfem_band_idx = RFEM_SB_BAND_6G;

	/* populate srom_rffe_regs.addrs from sb_regaddr (zero-extended to uint16).
	 * Stored separately so drv tuning (rffe_regs) is always applied first.
	 */
	if (num_sb_regs > 0 && rfem->srom.sb_regaddr != NULL) {
		rfem->srom.rffe_regs.addrs = phy_malloc(pi, num_sb_regs * sizeof(uint16));
		if (rfem->srom.rffe_regs.addrs != NULL) {
			rfem->srom.rffe_regs.len = num_sb_regs;
			for (k = 0; k < num_sb_regs; k++)
				rfem->srom.rffe_regs.addrs[k] = (uint16)rfem->srom.sb_regaddr[k];
		}
	}

	/* build tune_val_tbl[bw] (and percore_vals[core][bw] when applicable) per BW.
	 * matching_sbs is computed once per BW and shared between both tables.
	 */
	for (bw = 0; bw < RFEM_MAX_BW_NUM; bw++) {
		uint16 len;
		uint8 row, core;

		num_matching = phy_ac_rfem_collect_matching_sbs(ac_info->sb_info,
		                                                rfem_band_idx, bw, matching_sbs);
		if (num_matching == 0) continue;

		/* tune_val_tbl: rows [start_chan, val0..val_{num_sb_regs-1}]
		 * start_chan: row 0 = 0; row N = prev row's end_chan+1.
		 * get_tune_data finds last row where channel >= start_chan.
		 */
		if (num_sb_regs > 0) {
			len = (uint16)num_matching * (uint16)(num_sb_regs + 1u);
			rfem->srom.tune_val_tbl[bw].vals = phy_malloc(pi, len * sizeof(uint8));
			if (rfem->srom.tune_val_tbl[bw].vals != NULL) {
				rfem->srom.tune_val_tbl[bw].len = len;
				for (row = 0; row < num_matching; row++) {
					uint8 *p = &rfem->srom.tune_val_tbl[bw].vals[
					               row * (num_sb_regs + 1u)];
					uint8 j;

					*p++ = (row == 0) ? 0u :
					    ac_info->sb_info[matching_sbs[row - 1]].end_chan + 1u;
					for (j = 0; j < num_sb_regs / 2u; j++) {
						uint16 val = (uint16)
						        PHY_GETINTVAR_ARRAY_DEFAULT_SLICE(
							pi, rstr_rfem_sb_Val[matching_sbs[row]], j,
							RFEM_INVALID);
						*p++ = (uint8)(val & 0x00ffu);
						*p++ = (uint8)(val >> 8);
					}
					if (num_sb_regs & 1u) {
						uint16 val = (uint16)
						        PHY_GETINTVAR_ARRAY_DEFAULT_SLICE(
							pi, rstr_rfem_sb_Val[matching_sbs[row]], j,
							RFEM_INVALID);
						*p++ = (uint8)(val & 0x00ffu);
					}
				}
			}
		}

		/* percore_vals: rows [start_chan, v0[,v1[,v2[,v3]]]], stride = numregs+1.
		 * start_chan same convention as tune_val_tbl: row 0 = 0, row N = prev end_chan+1.
		 * v0,v1 come from rfem01_core (lsb/msb of packed word); v2,v3 from rfem23_core.
		 */
		if (rfem->srom.percore_numregs > 0) {
			uint8 n = rfem->srom.percore_numregs;
			uint8 stride = n + 1u;

			len = (uint16)num_matching * (uint16)stride;
			for (core = 0; core < PHY_CORE_MAX; core++) {
				rfem->srom.percore_vals[core][bw].vals =
					phy_malloc(pi, len * sizeof(uint8));
				if (rfem->srom.percore_vals[core][bw].vals == NULL) continue;
				rfem->srom.percore_vals[core][bw].len = len;

				for (row = 0; row < num_matching; row++) {
					uint8 sb = matching_sbs[row];
					uint8 *p = &rfem->srom.percore_vals[core][bw].vals[
					               row * (uint16)stride];
					uint16 val01 = (uint16)PHY_GETINTVAR_ARRAY_DEFAULT_SLICE(
						pi, rstr_rfem01_core_sb[core], sb, RFEM_INVALID);
					*p++ = (row == 0) ? 0u :
					    ac_info->sb_info[matching_sbs[row - 1]].end_chan + 1u;
					*p++ = (uint8)(val01 & 0x00ffu);
					if (n >= 2u)
						*p++ = (uint8)(val01 >> 8);
					if (n >= 3u) {
						uint16 val23 = (uint16)
						        PHY_GETINTVAR_ARRAY_DEFAULT_SLICE(
							pi, rstr_rfem23_core_sb[core],
							sb, RFEM_INVALID);
						*p++ = (uint8)(val23 & 0x00ffu);
						if (n >= 4u)
							*p++ = (uint8)(val23 >> 8);
					}
				}
			}
		}
	}
}

void
phy_ac_rfem_srom_channel_tuning(phy_info_t *pi, phy_ac_rfem_band_t *rfem,
                                phy_ac_rfem_info_t *info, uint8 band,
                                uint8 channel, uint8 bw)
{
	uint16 i;
	uint8 core;

	/* SROM subband tuning (SROM20+): apply SROM-sourced channel tuning on top of ROM tuning. */
	if (rfem->srom.rffe_regs.addrs != NULL) {
		const rfem_tune_addr_t *srom_reg_tbl = &rfem->srom.rffe_regs;
		const uint8 *srom_tune_data = phy_ac_rfem_get_tune_data(channel,
		    &rfem->srom.tune_val_tbl[bw], srom_reg_tbl->len);
		if (srom_tune_data != NULL) {
			uint16 srom_tune_sz = sizeof(rfem_jtag_data_t) * srom_reg_tbl->len;
			rfem_jtag_data_t *srom_jtag = phy_malloc(pi, srom_tune_sz);
			if (srom_jtag != NULL) {
				for (i = 0; i < srom_reg_tbl->len; i++) {
					srom_jtag[i].addr = srom_reg_tbl->addrs[i];
					srom_jtag[i].val  = srom_tune_data[i];
				}
				FOREACH_CORE(pi, core)
					phy_ac_rfem_jtag_gpio_access(pi, band, core,
					    srom_jtag, srom_reg_tbl->len, TRUE);
				phy_mfree(pi, srom_jtag, srom_tune_sz);
			}
		}
	}

	/* Per-core tuning (SROM20+): write per-core RFFE registers with core-specific values.
	 * Dedup: if regaddr[0]==regaddr[1] write pair01 once; same for pair23.
	 */
	if (rfem->srom.percore_numregs > 0) {
		uint8 n = rfem->srom.percore_numregs;
		const uint8 *ra = rfem->srom.percore_regaddr;
		rfem_jtag_data_t percore_jtag[4];
		uint8 cnt;

		FOREACH_ACTV_CORE(pi, info->hwchains, core) {
			const uint8 *pd = phy_ac_rfem_get_tune_data(channel,
			    &rfem->srom.percore_vals[core][bw], n);
			if (pd == NULL) continue;

			cnt = 0;
			percore_jtag[cnt].addr = ra[0];
			percore_jtag[cnt].val  = pd[0];
			cnt++;
			if (n > 1 && ra[1] != ra[0]) {
				percore_jtag[cnt].addr = ra[1];
				percore_jtag[cnt].val  = pd[1];
				cnt++;
			}
			if (n > 2) {
				percore_jtag[cnt].addr = ra[2];
				percore_jtag[cnt].val  = pd[2];
				cnt++;
				if (n > 3 && ra[3] != ra[2]) {
					percore_jtag[cnt].addr = ra[3];
					percore_jtag[cnt].val  = pd[3];
					cnt++;
				}
			}

			phy_ac_rfem_jtag_gpio_access(pi, band, core, percore_jtag, cnt, TRUE);
		}
	}
}

#endif /* PHY_RFEM */
