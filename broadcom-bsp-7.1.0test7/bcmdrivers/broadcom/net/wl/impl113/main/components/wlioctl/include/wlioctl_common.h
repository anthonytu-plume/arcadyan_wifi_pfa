/*
 * Common wlioctl structure/define subset that is safe to expose to
 * external consumers (e.g. hostapd) which cannot include the full
 * wlioctl.h (that header pulls in 802.11.h/802.11ax.h/.../wlioctl_defs.h
 * and duplicates several hostapd-owned types, causing macro/enum/struct
 * collisions). Keep this file minimal: only add symbols here that a
 * non-driver consumer genuinely needs, each with an #ifndef guard where
 * the symbol might already be defined by the includer.
 *
 * Definitions subject to change without notice.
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
 * $Id$
 */

#ifndef _wlioctl_common_h_
#define	_wlioctl_common_h_

#include <typedefs.h>
#include <ethernet.h>
#include <bcmtlv.h>	/* for bcm_xtlv_t, the canonical iovar sub-command header */

/* Per-link MLO GTK/IGTK/BIGTK info passed from hostapd to driver.
 * Matches IEEE 802.11be-2024 MLO KDE formats (Figs 12-50d/e/f).
 */
#ifndef DOT11_MAX_KEY_SIZE
#define DOT11_MAX_KEY_SIZE		32	/* max size of any key; must match 802.11.h */
#endif
#define WL_UHR_MLO_PN_LEN		6u
#define WL_UHR_MLO_GTK_MAX_LINKS	3u

typedef struct wl_uhr_mlo_link_gtk {
	uint8	link_id;
	/* GTK group */
	uint8	gtk_idx;
	uint8	gtk_len;
	uint8	pn[WL_UHR_MLO_PN_LEN];		/* GTK PN / RSC */
	uint8	gtk[DOT11_MAX_KEY_SIZE];
	/* IGTK group */
	uint8	igtk_idx;
	uint8	igtk_len;
	uint8	ipn[WL_UHR_MLO_PN_LEN];	/* IGTK IPN */
	uint8	igtk[DOT11_MAX_KEY_SIZE];
	/* BIGTK group */
	uint8	bigtk_idx;
	uint8	bigtk_len;
	uint8	bipn[WL_UHR_MLO_PN_LEN];	/* BIGTK BIPN */
	uint8	bigtk[DOT11_MAX_KEY_SIZE];
} wl_uhr_mlo_link_gtk_t;

typedef struct wl_uhr_mlo_gtk_info {
	struct ether_addr	sta_mld_addr;		/* STA MLD address */
	struct ether_addr	target_ap_mld_addr;	/* Target AP MLD address */
	uint8			num_links;
	uint8			PAD[3];
	wl_uhr_mlo_link_gtk_t	links[WL_UHR_MLO_GTK_MAX_LINKS];
} wl_uhr_mlo_gtk_info_t;

#endif /* _wlioctl_common_h_ */
