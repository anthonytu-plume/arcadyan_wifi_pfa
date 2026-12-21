/*
 * This file implements the WL driver infrastructure for the LSA
 * (Latency Sensitive Application) module.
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
 * $Id: wlc_lsa.h 876173 2026-07-14 16:24:24Z $
 */
/* LSA Module: Detect and Prioritize the LSA (Latency Sensitive APP) flows,
 * when LIA (Latency In-Sensitive APP) or elephant flows present.
 */

#ifndef _wlc_lsa_h_
#define _wlc_lsa_h_

#include <typedefs.h>
#include <bcmdefs.h>
#include <wlc_types.h>

typedef enum {
	LSA_FLOW_CLEAR
} lsa_flow_state_t;

/* In wlc_lsa.c */
extern uint8 wlc_lsa_get_dl_configured_tid_bitmap(wlc_info_t *wlc, struct scb *scb);
/* attach/detach interface */
wlc_lsa_info_t *wlc_lsa_attach(wlc_info_t *wlc);
void wlc_lsa_detach(wlc_lsa_info_t *lsa_info);

uint8 wlc_lsa_get_dl_hpp_tid_bitmap(wlc_info_t *wlc, struct scb *scb);
void wlc_lsa_link_state_upd(wlc_lsa_info_t *lsa_info, struct scb *scb,
	uint8 tid, lsa_flow_state_t linkstate);
#ifndef TAF_UL_TID_SUPPORTED
void wlc_lsa_update_rx(rx_flow_data_t *rxflow, uint8 prio, uint16 aggn, uint32 agglen);
uint32 wlc_lsa_get_rxpps(wlc_info_t *wlc, struct scb *scb, uint8 priobmap);
#endif /* TAF_UL_TID_SUPPORTED */
extern bool wlc_lsa_is_llapi_configured(wlc_lsa_info_t *lsa_info);
extern bool wlc_lsa_flow_active_tids(wlc_lsa_info_t *lsa_info, struct scb *scb, ll_api_dir_t dir);
#ifdef WL_MLO
extern void wlc_lsa_mlo_update_flows(wlc_info_t *wlc, scb_t *scb, uint8 active_tid_dl,
	uint8 active_tid_ul, bool low_pps_admit, lsa_type_t src_type);
#endif /* WL_MLO */
void wlc_lsa_update_tx(wlc_info_t* wlc, uint16 flowid, uint8 prio, uint16 aggn, uint32 agglen);
void* wlc_lsa_rsbcubby_init(wlc_info_t *wlc, struct scb *scb, void *prsb);
void wlc_lsa_rsbcubby_deinit(wlc_info_t *wlc, void *prsb);
#endif /* _wlc_lsa_h_ */
