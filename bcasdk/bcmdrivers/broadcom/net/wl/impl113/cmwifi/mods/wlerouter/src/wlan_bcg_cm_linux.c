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
 * $Id: wlan_bcg_cm_linux.c 832801 2023-11-13 20:14:38Z $
 */

/* CMWIFI START */
#include <linux/module.h>

#ifndef MAX_WLAN_ADAPTER
#error MAX_WLAN_ADAPTER is not defined!
#endif

#define NUM_WLIFS			MAX_WLAN_ADAPTER
int wl_total_instances = 0; /* Totali instances registered by dhd/wl drivers */

#if defined(CM_BUILDROOT)
void *tx_primary_dqm_h[NUM_WLIFS];

#ifndef USE_DQM_OFFLOAD
void *tx_guest_dqm_h[NUM_WLIFS];

void *tx_hipri_dqm_h[NUM_WLIFS];
#endif /* USE_DQM_OFFLOAD */

void *rx_primary_dqm_h[NUM_WLIFS];

void *rx_guest_dqm_h[NUM_WLIFS];

#if !defined(WLEROUTER_AS_MODULE)
EXPORT_SYMBOL(tx_primary_dqm_h);
#ifndef USE_DQM_OFFLOAD
EXPORT_SYMBOL(tx_guest_dqm_h);
EXPORT_SYMBOL(tx_hipri_dqm_h);
#endif /* USE_DQM_OFFLOAD */
EXPORT_SYMBOL(rx_primary_dqm_h);
EXPORT_SYMBOL(rx_guest_dqm_h);
struct sock *nl_sk_wds = (struct sock *)0;
EXPORT_SYMBOL(nl_sk_wds);
#endif /* WLEROUTER_AS_MODULE */
#else /* !CM_BUILDROOT */
int tx_primary_dqm_qid[NUM_WLIFS] = { [0 ... (NUM_WLIFS - 1)] = -1 };

#ifndef USE_DQM_OFFLOAD
int tx_guest_dqm_qid[NUM_WLIFS] = { [0 ... (NUM_WLIFS - 1)] = -1 };

int tx_hipri_dqm_qid[NUM_WLIFS] = { [0 ... (NUM_WLIFS - 1)] = -1 };
#endif /* USE_DQM_OFFLOAD */

int rx_primary_dqm_qid[NUM_WLIFS] = { [0 ... (NUM_WLIFS - 1)] = -1 };

int rx_guest_dqm_qid[NUM_WLIFS] = { [0 ... (NUM_WLIFS - 1)] = -1 };

#if !defined(WLEROUTER_AS_MODULE)
EXPORT_SYMBOL(tx_primary_dqm_qid);
#ifndef USE_DQM_OFFLOAD
EXPORT_SYMBOL(tx_guest_dqm_qid);
EXPORT_SYMBOL(tx_hipri_dqm_qid);
#endif /* USE_DQM_OFFLOAD */
EXPORT_SYMBOL(rx_primary_dqm_qid);
EXPORT_SYMBOL(rx_guest_dqm_qid);
#endif /* WLEROUTER_AS_MODULE */
#endif /* CM_BUILDROOT */
/* CMWIFI END */
