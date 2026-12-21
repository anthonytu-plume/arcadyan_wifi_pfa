/*
 * ACPHY RADIO control module implementation - iovar handlers & registration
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
 * $Id: phy_ac_radio_iov.c 878397 2026-09-02 06:31:06Z $
 */

#include <phy_ac_radio.h>
#include <phy_ac_info.h>
#include <phy_ac_radio_iov.h>

#include <wlc_iocv_reg.h>
#ifndef ALL_NEW_PHY_MOD
#include <wlc_phy_int.h>
#endif
#include <phy_ac_info.h>

#ifdef ATE_BUILD
#include <wl_ate.h>
#include <phy_ac_radio_30730.h>
#include <phy_ac_radio_30719.h>
#endif /* ATE_BUILD */

/* iovar ids */
enum {
	IOV_LP_MODE,
	IOV_LP_VCO_2G,
	IOV_RCCAL_GET_GMULT,
	IOV_RCCAL_GET_CMULT,
	IOV_RPCALPHASE,
	IOV_WBCAL_AFEDIV,
	IOV_IDDQ_EN,
	IOV_TIAOUT_DCDAC_OFFSET_CAL,
};

static const bcm_iovar_t phy_ac_radio_iovars[] = {
	{"lp_mode", IOV_LP_MODE, (IOVF_SET_UP|IOVF_GET_UP), 0, IOVT_UINT8, 0},
	{"lp_vco_2g", IOV_LP_VCO_2G, (IOVF_SET_UP|IOVF_GET_UP), 0, IOVT_UINT8, 0},
#if defined(WLTEST)
	{"get_rpcal_phase", IOV_RPCALPHASE, IOVF_GET_UP, 0, IOVT_UINT8, 0},
#endif /* WLTEST */
	{"rccal_get_gmult", IOV_RCCAL_GET_GMULT, IOVF_GET_UP, 0, IOVT_UINT32, 0},
	{"rccal_get_cmult", IOV_RCCAL_GET_CMULT, IOVF_GET_UP, 0, IOVT_UINT32, 0},
	{"wbcal_afediv", IOV_WBCAL_AFEDIV, 0, 0, IOVT_INT32, 0},
	{"iddq_en", IOV_IDDQ_EN, 0, 0, IOVT_UINT8, 0},
#ifdef ATE_BUILD
	{"tiaout_dcdac_offset_cal", IOV_TIAOUT_DCDAC_OFFSET_CAL, IOVF_SET_UP, 0, IOVT_UINT32, 0},
#endif /* ATE_BUILD */
	{NULL, 0, 0, 0, 0, 0}
};

#include <wlc_patch.h>

static int
phy_ac_radio_doiovar(void *ctx, uint32 aid,
	void *p, uint plen, void *a, uint alen, uint vsize, struct wlc_if *wlcif)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	int err = BCME_OK;
	int int_val = 0;
	int32 *ret_int_ptr = (int32 *)a;
	phy_ac_radio_info_t *radioi = pi->u.pi_acphy->radioi;

	if (plen >= (uint)sizeof(int_val))
		bcopy(p, &int_val, sizeof(int_val));

	switch (aid) {
	case IOV_SVAL(IOV_LP_MODE):
	{
		if ((int_val > 3) || (int_val < 1)) {
			PHY_ERROR(("LP MODE %d is not supported \n", (uint16)int_val));
			err = BCME_RANGE;
		} else {
			wlc_phy_lp_mode(radioi, (int8) int_val);
		}
		break;
	}
	case IOV_GVAL(IOV_LP_MODE):
	{
		*ret_int_ptr = phy_ac_radio_get_data(radioi)->acphy_lp_status;
		break;
	}
	case IOV_SVAL(IOV_LP_VCO_2G):
	{
		PHY_ERROR(("LP MODE is not supported for this chip \n"));
		err = BCME_UNSUPPORTED;
		break;
	}
	case IOV_GVAL(IOV_LP_VCO_2G):
	{
		PHY_ERROR(("LP MODE is not supported for this chip \n"));
		err = BCME_UNSUPPORTED;
		break;
	}
#if defined(WLTEST)
	case IOV_GVAL(IOV_RPCALPHASE):
	{
		*ret_int_ptr = wlc_phy_get_recip_LO_div_phase(pi);
		break;
	}
#endif /* WLTEST */
	case IOV_GVAL(IOV_RCCAL_GET_GMULT):
	{
		*ret_int_ptr = phy_ac_radio_get_data(radioi)->rccal_gmult_rc;
#ifdef ATE_BUILD
		ate_buffer_regval[0].rccal_gmult_rc = phy_ac_radio_get_data(radioi)->rccal_gmult_rc;
#endif /* ATE_BUILD */
		break;
	}
	case IOV_GVAL(IOV_RCCAL_GET_CMULT):
	{
		*ret_int_ptr = phy_ac_radio_get_data(radioi)->rccal_cmult_rc;
#ifdef ATE_BUILD
		ate_buffer_regval[0].rccal_cmult_rc = phy_ac_radio_get_data(radioi)->rccal_cmult_rc;
#endif /* ATE_BUILD */
		break;
	}
	case IOV_GVAL(IOV_WBCAL_AFEDIV):
	{
		err = phy_ac_get_wbcal_afediv_ratio(radioi, ret_int_ptr);
		break;
	}
	case IOV_SVAL(IOV_WBCAL_AFEDIV):
	{
		err = phy_ac_set_wbcal_afediv_ratio(radioi, (int32)int_val);
		break;
	}
	case IOV_SVAL(IOV_IDDQ_EN):
	{
		if ((int_val > 1) || (int_val < 0)) {
			PHY_ERROR(("iddq_en %d is not supported\n", (uint16)int_val));
			err = BCME_RANGE;
		} else {
			phy_ac_radio_get_data(radioi)->iddq_en = (uint8)int_val;
		}
		break;
	}
	case IOV_GVAL(IOV_IDDQ_EN):
	{
		*ret_int_ptr = phy_ac_radio_get_data(radioi)->iddq_en;
		break;
	}
#ifdef ATE_BUILD
	case IOV_SVAL(IOV_TIAOUT_DCDAC_OFFSET_CAL):
	{
		uint8 core = (int_val >> 4) & 0xF;
		uint8 mode = int_val & 0xF;

		if (IS_67192G(pi)) {
			wlc_phy_radio30730_dcdac_offset_cal(pi, core, mode);
		} else if (IS_67195G(pi)) {
			wlc_phy_radio30719_dcdac_offset_cal(pi, core, mode);
		} else {
			err = BCME_UNSUPPORTED;
		}
		break;
	}
#endif /* ATE_BUILD */
	default:
		err = BCME_UNSUPPORTED;
		break;
	}

	return err;
}

/* register iovar table to the system */
int
BCMATTACHFN(phy_ac_radio_register_iovt)(phy_info_t *pi, wlc_iocv_info_t *ii)
{
	wlc_iovt_desc_t iovd;
#if defined(WLC_PATCH_IOCTL)
	wlc_iov_disp_fn_t disp_fn = IOV_PATCH_FN;
	const bcm_iovar_t *patch_table = IOV_PATCH_TBL;
#else
	wlc_iov_disp_fn_t disp_fn = NULL;
	const bcm_iovar_t* patch_table = NULL;
#endif /* WLC_PATCH_IOCTL */

	ASSERT(ii != NULL);

	wlc_iocv_init_iovd(phy_ac_radio_iovars,
	                   NULL, NULL,
	                   phy_ac_radio_doiovar, disp_fn, patch_table, pi,
	                   &iovd);

	return wlc_iocv_register_iovt(ii, &iovd);
}
