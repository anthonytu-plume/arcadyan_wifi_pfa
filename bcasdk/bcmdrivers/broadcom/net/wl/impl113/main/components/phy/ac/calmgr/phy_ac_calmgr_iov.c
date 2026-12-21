/*
 * ACPHY Calibration manager module implementation - iovar handlers & registration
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
 * $Id: phy_ac_calmgr_iov.c $
 */

#include <phy_ac_calmgr_iov.h>
#include <phy_ac_calmgr.h>
#include <wlc_iocv_reg.h>
#include <phy_ac_info.h>
#include <bcmstdlib_s.h>
/* iovar ids */
enum {
	IOV_PHY_CALTIMES = 1,
	IOV_PHY_DISABLE_CALS = 2,
	IOV_PHY_CAL_DISABLE_MASK = 3,
#if defined(WLTEST)
	IOV_PHYCAL_IND_TEMPDELTA = 4,
#endif
};

#if defined(WLTEST)
#define PHYCAL_NAME_BUFLEN 16
/* Buffer sized for the bigger of the two response shapes phycal_ind_tempdelta's
 * GET can return: a single phycal_tempdelta_resp_t, or (see PHYCAL_IDX_LIST
 * below) the full "<idx>: <NAME>" listing text.
 */
#define PHYCAL_IND_TEMPDELTA_BUFLEN 256
/* Sentinel cal_idx (out of the real PHYCAL_* range) that asks GET for the
 * full index/name listing instead of one cal's tempdelta - keeps this on the
 * single phycal_ind_tempdelta iovar instead of a second one, so wlu.c never
 * needs its own copy of enum PHYCAL_TYPES (phy_ac_calmgr_int.h) to print it.
 */
#define PHYCAL_IDX_LIST 0xff

/* phycal_ind_tempdelta's normal GET response - tempdelta value plus the
 * cal's name, so wlu.c can print both without a separate lookup iovar. Byte
 * layout only (not a shared typedef with wlu.c, same convention as the
 * packed cal_idx/tempdelta value its SET direction takes as input).
 */
typedef struct {
	int32 tempdelta;
	char name[PHYCAL_NAME_BUFLEN];
} phycal_tempdelta_resp_t;
#endif

/* Global instance to store timing data */
wl_phycaltime_info_t   g_phycaltime_info;

static const bcm_iovar_t phy_ac_calmgr_iovars[] = {
#if defined(WLTEST) || defined(BCMDBG)
	{"phy_caltimes", IOV_PHY_CALTIMES,
	(IOVF_GET_UP), 0, IOVT_BUFFER, sizeof(wl_phycaltime_info_t)},
#endif
	{"phy_disable_cals", IOV_PHY_DISABLE_CALS, 0, 0, IOVT_INT8, 0},
	{"phycal_disable_mask", IOV_PHY_CAL_DISABLE_MASK, 0, 0, IOVT_UINT16, 0},
#if defined(WLTEST)
	/* phycal_ind_tempdelta: combined get/set for a PHYCAL_* index's
	 * tempdelta threshold. GET: wl passes cal_idx as the input, gets back
	 * a phycal_tempdelta_resp_t (tempdelta value + cal name), or (cal_idx
	 * == PHYCAL_IDX_LIST) the full index/name listing text. SET: wl
	 * passes a packed value - low byte cal_idx, high byte the new
	 * tempdelta_for_cal (degrees C, 0 = disabled). The wlu.c command
	 * (see wlu.c) picks GET vs SET based on argument count, rather than
	 * relying on wl's generic "unrecognized name" fallback.
	 */
	{"phycal_ind_tempdelta", IOV_PHYCAL_IND_TEMPDELTA, 0, 0, IOVT_BUFFER,
	PHYCAL_IND_TEMPDELTA_BUFLEN},
#endif
	{NULL, 0, 0, 0, 0, 0}
};

/* This includes the auto generated ROM IOCTL/IOVAR patch handler C source file (if auto patching is
 * enabled). It must be included after the prototypes and declarations above (since the generated
 * source file may reference private constants, types, variables, and functions).
 */
#include <wlc_patch.h>

static int
phy_ac_calmgr_doiovar(void *ctx, uint32 aid,
	void *p, uint plen, void *a, uint alen, uint vsize, struct wlc_if *wlcif)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	phy_ac_calmgr_info_t *calmgri = pi->u.pi_acphy->calmgri;
	int32 int_val = 0;
	int32 *ret_int_ptr = (int32 *)a;
	int err = BCME_OK;

	BCM_REFERENCE(pi);
	if (plen >= (uint)sizeof(int_val))
		(void)memcpy_s(&int_val, sizeof(int_val), p, sizeof(int_val));

	switch (aid) {
#if defined(WLTEST) || defined(BCMDBG)
	case IOV_GVAL(IOV_PHY_CALTIMES):
		/* Copy the timing data to output buffer */
		(void)memcpy_s(a, sizeof(wl_phycaltime_info_t),
		&g_phycaltime_info, sizeof(g_phycaltime_info));
		if (g_phycaltime_info.last_cal_type == PHY_CALTYPE_MPHASE) {
			printf("Multiphase calibration total time%s: %u us\n",
			 g_phycaltime_info.mphase_active ? " (in progress)" : "",
			 g_phycaltime_info.mphase_total);
		} else {
			/* Singleshot calibration - print detailed timing information */
			printf("PHY Calibration Times (microseconds):\n");
			printf("  VCO Cal:                %u us\n", g_phycaltime_info.vcocal);
			printf("  AFE Cal:                %u us\n", g_phycaltime_info.afecal);
			printf("  TXIQLO Cal:             %u us\n", g_phycaltime_info.txiqlocal);
			printf("  TXIQCAL PRERXCAL:       %u us\n",
			 g_phycaltime_info.txiqcal_prerxcal);
			printf("  Idle TSSI Cal:          %u us\n", g_phycaltime_info.idle_tssi);
			printf("  DC Cal:                 %u us\n", g_phycaltime_info.dccal);
			printf("  RX FDIQ Cal:            %u us\n", g_phycaltime_info.rxfdiqcal);
			printf("  PAPD Cal:               %u us\n", g_phycaltime_info.papdcal);
			printf("  Total:                  %u us\n", g_phycaltime_info.total);
		}
		break;
#endif

	case IOV_GVAL(IOV_PHY_DISABLE_CALS): {
		err = phy_ac_calmgr_get_disable_cals(calmgri, ret_int_ptr);
		break;
	}
	case IOV_SVAL(IOV_PHY_DISABLE_CALS): {
		err = phy_ac_calmgr_set_disable_cals(calmgri, int_val);
		break;
	}
	case IOV_GVAL(IOV_PHY_CAL_DISABLE_MASK): {
		err = phy_ac_calmgr_get_phycal_disable_mask(calmgri, ret_int_ptr);
		break;
	}
	case IOV_SVAL(IOV_PHY_CAL_DISABLE_MASK): {
		err = phy_ac_calmgr_set_phycal_disable_mask(calmgri, int_val);
		break;
	}
#if defined(WLTEST)
	case IOV_GVAL(IOV_PHYCAL_IND_TEMPDELTA): {
		uint8 cal_idx = (uint8)int_val;

		if (cal_idx == PHYCAL_IDX_LIST) {
			err = phy_ac_calmgr_get_cal_names((char *)a, alen);
		} else {
			phycal_tempdelta_resp_t resp;

			bzero(&resp, sizeof(resp));
			if ((err = phy_ac_calmgr_get_tempdelta_for_cal(calmgri, cal_idx,
					&resp.tempdelta)) == BCME_OK) {
				(void)phy_ac_calmgr_get_cal_name(cal_idx, resp.name,
					sizeof(resp.name));
				(void)memcpy_s(a, alen, &resp, sizeof(resp));
			}
		}
		break;
	}
	case IOV_SVAL(IOV_PHYCAL_IND_TEMPDELTA): {
		uint8 cal_idx = (uint8)(int_val & 0xff);
		uint8 tempdelta = (uint8)((int_val >> 8) & 0xff);
		err = phy_ac_calmgr_set_tempdelta_for_cal(calmgri, cal_idx, tempdelta);
		break;
	}
#endif
	default:
#if defined(WLTEST) || defined(BCMDBG)
		err = BCME_UNSUPPORTED;
#else
		err = BCME_OK;
#endif
		break;
	}

	return err;
}

/* register iovar table to the system */
int
BCMATTACHFN(phy_ac_calmgr_register_iovt)(phy_info_t *pi, wlc_iocv_info_t *ii)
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

	wlc_iocv_init_iovd(phy_ac_calmgr_iovars,
	                   NULL, NULL,
	                   phy_ac_calmgr_doiovar, disp_fn, patch_table, pi,
	                   &iovd);

	return wlc_iocv_register_iovt(ii, &iovd);
}
