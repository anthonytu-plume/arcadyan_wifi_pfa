/*
 * The wlerouter common utilities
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
#include <typedefs.h>
#include <linux/kernel.h>
#include <linux/kconfig.h>
#include <linux/netdevice.h>
#include <linux/etherdevice.h>
#include <linux/time.h>
#include <linux/if_ether.h>
#include <bcmutils.h>
#include <wl_erouter.h>
#include <dqnet.h>
#include <wler_utils.h>
#if defined(CMWIFI_33940) && defined(CONFIG_BCM_DHD_RUNNER)
/* Opaque typedefs to pick up r2g defines */
typedef void dhd_dma_buf_t;
typedef int dhd_runner_dma_buf_t;
#include <r2g_adapter.h>
#endif /* CMWIFI_33940 && CONFIG_BCM_DHD_RUNNER */

#if defined(BCM_DHD_RUNNER)
/* DoR erouter utilities */
/* DHD's struct dhd_erouter_cb vs. dqnet_dhdol_info_t conversion */
void wler_wl2dqnet_cbs(struct dhd_erouter_cb *wl_cb, dqnet_dhdol_info_t *dqnet_cb)
{
	ASSERT(wl_cb != NULL);
	ASSERT(dqnet_cb != NULL);

	memset(dqnet_cb, 0, sizeof(dqnet_dhdol_info_t));

	dqnet_cb->dhd_cntx = wl_cb->dhd_ctx;
	dqnet_cb->dhdol_get_flow = wl_cb->pfn_get_flow;
	dqnet_cb->dhdol_find_sta = wl_cb->pfn_find_sta;
	dqnet_cb->dhd_tx_skb_nethook = wl_cb->dhd_tx_skb_nethook;
	dqnet_cb->dhd_rx_skb_nethook = wl_cb->dhd_rx_skb_nethook;
#if defined(CMWIFI_PREPENDED_BD_SUPPORT)
	dqnet_cb->fpm_dma_addr_hi = wl_cb->fpm_dma_addr_hi;
#endif /* CMWIFI_PREPENDED_BD_SUPPORT */
}

void wler_dqnet2wl_cbs(struct dhd_erouter_cb *wl_cb, dqnet_dhdol_info_t *dqnet_cb)
{
	ASSERT(wl_cb != NULL);
	ASSERT(dqnet_cb != NULL);

	/* update callouts */
#ifdef DQNET_DOR_TX_FLUSH
	wl_cb->dhdol_tx_flush = dqnet_cb->dhdol_tx_flush;
#endif /* DQNET_DOR_TX_FLUSH */
}
#endif /* BCM_DHD_RUNNER */
