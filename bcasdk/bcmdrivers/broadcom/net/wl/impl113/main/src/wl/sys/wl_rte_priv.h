/*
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
 * $Id: wl_rte_priv.h 876582 2026-07-27 18:52:43Z $
 */

#ifndef _wl_rte_priv_h_
#define _wl_rte_priv_h_

#include <wlc_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <siutils.h>
#include <bcmendian.h>
#include <ethernet.h>
#include <bcmdevs.h>
#include <wlioctl.h>
#include <802.11.h>
#include <d11.h>
#include <wlc_key.h>
#include <wlc_rate.h>
#include <wlc.h>
#ifdef ATE_BUILD
#include <wlu_ate.h>
#endif
#include <wl_keep_alive.h>
#include <wl_gas.h>
#include <wlc_pkt_filter.h>
#include <wl_eventq.h>
#include <wl_anqpo.h>

#include <rte_dev.h>
#include <wl_avs.h>
#include <hnd_cplt.h>
#include <dngl_bus.h>

struct wl_if {
	struct wlc_if *wlcif;
	hnd_dev_t *dev;		/**< virtual device */
	int wds_index;		/* wds interface indexing */
};

typedef struct wl_info {
	uint		unit;		/**< device instance number */
	wlc_pub_t	*pub;		/**< pointer to public wlc state */
	wlc_info_t	*wlc;
	wlc_hw_info_t	*wlc_hw;
	hnd_dev_t	*dev;		/**< primary device */
	struct dngl_bus_ops *bus_ops;
	bool		link;		/**< link state */
	uint8		hwfflags;	/**< host wake up filter flags */
	hnd_dev_stats_t	stats;
	wl_keep_alive_info_t	*keep_alive_info;	/**< pointer to keep-alive offload info */
	wlc_pkt_filter_info_t	*pkt_filter_info;	/**< pointer to packet filter info */
	wl_anqpo_info_t *anqpo;	/**< pointer to anqp offload info */
	wl_eventq_info_t	*wlevtq;	/**< pointer to wl_eventq info */
	wl_gas_info_t	*gas;		/**< pointer to gas info */
#ifdef WL_MONITOR
	uint32		monitor_type;	/* monitor (MPDU sniffing) mode */
#endif /* WL_MONITOR */

#ifdef BCMPCIEDEV
	rxcpl_info_list_t	rxcpl_info_list;
#endif

	wl_avs_t		*avs;	/* Adaptive Voltage Scaling */
} wl_info_t;

/** Externally used RTE function */
void do_wl_cmd(uint32 arg, uint argc, char *argv[]);

#if defined(DWDS)
int wlc_get_wlif_wdsindex(struct wl_if *wlif);
#endif

#endif /* _wl_rte_priv_h_ */
