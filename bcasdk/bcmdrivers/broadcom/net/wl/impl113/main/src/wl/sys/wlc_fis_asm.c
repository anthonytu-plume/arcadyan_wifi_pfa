/*
 * FIS ASM code array selection functions for
 * Broadcom 802.11abg Networking Device Driver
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
 * $Id: wlc_fis_asm.c 864213 2025-11-17 18:48:08Z $
 */

#include <wlc_cfg.h>
#include <typedefs.h>

#include <bcmdefs.h>
#include <osl.h>
#include <wlc_fis.h>
#include <srengutils.h>
#include <hndpmu.h>
#include <wlioctl.h>
#include <sbconfig.h>
#include <sbchipc.h>
#include <pcicfg.h>
#include <sreng_regs.h>
#include <bcmutils.h>
#include <pcie_core.h>
#include <bcmstdlib_s.h>
#include <bcmdevs.h>
#include <wlc.h>
#include <wlc_pub.h>
#include <wlc_hw.h>
#include <wlc_hw_priv.h>
#include <wlc_types.h>
#include <wl_export.h>
#include <wl_linux.h>

#include <wlc_fis.h>
#include <wlc_fis_asm.h>

#if defined(WL_MLO)
#include <wlc_mlo.h>
#endif /* WL_MLO */

/* asm binaries for 6711 */
CONST uint32 BCMATTACHDATA(asm_array_d11mac1)[] =
#include "sr_asm/6711/wl_chip_pcie_82770_d11mac1_inst.h"
;

CONST uint32 BCMATTACHDATA(asm_array_d11mac2)[] =
#include "sr_asm/6711/wl_chip_pcie_82776_d11mac2_inst.h"
;

CONST uint32 BCMATTACHDATA(asm_array_phy12)[] =
#include "sr_asm/6711/wl_chip_pcie_82772_phy1phy2_inst.h"
;

CONST uint32 BCMATTACHDATA(asm_array_rx1)[] =
#include "sr_asm/6711/wl_chip_pcie_82773_phyrx1_inst.h"
;

CONST uint32 BCMATTACHDATA(asm_array_rx2)[] =
#include "sr_asm/6711/wl_chip_pcie_82774_phyrx2_inst.h"
;

CONST uint32 BCMATTACHDATA(asm_array_rx4)[] =
#include "sr_asm/6711/wl_chip_pcie_82775_phyrx4_inst.h"
;

CONST uint32 BCMATTACHDATA(asm_array_pcie)[] =
#include "sr_asm/6711/wl_chip_pcie_82777_pcie_inst.h"
;

CONST uint32 BCMATTACHDATA(asm_array_auxphy)[] =
#include "sr_asm/6711/wl_chip_pcie_82779_auxphy_inst.h"
;

CONST uint32 BCMATTACHDATA(asm_array_auxmac)[] =
#include "sr_asm/6711/wl_chip_pcie_82778_auxmac_inst.h"
;

CONST uint32 BCMATTACHDATA(asm_array_chip)[] =
#include "sr_asm/6711/wl_chip_pcie_82780_chip_inst.h"
;

CONST uint32 BCMATTACHDATA(asm_array_chip_no_aux)[] =
#include "sr_asm/6711/wl_chip_pcie_82780_chip_inst_no_aux.h"
;

CONST uint32 BCMATTACHDATA(asm_array_dig)[] =
#include "sr_asm/6711/wl_chip_pcie_82771_dig_inst.h"
;

static char *asm_core_type_str[] = {
	"NA", "phy12", "rx1", "rx2",
	"rx4", "d11mac1",
	"d11mac2", "pcie", "auxmac",
	"auxphy", "chip", "chip_wo_aux",
	"dig"
};

void
wlc_fis_asm_get_asm_core_type(wlc_hw_info_t *wlc_hw)
{
	wlc_fis_info_t *wlc_fis = wlc_hw->fis;

	WL_ERROR(("wl%d: %s: current core = %s(%d)\n", wlc_hw->unit,
		__FUNCTION__, asm_core_type_str[wlc_fis->cur_asm], wlc_fis->cur_asm));
}

int
wlc_fis_asm_load(wlc_hw_info_t *wlc_hw, int core)
{
	wlc_fis_info_t *wlc_fis;
	uint32 value;
	uint32 len = 0;
	CONST uint32 *asm_arr = NULL;
	uint32 cur_asm_addr;
	int i;

	if (!wlc_hw->fis) {
		WL_ERROR(("wl%d: %s: wlc_fis is null\n", wlc_hw->unit, __FUNCTION__));
		return BCME_ERROR;
	}

	wlc_fis = wlc_hw->fis;
	cur_asm_addr = wlc_fis->cur_asm_addr;

	if (!wlc_fis_is_fis_supported(wlc_hw)) {
		WL_ERROR(("wl%d: %s: not supported\n", wlc_hw->unit, __FUNCTION__));
		return BCME_UNSUPPORTED;
	}

	if (wlc_fis->fis_status < SR_ASM_LOAD) {
		wlc_fis_ucode_stop(wlc_hw);
	}

	if (!cur_asm_addr) {
		cur_asm_addr = ASM_START_ADDR;
		wlc_fis->cur_asm_addr = ASM_START_ADDR;
	}

	switch (core) {
		case PHY1PHY2:
			asm_arr = asm_array_phy12;
			len = sizeof(asm_array_phy12) / sizeof(uint32);
			break;
		case PHYRX1:
			asm_arr = asm_array_rx1;
			len = sizeof(asm_array_rx1) / sizeof(uint32);
			break;
		case PHYRX2:
			asm_arr = asm_array_rx2;
			len = sizeof(asm_array_rx2) / sizeof(uint32);
			break;
		case PHYRX4:
			asm_arr = asm_array_rx4;
			len = sizeof(asm_array_rx4) / sizeof(uint32);
			break;
		case D11MAC1:
			asm_arr = asm_array_d11mac1;
			len = sizeof(asm_array_d11mac1) / sizeof(uint32);
			break;
		case D11MAC2:
			asm_arr = asm_array_d11mac2;
			len = sizeof(asm_array_d11mac2) / sizeof(uint32);
			break;
		case PCIE:
			asm_arr = asm_array_pcie;
			len = sizeof(asm_array_pcie) / sizeof(uint32);
			break;
		case AUXMAC:
			asm_arr = asm_array_auxmac;
			len = sizeof(asm_array_auxmac) / sizeof(uint32);
			break;
		case AUXPHY:
			asm_arr = asm_array_auxphy;
			len = sizeof(asm_array_auxphy) / sizeof(uint32);
			break;
		case CHIP:
			asm_arr = asm_array_chip;
			len = sizeof(asm_array_chip) / sizeof(uint32);
			break;
		case CHIP_WO_AUX:
			asm_arr = asm_array_chip_no_aux;
			len = sizeof(asm_array_chip_no_aux) / sizeof(uint32);
			break;
		case DIG:
			asm_arr = asm_array_dig;
			len = sizeof(asm_array_dig) / sizeof(uint32);
			break;
		default:
			WL_ERROR(("wl%d: %s: invalid asm core = %d\n", wlc_hw->unit,
				__FUNCTION__, core));
			return BCME_ERROR;
	}

	for (i = 0; i < len; i++) {
		value = asm_arr[i];
		si_backplane_access(wlc_hw->sih, (cur_asm_addr + i * sizeof(uint32)),
			sizeof(uint32), (uint*)&value, FALSE);
	}

	wlc_fis->cur_asm = core;
	wlc_fis->cur_asm_len = len;
	wlc_fis->fis_status = SR_ASM_LOAD;

	WL_ERROR(("wl%d: %s: download done core = %s(%d), asm array len = %d\n", wlc_hw->unit,
		__FUNCTION__, asm_core_type_str[core], core, len));

	return BCME_OK;
}

int
wlc_fis_asm_read(wlc_hw_info_t *wlc_hw, int isFile)
{
	wlc_fis_info_t *wlc_fis = wlc_hw->fis;
	uint32 i = 0, value, len, offset;
	uint32 uint32sz = sizeof(uint32);
	uint32 cur_asm_addr;
	int ret = BCME_OK;

	if (!wlc_fis) {
		WL_ERROR(("wl%d: %s: fis is null\n", wlc_hw->unit, __FUNCTION__));
		return BCME_ERROR;
	}

	if (wlc_fis->fis_status < SR_ASM_LOAD) {
		WL_ERROR(("wl%d: %s: ASM isn't loaded yet\n", wlc_hw->unit, __FUNCTION__));
		return BCME_ERROR;
	}

	if (!wlc_fis->cur_asm_addr) {
		cur_asm_addr = ASM_START_ADDR;
	} else {
		cur_asm_addr = wlc_fis->cur_asm_addr;
	}

	if (isFile) {
		 ret = wl_fis_asm_dump(wlc_hw->wlc->wl);
	} else {
		len = wlc_fis->cur_asm_len;
		for (i = 0; i < len; i ++) {
			offset = i * uint32sz;
			si_backplane_access(wlc_hw->sih, (cur_asm_addr + offset), uint32sz,
				(uint*)&value, TRUE);
			WL_ERROR(("Address 0x%06x :: 0x%08x\n", (cur_asm_addr + offset), value));
		}
	}
	return ret;
}

int
wlc_fis_asm_set_addr(wlc_hw_info_t *wlc_hw, uint32 start_addr)
{
	WL_ERROR(("wl%d: %s: cur asm addr = 0x%08x, new asm addr = 0x%08x\n",
		wlc_hw->unit, __FUNCTION__, wlc_hw->fis->cur_asm_addr, start_addr));

	wlc_hw->fis->cur_asm_addr = start_addr;

	return BCME_OK;
}

int
wlc_fis_asm_set_addr_reg1(wlc_hw_info_t *wlc_hw, int regval)
{

	if (si_sreng_set_asm_addr(wlc_hw->sih, TRUE, regval)) {
		WL_ERROR(("wl%d: %s: Failed to set asm addr reg1\n", wlc_hw->unit, __FUNCTION__));
		return BCME_ERROR;
	}

	wlc_hw->fis->ctrl_reg1 = regval;
	return BCME_OK;
}

int
wlc_fis_asm_set_addr_reg2(wlc_hw_info_t *wlc_hw, int regval)
{
	if (si_sreng_set_asm_addr(wlc_hw->sih, FALSE, regval)) {
		WL_ERROR(("wl%d: %s: Failed to set asm addr reg2\n", wlc_hw->unit, __FUNCTION__));
		return BCME_ERROR;
	}

	wlc_hw->fis->ctrl_reg2 = regval;
	return BCME_OK;
}

void
wlc_fis_asm_get_addr(wlc_hw_info_t *wlc_hw)
{
	WL_ERROR(("wl%d: %s: addr = 0x%08x, reg1(0x8) = 0x%08x, reg2(0x30) = 0x%08x\n",
		wlc_hw->unit, __FUNCTION__, wlc_hw->fis->cur_asm_addr, wlc_hw->fis->ctrl_reg1,
		wlc_hw->fis->ctrl_reg2));
}

int
wlc_fis_asm_cur_asm(wlc_hw_info_t *wlc_hw)
{
	return wlc_hw->fis->cur_asm;
}

void
wlc_fis_asm_get_cur_asm_addr(wlc_hw_info_t *wlc_hw, uint32 *addr, uint32 *len)
{
	*addr = wlc_hw->fis->cur_asm_addr;
	*len = wlc_hw->fis->cur_asm_len;
}
