/*
 * PHY Fake Register Write Mode API
 *
 * High-level API for using the fake PHY and radio register write mode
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
 */

#ifndef _phy_fake_reg_api_h_
#define _phy_fake_reg_api_h_

#ifdef FAKECHAN

#include <typedefs.h>
#include <phy_fake_reg.h>

/* Convenience macros for enabling fake mode */
#define PHY_FAKE_REG_ENABLE(pi)		phy_fake_reg_enable(pi, TRUE)
#define PHY_FAKE_REG_DISABLE(pi)	phy_fake_reg_enable(pi, FALSE)
#define PHY_FAKE_REG_IS_ENABLED(pi)	phy_fake_reg_is_enabled(pi)

/* True if this chip supports FAKECHAN-gated functionality (phy_fast_chan,
 * ShrinkBW register capture, etc.) at runtime. FAKECHAN is compiled into
 * every chip in a single NIC binary, so this is the one place the chip
 * list lives -- callers must not duplicate it locally.
 */
extern bool phy_fake_reg_chip_capable(phy_info_t *pi);
#define FAKECHAN_EN(pi)			phy_fake_reg_chip_capable(pi)

/* Convenience macros for managing captured data */
#define PHY_FAKE_REG_CLEAR(pi)		phy_fake_reg_clear(pi)
#define PHY_FAKE_REG_COUNT(pi)		phy_fake_reg_get_count(pi)

/* Helper functions for analyzing captured data */
extern void phy_fake_reg_print_summary(phy_info_t *pi);
extern void phy_fake_reg_print_entries(phy_info_t *pi, uint32 start_idx, uint32 count);
extern uint32 phy_fake_reg_find_addr(phy_info_t *pi, uint16 addr, uint32 start_idx);
extern uint32 phy_fake_reg_count_addr(phy_info_t *pi, uint16 addr);
extern phy_delta_reg_entry_t* phy_fake_reg_get_delta_entries(phy_info_t *pi);

/* Radio-specific analysis functions */
extern uint32 phy_fake_reg_get_radio_count(phy_info_t *pi);
extern void phy_fake_reg_print_radio_summary(phy_info_t *pi);
extern void phy_fake_reg_print_radio_entries(phy_info_t *pi, uint32 start_idx, uint32 count);
extern uint32 phy_fake_reg_find_radio_addr(phy_info_t *pi, uint16 addr, uint32 start_idx);
extern uint32 phy_fake_reg_count_radio_addr(phy_info_t *pi, uint16 addr);

#endif /* FAKECHAN */

#endif /* _phy_fake_reg_api_h_ */
