/*
 * ACPHY Rx Gain Control and Carrier Sense module implementation - iovar handlers & registration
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
 * $Id: phy_ac_dccal_iov.c 825684 2023-05-25 22:04:57Z $
 */

#include <phy_ac_dccal_iov.h>
#include <phy_ac_dccal.h>
#include <wlc_iocv_reg.h>
#include <phy_ac_info.h>

/* iovar ids */
enum {
	IOV_PHY_DCCAL_TEMPDELTA = 1,
	IOV_PHY_DCCAL_IDACOFFSCAL_EN = 2,
	IOV_PHY_DCCAL_IDACOFFSCAL_WARENG = 3,
	IOV_PHY_DCCAL_IDACOFFSCAL_CFG = 4
};

static const bcm_iovar_t phy_ac_dccal_iovars[] = {
	{"phy_dccal_tempdelta", IOV_PHY_DCCAL_TEMPDELTA,
	IOVF_SET_UP | IOVF_GET_UP, 0, IOVT_UINT32, 0},
	{"phy_dccal_idac_offscal_en", IOV_PHY_DCCAL_IDACOFFSCAL_EN,
	 0, 0, IOVT_UINT32, 0},
	{"phy_dccal_idac_offscal_wareng", IOV_PHY_DCCAL_IDACOFFSCAL_WARENG,
	 0, 0, IOVT_UINT32, 0},
	{"phy_dccal_idac_offscal_cfg", IOV_PHY_DCCAL_IDACOFFSCAL_CFG,
	 0, 0, IOVT_UINT32, 0},
	{NULL, 0, 0, 0, 0, 0}
};

static int
phy_ac_dccal_doiovar(void *ctx, uint32 aid,
	void *p, uint plen, void *a, uint alen, uint vsize, struct wlc_if *wlcif);

/* This includes the auto generated ROM IOCTL/IOVAR patch handler C source file (if auto patching is
 * enabled). It must be included after the prototypes and declarations above (since the generated
 * source file may reference private constants, types, variables, and functions).
 */
#include <wlc_patch.h>

static int
phy_ac_dccal_doiovar(void *ctx, uint32 aid,
	void *p, uint plen, void *a, uint alen, uint vsize, struct wlc_if *wlcif)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	int32 int_val = 0;
	int err = BCME_OK;
	int32 *ret_int_ptr = (int32 *)a;
	phy_ac_dccal_info_t *dccali = pi->u.pi_acphy->dccali;

	if (plen >= (uint)sizeof(int_val))
		bcopy(p, &int_val, sizeof(int_val));

	switch (aid) {
	case IOV_GVAL(IOV_PHY_DCCAL_TEMPDELTA):
		err = phy_ac_dccal_iovar_get_tempdelta(dccali, ret_int_ptr);
		break;
	case IOV_SVAL(IOV_PHY_DCCAL_TEMPDELTA):
		err = phy_ac_dccal_iovar_set_tempdelta(dccali, int_val);
		break;
	case IOV_GVAL(IOV_PHY_DCCAL_IDACOFFSCAL_EN):
		*ret_int_ptr = dccali->idac_offs_wd_cal_en;
		break;
	case IOV_SVAL(IOV_PHY_DCCAL_IDACOFFSCAL_EN):
		err = phy_ac_dccal_idac_offs_set_cal_en(dccali, int_val);
		break;
	case IOV_GVAL(IOV_PHY_DCCAL_IDACOFFSCAL_WARENG):
		*ret_int_ptr = dccali->idac_offs_use_wareng;
		break;
	case IOV_SVAL(IOV_PHY_DCCAL_IDACOFFSCAL_WARENG):
		dccali->idac_offs_use_wareng = (int_val == 0) ? FALSE : TRUE;
		break;
	case IOV_GVAL(IOV_PHY_DCCAL_IDACOFFSCAL_CFG):
		*ret_int_ptr = dccali->idac_offs_cal_cfg;
		break;
	case IOV_SVAL(IOV_PHY_DCCAL_IDACOFFSCAL_CFG):
		dccali->idac_offs_cal_cfg = (uint16) int_val & 0x3fff;
		break;
	default:
		err = BCME_UNSUPPORTED;
		break;
	}

	return err;
}

/* register iovar table to the system */
int
BCMATTACHFN(phy_ac_dccal_register_iovt)(phy_info_t *pi, wlc_iocv_info_t *ii)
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

	wlc_iocv_init_iovd(phy_ac_dccal_iovars,
	                   NULL, NULL,
	                   phy_ac_dccal_doiovar, disp_fn, patch_table, pi,
	                   &iovd);

	return wlc_iocv_register_iovt(ii, &iovd);
}
