/*
 * FIS dump functions for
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
 * $Id: wlc_fis.c 877811 2026-08-23 21:37:16Z $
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
#include <wl_export.h>
#include <wlc_hw.h>
#include <wlc_hw_priv.h>
#include <wlc_iocv_types.h>
#include <wlc_iocv_reg.h>
#include <wlc_bmac.h>
#include <wlc_types.h>
#include <wlc_pub.h>
#include <bcmutils.h>
#include <wl_linux.h>

#include <wlc_fis.h>
#include <wlc_fis_asm.h>

#if defined(WL_MLO)
#include <mlc_export.h>
#endif /* WL_MLO */

/* IOVar table */
enum {
	IOV_FIS_ASM_LOAD_ADDR,
	IOV_FIS_ASM_LOAD_ADDR_REG1,
	IOV_FIS_ASM_LOAD_ADDR_REG2,
	IOV_FIS_ASM_GET_ADDR,
	IOV_FIS_ASM_LOAD,
	IOV_FIS_ENABLE_SRENG,
	IOV_FIS_UCODE_STOP,
	IOV_FIS_TRIGGER,
	IOV_FIS_RESET,
	IOV_FIS_DELAY,
	IOV_FIS_READ_ASM,
	IOV_FIS_READ_DATA,
	IOV_FIS_REG_DUMP,
	IOV_FIS_REG_ACCESS,
	IOV_LAST
};

static const bcm_iovar_t wlc_fis_iovt[] = {
	{"fis_asm_load_addr", IOV_FIS_ASM_LOAD_ADDR, 0, 0, IOVT_UINT32, 0},
	{"fis_asm_addr_reg1", IOV_FIS_ASM_LOAD_ADDR_REG1, 0, 0, IOVT_UINT32, 0},
	{"fis_asm_addr_reg2", IOV_FIS_ASM_LOAD_ADDR_REG2, 0, 0, IOVT_UINT32, 0},
	{"fis_asm_get_addr", IOV_FIS_ASM_GET_ADDR, 0, 0, IOVT_UINT32, 0},
	{"fis_asm_load", IOV_FIS_ASM_LOAD, 0, 0, IOVT_UINT32, 0},
	{"fis_sr_enab", IOV_FIS_ENABLE_SRENG, 0, 0, IOVT_UINT32, 0 },
	{"fis_ucode_stop", IOV_FIS_UCODE_STOP, 0, 0, IOVT_UINT32, 0 },
	{"fis_trigger", IOV_FIS_TRIGGER, 0, 0, IOVT_UINT32, 0 },
	{"fis_reset", IOV_FIS_RESET, 0, 0, IOVT_UINT32, 0 },
	{"fis_delay", IOV_FIS_DELAY, 0, 0, IOVT_UINT32, 0},
	{"fis_dump_asm", IOV_FIS_READ_ASM, 0, 0, IOVT_UINT32, 0},
	{"fis_dump_data", IOV_FIS_READ_DATA, 0, 0, IOVT_UINT32, 0},
	/* fis_dump iovar is for wl utility to create fis dump file */
	{"fis_reg_dump", IOV_FIS_REG_DUMP, 0, 0, IOVT_UINT32, 0},
	{"fis_reg_access", IOV_FIS_REG_ACCESS, 0, 0, IOVT_UINT32, 0},
	{NULL, 0, 0, 0, 0, 0}
};

int wlc_fis_reg_dump(wlc_hw_info_t *wlc_hw);

static int
wlc_fis_reg_access(wlc_hw_info_t *wlc_hw, uint32 addr, uint32 size, uint32 val,  bool is_read)
{
	if (is_read) {
		si_backplane_access(wlc_hw->sih, addr, size, (uint *)&val, TRUE);
		WL_ERROR(("%s : read 0x%08x = 0x%08x\n", __FUNCTION__, addr, val));
	} else {
		si_backplane_access(wlc_hw->sih, addr, size, (uint *)&val, FALSE);
		WL_ERROR(("%s : write 0x%08x to 0x%08x\n", __FUNCTION__, val, addr));
	}
	return BCME_OK;
}

static int
wlc_fis_doiovars(void *hdl, uint32 actionid,
	void *params, uint p_len, void *arg, uint len, uint val_size, struct wlc_if *wlcif)
{
	wlc_hw_info_t *wlc_hw = (wlc_hw_info_t *)hdl;
	int err = BCME_OK;
	int32 int_val = 0, int_val2 = 0, int_val3 = 0, int_val4 = 0;
	int32 *ret_int_ptr = (int32 *)arg;

#if defined(WL_MLO)
	if (mlo_role(wlc_hw->wlc->mlc_dev) != MLC_ROLE_UNK) {
		WL_ERROR(("wl%d: %s: disable mlo first for iovars\n", wlc_hw->unit, __FUNCTION__));
		return BCME_UNSUPPORTED;
	}
#endif /* WL_MLO */

	BCM_REFERENCE(val_size);

	/* convenience int and bool vals for first 8 bytes of buffer */
	if (p_len >= (int32)sizeof(int_val)) {
		bcopy(params, &int_val, sizeof(int_val));
	}

	if (p_len >= (int32)sizeof(int_val) * 2) {
		bcopy((void*)((char*)params + sizeof(int_val)), &int_val2, sizeof(int_val2));
	}

	if (p_len >= (int32)sizeof(int_val) * 3) {
		bcopy((void*)((char*)params + sizeof(int_val) * 2), &int_val3,
			sizeof(int_val3));
	}

	if (p_len >= (int32)sizeof(int_val) * 4) {
		bcopy((void*)((char*)params + sizeof(int_val) * 3), &int_val4,
			sizeof(int_val4));
	}

	WL_TRACE(("%s(): actionid=%d, p_len=%d, len=%d\n", __FUNCTION__, actionid, p_len, len));

	switch (actionid) {
		case IOV_SVAL(IOV_FIS_ASM_LOAD_ADDR):
			err = wlc_fis_asm_set_addr(wlc_hw, (uint32)int_val);
			break;
		case IOV_GVAL(IOV_FIS_ASM_GET_ADDR):
			wlc_fis_asm_get_addr(wlc_hw);
			break;
		case IOV_SVAL(IOV_FIS_ASM_LOAD_ADDR_REG1):
			err = wlc_fis_asm_set_addr_reg1(wlc_hw, int_val);
			break;
		case IOV_SVAL(IOV_FIS_ASM_LOAD_ADDR_REG2):
			err = wlc_fis_asm_set_addr_reg2(wlc_hw, int_val);
			break;
		case IOV_GVAL(IOV_FIS_ASM_LOAD):
			if (wlc_hw->fis) {
				wlc_fis_asm_get_asm_core_type(wlc_hw);
			} else {
				err = BCME_ERROR;
			}
			break;
		case IOV_SVAL(IOV_FIS_ASM_LOAD):
			err = wlc_fis_asm_load(wlc_hw, int_val);
			break;
		case IOV_SVAL(IOV_FIS_READ_ASM):
			err = wlc_fis_asm_read(wlc_hw, int_val);
			break;
		case IOV_GVAL(IOV_FIS_READ_ASM):
			err = wlc_fis_asm_read(wlc_hw, 1);
			break;
		case IOV_GVAL(IOV_FIS_ENABLE_SRENG):
			err = wlc_fis_enable_sreng(wlc_hw);
			break;
		case IOV_SVAL(IOV_FIS_TRIGGER):
			err = wlc_fis_trigger(wlc_hw, int_val);
			break;
		case IOV_GVAL(IOV_FIS_READ_DATA):
			err = wlc_fis_data_read(wlc_hw, 0);
			break;
		case IOV_SVAL(IOV_FIS_READ_DATA):
			err = wlc_fis_data_read(wlc_hw, int_val);
			break;
		case IOV_GVAL(IOV_FIS_RESET):
			err = wlc_fis_reset(wlc_hw);
			break;
		case IOV_SVAL(IOV_FIS_DELAY):
			wlc_hw->fis->delay = int_val;
			break;
		case IOV_GVAL(IOV_FIS_DELAY):
			if (wlc_hw->fis) {
				*ret_int_ptr = wlc_hw->fis->delay;
				WL_ERROR(("wl%d: %s: fis done bit delay = %d sec\n", wlc_hw->unit,
					__FUNCTION__, wlc_hw->fis->delay));
			} else {
				err = BCME_ERROR;
			}
			break;
		case IOV_GVAL(IOV_FIS_UCODE_STOP):
			err = wlc_fis_ucode_stop(wlc_hw);
			break;
		case IOV_GVAL(IOV_FIS_REG_DUMP):
			err = wlc_fis_reg_dump(wlc_hw);
			break;
		case IOV_SVAL(IOV_FIS_REG_ACCESS):
			if (int_val4 == TRUE) {
				err = wlc_fis_reg_access(wlc_hw, (uint32)int_val, (uint32)int_val2,
					0, TRUE);
			} else {
				err = wlc_fis_reg_access(wlc_hw, (uint32)int_val, (uint32)int_val2,
					(uint32)int_val3, FALSE);
			}
			break;
		default:
			err = BCME_UNSUPPORTED;
			break;
	}

	*ret_int_ptr = err;

	return err;
}

bool
wlc_fis_is_fis_supported(wlc_hw_info_t *wlc_hw)
{
	/* rev134 - 6726B0 , rev138 - 6711A0 */
	if (D11REV_IS(wlc_hw->corerev, 134) ||
		D11REV_IS(wlc_hw->corerev, 138)) {
		return TRUE;
	}
	return FALSE;
}

void
BCMATTACHFN(wlc_fis_deinit)(wlc_hw_info_t *wlc_hw)
{
	wlc_fis_info_t *wlc_fis;

	if (!wlc_hw) {
		return;
	}

	if (!wlc_fis_is_fis_supported(wlc_hw)) {
		return;
	}

	wlc_fis = wlc_hw->fis;
	if (!wlc_fis) {
		return;
	}

	MFREE(wlc_hw->osh, wlc_fis, sizeof(wlc_fis_info_t));
}

int
BCMATTACHFN(wlc_fis_init)(wlc_hw_info_t *wlc_hw)
{
	wlc_fis_info_t *wlc_fis = NULL;

	if (!wlc_fis_is_fis_supported(wlc_hw)) {
		WL_ERROR(("wl%d: %s: fis not supported\n", wlc_hw->unit, __FUNCTION__));
		return BCME_ERROR;
	}

	wlc_fis = (wlc_fis_info_t *) MALLOCZ(wlc_hw->osh, sizeof(wlc_fis_info_t));
	if (!wlc_fis) {
		WL_ERROR(("wl%d: %s: MALLOC failed\n", wlc_hw->unit, __FUNCTION__));
		return BCME_ERROR;
	}

	wlc_fis->wlc_hw = wlc_hw;

	wlc_fis->fis_status = SR_NOT_INIT_YET;
	wlc_fis->cur_asm = NA;
	wlc_fis->cur_asm_len = 0;
	wlc_fis->cur_asm_addr = ASM_START_ADDR;
	wlc_fis->ctrl_reg1 = ASM_START_ADDR_REG_VAL;
	wlc_fis->ctrl_reg2 = ASM_START_ADDR_REG_VAL;

	wlc_hw->fis = wlc_fis;

	wlc_fis_sr_init(wlc_hw);

	return BCME_OK;
}

int
wlc_fis_ucode_stop(wlc_hw_info_t *wlc_hw)
{
	if (!wlc_fis_is_fis_supported(wlc_hw)) {
		WL_ERROR(("wl%d: %s: not supported\n", wlc_hw->unit, __FUNCTION__));
		return BCME_UNSUPPORTED;
	}
	if (!wlc_hw->clk) {
		WL_ERROR(("wl%d: %s: no d11 clock\n", wlc_hw->unit, __FUNCTION__));
		return BCME_NOCLK;
	}
	wlc_bmac_handle_device_halt(wlc_hw, TRUE, FALSE, TRUE);

	return BCME_OK;
}

int
wlc_fis_sr_init(wlc_hw_info_t *wlc_hw)
{
	si_t *sih = wlc_hw->sih;
	wlc_fis_info_t *wlc_fis = wlc_hw->fis;

	if (!wlc_fis_is_fis_supported(wlc_hw)) {
		WL_ERROR(("wl%d: %s: not supported\n", wlc_hw->unit, __FUNCTION__));
		return BCME_UNSUPPORTED;
	}

	if (wlc_fis->ctrl_reg1 > 0) {
		if (si_sreng_set_asm_addr(wlc_hw->sih, TRUE, ASM_START_ADDR_REG_VAL)) {
			WL_ERROR(("wl%d: %s: Failed to set control_reg1(0x8)\n", wlc_hw->unit,
				__FUNCTION__));
			return BCME_ERROR;
		}
	}

	if (wlc_fis->ctrl_reg2 > 0) {
		if (si_sreng_set_asm_addr(wlc_hw->sih, FALSE, ASM_START_ADDR_REG_VAL)) {
			WL_ERROR(("wl%d: %s: Failed to set control_reg2(0x30)\n", wlc_hw->unit,
				__FUNCTION__));
			return BCME_ERROR;
		}
	}

	if (si_sreng_reg_init(sih)) {
		WL_ERROR(("wl%d: %s: Failed to find SR\n", wlc_hw->unit, __FUNCTION__));
		return BCME_ERROR;
	}

	si_pmu_fis_setup(wlc_hw->sih);

	wlc_hw->fis->fis_status = SR_DISABLED;

	return BCME_OK;
}

int
wlc_fis_enable_sreng(wlc_hw_info_t *wlc_hw)
{
	if (!wlc_fis_is_fis_supported(wlc_hw)) {
		WL_ERROR(("wl%d: %s: not supported\n", wlc_hw->unit, __FUNCTION__));
		return BCME_UNSUPPORTED;
	}

	if (si_sreng_enable(wlc_hw->sih, TRUE)) {
		WL_ERROR(("%s: wl%d Failed to set SR engine core\n", __FUNCTION__,
			wlc_hw->unit));
		return BCME_ERROR;
	}

	wlc_hw->fis->fis_status = SR_ENABLED;

	return BCME_OK;
}

int
wlc_fis_trigger(wlc_hw_info_t *wlc_hw, int trigger_type)
{
	si_t *sih = wlc_hw->sih;
	uint fis_done_delay = FIS_DONE_DELAY_DEFAULT;

	if (wlc_hw->fis->fis_status < SR_ENABLED) {
		WL_ERROR(("wl%d: %s: SR not enabled\n", wlc_hw->unit, __FUNCTION__));
		return BCME_ERROR;
	}

	if (wlc_hw->fis->delay &&
		wlc_hw->fis->delay <= FIS_DONE_DELAY_MAX) {
		fis_done_delay = wlc_hw->fis->delay * FIS_DONE_DELAY_ONE_SEC;
	}

	if (trigger_type < PMU_FIS_TRIGGER || trigger_type >= MAX_FIS_TRIGGER) {
		WL_ERROR(("wl%d: %s: invalid trigger type\n", wlc_hw->unit, __FUNCTION__));
		return BCME_UNSUPPORTED;
	}

	mac_intr_control(wlc_hw->wlc, FALSE);

	si_pmu_fis_res_table_setup(sih);

	switch (trigger_type) {
		case PMU_FIS_TRIGGER:
			si_pmu_fis_trigger_by_pmu(sih);
			break;

		case PCIE_FIS_TRIGGER:
			if (si_fis_trigger_by_pcie(sih)) {
				return BCME_ERROR;
			}
			break;
		case MAC_FIS_TRIGGER:
			if (si_fis_trigger_by_mac_phy(sih, TRUE)) {
				return BCME_ERROR;
			}
			break;
		case PHY_FIS_TRIGGER:
			if (si_fis_trigger_by_mac_phy(sih, FALSE)) {
				return BCME_ERROR;
			}
			break;
		default:
			return BCME_ERROR;
	}

	WL_INFORM(("wl%d: %s: fis trigger (type %d) done - wait for %d us to set FIS Done bit\n",
		wlc_hw->unit, __FUNCTION__, trigger_type, fis_done_delay));

	OSL_DELAY(fis_done_delay);

	if (si_pmu_fis_is_fis_done_bit(sih)) {
		wlc_hw->fis->fis_status = SR_FIS_TRIG;
		WL_ERROR(("wl%d: %s: FIS Done bit set\n", wlc_hw->unit, __FUNCTION__));
	} else {
		WL_ERROR(("wl%d: %s: FIS Done bit not set\n", wlc_hw->unit, __FUNCTION__));
		return BCME_ERROR;
	}

	return BCME_OK;
}

int
wlc_fis_reset(wlc_hw_info_t *wlc_hw)
{
	si_t *sih = wlc_hw->sih;
	wlc_fis_info_t *wlc_fis = wlc_hw->fis;

	if (!wlc_fis) {
		return BCME_ERROR;
	}

	if (wlc_fis->fis_status != SR_FIS_TRIG) {
		return BCME_ERROR;
	}

	WL_INFORM(("wl%d: %s: reset the chip to recover from FIS\n", wlc_hw->unit,
		__FUNCTION__));

	si_pmu_fis_reset_fis_status(sih);

	wlc_hw->fis->fis_status = SR_FIS_RESET;

	return BCME_OK;
}

int
wlc_fis_data_read(wlc_hw_info_t *wlc_hw, uint32 size)
{
	wlc_fis_info_t *wlc_fis = wlc_hw->fis;
	uint32 i = 0, value;
	uint32 uint32sz = sizeof(uint32);
	uint32 start_addr;
	int cur_asm, ret = BCME_OK;

	if (!wlc_fis) {
		WL_ERROR(("wl%d: %s: fis is null\n", wlc_hw->unit, __FUNCTION__));
		return BCME_ERROR;
	}

	cur_asm = wlc_fis->cur_asm;
	if (cur_asm == CHIP || cur_asm == CHIP_WO_AUX) {
		start_addr = ALL_FIS_DATA_START_ADDR;
	} else {
		start_addr = CORE_FIS_DATA_ADDR;
	}

	if (!size) {
		ret = wl_fis_data_dump(wlc_hw->wlc->wl);
	} else {

		for (i = 0; i < size; i += uint32sz) {
			si_backplane_access(wlc_hw->sih, (start_addr + i), uint32sz,
				(uint*)&value, TRUE);
			WL_ERROR(("Address 0x%06x :: 0x%08x\n", (start_addr + i), value));
		}
	}

	return ret;
}

int
wlc_fis_reg_dump(wlc_hw_info_t *wlc_hw)
{
	if (wlc_hw->fis->fis_status == SR_FIS_TRIG) {
		WL_ERROR(("wl%d: %s: first reset FIS status\n", wlc_hw->unit, __FUNCTION__));
		return BCME_ERROR;
	}

	si_sreng_reg_dump(wlc_hw->sih);
	si_pmu_fis_reg_dump(wlc_hw->sih);

	return BCME_OK;
}

bool
wlc_fis_is_triggered(wlc_hw_info_t *wlc_hw)
{
	wlc_fis_info_t *wlc_fis = wlc_hw->fis;

	if (!wlc_fis || !wlc_fis_is_fis_supported(wlc_hw)) {
		return FALSE;
	}

	if (wlc_hw->fis->fis_status >= SR_ENABLED) {
		return TRUE;
	}

	return FALSE;
}

int
wlc_fis_cur_status(wlc_hw_info_t *wlc_hw)
{
	return wlc_hw->fis->fis_status;
}

int
BCMATTACHFN(wlc_fis_register_iovt)(wlc_hw_info_t *hw, wlc_iocv_info_t *ii)
{
	wlc_iovt_desc_t iovd;
#if defined(WLC_PATCH_IOCTL)
	wlc_iov_disp_fn_t disp_fn = IOV_PATCH_FN;
	const bcm_iovar_t* patch_table = IOV_PATCH_TBL;
#else
	wlc_iov_disp_fn_t disp_fn = NULL;
	bcm_iovar_t* patch_table = NULL;
#endif /* WLC_PATCH_IOCTL */
	ASSERT(ii != NULL);

	wlc_iocv_init_iovd(wlc_fis_iovt,
		wlc_fis_pack_iov, NULL,
		wlc_fis_doiovars, disp_fn, patch_table, hw,
		&iovd);

	return wlc_iocv_register_iovt(ii, &iovd);
}
