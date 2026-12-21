/*
 * DCCAL module implementation.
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
 * $Id: phy_dccal.c 850710 2025-01-20 05:55:52Z $
 */

#include <phy_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <bcmutils.h>
#include <phy_dbg.h>
#include <phy_mem.h>
#include <phy_init.h>
#include "phy_type_dccal.h"
#include <phy_dccal.h>

/* module private states */
struct phy_dccal_info {
	phy_info_t *pi;
	phy_type_dccal_fns_t *fns;
};

/* module private states memory layout */
typedef struct {
	phy_dccal_info_t info;
	phy_type_dccal_fns_t fns;
/* add other variable size variables here at the end */
} phy_dccal_mem_t;

/* local function declaration */
static bool phy_dccal_wd(phy_wd_ctx_t *ctx);

/* attach/detach */
phy_dccal_info_t *
BCMATTACHFN(phy_dccal_attach)(phy_info_t *pi)
{
	phy_dccal_info_t *info;
	phy_type_dccal_fns_t *fns;

	PHY_TRACE(("%s\n", __FUNCTION__));

	STATIC_ASSERT(sizeof(pi->dccalbuf) >= sizeof(phy_dccal_mem_t));
	info = (phy_dccal_info_t *)pi->dccalbuf;
	info->pi = pi;

	fns = &((phy_dccal_mem_t *)info)->fns;
	info->fns = fns;

	/* Register callbacks */

	/* register watchdog fn */
	if (phy_wd_add_fn(pi->wdi, phy_dccal_wd, info,
	                PHY_WD_PRD_1TICK, PHY_WD_1TICK_CALMGR,
	                PHY_WD_FLAG_DEF_SKIP | PHY_WD_FLAG_MCHAN_AWARE) != BCME_OK) {
		PHY_ERROR(("%s: phy_wd_add_fn failed\n", __FUNCTION__));
		goto fail;
	}

	return info;

	/* error */
fail:
	return NULL;
}

void
BCMATTACHFN(phy_dccal_detach)(phy_dccal_info_t *info)
{
	PHY_TRACE(("%s\n", __FUNCTION__));

	if (info == NULL) {
		PHY_INFORM(("%s: null dccal module\n", __FUNCTION__));
		return;
	}
}

/* register phy type specific implementations */
int
BCMATTACHFN(phy_dccal_register_impl)(phy_dccal_info_t *dccali, phy_type_dccal_fns_t *fns)
{

	PHY_TRACE(("%s\n", __FUNCTION__));

	*dccali->fns = *fns;

	return BCME_OK;
}

void
BCMATTACHFN(phy_dccal_unregister_impl)(phy_dccal_info_t *dccali)
{
	PHY_TRACE(("%s\n", __FUNCTION__));
}

/* watchdog callback */
static bool
phy_dccal_wd(phy_wd_ctx_t *ctx)
{
	phy_dccal_info_t *ci = (phy_dccal_info_t *)ctx;
	phy_type_dccal_fns_t *fns = ci->fns;

	if (fns->wd != NULL) {
		(fns->wd)(fns->ctx);
	}

	return TRUE;
}
