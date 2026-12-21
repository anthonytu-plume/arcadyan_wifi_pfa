/*
 * driver debug and print functions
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
 * $Id: wlc_dbg.h 879349 2026-09-21 08:19:32Z $
 */

#ifndef _wlc_dbg_h_
#define _wlc_dbg_h_

#include <typedefs.h>
#include <bcmutils.h>

#if defined(BCMDBG) || defined(WLMSG_PRPKT) || defined(WLMSG_ASSOC)
extern void
wlc_print_rxbcn_prb(wlc_info_t *wlc, uint8 *frame, int len);
#endif

#if defined(BCMDBG) || defined(WLMSG_PRHDRS) || defined(WLMSG_PRPKT) || \
	defined(WLMSG_ASSOC) || defined(CFP_DEBUG)
void
wlc_print_dot11_mac_hdr(uint8* buf, int len);
#endif

#if defined(BCMDBG) || defined(WLMSG_PRHDRS) || defined(CFP_DEBUG)
/* 'txd' points to the TxH in front of the TxD in core revid >= 40 */
void
wlc_print_txdesc(wlc_info_t *wlc, uint8 *txd);
void
wlc_recv_print_rxh(wlc_info_t *wlc, wlc_d11rxhdr_t *wrxh, d11rxhdr_t * rxh, bool skipphysts);
void
/* 'txd' points to the TxH in front of the TxD in core revid >= 40 */
wlc_print_hdrs(wlc_info_t *wlc, const char *prefix, uint8 *frame,
		uint8 *txd, wlc_d11rxhdr_t *wrxh, d11rxhdr_t * rxh, uint len);

#if defined(STS_XFER_PHYRXS_PKT)
extern void wlc_print_phyrxs_pkt(wlc_info_t *wlc, wlc_d11rxhdr_t *wrxh, d11rxhdr_t * rxh,
	d11phyrxpkt_t *d11phyrxpkt);
#endif /* STS_XFER_PHYRXS_PKT */

#endif /* BCMDBG */

#if defined(WLTINYDUMP) || defined(BCMDBG) || defined(WLMSG_ASSOC) || \
	defined(WLMSG_PRPKT) || defined(WLMSG_OID) || defined(WLMSG_INFORM) || \
	defined(WLMSG_WSEC) || defined(BCMDBG_DUMP_MURX) || defined(WLTEST) || \
	defined(BCMDBG_ERR) || defined(DNG_DBGDUMP) || defined(WLMSG_MESH) || \
	defined(BCMDBG_MU) || defined(WL_EAP_TPDUMP)
int
wlc_format_ssid(char* buf, const uchar ssid[], uint ssid_len);
#endif /* defined(WLTINYDUMP) || defined(BCMDBG) || defined(WLMSG_ASSOC) ... */

#if defined(BCMDBG) || defined(WLMSG_PRPKT)
void wlc_print_auth(wlc_info_t *wlc, struct dot11_management_header *mng, int len);
void wlc_print_assoc_req(wlc_info_t *wlc, struct dot11_management_header *mng, int len);
void wlc_print_assoc_resp(wlc_info_t *wlc, struct dot11_management_header *mng, int len);
#endif

#if defined(BCMDBG)
void wlc_dump_ie(wlc_info_t *wlc, bcm_tlv_t *ie, struct bcmstrbuf *b);
#endif

#if defined(BCMDBG) || defined(WLMSG_PRPKT)
void wlc_print_ies(wlc_info_t *wlc, uint8 *ies, uint ies_len);
#endif

/* Structured printers for RSN IE (id=48) and Key Delivery element
 * (id=255, ExtID=7).  Exported here so callers that already hold a
 * bcm_tlv_t* (e.g. wlc_epp_update_assoc_resp_ies() which caches RSN /
 * Nonce / KDE on the SCB) can produce the same human-readable decode
 * that wlc_print_ies() emits when it walks the assoc body, instead of
 * a raw hex dump.
 */
void wlc_dbg_print_rsn_ie(wlc_info_t *wlc, const bcm_tlv_t *ie);
void wlc_dbg_print_kde_ie(wlc_info_t *wlc, const bcm_tlv_t *ie, uint ies_len);

/* This approach avoids overflow of a 32 bits integer */
#define PERCENT(total, part) (((total) > 10000) ? \
	((part) / ((total) / 100)) : \
	(((part) * 100) / (total)))
#define PERCENT_CLIP(total, part)	MIN(100, PERCENT(total, part))

#if defined(BCMDBG) || defined(WLTEST) || defined(BCMDBG_DUMP_MUTX) || \
	defined(BCMDBG_AMPDU) || defined(DL_RU_STATS_DUMP) || defined(UL_RU_STATS_DUMP) || \
	defined(WL_EAP_TPDUMP)
typedef enum {
	TABLE_NONAME,
	TABLE_MCS,
	TABLE_RU,
	TABLE_BW,
	TABLE_NSS,
	TABLE_LEN,
#ifdef WL11BE
	TABLE_MRU,
#endif
	TABLE_LAT
} table_type_t;

extern void wlc_print_dump_table(struct bcmstrbuf *b, char* title,
	uint32 *table_val, char* title_per, uint32 *tsuccess,
	int n_elmts, int array_width, int nbr_colums, table_type_t table_type);
#endif /* BCMDBG || BCMDBG_DUMP || WLTEST || BCMDBG_DUMP_MUTX ||
		* BCMDBG_AMPDU || DL_RU_STATS_DUMP || UL_RU_STATS_DUMP || WL_EAP_TPDUMP
		*/
#endif /* !_wlc_dbg_h_ */
