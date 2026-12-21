/*
 * REFRESH control module implementation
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
 * $Id: phy_refresh.c $
 */

#include <phy_cfg.h>
#include <typedefs.h>
#include <bcmutils.h>
#include <phy_dbg.h>
#include <phy_mem.h>
#include <phy_api.h>
#include "phy_refresh_cfg.h"
#include <phy_refresh.h>
#include <phy_cmn.h>

#ifdef WL_PHY_REFRESH

/* callback registry entry */
typedef struct {
	phy_refresh_fn_t fn;
	phy_refresh_ctx_t *ctx;
} phy_refresh_reg_t;

/* module private states */
struct phy_refresh_info {
	phy_info_t *pi;
	/* callback registry */
	uint16 reg_sz;
	uint16 reg_cnt;
	uint8 *reg_order;
	phy_refresh_reg_t *reg_tbl;
	uint16 reg_refresh;	/* start index of 'refresh' callback entries
				 * (from reg_refresh  to reg_cnt - 1 inclusive)
				 */
	char *refresh_vars;	/* tmp buffer pointer point to the new phy vars */
};

/* module private states memory layout */
typedef struct {
	phy_refresh_info_t info;
	/* use parallel tables to save a bit memory by eliminating padding */
	uint8 order[PHY_REFRESH_CB_REG_SZ];
	phy_refresh_reg_t reg[PHY_REFRESH_CB_REG_SZ];
} phy_refresh_mem_t;

/* local prototypes */
int phy_refresh_invoke_fns(phy_refresh_info_t *ri);

/* attach/detach */
phy_refresh_info_t *
BCMATTACHFN(phy_refresh_attach)(phy_info_t *pi)
{
	phy_refresh_info_t *rinfo;
	PHY_TRACE(("%s\n", __FUNCTION__));

	/* allocate attach refresh storage */
	if ((rinfo = phy_malloc(pi, sizeof(phy_refresh_mem_t))) == NULL) {
		PHY_ERROR(("%s: refresh: phy_malloc failed\n", __FUNCTION__));
	} else {
		rinfo->pi = pi;
		rinfo->reg_sz = PHY_REFRESH_CB_REG_SZ;
		rinfo->reg_order = ((phy_refresh_mem_t *)rinfo)->order;
		rinfo->reg_tbl = ((phy_refresh_mem_t *)rinfo)->reg;
	}

	return rinfo;
}

void
BCMATTACHFN(phy_refresh_detach)(phy_refresh_info_t *rinfo)
{
	phy_info_t *pi;
	PHY_TRACE(("%s\n", __FUNCTION__));
	if (rinfo == NULL)
		return;
	pi = rinfo->pi;
	phy_mfree(pi, rinfo, sizeof(phy_refresh_mem_t));
}

/* invoke refresh callbacks */
int
phy_refresh_invoke_fns(phy_refresh_info_t *ri)
{
	uint i;
	int err = BCME_OK;
	PHY_TRACE(("%s\n", __FUNCTION__));

	for (i = 0; i < ri->reg_refresh; i ++) {
		ASSERT(ri->reg_tbl[i].fn != NULL);
		if ((err = (ri->reg_tbl[i].fn)(ri->reg_tbl[i].ctx)) != BCME_OK) {
			PHY_TRACE(("%s: callback %p returns error %d\n",
			           __FUNCTION__, ri->reg_tbl[i].fn, err));
			return err;
		}
	}

	return BCME_OK;
}

/* add refresh callback entry */
int
BCMATTACHFN(phy_refresh_add_fn)(phy_refresh_info_t *ri, phy_refresh_fn_t fn, phy_refresh_ctx_t *ctx,
	phy_refresh_order_t order)
{
	uint i;

	PHY_TRACE(("%s\n", __FUNCTION__));

	if (ri->reg_cnt == ri->reg_sz) {
		PHY_ERROR(("%s: too many callbacks\n", __FUNCTION__));
		return BCME_NORESOURCE;
	}

	ASSERT(fn != NULL);

	/* linear search the registered callbacks table */
	for (i = 0; i < ri->reg_refresh; i ++) {
		/* insert it right at here */
		if (order == ri->reg_order[i] ||
		    ((i == 0 || order > ri->reg_order[i - 1]) && order <= ri->reg_order[i])) {
			PHY_TRACE(("%s: insert %u\n", __FUNCTION__, i));
			break;
		}
	}
	/* insert at after all existing entries when i == reg_refresh */
	if (i == ri->reg_refresh) {
		PHY_TRACE(("%s: append %u\n", __FUNCTION__, i));
	}

	/* move refresh callbacks down by 1 entry */
	if (i < ri->reg_cnt) {
		memmove(&ri->reg_order[i + 1], &ri->reg_order[i],
		        (ri->reg_cnt - i) * sizeof(*ri->reg_order));
		memmove(&ri->reg_tbl[i + 1], &ri->reg_tbl[i],
		        (ri->reg_cnt - i) * sizeof(*ri->reg_tbl));
	}

	/* populate the entry */
	ri->reg_order[i] = order;
	ri->reg_tbl[i].fn = fn;
	ri->reg_tbl[i].ctx = ctx;

	ri->reg_cnt ++;
	ri->reg_refresh ++;

	return BCME_OK;
}

/* refresh the phy nvram vars */
int phy_refresh(phy_info_t *pi, char *vars)
{
	int err;
#if defined(BCM_RECLAIM)
	/* Phy Refresh reprograms board AFE coefficients during runtime allowing a
	  * tri-radio AP to change, for example, from 2G+5G+6G into 2G+split band(6G+6G).
	  * Because Refresh is applied after Reclaim, get reclaim-enabled status
	  */
	bool reclaim_enb = NVRAM_RECLAIM_ENAB();
#endif /* BCM_RECLAIM */

	PHY_TRACE(("wl%u:%s:vars:%p up:%u init_in_prog:%u\n",
		pi->sh->unit, __FUNCTION__,  vars,
		pi->sh->up, pi->init_in_progress));

	if (pi->sh->up)
		return BCME_NOTDOWN;
	if (pi->init_in_progress == TRUE)
		return BCME_NOTREADY;

	pi->refreshi->refresh_vars = vars;

#if defined(BCM_RECLAIM)
	/*  Because Refresh is applied after Reclaim, we need to bypass Reclaim's
	  * traditional safety checks to avoid asserts and traps.
	  * This is permissible because Refresh has its own nvram-buffering infrastructure,
	  * and will not access Reclaimed code.  (See, e.g., input parameter "vars" and
	  * BCMATTACHFNREFRESHABLE).
	  *
	  * Temporarily disable Reclaim safety checks in NVRAM_RECLAIM_CHECK()
	  */
	NVRAM_RECLAIM_ENAB() = FALSE;
#endif /* BCM_RECLAIM */

	err = phy_refresh_invoke_fns(pi->refreshi);
	PHY_TRACE(("wl%u:%s: invoke fns returns %u\n", pi->sh->unit, __FUNCTION__, err));
	UNUSED_PARAMETER(err);  // set-but-unused warning

#if defined(BCM_RECLAIM)
	/* Restore prior safety checks */
	NVRAM_RECLAIM_ENAB() = reclaim_enb;
#endif /* BCM_RECLAIM */

	pi->refreshi->refresh_vars = NULL;
	return BCME_OK;
}

char *
phy_refresh_vars(phy_info_t *pi)
{
	if (pi && pi->refreshi) {
		return pi->refreshi->refresh_vars;
	} else {
		return NULL;
	}
}

#endif // WL_PHY_REFRESH
