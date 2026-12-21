/*
 * SR engine related functions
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
 * $Id: $
 */

#include <bcm_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <siutils.h>
#include <bcmdevs.h>
#include <hndsoc.h>
#include <sbchipc.h>
#include <sbgci.h>
#include <pcie_core.h>
#include <pcicfg.h>
#include <sbsysmem.h>
#include <sbsocram.h>
#include <hndpmu.h>
#include <sreng_regs.h>

/* MAC FIS Trigger - reg offset */
#define D11_MAC_CTRL_REG        (0x120 / sizeof(uint32))
#define D11_MAC_TXE_BMC_CFG_REG (0xbec / sizeof(uint32))

/* MAC FIS Trigger - reg values */
#define D11_MAC_CTRL_REG_VAL            0x400
#define D11_MAC_TXE_BMC_CFG_REG_VAL     0x8000

/* PHY FIS Trigger - reg offset */
#define D11_PHY_REG_ADDR        (0x3fc / sizeof(uint32))
#define D11_PHY_REG_DATA        (0x3fe / sizeof(uint32))

/* PHY FIS Trigger - reg values */
#define D11_PHY_REG_ADDR_VAL            0x11f6
#define D11_PHY_REG_DATA_VAL            0x2ff

int
si_sreng_reg_dump(si_t *sih)
{
	srreg_t *sr_regs;
	uint origidx, intr_val = 0;
	osl_t *osh = si_osh(sih);
	int ret = BCME_ERROR;
	uint32 val;

	intr_val = si_introff(sih);
	origidx = si_coreidx(sih);

	sr_regs = (srreg_t *) si_setcore(sih, SR_CORE_ID, 0);
	if (!sr_regs) {
		goto done;
	}

	printf("SR registers\n");

	val = R_REG(osh, &sr_regs->capability);
	printf("cap (0x0) = 0x%08x\n", val);

	val = R_REG(osh, &sr_regs->control_reg0);
	printf("control_reg0 (0x4) = 0x%08x\n", val);

	val = R_REG(osh, &sr_regs->control_reg1);
	printf("control_reg1 (0x8) = 0x%08x\n", val);

	val = R_REG(osh, &sr_regs->control_reg2);
	printf("control_reg2 (0x30) = 0x%08x\n", val);

	ret = BCME_OK;
done:
	si_setcoreidx(sih, origidx);
	si_intrrestore(sih, intr_val);
	return ret;
}

int
si_sreng_reg_init(si_t *sih)
{
	srreg_t *sr_regs;
	osl_t *osh = si_osh(sih);
	uint origidx, intr_val = 0;
	int ret = BCME_ERROR;
	uint32 val = (SR_CTRL0_CLK_EN |
		SR_CTRL0_RSRC_TRIG | SR_CTRL0_WD_MEM_MIN_DIV |
		SR_CTRL0_INVERT_SR_CLK | SR_CTRL0_MEM_STBY_ALLOW |
		SR_CTRL0_ENABLE_SR_HT | SR_CTRL0_ALLOW_PIC |
		SR_CTRL0_EN_PMU_MEM_DISABLE);

	intr_val = si_introff(sih);
	origidx = si_coreidx(sih);

	sr_regs = (srreg_t *) si_setcore(sih, SR_CORE_ID, 0);
	if (!sr_regs) {
		goto done;
	}

#ifdef DONGLEBUILD
	si_core_reset(sih, 0, 0);
#endif /* DONGLEBUILD */

	W_REG(osh, &sr_regs->control_reg0, val);
	ret = BCME_OK;

done:
	si_setcoreidx(sih, origidx);
	si_intrrestore(sih, intr_val);

	return ret;
}

int
si_sreng_set_asm_addr(si_t *sih, bool isreg1, uint32 val)
{
	srreg_t *sr_regs;
	int ret = BCME_ERROR;
	osl_t *osh = si_osh(sih);
	uint origidx, intr_val = 0;

	intr_val = si_introff(sih);
	origidx = si_coreidx(sih);

	sr_regs = (srreg_t *) si_setcore(sih, SR_CORE_ID, 0);
	if (!sr_regs) {
		goto done;
	}

	if (isreg1) {
		W_REG(osh, &sr_regs->control_reg1, val);
	} else {
		W_REG(osh, &sr_regs->control_reg2, val);
	}

	ret = BCME_OK;
done:
	si_setcoreidx(sih, origidx);
	si_intrrestore(sih, intr_val);

	return ret;
}

int
si_sreng_enable(si_t *sih, bool enab)
{
	srreg_t *sr_regs;
	osl_t *osh = si_osh(sih);
	uint origidx, intr_val = 0;
	int ret = BCME_ERROR;
	uint32 val, enval = (SR_CTRL0_SRENG_EN_MASK << SR_CTRL0_SRENG_EN_SHIFT);

	intr_val = si_introff(sih);
	origidx = si_coreidx(sih);

	sr_regs = si_setcore(sih, SR_CORE_ID, 0);
	if (!sr_regs) {
		goto done;
	}

	val = R_REG(osh, &sr_regs->control_reg0);
	if (enab) {
		val = (val | enval);
	} else {
		val = (val & ~enval);
	}

	W_REG(osh, &sr_regs->control_reg0, val);
	ret = BCME_OK;
done:
	si_setcoreidx(sih, origidx);
	si_intrrestore(sih, intr_val);

	return ret;
}

int
si_fis_trigger_by_pcie(si_t *sih)
{
	sbpcieregs_t *sbpcieregs;
	osl_t *osh = si_osh(sih);
	uint origidx, intr_val = 0;
	uint32 val;
	int ret = BCME_ERROR;

	intr_val = si_introff(sih);
	origidx = si_coreidx(sih);

	sbpcieregs = (sbpcieregs_t*) si_setcore(sih, PCIE2_CORE_ID, 0);
	if (!sbpcieregs) {
		goto done;
	}

	val = R_REG(osh, &sbpcieregs->fis_ctrl);
	W_REG(osh, &sbpcieregs->fis_ctrl, (val | PCIE_FIS_START_MASK));
	ret = BCME_OK;

done:
	si_setcoreidx(sih, origidx);
	si_intrrestore(sih, intr_val);

	return ret;
}

/* If ismac is TRUE, then MAC FIS trigger. If not, PHY FIS trigger */
int
si_fis_trigger_by_mac_phy(si_t *sih, bool ismac)
{
	uint origidx, intr_val = 0;
	volatile uint32 *pv = NULL;
	osl_t *osh = si_osh(sih);
	int ret = BCME_ERROR;

	intr_val = si_introff(sih);
	origidx = si_coreidx(sih);

	pv = si_setcore(sih, D11_CORE_ID, 0);

	if (!pv) {
		goto done;
	}

	if (ismac) {
		W_REG(osh, (pv + D11_MAC_CTRL_REG), D11_MAC_CTRL_REG_VAL);
		W_REG(osh, (pv + D11_MAC_TXE_BMC_CFG_REG), D11_MAC_TXE_BMC_CFG_REG_VAL);
	} else {
		W_REG(osh, (pv + D11_PHY_REG_ADDR), D11_PHY_REG_ADDR_VAL);
		W_REG(osh, (pv + D11_PHY_REG_DATA), D11_PHY_REG_DATA_VAL);
	}
	ret = BCME_OK;

done:
	si_setcoreidx(sih, origidx);
	si_intrrestore(sih, intr_val);

	return ret;
}
