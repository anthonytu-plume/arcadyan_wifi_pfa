
/*
 * ACPHY 20718 Radio PLL configuration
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
#include <wlc_radioreg_20718.h>
#include <phy_ac_pllconfig_20718.h>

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

/* rfpll_vco_ctail_top = round((2*$VCO_frequency)^-2*11.2205e9) - 29.06667
 * rfpll_vco_ctail_top = (sqrt(0.25*11.2205e9)/$VCO_frequency)^2 - 29.06667
 * rfpll_vco_ctail_top = (ctail_const1_be/$VCO_frequency)^2 - ctail_const2_be
 *   with ctail_const1 = 52963.4308,  ctail_const2 = 29.06667;
 */
#define CTAIL_CONST1_BE_FX 0xcee36e48  /* 52963.4308 (0.16.16) */
#define CTAIL_CONST2_BE_FX 0x76aab367  /* 29.06667 (0.6.26) */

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

/* PLL loop bw in kHz */
#define LOOP_BW     1450
#define USE_DOUBLER 3
#define LOOP_BW_SCAN      900
#define USE_DOUBLER_SCAN  1
#define DS_SELECT   0 /* DS_SELECT: 0->MASH; 1->SSMF; */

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
#define READ_PLL_CONFIG_20718_11BE(pi, pll_struct, pll_num, offset) \
	((phy_utils_read_radioreg(pi, \
		(pll_num ? pll_struct->pll1_reg_addr[IDX_20718_11BE_##offset] : \
			   pll_struct->pll0_reg_addr[IDX_20718_11BE_##offset])) & \
	pll_struct->reg_field_mask[IDX_20718_11BE_##offset]) >> \
	pll_struct->reg_field_shift[IDX_20718_11BE_##offset])
#endif /* DBG_PLL */

#define PLL_CONFIG_20718_11BE_VAL_ENTRY(pll_struct, offset, val) \
	pll_struct->reg_field_val[IDX_20718_11BE_##offset] = val

#define PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll_struct, offset, reg, fld) \
	pll_struct->pll0_reg_addr[IDX_20718_11BE_##offset] = RADIO_PLLREG_20718(pi, reg, 0); \
	pll_struct->pll1_reg_addr[IDX_20718_11BE_##offset] = RADIO_PLLREG_20718(pi, reg, 1); \
	pll_struct->reg_field_mask[IDX_20718_11BE_##offset] = \
			RF_##20718##_##reg##_##fld##_MASK(pi->pubpi->radiorev); \
	pll_struct->reg_field_shift[IDX_20718_11BE_##offset] = \
			RF_##20718##_##reg##_##fld##_SHIFT(pi->pubpi->radiorev);

typedef enum {
	IDX_20718_11BE_OVR_RFPLL_FRCT_PU,
	IDX_20718_11BE_RFPLL_FRCT_PU,
	IDX_20718_11BE_OVR_RFPLL_FRCT_WILD_BASE,
	IDX_20718_11BE_RFPLL_FRCT_WILD_BASE_HIGH,
	IDX_20718_11BE_RFPLL_FRCT_WILD_BASE_LOW,
	IDX_20718_11BE_RFPLL_LF_EXTVCBIN,
	IDX_20718_11BE_RFPLL_VCO_CTAIL_TOP,
	IDX_20718_11BE_RFPLL_VCOCAL_DELAYEND,
	IDX_20718_11BE_RFPLL_VCOCAL_DELAYSTARTCOLD,
	IDX_20718_11BE_RFPLL_VCOCAL_DELAYSTARTWARM,
	IDX_20718_11BE_RFPLL_VCOCAL_MSBMAX,
	IDX_20718_11BE_RFPLL_VCOCAL_MSBSEL,
	IDX_20718_11BE_RFPLL_VCOCAL_MSBBACKOFF,
	IDX_20718_11BE_RFPLL_VCOCAL_MAXITERATION,
	IDX_20718_11BE_RFPLL_VCOCAL_OVERLAP,
	IDX_20718_11BE_RFPLL_VCOCAL_INITCAP,
	IDX_20718_11BE_RFPLL_VCOCAL_PAUSECNT,
	IDX_20718_11BE_RFPLL_VCOCAL_ROUNDLSB,
	IDX_20718_11BE_RFPLL_VCOCAL_TARGETCOUNT_LOW,
	IDX_20718_11BE_RFPLL_VCOCAL_TARGETCOUNT_HIGH,
	IDX_20718_11BE_RFPLL_VCOCAL_SLOPE,
	IDX_20718_11BE_RFPLL_VCOCAL_CALCAPRBMODE,
	IDX_20718_11BE_RFPLL_VCOCAL_TESTVCOCNT,
	IDX_20718_11BE_RFPLL_VCOCAL_FORCE_CAPS_OVR,
	IDX_20718_11BE_RFPLL_VCOCAL_FORCE_CAPS_OVRVAL,
	IDX_20718_11BE_RFPLL_VCOCAL_FORCE_VCTRL_OVR,
	IDX_20718_11BE_RFPLL_VCOCAL_FORCE_VCTRL_OVRVAL,
	IDX_20718_11BE_RFPLL_VCO_CORE1_EN,
	IDX_20718_11BE_RFPLL_VCO_CVAR,
	IDX_20718_11BE_RFPLL_CP_VOUT,
	IDX_20718_11BE_RFPLL_CP_IOFF,
	IDX_20718_11BE_RFPLL_CP_KPD_SCALE,
	PLL_CONFIG_20718_11BE_ARRAY_SIZE
} pll_config_20718_offset_11be_t;

static void phy_ac_radio20718_write_pll_config(phy_info_t *pi, pll_config_20718_tbl_t *pll,
		uint8 pll_num);
static void BCMATTACHFN(phy_ac_radio20718_pll_config_const_calc)(phy_info_t *pi,
		pll_config_20718_tbl_t *pll);

#if DBG_PLL != 0
static void print_pll_config_20718(phy_info_t *pi, pll_config_20718_tbl_t *pll, uint8 pll_num,
		uint32 xtal_freq, uint32 lo_freq, uint32 loop_bw, uint32 vco_freq_fx,
		uint32 kvco_fx);
#endif /* DBG_PLL */

void
BCMATTACHFN(phy_ac_radio20718_populate_pll_config_mfree)(phy_info_t *pi,
		pll_config_20718_tbl_t *pll)
{
	uint8 array_size = PLL_CONFIG_20718_11BE_ARRAY_SIZE;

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

	phy_mfree(pi, pll, sizeof(pll_config_20718_tbl_t));
}

pll_config_20718_tbl_t *
BCMATTACHFN(phy_ac_radio20718_populate_pll_config_11be_tbl)(phy_info_t *pi)
{
	pll_config_20718_tbl_t *pll;

	if ((pll = phy_malloc(pi, sizeof(pll_config_20718_tbl_t))) == NULL) {
		PHY_ERROR(("%s: phy_malloc pll_conf failed\n", __FUNCTION__));
		goto fail;
	}

	if ((pll->pll0_reg_addr =
		phy_malloc(pi, (sizeof(uint16) * PLL_CONFIG_20718_11BE_ARRAY_SIZE))) == NULL) {
		PHY_ERROR(("%s: phy_malloc pll0_reg_addr failed\n", __FUNCTION__));
		goto fail;
	}

	if ((pll->pll1_reg_addr =
		phy_malloc(pi, (sizeof(uint16) * PLL_CONFIG_20718_11BE_ARRAY_SIZE))) == NULL) {
		PHY_ERROR(("%s: phy_malloc pll1_reg_addr failed\n", __FUNCTION__));
		goto fail;
	}

	if ((pll->reg_field_mask =
		phy_malloc(pi, (sizeof(uint16) * PLL_CONFIG_20718_11BE_ARRAY_SIZE))) == NULL) {
		PHY_ERROR(("%s: phy_malloc reg_field_mask failed\n", __FUNCTION__));
		goto fail;
	}

	if ((pll->reg_field_shift =
		phy_malloc(pi, (sizeof(uint8) * PLL_CONFIG_20718_11BE_ARRAY_SIZE))) == NULL) {
		PHY_ERROR(("%s: phy_malloc reg_field_shift failed\n", __FUNCTION__));
		goto fail;
	}

	if ((pll->reg_field_val =
		phy_malloc(pi, (sizeof(uint16) * PLL_CONFIG_20718_11BE_ARRAY_SIZE))) == NULL) {
		PHY_ERROR(("%s: phy_malloc reg_field_val failed\n", __FUNCTION__));
		goto fail;
	}

	/* Register addresses */
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, OVR_RFPLL_FRCT_PU, PLL_OVR1,
	                                     ovr_rfpll_frct_pu);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_FRCT_PU, PLL_FRCT1, rfpll_frct_pu);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, OVR_RFPLL_FRCT_WILD_BASE, PLL_OVR1,
	                                     ovr_rfpll_frct_wild_base);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_FRCT_WILD_BASE_HIGH, PLL_FRCT2,
	                                     rfpll_frct_wild_base_high);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_FRCT_WILD_BASE_LOW, PLL_FRCT3,
	                                     rfpll_frct_wild_base_low);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_LF_EXTVCBIN, PLL_LF1,
	                                     rfpll_lf_extvcbin);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_VCO_CTAIL_TOP, PLL_VCO6,
	                                     rfpll_vco_ctail_top);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_DELAYEND, PLL_VCOCAL18,
	                                     rfpll_vcocal_DelayEnd);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_DELAYSTARTCOLD, PLL_VCOCAL3,
	                                     rfpll_vcocal_DelayStartCold);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_DELAYSTARTWARM, PLL_VCOCAL4,
	                                     rfpll_vcocal_DelayStartWarm);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_MSBMAX, PLL_VCOCAL28,
	                                     rfpll_vcocal_MsbMax);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_MSBSEL, PLL_VCOCAL12,
	                                     rfpll_vcocal_MsbSel);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_MSBBACKOFF, PLL_VCOCAL14,
	                                     rfpll_vcocal_MsbBackoff);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_MAXITERATION, PLL_VCOCAL13,
	                                     rfpll_vcocal_Maxiteration);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_OVERLAP, PLL_VCOCAL11,
	                                     rfpll_vcocal_Overlap);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_INITCAP, PLL_VCOCAL12,
	                                     rfpll_vcocal_InitCap);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_PAUSECNT, PLL_VCOCAL19,
	                                     rfpll_vcocal_PauseCnt);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_ROUNDLSB, PLL_VCOCAL1,
	                                     rfpll_vcocal_RoundLSB);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_TARGETCOUNT_LOW, PLL_VCOCAL6,
	                                     rfpll_vcocal_TargetCount_low);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_TARGETCOUNT_HIGH, PLL_VCOCAL5,
	                                     rfpll_vcocal_TargetCount_high);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_SLOPE, PLL_VCOCAL14,
	                                     rfpll_vcocal_Slope);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_CALCAPRBMODE, PLL_VCOCAL3,
	                                     rfpll_vcocal_CalCapRBMode);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_TESTVCOCNT, PLL_VCOCAL1,
	                                     rfpll_vcocal_testVcoCnt);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_FORCE_CAPS_OVR, PLL_VCOCAL2,
	                                     rfpll_vcocal_force_caps_ovr);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_FORCE_CAPS_OVRVAL, PLL_VCOCAL2,
	                                     rfpll_vcocal_force_caps_ovrVal);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_FORCE_VCTRL_OVR, PLL_VCOCAL1,
	                                     rfpll_vcocal_force_vctrl_ovr);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_VCOCAL_FORCE_VCTRL_OVRVAL, PLL_VCOCAL1,
	                                     rfpll_vcocal_force_vctrl_ovrVal);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_VCO_CORE1_EN, PLL_VCO7,
	                                     rfpll_vco_core1_en);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_VCO_CVAR, PLL_VCO2, rfpll_vco_cvar);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_CP_VOUT, PLL_CP2, rfpll_cp_vout);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_CP_IOFF, PLL_CP4, rfpll_cp_ioff);
	PLL_CONFIG_20718_11BE_REG_INFO_ENTRY(pi, pll, RFPLL_CP_KPD_SCALE, PLL_CP4,
	                                     rfpll_cp_kpd_scale);

	/* Add frequency independent data */
	phy_ac_radio20718_pll_config_const_calc(pi, pll);

	return pll;

fail:
	phy_ac_radio20718_populate_pll_config_mfree(pi, pll);

	return NULL;
}

static void
phy_ac_radio20718_write_pll_config(phy_info_t *pi, pll_config_20718_tbl_t *pll, uint8 pll_num)
{
	uint16 *reg_val;
	uint16 *pll0_reg_addr;
	uint16 *pll1_reg_addr;
	uint16 *reg_mask;
	uint8 *reg_shift;
	uint8 i;
	uint8 array_size = PLL_CONFIG_20718_11BE_ARRAY_SIZE;

	reg_val = pll->reg_field_val;
	pll0_reg_addr = pll->pll0_reg_addr;
	pll1_reg_addr = pll->pll1_reg_addr;
	reg_mask = pll->reg_field_mask;
	reg_shift = pll->reg_field_shift;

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
BCMATTACHFN(phy_ac_radio20718_pll_config_const_calc)(phy_info_t *pi, pll_config_20718_tbl_t *pll)
{
	/* 20718_procs.tcl r974695: 20718_pll_config */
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
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_DELAYEND,
		(uint16)math_fp_round_64(temp_64, NF16));

	/* <0.8.24> * <0.16.16> -> <0.16.16> */
	temp_64 = math_fp_mult_64(xtal_fx, RFPLL_VCOCAL_DELAYSTARTCOLD_FX, NF24,
	                          NF16, NF16);
	/* round(0.16.16, 16) -> <0.32.0> */
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_DELAYSTARTCOLD,
	                                (uint16)math_fp_round_64(temp_64, NF16));

	/* <0.8.24> * <0.16.16> -> <0.16.16> */
	temp_64 = math_fp_mult_64(xtal_fx, RFPLL_VCOCAL_DELAYSTARTWARM_FX, NF24,
	                          NF16, NF16);
	/* round(0.16.16, 16) -> <0.32.0> */
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_DELAYSTARTWARM,
	                                (uint16)math_fp_round_64(temp_64, NF16));

	/* <0.8.24> * <0.16.16> -> <0.16.16> */
	temp_64 = math_fp_mult_64(xtal_fx, RFPLL_VCOCAL_PAUSECNT_FX, NF24, NF16, NF16);
	/* round(0.16.16, 16) -> <0.32.0> */
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_PAUSECNT,
	                                (uint16)math_fp_round_64(temp_64, NF16));

	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, OVR_RFPLL_FRCT_PU, 1);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_FRCT_PU, 1);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, OVR_RFPLL_FRCT_WILD_BASE, 1);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_ROUNDLSB, 1);
	MOD_RADIO_PLLREG_20718(pi, PLL0_ONLY_VCO, 0, rfpll_vco_Vreg_vout_sel, 13);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_MSBMAX, 127);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_MSBSEL, 3);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_MSBBACKOFF, 0);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_MAXITERATION, 14);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_OVERLAP, 0);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_CALCAPRBMODE, 3);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_TESTVCOCNT, 0);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_FORCE_CAPS_OVR, 0);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_FORCE_CAPS_OVRVAL, 0);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_FORCE_VCTRL_OVR, 0);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_FORCE_VCTRL_OVRVAL, 0);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCO_CORE1_EN, 1);
	MOD_RADIO_PLLREG_20718(pi, PLL0_ONLY_CP, 0, rfpll_cp_iout_bias, 1);
	MOD_RADIO_PLLREG_20718(pi, PLL0_ONLY_CP, 0, rfpll_cp_ioff_bias, 1);
}

void
wlc_phy_radio20718_pll_tune_11be(phy_info_t *pi, pll_config_20718_tbl_t *pll,
		uint32 lo_freq, uint8 pll_num, uint8 LO_div)
{
	/* 20718_procs.tcl r1001771: 20718_pll_config_11be */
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

	/* ------------------ REF & PFD ------------------ */
	/* <0.8.24> * <0.4.0> --> pfd_ref_freq_fx <0.9.23> */
	MOD_RADIO_PLLREG_20718(pi, PLL_OVR2, 0, ovr_RefDoubler_pu, 1);
	if (pll->use_doubler == 1) {
		pfd_ref_freq_fx = (pll->xtal_fx >> 1) << 1;
		rfpll_pfd_en  = 1;
		rfpll_pfd_scan_en = 1;
		MOD_RADIO_PLLREG_20718(pi, PLL_REFDOUBLER1, 0, RefDoubler_pu, 1);
	} else if (pll->use_doubler == 2) {
		pfd_ref_freq_fx = (pll->xtal_fx >> 1) << 1;
		rfpll_pfd_en  = 3;
		rfpll_pfd_scan_en = 3;
		MOD_RADIO_PLLREG_20718(pi, PLL_REFDOUBLER1, 0, RefDoubler_pu, 0);
	} else if (pll->use_doubler == 3) {
		pfd_ref_freq_fx = (pll->xtal_fx >> 1) << 2;
		rfpll_pfd_en  = 3;
		rfpll_pfd_scan_en = 1;
		MOD_RADIO_PLLREG_20718(pi, PLL_REFDOUBLER1, 0, RefDoubler_pu, 1);
	} else {
		pfd_ref_freq_fx = (pll->xtal_fx >> 1);
		rfpll_pfd_en  = 1;
		rfpll_pfd_scan_en = 1; //just to avoid initialization problem
		MOD_RADIO_PLLREG_20718(pi, PLL_REFDOUBLER1, 0, RefDoubler_pu, 0);
	}
	MOD_RADIO_PLLREG_20718(pi, PLL_CFG1, pll_num, rfpll_pfd_en, rfpll_pfd_en);
	MOD_RADIO_PLLREG_20718(pi, PLL_CFG1, 1-pll_num, rfpll_pfd_en, rfpll_pfd_scan_en);

	/* Refdoubler delay calibration */
	MOD_RADIO_PLLREG_20718(pi, PLL_REFDOUBLER6, 0, RefDoubler_clkdiv, 96);
	MOD_RADIO_PLLREG_20718(pi, PLL_REFDOUBLER5, 0, RefDoubler_cal_pu, 1);
	MOD_RADIO_PLLREG_20718(pi, PLL_REFDOUBLER5, 0, RefDoubler_cal_init, 1);
	MOD_RADIO_PLLREG_20718(pi, PLL_REFDOUBLER5, 0, RefDoubler_cal_init, 0);
	MOD_RADIO_PLLREG_20718(pi, PLL_REFDOUBLER5, 0, RefDoubler_cal_mask, 0);

	/* ------------------ LO settings & LO Division ------------------ */
	/* VCO Frequency: 7431 < f < 9473 in (0.14.18) */
	/* In 2G: VCO = LO x 10/3 */
	/* In 5G: VCO = LO x (4/3 or 3/2) */
	/* In 6G: VCO = LO x (4/3 or 5/4) */
	/* <0.13.0> * <0.2.30> --> <0.14.18> */
	is_div4_channel = wlc_phy_radio20718_pll_div4(pi, lo_freq);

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
	 * are moved to phy_ac_radio20718_pll_config_const_calc.
	 */

	/* ------------------ Calc PLL Divider - Wildbase ------------------ */
	/* VCO Frequency dependent calculations */
	/* <0.14.18> / <0.9.23> --> <0.(32 - nf).nf> */
	nf = math_fp_div_64(vco_freq_fx, pfd_ref_freq_fx, NF18, NF23, &divide_ratio_fx);

	/* floor(<0.(32-nf).nf>, (nf-21)) -> 0.11.21 */
	divide_ratio_fx = math_fp_round_32(divide_ratio_fx, (nf - NF21));
	pll->Divide_Ratio = divide_ratio_fx; /* <0.11.21> */

	/* Fract-N (Sigma-Delta) register */
	wildbase_low_fx  = divide_ratio_fx         & 0xFFFF;
	wildbase_high_fx = (divide_ratio_fx >> 16) & 0xFFFF;
	/* XTAL independent settings of ovr_rfpll_frct_wild_base
	 * is moved to phy_ac_radio20718_pll_config_const_calc.
	 */
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_FRCT_WILD_BASE_HIGH, wildbase_high_fx);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_FRCT_WILD_BASE_LOW, wildbase_low_fx);

	/* ------------------ VCO & VCO cal settings ------------------ */

	// (0.3 - 0.2)/0.025 = 4, vctrl = 0.3
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_LF_EXTVCBIN, 4);
	pll->rfpll_lf_extvcbin_dec = 4;

	rfpll_vcocounter_sel = 1;

	if (lo_freq <= 3000) {
		vcocal_accuracy = 15; // multiplied by 10.
	} else if ((lo_freq > 3000) && (lo_freq <= 5905)) {
		vcocal_accuracy = (is_div4_channel) ? 15 : 16;
	} else if ((lo_freq > 5905) && (lo_freq <= 9000)) {
		vcocal_accuracy = (is_div4_channel) ? 15 : 16;
	}

	cal_xtal_freq = pll->xtal_fx; /* <0.8.24> */

	vcocal_accuracy *= 4; // vcocal_accuracy_m = 4
	// rfpll_XtalCount = (vcocal_accuracy/10)*(rfpll_vcocounter_sel + 1)*cal_xtal_freq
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

	if (vco_freq_fx < (7500 << NF18)) {
		rfpll_vcocal_InitCap_dec = 2048;
		rfpll_vcocal_Slope_dec   = (12*10*2/vcocal_accuracy + 1)/2; // round: (x*2+1)/2
		rfpll_vco_cvar_dec = 11;
	} else if (vco_freq_fx < (8000 << NF18)) {
		rfpll_vcocal_InitCap_dec = 1536;
		rfpll_vcocal_Slope_dec   = (11*10*2/vcocal_accuracy + 1)/2;
		rfpll_vco_cvar_dec = 11;
	} else if (vco_freq_fx < (8400 << NF18)) {
		rfpll_vcocal_InitCap_dec = 1024;
		rfpll_vcocal_Slope_dec   = (9*10*2/vcocal_accuracy + 1)/2;
		rfpll_vco_cvar_dec = 8;
	} else if (vco_freq_fx < (8800 << NF18)) {
		rfpll_vcocal_InitCap_dec = 512;
		rfpll_vcocal_Slope_dec   = (8*10*2/vcocal_accuracy + 1)/2;
		rfpll_vco_cvar_dec = 8;
	} else if (vco_freq_fx < (9200 << NF18)) {
		rfpll_vcocal_InitCap_dec = 256;
		rfpll_vcocal_Slope_dec   = (7*10*2/vcocal_accuracy + 1)/2;
		rfpll_vco_cvar_dec = 8;
	} else {
		rfpll_vcocal_InitCap_dec = 0;
		rfpll_vcocal_Slope_dec   = (7*10*2/vcocal_accuracy + 1)/2;
		rfpll_vco_cvar_dec = 8;
	}

	/* XTAL independent settings of rfpll_vcocal_DelayEnd, rfpll_vcocal_DelayStartCold,
	 * rfpll_vcocal_DelayStartWarm, rfpll_vcocal_PauseCnt,
	 * are moved to phy_ac_radio20718_pll_config_const_calc.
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
	nf = math_fp_div_64(CTAIL_CONST1_BE_FX, vco_freq_fx, NF16, NF18, &temp_32);
	temp_32 = math_fp_round_32(temp_32, (nf - NF26));
	temp_32 = (uint32)math_fp_mult_64(temp_32, temp_32, NF26, NF26, NF26);
	temp_32 = math_fp_round_32(temp_32 - CTAIL_CONST2_BE_FX, NF26);
	rfpll_ctail_top_ideal = (uint16)(LIMIT((int32)temp_32, 0, 15));

	/* XTAL independent settings of rfpll_vco_Vreg_vout_sel
	 * is moved to phy_ac_radio20718_pll_config_const_calc.
	 */
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCO_CTAIL_TOP, rfpll_ctail_top_ideal);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCO_CVAR, rfpll_vco_cvar_dec);

	WRITE_RADIO_PLLREG_20718(pi, PLL_VCOCAL_OVR1, pll_num, 0xFF);

	/* XTAL independent settings of rfpll_vcocal_MsbMax, rfpll_vcocal_MsbSel,
	 * rfpll_vcocal_MsbBackoff, rfpll_vcocal_Maxiteration, rfpll_vcocal_Overlap,
	 * rfpll_vcocal_CalCapRBMode, rfpll_vcocal_testVcoCnt, rfpll_vcocal_force_caps_ovrVal,
	 * rfpll_vcocal_force_caps_ovrVal, rfpll_vcocal_force_vctrl_ovr,
	 * rfpll_vcocal_force_vctrl_ovrVal, rfpll_vco_core1_en, rfpll_vco_cvar,
	 * are moved to phy_ac_radio20718_pll_config_const_calc.
	 */
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_INITCAP, rfpll_vcocal_InitCap_dec);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_TARGETCOUNT_LOW,
	                                rfpll_vcocal_TargetCount_dec_L);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_TARGETCOUNT_HIGH,
	                                rfpll_vcocal_TargetCount_dec_H);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_SLOPE, rfpll_vcocal_Slope_dec);

	/* ------------------ CP settings ------------------ */
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_CP_VOUT, 9); // (0.55-0.325)/0.025

	/* ------------------------------------------------------------------- */
	/* cp_kpd_scale_ideal = round(3*1000/((3+1)*8))
	 * cp_ioff_ideal = round(3*0.7/4*pfd_ref_freq_fx)
	 */
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_CP_KPD_SCALE, 94);
	temp_32 = (uint32)math_fp_mult_64(CONST_0_525_FX, pfd_ref_freq_fx, NF32, NF23, NF0);
	rfpll_cp_ioff_ideal = (uint16)(LIMIT((int32)temp_32, 0, 255));
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_CP_IOFF, rfpll_cp_ioff_ideal);

	/* ------------------ Estimate Kvco ------------------ */
	/* Kvco = (VCO_frequency * KVCO_CONST_1)**3 * (KVCO_CONST_2)
	 *      = (VCO_frequency * ESTIMATED_KVCO_CONST)**3
	 * where KVCO_CONST_2 depends on rfpll_vco_cvar_dec
	 * kvco in <0.8.24>
	 */
	if (rfpll_vco_cvar_dec == 8) {
		estimated_Kvco_const = ESTIMATED_KVCO_CONST_0_0004388_FX;
	} else {
		estimated_Kvco_const = ESTIMATED_KVCO_CONST_0_0005023_FX;
	}
	temp_32   = (uint32)math_fp_mult_64(estimated_Kvco_const, vco_freq_fx, NF32, NF18, NF28);
	temp_32_1 = (uint32)math_fp_mult_64(temp_32, temp_32, NF28, NF28, NF26);
	pll->estimated_Kvco   = (uint32)math_fp_mult_64(temp_32, temp_32_1, NF28, NF26, NF24);

	/* Write computed values to PLL registers */
	phy_ac_radio20718_write_pll_config(pi, pll, pll_num);

#if DBG_PLL != 0
	print_pll_config_20718(pi, pll, pll_num, pll->xtal_fx, lo_freq, (uint32)LOOP_BW,
	                       vco_freq_fx, 0);
#endif /* DBG_PLL */
}

/* Check if the channel is using div4 */
bool wlc_phy_radio20718_pll_div4(phy_info_t *pi, uint32 lo_freq)
{
	uint8 i;

	/* div4 channel list */
	const uint32 div4_channels[] = { 5710, 5815, 5865, 5955, 5965,
		5975, 5985, 5995, 6005, 6015, 6025, 6035, 6045, 6055, 6065,
		6075, 6085, 6095, 6105, 6115, 6125, 6135, 6145, 6155, 6165,
		6175, 6185, 6195, 6205, 6215, 6225, 6235, 6245, 6255, 6265,
		6275, 6285, 6295, 6305, 6315, 6325, 6335, 6345, 6355, 6365,
		6375, 6385, 6395, 6405, 6415, 6425, 6435, 6445, 6455, 6465,
		6475, 6485, 6495, 6505, 6515, 6525, 6535, 6545, 6555, 6565,
		6575, 6585, 6595, 6605, 6615, 6625, 6635, 6645, 6655, 6665,
		6675, 6685, 6695, 6705, 6715, 6725, 6735, 6745, 6755, 6765,
		6775, 6785, 6795, 6805, 6815, 6825, 6835, 6845, 6855, 6865,
		6875, 6885, 6895, 6905, 6915, 6925, 6935, 6945, 6955, 6965,
		6975, 6985, 6995, 7005, 7015, 7025, 7035, 7045, 7055, 7065,
		7075, 7085, 7095, 7105, 7115};

	for (i = 0; i < ARRAYSIZE(div4_channels); i++) {
		if (lo_freq == div4_channels[i]) {
			return TRUE;
		}
	}

	return FALSE;
}

void
wlc_phy_radio20718_pll_tune_11be_scan(phy_info_t *pi, pll_config_20718_tbl_t *pll,
		uint32 lo_freq, uint8 pll_num)
{
	/* 20718_procs.tcl r1001771: 20718_pll_config_11be */
	uint32 rfpll_vcocounter_sel;
	uint32 vcocal_accuracy = 15;
	uint64 rfpll_XtalCount;
	uint32 vcocal_XtalCount_cap_cal;
	uint32 cal_xtal_freq;
	uint32 pfd_ref_freq_fx;
	uint8  nf;
	uint32 vco_freq_fx;
	uint32 divide_ratio_fx;
	uint16 wildbase_low_fx;
	uint16 wildbase_high_fx;
	//uint16 rfpll_pfd_en;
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

	/* ------------------ REF & PFD ------------------ */
	/* <0.8.24> * <0.4.0> --> pfd_ref_freq_fx <0.9.23> */
	pfd_ref_freq_fx = (pll->xtal_fx >> 1) << 1;

	/* ------------------ LO settings & LO Division ------------------ */
	/* VCO Frequency: 7431 < f < 9473 in (0.14.18) */
	/* In 2G: VCO = LO x 10/3 */
	/* In 5G: VCO = LO x 3/2 */
	/* In 6G: VCO = LO x 4/3 */
	/* <0.13.0> * <0.2.30> --> <0.14.18> */
	vco_freq_fx = (uint32)math_fp_mult_64(
		lo_freq, (lo_freq <= 3000)? CONST_10_OVER_3_FX :
		(lo_freq <= 6700)? CONST_3_OVER_2_FX : CONST_4_OVER_3_FX,
		NF0, NF30, NF18);

	/* ------------------ DSM ------------------ */
	/* XTAL independent settings of ovr_rfpll_frct_pu, rfpll_frct_pu
	 * are moved to phy_ac_radio20718_pll_config_const_calc.
	 */

	/* ------------------ Calc PLL Divider - Wildbase ------------------ */
	/* VCO Frequency dependent calculations */
	/* <0.14.18> / <0.9.23> --> <0.(32 - nf).nf> */
	nf = math_fp_div_64(vco_freq_fx, pfd_ref_freq_fx, NF18, NF23, &divide_ratio_fx);

	/* floor(<0.(32-nf).nf>, (nf-21)) -> 0.11.21 */
	divide_ratio_fx = math_fp_round_32(divide_ratio_fx, (nf - NF21));
	pll->Divide_Ratio_scan = divide_ratio_fx; /* <0.11.21> */

	/* Fract-N (Sigma-Delta) register */
	wildbase_low_fx  = divide_ratio_fx         & 0xFFFF;
	wildbase_high_fx = (divide_ratio_fx >> 16) & 0xFFFF;
	/* XTAL independent settings of ovr_rfpll_frct_wild_base
	 * is moved to phy_ac_radio20718_pll_config_const_calc.
	 */
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_FRCT_WILD_BASE_HIGH, wildbase_high_fx);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_FRCT_WILD_BASE_LOW, wildbase_low_fx);

	/* ------------------ VCO & VCO cal settings ------------------ */

	// (0.3 - 0.2)/0.05 = 2, vctrl = 0.3
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_LF_EXTVCBIN, 2);

	rfpll_vcocounter_sel = 1;

	if (lo_freq <= 3000) {
		vcocal_accuracy = 15; // multiplied by 10.
	} else if ((lo_freq > 3000) && (lo_freq <= 6700)) {
		vcocal_accuracy = 16;
	} else if ((lo_freq > 6700) && (lo_freq <= 9000)) {
		vcocal_accuracy = 15;
	}

	cal_xtal_freq = pll->xtal_fx; /* <0.8.24> */

	// rfpll_XtalCount = (vcocal_accuracy/10)*(rfpll_vcocounter_sel + 1)*cal_xtal_freq
	rfpll_XtalCount = (uint32)math_fp_mult_64(vcocal_accuracy*(rfpll_vcocounter_sel + 1),
	                                          cal_xtal_freq/10, 0, NF24, NF8);
	vcocal_XtalCount_cap_cal = math_fp_ceil_64(rfpll_XtalCount, NF8);
	pll->vcocal_XtalCount_cap_cal_scan = vcocal_XtalCount_cap_cal; /* <0.32.0> */

	if (vco_freq_fx < (7500 << NF18)) {
		rfpll_vcocal_InitCap_dec = 2048;
		rfpll_vcocal_Slope_dec   = (12*10*2/vcocal_accuracy + 1)/2; // round: (x*2+1)/2
		rfpll_vco_cvar_dec = 8;
	} else if (vco_freq_fx < (8000 << NF18)) {
		rfpll_vcocal_InitCap_dec = 1536;
		rfpll_vcocal_Slope_dec   = (11*10*2/vcocal_accuracy + 1)/2;
		rfpll_vco_cvar_dec = 8;
	} else if (vco_freq_fx < (8400 << NF18)) {
		rfpll_vcocal_InitCap_dec = 1024;
		rfpll_vcocal_Slope_dec   = (9*10*2/vcocal_accuracy + 1)/2;
		rfpll_vco_cvar_dec = 8;
	} else if (vco_freq_fx < (8800 << NF18)) {
		rfpll_vcocal_InitCap_dec = 512;
		rfpll_vcocal_Slope_dec   = (8*10*2/vcocal_accuracy + 1)/2;
		rfpll_vco_cvar_dec = 8;
	} else if (vco_freq_fx < (9200 << NF18)) {
		rfpll_vcocal_InitCap_dec = 256;
		rfpll_vcocal_Slope_dec   = (7*10*2/vcocal_accuracy + 1)/2;
		rfpll_vco_cvar_dec = 8;
	} else {
		rfpll_vcocal_InitCap_dec = 0;
		rfpll_vcocal_Slope_dec   = (7*10*2/vcocal_accuracy + 1)/2;
		rfpll_vco_cvar_dec = 8;
	}

	/* XTAL independent settings of rfpll_vcocal_DelayEnd, rfpll_vcocal_DelayStartCold,
	 * rfpll_vcocal_DelayStartWarm, rfpll_vcocal_PauseCnt,
	 * are moved to phy_ac_radio20718_pll_config_const_calc.
	 */

	temp_32 = vcocal_accuracy;
	rfpll_vcocal_TargetCount = (uint32)math_fp_mult_64(temp_32, vco_freq_fx/10, 0, NF18, 0);
	rfpll_vcocal_TargetCount_dec_L = rfpll_vcocal_TargetCount & 0xFFFF;
	rfpll_vcocal_TargetCount_dec_H = (rfpll_vcocal_TargetCount >> 16) & 0xF;

	/* rfpll_vco_ctail_top = round((2*$VCO_frequency)^-2*11.2205e9) - 31.46667
	 * rfpll_vco_ctail_top = (sqrt(0.25*11.2205e9)/$VCO_frequency)^2 - 31.46667
	 * rfpll_vco_ctail_top = (ctail_const1/$VCO_frequency)^2 - ctail_const2
	 *   with ctail_const1 = 52963.4308,  ctail_const2 = 31.46667;
	 */

	nf = math_fp_div_64(CTAIL_CONST1_BE_FX, vco_freq_fx, NF16, NF18, &temp_32);
	temp_32 = math_fp_round_32(temp_32, (nf - NF26));
	temp_32 = (uint32)math_fp_mult_64(temp_32, temp_32, NF26, NF26, NF26);
	temp_32 = math_fp_round_32(temp_32 - CTAIL_CONST2_BE_SCAN_FX, NF26);
	rfpll_ctail_top_ideal = (uint16)(LIMIT((int32)temp_32, 0, 15));

	/* XTAL independent settings of rfpll_vco_Vreg_vout_sel
	 * is moved to phy_ac_radio20718_pll_config_const_calc.
	 */
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCO_CTAIL_TOP, rfpll_ctail_top_ideal);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCO_CVAR, rfpll_vco_cvar_dec);

	WRITE_RADIO_PLLREG_20718(pi, PLL_VCOCAL_OVR1, pll_num, 0xFF);

	/* XTAL independent settings of rfpll_vcocal_MsbMax, rfpll_vcocal_MsbSel,
	 * rfpll_vcocal_MsbBackoff, rfpll_vcocal_Maxiteration, rfpll_vcocal_Overlap,
	 * rfpll_vcocal_CalCapRBMode, rfpll_vcocal_testVcoCnt, rfpll_vcocal_force_caps_ovrVal,
	 * rfpll_vcocal_force_caps_ovrVal, rfpll_vcocal_force_vctrl_ovr,
	 * rfpll_vcocal_force_vctrl_ovrVal, rfpll_vco_core1_en, rfpll_vco_cvar,
	 * are moved to phy_ac_radio20718_pll_config_const_calc.
	 */
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_INITCAP, rfpll_vcocal_InitCap_dec);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_TARGETCOUNT_LOW,
	                                rfpll_vcocal_TargetCount_dec_L);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_TARGETCOUNT_HIGH,
	                                rfpll_vcocal_TargetCount_dec_H);
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_VCOCAL_SLOPE, rfpll_vcocal_Slope_dec);

	/* ------------------ CP settings ------------------ */
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_CP_VOUT, 2); // (0.5-0.45)/0.025. cap by 7

	/* ------------------------------------------------------------------- */
	/* cp_kpd_scale_ideal = round(0.24*1000/4)
	 * cp_ioff_ideal = round((0.6)*(0.24)*pfd_ref_freq_fx)
	 */
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_CP_KPD_SCALE, 60);
	temp_32 = (uint32)math_fp_mult_64(CONST_0_144_FX, pfd_ref_freq_fx, NF32, NF23, NF0);
	rfpll_cp_ioff_ideal = (uint16)(LIMIT((int32)temp_32, 0, 63));
	PLL_CONFIG_20718_11BE_VAL_ENTRY(pll, RFPLL_CP_IOFF, rfpll_cp_ioff_ideal);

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

	/* Write computed values to PLL registers */
	phy_ac_radio20718_write_pll_config(pi, pll, pll_num);

#if DBG_PLL != 0
	print_pll_config_20718(pi, pll, pll_num, pll->xtal_fx, lo_freq, (uint32)LOOP_BW_SCAN,
	                       vco_freq_fx, 0);
#endif /* DBG_PLL */
}

#if DBG_PLL != 0
static void
print_pll_config_20718(phy_info_t *pi, pll_config_20718_tbl_t *pll, uint8 pll_num,
                       uint32 xtal_freq, uint32 lo_freq, uint32 loop_bw, uint32 vco_freq_fx,
                       uint32 kvco_fx)
{
	PHY_INFORM(("------------------------------------------------------------\n"));
	PHY_INFORM(("F_xtal = %d MHz (0.8.24 format)\n", xtal_freq));
	PHY_INFORM(("F_LO = %d MHz\n", lo_freq));
	PHY_INFORM(("F_vco = %u MHz (0.14.18 format)\n", vco_freq_fx));
	PHY_INFORM(("BW = %d kHz\n", loop_bw));
	PHY_INFORM(("------------------------------------------------------------\n"));

	PHY_INFORM(("RFPLL_PFD_EN = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, RFPLL_PFD_EN)));
	PHY_INFORM(("OVR_RFPLL_FRCT_PU = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, OVR_RFPLL_FRCT_PU)));
	PHY_INFORM(("RFPLL_FRCT_PU = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, RFPLL_FRCT_PU)));
	PHY_INFORM(("OVR_RFPLL_FRCT_WILD_BASE = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, OVR_RFPLL_FRCT_WILD_BASE)));
	PHY_INFORM(("RFPLL_FRCT_WILD_BASE_HIGH = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, RFPLL_FRCT_WILD_BASE_HIGH)));
	PHY_INFORM(("RFPLL_FRCT_WILD_BASE_LOW = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, RFPLL_FRCT_WILD_BASE_LOW)));
	PHY_INFORM(("RFPLL_LF_EXTVCBIN = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, RFPLL_LF_EXTVCBIN)));
	PHY_INFORM(("RFPLL_VCO_CTAIL_TOP = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, RFPLL_VCO_CTAIL_TOP)));
	PHY_INFORM(("RFPLL_VCOCAL_DELAYEND = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, RFPLL_VCOCAL_DELAYEND)));
	PHY_INFORM(("RFPLL_VCOCAL_DELAYSTARTCOLD = %u\n", READ_PLL_CONFIG_20718_11BE(pi,
		pll, pll_num, RFPLL_VCOCAL_DELAYSTARTCOLD)));
	PHY_INFORM(("RFPLL_VCOCAL_DELAYSTARTWARM = %u\n", READ_PLL_CONFIG_20718_11BE(pi,
		pll, pll_num, RFPLL_VCOCAL_DELAYSTARTWARM)));
	PHY_INFORM(("RFPLL_VCOCAL_MSBMAX = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, RFPLL_VCOCAL_MSBMAX)));
	PHY_INFORM(("RFPLL_VCOCAL_MSBSEL = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, RFPLL_VCOCAL_MSBSEL)));
	PHY_INFORM(("RFPLL_VCOCAL_MSBBACKOFF = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, RFPLL_VCOCAL_MSBBACKOFF)));
	PHY_INFORM(("RFPLL_VCOCAL_MAXITERATION = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, RFPLL_VCOCAL_MAXITERATION)));
	PHY_INFORM(("RFPLL_VCOCAL_OVERLAP = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, RFPLL_VCOCAL_OVERLAP)));
	PHY_INFORM(("RFPLL_VCOCAL_INITCAP = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, RFPLL_VCOCAL_INITCAP)));
	PHY_INFORM(("RFPLL_VCOCAL_PAUSECNT = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, RFPLL_VCOCAL_PAUSECNT)));
	PHY_INFORM(("RFPLL_VCOCAL_ROUNDLSB = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, RFPLL_VCOCAL_ROUNDLSB)));
	PHY_INFORM(("RFPLL_VCOCAL_TARGETCOUNT_LOW = %u\n", READ_PLL_CONFIG_20718_11BE(pi,
		pll, pll_num, RFPLL_VCOCAL_TARGETCOUNT_LOW)));
	PHY_INFORM(("RFPLL_VCOCAL_TARGETCOUNT_HIGH = %u\n", READ_PLL_CONFIG_20718_11BE(pi,
		pll, pll_num, RFPLL_VCOCAL_TARGETCOUNT_HIGH)));
	PHY_INFORM(("RFPLL_VCOCAL_SLOPE = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, RFPLL_VCOCAL_SLOPE)));
	PHY_INFORM(("RFPLL_VCOCAL_CALCAPRBMODE = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, RFPLL_VCOCAL_CALCAPRBMODE)));
	PHY_INFORM(("RFPLL_VCOCAL_TESTVCOCNT = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, RFPLL_VCOCAL_TESTVCOCNT)));
	PHY_INFORM(("RFPLL_VCOCAL_FORCE_CAPS_OVR = %u\n", READ_PLL_CONFIG_20718_11BE(pi,
		pll, pll_num, RFPLL_VCOCAL_FORCE_CAPS_OVR)));
	PHY_INFORM(("RFPLL_VCOCAL_FORCE_CAPS_OVRVAL = %u\n", READ_PLL_CONFIG_20718_11BE(pi,
		pll, pll_num, RFPLL_VCOCAL_FORCE_CAPS_OVRVAL)));
	PHY_INFORM(("RFPLL_VCOCAL_FORCE_VCTRL_OVR = %u\n", READ_PLL_CONFIG_20718_11BE(pi,
		pll, pll_num, RFPLL_VCOCAL_FORCE_VCTRL_OVR)));
	PHY_INFORM(("RFPLL_VCOCAL_FORCE_VCTRL_OVRVAL = %u\n", READ_PLL_CONFIG_20718_11BE(
		pi, pll, pll_num, RFPLL_VCOCAL_FORCE_VCTRL_OVRVAL)));
	PHY_INFORM(("RFPLL_VCO_CORE1_EN = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, RFPLL_VCO_CORE1_EN)));
	PHY_INFORM(("RFPLL_VCO_CVAR = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, RFPLL_VCO_CVAR)));
	PHY_INFORM(("RFPLL_CP_VOUT = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, RFPLL_CP_VOUT)));
	PHY_INFORM(("RFPLL_CP_IOFF = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, RFPLL_CP_IOFF)));
	PHY_INFORM(("RFPLL_CP_KPD_SCALE = %u\n", READ_PLL_CONFIG_20718_11BE(pi, pll,
		pll_num, RFPLL_CP_KPD_SCALE)));
}
#endif /* DBG_PLL */
