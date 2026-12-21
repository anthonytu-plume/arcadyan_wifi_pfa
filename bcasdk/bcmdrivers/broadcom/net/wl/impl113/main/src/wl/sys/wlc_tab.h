/*
 * Traffic Allocation Block
 * Driver to manage TAB buffers in the system.
 * Handles allocation, fillup and free of TAB buffers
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
 * $Id: wlc_tab.h 874442 2026-06-17 07:00:23Z $
 */
#ifndef _WLC_TAB_H_
#define _WLC_TAB_H_
#include <wlc_types.h>

#if !defined(WLTAF) && defined(WLTAB)
#error WLTAB requires WLTAF
#endif

#if defined(BCMDBG) || defined(WL_DP_DBG)
#define TAB_DBG
#endif

typedef enum {
	TAB_COMPL_RSN_AIRTIME = 0,	/* TAB airtime used fully */
	TAB_COMPL_RSN_PUQEMPTY = 1,	/* PUQ currently empty */
	TAB_COMPL_RSN_EXPIRED = 2,	/* TAB lifetime expired */
	TAB_COMPL_RSN_PUQNOTACTV = 3,	/* PUQ not active */
	TAB_COMPL_RSN_SHDMAXN0 = 4,	/* Shadow maxN = 0 */
	TAB_COMPL_RSN_TID2LINK0 = 5,	/* Tid2Link is set to 0 */
	TAB_COMPL_RSN_RTSFAIL = 6,	/* too many RTS sent */
	TAB_COMPL_RSN_PMQSUPR = 7,	/* TAB completed due to PMQ match */
	TAB_COMPL_RSN_EMLSRBUSY = 8,	/* EMLSR busy on other link */
	TAB_COMPL_RSN_GROUPTAB = 9,	/* Group completion even if airtime not met */
	NUM_TAB_COMPL_RSN,
	TAB_COMPL_RSN_MAX = NUM_TAB_COMPL_RSN - 1
} tab_compl_rsn_code;

extern const char* tab_compl_reason[NUM_TAB_COMPL_RSN];

/* TAB APIs */
wlc_tab_info_t* wlc_tab_attach(wlc_info_t* wlc);
void wlc_tab_detach(wlc_tab_info_t *tabi);

/* TAF interface APIs */
void*	wlc_tab_pkt_get(wlc_tab_info_t* tabi);
int	wlc_tab_pkt_enq(wlc_tab_info_t* tabi, void* pkt);
void	wlc_tab_pkt_post(wlc_tab_info_t* tabi);
void	wlc_tab_pkt_status(wlc_tab_info_t* tabi, void *p, bool reclaim);

typedef void (*tab_puq_done_cb_fn)(void *arg, uint16 puq_idx, uint8 link_id);
void wlc_tab_puq_done_cb_register(wlc_tab_info_t* tabi, tab_puq_done_cb_fn cb_fn, void* arg);
typedef int (*tab_sts_cb_fn)(void *arg, d11txsts_t* tab_sts, void* p);
void wlc_tab_sts_cb_register(wlc_tab_info_t* tabi, tab_sts_cb_fn cb_fn, void* arg);
void wlc_tab_sts_intr_cb_register(wlc_tab_info_t* tabi, tab_sts_cb_fn cb_fn, void* arg);
uint16 wlc_tab_get_pend_cnt(wlc_info_t* wlc);

uint8 wlc_tab_puq_inflt_tabcnt_get(wlc_tab_info_t* tabi, uint16 puq_idx);
void wlc_tab_unscheduled_tab_tx(wlc_tab_info_t* tabi, scb_t *scb, uint8 prio);
/* Status xfer interface APIs */
int wlc_tab_sts_complete(wlc_tab_info_t* tabi, uint16 seq, d11txsts_t* tab_sts);
int wlc_tab_sts_intermediate(wlc_tab_info_t* tabi, uint16 seq, d11txsts_t* tab_sts);
#ifdef TAB_DBG
int wlc_tab_dump(void *ctx, struct bcmstrbuf *b);
#else
#define wlc_tab_dump(ctx, b)
#endif
void wlc_tab_reclaim(wlc_tab_info_t* tabi);
#endif /* _WLC_TAB_H_ */
