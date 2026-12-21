/*
 * +---------------------------------------------------------------------------+
 * BCM PKTID Mapping Implementation
 *
 * PktId Map: Provides a native packet pointer to unique 32bit PktId mapping.
 * Main purpose is to save memory on the dongle, has other purposes as well.
 * The packet id map, also includes storage for some packet parameters that
 * may be saved. A native packet pointer along with the parameters may be saved
 * and a unique 32bit pkt id will be returned. Later, the saved packet pointer
 * and the metadata may be retrieved using the previously allocated packet id.
 *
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
 * +---------------------------------------------------------------------------+
 */

#ifndef	_bcm_pktid_h_
#define	_bcm_pktid_h_

#define BCM_MAX_PKTID_ITEMS		((36 * 1024) -1) /* Maximum number of pktids supported */
#define BCM_PKTID_INVALID		(0U)

#define BCM_PCIE_PKTID

/* Enum for marking the buffer color based on usage */
typedef enum bcm_pkttype {
	PKTTYPE_INVALID = 0,
	PKTTYPE_DATA_TX,
	PKTTYPE_DATA_RX,
	PKTTYPE_IOCTL_RX,
	PKTTYPE_EVENT_RX,
	PKTTYPE_PCAP_RX,
	PKTTYPE_PCAP_TX,
	PKTTYPE_NO_CHECK
} bcm_pkttype_t;

typedef void * bcm_pktid_map_handle_t; /* opaque handle to a pktid map */

#if defined(BCM_PCIE_PKTID)

typedef struct bcm_pktid_callbacks {
	void	* ctx;
	void *	(* mem_alloc)(void * ctx, int mem_sz, uint32 index);
	void	(* pkt_free)(void *ctx, void *pkt, int dir);
} bcm_pktid_callbacks_t;

#define BCM_PKTID_FREE_LOCKER		(FALSE)
#define BCM_PKTID_RSV_LOCKER		(TRUE)

#define BCM_PKTID_MAP_HANDLE		(0)
#define BCM_PKTID_MAP_HANDLE_IOCTL	(1)

/* Construct a packet id mapping table, returning an opaque map handle */
extern bcm_pktid_map_handle_t * bcm_pktid_map_init(osl_t *osh, uint32 num_items,
	uint32 index, bcm_pktid_callbacks_t *callbacks);

/* Destroy a packet id mapping table, freeing all packets active in the table */
extern int bcm_pktid_map_fini(osl_t *osh, bcm_pktid_map_handle_t *map);

extern void bcm_pktid_map_reset(osl_t *osh, bcm_pktid_map_handle_t *handle);

extern void bcm_pktid_map_dump(osl_t *osh, bcm_pktid_map_handle_t *handle, struct bcmstrbuf *b);

/* Determine number of pktids that are available */
extern uint32 bcm_pktid_map_avail_cnt(bcm_pktid_map_handle_t *handle);

/* Allocate a unique pktid against which a pkt and some metadata is saved */
extern uint32 bcm_pktid_map_reserve(osl_t *osh, bcm_pktid_map_handle_t *handle,
	void *pkt);
extern void bcm_pktid_map_save(osl_t *osh, bcm_pktid_map_handle_t *handle,
	void *pkt, uint32 nkey, dmaaddr_t pa, uint32 len, uint8 dma,
	bcm_pkttype_t pkttype);
extern uint32 bcm_pktid_map_alloc(osl_t *osh, bcm_pktid_map_handle_t *map,
	void *pkt, dmaaddr_t pa, uint32 len, uint8 dma,
	bcm_pkttype_t pkttype);

/* Return an allocated pktid, retrieving previously saved pkt and metadata */
extern void *bcm_pktid_map_free(osl_t *osh, bcm_pktid_map_handle_t *map,
	uint32 id, dmaaddr_t *pa, uint32 *len,
	bcm_pkttype_t pkttype, bool rsv_locker);

/*
 * BCM_PKTID_AUDIT_ENABLED: Audit of PktIds for duplicate alloc and frees
 *
 * BCM_PKTID_AUDIT_MAP: Audit the LIFO or FIFO PktIdMap allocator
 * BCM_PKTID_AUDIT_RING: Audit the pktid during producer/consumer ring operation
 *
 * CAUTION: When BCM_PKTID_AUDIT_ENABLED is defined,
 *	either BCM_PKTID_AUDIT_MAP or BCM_PKTID_AUDIT_RING may be selected.
 */
#ifndef BCM_PKTID_AUDIT_ENABLED
#define BCM_PKTID_AUDIT_ENABLED		1
#endif /* BCM_PKTID_AUDIT_ENABLED */

#if defined(BCM_ROUTER) || defined(STBLINUX)
#undef BCM_PKTID_AUDIT_ENABLED
/* NO PACKET AUDIT FOR ROUTERS */
#endif /* BCM_ROUTER */

#if defined(BCM_PKTID_AUDIT_ENABLED)
/* Audit the pktid during production/consumption of workitems */
/* #define BCM_PKTID_AUDIT_MAP */
#define BCM_PKTID_AUDIT_RING

#if defined(BCM_PKTID_AUDIT_MAP) && defined(BCM_PKTID_AUDIT_RING)
#error "May only enabled audit of MAP or RING, at a time."
#endif /* BCM_PKTID_AUDIT_MAP && BCM_PKTID_AUDIT_RING */

#define BCM_PKTID_DUPLICATE_ALLOC	1
#define BCM_PKTID_DUPLICATE_FREE	2
#define BCM_PKTID_TEST_IS_ALLOC		3
#define BCM_PKTID_TEST_IS_FREE		4

extern int bcm_pktid_audit(osl_t *osh, bcm_pktid_map_handle_t *handle, uint32 pktid,
	const int test_for, const char *errmsg);
#endif /* BCM_PKTID_AUDIT_ENABLED */

extern void *bcm_pktid_map_pkt_get(osl_t *osh, bcm_pktid_map_handle_t *handle, uint32 nkey);

#endif /* BCM_PCIE_PKTID */

#endif	/* _bcm_pktid_h_ */
