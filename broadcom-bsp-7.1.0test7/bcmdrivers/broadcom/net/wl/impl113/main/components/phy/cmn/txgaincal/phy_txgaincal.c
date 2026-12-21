/*
 * TX GAN TABLE CAL module implementation.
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
 */

#include <phy.h>
#include "phy_type_txgaincal.h"
#include <phy_rstr.h>
#include <phy_utils_var.h>
#include <phy_txgaincal.h>

#include <phy_mem.h>

/* module private states */
struct phy_txgaincal_priv_info {
	phy_info_t			*pi;		/* PHY info ptr */
	phy_type_txgaincal_fns_t	*fns;		/* Function ptr */
};

/* module private states memory layout */
typedef struct {
	phy_txgaincal_info_t		cmn_info;
	phy_type_txgaincal_fns_t	fns;
	phy_txgaincal_priv_info_t	priv;
} phy_txgaincal_mem_t;

/* local function declaration */

/* attach/detach */
phy_txgaincal_info_t *
BCMATTACHFN(phy_txgaincal_attach)(phy_info_t *pi)
{
	phy_txgaincal_mem_t	*mem;
	phy_txgaincal_info_t	*cmn_info = NULL;

	PHY_CAL(("phy_txgaincal_attach\n"));

	/* allocate attach info storage */
	if ((mem = phy_malloc(pi, sizeof(phy_txgaincal_mem_t))) == NULL) {
		PHY_ERROR(("phy_txgaincal_attach: phy_malloc failed\n"));
		goto fail;
	}

	/* Initialize params */
	cmn_info = &(mem->cmn_info);
	cmn_info->priv = &(mem->priv);
	cmn_info->priv->pi = pi;
	cmn_info->priv->fns = &(mem->fns);

	/* Register callbacks */

	return cmn_info;

	/* error */
fail:
	MODULE_DETACH(cmn_info, phy_txgaincal_detach);
	return NULL;
}

void
BCMATTACHFN(phy_txgaincal_detach)(phy_txgaincal_info_t *cmn_info)
{
	PHY_CAL(("phy_txgaincal_detach\n"));

	if (cmn_info == NULL) {
		PHY_INFORM(("phy_txgaincal_detach: null txgaincal module\n"));
		return;
	}

	phy_mfree(cmn_info->priv->pi, cmn_info, sizeof(phy_txgaincal_mem_t));
}

/* register phy type specific implementations */
int
BCMATTACHFN(phy_txgaincal_register_impl)(phy_txgaincal_info_t *cmn_info,
	phy_type_txgaincal_fns_t *fns)
{
	PHY_CAL(("phy_txgaincal_register_impl\n"));

	ASSERT(cmn_info);

	*cmn_info->priv->fns = *fns;

	return BCME_OK;
}

void
BCMATTACHFN(phy_txgaincal_unregister_impl)(phy_txgaincal_info_t *cmn_info)
{
	PHY_CAL(("phy_txgaincal_unregister_impl\n"));

	ASSERT(cmn_info);

	cmn_info->priv->fns = NULL;
}
