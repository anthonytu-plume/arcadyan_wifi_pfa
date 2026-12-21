/*
 * ACPHY ANAcore control module implementation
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
 * $Id: phy_ac_ana.c 879608 2026-09-25 17:40:12Z $
 */

#include <phy_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <phy_dbg.h>
#include <phy_mem.h>
#include <phy_ana.h>
#include "phy_type_ana.h"
#include <phy_ac_ana.h>
#include <phy_ac_antdiv.h>
#include <phy_ac_btcx.h>
#include <wlc_phyreg_ac.h>
#include <phy_utils_reg.h>
#include <phy_ac_info.h>
#include <sbchipc.h>
#include <hndpmu.h>
#include <phy_rstr.h>
#include <phy_utils_var.h>
#include <bcmdevs.h>
#include <phy_radio_api.h>

/**
 * Front End Control table contents for a single radio core. For some chips, the per-core tables are
 * not of equal size. A single table in PHYHW contains a 'subtable' per radio core. This structure
 * is not used in the case of 'sparse' tables.
 */
typedef struct {
	uint8 *subtable;	/* containing values to copy into PHY hardware table */
	uint32 n_entries;	/* number of entries in the subtable */
	uint32 hw_offset;	/* index to write to in the HW table */
} acphy_fe_ctrl_table_t;

/* module private states */
struct phy_ac_ana_info {
	phy_info_t *pi;
	phy_ac_info_t *aci;
	phy_ana_info_t *ani;
	acphy_fe_ctrl_table_t *fectrl_c; /* array of size PHY_CORE_MAX */
	uint8 ldo3p3_2g; /* Program LDO value via NVRAM */
	uint8 ldo3p3_5g; /* Program LDO value via NVRAM */
};

/* local functions */
static int BCMATTACHFN(phy_ac_ana_srom_swctrlmap4_read)(phy_info_t *pi);
static int BCMATTACHFN(phy_ac_ana_srom_papd_swctrl_read)(phy_info_t *pi);
static uint8 BCMATTACHFN(phy_ac_ana_parse_papd_srom_swctrl)(uint16 val, uint8 core, uint8 width);
static bool BCMATTACHFN(wlc_phy_attach_femctrl_table)(phy_ac_ana_info_t *ani);
static int phy_ac_ana_switch(phy_type_ana_ctx_t *ctx, bool on);
static void phy_ac_ana_reset(phy_type_ana_ctx_t *ctx);

/* local functions */
static void phy_ac_ana_nvram_attach(phy_ac_ana_info_t *anai);

/* Register/unregister ACPHY specific implementation to common layer. */
phy_ac_ana_info_t *
BCMATTACHFN(phy_ac_ana_register_impl)(phy_info_t *pi, phy_ac_info_t *aci,
	phy_ana_info_t *ani)
{
	phy_ac_ana_info_t *info;
	phy_type_ana_fns_t fns;

	PHY_TRACE(("%s\n", __FUNCTION__));

	/* allocate all storage in once */
	if ((info = phy_malloc(pi, sizeof(phy_ac_ana_info_t))) == NULL) {
		PHY_ERROR(("%s: phy_malloc failed\n", __FUNCTION__));
		goto fail;
	}

	info->pi = pi;
	info->aci = aci;
	info->ani = ani;

	/* Read srom params from nvram */
	phy_ac_ana_nvram_attach(info);

	/* function to read femctrl params from nvram */
	if (!phy_ac_ana_srom_swctrlmap4_read(pi))
		goto fail;

	/* function to read papd_femctrl params from nvram */
	if (!phy_ac_ana_srom_papd_swctrl_read(pi))
		goto fail;

	if (ACPHY_FEMCTRL_ACTIVE(pi) && !ACPHY_SWCTRLMAP4_EN(pi) &&
		!wlc_phy_attach_femctrl_table(info))
		goto fail;

	phy_ac_ana_switch(info, ON);

	/* Register PHY type specific implementation */
	bzero(&fns, sizeof(fns));
	fns.ctrl = phy_ac_ana_switch;
	fns.reset = phy_ac_ana_reset;
	fns.ctx = info;
#ifndef BOARD_FLAGS
	BF_ELNA_2G(aci) = FALSE;
	BF_ELNA_5G(aci) = FALSE;
#endif /* BOARD_FLAGS */

	phy_ana_register_impl(ani, &fns);

	return info;
fail:
	phy_ac_ana_unregister_impl(info);
	return NULL;
}

void
BCMATTACHFN(phy_ac_ana_unregister_impl)(phy_ac_ana_info_t *info)
{
	phy_info_t *pi;
	phy_ana_info_t *ani;
	uint8 core = 0;

	if (info == NULL) {
		return;
	}
	pi = info->pi;
	ani = info->ani;

	PHY_TRACE(("%s\n", __FUNCTION__));

	phy_ana_unregister_impl(ani);

	if (info->fectrl_c != NULL) {
		FOREACH_CORE(pi, core) {
			if (info->fectrl_c[core].subtable != NULL) {
				phy_mfree(pi, info->fectrl_c[core].subtable,
					info->fectrl_c[core].n_entries * sizeof(uint8));
			}
		}
		phy_mfree(pi, info->fectrl_c, sizeof(acphy_fe_ctrl_table_t[PHY_CORE_MAX]));
	}

	phy_mfree(pi, info, sizeof(phy_ac_ana_info_t));
}

/* switch anacore on/off */
static int
phy_ac_ana_switch(phy_type_ana_ctx_t *ctx, bool on)
{
	phy_ac_ana_info_t *info = (phy_ac_ana_info_t *)ctx;
	phy_info_t *pi = info->pi;

	PHY_TRACE(("%s: %d\n", __FUNCTION__, on));

	if (on)
		W_REG(pi->sh->osh, D11_PHY_REG_3(pi), (uint16)0x0);
	else
		W_REG(pi->sh->osh, D11_PHY_REG_3(pi), (uint16)0xF4);

	return BCME_OK;
}

/* reset h/w */
static void
phy_ac_ana_reset(phy_type_ana_ctx_t *ctx)
{
	phy_ac_ana_switch(ctx, ON);
}

static void
BCMATTACHFN(phy_ac_ana_nvram_attach)(phy_ac_ana_info_t *anai)
{
	phy_info_t *pi = anai->pi;
#ifndef BOARD_FLAGS3
	uint32 bfl3; /* boardflags3 */
#endif
#if !defined(BOARD_FLAGS3) || !defined(FEMCTRL)
	phy_info_acphy_t *pi_ac = pi->u.pi_acphy;
#endif /* !defined(FEMCTRL) || !defined(BOARD_FLAGS3) */

	anai->ldo3p3_2g = (uint8)PHY_GETINTVAR_DEFAULT(pi, rstr_ldo3p3_2g, 0);
	anai->ldo3p3_5g = (uint8)PHY_GETINTVAR_DEFAULT(pi, rstr_ldo3p3_5g, 0);

#ifndef FEMCTRL
	BFCTL(pi_ac) = (uint8)PHY_GETINTVAR_DEFAULT_SLICE(pi, rstr_femctrl, 0);
#endif /* FEMCTRL */

#ifndef BOARD_FLAGS3
	if ((PHY_GETVAR_SLICE(pi, rstr_boardflags3)) != NULL) {
		bfl3 = (uint32)PHY_GETINTVAR_SLICE(pi, rstr_boardflags3);
		BF3_FEMCTRL_SUB(pi_ac) = bfl3 & BFL3_FEMCTRL_SUB;
		BF3_AGC_CFG_2G(pi_ac) = ((bfl3 & BFL3_AGC_CFG_2G) != 0);
		BF3_AGC_CFG_5G(pi_ac) = ((bfl3 & BFL3_AGC_CFG_5G) != 0);
	} else {
		BF3_FEMCTRL_SUB(pi_ac) = 0;
		BF3_AGC_CFG_2G(pi_ac) = 0;
		BF3_AGC_CFG_5G(pi_ac) = 0;
	}
#endif /* BOARD_FLAGS3 */
}

/* ********************************************* */
/*				External Functions					*/
/* ********************************************* */

void
wlc_phy_init_adc_read(phy_info_t* pi, uint16* save_afePuCtrl, uint16* save_gpio,
                      uint32* save_chipc, uint16* fval2g_orig, uint16* fval5g_orig,
                      uint16* fval2g, uint16* fval5g, uint8* stall_val,
                      uint16* save_gpioHiOutEn)
{
	*stall_val = READ_PHYREGFLD(pi, RxFeCtrl1, disable_stalls);
	*save_afePuCtrl = READ_PHYREGFLD(pi, AfePuCtrl, tssiSleepEn);
	MOD_PHYREG(pi, AfePuCtrl, tssiSleepEn, 0);
	*save_gpio = READ_PHYREG(pi, gpioSel);
	*save_gpioHiOutEn = READ_PHYREG(pi, gpioHiOutEn);
}

void
wlc_phy_restore_after_adc_read(phy_info_t *pi, uint16* save_afePuCtrl, uint16 *save_gpio,
                               uint32* save_chipc, uint16* fval2g_orig, uint16* fval5g_orig,
                               uint16* fval2g, uint16* fval5g, uint8* stall_val,
                               uint16* save_gpioHiOutEn)
{
	ACPHY_DISABLE_STALL(pi);

	WRITE_PHYREG(pi, gpioSel, *save_gpio);
	WRITE_PHYREG(pi, gpioHiOutEn, *save_gpioHiOutEn);
	MOD_PHYREG(pi, AfePuCtrl, tssiSleepEn, *save_afePuCtrl);

	ACPHY_ENABLE_STALL(pi, *stall_val);
}

void
wlc_phy_pulse_adc_reset_acphy(phy_info_t *pi)
{
	uint8 core;

	struct _reg_vals {
		uint16 regval;
		uint16 regaddr;
	} cur_reg_val[PHY_CORE_MAX*3]; /* save 3 register values for each core */

	uint core_count = 0;

	/* Set clamp using rfctrl override */
	FOREACH_CORE(pi, core) {
		cur_reg_val[core_count].regval = READ_PHYREGCE(pi, RfctrlCoreAfeCfg1, core);
		cur_reg_val[core_count].regaddr = ACPHYREGCE(pi, RfctrlCoreAfeCfg1, core);
		WRITE_PHYREGCE(pi, RfctrlCoreAfeCfg1, core, cur_reg_val[core_count].regval |
			ACPHY_RfctrlCoreAfeCfg10_afe_iqadc_reset_MASK(pi));
		++core_count;

		cur_reg_val[core_count].regval = READ_PHYREGCE(pi, RfctrlCoreAfeCfg2, core);
		cur_reg_val[core_count].regaddr = ACPHYREGCE(pi, RfctrlCoreAfeCfg2, core);
		WRITE_PHYREGCE(pi, RfctrlCoreAfeCfg2, core, cur_reg_val[core_count].regval |
		        ACPHY_RfctrlCoreAfeCfg20_afe_iqadc_clamp_en_MASK(pi));
		++core_count;

		cur_reg_val[core_count].regval = READ_PHYREGCE(pi, RfctrlOverrideAfeCfg, core);
		cur_reg_val[core_count].regaddr = ACPHYREGCE(pi, RfctrlOverrideAfeCfg, core);
		WRITE_PHYREGCE(pi, RfctrlOverrideAfeCfg, core, cur_reg_val[core_count].regval |
			ACPHY_RfctrlOverrideAfeCfg0_afe_iqadc_clamp_en_MASK(pi) |
			ACPHY_RfctrlOverrideAfeCfg0_afe_iqadc_reset_MASK(pi));
		++core_count;
	}

	/* Wait for 1 us */
	OSL_DELAY(1);

	/* Restore values */
	while (core_count > 0) {
		--core_count;
		phy_utils_write_phyreg(pi, cur_reg_val[core_count].regaddr,
		                       cur_reg_val[core_count].regval);
	}
	/* Wait for 1 us */
	OSL_DELAY(1);
}

static bool
BCMATTACHFN(wlc_phy_attach_femctrl_table)(phy_ac_ana_info_t *ani)
{
	phy_info_t *pi = ani->pi;
	phy_ac_info_t *pi_ac = ani->aci;
	int core;

	BCM_REFERENCE(pi_ac);

	if ((ani->fectrl_c = phy_malloc(pi, sizeof(acphy_fe_ctrl_table_t[PHY_CORE_MAX]))) == NULL) {
		PHY_ERROR(("wl%d: %s: out of memory, malloced %d bytes\n",
			pi->sh->unit, __FUNCTION__, MALLOCED(pi->sh->osh)));
		return FALSE;
	}
	/* majorrev0 chips don't use sparse tables: they have their entire femctrl table */
	FOREACH_CORE(pi, core) {
		ani->fectrl_c[core].subtable = NULL;
	}

	if (ACPHY_FEMCTRL_ACTIVE(pi)) {
		switch (BFCTL(pi_ac)) {
		case 0:
			/* Chip default, do nothing */
			break;
		default:
			PHY_ERROR(("wl%d: %s: Unsupported FEM ctrl %u\n",
				pi->sh->unit, __FUNCTION__, BFCTL(pi->u.pi_acphy)));
			ASSERT(0);
		}
	}
	return TRUE;
}

void
wlc_acphy_paldo_change(phy_info_t *pi)
{
	si_t *sih = (si_t*)pi->sh->sih;
	osl_t *osh = si_osh(sih);
	phy_info_acphy_t *pi_ac = pi->u.pi_acphy;
	uint origidx = si_coreidx(sih);

	if (pi_ac->anai->ldo3p3_2g || pi_ac->anai->ldo3p3_5g) {
		si_setcoreidx(sih, SI_CC_IDX);
		if (CHSPEC_IS2G(pi->radio_chanspec)) {
			si_pmu_set_ldo_voltage(sih, osh, 1, pi_ac->anai->ldo3p3_2g);
		} else {
			si_pmu_set_ldo_voltage(sih, osh, 1, pi_ac->anai->ldo3p3_5g);
		}
		si_setcoreidx(sih, origidx);
	}
}

void
wlc_phy_write_femctrl_table(phy_ac_ana_info_t *ani)
{
	int core;
	acphy_fe_ctrl_table_t *p;
	phy_info_t *pi = ani->pi;

	FOREACH_CORE(pi, core) {
		p = &ani->fectrl_c[core];
		if (p->subtable != NULL) {
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, p->n_entries,
				p->hw_offset, 8, p->subtable);
		} else {
			PHY_ERROR(("wl%d: %s: Undefined FEM Control table C%d. Radio revision %d\n",
				pi->sh->unit, __FUNCTION__, core, RADIOREV(pi->pubpi->radiorev)));
			ASSERT(0);
		}
	}
}

#define SWCTRLMAP4_FEMCTRL_TBL_MAP_LEN 16
typedef enum {TX = 0, RX, RXBYP, MISC, RXMID} swctrlmap4_mode_t;
static const swctrlmap4_mode_t femctrl_mapping[2][SWCTRLMAP4_FEMCTRL_TBL_MAP_LEN] = {
	{
		MISC, MISC, RX, RXBYP,
		MISC, MISC, RX, RXBYP,
		MISC, TX, MISC, TX,
		MISC, TX, MISC, TX
	},
	{
		RXBYP, MISC, RX, RXBYP,
		RXBYP, MISC, RX, RXBYP,
		RXBYP, TX, RXBYP, TX,
		RXBYP, TX, RXBYP, TX
	}
};
static const swctrlmap4_mode_t femctrl_mapping_rxmid[2][SWCTRLMAP4_FEMCTRL_TBL_MAP_LEN] = {
	{
		MISC, MISC, RXMID, RXBYP,
		MISC, MISC, RX, RXBYP,
		MISC, TX, MISC, TX,
		MISC, TX, MISC, TX
	},
	{
		RXBYP, MISC, RXMID, RXBYP,
		RXBYP, MISC, RX, RXBYP,
		RXBYP, TX, RXBYP, TX,
		RXBYP, TX, RXBYP, TX
	}
};

static void
wlc_phy_write_femctrl_table_swctrlmap4(phy_info_t *pi)
{
	uint8 core, i;
	uint8 num_tbl_entries_band = SWCTRLMAP4_FEMCTRL_TBL_MAP_LEN;
	uint16 tbl_entries[2*SWCTRLMAP4_FEMCTRL_TBL_MAP_LEN];
	acphy_swctrlmap4_t *swctrl = pi->u.pi_acphy->sromi->swctrlmap4;
	uint8 femctrl_map;

	if (swctrl->misc_usage >= ARRAYSIZE(femctrl_mapping)) {
		PHY_ERROR(("wl%d: %s: swctrlmap4->misc_usage = %d unsupported \n",
			pi->sh->unit, __FUNCTION__, swctrl->misc_usage));
		ASSERT(0);
	}

	FOREACH_CORE(pi, core) {
		/* 2g */
		for (i = 0; i < num_tbl_entries_band; i++) {
			femctrl_map = swctrl->elna_mid2g_en ?
			  femctrl_mapping_rxmid[swctrl->misc_usage][i] :
			  femctrl_mapping[swctrl->misc_usage][i];
			switch (femctrl_map) {
			case TX:
				tbl_entries[i] = swctrl->tx2g[core];
				break;
			case RX:
				tbl_entries[i] = swctrl->rx2g[core];
				break;
			case RXMID:
				tbl_entries[i] = swctrl->rxmid2g[core];
				break;
			case RXBYP:
				tbl_entries[i] = swctrl->rxbyp2g[core];
				break;
			case MISC:
				tbl_entries[i] = swctrl->misc2g[core];
				break;
			}
		}

		/* 5g */
		for (i = 0; i < num_tbl_entries_band; i++) {
			femctrl_map = swctrl->elna_mid5g_en ?
			  femctrl_mapping_rxmid[swctrl->misc_usage][i] :
			  femctrl_mapping[swctrl->misc_usage][i];
			switch (femctrl_map) {
			case TX:
				tbl_entries[num_tbl_entries_band + i] = swctrl->tx5g[core];
				break;
			case RX:
				tbl_entries[num_tbl_entries_band + i] = swctrl->rx5g[core];
				break;
			case RXMID:
				tbl_entries[num_tbl_entries_band + i] = swctrl->rxmid5g[core];
				break;
			case RXBYP:
				tbl_entries[num_tbl_entries_band + i] =	swctrl->rxbyp5g[core];
				break;
			case MISC:
				tbl_entries[num_tbl_entries_band + i] =	swctrl->misc5g[core];
				break;
			}
		}

		wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT,
			2*num_tbl_entries_band, 256*core, 16, tbl_entries);

		if (DUALPA_ENABLED(pi)) {
			/* 2g */
			for (i = 0; i < num_tbl_entries_band; i++) {
				femctrl_map = swctrl->elna_mid2g_en ?
				  femctrl_mapping_rxmid[swctrl->misc_usage][i] :
				  femctrl_mapping[swctrl->misc_usage][i];
				switch (femctrl_map) {
				case TX:
					tbl_entries[i] = swctrl->txlin2g[core];
					break;
				case RX:
					tbl_entries[i] = swctrl->rx2g[core];
					break;
				case RXMID:
					tbl_entries[i] = swctrl->rxmid2g[core];
					break;
				case RXBYP:
					tbl_entries[i] = swctrl->rxbyp2g[core];
					break;
				case MISC:
					tbl_entries[i] = swctrl->misc2g[core];
					break;
				}
			}

			/* 5g */
			for (i = 0; i < num_tbl_entries_band; i++) {
				femctrl_map = swctrl->elna_mid5g_en ?
				  femctrl_mapping_rxmid[swctrl->misc_usage][i] :
				  femctrl_mapping[swctrl->misc_usage][i];
				switch (femctrl_map) {
				case TX:
					tbl_entries[num_tbl_entries_band + i] = swctrl->
						txlin5g[core];
					break;
				case RX:
					tbl_entries[num_tbl_entries_band + i] = swctrl->rx5g[core];
					break;
				case RXMID:
					tbl_entries[num_tbl_entries_band + i] = swctrl->
						rxmid5g[core];
					break;
				case RXBYP:
					tbl_entries[num_tbl_entries_band + i] =	swctrl->
						rxbyp5g[core];
					break;
				case MISC:
					tbl_entries[num_tbl_entries_band + i] =	swctrl->
						misc5g[core];
					break;
				}
			}

			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT,
				2*num_tbl_entries_band, 256*core+2*num_tbl_entries_band, 16,
				tbl_entries);
		}
	}
}

/* Overwrite the FEMCLTR RX entries by the ones used for T/R bypass or restore */
static void
wlc_phy_femctrl_table_swctrlmap4_tr2t(phy_info_t *pi, bool force_tr2t)
{
	uint8 core, i;
	uint8 num_tbl_entries_band = SWCTRLMAP4_FEMCTRL_TBL_MAP_LEN;
	acphy_swctrlmap4_t *swctrl = pi->u.pi_acphy->sromi->swctrlmap4;

	/* Only supported for SWCTRLMAP4 */
	ASSERT(ACPHY_SWCTRLMAP4_EN(pi));

	FOREACH_CORE(pi, core) {
		for (i = 0; i < num_tbl_entries_band; i++) {
			if (femctrl_mapping[swctrl->misc_usage][i] == RX) {
				/* Change RX femctrl entry to RxBypass or restore to normal Rx */
				uint16 swctrl_2g, swctrl_5g;
				if (force_tr2t) {
					swctrl_2g = swctrl->rxbyp2g[core];
					swctrl_5g = swctrl->rxbyp5g[core];
				} else {
					swctrl_2g = swctrl->rx2g[core];
					swctrl_5g = swctrl->rx5g[core];
				}
				wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT,
					1, i + 256*core, 16, &swctrl_2g);
				wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT,
					1, num_tbl_entries_band + i + 256*core, 16, &swctrl_5g);
			}
		}
	}
}

/* Reprogram the FEMCLTR table setting thew RX to LOW_GAIN_RX or restore */
static void
wlc_phy_femctrl_legacy_tr2t(phy_info_t *pi, bool force_tr2t)
{
	phy_info_acphy_t *pi_ac = pi->u.pi_acphy;
	uint8 band;

	/* FEMCTRL tables read from NVRAM */
	uint32 *femctrlmap[2] = {
		&(pi_ac->sromi->nvram_femctrl.swctrlmap_2g[0]),
		&(pi_ac->sromi->nvram_femctrl.swctrlmap_5g[0]) };
	uint32 *femctrlmapext[2] = {
		&(pi_ac->sromi->nvram_femctrl.swctrlmapext_2g[0]),
		&(pi_ac->sromi->nvram_femctrl.swctrlmapext_5g[0]) };

	/* Per band backup for the swctrl value we are going to override */
	uint32 swctrlmap_backup[2], swctrlmapext_backup[2];

	/* Only for FEMCTRL using wlc_phy_write_regtbl_fc_from_nvram */
	ASSERT(!ACPHY_SWCTRLMAP4_EN(pi) && !ACPHY_FEMCTRL_ACTIVE(pi));

	if (force_tr2t) {
		/* Copy NVRAM LOW_GAIN_RX value to RX value and make backup */
		for (band = 0; band <= 1; band++) {
			swctrlmap_backup[band] = femctrlmap[band][1];
			femctrlmap[band][1] = femctrlmap[band][2];

			swctrlmapext_backup[band] = femctrlmapext[band][1];
			femctrlmapext[band][1] = femctrlmapext[band][2];
		}
	}

	/* Program SWCTRL according to the hacked or normal FEMCTRL tables */
	wlc_phy_write_regtbl_fc_from_nvram(pi);

	if (force_tr2t) {
		/* Restore */
		for (band = 0; band <= 1; band++) {
			femctrlmap[band][1] = swctrlmap_backup[band];
			femctrlmapext[band][1] = swctrlmapext_backup[band];
		}
	}
}

/* Overwrite the FEMCLTR RX entries by the ones used for T/R bypass or restore */
int
wlc_phy_femctrl_table_tr2t(phy_info_t *pi, bool force_tr2t)
{
	int ret = BCME_OK;

	/* Different function for legacy and SWCTRLMAP4 implementation */
	if (ACPHY_SWCTRLMAP4_EN(pi)) {
		wlc_phy_femctrl_table_swctrlmap4_tr2t(pi, force_tr2t);
	} else if (!ACPHY_FEMCTRL_ACTIVE(pi)) {
		wlc_phy_femctrl_legacy_tr2t(pi, force_tr2t);
	} else {
		ret = BCME_UNSUPPORTED;
	}
	return ret;
}

void
wlc_phy_set_regtbl_on_femctrl(phy_info_t *pi)
{
	uint8 stall_val;

	stall_val = READ_PHYREGFLD(pi, RxFeCtrl1, disable_stalls);
	ACPHY_DISABLE_STALL(pi);

	if (ACPHY_SWCTRLMAP4_EN(pi)) {
		wlc_phy_write_femctrl_table_swctrlmap4(pi);
	} else if (!ACPHY_FEMCTRL_ACTIVE(pi)) {
		wlc_phy_write_regtbl_fc_from_nvram(pi);
	} else {
		switch (BFCTL(pi->u.pi_acphy)) {
		case 0:
			/* Chip default, do nothing */
			break;
		default:
			PHY_ERROR(("wl%d: %s: Unsupported FEM ctrl %u\n",
				pi->sh->unit, __FUNCTION__, BFCTL(pi->u.pi_acphy)));
			ASSERT(0);
		}
	}

	if (DUALPA_ENABLED(pi)) {
		/* Update TX FEMCTRL based on dual_pa_mode settings */
		wlc_phy_set_femctrl_dualpa(pi);
	}

	ACPHY_ENABLE_STALL(pi, stall_val);
}

void
wlc_phy_set_femctrl_dualpa(phy_info_t *pi)
{
	acphy_swctrlmap4_t *swctrl = pi->u.pi_acphy->sromi->swctrlmap4;
	phy_info_acphy_t *aci = (phy_info_acphy_t *)pi->u.pi_acphy;
	bool is2g = CHSPEC_IS2G(pi->radio_chanspec);
	uint16 tmp_val[2];
	uint8 core, stall_val = READ_PHYREGFLD(pi, RxFeCtrl1, disable_stalls);
	uint8 offset = is2g ? 0 : 16;

	ACPHY_DISABLE_STALL(pi);

	if (pi->sromi->rfem_srom->pa_type == 0) {
		// Non-WSD FEMs do not need to change FEMCtrl.
		return;
	}

	FOREACH_CORE(pi, core) {
		tmp_val[0] = is2g ? swctrl->tx2g[core] : swctrl->tx5g[core];
		tmp_val[1] = is2g ? swctrl->txlin2g[core] : swctrl->txlin5g[core];

		if (phy_ac_chanmgr_get_data(aci->chanmgri)->dualpa_mode_sel == 0) {
			// txlin0
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+9, 16, &tmp_val[0]);
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+11, 16, &tmp_val[0]);
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+13, 16, &tmp_val[0]);
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+15, 16, &tmp_val[0]);
			// txlin1
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+9+32, 16, &tmp_val[0]);
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+11+32, 16, &tmp_val[0]);
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+13+32, 16, &tmp_val[0]);
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+15+32, 16, &tmp_val[0]);
		} else if (phy_ac_chanmgr_get_data(aci->chanmgri)->dualpa_mode_sel == 1) {
			// txlin0
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+9, 16, &tmp_val[1]);
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+11, 16, &tmp_val[1]);
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+13, 16, &tmp_val[1]);
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+15, 16, &tmp_val[1]);
			// txlin1
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+9+32, 16, &tmp_val[1]);
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+11+32, 16, &tmp_val[1]);
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+13+32, 16, &tmp_val[1]);
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+15+32, 16, &tmp_val[1]);
		} else { // auto selection mode
			// txlin0
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+9, 16, &tmp_val[0]);
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+11, 16, &tmp_val[0]);
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+13, 16, &tmp_val[0]);
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+15, 16, &tmp_val[0]);
			// txlin1
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+9+32, 16, &tmp_val[1]);
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+11+32, 16, &tmp_val[1]);
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+13+32, 16, &tmp_val[1]);
			wlc_phy_table_write_acphy(pi, ACPHY_TBL_ID_FEMCTRLLUT, 1,
			                  (256*core)+offset+15+32, 16, &tmp_val[1]);
		}
	}

	ACPHY_ENABLE_STALL(pi, stall_val);
}

#ifdef SWCTRL_TO_BT_IN_COEX
uint16
wlc_phy_set_mask_for_femctrl10(phy_info_t *pi)
{
	uint16 femctrlmask;
#ifndef BOARD_FLAGS3
	phy_info_acphy_t *pi_ac = pi->u.pi_acphy;
#endif

	if (BF3_FEMCTRL_SUB(pi_ac) == 0) {
		femctrlmask = 0x317;
	} else if (BF3_FEMCTRL_SUB(pi_ac) == 1) {
		femctrlmask = 0x347;
	} else if (BF3_FEMCTRL_SUB(pi_ac) == 2) {
		femctrlmask = 0x303;
	} else if (BF3_FEMCTRL_SUB(pi_ac) == 3) {
		femctrlmask = 0x307;
	} else if (BF3_FEMCTRL_SUB(pi_ac) == 4) {
		femctrlmask = 0x309;
	} else if (BF3_FEMCTRL_SUB(pi_ac) == 5) {
		femctrlmask = 0x3c7;
	} else {
		femctrlmask = 0x3ff;
	}

	return femctrlmask;
}
#endif	/* SWCTRL_TO_BT_IN_COEX */

static int
BCMATTACHFN(phy_ac_ana_srom_swctrlmap4_read)(phy_info_t *pi)
{
	uint8 i, core;
	uint16 tmp;
	uint8 mode_idx;
	const char *mode_key[] = {"TX", "RX", "RXByp", "misc", "RXmid", "TXlin"};
	uint16 mode_3to0[] = {0, 0, 0, 0, 0, 0};
	uint16 mode_7to4[] = {0, 0, 0, 0, 0, 0};
	char phy_var_name[40];
	acphy_swctrlmap4_t *swctrl;
	uint8 num_modes = ARRAYSIZE(mode_3to0);
	uint8 femc2061_bugfix;

	if (pi->u.pi_acphy->sromi->swctrlmap4 == NULL) {
	  if ((pi->u.pi_acphy->sromi->swctrlmap4 =
	       phy_malloc(pi, sizeof(*(pi->u.pi_acphy->sromi->swctrlmap4)))) == NULL) {
	    PHY_ERROR(("%s: swctrlmap4 malloc failed\n", __FUNCTION__));
	    return BCME_NOMEM;
	  }
	}
	swctrl = pi->u.pi_acphy->sromi->swctrlmap4;

	tmp = (uint16) PHY_GETINTVAR_DEFAULT(pi, rstr_swctrlmap4_cfg, 0);
	swctrl->enable = (uint8)(tmp & 0x1);
	swctrl->bitwidth8 = (uint8)((tmp >> 1) & 0x1);
	swctrl->misc_usage = (uint8)((tmp >> 2) & 0x3);
	swctrl->bitwidth10_ext = (uint8)((tmp >> 4) & 0x1) & swctrl->bitwidth8;

	for (i = 0; i < MAX_GPIO_BANDSEL; i++)
		swctrl->bandsel_on_gpio[i] = 0;
	swctrl->bandsel_on_gpio[9] = (uint8)((tmp >> 5) & 0x1);
	swctrl->bandsel_on_gpio[11] = (uint8)((tmp >> 7) & 0x1);
	swctrl->bandsel_on_gpio[5] = (uint8)((tmp >> 8) & 0x1);
	swctrl->elna_mid2g_en =
	  (ISSIM_ENAB(pi->sh->sih) && (IS_6719(pi) || ACMAJORREV_144(pi->pubpi->phy_rev))) ? 0 :
	  (uint8)((tmp >> 9) & 0x1);
	swctrl->elna_mid5g_en =
	  (ISSIM_ENAB(pi->sh->sih) && (IS_6719(pi) || ACMAJORREV_140(pi->pubpi->phy_rev))) ? 0 :
	  (uint8)((tmp >> 10) & 0x1);
	swctrl->dual_pa_mode_2g_en = (uint8)((tmp >> 11) & 0x1);
	if (IS_6719B0_TBHDW_MDPD_EN(pi)) {
		swctrl->dual_pa_mode_5g_en = 1;
	} else {
		swctrl->dual_pa_mode_5g_en = (uint8)((tmp >> 12) & 0x1);
	}
	femc2061_bugfix = (uint8)((tmp >> 14) & 0x1);
	swctrl->femc2061_bugfix = ((femc2061_bugfix == 1) && IS_6719B0(pi));
	tmp = PHY_GETINTVAR_DEFAULT(pi, rstr_swctrlmap4_gpio, 0xffff);
	if (tmp != 0xffff) {
		uint8 band = (tmp >> 4) & 0xf;
		if (band == 2 || band == 5 || band == 6) {
			swctrl->bandsel_on_gpio[tmp & 0xf] = band;
		}
		band = (tmp >> 12) & 0xf;
		if (band == 2 || band == 5 || band == 6) {
			swctrl->bandsel_on_gpio[(tmp >> 8) & 0xf] = band;
		}
	}

	if (swctrl->enable == 0)
		return TRUE;

	for (mode_idx = 0; mode_idx < num_modes; mode_idx++) {
		(void)snprintf(phy_var_name, sizeof(phy_var_name),
		               rstr_swctrlmap4_S2g_fem3to0, mode_key[mode_idx]);
		mode_3to0[mode_idx] = (uint16) PHY_GETINTVAR_DEFAULT(pi, phy_var_name, 0);
		if (swctrl->bitwidth8 == 1) {
			(void)snprintf(phy_var_name, sizeof(phy_var_name),
			               rstr_swctrlmap4_S2g_fem7to4, mode_key[mode_idx]);
			mode_7to4[mode_idx] = (uint16) PHY_GETINTVAR_DEFAULT(pi, phy_var_name, 0);
		}
	}

	FOREACH_CORE(pi, core) {
		swctrl->tx2g[core] = (uint8)((((mode_7to4[0] >> (4*core)) & 0xf) << 4) +
		                            ((mode_3to0[0] >> (4*core)) & 0xf));
		swctrl->rx2g[core] = (uint8)((((mode_7to4[1] >> (4*core)) & 0xf) << 4) +
		                             ((mode_3to0[1] >> (4*core)) & 0xf));
		swctrl->rxbyp2g[core] = (uint8)((((mode_7to4[2] >> (4*core)) & 0xf) << 4) +
		                                ((mode_3to0[2] >> (4*core)) & 0xf));
		swctrl->misc2g[core] = (uint8)((((mode_7to4[3] >> (4*core)) & 0xf) << 4) +
		                               ((mode_3to0[3] >> (4*core)) & 0xf));
		swctrl->rxmid2g[core] = (uint8)((((mode_7to4[4] >> (4*core)) & 0xf) << 4) +
		                                ((mode_3to0[4] >> (4*core)) & 0xf));
		swctrl->txlin2g[core] = (uint8)((((mode_7to4[5] >> (4*core)) & 0xf) << 4) +
		                                ((mode_3to0[5] >> (4*core)) & 0xf));
	}

	for (mode_idx = 0; mode_idx < num_modes; mode_idx++) {
		(void)snprintf(phy_var_name, sizeof(phy_var_name),
		               rstr_swctrlmap4_S5g_fem3to0, mode_key[mode_idx]);
		mode_3to0[mode_idx] = (uint16) PHY_GETINTVAR_DEFAULT(pi, phy_var_name, 0);
		if (swctrl->bitwidth8 == 1) {
			(void)snprintf(phy_var_name, sizeof(phy_var_name),
			               rstr_swctrlmap4_S5g_fem7to4, mode_key[mode_idx]);
			mode_7to4[mode_idx] = (uint16) PHY_GETINTVAR_DEFAULT(pi, phy_var_name, 0);
		}
	}

	FOREACH_CORE(pi, core) {
		swctrl->tx5g[core] = (uint8)((((mode_7to4[0] >> (4*core)) & 0xf) << 4) +
		                             ((mode_3to0[0] >> (4*core)) & 0xf));
		swctrl->rx5g[core] = (uint8)((((mode_7to4[1] >> (4*core)) & 0xf) << 4) +
		                             ((mode_3to0[1] >> (4*core)) & 0xf));
		swctrl->rxbyp5g[core] = (uint8)((((mode_7to4[2] >> (4*core)) & 0xf) << 4) +
		                                ((mode_3to0[2] >> (4*core)) & 0xf));
		swctrl->misc5g[core] = (uint8)((((mode_7to4[3] >> (4*core)) & 0xf) << 4) +
		                               ((mode_3to0[3] >> (4*core)) & 0xf));
		swctrl->rxmid5g[core] = (uint8)((((mode_7to4[4] >> (4*core)) & 0xf) << 4) +
		                                ((mode_3to0[4] >> (4*core)) & 0xf));
		swctrl->txlin5g[core] = (uint8)((((mode_7to4[5] >> (4*core)) & 0xf) << 4) +
		                                ((mode_3to0[5] >> (4*core)) & 0xf));
	}

	return TRUE;
}

static int
BCMATTACHFN(phy_ac_ana_srom_papd_swctrl_read)(phy_info_t *pi)
{
	uint8 core, band, swctrl[3];
	uint16 tmp, swctrl_fem[3], swctrl_femlp[3], swctrl_femtxlin[3];
	acphy_papd_swctrl_t *papd_swctrl;
	acphy_swctrlmap4_t *swctrlmap4;
	uint8 width;

	if (pi->u.pi_acphy->sromi->papd_swctrl == NULL) {
	  if ((pi->u.pi_acphy->sromi->papd_swctrl =
	       phy_malloc(pi, sizeof(*(pi->u.pi_acphy->sromi->papd_swctrl)))) == NULL) {
	    PHY_ERROR(("%s: swctrlmap4 malloc failed\n", __FUNCTION__));
	    return BCME_NOMEM;
	  }
	}
	papd_swctrl = pi->u.pi_acphy->sromi->papd_swctrl;

	tmp = (uint16) PHY_GETINTVAR_DEFAULT(pi, rstr_papd_swctrl, 0xffff);
	if (tmp == 0xffff) {
	  papd_swctrl->valid = 0;
	  return TRUE;
	} else {
	  papd_swctrl->valid = 1;
	}

	swctrlmap4 = pi->u.pi_acphy->sromi->swctrlmap4;
	if (swctrlmap4->bitwidth8) {
		width = 8;
	} else {
		width = 4;
	}

	papd_swctrl->band[0].mode = (uint8) (tmp & 0x3);
	papd_swctrl->band[1].mode = (uint8) ((tmp >> 2) & 0x3);
	papd_swctrl->band[2].mode = (uint8) ((tmp >> 4) & 0x3);
	swctrl[0] = (uint8) ((tmp >> 8) & 0xff);

	tmp = (uint16) PHY_GETINTVAR_DEFAULT(pi, rstr_papd_swctrl_5g6g, 0);
	swctrl[1] = (uint8) (tmp & 0xff);
	swctrl[2] = (uint8) ((tmp >> 8) & 0xff);

	swctrl_fem[0] = (uint16) PHY_GETINTVAR_DEFAULT(pi, rstr_papd_swctrlmap_fem2g, 0);
	swctrl_fem[1] = (uint16) PHY_GETINTVAR_DEFAULT(pi, rstr_papd_swctrlmap_fem5g, 0);
	swctrl_fem[2] = (uint16) PHY_GETINTVAR_DEFAULT(pi, rstr_papd_swctrlmap_fem6g, 0);

	swctrl_femlp[0] = (uint16) PHY_GETINTVAR_DEFAULT(pi, rstr_papd_swctrlmap_femlp2g, 0);
	swctrl_femlp[1] = (uint16) PHY_GETINTVAR_DEFAULT(pi, rstr_papd_swctrlmap_femlp5g, 0);
	swctrl_femlp[2] = (uint16) PHY_GETINTVAR_DEFAULT(pi, rstr_papd_swctrlmap_femlp6g, 0);

	swctrl_femtxlin[0] = (uint16) PHY_GETINTVAR_DEFAULT(pi, rstr_papd_swctrlmap_femtxlin2g, 0);
	swctrl_femtxlin[1] = (uint16) PHY_GETINTVAR_DEFAULT(pi, rstr_papd_swctrlmap_femtxlin5g, 0);
	swctrl_femtxlin[2] = (uint16) PHY_GETINTVAR_DEFAULT(pi, rstr_papd_swctrlmap_femtxlin6g, 0);

	for (band = 0; band < PAPD_SWCTRL_NUM_BANDS; band++) {
	  FOREACH_CORE(pi, core) {
		papd_swctrl->band[band].lp_core[core] =
		  phy_ac_ana_parse_papd_srom_swctrl(swctrl[band], core, 2);
		papd_swctrl->band[band].femctrl[core] =
		  phy_ac_ana_parse_papd_srom_swctrl(swctrl_fem[band], core, width);
		papd_swctrl->band[band].femctrl_lp[core] =
		  phy_ac_ana_parse_papd_srom_swctrl(swctrl_femlp[band], core, width);
		papd_swctrl->band[band].femctrl_txlin[core] =
		    phy_ac_ana_parse_papd_srom_swctrl(swctrl_femtxlin[band], core, 4);
	  }
	}

	return TRUE;
}

static uint8
BCMATTACHFN(phy_ac_ana_parse_papd_srom_swctrl)(uint16 val, uint8 core, uint8 width)
{
	uint16 sh, mask;
	uint8 ret;

	sh = core * width;
	mask = (1 << width) - 1;
	ret =  (val >> sh) & mask;

	return ret;
}
