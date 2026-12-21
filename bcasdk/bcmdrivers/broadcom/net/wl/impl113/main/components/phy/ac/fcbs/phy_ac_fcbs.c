/*
 * ACPHY FCBS module implementation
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
 * $Id: phy_ac_fcbs.c 872938 2026-05-21 13:27:25Z $
 */

#include <phy_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <phy_dbg.h>
#include <phy_mem.h>
#include "phy_type_fcbs.h"
#include <phy_ac.h>
#include <phy_ac_fcbs.h>

/* ************************ */
/* Modules used by this module */
/* ************************ */
#include <phy_utils_reg.h>
#include <phy_utils_channel.h>
#include <phy_utils_math.h>
#include <wlc_phy_shim.h>

/* time to spinwait while waiting for the FCBS
 * switch trigger bit to go low after FCBS
 */
#define ACPHY_SPINWAIT_FCBS_SWITCH 2000
#define ACPHY_FCBS_PHYTBL16_LEN 400

typedef struct _acphy_fcbs_info {
	uint16 phytbl16_buf_ChanA[ACPHY_FCBS_PHYTBL16_LEN];
	uint16 phytbl16_buf_ChanB[ACPHY_FCBS_PHYTBL16_LEN];
} acphy_fcbs_info;

/* module private states */
struct phy_ac_fcbs_info {
	phy_info_t			*pi;
	phy_ac_info_t		*aci;
	phy_fcbs_info_t		*cmn_info;
	acphy_fcbs_info     *ac_fcbs;
};

/* local functions */
#ifdef ENABLE_FCBS
static bool phy_ac_fcbs_fcbs(phy_type_fcbs_ctx_t *ctx, int chanidx);
static bool phy_ac_fcbs_postfcbs(phy_type_fcbs_ctx_t *ctx, int chanidx);
static bool phy_ac_fcbs_prefcbs(phy_type_fcbs_ctx_t *ctx, int chanidx);
static uint16 phy_ac_fcbs_channelindicator_obtain(phy_type_fcbs_ctx_t *ctx);
static int phy_ac_fcbs_iov_set(phy_type_fcbs_ctx_t *ctx, bool val);
static int phy_ac_fcbs_iov_get(phy_type_fcbs_ctx_t *ctx, int32 *fcbs);
static int phy_ac_fcbs_iov_arm_get(phy_type_fcbs_ctx_t *ctx, chanspec_t chanspec, int chanidx);
static int phy_ac_fcbs_iov_exit(phy_type_fcbs_ctx_t *ctx);
#endif /* ENABLE_FCBS */

/* register phy type specific implementation */
phy_ac_fcbs_info_t *
BCMATTACHFN(phy_ac_fcbs_register_impl)(phy_info_t *pi, phy_ac_info_t *aci,
	phy_fcbs_info_t *cmn_info)
{
	phy_ac_fcbs_info_t *ac_info;
	phy_type_fcbs_fns_t fns;
	acphy_fcbs_info     *ac_fcbs = NULL;

	PHY_TRACE(("%s\n", __FUNCTION__));

	/* allocate all storage together */
	if ((ac_info = phy_malloc(pi, sizeof(phy_ac_fcbs_info_t))) == NULL) {
		PHY_ERROR(("%s: phy_malloc failed\n", __FUNCTION__));
		goto fail;
	}
	if ((ac_fcbs = phy_malloc(pi, sizeof(acphy_fcbs_info))) == NULL) {
		PHY_ERROR(("%s: phy_malloc ac_fcbs failed\n", __FUNCTION__));
		goto fail;
	}
	ac_info->pi = pi;
	ac_info->aci = aci;
	ac_info->cmn_info = cmn_info;
	ac_info->ac_fcbs = ac_fcbs;

	/* register PHY type specific implementation */
	bzero(&fns, sizeof(fns));
	fns.ctx = ac_info;
#ifdef ENABLE_FCBS
	fns.channelindicator_obtain = phy_ac_fcbs_channelindicator_obtain;
	fns.iov_set = phy_ac_fcbs_iov_set;
	fns.iov_get = phy_ac_fcbs_iov_get;
	fns.iov_arm_get = phy_ac_fcbs_iov_arm_get;
	fns.iov_exit = phy_ac_fcbs_iov_exit;
#else
	pi->HW_FCBS = FALSE;
#endif /* ENABLE_FCBS */

	if (phy_fcbs_register_impl(cmn_info, &fns) != BCME_OK) {
		PHY_ERROR(("%s: phy_fcbs_register_impl failed\n", __FUNCTION__));
		goto fail;
	}

	return ac_info;

	/* error handling */
fail:
	if (ac_fcbs != NULL)
		phy_mfree(pi, ac_fcbs, sizeof(acphy_fcbs_info));

	if (ac_info != NULL)
		phy_mfree(pi, ac_info, sizeof(phy_ac_fcbs_info_t));
	return NULL;
}

void
BCMATTACHFN(phy_ac_fcbs_unregister_impl)(phy_ac_fcbs_info_t *ac_info)
{
	phy_info_t *pi;
	phy_fcbs_info_t *cmn_info;

	ASSERT(ac_info);
	pi = ac_info->pi;
	cmn_info = ac_info->cmn_info;

	PHY_TRACE(("%s\n", __FUNCTION__));

	/* unregister from common */
	phy_fcbs_unregister_impl(cmn_info);

	phy_mfree(pi, ac_info->ac_fcbs, sizeof(acphy_fcbs_info));

	phy_mfree(pi, ac_info, sizeof(phy_ac_fcbs_info_t));
}

/* ********************************************* */
/*				Internal Definitions					 */
/* ********************************************* */
#ifdef ENABLE_FCBS

/* PHY specific on-chip RAM offset of the FCBS cache */
#define FCBS_ACPHY_TMPLRAM_STARTADDR	0x1000

/* PHY specific shmem locations for specifying the length
 * of radio reg cache, phytbl cache, phyreg cache
 */
#define M_FCBS_ACPHY_PHYTBL16(x)		(M_FCBS_BLK(x) + 2)
#define M_FCBS_ACPHY_PHYTBL32(x)		(M_FCBS_BLK(x) + 4)
#define M_FCBS_ACPHY_PHYREG(x)		(M_FCBS_BLK(x) + 6)

bool
wlc_phy_prefcbsinit_acphy(phy_info_t *pi, int chanidx)
{
	MOD_PHYREG(pi, ChannelSwitch, ChannelIndicator, (uint16)chanidx);
	return TRUE;
}

static bool
phy_ac_fcbs_prefcbs(phy_type_fcbs_ctx_t *ctx, int chanidx)
{
	ASSERT(FALSE); /* BCM2069_ID is not supported anymore */

	return TRUE;
}

static bool
phy_ac_fcbs_postfcbs(phy_type_fcbs_ctx_t *ctx, int chanidx)
{
	return TRUE;
	/* Nothing to do right now */
}

static bool
phy_ac_fcbs_fcbs(phy_type_fcbs_ctx_t *ctx, int chanidx)
{
	uint16 chanspec;
	phy_ac_fcbs_info_t *info = (phy_ac_fcbs_info_t *)ctx;
	phy_info_t *pi = info->pi;
	phy_info_acphy_t *pi_ac = pi->u.pi_acphy;

	MOD_PHYREG(pi, ChannelSwitch, ChannelIndicator, (uint16)chanidx);
	MOD_PHYREG(pi, ChannelSwitch, VCO_cal_reqd, 0x1);
	MOD_PHYREG(pi, ChannelSwitch, SwitchTrigger, 0x1);
	SPINWAIT(READ_PHYREG(pi, ChannelSwitch) &
	        (0x1 << ACPHY_ChannelSwitch_SwitchTrigger_SHIFT(pi)),
		ACPHY_SPINWAIT_FCBS_SWITCH);
	if ((READ_PHYREG(pi, ChannelSwitch) &
			(0x1 << ACPHY_ChannelSwitch_SwitchTrigger_SHIFT(pi)))) {
		PHY_FATAL_ERROR_MESG((" %s: SPINWAIT ERROR : FCBS ch switch failed \n",
				__FUNCTION__));
		PHY_FATAL_ERROR(pi, PHY_RC_FCBS_CHSW_FAILED);
	}

	/* Set bandwidth bits in the SI Core flags, which is not cached.
	 * Some radio control lines are set after reset2rx with correct bandwidth bits.
	 * PHY seems to be a weird state after switch and we need rset CCA
	 */
	chanspec = pi->phy_fcbs->chanspec[chanidx];
	if (pi_ac->curr_bw != CHSPEC_BW(chanspec)) {
		pi_ac->curr_bw = CHSPEC_BW(chanspec);
		wlapi_bmac_bw_set(pi->sh->physhim, CHSPEC_BW(chanspec));
	}

	wlc_phy_resetcca_acphy(pi);
	wlc_phy_force_rfseq_acphy(pi, ACPHY_RFSEQ_RESET2RX);

	return TRUE;
}

static uint16
phy_ac_fcbs_channelindicator_obtain(phy_type_fcbs_ctx_t *ctx)
{
	phy_ac_fcbs_info_t *info = (phy_ac_fcbs_info_t *)ctx;
	phy_info_t *pi = info->pi;

	return READ_PHYREGFLD(pi, ChannelSwitch, ChannelIndicator);
}

static int
phy_ac_fcbs_iov_set(phy_type_fcbs_ctx_t *ctx, bool val)
{
	phy_ac_fcbs_info_t *info = (phy_ac_fcbs_info_t *)ctx;
	phy_info_t *pi = info->pi;

	pi->FCBS = val;
	return BCME_OK;
}

static int
phy_ac_fcbs_iov_get(phy_type_fcbs_ctx_t *ctx, int32 *fcbs)
{
	phy_ac_fcbs_info_t *info = (phy_ac_fcbs_info_t *)ctx;
	phy_info_t *pi = info->pi;

	*fcbs = pi->FCBS;
	return BCME_OK;
}

static int
phy_ac_fcbs_iov_arm_get(phy_type_fcbs_ctx_t *ctx, chanspec_t chanspec, int chanidx)
{
	phy_ac_fcbs_info_t *info = (phy_ac_fcbs_info_t *)ctx;
	phy_info_t *pi = info->pi;

	wlc_phy_fcbs_arm(pi, chanspec, chanidx);
	return BCME_OK;
}

static int
phy_ac_fcbs_iov_exit(phy_type_fcbs_ctx_t *ctx)
{
	phy_ac_fcbs_info_t *info = (phy_ac_fcbs_info_t *)ctx;
	phy_info_t *pi = info->pi;

	wlc_phy_fcbs_exit(pi);
	return BCME_OK;
}

/* ********************************************* */
/*				External Definitions					*/
/* ********************************************* */

#endif /* ENABLE_FCBS */
