/*
 * ACPHY TXGAIN TABLE CAL module interface (to other PHY modules).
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

#ifndef _phy_ac_txgaincal_h_
#define _phy_ac_txgaincal_h_

#include <phy_api.h>
#include <phy_ac.h>
#include <phy_txgaincal.h>
#include <bcm_math.h>
#include <phy_type_txgaincal.h>

#define PHY_TXGAINCAL_MAXNUM_RFATTENCHNG	4
#define PHY_TPC_MAX_GAIN_IDX			127	/* maximum index for TX gain table */

/* Forward Declaration */
typedef struct phy_ac_txgaincal_info phy_ac_txgaincal_info_t;

typedef struct {
	/* Channel specific  TxGainCAL params */
	 /* Tx GainStep CAL */
	bool cal_done;
	uint16 subtblIndx[PHY_CORE_MAX][PHY_TXGAINCAL_MAXNUM_RFATTENCHNG];
} phy_ac_txgaincal_calcache_t;

/* Function prototypes */
phy_ac_txgaincal_info_t *phy_ac_txgaincal_register_impl(phy_info_t *pi, phy_ac_info_t *aci,
	phy_txgaincal_info_t *cmn_info);
void phy_ac_txgaincal_unregister_impl(phy_ac_txgaincal_info_t *info);
int phy_ac_txgaincal_top(phy_info_t *pi);
void phy_ac_txgaincal_reset(phy_info_t *pi);
extern bool phy_ac_txgaincal_wrapper(phy_info_t *pi, bool mphase, uint8 searchmode);
bool phy_ac_txgaincal_check_skip(phy_info_t *pi);
void phy_ac_txgaincal_getcorr(phy_info_t *pi, uint16* gaincaltbl, uint8 core);
int32 phy_ac_txgaincal_update_ctx(phy_ac_txgaincal_info_t *txgaincali);
int32 phy_ac_txgaincal_restore_ctx(phy_ac_txgaincal_info_t *txgaincali);
uint8 phy_ac_txgaincal_get_num_atten_switch(phy_ac_txgaincal_info_t *txgaincali);
int8 phy_ac_txgaincal_get_compval(phy_ac_txgaincal_info_t *txgaincali, uint8 core, uint8 k);
bool phy_ac_txgaincal_get_cal_done(phy_ac_txgaincal_info_t *txgaincali);

#endif /* _phy_ac_txgaincal_h_ */
