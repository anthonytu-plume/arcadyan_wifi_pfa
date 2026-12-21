/*
 * The wlerouter kernel support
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
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id$
 */

#ifndef	_WL_FPM_IN_SKB_H_
#define _WL_FPM_IN_SKB_H_

#ifdef WL_FPM_IN_SKB /* compile time define */
#if defined(NET_SKBUFF_DATA_USES_OFFSET)
#error "skbuf offset to be handled"
#endif /* NET_SKBUFF_DATA_USES_OFFSET */

#if !defined(CONFIG_SKB_RECYCLE)
#error "WL_FPM_IN_SKB feature depends on CONFIG_SKB_RECYCLE support for error and packet leak check"
#endif /* !CONFIG_SKB_RECYCLE */

#define FPM_IN_SKB_TX_LIST 1
#define FPM_IN_SKB_RX_LIST 2

typedef struct fpm_in_skbuff {
	struct sk_buff s;
	struct skb_shared_info shinfo;
	uint32	tok_cntxt[2];
	uint32  type;		  /* FPM_IN_SKB_TX_LIST or FPM_IN_SKB_RX_LIST */
	uint32	isalloced;
	struct fpm_in_skbuff *np; /* use np to avoid skb->next conflict */
} fpm_in_skbuff_t;

#if defined(BCMDONGLEHOST) && defined(BCM_DHD_RUNNER)
/* dongle offload : data path don't use wl erouter data path */
#define MAX_SKB_TX_PKT_QUEUE_LEN   64
#define MAX_SKB_RX_PKT_QUEUE_LEN   64
#else
#define MAX_SKB_TX_PKT_QUEUE_LEN	8192
#define MAX_SKB_RX_PKT_QUEUE_LEN	4096
#endif /* BCMDONGLEHOST && BCM_DHD_RUNNER */

#define GET_WLER_CNTXT(skb)	(((fpm_in_skbuff_t *)skb)->tok_cntxt)

static void wlerouter_deinit_fpm_in_skb(void);
static void wlerouter_init_fpm_in_skb(void);
static void wlerouter_free_skb_header(struct sk_buff *skb);

#endif /* WL_FPM_IN_SKB */
#endif /* _WL_FPM_IN_SKB_H_ */
