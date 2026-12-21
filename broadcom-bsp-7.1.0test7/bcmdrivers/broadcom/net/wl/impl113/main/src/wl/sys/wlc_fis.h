/*
 * FIS dump function headers for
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
 * $Id: wlc_fis.h 864213 2025-11-17 18:48:08Z $
 */

#ifndef WLC_FIS_DUMP_H_
#define WLC_FIS_DUMP_H_

#include <wlc_types.h>
#include <wlc_iocv_types.h>

#define FIS_DONE_DELAY_ONE_SEC	(1000u * 1000u)
#define FIS_DONE_DELAY_DEFAULT	(3u * FIS_DONE_DELAY_ONE_SEC)
#define FIS_DONE_DELAY_MAX	20u

#define FIS_TRIG_DEFER_DELAY	(500u * 1000u)
#define FIS_TRIG_DEFER_LOOP	14u

/* Module states */
struct wlc_fis_info {
	wlc_hw_info_t *wlc_hw;
	int fis_status;
	int cur_asm;
	int cur_asm_len;
	uint32 cur_asm_addr;
	int ctrl_reg1;
	int ctrl_reg2;
	uint delay;
};

enum fis_cur_status {
	/* no any configuration */
	SR_NOT_INIT_YET = 0,
	/* disabled before asm load */
	SR_DISABLED = 1,
	/* asm_download */
	SR_ASM_LOAD = 2,
	/* asm load and SR enable */
	SR_ENABLED = 3,
	/* FIS triggered */
	SR_FIS_TRIG = 4,
	/* Reset done  */
	SR_FIS_RESET = 5
};

/* Trigger type - can add more types */
enum fis_trig_type {
	PMU_FIS_TRIGGER = 0,
	PCIE_FIS_TRIGGER = 1,
	MAC_FIS_TRIGGER = 2,
	PHY_FIS_TRIGGER = 3,
	MAX_FIS_TRIGGER
};

extern bool wlc_fis_is_fis_supported(wlc_hw_info_t *wlc_hw);
extern int wlc_fis_sr_init(wlc_hw_info_t *wlc_hw);
extern int wlc_fis_enable_sreng(wlc_hw_info_t *wlc_hw);
extern int wlc_fis_trigger(wlc_hw_info_t *wlc_hw, int trigger_type);
extern int wlc_fis_reset(wlc_hw_info_t *wlc_hw);
extern int wlc_fis_ucode_stop(wlc_hw_info_t *wlc_hw);
extern int wlc_fis_init(wlc_hw_info_t *wlc_hw);
extern void wlc_fis_deinit(wlc_hw_info_t *wlc_hw);
extern int wlc_fis_data_read(wlc_hw_info_t *wlc, uint32 size);
extern bool wlc_fis_is_triggered(wlc_hw_info_t *wlc_hw);
extern int wlc_fis_cur_status(wlc_hw_info_t *wlc_hw);
extern int wlc_fis_register_iovt(wlc_hw_info_t *hw, wlc_iocv_info_t *ii);
#endif /* WLC_FIS_DUMP_H_ */
