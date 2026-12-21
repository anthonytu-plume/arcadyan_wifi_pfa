
/*
 * ACPHY 20735 Radio PLL configuration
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
 */

#include <typedefs.h>
#include <bcmdefs.h>
#include <bcmutils.h>
#include <phy_dbg.h>
#include <phy_mem.h>
#include <bcm_math.h>
#include <phy_utils_reg.h>
#include <phy_ac_info.h>
#include <wlc_radioreg_20735.h>
#include <phy_ac_pllconfig_20735.h>

#define DBG_PLL 0

/* Fixed point constant defines */
/* 2.0 in 1.15.16 */
#define RFPLL_VCOCAL_DELAYEND_FX        0x20000
/* 10.0 in 1.15.16 */
#define RFPLL_VCOCAL_DELAYSTARTCOLD_FX  0xA0000
/* 1.0 in 1.15.16 */
#define RFPLL_VCOCAL_DELAYSTARTWARM_FX  0x10000
/* 1.0 in 1.15.16 */
#define RFPLL_VCOCAL_PAUSECNT_FX        0x10000
/* 3.0 in 1.15.16 */
#define RFPLL_VCOCAL_XTALCOUNT_3_FX     0x30000
/* 3.2 in 1.15.16 */
#define RFPLL_VCOCAL_XTALCOUNT_3_2_FX   0x33333

/* 254.296 in 0.16.16 */
#define CONST_254_296_FX                0xfe4bc7
/* 1/253.775 in 0.8.24 */
#define CONST_253_775_INV_FX            0x1023f
/* 203.0974 in 0.16.16 */
#define CONST_203_0974_FX               0xcb18ef
/* 1/203.0098 in 0.8.24 */
#define CONST_203_0098_INV_FX           0x142d2
/* 203.4368 in 0.16.16 */
#define CONST_203_4368_FX               0xcb6fd2
/* 1/203.0200 in 0.8.24 */
#define CONST_203_0200_INV_FX           0x142ce
/* 15.048 in 0.16.16 */
#define CONST_15_048_FX                 0xf0c4a
/* 29.956 in 0.16.16 */
#define CONST_29_956_FX                 0x1df4bc
/* 47.636 in 0.16.16 */
#define CONST_47_636_FX                 0x2fa2d1
/* 48.392 in 0.16.16 */
#define CONST_48_392_FX                 0x30645a
/* 0.0998 in 0.8.24 */
#define CONST_0_0998_FX                 0x198b37
/* 0.0489 in 0.8.24 */
#define CONST_0_0489_FX                 0xc8462
/* 0.0508 in 0.8.24 */
#define CONST_0_0508_FX                 0xd02c2
/* 0.0509 in 0.8.24 */
#define CONST_0_0509_FX                 0xd04ca
/* 3e9 in (0.32.0) */
#define CONST_3E9_FX                    0xb2d05e00
/* 0.45 in (0.32.0) */
#define CONST_0_525_FX                  0x86666666
/* 0.144 in (0.32.0) */
#define CONST_0_144_FX                  0x24dd2f1a
/* 2/3 in (0.2.30) */
#define CONST_2_OVER_3_FX               0x2aaaaaab
/* 3/2 in (0.2.30) */
#define CONST_3_OVER_2_FX               0x60000000
/* 4/3 in (0.2.30) */
#define CONST_4_OVER_3_FX               0x55555555
/* 10/3 in (0.2.30) */
#define CONST_10_OVER_3_FX              0xd5555555
/* 5/4 in (0.2.30) */
#define CONST_5_OVER_4_FX               0x50000000
/* 1.5 in (0.2.30) */
#define CONST_1_5_FX                    0x60000000
/* 1.6 in (0.2.30) */
#define CONST_1_6_FX                    0x66666666

/* Band dependent constants */
#define VCO_CAL_CAP_BITS 11

/* const for wn calculation
 * damp = 1
 * f3db_ovr_fn = sqrt(1+2* damp**2+sqrt(2+4*damp**2+4*damp**4))
 * wn = 2*pi * loop_bw / f3db_ovr_fn
 * wn_const = 2*pi / f3db_ovr_fn
 * wn = wn_const * loop_bw
 */
#define WN_CONST_FX  0xa1fd8938  /* 2.5310996100480279 in (0.2.30) */

/* const for Kvco calculation
 * VCO Frequency: 7431 < f < 9473 in (0.14.18)
 * Kvco = -2 * pi**2 * Fvco**3 * 420 * Kvnlin * dCvnlin * dCv * rfpll_vco_cvar
 *      = ((-2 * pi**2 * 420 * dCv)**(1/3) * Fvco)**3 * Kvnlin * dCvnlin * rfpll_vco_cvar
 *      = ((2 * pi**2 * 1.58 * 1e-10 * 0.00338811)**(1/3) * Fvco)**3 *
 *        Kvnlin * dCvnlin * rfpll_vco_cvar
 * Kvco_const = (-2 * pi**2 * 420 * dCv)**(1/3)
 *            = (-2 * pi**2 * 420 * -1.446404608e-15)**(1/3)
 * Kvco = (Kvco_const * VCO_frequency)**3 * Kvnlin * dCvnlin * rfpll_vco_cvar
 * Kvco in <0.7.25> ( Kvco < 98.12 )
 * where (with const being freq dependent):
 *  1) Kvnlin = Kcth * Kvnlin_const_1 + Kvnlin_const_2
 *  2) Kcth = ceil((KCTH_CONST_COMMON_FX/Fvco)**2 - kcth_const_ind)
 */

#define KVCO_CONST_FX 0xf001a   /* 2.2888795e-04 in (0.0.32) */

#define KCTH_CONST_COMMON_FX           0x940608B8 /* 3.7894034e+04 in (0.16.16) */
#define KCTH_CONST_767_204_OVER_42_FX  0x49112a08 /* 767.204/42 in (0.6.26) */
#define KCTH_CONST_713_884_OVER_42_FX  0x43fd2bfb /* 713.884/42 in (0.6.26) */
#define KCTH_CONST_677_952_OVER_42_FX  0x40911d8c /* 677.952/42 in (0.6.26) */
#define KCTH_CONST_636_208_OVER_42_FX  0x3c975b61 /* 636.208/42 in (0.6.26) */

#define KVNLIN_CONST_0_0275_FX         0x070bf85b /* 0.0275264   in (0.0.32) */
#define KVNLIN_CONST_0_03802_FX        0x09bb97ac /* 0.038018684 in (0.0.32) */
#define KVNLIN_CONST_0_04346_FX        0x0b1fee6e /* 0.043455984 in (0.0.32) */
#define KVNLIN_CONST_0_03712_FX        0x0980976a /* 0.037118400 in (0.0.32) */

#define KVNLIN_CONST_1_33247_FX        0xaa8e7eb3 /* 1.3324736   in (0.1.31) */
#define KVNLIN_CONST_1_17191_FX        0x96037bd7 /* 1.171981316 in (0.1.31) */
#define KVNLIN_CONST_1_97054_FX        0x7c3ac94c /* 0.970544016 in (0.1.31) */
#define KVNLIN_CONST_1_10288_FX        0x8d2b3969 /* 1.102881600 in (0.1.31) */

#define DCVNLIN_CONST_1_0135_FX        0x81ba5e35 /* 1.0135  in (0.1.31) */
#define DCVNLIN_CONST_1_00702_FX       0x80e60807 /* 1.00702 in (0.1.31) */
#define DCVNLIN_CONST_1_00024_FX       0x8007dd44 /* 1.00024 in (0.1.31) */
#define DCVNLIN_CONST_1_0024_FX        0x804ea4a8 /* 1.0024  in (0.1.31) */

/* 11be ctail calculation constants for TC0-TC2 (from TCL 20735_pll_config_11be)
 * rfpll_vco_ctail_top = round((2*VCO_frequency)^-2 * 12.6893e9) - 45.395100
 * ctail_const1_11be = sqrt(0.25 * 12.6893e9) = 56323.1
 * ctail_const2_11be = 45.395100
 */
#define CTAIL_CONST1_11BE_FX 0xdc134ccd  /* 56323.1 (0.16.16) */
#define CTAIL_CONST2_11BE_FX 0xb6549ba6  /* 45.395100 (0.6.26) */

/* rfpll_vco_ctail_top = round((2*$VCO_frequency)^-2*11.2205e9) - 31.46667
 * rfpll_vco_ctail_top = (sqrt(0.25*11.2205e9)/$VCO_frequency)^2 - 31.46667
 * rfpll_vco_ctail_top = (ctail_const1/$VCO_frequency)^2 - ctail_const2
 *   with ctail_const1 = 52963.4308,  ctail_const2 = 31.46667;
 */
#define CTAIL_CONST2_BE_SCAN_FX 0x7ddde69a /* 31.46667 (0.6.26) */

/* Kvco = (VCO_frequency * KVCO_CONST_1)**3 * (KVCO_CONST_2)
 *      = (VCO_frequency * ESTIMATED_KVCO_CONST)**3
 * where KVCO_CONST_2 depends on rfpll_vco_cvar_dec
 * kvco in <0.7.25>
*/
/* 0.0004388789712920905 in (0.0.32) */
#define ESTIMATED_KVCO_CONST_0_0004388_FX      0x001cc32a
/* 0.0005023910091952108 in (0.0.32) */
#define ESTIMATED_KVCO_CONST_0_0005023_FX      0x0020ecb8
#define ESTIMATED_KVCO_CONST_CVAR7_FX          0x001f4f37

/* PLL loop bw in kHz */
#define LOOP_BW     1450
#define USE_DOUBLER 3
#define LOOP_BW_SCAN      900
#define USE_DOUBLER_SCAN  1
#define DS_SELECT   0 /* DS_SELECT: 0->MASH; 1->SSMF; */

#define VCTRL_11BE        0x4   /* (0.3 - 0.2)/0.025 = 8, target vctrl = 0.3 */
#define CVAR_11BE         7     /* default cvar value for 11be */
/* I_CP_11BE is defined in phy_ac_pllconfig_20735.h (shared with phy_ac_vcocal.c) */
#define TOFF_11BE         750   /* 0.75 ns * 1000 for fixed-point */

/* No of fraction bits */
#define NF0      0
#define NF8      8
#define NF12    12
#define NF16    16
#define NF18    18
#define NF20    20
#define NF21    21
#define NF23    23
#define NF24    24
#define NF25    25
#define NF26    26
#define NF27    27
#define NF28    28
#define NF30    30
#define NF31    31
#define NF32    32

#if DBG_PLL != 0
#define READ_PLL_CONFIG_20735_11BN(pi, pll_struct, pll_num, offset) \
	((phy_utils_read_radioreg(pi, \
		(pll_num ? pll_struct->pll1_reg_addr[IDX_20735_11BN_##offset] : \
			   pll_struct->pll0_reg_addr[IDX_20735_11BN_##offset])) & \
	pll_struct->reg_field_mask[IDX_20735_11BN_##offset]) >> \
	pll_struct->reg_field_shift[IDX_20735_11BN_##offset])
#endif /* DBG_PLL */

#define PLL_CONFIG_20735_11BN_VAL_ENTRY(pll_struct, offset, val) \
	pll_struct->reg_field_val[IDX_20735_11BN_##offset] = val

#define PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll_struct, offset, reg, fld) \
	pll_struct->pll0_reg_addr[IDX_20735_11BN_##offset] = RADIO_PLLREG_20735(pi, reg, 0); \
	pll_struct->pll1_reg_addr[IDX_20735_11BN_##offset] = RADIO_PLLREG_20735(pi, reg, 1); \
	pll_struct->reg_field_mask[IDX_20735_11BN_##offset] = \
			RF_##20735##_##reg##_##fld##_MASK(pi->pubpi->radiorev); \
	pll_struct->reg_field_shift[IDX_20735_11BN_##offset] = \
			RF_##20735##_##reg##_##fld##_SHIFT(pi->pubpi->radiorev);

typedef enum {
	IDX_20735_11BN_OVR_RFPLL_FRCT_PU,
	IDX_20735_11BN_RFPLL_FRCT_PU,
	IDX_20735_11BN_OVR_RFPLL_FRCT_WILD_BASE,
	IDX_20735_11BN_RFPLL_LF_EXTVCBIN,
	IDX_20735_11BN_RFPLL_FRCT_WILD_BASE_HIGH,
	IDX_20735_11BN_RFPLL_FRCT_WILD_BASE_LOW,
	IDX_20735_11BN_RFPLL_VCO_CTAIL,
	IDX_20735_11BN_RFPLL_VCOCAL_DELAYEND,        /* DelayEndLong  - PLL_VCOCAL18 */
	IDX_20735_11BN_RFPLL_VCOCAL_DELAYEND_SHORT,  /* DelayEndShort - PLL_VCOCAL21 */
	IDX_20735_11BN_RFPLL_VCOCAL_DELAYSTARTCOLD,
	IDX_20735_11BN_RFPLL_VCOCAL_DELAYSTARTWARM,
	IDX_20735_11BN_RFPLL_VCOCAL_MSBMAX,
	IDX_20735_11BN_RFPLL_VCOCAL_MSBSEL,
	IDX_20735_11BN_RFPLL_VCOCAL_MSBBACKOFF,
	IDX_20735_11BN_RFPLL_VCOCAL_MAXITERATION,
	IDX_20735_11BN_RFPLL_VCOCAL_OVERLAP,
	IDX_20735_11BN_RFPLL_VCOCAL_INITCAP,
	IDX_20735_11BN_RFPLL_VCOCAL_PAUSECNT,
	IDX_20735_11BN_RFPLL_VCOCAL_ROUNDLSB,
	IDX_20735_11BN_RFPLL_VCOCAL_TARGETCOUNT_LOW,
	IDX_20735_11BN_RFPLL_VCOCAL_TARGETCOUNT_HIGH,
	IDX_20735_11BN_RFPLL_VCOCAL_SLOPE,
	IDX_20735_11BN_RFPLL_VCOCAL_CALCAPRBMODE,
	IDX_20735_11BN_RFPLL_VCOCAL_TESTVCOCNT,
	IDX_20735_11BN_RFPLL_VCOCAL_FORCE_CAPS_OVR,
	IDX_20735_11BN_RFPLL_VCOCAL_FORCE_CAPS_OVRVAL,
	IDX_20735_11BN_RFPLL_VCOCAL_FORCE_VCTRL_OVR,
	IDX_20735_11BN_RFPLL_VCOCAL_FORCE_VCTRL_OVRVAL,
	IDX_20735_11BN_RFPLL_VCO_CVAR_BIAS0P6,
	IDX_20735_11BN_VCO_CVAR_BIAS0P2,
	//IDX_20735_11BN_RFPLL_VCO_CVAR,
	IDX_20735_11BN_RFPLL_VCO_FREQRANGE_CAP,
	IDX_20735_11BN_RFPLL_VCOCAL_COUNTER_DUAL_EDGE_EN,
	IDX_20735_11BN_RFPLL_CP_VOUT,
	IDX_20735_11BN_RFPLL_CP_IOUT_BIAS,
	IDX_20735_11BN_RFPLL_CP_IOFF_BIAS,
	IDX_20735_11BN_RFPLL_VCO_KVCO,
	IDX_20735_11BN_RFPLL_VCO_KVCO_EN,
	IDX_20735_11BN_RFPLL_CP_IOFF,
	IDX_20735_11BN_RFPLL_VCO_LDO_VOUT_SEL,
	IDX_20735_11BN_RFPLL_CP_KPD_SCALE,
	PLL_CONFIG_20735_11BN_ARRAY_SIZE
} pll_config_20735_offset_11be_t;

static void phy_ac_radio20735_write_pll_config(phy_info_t *pi, pll_config_20735_tbl_t *pll,
		uint8 pll_num);
static void BCMATTACHFN(phy_ac_radio20735_pll_config_const_calc)(phy_info_t *pi,
		pll_config_20735_tbl_t *pll);

#if DBG_PLL != 0
static void print_pll_config_20735(phy_info_t *pi, pll_config_20735_tbl_t *pll, uint8 pll_num,
		uint32 xtal_freq, uint32 lo_freq, uint32 loop_bw, uint32 vco_freq_fx,
		uint32 kvco_fx);
#endif /* DBG_PLL */

void
BCMATTACHFN(phy_ac_radio20735_populate_pll_config_mfree)(phy_info_t *pi,
		pll_config_20735_tbl_t *pll)
{
	uint8 array_size = PLL_CONFIG_20735_11BN_ARRAY_SIZE;

	if (pll == NULL) {
		return;
	}

	if (pll->pll0_reg_addr != NULL) {
		phy_mfree(pi, pll->pll0_reg_addr, (sizeof(uint16) * array_size));
	}

	if (pll->pll1_reg_addr != NULL) {
		phy_mfree(pi, pll->pll1_reg_addr, (sizeof(uint16) * array_size));
	}

	if (pll->reg_field_mask != NULL) {
		phy_mfree(pi, pll->reg_field_mask,
				(sizeof(uint16) * array_size));
	}

	if (pll->reg_field_shift != NULL) {
		phy_mfree(pi, pll->reg_field_shift,
				(sizeof(uint8) * array_size));
	}

	if (pll->reg_field_val != NULL) {
		phy_mfree(pi, pll->reg_field_val, (sizeof(uint16) * array_size));
	}

	phy_mfree(pi, pll, sizeof(pll_config_20735_tbl_t));
}

pll_config_20735_tbl_t *
BCMATTACHFN(phy_ac_radio20735_populate_pll_config_11be_tbl)(phy_info_t *pi)
{
	pll_config_20735_tbl_t *pll;
	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));
	if ((pll = phy_malloc(pi, sizeof(pll_config_20735_tbl_t))) == NULL) {
		PHY_ERROR(("%s: phy_malloc pll_conf failed\n", __FUNCTION__));
		goto fail;
	}

	if ((pll->pll0_reg_addr =
		phy_malloc(pi, (sizeof(uint16) * PLL_CONFIG_20735_11BN_ARRAY_SIZE))) == NULL) {
		PHY_ERROR(("%s: phy_malloc pll0_reg_addr failed\n", __FUNCTION__));
		goto fail;
	}

	if ((pll->pll1_reg_addr =
		phy_malloc(pi, (sizeof(uint16) * PLL_CONFIG_20735_11BN_ARRAY_SIZE))) == NULL) {
		PHY_ERROR(("%s: phy_malloc pll1_reg_addr failed\n", __FUNCTION__));
		goto fail;
	}

	if ((pll->reg_field_mask =
		phy_malloc(pi, (sizeof(uint16) * PLL_CONFIG_20735_11BN_ARRAY_SIZE))) == NULL) {
		PHY_ERROR(("%s: phy_malloc reg_field_mask failed\n", __FUNCTION__));
		goto fail;
	}

	if ((pll->reg_field_shift =
		phy_malloc(pi, (sizeof(uint8) * PLL_CONFIG_20735_11BN_ARRAY_SIZE))) == NULL) {
		PHY_ERROR(("%s: phy_malloc reg_field_shift failed\n", __FUNCTION__));
		goto fail;
	}

	if ((pll->reg_field_val =
		phy_malloc(pi, (sizeof(uint16) * PLL_CONFIG_20735_11BN_ARRAY_SIZE))) == NULL) {
		PHY_ERROR(("%s: phy_malloc reg_field_val failed\n", __FUNCTION__));
		goto fail;
	}

	/* Register addresses */
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, OVR_RFPLL_FRCT_PU, PLL_OVR1,
	                                     ovr_rfpll_frct_pu);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_FRCT_PU, PLL_FRCT1, rfpll_frct_pu);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, OVR_RFPLL_FRCT_WILD_BASE, PLL_OVR1,
	                                     ovr_rfpll_frct_wild_base);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_FRCT_WILD_BASE_HIGH, PLL_FRCT2,
	                                     rfpll_frct_wild_base_high);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_FRCT_WILD_BASE_LOW, PLL_FRCT3,
	                                     rfpll_frct_wild_base_low);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_LF_EXTVCBIN, PLL_LF1,
	                                     rfpll_lf_extvcbin);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCO_CTAIL, PLL_VCO6,
	                                     rfpll_vco_ctail);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCO_CVAR_BIAS0P6, PLL_VCO6,
	                                     rfpll_vco_cvar_bias0p6);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, VCO_CVAR_BIAS0P2, PLL_VCO8,
	                                     vco_cvar_bias0p2);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCO_KVCO, PLL_VCO2,
	                                     rfpll_vco_Kvco);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCO_KVCO_EN, PLL_VCO4,
	                                     rfpll_vco_Kvco_en);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_DELAYEND, PLL_VCOCAL18,
	                                     rfpll_vcocal_DelayEndLong);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_DELAYEND_SHORT, PLL_VCOCAL21,
	                                     rfpll_vcocal_DelayEndShort);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_DELAYSTARTCOLD, PLL_VCOCAL3,
	                                     rfpll_vcocal_DelayStartCold);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_DELAYSTARTWARM, PLL_VCOCAL20,
	                                     rfpll_vcocal_DelayStartWarm);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_MSBMAX, PLL_VCOCAL28,
	                                     rfpll_vcocal_MsbMax);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_MSBSEL, PLL_VCOCAL12,
	                                     rfpll_vcocal_MsbSel);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_MSBBACKOFF, PLL_VCOCAL14,
	                                     rfpll_vcocal_MsbBackoff);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_MAXITERATION, PLL_VCOCAL13,
	                                     rfpll_vcocal_Maxiteration);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_OVERLAP, PLL_VCOCAL11,
	                                     rfpll_vcocal_Overlap);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_INITCAP, PLL_VCOCAL12,
	                                     rfpll_vcocal_InitCap);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_PAUSECNT, PLL_VCOCAL19,
	                                     rfpll_vcocal_PauseCnt);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_ROUNDLSB, PLL_VCOCAL1,
	                                     rfpll_vcocal_RoundLSB);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_TARGETCOUNT_LOW, PLL_VCOCAL6,
	                                     rfpll_vcocal_TargetCount_low);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_TARGETCOUNT_HIGH, PLL_VCOCAL5,
	                                     rfpll_vcocal_TargetCount_high);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_SLOPE, PLL_VCOCAL14,
	                                     rfpll_vcocal_Slope);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_CALCAPRBMODE, PLL_VCOCAL13,
	                                     rfpll_vcocal_CalCapRBMode);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_TESTVCOCNT, PLL_VCOCAL1,
	                                     rfpll_vcocal_testVcoCnt);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_FORCE_CAPS_OVR, PLL_VCOCAL2,
	                                     rfpll_vcocal_force_caps_ovr);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_FORCE_CAPS_OVRVAL, PLL_VCOCAL2,
	                                     rfpll_vcocal_force_caps_ovrVal);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_FORCE_VCTRL_OVR, PLL_VCOCAL1,
	                                     rfpll_vcocal_force_vctrl_ovr);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_FORCE_VCTRL_OVRVAL, PLL_VCOCAL1,
	                                     rfpll_vcocal_force_vctrl_ovrVal);
	//PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCO_CORE1_EN, PLL_VCO7,
	//                                     rfpll_vco_core1_en);
	//PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCO_CVAR, PLL_VCO2, rfpll_vco_Kvco);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCO_FREQRANGE_CAP, PLL_VCO4,
	                                     rfpll_vco_freqrange_cap);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_COUNTER_DUAL_EDGE_EN,
	                                     PLL0_ONLY_VCOCAL_REG0,
	                                     rfpll_vcocal_counter_dual_edge_en);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_CP_VOUT, PLL_CP2, rfpll_cp_vout);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_CP_IOUT_BIAS, PLL_CP1,
	                                     rfpll_cp_iout_bias);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_CP_IOFF_BIAS, PLL_CP5,
	                                     rfpll_cp_ioff_bias);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_CP_IOFF, PLL_CP4, rfpll_cp_ioff);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_VCO_LDO_VOUT_SEL, PLL_VCO13,
	                                     rfpll_vco_ldo_vout_sel);
	PLL_CONFIG_20735_11BN_REG_INFO_ENTRY(pi, pll, RFPLL_CP_KPD_SCALE, PLL_CP4,
	                                     rfpll_cp_kpd_scale);

	/* Add frequency independent data */
	phy_ac_radio20735_pll_config_const_calc(pi, pll);

	return pll;

fail:
	phy_ac_radio20735_populate_pll_config_mfree(pi, pll);

	return NULL;
}

static void
phy_ac_radio20735_write_pll_config(phy_info_t *pi, pll_config_20735_tbl_t *pll, uint8 pll_num)
{
	uint16 *reg_val;
	uint16 *pll0_reg_addr;
	uint16 *pll1_reg_addr;
	uint16 *reg_mask;
	uint8 *reg_shift;
	uint8 i;
	uint8 array_size = PLL_CONFIG_20735_11BN_ARRAY_SIZE;

	reg_val = pll->reg_field_val;
	pll0_reg_addr = pll->pll0_reg_addr;
	pll1_reg_addr = pll->pll1_reg_addr;
	reg_mask = pll->reg_field_mask;
	reg_shift = pll->reg_field_shift;

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));
	/* Write to register fields */
	for (i = 0; i < array_size; i++) {
		if (pll_num == 1) {
			phy_utils_mod_radioreg(pi, pll1_reg_addr[i], reg_mask[i],
				(reg_val[i] << reg_shift[i]));
		} else { /* pll_num == 0 */
			phy_utils_mod_radioreg(pi, pll0_reg_addr[i], reg_mask[i],
				(reg_val[i] << reg_shift[i]));
		}
	}
}

static void
BCMATTACHFN(phy_ac_radio20735_pll_config_const_calc)(phy_info_t *pi, pll_config_20735_tbl_t *pll)
{
	/* 20735_procs.tcl r974695: 20735_pll_config */
	uint32 xtal_freq;
	uint32 xtal_fx;
	uint64 temp_64;
	uint8  nf;

	/* Default parameters to be used in chan dependent computation */
	pll->use_doubler = USE_DOUBLER;
	pll->use_doubler_scan = USE_DOUBLER_SCAN;
	pll->loop_bw = LOOP_BW;
	pll->loop_bw_scan = LOOP_BW_SCAN;
	pll->ds_select = DS_SELECT;
	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));
	/* ------------------------------------------------------------------- */
	/* XTAL frequency in 0.8.24 */
	xtal_freq = pi->xtalfreq;
	/* <0.32.0> / <0.32.0> -> <0.(32-nf).nf> */
	nf = math_fp_div_64(xtal_freq, 1000000, 0, 0, &xtal_fx);
	printf("%s, xtal_freq = 0x%04x%04x, nf = %d\n", __FUNCTION__,
		(xtal_freq >> 16) & 0xffff, xtal_freq & 0xffff, nf);
	/* round(<0.(32-nf).nf>, (nf-24)) -> <0.8.24> */
	pll->xtal_fx = math_fp_round_32(xtal_fx, (nf - NF24));
	xtal_fx = pll->xtal_fx;
	/* ------------------------------------------------------------------- */

	/* ------------------------------------------------------------------- */
	/* XTAL independent */
	/* <0.8.24> * <0.16.16> -> <0.16.16> */
	temp_64 = math_fp_mult_64(xtal_fx, RFPLL_VCOCAL_DELAYEND_FX, NF24, NF16, NF16);
	/* round(0.16.16, 16) -> <0.32.0> */
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_DELAYEND,
		(uint16)math_fp_round_64(temp_64, NF16));
	/* DelayEndShort uses the same value as DelayEndLong (both map to same TCL variable) */
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_DELAYEND_SHORT,
		(uint16)math_fp_round_64(temp_64, NF16));

	/* <0.8.24> * <0.16.16> -> <0.16.16> */
	temp_64 = math_fp_mult_64(xtal_fx, RFPLL_VCOCAL_DELAYSTARTCOLD_FX, NF24,
	                          NF16, NF16);
	/* round(0.16.16, 16) -> <0.32.0> */
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_DELAYSTARTCOLD,
	                                (uint16)math_fp_round_64(temp_64, NF16));

	/* <0.8.24> * <0.16.16> -> <0.16.16> */
	temp_64 = math_fp_mult_64(xtal_fx, RFPLL_VCOCAL_DELAYSTARTWARM_FX, NF24,
	                          NF16, NF16);
	/* round(0.16.16, 16) -> <0.32.0> */
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_DELAYSTARTWARM,
	                                (uint16)math_fp_round_64(temp_64, NF16));

	/* <0.8.24> * <0.16.16> -> <0.16.16> */
	temp_64 = math_fp_mult_64(xtal_fx, RFPLL_VCOCAL_PAUSECNT_FX, NF24, NF16, NF16);
	/* round(0.16.16, 16) -> <0.32.0> */
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_PAUSECNT,
	                                (uint16)math_fp_round_64(temp_64, NF16));

	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, OVR_RFPLL_FRCT_PU, 1);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_FRCT_PU, 1);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, OVR_RFPLL_FRCT_WILD_BASE, 1);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_ROUNDLSB, 1);
	//MOD_RADIO_PLLREG_20735(pi, PLL0_ONLY_VCO, 0, rfpll_vco_Vreg_vout_sel, 13);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_MSBMAX, 127);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_MSBSEL, 0);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_MSBBACKOFF, 0);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_MAXITERATION, 14);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_OVERLAP, 0);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_CALCAPRBMODE, 3);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_TESTVCOCNT, 0);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_FORCE_CAPS_OVR, 0);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_FORCE_CAPS_OVRVAL, 0);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_FORCE_VCTRL_OVR, 0);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_FORCE_VCTRL_OVRVAL, 0);
	/* counter_dual_edge_en = 0: single edge (1x VCO freq), per TCL 20735_pll_config_11be */
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_COUNTER_DUAL_EDGE_EN, 0);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_CP_IOUT_BIAS, 1);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_CP_IOFF_BIAS, 1);
}

void
wlc_phy_radio20735_pll_tune_11bn(phy_info_t *pi, pll_config_20735_tbl_t *pll,
		uint32 lo_freq, uint8 pll_num, uint8 LO_div)
{
	/* 20735_procs.tcl r1137588: 20735_pll_config_11be */
	uint32 rfpll_vcocounter_sel;
	uint32 vcocal_accuracy = 15;
	uint64 rfpll_XtalCount;
	uint32 vcocal_XtalCount_cap_cal;
	uint32 vco_gain_accuracy;
	uint32 vcocal_XtalCount_gain_cal;
	uint32 cal_xtal_freq;
	uint32 pfd_ref_freq_fx;
	uint8  nf;
	bool   is_div4_channel;
	uint32 vco_freq_fx;
	uint32 divide_ratio_fx;
	uint16 wildbase_low_fx;
	uint16 wildbase_high_fx;
	uint16 rfpll_pfd_en;
	uint16 rfpll_pfd_scan_en;
	uint16 rfpll_vco_cvar_dec = 0;
	uint32 rfpll_vcocal_TargetCount;
	uint32 temp_32;
	uint32 temp_32_1;
	uint16 rfpll_ctail_top_ideal;
	uint32 rfpll_vcocal_InitCap_dec;
	uint32 rfpll_vcocal_TargetCount_dec_L;
	uint32 rfpll_vcocal_TargetCount_dec_H;
	uint32 rfpll_vcocal_Slope_dec;
	uint32 rfpll_cp_ioff_ideal;
	uint32 estimated_Kvco_const;
	uint16 rfpll_vco_freqrange_cap;
	uint32 vctrl = VCTRL_11BE;
	uint32 i_cp = I_CP_11BE;  /* 3.064 mA * 1000 */
	uint32 rfpll_cp_kpd_scale_ideal;
	uint32 i_off;

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));
	/* ------------------ REF & PFD ------------------ */
	/* <0.8.24> * <0.4.0> --> pfd_ref_freq_fx <0.9.23> */
	MOD_RADIO_PLLREG_20735(pi, PLL_OVR2, 0, ovr_RefDoubler_pu, 1);
	if (pll->use_doubler == 1) {
		pfd_ref_freq_fx = (pll->xtal_fx >> 1) << 1;
		rfpll_pfd_en  = 1;
		rfpll_pfd_scan_en = 1;
		MOD_RADIO_PLLREG_20735(pi, PLL_REFDOUBLER1, 0, RefDoubler_pu, 1);
	} else if (pll->use_doubler == 2) {
		pfd_ref_freq_fx = (pll->xtal_fx >> 1) << 1;
		rfpll_pfd_en  = 3;
		rfpll_pfd_scan_en = 3;
		MOD_RADIO_PLLREG_20735(pi, PLL_REFDOUBLER1, 0, RefDoubler_pu, 0);
	} else if (pll->use_doubler == 3) {
		pfd_ref_freq_fx = (pll->xtal_fx >> 1) << 2;
		rfpll_pfd_en  = 3;
		rfpll_pfd_scan_en = 1;
		MOD_RADIO_PLLREG_20735(pi, PLL_REFDOUBLER1, 0, RefDoubler_pu, 1);
	} else {
		pfd_ref_freq_fx = (pll->xtal_fx >> 1);
		rfpll_pfd_en  = 1;
		rfpll_pfd_scan_en = 1; //just to avoid initialization problem
		MOD_RADIO_PLLREG_20735(pi, PLL_REFDOUBLER1, 0, RefDoubler_pu, 0);
	}

	MOD_RADIO_PLLREG_20735(pi, PLL_CFG1, pll_num, rfpll_pfd_en, rfpll_pfd_en);
	MOD_RADIO_PLLREG_20735(pi, PLL_CFG1, 1-pll_num, rfpll_pfd_en, rfpll_pfd_scan_en);

	/* Refdoubler delay calibration */
	MOD_RADIO_PLLREG_20735(pi, PLL_REFDOUBLER6, 0, RefDoubler_clkdiv, 96);
	MOD_RADIO_PLLREG_20735(pi, PLL_REFDOUBLER5, 0, RefDoubler_cal_pu, 1);
	MOD_RADIO_PLLREG_20735(pi, PLL_REFDOUBLER5, 0, RefDoubler_cal_init, 0);
	MOD_RADIO_PLLREG_20735(pi, PLL_REFDOUBLER5, 0, RefDoubler_cal_init, 1);
	MOD_RADIO_PLLREG_20735(pi, PLL_REFDOUBLER5, 0, RefDoubler_cal_mask, 0);

	/* ------------------ LO settings & LO Division ------------------ */
	/* VCO Frequency: 7431 < f < 9473 in (0.14.18) */
	/* In 2G: VCO = LO x 10/3 */
	/* In 5G: VCO = LO x (4/3 or 3/2) */
	/* In 6G: VCO = LO x (4/3 or 5/4) */
	/* <0.13.0> * <0.2.30> --> <0.14.18> */
	is_div4_channel = wlc_phy_radio20735_pll_div4(pi, lo_freq);

	if (LO_div == 0) {
		vco_freq_fx = (uint32)math_fp_mult_64(
			lo_freq,
			(lo_freq <= 3000)? CONST_10_OVER_3_FX :
			(lo_freq <= 5905)?
				(is_div4_channel ? CONST_4_OVER_3_FX : CONST_3_OVER_2_FX) :
				(is_div4_channel ? CONST_4_OVER_3_FX : CONST_5_OVER_4_FX),
			NF0, NF30, NF18);
	} else {
		vco_freq_fx = (uint32)math_fp_mult_64(
			lo_freq,
			(LO_div == 3)? CONST_3_OVER_2_FX :
			((LO_div == 4)? CONST_4_OVER_3_FX : CONST_5_OVER_4_FX),
			NF0, NF30, NF18);
	}

	/* ------------------ DSM ------------------ */
	/* XTAL independent settings of ovr_rfpll_frct_pu, rfpll_frct_pu
	 * are moved to phy_ac_radio20735_pll_config_const_calc.
	 */
	MOD_RADIO_PLLREG_20735(pi, PLL_FRCT1, pll_num, rfpll_frct_lsb_sel, 0);

	/* ------------------ Calc PLL Divider - Wildbase ------------------ */
	/* VCO Frequency dependent calculations */
	/* <0.14.18> / <0.9.23> --> <0.(32 - nf).nf> */
	nf = math_fp_div_64(vco_freq_fx, pfd_ref_freq_fx, NF18, NF23, &divide_ratio_fx);

	/* Fract-N (Sigma-Delta) register
	 * TCL: rfpll_frct_wild_base_dec = floor(Divide_Ratio * 2^23), i.e. a direct
	 * truncation of the divide ratio at 23 fractional bits. Floor the
	 * high-precision (nf-bit) division result straight to <0.9.23> here,
	 * before it gets rounded down to <0.11.21> below, so this matches TCL
	 * bit-exactly instead of rounding to 21 bits and zero-padding by <<2.
	 */
	{
		uint32 wildbase_23bit = math_fp_floor_32(divide_ratio_fx, (nf - NF23));
		wildbase_low_fx = wildbase_23bit & 0xFFFF;
		wildbase_high_fx = (wildbase_23bit >> 16) & 0xFFFF;
	}

	/* floor(<0.(32-nf).nf>, (nf-21)) -> 0.11.21 */
	divide_ratio_fx = math_fp_round_32(divide_ratio_fx, (nf - NF21));
	pll->Divide_Ratio = divide_ratio_fx; /* <0.11.21> */

	/* XTAL independent settings of ovr_rfpll_frct_wild_base
	 * is moved to phy_ac_radio20735_pll_config_const_calc.
	 */
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_FRCT_WILD_BASE_HIGH, wildbase_high_fx);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_FRCT_WILD_BASE_LOW, wildbase_low_fx);

	/* DSM reset sequence */
	MOD_RADIO_PLLREG_20735(pi, PLL_OVR1, pll_num, ovr_rfpll_rst_n, 1);
	MOD_RADIO_PLLREG_20735(pi, PLL_CFG2, pll_num, rfpll_rst_n, 0);
	MOD_RADIO_PLLREG_20735(pi, PLL_CFG2, pll_num, rfpll_rst_n, 1);

	/* ------------------ VCO & VCO cal settings ------------------ */

	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_LF_EXTVCBIN, vctrl);
	pll->rfpll_lf_extvcbin_dec = vctrl;

	rfpll_vcocounter_sel = 0;
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_COUNTER_DUAL_EDGE_EN,
	                                rfpll_vcocounter_sel);

	if (lo_freq <= 3000) {
		vcocal_accuracy = 10; // multiplied by 10.
	} else if ((lo_freq > 3000) && (lo_freq <= 5905)) {
		vcocal_accuracy = (is_div4_channel) ? 15 : 16;
	} else if ((lo_freq > 5905) && (lo_freq <= 9000)) {
		vcocal_accuracy = (is_div4_channel) ? 15 : 16;
	}

	cal_xtal_freq = pll->xtal_fx; /* <0.8.24> */

	rfpll_XtalCount = (uint32)math_fp_mult_64(vcocal_accuracy*(rfpll_vcocounter_sel + 1),
	                                          cal_xtal_freq/10, 0, NF24, NF8);
	vcocal_XtalCount_cap_cal = math_fp_ceil_64(rfpll_XtalCount, NF8);
	pll->vcocal_XtalCount_cap_cal = vcocal_XtalCount_cap_cal; /* <0.32.0> */

	vco_gain_accuracy = 50;
	pll->vco_gain_accuracy = vco_gain_accuracy;
	// rfpll_XtalCount = ((vco_gain_accuracy*(rfpll_vcocounter_sel + 1)*cal_xtal_freq
	rfpll_XtalCount = (uint32)math_fp_mult_64(vco_gain_accuracy*(rfpll_vcocounter_sel + 1),
	                                          cal_xtal_freq, 0, NF24, NF8);
	vcocal_XtalCount_gain_cal = math_fp_ceil_64(rfpll_XtalCount, NF8);
	pll->vcocal_XtalCount_gain_cal = vcocal_XtalCount_gain_cal; /* <0.32.0> */

	/* VCO settings - cvar and bias */
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCO_CVAR_BIAS0P6, 0);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, VCO_CVAR_BIAS0P2, 6);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCO_KVCO_EN, 1);

	/* TCL VCO frequency-dependent parameters with refined bands
	 * Slope = round((slope_const / vcocal_accuracy) * 32)
	 */
	rfpll_vco_cvar_dec = CVAR_11BE;

	/* TCL 20735_pll_config_11be: freqrange_cap from step table (no rev_id branching).
	 * InitCap and Slope are also set here; freqrange_cap is independent of rev_id in scan proc.
	 */
	if ((vco_freq_fx >> NF18) < 7400) {
		rfpll_vcocal_InitCap_dec = 2048;
		/* slope_const = 3.53125, Slope = round(3.53125 / (vcocal_accuracy/10) * 32) */
		rfpll_vcocal_Slope_dec = (3531 * 32 * 10 / vcocal_accuracy + 500) / 1000;
	} else if ((vco_freq_fx >> NF18) < 7600) {
		rfpll_vcocal_InitCap_dec = 2048;
		/* slope_const = 3.1875 */
		rfpll_vcocal_Slope_dec = (3188 * 32 * 10 / vcocal_accuracy + 500) / 1000;
	} else if ((vco_freq_fx >> NF18) < 7900) {
		rfpll_vcocal_InitCap_dec = 2048;
		/* slope_const = 2.84375 */
		rfpll_vcocal_Slope_dec = (2844 * 32 * 10 / vcocal_accuracy + 500) / 1000;
	} else if ((vco_freq_fx >> NF18) < 8000) {
		rfpll_vcocal_InitCap_dec = 2048;
		/* slope_const = 2.53125 */
		rfpll_vcocal_Slope_dec = (2531 * 32 * 10 / vcocal_accuracy + 500) / 1000;
	} else if ((vco_freq_fx >> NF18) < 8100) {
		rfpll_vcocal_InitCap_dec = 1792;
		/* slope_const = 2.3125 */
		rfpll_vcocal_Slope_dec = (2313 * 32 * 10 / vcocal_accuracy + 500) / 1000;
	} else if ((vco_freq_fx >> NF18) < 8500) {
		rfpll_vcocal_InitCap_dec = 1792;
		/* slope_const = 2.1875 */
		rfpll_vcocal_Slope_dec = (2188 * 32 * 10 / vcocal_accuracy + 500) / 1000;
	} else if ((vco_freq_fx >> NF18) < 8800) {
		rfpll_vcocal_InitCap_dec = 1024;
		/* slope_const = 1.9375 */
		rfpll_vcocal_Slope_dec = (1938 * 32 * 10 / vcocal_accuracy + 500) / 1000;
	} else if ((vco_freq_fx >> NF18) < 9000) {
		rfpll_vcocal_InitCap_dec = 512;
		/* slope_const = 1.78125 */
		rfpll_vcocal_Slope_dec = (1781 * 32 * 10 / vcocal_accuracy + 500) / 1000;
	} else if ((vco_freq_fx >> NF18) < 9400) {
		rfpll_vcocal_InitCap_dec = 256;
		/* slope_const = 1.6875 */
		rfpll_vcocal_Slope_dec = (1688 * 32 * 10 / vcocal_accuracy + 500) / 1000;
	} else {
		rfpll_vcocal_InitCap_dec = 0;
		/* slope_const = 1.59375 */
		rfpll_vcocal_Slope_dec = (1594 * 32 * 10 / vcocal_accuracy + 500) / 1000;
	}

	/* rfpll_vco_freqrange_cap per TCL 20735_pll_config_11be */
	if (vco_freq_fx < (7400 << NF18)) {
		rfpll_vco_freqrange_cap = 31;
	} else if (vco_freq_fx < (7600 << NF18)) {
		rfpll_vco_freqrange_cap = 23;
	} else if (vco_freq_fx < (7900 << NF18)) {
		rfpll_vco_freqrange_cap = 23;
	} else if (vco_freq_fx < (8000 << NF18)) {
		rfpll_vco_freqrange_cap = 14;
	} else if (vco_freq_fx < (8100 << NF18)) {
		rfpll_vco_freqrange_cap = 10;
	} else {
		rfpll_vco_freqrange_cap = 0;
	}

	/* XTAL independent settings of rfpll_vcocal_DelayEnd, rfpll_vcocal_DelayStartCold,
	 * rfpll_vcocal_DelayStartWarm, rfpll_vcocal_PauseCnt,
	 * are moved to phy_ac_radio20735_pll_config_const_calc.
	 */

	temp_32 = vcocal_accuracy;
	rfpll_vcocal_TargetCount = (uint32)math_fp_mult_64(temp_32, vco_freq_fx/10, 0, NF18, 0);
	rfpll_vcocal_TargetCount_dec_L = rfpll_vcocal_TargetCount & 0xFFFF;
	rfpll_vcocal_TargetCount_dec_H = (rfpll_vcocal_TargetCount >> 16) & 0xF;

	/* rfpll_vco_ctail_top = round((2*$VCO_frequency)^-2*11.2205e9) - 29.06667
	 * rfpll_vco_ctail_top = (sqrt(0.25*11.2205e9)/$VCO_frequency)^2 - 29.06667
	 * rfpll_vco_ctail_top = (ctail_const1/$VCO_frequency)^2 - ctail_const2
	 *   with ctail_const1 = 52963.4308,  ctail_const2 = 29.06667;
	 */
	nf = math_fp_div_64(CTAIL_CONST1_11BE_FX, vco_freq_fx, NF16, NF18, &temp_32);
	temp_32 = math_fp_round_32(temp_32, (nf - NF26));
	temp_32 = (uint32)math_fp_mult_64(temp_32, temp_32, NF26, NF26, NF26);
	temp_32 = math_fp_round_32(temp_32 - CTAIL_CONST2_11BE_FX, NF26);
	if (temp_32 > CTAIL_CONST2_11BE_FX) {
		temp_32 = math_fp_round_32(temp_32 - CTAIL_CONST2_11BE_FX, NF26);
	} else {
		temp_32 = 0;
	}
	rfpll_ctail_top_ideal = (uint16)(LIMIT((int32)temp_32, 0, 63));
	/* XTAL independent settings of rfpll_vco_Vreg_vout_sel
	 * is moved to phy_ac_radio20735_pll_config_const_calc.
	 */
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCO_CTAIL, rfpll_ctail_top_ideal);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCO_FREQRANGE_CAP, rfpll_vco_freqrange_cap);

	WRITE_RADIO_PLLREG_20735(pi, PLL_VCOCAL_OVR1, pll_num, 0xFF);

	/* XTAL independent settings of rfpll_vcocal_MsbMax, rfpll_vcocal_MsbSel,
	 * rfpll_vcocal_MsbBackoff, rfpll_vcocal_Maxiteration, rfpll_vcocal_Overlap,
	 * rfpll_vcocal_CalCapRBMode, rfpll_vcocal_testVcoCnt, rfpll_vcocal_force_caps_ovrVal,
	 * rfpll_vcocal_force_caps_ovrVal, rfpll_vcocal_force_vctrl_ovr,
	 * rfpll_vcocal_force_vctrl_ovrVal, rfpll_vco_core1_en, rfpll_vco_cvar,
	 * are moved to phy_ac_radio20735_pll_config_const_calc.
	 */
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_INITCAP, rfpll_vcocal_InitCap_dec);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_TARGETCOUNT_LOW,
	                                rfpll_vcocal_TargetCount_dec_L);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_TARGETCOUNT_HIGH,
	                                rfpll_vcocal_TargetCount_dec_H);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_SLOPE, rfpll_vcocal_Slope_dec);

	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCO_KVCO, rfpll_vco_cvar_dec);
	/* ------------------ CP settings ------------------ */
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_CP_VOUT, 9); // (0.55-0.325)/0.025

	/* ------------------------------------------------------------------- */
	/* cp_kpd_scale_ideal = round(3*1000/((3+1)*8))
	 * cp_ioff_ideal = round(3*0.7/4*pfd_ref_freq_fx)
	 */
	/* Calculate cp_kpd_scale: i_cp * 1000 / ((3 + 1) * 8) = i_cp * 1000 / 32 */
	rfpll_cp_kpd_scale_ideal = (i_cp * 1000 / 32 + 500) / 1000;
	rfpll_cp_kpd_scale_ideal = (uint16)(LIMIT((int32)rfpll_cp_kpd_scale_ideal, 0, 127));
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_CP_KPD_SCALE, rfpll_cp_kpd_scale_ideal);

	/* Calculate i_off: Toff * PFD_ref_freq * i_cp
	 * TCL uses actual PFD frequency based on doubler setting:
	 *   doubler=1,2: PFD = xtal * 2 = 80 * 2 = 160 MHz
	 *   doubler=3:   PFD = xtal * 4 = 80 * 4 = 320 MHz
	 * Note: pfd_ref_freq_fx used for wild_base may differ from actual PFD freq
	 * i_off = Toff * PFD_ref_freq * i_cp (in uA)
	 *       = 0.75e-9 * PFD*1e6 * 3.064e-3 * 1e6
	 *       = 0.75 * PFD * 3.064 (when Toff in ns, PFD in MHz, i_cp in mA)
	 */
	if (pll->use_doubler == 3) {
		temp_32 = 320;  /* PFD = 80 * 4 = 320 MHz for quadrupler */
	} else {
		temp_32 = 160;  /* PFD = 80 * 2 = 160 MHz for doubler */
	}
	i_off = (TOFF_11BE * temp_32 * i_cp) / 1000000; /* i_off in uA */
	/* rfpll_cp_ioff = i_off / (3 + 1) = i_off / 4 */
	rfpll_cp_ioff_ideal = (i_off + 2) / 4;
	rfpll_cp_ioff_ideal = (uint16)(LIMIT((int32)rfpll_cp_ioff_ideal, 0, 255));
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_CP_IOFF, rfpll_cp_ioff_ideal);

	/* ------------------ Estimate Kvco ------------------ */
	/* Kvco = (VCO_frequency * KVCO_CONST_1)**3 * (KVCO_CONST_2)
	 *      = (VCO_frequency * ESTIMATED_KVCO_CONST)**3
	 * where KVCO_CONST_2 depends on rfpll_vco_cvar_dec
	 * kvco in <0.8.24>
	 */
	estimated_Kvco_const = ESTIMATED_KVCO_CONST_0_0004388_FX;
	temp_32   = (uint32)math_fp_mult_64(estimated_Kvco_const, vco_freq_fx, NF32, NF18, NF28);
	temp_32_1 = (uint32)math_fp_mult_64(temp_32, temp_32, NF28, NF28, NF26);
	pll->estimated_Kvco_scan = (uint32)math_fp_mult_64(temp_32, temp_32_1, NF28, NF26, NF24);

	/* ------------------ Loop Filter Parameters ------------------
	 * Programmed from the estimated Kvco, matching TCL's VCO_Gain_cal == 0 path.
	 * wlc_phy_20733_radio_vcocal_11bn re-runs this with the calibrated Kvco when VCO
	 * gain calibration is enabled - see wlc_phy_radio20733_pll_loop_filter above.
	 */
	/* ------------------ COPY FROM 20719, 20733 HAS DIFFERENT C1 C C3 C4 ------------------ */
	/* TCL: damp = 1.05, cap_multiplier_ratio = 8.0
	 * f3db_ovr_fn = sqrt(1 + 2*damp^2 + sqrt(2 + 4*damp^2 + 4*damp^4)) = 2.525
	 * fn = 1000 * Loop_BW / f3db_ovr_fn
	 * wn = 2 * pi * fn = 2 * pi * 1000 * Loop_BW / 2.525 = 2489 * Loop_BW
	 * For Loop_BW = 1100 kHz: wn = 2737900 rad/s
	 *
	 * r1_passive = 2 * damp * wn / (i_cp * 1e-3) / (Kvco * 1e6) * N
	 *            = 2 * 1.05 * 2489 * Loop_BW * N / (i_cp * Kvco * 1e3)
	 *            = 5227 * Loop_BW * N / (i_cp * Kvco * 1000)
	 *
	 * c1_passive = (i_cp * 1e-3) * (Kvco * 1e6) / wn^2 / N
	 *            = i_cp * Kvco * 1e3 / (wn^2 * N)
	 *            = i_cp * Kvco * 1e3 / ((2489 * Loop_BW)^2 * N)
	 *
	 * rf = r1 * 9/8, rs = r1 * 9
	 * c1_cap_mult_mode = c1_passive / 9
	 */
	{
		uint32 kvco_lf;           /* Kvco in MHz/V (integer) */
		uint32 div_ratio_lf;      /* Divide ratio in fixed-point (N*32) */
		uint32 wn_sq_scaled;      /* wn^2 / 1e6 to fit in 32 bits */
		uint32 r1_lf, rf_lf, rs_lf;  /* Resistances in ohms */
		uint32 c1_pF;             /* c1_passive in pF (integer) */
		uint32 c1_cap_mult_fF;    /* c1/9 in fF */
		uint16 lf_r2, lf_r3, lf_rs_cm, lf_rf_cm;
		uint16 lf_c1, lf_c2, lf_c3, lf_c4;

		/* Use estimated Kvco - convert to integer MHz/V */
		kvco_lf = pll->estimated_Kvco >> NF24;
		if (kvco_lf == 0) kvco_lf = 100;  /* Default fallback */

		/* Get divide ratio with fractional precision (N*32)
		 * TCL uses full floating-point divide ratio for loop filter
		 */
		div_ratio_lf = pll->Divide_Ratio >> (NF21 - 5);  /* <0.11.21> -> <0.11.5> */
		if (div_ratio_lf == 0) div_ratio_lf = 26 << 5;

		/* wn = 2*pi*1000*loop_bw/f3db_ovr_fn
		 * For damp = 1.05: f3db_ovr_fn = 2.562
		 * wn = 2*pi*1000*loop_bw/2.562 = 2452 * loop_bw rad/s
		 * wn^2 = 2452^2 * loop_bw^2 = 6012304 * loop_bw^2
		 * wn^2 / 1e6 = 6.012 * loop_bw^2
		 */
		wn_sq_scaled = (6012 * pll->loop_bw / 1000) * pll->loop_bw;

		/* r1_passive_lf = 2 * damp * wn / (i_cp * 0.001) / (Kvco * 1e6) * Divide_Ratio
		 * = 2 * 1.05 * 2452 * loop_bw * N / (3.064e-3 * Kvco * 1e6)
		 * = 1.680 * loop_bw * N / Kvco (ohms)
		 * With div_ratio_lf = N*32: r1 = 1680 * loop_bw / 1000 * (N*32) / Kvco / 32
		 */
		temp_32 = (1680 * pll->loop_bw / 1000);  /* ~1848 for loop_bw=1100 */
		r1_lf = (temp_32 * div_ratio_lf) / kvco_lf / 32;  /* in ohms */
		if (r1_lf < 500) r1_lf = 500;

		/* rf = r1 * 9/8, rs = r1 * 9 */
		rf_lf = (r1_lf * 9) / 8;
		rs_lf = r1_lf * 9;

		/* c1_passive_lf = (i_cp * 0.001) * (Kvco * 1e6) / (wn^2) / Divide_Ratio
		 * = 3.064e-3 * Kvco * 1e6 / wn^2 / N (Farads)
		 * With div_ratio_lf = N*32:
		 * c1_pf = I_CP_11BE * Kvco * 32e6 / wn_sq_scaled / div_ratio_lf
		 * Split to avoid overflow: compute in steps
		 */
		temp_32 = (I_CP_11BE * kvco_lf * 32) / (wn_sq_scaled / 1000);
		c1_pF = (temp_32 * 1000) / div_ratio_lf;
		if (c1_pF < 100) c1_pF = 100;  /* Ensure c1_pF is large enough for register calcs */

		/* c1_cap_multiplier_mode = c1 / 9 (in fF for precision) */
		c1_cap_mult_fF = c1_pF * 1000 / 9;

		/* Calculate register values - 20719 specific formulas from TCL
		 * TCL uses different constants than 20730:
		 * lf_r2 = round((r1 - 254.296) / 253.775)
		 * lf_rs_cm = round((rs - 1015.487) / 1015.049)
		 * lf_c1 = round((c1/9 - 3.0096pF) / 2.0044pF)
		 * lf_c2 = round((c1/20 - 1.4978pF) / 1.0226pF)
		 * lf_c3 = round((c1/40 - 1.1909pF) / 0.4919pF)
		 * lf_c4 = round((c1/80 - 0.6049pF) / 0.2458pF)
		 */

		/* lf_r2 = round((r1 - 254) / 254), limited to 0-31
		 * r1_lf >= 500, so r1_lf > 254 is always true
		 */
		lf_r2 = (uint16)LIMIT((int32)((r1_lf - 254 + 127) / 254), 0, 31);
		lf_r3 = lf_r2;

		/* lf_rs_cm = round((rs - 1015) / 1015), limited to 0-31
		 * rs_lf = r1_lf * 9 >= 4500, so rs_lf > 1015 is always true
		 */
		lf_rs_cm = (uint16)LIMIT((int32)((rs_lf - 1015 + 508) / 1015), 0, 31);

		/* lf_rf_cm = round((rf - 254) / 254), limited to 0-31
		 * rf_lf = r1_lf * 9/8 >= 562, so rf_lf > 254 is always true
		 */
		lf_rf_cm = (uint16)LIMIT((int32)((rf_lf - 254 + 127) / 254), 0, 31);

		/* lf_c1 = round((c1/9 - 3.0096pF) / 2.0044pF)
		 * c1_cap_mult_fF = c1_pF * 1000 / 9 >= 11111, so > 3010 is always true
		 */
		lf_c1 = (uint16)LIMIT((int32)((c1_cap_mult_fF - 3010 + 1002) / 2004), 0, 63);

		/* lf_c2 = round((c1/20 - 1.4978pF) / 1.0226pF)
		 * c1_pF >= 100, so c1_pF * 1000 / 20 = 5000 > 1498 is always true
		 */
		temp_32 = c1_pF * 1000 / 20;  /* c1/20 in fF */
		lf_c2 = (uint16)LIMIT((int32)((temp_32 - 1498 + 511) / 1023), 0, 63);

		/* lf_c3 = round((c1/40 - 1.1909pF) / 0.4919pF)
		 * c1_pF >= 100, so c1_pF * 1000 / 40 = 2500 > 1191 is always true
		 */
		temp_32 = c1_pF * 1000 / 40;  /* c1/40 in fF */
		lf_c3 = (uint16)LIMIT((int32)((temp_32 - 1191 + 246) / 492), 0, 63);

		/* lf_c4 = round((c1/80 - 0.6049pF) / 0.2458pF)
		 * c1_pF >= 100, so c1_pF * 1000 / 80 = 1250 > 605 is always true
		 */
		temp_32 = c1_pF * 1000 / 80;  /* c1/80 in fF */
		lf_c4 = (uint16)LIMIT((int32)((temp_32 - 605 + 123) / 246), 0, 63);

		/* Write loop filter registers */
		MOD_RADIO_PLLREG_20735(pi, PLL_LF2, pll_num, rfpll_lf_lf_c1, lf_c1);
		MOD_RADIO_PLLREG_20735(pi, PLL_LF2, pll_num, rfpll_lf_lf_c2, lf_c2);
		MOD_RADIO_PLLREG_20735(pi, PLL_LF3, pll_num, rfpll_lf_lf_c3, lf_c3);
		MOD_RADIO_PLLREG_20735(pi, PLL_LF3, pll_num, rfpll_lf_lf_c4, lf_c4);
		MOD_RADIO_PLLREG_20735(pi, PLL_LF4, pll_num, rfpll_lf_lf_r2, lf_r2);
		MOD_RADIO_PLLREG_20735(pi, PLL_LF5, pll_num, rfpll_lf_lf_r3, lf_r3);
		MOD_RADIO_PLLREG_20735(pi, PLL_LF7, pll_num, rfpll_lf_lf_rs_cm, lf_rs_cm);
		MOD_RADIO_PLLREG_20735(pi, PLL_LF7, pll_num, rfpll_lf_lf_rf_cm, lf_rf_cm);
	}

	/* Write computed values to PLL registers */
	phy_ac_radio20735_write_pll_config(pi, pll, pll_num);

#if DBG_PLL != 0
	print_pll_config_20735(pi, pll, pll_num, pll->xtal_fx, lo_freq, (uint32)LOOP_BW,
	                       vco_freq_fx, 0);
#endif /* DBG_PLL */
}

/* Check if the channel is using div4 */
bool wlc_phy_radio20735_pll_div4(phy_info_t *pi, uint32 lo_freq)
{
	uint8 i;

	/* div4 channel list */
	const uint32 div4_channels[] = {7235};

	for (i = 0; i < ARRAYSIZE(div4_channels); i++) {
		if (lo_freq == div4_channels[i]) {
			return TRUE;
		}
	}

	return FALSE;
}

/* copy from wlc_phy_radio20719_pll_tune_11bn_scan */
/* Scan PLL default parameters (from TCL r1137588) */
#define VCTRL_SCAN        8     /* (0.4 - 0.2)/0.025 = 8, target vctrl = 0.4 */
#define CVAR_SCAN         6     /* default cvar value for scan */
#define I_CP_SCAN         240   /* 0.24 mA * 1000 for fixed-point */
#define TOFF_SCAN         750   /* 0.75 ns * 1000 for fixed-point */
#define VCO_FREQ_THRESHOLD_DIV5_DIV4 6845  /* Threshold between div5 and div4 */

/* 0.18 in (0.32.0) for cp_ioff calculation: Toff * i_cp = 0.75 * 0.24 = 0.18 */
#define CONST_0_18_FX                   0x2e147ae1

void
wlc_phy_radio20735_pll_tune_11bn_scan(phy_info_t *pi, pll_config_20735_tbl_t *pll,
		uint32 lo_freq, uint8 pll_num)
{
	/* 20735_procs.tcl r1137588: 20735_pll_config_11be_scan
	 * Updated scan PLL programming with new register mappings and VCO frequency bands
	 */
	uint32 rfpll_vcocounter_sel;
	uint32 vcocal_accuracy;
	uint64 rfpll_XtalCount;
	uint32 vcocal_XtalCount_cap_cal;
	uint32 cal_xtal_freq;
	uint32 pfd_ref_freq_fx;
	uint8  nf;
	uint32 vco_freq_fx;
	uint32 divide_ratio_fx;
	uint16 wildbase_low_fx;
	uint16 wildbase_high_fx;
	uint16 rfpll_pfd_en_dec;
	uint16 rfpll_vco_cvar_dec;
	uint16 rfpll_vco_freqrange_cap;
	uint32 rfpll_vcocal_TargetCount;
	uint32 temp_32;
	uint32 temp_32_1;
	uint16 rfpll_ctail_ideal;
	uint32 rfpll_vcocal_InitCap_dec;
	uint32 rfpll_vcocal_TargetCount_dec_L;
	uint32 rfpll_vcocal_TargetCount_dec_H;
	uint32 rfpll_vcocal_Slope_dec;
	uint32 rfpll_cp_ioff_ideal;
	uint32 rfpll_cp_kpd_scale_ideal;
	uint32 estimated_Kvco_const;
	const uint32 i_cp = I_CP_SCAN;  /* 0.24 mA * 1000 */
	uint32 i_off;
	const uint32 vctrl = VCTRL_SCAN;

	/* ------------------ REF & PFD ------------------ */
	/* TCL r1137588: Changed from RefDoubler_pu to xtal_synth1doubl_en
	 * doubler=1: PFD = xtal*2, pfd_en=1, xtal_synth1doubl_en=1
	 * doubler=2: PFD = xtal*2, pfd_en=3, xtal_synth1doubl_en=0
	 * doubler=3: PFD = xtal*4, pfd_en=3, xtal_synth1doubl_en=1
	 * else:      PFD = xtal,   pfd_en=1, xtal_synth1doubl_en=0
	 *
	 * xtal_fx is in <0.8.24>, division expects <0.9.23>
	 * Passing <0.8.24> as <0.9.23> effectively doubles the value
	 */
	if (pll->use_doubler_scan == 1) {
		pfd_ref_freq_fx = pll->xtal_fx;  /* <0.8.24> as <0.9.23> = xtal*2 */
		rfpll_pfd_en_dec = 1;
		MOD_RADIO_PLLREG_20735(pi, XTAL1_PLL1, 1, xtal_synth1doubl_en, 1);
	} else if (pll->use_doubler_scan == 2) {
		pfd_ref_freq_fx = pll->xtal_fx;  /* <0.8.24> as <0.9.23> = xtal*2 */
		rfpll_pfd_en_dec = 3;
		MOD_RADIO_PLLREG_20735(pi, XTAL1_PLL1, 1, xtal_synth1doubl_en, 0);
	} else if (pll->use_doubler_scan == 3) {
		pfd_ref_freq_fx = pll->xtal_fx << 1;  /* <0.7.25> as <0.9.23> = xtal*4 */
		rfpll_pfd_en_dec = 3;
		MOD_RADIO_PLLREG_20735(pi, XTAL1_PLL1, 1, xtal_synth1doubl_en, 1);
	} else {
		pfd_ref_freq_fx = pll->xtal_fx >> 1;  /* <0.9.23> = xtal */
		rfpll_pfd_en_dec = 1;
		MOD_RADIO_PLLREG_20735(pi, XTAL1_PLL1, 1, xtal_synth1doubl_en, 0);
	}
	MOD_RADIO_PLLREG_20735(pi, PLL_CFG1, pll_num, rfpll_pfd_en, rfpll_pfd_en_dec);

	/* ------------------ LO settings & LO Division ------------------ */
	/* TCL r1137588: Updated VCO frequency calculation for 3+1 mode
	 * 2G (2000-3000): VCO = LO x 10/3
	 * 5G (3000-5905): VCO = LO x 3/2 (div3)
	 * 6G lower (5905-6845): VCO = LO x 5/4 (div5)
	 * 6G upper (6845-9000): VCO = LO x 4/3 (div4)
	 */

	/* TCL r1137588: Set rfpll_frct_lsb_sel = 1 for PLL1 */
	MOD_RADIO_PLLREG_20735(pi, PLL_FRCT1, pll_num, rfpll_frct_lsb_sel, 1);

	if ((lo_freq > 2000) && (lo_freq <= 3000)) {
		/* 2G band: VCO = LO x 10/3 */
		vco_freq_fx = (uint32)math_fp_mult_64(lo_freq, CONST_10_OVER_3_FX,
		                                      NF0, NF30, NF18);
	} else if ((lo_freq > 3000) && (lo_freq <= VCO_FREQ_THRESHOLD_SCAN)) {
		/* 5G band (div3): VCO = LO x 3/2 */
		vco_freq_fx = (uint32)math_fp_mult_64(lo_freq, CONST_3_OVER_2_FX,
		                                      NF0, NF30, NF18);
	} else if ((lo_freq > VCO_FREQ_THRESHOLD_SCAN) &&
		   (lo_freq <= VCO_FREQ_THRESHOLD_DIV5_DIV4)) {
		/* 6G lower band (div5): VCO = LO x 5/4 */
		vco_freq_fx = (uint32)math_fp_mult_64(lo_freq, CONST_5_OVER_4_FX,
		                                      NF0, NF30, NF18);
	} else if ((lo_freq > VCO_FREQ_THRESHOLD_DIV5_DIV4) && (lo_freq <= 9000)) {
		/* 6G upper band (div4): VCO = LO x 4/3 */
		vco_freq_fx = (uint32)math_fp_mult_64(lo_freq, CONST_4_OVER_3_FX,
		                                      NF0, NF30, NF18);
	} else {
		PHY_ERROR(("%s: Invalid LO frequency %d. Valid range: 2000-9000 MHz\n",
		           __FUNCTION__, lo_freq));
		return;
	}

	/* ------------------ DSM ------------------ */
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, OVR_RFPLL_FRCT_PU, 1);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_FRCT_PU, 1);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, OVR_RFPLL_FRCT_WILD_BASE, 1);

	/* ------------------ Calc PLL Divider - Wildbase ------------------ */
	/* <0.14.18> / <0.9.23> --> <0.(32 - nf).nf> */
	nf = math_fp_div_64(vco_freq_fx, pfd_ref_freq_fx, NF18, NF23, &divide_ratio_fx);

	/* Fract-N (Sigma-Delta) register
	 * TCL: rfpll_frct_wild_base_dec = floor(Divide_Ratio * 2^23), i.e. a direct
	 * truncation of the divide ratio at 23 fractional bits. Floor the
	 * high-precision (nf-bit) division result straight to <0.9.23> here,
	 * before it gets rounded down to <0.11.21> below, so this matches TCL
	 * bit-exactly instead of rounding to 21 bits and zero-padding by <<2.
	 */
	{
		uint32 wildbase_23bit = math_fp_floor_32(divide_ratio_fx, (nf - NF23));
		wildbase_low_fx = wildbase_23bit & 0xFFFF;
		wildbase_high_fx = (wildbase_23bit >> 16) & 0xFFFF;
	}

	/* floor(<0.(32-nf).nf>, (nf-21)) -> 0.11.21 */
	divide_ratio_fx = math_fp_round_32(divide_ratio_fx, (nf - NF21));
	pll->Divide_Ratio_scan = divide_ratio_fx; /* <0.11.21> */

	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_FRCT_WILD_BASE_HIGH, wildbase_high_fx);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_FRCT_WILD_BASE_LOW, wildbase_low_fx);

	/* ------------------ VCO & VCO cal settings ------------------ */
	/* TCL r1137588: rfpll_vco_ALC_ref_ctrl_dec = 31 */
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCO_LDO_VOUT_SEL, 31);

	/* TCL r1137588: vctrl = 0.4, rfpll_lf_extvcbin = (0.4 - 0.2)/0.025 = 8 */
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_LF_EXTVCBIN, vctrl);

	/* TCL r1137588: rfpll_vcocal_counter_dual_edge_en = 0 for scan */
	rfpll_vcocounter_sel = 0;
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_COUNTER_DUAL_EDGE_EN,
	                                rfpll_vcocounter_sel);

	/* TCL r1137588: vcocal_accuracy depends on band
	 * 2G: 1.0, 5G (div3): 1.6, 6G div5: 1.6, 6G div4: 1.6
	 * Multiply by 10 for fixed-point
	 */
	if ((lo_freq > 2000) && (lo_freq <= 3000)) {
		vcocal_accuracy = 10;  /* 1.0 * 10 */
	} else if ((lo_freq > 3000) && (lo_freq <= VCO_FREQ_THRESHOLD_SCAN)) {
		vcocal_accuracy = 16;  /* 1.6 * 10 for div3 */
	} else if ((lo_freq > VCO_FREQ_THRESHOLD_SCAN) &&
		   (lo_freq <= VCO_FREQ_THRESHOLD_DIV5_DIV4)) {
		vcocal_accuracy = 16;  /* 1.6 * 10 for div5 */
	} else {
		vcocal_accuracy = 16;  /* 1.6 * 10 for div4 */
	}

	cal_xtal_freq = pll->xtal_fx; /* <0.8.24> */

	/* rfpll_XtalCount = vcocal_accuracy * cal_xtal_freq / (dual_edge_en + 1) */
	rfpll_XtalCount = (uint32)math_fp_mult_64(vcocal_accuracy,
	                                          cal_xtal_freq / 10, 0, NF24, NF8);
	vcocal_XtalCount_cap_cal = math_fp_ceil_64(rfpll_XtalCount, NF8);
	pll->vcocal_XtalCount_cap_cal_scan = vcocal_XtalCount_cap_cal;

	/* VCO settings - cvar and bias
	 * TCL 20735_pll_config_11be_scan: rfpll_vco_cvar_bias0p6 = 0 (scan proc default)
	 * TCL 20735_pll_config_11be_scan: rfpll_vco_Kvco_en = 0 (estimated Kvco, no HW cal)
	 */
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCO_CVAR_BIAS0P6, 0);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, VCO_CVAR_BIAS0P2, 6);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCO_KVCO_EN, 0);

	/* TCL r1137588: VCO frequency-dependent parameters with refined bands
	 * Slope = round((slope_const / vcocal_accuracy) * 32)
	 */
	rfpll_vco_cvar_dec = CVAR_SCAN;

	/* TCL 20735_pll_config_11be_scan: freqrange_cap from step table (no rev_id branching).
	 * InitCap and Slope are also set here; freqrange_cap is independent of rev_id in scan proc.
	 */
	if ((vco_freq_fx >> NF18) < 7400) {
		rfpll_vcocal_InitCap_dec = 2048;
		/* slope_const = 3.53125, Slope = round(3.53125 / (vcocal_accuracy/10) * 32) */
		rfpll_vcocal_Slope_dec = (3531 * 32 * 10 / vcocal_accuracy + 500) / 1000;
		rfpll_vco_freqrange_cap = 31;
	} else if ((vco_freq_fx >> NF18) < 7600) {
		rfpll_vcocal_InitCap_dec = 2048;
		/* slope_const = 3.1875 */
		rfpll_vcocal_Slope_dec = (3188 * 32 * 10 / vcocal_accuracy + 500) / 1000;
		rfpll_vco_freqrange_cap = 23;
	} else if ((vco_freq_fx >> NF18) < 7900) {
		rfpll_vcocal_InitCap_dec = 2048;
		/* slope_const = 2.84375 */
		rfpll_vcocal_Slope_dec = (2844 * 32 * 10 / vcocal_accuracy + 500) / 1000;
		rfpll_vco_freqrange_cap = 23;
	} else if ((vco_freq_fx >> NF18) < 8000) {
		rfpll_vcocal_InitCap_dec = 2048;
		/* slope_const = 2.53125 */
		rfpll_vcocal_Slope_dec = (2531 * 32 * 10 / vcocal_accuracy + 500) / 1000;
		rfpll_vco_freqrange_cap = 14;
	} else if ((vco_freq_fx >> NF18) < 8100) {
		rfpll_vcocal_InitCap_dec = 1792;
		/* slope_const = 2.3125 */
		rfpll_vcocal_Slope_dec = (2313 * 32 * 10 / vcocal_accuracy + 500) / 1000;
		rfpll_vco_freqrange_cap = 10;
	} else if ((vco_freq_fx >> NF18) < 8500) {
		rfpll_vcocal_InitCap_dec = 1792;
		/* slope_const = 2.1875 */
		rfpll_vcocal_Slope_dec = (2188 * 32 * 10 / vcocal_accuracy + 500) / 1000;
		rfpll_vco_freqrange_cap = 0;
	} else if ((vco_freq_fx >> NF18) < 8800) {
		rfpll_vcocal_InitCap_dec = 1024;
		/* slope_const = 1.9375 */
		rfpll_vcocal_Slope_dec = (1938 * 32 * 10 / vcocal_accuracy + 500) / 1000;
		rfpll_vco_freqrange_cap = 0;
	} else if ((vco_freq_fx >> NF18) < 9000) {
		rfpll_vcocal_InitCap_dec = 512;
		/* slope_const = 1.78125 */
		rfpll_vcocal_Slope_dec = (1781 * 32 * 10 / vcocal_accuracy + 500) / 1000;
		rfpll_vco_freqrange_cap = 0;
	} else if ((vco_freq_fx >> NF18) < 9400) {
		rfpll_vcocal_InitCap_dec = 256;
		/* slope_const = 1.6875 */
		rfpll_vcocal_Slope_dec = (1688 * 32 * 10 / vcocal_accuracy + 500) / 1000;
		rfpll_vco_freqrange_cap = 0;
	} else {
		rfpll_vcocal_InitCap_dec = 0;
		/* slope_const = 1.59375 */
		rfpll_vcocal_Slope_dec = (1594 * 32 * 10 / vcocal_accuracy + 500) / 1000;
		rfpll_vco_freqrange_cap = 0;
	}

	/* TCL r1137588: TargetCount calculation */
	temp_32 = vcocal_accuracy;
	rfpll_vcocal_TargetCount = (uint32)math_fp_mult_64(temp_32, vco_freq_fx / 10, 0, NF18, 0);
	rfpll_vcocal_TargetCount_dec_L = rfpll_vcocal_TargetCount & 0xFFFF;
	rfpll_vcocal_TargetCount_dec_H = (rfpll_vcocal_TargetCount >> 16) & 0xF;

	/* TCL r1137588: ctail calculation with new constants
	 * rfpll_vco_ctail_top = round((2*VCO_frequency)^-2 * 12.6893e9) - 45.395100
	 * ctail_const1 = sqrt(0.25 * 12.6893e9) = 56323.1
	 * ctail_const2 = 45.395100
	 * Limit changed from 15 to 63
	 */
	nf = math_fp_div_64(CTAIL_CONST1_11BE_FX, vco_freq_fx, NF16, NF18, &temp_32);
	temp_32 = math_fp_round_32(temp_32, (nf - NF26));
	temp_32 = (uint32)math_fp_mult_64(temp_32, temp_32, NF26, NF26, NF26);
	if (temp_32 > CTAIL_CONST2_11BE_FX) {
		temp_32 = math_fp_round_32(temp_32 - CTAIL_CONST2_11BE_FX, NF26);
	} else {
		temp_32 = 0;
	}
	rfpll_ctail_ideal = (uint16)(LIMIT((int32)temp_32, 0, 63));

	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCO_CTAIL, rfpll_ctail_ideal);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCO_FREQRANGE_CAP, rfpll_vco_freqrange_cap);

	WRITE_RADIO_PLLREG_20735(pi, PLL_VCOCAL_OVR1, pll_num, 0xFF);

	/* TCL r1137588: VCO cal constants - updated values */
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_MSBMAX, 127);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_MSBSEL, 2);      /* was 3 */
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_MSBBACKOFF, 0);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_MAXITERATION, 0); /* was 0 */
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_OVERLAP, 0);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_CALCAPRBMODE, 3);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_TESTVCOCNT, 0);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_FORCE_CAPS_OVR, 0);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_FORCE_CAPS_OVRVAL, 0);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_FORCE_VCTRL_OVR, 0);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_FORCE_VCTRL_OVRVAL, 0);
	/* TCL r1137588: VCO_CAL_cap_bits = 12, RoundLSB = 12 - 12 = 0 */
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_ROUNDLSB, 0);

	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_INITCAP, rfpll_vcocal_InitCap_dec);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCOCAL_SLOPE, rfpll_vcocal_Slope_dec);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_VCO_KVCO, rfpll_vco_cvar_dec);

	/* ------------------ CP settings ------------------ */
	/* TCL r1137588: cp_out_vcm = 0.55, rfpll_cp_vout = (0.55 - 0.325)/0.025 = 9 */
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_CP_VOUT, 9);

	/* TCL r1137588: Toff = 0.75 ns, i_cp = 0.24 mA
	 * rfpll_cp_iout_bias = 1, rfpll_cp_ioff_bias = 1
	 * rfpll_cp_kpd_scale = round(i_cp * 1000 / 8) = round(240 / 8) = 30
	 * i_off = Toff * PFD_ref_freq * i_cp (in uA)
	 * rfpll_cp_ioff = round(i_off / 4)
	 */
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_CP_IOUT_BIAS, 1);
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_CP_IOFF_BIAS, 1);

	/* cp_kpd_scale = i_cp * 1000 / 8, limited to 31 (TCL r1122359) */
	rfpll_cp_kpd_scale_ideal = (i_cp * 1000 / 8 + 500) / 1000;
	rfpll_cp_kpd_scale_ideal = (uint16)(LIMIT((int32)rfpll_cp_kpd_scale_ideal, 0, 31));
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_CP_KPD_SCALE, rfpll_cp_kpd_scale_ideal);

	/* i_off = Toff * PFD_ref_freq * i_cp
	 * For doubler=1: PFD = 160 MHz, i_off = 0.75 * 160 * 0.24 = 28.8 uA
	 * rfpll_cp_ioff = i_off / 4 = 7
	 */
	if (pll->use_doubler_scan == 3) {
		temp_32 = 320;  /* PFD = 80 * 4 = 320 MHz for quadrupler */
	} else if (pll->use_doubler_scan == 1 || pll->use_doubler_scan == 2) {
		temp_32 = 160;  /* PFD = 80 * 2 = 160 MHz for doubler */
	} else {
		temp_32 = 80;   /* PFD = 80 MHz */
	}
	i_off = (TOFF_SCAN * temp_32 * i_cp) / 1000000;  /* i_off in uA */
	rfpll_cp_ioff_ideal = (i_off + 2) / 4;
	rfpll_cp_ioff_ideal = (uint16)(LIMIT((int32)rfpll_cp_ioff_ideal, 0, 255));
	PLL_CONFIG_20735_11BN_VAL_ENTRY(pll, RFPLL_CP_IOFF, rfpll_cp_ioff_ideal);

	/* ------------------ Estimate Kvco ------------------ */
	/* TCL r1137588: Kvco = 2 * pi^2 * VCO_freq^3 * 82.16 * f(cvar, vctrl, Vctoff) * 1e-12
	 * rev_id>=10 polynomial uses (cvar-1)/2 coefficient scaling.
	 * cvar=6 (CVAR_SCAN), vctrl=0.4, vco_cvar_bias0p6=0 (Vctoff=-0.088): f = 0.051908
	 * Simplified: Kvco = (VCO_freq * ESTIMATED_KVCO_CONST_0_0004388_FX)^3
	 */
	estimated_Kvco_const = ESTIMATED_KVCO_CONST_0_0004388_FX;
	temp_32   = (uint32)math_fp_mult_64(estimated_Kvco_const, vco_freq_fx, NF32, NF18, NF28);
	temp_32_1 = (uint32)math_fp_mult_64(temp_32, temp_32, NF28, NF28, NF26);
	pll->estimated_Kvco_scan = (uint32)math_fp_mult_64(temp_32, temp_32_1, NF28, NF26, NF24);

	/* ------------------ VCO cal clock control (TCL r1122359) ------------------ */
	/* Enable VCO cal clock before calibration */
	MOD_RADIO_PLLREG_20735(pi, XTAL9, 0, xtal_clkvcocal_pu, 1);

	/* Write computed values to PLL registers (except TargetCount) */
	phy_ac_radio20735_write_pll_config(pi, pll, pll_num);

	/* TCL r1137588: TargetCount is written during cal sequence, not here
	 * Store values for later use during VCO cal trigger
	 */
	pll->reg_field_val[IDX_20735_11BN_RFPLL_VCOCAL_TARGETCOUNT_LOW] =
		rfpll_vcocal_TargetCount_dec_L;
	pll->reg_field_val[IDX_20735_11BN_RFPLL_VCOCAL_TARGETCOUNT_HIGH] =
		rfpll_vcocal_TargetCount_dec_H;

#if DBG_PLL != 0
	print_pll_config_20735(pi, pll, pll_num, pll->xtal_fx, lo_freq, (uint32)LOOP_BW_SCAN,
	                       vco_freq_fx, 0);
#endif /* DBG_PLL */
}

#if DBG_PLL != 0
static void
print_pll_config_20735(phy_info_t *pi, pll_config_20735_tbl_t *pll, uint8 pll_num,
                       uint32 xtal_freq, uint32 lo_freq, uint32 loop_bw, uint32 vco_freq_fx,
                       uint32 kvco_fx)
{
	PHY_INFORM(("------------------------------------------------------------\n"));
	PHY_INFORM(("F_xtal = %d MHz (0.8.24 format)\n", xtal_freq));
	PHY_INFORM(("F_LO = %d MHz\n", lo_freq));
	PHY_INFORM(("F_vco = %u MHz (0.14.18 format)\n", vco_freq_fx));
	PHY_INFORM(("BW = %d kHz\n", loop_bw));
	PHY_INFORM(("------------------------------------------------------------\n"));

	PHY_INFORM(("RFPLL_PFD_EN = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
		pll_num, RFPLL_PFD_EN)));
	PHY_INFORM(("OVR_RFPLL_FRCT_PU = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
		pll_num, OVR_RFPLL_FRCT_PU)));
	PHY_INFORM(("RFPLL_FRCT_PU = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
		pll_num, RFPLL_FRCT_PU)));
	PHY_INFORM(("OVR_RFPLL_FRCT_WILD_BASE = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
		pll_num, OVR_RFPLL_FRCT_WILD_BASE)));
	PHY_INFORM(("RFPLL_FRCT_WILD_BASE_HIGH = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
		pll_num, RFPLL_FRCT_WILD_BASE_HIGH)));
	PHY_INFORM(("RFPLL_FRCT_WILD_BASE_LOW = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
		pll_num, RFPLL_FRCT_WILD_BASE_LOW)));
	PHY_INFORM(("RFPLL_LF_EXTVCBIN = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
		pll_num, RFPLL_LF_EXTVCBIN)));
	PHY_INFORM(("RFPLL_VCO_CTAIL = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
		pll_num, RFPLL_VCO_CTAIL)));
	PHY_INFORM(("RFPLL_VCOCAL_DELAYEND = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
		pll_num, RFPLL_VCOCAL_DELAYEND)));
	PHY_INFORM(("RFPLL_VCOCAL_DELAYSTARTCOLD = %u\n", READ_PLL_CONFIG_20735_11BN(pi,
		pll, pll_num, RFPLL_VCOCAL_DELAYSTARTCOLD)));
	PHY_INFORM(("RFPLL_VCOCAL_DELAYSTARTWARM = %u\n", READ_PLL_CONFIG_20735_11BN(pi,
		pll, pll_num, RFPLL_VCOCAL_DELAYSTARTWARM)));
	PHY_INFORM(("RFPLL_VCOCAL_MSBMAX = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
		pll_num, RFPLL_VCOCAL_MSBMAX)));
	PHY_INFORM(("RFPLL_VCOCAL_MSBSEL = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
		pll_num, RFPLL_VCOCAL_MSBSEL)));
	PHY_INFORM(("RFPLL_VCOCAL_MSBBACKOFF = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
		pll_num, RFPLL_VCOCAL_MSBBACKOFF)));
	PHY_INFORM(("RFPLL_VCOCAL_MAXITERATION = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
		pll_num, RFPLL_VCOCAL_MAXITERATION)));
	PHY_INFORM(("RFPLL_VCOCAL_OVERLAP = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
		pll_num, RFPLL_VCOCAL_OVERLAP)));
	PHY_INFORM(("RFPLL_VCOCAL_INITCAP = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
		pll_num, RFPLL_VCOCAL_INITCAP)));
	PHY_INFORM(("RFPLL_VCOCAL_PAUSECNT = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
		pll_num, RFPLL_VCOCAL_PAUSECNT)));
	PHY_INFORM(("RFPLL_VCOCAL_ROUNDLSB = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
		pll_num, RFPLL_VCOCAL_ROUNDLSB)));
	PHY_INFORM(("RFPLL_VCOCAL_TARGETCOUNT_LOW = %u\n", READ_PLL_CONFIG_20735_11BN(pi,
		pll, pll_num, RFPLL_VCOCAL_TARGETCOUNT_LOW)));
	PHY_INFORM(("RFPLL_VCOCAL_TARGETCOUNT_HIGH = %u\n", READ_PLL_CONFIG_20735_11BN(pi,
		pll, pll_num, RFPLL_VCOCAL_TARGETCOUNT_HIGH)));
	PHY_INFORM(("RFPLL_VCOCAL_SLOPE = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
		pll_num, RFPLL_VCOCAL_SLOPE)));
	PHY_INFORM(("RFPLL_VCOCAL_CALCAPRBMODE = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
		pll_num, RFPLL_VCOCAL_CALCAPRBMODE)));
	PHY_INFORM(("RFPLL_VCOCAL_TESTVCOCNT = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
		pll_num, RFPLL_VCOCAL_TESTVCOCNT)));
	PHY_INFORM(("RFPLL_VCOCAL_FORCE_CAPS_OVR = %u\n", READ_PLL_CONFIG_20735_11BN(pi,
		pll, pll_num, RFPLL_VCOCAL_FORCE_CAPS_OVR)));
	PHY_INFORM(("RFPLL_VCOCAL_FORCE_CAPS_OVRVAL = %u\n", READ_PLL_CONFIG_20735_11BN(pi,
		pll, pll_num, RFPLL_VCOCAL_FORCE_CAPS_OVRVAL)));
	PHY_INFORM(("RFPLL_VCOCAL_FORCE_VCTRL_OVR = %u\n", READ_PLL_CONFIG_20735_11BN(pi,
		pll, pll_num, RFPLL_VCOCAL_FORCE_VCTRL_OVR)));
	PHY_INFORM(("RFPLL_VCOCAL_FORCE_VCTRL_OVRVAL = %u\n", READ_PLL_CONFIG_20735_11BN(
		pi, pll, pll_num, RFPLL_VCOCAL_FORCE_VCTRL_OVRVAL)));
	//PHY_INFORM(("RFPLL_VCO_CVAR = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
	//	pll_num, RFPLL_VCO_CVAR)));
	PHY_INFORM(("RFPLL_CP_VOUT = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
		pll_num, RFPLL_CP_VOUT)));
	PHY_INFORM(("RFPLL_CP_IOFF = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
		pll_num, RFPLL_CP_IOFF)));
	PHY_INFORM(("RFPLL_CP_KPD_SCALE = %u\n", READ_PLL_CONFIG_20735_11BN(pi, pll,
		pll_num, RFPLL_CP_KPD_SCALE)));
}
#endif /* DBG_PLL */
