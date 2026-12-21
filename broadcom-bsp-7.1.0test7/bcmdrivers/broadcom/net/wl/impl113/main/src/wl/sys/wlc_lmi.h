/*
 * TAB/ULMU/BTS LMAC Messaging Interface header file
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
 * $Id: wlc_lmi.h 873816 2026-06-04 16:13:14Z $
 */
#ifndef _wlc_lmi_h_
#define _wlc_lmi_h_

/*
 * Initialization (returns a pointer to use in subsequent calls) and cleanup functions.
 *
 * Pointers to allocated wlc_lmi_info_t structures are stored in an array in wlc_info_t, as we
 * need to find them for dispatching callbacks from the lower layers.
 */
wlc_lmi_info_t *wlc_lmi_attach(wlc_info_t *wlc, uint8 pktprio, pktpool_t *pool,
		uint16 maxlen, uint16 maxmsg);
void wlc_lmi_detach(wlc_info_t *wlc, wlc_lmi_info_t *lmi);

int wlc_lmi_init(wlc_lmi_info_t *lmi);
void wlc_lmi_exit(wlc_lmi_info_t *lmi);

void wlc_lmi_dump_instance(wlc_lmi_info_t *lmi, bcmstrbuf_t *b);
void wlc_lmi_dump_clear_instance(wlc_lmi_info_t *lmi);

uint16 wlc_lmi_get_pending_count(wlc_lmi_info_t *lmi);

void *wlc_lmi_pkt_get(wlc_lmi_info_t *lmi, uint pktlen);

int wlc_lmi_reclaim(wlc_lmi_info_t *lmi, void (*cbf)(void *a, void *p), void *cba);

int wlc_lmi_pkt_enq(wlc_lmi_info_t *lmi, void *pkt);
void wlc_lmi_pkt_post(wlc_lmi_info_t *lmi);

void wlc_lmi_pkt_status(wlc_info_t *wlc, void *pkt, d11txsts_t* txstatus);
void wlc_lmi_pkt_free(wlc_info_t *wlc, void *pkt);

#endif /* _wlc_lmi_h_ */
