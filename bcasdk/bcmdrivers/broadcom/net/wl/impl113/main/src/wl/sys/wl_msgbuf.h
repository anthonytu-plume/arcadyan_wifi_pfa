/*
 * wl_msgbuf.c exported functions and definitions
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
 * $Id: wl_msgbuf.h 879349 2026-09-21 08:19:32Z $
 */

#if !defined(_wl_msgbuf_h_)
#define _wl_msgbuf_h_
#if defined(WLSQS)
#include <d11_cfg.h>
#include <wl_sqs.h>
#endif /* WLSQS */

/*
 * +----------------------------------------------------------------------------
 *
 * In the 802.11 protocol stack, a Flow refers to Unicast traffic, with a
 * MsgRing assigned per <STA, TID> tuple for a 1:1 mapping to a Station's
 * aggregation queue. Two forms of TxPOST MsgRings exist - those that carry
 * BCAST/MCAST per SSID, and those that carry UCAST<STA,TID>
 *
 * The term flowring is loosely used to refer to any TxPOST MsgRing.
 * Consequently, FLOWID is used to enumerate TxPOST MsgRings, with FLOWID
 * derived from MsgBuf's TxPOST RINGID.
 *
 * RINGID and FLOWID are not equivalent as ringids include D2H rings whereas
 * flowids do not.
 *
 * H2D CTRLPOST          RINGID =  0         FLOWID = 0 reserved never allocated
 * H2D RXPOST            RINGID =  1         FLOWID = 1 reserved never allocated
 *
 * D2H CTRLCMPL          RINGID =  2         FLOWID = 0
 * D2H TXCMPL            RINGID =  3         FLOWID = 0
 * D2H RXCMPL0           RINGID =  4         FLOWID = 0
 * D2H RXCMPL1           RINGID =  5         FLOWID = 0
 * D2H RXCMPL2           RINGID =  6         FLOWID = 0
 * D2H RXCMPL3           RINGID =  7         FLOWID = 0
 *
 * H2D TXPOST   FLOWRING RINGID =  8         FLOWID = 2     (1st flowring)
 * H2D TXPOST   FLOWRING RINGID =  9         FLOWID = 3     (2nd flowring)
 * H2D TXPOST   FLOWRING RINGID =  8 + (N-1) FLOWID = (N+1) (Nth flowring)
 *
 * In NIC mode, CTRL POST/CMPL rings are not used but ringid/flowid are
 * still reserved and synced with DHD mode
 *
 * When TXPOST FLOWID(s) are allocated, the FLOWIDs [0..FLOWID_RESERVED] are
 * unused, where FLOWID_RESERVED is WL_MSGBUF_H2D_COMMON_NUM.
 *
 * Example: when a system supports 4 bc/mc and 128 uc flowrings, with
 * WL_MSGBUF_H2D_COMMON_NUM = 2, and WL_MSGBUF_COMMON_NUM = 5, and the
 * FLOWID values would be in the range [2..133] and the corresponding
 * RINGID values would be in the range [5..136].
 *
 * The FLOWID allocator, may chose to, allocate FLOWIDs:
 *   bc/mc (per virtual interface) in one consecutive range [2..(2+VIFS))
 *   X# of uc flowids in consecutive ranges (per station Id), where X is the
 *   packet's access category (e.g. 4 uc flowids per station).
 *
 * CAUTION:
 * When DMA indices array feature is used, RINGID=8, corresponding to the 0th
 * FLOWRING, will actually use the FLOWID as index into the H2D DMA index,
 * since the FlowId truly represents the index in the H2D DMA indices array.
 *
 * Likewise, in the D2H direction, the RINGID - WL_MSGBUF_H2D_COMMON_NUM,
 * will represent the index in the D2H DMA indices array.
 *
 * +----------------------------------------------------------------------------
 */

/* RINGID for common msgbuf rings */
#define WL_MSGBUF_H2D_COMMON_CTRLPOST          BCMPCIE_H2D_MSGRING_CONTROL_SUBMIT
#define WL_MSGBUF_H2D_COMMON_RXPOST            BCMPCIE_H2D_MSGRING_RXPOST_SUBMIT
#define WL_MSGBUF_D2H_COMMON_CTRLCMPL          BCMPCIE_D2H_MSGRING_CONTROL_COMPLETE
#define WL_MSGBUF_D2H_COMMON_TXCMPL            BCMPCIE_D2H_MSGRING_TX_COMPLETE
#define WL_MSGBUF_D2H_COMMON_RXCMPL            BCMPCIE_D2H_MSGRING_RX_COMPLETE
#define WL_MSGBUF_COMMON_MAX_ID                BCMPCIE_COMMON_MSGRING_MAX_ID

/* Number of H2D and D2H common msgbuf rings */
#define WL_MSGBUF_H2D_COMMON_NUM               BCMPCIE_H2D_COMMON_MSGRINGS
#define WL_MSGBUF_D2H_COMMON_NUM               BCMPCIE_D2H_COMMON_MSGRINGS
#define WL_MSGBUF_COMMON_NUM                   (WL_MSGBUF_H2D_COMMON_NUM + \
	                                        WL_MSGBUF_D2H_COMMON_NUM)

#if !defined(WL_MSGBUF_H2D_FLOWRING_NUM)
/* Number of H2D TXPOST flowrings */
#define WL_MSGBUF_H2D_FLOWRING_NUM             1022
#endif /* ! WL_MSGBUF_H2D_FLOWRING_NUM */

/* Number of total msgbuf rings */
#define WL_MSGBUF_TOTAL_NUM	               (WL_MSGBUF_H2D_FLOWRING_NUM + \
	                                        WL_MSGBUF_COMMON_NUM)

#define WL_MSGBUF_D2H_RING_IDX(_d2h_ring_id_) \
	((_d2h_ring_id_) - WL_MSGBUF_H2D_COMMON_NUM)

/*
 * Convert a H2D or D2H msgbuf ringid to an offset into the DMA indices array
 * This may be used for the H2D or D2H DMA WR index array, DMA RD index array or
 * any array of H2D or D2H rings.
 */
#define WL_MSGBUF_DMA_INDX_OFFSET(_msgbuf_, _ringid_) \
	(WL_MSGBUF_RINGID_MAP((_msgbuf_), (_ringid_))->dma_indx_offset)

/* Determine whether a ringid is a common ring */
#define WL_MSGBUF_IS_COMMON(_ringid_) \
	(((_ringid_) > 0) && ((_ringid_) < WL_MSGBUF_COMMON_NUM))

/* Determine whether a ringid belongs to a TXPOST flowring */
#define WL_MSGBUF_IS_FLOWRING(_ringid_) \
	(((_ringid_) >= WL_MSGBUF_COMMON_NUM) && \
	((_ringid_) < WL_MSGBUF_TOTAL_NUM))

#define WL_MSGBUF_IS_H2D(_ringid_) \
	((_ringid_) < WL_MSGBUF_H2D_COMMON_NUM || \
	WL_MSGBUF_IS_FLOWRING((_ringid_)))

#define WL_MSGBUF_IS_D2H(_ringid_) \
	(((_ringid_) >= WL_MSGBUF_H2D_COMMON_NUM) && \
	((_ringid_) < WL_MSGBUF_COMMON_NUM))

#define WL_MSGBUF_IS_COMMON_H2D(_ringid_) \
	(WL_MSGBUF_IS_COMMON((_ringid_)) && WL_MSGBUF_IS_H2D((_ringid_)))
#define WL_MSGBUF_IS_COMMON_D2H(_ringid_) \
	(WL_MSGBUF_IS_COMMON((_ringid_)) && WL_MSGBUF_IS_D2H((_ringid_)))

#define WL_MSGBUF_DIR(_ringid_) \
	(WL_MSGBUF_IS_H2D((_ringid_)) ? WL_MSGBUF_DIR_H2D : \
	WL_MSGBUF_IS_D2H((_ringid_)) ? WL_MSGBUF_DIR_D2H : \
	WL_MSGBUF_DIR_INV)

#define WL_MSGBUF_TYPE(_ringid_) \
	(WL_MSGBUF_IS_COMMON((_ringid_)) ? WL_MSGBUF_TYPE_COMMON : \
	WL_MSGBUF_IS_FLOWRING((_ringid_)) ? WL_MSGBUF_TYPE_FLOWRING : \
	WL_MSGBUF_TYPE_INV)

/* TODO: review if the wl_msgbuf_flowring state can be merged with wl_flowring_node */
/* set when creating a flowring. is never reset */
#define WL_MSGBUF_FLOWRING_ACTIVE          (1 << 0)
/* set while the flowring is being flushed */
#define WL_MSGBUF_FLOWRING_FLUSH_PENDING   (1 << 1)
/* set when one or more packets on the ring need to be retransmitted */
#define WL_MSGBUF_FLOWRING_SUP_PENDING     (1 << 2)
/* set while the flowring is being deleted */
#define WL_MSGBUF_FLOWRING_DELETE_PENDING  (1 << 3)

/* DMA indices array type */
enum {
	/* DMA Indices array buffers for H2D/D2H ring's WR and RD */
	H2D_DMA_INDX_WR_BUF, /* update H2D WR dma indices buf base addr */
	H2D_DMA_INDX_RD_BUF, /* update H2D RD dma indices buf base addr */
	D2H_DMA_INDX_WR_BUF, /* update D2H WR dma indices buf base addr */
	D2H_DMA_INDX_RD_BUF, /* update D2H RD dma indices buf base addr */

	/* sets/gets WR or RD index in host's H2D/D2H ring's DMA indices buffer */
	H2D_DMA_INDX_WR_UPD, /* update H2D WR index in H2D WR dma indices buf */
	H2D_DMA_INDX_RD_UPD, /* update H2D RD index in H2D RD dma indices buf */
	D2H_DMA_INDX_WR_UPD, /* update D2H WR index in D2H WR dma indices buf */
	D2H_DMA_INDX_RD_UPD, /* update D2H RD index in D2H RD dma indices buf */
};

typedef struct wl_dma_buf {
	void      *va;      /* virtual address of buffer */
	dmaaddr_t pa;       /* physical address of buffer */
	uint32    len;      /* user requested buffer length in bytes */
	void      *dmah;    /* dma mapper handle */
	void      *secdma;  /* secure dma sec_cma_info handle */
	/* OS allocated memory fields to include additional alignment and padding */
	uint32    _alloced; /* actual size of buffer allocated with align and pad */
	uintptr   _mem;     /* actual memory pointer allocated with align and pad */
} wl_dma_buf_t;

#if defined(WL_MSGBUF)
extern void *wl_msgbuf_attach(wl_info_t *wl);
extern void wl_msgbuf_detach(wl_info_t *wl);
extern void wl_msgbuf_dump(wl_info_t *wl, struct bcmstrbuf *b);
extern uint32 wl_msgbuf_h2d_ring_num(wl_info_t *wl);
extern void wl_msgbuf_flowrings_pool_release(wl_info_t *wl, uint16 flowid,
	void *flowring);
extern void *wl_msgbuf_flowrings_pool_fetch(wl_info_t *wl, uint16 flowid,
	bool bcmc, uint8 tid, uint16 scb_flowid, uint16 ifindex);
extern void *wl_msgbuf_flowrings_pool_fetch_inited(wl_info_t *wl,
	uint16 flowid);
extern int wl_msgbuf_flowring_pktq_flush(wl_info_t *wl, void *msgbuf_flowring,
	uint16 flowid, uint16 pktq_avail);
extern uint wl_msgbuf_flowring_process(wl_info_t *wl, uint16 flowid,
	uint16 ifindex, uint bound);
extern void wl_msgbuf_print_ring(wl_info_t *wl, void *msgbuf_ring,
	struct bcmstrbuf *b, const char *fmt);
extern void wl_msgbuf_flowring_update_rdptr(wl_info_t *wl, uint16 flowid, uint16 nitems);
extern uint16 wl_msgbuf_flowring_rd_get(void *msgbuf_flowring);
extern uint16 wl_msgbuf_flowring_wr_get(void *msgbuf_flowring);
extern uint16 wl_msgbuf_flowring_qd_get(void *msgbuf_flowring);

extern int wl_msgbuf_link_ipc(wl_info_t *wl);
extern void wl_msgbuf_delink_ipc(wl_info_t *wl);

extern void wl_msgbuf_cmnring_schedule_work(wl_info_t *wl, uint16 ringid);
extern void wl_msgbuf_flowring_schedule(wl_info_t *wl);
extern void wl_msgbuf_flowring_schedule_direct(wl_info_t *wl);
extern void wl_msgbuf_flowring_flush(wl_info_t *wl, void *msgbuf_flowring);
extern bool wl_msgbuf_flowring_pkt_pending(wl_info_t *wl, void *msgbuf_flowring);
extern void wl_msgbuf_flowring_delete(wl_info_t *wl, void *msgbuf_flowring);
extern void wl_msgbuf_flowring_cleanup(wl_info_t *wl);
extern void wl_msgbuf_flowring_dump_state(wl_info_t *wl, void *msgbuf_flowring, const char *prefix);
#if defined(BCM_RXCPLE_RCH)
uint16 wl_msgbuf_max_rch_sdu_cnt(wl_info_t *wl);
extern bool wl_msgbuf_rch_enab(wl_info_t *wl);
#endif /* BCM_RXCPLE_RCH */
extern bool wl_msgbuf_rxcmpl_v2_enab(wl_info_t *wl);
extern uint16 wl_msgbuf_rx_pyld_offset(wl_info_t *wl);
extern uint32 wl_msgbuf_dma_indx_size(wl_info_t *wl);
#if defined(WL_HBQD)
extern bool wl_msgbuf_flowring_hbqd_get(wl_info_t *wl, void *msgbuf_flowring,
	uint16 *qd, uint16 *wr);
#endif /* WL_HBQD */

#if defined(HWSPC_SOUP_BUILD)
extern void * wl_msgbuf_get_databuf(wl_info_t *wl, uint32 *pktid_ptr);
extern void wl_msgbuf_reclaim_databuf(wl_info_t *wl, void *buf, uint32 pktid);
#endif /* HWSPC_SOUP_BUILD */

void *wl_msgbuf_pktid2pkt(wl_info_t *wl, uint32 pktid);
extern bool wl_msgbuf_enab(wl_info_t *wl);
#define WL_MSGBUF_ENAB(wl)	wl_msgbuf_enab(wl)
#else /* !WL_MSGBUF */
#define WL_MSGBUF_ENAB(wl)	FALSE
#endif /* !WL_MSGBUF */

#if defined(BCM_WL_NPO)
struct npo_obj;  /* Opaque; full definition in npo_ipc.h */
/* Get NPO helper handle for flowmgr integration (Phase 2c) */
extern struct npo_obj *wl_msgbuf_npo_hlp_get(wl_info_t *wl);

/**
 * wl_msgbuf_npo_wakeup - Direct network processor wakeup via ioremap'd register
 * @wl: wl_info_t pointer
 * @ring_idx: BCMPCIE_D2H_MSGRING_TX_COMPLETE_IDX or RX_COMPLETE_IDX
 *
 * Writes the pre-configured wakeup value to the network processor CPU_WAKEUP
 * register using the ioremap'd virtual address stored in wl_msgbuf.
 * Called from SOUP model (hwspc_out_xxcple_notif) to bypass npo_notify().
 */
extern void wl_msgbuf_npo_wakeup(wl_info_t *wl, uint16 ring_idx);

/**
 * WL_NPO_ENAB - Check if NPO (Network Processing Offload) is enabled for this radio
 * @wl: wl_info_t pointer
 *
 * Returns TRUE if NPO is attached and enabled, FALSE otherwise.
 * Use this macro instead of directly checking npo_hlp pointer.
 */
#define WL_NPO_ENAB(wl)		(wl_msgbuf_npo_hlp_get(wl) != NULL)
#else
#define WL_NPO_ENAB(wl)		0
#endif /* BCM_WL_NPO */
#endif /* ! _wl_msgbuf_h_ */
