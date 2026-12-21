/*
 * RFEM (WSD) module internal interface (to other PHY modules).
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
 * $Id: phy_rfem.h 875975 2026-07-09 19:59:42Z $
 */

#ifndef _phy_rfem_h_
#define _phy_rfem_h_

#include <typedefs.h>
#include <phy_api.h>

/* Decoded JTAG parameters for non-BRCM FEMs (SROM20+ erfem_cfg).
 * erfem_valid=FALSE means erfem_cfg was absent/0xffff; WSD defaults apply instead. */
typedef struct {
	uint8 dt_width;          /* [3:0]:  DR shift register width */
	uint8 ir_width;          /* [7:4]:  IR shift register width */
	bool  write_after_read;  /* [8]:    FEM read also causes a write of the returned data */
	uint8 msb_cfg;           /* [10:9]: IR MSB encoding (0=rd/wr differ, others=always-1) */
} erfem_jtag_cfg_t;

typedef struct {
	/* FEMs with jtag control */
	int8  jtag_gpio;

	uint8 band;
	uint8 ver;
	uint8 pa_type;
	uint8 pa_minorrev;
	uint8 boardrev;
	bool regcheck_dis;

	/* rfemreg_cfg{2g,5g,6g} parsed fields */
	uint8 num_sb_regs;     /* bits[5:0]:  number of subband registers */
	uint8 num_common_regs; /* bits[11:6]: number of common registers */
	/* rfemreg_percore_cfg parsed fields */
	uint8 percore_numregs; /* #percore regs for this band (0 = no per-core tuning) */
	uint8 percore_cfg;     /* percore config for this band */

	/* Non-BRCM FEM JTAG config; erfem_valid=FALSE */
	bool erfem_valid;
	erfem_jtag_cfg_t erfem_jtag;
} rfem_srom_info_t;

/* forward declaration */
typedef struct phy_rfem_info phy_rfem_info_t;

#ifdef PHY_RFEM
/* attach/detach */
phy_rfem_info_t *phy_rfem_attach(phy_info_t *pi);
void phy_rfem_detach(phy_rfem_info_t *ri);
phy_rfem_wlu_info_t phy_rfem_get_info(phy_info_t *pi);
#endif /* PHY_RFEM */

#endif /* _phy_rfem_h_ */
