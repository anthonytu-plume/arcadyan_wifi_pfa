/*
 * 802.11be MLO Dynamic link selection algorithm.
 *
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
 * $Id: wlc_mlo_dyn.h 879565 2026-09-24 21:54:48Z $
 */

#ifndef _wlc_mlo_dyn_h_
#define _wlc_mlo_dyn_h_

#ifdef WL_MLO

#include <wlc_types.h>
#include <wlc_mlo.h>

/* Dynamic link selection (DLS) algorithm related functions */
void wlc_mlo_dynlink(wlc_info_t *wlc);
void wlc_mlo_dynlink_param_init(wlc_info_t *wlc);
void wlc_mlo_dyn_hofdelay_upd(wlc_info_t *wlc, wlc_txs_t *txs, wlc_txs_rtc_t *rtc);
void wlc_mlo_dyn_block_str2g(wlc_info_t *wlc, scb_t *scb, uint8 *linkid_bitmap, uint8 *tid_bitmap);
void wlc_mlo_dynlink_in_wdog(wlc_info_t *wlc);
extern void wlc_mlo_dynlink_main(wlc_info_t *wlc, bool watchdog);
extern bool wlc_mlo_dynlink_update_txtime(wlc_info_t *wlc,
	scb_mlo_unique_info_t *smloi, struct scb *scb, uint8 tid, uint32 txtime, bool moving_avg);
/* Handler for 'mlo_dyn_smaxn' IOVAR. val=MLO_DLS_EN(255) resumes; val=0..254 freezes. */
int wlc_mlo_dyn_smaxn_iovar(wlc_info_t *wlc, uint8 val);
/* DLS function definitions end */
#endif /* WL_MLO */

#define DLS_UPDSTAT_DL		NBITVAL(0)
#define DLS_UPDSTAT_UL		NBITVAL(1)
#define DLS_UPDSTAT_BOTH	(DLS_UPDSTAT_DL | DLS_UPDSTAT_UL)
#endif /* _wlc_mlo_dyn_ */
