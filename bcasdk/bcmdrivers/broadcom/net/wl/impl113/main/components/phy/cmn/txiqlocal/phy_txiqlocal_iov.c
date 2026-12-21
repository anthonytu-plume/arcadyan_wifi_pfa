/*
 * txiqlocal module implementation - iovar table/handlers & registration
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
 * $Id: phy_txiqlocal_iov.c 875324 2026-06-27 15:08:12Z $
 */

#include <typedefs.h>
#include <phy_api.h>
#include <phy_txiqlocal.h>
#include <phy_txiqlocal_iov.h>

#include <wlc_iocv_types.h>
#include <wlc_iocv_reg.h>

#include <phy_dbg.h>

/* iovar table */

static const bcm_iovar_t phy_txiqlocal_iovars[] = {
#if (defined(WLTEST) && !defined(WLTEST_DISABLED)) || defined(ATE_BUILD)
	{"phy_txiqcc", IOV_PHY_TXIQCC,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER,  2*sizeof(int32)
	},
	{"phy_txlocc", IOV_PHY_TXLOCC,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_BUFFER, 6
	},
#endif

#if defined(WLTEST)
	{"phy_txiqcalidx", IOV_PHY_TXIQCALIDX, (IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
	{"phy_txiqcal_targettssi", IOV_PHY_TXIQCAL_TARGET_TSSI,
	(IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
	{"phy_txiqcal_tssisearch_en", IOV_PHY_TXIQCAL_TSSI_SEARCH_EN,
	(IOVF_GET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
	{"phy_txfdiqcal_en", IOV_PHY_TXIQCAL_FDIQCAL_EN,
	(IOVF_GET_UP | IOVF_SET_UP | IOVF_MFG), 0, IOVT_UINT32, 0},
#endif
	{NULL, 0, 0, 0, 0, 0}
};

#ifndef ALL_NEW_PHY_MOD
#include <wlc_phy_int.h>
#endif

static int
phy_txiqlocal_doiovar(void *ctx, uint32 aid,
	void *p, uint plen, void *a, uint alen, uint vsize, struct wlc_if *wlcif)
{
	int err = BCME_OK;
	int int_val = 0;
#if (defined(WLTEST) && !defined(WLTEST_DISABLED))|| defined(ATE_BUILD)
	phy_info_t *pi = (phy_info_t *)ctx;
#endif

	if (plen >= (uint)sizeof(int_val))
		bcopy(p, &int_val, sizeof(int_val));

	switch (aid) {
#if (defined(WLTEST) && !defined(WLTEST_DISABLED)) || defined(ATE_BUILD)
	case IOV_GVAL(IOV_PHY_TXIQCC):
	{
		/* int_val holds the -c <core> argument; defaults to 0 when omitted */
		if ((uint8)int_val >= PHYCORENUM(pi->pubpi->phy_corenum)) {
			err = BCME_BADARG;
			break;
		}
		phy_txiqlocal_txiqccget(pi, a, (uint8)int_val);
		break;
	}
	case IOV_SVAL(IOV_PHY_TXIQCC):
	{
		/* Buffer layout with -c <core>:
		 *   [int32 core][int32 a][int32 b]  (plen == 3*sizeof(int32))
		 * Without -c, old 2-int32 layout is accepted and core defaults to 0.
		 */
		uint8 core;
		void *coef_p;
		if (plen >= (uint)(3 * sizeof(int32))) {
			core   = (uint8)int_val;
			coef_p = (int32 *)p + 1;
		} else {
			core   = 0;
			coef_p = p;
		}
		if (core >= PHYCORENUM(pi->pubpi->phy_corenum)) {
			err = BCME_BADARG;
			break;
		}
		phy_txiqlocal_txiqccset(pi, coef_p, core);
		break;
	}
	case IOV_GVAL(IOV_PHY_TXLOCC):
	{
		/* int_val holds the -c <core> argument; defaults to 0 when omitted */
		if ((uint8)int_val >= PHYCORENUM(pi->pubpi->phy_corenum)) {
			err = BCME_BADARG;
			break;
		}
		phy_txiqlocal_txloccget(pi, a, (uint8)int_val);
		break;
	}
	case IOV_SVAL(IOV_PHY_TXLOCC):
	{
		/* Buffer layout with -c <core>:
		 *   [int32 core][di][dq][ei][eq][fi][fq]  (plen == sizeof(int32) + 6)
		 * Without -c, old 6-byte layout is accepted and core defaults to 0.
		 */
		uint8 core;
		void *coef_p;
		if (plen >= (uint)(sizeof(int32) + 6)) {
			core   = (uint8)int_val;
			coef_p = (uint8 *)p + sizeof(int32);
		} else {
			core   = 0;
			coef_p = p;
		}
		if (core >= PHYCORENUM(pi->pubpi->phy_corenum)) {
			err = BCME_BADARG;
			break;
		}
		phy_txiqlocal_txloccset(pi, coef_p, core);
		break;
	}
#endif

#if defined(WLTEST)
	case IOV_GVAL(IOV_PHY_TXIQCALIDX):
	{
		err = phy_txiqlocal_get_calidx(pi, (int32 *)a);
		break;
	}
	case IOV_SVAL(IOV_PHY_TXIQCALIDX):
	{
		err = phy_txiqlocal_set_calidx(pi, (int32)int_val);
		break;
	}
	case IOV_GVAL(IOV_PHY_TXIQCAL_TARGET_TSSI):
	{
		err = phy_txiqlocal_get_target_tssi(pi, (int32 *)a);
		break;
	}
	case IOV_SVAL(IOV_PHY_TXIQCAL_TARGET_TSSI):
	{
		err = phy_txiqlocal_set_target_tssi(pi, (int32)int_val);
		break;
	}
	case IOV_GVAL(IOV_PHY_TXIQCAL_TSSI_SEARCH_EN):
	{
		err = phy_txiqlocal_get_tssi_search_enable(pi, (int32 *)a);
		break;
	}
	case IOV_SVAL(IOV_PHY_TXIQCAL_TSSI_SEARCH_EN):
	{
		err = phy_txiqlocal_set_tssi_search_enable(pi, (int32)int_val);
		break;
	}
	case IOV_GVAL(IOV_PHY_TXIQCAL_FDIQCAL_EN):
	{
		err = phy_txiqlocal_get_fdiq_enable(pi, (int32 *)a);
		break;
	}
	case IOV_SVAL(IOV_PHY_TXIQCAL_FDIQCAL_EN):
	{
		err = phy_txiqlocal_set_fdiq_enable(pi, (int32)int_val);
		break;
	}
#endif
	default:
		err = BCME_UNSUPPORTED;
		break;
	}

	return err;
}

/* register iovar table to the system */
int
BCMATTACHFN(phy_txiqlocal_register_iovt)(phy_info_t *pi, wlc_iocv_info_t *ii)
{
	wlc_iovt_desc_t iovd;
#if defined(WLC_PATCH_IOCTL)
	wlc_iov_disp_fn_t disp_fn = IOV_PATCH_FN;
	bcm_iovar_t *patch_table = IOV_PATCH_TBL;
#else
	wlc_iov_disp_fn_t disp_fn = NULL;
	bcm_iovar_t* patch_table = NULL;
#endif /* WLC_PATCH_IOCTL */

	ASSERT(ii != NULL);

	wlc_iocv_init_iovd(phy_txiqlocal_iovars,
	                   NULL, NULL,
	                   phy_txiqlocal_doiovar, disp_fn, patch_table, pi,
	                   &iovd);

	return wlc_iocv_register_iovt(ii, &iovd);
}
