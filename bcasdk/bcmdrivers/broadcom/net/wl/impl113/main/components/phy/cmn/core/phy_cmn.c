/*
 * PHYComMoN module implementation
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
 * $Id: phy_cmn.c 850979 2025-01-24 09:50:51Z $
 */
#include <phy_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <bcmutils.h>
#include <phy_dbg.h>
#include <phy_mem.h>
#include <phy_cmn.h>
#include <phy_api.h>

struct phy_cmn_info {
	shared_phy_t	*sh;
	phy_info_t	*pi;
	uint8		num_d11_cores;
	uint16		phymode;

	/* Up/Down state (bitmap) of slices */
	uint32		slice_up_state;
};

phy_cmn_info_t *
BCMATTACHFN(phy_cmn_attach)(phy_info_t *pi)
{
	phy_cmn_info_t *cmn;
	shared_phy_t *sh;
	sh = pi->sh;

	if ((cmn = phy_malloc(pi, sizeof(phy_cmn_info_t))) == NULL) {
		PHY_ERROR(("wl%d: %s: out of memory, malloced %d bytes\n", sh->unit,
			__FUNCTION__, MALLOCED(sh->osh)));
		return NULL;
	}
	cmn->sh = sh;

	cmn->phymode = wlapi_get_phymode(sh->physhim);

	cmn->pi = pi;
	cmn->num_d11_cores++;

	PHY_INFORM(("\n*** wl%d: %s: cmn->pi = %p | num_d11_cores = %d phymode %d ***\n\n",
		sh->unit, __FUNCTION__, pi, cmn->num_d11_cores, cmn->phymode));

	return cmn;
}

void
BCMATTACHFN(phy_cmn_detach)(phy_cmn_info_t *cmn)
{
	shared_phy_t *sh;

	(void)sh;

	if (cmn == NULL)
		return;

	sh = cmn->sh;

	MFREE(sh->osh, cmn, sizeof(phy_cmn_info_t));
}

int
phy_cmn_register_obj(phy_cmn_info_t *ci, phy_obj_ptr_t *obj, phy_obj_type_t type)
{
	return BCME_OK;
}

phy_obj_ptr_t *
phy_cmn_find_obj(phy_cmn_info_t *ci, phy_obj_type_t type)
{
	return NULL;
}

void
phy_set_phymode(phy_info_t *pi, uint16 new_phymode)
{
	ASSERT(pi != NULL && pi->cmni != NULL);

	if (new_phymode == pi->cmni->phymode)
		return;

	pi->cmni->phymode = new_phymode;

	pi->phyinit_pending = TRUE;
}

uint16
phy_get_phymode(const phy_info_t *pi)
{
	ASSERT(pi != NULL && pi->cmni != NULL);

	return pi->cmni->phymode;
}

int
phy_numofcores(phy_info_t *pi)
{
	return pi->pubpi->phy_corenum;
}

uint
phy_get_sliceupstate(phy_cmn_info_t *ci)
{
	/* Return the bitmap with state info */
	return ci->slice_up_state;
}

int
phy_set_sliceupstate(phy_cmn_info_t *ci, uint sliceidx, bool state_up)
{
	/* Set/reset the right bit for the slice */
	if (state_up) {
		ci->slice_up_state |= (1 << sliceidx);
	} else {
		ci->slice_up_state &= ~(1 << sliceidx);
	}

	return BCME_OK;
}

uint8 (phy_bw_idx)(phy_info_t *pi)
{
	return phy_bw_idx_chanspec(pi->radio_chanspec);
}

uint8 (phy_bw_idx_chanspec)(chanspec_t chanspec)
{
	uint8 bw_idx = PHY_BW_20;
	if (CHSPEC_IS80(chanspec)) {
		bw_idx = PHY_BW_80;
	}
	else if (CHSPEC_IS160(chanspec)) {
		bw_idx = PHY_BW_160;
	}
#ifdef WL_BW320MHZ
	else if (CHSPEC_IS320(chanspec)) {
		bw_idx = PHY_BW_320;
	}
#endif
	else if (CHSPEC_IS40(chanspec)) {
		bw_idx = PHY_BW_40;
	} else if (CHSPEC_IS20(chanspec)) {
		bw_idx = PHY_BW_20;
	} else {
		/* malformed chanspec */
		ASSERT(FALSE);
	}

	return bw_idx;
}

phy_rfem_wlu_info_t
phy_get_rfem_wlu_info(phy_info_t *pi)
{
	ASSERT(pi != NULL && pi->cmni != NULL);
	return phy_rfem_get_info(pi);
}
