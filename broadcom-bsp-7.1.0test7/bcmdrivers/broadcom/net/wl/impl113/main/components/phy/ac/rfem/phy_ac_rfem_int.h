/*
 * ACPHY RFEM (WSD) module - internal declarations shared between
 * phy_ac_rfem.c and phy_ac_rfem_srom.c.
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
 * $Id: phy_ac_rfem_int.h 874415 2026-06-16 23:23:10Z $
 */

#ifndef _phy_ac_rfem_int_h_
#define _phy_ac_rfem_int_h_

#include <phy_ac_rfem.h>

#ifdef PHY_RFEM

/* rfemreg_cfg{2g,5g,6g} bit-field layout (SROM20) */
#define RFEMREG_CFG_NSBREGS_MASK    0x003fu /* bits[5:0]:   number of subband registers */
#define RFEMREG_CFG_NCMNREGS_MASK   0x0fc0u /* bits[11:6]:  number of common registers */
#define RFEMREG_CFG_NCMNREGS_SHIFT  6u

/* rfem_percore_cfg bit-field layout (SROM20)
 * bits[2:0]  = #percore_regs2g, bits[4:3]   = percore_cfg2g
 * bits[7:5]  = #percore_regs5g, bits[9:8]   = percore_cfg5g
 * bits[12:10]= #percore_regs6g, bits[14:13] = percore_cfg6g
 */
#define RFEMREG_PERCORE_NREGS2G_MASK    0x0007u /* bits[2:0]:   #percore regs for 2G */
#define RFEMREG_PERCORE_CFG2G_MASK      0x0018u /* bits[4:3]:   percore config for 2G */
#define RFEMREG_PERCORE_CFG2G_SHIFT     3u
#define RFEMREG_PERCORE_NREGS5G_MASK    0x00e0u /* bits[7:5]:   #percore regs for 5G */
#define RFEMREG_PERCORE_NREGS5G_SHIFT   5u
#define RFEMREG_PERCORE_CFG5G_MASK      0x0300u /* bits[9:8]:   percore config for 5G */
#define RFEMREG_PERCORE_CFG5G_SHIFT     8u
#define RFEMREG_PERCORE_NREGS6G_MASK    0x1c00u /* bits[12:10]: #percore regs for 6G */
#define RFEMREG_PERCORE_NREGS6G_SHIFT   10u
#define RFEMREG_PERCORE_CFG6G_MASK      0x6000u /* bits[14:13]: percore config for 6G */
#define RFEMREG_PERCORE_CFG6G_SHIFT     13u

/* rfemreg_master_en bit-field layout (SROM20+, offset 0xD45, default 0xFFFF).
 * One nibble per band: bit0=common_regs, bit1=per_sb, bit2=percore, bit3=unused.
 * Default 0xFFFF enables all processing; clear a bit to skip that section entirely.
 */
#define RFEMREG_MASTER_EN_2G_SHIFT  0u
#define RFEMREG_MASTER_EN_5G_SHIFT  4u
#define RFEMREG_MASTER_EN_6G_SHIFT  8u
#define RFEMREG_MASTER_EN_NIBBLE    0xFu
#define RFEMREG_EN_CMN_REG          0x1u  /* bit0: common regs enable */
#define RFEMREG_EN_SB               0x2u  /* bit1: per-subband regs enable */
#define RFEMREG_EN_PERCORE          0x4u  /* bit2: per-core regs enable */

/* SROM20 subband descriptor bit-field layout (rfem_sb_cfg[]) */
#define RFEM_NUM_SB             22u     /* rfem_sb0_cfg .. rfem_sb21_cfg */
#define RFEM_MAX_SB_REGS        32u     /* rfem{2g,5g,6g}_sb_regAddr00..31 */
#define RFEM_INVALID            0xffffu /* invalid/unprogrammed marker for SROM entries */

#define RFEM_SB_ENDCH_MASK      0x00ffu /* bits[7:0]  ending channel number */
#define RFEM_SB_BAND_MASK       0x0300u /* bits[9:8]  band select */
#define RFEM_SB_BAND_SHIFT      8u
#define RFEM_SB_BWMASK_MASK     0x7c00u /* bits[14:10] BW mask (20/40/80/160/320 MHz) */
#define RFEM_SB_BWMASK_SHIFT    10u
#define RFEM_SB_BAND_2G         0u
#define RFEM_SB_BAND_5G         1u
#define RFEM_SB_BAND_6G         2u

/* Parsed subband info from rfem_sb_cfg SROM array */
typedef struct {
	bool  valid;
	uint8 end_chan; /* bits[7:0]: last channel in this subband */
	uint8 band;     /* bits[9:8]: RFEM_SB_BAND_2G/5G/6G */
	uint8 bw_mask;  /* bits[14:10]: BW bitmap, bit0=20M ... bit4=320M */
} rfem_sb_info_t;

typedef struct {
	bool jtag_err[PHY_CORE_MAX];

	int efuse_pa[PHY_CORE_MAX];
	uint8 efuse_pa_minorrev[PHY_CORE_MAX];
	uint16 efuse_rcal[PHY_CORE_MAX];
	bool efuse_tssi_vld[PHY_CORE_MAX];
} phy_ac_rfem_status_t;

/* All SROM-sourced data for a single band (SROM20+).
 * sb_regaddr: flat buffer of 2*num_sb_regs bytes (addr0, addr1 per pair).
 * percore_regaddr: [0,1]=pair01 bits[7:0]/[15:8], [2,3]=pair23.
 * percore_vals row: [end_chan+1, v0[,v1[,v2[,v3]]]], stride = percore_numregs+1.
 * prefregs/rffe_regs/tune_val_tbl: SROM overrides applied on top of ROM data.
 */
typedef struct {
	/* Common regs */
	uint8 pref_len;
	rfem_prefregs_t *prefregs;

	/* Subband regs */
	uint8 num_sb_regs;
	uint8 *sb_regaddr;
	rfem_tune_addr_t rffe_regs;
	rfem_tune_val_tbl_t tune_val_tbl[RFEM_MAX_BW_NUM];

	/* percore regs */
	uint8 percore_numregs;
	uint8 percore_regaddr[PHY_CORE_MAX];
	rfem_tune_val_tbl_t percore_vals[PHY_CORE_MAX][RFEM_MAX_BW_NUM];
} phy_ac_rfem_srom_band_t;

typedef struct {
	bool data_vld;

	uint8 band, ver;
	uint16 devID, revID, pa, pa_minorrev, boardrev;
	uint16 tblnum_addr, tblidx_addr, tbldata_addr;

	/* pref-regs */
	uint16 pref_len;
	rfem_prefregs_t *prefregs;

	/* pref lut */
	uint16 lut_len;
	rfem_preflut_t *lut;

	/* tuning regs (from ROM driver tuning tables) */
	rfem_tune_addr_t rffe_regs;
	rfem_tune_val_tbl_t tune_val_tbl[RFEM_MAX_BW_NUM];

	/* per-core tuning regs (from ROM driver tuning tables) */
	rfem_tune_addr_t percore_regs;
	rfem_tune_val_tbl_t percore_vals[PHY_CORE_MAX][RFEM_MAX_BW_NUM];

	/* tuning lut (from ROM driver tuning tables) */
	rfem_tune_lut_addr_t rffe_lut_addrs;
	rfem_tune_val_tbl_t tune_lut_val_tbl[RFEM_MAX_BW_NUM];

	/* rfemreg readback checks */
	bool regcheck_dis;

	/* errors */
	phy_ac_rfem_status_t status;

	/* SROM20+ data */
	phy_ac_rfem_srom_band_t srom;
} phy_ac_rfem_band_t;

struct phy_ac_rfem_info {
	phy_info_t *pi;
	phy_ac_info_t *aci;
	phy_rfem_info_t *ri;

	bool jtag_gpio_en;

	/* separate support for ALL three bands */
	phy_ac_rfem_band_t *rfem2g, *rfem5g, *rfem6g;

	/* Used for dump or reg linked to LUT */
	uint8 tblidx;

	/* Used for rfemreg readback checks */
	uint16 rfemreg_0x123;
	uint16 rfemreg_0x124;
	uint16 rfemreg_0x125;

	/* Used for eFuse CRC checksum */
	uint32 checksum32[PHY_CORE_MAX];
	uint8  checksum8[PHY_CORE_MAX];
	int  checksum_status[PHY_CORE_MAX];

	/* hw tx/rxchains */
	uint8 hwchains;

	/* parsed rfem_sb_cfg subband table */
	rfem_sb_info_t sb_info[RFEM_NUM_SB];
};

/* To write to jtag using gpio - shared between phy_ac_rfem.c and phy_ac_rfem_srom.c */
typedef struct rfem_jtag_data {
	uint16 addr;
	uint16 val;
} rfem_jtag_data_t;

/* Implemented in phy_ac_rfem.c, used by phy_ac_rfem_srom.c */
uint8 *phy_ac_rfem_get_tune_data(uint8 channel, const rfem_tune_val_tbl_t *val_tbl,
                                 uint32 num_regs);
void phy_ac_rfem_jtag_gpio_access(phy_info_t *pi, uint8 band, uint8 core,
                                  rfem_jtag_data_t rfem_jtag_data_t[], uint16 sz, bool write);

/* SROM20 register-sequencer support - implemented in phy_ac_rfem_srom.c */
void BCMATTACHFN(phy_ac_rfem_get_srom_tune)(phy_ac_rfem_info_t *ac_info);
void BCMATTACHFN(phy_ac_rfem_srom_band_init)(phy_info_t *pi, phy_ac_rfem_info_t *ac_info,
                                              phy_ac_rfem_band_t *rfem,
                                              rfem_srom_info_t *srom, uint8 band);
void BCMATTACHFN(phy_ac_rfem_srom_release_ptrs)(phy_info_t *pi, phy_ac_rfem_band_t *rfem);
void phy_ac_rfem_srom_channel_tuning(phy_info_t *pi, phy_ac_rfem_band_t *rfem,
                                     phy_ac_rfem_info_t *info, uint8 band,
                                     uint8 channel, uint8 bw);

#endif /* PHY_RFEM */

#endif /* _phy_ac_rfem_int_h_ */
