/*
 * ACPHY Prephy modules implementation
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
 * $Id: phy_ac_prephy.c 876681 2026-07-30 00:58:14Z $
 */

#include <phy_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <phy_dbg.h>
#include <phy_mem.h>
#include <phy_prephy.h>
#include <phy_prephy_api.h>
#include "phy_type_prephy.h"
#include <phy_ac.h>
#include <phy_ac_info.h>
#include <phy_ac_prephy.h>
#include <wlc_phy_int.h>
/* ************************ */
/* Modules used by this module */
/* ************************ */
#include <wlc_phyreg_ac.h>

#include <phy_utils_reg.h>
#include <phy_utils_var.h>
#include <phy_rstr.h>
#include <bcmdevs.h>

/* preattachphy with nopi phy reg accessor macros */
#define _PHY_REG_READ_PREPHY(pi, regs, reg)	phy_utils_read_phyreg_nopi(pi, regs, reg)

#define READ_PHYREG_PREPHY(pi, regs, reg) \
	_PHY_REG_READ_PREPHY(pi, regs, ACPHY_##reg(pi))

#define READ_PHYREGFLD_PREPHY(pi, regs, reg, field)				\
	((READ_PHYREG_PREPHY(pi, regs, reg)					\
	 & ACPHY_##reg##_##field##_##MASK(pi)) >>	\
	 ACPHY_##reg##_##field##_##SHIFT(pi))

#define WRITE_PHYREG_PREPHY(pi, regs, addr, val) \
	phy_utils_write_phyreg_nopi(pi, regs, ACPHY_##addr(pi), val)

#define PHYREGFLD_SHIFT_PREPHY(pi, reg, field) \
	ACPHY_##reg##_##field##_##SHIFT(pi)

uint32
phy_ac_prephy_caps(prephy_info_t *pi, uint32 *pacaps)
{
	int ret = BCME_OK;

	ASSERT(pacaps);

	*pacaps = READ_PHYREGFLD_PREPHY(pi, pi->regs, PhyCapability0, Support5GHz) ?
		PHY_PREATTACH_CAP_SUP_5G : 0;

	*pacaps |= READ_PHYREGFLD_PREPHY(pi, pi->regs, PhyInternalCapability1, Support2GHz) ?
		PHY_PREATTACH_CAP_SUP_2G : 0;

	/* let the PHY slice hardware capability be the only decider: 6G is only
	 * supported alongside 5G, never alongside 2G-only
	 */
	if (*pacaps & PHY_PREATTACH_CAP_SUP_5G) {
		*pacaps |= PHY_PREATTACH_CAP_SUP_6G;
	}

	return ret;
}
