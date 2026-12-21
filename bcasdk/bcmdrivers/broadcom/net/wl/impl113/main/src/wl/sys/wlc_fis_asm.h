/*
 * FIS ASM code array selection headers for
 * Broadcom 802.11abg Networking Device Driver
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
 * $Id: wlc_fis_asm.h 864213 2025-11-17 18:48:08Z $
 */

#ifndef _WLC_FIS_ASM_H_
#define _WLC_FIS_ASM_H_

#include <typedefs.h>
#include <bcmdefs.h>
#include <wlc_types.h>

/*
 * ASM Load Addr : 0x28c00800
 * ASM Load Addr War: 0x28c00000 (for whole chip asm)
 * ASM Data addr : 0x28c04000 (each core) & 0x28c08000 (all cores)
*/

#define ASM_START_ADDR				0x28C00800
#define ASM_START_WAR_ADDR			0X28C00000
#define ASM_START_ADDR_REG_VAL			0x2
#define ASM_START_ADDR_REG_WAR_VAL		0x0

#define CORE_FIS_DATA_ADDR			0x28C04000
#define CORE_FIS_DATA_SIZE			(128 * 1024) /* bytes */

#define ALL_FIS_DATA_START_ADDR			0x28C08000
/* for all cores */
#define ALL_FIS_DATA_END_ADDR			0x28CAE2C0
/* without dig & pcie */
#define ALL_FIS_DATA_END_REDUCED_ADDR		0x28C9E480

#define ALL_FIS_DATA_SIZE \
	(ALL_FIS_DATA_END_REDUCED_ADDR - ALL_FIS_DATA_START_ADDR)

enum asm_core_type {
	NA = 0,
	PHY1PHY2 = 1,
	PHYRX1 = 2,
	PHYRX2 = 3,
	PHYRX4 = 4,
	D11MAC1 = 5,
	D11MAC2 = 6,
	PCIE = 7,
	AUXMAC = 8,
	AUXPHY = 9,
	CHIP = 10,
	CHIP_WO_AUX = 11,
	DIG = 12,
	LAST
};

extern int wlc_fis_asm_load(wlc_hw_info_t *wlc_hw, int core);
extern int wlc_fis_asm_read(wlc_hw_info_t *wlc_hw, int isFile);
extern int wlc_fis_asm_set_addr(wlc_hw_info_t *wlc_hw, uint32 start_addr);
extern int wlc_fis_asm_set_addr_reg1(wlc_hw_info_t *wlc_hw, int regval);
extern int wlc_fis_asm_set_addr_reg2(wlc_hw_info_t *wlc_hw, int regval);
extern void wlc_fis_asm_get_addr(wlc_hw_info_t *wlc_hw);
extern void wlc_fis_asm_get_asm_core_type(wlc_hw_info_t *wlc_hw);
extern int wlc_fis_asm_cur_asm(wlc_hw_info_t *wlc_hw);
extern void wlc_fis_asm_get_cur_asm_addr(wlc_hw_info_t *wlc_hw, uint32 *addr, uint32 *len);
#endif /* WLC_FIS_ASM_H_ */
