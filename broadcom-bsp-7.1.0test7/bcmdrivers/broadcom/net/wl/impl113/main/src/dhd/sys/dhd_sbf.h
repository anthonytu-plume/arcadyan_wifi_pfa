/*
 * DHD Station Buffer Fairness (SBF) Module header file
 *
 * Copyright (C) 2026, Broadcom. All Rights Reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
 * SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 *
 * <<Broadcom-WL-IPTag/Open:>>
 *
 * $Id: dhd_sbf.h 876511 2026-07-23 23:39:37Z $
 */

#ifndef __DHD_SBF_H__
#define __DHD_SBF_H__

/* Self-sufficient: don't rely on every consumer getting the include order
 * right. dhd_flowring.h/dhd_linux.h are header-guarded, so re-including them
 * here is a safe no-op for existing consumers (dhd_sbf.c, dhd_flowring.c,
 * dhd_linux.c) that already include them before this header.
 */
#include <dhd_flowring.h>	/* flow_queue_t */
#include <dhd_linux.h>		/* dhd_sta_t */

/* IOVAR commands */
#define DHD_SBF_CMD_INTERVAL       0  /* Set/Get SBF interval */
#define DHD_SBF_CMD_GRACETH        1  /* Set/Get SBF Grace threshold */
#define DHD_SBF_CMD_MSGLEVEL       2  /* Set/Get SBF message level */
#define DHD_SBF_CMD_DYN_BQDEPTH	   3  /* Set/Get SBF dynamic bqdepth feature */
#define DHD_SBF_CMD_DECREASE_STEP  4  /* Set/Get SBF decrease step percentage */
#define DHD_SBF_CMD_BQ_FILL_TIME   5  /* Set/Get SBF BQ fill time in milliseconds */

/* FLOWRING: Accessed by dhd_flowring module */
int dhd_sbf_queue_throttle_pkt(dhd_pub_t *dhdp, flow_queue_t *queue, void *pkt);
#if defined(BCM_PKTFWD)
int dhd_sbf_queue_throttle_pktlist(dhd_pub_t *dhdp, flow_queue_t *queue,
	pktlist_t *pktlist, pktlist_t *pktlist_enq);
#endif /* BCM_PKTFWD */

/* STATION: Accessed by dhd_linux module - SBFv1 only */
int dhd_sbf_init_sta(dhd_pub_t *dhdp, dhd_sta_t *sta);

/* IOVAR: accessed by dhd_common module */
int dhd_sbf_set_iovar(dhd_pub_t *dhdp, int cmd, int val);
int dhd_sbf_get_iovar(dhd_pub_t *dhdp, int cmd);
int dhd_sbf_dump(dhd_pub_t *dhdp, struct bcmstrbuf *b);

/* PROCESS: Accessed by dhd_linux module */
int dhd_sbf_watchdog(dhd_pub_t *dhdp);

/* INIT: Accessed by dhd_linux module */
int dhd_sbf_init(dhd_pub_t *dhdp, int wd_interval, int sta_threshold);
int dhd_sbf_fini(dhd_pub_t *dhdp);
int dhd_set_max_phyring_items(dhd_pub_t*  dhdp, int flowid, uint16 physz, uint8 aqm_mode);
int dhd_aqm_get_status(dhd_pub_t*  dhdp, int ringid, dhd_aqm_status_t* aqm_status);
int dhd_set_max_phyring_items_ovr(dhd_pub_t*  dhdp, int flowid,
		uint16 max_phyring_items, uint8 aqm_mode);

/* MAC-based AQM config (persists across flow ring deletes) */
int dhd_sbf_set_sta_aqm_config(dhd_pub_t *dhdp, struct ether_addr *ea,
		uint8 prio, uint8 aqm_mode, uint16 max_phyring_items);
int dhd_sbf_get_sta_aqm_status(dhd_pub_t *dhdp, struct ether_addr *ea,
		uint8 prio, dhd_aqm_sta_status_t *sta_status);

/* BLOG: Accessed by dhd_wfd/dhd_blog modules to set the L4S-capable bit.
 * Guarded by BCM_DHD_L4S_CAP so shared/impl1 builds against older DHD sys
 * trees/branches (that don't define this flag) compile safely - see
 * DHD_BLOG_STA_IS_L4S() in dhd_blog.h.
 */
#if defined(BCM_DHD_L4S_CAP)
bool dhd_sbf_flowid_is_l4s(dhd_pub_t *dhdp, int flowid);
#endif /* BCM_DHD_L4S_CAP */

#ifdef DHD_SBF_DYN_BQ
void dhd_sbf_flow_ring_create_cb(dhd_pub_t *dhdp, int flowid);
void dhd_sbf_invalidate_sta_cache(dhd_pub_t *dhdp, int flowid);
#endif
#endif /* __DHD_SBF_H__ */
