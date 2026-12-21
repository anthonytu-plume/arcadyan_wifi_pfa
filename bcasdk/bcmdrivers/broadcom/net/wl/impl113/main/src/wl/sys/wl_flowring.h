/*
 * wl_flowring.c exported functions and definitions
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
 * $Id: wl_flowring.h 879349 2026-09-21 08:19:32Z $
 */
#if !defined(_wl_flowring_h_)
#define _wl_flowring_h_

#define WL_FLOWRING_FLOWID_INVALID            ID16_INVALID

extern void *wl_flowring_attach(wl_info_t *wl, uint32 flowrings_num);
extern void wl_flowring_detach(wl_info_t *wl);
extern int wl_flowring_pktq_enqueue(wl_info_t *wl, uint16 flowid, void *pkt);
extern void *wl_flowring_pktq_dequeue(wl_info_t *wl, uint16 flowid);
extern void wl_flowring_pktq_reinsert(wl_info_t *wl, uint16 flowid, void *pkt);
extern int wl_flowring_pktq_flush(wl_info_t *wl, uint16 flowid);
extern int wl_flowring_flowid_update(wl_info_t *wl, wl_if_t *wlif,
	uint8 prio, void *pkt);
extern uint8 wl_flowring_ifindex_get(wl_info_t *wl, uint16 flowid);
extern void wl_flowring_nodes_update(wl_info_t *wl, bool schedule_consumer);
extern void wl_flowring_active_process(wl_info_t *wl, uint bound);
extern void wl_flowring_pktqs_schedule(wl_info_t *wl);
extern void wl_flowring_msgbuf_status_upd_cb(wl_info_t *wl, uint16 flowid,
	uint16 msgbuf_flowring_status);
extern void wl_flowring_print_active_flowrings(wl_info_t *wl,
	struct bcmstrbuf *b);
extern void wl_flowring_print_flowring(wl_info_t *wl, uint16 flowid,
	struct bcmstrbuf *b);
extern bool wl_flowring_if_role_is_sta(wl_info_t *wl, uint8 ifindex);
extern bool wl_flowring_if_role_is_wds(wl_info_t *wl, uint8 ifindex);
extern int wl_flowring_flowid_lookup(wl_info_t *wl, wl_if_t *wlif,
	uint8 prio, char *da, uint16 *flowid_lookup);

#endif /* ! _wl_flowring_h_ */
