/*
 * Ultra High Reliability (802.11bn) (UHR) phy module implementation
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
 * $Id: phy_ac.c 858281 2025-07-10 14:13:10Z $
 */
#ifdef WL11BN

#include <phy_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <bcmutils.h>
#include <bcmendian.h>
#include <phy_dbg.h>
#include <phy_mem.h>
#include <phy_type_uhrcap.h>
#include <phy_uhrcap.h>
#include <phy_uhrcap_api.h>

/* module private states */
struct phy_uhrcap_info {
	phy_info_t *pi;			/* back pointer */
	phy_type_uhrcap_fns_t *fns;	/* PHY type specific implementation */
};

/* module private states memory layout */
typedef struct {
	phy_uhrcap_info_t uhr_info;
	phy_type_uhrcap_fns_t fns;
/* add other variable size variables here at the end */
} phy_uhrcap_mem_t;

/* function prototypes */

/* attach/detach */
phy_uhrcap_info_t *
BCMATTACHFN(phy_uhrcap_attach)(phy_info_t *pi)
{
	phy_uhrcap_info_t *uhr_info;
	PHY_TRACE(("%s\n", __FUNCTION__));

	/* allocate attach info storage */
	if ((uhr_info = phy_malloc(pi, sizeof(phy_uhrcap_mem_t))) == NULL) {
		PHY_ERROR(("%s: phy_malloc failed\n", __FUNCTION__));
		goto fail;
	}

	uhr_info->pi = pi;
	uhr_info->fns = &((phy_uhrcap_mem_t *)uhr_info)->fns;

	return uhr_info;

	/* error */
fail:
	phy_uhrcap_detach(uhr_info);
	return NULL;
}

void
BCMATTACHFN(phy_uhrcap_detach)(phy_uhrcap_info_t *uhr_info)
{
	phy_info_t *pi;
	PHY_TRACE(("%s\n", __FUNCTION__));

	if (uhr_info == NULL) {
		PHY_INFORM(("%s: null UHR module\n", __FUNCTION__));
		return;
	}

	pi = uhr_info->pi;
	phy_mfree(pi, uhr_info, sizeof(phy_uhrcap_mem_t));
}

/* register phy type specific implementations */
int
BCMATTACHFN(phy_uhrcap_register_impl)(phy_uhrcap_info_t *uhr_info,
	phy_type_uhrcap_fns_t *fns)
{
	PHY_TRACE(("%s\n", __FUNCTION__));
	*uhr_info->fns = *fns;

	return BCME_OK;
}

void
BCMATTACHFN(phy_uhrcap_unregister_impl)(phy_uhrcap_info_t *he_info)
{
	PHY_TRACE(("%s\n", __FUNCTION__));
}

/* Return PHY Cap as defined in 802.11bn spec. */
int
phy_uhrcap_fill_phycap_info(phy_info_t *pi, uhr_phy_cap_t *phycap)
{
	phy_uhrcap_info_t *uhrcap_info = pi->uhrcapi;
	phy_type_uhrcap_fns_t *fns = uhrcap_info->fns;

	bzero(phycap, sizeof(*phycap));

	if (fns->uhrcap_get_cap != NULL) {
		(fns->uhrcap_get_cap)(fns->ctx, phycap);
	}

	return BCME_OK;
}

bool
phy_uhrcap_get_maxnss_rx_snd_lebw80_cap(phy_info_t *pi)
{
	phy_uhrcap_info_t *uhrcap_info = pi->uhrcapi;
	phy_type_uhrcap_fns_t *fns = uhrcap_info->fns;
	bool maxnss_rx_snd_lebw80_cap = 0;
	PHY_TRACE(("uhrcap_get_maxnss_rx_snd_lebw80_cap_api\n"));
	if (fns->uhrcap_get_maxnss_rx_snd_lebw80_cap) {
		maxnss_rx_snd_lebw80_cap = (fns->uhrcap_get_maxnss_rx_snd_lebw80_cap)(fns->ctx);
	}
	return maxnss_rx_snd_lebw80_cap;
}

bool
phy_uhrcap_get_maxnss_rx_dlmu_lebw80_cap(phy_info_t *pi)
{
	phy_uhrcap_info_t *uhrcap_info = pi->uhrcapi;
	phy_type_uhrcap_fns_t *fns = uhrcap_info->fns;
	bool maxnss_rx_dlmu_lebw80_cap = 0;
	PHY_TRACE(("uhrcap_get_maxnss_rx_snd_lebw80_cap_api\n"));
	if (fns->uhrcap_get_maxnss_rx_dlmu_lebw80_cap) {
		maxnss_rx_dlmu_lebw80_cap = (fns->uhrcap_get_maxnss_rx_dlmu_lebw80_cap)(fns->ctx);
	}
	return maxnss_rx_dlmu_lebw80_cap;
}

bool
phy_uhrcap_get_maxnss_rx_snd_bw160_cap(phy_info_t *pi)
{
	phy_uhrcap_info_t *uhrcap_info = pi->uhrcapi;
	phy_type_uhrcap_fns_t *fns = uhrcap_info->fns;
	bool maxnss_rx_snd_bw160_cap = 0;
	PHY_TRACE(("uhrcap_get_maxnss_rx_snd_bw160_cap_api\n"));
	if (fns->uhrcap_get_maxnss_rx_snd_bw160_cap) {
		maxnss_rx_snd_bw160_cap = (fns->uhrcap_get_maxnss_rx_snd_bw160_cap)(fns->ctx);
	}
	return maxnss_rx_snd_bw160_cap;
}

bool
phy_uhrcap_get_maxnss_rx_dlmu_bw160_cap(phy_info_t *pi)
{
	phy_uhrcap_info_t *uhrcap_info = pi->uhrcapi;
	phy_type_uhrcap_fns_t *fns = uhrcap_info->fns;
	bool maxnss_rx_dlmu_bw160_cap = 0;
	PHY_TRACE(("uhrcap_get_maxnss_rx_dlmu_bw160_cap_api\n"));
	if (fns->uhrcap_get_maxnss_rx_dlmu_bw160_cap) {
		maxnss_rx_dlmu_bw160_cap = (fns->uhrcap_get_maxnss_rx_dlmu_bw160_cap)(fns->ctx);
	}
	return maxnss_rx_dlmu_bw160_cap;
}

bool
phy_uhrcap_get_maxnss_rx_snd_bw320_cap(phy_info_t *pi)
{
	phy_uhrcap_info_t *uhrcap_info = pi->uhrcapi;
	phy_type_uhrcap_fns_t *fns = uhrcap_info->fns;
	bool maxnss_rx_snd_bw320_cap = 0;
	PHY_TRACE(("uhrcap_get_maxnss_rx_snd_bw320_cap_api\n"));
	if (fns->uhrcap_get_maxnss_rx_snd_bw320_cap) {
		maxnss_rx_snd_bw320_cap = (fns->uhrcap_get_maxnss_rx_snd_bw320_cap)(fns->ctx);
	}
	return maxnss_rx_snd_bw320_cap;
}

bool
phy_uhrcap_get_maxnss_rx_dlmu_bw320_cap(phy_info_t *pi)
{
	phy_uhrcap_info_t *uhrcap_info = pi->uhrcapi;
	phy_type_uhrcap_fns_t *fns = uhrcap_info->fns;
	bool maxnss_rx_dlmu_bw320_cap = 0;
	PHY_TRACE(("uhrcap_get_maxnss_rx_dlmu_bw32_cap_api\n"));
	if (fns->uhrcap_get_maxnss_rx_dlmu_bw320_cap) {
		maxnss_rx_dlmu_bw320_cap = (fns->uhrcap_get_maxnss_rx_dlmu_bw320_cap)(fns->ctx);
	}
	return maxnss_rx_dlmu_bw320_cap;
}
#endif /* WL11BN */
