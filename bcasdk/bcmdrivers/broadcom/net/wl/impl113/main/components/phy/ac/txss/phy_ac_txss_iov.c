/*
 * ACPHY TXSS/TXSHAPER module implementation - iovar handlers & registration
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
 * $Id: phy_ac_txss_iov.c 871907 2026-05-05 01:14:05Z $
 */

#include <phy_ac_txss_iov.h>
#include <phy_ac_txss.h>
#include <wlc_iocv_reg.h>
#include <phy_ac_info.h>

/* iovar ids */
enum {
	IOV_PHY_TXSHAPER = 1,
	IOV_PHY_TXFDSS = 2,
	IOV_PHY_TXSHAPER_NOOP = 3,
	IOV_PHY_TXSHAPER_TWO_SIDED = 4,
	IOV_PHY_TXSHAPER_BANDEDGE = 5
};

static const bcm_iovar_t phy_ac_txss_iovars[] = {
	{"phy_txshaper", IOV_PHY_TXSHAPER,
	IOVF_SET_DOWN, 0, IOVT_UINT32, 0},
	{"phy_txshaper_noop", IOV_PHY_TXSHAPER_NOOP,
	IOVF_SET_DOWN, 0, IOVT_BUFFER, 2 * sizeof(int32)},
	{"phy_txshaper_two_sided", IOV_PHY_TXSHAPER_TWO_SIDED,
	IOVF_SET_DOWN, 0, IOVT_INT32, 0},
	{"phy_txshaper_bandedge", IOV_PHY_TXSHAPER_BANDEDGE,
	IOVF_SET_DOWN, 0, IOVT_INT32, 0},
#if defined(WL11BN)
	{"phy_txfdss", IOV_PHY_TXFDSS,
	IOVF_SET_DOWN, 0, IOVT_UINT32, 0},
#endif /* WL11BN */
	{NULL, 0, 0, 0, 0, 0}
};

static int
phy_ac_txss_doiovar(void *ctx, uint32 aid,
	void *p, uint plen, void *a, uint alen, uint vsize, struct wlc_if *wlcif);

/* This includes the auto generated ROM IOCTL/IOVAR patch handler C source file (if auto patching is
 * enabled). It must be included after the prototypes and declarations above (since the generated
 * source file may reference private constants, types, variables, and functions).
 */
#include <wlc_patch.h>

static int
phy_ac_txss_doiovar(void *ctx, uint32 aid,
	void *p, uint plen, void *a, uint alen, uint vsize, struct wlc_if *wlcif)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	int32 int_val = 0;
	int err = BCME_OK;
	int32 *ret_int_ptr = (int32 *)a;
	phy_ac_chanmgr_info_t *chanmgri = pi->u.pi_acphy->chanmgri;
	phy_ac_info_t *aci = pi->u.pi_acphy;

	BCM_REFERENCE(pi);
	BCM_REFERENCE(ret_int_ptr);
	BCM_REFERENCE(chanmgri);
	BCM_REFERENCE(aci);

	if (plen >= (uint)sizeof(int_val))
		bcopy(p, &int_val, sizeof(int_val));

	switch (aid) {
#if defined(WLC_TXSHAPER)
		case IOV_SVAL(IOV_PHY_TXSHAPER): {
			*ret_int_ptr = phy_ac_txss_txshaper_force_iov(aci->txssi, TRUE, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_TXSHAPER): {
			*ret_int_ptr = phy_ac_txss_txshaper_force_iov(aci->txssi, FALSE, 0);
			break;
		}
		case IOV_SVAL(IOV_PHY_TXSHAPER_NOOP): {
			int32 *buf = (int32 *)p;
			if (plen < 2 * sizeof(int32)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			*ret_int_ptr = phy_ac_txss_txshaper_noop_force_iov(aci->txssi, TRUE,
				buf[0], buf[1]);
			break;
		}
		case IOV_GVAL(IOV_PHY_TXSHAPER_NOOP): {
			int32 *buf = (int32 *)p;
			if (plen < sizeof(int32)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			*ret_int_ptr = phy_ac_txss_txshaper_noop_force_iov(aci->txssi, FALSE,
				0, buf[0]);
			break;
		}
		case IOV_SVAL(IOV_PHY_TXSHAPER_TWO_SIDED): {
			*ret_int_ptr = phy_ac_txss_txshaper_two_sided_force_iov(aci->txssi, TRUE,
				int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_TXSHAPER_TWO_SIDED): {
			*ret_int_ptr = phy_ac_txss_txshaper_two_sided_force_iov(aci->txssi, FALSE,
				0);
			break;
		}
		case IOV_SVAL(IOV_PHY_TXSHAPER_BANDEDGE): {
			*ret_int_ptr = phy_ac_txss_txshaper_bandedge_force_iov(aci->txssi, TRUE,
				int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_TXSHAPER_BANDEDGE): {
			*ret_int_ptr = phy_ac_txss_txshaper_bandedge_force_iov(aci->txssi, FALSE,
				0);
			break;
		}
#endif /* WLC_TXSHAPER */
#if defined(WL11BN)
		case IOV_SVAL(IOV_PHY_TXFDSS): {
			*ret_int_ptr = phy_ac_txss_fdss_force_iov(aci->txssi, TRUE, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_TXFDSS): {
			*ret_int_ptr = phy_ac_txss_fdss_force_iov(aci->txssi, FALSE, 0);
			break;
		}
#endif /* WL11BN */
		default:
			err = BCME_UNSUPPORTED;
			break;
	}

	return err;
}

/* register iovar table to the system */
int
BCMATTACHFN(phy_ac_txss_register_iovt)(phy_info_t *pi, wlc_iocv_info_t *ii)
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

	wlc_iocv_init_iovd(phy_ac_txss_iovars,
	                   NULL, NULL,
	                   phy_ac_txss_doiovar, disp_fn, patch_table, pi,
	                   &iovd);

	return wlc_iocv_register_iovt(ii, &iovd);
}
