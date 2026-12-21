/*
 * Board calibration coeffient REFRESH module internal interface (to other modules)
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
 * $Id: phy_refresh.h $
 */

#ifndef _phy_refresh_h_
#define _phy_refresh_h_

#include <typedefs.h>
#include <phy_api.h>

/* forward declarations */
typedef struct phy_refresh_info phy_refresh_info_t;
typedef void phy_refresh_ctx_t;

/* string and accessor functions for 'refreshable'
 * nvram/srom data that survives attach
*/
#ifdef WL_PHY_REFRESH
#define BCMATTACHDATAREFRESHABLE(x) x
#define BCMATTACHFNREFRESHABLE(x)   x
#else
#define BCMATTACHDATAREFRESHABLE(x) BCMATTACHDATA(x)
#define BCMATTACHFNREFRESHABLE(x)   BCMATTACHFN(x)
#endif /* WL_PHY_REFRESH */

/* ******** interface for Refresh module ******** */

/* attach/detach */
phy_refresh_info_t *phy_refresh_attach(phy_info_t *pi);
void phy_refresh_detach(phy_refresh_info_t *);

/* ******** interface for other modules ******** */
typedef int (*phy_refresh_fn_t)(phy_refresh_ctx_t *ctx);

/*
 * Refresh callbacks execution order (not relevant).
 * Note: Keep the enums between 0 and 255!
 */
typedef enum phy_refresh_order {
	PHY_REFRESH_PWRDETECT,	/* TPC Pwr Detection parameters */
	PHY_REFRESH_RXGAINERR,	/* Rx-Gain-Error in misc */
	PHY_REFRESH_TREXTRALOSS, /* Extra t/r loss */
	PHY_REFRESH_HWRSSI,      /* HWRSSI offset and midgain */
	PHY_REFRESH_LAST	/* Marks end of list */
} phy_refresh_order_t;

/* External API for WL driver vs IOCTL. Returns BCME_XXXX. */
int phy_refresh_add_fn(phy_refresh_info_t *ii,
	phy_refresh_fn_t fn, phy_refresh_ctx_t *ctx,
	phy_refresh_order_t order);

/* refresh the phy nvram vars */
int phy_refresh(phy_info_t *pi, char *vars);
char* phy_refresh_vars(phy_info_t *pi);

#endif /* _phy_refresh_h_ */
