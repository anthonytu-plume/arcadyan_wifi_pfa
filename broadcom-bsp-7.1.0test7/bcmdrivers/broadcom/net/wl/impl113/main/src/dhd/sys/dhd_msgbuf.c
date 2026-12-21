/**
 * @file definition of host message ring functionality
 * Provides type definitions and function prototypes used to link the
 * DHD OS, bus, and protocol modules.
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
 * $Id: dhd_msgbuf.c 879647 2026-09-26 16:15:22Z $
 */

#include <typedefs.h>
#include <osl.h>

#include <bcmutils.h>
#include <bcmmsgbuf.h>
#include <bcmendian.h>
#ifdef BCM_PCAP
#include <bcmwifi_radiotap.h>
#include <bcmwifi_monitor.h>
#include <bcm_pcap.h>
#endif /* BCM_PCAP */
#include <bcm_pktid.h>
#include <dngl_stats.h>
#include <dhd.h>
#include <dhd_proto.h>
#include <dhd_bus.h>
#include <dhd_dbg.h>
#include <siutils.h>
#include <bcmdevs.h>

#include <dhd_flowring.h>

#include <pcie_core.h>
#include <bcmpcie.h>

#include <dhd_pcie.h>
#include <bcm_ring.h>
#include <linux/netlink.h>
#include <dhd_linux_wq.h>

#ifdef DHD_11BN_SBT_PKT_DRAIN
#include <ethernet.h>
#include <bcmip.h>
#endif /* DHD_11BN_SBT_PKT_DRAIN */

#ifdef BCM_WCM
#include <dhd_linux.h>
#include <bcm_wcm.h>
#ifdef WL_CFG80211
#include <wl_cfg80211.h>
#if defined(WL_VENDOR_EXT_SUPPORT) || defined(CONFIG_BCMDHD_VENDOR_EXT)
#include <wl_cfgvendor_common.h>
#endif /* WL_VENDOR_EXT_SUPPORT || CONFIG_BCMDHD_VENDOR_EXT */
#endif /* WL_CFG80211 */

/* Get WCM IPC HME pointer from HME user DMA buffer array (DHD / PCIe IPC) */
#define DHD_WCM_IPC_HME(_user_dma_buf) \
	((wcm_ipc_hme_t *)(((_user_dma_buf) + PCIE_IPC_HME_USER_WLANCM)->va))
#endif /* BCM_WCM */
#if defined(CMWIFI) && defined(CMWIFI_EROUTER)
#include <wl_erouter.h>
#endif /* CMWIFI && CMWIFI_EROUTER */

#define D11REV_GE(var, val)     ((var) >= (val))
#define SNAP_HDR_LEN 6
static const uint8 llc_snap_hdr[SNAP_HDR_LEN] = {0xaa, 0xaa, 0x03, 0x00, 0x00, 0x00};

#if defined(DHD_LB)
#if !defined(LINUX) && !defined(linux)
#error "DHD Loadbalancing only supported on LINUX"
#endif /* !LINUX */
#include <linux/cpu.h>
#include <bcm_ring.h>
#define DHD_LB_WORKQ_SZ                            (8192)
#define DHD_LB_WORKQ_SYNC           (16)
#define DHD_LB_WORK_SCHED           (DHD_LB_WORKQ_SYNC * 2)
#endif /* DHD_LB */

#ifdef BCM_NBUFF
#include <dhd_nbuff.h>
#endif

#if defined(BCM_DHD_RUNNER)
#include <dhd_runner.h>
#endif /* BCM_DHD_RUNNER */

#if defined(BCM_PKTFWD)
#include <dhd_pktfwd.h>
#endif /* BCM_PKTFWD */

#if defined(BCM_AWL)
#include <dhd_awl.h>
#endif /* BCM_AWL */

#include <dhd_macdbg.h>

#if defined(MLO_IPC)
#include <mlo_ipc.h>
#include <dhd_mlo_ipc.h>
#endif /* MLO_IPC */

#if defined(DHD_11BN_SBT_PKT_DRAIN) && defined(WL_CFG80211)
#include <wl_cfg80211.h>
#endif /* DHD_11BN_SBT_PKT_DRAIN && WL_CFG80211 */

/**
 * Host configures a soft doorbell for d2h rings, by specifying a 32bit host
 * address where a value must be written. Host may also interrupt coalescing
 * on this soft doorbell.
 * Use Case: Hosts with network processors, may register with the dongle the
 * network processor's thread wakeup register and a value corresponding to the
 * core/thread context. Dongle will issue a write transaction <address,value>
 * to the PCIE RC which will need to be routed to the mapped register space, by
 * the host.
 */
/* #define DHD_D2H_SOFT_DOORBELL_SUPPORT */

#define RETRIES 2		/* # of retries to retrieve matching ioctl response */

#define DEFAULT_RX_BUFFERS_TO_POST	256
#define RXBUFPOST_THRESHOLD			64
#define RX_BUF_BURST				32 /* Number of Rx buffers posted at a time */

#define DHD_STOP_QUEUE_THRESHOLD	200
#define DHD_START_QUEUE_THRESHOLD	100

#define RX_DMA_OFFSET		8 /* Mem2mem DMA inserts an extra 8 */
#define IOCTL_DMA_BUF_LEN	(RX_DMA_OFFSET + WLC_IOCTL_MAXLEN)

/* flags for ioctl pending status */
#define MSGBUF_IOCTL_ACK_PENDING	(1<<0)
#define MSGBUF_IOCTL_RESP_PENDING	(1<<1)

#define DHD_IOCTL_REQ_PKTBUFSZ(pcie_ipc_rev) ((pcie_ipc_rev) >= 0x85 ? 2560 : 2048)
#define MSGBUF_IOCTL_MAX_RQSTLEN(pcie_ipc_rev) \
	(DHD_IOCTL_REQ_PKTBUFSZ(pcie_ipc_rev) - H2DRING_CTRL_SUB_ITEMSIZE)

#define DMA_D2H_SCRATCH_BUF_LEN	8
#define DHD_DMAXFER_LEN_LIMIT	0x400000

#if defined(BCM_DHDHDR)
#define BCM_DHDHDR_DMA_BUF_LEN (BCM_DHDHDR_MAXIMUM * BCM_DHDHDR_SIZE)
#endif

#ifdef BCM_HOST_MEM_SCB
#ifndef DMA_HOST_BUFFER_LEN
#define DMA_HOST_BUFFER_LEN	0x80000 /* Scratch Host Memory Length */
#endif
#endif /* BCM_HOST_MEM_SCB */

#define DHD_FLOWRING_IOCTL_BUFPOST_PKTSZ		16384

#define DHD_FLOWRING_MAX_EVENTBUF_POST			8
#define DHD_FLOWRING_MAX_IOCTLRESPBUF_POST		8

/* Maximum packet capture buffers to post */
#define DHD_H2D_PCAP_MAX_BUF_POST	1536 /* max outstanding posted PCAP buffers */
#define DHD_H2D_PCAP_BUF_BURST		32 /* Number of PCAP buffers posted at a time */
#define DHD_H2D_PCAP_POST_THRESHOLD	(8 * PCAP_AWI_AGGR) /* Refill threshold */

/* RxPost and RxCpln MAX for DHD if rxoffl is not enabled */
#define H2DRING_RXPOST_MAX_ITEM_DHD		4096
#define D2HRING_RXCMPLT_BA256_MAX_ITEM_DHD	8192

#define DHD_PROT_FUNCS	MSG_TYPE_API_MAX_RSVD

#define TXP_FLUSH_NITEMS

/* optimization to write "n" tx items at a time to ring */
#define TXP_FLUSH_MAX_ITEMS_FLUSH_CNT	48

#define RING_NAME_MAX_LENGTH		24

#if defined(BCM_NBUFF) && defined(BCM_WFD)
#define BCM_WFD_CACHE_FLUSH_LEN  16		/* ethernet header (14) + IP/TOS (2) */
#endif /* BCM_NBUFF && BCM_WFD */

#ifdef MLO_IPC
#define BCM_MAX_ATTEMPT_TO_RETRY_IOVAR	5
#endif /* MLO_IPC */

/* Unused item_misc field in a msgbuf_ring */
#define DHD_MSGBUF_RING_ITEM_MISC   (~0)
struct msgbuf_ring; /* ring context for common and flow rings */

#define SWP_PAGEABLE_START	(SW_PAGING_CODE_VIRTUAL_ADDR_BASE)

/**
 * +--------------------------------------------------------------------------+
 * CSI Monitor handling
 * +--------------------------------------------------------------------------+
 */
#include <bcm_csimon.h>

typedef struct dhd_csimon
{
	csimon_ipc_hme_t      * ipc_hme;
	csimon_ring_elem_t    * table;
	uint32                * wr_ptr;
	uint32                * rd_ptr;
	bcm_ring_t              ring;
	struct sock           * nl_sock;
	uint32                  num_records;
	uint32                  drops; /* example: CSIMON_FILESIZE ovfl */
	uint32                  fopen_fails; /* Failures to open CSIMON file */
#ifdef WL_CSIMON_CUST_SENDUP
	dhd_csimon_cb_t dhd_csimon_cb;
#endif
} dhd_csimon_t;

/**
 * RxPost, TxPost, RxCmpl and TxCmpl datapath ring handlers
 *
 * Two type of ring message handlers exist:
 * a. Legacy messaging with support of LoadBalancing (pre IPC rev7)
 * b. Legacy and new message formats without LoadBalancing (post IPC rev7)
 *
 * In dhd_prot_preinit time the appropriate message handlers to be used will
 * be attached to the prot layer, and invoked.
 * In a system without LoadBalancing requirement, the post IPC Rev7 handlers
 * may be directly invoked.
 */

/* H2D RxPost ring message handler */
typedef int (*dhd_prot_rxpost_fn_t)(dhd_pub_t *dhd, bool use_rsv_pktid);

/* D2H (Tx and Rx) Completion ring message handler */
typedef int (* dhd_prot_cpln_fn_t)(dhd_pub_t *dhd,
	struct msgbuf_ring *ring, uint8 *buf, uint32 len);

/**
 * PCIE D2H DMA Complete Sync Modes
 *
 * Firmware may interrupt the host, prior to the D2H Mem2Mem DMA completes into
 * Host system memory. A WAR using one of 3 approaches is needed:
 * 1. Dongle places a modulo-253 seqnum in last word of each D2H message
 * 2. XOR Checksum, with epoch# in each work item. Dongle builds an XOR checksum
 *    writes in the last word of each work item. Each work item has a seqnum
 *    number = sequence num % 253.
 *
 * 3. Read Barrier: Dongle does a host memory read access prior to posting an
 *    interrupt, ensuring that D2H data transfer indeed completed.
 * 4. Dongle DMA's all indices after producing items in the D2H ring, flushing
 *    ring contents before the indices.
 *
 * Host does not sync for DMA to complete with option #3 or #4, and a noop sync
 * callback (see dhd_prot_d2h_sync_none) may be bound.
 *
 * Dongle advertizes host side sync mechanism requirements.
 */
#define PCIE_D2H_SYNC

#if defined(PCIE_D2H_SYNC)
#define PCIE_D2H_SYNC_WAIT_TRIES    512

/**
 * Custom callback attached based upon D2H DMA Sync mode advertized by dongle.
 *
 * On success: return cmn_msg_hdr_t::msg_type
 * On failure: return 0 (invalid msg_type)
 */
typedef uint8 (* d2h_sync_cb_t)(dhd_pub_t *dhd, struct msgbuf_ring *ring,
                                cmn_msg_hdr_t *msg, int msglen);
#endif /* PCIE_D2H_SYNC */

/*
 * +----------------------------------------------------------------------------
 *
 * RingIds and FlowId are not equivalent as ringids include D2H rings whereas
 * flowids do not.
 *
 * Dongle advertizes the max H2D rings, as max_sub_queues = 'N' which includes
 * the H2D common rings as well as the (N-BCMPCIE_H2D_COMMON_MSGRINGS) flowrings
 *
 * Here is a sample mapping for (based on PCIE Full Dongle Rev5) where,
 *  BCMPCIE_H2D_COMMON_MSGRINGS = 2, i.e. 2 H2D common rings,
 *  BCMPCIE_COMMON_MSGRINGS     = 5, i.e. include 3 D2H common rings.
 *
 *  H2D Control  Submit   RingId = 0        FlowId = 0 reserved never allocated
 *  H2D RxPost   Submit   RingId = 1        FlowId = 1 reserved never allocated
 *
 *  D2H Control  Complete RingId = 2
 *  D2H Transmit Complete RingId = 3
 *  D2H Receive  Complete RingId = 4
 *
 *  H2D TxPost   FLOWRING RingId = 5         FlowId = 2     (1st flowring)
 *  H2D TxPost   FLOWRING RingId = 6         FlowId = 3     (2nd flowring)
 *  H2D TxPost   FLOWRING RingId = 5 + (N-1) FlowId = (N-1) (Nth flowring)
 *
 * When TxPost FlowId(s) are allocated, the FlowIds [0..FLOWID_RESERVED) are
 * unused, where FLOWID_RESERVED is BCMPCIE_H2D_COMMON_MSGRINGS.
 *
 * Example: when a system supports 4 bc/mc and 128 uc flowrings, with
 * BCMPCIE_H2D_COMMON_MSGRINGS = 2, and BCMPCIE_COMMON_MSGRINGS = 5, and the
 * FlowId values would be in the range [2..133] and the corresponding
 * RingId values would be in the range [5..136].
 *
 * The flowId allocator, may chose to, allocate Flowids:
 *   bc/mc (per virtual interface) in one consecutive range [2..(2+VIFS))
 *   X# of uc flowids in consecutive ranges (per station Id), where X is the
 *   packet's access category (e.g. 4 uc flowids per station).
 *
 * CAUTION:
 * When DMA indices array feature is used, RingId=5, corresponding to the 0th
 * FLOWRING, will actually use the FlowId as index into the H2D DMA index,
 * since the FlowId truly represents the index in the H2D DMA indices array.
 *
 * Likewise, in the D2H direction, the RingId - BCMPCIE_H2D_COMMON_MSGRINGS,
 * will represent the index in the D2H DMA indices array.
 *
 * +----------------------------------------------------------------------------
 */

/* Ring direction */
enum {
	INVALID_DIR = 0,
	H2D,
	D2H,
	NUM_RING_DIRS
};

#define RING_DIR_VALID(dir) ((dir) == H2D || (dir) == D2H)

#define RING_TYPE_VALID(type) ((type) < NUM_RING_TYPES && (type) > INVALID_TYPE)
#define RING_TYPE_STR(type) ((type) == COMMON ? "CMN" : \
			     (type) == TXPOST_FLOWRING ? "FR" : \
			     (type) == DYNAMIC ? "DYN" : "INVALID")
#define RING_DIR_STR(dir) ((dir) == H2D ? "H2D" : (dir) == D2H ? "D2H" : "uninit")

typedef struct {
	uint8 type;		/* type of ring: COMMON, TXPOST_FLOWRING, DYNAMIC, INVALID */
	uint8 dir;		/* direction: H2D or D2H */
	int16 flowid;
	int16 dma_idx_offset;
	char name[RING_NAME_MAX_LENGTH];
} ring_map_t;

typedef struct {
	uint16             ring_count;		/* size of map */
	uint16             d2h_offset_count;	/* size of d2h_offset2ring */
	ring_map_t        *map;			/* mapping of ringid to flowid, dma offset */
	int16             *d2h_offset2ring;	/* mapping of D2H DMA offset to ring id */
} ring_map_info_t;

/* Retrieve the ring mapping for a ringid */
#define _RINGMAP(prot, ringid) ((prot)->ringmap.map[(ringid)])
/* Validate the map entry */
#define RINGMAP_AUDIT(prot, ringid) \
	do { \
		ASSERT(ringid < (prot)->ringmap.ring_count); \
		ASSERT(RING_TYPE_VALID(_RINGMAP(prot, ringid).type)); \
		ASSERT(RING_DIR_VALID(_RINGMAP(prot, ringid).dir)); \
	} while (0)

/* Retrieve validated ringid mapping */
#define RINGMAP(prot, ringid) ({ \
	RINGMAP_AUDIT(prot, ringid); \
	_RINGMAP(prot, ringid); \
})

/* First TxPost Flowring Id */
#define DHD_FLOWRING_START_FLOWID   BCMPCIE_H2D_COMMON_MSGRINGS

/* Determine whether a ringid belongs to a TxPost flowring. Need to united wth DHD_IS_TX_FLOWRING */
#define DHD_IS_FLOWRING(prot, ringid)	(RINGMAP((prot), (ringid)).type == TXPOST_FLOWRING)

#define DHD_IS_H2D(prot, ringid)	(RINGMAP((prot), (ringid)).dir == H2D)
#define DHD_IS_D2H(prot, ringid)	(RINGMAP((prot), (ringid)).dir == D2H)

#define DHD_IS_COMMON(prot, ringid)	(RINGMAP((prot), (ringid)).type == COMMON)
#define DHD_IS_DYNAMIC(prot, ringid)	(RINGMAP((prot), (ringid)).type == DYNAMIC)
/* Determine whether a ringid is H2D/D2H dynamic ring */
#define DHD_IS_DYNAMIC_H2D(prot, ringid) \
	(DHD_IS_DYNAMIC((prot), (ringid)) && DHD_IS_H2D((prot), (ringid)))
#define DHD_IS_DYNAMIC_D2H(prot, ringid) \
	(DHD_IS_DYNAMIC((prot), (ringid)) && DHD_IS_D2H((prot), (ringid)))
/* Determine whether a ringid is H2D/D2H common ring */
#define DHD_IS_COMMON_H2D(prot, ringid) \
	(DHD_IS_COMMON((prot), (ringid)) && DHD_IS_H2D((prot), (ringid)))
#define DHD_IS_COMMON_D2H(prot, ringid) \
	(DHD_IS_COMMON((prot), (ringid)) && DHD_IS_D2H((prot), (ringid)))

/* Convert a H2D TxPost FlowId to a MsgBuf RingId */
#define DHD_FLOWID_TO_RINGID(flowid) \
	(BCMPCIE_COMMON_MSGRINGS + ((flowid) - BCMPCIE_H2D_COMMON_MSGRINGS))

/* Convert a MsgBuf RingId to a H2D TxPost FlowId */
#define DHD_RINGID_TO_FLOWID(prot, ringid)	(RINGMAP((prot), (ringid)).flowid)

/* Convert a H2D or D2H MsgBuf RingId to an offset index into the DMA indices array
 * This may be used for the D2H or H2D DMA WR index array, DMA RD index array or
 * any array of H2D or D2H rings.
 */
#define DHD_RING_OFFSET(prot, ringid)	(RINGMAP((prot), (ringid)).dma_idx_offset)

/* Convert a D2H DMA Indices Offset to a RingId */
#define DHD_D2H_RINGID(prot, offset) ({ \
	int16 ringid =	((prot)->ringmap.d2h_offset2ring[(offset)]); \
	ASSERT(offset == RINGMAP(prot, ringid).dma_idx_offset); \
	ringid; \
})

/* Dynamic ring allocation information
 * A dynamic ring is distinct from the common PCIE IPC rings and the
 * dynamic TX Post flowrings.
 *
 * Dynamic rings may be created based on dongle capabilities.
 */
typedef struct {
	uint16	dma_offset;	/* dma index offset */
	uint16	ringid;		/* ring id for allocation */
	uint16	alloc_cnt;	/* counts allocated dynamic rings */
	uint16  max_cnt;	/* maximum # dynamic rings */
} dynamic_ring_info_t;

#define DHD_DMAH_NULL      ((void*)NULL)

/*
 * Pad a DMA-able buffer by an additional cachline. If the end of the DMA-able
 * buffer does not occupy the entire cacheline, and another object is placed
 * following the DMA-able buffer, data corruption may occur if the DMA-able
 * buffer is used to DMAing into (e.g. D2H direction), when HW cache coherency
 * is not available.
 */
#if defined(L1_CACHE_BYTES)
#define DHD_DMA_PAD        (L1_CACHE_BYTES)
#else
#define DHD_DMA_PAD        (128)
#endif

/* Used in loopback tests */
typedef struct dhd_dmaxfer {
	dhd_dma_buf_t src_dma_buf;
	dhd_dma_buf_t dst_dma_buf;
	uint32        srcdelay;
	uint32        destdelay;
	uint32        len;
	bool          in_progress;
} dhd_dmaxfer_t;

typedef struct msgbuf_ring_params {
	char  *name;		/* pointer to the ring's string name */
	uint16 ringid;		/* unique ring id */
	uint16 item_type;	/* ring's work item type */
	uint16 item_size;	/* size of each work item */
	uint16 max_items;	/* max items/capacity of the ring */
	uint16 item_misc;	/* bit-shift for workitem aggregation */
	uint8  ring_dir;	/* ring direction: H2D or D2H */
	uint8  ring_type;	/* COMMON, TXPOST_FLOWRING, DYNAMIC */
} msgbuf_ring_params_t;

/**
 * msgbuf_ring : This object manages the host side ring that includes a DMA-able
 * buffer, the WR and RD indices, ring parameters such as max number of items
 * an length of each items, and other miscellaneous runtime state.
 * A msgbuf_ring may be used to represent a H2D or D2H common ring or a
 * H2D TxPost ring as specified in the PCIE FullDongle Spec.
 * Ring parameters are conveyed to the dongle, which maintains its own peer end
 * ring state. Depending on whether the DMA Indices feature is supported, the
 * host will update the WR/RD index in the DMA indices array in host memory or
 * directly in dongle memory.
 */
typedef struct msgbuf_ring {
	uint8          inited;
	uint8          flag;
	uint16         id;        /* ring id */
	uint16         rd;        /* read index */
	uint16         wr;        /* write index */
	uint16         item_type; /* legacy, cwi32, cwi64, acwi32, acwi64 */
	uint16         item_size; /* length of each item in the ring */
	uint16         max_items; /* maximum number of items in ring */
	uint16         item_misc; /* for miscellaneous use, per ring field */
	haddr64_t      base_addr; /* LITTLE ENDIAN formatted: base address */
	dhd_dma_buf_t  dma_buf;   /* DMA-able buffer: pa, va, len, dmah, secdma */
	uint32         seqnum;    /* next expected item's sequence number */
#ifdef TXP_FLUSH_NITEMS
	void           *start_addr;
	/* # of messages on ring not yet announced to dongle */
	uint16         pend_items_count;
#endif /* TXP_FLUSH_NITEMS */
	uint16         idma_index;     /* idma index 0 ~ 15 */
	uint16         qd;             /* posted queue depth */
	uint32         create_req_id;  /* dynamic ring creation request id */
	bool           create_pending; /* dynamic ring requested */
	uchar          name[RING_NAME_MAX_LENGTH];
} msgbuf_ring_t;

#define DHD_RING_BGN_VA(ring)           ((ring)->dma_buf.va)
#define DHD_RING_END_VA(ring) \
	((uint8 *)(DHD_RING_BGN_VA((ring))) + \
	 (((ring)->max_items - 1) * (ring)->item_size))

/**
 * Host Memory Extensions (HME) service support in PCIE IPC Revision 0x82
 */
typedef struct dhd_hme {
	uint32          users;              /* total HME users advertised         */
	uint32          pages;              /* total pages of all regions         */
	uint32          bytes;              /* total bytes of all regions         */
	dhd_dma_buf_t  *user_dma_buf;       /* ptr to table of user dma_buf       */
	dhd_dma_buf_t  user_haddr64_dma_buf; /* dma_buf for table of user haddr64 */
} dhd_hme_t;

/** DHD protocol handle. Is an opaque type to other DHD software layers. */
typedef struct dhd_prot {
	osl_t *osh;		/* OSL handle */

	dhd_prot_rxpost_fn_t rxpost_fn; /* H2D RxPost ring producer handler */

	uint16 rxbufpost; /* count of posted rx buffers. see RXBUFPOST_THRESHOLD */
	uint16 max_rxbufpost; /* max number of rx buffers that may be posted */
	uint16 inprogress_rxbufpost; /* avoid re-entrancy to rx buffer posting */

	uint16 max_eventbufpost;
	uint16 max_ioctlrespbufpost;

	uint16 cur_event_bufs_posted;
	uint16 cur_ioctlresp_bufs_posted;

	/* Flow control mechanism based on active transmits pending */
	uint32 active_tx_count; /* increments on every packet tx, and decrements on tx_status */
	uint16 txp_threshold;  /* optimization to write "n" tx items at a time to ring */

	uint8  txpost_hdr_offset; /* offset of ethernet header in work item */
	uint16 txpost_item_type; /* legacy, cwi32, cwi64 */
	uint16 txpost_item_size; /* len of the work item */
	uint16 txpost_max_items; /* max items in a txpost ring */
	uint16 txpost_item_misc; /* 0 as no acwi format is supported */

	bool   use_haddr64;
	uint32 host_physaddrhi;

	dhd_prot_cpln_fn_t txcpln_fn; /* D2H Tx Completion consumer handler */
	dhd_prot_cpln_fn_t rxcpln_fn; /* D2H Rx Completion consumer handler */

	/* MsgBuf Ring info: has a dhd_dma_buf that is dynamically allocated */
	msgbuf_ring_t h2dring_ctrl_subn; /* H2D ctrl message submission ring */
	msgbuf_ring_t h2dring_rxp_subn; /* H2D RxBuf post ring */
	msgbuf_ring_t d2hring_ctrl_cpln; /* D2H ctrl completion ring */
	msgbuf_ring_t d2hring_tx_cpln; /* D2H Tx complete message ring */
	msgbuf_ring_t *d2hring_rx_cpln; /* D2H Rx complete message ring */

	msgbuf_ring_t *h2d_flowrings_pool; /* Pool of preallocated flowings */
	dhd_dma_buf_t flowrings_dma_buf; /* Contiguous DMA buffer for flowrings */
	uint16        max_h2d_rings; /* total H2D (common rings + flowrings + dynamic rings) */
	uint16        max_h2d_dyn_rings; /* total H2D dynamic rings */

	dynamic_ring_info_t h2d_dyn_rings; /* allocation info for H2D dynamic rings */
	dynamic_ring_info_t d2h_dyn_rings; /* allocation info for D2H dynamic rings */
	bool                dyn_rings_inited; /* the above dyn ring info is inited */
	ring_map_info_t     ringmap;       /* mapping of H2D/D2H ring ids, flowids, offsets */

	uint32         dma_rxoffset;

	msgbuf_ring_t *h2d_pcap_subn;      /* H2D PCAP submission ring */
	msgbuf_ring_t *d2h_pcap_cpln;      /* D2H PCAP completion ring */

	/* Various state for PCAP Submission ring buffer posting */
	struct {
		bool	inprogress;	/* PCAP post in progress */
		bool	fail;		/* Last post failed */
		uint16	count;		/* Number of outstanding posted buffers */
		uint16	max;		/* Maximum number to post */
		uint16	cpl_count;	/* Pkt completion counter (per AWI) */
		uint32	pktgetfail;	/* Counter: failure of PKTGET() while posting */
		uint32	pktidfail;	/* Counter: packet id allocate failed */
	} pcap_post;

#ifdef BCM_HMO_EVENT_RING
	msgbuf_ring_t *d2h_hmo_event_cpln; /* D2H HMO EVENT completion ring (dynamic) */
#endif /* BCM_HMO_EVENT_RING */

	/* H2D Doorbell to dongle CPU or HWA WCM */
	dhd_mb_ring_t   mb_ring_fn;
	dhd_mb_ring_2_t mb_2_ring_fn;
	dhd_mb_ring_2_t db1_2_ring_fn;  /* HWA iDMA WCM */

	/* ioctl related resources */
	uint8 ioctl_state;
	int16 ioctl_status;     /* status returned from dongle */
	uint16 ioctl_resp_len;
	uint ioctl_received;

	dhd_dma_buf_t   ioctl_resp_dma_buf; /* For holding ioctl response */
	dhd_dma_buf_t   ioctl_rqst_dma_buf; /* For holding ioctl request */

	/* Extension of dongle memory in host - legacy scratch buffer carving */
	dhd_dma_buf_t   host_mem_dma_buf;

	/* DMA-able arrays for holding WR and RD indices */
	uint32          rw_index_sz; /* Size of a RD or WR index in dongle */
	dhd_dma_buf_t   rsvd_h2d_dma_indx_buf;    /* WAR: Reserved space */
	dhd_dma_buf_t   h2d_dma_indx_wr_buf;    /* Array of H2D WR indices */
	dhd_dma_buf_t   h2d_dma_indx_rd_buf;    /* Array of H2D RD indices */
	dhd_dma_buf_t   d2h_dma_indx_wr_buf;    /* Array of D2H WR indices */
	dhd_dma_buf_t   d2h_dma_indx_rd_buf;    /* Array of D2H RD indices */

#if defined(BCM_DHD_RUNNER)
	void             *flring_cache; /* Cache of Runner flowring contexts */
#endif /* BCM_DHD_RUNNER */

#if defined(PCIE_D2H_SYNC)
	d2h_sync_cb_t d2h_sync_cb; /* Sync on D2H DMA done: SEQNUM or XORCSUM */
	ulong d2h_sync_wait_max; /* max number of wait loops to receive one msg */
	ulong d2h_sync_wait_tot; /* total wait loops */
#endif  /* PCIE_D2H_SYNC */

	dhd_dmaxfer_t   dmaxfer; /* for test/DMA loopback */

	/* Host Memory Extension service in PCIE IPC Rev 0x82 */
	dhd_hme_t       hme;
	dhd_csimon_t    csimon;

	uint16		ioctl_seq_no;
	uint16		data_seq_no;
	uint16		ioctl_trans_id;
	void		*pktid_map_handle; /* a pktid maps to a packet and its metadata */
	void		*pktid_map_handle_ioctl;

	/* Applications/utilities can read tx and rx metadata using IOVARs */
	uint16		tx_metadata_offset;

#if defined(DHD_D2H_SOFT_DOORBELL_SUPPORT)
	/* Host's soft doorbell configuration */
	bcmpcie_soft_doorbell_t soft_doorbell[BCMPCIE_D2H_COMMON_MSGRINGS];
#endif /* DHD_D2H_SOFT_DOORBELL_SUPPORT */
#if defined(DHD_LB)
	/* Work Queues to be used by the producer and the consumer, and threshold
	 * when the WRITE index must be synced to consumer's workq
	 */
#if defined(DHD_LB_TXC)
	uint32 tx_compl_prod_sync ____cacheline_aligned;
	bcm_workq_t tx_compl_prod, tx_compl_cons;
#endif /* DHD_LB_TXC */
#if defined(DHD_LB_RXC)
	uint32 rx_compl_prod_sync ____cacheline_aligned;
	bcm_workq_t rx_compl_prod, rx_compl_cons;
#endif /* DHD_LB_RXC */
#endif /* DHD_LB */
#ifdef BCMHWA
	uint32		hwa_caps;
	bool		rxpost_stop;
#endif
	uint8		max_rxcpln_rings; /* max number of rxcpl ring */
	/* re-post rxbuffer when intermittent running out of BPM buffer */
	bool		rxpost_fail;
	dhd_dma_buf_t   cpudbg_dma_buf; /* CPU DBG entry circular buffer */
	uint32		dummy_txcpl;	/* total dummy txcpls recieved from dongle */
} dhd_prot_t;

#ifdef BCMHWA
/* uint8 flag in msgbuf_ring */
#define DHD_RING_FLAG_HWA_RXPOST	(1 << 0)
#define DHD_RING_FLAG_HWA_TXCPL		(1 << 1)
#define DHD_RING_FLAG_HWA_RXCPL		(1 << 2)
#define DHD_RXCPL_DRAIN_WAIT_TIME   100      /* msec */

#define HWA_RXPOST_ACTIVE(r) ((r)->flag & DHD_RING_FLAG_HWA_RXPOST)
#define HWA_TXCPL_ACTIVE(r) ((r)->flag & DHD_RING_FLAG_HWA_TXCPL)
#define HWA_RXCPL_ACTIVE(r) ((r)->flag & DHD_RING_FLAG_HWA_RXCPL)
#else
#define HWA_RXPOST_ACTIVE(r)		FALSE
#define HWA_TXCPL_ACTIVE(r)		FALSE
#define HWA_RXCPL_ACTIVE(r)		FALSE
#endif /* BCMHWA */

/* Fetch the msgbuf_ring_t from the d2hring_rx_cpln given a index */
#define DHD_RING_IN_D2HRING_RX_CPLN(prot, idx) \
	(msgbuf_ring_t*)((prot)->d2hring_rx_cpln) + idx

/* Traverse each rx_cpln in the d2hring_rx_cpln, assigning ring and index */
#define FOREACH_RING_IN_D2HRING_RX_CPLN(prot, ring, idx) \
	for ((idx) = 0, \
		 (ring) = DHD_RING_IN_D2HRING_RX_CPLN(prot, idx); \
		 (idx) < (prot)->max_rxcpln_rings; \
		 (idx)++, (ring)++)

/* Convert a dmaaddr_t to a base_addr with htol operations */
static INLINE void dhd_base_addr_htolpa(haddr64_t *base_addr, dmaaddr_t pa);

/* Legacy Scratch Host memory DMA-able buffer (pre-HME Service) */
static int  dhd_prot_host_mem_alloc(dhd_pub_t *dhd);
static void dhd_prot_host_mem_free(dhd_pub_t *dhd);

/* msgbuf ring management */
static int dhd_prot_ring_alloc(dhd_pub_t *dhd, msgbuf_ring_t *ring, msgbuf_ring_params_t *params);
static void dhd_prot_ring_init(dhd_pub_t *dhd, msgbuf_ring_t *ring);
static void dhd_prot_ring_reset(dhd_pub_t *dhd, msgbuf_ring_t *ring);
static void dhd_prot_ring_free(dhd_pub_t *dhd, msgbuf_ring_t *ring);

/* Pool of pre-allocated msgbuf_ring_t with DMA-able buffers for Flowrings */
static int  dhd_prot_flowrings_pool_alloc(dhd_pub_t *dhd);
static void dhd_prot_flowrings_pool_reset(dhd_pub_t *dhd);
static void dhd_prot_flowrings_pool_free(dhd_pub_t *dhd);

/* Fetch and Release a flowring msgbuf_ring from flowring  pool */
static msgbuf_ring_t *dhd_prot_flowrings_pool_fetch(dhd_pub_t *dhd,
	uint16 flowid);
/* see also dhd_prot_flowrings_pool_release() in dhd_prot.h */

/* Producer: Allocate space in a msgbuf ring */
static void* dhd_prot_alloc_ring_space(dhd_pub_t *dhd, msgbuf_ring_t *ring,
	uint16 nitems, uint16 *alloced, bool exactly_nitems);
static void* dhd_prot_get_ring_space(msgbuf_ring_t *ring, uint16 nitems,
	uint16 *alloced, bool exactly_nitems);

/* Consumer: Determine the location where the next message may be consumed */
static uint8* dhd_prot_get_read_addr(dhd_pub_t *dhd, msgbuf_ring_t *ring,
	uint32 *available_len);

/* Producer (WR index update) or Consumer (RD index update) indication */
static void dhd_prot_ring_write_complete(dhd_pub_t *dhd, msgbuf_ring_t *ring,
	void *p, uint16 len);
static void dhd_prot_flow_ring_write_complete(dhd_pub_t *dhd,
	flow_ring_node_t *flow_ring_node, void *p, uint16 len);
static void dhd_prot_upd_read_idx(dhd_pub_t *dhd, msgbuf_ring_t *ring);

/* Allocate DMA-able memory for saving H2D/D2H WR/RD indices */
static INLINE int dhd_prot_dma_indx_alloc(dhd_pub_t *dhd, uint8 type,
	dhd_dma_buf_t *dma_buf, const char *str, uint32 bufsz);

/* Set/Get a RD or WR index in the array of indices */
/* See also: dhd_prot_dma_indx_init() */
static void dhd_prot_dma_indx_set(dhd_pub_t *dhd, uint16 new_index, uint8 type,
	uint16 ringid);
static uint16 dhd_prot_dma_indx_get(dhd_pub_t *dhd, uint8 type, uint16 ringid);

/* Set/Get RD/WR split dma index in the array of indices */
static void dhd_prot_pcie_hbqd_indx_set(dhd_pub_t *dhd, uint32 new_index,
	uint8 type, uint16 ringid);
static uint32 dhd_prot_pcie_hbqd_indx_get(dhd_pub_t *dhd, uint8 type,
	uint16 ringid);

/* Locate a packet given a pktid */
static INLINE void *dhd_prot_packet_get(dhd_pub_t *dhd, uint32 pktid, uint8 pkttype,
	bool free_pktid);
/* Locate a packet given a PktId and free it. */
static INLINE void dhd_prot_packet_free(dhd_pub_t *dhd, uint32 pktid, uint8 pkttype);

static int dhd_msgbuf_query_ioctl(dhd_pub_t *dhd, int ifidx, uint cmd,
	void *buf, uint len, uint8 action);
static int dhd_msgbuf_wait_ioctl_cmplt(dhd_pub_t *dhd, uint32 len, void *buf);
static int dhd_fwd_ioct_reqst(dhd_pub_t *dhd, uint16 len, uint cmd,
	void *buf, int ifidx);

/* Post buffers for control ioctl response and events */
static uint16 dhd_msgbuf_rxbuf_post_ctrlpath(dhd_pub_t *dhd, bool event_buf, uint32 max_to_post);
static void dhd_msgbuf_rxbuf_post_ioctlresp_bufs(dhd_pub_t *pub);
static void dhd_msgbuf_rxbuf_post_event_bufs(dhd_pub_t *pub);

/* Post buffers for 802.3 data packets reception via RxPost ring */
static INLINE void dhd_msgbuf_rxbuf_post_refresh(dhd_pub_t *dhd, msgbuf_ring_t *ring);
static void dhd_msgbuf_rxbuf_post(dhd_pub_t *dhd, bool use_rsv_pktid);

/* Common RxBuf posting with support for all message formats:
 * Legacy, CWI32, CWI64, ACWI32, ACWI64
 */
static int dhd_prot_rxbuf_post(dhd_pub_t *dhd, bool use_rsv_pktid);

#if defined(DHD_LB)
/* RxPost ring message handler */
static int dhd_prot_rxbuf_post_lb(dhd_pub_t *dhd, bool use_rsv_pktid);
#endif /* DHD_LB_RXC */

static void dhd_prot_return_rxbuf(dhd_pub_t *dhd, uint32 pktid, uint32 rxcnt);

/* Generic D2H Message handling, with LoadBalancing and D2H DMA Sync support */
static int dhd_prot_process_msgtype(dhd_pub_t *dhd, /* Legacy */
	msgbuf_ring_t *ring, uint8 *buf, uint32 len);

/** Support for Legacy, Compact and Aggregated Formats (32b and 64b) */
/* Custom bulk D2H completion processing handlers (Legacy + CWI + EWI formats) */
static int dhd_prot_process_txcpln(dhd_pub_t *dhd,
	msgbuf_ring_t *ring, uint8 *buf, uint32 len); // dhd_prot_txstatus_process
static int dhd_prot_process_rxcpln(dhd_pub_t *dhd,
	msgbuf_ring_t *ring, uint8 *buf, uint32 len); // dhd_prot_rxcmplt_process

/* D2H Message handlers */
static void dhd_prot_noop(dhd_pub_t *dhd, void *msg);
static void dhd_prot_ioctcmplt_process(dhd_pub_t *dhd, void *msg);
static void dhd_prot_ioctack_process(dhd_pub_t *dhd, void *msg);
static void dhd_prot_ringstatus_process(dhd_pub_t *dhd, void *msg);
static void dhd_prot_genstatus_process(dhd_pub_t *dhd, void *msg);
static void dhd_prot_event_process(dhd_pub_t *dhd, void *msg);

static void dhd_prot_txstatus_process(dhd_pub_t *dhd, void *msg);
static void dhd_prot_rxcmplt_process(dhd_pub_t *dhd, void *msg);

/* Loopback test with dongle */
static void dmaxfer_free_dmaaddr(dhd_pub_t *dhd, dhd_dmaxfer_t *dma);
static int dmaxfer_prepare_dmaaddr(dhd_pub_t *dhd, uint len, uint srcdelay,
	uint destdelay, dhd_dmaxfer_t *dma);
static void dhd_msgbuf_dmaxfer_process(dhd_pub_t *dhd, void *msg);

#ifdef WL_MONITOR
/* Monitor Mode */
extern bool dhd_monitor_enabled(dhd_pub_t *dhd, int ifidx);
extern void dhd_rx_mon_pkt(dhd_pub_t *dhdp, host_rxbuf_cmpl_t* msg, void *pkt, int ifidx);
#endif /* WL_MONITOR */

/* Flowring management communication with dongle */
static void dhd_prot_flow_ring_create_response_process(dhd_pub_t *dhd, void *msg);
static void dhd_prot_flow_ring_delete_response_process(dhd_pub_t *dhd, void *msg);
static void dhd_prot_flow_ring_flush_response_process(dhd_pub_t *dhd, void *msg);

/* Configure a soft doorbell per D2H ring */
static void dhd_msgbuf_ring_config_d2h_soft_doorbell(dhd_pub_t *dhd);
static void dhd_prot_d2h_ring_config_cmplt_process(dhd_pub_t *dhd, void *msg);
static inline void dhd_prot_pcap_d11pkt_resp_process(dhd_pub_t *dhd, void *msg);
#ifdef BCM_WCM
static void dhd_prot_wcm_meta_process(dhd_pub_t *dhd, void *msg);
#endif /* BCM_WCM */

#if defined(BCM_DHD_RUNNER)
static int dhd_prot_runner_preinit(dhd_pub_t *dhdp);
#endif /* BCM_DHD_RUNNER */
typedef void (*dhd_msgbuf_func_t)(dhd_pub_t *dhd, void *msg);

/* msgbuf_ring_params_t initialization functions */
static void dhd_h2d_ctrl_submit_params_init(msgbuf_ring_params_t *params);
static void dhd_d2h_ctrl_completion_params_init(msgbuf_ring_params_t *params);
static int dhd_h2d_rxpost_params_init(dhd_pub_t *dhd, msgbuf_ring_params_t *params,
	uint8 rxpost_format);
static int dhd_d2h_tx_completion_params_init(msgbuf_ring_params_t *params,
	uint8 txcpln_format);
static int dhd_d2h_rx_completion_params_init(dhd_pub_t *dhd, msgbuf_ring_params_t *params,
	uint8 rxcpln_format, uint16 ringid);
static void dhd_h2d_txpost_params_init(dhd_prot_t *prot, msgbuf_ring_params_t *params,
	uint16 ringid, char *ring_name);
#ifdef BCM_HMO_EVENT_RING
static void dhd_prot_detach_hmo_event_rings(dhd_pub_t *dhd);
#endif /* BCM_HMO_EVENT_RING */

static void dhd_prot_dynamic_rings_init(dhd_pub_t *dhd);
static int dhd_dynamic_ring_alloc(dhd_pub_t *dhd, uint8 ring_dir, uint16 *ringid,
	uint16 *dma_offset);
static void dhd_ring_map_attach(dhd_pub_t *dhd);

static void dhd_prot_process_h2d_ring_create_complete(dhd_pub_t *dhd, void *buf);
static void dhd_prot_process_d2h_ring_create_complete(dhd_pub_t *dhd, void *buf);
#ifdef BCM_PCAP
int dhd_pcap_to_rtap_rxcpy(dhd_pub_t *dhd_pub, struct sk_buff *data_skb,
                       uint8 *mac_hdr, uint16 mac_hdr_len,
                       uint8 *hw_hdr, uint16 hw_hdr_len,
                       uint8 *rxphysts, uint16 physts_len, uint32 flags, int8 noise);
static void dhd_prot_d2h_pcap_ring_cmplt_process(dhd_pub_t *dhd, void *msg);
static void dhd_prot_detach_pcap_rings(dhd_pub_t * dhd);
static void BCMFASTPATH dhd_msgbuf_pcap_post(dhd_pub_t *dhd);
static int dhd_prot_pcap_post(dhd_pub_t *dhd);
static uint16 dhd_pcap_msdu_cpy(uint8 *dst, uint8 *src, uint16 data_len, uint16 msdu_len,
	bool is_amsdu);
static pcap_tx_hdr_ext_t *dhd_prot_pcap_find_mpdu_txhdr(dhd_pub_t *dhd, void *data,
	uint16 data_offset);
static void dhd_prot_process_pcap_txcpln(dhd_pub_t *dhd, uint16 pcap_flags, void *pkt,
	int16 data_offset, uint16 pktdata_lsb16);
#if defined(BCM_DHD_RUNNER)
static void dhd_prot_process_pcap_rxcpy(dhd_pub_t *dhd, pcap_pkt_t *pkt);
#endif /* BCM_DHD_RUNNER */
static int dhd_prot_pcap_txpkt_fixup(uint8 pcap_type);
static int dhd_prot_pcap_find_sfhdr(dhd_pub_t *dhd, void *data, uint16 data_offset);
#endif /* BCM_PCAP */

/** callback functions for messages generated by the dongle */
#define MSG_TYPE_INVALID 0

static dhd_msgbuf_func_t table_lookup[DHD_PROT_FUNCS] = {
	[0]                               = dhd_prot_noop, /*  0  is  MSG_TYPE_INVALID  */
	[MSG_TYPE_GEN_STATUS]             = dhd_prot_genstatus_process,
	[MSG_TYPE_RING_STATUS]            = dhd_prot_ringstatus_process,
	[MSG_TYPE_FLOW_RING_CREATE_CMPLT] = dhd_prot_flow_ring_create_response_process,
	[MSG_TYPE_FLOW_RING_DELETE_CMPLT] = dhd_prot_flow_ring_delete_response_process,
	[MSG_TYPE_FLOW_RING_FLUSH_CMPLT]  = dhd_prot_flow_ring_flush_response_process,
	[MSG_TYPE_IOCTLPTR_REQ_ACK]       = dhd_prot_ioctack_process,
	[MSG_TYPE_IOCTL_CMPLT]            = dhd_prot_ioctcmplt_process,
	[MSG_TYPE_WL_EVENT]               = dhd_prot_event_process,
	[MSG_TYPE_TX_STATUS]              = dhd_prot_txstatus_process,
	[MSG_TYPE_RX_CMPLT]               = dhd_prot_rxcmplt_process,
	[MSG_TYPE_LPBK_DMAXFER_CMPLT]     = dhd_msgbuf_dmaxfer_process,
	[MSG_TYPE_H2D_RING_CREATE_CMPLT]  = dhd_prot_process_h2d_ring_create_complete,
	[MSG_TYPE_D2H_RING_CREATE_CMPLT]  = dhd_prot_process_d2h_ring_create_complete,
	[MSG_TYPE_D2H_RING_CONFIG_CMPLT]  = dhd_prot_d2h_ring_config_cmplt_process,
#ifdef BCM_PCAP
	[MSG_TYPE_PCAP_CMPLT]             = dhd_prot_d2h_pcap_ring_cmplt_process,
#endif /* BCM_PCAP */
	[MSG_TYPE_PCAP_D11PKT_RESP]       = dhd_prot_pcap_d11pkt_resp_process,
#ifdef BCM_WCM
	[MSG_TYPE_WCM_META]               = dhd_prot_wcm_meta_process,
#endif /* BCM_WCM */
};

#ifdef DHD_RX_CHAINING

#define PKT_CTF_CHAINABLE(dhd, ifidx, evh, prio, h_sa, h_da, h_prio) \
	(dhd_rx_pkt_chainable((dhd), (ifidx)) && \
	!ETHER_ISNULLDEST(((struct ether_header *)(evh))->ether_dhost) && \
	!ETHER_ISMULTI(((struct ether_header *)(evh))->ether_dhost) && \
	!eacmp((h_da), ((struct ether_header *)(evh))->ether_dhost) && \
	!eacmp((h_sa), ((struct ether_header *)(evh))->ether_shost) && \
	((h_prio) == (prio)) && (dhd_ctf_hotbrc_check((dhd), (evh), (ifidx))) && \
	((((struct ether_header *)(evh))->ether_type == HTON16(ETHER_TYPE_IP)) || \
	(((struct ether_header *)(evh))->ether_type == HTON16(ETHER_TYPE_IPV6))))

static INLINE void BCMFASTPATH dhd_rxchain_reset(rxchain_info_t *rxchain);
static void BCMFASTPATH dhd_rxchain_frame(dhd_pub_t *dhd, void *pkt, uint ifidx);
static void BCMFASTPATH dhd_rxchain_commit(dhd_pub_t *dhd);

#define DHD_PKT_CTF_MAX_CHAIN_LEN	64

#endif /* DHD_RX_CHAINING */

static void dhd_prot_h2d_sync_init(dhd_pub_t *dhd);

#if defined(PCIE_D2H_SYNC) /* avoids problems related to host CPU cache */

/**
 * D2H DMA to completion callback handlers. Based on the mode advertised by the
 * dongle through the PCIE shared region, the appropriate callback will be
 * registered in the proto layer to be invoked prior to precessing any message
 * from a D2H DMA ring. If the dongle uses a read barrier or another mode that
 * does not require host participation, then a noop callback handler will be
 * bound that simply returns the msg_type.
 */
static void dhd_prot_d2h_sync_livelock(dhd_pub_t *dhd, msgbuf_ring_t *ring,
                                       uint32 tries, uchar *msg, int msglen);
static uint8 dhd_prot_d2h_sync_seqnum(dhd_pub_t *dhd, msgbuf_ring_t *ring,
                                      cmn_msg_hdr_t *msg, int msglen);
static uint8 dhd_prot_d2h_sync_xorcsum(dhd_pub_t *dhd, msgbuf_ring_t *ring,
                                       cmn_msg_hdr_t *msg, int msglen);
static uint8 dhd_prot_d2h_sync_none(dhd_pub_t *dhd, msgbuf_ring_t *ring,
                                    cmn_msg_hdr_t *msg, int msglen);
static void dhd_prot_d2h_sync_init(dhd_pub_t *dhd);

/**
 * dhd_prot_d2h_sync_livelock - when the host determines that a DMA transfer has
 * not completed, a livelock condition occurs. Host will avert this livelock by
 * dropping this message and moving to the next. This dropped message can lead
 * to a packet leak, or even something disastrous in the case the dropped
 * message happens to be a control response.
 * Here we will log this condition. One may choose to reboot the dongle.
 *
 */
static void
dhd_prot_d2h_sync_livelock(dhd_pub_t *dhd, msgbuf_ring_t *ring, uint32 tries,
                           uchar *msg, int msglen)
{
	uint32 seqnum = ring->seqnum;

	DHD_ERROR(("LIVELOCK DHD<%p> seqnum<%u:%u> tries<%u> max<%lu> tot<%lu>"
		"dma_buf va<%p> msg<%p>\n",
		dhd, seqnum, seqnum% D2H_EPOCH_MODULO, tries,
		dhd->prot->d2h_sync_wait_max, dhd->prot->d2h_sync_wait_tot,
		ring->dma_buf.va, msg));
	prhex("D2H MsgBuf Failure", (uchar *)msg, msglen);
}

/**
 * dhd_prot_d2h_sync_seqnum - Sync on a D2H DMA completion using the SEQNUM
 * mode. Sequence number is always in the last word of a message.
 */
static uint8 BCMFASTPATH
dhd_prot_d2h_sync_seqnum(dhd_pub_t *dhd, msgbuf_ring_t *ring,
                         cmn_msg_hdr_t *msg, int msglen)
{
	uint32 tries;
	uint32 ring_seqnum = ring->seqnum % D2H_EPOCH_MODULO;
	int num_words = msglen / sizeof(uint32); /* num of 32bit words */
	volatile uint32 *marker = (uint32 *)msg + (num_words - 1); /* last word */
	dhd_prot_t *prot = dhd->prot;

	ASSERT(msglen == ring->item_size);

	for (tries = 0; tries < PCIE_D2H_SYNC_WAIT_TRIES; tries++) {
		uint32 msg_seqnum = *marker;
		if (ltoh32(msg_seqnum) == ring_seqnum) { /* dma upto last word done */
			ring->seqnum++; /* next expected sequence number */
			goto dma_completed;
		}

		if (tries > prot->d2h_sync_wait_max)
			prot->d2h_sync_wait_max = tries;

		OSL_CACHE_INV(dhd->osh, msg, msglen); /* invalidate and try again */
#if !(defined(BCM_ROUTER) && defined(DHD_USE_PERIM))
		OSL_CPU_RELAX(); /* CPU relax for msg_seqnum  value to update */
#endif /* !(defined(BCM_ROUTER) && defined(DHD_USE_PERIM)) */

	} /* for PCIE_D2H_SYNC_WAIT_TRIES */

	dhd_prot_d2h_sync_livelock(dhd, ring, tries, (uchar *)msg, msglen);

	ring->seqnum++; /* skip this message ... leak of a pktid */
	return MSG_TYPE_INVALID; /* invalid msg_type 0 -> noop callback */

dma_completed:
	prot->d2h_sync_wait_tot += tries;

	return msg->msg_type;
}

/**
 * dhd_prot_d2h_sync_xorcsum - Sync on a D2H DMA completion using the XORCSUM
 * mode. The xorcsum is placed in the last word of a message. Dongle will also
 * place a seqnum in the epoch field of the cmn_msg_hdr.
 */
static uint8 BCMFASTPATH
dhd_prot_d2h_sync_xorcsum(dhd_pub_t *dhd, msgbuf_ring_t *ring,
                          cmn_msg_hdr_t *msg, int msglen)
{
	uint32 tries;
	uint32 prot_checksum = 0; /* computed checksum */
	int num_words = msglen / sizeof(uint32); /* num of 32bit words */
	uint8 ring_seqnum = ring->seqnum % D2H_EPOCH_MODULO;
	dhd_prot_t *prot = dhd->prot;

	ASSERT(msglen == ring->item_size);

	for (tries = 0; tries < PCIE_D2H_SYNC_WAIT_TRIES; tries++) {
		prot_checksum = bcm_compute_xor32((volatile uint32 *)msg, num_words);
		if (prot_checksum == 0U) { /* checksum is OK */
			if (msg->epoch == ring_seqnum) {
				ring->seqnum++; /* next expected sequence number */
				if (tries) {
					DHD_ERROR(("%s: Sync stall recovered after %d tries"
						"msg_type = %d\n",
						__FUNCTION__, tries, (int)msg->msg_type));
				}
				goto dma_completed;
			}
		}

		if (tries == 0) {
			DHD_ERROR(("%s: Sync stall detected\n", __FUNCTION__));
		}

		if (tries > prot->d2h_sync_wait_max)
			prot->d2h_sync_wait_max = tries;

		OSL_CACHE_INV(dhd->osh, msg, msglen); /* invalidate and try again */
#if !(defined(BCM_ROUTER) && defined(DHD_USE_PERIM))
		OSL_CPU_RELAX(); /* CPU relax for msg_seqnum  value to update */
#endif /* !(defined(BCM_ROUTER) && defined(DHD_USE_PERIM)) */

	} /* for PCIE_D2H_SYNC_WAIT_TRIES */

	dhd_prot_d2h_sync_livelock(dhd, ring, tries, (uchar *)msg, msglen);

	ring->seqnum++; /* skip this message ... leak of a pktid */
	return MSG_TYPE_INVALID; /* invalid msg_type 0 -> noop callback */

dma_completed:
	prot->d2h_sync_wait_tot += tries;

	return msg->msg_type;
}

/**
 * dhd_prot_d2h_sync_none - Dongle ensure that the DMA will complete and host
 * need to try to sync. This noop sync handler will be bound when the dongle
 * advertises that neither the SEQNUM nor XORCSUM mode of DMA sync is required.
 */
static uint8 BCMFASTPATH
dhd_prot_d2h_sync_none(dhd_pub_t *dhd, msgbuf_ring_t *ring,
                       cmn_msg_hdr_t *msg, int msglen)
{
	return msg->msg_type;
}

/**
 * dhd_prot_d2h_sync_init - Setup the host side DMA sync mode based on what
 * dongle advertizes.
 */
static void
dhd_prot_d2h_sync_init(dhd_pub_t *dhd)
{
	dhd_prot_t *prot = dhd->prot;
	msgbuf_ring_t *ring;
	uint16 i;

	prot->d2h_sync_wait_max = 0UL;
	prot->d2h_sync_wait_tot = 0UL;

	prot->d2hring_ctrl_cpln.seqnum = D2H_EPOCH_INIT_VAL;
	prot->d2hring_tx_cpln.seqnum = D2H_EPOCH_INIT_VAL;

	FOREACH_RING_IN_D2HRING_RX_CPLN(prot, ring, i) {
		ring->seqnum = D2H_EPOCH_INIT_VAL;
	}

	if (dhd->d2h_sync_mode & PCIE_IPC_FLAGS_D2H_SYNC_SEQNUM) {
		prot->d2h_sync_cb = dhd_prot_d2h_sync_seqnum;
	} else if (dhd->d2h_sync_mode & PCIE_IPC_FLAGS_D2H_SYNC_XORCSUM) {
		prot->d2h_sync_cb = dhd_prot_d2h_sync_xorcsum;
	} else {
		prot->d2h_sync_cb = dhd_prot_d2h_sync_none;
	}
}

#endif /* PCIE_D2H_SYNC */

/**
 * dhd_prot_h2d_sync_init - Per H2D common ring, setup the msgbuf ring seqnum
 */
static void
dhd_prot_h2d_sync_init(dhd_pub_t *dhd)
{
	dhd_prot_t *prot = dhd->prot;
	prot->h2dring_rxp_subn.seqnum = H2D_EPOCH_INIT_VAL;
	prot->h2dring_ctrl_subn.seqnum = H2D_EPOCH_INIT_VAL;
}

/* +-----------------  End of PCIE DHD H2D DMA SYNC ------------------------+ */

/*
 * +---------------------------------------------------------------------------+
 *
 *  DHD support for Host Memory Extension (HME) service (PCIE IPC Rev 0x82)
 *
 *  PCIE IPC specifies upto N Users that may request memory in host DDR, to
 *  serve as extensions of Dongle memory. HME regions flagged as 'PRIVATE' may
 *  use un-cacheable memory, or even carved out of a bootloader allocated region.
 *
 *  Memory is requested in units of HME pages (4 KBytes). An extension is
 *  bounded to (4 MBytes - 4 KBytes), i.e.  one page less of 4MB. A table of
 *  physical addresses is maintained in the prot layer in LittleEndian form,
 *  accessible to dongle via the pcie_ipc::host_mem_haddr64.
 *
 *  See dhd_prot_init() where the pcie_ipc::host_mem_len and host_mem_haddr64
 *  get populated.
 *
 *  During Host-Dongle PCIE IPC training stage, DHD bus layer explicitly resets
 *  HME (to free any previously allocated DMA bufs, from a previous incarnation
 *  of a dongle firmware download/handshake.
 *
 *
 * Bus layer invocation sequence per dongle firmware instantiation:
 * - dhd_prot_preinit()  : Specifically for msgbuf_rings preinit
 * - dhd_prot_hme_reset(): Free up all prior HME regions
 * - dhd_prot_hme_init() : Invoked if dongle advertizes HME
 * - dhd_prot_init()     : (Re)Initialization of the DHD protocol layer
 *
 *   Each HME user is required to re-initialize itself and adopt the new
 *   HME regions assigned to it.
 *
 * +---------------------------------------------------------------------------+
 */

int
dhd_prot_hme_init(dhd_pub_t *dhd, uint32 users)
{
	uint32 user_id, bytes;

	struct dhd_bus * bus = dhd->bus;
	pcie_ipc_hme_t * pcie_ipc_hme = bus->pcie_ipc_hme;
	dhd_hme_t * hme = &dhd->prot->hme;
	haddr64_t * hme_user_haddr64;

	ASSERT(users > 0);

	/* Free the legacy scratch host mem, if present */
	dhd_prot_host_mem_free(dhd);

	hme->users = users;

	/* Allocate an array of dhd_dma_buf_t */
	bytes = (uint32)(hme->users * sizeof(dhd_dma_buf_t));
	hme->user_dma_buf = (dhd_dma_buf_t*) MALLOCZ(dhd->osh, bytes);
	if (hme->user_dma_buf == (dhd_dma_buf_t*)NULL)
	{
		DHD_ERROR(("%s: PCIe IPC MEMORY FAILURE: "
			"HME DMA Buf Table users %u bytes %u allocation\n",
			__FUNCTION__, hme->users, bytes));
		goto hme_init_failure;
	}

	/* Allocate a dhd_dma_buf_t to hold the table of per user HME haddr64 */
	bytes = (uint32)(hme->users * sizeof(haddr64_t));
	if (dhd_dma_buf_alloc(dhd, &hme->user_haddr64_dma_buf, "hme_user_haddr64",
	                      bytes, DHD_MEM_ALIGN_BITS_MIN))
	{
		DHD_ERROR(("%s: PCIe IPC PROTOCOL FAILURE: "
			"HME Haddr64 Table users %u bytes %u align %u dma_buf allocation\n",
			__FUNCTION__, hme->users, bytes, DHD_MEM_ALIGNMENT_MIN));
		goto hme_init_failure;
	}
	DHD_PCIE_IPC(("\t Protocol: HME Haddr64 Table users %u" DHD_DMA_BUF_FMT "\n",
		hme->users, DHD_DMA_BUF_VAL(hme->user_haddr64_dma_buf)));

	hme_user_haddr64 = (haddr64_t*)hme->user_haddr64_dma_buf.va;

	/* Allocate HME regions for each user */
	for (user_id = 0U; user_id < hme->users; ++user_id)
	{
		int i, pages;
		uint32 sgmts;
		dhd_dma_buf_t * sgmt_dma_buf;
		dhd_dma_buf_t * user_dma_buf = hme->user_dma_buf + user_id;
		pcie_ipc_hme_user_t * pcie_ipc_hme_user;

		pcie_ipc_hme_user = DHD_PCIE_IPC_HME_USER(pcie_ipc_hme, user_id,
			bus->pcie_ipc_hme_user_size);

		if (pcie_ipc_hme_user->pages == 0)
			continue; // HME user not configured

#ifdef DHD_BHM
		if ((pcie_ipc_hme_user->flags & PCIE_IPC_HME_FLAG_BHM) &&
			bus->dngl_bhm_offset) {
			dhd_dma_buf_t	*bhm_dma_buf;
			uint32		bhm_offset = pcie_ipc_hme_user->bhm_offset;

#ifdef MLO_IPC
			if (pcie_ipc_hme_user->flags & PCIE_IPC_HME_FLAG_BHM_MAP) {
				bhm_dma_buf = &bus->bhm_map_mem_dma_buf;
			} else
#endif /* MLO_IPC */
			{
				bhm_dma_buf = &bus->bhm_mem_dma_buf;
			}

			/* Memory is carved from BHM for this HME user. Fill pa, va and len in
			 * user_dma_buf with BHM details but don't touch OS allocated mem fields
			 */
			PHYSADDRLOSET(user_dma_buf->pa, PHYSADDRLO(bhm_dma_buf->pa) + bhm_offset);
			PHYSADDRHISET(user_dma_buf->pa, PHYSADDRHI(bhm_dma_buf->pa));
			user_dma_buf->va = (void *)((uintptr)bhm_dma_buf->va + bhm_offset);
			user_dma_buf->len = PCIE_IPC_HME_BYTES(pcie_ipc_hme_user->pages);

			DHD_PCIE_IPC(("\t Protocol: HME user %2u" DHD_DMA_BUF_FMT "\n",
				user_id, DHD_DMA_BUF_VAL(*user_dma_buf)));
			continue;
		}
#endif /* DHD_BHM */

		/* Request bus layer to alloc using PCIe IPC User HME attributes */
		pages = dhd_hme_buf_alloc(dhd->bus, user_dma_buf, user_id);

		if (pages == 0) continue;

		if (pages < 0) { // BCME_NOMEM
			DHD_ERROR(("%s: PCIe IPC PROTOCOL FAILURE: "
				"HME user %u dma_buf allocation\n", __FUNCTION__, user_id));
			ASSERT(pages >= 0);
			goto hme_init_failure;
		}

		/* The last sgmt save the table of HME haddr64 segments */
		sgmts = 0;
		sgmt_dma_buf = NULL;
		if (pages > PCIE_IPC_HME_NOBHM_PAGES_MAX) {
			if (pcie_ipc_hme_user->flags & PCIE_IPC_HME_FLAG_SGMT) {
				sgmts = CEIL(pages, PCIE_IPC_HME_NOBHM_PAGES_MAX);
				sgmt_dma_buf = (dhd_dma_buf_t*)user_dma_buf->va;
				user_dma_buf = sgmt_dma_buf + sgmts;
			}
		}

		DHD_PCIE_IPC(("\t Protocol: HME user %2u" DHD_DMA_BUF_FMT "\n",
			user_id, DHD_DMA_BUF_VAL(*user_dma_buf)));
		for (i = 0; i < sgmts; i++) {
			DHD_PCIE_IPC(("\t               sgmt %u" DHD_DMA_BUF_FMT "\n",
				i, DHD_DMA_BUF_VAL(*sgmt_dma_buf)));
			sgmt_dma_buf++;
		}

		/* HTOL copy Physical Address into HME address table */
		dhd_base_addr_htolpa(hme_user_haddr64 + user_id, user_dma_buf->pa);

		hme->pages += pages;
		hme->bytes += PCIE_IPC_HME_BYTES(pages);
	}

	/* Successfully allocated all user's requested HME extensions */

	if ((hme->bytes == 0U) &&
#if defined(DHD_BHM)
		(dhd->bus->hme_from_bhm == FALSE) &&
#endif /* DHD_BHM */
		TRUE) {
		/* Oddly no request and no BHM allocs ... but yet dcap1 set? */
		goto hme_init_failure;
	}

	OSL_CACHE_FLUSH(dhd->osh, (void *)hme->user_haddr64_dma_buf.va,
	                hme->user_haddr64_dma_buf.len);

	/* Pre-allocate the RNGCSI dump snapshot buffer here (non-atomic context)
	 * so dhd_rngcsi_dump(), called with DHD_PERIM_LOCK held, never has to
	 * allocate memory. Owned by dhd_pub_t, not dhd_prot_t/hme -- see the
	 * comment on dhd->rngcsi_dump_buf in dhd.h for why: it must survive
	 * dhd_prot_detach() freeing dhd->prot, since dhd_rngcsi_dump_handler()
	 * can still be in flight on the deferred workqueue at that point.
	 */
	if (dhd->rngcsi_dump_buf == NULL) {
		dhd->rngcsi_dump_buf = (uint8 *)MALLOCZ(dhd->osh, RNGCSI_DUMP_DATA_LEN);
		if (dhd->rngcsi_dump_buf == NULL) {
			DHD_ERROR(("%s: RNGCSI dump buffer alloc failed, size=%u\n",
				__FUNCTION__, RNGCSI_DUMP_DATA_LEN));
			/* Non-fatal: dhd_rngcsi_dump() will fail with BCME_NOMEM. */
		}
	}

	return BCME_OK;

hme_init_failure:

	dhd_prot_hme_reset(dhd); /* including the HME user HMOSWP (HYBRIDFW) */
	return BCME_NOMEM;

}   /* dhd_prot_hme_init() */

/**
 * Free any/all HME dma_buf(s) that may have been allocated in a prior dongle
 * instantiation. As new dongle firmware can be uploaded dynamically, the HME
 * users and their specifications can change.
 */
int
dhd_prot_hme_reset(dhd_pub_t *dhd)
{
	uint32 user_id, size;
	dhd_hme_t * hme = &dhd->prot->hme;

	/* dhd->rngcsi_dump_buf is intentionally NOT freed here: it is owned by
	 * dhd_pub_t and outlives repeated hme_reset/hme_init cycles (e.g. FW
	 * reload). See dhd_linux.c, where it is freed once, right after
	 * dhd_deferred_work_deinit() -- the only point at which we know no
	 * dhd_rngcsi_dump_handler() can still be in flight.
	 */

	if (hme->user_dma_buf == (dhd_dma_buf_t*)NULL) return BCME_OK;

	/* Free all HME User regions */
	for (user_id = 0U; user_id < hme->users; ++user_id) {
		dhd_dma_buf_t * user_dma_buf = hme->user_dma_buf + user_id;

		dhd_hme_buf_free(dhd->bus, user_dma_buf, user_id);
	}

	/* Free the DMA-able buffer carrying the table of per user's haddr64 */
	dhd_dma_buf_free(dhd, &hme->user_haddr64_dma_buf, "hme_user_haddr64");

	size = (uint32)(hme->users * sizeof(dhd_dma_buf_t));
	MFREE(dhd->osh, hme->user_dma_buf, size);
	hme->user_dma_buf = (dhd_dma_buf_t*)NULL;

	hme->users = 0U;
	hme->pages = 0U;
	hme->bytes = 0U;

	return BCME_OK;
}	/* dhd_prot_hme_reset() */

/**
 * Get HME user dma_buf
 *
 */
dhd_dma_buf_t *
dhd_prot_hme_get_dma_buf(dhd_pub_t *dhd, uint32 user_id)
{
	dhd_hme_t *hme = &dhd->prot->hme;

	ASSERT(hme->user_dma_buf != (dhd_dma_buf_t*)NULL);

	if (user_id < hme->users) {
		return (hme->user_dma_buf + user_id);
	}

	return NULL;
}

#define BHM_USERNAME_SEPARATOR	"_"
/*
 * Get HME user buffer info
 * * buf_info : output, list of HME user buffer info
 *	(name, buffer va and length).
 *	Caller should allocate enough memory for the buf_info
 * * count : input
 *	Number of members in buf_info
 */
int
dhd_prot_hme_get_buf_info(dhd_pub_t *dhdp, dhd_buf_info_t *buf_info, uint32 user_count)
{
	struct dhd_bus *bus = dhdp->bus;
	pcie_ipc_t *pcie_ipc = &bus->pcie_ipc;
	pcie_ipc_hme_t *pcie_ipc_hme = bus->pcie_ipc_hme;
	dhd_hme_t * hme = &dhdp->prot->hme;
	pcie_ipc_hme_user_t *ipc_hme_user;
	dhd_dma_buf_t *dma_buf;
	int ret = BCME_OK;
	uint i, j, bhm_index = 0;
	bool bhm = FALSE;
	uint hme_drop_user_list[] = {
		PCIE_IPC_HME_USER_SCRMEM,
		PCIE_IPC_HME_USER_CSIMON,
		PCIE_IPC_HME_USER_HMOSWP,
#ifdef BCM_WCM
		PCIE_IPC_HME_USER_WLANCM,
#endif
		PCIE_IPC_HME_USER_AIR_IQ
	};
	uint drop_list_count = ARRAYSIZE(hme_drop_user_list);

	BCM_REFERENCE(bhm_index);
	BCM_REFERENCE(bhm);

	if (!user_count || !buf_info) {
		DHD_ERROR(("%s arg invalid: user_count %d, user_info %p\n",
			__FUNCTION__, user_count, buf_info));
		return BCME_BADARG;
	}

	/* Clear output hme buffer info */
	bzero(buf_info, sizeof(dhd_buf_info_t) * user_count);

	/* HME is not enabled. To avoid error messge return OK */
	if ((pcie_ipc->hcap1 & PCIE_IPC_HCAP1_HOST_MEM_EXTN) == 0) {
		return BCME_OK;
	}

	/* Error check, alloced byte is zero and bhm is false */
	if (hme->bytes == 0 &&
#ifdef DHD_BHM
		bus->hme_from_bhm == FALSE &&
#endif /* DHD_BHM */
		TRUE) {
		return BCME_NOTUP;
	}

	for (i = 0; i < user_count; i++) {
		/* Check this i th hme user is in the drop list
		 * If it is in the list, continue with the next one
		 */
		for (j = 0; j < drop_list_count; j++) {
			if (i == hme_drop_user_list[j]) {
				break;
			}
		}

		/* Hit the drop list, skip this one */
		if (j != drop_list_count) {
			continue;
		}

		/* Clear dma buf info at the start of loop */
		dma_buf = NULL;

		/* Get ipc info for the user */
		ipc_hme_user = DHD_PCIE_IPC_HME_USER(pcie_ipc_hme, i, bus->pcie_ipc_hme_user_size);

		if ((ipc_hme_user->flags & PCIE_IPC_HME_FLAG_BHM) == 0 &&
			ipc_hme_user->pages != 0) {
			/* DHD allocated hme buffer, so get the buffer info with API */
			dma_buf = dhd_prot_hme_get_dma_buf(dhdp, i);
		}
#ifdef DHD_BHM
		else if ((ipc_hme_user->flags & PCIE_IPC_HME_FLAG_BHM) &&
			(bus->dngl_bhm_offset == TRUE)) {
			/* Post PCIE IPC rev 0x8A, dongle sends BHM offset for BHM allocated buffer
			 * and DHD fills the dma_buf (pa, va, len) with BHM details
			 */
			if (ipc_hme_user->pages != 0) {
				dma_buf = dhd_prot_hme_get_dma_buf(dhdp, i);
			}
		} else if ((ipc_hme_user->flags & PCIE_IPC_HME_FLAG_BHM) &&
			ipc_hme_user->pages == 0 &&
			bus->hme_from_bhm == TRUE) {
			/* Buf info for bhm is already updated.
			 * So only append the new name to the end of the existing string
			 * Output string for bhm will be like PKTPGR_LCLPKT_HMOSCB
			 */
			if (bhm == TRUE)  {
				strlcat_s(buf_info[bhm_index].name, BHM_USERNAME_SEPARATOR,
					sizeof(buf_info[bhm_index].name));
				strlcat_s(buf_info[bhm_index].name, ipc_hme_user->name,
					sizeof(buf_info[bhm_index].name));
				continue;
			}

			/* BHM case (PCIe IPC rev <= 0x8A),
			 * DHD does not know about
			 * how much BHM is allocated to the hme user right now.
			 * So, capture whole bhm buffer here
			 * Postprocessing is done by gdb tool
			 */
			dma_buf = &bus->bhm_mem_dma_buf;
			bhm = TRUE;
			/* Backup bhm index to update string later */
			bhm_index = i;
		}
#endif /* DHD_BHM */

		if (!dma_buf) {
			DHD_ERROR(("%s dma_buf is null for HME user %d\n",
				__FUNCTION__, ipc_hme_user->user_id));
			/* When dma buf info is not available, try with the next one */
			continue;
		}

		buf_info[i].buf = dma_buf->va;
		buf_info[i].len = dma_buf->len;
		strlcpy(buf_info[i].name, ipc_hme_user->name, PCIE_IPC_HME_USER_NAME_SIZE);

		/* Accumulate the hme_user segment buffers length for debug dump */
		if ((ipc_hme_user->flags & PCIE_IPC_HME_FLAG_BHM) == 0 &&
			ipc_hme_user->flags & PCIE_IPC_HME_FLAG_SGMT) {
			int sgmt_cnt = dhd_prot_hme_get_sgmt_cnt(dhdp, i);
			int sgmt_idx;
			dhd_buf_info_t sgmt_buf_info;

			buf_info[i].len = 0;
			for (sgmt_idx = 0; sgmt_idx < sgmt_cnt; sgmt_idx++) {
				bzero(&sgmt_buf_info, sizeof(sgmt_buf_info));

				dhd_prot_hme_get_sgmt_buf_info(dhdp, i, &sgmt_buf_info, sgmt_idx);
				if (sgmt_idx == 0) {
					buf_info[i].buf	= sgmt_buf_info.buf;
				}
				buf_info[i].len += sgmt_buf_info.len;
			}
		}
	}

	return ret;
}

void
dhd_prot_hme_get_sgmt_buf_info(dhd_pub_t *dhdp, uint32 user_id,
	dhd_buf_info_t *sgmt_buf_info, uint16 sgmt_idx)
{
	dhd_dma_buf_t *dma_buf;
	struct dhd_bus *bus = dhdp->bus;
	pcie_ipc_hme_t *pcie_ipc_hme = bus->pcie_ipc_hme;
	pcie_ipc_hme_user_t *ipc_hme_user;

	ipc_hme_user = DHD_PCIE_IPC_HME_USER(pcie_ipc_hme, user_id, bus->pcie_ipc_hme_user_size);

	ASSERT(ipc_hme_user->sgmt_avail && sgmt_idx < ipc_hme_user->sgmt_avail);

	dma_buf = dhd_prot_hme_get_dma_buf(dhdp, user_id);
	dma_buf = (dhd_dma_buf_t*)dma_buf->va;
	dma_buf += sgmt_idx;

	sgmt_buf_info->buf = dma_buf->va;
	sgmt_buf_info->len = dma_buf->len;
	snprintf(sgmt_buf_info->name, sizeof(sgmt_buf_info->name),
		"%s_sgmt%d", ipc_hme_user->name, sgmt_idx);
}   /* dhd_prot_hme_get_sgmt_buf_info() */

/* Returns the number of HME users */
uint32
dhd_prot_hme_get_user_cnt(dhd_pub_t *dhdp)
{
	struct dhd_bus *bus = dhdp->bus;
	dhd_hme_t *hme = &dhdp->prot->hme;
	pcie_ipc_t *pcie_ipc = &bus->pcie_ipc;

	/* HME is not enabled */
	if ((pcie_ipc->hcap1 & PCIE_IPC_HCAP1_HOST_MEM_EXTN) == 0) {
		return 0;
	}

	/* Error check, alloced byte is zero and bhm is false */
	if (hme->bytes == 0 &&
#ifdef DHD_BHM
		bus->hme_from_bhm == FALSE &&
#endif /* DHD_BHM */
		TRUE) {
		return 0;
	}

	return hme->users;
}

/* Returns the number of HME users */
uint8
dhd_prot_hme_get_sgmt_cnt(dhd_pub_t *dhdp, uint32 user_id)
{
	struct dhd_bus *bus = dhdp->bus;
	pcie_ipc_hme_t *pcie_ipc_hme = bus->pcie_ipc_hme;
	pcie_ipc_hme_user_t *ipc_hme_user;

	ipc_hme_user = DHD_PCIE_IPC_HME_USER(pcie_ipc_hme, user_id, bus->pcie_ipc_hme_user_size);
	return ipc_hme_user->sgmt_avail;
}

/**
 * +--------------------------------------------------------------------------+
 * CSI Monitor handling
 * +--------------------------------------------------------------------------+
 */

/**
 * Theory of operation:
 * ====================
 *
 * The DHD side of the Channel State Information Monitor (CSIMON) includes
 * reading or consuming the CSI records/structures from the circular ring in
 * the host memory and making them available to the user. DHD
 * CSIMON watchdog is invoked periodically to consume the record
 * and send over a netlink socket or write to a file.
 *
 * The circular ring of CSI records consists of a preamble in addition to the
 * records. The preamble mantains the read index, the write index, and pointer
 * to the start of the records besides the version and the ring item size.
 *
 * In case of a netlink socket, DHD multicasts each record over
 * to a multicast group. The user application needs to become a
 * member of that group to receive the CSI record.
 *
 * In case of a file output, DHD writes the CSI records in a
 * file /var/csimon sequentially as they are read/consumed from
 * the circular ring. The file has a size limit. Once the limit
 * is reached, the next records are not copied and they are
 * essentially dropped. So it is user's responsibility to copy
 * the file out of the AP and remove it. DHD will then create a
 * new file of the same name and start populating the next CSI
 * records.
 *
 * CSI record generation:
 * The dongle sends a null QoS frame to each client in the CSIMON client list
 * periodically. When a client responds with an ACK, the PHY layer computes
 * the CSI based on the PHY preamble. It is stored in SVMP memory. During
 * TxStatus processing, the dongle recognizes the Null frame's ACK and copies
 * the CSI report from the SVMP memory to the host memory in the HME (Host
 * Memory Extension) region in the circular ring of the CSI records. In addition
 * to the CSI report, it also copies additional information like RSSI, MAC
 * address, as a part of the overall CSI record.
 *
 * DHD side statistics:
 * num_records	: Total records read from the circular ring
 * drops	: DHD drops a record if multicasting over netlink
 * fails or the destination file is full
 *
 */

/** Following 3 functions assume csimon has been successfully initialized */
static inline uint32 // Fetch dongle posted WR index
__dhd_csimon_pull_wr(dhd_pub_t *dhdp, dhd_csimon_t *csimon)
{
	OSL_CACHE_INV(dhdp->osh, (void*)(csimon->wr_ptr), sizeof(uint32));

	return *(csimon->wr_ptr);
} // __dhd_csimon_pull_wr()

static inline uint32 // Fetch rd index in preamble shared with dongle
__dhd_csimon_pull_rd(dhd_pub_t *dhdp, dhd_csimon_t *csimon)
{
	OSL_CACHE_INV(dhdp->osh, (void*)(csimon->rd_ptr), sizeof(uint32));

	return *(csimon->rd_ptr);
} // __dhd_csimon_pull_wr()

static inline void // Commit rd pointer and push dongle via preamble
__dhd_csimon_push_rd(dhd_pub_t *dhdp, dhd_csimon_t *csimon)
{
	*(csimon->rd_ptr) = (uint32)csimon->ring.read;
	OSL_CACHE_FLUSH(dhdp->osh, (void*)(csimon->rd_ptr), sizeof(uint32));
} // __dhd_csimon_push_rd()

#ifdef CSIMON_FILE_BUILD
#include <linux/fs.h>

static int
dhd_csimon_file_write(dhd_pub_t *dhd, dhd_csimon_t *csimon, void * csi_buf, ssize_t csi_buf_len)
{
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 0, 0))
	ssize_t		ret;
	struct file     *file;
	loff_t          offset;
	int             flags       = O_RDWR | O_CREAT | O_LARGEFILE | O_SYNC;
	char            filename[sizeof(CSIMON_FILENAME) + 8];
#if LINUX_VERSION_CODE < KERNEL_VERSION(5, 10, 0) || defined(CONFIG_SET_FS)
	mm_segment_t    old_fs = get_fs(); /* current addr_limit: user|kernel space */
	set_fs(KERNEL_DS); /* change to "kernel data segment" address limit */
#endif /* KERNEL < 5.10 || CONFIG_SET_FS */

	ASSERT(csimon != NULL);
	ASSERT(csi_buf != NULL);

	snprintf(filename, sizeof(filename), "%s_wl%u", CSIMON_FILENAME, dhd->unit);

	file = filp_open(filename, flags, 0600);
	if (IS_ERR(file)) {
		DHD_ERROR(("%s filp_open(%s) failed\n", __FUNCTION__, filename));
		ret = PTR_ERR(file);
		csimon->fopen_fails++;
		goto exit2;
	}

	offset = default_llseek(file, 0, SEEK_END); /* seek to EOF */
	if (offset < 0) {
		ret = (ssize_t)offset;
		goto exit1;
	}

	if (offset >= CSIMON_FILESIZE) {    /* csimon file is bounded, drop */
		ret = BCME_NORESOURCE;
		goto exit1;
	}

	ret = kernel_write(file, csi_buf, csi_buf_len, &offset);
	if (ret != csi_buf_len) {
		DHD_ERROR(("%s kernel_write %s failed: %zd\n",
			__FUNCTION__, filename, ret));
		if (ret > 0)
			ret = -EIO;
		goto exit1;
	}

	ret = BCME_OK;

exit1:
	filp_close(file, NULL);

exit2:
#if LINUX_VERSION_CODE < KERNEL_VERSION(5, 10, 0) || defined(CONFIG_SET_FS)
	set_fs(old_fs); // restore saved address limit
#endif /* KERNEL < 5.10 || CONFIG_SET_FS */
	return ret;
#else
	return BCME_OK;
#endif /* LINUX_VERSION_CODE < 4 */
} // dhd_csimon_file_write()
#else /* ! CSIMON_FILE_BUILD */

#ifdef WL_CSIMON_CUST_SENDUP
/* csi report callback register */
int
dhd_csimon_cb_register(dhd_pub_t *dhd, dhd_csimon_cb_t cb)
{
	dhd_prot_t   *prot = dhd->prot;
	dhd_csimon_t *csimon = &prot->csimon;

	csimon->dhd_csimon_cb = cb;
	return BCME_OK;
}
#endif

static int /* send the CSI record over netlink socket to the user application */
dhd_csimon_netlink_send(dhd_csimon_t *csimon, void * csi_buf, ssize_t csi_buf_len)
{
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 0, 0))
	struct sk_buff *skb;
	struct nlmsghdr *nlmh;
	int ret;

	if (csimon->nl_sock == (struct sock *)NULL) {
		DHD_ERROR(("%s: nl mcast not done as nl_sock is NULL\n", __FUNCTION__));
		// ASSERT(0);
		return BCME_NORESOURCE;
	}

	/* Allocate an SKB and its data area */
	skb = alloc_skb(NLMSG_SPACE(csi_buf_len), GFP_KERNEL);
	if (skb == NULL) {
		DHD_ERROR(("Allocation failure!\n"));
		return BCME_NORESOURCE;
	}
	skb_put(skb, NLMSG_SPACE(csi_buf_len));

	/* Fill in the netlink msg header that is at skb->data */
	nlmh = (struct nlmsghdr *)skb->data;
	nlmh->nlmsg_len = NLMSG_SPACE(csi_buf_len);
	nlmh->nlmsg_pid = 0; /* kernel */
	nlmh->nlmsg_flags = 0;

	/* Copy the CSI record into the netlink SKB structure */
	memcpy(NLMSG_DATA(nlmh), csi_buf, csi_buf_len);
	{
		struct timespec64 ts;
		ktime_get_real_ts64(&ts);
		DHD_INFO(("%s: nl multicast at %lu.%lu for skb %p nlmh %p\n",
		          __FUNCTION__, (ulong)ts.tv_sec, ts.tv_nsec/1000, skb, nlmh));
	}

	/* Send the CSI record over netlink multicast */
	ret = netlink_broadcast(csimon->nl_sock, skb, 0, CSIMON_GRP_BIT, GFP_KERNEL);
	if (ret < 0) {
		DHD_ERROR(("%s: nl mcast failed %d sock %p skb %p\n", __FUNCTION__,
		           ret, csimon->nl_sock, skb));
		return ret;
	}
	else {
		DHD_INFO(("%s: nl mcast successful ret %d socket %p skb %p\n",
		           __FUNCTION__, ret, csimon->nl_sock, skb));
	}
#endif	/* LINUX_VERSION_CODE < 4 */
	return BCME_OK;
}
#endif /* ! CSIMON_FILE_BUILD */

static inline void
dhd_csimon_console_print(uint16 *csi_rec)
{
#ifdef CSIMON_PRINT_BUILD
	uint16 mem_len = 256 + 32; // 256 words = 512B for report and 64B for header
	uint num_col = 16;
	int i, j;

	DHD_ERROR(("CSI record for elem idx %d at %p:\n", elem_idx, elem));
	/* Dump the CSI record to the console */
	for (i = 0; i < (mem_len / num_col); i++) {
		for (j = 0; j < num_col; j++) {
			DHD_ERROR(("0x%04x\t", csi_rec[i * num_col + j]));
		}
		DHD_ERROR(("\n"));
	}
#endif /* CSIMON_PRINT_BUILD */
}

int
dhd_csimon_watchdog(dhd_pub_t *dhd)
{
	dhd_prot_t   * prot     = dhd->prot;
	dhd_csimon_t * csimon   = &prot->csimon;
	csimon_ring_elem_t * elem;
	int elem_idx;
#ifndef CSIMON_FILE_BUILD
	int ret;
#endif

	/* coverity[dead_error_line] */
	if ((dhd->tickcnt % CSIMON_POLL_10MSEC_TICKS) != 0) return BCME_OK;

	if ((dhd->csi_monitor == FALSE) || (csimon->ipc_hme == NULL))
		return BCME_UNSUPPORTED;

#ifdef CSIMON_FILE_BUILD
	if (csimon->fopen_fails >= CSIMON_FILE_OPEN_FAIL_LIMIT)
		return BCME_NODEVICE;
#endif

	/* Check whether dongle has completed the configuration of the preamble */
	if (csimon->ipc_hme->preamble.table_daddr32 == 0U) {
		OSL_CACHE_INV(dhd->osh, &(csimon->ipc_hme->preamble), sizeof(csimon_preamble_t));
		if (csimon->ipc_hme->preamble.table_daddr32 == 0U) return BCME_OK;
	}

	/* Refresh the ring's write index */
	csimon->ring.write = (int)__dhd_csimon_pull_wr(dhd, csimon);

	if (csimon->ring.write >= CSIMON_RING_ITEMS_MAX) {
		/* it is invalid case and it cause infinite while loop below */
		DHD_ERROR(("%s: invalid ring.write %d\n", __FUNCTION__, csimon->ring.write));
		return BCME_ERROR;
	}

	/* Transfer the CSI records present in the host memory ring to a file */
	while ((elem_idx = bcm_ring_cons(&csimon->ring, CSIMON_RING_ITEMS_MAX))
	            != BCM_RING_EMPTY)
	{
		elem = CSIMON_TABLE_IDX2ELEM(csimon->table, elem_idx);
		OSL_CACHE_INV(dhd->osh, (void*)(elem), CSIMON_RING_ITEM_SIZE);

		/* print on console if enabled */
		dhd_csimon_console_print((uint16 *)(elem->data));

#ifdef CSIMON_FILE_BUILD
		if (dhd_csimon_file_write(dhd, csimon, elem->data, CSIMON_RING_ITEM_SIZE)) {
			csimon->drops++;
			DHD_ERROR(("%s: CSIMON file write %u\n", __FUNCTION__, csimon->drops));
		}
#else /* ! CSIMON_FILE_BUILD */
		/* transfer the CSI records over netlink socket */
		ret = BCME_UNSUPPORTED;
#ifdef WL_CSIMON_CUST_SENDUP
		if (csimon->dhd_csimon_cb) {
			ret = csimon->dhd_csimon_cb(dhd, elem->data, CSIMON_RING_ITEM_SIZE);
			DHD_INFO(("dhd_csimon_cb: ret%d\n", ret));
		}
#endif
		if (ret != BCME_OK) {
			if (dhd_csimon_netlink_send(csimon, elem->data, CSIMON_RING_ITEM_SIZE)) {
				csimon->drops++;
				DHD_ERROR(("%s: CSIMON drops with nl send %u\n", __FUNCTION__,
					csimon->drops));
			}
		}
#endif /* ! CSIMON_FILE_BUILD */

		/* Zero out the slot after processing so it is clean for the next capture */
		memset(elem->data, 0, CSIMON_RING_ITEM_SIZE);
		OSL_CACHE_FLUSH(dhd->osh, (void*)(elem->data), CSIMON_RING_ITEM_SIZE);

		csimon->num_records++;
	}

	__dhd_csimon_push_rd(dhd, csimon);

	return BCME_OK;
}  // dhd_csimon_watchdog()

int
dhd_csimon_dump(dhd_pub_t *dhd)
{
	dhd_prot_t * prot = dhd->prot;
	dhd_csimon_t * csimon = &prot->csimon;

	if (dhd->csi_monitor == FALSE) {
		DHD_ERROR(("CSIMON not enabled\n"));
		return BCME_UNSUPPORTED;
	}
	if (csimon->ipc_hme == (csimon_ipc_hme_t*)NULL) {
		DHD_ERROR(("CSIMON not initialized\n"));
		return BCME_UNSUPPORTED;
	}

	OSL_CACHE_INV(dhd->osh, &(csimon->ipc_hme->preamble), sizeof(csimon_preamble_t));
	DHD_ERROR(("CSIMON: HOST" CSIMON_VRP_FMT " DNGL" CSIMON_VRP_FMT "\n",
		CSIMON_VRP_VAL(CSIMON_VERSIONCODE),
		CSIMON_VRP_VAL(csimon->ipc_hme->preamble.version_code)));

#ifndef CSIMON_FILE_BUILD
	DHD_ERROR(("Netlink subsystem for CSIMON: %d\n",
	           dhd->unit == 0 ? NETLINK_CSIMON0 : (dhd->unit == 1 ?
	           NETLINK_CSIMON1 : NETLINK_CSIMON2)));
#endif

	DHD_ERROR(("\ttable %p == daddr32 %08x, elem sz %u == %u\n",
		csimon->table, csimon->ipc_hme->preamble.table_daddr32,
		CSIMON_RING_ITEM_SIZE, csimon->ipc_hme->preamble.elem_size));
	DHD_ERROR(("\t<wr,rd> ring<%02u,%02u> preamble<%02u,%02u> "
		"#record xfers %u drops %u\n",
		csimon->ring.write, csimon->ring.read,
		__dhd_csimon_pull_wr(dhd, csimon), __dhd_csimon_pull_rd(dhd, csimon),
		csimon->num_records, csimon->drops));

	return BCME_OK;
} // dhd_csimon_dump()

int
dhd_csimon_init(dhd_pub_t *dhd)
{
	dhd_prot_t   *prot   = dhd->prot;
	dhd_csimon_t *csimon = &prot->csimon;
	csimon_ipc_hme_t *ipc_hme;

	if (dhd->csi_monitor == FALSE) {
		return BCME_UNSUPPORTED;
	}

	memset(csimon, 0, sizeof(dhd_csimon_t));

	ASSERT(prot->hme.user_dma_buf != (dhd_dma_buf_t*)NULL);
	ipc_hme = (csimon_ipc_hme_t *)
	          ((prot->hme.user_dma_buf + PCIE_IPC_HME_USER_CSIMON)->va);

	if (ipc_hme == NULL) {
		DHD_ERROR(("%s: PCIe IPC MEMORY FAILURE: "
			"CSIMON DMA buffer not allocated.\n", __FUNCTION__));
		return BCME_UNSUPPORTED;
	}
	csimon->ipc_hme = ipc_hme;
	csimon->wr_ptr  = &ipc_hme->preamble.write_idx.u32;
	csimon->rd_ptr  = &ipc_hme->preamble.read_idx.u32;
	csimon->table   = &ipc_hme->table[0];
	bcm_ring_init(&csimon->ring);

	/* Clear entire CSIMON ring table to prevent uninitialized memory in initial captures */
	memset(csimon->table, 0, sizeof(ipc_hme->table));
	OSL_CACHE_FLUSH(dhd->osh, (void*)csimon->table, sizeof(ipc_hme->table));

#ifndef CSIMON_FILE_BUILD
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 0, 0))
	{
		int nl_id = 0;

		/* There is a netlink socket per radio */
		if (dhd->unit == 0) {
			nl_id = NETLINK_CSIMON0;
		} else if (dhd->unit == 1) {
			nl_id = NETLINK_CSIMON1;
		} else { /* Third radio */
			nl_id = NETLINK_CSIMON2;
		}
		/* Call netlink_kernel_create in non atomic context
		 * by doing dhd_unlock/netlink operation/dhd_lock
		 */
		DHD_UNLOCK(dhd);
		csimon->nl_sock = netlink_kernel_create(&init_net, nl_id, NULL);
		DHD_LOCK(dhd);
		if (csimon->nl_sock == NULL) {
			DHD_ERROR(("Failed creating netlink: radio unit idx %d, nl_id %d\n",
			           dhd->unit, nl_id));
		} else {
			DHD_ERROR(("Created netlink: radio unit idx %d, nl_id %d\n",
			           dhd->unit, nl_id));
		}
	}
#endif	/* LINUX_VERSION_CODE < 4 */
#endif /* ! CSIMON_FILE_BUILD */
	DHD_ERROR(("CSIMON: HOST" CSIMON_VRP_FMT "\n",
		CSIMON_VRP_VAL(CSIMON_VERSIONCODE)));

	return BCME_OK;
}  // dhd_csimon_init()

#ifndef CSIMON_FILE_BUILD
/*
 * Deferred work handler for CSIMON cleanup
 * This handler runs in workqueue context and can safely call
 * netlink_kernel_release() which may sleep.
 * Any other defered task can be added,if needed in future.
 *
 * This fixes the "sleeping function called from invalid context" bug that occurs
 * when dhd_prot_detach() is called from atomic context during driver unload(rmmod dhd)/reboot.
 *
 *  @dhd: dhd_pub_t pointer
 *  @event_data: csimon structure pointer (cast from void*)
 *  @event: DHD_WQ_WORK_CSIMON_FINI
 */
static void
dhd_csimon_fini_handler(dhd_pub_t *dhd, void *event_data, enum dhd_wq_event event)
{
	struct sock *nl_sock = (struct sock *)event_data;

	/* Verify this handler is called with the correct event type */
	ASSERT(event == DHD_WQ_WORK_CSIMON_FINI);

	DHD_TRACE(("%s: Releasing CSIMON netlink socket in workqueue context\n", __FUNCTION__));

	if (nl_sock) {
		/* This is safe to call in workqueue context as it can sleep */
		netlink_kernel_release(nl_sock);
		DHD_INFO(("%s: CSIMON netlink socket released\n", __FUNCTION__));
	}

	/* Disable the event after cleanup completes to complete the lifecycle */
	dhd_deferred_work_disable(dhd, BIT(DHD_WQ_WORK_CSIMON_FINI));
}
#endif /* !CSIMON_FILE_BUILD */

int
dhd_csimon_fini(dhd_pub_t *dhd, dhd_csimon_t *csimon)
{
	if (csimon->ipc_hme == (csimon_ipc_hme_t*)NULL)
		return BCME_UNSUPPORTED;

#ifndef CSIMON_FILE_BUILD
	if (csimon->nl_sock) {
		/* Schedule the netlink socket release via DHD workqueue
		 * This ensures netlink_kernel_release() is called in a context
		 * where it's safe to sleep
		 */
		int ret;
		ret = dhd_deferred_schedule_work(dhd, (void *)csimon->nl_sock,
				DHD_WQ_WORK_CSIMON_FINI, dhd_csimon_fini_handler,
				DHD_WORK_PRIORITY_LOW);

		if (ret != DHD_WQ_STS_OK) {
			DHD_ERROR(("%s: Failed to schedule CSIMON fini work, status=%d\n",
					__FUNCTION__, ret));
			/* Fallback: release directly may cause issues like kernel warning.
			 * if called under lock.
			 */
			netlink_kernel_release(csimon->nl_sock);
		} else {
			DHD_TRACE(("%s: Scheduled CSIMON netlink release via workqueue\n",
				__FUNCTION__));
		}
		csimon->nl_sock = (struct sock *)NULL;
	}
#endif /* !CSIMON_FILE_BUILD */
	return BCME_OK;
} // dhd_csimon_fini()

#include <linux/fs.h>

/* File write function for RNG CSI data in FD mode */
static int
dhd_rngcsi_file_write(char *filename, uint8 *rngcsi_data, uint32 rngcsi_data_len)
{
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 0, 0))
	ssize_t ret;
	int flags = O_RDWR | O_CREAT | O_LARGEFILE | O_SYNC | O_TRUNC;
	loff_t offset = 0;
	struct file *file;
#if LINUX_VERSION_CODE < KERNEL_VERSION(5, 10, 0) || defined(CONFIG_SET_FS)
	mm_segment_t  old_fs;

	old_fs = get_fs(); /* current addr_limit: user|kernel space */
	set_fs(KERNEL_DS); /* change to "kernel data segment" address limit */
#endif /* KERNEL < 5.10 || CONFIG_SET_FS */

	file = filp_open(filename, flags, 0600);
	if (IS_ERR(file)) {
		DHD_ERROR(("%s filp_open(%s) failed\n", __FUNCTION__, filename));
		ret = PTR_ERR(file);
		goto exit2;
	}

	ret = kernel_write(file, rngcsi_data, rngcsi_data_len, &offset);
	if (ret != rngcsi_data_len) {
		DHD_ERROR(("%s kernel_write %s failed: %zd\n",
			__FUNCTION__, filename, ret));
		if (ret > 0) {
			ret = -EIO;
		}
		goto exit1;
	}

	ret = BCME_OK;

exit1:
	filp_close(file, NULL);

exit2:
#if LINUX_VERSION_CODE < KERNEL_VERSION(5, 10, 0) || defined(CONFIG_SET_FS)
	set_fs(old_fs); // restore saved address limit
#endif /* KERNEL < 5.10 || CONFIG_SET_FS */
	return ret;
#else
	return BCME_OK;
#endif /* LINUX_VERSION_CODE < 4 */
} // dhd_rngcsi_file_write()

/* From ftm_hal.c */
#define ISTA_RNGCSI_FILE_TX  "/var/tof_init_tx"
#define ISTA_RNGCSI_FILE_RX  "/var/tof_init_rx"
#define RSTA_RNGCSI_FILE_TX  "/var/tof_rsp_tx"
#define RSTA_RNGCSI_FILE_RX  "/var/tof_rsp_rx"
#define CSI_FILENAME_LEN     48
/* Offset at which actual CSI including its PHY header starts */
#define CSI_REPORT_START_OFFSET         8
#define CSI_REPORT_START_OFFSET_REV139  4

/*
 * Deferred work handler for the RNGCSI dump.
 * Runs in workqueue (process) context, so it may safely call filp_open(),
 * kernel_write() (O_SYNC) and filp_close(), none of which are safe from the
 * atomic (spin_lock_bh) context dhd_rngcsi_dump() is called from.
 *
 * Deliberately touches ONLY dhd_pub_t-level state (dhd->rngcsi_dump_buf,
 * dhd->rngcsi_dump_busy) and never dhd->prot: dhd_prot_detach() frees
 * dhd->prot *before* dhd_deferred_work_deinit() drains/cancels any handler
 * still in flight on this workqueue (see dhd_linux.c), so by the time this
 * handler runs, dhd->prot may already be gone. dhd_pub_t itself, and this
 * buffer (freed only after dhd_deferred_work_deinit() -- see dhd_linux.c),
 * are guaranteed to still be valid. This mirrors how dhd_csimon_fini_handler()
 * avoids touching dhd->prot for the same reason.
 *
 *  @dhd: dhd_pub_t pointer
 *  @event_data: is_rsta, packed into the pointer itself (no allocation)
 *  @event: DHD_WQ_WORK_RNGCSI_DUMP
 */
static void
dhd_rngcsi_dump_handler(dhd_pub_t *dhd, void *event_data, enum dhd_wq_event event)
{
	uint32 is_rsta = (uint32)(long)event_data;
	uint8 *rngcsi_data = dhd->rngcsi_dump_buf;
	int i, off;
	int nfail = 0;
	char filename_tx[CSI_FILENAME_LEN];
	char filename_rx[CSI_FILENAME_LEN];
	char filename[CSI_FILENAME_LEN] = {0};
	uint32 csi_report_start_offset, rngcsi_data_len;
	static uint16 count = 0;

	ASSERT(event == DHD_WQ_WORK_RNGCSI_DUMP);

	DHD_ERROR(("%s: enter is_rsta=%d in_atomic=%d irqs_disabled=%d\n",
		__FUNCTION__, is_rsta, in_atomic(), irqs_disabled()));

	if (is_rsta) {
		strlcpy(filename_rx, RSTA_RNGCSI_FILE_RX, CSI_FILENAME_LEN);
		strlcpy(filename_tx, RSTA_RNGCSI_FILE_TX, CSI_FILENAME_LEN);
	} else {
		strlcpy(filename_tx, ISTA_RNGCSI_FILE_TX, CSI_FILENAME_LEN);
		strlcpy(filename_rx, ISTA_RNGCSI_FILE_RX, CSI_FILENAME_LEN);
	}

	if (dhd_macdbg_corerev(dhd) == 139) {
		csi_report_start_offset = CSI_REPORT_START_OFFSET_REV139;
	} else {
		csi_report_start_offset = CSI_REPORT_START_OFFSET;
	}
	rngcsi_data_len = CIR_BFR_ENTRY_SIZE - csi_report_start_offset;

	for (i = 0; i < CIR_BFR_NUM_ENTRIES; i++) {
		uint8 seq_num;
		const char *prefix;

		off = (i * CIR_BFR_ENTRY_SIZE) + csi_report_start_offset;

		/* Defensive bounds check: never read past the snapshot buffer
		 * (dhd->rngcsi_dump_buf, RNGCSI_DUMP_DATA_LEN bytes). With the
		 * current corerev-derived csi_report_start_offset (4 or 8) this
		 * is always satisfied, but guard explicitly so a future change to
		 * the offset/entry-size/entry-count constants can never turn into
		 * an out-of-bounds read here.
		 */
		if (csi_report_start_offset >= CIR_BFR_ENTRY_SIZE ||
		    ((uint32)off + rngcsi_data_len) > RNGCSI_DUMP_DATA_LEN ||
		    ((uint32)off + 4) > RNGCSI_DUMP_DATA_LEN) {
			DHD_ERROR(("%s: entry %d bounds check failed "
				"(off=%d len=%u cap=%u), stopping\n", __FUNCTION__,
				i, off, rngcsi_data_len, RNGCSI_DUMP_DATA_LEN));
			break;
		}

		/* Extract sequence number from bits 31:24 of the first 32-bit word of CSI header.
		 * Since the header is little-endian, bits 31:24 are exactly at byte offset 3.
		 */
		seq_num = rngcsi_data[off + 3];

		if ((i % 2) == 0) {
			prefix = is_rsta ? filename_rx : filename_tx;
		} else {
			prefix = is_rsta ? filename_tx : filename_rx;
		}

		snprintf(filename, CSI_FILENAME_LEN, "%s_%04u_seq%03u.bin",
			prefix, count, seq_num);

		if ((i % 2) != 0) {
			count++;
		}

		if (dhd_rngcsi_file_write(filename, &rngcsi_data[off],
				rngcsi_data_len) != BCME_OK) {
			DHD_ERROR(("%s: RNGCSI dump file write error: %s\n",
				__FUNCTION__, filename));
			nfail++;
		}
	}

	DHD_ERROR(("%s: done is_rsta=%d wrote=%d/%d failed=%d\n",
		__FUNCTION__, is_rsta, CIR_BFR_NUM_ENTRIES - nfail,
		CIR_BFR_NUM_ENTRIES, nfail));

	/* Only after all reads of dump_buf above are complete: clear dump_busy
	 * under DHD_PERIM_LOCK, the same lock dhd_rngcsi_dump() checks/sets it
	 * under, so a new dump can safely reuse dump_buf. dhd (dhd_pub_t) is
	 * guaranteed valid here regardless of dhd->prot's state -- see the
	 * function comment above.
	 */
	DHD_LOCK(dhd);
	dhd->rngcsi_dump_busy = FALSE;
	DHD_UNLOCK(dhd);
} // dhd_rngcsi_dump_handler()

/*
 * For FD mode, get RNG CSI data from HME buffer and schedule a deferred
 * dump of that data to debug files in /var.
 *
 * Called with DHD_PERIM_LOCK (spin_lock_bh) held, so this must not sleep and
 * must not allocate memory: it only snapshots the HME buffer into the
 * pre-allocated dhd->rngcsi_dump_buf and schedules the file write, which
 * runs later in dhd_rngcsi_dump_handler() on the DHD workqueue.
 */
int
dhd_rngcsi_dump(dhd_pub_t *dhd, uint32 is_rsta)
{
	dhd_dma_buf_t *rngcsi_dma_buf;
	uint8 *rngcsi_data;
	int ret;

	/* Diagnostic: this call site is the one that used to sleep (O_SYNC
	 * file I/O) while DHD_PERIM_LOCK (spin_lock_bh) was held, which is
	 * what caused the original "scheduling while atomic" -> fatal vfree()
	 * panic (see CS00012465317). If that panic recurs even with this fix,
	 * this line tells us whether it is still in_atomic()/irqs_disabled()
	 * here -- if so the caller (e.g. the ioctl wrapper) is the remaining
	 * offender, not this function.
	 */
	DHD_ERROR(("%s: enter is_rsta=%d in_atomic=%d irqs_disabled=%d\n",
		__FUNCTION__, is_rsta, in_atomic(), irqs_disabled()));

	/* dhd_prot_hme_get_dma_buf() bounds-checks PCIE_IPC_HME_USER_RNGCSI (20)
	 * against the dongle-advertised hme->users (e.g. PCIe IPC rev 0x82/0x83
	 * caps this at 8) before indexing into hme->user_dma_buf, instead of
	 * the raw "user_dma_buf + PCIE_IPC_HME_USER_RNGCSI" pointer arithmetic
	 * this used to do, which could read out of bounds on such dongles.
	 */
	rngcsi_dma_buf = dhd_prot_hme_get_dma_buf(dhd, PCIE_IPC_HME_USER_RNGCSI);
	if (rngcsi_dma_buf == NULL || rngcsi_dma_buf->va == NULL) {
		DHD_ERROR(("%s: RNGCSI HME buffer not allocated\n", __FUNCTION__));
		return BCME_NOTREADY;
	}
	if (rngcsi_dma_buf->len < RNGCSI_DUMP_DATA_LEN) {
		DHD_ERROR(("%s: RNGCSI HME buffer too small: len=%u need=%u\n",
			__FUNCTION__, rngcsi_dma_buf->len, RNGCSI_DUMP_DATA_LEN));
		return BCME_BUFTOOSHORT;
	}
	rngcsi_data = (uint8 *)rngcsi_dma_buf->va;

	if (dhd->rngcsi_dump_buf == NULL) {
		DHD_ERROR(("%s: RNGCSI dump buffer not allocated\n", __FUNCTION__));
		return BCME_NOMEM;
	}

	if (dhd->rngcsi_dump_busy) {
		DHD_ERROR(("%s: previous RNGCSI dump still in progress\n", __FUNCTION__));
		return BCME_BUSY;
	}
	dhd->rngcsi_dump_busy = TRUE;

	(void)memcpy_s(dhd->rngcsi_dump_buf, RNGCSI_DUMP_DATA_LEN,
		rngcsi_data, RNGCSI_DUMP_DATA_LEN);

	ret = dhd_deferred_schedule_work(dhd, (void *)(long)is_rsta, DHD_WQ_WORK_RNGCSI_DUMP,
			dhd_rngcsi_dump_handler, DHD_WORK_PRIORITY_LOW);
	if (ret != DHD_WQ_STS_OK) {
		DHD_ERROR(("%s: failed to schedule RNGCSI dump work, status=%d\n",
			__FUNCTION__, ret));
		dhd->rngcsi_dump_busy = FALSE;
		return BCME_ERROR;
	}

	DHD_ERROR(("%s: scheduled RNGCSI dump work is_rsta=%d\n", __FUNCTION__, is_rsta));

	return BCME_OK;
} // dhd_rngcsi_dump()

/*
 * +---------------------------------------------------------------------------+
 * PCIE DMA-able buffer. Sets up a dhd_dma_buf_t object, which includes the
 * virtual and physical address, the buffer lenght and the DMA handler.
 * A secdma handler is also included in the dhd_dma_buf object.
 * +---------------------------------------------------------------------------+
 */

static INLINE void
dhd_base_addr_htolpa(haddr64_t *base_addr, dmaaddr_t pa)
{
	HADDR64_LO_SET_HTOL((*base_addr), PHYSADDRLO(pa));
	HADDR64_HI_SET_HTOL((*base_addr), PHYSADDRHI(pa));
}

/**
 * +---------------------------------------------------------------------------+
 * DHD DMA-able Buffer Management Abstract Data Type
 * +---------------------------------------------------------------------------+
 */
#define DHD_DMA_BUF_DO_AUDIT        ((bool)(TRUE))
#define DHD_DMA_BUF_NO_AUDIT        ((bool)(FALSE))
static void dhd_dma_buf_reset_audit(dhd_pub_t *dhd, dhd_dma_buf_t *dma_buf,
                const char *str, bool with_audit);
static void dhd_dma_buf_free_audit(dhd_pub_t *dhd, dhd_dma_buf_t *dma_buf,
                const char *str, bool with_audit);

/**
 * +---------------------------------------------------------------------------+
 * dhd_dma_buf_audit - DHD DMA Buffer Audits:
 *
 *  1. A DMA-able memory buffer is present.
 *  2. Minimum (8 Byte) alignment is observed.
 *  3. Memory does not wrap around a 0xFFFFFFFF boundary.
 *     Dongle may perform a 32 bit pointer arithmetic (i.e. no carryover)
 *  4. Alignment adjustment of virtual address given to user does not cause an
 *     overflow of the memory allocated by the OS.
 * +---------------------------------------------------------------------------+
 */
int
dhd_dma_buf_audit(dhd_pub_t *dhd, dhd_dma_buf_t *dma_buf, const char *str)
{
	/* dongle may use physical addresses in 32b arithmetic */
	uint32  pa_base, pa_end;

	/* Audit 1. A DMA-able memory buffer is present */
	ASSERT(dma_buf);
	ASSERT(dma_buf->va   != (void*)NULL);
	ASSERT(dma_buf->len  != 0U);

	/* Audit 2. Minimum (8 Byte) alignment is observed. */
	pa_base = PHYSADDRLO(dma_buf->pa);
	// ASSERT(pa_base != 0U);
	ASSERT(ISALIGNED(pa_base, DHD_MEM_ALIGNMENT_MIN)); /* 8 Byte alignment */

	/* Audit 3. Memory does not wrap around a 0xFFFFFFFF boundary. */
	pa_end = (pa_base + dma_buf->len); /* end of physical memory */
	if (pa_end < pa_base) { /* 32 bit arithmetic excludes carryover */
		DHD_ERROR(("%s: PCIe IPC MEMORY FAILURE: "
			"%s" DHD_DMA_BUF_OS_FMT " 32bit arithmetic wrap\n",
			__FUNCTION__, str, DHD_DMA_BUF_OS_VAL(*dma_buf)));
		ASSERT(0);
		return BCME_ERROR;
	}

	/* Audit 4. Buffer overflow check for dhd_dma_buf_alloc() memory */
	if (dma_buf->_mem) {
		uintptr va_base, mem_base;
		va_base  = (uintptr)(dma_buf->va);   /* adjusted base with alignment */
		mem_base = (uintptr)(dma_buf->_mem); /* OS allocated memory base */
		if ((va_base + dma_buf->len) > (mem_base + dma_buf->_alloced)) {
			DHD_ERROR(("%s: PCIe IPC MEMORY FAILURE: "
				"%s" DHD_DMA_BUF_OS_FMT " overflow\n",
				__FUNCTION__, str, DHD_DMA_BUF_OS_VAL(*dma_buf)));
			ASSERT(0);
			return BCME_ERROR;
		}
	}

	return BCME_OK;

}   /* dhd_dma_buf_audit() */

/**
 * +---------------------------------------------------------------------------+
 * dhd_dma_buf_reset - Reset a cache coherent DMA-able buffer.
 * - zero out the memory buffer
 * - invalidate the cache. No-op on systems with Coherency in HW.
 * +---------------------------------------------------------------------------+
 */
void
dhd_dma_buf_reset_audit(dhd_pub_t *dhdp, dhd_dma_buf_t *dma_buf,
	const char *str, bool with_audit)
{
	if ((dma_buf == NULL) || (dma_buf->_mem == (uintptr)NULL)) {
		return;
	}

	if (with_audit == DHD_DMA_BUF_DO_AUDIT) {
		(void)dhd_dma_buf_audit(dhdp, dma_buf, str);
	}

	/* Zero out the entire "OS allocated" memory and cache flush */
	memset((void*)dma_buf->_mem, 0, dma_buf->_alloced);
	OSL_CACHE_FLUSH(dhdp->osh, (void *)dma_buf->_mem, dma_buf->_alloced);

}   /* dhd_dma_buf_reset_audit() */

void
dhd_dma_buf_reset(dhd_pub_t *dhd, dhd_dma_buf_t *dma_buf, const char *str)
{
	dhd_dma_buf_reset_audit(dhd, dma_buf, str, DHD_DMA_BUF_DO_AUDIT);
}   /* dhd_dma_buf_reset() */

/**
 * +---------------------------------------------------------------------------+
 * dhd_dma_buf_free - Free a DMA-able buffer that was previously allocated using
 * dhd_dma_buf_alloc().
 * - OS allocate memory is freed to the OS.
 * - dhd_dma_buf context is zeroed.
 * +---------------------------------------------------------------------------+
 */
void
dhd_dma_buf_free_audit(dhd_pub_t *dhd, dhd_dma_buf_t *dma_buf,
	const char *str, bool with_audit)
{
	osl_t *osh = dhd->osh;

	ASSERT(dma_buf);

	if (dma_buf->_mem == (uintptr)NULL) {
		memset(dma_buf, 0, sizeof(*dma_buf));
		return; /* Allow for free invocation, when alloc failed */
	}

	if (with_audit == DHD_DMA_BUF_DO_AUDIT) {
		(void)dhd_dma_buf_audit(dhd, dma_buf, str);
	}
	/* DEBUG: dhd_dma_buf_reset_audit(dhd, dma_buf, DHD_DMA_BUF_NO_AUDIT) */

	DMA_FREE_CONSISTENT(osh, /* Free "OS allocated" memory */
			(void*)dma_buf->_mem, dma_buf->_alloced, dma_buf->pa, dma_buf->dmah);

	memset(dma_buf, 0, sizeof(*dma_buf));

}   /* dhd_dma_buf_free_audit() */

void
dhd_dma_buf_free(dhd_pub_t *dhd, dhd_dma_buf_t *dma_buf, const char *str)
{
	dhd_dma_buf_free_audit(dhd, dma_buf, str, DHD_DMA_BUF_DO_AUDIT);
}   /* dhd_dma_buf_free() */

/**
 * +---------------------------------------------------------------------------+
 * dhd_dma_buf_alloc - Allocate an aligned coherent DMA-able buffer.
 *
 * Alignment: The underlying Kernel OS memory manager need only serve an 8 Byte
 *      aligned memory (GNU, sizeof unsigned long long: DHD_MEM_ALIGNMENT_MIN).
 *      When an alignment (specified in align_bits) of larger than the minimum
 *      alignment (1 << DHD_MEM_ALIGN_BITS_MIN) is requested, the size is
 *      readjusted (increased by the alignment number of bytes). The readjusted
 *      size is requested from the OS memory manager. An aligned physical memory
 *      is carved from the OS allocated memory.
 *      Actual memory allocated by the OS is saved in private dhd_dma_buf::_mem
 *      virtual address, and dhd_dma_buf::_alloced length fields.
 *      Aligned memory allocated to user is in dhd_dma_buf::<va, pa, len>
 * Padding: User specified memory length is increased by DHD_DMA_BUF_PAD_LENGTH,
 *      to ensure that a DMA-able buffer is fully contained within a cacheline.
 *      i.e. the adjacent memory that may be used by a different application
 *      does not share a cacheline with the DMA-able buffer. This requirement is
 *      imposed on platforms where Cache Coherency is via explicit Software
 *      invoked Cache-Ops, (i.e. SW coherency).
 *
 * Return: BCME_OK on success. non-zero negative BCME error code on failure.
 * +---------------------------------------------------------------------------+
 */
int /* BCME_OK or BCME error code */
dhd_dma_buf_alloc(dhd_pub_t *dhd, dhd_dma_buf_t *dma_buf, const char *str,
                  uint32 buf_len, uint32 align_bits)
{
	int ret = BCME_OK;
	uint32 padding, alignment; /* bytes to accommodate padding and alignment */

	ASSERT(dma_buf != (dhd_dma_buf_t*)NULL);
	ASSERT(dma_buf->va == (void*)NULL);
	ASSERT(dma_buf->len == 0U);

	alignment = (align_bits > DHD_MEM_ALIGN_BITS_MIN) ? (1 << align_bits) : 0U;
	padding = (buf_len % DHD_DMA_BUF_PAD_LENGTH) ? DHD_DMA_BUF_PAD_LENGTH : 0U;

	if (align_bits <= DHD_DMA_BUF_4KB_ALIGN_BITS) {
		/* Do allocation without alignment to avoid memory waste,
		 * expect linux return at 4KB alignment already
		 */
		/* dhd_dma_buf::_mem and dhd_dma_buf::_alloced used in dhd_dma_buf_free */
		dma_buf->_mem = (uintptr) DMA_ALLOC_CONSISTENT(dhd->osh,
				buf_len + padding, /* OS may not perform alignment */
				0, &dma_buf->_alloced, &dma_buf->pa, &dma_buf->dmah);

		if (dma_buf->_mem == (uintptr)NULL) {
			ret = BCME_NOMEM;
			goto dma_buf_alloc_failure;
		}

		/* Check alignment */
		if (ISALIGNED(PHYSADDRLO(dma_buf->pa), (1 << align_bits))) {
			dma_buf->len = buf_len; /* not including alignment or padded bytes */
			dma_buf->va  = (void*)dma_buf->_mem;
			goto dma_buf_audit;
		} else {
			/* Free it and do allocation with SW alignment */
			dhd_dma_buf_free_audit(dhd, dma_buf, str,
				DHD_DMA_BUF_NO_AUDIT);
		}
	}

	/* dhd_dma_buf::_mem and dhd_dma_buf::_alloced used in dhd_dma_buf_free */
	dma_buf->_mem = (uintptr) DMA_ALLOC_CONSISTENT(dhd->osh,
			alignment + buf_len + padding, /* OS may not perform alignment */
			align_bits, &dma_buf->_alloced, &dma_buf->pa, &dma_buf->dmah);

	if (dma_buf->_mem == (uintptr)NULL) {
		ret = BCME_NOMEM;
		goto dma_buf_alloc_failure;
	}

	dma_buf->len = buf_len; /* not including alignment or padded bytes */

	/* Perform alignment by rounding up to alignment boundary */
	if (alignment) {
		/* Compute bytes to skip from front to align physical memory */
		uint32 pa_align = ROUNDUP(PHYSADDRLO(dma_buf->pa), alignment);
		uint32 readjust = pa_align - PHYSADDRLO(dma_buf->pa);
		ASSERT(pa_align >= PHYSADDRLO(dma_buf->pa));
		dma_buf->va     = (void*)(dma_buf->_mem + readjust);
		PHYSADDRLOSET(dma_buf->pa, pa_align);
	} else {
		dma_buf->va     = (void*)dma_buf->_mem;
	}

dma_buf_audit:
	if ((ret = dhd_dma_buf_audit(dhd, dma_buf, str)) != BCME_OK) {
		dhd_dma_buf_free_audit(dhd, dma_buf, str, DHD_DMA_BUF_NO_AUDIT);
		goto dma_buf_alloc_failure;
	}

	/* Zero out and cache flush */
	dhd_dma_buf_reset_audit(dhd, dma_buf, str, DHD_DMA_BUF_NO_AUDIT);

	return ret;

dma_buf_alloc_failure:

#if defined(__GNUC__) // GNU GCC C Extension __builtin_return_address
	DHD_ERROR(("%s: PCIe IPC MEMORY FAILURE: "
		"%s dma_buf len %u caller %px\n", __FUNCTION__, str, buf_len,
		(void*)(uintptr)__builtin_return_address(0)));
#else
	DHD_ERROR(("%s: PCIe IPC MEMORY FAILURE: "
		"%s dma_buf len %u\n", __FUNCTION__, str, buf_len));
#endif /* ! __GNUC__ */

	return ret;

}   /* dhd_dma_buf_alloc() */

/* +------------------  End of PCIE DHD DMA BUF ADT ------------------------+ */

/*
 * +---------------------------------------------------------------------------+
 * PktId Map: Provides a native packet pointer to unique 32bit PktId mapping.
 * Main purpose is to save memory on the dongle, has other purposes as well.
 * The packet id map, also includes storage for some packet parameters that
 * may be saved. A native packet pointer along with the parameters may be saved
 * and a unique 32bit pkt id will be returned. Later, the saved packet pointer
 * and the metadata may be retrieved using the previously allocated packet id.
 * +---------------------------------------------------------------------------+
 */
#if defined(BCM_PCIE_PKTID)
#define DHD_PCIE_PKTID
#endif /* BCM_PCIE_PKTID */

/* On Router, the pktptr serves as a pktid. */
#if defined(DHD_PCIE_PKTID) && defined(BCM_ROUTER)
#if defined(BCMDMA64OSL) && !defined(BCMVADDR32OSL)
/* 64bit virtual and physical address */
#define DHD_PCIE_PKTID_PPI  /* Use both pointer and index based PktId mapping */
#if defined(BCM_NBUFF) && !defined(BCM_WKB)
//#define DHD_PCIE_PKTID_NBUFFPTR  /* Use 33bit pkt pointer for PltId mapping */
#endif /* BCM_NBUFF && !BCM_WKB */
#else /* BCMVADDR32OSL || !BCMDMA64OSL */
#undef DHD_PCIE_PKTID		/* Comment this undef, to reenable PKTIDMAP */
#endif /* BCMVADDR32OSL || !BCMDMA64OSL */
#endif /* DHD_PCIE_PKTID && BCM_ROUTER */

#if defined(CMWIFI_33940) && defined(BCMDMA64OSL)
/* 64b physical address space */
#undef DHD_PCIE_PKTID_PPI
#endif /* CMWIFI_33940 && BCMDMA64OSL */

#if defined(BCM_DHD_RUNNER)
/* Make sure last 2bits are 00'b or 11'b so it won't clash with Runner PKTID */
#define	DHD_RUNNER_PKTID_SHIFT          (4)
#define DHD_RUNNER_PKTID_TO_REQID(pktid)  ((pktid) << DHD_RUNNER_PKTID_SHIFT)
#define DHD_RUNNER_REQID_TO_PKTID(reqid)  ((reqid) >> DHD_RUNNER_PKTID_SHIFT)
#define DHD_IOCTL_REQ_PKTID             (0xFFFE << DHD_RUNNER_PKTID_SHIFT)
#define DHD_H2D_PCAP_REQ_PKTID          (0xFFFD << DHD_RUNNER_PKTID_SHIFT)
#define DHD_D2H_PCAP_REQ_PKTID          (0xFFFC << DHD_RUNNER_PKTID_SHIFT)
#define DHD_D2H_HMO_EVENT_REQ_PKTID     (0xFFFB << DHD_RUNNER_PKTID_SHIFT)
#define DHD_FAKE_PKTID                  (0xFACE << DHD_RUNNER_PKTID_SHIFT)
#else  /* !BCM_DHD_RUNNER */
#define DHD_IOCTL_REQ_PKTID             (0xFFFE)
#define DHD_H2D_PCAP_REQ_PKTID          (0xFFFD)
#define DHD_D2H_PCAP_REQ_PKTID          (0xFFFC)
#define DHD_D2H_HMO_EVENT_REQ_PKTID     (0xFFFB)
#define DHD_FAKE_PKTID                  (0xFACE)
#endif /* !BCM_DHD_RUNNER */

/**
 * +---------------------------------------------------------------------------+
 * Packet to Packet Id mapper using a <numbered_key, locker> paradigm.
 *
 * bcm_pktid_map manages a set of unique Packet Ids range[1..MAX_PKTID_ITEMS].
 *
 * bcm_pktid_map_alloc() may be used to save some packet metadata, and a unique
 * packet id is returned. This unique packet id may be used to retrieve the
 * previously saved packet metadata, using bcm_pktid_map_free(). On invocation
 * of bcm_pktid_map_free(), the unique packet id is essentially freed. A
 * subsequent call to bcm_pktid_map_alloc() may reuse this packet id.
 *
 * Implementation Note:
 * Convert this into a <key,locker> abstraction and place into bcmutils !
 * Locker abstraction should treat contents as opaque storage, and a
 * callback should be registered to handle busy lockers on destructor.
 *
 * +---------------------------------------------------------------------------+
 */
#if defined(DHD_PCIE_PKTID)
static void *
dhd_pktid_mem_alloc(void *ctx, int mem_sz, uint32 index)
{
	dhd_pub_t *dhd = (dhd_pub_t *)ctx;
	void *mem_ptr;

	mem_ptr = MALLOCZ(dhd->osh, mem_sz);

	return mem_ptr;
}

static void
dhd_pktid_pkt_free(void *ctx, void * pkt, int dir)
{
	dhd_pub_t *dhd = (dhd_pub_t *)ctx;

	DMA_UNMAP(dhd->osh, DHD_PKT_GET_PA(pkt),
		DHD_PKT_GET_DMA_LEN(pkt), dir, 0, DHD_DMAH_NULL);
	PKTFREE(dhd->osh, pkt, TRUE);
}

/** Allocate and initialize a mapper of num_items <numbered_key, locker> */
static bcm_pktid_map_handle_t *
dhd_pktid_map_init(dhd_pub_t *dhd, uint32 num_items, uint32 index)
{
	bcm_pktid_callbacks_t	pktid_callbacks;

	pktid_callbacks.ctx		= dhd;
	pktid_callbacks.mem_alloc	= &dhd_pktid_mem_alloc;
	pktid_callbacks.pkt_free	= &dhd_pktid_pkt_free;

	return bcm_pktid_map_init(dhd->osh, num_items, index, &pktid_callbacks);
}

/**
 * Free the pktid map.
 */
static void
dhd_pktid_map_fini(dhd_pub_t *dhd, bcm_pktid_map_handle_t *handle)
{
	int mem_sz;

	mem_sz = bcm_pktid_map_fini(dhd->osh, handle);

	MFREE(dhd->osh, handle, mem_sz);
}

/**
 * Retrieve all allocated keys and free all <numbered_key, locker>.
 * Freeing implies: unmapping the buffers and freeing the native packet
 * This could have been a callback registered with the pktid mapper.
 */
static void
dhd_pktid_map_reset(dhd_pub_t *dhd, bcm_pktid_map_handle_t *handle)
{
	bcm_pktid_map_reset(dhd->osh, handle);
}

#if defined(BCM_PKTID_AUDIT_ENABLED)
/* Exclude special pktids from audit */
#if defined(BCM_DHD_RUNNER)
#define DHD_PKTID_AUDIT(dhd, map, pktid, test_for)                                         \
({ int audit = BCME_OK;                                                                    \
	if ((pktid != DHD_IOCTL_REQ_PKTID) && (pktid != DHD_FAKE_PKTID))                   \
		audit = bcm_pktid_audit((dhd)->osh, (map),				   \
			DHD_RUNNER_REQID_TO_PKTID(pktid), (test_for), __FUNCTION__);	   \
	(audit);                                                                           \
})
#else /* ! BCM_DHD_RUNNER */
#define DHD_PKTID_AUDIT(dhd, map, pktid, test_for)                                         \
({ int audit = BCME_OK;                                                                    \
	if ((pktid != DHD_IOCTL_REQ_PKTID) && (pktid != DHD_FAKE_PKTID))                   \
		audit = bcm_pktid_audit((dhd)->osh, (map),				   \
			(pktid), (test_for), __FUNCTION__);				   \
	(audit);                                                                           \
})
#endif /* ! BCM_DHD_RUNNER */
#endif /* BCM_PKTID_AUDIT_ENABLED */

#endif /* DHD_PCIE_PKTID */

#if !defined(DHD_PCIE_PKTID) || defined(DHD_PCIE_PKTID_PPI)
#ifndef linux
#error "DHD_PCIE_PKTID has to be defined for non-linux platforms"
#endif

/**
 * +---------------------------------------------------------------------------+
 * Packet to Packet Id mapper using direct packet pointer.
 *
 * usage of packet pointer for Packet Id based on the following assumptions
 * - HND router platforms has PKTTAG area to store packet metadata. No need of
 *   seperate lockers
 * - for 32bit router platforms, packet pointer is always 32bit
 * - for 64bit router platforms, upper 32bit of packet pointer is always same for
 *   DDR memory < 4GB
 *
 * dhd_native_to_pktid() may be used to save some packet metadata, insert the
 * packet in linked list and returns the lower 32bit of packet address as packet id
 * This unique packet id may be used to retrieve the previously saved packet metadata,
 * using dhd_pktid_to_native().
 *
 * Implementation Note:
 * - Lockless, Assumes usage of global DHD locks at DHD entry/exit
 * - packet metadata contains linked list for mapping/unmapping
 * - Seperate packet lists for TX/RX/CTRL
 *
 * +---------------------------------------------------------------------------+
 */
typedef struct pktlists {
	PKT_LIST *tx_pkt_list;		/* list for tx packets */
	PKT_LIST *rx_pkt_list;		/* list for rx packets */
	PKT_LIST *ctrl_pkt_list;	/* list for ioctl/event buf post */
#ifdef BCM_PCAP
	PKT_LIST *pcap_pkt_list;	/* list for packet capture buf post */
#endif
#if defined(CONFIG_ARM64)
	uint64 pktidmaphigh;		/* fixed map value for higher 32bit */
#endif /* CONFIG_ARM64 */
} pktlists_t;

/*
 * Given that each workitem only uses a 32bit pktid, only 32bit hosts may avail
 * of a one to one mapping 32bit pktptr and a 32bit pktid.
 *
 * - When PKTIDMAP is not used, DHD_NATIVE_TO_PKTID variants will never fail.
 * - Neither DHD_NATIVE_TO_PKTID nor DHD_PKTID_TO_NATIVE need to be protected by
 *   a lock.
 * - Hence BCM_PKTID_INVALID is not defined when DHD_PCIE_PKTID is undefined.
 */
#if defined(CONFIG_ARM64)
#if defined(DHD_PCIE_PKTID_NBUFFPTR)
#define PKTIDMAPHIGH_MASK       0xFFFFFFFE00000000
#define DHD_PKTID32_FKB         0x1
#define DHD_PKTID32(pktptr)     ((uint32)(((uint64)(pktptr)) >> 1))
#define DHD_PKTPTR32(pktid32)   ((void *)(((uint64)(pktid32)) << 1))
#else /* !DHD_PCIE_PKTID_NBUFFPTR */
#define PKTIDMAPHIGH_MASK       0xFFFFFFFF00000000
#define DHD_PKTID32(pktptr)	    ((uint32)((uint64)pktptr))
#define DHD_PKTPTR32(pktid32)	((void *)((uint64)pktid32))
#endif /* DHD_PCIE_PKTID_NBUFFPTR */
#else /* !CONFIG_ARM64 */
#define DHD_PKTID32(pktptr32)	((uint32)(uintptr)(pktptr32))
#define DHD_PKTPTR32(pktid32)	((void *)(uintptr)(pktid32))
#endif /* !CONFIG_ARM64 */

/* Construct a packet id mapping table, returning an opaque map handle */
static bcm_pktid_map_handle_t *dhd_pktid_map_pp_init(dhd_pub_t *dhd,
	uint32 num_items, uint32 index);

/* Destroy a packet id mapping table, freeing all packets active in the table */
static void dhd_pktid_map_pp_fini(dhd_pub_t *dhd, bcm_pktid_map_handle_t *map);

static void dhd_pktid_map_pp_reset(dhd_pub_t *dhd, bcm_pktid_map_handle_t *handle);

static INLINE uint32 dhd_native_to_pktid(dhd_pub_t *dhdp, bcm_pktid_map_handle_t *map, void *pktptr,
	dmaaddr_t pa, uint32 dma_len, bcm_pkttype_t pkttype);
static INLINE void * dhd_pktid_to_native(dhd_pub_t *dhdp, bcm_pktid_map_handle_t *map,
	uint32 pktid32, dmaaddr_t *pa, uint32 *dma_len, bcm_pkttype_t pkttype);

static bcm_pktid_map_handle_t *
dhd_pktid_map_pp_init(dhd_pub_t *dhd, uint32 num_items, uint32 index)
{
	osl_t *osh = dhd->osh;
	pktlists_t *handle = NULL;

	if ((handle = (pktlists_t *) MALLOCZ(osh, sizeof(pktlists_t))) == NULL) {
		DHD_ERROR(("%s:%d: MALLOC failed for lists allocation, size=%d\n",
		           __FUNCTION__, __LINE__, (int)sizeof(pktlists_t)));
		goto error_done;
	}

	if ((handle->tx_pkt_list = (PKT_LIST *) MALLOC(osh, sizeof(PKT_LIST))) == NULL) {
		DHD_ERROR(("%s:%d: MALLOC failed for list allocation, size=%d\n",
		           __FUNCTION__, __LINE__, (int)sizeof(PKT_LIST)));
		goto error;
	}

	if ((handle->rx_pkt_list = (PKT_LIST *) MALLOC(osh, sizeof(PKT_LIST))) == NULL) {
		DHD_ERROR(("%s:%d: MALLOC failed for list allocation, size=%d\n",
		           __FUNCTION__, __LINE__, (int)sizeof(PKT_LIST)));
		goto error;
	}

	if ((handle->ctrl_pkt_list = (PKT_LIST *) MALLOC(osh, sizeof(PKT_LIST))) == NULL) {
		DHD_ERROR(("%s:%d: MALLOC failed for list allocation, size=%d\n",
		           __FUNCTION__, __LINE__, (int)sizeof(PKT_LIST)));
		goto error;
	}
#ifdef BCM_PCAP
	if ((handle->pcap_pkt_list = (PKT_LIST *) MALLOC(osh, sizeof(PKT_LIST))) == NULL) {
		DHD_ERROR(("%s:%d: MALLOC failed for list allocation, size=%d\n",
		           __FUNCTION__, __LINE__, (int)sizeof(PKT_LIST)));
		goto error;
	}
#endif /* BCM_PCAP */
#if defined(CONFIG_ARM64)
	{
	    void *pkt;

	    /* Allocate a dummy packet to get the higher 32bits of a packet */
	    if ((pkt = PKTGET(dhd->osh, DHD_RX_PKT_BUFSZ, FALSE)) == NULL) {
	        DHD_ERROR(("%s:%d: PKTGET failed for dummy allocation, size=%d\n",
	            __FUNCTION__, __LINE__, DHD_RX_PKT_BUFSZ));
	        goto error;
	    }
	    handle->pktidmaphigh = (uint64)pkt & PKTIDMAPHIGH_MASK;

	    DHD_INFO(("%s:%d: pktidmaphigh set to [0x%llx]\r\n",
	        __FUNCTION__, __LINE__, handle->pktidmaphigh));

	    PKTFREE(dhd->osh, pkt, FALSE);
	}
#endif /* CONFIG_ARM64 */

	PKTLIST_INIT(handle->tx_pkt_list);
	PKTLIST_INIT(handle->rx_pkt_list);
	PKTLIST_INIT(handle->ctrl_pkt_list);
#ifdef BCM_PCAP
	PKTLIST_INIT(handle->pcap_pkt_list);
#endif
	return (bcm_pktid_map_handle_t *) handle;

error:
#ifdef BCM_PCAP
	if (handle->pcap_pkt_list) {
		MFREE(osh, handle->pcap_pkt_list, sizeof(PKT_LIST));
	}
#endif /* BCM_PCAP */
	if (handle->ctrl_pkt_list) {
		MFREE(osh, handle->ctrl_pkt_list, sizeof(PKT_LIST));
	}

	if (handle->rx_pkt_list) {
		MFREE(osh, handle->rx_pkt_list, sizeof(PKT_LIST));
	}

	if (handle->tx_pkt_list) {
		MFREE(osh, handle->tx_pkt_list, sizeof(PKT_LIST));
	}

	if (handle) {
		MFREE(osh, handle, sizeof(pktlists_t));
	}

error_done:
	return (bcm_pktid_map_handle_t *)NULL;
}

/* map reset is a wrapper for router, only used for STB as of now */
static void
dhd_pktid_map_pp_reset(dhd_pub_t *dhd, bcm_pktid_map_handle_t *handle)
{
	dhd_pktid_map_pp_fini(dhd, handle);
	dhd->prot->pktid_map_handle = NULL;
}

static void
dhd_pktid_map_pp_fini(dhd_pub_t *dhd, bcm_pktid_map_handle_t *map)
{
	osl_t *osh = dhd->osh;
	pktlists_t *handle = (pktlists_t *) map;

	ASSERT(handle != NULL);
	if (handle == (pktlists_t *)NULL) {
		return;
	}
#ifdef BCM_PCAP
	if (handle->pcap_pkt_list) {
		PKTLIST_FINI(osh, handle->pcap_pkt_list);
		MFREE(osh, handle->pcap_pkt_list, sizeof(PKT_LIST));
	}
#endif /* BCM_PCAP */
	if (handle->ctrl_pkt_list) {
		PKTLIST_FINI(osh, handle->ctrl_pkt_list);
		MFREE(osh, handle->ctrl_pkt_list, sizeof(PKT_LIST));
	}

	if (handle->rx_pkt_list) {
		PKTLIST_FINI(osh, handle->rx_pkt_list);
		MFREE(osh, handle->rx_pkt_list, sizeof(PKT_LIST));
	}

	if (handle->tx_pkt_list) {
		PKTLIST_FINI(osh, handle->tx_pkt_list);
		MFREE(osh, handle->tx_pkt_list, sizeof(PKT_LIST));
	}

	if (handle) {
		MFREE(osh, handle, sizeof(pktlists_t));
	}
}

/** Save dma parameters into the packet's pkttag and convert a pktptr to pktid */
static INLINE uint32
dhd_native_to_pktid(dhd_pub_t *dhdp, bcm_pktid_map_handle_t *map, void *pktptr,
	dmaaddr_t pa, uint32 dma_len, bcm_pkttype_t pkttype)
{
	pktlists_t *handle = (pktlists_t *) map;
	ASSERT(pktptr != NULL);
	if (!pktptr || !map) {
		DHD_ERROR(("pktptr=0x%p, map=0x%p  in dhd_native_to_pktid()\r\n",
			pktptr, map));
		return 0U;
	}

	DHD_PKT_SET_DMA_LEN(pktptr, dma_len);
	DHD_PKT_SET_PA(pktptr, pa);

	DHD_PERIM_ASSERT(dhdp);

	if (pkttype == PKTTYPE_DATA_TX) {
		PKTLIST_ENQ(handle->tx_pkt_list, pktptr);
	} else if (pkttype == PKTTYPE_DATA_RX) {
		PKTLIST_ENQ(handle->rx_pkt_list, pktptr);
#ifdef BCM_PCAP
	} else if (pkttype == PKTTYPE_PCAP_RX) {
		PKTLIST_ENQ(handle->pcap_pkt_list, pktptr);
#endif /* BCM_PCAP */
	} else {
		PKTLIST_ENQ(handle->ctrl_pkt_list, pktptr);
	}

#if defined(CONFIG_ARM64)
	if (handle->pktidmaphigh != ((uint64)pktptr & PKTIDMAPHIGH_MASK)) {
	    DHD_ERROR(("Unexpected pktidmaphigh change [0x%llx] -> [0x%llx] for pkt [0x%p]\r\n",
	        handle->pktidmaphigh, (uint64)pktptr & PKTIDMAPHIGH_MASK, pktptr));
	    DHD_ERROR(("Compile DHD with DHD_PCIE_PKTID flag\r\n"));
	    ASSERT(0);
	}
#endif /* CONFIG_ARM64 */

	return DHD_PKTID32(pktptr);
}

/** Convert a pktid to pktptr and retrieve saved dma parameters from packet */
static INLINE void *
dhd_pktid_to_native(dhd_pub_t *dhdp, bcm_pktid_map_handle_t *map, uint32 pktid32,
	dmaaddr_t *pa, uint32 *dma_len, bcm_pkttype_t pkttype)
{
	pktlists_t *handle = (pktlists_t *) map;
	void *pktptr;

	ASSERT(pktid32 != 0U);
	if (!pktid32 || !map) {
		DHD_ERROR(("pktid=%d, map=0x%p in dhd_pktid_to_native()\r\n", pktid32, map));
		return NULL;
	}

	DHD_PERIM_ASSERT(dhdp);

	pktptr = DHD_PKTPTR32(pktid32);

#if defined(CONFIG_ARM64)
	/* Add the higher 32bit of PKTPTR */
	pktptr = (void*) ((uint64)pktptr | handle->pktidmaphigh);
#if defined(DHD_PCIE_PKTID_NBUFFPTR)
	pktptr = (void*) ((uint64)pktptr | (pktid32 & DHD_PKTID32_FKB));
#endif /* DHD_PCIE_PKTID_NBUFFPTR */
#endif /* CONFIG_ARM64 */

	*dma_len = DHD_PKT_GET_DMA_LEN(pktptr);
	*pa = DHD_PKT_GET_PA(pktptr);

	if (pkttype == PKTTYPE_DATA_TX) {
		PKTLIST_UNLINK(handle->tx_pkt_list, pktptr);
	} else if (pkttype == PKTTYPE_DATA_RX) {
		PKTLIST_UNLINK(handle->rx_pkt_list, pktptr);
#ifdef BCM_PCAP
	} else if (pkttype == PKTTYPE_PCAP_RX) {
		PKTLIST_UNLINK(handle->pcap_pkt_list, pktptr);
#endif /* BCM_PCAP */
	} else {
		PKTLIST_UNLINK(handle->ctrl_pkt_list, pktptr);
	}

	return pktptr;
}
#endif /* !DHD_PCIE_PKTID || DHD_PCIE_PKTID_PPI */

#if defined(DHD_PCIE_PKTID_PPI)

/**
 * PPI: Packet Id mapper using Pointer or Index paradigms.
 *
 *  PPI paradigm implements a shim layer that enables both mapping mechanisms
 *  and selects one of them based packet address. For most packets, packet
 *  pointer is used as packet id, if packet memory allocation goes beyond 2GB,
 *  mapping by Index will be used (low possibility)
 *
 *  native_to_pktid
 *   addr_hi matches reference and addr_lo > BCM_MAX_PKTID_ITEMS, use packet pointer
 *   as packet id, otherwise use packet index
 *
 *  pktid_to_native
 *   packet Id < BCM_MAX_PKTID_ITEMS, use packet index unmapping, otherwise use
 *   use packet pointer unmapping
 *
 *  Configuration: Mode selection (auto/Index only/pointer only/both)
 *   selection by using nvram parameter, with default to auto(both).
 *
 */
#define DHD_PPI_MODE_AUTO                  0
#define DHD_PPI_MODE_PKTIDX                1
#define DHD_PPI_MODE_PKTPTR                2
#define DHD_PPI_MODE_MASK                  3

typedef struct dhd_pktid_map_ppi {
	bcm_pktid_map_handle_t *pi_map;      /* Packet Index mapping */
	bcm_pktid_map_handle_t *pp_map;      /* Packet Pointer mapping */
	uint32                 ref_addr_hi;  /* Reference Address Upper 32bit */
	uint32                 ppi_mode;     /* mode DHD_PPI_MODE_XXXX */
	long                   pi_hits;      /* #packets using Index mapping */
	long                   pp_hits;      /* #packets using Pointer mapping */
} dhd_pktid_map_ppi_t;

#define DHD_IS_PKTID_PKTPTR(pktid)         ((pktid) > BCM_MAX_PKTID_ITEMS)
#define DHD_IS_PKTPTR_PKTID(map, pktptr)   \
	((!(map)->pi_map) || \
	 (((map)->ref_addr_hi == (((uint64)(pktptr) & PKTIDMAPHIGH_MASK) >> 32)) && \
	  (((uint64)(pktptr)&(~PKTIDMAPHIGH_MASK)) > BCM_MAX_PKTID_ITEMS)))

/* Construct a packet id mapping table, returning an opaque map handle */
static bcm_pktid_map_handle_t *dhd_pktid_map_ppi_init(dhd_pub_t *dhd,
	uint32 num_items, uint32 index);

/* Destroy a packet id mapping table, freeing all packets active in the table */
static void dhd_pktid_map_ppi_fini(dhd_pub_t *dhd, bcm_pktid_map_handle_t *map);

static void dhd_pktid_map_ppi_reset(dhd_pub_t *dhd,
	bcm_pktid_map_handle_t *handle);

/* Determine number of pktids that are available */
static INLINE uint32 dhd_pktid_map_ppi_avail_cnt(
	bcm_pktid_map_handle_t *handle);

/* Allocate a unique pktid against which a pkt and some metadata is saved */
static INLINE uint32 dhd_pktid_map_ppi_reserve(dhd_pub_t *dhd,
	bcm_pktid_map_handle_t *handle, void *pkt);

static INLINE void dhd_pktid_map_ppi_save(dhd_pub_t *dhd,
	bcm_pktid_map_handle_t *handle, void *pkt, uint32 nkey, dmaaddr_t pa,
	uint32 len, uint8 dma, bcm_pkttype_t pkttype);

static uint32 dhd_pktid_map_ppi_alloc(dhd_pub_t *dhd,
	bcm_pktid_map_handle_t *map, void *pkt, dmaaddr_t pa, uint32 len, uint8 dma,
	bcm_pkttype_t pkttype);

/* Return an allocated pktid, retrieving previously saved pkt and metadata */
static void *dhd_pktid_map_ppi_free(dhd_pub_t *dhd, bcm_pktid_map_handle_t *map,
	uint32 id, dmaaddr_t *pa, uint32 *len, bcm_pkttype_t pkttype,
	bool rsv_locker);

static INLINE uint32 BCMFASTPATH
dhd_pktid_map_ppi_avail_cnt(bcm_pktid_map_handle_t *handle)
{
	dhd_pktid_map_ppi_t *map = (dhd_pktid_map_ppi_t *) handle;
	uint32 avail_cnt;

	if (map->pi_map)
		avail_cnt = bcm_pktid_map_avail_cnt(map->pi_map);
	else
		avail_cnt = (~0);

	return avail_cnt;
}

static INLINE uint32
dhd_pktid_map_ppi_reserve(dhd_pub_t *dhd, bcm_pktid_map_handle_t *handle,
	void *pkt)
{
	dhd_pktid_map_ppi_t *map = (dhd_pktid_map_ppi_t *) handle;
	uint32 pktid;

	if (DHD_IS_PKTPTR_PKTID(map, pkt))
		pktid = DHD_PKTID32(pkt);
	else
		pktid = bcm_pktid_map_reserve(dhd->osh, map->pi_map, pkt);

	return pktid;
}

static INLINE void
dhd_pktid_map_ppi_save(dhd_pub_t *dhd, bcm_pktid_map_handle_t *handle,
	void *pkt, uint32 nkey, dmaaddr_t pa, uint32 len, uint8 dir,
	bcm_pkttype_t pkttype)
{
	dhd_pktid_map_ppi_t *map = (dhd_pktid_map_ppi_t *) handle;

	ASSERT(handle != NULL);

	if (DHD_IS_PKTPTR_PKTID(map, pkt)) {
		dhd_native_to_pktid(dhd, map->pp_map, pkt, pa, len, pkttype);
	} else {

		DHD_PKT_SET_DMA_LEN(pkt, len);
		DHD_PKT_SET_PA(pkt, pa);

		bcm_pktid_map_save(dhd->osh, map->pi_map, pkt, nkey, pa, len, dir, pkttype);
	}
}

static void * BCMFASTPATH
dhd_pktid_map_ppi_free(dhd_pub_t *dhd, bcm_pktid_map_handle_t *handle,
	uint32 nkey, dmaaddr_t *pa, uint32 *len,
	bcm_pkttype_t pkttype, bool rsv_locker)
{
	dhd_pktid_map_ppi_t *map = (dhd_pktid_map_ppi_t *) handle;
	void *pktptr;

	if (DHD_IS_PKTID_PKTPTR(nkey))
		pktptr = dhd_pktid_to_native(dhd, map->pp_map, nkey, pa, len, pkttype);
	else {
		pktptr = bcm_pktid_map_free(dhd->osh, map->pi_map, nkey, pa, len,
				pkttype, rsv_locker);
		if (pktptr) {
			*pa = DHD_PKT_GET_PA(pktptr); /* return contents from pkttag */
			*len = (uint32)DHD_PKT_GET_DMA_LEN(pktptr);
		}
	}

	return pktptr;
}

static uint32 BCMFASTPATH
dhd_pktid_map_ppi_alloc(dhd_pub_t *dhd, bcm_pktid_map_handle_t *handle,
	void *pkt, dmaaddr_t pa, uint32 len, uint8 dir, bcm_pkttype_t pkttype)
{
	dhd_pktid_map_ppi_t *map = (dhd_pktid_map_ppi_t *) handle;
	uint32 pktid;

	ASSERT(pkt != NULL);

	if (DHD_IS_PKTPTR_PKTID(map, pkt)) {
		pktid = dhd_native_to_pktid(dhd, map->pp_map, pkt, pa, len, pkttype);
		map->pp_hits++;
	} else {
		DHD_PKT_SET_DMA_LEN(pkt, len);
		DHD_PKT_SET_PA(pkt, pa);
		pktid = bcm_pktid_map_alloc(dhd->osh, map->pi_map, pkt, pa, len, dir, pkttype);
		map->pi_hits++;
	}

	return pktid;
}

static void
dhd_pktid_map_ppi_reset(dhd_pub_t *dhd, bcm_pktid_map_handle_t *handle)
{
	dhd_pktid_map_ppi_t *map = (dhd_pktid_map_ppi_t *) handle;

	if (map == (dhd_pktid_map_ppi_t *)NULL)
		return;

	if (map->pp_map)
		dhd_pktid_map_pp_reset(dhd, map->pp_map);
	else
		dhd_pktid_map_reset(dhd, map->pi_map);

	return;
}

static void
dhd_pktid_map_ppi_fini(dhd_pub_t *dhd, bcm_pktid_map_handle_t *handle)
{
	dhd_pktid_map_ppi_t *map = (dhd_pktid_map_ppi_t *) handle;

	if (map == (dhd_pktid_map_ppi_t *)NULL)
		return;

	if (map->pp_map)
		dhd_pktid_map_pp_fini(dhd, map->pp_map);

	if (map->pi_map)
		dhd_pktid_map_fini(dhd, map->pi_map);

	MFREE(dhd->osh, map, sizeof(dhd_pktid_map_ppi_t));

	return;
}

static bcm_pktid_map_handle_t *
dhd_pktid_map_ppi_init(dhd_pub_t *dhd, uint32 num_items, uint32 index)
{
	osl_t *osh = dhd->osh;
	dhd_pktid_map_ppi_t *map = NULL;
	int size = sizeof(dhd_pktid_map_ppi_t);
	uint32 mode = DHD_PPI_MODE_AUTO;

	map = (dhd_pktid_map_ppi_t *) MALLOCZ(osh, size);
	if (map == NULL) {
		DHD_ERROR(("%s:%d: MALLOC failed for map allocation, size=%d\n",
			__FUNCTION__, __LINE__, size));
		return (bcm_pktid_map_handle_t *)NULL;
	}

	/*
	 * Configration through NVRAM
	 */
	{
		char *var;
		var = getvar(NULL, "dhd_ppi_mode");
		if (var) {
			mode = bcm_strtoul(var, NULL, 0);
			mode &= DHD_PPI_MODE_MASK;
		}
	}

	if ((mode == DHD_PPI_MODE_AUTO) || (mode & DHD_PPI_MODE_PKTIDX)) {
		map->pi_map = dhd_pktid_map_init(dhd, num_items, index);
		if (map->pi_map == NULL) {
			dhd_pktid_map_ppi_fini(dhd, (bcm_pktid_map_handle_t*)map);
			return (bcm_pktid_map_handle_t *)NULL;
		}
	}

	if ((mode == DHD_PPI_MODE_AUTO) || (mode & DHD_PPI_MODE_PKTPTR)) {
		uint64 pktidmaphigh;
		map->pp_map = dhd_pktid_map_pp_init(dhd, num_items, index);
		if (map->pp_map == NULL) {
			dhd_pktid_map_ppi_fini(dhd, (bcm_pktid_map_handle_t*)map);
			return (bcm_pktid_map_handle_t *)NULL;
		}
	        pktidmaphigh = ((pktlists_t*)map->pp_map)->pktidmaphigh;
		map->ref_addr_hi = (uint32)(pktidmaphigh >> 32);
	} else {
		map->ref_addr_hi = 0xffffffff;
	}

	map->ppi_mode = mode;

	return (bcm_pktid_map_handle_t *)map;
}

#endif /* ! DHD_PCIE_PKTID_PPI */

/*
 * Three different mapping modes
 *
 *  - DHD_PCIE_PKTID && DHD_PCIE_PKTID_PPI (pointer or index and pointer as host_pktid)
 *  - DHD_PCIE_PKTID (packet index as host_pktid)
 * -  None (packet pointer as host_pktid)
 */
#if defined(DHD_PCIE_PKTID_PPI)

/** Allocate and initialize host_pktid mapper */
#define DHD_NATIVE_TO_PKTID_INIT(dhd, items, index) dhd_pktid_map_ppi_init((dhd), (items), (index))

/** De-initialize and free host_pktid mapper */
#define DHD_NATIVE_TO_PKTID_FINI(dhd, map)   dhd_pktid_map_ppi_fini((dhd), (map))

/** Reset host_pktid mapper */
#define DHD_NATIVE_TO_PKTID_RESET(dhd, map)  dhd_pktid_map_ppi_reset((dhd), (map))

/* Convert a packet to a pktid, and save pkt pointer in busy locker */
#define DHD_NATIVE_TO_PKTID_RSV(dhd, map, pkt)    \
	dhd_pktid_map_ppi_reserve((dhd), (map), (pkt))

/* Reuse a previously reserved locker to save packet params */
#define DHD_NATIVE_TO_PKTID_SAVE(dhd, map, pkt, nkey, pa, len, dir, pkttype)               \
	dhd_pktid_map_ppi_save((dhd), (map), (void *)(pkt), (nkey), (pa),                  \
		(uint32)(len), (uint8)(dir), (bcm_pkttype_t)(pkttype))

/* Convert a packet to a pktid, and save packet params in locker */
#define DHD_NATIVE_TO_PKTID(dhd, map, pkt, pa, len, dir, pkttype)                          \
	dhd_pktid_map_ppi_alloc((dhd), (map), (void *)(pkt), (pa),                         \
		(uint32)(len), (uint8)(dir), (bcm_pkttype_t)(pkttype))

/* Convert pktid to a packet, and free the locker */
#define DHD_PKTID_TO_NATIVE(dhd, map, pktid, pa, len, pkttype)                             \
	dhd_pktid_map_ppi_free((dhd), (map), (uint32)(pktid),                              \
	(dmaaddr_t *)&(pa), (uint32 *)&(len),                                              \
	(bcm_pkttype_t)(pkttype), BCM_PKTID_FREE_LOCKER)

/* Convert the pktid to a packet, empty locker, but keep it reserved */
#define DHD_PKTID_TO_NATIVE_RSV(dhd, map, pktid, pa, len, pkttype)                         \
	dhd_pktid_map_ppi_free((dhd), (map), (uint32)(pktid),                              \
	(dmaaddr_t *)&(pa), (uint32 *)&(len),                                              \
	(bcm_pkttype_t)(pkttype), BCM_PKTID_RSV_LOCKER)

#define DHD_PKTID_AVAIL(map)                 dhd_pktid_map_ppi_avail_cnt(map)
#define DHD_PKTID_PPI_MODE(map) \
	((dhd_pktid_map_ppi_t*)(map))->ppi_mode

#elif defined(DHD_PCIE_PKTID)

#define DHD_NATIVE_TO_PKTID_INIT(dhd, items, index) dhd_pktid_map_init((dhd), (items), (index))
#define DHD_NATIVE_TO_PKTID_FINI(dhd, map)   dhd_pktid_map_fini((dhd), (map))
#define DHD_NATIVE_TO_PKTID_RESET(dhd, map)  dhd_pktid_map_reset((dhd), (map))

/*
 * PktId (Locker) #0 is never allocated and is considered invalid.
 *
 * On request for a pktid, a value BCM_PKTID_INVALID must be treated as a
 * depleted pktid pool and must not be used by the caller.
 *
 * Likewise, a caller must never free a pktid of value BCM_PKTID_INVALID.
 */

#if defined(BCM_DHD_RUNNER)
/* Convert a packet to a pktid, and save pkt pointer in busy locker */
#define DHD_NATIVE_TO_PKTID_RSV(dhd, map, pkt)    \
	DHD_RUNNER_PKTID_TO_REQID(bcm_pktid_map_reserve((dhd)->osh, (map), (pkt)))

/* Reuse a previously reserved locker to save packet params */
#define DHD_NATIVE_TO_PKTID_SAVE(dhd, map, pkt, nkey, pa, len, dir, pkttype)               \
({                                                                                         \
	DHD_PKT_SET_DMA_LEN(pkt, len);                                                     \
	DHD_PKT_SET_PA(pkt, pa);                                                           \
	bcm_pktid_map_save((dhd)->osh, (map), (void *)(pkt), DHD_RUNNER_REQID_TO_PKTID(nkey),   \
	                   (pa), (uint32)(len), (uint8)(dir),                              \
	                   (bcm_pkttype_t)(pkttype));                                      \
})

/* Convert a packet to a pktid, and save packet params in locker */
#define DHD_NATIVE_TO_PKTID(dhd, map, pkt, pa, len, dir, pkttype)                          \
({                                                                                         \
	DHD_PKT_SET_DMA_LEN(pkt, len);                                                     \
	DHD_PKT_SET_PA(pkt, pa);                                                           \
	DHD_RUNNER_PKTID_TO_REQID(bcm_pktid_map_alloc((dhd)->osh, (map), (void *)(pkt), (pa),   \
	                    (uint32)(len), (uint8)(dir),                                   \
	                    (bcm_pkttype_t)(pkttype)));                                    \
})

/* Convert pktid to a packet, and free the locker */
#define DHD_PKTID_TO_NATIVE(dhd, map, pktid, pa, len, pkttype)                             \
({  void *_pkt;                                                                            \
	_pkt = bcm_pktid_map_free((dhd)->osh, (map), (uint32)(DHD_RUNNER_REQID_TO_PKTID(pktid)),  \
	                   (dmaaddr_t *)&(pa), (uint32 *)&(len),                           \
	                   (bcm_pkttype_t)(pkttype), BCM_PKTID_FREE_LOCKER);               \
	if (_pkt) {                                                                        \
		*((dmaaddr_t *)&(pa)) = DHD_PKT_GET_PA(_pkt);                              \
		*((uint32 *)&(len)) = (uint32)DHD_PKT_GET_DMA_LEN(_pkt);                   \
	}                                                                                  \
	(_pkt);                                                                            \
})

/* Convert the pktid to a packet, empty locker, but keep it reserved */
#define DHD_PKTID_TO_NATIVE_RSV(dhd, map, pktid, pa, len, pkttype)                         \
({  void *_pkt;                                                                            \
	_pkt = bcm_pktid_map_free((dhd)->osh, (map), (uint32)(DHD_RUNNER_REQID_TO_PKTID(pktid)),  \
	                   (dmaaddr_t *)&(pa), (uint32 *)&(len),                           \
	                   (bcm_pkttype_t)(pkttype), BCM_PKTID_RSV_LOCKER);                \
	if (_pkt) {                                                                        \
		*((dmaaddr_t *)&(pa)) = DHD_PKT_GET_PA(_pkt);                              \
		*((uint32 *)&(len)) = (uint32)DHD_PKT_GET_DMA_LEN(_pkt);                   \
	}                                                                                  \
	(_pkt);                                                                            \
})

#else  /* !BCM_DHD_RUNNER */

/* Convert a packet to a pktid, and save pkt pointer in busy locker */
#define DHD_NATIVE_TO_PKTID_RSV(dhd, map, pkt)    bcm_pktid_map_reserve((dhd)->osh, (map), (pkt))

/* Reuse a previously reserved locker to save packet params */
#define DHD_NATIVE_TO_PKTID_SAVE(dhd, map, pkt, nkey, pa, len, dir, pkttype)               \
({                                                                                         \
	DHD_PKT_SET_DMA_LEN(pkt, len);                                                     \
	DHD_PKT_SET_PA(pkt, pa);                                                           \
	bcm_pktid_map_save((dhd)->osh, (map), (void *)(pkt), (nkey), (pa), (uint32)(len),  \
	                   (uint8)(dir), (bcm_pkttype_t)(pkttype));                        \
})

/* Convert a packet to a pktid, and save packet params in locker */
#define DHD_NATIVE_TO_PKTID(dhd, map, pkt, pa, len, dir, pkttype)                          \
({                                                                                         \
	DHD_PKT_SET_DMA_LEN(pkt, len);                                                     \
	DHD_PKT_SET_PA(pkt, pa);                                                           \
	bcm_pktid_map_alloc((dhd)->osh, (map), (void *)(pkt), (pa), (uint32)(len),         \
	                    (uint8)(dir), (bcm_pkttype_t)(pkttype));                       \
})

/* Convert pktid to a packet, and free the locker */
#define DHD_PKTID_TO_NATIVE(dhd, map, pktid, pa, len, pkttype)                             \
({  void *_pkt;                                                                            \
	_pkt = bcm_pktid_map_free((dhd)->osh, (map), (uint32)(pktid),                      \
		(dmaaddr_t *)&(pa), (uint32 *)&(len),                                      \
		(bcm_pkttype_t)(pkttype), BCM_PKTID_FREE_LOCKER);                          \
	if (_pkt) {                                                                        \
		*((dmaaddr_t *)&(pa)) = DHD_PKT_GET_PA(_pkt);                              \
		*((uint32 *)&(len)) = (uint32)DHD_PKT_GET_DMA_LEN(_pkt);                   \
	}                                                                                  \
	(_pkt);                                                                            \
})

/* Convert the pktid to a packet, empty locker, but keep it reserved */
#define DHD_PKTID_TO_NATIVE_RSV(dhd, map, pktid, pa, len, pkttype)                         \
({  void *_pkt;                                                                            \
	_pkt = bcm_pktid_map_free((dhd)->osh, (map), (uint32)(pktid),                      \
		(dmaaddr_t *)&(pa), (uint32 *)&(len),                                      \
		(bcm_pkttype_t)(pkttype), BCM_PKTID_RSV_LOCKER);                           \
	if (_pkt) {                                                                        \
		*((dmaaddr_t *)&(pa)) = DHD_PKT_GET_PA(_pkt);                              \
		*((uint32 *)&(len)) = (uint32)DHD_PKT_GET_DMA_LEN(_pkt);                   \
	}                                                                                  \
	(_pkt);                                                                            \
})

#endif /* !BCM_DHD_RUNNER */

#define DHD_PKTID_AVAIL(map)                 bcm_pktid_map_avail_cnt(map)

#else /* ! DHD_PCIE_PKTID */

#define DHD_NATIVE_TO_PKTID_INIT(dhd, items, index) dhd_pktid_map_pp_init((dhd), (items), (index))
#define DHD_NATIVE_TO_PKTID_FINI(dhd, map)   dhd_pktid_map_pp_fini((dhd), (map))
#define DHD_NATIVE_TO_PKTID_RESET(dhd, map)  dhd_pktid_map_pp_reset((dhd), (map))

#define DHD_NATIVE_TO_PKTID_RSV(dhd, map, pkt)  DHD_PKTID32(pkt)

#define DHD_NATIVE_TO_PKTID_SAVE(dhd, map, pkt, nkey, pa, len, dma_dir, pkttype)           \
	({ BCM_REFERENCE(dhd); BCM_REFERENCE(nkey); BCM_REFERENCE(dma_dir);                \
	   dhd_native_to_pktid((dhd), (bcm_pktid_map_handle_t *) map, (pkt), (pa), (len),  \
			   (bcm_pkttype_t)(pkttype));                                      \
	})

#define DHD_NATIVE_TO_PKTID(dhd, map, pkt, pa, len, dma_dir, pkttype)                      \
	({ BCM_REFERENCE(dhd); BCM_REFERENCE(dma_dir);                                     \
	   dhd_native_to_pktid((dhd), (bcm_pktid_map_handle_t *) map, (pkt), (pa), (len),  \
			   (bcm_pkttype_t)(pkttype));                                      \
	})

#define DHD_PKTID_TO_NATIVE(dhd, map, pktid, pa, len, pkttype)                             \
	({ BCM_REFERENCE(dhd); BCM_REFERENCE(pkttype);	                                   \
		dhd_pktid_to_native((dhd), (bcm_pktid_map_handle_t*) map, (uint32)(pktid), \
			(dmaaddr_t *)&(pa), (uint32 *)&(len),                              \
			(bcm_pkttype_t)(pkttype));                                         \
	})

#define DHD_PKTID_AVAIL(map)  (~0)

#endif /* ! DHD_PCIE_PKTID */

/* +------------------ End of PCIE DHD PKTID MAPPER  -----------------------+ */

#if defined(BCM_BUZZZ_STREAMING_BUILD)

static int  dhd_bcm_buzzz_attach(dhd_pub_t *dhd);
static void dhd_bcm_buzzz_detach(dhd_pub_t *dhd);
static void dhd_bcm_buzzz_init(dhd_pub_t *dhd);

int // Allocate DMAable memory of 32 MBytes total in 8 segments of 4 MBytes each
dhd_bcm_buzzz_attach(dhd_pub_t *dhd)
{
	int seg;
	uint32 dma_buf_len = BCM_BUZZZ_HOSTMEM_SEGSZ;

	/* BCM_BUZZZ_STREAMING_BUILD configuration : see bcm_buzzz.h */
#if defined(BCM_BUZZZ_FUNC)
	ASSERT(sizeof(bcm_buzzz_log_t) == 8);
#else
	ASSERT(sizeof(bcm_buzzz_log_t) == 16);
#endif

	ASSERT(BCM_BUZZZ_SEGMENTS == 8);
	ASSERT(BCM_BUZZZ_HOSTMEM_SEGSZ == (4  * 1024 * 1024));
	ASSERT(BCM_BUZZZ_HOSTMEM_TOTSZ == (32 * 1024 * 1024));

	DHD_ERROR(("bcm_buzzz_attach:\n"));

	if (dhd->bcm_buzzz_dma_buf != NULL)
		return BCME_OK;

	/* Allocate a table of dhd_dma_buf_t, one entry per host memory segment */
	dhd->bcm_buzzz_dma_buf =
		MALLOCZ(dhd->osh, sizeof(dhd_dma_buf_t) * BCM_BUZZZ_SEGMENTS);

	if (dhd->bcm_buzzz_dma_buf == NULL)
		return BCME_NOMEM;

	/* Populate the table with DMA-able host memory */
	for (seg = 0; seg < BCM_BUZZZ_SEGMENTS; seg++)
	{
		/* dhd_dma_buf_alloc() adds bytes to the requested size in
		 * order to guarantee the returned buffer can be properly aligned.
		 * dma_buf_len = 4MB = maximum allocation size in Linux default
		 * configuration (MAX_ORDER=11). Therefore, set the requested
		 * alignment to 0 and don't try to allocate 4MB + 8B! kmalloc()
		 * is expected to allocate a buffer with size 2^n on a 2^n boundary.
		 * Bypassing explicit alignment request is OK here.
		 */
		if (dhd_dma_buf_alloc(dhd, dhd->bcm_buzzz_dma_buf + seg, "buzzz",
				dma_buf_len, 0)) {
			DHD_ERROR(("\t Failure allocation segment %u\n", seg));
				return BCME_NOMEM;
		}
		if (!ISALIGNED((uintptr)(dhd->bcm_buzzz_dma_buf + seg), 8)) {
			DHD_ERROR(("BUZZZ[%d] not aligned to 8B\n", seg));
		}

		DHD_ERROR(("\t segment[%d] = va<%px> pa <hi 0x%08x lo 0x%08x>\n",
			seg, (void*)(dhd->bcm_buzzz_dma_buf + seg)->va,
			PHYSADDRHI((dhd->bcm_buzzz_dma_buf + seg)->pa),
			(uint32)PHYSADDRLO((dhd->bcm_buzzz_dma_buf + seg)->pa)));
	}

	DHD_ERROR(("\t %u segments of %u size = total %u BYTES\n",
		BCM_BUZZZ_SEGMENTS, BCM_BUZZZ_HOSTMEM_SEGSZ, BCM_BUZZZ_HOSTMEM_TOTSZ));

	return BCME_OK;
} /* dhd_bcm_buzzz_attach */

void // Deallocate all DMAable memory for BUZZZ Streaming to host
dhd_bcm_buzzz_detach(dhd_pub_t *dhd)
{
	int seg;

	DHD_ERROR(("bcm_buzzz_detach\n"));
	if (dhd->bcm_buzzz_dma_buf == NULL)
		return;

	/* Free each buzzz host memory segment */
	for (seg = 0; seg < BCM_BUZZZ_SEGMENTS; seg++) {
		dhd_dma_buf_free(dhd, dhd->bcm_buzzz_dma_buf + seg, "buzzz");
	}

	MFREE(dhd->osh, dhd->bcm_buzzz_dma_buf,
		sizeof(dhd_dma_buf_t) * BCM_BUZZZ_SEGMENTS);

	dhd->bcm_buzzz_dma_buf = NULL;

} /* dhd_bcm_buzzz_detach */

void // Register stream buffers into dongle
dhd_bcm_buzzz_init(dhd_pub_t *dhd)
{
	int seg;
	uint64 bcm_buzzz_pa[BCM_BUZZZ_SEGMENTS];

	DHD_ERROR(("dhd_bcm_buzzz_init:\n"));

	/* Prepare the list of 32bit addresses of the host memory segments */
	for (seg = 0; seg < BCM_BUZZZ_SEGMENTS; seg++) {
		bcm_buzzz_pa[seg] =
			(((uint64)htol32(PHYSADDRHI((dhd->bcm_buzzz_dma_buf + seg)->pa))) << 32) |
			htol32(PHYSADDRLO((dhd->bcm_buzzz_dma_buf + seg)->pa));
	}

	/* Post addresses of all buzzz host memory segments to dongle */
	dhd_bus_cmn_writeshared(dhd->bus, bcm_buzzz_pa, BUZZZ_HOSTMEM_SEGMENTS, 0);

} /* dhd_bcm_buzzz_init */

#endif /* BCM_BUZZZ_STREAMING_BUILD */

/**
 * Legacy (pre PCIe IPC rev 0x82) Host Memory scratch buffer is allocated for
 * all possible dongle features (even if they are not enabled). This maximum
 * sized memory is pre-allocated in dhd_prot_attach() (pcie probe time). Dongle
 * features carve their memories from this large maximum sized host memory.
 *
 * With the introduction of HME service over the PCIe IPC, DHD will allocate
 * DMA-able memory buffers per advertized dongle HME user.
 * When HME service is advertized, the legacy scratch host memory is freed.
 */
int
dhd_prot_host_mem_alloc(dhd_pub_t *dhd)
{
	/* Sections are padded to 4096 Bytes - a DHD page unit */
	const uint32 rounding = (1 << DHD_DMA_BUF_4KB_ALIGN_BITS);
	uint32 dma_buf_len;
	dma_buf_len = ROUNDUP(DMA_D2H_SCRATCH_BUF_LEN, rounding);
#if defined(BCM_DHDHDR)
	dma_buf_len += ROUNDUP(BCM_DHDHDR_DMA_BUF_LEN, rounding);
#endif
#ifdef BCM_HOST_MEM_SCB
	dma_buf_len += DMA_HOST_BUFFER_LEN;
#endif
	DHD_INFO(("%s: Alloc Legacy Host Memory DMA Buffer len %u rounding %u\n",
		__FUNCTION__, dma_buf_len, rounding));
	return dhd_dma_buf_alloc(dhd, &dhd->prot->host_mem_dma_buf, "host_mem",
	                         dma_buf_len, DHD_DMA_BUF_4KB_ALIGN_BITS);

}   /* dhd_prot_host_mem_alloc() */

void
dhd_prot_host_mem_free(dhd_pub_t *dhd)
{
	DHD_INFO(("%s: Free Legacy Host Memory DMA Buffer\n", __FUNCTION__));
	dhd_dma_buf_free(dhd, &dhd->prot->host_mem_dma_buf, "host_mem");
}   /* dhd_prot_host_mem_free() */

/**
 * The PCIE FD protocol layer is constructed in two phases:
 *    Phase 1. dhd_prot_attach()
 *    Phase 1. dhd_prot_preinit()
 *             dhd_prot_hme_reset()
 *             dhd_prot_hme_init()
 *    Phase 2. dhd_prot_init()
 *
 * dhd_prot_attach() - Allocates a dhd_prot_t object and resets all its fields.
 * Some Common rings may be attached (msgbuf_ring_t objects are allocated
 * with DMA-able buffers). Dongle may request support for ACWI formatted common
 * rings, hence, such rings may be allocated during dhd_prot_preinit
 *
 * All dhd_dma_buf_t objects are also allocated here.
 *
 * As dhd_prot_attach is invoked prior to the pcie_ipc object is read, any
 * initialization of objects that requires information advertized by the dongle
 * may not be performed here.
 * E.g. the number of TxPost flowrings is not known at this point, neither do
 * we know which form of D2H DMA sync mechanism is advertized by the dongle, or
 * whether the dongle supports DMA-ing of WR/RD indices for the H2D and/or D2H
 * rings (common + flow).
 *
 * dhd_prot_init() is invoked after the bus layer has fetched the information
 * advertized by the dongle in the pcie_ipc_t.
 */
int
dhd_prot_attach(dhd_pub_t *dhd)
{
	osl_t *osh = dhd->osh;
	dhd_prot_t *prot;
#if defined(BCM_DHD_RUNNER)
	bcmpcie_soft_doorbell_t *soft_doobells = NULL;
#endif  /* BCM_DHD_RUNNER */
	msgbuf_ring_params_t params;

	/* Allocate prot structure */
	if (!(prot = (dhd_prot_t *)MALLOC(dhd->osh, sizeof(dhd_prot_t)))) {
		DHD_ERROR(("%s: kmalloc failed\n", __FUNCTION__));
		goto fail;
	}
	memset(prot, 0, sizeof(*prot));

	prot->osh = osh;
	dhd->prot = prot;

	/* DMAing ring completes supported? FALSE by default  */
	dhd->dma_d2h_ring_upd_support = FALSE;
	dhd->dma_h2d_ring_upd_support = FALSE;

#if defined(BCM_DHD_RUNNER)
#if defined(DHD_D2H_SOFT_DOORBELL_SUPPORT)
	soft_doobells = &prot->soft_doorbell[0];
#endif /* DHD_D2H_SOFT_DOORBELL_SUPPORT */

	DHD_RNR_CLR_OFFL(dhd);

	dhd->runner_hlp = dhd_runner_attach(dhd, soft_doobells);
	if (dhd->runner_hlp == NULL) {
		DHD_ERROR(("%s dhd_runner_attach failure\n", __FUNCTION__));
		goto fail;
	}

	DHD_RNR_SET_OFFL(dhd);
#endif /* BCM_DHD_RUNNER */

	dhd->idma_inited = FALSE;

	/* create and allocate ring map, prepare for later initializtion for each ring */
	dhd_ring_map_attach(dhd);

	/* Common Ring Allocations */

	/* Control Submission and Completion Common ring, uses legacy format. */
	prot->use_haddr64 = TRUE; /* Full 64bit host address. */
	prot->host_physaddrhi = 0xFFFFFFFF; /* No check on physaddrhi */

	/* Ring  0: H2D Control Submission */
	dhd_h2d_ctrl_submit_params_init(&params);

	if (dhd_prot_ring_alloc(dhd, &prot->h2dring_ctrl_subn, &params) != BCME_OK)
	{
		DHD_ERROR(("H2D Ctrl Submission Ring Alloc failed\n")); ASSERT(0);
		goto fail;
	}

	/* Ring  2: D2H Control Completion */
	dhd_d2h_ctrl_completion_params_init(&params);

	if (dhd_prot_ring_alloc(dhd, &prot->d2hring_ctrl_cpln, &params) != BCME_OK)
	{
		DHD_ERROR(("D2H Ctrl Completion Ring Alloc failed\n")); ASSERT(0);
		goto fail;
	}

	/*
	 * Max number of flowrings is not yet known. msgbuf_ring_t with DMA-able
	 * buffers for flowrings will be instantiated, in dhd_prot_init() .
	 * See dhd_prot_flowrings_pool_alloc()
	 */
	/* ioctl response buffer */
	if (dhd_dma_buf_alloc(dhd, &prot->ioctl_resp_dma_buf, "ioctl_resp",
	                      IOCTL_DMA_BUF_LEN, DHD_DMA_BUF_ALIGN_BITS)) {
		goto fail;
	}

	/* IOCTL request buffer */
	if (dhd_dma_buf_alloc(dhd, &prot->ioctl_rqst_dma_buf, "ioctl_rqst",
	                      IOCTL_DMA_BUF_LEN, DHD_DMA_BUF_ALIGN_BITS)) {
		goto fail;
	}

	/* Legacy Host Scratch Memory used as an extension by dongle */
	if (dhd_prot_host_mem_alloc(dhd)) {
		goto fail;
	}

	/* IPC rev >= 0x87: circular MAC CPU DBG entry buffer */
	if (!IS_CPU_DBG_6719_NODMA_MACREV(dhd_macdbg_corerev(dhd))) {
		if (dhd_dma_buf_alloc(dhd, &prot->cpudbg_dma_buf, "cpudbg",
			CPUDBG_HOSTBUF_SZ, DHD_DMA_BUF_ALIGN_BITS) == BCME_OK) {
			DHD_ERROR(("wl%d: %s: allocated cpudbg dma buf va %p\n", dhd->unit,
				__FUNCTION__, prot->cpudbg_dma_buf.va));
		} else {
			goto fail;
		}
	}

#ifdef DHD_RX_CHAINING
	dhd_rxchain_reset(&prot->rxchain);
#endif
#if defined(DHD_PCIE_PKTID)
	prot->pktid_map_handle = DHD_NATIVE_TO_PKTID_INIT(dhd,
		BCM_MAX_PKTID_ITEMS, BCM_PKTID_MAP_HANDLE);
	if (prot->pktid_map_handle == NULL) {
		DHD_ERROR(("%s: Unable to map packet id's\n", __FUNCTION__));
		ASSERT(0);
		return BCME_NOMEM;
	}

#endif /* DHD_PCIE_PKTID */
#if defined(DHD_LB)

	   /* Initialize the work queues to be used by the Load Balancing logic */
#if defined(DHD_LB_TXC)
	{
		void *buffer;
		buffer = MALLOC(dhd->osh, sizeof(void*) * DHD_LB_WORKQ_SZ);
		bcm_workq_init(&prot->tx_compl_prod, &prot->tx_compl_cons,
			buffer, DHD_LB_WORKQ_SZ);
		prot->tx_compl_prod_sync = 0;
		DHD_INFO(("%s: created tx_compl_workq <%p,%d>\n",
			__FUNCTION__, buffer, DHD_LB_WORKQ_SZ));
	}
#endif /* DHD_LB_TXC */

#if defined(DHD_LB_RXC)
	{
		void *buffer;
		buffer = MALLOC(dhd->osh, sizeof(uint32) * DHD_LB_WORKQ_SZ);
		bcm_workq_init(&prot->rx_compl_prod, &prot->rx_compl_cons,
			buffer, DHD_LB_WORKQ_SZ);
		prot->rx_compl_prod_sync = 0;
		DHD_INFO(("%s: created rx_compl_workq <%p,%d>\n",
			__FUNCTION__, buffer, DHD_LB_WORKQ_SZ));
	}
#endif /* DHD_LB_RXC */

#endif /* DHD_LB */

#if defined(BCM_BUZZZ_STREAMING_BUILD)
	if (dhd_bcm_buzzz_attach(dhd)) {
		DHD_ERROR(("dhd_bcm_buzzz_attach failed\n"));
		goto fail;
	}
#endif /* BCM_BUZZZ_STREAMING_BUILD */

	return BCME_OK;

fail:

	if (prot != NULL) {
		dhd_prot_detach(dhd);
	}

	return BCME_NOMEM;
} /* dhd_prot_attach */

/**
 * dhd_prot_preinit - Complete the allocation of all other common rings using
 * the messaging formats requested by dongle and host.
 */
int
dhd_prot_preinit(dhd_pub_t *dhdp, bool use_haddr64, uint32 host_physaddrhi,
	uint16 rxcpln_dataoffet, uint8 max_rxcpln_rings,
	uint8 txpost_format, uint8 rxpost_format,
	uint8 txcpln_format, uint8 rxcpln_format,
	uint32 flags)
{
	dhd_prot_t *prot = dhdp->prot;
	uint16 i;
	uint16 type = 0, misc = 0, max = 0, size = 0; /* work item configuration */
	msgbuf_ring_params_t params;
	int err;

#if defined(STB) && !defined(STBAP)
	/* Dont call preinit again(suspend-resume) */
	if (prot->txpost_max_items)
		return BCME_OK;
#endif /* STB && !STBAP */

	/* Common configuration for RxPost, TxPost, TxCpln and RxCpln */
	prot->use_haddr64 = use_haddr64;
	prot->host_physaddrhi = host_physaddrhi;

	/** TxPost Flowring configuration */
	switch (txpost_format)
	{
		case MSGBUF_WI_LEGACY:
			ASSERT(sizeof(host_txbuf_post_t) == H2DRING_TXPOST_ITEMSIZE);
			type = MSGBUF_WI_WI64; size = sizeof(host_txbuf_post_t);
			misc = OFFSETOF(host_txbuf_post_t, txhdr);
			break;

		case MSGBUF_WI_COMPACT:
			if (prot->use_haddr64 == TRUE ||
				(flags & PCIE_IPC_FLAGS_NO_TXPOST_CWI32)) {
				ASSERT(sizeof(hwa_txpost_cwi64_t) == HWA_TXPOST_CWI64_BYTES);
				type = MSGBUF_WI_CWI64; size = sizeof(hwa_txpost_cwi64_t);
				misc = OFFSETOF(hwa_txpost_cwi64_t, eth_sada);
			} else {
				ASSERT(sizeof(hwa_txpost_cwi32_t) == HWA_TXPOST_CWI32_BYTES);
				type = MSGBUF_WI_CWI32; size = sizeof(hwa_txpost_cwi32_t);
				misc = OFFSETOF(hwa_txpost_cwi32_t, eth_sada);
			}
			break;

		case MSGBUF_WI_AGGREGATE: /* not supported for TxPost Flowrings */
		default:
			DHD_ERROR(("%s: PCIe IPC PROTOCOL FAILURE: "
				"Invalid txpost_format %u\n", __FUNCTION__, txpost_format));
			ASSERT(0);
			return BCME_UNSUPPORTED;
	}

	max = H2DRING_TXPOST_MAX_ITEM; /* No aggregation for TxPost */

	/* Configure the prot layer for the dynamically allocated Txpost flowring
	 * When TxPost Flowrings are constructed, the following fields saved in the
	 * prot layer will be applied.
	 */
	prot->txpost_item_type = type; /* TxPost: legacy, cwi32, cwi64 */
	prot->txpost_item_size = size; /* Size of a TxPost work item */
	prot->txpost_max_items = max;  /* Max number of TxPost work items in ring */
	prot->txpost_item_misc = misc; /* Offset of eth header in work item */

	DHD_PCIE_IPC(("\t Protocol: H2D TxPost  : "
		"format %u [type %u size %2u max %4u hdr_off %u]\n",
		txpost_format, type, size, max, misc));

#if defined(BCM_DHD_RUNNER)
	/* dhd_runner protocol pre-init Start */
	if (dhd_prot_runner_preinit(dhdp) != BCME_OK) {
	    DHD_ERROR(("%s: PCIe IPC PROTOCOL FAILURE: "
			"Runner preinit\n", __FUNCTION__));
		ASSERT(0);
	    return BCME_ERROR;
	}
	/* dhd_runner protocol pre-init Complete */
#endif /* BCM_DHD_RUNNER */

	/**
	 * Common Ring Construction: Configuration and Allocation
	 * Later in dhd_prot_init, the common ring info will be provided to dongle.
	 */

	/** Ring  1: H2D Rx Post Common Ring Construction */

	prot->rxpost_fn = dhd_prot_rxbuf_post; /* no Rx load balancing, yet */

#if defined(DHD_LB)
	/* Handler Override: with LoadBalancing support for legacy formats */
	ASSERT(rxpost_format == MSGBUF_WI_LEGACY);
	prot->rxpost_fn = dhd_prot_rxbuf_post_lb;
#endif /* DHD_LB_RXC */

	if ((err = dhd_h2d_rxpost_params_init(dhdp, &params, rxpost_format)) != BCME_OK) {
		return err;
	}

	if (dhd_prot_ring_alloc(dhdp, &prot->h2dring_rxp_subn, &params) != BCME_OK) {
		DHD_ERROR(("%s: PCIe IPC PROTOCOL FAILURE: "
			"H2D RxPost ring allocation\n", __FUNCTION__));
		ASSERT(0);
		return BCME_NOMEM;
	}

	if ((!params.item_misc) && (params.max_items != prot->h2dring_rxp_subn.max_items)) {
		DHD_PCIE_IPC(("\t         : updated max %4u\n",
			prot->h2dring_rxp_subn.max_items));
	}
	/* H2D Rx Post Common Ring Construction Completed */

	/** Ring  3: D2H Transmit Complete Common Ring Construction */
#if defined(DHD_LB)
	if (txcpln_format == MSGBUF_WI_LEGACY) {
		/* Generic Handler includes D2H DMA Sync and LoadBalancing */
		prot->txcpln_fn = dhd_prot_process_msgtype; /* generic consumer */
	} else
#endif /* DHD_LB_RXC */
	{
		prot->txcpln_fn = dhd_prot_process_txcpln; /* optimized consumer */
	}

	if ((err = dhd_d2h_tx_completion_params_init(&params, txcpln_format)) != BCME_OK) {
		return err;
	}

	if (dhd_prot_ring_alloc(dhdp, &prot->d2hring_tx_cpln, &params) != BCME_OK) {
		DHD_ERROR(("%s: PCIe IPC PROTOCOL FAILURE: "
			"D2H TxCpln ring allocation\n", __FUNCTION__));
		ASSERT(0);
		return BCME_NOMEM;
	}

	if (params.max_items != prot->d2hring_tx_cpln.max_items) {
		DHD_PCIE_IPC(("\t         : updated max %4u\n",
			prot->d2hring_tx_cpln.max_items));
	}
	/* D2H Tx Completion Common Ring Construction Completed */

	/* Ring  4: D2H Rx Completion Common Ring Construction */
	prot->max_rxcpln_rings = max_rxcpln_rings;

#if defined(DHD_LB)
	if (rxcpln_format == MSGBUF_WI_LEGACY) {
		/* Generic Handler includes D2H DMA Sync and LoadBalancing */
		prot->rxcpln_fn = dhd_prot_process_msgtype; /* generic consumer */
	} else
#endif /* DHD_LB_RXC */
	{
		prot->rxcpln_fn = dhd_prot_process_rxcpln; /* optimized consumer */
	}

	/* if needed allocate pool of msgbuf_ring_t objects for d2hring_rx_cpln */
	if (prot->d2hring_rx_cpln == NULL)
	{
		prot->d2hring_rx_cpln = (msgbuf_ring_t *)MALLOCZ(prot->osh,
			(max_rxcpln_rings * sizeof(msgbuf_ring_t)));
		if (prot->d2hring_rx_cpln == NULL) {
			DHD_ERROR(("%s: PCIe IPC PROTOCOL FAILURE: "
				"D2H RxCpln ring %u memory allocation\n",
				__FUNCTION__, max_rxcpln_rings));
			ASSERT(0);
			return BCME_NOMEM;
		}
	}

	for (i = 0; i < max_rxcpln_rings; i++)
	{
		msgbuf_ring_t *ring = DHD_RING_IN_D2HRING_RX_CPLN(prot, i);

		dhd_d2h_rx_completion_params_init(dhdp, &params, rxcpln_format,
			BCMPCIE_D2H_MSGRING_RX_COMPLETE + i);

		if (dhd_prot_ring_alloc(dhdp, ring, &params) != BCME_OK)
		{
			DHD_ERROR(("%s: PCIe IPC PROTOCOL FAILURE: "
				"D2H RxCpln ring %u allocation\n", __FUNCTION__, i));
			ASSERT(0);
			return BCME_NOMEM;
		}

		if (params.max_items != ring->max_items) {
			DHD_PCIE_IPC(("\t         : RxCpln [%u] updated max %4u\n",
				params.ringid, ring->max_items));
		}
	}

	/* D2H Rx Completion Common Ring Construction Completed */
	return BCME_OK;

} /* dhd_prot_preinit */

/**
 * dhd_prot_init - second stage of dhd_prot_attach. Now that the dongle has
 * completed it's initialization of the pcie_ipc structure, we may now fetch
 * the dongle advertized features and adjust the protocol layer accordingly.
 *
 * dhd_prot_init() may be invoked again after a dhd_prot_reset().
 */
int
dhd_prot_init(dhd_pub_t *dhd)
{
	haddr64_t base_addr;
	dhd_prot_t *prot = dhd->prot;
	uint32 idmacontrol;
	uint32 waitcount = 0;
	msgbuf_ring_t *rx_cpln;
	uint32 i;

#ifndef DHD_PCIE_PKTID
	/* PKTID handle INIT */
	if (prot->pktid_map_handle != NULL) {
		DHD_ERROR(("%s: pktid_map_handle already set!\n", __FUNCTION__));
		ASSERT(0);
		return BCME_ERROR;
	}

	prot->pktid_map_handle = DHD_NATIVE_TO_PKTID_INIT(dhd,
		BCM_MAX_PKTID_ITEMS, BCM_PKTID_MAP_HANDLE);
	if (prot->pktid_map_handle == NULL) {
		DHD_ERROR(("%s: Unable to map packet id's\n", __FUNCTION__));
		ASSERT(0);
		return BCME_NOMEM;
	}
#endif /* DHD_PCIE_PKTID */

	/* Read max rx packets supported by dongle */
	dhd_bus_cmn_readshared(dhd->bus, &prot->max_rxbufpost, MAX_RX_PKTS, 0);
	if (prot->max_rxbufpost == 0) {
		/* This would happen if the dongle firmware is not */
		/* using the latest shared structure template */
		prot->max_rxbufpost = DEFAULT_RX_BUFFERS_TO_POST;
	}
	DHD_INFO(("%s:%d: MAX_RXBUFPOST = %d\n", __FUNCTION__, __LINE__, prot->max_rxbufpost));

	/* Initialize.  bzero() would blow away the dma pointers. */
	prot->max_eventbufpost = DHD_FLOWRING_MAX_EVENTBUF_POST;
	prot->max_ioctlrespbufpost = DHD_FLOWRING_MAX_IOCTLRESPBUF_POST;

	prot->cur_ioctlresp_bufs_posted = 0;
	prot->data_seq_no = 0;
	prot->ioctl_seq_no = 0;
	prot->rxbufpost = 0;
	prot->cur_event_bufs_posted = 0;
	prot->active_tx_count = 0;

	prot->dmaxfer.src_dma_buf.va = NULL;
	prot->dmaxfer.dst_dma_buf.va = NULL;
	prot->dmaxfer.in_progress = FALSE;

	prot->tx_metadata_offset = 0;
	prot->txp_threshold = TXP_FLUSH_MAX_ITEMS_FLUSH_CNT;

	prot->ioctl_trans_id = 0;

	/* Initialize non-flowring dynamic rings allocation information. */
	dhd_prot_dynamic_rings_init(dhd);

	/* Register the interrupt function upfront */
	/* remove corerev checks in data path */
	prot->mb_ring_fn = dhd_bus_get_mbintr_fn(dhd->bus);

	prot->mb_2_ring_fn = dhd_bus_get_mbintr_2_fn(dhd->bus);
	prot->db1_2_ring_fn = dhd_bus_get_db1intr_2_fn(dhd->bus);

	/* Initialize Common MsgBuf Rings */
	dhd_prot_ring_init(dhd, &prot->h2dring_ctrl_subn);
	dhd_prot_ring_init(dhd, &prot->h2dring_rxp_subn);
	dhd_prot_ring_init(dhd, &prot->d2hring_ctrl_cpln);
	dhd_prot_ring_init(dhd, &prot->d2hring_tx_cpln);

	FOREACH_RING_IN_D2HRING_RX_CPLN(prot, rx_cpln, i) {
		dhd_prot_ring_init(dhd, rx_cpln);
	}

#ifdef BCM_HMO_EVENT_RING
	if (prot->d2h_hmo_event_cpln) {
		dhd_prot_ring_init(dhd, prot->d2h_hmo_event_cpln);
	}
#endif /* BCM_HMO_EVENT_RING */

#if defined(PCIE_D2H_SYNC)
	dhd_prot_d2h_sync_init(dhd);
#endif /* PCIE_D2H_SYNC */

	dhd_prot_h2d_sync_init(dhd);

	/* init the scratch buffer */
	if ((prot->hme.bytes == 0U) &&
#if defined(DHD_BHM)
		(dhd->bus->hme_from_bhm == FALSE) &&
#endif /* DHD_BHM */
		TRUE) {
		// Legacy host_mem_dma_buf scheme
		if (prot->host_mem_dma_buf.va == NULL) {
			if (dhd_prot_host_mem_alloc(dhd)) {
				return BCME_ERROR; // Fragmented host memory
			}
		}
		/* Legacy host mem (aka scratch mem) region */
		dhd_base_addr_htolpa(&base_addr, prot->host_mem_dma_buf.pa);
		dhd_bus_cmn_writeshared(dhd->bus, &base_addr, HOST_MEM_BUF_ADDR, 0);
		dhd_bus_cmn_writeshared(dhd->bus, &prot->host_mem_dma_buf.len, HOST_MEM_BUF_LEN, 0);
	} else {
		/*
		 * DHD Host Memory Extension service:
		 * + pcie_ipc::host_mem_len is total bytes of all HME user regions.
		 * + pcie_ipc::host_mem_haddr64 is address of table of user region's pa
		 */
		dhd_base_addr_htolpa(&base_addr,  prot->hme.user_haddr64_dma_buf.pa);
		dhd_bus_cmn_writeshared(dhd->bus, &base_addr, HOST_MEM_BUF_ADDR, 0);
		dhd_bus_cmn_writeshared(dhd->bus, &prot->hme.bytes, HOST_MEM_BUF_LEN, 0);
	}

	/* If supported by the host, indicate the memory block
	 * for completion writes / submission reads to shared space
	 */
	if (DMA_INDX_ENAB(dhd->dma_d2h_ring_upd_support)) {
		dhd_base_addr_htolpa(&base_addr, prot->d2h_dma_indx_wr_buf.pa);
		dhd_bus_cmn_writeshared(dhd->bus, &base_addr, D2H_DMA_INDX_WR_BUF, 0);
		dhd_base_addr_htolpa(&base_addr, prot->h2d_dma_indx_rd_buf.pa);
		dhd_bus_cmn_writeshared(dhd->bus, &base_addr, H2D_DMA_INDX_RD_BUF, 0);
	}

	if (DMA_INDX_ENAB(dhd->dma_h2d_ring_upd_support) || IDMA_ENAB(dhd)) {
		dhd_base_addr_htolpa(&base_addr, prot->h2d_dma_indx_wr_buf.pa);
		dhd_bus_cmn_writeshared(dhd->bus, &base_addr, H2D_DMA_INDX_WR_BUF, 0);
		dhd_base_addr_htolpa(&base_addr, prot->d2h_dma_indx_rd_buf.pa);
		dhd_bus_cmn_writeshared(dhd->bus, &base_addr, D2H_DMA_INDX_RD_BUF, 0);
	}

	/* Signal to the dongle that common ring init is complete */
	dhd_bus_hostready(dhd->bus);

	/*
	 * If the DMA-able buffers for flowring needs to come from a specific
	 * contiguous memory region, then setup prot->flowrings_dma_buf here.
	 * dhd_prot_flowrings_pool_alloc() will carve out DMA-able buffers from
	 * this contiguous memory region, for each of the flowrings.
	 */

	/* Pre-allocate pool of msgbuf_ring for flowrings */
	if (dhd_prot_flowrings_pool_alloc(dhd) != BCME_OK) {
		return BCME_ERROR;
	}

	/* If IDMA is enabled and initied, wait for FW to setup the IDMA descriptors
	 * Waiting just before configuring doorbell
	 */
#ifdef BCMQT
#define	IDMA_ENABLE_WAIT  3000
#else
#define	IDMA_ENABLE_WAIT  1000
#endif /* BCMQT */
	if (IDMA_ACTIVE(dhd)) {
		/* wait for idma_en bit in IDMAcontrol register to be set */
		/* Loop till idma_en is not set */
		idmacontrol = si_corereg(dhd->bus->sih, dhd->bus->sih->buscoreidx,
			IDMAControl, 0, 0);
		while (!(idmacontrol & PCIE_IDMA_MODE_EN) &&
			(waitcount++ < IDMA_ENABLE_WAIT)) {

			DHD_ERROR(("iDMA not enabled yet,waiting 1 ms c=%d IDMAControl = %08x\n",
				waitcount, idmacontrol));
#ifdef BCMQT
			OSL_DELAY(200000); /* 200msec for BCMQT  */
#else
			OSL_DELAY(1000); /* 1ms as its onetime only */
#endif
			idmacontrol = si_corereg(dhd->bus->sih, dhd->bus->sih->buscoreidx,
				IDMAControl, 0, 0);
		}

		if (waitcount < IDMA_ENABLE_WAIT) {
			DHD_ERROR(("iDMA enabled PCIEControl = %08x\n", idmacontrol));
		} else {
			DHD_ERROR(("Error: wait for iDMA timed out wait=%d IDMAControl = %08x\n",
				waitcount, idmacontrol));
			return BCME_ERROR;
		}
	}

	/* Host should configure soft doorbells if needed ... here */

	/* Post to dongle host configured soft doorbells */
	dhd_msgbuf_ring_config_d2h_soft_doorbell(dhd);

	/* Post buffers for packet reception and ioctl/event responses */
#if defined(BCM_DHD_RUNNER)
	DHD_UNLOCK(dhd);
	dhd_runner_notify(dhd->runner_hlp, H2R_INIT_NOTIF, (uintptr)dhd->bus->dev, 0);

	if (DHD_RNR_OFFL_RXCMPL(dhd)) {
		dhd_runner_notify(dhd->runner_hlp, H2R_RXPOST_NOTIF, 0, 0);
		DHD_LOCK(dhd);
	} else {
		DHD_LOCK(dhd);
		dhd_msgbuf_rxbuf_post(dhd, FALSE); /* alloc pkt ids */
	}
#else
	dhd_msgbuf_rxbuf_post(dhd, FALSE); /* alloc pkt ids */
#endif  /* BCM_DHD_RUNNER */
	dhd_msgbuf_rxbuf_post_ioctlresp_bufs(dhd);
	dhd_msgbuf_rxbuf_post_event_bufs(dhd);

#if defined(BCM_BUZZZ_STREAMING_BUILD)
	dhd_bcm_buzzz_init(dhd);
#endif /* BCM_BUZZZ_STREAMING_BUILD */

	dhd_csimon_init(dhd);

	if (dhd->cpudbg_wl_support) {
		dhd->cpudbg_hme = (uint32 *)
			((prot->hme.user_dma_buf + PCIE_IPC_HME_USER_LOWMAC)->va);

		if (dhd->cpudbg_hme != NULL) {
			haddr64_t *base_addr_p = (haddr64_t *)
				((uint8*)(dhd->cpudbg_hme) +
				OFFSETOF(cpudbg_hme_t, cpudbg_dmamem_haddr64));
			uint32 *hme_uint32_p;
			uint32 i;

			hme_uint32_p = (uint32 *)((uint8*)(dhd->cpudbg_hme) +
				OFFSETOF(cpudbg_hme_t, cpudbg_config));
			*hme_uint32_p = htol32(dhd->cpudbg_config);

			if (IS_CPU_DBG_6719_NODMA_MACREV(dhd_macdbg_corerev(dhd))) {
				return BCME_OK;
			}

			dhd_base_addr_htolpa(&base_addr, prot->cpudbg_dma_buf.pa);
			*base_addr_p = base_addr;

			/* Set startup msglevels for each LMAC CPU */
			for (i = 0; i < CPUC_ID_MAX_EX; ++i) {
				hme_uint32_p = (uint32 *)((uint8*)(dhd->cpudbg_hme) +
					OFFSETOF(cpudbg_hme_t, cpudbg_msglevel) +
					(i * sizeof(uint32)));
				*hme_uint32_p = htol32(dhd->cpudbg_msglevel[i]);
			}
			DHD_ERROR(("wl%d: %s: wrote cpudbg hostaddr hi %x, lo %x, config 0x%x\n",
				dhd->unit, __FUNCTION__, base_addr.hi, base_addr.lo,
				dhd->cpudbg_config));
			dhd->cpudbg_syncreq = TRUE; /* need to sync up with seq number 0 */
			dhd->cpudbg_seqnum = 0xff;
		} else {
			DHD_ERROR(("wl%d: %s: PCIe IPC MEMORY FAILURE: "
				"LOWMAC HME buffer not allocated.\n", dhd->unit, __FUNCTION__));
			dhd->cpudbg_config = 0;
		}
	} else {
		DHD_ERROR(("%s: dongle firmware does not support CPU DBG feature\n",
			__FUNCTION__));
		dhd->cpudbg_config = 0;
	}

#ifdef BCM_HMO_EVENT_RING
	/* Initialize HMO EVENT ring if enabled and not already initialized */
	if (DHD_HMO_EVENT_EN(dhd) && !dhd->prot->d2h_hmo_event_cpln) {
		if (dhd_prot_d2h_hmo_event_ring_init(dhd) != BCME_OK) {
			DHD_ERROR(("wl%d: error: HMO EVENT ring init fail\n", dhd->unit));
			return BCME_ERROR;
		}
	}
#endif /* BCM_HMO_EVENT_RING */

	return BCME_OK;
} /* dhd_prot_init */

/**
 * dhd_prot_detach - PCIE FD protocol layer destructor.
 * Unlink, frees allocated protocol memory (including dhd_prot)
 */
void
dhd_prot_detach(dhd_pub_t *dhd)
{
	dhd_prot_t *prot = dhd->prot;
	msgbuf_ring_t *rx_cpln;
	uint32 i;

	/* Stop the protocol module */
	DHD_LOCK(dhd);
	if (prot) {

		/* free per radio prot resources for csimon */
		dhd_csimon_fini(dhd, &prot->csimon);

		/* free up all DMA-able buffers allocated during prot attach/init */

#if defined(BCM_BUZZZ_STREAMING_BUILD)
		dhd_bcm_buzzz_detach(dhd);
#endif /* BCM_BUZZZ_STREAMING_BUILD */

		dhd_dma_buf_free(dhd, &prot->host_mem_dma_buf,   "host_mem");
		dhd_dma_buf_free(dhd, &prot->ioctl_resp_dma_buf, "ioctl_resp");
		dhd_dma_buf_free(dhd, &prot->ioctl_rqst_dma_buf, "ioctl_rqst");
		if (!IS_CPU_DBG_6719_NODMA_MACREV(dhd_macdbg_corerev(dhd))) {
			dhd_dma_buf_free(dhd, &prot->cpudbg_dma_buf,     "cpudbg");
		}
		/* free all HME user dma_buf, including user pa table */
		dhd_prot_hme_reset(dhd);

#if defined(BCM_DHD_RUNNER)
		/* free up the buffers allocated for h2dring_rxp_subm */
		dhd_runner_notify(dhd->runner_hlp, H2R_RXPOST_FREE_NOTIF, 0, 0);

		/* Platform specific non-cached memory free */
#ifndef CMWIFI
		dhd_runner_notify(dhd->runner_hlp, H2R_DMA_BUF_NOTIF,
		                   (DETACH_DMA_INDX_BUF + H2D_DMA_INDX_WR_BUF),
		                   (uintptr)(&prot->rsvd_h2d_dma_indx_buf));
#endif /* CMWIFI */
		dhd_runner_notify(dhd->runner_hlp, H2R_DMA_BUF_NOTIF,
		                   (DETACH_DMA_INDX_BUF + H2D_DMA_INDX_WR_BUF),
		                   (uintptr)(&prot->h2d_dma_indx_wr_buf));
		dhd_runner_notify(dhd->runner_hlp, H2R_DMA_BUF_NOTIF,
		                   (DETACH_DMA_INDX_BUF + H2D_DMA_INDX_RD_BUF),
		                   (uintptr)(&prot->h2d_dma_indx_rd_buf));
		dhd_runner_notify(dhd->runner_hlp, H2R_DMA_BUF_NOTIF,
		                   (DETACH_DMA_INDX_BUF + D2H_DMA_INDX_WR_BUF),
		                   (uintptr)(&prot->d2h_dma_indx_wr_buf));
		dhd_runner_notify(dhd->runner_hlp, H2R_DMA_BUF_NOTIF,
		                   (DETACH_DMA_INDX_BUF + D2H_DMA_INDX_RD_BUF),
		                   (uintptr)(&prot->d2h_dma_indx_rd_buf));
#else /* !BCM_DHD_RUNNER */
		/* DMA-able buffers for DMAing H2D/D2H WR/RD indices */
		dhd_dma_buf_free(dhd, &prot->h2d_dma_indx_wr_buf, "h2d_wr");
		dhd_dma_buf_free(dhd, &prot->h2d_dma_indx_rd_buf, "h2d_rd");
		dhd_dma_buf_free(dhd, &prot->d2h_dma_indx_wr_buf, "d2h_wr");
		dhd_dma_buf_free(dhd, &prot->d2h_dma_indx_rd_buf, "d2h_rd");
#endif /* !BCM_DHD_RUNNER */

		/* Common MsgBuf Rings */
		dhd_prot_ring_free(dhd, &prot->h2dring_ctrl_subn);
		dhd_prot_ring_free(dhd, &prot->h2dring_rxp_subn);
		dhd_prot_ring_free(dhd, &prot->d2hring_ctrl_cpln);
		dhd_prot_ring_free(dhd, &prot->d2hring_tx_cpln);

		if (prot->d2hring_rx_cpln) {
			FOREACH_RING_IN_D2HRING_RX_CPLN(prot, rx_cpln, i) {
				dhd_prot_ring_free(dhd, rx_cpln);
			}

			MFREE(prot->osh, prot->d2hring_rx_cpln,
				(prot->max_rxcpln_rings * sizeof(msgbuf_ring_t)));

			prot->d2hring_rx_cpln = (msgbuf_ring_t*)NULL;
			prot->max_rxcpln_rings = 0;
		}

#ifdef BCM_HMO_EVENT_RING
		dhd_prot_detach_hmo_event_rings(dhd);
#endif /* BCM_HMO_EVENT_RING */
#ifdef BCM_PCAP
		dhd_prot_detach_pcap_rings(dhd);
#endif /* BCM_PCAP */

		/* Detach each DMA-able buffer and free the pool of msgbuf_ring_t */
		dhd_prot_flowrings_pool_free(dhd);

#if defined(BCM_DHD_RUNNER)
		DHD_UNLOCK(dhd);
		dhd_runner_detach(dhd, dhd->runner_hlp);
		dhd->runner_hlp = NULL;
		DHD_LOCK(dhd);
#endif /* BCM_DHD_RUNNER */

		if (prot->pktid_map_handle) {
			DHD_NATIVE_TO_PKTID_FINI(dhd, prot->pktid_map_handle);
		}

#if defined(DHD_LB)
#if defined(DHD_LB_TXC)
		if (prot->tx_compl_prod.buffer) {
			MFREE(dhd->osh, prot->tx_compl_prod.buffer,
				sizeof(void*) * DHD_LB_WORKQ_SZ);
		}
#endif /* DHD_LB_TXC */
#if defined(DHD_LB_RXC)
		if (prot->rx_compl_prod.buffer) {
			MFREE(dhd->osh, prot->rx_compl_prod.buffer,
				sizeof(void*) * DHD_LB_WORKQ_SZ);
		}
#endif /* DHD_LB_RXC */
#endif /* DHD_LB */

		if (prot->ringmap.map) {
			MFREE(dhd->osh, prot->ringmap.map,
				sizeof(ring_map_t) * prot->ringmap.ring_count);
			prot->ringmap.map = (ring_map_t *)NULL;
			prot->ringmap.ring_count = 0;
		}
		if (prot->ringmap.d2h_offset2ring) {
			MFREE(dhd->osh, prot->ringmap.d2h_offset2ring,
				sizeof(uint16) * prot->ringmap.d2h_offset_count);
			prot->ringmap.d2h_offset2ring = (uint16 *)NULL;
			prot->ringmap.d2h_offset_count = 0;
		}
		MFREE(dhd->osh, prot, sizeof(dhd_prot_t));
		dhd->prot = NULL;
	}
	DHD_UNLOCK(dhd);
} /* dhd_prot_detach */

/**
 * dhd_prot_reset - Reset the protocol layer without freeing all objects. This
 * may be invoked to soft reboot the dongle, without having to detach and attach
 * the entire protocol layer.
 *
 * After dhd_prot_reset(), dhd_prot_init() may be invoked without going through
 * a dhd_prot_attach() phase.
 */
void
dhd_prot_reset(dhd_pub_t *dhd)
{
	struct dhd_prot *prot = dhd->prot;
	msgbuf_ring_t *rx_cpln;
	uint32 i;

	DHD_TRACE(("%s\n", __FUNCTION__));

	if (prot == NULL) {
		return;
	}

	dhd_prot_flowrings_pool_reset(dhd);

	dhd_prot_ring_reset(dhd, &prot->h2dring_ctrl_subn);
	dhd_prot_ring_reset(dhd, &prot->h2dring_rxp_subn);
	dhd_prot_ring_reset(dhd, &prot->d2hring_ctrl_cpln);
	dhd_prot_ring_reset(dhd, &prot->d2hring_tx_cpln);

	FOREACH_RING_IN_D2HRING_RX_CPLN(prot, rx_cpln, i) {
		dhd_prot_ring_reset(dhd, rx_cpln);
	}

#ifdef BCM_HMO_EVENT_RING
	if (prot->d2h_hmo_event_cpln) {
		dhd_prot_ring_reset(dhd, prot->d2h_hmo_event_cpln);
	}
#endif /* BCM_HMO_EVENT_RING */

	dhd_prot_hme_reset(dhd);

	dhd_dma_buf_reset(dhd, &prot->ioctl_resp_dma_buf,  "ioctl_resp");
	dhd_dma_buf_reset(dhd, &prot->ioctl_rqst_dma_buf,  "ioctl_rqst");
	dhd_dma_buf_reset(dhd, &prot->host_mem_dma_buf,    "host_mem");
	dhd_dma_buf_reset(dhd, &prot->h2d_dma_indx_wr_buf, "h2d_wr");
	dhd_dma_buf_reset(dhd, &prot->h2d_dma_indx_rd_buf, "h2d_rd");
	dhd_dma_buf_reset(dhd, &prot->d2h_dma_indx_wr_buf, "d2h_wr");
	dhd_dma_buf_reset(dhd, &prot->d2h_dma_indx_rd_buf, "d2h_rd");
	if (!IS_CPU_DBG_6719_NODMA_MACREV(dhd_macdbg_corerev(dhd))) {
		dhd_dma_buf_reset(dhd, &prot->cpudbg_dma_buf,      "cpudbg");
	}
	dmaxfer_free_dmaaddr(dhd, &prot->dmaxfer);

	prot->tx_metadata_offset = 0;

	prot->rxbufpost = 0;
	prot->cur_event_bufs_posted = 0;
	prot->cur_ioctlresp_bufs_posted = 0;

	prot->active_tx_count = 0;
	prot->data_seq_no = 0;
	prot->ioctl_seq_no = 0;

	prot->ioctl_trans_id = 0;

	/* dhd_flow_rings_init is located at dhd_bus_start,
	 * so when stopping bus, flowrings shall be deleted
	 */
	if (dhd->flow_rings_inited) {
		dhd_flow_rings_deinit(dhd);
	}

#ifdef BCM_PCAP
	if (prot->h2d_pcap_subn) {
		dhd_prot_ring_reset(dhd, prot->h2d_pcap_subn);
	}
	if (prot->d2h_pcap_cpln) {
		dhd_prot_ring_reset(dhd, prot->d2h_pcap_cpln);
	}

	/* Reset PCAP states */
	dhd->pcap.pcap_multi_cnt = 0;
	dhd->pcap.pcap_multi_len = 0;
	dhd->pcap.pcap_multi_capt = FALSE;
#ifdef WL_MONITOR
	if (dhd->monitor_skb) {
		PKTFREE(dhd->osh, dhd->monitor_skb, FALSE);
	}
	dhd->monitor_skb = NULL;
	if (dhd->tx_monitor_skb) {
		PKTFREE(dhd->osh, dhd->tx_monitor_skb, TRUE);
	}
	if (dhd->monitor_info) {
		dhd->monitor_info->amsdu_len = 0;
		dhd->monitor_info->amsdu_pkt = NULL;
		dhd->monitor_info->tx_amsdu_len = 0;
		dhd->monitor_info->tx_amsdu_pkt = NULL;
	}
#endif /* WL_MONITOR */
#endif /* BCM_PCAP */

#ifdef BCM_HMO_EVENT_RING
	if (prot->d2h_hmo_event_cpln) {
		dhd_prot_ring_reset(dhd, prot->d2h_hmo_event_cpln);
	}
#endif /* BCM_HMO_EVENT_RING */

	if (prot->pktid_map_handle)
		DHD_NATIVE_TO_PKTID_RESET(dhd, prot->pktid_map_handle);

	dhd_csimon_fini(dhd, &prot->csimon);

#ifdef BCM_WCM
	/* Flush and reset WCM ring but preserve host driver and WCM_STREAM netdev */
	if (dhd->wcm_host_driver) {
		wcm_ipc_hme_t *ipc_hme;

		wcm_flush_and_reset(dhd->wcm_host_driver);

		ipc_hme = (wcm_ipc_hme_t *)
			((prot->hme.user_dma_buf + PCIE_IPC_HME_USER_WLANCM)->va);
		if (ipc_hme) {
			ipc_hme->host_state = WCM_STATE_IDLE;
		}
	}
#endif /* BCM_WCM */

} /* dhd_prot_reset */

/* Watchdog timer function */
void dhd_msgbuf_watchdog(dhd_pub_t *dhd)
{
	dhd_prot_t *prot = dhd->prot;

	if ((prot->max_eventbufpost) && (prot->cur_event_bufs_posted == 0)) {
		dhd_msgbuf_rxbuf_post_event_bufs(dhd);
	}

	if ((prot->max_ioctlrespbufpost) && (prot->cur_ioctlresp_bufs_posted == 0)) {
		dhd_msgbuf_rxbuf_post_ioctlresp_bufs(dhd);
	}

	/* re-post rxbuffer when intermittent running out of BPM buffer  */
	if ((prot->rxpost_fail || ISSIM_ENAB(dhd->bus->sih)) &&
#if defined(BCM_DHD_RUNNER)
		!DHD_RNR_OFFL_RXCMPL(dhd) &&
#endif
		TRUE) {
		dhd_msgbuf_rxbuf_post(dhd, FALSE);
	}

#ifdef BCM_PCAP
	if (prot->pcap_post.fail) {
		dhd_msgbuf_pcap_post(dhd);
	}
#endif /* BCM_PCAP */
}

void
dhd_prot_dma_rxoffset(dhd_pub_t *dhd, uint32 dma_rxoffset)
{
	dhd_prot_t *prot = dhd->prot;
	prot->dma_rxoffset = dma_rxoffset;
}

/**
 * Initialize protocol: sync w/dongle state.
 * Sets dongle media info (iswl, drv_version, mac address).
 */
int
dhd_sync_with_dongle(dhd_pub_t *dhd)
{
	int ret = 0;
	wlc_rev_info_t revinfo;
	char buf[128];

	DHD_TRACE(("%s: Enter\n", __FUNCTION__));

	dhd_os_set_ioctl_resp_timeout(dhd, IOCTL_RESP_TIMEOUT);

	/* Get the device MAC address */
	memset(buf, 0, sizeof(buf));
	strlcpy(buf, "cur_etheraddr", sizeof(buf));
	ret = dhd_wl_ioctl_cmd(dhd, WLC_GET_VAR, buf, sizeof(buf), FALSE, 0);
	if (ret < 0) {
		DHD_ERROR(("%s: GET iovar cur_etheraddr FAILED\n", __FUNCTION__));
		goto done;
	}
	memcpy(dhd->mac.octet, buf, ETHER_ADDR_LEN);
	bcm_print_bytes("CUR_ETHERADDR ", buf, ETHER_ADDR_LEN);

	/* Get the device rev info */
	memset(&revinfo, 0, sizeof(revinfo));
	ret = dhd_wl_ioctl_cmd(dhd, WLC_GET_REVINFO, &revinfo, sizeof(revinfo), FALSE, 0);
	if (ret < 0) {
		DHD_ERROR(("%s: GET revinfo FAILED\n", __FUNCTION__));
		goto done;
	}
	DHD_ERROR(("%s: GET_REVINFO device 0x%x, vendor 0x%x, chipnum 0x%x, corerev %d\n",
		__FUNCTION__, revinfo.deviceid, revinfo.vendorid,
		revinfo.chipnum, revinfo.corerev));
	dhd->revinfo = revinfo;
	dhd_macdbg_upd_revinfo(dhd, &revinfo);

#if defined(BCM_ROUTER)
	/* Print boardid, boardrev and xtal_sharing once BCM6719 dongle is up */
	if (BCM6719_CHIP(revinfo.chipnum)) {
		char brev_buf[8];
		char *xsh = getvar(NULL, "xtal_sharing");
		int xtal_sharing = 0;

		if ((xsh != NULL) && (bcm_strtoul(xsh, NULL, 0) != 0)) {
			xtal_sharing = 1;
		}

		DHD_ERROR(("*********************************************\n"));
		DHD_ERROR(("* [BCM6719 DHD dongle up]\n"));
		DHD_ERROR(("*  Nvram variable: xtal_sharing = %d\n", xtal_sharing));
		DHD_ERROR(("*  Chipid = 0x%x\n", revinfo.chipnum));
		DHD_ERROR(("*  Board type = 0x%x\n", revinfo.boardid));
		DHD_ERROR(("*  Board revision = %s\n",
			bcm_brev_str(revinfo.boardrev, brev_buf)));
		DHD_ERROR(("*********************************************\n"));
	}
#endif /* BCM_ROUTER */

	ret = dhd_preinit_ioctls(dhd);

	/* Always assumes wl for now */
	dhd->iswl = TRUE;

done:
	return ret;
} /* dhd_sync_with_dongle */

#if defined(DHD_LB)

/* DHD load balancing: deferral of work to another online CPU */

/* DHD_LB_TXC DHD_LB_RXC DHD_LB_RXP dispatchers, in dhd_linux.c */
extern void dhd_lb_tx_compl_dispatch(dhd_pub_t *dhdp);
extern void dhd_lb_rx_compl_dispatch(dhd_pub_t *dhdp);
extern void dhd_lb_rx_napi_dispatch(dhd_pub_t *dhdp);

extern void dhd_lb_rx_pkt_enqueue(dhd_pub_t *dhdp, void *pkt, int ifidx);

/**
 * dhd_lb_dispatch - load balance by dispatch work to other CPU cores
 * Note: rx_compl_tasklet is dispatched explicitly.
 */
static INLINE void
dhd_lb_dispatch(dhd_pub_t *dhdp, uint16 ring_idx)
{
	switch (ring_idx) {

#if defined(DHD_LB_TXC)
		case BCMPCIE_D2H_MSGRING_TX_COMPLETE:
			bcm_workq_prod_sync(&dhdp->prot->tx_compl_prod); /* flush WR index */
			dhd_lb_tx_compl_dispatch(dhdp); /* dispatch tx_compl_tasklet */
			break;
#endif /* DHD_LB_TXC */

		case BCMPCIE_D2H_MSGRING_RX_COMPLETE:
		{
#if defined(DHD_LB_RXC)
			dhd_prot_t *prot = dhdp->prot;
			/* Schedule the takslet only if we have to */
			if (prot->rxbufpost <= (prot->max_rxbufpost - RXBUFPOST_THRESHOLD)) {
				/* flush WR index */
				bcm_workq_prod_sync(&dhdp->prot->rx_compl_prod);
				dhd_lb_rx_compl_dispatch(dhdp); /* dispatch rx_compl_tasklet */
			}
#endif /* DHD_LB_RXC */
#if defined(DHD_LB_RXP)
			dhd_lb_rx_napi_dispatch(dhdp); /* dispatch rx_process_napi */
#endif /* DHD_LB_RXP */
			break;
		}
		default:
			break;
	}
}

#if defined(DHD_LB_TXC)
/**
 * DHD load balanced tx completion tasklet handler, that will perform the
 * freeing of packets on the selected CPU. Packet pointers are delivered to
 * this tasklet via the tx complete workq.
 */
void
dhd_lb_tx_compl_handler(unsigned long data)
{
	int elem_ix;
	void *pkt, **elem;
	dmaaddr_t pa;
	uint32 pa_len;
	dhd_pub_t *dhd = (dhd_pub_t *)data;
	dhd_prot_t *prot = dhd->prot;
	bcm_workq_t *workq = &prot->tx_compl_cons;
	uint32 count = 0;

	DHD_LB_STATS_TXC_PERCPU_CNT_INCR(dhd);

	while (1) {
		elem_ix = bcm_ring_cons(WORKQ_RING(workq), DHD_LB_WORKQ_SZ);

		if (elem_ix == BCM_RING_EMPTY) {
			break;
		}

		elem = WORKQ_ELEMENT(void *, workq, elem_ix);
		pkt = *elem;

		DHD_INFO(("%s: tx_compl_cons pkt<%p>\n", __FUNCTION__, pkt));

		OSL_PREFETCH(PKTTAG(pkt));
		OSL_PREFETCH(pkt);

		pa = DHD_PKTTAG_PA((dhd_pkttag_fr_t *)PKTTAG(pkt));
		pa_len = DHD_PKTTAG_PA_LEN((dhd_pkttag_fr_t *)PKTTAG(pkt));

		DMA_UNMAP(dhd->osh, pa, pa_len, DMA_RX, 0, 0);

#if defined(BCMPCIE) && defined(LINUX)
		dhd_txcomplete(dhd, pkt, true);
#endif /* defined(BCMPCIE) && defined(LINUX) */

		PKTFREE(dhd->osh, pkt, TRUE);
		count++;
	}

	/* smp_wmb(); */
	bcm_workq_cons_sync(workq);
	DHD_LB_STATS_UPDATE_TXC_HISTO(dhd, count);
}
#endif /* DHD_LB_TXC */

#if defined(DHD_LB_RXC)
void
dhd_lb_rx_compl_handler(unsigned long data)
{
	dhd_pub_t *dhd = (dhd_pub_t *)data;
	bcm_workq_t *workq = &dhd->prot->rx_compl_cons;

	DHD_LB_STATS_RXC_PERCPU_CNT_INCR(dhd);

	dhd_msgbuf_rxbuf_post(dhd, TRUE); /* re-use pktids */
	bcm_workq_cons_sync(workq);
}
#endif /* DHD_LB_RXC */

#endif /* DHD_LB */

static INLINE void BCMFASTPATH
dhd_prot_packet_free(dhd_pub_t *dhd, uint32 pktid, uint8 pkttype)
{
	void *PKTBUF;
	dmaaddr_t pa;
	uint32 len;

	PKTBUF = DHD_PKTID_TO_NATIVE(dhd, dhd->prot->pktid_map_handle, pktid,
		pa, len, pkttype);
	if (PKTBUF) {
#if defined(BCM_ROUTER) && defined(DHD_USE_PERIM) && defined(BCM_WFD)
		if (!PKTISFWDERBUF(dhd->osh, PKTBUF) && !DHD_PKT_GET_WFD_BUF(PKTBUF))
#endif /* BCM_ROUTER && DHD_USE_PERIM && BCM_WFD */
		{
			DMA_UNMAP(dhd->osh, pa, (uint) len, DMA_TX, 0, DHD_DMAH_NULL);
		}
#ifdef BCM_WFD
		if (DHD_PKT_GET_WFD_BUF(PKTBUF))
			DHD_PKT_CLR_WFD_BUF(PKTBUF); /* reset flag */
#endif /* BCM_WFD */
		PKTFREE(dhd->osh, PKTBUF, FALSE);
	}
}

static INLINE void * BCMFASTPATH
dhd_prot_packet_get(dhd_pub_t *dhd, uint32 pktid, uint8 pkttype, bool free_pktid)
{
	void *PKTBUF;
	dmaaddr_t pa;
	uint32 len;

#ifdef DHD_PCIE_PKTID
	if (free_pktid) {
		PKTBUF = DHD_PKTID_TO_NATIVE(dhd, dhd->prot->pktid_map_handle,
			pktid, pa, len, pkttype);
	} else {
		PKTBUF = DHD_PKTID_TO_NATIVE_RSV(dhd, dhd->prot->pktid_map_handle,
			pktid, pa, len, pkttype);
	}
#else
	PKTBUF = DHD_PKTID_TO_NATIVE(dhd, dhd->prot->pktid_map_handle, pktid, pa,
		len, pkttype);
#endif /* DHD_PCIE_PKTID */

	if (PKTBUF) {
#if defined(BCM_ROUTER) && defined(DHD_USE_PERIM) && defined(BCM_WFD)
		if (!PKTISFWDERBUF(dhd->osh, PKTBUF) && !DHD_PKT_GET_WFD_BUF(PKTBUF))
#endif /* BCM_ROUTER && DHD_USE_PERIM && BCM_WFD */
		{
			DMA_UNMAP(dhd->osh, pa, (uint) len, DMA_RX, 0, DHD_DMAH_NULL);
		}
#ifdef BCM_WFD
		if (DHD_PKT_GET_WFD_BUF(PKTBUF))
			DHD_PKT_CLR_WFD_BUF(PKTBUF); /* reset flag */
#endif
	}

	return PKTBUF;
}

static INLINE void BCMFASTPATH
dhd_msgbuf_rxbuf_post_refresh(dhd_pub_t *dhd, msgbuf_ring_t *ring)
{
	if (DMA_INDX_ENAB(dhd->dma_d2h_ring_upd_support)) {
		ring->rd = dhd_prot_dma_indx_get(dhd, H2D_DMA_INDX_RD_UPD, ring->id);
	} else {
		dhd_bus_cmn_readshared(dhd->bus, &(ring->rd), RING_RD_UPD, ring->id);
	}
}

static void BCMFASTPATH
dhd_msgbuf_rxbuf_post(dhd_pub_t *dhd, bool use_rsv_pktid)
{
	dhd_prot_t *prot = dhd->prot;
	int16 budget_rxbufpost;
	int retcount;

#ifdef BCMHWA
	if (prot->rxpost_stop) {
		return;
	}
#endif

	/* Refresh the rxpost submission common ring's rd index */
	dhd_msgbuf_rxbuf_post_refresh(dhd, &dhd->prot->h2dring_rxp_subn);

	budget_rxbufpost = prot->max_rxbufpost - prot->rxbufpost;

	ASSERT(budget_rxbufpost >= (int16)0);

	while (budget_rxbufpost >= RX_BUF_BURST) {

		/* Post in a burst of RX_BUF_BURST number of buffers at a time */

		/* Callback could be legacy path with DHD_LB or ACWI */
		retcount = prot->rxpost_fn(dhd, use_rsv_pktid);

		if (retcount > 0) {
			prot->rxbufpost += (uint16)retcount;
#ifdef DHD_LB_RXC
			/* retcount is the number of buffers posted */
			DHD_LB_STATS_UPDATE_RXC_HISTO(dhd, retcount);
#endif /* DHD_LB_RXC */
			budget_rxbufpost = prot->max_rxbufpost - prot->rxbufpost;
		} else {
			/* Make sure we don't run loop any further */
			break;
		}
	}
}

/**
 * RxPost using the following helper to perform a staged alloc, len setting,
 * DMA mapping and PktId allocation.
 */
typedef struct dhd_rxp_pkt
{
	uint32        pktid;  /* pktid associated with pkt, for posting */
	void          *ptr;   /* ptr to pkt returned by PKTGET */
	dmaaddr_t     buf_pa; /* PHYSADDR of the pkt data buffer, for posting */
} dhd_rxp_pkt_t;

static void * BCMFASTPATH
dhd_prot_rxpkt_alloc(dhd_pub_t *dhd, int len, bool use_skb)
{
	void *pkt = NULL;

#if defined(CMWIFI) && defined(CMWIFI_EROUTER) && !defined(CMWIFI_33940)
	if (wler_is_accelerated(0, OSL_PCIE_BUS(dhd->osh), false)) {
		return PKTGET_DATA(dhd->osh, len, FALSE);
	}
#endif /* CMWIFI && CMWIFI_EROUTER && !CMWIFI_33940 */

	if (use_skb) {
#if defined(BCM_NBUFF_PKT_BPM_SKB)
		/* Allocate an SKB from BPM pool */
		pkt  = dhd_nbuff_bpm_skb_get(dhd, len);
#else /* !BCM_NBUFF_PKT_BPM_SKB */
		/* 2KBytes packet total buffer len is inclusive of any headroom
		 */
		pkt = PKTGET(dhd->osh, len, FALSE);
#endif /* !BCM_NBUFF_PKT_BPM_SKB */

		return pkt;
	}

#if defined(BCM_WKB)
	/* Allocate a WKB */
	pkt = PKTGET_BY_TYPE(dhd->osh, len, FALSE, WKBUFF_PTR);
#elif defined(BCM_NBUFF_PKT_BPM)
	{
		/* Allocate a databuffer */
		void * databuf = dhd_databuf_alloc(dhd);
		if (databuf == NULL) {
			DHD_INFO(("%s: dhd_databuf_alloc failed\n", __FUNCTION__));
			return NULL;
		}

#if defined(NBUFF_PKT_CTX)
		{
			osl_pkt_ctx_t pkt_ctx;

			OSL_PKT_CTX_INIT(&pkt_ctx);
			pkt_ctx.pdata = databuf;
			pkt_ctx.data = databuf;
			pkt_ctx.frag_db_id = BCM_PKTID_INVALID;
			pkt_ctx.len = len;

			pkt = dhd_attach_pkt_ctx(dhd->osh, &pkt_ctx, FKBUFF_PTR);
		}
#else  /* ! NBUFF_PKT_CTX */
		{

			FkBuff_t * fkb;
			/* Convert BPM buffer to FkBuff */
			fkb = fkb_init(databuf, BCM_PKT_HEADROOM, databuf, len);

			fkb->recycle_hook = dhd_nbuff_recycle;
			fkb->recycle_context = 0;
			pkt = FKBUFF_2_PNBUFF(fkb);
		}
#endif /* ! NBUFF_PKT_CTX */
	}
#else /* !BCM_WKB && !BCM_NBUFF_PKT_BPM */
	ASSERT(0);
	pkt = NULL;
#endif /* !BCM_WKB && !BCM_NBUFF_PKT_BPM */

	return pkt;
} /* dhd_prot_rxpkt_alloc */

/* Common handler to post legacy, cwi32, cwi64, acwi32 or acwi64 formats */
static int BCMFASTPATH
dhd_prot_rxbuf_post(dhd_pub_t *dhd, bool use_rsv_pktid)
{
	unsigned long flags = 0;
	dhd_prot_t *prot = dhd->prot;
	msgbuf_ring_t *rxp_ring = &prot->h2dring_rxp_subn;

	void *rxp_wi_start; /* start address for space allocated in RxPost ring */
	uint16 avail_count, pkt_count;

	uint8 *pkt_buf_va; /* virtual address of data buffer, for posting */
	/* RX_BUF_BURST = 32. rxp_pktpool is 640-Byte on stack */
	dhd_rxp_pkt_t rxp_pktpool[RX_BUF_BURST]; /* pkt pool, for posting */

	uint32 pkt_tot_len = DHD_RX_PKT_BUFSZ; /* len of packet data buffer */
	uint32 extraheadroom = 0;
	bool use_skb = TRUE;

#if defined(BCM_NBUFF_PKT_BPM) || defined(BCM_WKB)
	use_skb = FALSE;
#endif /* BCM_NBUFF_PKT_BPM || BCM_WKB */

#ifdef BCM_ROUTER
	/* Reserve extra headroom for router builds */
	extraheadroom = BCMEXTRAHDROOM;
#endif /* BCM_ROUTER */

#ifdef WL_MONITOR
	if (dhd_monitor_enabled(dhd, 0)) {
#if defined(CMWIFI) && defined(CMWIFI_EROUTER)
		/* limit max data packet length to < 4K in monitor mode */
		pkt_tot_len = MAX_RADIOTAP_SIZE + DHD_RX_PKT_BUFSZ;
#else
		pkt_tot_len += MAX_RADIOTAP_SIZE + DHD_RX_PKT_BUFSZ;
#endif /* CMWIFI && CMWIFI_EROUTER */
		extraheadroom += MAX_RADIOTAP_SIZE;
		use_skb = TRUE;
	}
#endif /* WL_MONITOR */

#ifdef BCM_RXCPLE_RCH
	/* Check the headroom size against the requrired headroom to support RCH */
	if (dhd->rxcple_rch) {
		/* coverity[dead_error_line] : extraheadroom might be non-zero in router builds */
		if (extraheadroom > dhd->bcmpcie_rxcple_rch_size) {
			extraheadroom -= dhd->bcmpcie_rxcple_rch_size;
		} else {
			extraheadroom = 0;
		}
	}
#endif /* BCM_RXCPLE_RCH */

	{   /* Stage 1. Speculatively allocate space in ring */

		/* Items requested (taking into consideration Aggregation, if any) */
		/* Use divide-by-1 (item_misc = 0) or divide-by-4 (item_misc = 2) */
		int req_items = RX_BUF_BURST >> rxp_ring->item_misc;

		DHD_GENERAL_LOCK(dhd, flags);

		if (prot->inprogress_rxbufpost) {
			DHD_GENERAL_UNLOCK(dhd, flags);
			return -1;
		}

		/* Avoid re-entrancy: dhd_prot_alloc_ring_space is not re-entrant */
		prot->inprogress_rxbufpost = TRUE;

		rxp_wi_start = dhd_prot_alloc_ring_space(dhd, rxp_ring,
		                   req_items, &avail_count, TRUE);

		if (rxp_wi_start == NULL) {
			prot->inprogress_rxbufpost = FALSE; /* End re-entrancy */
			DHD_GENERAL_UNLOCK(dhd, flags);

			DHD_INFO(("%s: RxPost Ring space not available\n", __FUNCTION__));
			return -1;
		}

		DHD_GENERAL_UNLOCK(dhd, flags);

		/* Number of pkts that can fit into avail_count number of items */
		/* Use multiply-by-1 (item_misc = 0) or multiply-by-4 (item_misc = 2) */
		pkt_count = avail_count << rxp_ring->item_misc;

		/* audit number of work items available to store pkts */
		ASSERT((avail_count > 0) && (pkt_count <= RX_BUF_BURST));
	}

	{
		int i;
		dhd_rxp_pkt_t *curpkt;
		uint32 pkt_buf_len;
		for (i = 0, curpkt = &rxp_pktpool[0]; i < pkt_count; i++, curpkt++)
		{
			curpkt->ptr = dhd_prot_rxpkt_alloc(dhd, pkt_tot_len, use_skb);

			if (curpkt->ptr == NULL) {
				DHD_INFO(("%s: PKTGET failed\n", __FUNCTION__));
				dhd->rx_pktgetfail++;
				goto error_free_pktpool;
			}

			/* TODO: Use BPM buffer headroom */
			/* Align the data buffer with required headroom */
			PKTPULL(dhd->osh, curpkt->ptr, extraheadroom);

			/* Configure data buffer to be 8-byte aligned */
			pkt_buf_va = PKTDATA(dhd->osh, curpkt->ptr);
			if (!ISALIGNED((uintptr)pkt_buf_va, 8)) {
				uint32 headroom_align = ROUNDUP((uintptr)pkt_buf_va, 8)
					- (uintptr)pkt_buf_va; // additional headroom for 8B align
				PKTPULL(dhd->osh, curpkt->ptr, headroom_align);
				pkt_buf_va = PKTDATA(dhd->osh, curpkt->ptr);
			}
			pkt_buf_len = PKTLEN(dhd->osh, curpkt->ptr);

			/* Prepare the Rx packet's data buffer for DMA  */
#if defined(BCM_NBUFF_PKT_BPM) || defined(BCM_WKB)
			if (!use_skb) {
				OSL_VIRT_TO_PHYSADDR(dhd->osh, PKTDATA(dhd->osh, curpkt->ptr),
					curpkt->buf_pa);
			} else
#endif /* BCM_NBUFF_PKT_BPM || BCM_WKB */
			{
				curpkt->buf_pa = DMA_MAP(dhd->osh, pkt_buf_va, pkt_buf_len,
					DMA_RX, curpkt->ptr, 0);
			}

			if (PHYSADDRISZERO(curpkt->buf_pa)) {
				DHD_ERROR(("Invalid phyaddr 0\n"));
				ASSERT(0);
				curpkt->pktid = BCM_PKTID_INVALID; /* in case of failures */
				goto error_free_pktpool;
			}

#ifdef DHD_PCIE_PKTID
			DHD_GENERAL_LOCK(dhd, flags);
#endif
			curpkt->pktid =
				DHD_NATIVE_TO_PKTID(dhd, prot->pktid_map_handle,
					curpkt->ptr, curpkt->buf_pa, pkt_buf_len,
					DMA_RX, PKTTYPE_DATA_RX);
#ifdef DHD_PCIE_PKTID
			DHD_GENERAL_UNLOCK(dhd, flags);

			if (curpkt->pktid == BCM_PKTID_INVALID) {
				dhd->rx_pktidfail++;
				DHD_ERROR(("Rx PktId alloc failed\n")); /* resize pktid pool? */
				goto error_free_pktpool;
			}
#endif /* DHD_PCIE_PKTID */

#if defined(BCM_PKTID_AUDIT_RING)
			DHD_PKTID_AUDIT(dhd, prot->pktid_map_handle,
				curpkt->pktid, BCM_PKTID_DUPLICATE_ALLOC);
#endif /* BCM_PKTID_AUDIT_RING */

		} /* for pkt_count < RX_BUF_BURST */

		/* Allocated and prepared RX_BUF_BURST number of packets */
		ASSERT(i == pkt_count);

	}   /* Stage 2. Alloc and prepare RX_BUF_BURST number of pkts */

	{   /* Stage 3. Bulk post prepared packets using legacy/cwi/acwi formats */
		int i;
		dhd_rxp_pkt_t *curpkt;
		uint8 *rxp_wi = (uint8 *)rxp_wi_start;

		/* Post the prepared pkts from the pktpool into the RxPost Ring */
		for (i = 0, curpkt = &rxp_pktpool[0]; i < pkt_count; )
		{

			ASSERT(curpkt->ptr && (curpkt->pktid != BCM_PKTID_INVALID));

#ifdef BCM_RXCPLE_RCH
			/* Post Host buf address to dongle after RCH */
			if (dhd->rxcple_rch) {
				PHYSADDRLOSET(curpkt->buf_pa,
					PHYSADDRLO(curpkt->buf_pa) + dhd->bcmpcie_rxcple_rch_size);
				DHD_INFO(("%s: pktid 0x%x haddr0x%x\n", __FUNCTION__,
					curpkt->pktid, (uint32)PHYSADDRLO(curpkt->buf_pa)));
			}
#endif /* BCM_RXCPLE_RCH */

			/* Suport for various RxPost Work Item Formats */
			switch (rxp_ring->item_type)
			{

				case MSGBUF_WI_WI64: /* Legacy Work Item */
				{
					host_rxbuf_post_t *wi64 = (host_rxbuf_post_t *)rxp_wi;
					uint16 data_buf_len = PKTLEN(dhd->osh, curpkt->ptr);
					wi64->cmn_hdr.msg_type = MSG_TYPE_RXBUF_POST;
					wi64->cmn_hdr.if_id = 0;
					wi64->cmn_hdr.epoch = rxp_ring->seqnum++ % H2D_EPOCH_MODULO;
					wi64->cmn_hdr.request_id = htol32(curpkt->pktid);
					wi64->data_buf_len = htol16(data_buf_len);
					HADDR64_LO_SET_HTOL(wi64->data_buf_haddr64,
						PHYSADDRLO(curpkt->buf_pa));
					HADDR64_HI_SET_HTOL(wi64->data_buf_haddr64,
						PHYSADDRHI(curpkt->buf_pa));
					// wi64->metadata_buf_len = 0;
					// HADDR64_LO_SET(wi64->metadata_buf_haddr64, 0);
					// HADDR64_HI_SET(wi64->metadata_buf_haddr64, 0);
					i += 1;
					curpkt++;
					break;
				}

				case MSGBUF_WI_CWI32: /* Compact Work Item with 32b haddr */
				{
					hwa_rxpost_cwi32_t *cwi32 = (hwa_rxpost_cwi32_t *)rxp_wi;
					cwi32->host_pktid = htol32(curpkt->pktid);
					cwi32->data_buf_haddr32 = /* low address only */
						htol32(PHYSADDRLO(curpkt->buf_pa));
					ASSERT(PHYSADDRHI(curpkt->buf_pa) == prot->host_physaddrhi);
					i += 1;
					curpkt++;
					break;
				}

				case MSGBUF_WI_CWI64: /* Compact Work Item with 64b haddr */
				{
					hwa_rxpost_cwi64_t *cwi64 = (hwa_rxpost_cwi64_t *)rxp_wi;
					cwi64->host_pktid = htol32(curpkt->pktid);
					HADDR64_LO_SET_HTOL(cwi64->data_buf_haddr64,
						PHYSADDRLO(curpkt->buf_pa));
					HADDR64_HI_SET_HTOL(cwi64->data_buf_haddr64,
						PHYSADDRHI(curpkt->buf_pa));
					i += 1;
					curpkt++;
					break;
				}

				case MSGBUF_WI_ACWI32: /* Aggregated Compact with 32b haddr */
				{
					hwa_rxpost_acwi32_t *acwi32 = (hwa_rxpost_acwi32_t *)rxp_wi;

					/* unroll loop of 4 */
					acwi32->host_pktid[0] = htol32(curpkt->pktid);
					acwi32->data_buf_haddr32[0] =
						htol32(PHYSADDRLO(curpkt->buf_pa));
					ASSERT(PHYSADDRHI(curpkt->buf_pa) == prot->host_physaddrhi);

					curpkt++;
					ASSERT(curpkt->ptr && (curpkt->pktid != BCM_PKTID_INVALID));
					acwi32->host_pktid[1] = htol32(curpkt->pktid);
					acwi32->data_buf_haddr32[1] =
						htol32(PHYSADDRLO(curpkt->buf_pa));
					ASSERT(PHYSADDRHI(curpkt->buf_pa) == prot->host_physaddrhi);

					curpkt++;
					ASSERT(curpkt->ptr && (curpkt->pktid != BCM_PKTID_INVALID));
					acwi32->host_pktid[2] = htol32(curpkt->pktid);
					acwi32->data_buf_haddr32[2] =
						htol32(PHYSADDRLO(curpkt->buf_pa));
					ASSERT(PHYSADDRHI(curpkt->buf_pa) == prot->host_physaddrhi);

					curpkt++;
					ASSERT(curpkt->ptr && (curpkt->pktid != BCM_PKTID_INVALID));
					acwi32->host_pktid[3] = htol32(curpkt->pktid);
					acwi32->data_buf_haddr32[3] =
						htol32(PHYSADDRLO(curpkt->buf_pa));
					ASSERT(PHYSADDRHI(curpkt->buf_pa) == prot->host_physaddrhi);

					i += 4;
					curpkt++;
					break;
				}

				case MSGBUF_WI_ACWI64: /* Aggregated Compact with 64b haddr */
				{
					hwa_rxpost_acwi64_t *acwi64 = (hwa_rxpost_acwi64_t *)rxp_wi;

					/* unroll loop of 4 */
					acwi64->host_pktid[0] = htol32(curpkt->pktid);
					HADDR64_LO_SET_HTOL(acwi64->data_buf_haddr64[0],
						PHYSADDRLO(curpkt->buf_pa));
					HADDR64_HI_SET_HTOL(acwi64->data_buf_haddr64[0],
						PHYSADDRHI(curpkt->buf_pa));

					curpkt++;
					ASSERT(curpkt->ptr && (curpkt->pktid != BCM_PKTID_INVALID));
					acwi64->host_pktid[1] = htol32(curpkt->pktid);
					HADDR64_LO_SET_HTOL(acwi64->data_buf_haddr64[1],
						PHYSADDRLO(curpkt->buf_pa));
					HADDR64_HI_SET_HTOL(acwi64->data_buf_haddr64[1],
						PHYSADDRHI(curpkt->buf_pa));

					curpkt++;
					ASSERT(curpkt->ptr && (curpkt->pktid != BCM_PKTID_INVALID));
					acwi64->host_pktid[2] = htol32(curpkt->pktid);
					HADDR64_LO_SET_HTOL(acwi64->data_buf_haddr64[2],
						PHYSADDRLO(curpkt->buf_pa));
					HADDR64_HI_SET_HTOL(acwi64->data_buf_haddr64[2],
						PHYSADDRHI(curpkt->buf_pa));

					curpkt++;
					ASSERT(curpkt->ptr && (curpkt->pktid != BCM_PKTID_INVALID));
					acwi64->host_pktid[3] = htol32(curpkt->pktid);
					HADDR64_LO_SET_HTOL(acwi64->data_buf_haddr64[3],
						PHYSADDRLO(curpkt->buf_pa));
					HADDR64_HI_SET_HTOL(acwi64->data_buf_haddr64[3],
						PHYSADDRHI(curpkt->buf_pa));

					i += 4;
					curpkt++;
					break;
				}

				default: ASSERT(0); break;
			} /* switch item_type */

			rxp_wi = (uint8 *)rxp_wi + rxp_ring->item_size;

		}   /* for loop: i < pkt_count */

		ASSERT(i == pkt_count);

	}   /* Stage 3. Bulk post prepared packets using legacy/cwi/acwi formats */

	dhd_prot_ring_write_complete(dhd, rxp_ring, rxp_wi_start, avail_count);

	prot->inprogress_rxbufpost = FALSE;

	/* re-post rxbuffer when intermittent running out of BPM buffer  */
	prot->rxpost_fail = FALSE;

	return pkt_count;

error_free_pktpool:

	{    /* Stage Error: Restore ring's WR index without needing to flush */
		int i;
		dhd_rxp_pkt_t *curpkt;

		if (rxp_ring->wr == 0)
			rxp_ring->wr = rxp_ring->max_items - avail_count;
		else
			rxp_ring->wr -= avail_count;

		/* Release all packets */
		for (i = 0, curpkt = &rxp_pktpool[0]; i < pkt_count; i++, curpkt++)
		{
			if (curpkt->ptr == NULL)
				break;

			if (curpkt->pktid != BCM_PKTID_INVALID) {
				void *curpkt_ptr;
				DHD_GENERAL_LOCK(dhd, flags);
				curpkt_ptr = dhd_prot_packet_get(dhd, curpkt->pktid,
				                 PKTTYPE_DATA_RX, TRUE);
				DHD_GENERAL_UNLOCK(dhd, flags);
				ASSERT(curpkt_ptr == curpkt->ptr);
			}

			if (PHYSADDRISZERO(curpkt->buf_pa)) {
				uint32 pktlen = PKTLEN(dhd->osh, curpkt->ptr);
				DMA_UNMAP(dhd->osh, curpkt->buf_pa, pktlen, DMA_RX,
					0, DHD_DMAH_NULL);
			}

			PKTFREE(dhd->osh, curpkt->ptr, FALSE);
		}
	}

	prot->inprogress_rxbufpost = FALSE; /* End re-entrancy */

	/* re-post rxbuffer when intermittent running out of BPM buffer  */
	prot->rxpost_fail = TRUE;

	return -1;
} /* dhd_prot_rxbuf_post */

/** Post RX_BUF_BURST no of rx buffers to dongle */
#if defined(DHD_LB)
static int BCMFASTPATH
dhd_prot_rxbuf_post_lb(dhd_pub_t *dhd, bool use_rsv_pktid)
{
	void *p;
	uint16 count = RX_BUF_BURST;
	uint16 pktsz = DHD_RX_PKT_BUFSZ;
	uint8 *rxbuf_post_tmp;
	host_rxbuf_post_t *rxbuf_post;
	void *msg_start;
	dmaaddr_t pa;
	uint32 pktlen;
	uint8 i = 0;
	uint16 alloced = 0;
	unsigned long flags;
	uint32 pktid;
	dhd_prot_t *prot = dhd->prot;
	msgbuf_ring_t *ring = &prot->h2dring_rxp_subn;

	DHD_GENERAL_LOCK(dhd, flags);

	/* Claim space for exactly 'count' no of messages, for mitigation purpose */
	msg_start = (void *)
		dhd_prot_alloc_ring_space(dhd, ring, count, &alloced, TRUE);

	DHD_GENERAL_UNLOCK(dhd, flags);

	if (msg_start == NULL) {
		DHD_INFO(("%s:%d: Rxbufpost Msgbuf Not available\n", __FUNCTION__, __LINE__));
		return -1;
	}
	/* if msg_start !=  NULL, we should have alloced space for atleast 1 item */
	ASSERT(alloced > 0);

	rxbuf_post_tmp = (uint8*)msg_start;
#ifdef WL_MONITOR
	if (dhd_monitor_enabled(dhd, 0)) {
		pktsz += MAX_RADIOTAP_SIZE + DHD_RX_PKT_BUFSZ;
	}
#endif /* WL_MONITOR */

	/* loop through each allocated message in the rxbuf post msgbuf_ring */
	for (i = 0; i < alloced; i++) {
		rxbuf_post = (host_rxbuf_post_t *)rxbuf_post_tmp;
		/* Create a rx buffer */
#if defined(CMWIFI) && defined(CMWIFI_EROUTER) && !defined(CMWIFI_33940)
		if (wler_is_accelerated(0, OSL_PCIE_BUS(dhd->osh), false)) {
			if ((p = PKTGET_DATA(dhd->osh, pktsz, FALSE)) == NULL) {
				DHD_ERROR(("%s:%d: PKTGET for rxbuf failed\n",
					__FUNCTION__, __LINE__));
				dhd->rx_pktgetfail++;
				break;
			}
		} else {
#endif /* CMWIFI && CMWIFI_EROUTER && !CMWIFI_33940 */

		if ((p = PKTGET(dhd->osh, pktsz, FALSE)) == NULL) {
			DHD_ERROR(("%s:%d: PKTGET for rxbuf failed\n", __FUNCTION__, __LINE__));
			dhd->rx_pktgetfail++;
			break;
		}

#if defined(CMWIFI) && defined(CMWIFI_EROUTER)
		}
#endif /* CMWIFI && CMWIFI_EROUTER */

#ifdef BCM_ROUTER
		/* Reserve extra headroom for router builds */
		PKTPULL(dhd->osh, p, BCMEXTRAHDROOM);
#endif /* BCM_ROUTER */

		/* Configure data buffer to be 8-byte aligned */
		if (!ISALIGNED((uintptr)PKTDATA(dhd->osh, p), 8)) {
			uint32 headroom = ROUNDUP((uintptr)PKTDATA(dhd->osh, p), 8) -
				(uintptr)PKTDATA(dhd->osh, p);
			PKTPULL(dhd->osh, p, headroom);
		}

		pktlen = PKTLEN(dhd->osh, p);
		pa = DMA_MAP(dhd->osh, PKTDATA(dhd->osh, p), pktlen, DMA_RX, p, 0);

		if (PHYSADDRISZERO(pa)) {
			DMA_UNMAP(dhd->osh, pa, pktlen, DMA_RX, p, DHD_DMAH_NULL);
			PKTFREE(dhd->osh, p, FALSE);

			DHD_ERROR(("Invalid phyaddr 0\n"));
			ASSERT(0);
			break;
		}

		/* Common msg header */
		rxbuf_post->cmn_hdr.msg_type = MSG_TYPE_RXBUF_POST;
		rxbuf_post->cmn_hdr.if_id = 0;
		rxbuf_post->cmn_hdr.epoch = ring->seqnum % H2D_EPOCH_MODULO;
		ring->seqnum++;

#if defined(DHD_LB_RXC)
		if (use_rsv_pktid == TRUE) {
			bcm_workq_t *workq = &prot->rx_compl_cons;
			int elem_ix = bcm_ring_cons(WORKQ_RING(workq), DHD_LB_WORKQ_SZ);
			if (elem_ix == BCM_RING_EMPTY) {
				DHD_ERROR(("%s rx_compl_cons ring is empty\n", __FUNCTION__));
				pktid = BCM_PKTID_INVALID;
				goto alloc_pkt_id;
			} else {
				uint32 *elem = WORKQ_ELEMENT(uint32, workq, elem_ix);
				pktid = *elem;
			}

			/* Now populate the previous locker with valid information */
			if (pktid != BCM_PKTID_INVALID) {
				rxbuf_post->cmn_hdr.request_id = htol32(pktid);
				DHD_NATIVE_TO_PKTID_SAVE(dhd, prot->pktid_map_handle, p, pktid,
					pa, pktlen, DMA_RX, PKTTYPE_DATA_RX);
			}
		} else
#endif /* DHD_LB_RXC */
		{
#if defined(DHD_LB_RXC)
alloc_pkt_id:
#endif
#if defined(DHD_PCIE_PKTID)
		/* get the lock before calling DHD_NATIVE_TO_PKTID */
		DHD_GENERAL_LOCK(dhd, flags);
#endif
		pktid = DHD_NATIVE_TO_PKTID(dhd, prot->pktid_map_handle, p, pa,
			pktlen, DMA_RX, PKTTYPE_DATA_RX);

#if defined(DHD_PCIE_PKTID)
		/* free lock */
		DHD_GENERAL_UNLOCK(dhd, flags);

		if (pktid == BCM_PKTID_INVALID) {
			DMA_UNMAP(dhd->osh, pa, pktlen, DMA_RX, 0, DHD_DMAH_NULL);
			PKTFREE(dhd->osh, p, FALSE);
			DHD_ERROR(("%s:%d Pktid pool depleted.\n", __FUNCTION__, __LINE__));
			break;
		}
#endif /* DHD_PCIE_PKTID */
		}

		rxbuf_post->data_buf_len = htol16((uint16)pktlen);
		HADDR64_LO_SET_HTOL(rxbuf_post->data_buf_haddr64, PHYSADDRLO(pa));
		HADDR64_HI_SET_HTOL(rxbuf_post->data_buf_haddr64, PHYSADDRHI(pa));

		/* Check 8-byte alignment */
		ASSERT(ISALIGNED(PHYSADDRLO(pa), 8));

		rxbuf_post->metadata_buf_len = 0;
		HADDR64_LO_SET(rxbuf_post->metadata_buf_haddr64, 0U); // htol32(0) = 0
		HADDR64_HI_SET(rxbuf_post->metadata_buf_haddr64, 0U); // htol32(0) = 0

#if defined(BCM_PKTID_AUDIT_RING)
		DHD_PKTID_AUDIT(dhd, prot->pktid_map_handle, pktid, BCM_PKTID_DUPLICATE_ALLOC);
#endif /* BCM_PKTID_AUDIT_RING */

		rxbuf_post->cmn_hdr.request_id = htol32(pktid);

		/* Move rxbuf_post_tmp to next item */
		rxbuf_post_tmp = rxbuf_post_tmp + ring->item_size;
	}

	if (i < alloced) {
		if (ring->wr < (alloced - i)) {
			ring->wr = ring->max_items - (alloced - i);
		} else {
			ring->wr -= (alloced - i);
		}

		alloced = i;
	}

	/* Update ring's WR index and ring doorbell to dongle */
	if (alloced > 0) {
		dhd_prot_ring_write_complete(dhd, ring, msg_start, alloced);
	}

	return alloced;
} /* dhd_prot_rxbuf_post_lb */
#endif /* DHD_LB_RXC */

static int
dhd_prot_rxbufpost_ctrl(dhd_pub_t *dhd, bool event_buf)
{
	void *p;
	uint16 pktsz;
	ioctl_resp_evt_buf_post_msg_t *rxbuf_post;
	dmaaddr_t pa;
	uint32 pktlen;
	dhd_prot_t *prot = dhd->prot;
	uint16 alloced = 0;
	unsigned long flags = 0;
	dhd_dma_buf_t ioctl_resp_dma_buf;
	uint32 pktid;
	void *map_handle;
	msgbuf_ring_t *ring = &prot->h2dring_ctrl_subn;

	if (dhd->busstate == DHD_BUS_DOWN) {
		DHD_ERROR(("%s: bus is already down.\n", __FUNCTION__));
		return -1;
	}

	memset(&ioctl_resp_dma_buf, 0, sizeof(dhd_dma_buf_t));

	if (event_buf) {
		/* Allocate packet for event buffer post */
		pktsz = DHD_RX_EVENT_BUFSZ;
	} else {
		/* Allocate packet for ctrl/ioctl buffer post */
		pktsz = DHD_FLOWRING_IOCTL_BUFPOST_PKTSZ;
	}

	if ((p = PKTGET(dhd->osh, pktsz, FALSE)) == NULL) {
		DHD_ERROR(("%s:%d: PKTGET for ctrl rxbuf failed\n",
			__FUNCTION__, __LINE__));
		dhd->rx_pktgetfail++;
		return -1;
	}

	pktlen = PKTLEN(dhd->osh, p);
	pa = DMA_MAP(dhd->osh, PKTDATA(dhd->osh, p), pktlen, DMA_RX, p, 0);

	if (PHYSADDRISZERO(pa)) {
		DHD_ERROR(("Invalid phyaddr 0\n"));
		ASSERT(0);
		goto free_pkt_return;
	}

	DHD_GENERAL_LOCK(dhd, flags);

	rxbuf_post = (ioctl_resp_evt_buf_post_msg_t *)
		dhd_prot_alloc_ring_space(dhd, ring, 1, &alloced, FALSE);

	if (rxbuf_post == NULL) {
		DHD_GENERAL_UNLOCK(dhd, flags);
		DHD_ERROR(("%s:%d: Ctrl submit Msgbuf Not available to post buffer\n",
			__FUNCTION__, __LINE__));

		DMA_UNMAP(dhd->osh, pa, pktlen, DMA_RX, 0, DHD_DMAH_NULL);
		goto free_pkt_return;
	}

	/* CMN msg header */
	if (event_buf) {
		rxbuf_post->cmn_hdr.msg_type = MSG_TYPE_EVENT_BUF_POST;
	} else {
		rxbuf_post->cmn_hdr.msg_type = MSG_TYPE_IOCTLRESP_BUF_POST;
	}

	map_handle = prot->pktid_map_handle;
	pktid =	DHD_NATIVE_TO_PKTID(dhd, map_handle, p, pa, pktlen, DMA_RX,
			event_buf ? PKTTYPE_EVENT_RX : PKTTYPE_IOCTL_RX);
	if (pktid == BCM_PKTID_INVALID) {
		if (ring->wr == 0) {
			ring->wr = ring->max_items - 1;
		} else {
			ring->wr--;
		}
		DHD_GENERAL_UNLOCK(dhd, flags);
		DMA_UNMAP(dhd->osh, pa, pktlen, DMA_RX, 0, DHD_DMAH_NULL);
		goto free_pkt_return;
	}

#if defined(BCM_PKTID_AUDIT_RING)
	DHD_PKTID_AUDIT(dhd, map_handle, pktid, BCM_PKTID_DUPLICATE_ALLOC);
#endif /* BCM_PKTID_AUDIT_RING */

	rxbuf_post->cmn_hdr.request_id = htol32(pktid);
	rxbuf_post->cmn_hdr.if_id = 0;
	rxbuf_post->cmn_hdr.epoch = ring->seqnum % H2D_EPOCH_MODULO;
	ring->seqnum++;

#if defined(DHD_PCIE_PKTID)
	if (rxbuf_post->cmn_hdr.request_id == BCM_PKTID_INVALID) {
		if (ring->wr == 0) {
			ring->wr = ring->max_items - 1;
		} else {
			ring->wr--;
		}
		DHD_GENERAL_UNLOCK(dhd, flags);
		DMA_UNMAP(dhd->osh, pa, pktlen, DMA_RX, 0, DHD_DMAH_NULL);
		goto free_pkt_return;
	}
#endif /* DHD_PCIE_PKTID */

	rxbuf_post->cmn_hdr.flags = 0;
	rxbuf_post->host_buf_len = htol16((uint16)PKTLEN(dhd->osh, p));
	rxbuf_post->host_buf_addr.high_addr = htol32(PHYSADDRHI(pa));
	rxbuf_post->host_buf_addr.low_addr  = htol32(PHYSADDRLO(pa));

	/* update ring's WR index and ring doorbell to dongle */
	dhd_prot_ring_write_complete(dhd, ring, rxbuf_post, 1);
	DHD_GENERAL_UNLOCK(dhd, flags);

	return 1;

free_pkt_return:
	PKTFREE(dhd->osh, p, FALSE);

	return -1;
} /* dhd_prot_rxbufpost_ctrl */

static uint16
dhd_msgbuf_rxbuf_post_ctrlpath(dhd_pub_t *dhd, bool event_buf, uint32 max_to_post)
{
	uint32 i = 0;
	int32 ret_val;

	DHD_INFO(("max to post %d, event %d\n", max_to_post, event_buf));

	if (dhd->busstate == DHD_BUS_DOWN) {
		DHD_ERROR(("%s: bus is already down.\n", __FUNCTION__));
		return 0;
	}

	while (i < max_to_post) {
		ret_val  = dhd_prot_rxbufpost_ctrl(dhd, event_buf);
		if (ret_val < 0) {
			break;
		}
		i++;
	}

	DHD_CTL(("posted %d buffers to event_pool/ioctl_resp_pool %d\n", i, event_buf));
	return (uint16)i;
}

static void
dhd_msgbuf_rxbuf_post_ioctlresp_bufs(dhd_pub_t *dhd)
{
	dhd_prot_t *prot = dhd->prot;
	int max_to_post;

	DHD_INFO(("ioctl resp buf post\n"));

	if (prot == NULL) {
		/* Don't replenish the ioctlresp buffers if prot is freed or not inited. */
		DHD_ERROR(("%s: DHD prot is freed or not inited, state %d\n",
			__FUNCTION__, dhd->busstate));
		return;
	}

	max_to_post = prot->max_ioctlrespbufpost - prot->cur_ioctlresp_bufs_posted;
	if (max_to_post <= 0) {
		DHD_INFO(("%s: Cannot post more than max IOCTL resp buffers\n",
			__FUNCTION__));
		return;
	}
	prot->cur_ioctlresp_bufs_posted += dhd_msgbuf_rxbuf_post_ctrlpath(dhd,
		FALSE, max_to_post);
}

static void
dhd_msgbuf_rxbuf_post_event_bufs(dhd_pub_t *dhd)
{
	dhd_prot_t *prot = dhd->prot;
	int max_to_post;

	max_to_post = prot->max_eventbufpost - prot->cur_event_bufs_posted;
	if (max_to_post <= 0) {
		DHD_INFO(("%s: Cannot post more than max event buffers\n",
			__FUNCTION__));
		return;
	}
	prot->cur_event_bufs_posted += dhd_msgbuf_rxbuf_post_ctrlpath(dhd,
		TRUE, max_to_post);
}

/** called when DHD needs to check for 'receive complete' messages from the dongle */
bool BCMFASTPATH
dhd_prot_process_msgbuf_rxcpl(dhd_pub_t *dhd, uint bound)
{
	uint n = 0;
	uint32 i;
	bool more = TRUE;
	dhd_prot_t *prot = dhd->prot;
	msgbuf_ring_t *ring;

	/* Process all the messages - DTOH direction */
	FOREACH_RING_IN_D2HRING_RX_CPLN(prot, ring, i) {
		while (!dhd_is_device_removed(dhd)) {
			uint8 *msg_addr;
			uint32 msg_len;

			if (dhd->hang_was_sent) {
				more = FALSE;
				break;
			}

			/* Get the address of the next message to be read from ring */
			msg_addr = dhd_prot_get_read_addr(dhd, ring, &msg_len);
			if (msg_addr == NULL) {
				more = FALSE;
				break;
			}

			/* Prefetch data to populate the cache */
			OSL_PREFETCH(msg_addr);

			if (prot->rxcpln_fn(dhd, ring, msg_addr, msg_len) != BCME_OK) {
				DHD_ERROR(("%s: process %s msg addr %p len %d\n",
					__FUNCTION__, ring->name, msg_addr, msg_len));
			}

			/* Update read pointer */
			dhd_prot_upd_read_idx(dhd, ring);

			/* After batch processing, check RX bound */
			n += msg_len / ring->item_size;
			if (n >= bound) {
				break;
			}
		}
	}

#if defined(BCM_PKTFWD)
	dhd_pktfwd_flush_pktqueues(dhd);
#endif /* BCM_PKTFWD */

	return more;
}

/**
 * Hands transmit packets (with a caller provided flow_id) over to dongle territory (the flow ring)
 */
void
dhd_prot_update_txflowring(dhd_pub_t *dhd, uint16 flowid, void *msgring)
{
	msgbuf_ring_t *ring = (msgbuf_ring_t *)msgring;

	/* Update read pointer */
	if (DMA_INDX_ENAB(dhd->dma_d2h_ring_upd_support)) {
		unsigned long flags = 0;

		DHD_GENERAL_LOCK(dhd, flags);

		ring->rd = dhd_prot_dma_indx_get(dhd, H2D_DMA_INDX_RD_UPD, ring->id);

		DHD_GENERAL_UNLOCK(dhd, flags);
	}

	DHD_TRACE(("ringid %d flowid %d write %d read %d\n\n",
		ring->id, flowid, ring->wr, ring->rd));

	/* Need more logic here, but for now use it directly */
	dhd_bus_schedule_queue(dhd->bus, flowid, TRUE); /* from queue to flowring */
}

/** called when DHD needs to check for 'transmit complete' messages from the dongle */
bool BCMFASTPATH
dhd_prot_process_msgbuf_txcpl(dhd_pub_t *dhd, uint bound)
{
	uint n = 0;
	bool more = TRUE;
	dhd_prot_t *prot = dhd->prot;
	msgbuf_ring_t *ring = &prot->d2hring_tx_cpln;

	/* Process all the messages - DTOH direction */
	while (!dhd_is_device_removed(dhd)) {
		uint8 *msg_addr;
		uint32 msg_len;

		if (dhd->hang_was_sent) {
			more = FALSE;
			break;
		}

		/* Get the address of the next message to be read from ring */
		msg_addr = dhd_prot_get_read_addr(dhd, ring, &msg_len);
		if (msg_addr == NULL) {
			more = FALSE;
			break;
		}

		/* Prefetch data to populate the cache */
		OSL_PREFETCH(msg_addr);

		if (prot->txcpln_fn(dhd, ring, msg_addr, msg_len) != BCME_OK) {
			DHD_ERROR(("%s: process %s msg addr %p len %d\n",
				__FUNCTION__, ring->name, msg_addr, msg_len));
		}

		/* Write to dngl rd ptr */
		dhd_prot_upd_read_idx(dhd, ring);

		/* After batch processing, check bound */
		n += msg_len / ring->item_size;
		if (n >= bound) {
			break;
		}
	}

	return more;
}

#ifdef BCM_PCAP
/* refill the PCAP post ring when DHD_H2D_PCAP_POST_THRESHOLD is exceeded.
 * decrement the posted count.
 */
static void
dhd_prot_pcap_refill(dhd_pub_t *dhd)
{
	dhd_prot_t *prot = dhd->prot;
	DHD_TRACE(("%s: cpl %d (posted %d max %d)\n", __FUNCTION__, prot->pcap_post.cpl_count,
		prot->pcap_post.count, prot->pcap_post.max));
	if (prot->pcap_post.count >= prot->pcap_post.cpl_count) {
		prot->pcap_post.count -= prot->pcap_post.cpl_count;
		prot->pcap_post.cpl_count = 0;
	} else {
		DHD_ERROR(("%s: %u > %u PCAP CPL's received\n", __FUNCTION__,
			prot->pcap_post.cpl_count, prot->pcap_post.count));
		prot->pcap_post.count = 0;
	}
	if (prot->pcap_post.count <= (prot->pcap_post.max - DHD_H2D_PCAP_POST_THRESHOLD)) {
		dhd_msgbuf_pcap_post(dhd);
	}

}

/** called when DHD needs to process PCAP completion messages
 */
int BCMFASTPATH
dhd_prot_process_pcap_completion(dhd_pub_t *dhd)
{
	dhd_prot_t *prot = dhd->prot;
	msgbuf_ring_t *ring = prot->d2h_pcap_cpln;

	if (!ring || !ring->inited) {
		return 0;
	}
	/* Process all the messages - DTOH direction */
	while (!dhd_is_device_removed(dhd)) {
		uint8 *msg_addr;
		uint32 msg_len;

		if (dhd->hang_was_sent) {
			break;
		}

		/* Get the address of the next message to be read from ring */
		msg_addr = dhd_prot_get_read_addr(dhd, ring, &msg_len);
		if (msg_addr == NULL) {
			break;
		}

		/* Prefetch data to populate the cache */
		OSL_PREFETCH(msg_addr);
		if (dhd_prot_process_msgtype(dhd, ring, msg_addr, msg_len) != BCME_OK) {
			DHD_ERROR(("%s: process %s msg addr %p len %d\n",
				__FUNCTION__, ring->name, msg_addr, msg_len));
		}

		dhd_prot_pcap_refill(dhd);
		/* Write to dngl rd ptr */
		dhd_prot_upd_read_idx(dhd, ring);
	}

	return 0;
}
#endif /* BCM_PCAP */

/** called when DHD needs to check for 'ioctl complete' messages from the dongle */
int BCMFASTPATH
dhd_prot_process_ctrlbuf(dhd_pub_t *dhd)
{
	dhd_prot_t *prot = dhd->prot;
	msgbuf_ring_t *ring = &prot->d2hring_ctrl_cpln;

	/* Process all the messages - DTOH direction */
	while (!dhd_is_device_removed(dhd)) {
		uint8 *msg_addr;
		uint32 msg_len;

		if (dhd->hang_was_sent) {
			break;
		}

		/* Get the address of the next message to be read from ring */
		msg_addr = dhd_prot_get_read_addr(dhd, ring, &msg_len);
		if (msg_addr == NULL) {
			break;
		}

		/* Prefetch data to populate the cache */
		OSL_PREFETCH(msg_addr);
		if (dhd_prot_process_msgtype(dhd, ring, msg_addr, msg_len) != BCME_OK) {
			DHD_ERROR(("%s: process %s msg addr %p len %d\n",
				__FUNCTION__, ring->name, msg_addr, msg_len));
		}

		/* Write to dngl rd ptr */
		dhd_prot_upd_read_idx(dhd, ring);
	}

	return 0;
}

/**
 * Consume messages out of the D2H ring. Ensure that the message's DMA to host
 * memory has completed, before invoking the message handler via a table lookup
 * of the cmn_msg_hdr::msg_type.
 */
static int BCMFASTPATH
dhd_prot_process_msgtype(dhd_pub_t *dhd, msgbuf_ring_t *ring, uint8 *buf, uint32 len)
{
	int buf_len = len;
	uint16 item_len;
	uint8 msg_type;
	cmn_msg_hdr_t *msg = NULL;
	int ret = BCME_OK;

	ASSERT(ring);
	item_len = ring->item_size;
	if (item_len == 0) {
		DHD_ERROR(("%s: ringidx %d item_len %d buf_len %d\n",
			__FUNCTION__, ring->id, item_len, buf_len));
		return BCME_ERROR;
	}

	while (buf_len > 0) {
		if (dhd->hang_was_sent) {
			ret = BCME_ERROR;
			goto done;
		}

		msg = (cmn_msg_hdr_t *)buf;

#if defined(PCIE_D2H_SYNC)
		/* Wait until DMA completes, then fetch msg_type */
		msg_type = dhd->prot->d2h_sync_cb(dhd, ring, msg, item_len);
#else
		msg_type = msg->msg_type;
#endif /* !PCIE_D2H_SYNC */

		/* Prefetch data to populate the cache */
		OSL_PREFETCH(buf + item_len);

		DHD_INFO(("msg_type %d item_len %d buf_len %d\n",
			msg_type, item_len, buf_len));

		if (msg_type == MSG_TYPE_LOOPBACK) {
			bcm_print_bytes("LPBK RESP: ", (uint8 *)msg, item_len);
			DHD_ERROR((" MSG_TYPE_LOOPBACK, len %d\n", item_len));
		}

		ASSERT(msg_type < DHD_PROT_FUNCS);
		if (msg_type >= DHD_PROT_FUNCS) {
			DHD_ERROR(("%s: msg_type %d item_len %d buf_len %d\n",
				__FUNCTION__, msg_type, item_len, buf_len));
			ret = BCME_ERROR;
			goto done;
		}

		ASSERT(table_lookup[msg_type]);
		if (table_lookup[msg_type]) {
			table_lookup[msg_type](dhd, buf);
		}

		if (buf_len < item_len) {
			ret = BCME_ERROR;
			goto done;
		}
		buf_len = buf_len - item_len;
		buf = buf + item_len;
	}

done:

#if defined(DHD_RX_CHAINING) || (defined(BCM_AWL) && defined(DHD_AWL_RX))
	dhd_rxchain_commit(dhd);
#endif /* DHD_RX_CHAINING || (BCM_AWL && DHD_AWL_RX) */

#if defined(DHD_LB)
	dhd_lb_dispatch(dhd, ring->id);
#endif

#if defined(BCM_PKTFWD)
	dhd_pktfwd_flush_pktqueues(dhd);
#endif /* BCM_PKTFWD */

	return ret;
} /* dhd_prot_process_msgtype */

static void
dhd_prot_noop(dhd_pub_t *dhd, void *msg)
{
}

/** called on MSG_TYPE_RING_STATUS message received from dongle */
static void
dhd_prot_ringstatus_process(dhd_pub_t *dhd, void *msg)
{
	pcie_ring_status_t *ring_status = (pcie_ring_status_t *)msg;
	DHD_ERROR(("ring status: request_id %d, status 0x%04x, flow ring %d, write_idx %d\n",
		ring_status->cmn_hdr.request_id, ring_status->compl_hdr.status,
		ring_status->compl_hdr.flow_ring_id, ring_status->write_idx));

	/* How do we track this to pair it with ??? */
}

/** called on MSG_TYPE_GEN_STATUS ('general status') message received from dongle */
static void
dhd_prot_genstatus_process(dhd_pub_t *dhd, void *msg)
{
	pcie_gen_status_t *gen_status = (pcie_gen_status_t *)msg;

	DHD_ERROR(("ERROR: gen status: request_id %d, STATUS 0x%04x, flow ring %d\n",
		gen_status->cmn_hdr.request_id, gen_status->compl_hdr.status,
		gen_status->compl_hdr.flow_ring_id));

	/* How do we track this to pair it with ??? */
	if (gen_status->cmn_hdr.msg_type == MSG_TYPE_GEN_STATUS) {

		switch (ltoh16(gen_status->compl_hdr.status)) {
			case BCMPCIE_NO_EVENT_BUF:
				dhd_msgbuf_rxbuf_post_event_bufs(dhd);
				break;

			case BCMPCIE_NO_IOCTLRESP_BUF:
				dhd_msgbuf_rxbuf_post_ioctlresp_bufs(dhd);
				break;

			default:
				break;
		}

	}
}

/**
 * Called on MSG_TYPE_IOCTLPTR_REQ_ACK ('ioctl ack') message received from dongle, meaning that the
 * dongle received the ioctl message in dongle memory.
 */
static void
dhd_prot_ioctack_process(dhd_pub_t *dhd, void *msg)
{
	uint32 pktid;
	ioctl_req_ack_msg_t *ioct_ack = (ioctl_req_ack_msg_t *)msg;
	unsigned long flags = 0;
	dhd_prot_t *prot = dhd->prot;

	pktid = ltoh32(ioct_ack->cmn_hdr.request_id);

#if defined(BCM_PKTID_AUDIT_RING)
	/* Skip DHD_IOCTL_REQ_PKTID = 0xFFFE */
	if (pktid != DHD_IOCTL_REQ_PKTID) {
		DHD_PKTID_AUDIT(dhd, prot->pktid_map_handle, pktid,
			BCM_PKTID_TEST_IS_ALLOC);
	}
#endif /* BCM_PKTID_AUDIT_RING */

	DHD_GENERAL_LOCK(dhd, flags);
	if ((prot->ioctl_state & MSGBUF_IOCTL_ACK_PENDING) &&
		(prot->ioctl_state & MSGBUF_IOCTL_RESP_PENDING)) {
		prot->ioctl_state &= ~MSGBUF_IOCTL_ACK_PENDING;
	} else {
		DHD_ERROR(("%s: received ioctl ACK with state %02x\n",
			__FUNCTION__, prot->ioctl_state));
	}
	DHD_GENERAL_UNLOCK(dhd, flags);

	DHD_CTL(("ioctl req ack: request_id %d, status 0x%04x, flow ring %d\n",
		ioct_ack->cmn_hdr.request_id, ioct_ack->compl_hdr.status,
		ioct_ack->compl_hdr.flow_ring_id));
	if (ioct_ack->compl_hdr.status != 0)  {
		DHD_ERROR(("got an error status for the ioctl request...need to handle that\n"));
	}
}

/** called on MSG_TYPE_IOCTL_CMPLT message received from dongle */
static void
dhd_prot_ioctcmplt_process(dhd_pub_t *dhd, void *msg)
{
	dhd_prot_t *prot = dhd->prot;
	uint32 pkt_id, xt_id;
	ioctl_comp_resp_msg_t *ioct_resp = (ioctl_comp_resp_msg_t *)msg;
	uint8 state;
	void *pkt;
	unsigned long flags = 0;
	dhd_dma_buf_t ioctl_resp_dma_buf;

	memset(&ioctl_resp_dma_buf, 0, sizeof(dhd_dma_buf_t));

	pkt_id = ltoh32(ioct_resp->cmn_hdr.request_id);

#if defined(BCM_PKTID_AUDIT_RING)
	DHD_PKTID_AUDIT(dhd, prot->pktid_map_handle, pkt_id, BCM_PKTID_DUPLICATE_FREE);
#endif /* BCM_PKTID_AUDIT_RING */

	DHD_GENERAL_LOCK(dhd, flags);
	pkt = dhd_prot_packet_get(dhd, pkt_id, PKTTYPE_IOCTL_RX, TRUE);
	if (!pkt) {
		prot->ioctl_state = 0;
		DHD_GENERAL_UNLOCK(dhd, flags);
		DHD_ERROR(("%s: received ioctl response with NULL pkt\n", __FUNCTION__));
		return;
	}
	if ((prot->ioctl_state & MSGBUF_IOCTL_ACK_PENDING) ||
		!(prot->ioctl_state & MSGBUF_IOCTL_RESP_PENDING)) {
		/* reset ioctl state */
		state = prot->ioctl_state;
		prot->ioctl_state = 0;
		DHD_GENERAL_UNLOCK(dhd, flags);
		DHD_ERROR(("%s: received ioctl response with state %02x\n",
			__FUNCTION__, state));
		goto exit;
	}
	DHD_GENERAL_UNLOCK(dhd, flags);

	xt_id = ltoh16(ioct_resp->trans_id);
	if (xt_id != prot->ioctl_trans_id) {
		uint16 delta_xtid;

		DHD_ERROR(("%s: cmd 0x%x pkt_id 0x%x xt_id %d trans_id %d "
			"status 0x%x resp_len %d\n",
			__FUNCTION__, ltoh32(ioct_resp->cmd), pkt_id, xt_id, prot->ioctl_trans_id,
			ltoh16(ioct_resp->compl_hdr.status), ltoh16(ioct_resp->resp_len)));
		if (xt_id < prot->ioctl_trans_id)
			delta_xtid = prot->ioctl_trans_id - xt_id;
		else
			delta_xtid = 0xffff - xt_id + 1 + prot->ioctl_trans_id;
		ASSERT(delta_xtid <= dhd->rxcnt_timeout);
		goto exit;
	}
	prot->ioctl_resp_len = ltoh16(ioct_resp->resp_len);
	prot->ioctl_status = ltoh16(ioct_resp->compl_hdr.status);

	DHD_CTL(("%s: cmd 0x%x pkt_id 0x%x xt_id %d trans_id %d status 0x%x resp_len %d\n",
		__FUNCTION__, ltoh32(ioct_resp->cmd), pkt_id, xt_id, prot->ioctl_trans_id,
		prot->ioctl_status, prot->ioctl_resp_len));

	/* Limit the ioctl_resp_len to the actual allocated size of
	 * the destination DMA buffer before bcopy
	 */
	if (prot->ioctl_resp_len > prot->ioctl_resp_dma_buf.len) {
		DHD_ERROR(("%s: resp_len %d exceeds ioctl_resp_dma_buf len %d, clamping\n",
			__FUNCTION__, prot->ioctl_resp_len, (int)prot->ioctl_resp_dma_buf.len));
		prot->ioctl_resp_len = (uint16)prot->ioctl_resp_dma_buf.len;
	}

	if (prot->ioctl_resp_len > 0) {
		bcopy(PKTDATA(dhd->osh, pkt),
		      prot->ioctl_resp_dma_buf.va, prot->ioctl_resp_len);
	}
	prot->ioctl_received = 1;

	/* wake up any dhd_os_ioctl_resp_wait() */
	dhd_os_ioctl_resp_wake(dhd);

exit:
	PKTFREE(dhd->osh, pkt, FALSE);
}

bool /* Returns TRUE if waiting for IOCTL response */
dhd_prot_ioctl_in_progress(dhd_pub_t * dhd)
{
	dhd_prot_t *prot = dhd->prot;
	return (prot->ioctl_state != 0);
}

/**
 * Consumer handler for TxCompletion Ring.
 * Does not have support for D2H DMA Sync nor Load-balancing support.
 * dhd_prot_process_msgbuf_txcpl() will invoke the txcpln_fn hook. All messages
 * in the TxCpln ring will be processed here, given the address of the first
 * message and the total length of all messages.
 */
#define PCAP_MON_SCALE 6 /* Should be enough to get to at least 12K for max mpdu size */

static int BCMFASTPATH
dhd_prot_process_txcpln(dhd_pub_t *dhd, msgbuf_ring_t *ring,
	uint8 *buf, uint32 buf_len)
{
	dhd_prot_t *prot;
	unsigned long flags = 0;
	uint32 pktid, pkts_to_free_count;
	uint16 item_size;
	void *pkt, *pkts_to_free_llist;

	const uint8 * buf_end = buf + buf_len;
#ifdef BCM_PCAP
	uint8 pcap = PCAP_TXCPL_NONE;
	uint16 pcap_pktdata_lsb16 = 0;
#endif
	bool bq_drain = FALSE;
	/* Stage 0. Preparation stage */
	// OSL_PREFETCH(buf) would be invoked in caller

	pkts_to_free_count = 0U;
	pkts_to_free_llist = NULL;
	item_size = ring->item_size >> ring->item_misc;

	prot = dhd->prot;

	DHD_GENERAL_LOCK(dhd, flags);

	while (buf < buf_end) /* Process all TxCompletion workitems */
	{
		bq_drain = FALSE;

		/* Stage 1. Fetch and audit the pktid from current workitem */
		switch (ring->item_type) {
			case MSGBUF_WI_WI64: {
				host_txbuf_cmpl_t *wi = (host_txbuf_cmpl_t *) buf;
				pktid = ltoh32(wi->cmn_hdr.request_id);
				break;
			}
			case MSGBUF_WI_CWI: {
				hwa_txcple_cwi_t *cwi = (hwa_txcple_cwi_t *) buf;
				pktid = ltoh32(cwi->host_pktid);
#ifdef BCM_PCAP
				pcap = cwi->pcap;
#endif /* BCM_PCAP */
				if (cwi->bq_drain) {
					bq_drain = TRUE;
				}
				break;
			}
			case MSGBUF_WI_ACWI: {
				hwa_txcple_cwi_t *cwi = (hwa_txcple_cwi_t *) buf;
				pktid = ltoh32(cwi->host_pktid);
#ifdef BCM_PCAP
				pcap = cwi->pcap;
#endif /* BCM_PCAP */
				if (cwi->bq_drain) {
					bq_drain = TRUE;
				}
				if (pktid == HWA_HOST_PKTID_NULL) {
					/* Shift to next aggregate workitem */
					buf = ALIGN_ADDR(buf, ring->item_size);
					OSL_PREFETCH(buf);
					continue;
				}
				break;
			}
			case MSGBUF_WI_EWI: {
				hwa_txcple_ewi_t *ewi = (hwa_txcple_ewi_t *) buf;
				pktid = ltoh32(ewi->host_pktid);
#ifdef BCM_PCAP
				pcap = ewi->pcap;
				pcap_pktdata_lsb16 = ltoh16(ewi->pktdata_lsb16);
#endif /* BCM_PCAP */
				if (ewi->bq_drain) {
					bq_drain = TRUE;
				}
				break;
			}
			case MSGBUF_WI_AEWI: {
				hwa_txcple_ewi_t *ewi = (hwa_txcple_ewi_t *) buf;
				pktid = ltoh32(ewi->host_pktid);
#ifdef BCM_PCAP
				pcap = ewi->pcap;
				pcap_pktdata_lsb16 = ltoh16(ewi->pktdata_lsb16);
#endif /* BCM_PCAP */
				if (ewi->bq_drain) {
					bq_drain = TRUE;
				}
				if (pktid == HWA_HOST_PKTID_NULL) {
					/* Shift to next aggregate workitem */
					buf = ALIGN_ADDR(buf, ring->item_size);
					OSL_PREFETCH(buf);
					continue;
				}
				break;
			}
			default:
				pktid = 0U;
				ASSERT(0);
		} /* switch item_type */

		DHD_INFO(("%s pktid 0x%08x\n", __FUNCTION__, pktid));
		ASSERT(pktid != 0);

		/* Prepare to process next work item */
		buf += item_size;

		/* speculatively prefetch next message (without checking for buf_end) */
		OSL_PREFETCH(buf);

		if (bq_drain) {
			/* No action taken for the bq_drain bit.
			 * SW DHD datapath would automatically drain all pending backup queues
			 * on any interrupt to DHD. No need for a specific flow ring indication.
			 */
			DHD_INFO(("%s ; dummy txcpl / backup_queue drain pktid 0x%08x\n",
				__FUNCTION__, pktid));
			prot->dummy_txcpl++;
			continue;
		}

#if defined(BCM_PKTID_AUDIT_RING)
		DHD_PKTID_AUDIT(dhd, prot->pktid_map_handle, pktid, BCM_PKTID_DUPLICATE_FREE);
#endif /* BCM_PKTID_AUDIT_RING */

		{   /* Stage 2. Handle the TxCompletion for current pktid */
			dmaaddr_t pa;
			uint32 len;

			if (pktid == 0xdeadbeaf) {
				DHD_ERROR(("%s pktid 0x%08x\n", __FUNCTION__, pktid));
				pkt = NULL;
			} else {
				pkt = DHD_PKTID_TO_NATIVE(dhd, prot->pktid_map_handle, pktid,
					pa, len, PKTTYPE_DATA_TX);
			}

			if (pkt) {
				OSL_PREFETCH(pkt);
#ifdef BCM_WFD
				if (!DHD_PKT_GET_WFD_BUF(pkt))
#endif
				{
					DMA_UNMAP(dhd->osh, pa, (uint)len, DMA_RX,
						0, DHD_DMAH_NULL);
				}

#if defined(BCMPCIE) && defined(LINUX)
				dhd_txcomplete(dhd, pkt, true); /* pass up to upper OS layer */
#endif
#ifdef BCM_PCAP
				dhd_prot_process_pcap_txcpln(dhd, pcap, pkt, 0,
					pcap_pktdata_lsb16);
#endif /* BCM_PCAP */
				/* When mirroring the packet, FKB's can be conveniently
				 * translated to SKB's reusing the data buffer. This translation
				 * results in original FKB being repurposed, so it is not
				 * freed here and in fact the FKB can no longer be used.
				 */
				/* Link this packet for freeing */
				pkts_to_free_count++;
				PKTSETLINK(pkt, pkts_to_free_llist);
				pkts_to_free_llist = pkt;

			} else { /* BAD: pkt == NULL */
				DHD_ERROR(("%s pktid<%u> mapped to NULL pkt\n",
				           __FUNCTION__, pktid));
			}
		}

	} /* while more TxCompletions to process */

	OSL_PREFETCH(pkts_to_free_llist);

	/* Stage 3. Perform protocol layer accounting */
	if (prot->active_tx_count >= pkts_to_free_count) {
		prot->active_tx_count -= pkts_to_free_count;
	} else {
		DHD_ERROR(("%s: %u extra TxCompletions received\n",
			__FUNCTION__, pkts_to_free_count - prot->active_tx_count));
		prot->active_tx_count = 0;
	}

	/* Decrement global system buffers in use */
	DHD_CUMM_SYSBUF_CTR_DECR(dhd, pkts_to_free_count);

	DHD_GENERAL_UNLOCK(dhd, flags);

	/* Stage 4. Free all accumulated packets */

	pkt = pkts_to_free_llist;

#ifdef BCM_BLOG
	DHD_UNLOCK(dhd);
#endif

	while (pkt != NULL)
	{
		pkts_to_free_llist = PKTLINK(pkt);
		OSL_PREFETCH(pkts_to_free_llist);

		PKTSETLINK(pkt, NULL); /* redundant */
		PKTFREE(dhd->osh, pkt, TRUE);

		pkt = pkts_to_free_llist;
#ifdef BCMDBG
		pkts_to_free_count--;
#endif
	}

#ifdef BCM_BLOG
	DHD_LOCK(dhd);
#endif

#ifdef BCMDBG
	ASSERT(pkts_to_free_count == 0U);
#endif

	return BCME_OK;
} /* dhd_prot_process_txcpln */

/** called on MSG_TYPE_TX_STATUS message received from dongle */
static void BCMFASTPATH
dhd_prot_txstatus_process(dhd_pub_t *dhd, void *msg)
{
	dhd_prot_t *prot = dhd->prot;
	host_txbuf_cmpl_t * txstatus;
	unsigned long flags = 0;
	uint32 pktid;
	void *pkt = NULL;
	dmaaddr_t pa;
	uint32 len;

	/* locks required to protect circular buffer accesses */
	DHD_GENERAL_LOCK(dhd, flags);

	txstatus = (host_txbuf_cmpl_t *)msg;
	pktid = ltoh32(txstatus->cmn_hdr.request_id);

#if defined(BCM_PKTID_AUDIT_RING)
	DHD_PKTID_AUDIT(dhd, prot->pktid_map_handle, pktid, BCM_PKTID_DUPLICATE_FREE);
#endif /* BCM_PKTID_AUDIT_RING */

	DHD_INFO(("txstatus for pktid 0x%04x\n", pktid));
	if (prot->active_tx_count) {
		prot->active_tx_count--;
	} else {
		DHD_ERROR(("Extra packets are freed\n"));
	}
	/* Decrement global system buffers in use */
	DHD_CUMM_SYSBUF_CTR_DECR(dhd, 1);

	ASSERT(pktid != 0);

#if defined(DHD_LB_TXC)
	{
		int elem_ix;
		void **elem;
		bcm_workq_t *workq;

		pkt = DHD_PKTID_TO_NATIVE(dhd, prot->pktid_map_handle,
			pktid, pa, len, PKTTYPE_DATA_TX);

		workq = &prot->tx_compl_prod;
		/*
		 * Produce the packet into the tx_compl workq for the tx compl tasklet
		 * to consume.
		 */
		OSL_PREFETCH(PKTTAG(pkt));

		/* fetch next available slot in workq */
		elem_ix = bcm_ring_prod(WORKQ_RING(workq), DHD_LB_WORKQ_SZ);

		DHD_PKTTAG_SET_PA((dhd_pkttag_fr_t *)PKTTAG(pkt), pa);
		DHD_PKTTAG_SET_PA_LEN((dhd_pkttag_fr_t *)PKTTAG(pkt), len);

		if (elem_ix == BCM_RING_FULL) {
			DHD_ERROR(("tx_compl_prod BCM_RING_FULL\n"));
			goto workq_ring_full;
		}

		elem = WORKQ_ELEMENT(void *, &prot->tx_compl_prod, elem_ix);
		*elem = pkt;

		smp_wmb();

		/* Sync WR index to consumer if the SYNC threshold has been reached */
		if (++prot->tx_compl_prod_sync >= DHD_LB_WORKQ_SYNC) {
			bcm_workq_prod_sync(workq);
			prot->tx_compl_prod_sync = 0;
		}

		DHD_INFO(("%s: tx_compl_prod pkt<%p> sync<%d>\n",
		__FUNCTION__, pkt, prot->tx_compl_prod_sync));

		DHD_GENERAL_UNLOCK(dhd, flags);
		return;
	   }

workq_ring_full:

#endif /* !DHD_LB_TXC */

	/*
	 * We can come here if no DHD_LB_TXC is enabled and in case where DHD_LB_TXC is
	 * defined but the tx_compl queue is full.
	 */
	if (pkt == NULL) {
		pkt = DHD_PKTID_TO_NATIVE(dhd, prot->pktid_map_handle,
			pktid, pa, len, PKTTYPE_DATA_TX);
	}

	if (pkt) {
#ifdef BCM_WFD
		if (!DHD_PKT_GET_WFD_BUF(pkt))
#endif
		{
			DMA_UNMAP(dhd->osh, pa, (uint) len, DMA_RX, 0, DHD_DMAH_NULL);
		}
#if defined(BCMPCIE) && defined(LINUX)
		dhd_txcomplete(dhd, pkt, true);
#endif /* defined(BCMPCIE) && (defined(LINUX) */

#ifdef BCM_BLOG
		DHD_UNLOCK(dhd);
#endif
		DHD_GENERAL_UNLOCK(dhd, flags);
		PKTFREE(dhd->osh, pkt, TRUE);
		DHD_GENERAL_LOCK(dhd, flags);
		DHD_FLOWRING_TXSTATUS_CNT_UPDATE(dhd->bus, txstatus->compl_hdr.flow_ring_id,
		txstatus->tx_status);
#ifdef BCM_BLOG
		DHD_LOCK(dhd);
#endif
	}

	DHD_GENERAL_UNLOCK(dhd, flags);
} /* dhd_prot_txstatus_process */

/** called on MSG_TYPE_WL_EVENT message received from dongle */
static void
dhd_prot_event_process(dhd_pub_t *dhd, void *msg)
{
	wlevent_req_msg_t *evnt;
	uint32 bufid;
	uint16 buflen;
	int ifidx = 0;
	void* pkt;
	unsigned long flags = 0;
	dhd_prot_t *prot = dhd->prot;

	/* Event complete header */
	evnt = (wlevent_req_msg_t *)msg;
	bufid = ltoh32(evnt->cmn_hdr.request_id);

#if defined(BCM_PKTID_AUDIT_RING)
	DHD_PKTID_AUDIT(dhd, prot->pktid_map_handle, bufid, BCM_PKTID_DUPLICATE_FREE);
#endif /* BCM_PKTID_AUDIT_RING */

	buflen = ltoh16(evnt->event_data_len);

	ifidx = BCMMSGBUF_API_IFIDX(&evnt->cmn_hdr);

	/* Post another rxbuf to the device */
	if (prot->cur_event_bufs_posted) {
		prot->cur_event_bufs_posted--;
	}
	dhd_msgbuf_rxbuf_post_event_bufs(dhd);

	/* locks required to protect pktid_map */
	DHD_GENERAL_LOCK(dhd, flags);
	pkt = dhd_prot_packet_get(dhd, bufid, PKTTYPE_EVENT_RX, TRUE);
	DHD_GENERAL_UNLOCK(dhd, flags);

	if (!pkt) {
		return;
	}
	/* Limit event_data_len to allocated size of event RX buffer */
	if (buflen > DHD_RX_EVENT_BUFSZ) {
		DHD_ERROR(("%s: %s: event size too big<%u>\n",
			dhd_ifname(dhd, ifidx), __FUNCTION__, buflen));
		buflen = DHD_RX_EVENT_BUFSZ;
	}

#if !defined(BCM_ROUTER)
	/* DMA RX offset updated through shared area */
	if (prot->dma_rxoffset) {
		PKTPULL(dhd->osh, pkt, prot->dma_rxoffset);
	}
#endif /* !BCM_ROUTER */

	PKTSETLEN(dhd->osh, pkt, buflen);

	dhd_bus_rx_frame(dhd->bus, pkt, ifidx, 1);
}

/* Simple index Macros */
#define PCAP_LIST_EMPTY(_wr, _rd, _mask)	((_wr) == (_rd))
#define PCAP_LIST_FULL(_wr, _rd, _mask)		((((_wr) + 1) & _mask) == _rd)
#define PCAP_LIST_INC(_idx, _mask)		do {(_idx) = ((_idx) + 1) & _mask; } while (0)

#ifdef BCM_PCAP
#define PCAP_MAX_MSDU_DATA ETHER_MAX_LEN
#define PCAP_MAX_MSDU ALIGN(PCAP_MAX_MSDU_DATA + SNAP_HDR_LEN + 3, 4)
#define PCAP_MPDU_2K	2048
#define PCAP_MPDU_CRC	4

static void *
dhd_prot_pcap_get_rxcpy_frm(dhd_pub_t *dhd, int sdu_cnt, int *mpdu_len, int allow_sz)
{
	uint32 frame_alloc_len;
	uint32 headroom;
	int mpdu_buf_len;
	void *curpkt = NULL;

	/* Mac header also include PLCP bytes */
	headroom = MAX_MACHDR_LEN + D11RXHDR_LEN + PHYRXSTS_LEN;

	/* If PCAP first msdu filter is enabled, allocate the smallest MPDU size */
	if (DHD_PCAP_RX_FSTMSDU(dhd)) {
		mpdu_buf_len = PCAP_MPDU_2K;
	} else {
		if (allow_sz > 0) {
			/* MPDU buffer size, pad buffer to 4-byte alignment */
			mpdu_buf_len = MAX(PCAP_MPDU_2K,
					(ALIGN(((uint16)allow_sz + 3), 4) + PCAP_MPDU_CRC));
		} else {
			mpdu_buf_len = MAX(PCAP_MPDU_2K, (PCAP_MAX_MSDU * sdu_cnt + PCAP_MPDU_CRC));
		}
	}
	frame_alloc_len = MAX_MACHDR_LEN + D11RXHDR_LEN + PHYRXSTS_LEN + mpdu_buf_len;
	if (allow_sz > 0) {
		*mpdu_len = allow_sz;
	} else {
		*mpdu_len = mpdu_buf_len;
	}

	curpkt = PKTGET(dhd->osh, frame_alloc_len, FALSE);
	if (curpkt == NULL) {
		DHD_PKT_PCAP(("%s: PKTGET failed, req_sz %d\n", __FUNCTION__, frame_alloc_len));
		dhd->pcap.rxstats.rxpkt_drop_alloc++;
		return NULL;
	}
	DHD_PKT_PCAP(("dhd%d: %s: sdu_cnt %d alloced %u allow_sz %d mpdu_len %d\n",
		dhd->unit, __FUNCTION__, sdu_cnt, frame_alloc_len, allow_sz, *mpdu_len));

	dhd->pcap.rxstats.rxpkt_alloc++;
	PKTPULL(dhd->osh, curpkt, headroom);
	return curpkt;
}

static bool
dhd_isEAPOL(dhd_pub_t *dhd, void *fp)
{
	uint16 eth_type;
	uint8 *fpbody = (uint8 *)fp;

	if (!bcmp(llc_snap_hdr, fpbody, SNAP_HDR_LEN))
	{
		eth_type = ((fpbody[SNAP_HDR_LEN] << 8) | fpbody[SNAP_HDR_LEN + 1]);
		if (eth_type == ETHER_TYPE_802_1X) {
			return TRUE;
		}
	}
	return FALSE;
}

static bool
dhd_prot_pcap_rx_filter(dhd_pub_t *dhd, void *pkt)
{
	uint32 pcap_cfg = dhd->pcap.pcap_config;
	uint64 pcap_fltr = dhd->pcap.pcap_filter;
	uint64 bmap;

	/* pkt:[ rxhdr ][ phy rxs ][ pad ][ plcp ][ mac header ... ] */
	struct dot11_header *h;
	uint16 hwrxoff;
	d11rxhdr_t *rxhdr;
	uint16 type;
	uint16 subtype;
	uint8 *fpbody;
	uint16 rx_dec_atmpt;

	rxhdr = (d11rxhdr_t *)PKTDATA(dhd->osh, pkt);
	hwrxoff = sizeof(d11rxhdr_t) + D11PHYRXSTS_LEN +
			RXHDR_GET_PAD_LEN(rxhdr) + D11_RXPLCP_LEN_GE128;
	h = (struct dot11_header *)(((uint8 *)rxhdr) + hwrxoff);

	type = (ltoh16(h->fc) & FC_TYPE_MASK) >> FC_TYPE_SHIFT;
	subtype = (ltoh16(h->fc) & FC_SUBTYPE_MASK) >> FC_SUBTYPE_SHIFT;
	bmap = PCAP_TY_SBTY_BMAP(type, subtype);

	if (pcap_fltr & bmap) {

		/* Capture only EAPOL frames */
		if (((type == FC_TYPE_DATA) && ((subtype == FC_SUBTYPE_DATA) ||
			(subtype == FC_SUBTYPE_QOS_DATA))) && (PCAP_CFG_EAPOL(pcap_cfg))) {

			if ((PKTLEN(dhd->osh, pkt) < (hwrxoff + sizeof(struct dot11_header) +
					DOT11_LLC_SNAP_HDR_LEN))) {
				DHD_ERROR(("%s() BAD LEN %d, need at least %d\n",
					__FUNCTION__, PKTLEN(dhd->osh, pkt),
					hwrxoff + (int)sizeof(struct dot11_header) +
					DOT11_LLC_SNAP_HDR_LEN));
				return FALSE;
			}

			/* Cannot parse the frame if protected bit is set */
			if (ltoh16(h->fc) & FC_WEP) {
				return FALSE;
			}

			fpbody = (uint8 *)(((uint8 *)h) + DOT11_A3_HDR_LEN);
			if (FC_SUBTYPE_ANY_QOS(subtype)) {
				fpbody += DOT11_QOS_LEN;
				if (ltoh16(h->fc) & FC_ORDER)
					fpbody += DOT11_HTC_LEN;
			}

			return dhd_isEAPOL(dhd, (void *)fpbody);
		}

		/* Do not capture un-decrypted In-bss protected frames */
		rx_dec_atmpt = (D11RXHDR_ACCESS_VAL(rxhdr, RxStatus1) & RXS_DECATMPT);
		if (!RXHDR_GE129_PROMISC(rxhdr) &&
			((ltoh16(h->fc) & FC_WEP) && (rx_dec_atmpt == 0))) {
				return FALSE;
		}
		return TRUE;
	}
	return FALSE;
}
#endif /* BCM_PCAP */

/**
 * RCH messages in the RxCpln ring will be processed here.
 */
#ifdef BCM_RXCPLE_RCH
static int BCMFASTPATH
dhd_prot_process_rxcpln_rch(dhd_pub_t *dhd, msgbuf_ring_t *ring, uint8 *buf)
{
	dhd_prot_t *prot;
	hwa_rxcple_rch_t *rch = (hwa_rxcple_rch_t *) buf;
	bcmpcie_rxcple_rch_t *rxcple_rch_p;
	uint8	rxcple_rch_u8[BCMPCIE_RXCPLE_RCH_SIZE_MAX];
	unsigned long flags = 0;

	uint8 ifidx, pktflags, prio = 0;
	uint16 data_offset, data_len;
	uint32 pktid, next_rch_host_pktid;
	void *pkt;
	int total_sdu_cnt = 0;
	int sdu_cnt = 0;	/* Number of SDUs in an RCH */
	int i;

#ifdef BCM_PCAP
	void *pcap_pkt = NULL;
	uint32 pcap_pktid;
	uint8 *pcap_data;	/* point to pcap packet data */
	int mpdu_sz, mpdu_len = 0;
	int pcap_allow_sz = -1;
	bool first_msdu = TRUE;
	uint8 *pcap_pkthdr_p;
	pcap_rxcopy_hdr_t *pcap_rxhdr;
#endif /* BCM_PCAP */

	prot = dhd->prot;

	/* Only MSGBUF_WI_CWI is supported by RCH. */
	ASSERT(ring->item_type == MSGBUF_WI_CWI);

	ifidx      = BCM_GBF(rch->u8[0], HWA_RXCPLE_IFID);
	pktflags   = BCM_GBF(rch->u8[0], HWA_RXCPLE_FLAGS);
	pktid	   = ltoh32(rch->rch_host_pktid);
	if (dhd->tid_from_dongle) {
		prio = BCM_GBF(rch->u32[0], HWA_RXCPLE_PRIO);
	}

#ifdef BCM_PCAP
	pcap_pktid = pktid;
	if (DHD_PCAP_RXCPY_EN(dhd) && DHD_PCAP_RXCPY_KEEP_BYTES(dhd)) {
		/* Limit the PCAP content copy size */
		pcap_allow_sz = dhd->pcap.pcap_maxlen;
	}
#endif /* BCM_PCAP */
	DHD_INFO(("dhd%d: %s: hwa_rxcple_rch: ifidx %d flags %x prio %d RCH pktid 0x%08x\n",
		dhd->unit, __FUNCTION__, ifidx, pktflags, prio, pktid));

	ASSERT(pktid != HWA_HOST_PKTID_NULL);
	ASSERT(pktflags & HWA_RXCPLE_FLAGS_RCH);

process_rxcpln_rch_continue:

	/* Convert pktid to a pkt and pass up to the OS layer */
#if defined(BCM_PKTID_AUDIT_RING)
	DHD_PKTID_AUDIT(dhd, prot->pktid_map_handle, pktid, BCM_PKTID_DUPLICATE_FREE);
#endif /* BCM_PKTID_AUDIT_RING */

	DHD_GENERAL_LOCK(dhd, flags);
	pkt = dhd_prot_packet_get(dhd, pktid, PKTTYPE_DATA_RX, TRUE);
	OSL_PREFETCH(pkt);
	DHD_GENERAL_UNLOCK(dhd, flags);

	if (!pkt) {
		DHD_ERROR(("%s pdu pktid<%u> mapped to NULL pkt\n", __FUNCTION__, pktid));
		return total_sdu_cnt;
	}

	/* Copy RCH to a stack buffer and retain the headroom reserved for RCH */
	rxcple_rch_p = (bcmpcie_rxcple_rch_t *)PKTDATA(dhd->osh, pkt);
	/* CMWIFI: Invalidate cache before reading RCH data written by dongle */
	OSL_CACHE_INV(dhd->osh, rxcple_rch_p, dhd->bcmpcie_rxcple_rch_size);
#ifdef BCM_PCAP
	ASSERT(PKTHEADROOM(dhd->osh, pkt) >= PCAP_RXHDR_HEADROOM);
	pcap_pkthdr_p = (uint8 *)rxcple_rch_p;
	pcap_rxhdr = (pcap_rxcopy_hdr_t *)(pcap_pkthdr_p - PCAP_RXHDR_HEADROOM);
#endif /* BCM_PCAP */
	memcpy(&rxcple_rch_u8, rxcple_rch_p, dhd->bcmpcie_rxcple_rch_size);
	PKTPULL(dhd->osh, pkt, dhd->bcmpcie_rxcple_rch_size);

	rxcple_rch_p = (bcmpcie_rxcple_rch_t *)&rxcple_rch_u8;
	sdu_cnt = rxcple_rch_p->sdu_cnt;
#ifdef BCM_PCAP
	if (DHD_PCAP_RXCPY_EN(dhd)) {
		dhd->pcap.rxstats.rxpkt_tot++;
		if (first_msdu && (rxcple_rch_p->pcap_mpdu &
			(PCAP_RXCPL_FIRST_SDU | PCAP_RXCPL_ALL_SDU))) {
			if (pcap_rxhdr->pkt_id == pcap_pktid) {
				pcap_pkt = dhd_prot_pcap_get_rxcpy_frm(dhd, sdu_cnt, &mpdu_sz,
						pcap_allow_sz);
				if (pcap_pkt != NULL) {
					pcap_data = (uint8 *)PKTDATA(dhd->osh, pcap_pkt);
				}
			} else {
				dhd->pcap.rxstats.rxpkt_err++;
			}
		}
	}
#endif /* BCM_PCAP */
	next_rch_host_pktid = rxcple_rch_p->next_rch_host_pktid;
	DHD_INFO(("RCH: sdu_cnt %d next_rch_host_pktid 0x%08x\n",
		sdu_cnt, next_rch_host_pktid));

	/* Clamp sdu_cnt to prevent OOB stack read */
	if (sdu_cnt > dhd->max_rch_sdu_cnt) {
		DHD_ERROR(("%s: invalid sdu_cnt %d > max %d, clamping\n",
			__FUNCTION__, sdu_cnt, dhd->max_rch_sdu_cnt));
		sdu_cnt = dhd->max_rch_sdu_cnt;
	}

	ASSERT(sdu_cnt <= dhd->max_rch_sdu_cnt);

	for (i = 0; i < sdu_cnt; i++) {
		if (i == 0) {
			/* Processing the head pkt */
			ASSERT(pktid == ltoh32(rxcple_rch_p->sdu[i].host_pktid));
		}
		else
		{
			pktid = ltoh32(rxcple_rch_p->sdu[i].host_pktid);
			ASSERT(pktid != 0);
#if defined(BCM_PKTID_AUDIT_RING)
			DHD_PKTID_AUDIT(dhd, prot->pktid_map_handle,
				pktid, BCM_PKTID_DUPLICATE_FREE);
#endif /* BCM_PKTID_AUDIT_RING */
			DHD_GENERAL_LOCK(dhd, flags);
			pkt = dhd_prot_packet_get(dhd, pktid, PKTTYPE_DATA_RX, TRUE);
			OSL_PREFETCH(pkt);
			DHD_GENERAL_UNLOCK(dhd, flags);
			if (!pkt) {
				DHD_ERROR(("%s sdu pktid<%u> mapped to NULL pkt\n",
					__FUNCTION__, pktid));
				continue;
			}

			/* RCH is not posted to Non-First MSDU of a PDU, Retain the headroom */
			PKTPULL(dhd->osh, pkt, dhd->bcmpcie_rxcple_rch_size);
		}

		data_offset = ltoh16(rxcple_rch_p->sdu[i].data_offset);
		data_len = ltoh16(rxcple_rch_p->sdu[i].data_len);

		DHD_INFO(("SDU[%d] pktid 0x%08x pkt %p data_offset %d data_len %d\n",
			i, pktid, pkt, data_offset, data_len));
#ifdef BCMHWA
		if (data_len == 0) {
			/* HWA Rx block may send zero length packet
			 * to free up pktids when reset 1a and 1b block.
			 * Or free up pktids for dropped rx packets.
			 */
			PKTFREE(dhd->osh, pkt, FALSE);
			continue;
		}
#endif /* BCMHWA */

		/* Verify data_offset against the rx skb size to prevent OOB read */
		if (data_offset > PKTLEN(dhd->osh, pkt)) {
			DHD_ERROR(("%s: bad data_offset %d > pktlen %d\n",
				__FUNCTION__, data_offset, PKTLEN(dhd->osh, pkt)));
			PKTFREE(dhd->osh, pkt, FALSE);
			continue;
		}
		PKTPULL(dhd->osh, pkt, data_offset);

		/* Verify data_len against the rx skb size to prevent OOB read */
		if (data_len > PKTLEN(dhd->osh, pkt)) {
			DHD_ERROR(("%s: bad data_len %d > pktlen %d\n",
				__FUNCTION__, data_len, PKTLEN(dhd->osh, pkt)));
			PKTFREE(dhd->osh, pkt, FALSE);
			continue;
		}
		PKTSETLEN(dhd->osh, pkt, data_len);
		PKTSETPRIO(pkt, prio);
#ifdef BCM_PCAP
		if (DHD_PCAP_RXCPY_EN(dhd) && pcap_pkt) {
			dhd->pcap.rxstats.msdu_tot++;
			if (!DHD_PCAP_RX_FSTMSDU(dhd) || (DHD_PCAP_RX_FSTMSDU(dhd) && first_msdu)) {
				int pcap_msdu_len, mpdu_allow_sz, pcap_copy_len;
				uint8 *p_msdu = (uint8 *)PKTDATA(dhd->osh, pkt);

				pcap_msdu_len = 0;
				pcap_copy_len = 0;
				/* pcap_maxlen is enabled */
				if (pcap_allow_sz > 0) {
					mpdu_allow_sz = mpdu_sz - DOT11_LLC_SNAP_HDR_LEN;

					/* pcap_copy_len includes ETHER_HDR_LEN */
					if (mpdu_allow_sz > ETHER_HDR_LEN) {
						pcap_copy_len = MIN(data_len, mpdu_allow_sz);
					}
				} else {
					pcap_copy_len = data_len;
				}

				if (sdu_cnt > 1) {
					pcap_copy_len = MIN(PCAP_MAX_MSDU_DATA, pcap_copy_len);
				} else {
					pcap_copy_len = MIN(mpdu_sz, pcap_copy_len);
				}

				first_msdu = FALSE;
				if (pcap_copy_len > 0) {
					pcap_msdu_len = dhd_pcap_msdu_cpy(pcap_data, p_msdu,
						pcap_copy_len, data_len, (sdu_cnt > 1));
					mpdu_len += pcap_msdu_len;
					pcap_data += pcap_msdu_len;
					mpdu_sz -= pcap_msdu_len;
					dhd->pcap.rxstats.msdu_cnt++;
					dhd->pcap.rxstats.msdu_bytes += pcap_copy_len;
				}
				DHD_PKT_PCAP(("SDU[%d] pktid 0x%08x pkt %p data_offset %d "
					"data_len %d/%d msdu_sz %d mpdu_sz %d\n",
					i, pktid, pkt, data_offset, data_len, pcap_copy_len,
					pcap_msdu_len, mpdu_sz));
			}
		}
#endif /* BCM_PCAP */

#if defined(DHD_RX_CHAINING) || (defined(BCM_AWL) && defined(DHD_AWL_RX))
		dhd_rxchain_frame(dhd, pkt, ifidx); /* chain the packets */
#else
		dhd_bus_rx_frame(dhd->bus, pkt, ifidx, 1); /* Send up */
#endif /* ! DHD_RX_CHAINING && !(BCM_AWL && DHD_AWL_RX) */

	} /* for */

#ifdef BCM_PCAP
	if (DHD_PCAP_RXCPY_EN(dhd) && pcap_pkt) {
		uint16 d11hdr_len;
		/* Add FCS */
		bzero(pcap_data, 4);
		mpdu_len += 4;
		PKTSETLEN(dhd->osh, pcap_pkt, mpdu_len);

		/* Ensure d11hdr_len within limit */
		d11hdr_len = MIN(PCAP_RXCPY_MAX_D11HDR, pcap_rxhdr->d11hdr_len);
		/* Converting hdr flags */
		if (pcap_rxhdr->pkt_flags & PCAP_WL_PKTFLAG_FMPDU_IN_AMPDU) {
			pcap_rxhdr->pkt_flags &= ~PCAP_WL_PKTFLAG_FMPDU_IN_AMPDU;
			pcap_rxhdr->pkt_flags |= PCAP_PKTFLAG_FMPDU_IN_AMPDU;
		}
		/* PCAP rxcopy frame is ready, send to rtap module */
		dhd_pcap_to_rtap_rxcpy(dhd, pcap_pkt, pcap_rxhdr->d11hdr, d11hdr_len,
			pcap_rxhdr->d11rxshdr, D11RXHDR_LEN, NULL, 0, pcap_rxhdr->pkt_flags,
			pcap_rxhdr->noise);
	}
#endif /* BCM_PCAP */
	total_sdu_cnt += sdu_cnt;

	if (next_rch_host_pktid != HWA_HOST_PKTID_NULL) {
		ASSERT(sdu_cnt == dhd->max_rch_sdu_cnt);
		pktid = next_rch_host_pktid;
		DHD_INFO(("%s: processing next_rch_host_pktid %x\n", __FUNCTION__, pktid));
		next_rch_host_pktid = HWA_HOST_PKTID_NULL;
		/* Process the next RCH linked */
		goto process_rxcpln_rch_continue;
	}

	return total_sdu_cnt;
} /* dhd_prot_process_rxcpln_rch() */
#endif /* BCM_RXCPLE_RCH */

/**
 * Consumer handler for RxCompletion Ring.
 * Does not have support for D2H DMA Sync nor Load-balancing support.
 * dhd_prot_process_msgbuf_rxcpl() will invoke the rxcpln_fn hook. All messages
 * in the RxCpln ring will be processed here, given the address of the first
 * message and the total length of all messages.
 */
static int BCMFASTPATH
dhd_prot_process_rxcpln(dhd_pub_t *dhd, msgbuf_ring_t *ring,
	uint8 *buf, uint32 buf_len)
{
	dhd_prot_t *prot;
	unsigned long flags = 0;

	uint8 ifidx, pktflags, prio = 0;
	uint16 data_offset, data_len;
	uint16 rx_compl_count, item_size;
	uint32 pktid, prio_data_len = 0;
	void *pkt;

	const uint8 * buf_end = buf + buf_len;
#ifdef WL_MONITOR
	uint8 *curr_wi;
#endif

#if defined(BCM_DHD_RUNNER)
	if (DHD_RNR_OFFL_RXCMPL(dhd)) {
		DHD_ERROR(("%s: Unexpected direct RX_CMPLT when Offloaded\r\n",
			__FUNCTION__));
		ASSERT(FALSE);
		return BCME_ERROR;
	}
#endif /* BCM_DHD_RUNNER */

	/* Stage 0. Preparation stage */

	// OSL_PREFETCH(buf) would have been invoked in caller

	prot = dhd->prot;
	rx_compl_count = 0;
	item_size = ring->item_size >> ring->item_misc;

	while (buf < buf_end) /* Process all RxCompletion workitems */
	{
#ifdef WL_MONITOR
		curr_wi = buf;
#endif
#ifdef BCM_RXCPLE_RCH
		if (dhd->rxcple_rch) {
			hwa_rxcple_cwi_t *cwi = (hwa_rxcple_cwi_t *) buf;
			pktflags = BCM_GBF(cwi->u8[0], HWA_RXCPLE_FLAGS);

			if (pktflags & HWA_RXCPLE_FLAGS_RCH) {
				rx_compl_count += dhd_prot_process_rxcpln_rch(dhd, ring, buf);

				/* prepare to process next work item */
				buf += item_size;
				OSL_PREFETCH(buf);

				if (rx_compl_count >= RX_BUF_BURST) {

					if (prot->rxbufpost >= rx_compl_count) {
						prot->rxbufpost -= rx_compl_count;
						rx_compl_count = 0;
					} else {
						DHD_ERROR(("%s: %u extra RxCompletions received\n",
							__FUNCTION__,
							rx_compl_count - prot->rxbufpost));
						prot->rxbufpost = 0;
					}

					if (prot->rxbufpost <= (prot->max_rxbufpost -
						RXBUFPOST_THRESHOLD)) {
						/* alloc pkt ids */
						dhd_msgbuf_rxbuf_post(dhd, FALSE);
					}
				}

				continue;
			}
		}
#endif /* BCM_RXCPLE_RCH */

		/* Stage 1. Parse the RxCompletion workitem */
		switch (ring->item_type) {
			case MSGBUF_WI_WI64: {
				host_rxbuf_cmpl_t *wi = (host_rxbuf_cmpl_t *) buf;
				ifidx = wi->cmn_hdr.if_id;
				pktid = ltoh32(wi->cmn_hdr.request_id);
				pktflags = (uint8)wi->flags;
				data_offset = ltoh16(wi->data_offset);
				data_len = ltoh16(wi->data_len);
				break;
			}
			case MSGBUF_WI_CWI: {
				hwa_rxcple_cwi_t *cwi = (hwa_rxcple_cwi_t *) buf;
				ifidx = BCM_GBF(cwi->u8[0], HWA_RXCPLE_IFID);
				pktid = ltoh32(cwi->host_pktid);
				pktflags = BCM_GBF(cwi->u8[0], HWA_RXCPLE_FLAGS);
				data_offset = ltoh16(cwi->data_offset);
				prio_data_len = ltoh32(cwi->u32[0]);
				break;
			}
			case MSGBUF_WI_ACWI: {
				hwa_rxcple_cwi_t *cwi = (hwa_rxcple_cwi_t *) buf;
				pktid = ltoh32(cwi->host_pktid);
				if (pktid == HWA_HOST_PKTID_NULL) {
					/* Shift to next aggregate workitem */
					buf = ALIGN_ADDR(buf, ring->item_size);
					OSL_PREFETCH(buf);
					continue;
				}
				ifidx = BCM_GBF(cwi->u8[0], HWA_RXCPLE_IFID);
				pktflags = BCM_GBF(cwi->u8[0], HWA_RXCPLE_FLAGS);
				data_offset = ltoh16(cwi->data_offset);
				prio_data_len = ltoh32(cwi->u32[0]);
				break;
			}
			default:
				pktid = 0; ifidx = pktflags = 0; data_offset = data_len = 0;
				ASSERT(0);
		} /* switch item_type */

		if (dhd->tid_from_dongle) {
			if (isset(&prio_data_len, HWA_RXCPLE_JUMBO_FRAME_FLAG_SHIFT)) {
				data_len = BCM_GBF(prio_data_len, HWA_RXCPLE_JUMBO_DATA_LEN);
			} else {
				data_len = BCM_GBF(prio_data_len, HWA_RXCPLE_REG_DATA_LEN);
				prio = BCM_GBF(prio_data_len, HWA_RXCPLE_PRIO);
			}
		} else {
			data_len = BCM_GBF(prio_data_len, HWA_RXCPLE_DATA_LEN);
		}

		DHD_INFO(("%s pktid 0x%08x\n", __FUNCTION__, pktid));
		ASSERT(pktid != 0);

#if defined(BCM_PKTID_AUDIT_RING)
		DHD_PKTID_AUDIT(dhd, prot->pktid_map_handle, pktid, BCM_PKTID_DUPLICATE_FREE);
#endif /* BCM_PKTID_AUDIT_RING */

		/* Stage 2.  Replenish RxBuffer in bulk of RX_BUF_BURST */
		rx_compl_count++;

		if (rx_compl_count >= RX_BUF_BURST) {

			if (prot->rxbufpost >= rx_compl_count) {
				prot->rxbufpost -= rx_compl_count;
				rx_compl_count = 0;
			} else {
				DHD_ERROR(("%s: %u extra RxCompletions received\n",
					__FUNCTION__, rx_compl_count - prot->rxbufpost));
				prot->rxbufpost = 0;
			}

			if (prot->rxbufpost <= (prot->max_rxbufpost - RXBUFPOST_THRESHOLD)) {
				dhd_msgbuf_rxbuf_post(dhd, FALSE); /* alloc pkt ids */
			}
		}

		/* prepare to process next work item */
		buf += item_size;
		OSL_PREFETCH(buf);

		/* Stage 3. Convert pktid to a pkt and pass up to the OS layer */

		DHD_GENERAL_LOCK(dhd, flags);

		pkt = dhd_prot_packet_get(dhd, pktid, PKTTYPE_DATA_RX, TRUE);
		OSL_PREFETCH(pkt);

		DHD_GENERAL_UNLOCK(dhd, flags);

		if (!pkt) {
			DHD_ERROR(("%s pktid<%u> mapped to NULL pkt\n",
			          __FUNCTION__, pktid));
			continue;
		}

#ifdef BCMHWA
		if (data_len == 0) {
			/* HWA Rx block may send zero length packet
			 * to free up pktids when reset 1a and 1b block.
			 * Or free up pktids for dropped rx packets.
			 */
			PKTFREE(dhd->osh, pkt, FALSE);
			continue;
		}
#endif

		if (pktflags & BCMPCIE_PKT_FLAGS_FRAME_802_11) {
			DHD_INFO(("D11 frame rxed\n"));
		}

#ifdef BCM_RXCPLE_RCH
		if (dhd->rxcple_rch) {
			/* Retain the headroom reserved for RCH */
			PKTPULL(dhd->osh, pkt, dhd->bcmpcie_rxcple_rch_size);
		}
#endif
		/* Verify data_offset against the rx skb size to prevent OOB read */
		if (data_offset > PKTLEN(dhd->osh, pkt)) {
			DHD_ERROR(("%s: bad data_offset %d > pktlen %d\n",
				__FUNCTION__, data_offset, PKTLEN(dhd->osh, pkt)));
			PKTFREE(dhd->osh, pkt, FALSE);
			continue;
		}
		PKTPULL(dhd->osh, pkt, data_offset);

		/* Verify data_len against the rx skb size to prevent OOB read */
		if (data_len > PKTLEN(dhd->osh, pkt)) {
			DHD_ERROR(("%s: bad data_len %d > pktlen %d\n",
				__FUNCTION__, data_len, PKTLEN(dhd->osh, pkt)));
			PKTFREE(dhd->osh, pkt, FALSE);
			continue;
		}
		PKTSETLEN(dhd->osh, pkt, data_len);
		PKTSETPRIO(pkt, prio);

#ifdef WL_MONITOR
		if (dhd_monitor_enabled(dhd, ifidx)) {
			if (pktflags & BCMPCIE_PKT_FLAGS_FRAME_802_11) {
				/* buf pointer already advanced for prefetch,
				 * we should use the prev item.
				 */
				dhd_rx_mon_pkt(dhd, (host_rxbuf_cmpl_t *)curr_wi, pkt, ifidx);
				continue;
			}
		}
#endif /* WL_MONITOR */

#if defined(DHD_RX_CHAINING) || (defined(BCM_AWL) && defined(DHD_AWL_RX))
		dhd_rxchain_frame(dhd, pkt, ifidx); /* chain the packets */
#else
		dhd_bus_rx_frame(dhd->bus, pkt, ifidx, 1); /* Send up */
#endif /* ! DHD_RX_CHAINING && !(BCM_AWL && DHD_AWL_RX) */

	} /*  while more RxCompletions to process */

	/* Stage 4. Final accounting and replenish if necessary */

	if (prot->rxbufpost >= rx_compl_count) {
		prot->rxbufpost -= rx_compl_count;
	} else {
		DHD_ERROR(("%s: %u extra RxCompletions received\n",
		           __FUNCTION__, rx_compl_count - prot->rxbufpost));
		prot->rxbufpost = 0;
	}

	if (prot->rxbufpost <= (prot->max_rxbufpost - RXBUFPOST_THRESHOLD)) {
		dhd_msgbuf_rxbuf_post(dhd, FALSE); /* alloc pkt ids */
	}

#if defined(DHD_RX_CHAINING) || (defined(BCM_AWL) && defined(DHD_AWL_RX))
	dhd_rxchain_commit(dhd); /* send up */
#endif /* DHD_RX_CHAINING || (BCM_AWL && DHD_AWL_RX) */

	return BCME_OK;
} /* dhd_prot_process_rxcpln */

/** called on MSG_TYPE_RX_CMPLT message received from dongle */
static void BCMFASTPATH
dhd_prot_rxcmplt_process(dhd_pub_t *dhd, void *msg)
{
	host_rxbuf_cmpl_t *rxcmplt_h;
	uint16 data_offset;             /* offset at which data starts */
	void *pkt;
	unsigned long flags = 0;
	uint ifidx;
	uint32 pktid;
#if defined(DHD_LB_RXC)
	const bool free_pktid = FALSE;
#else
	const bool free_pktid = TRUE;
#endif /* DHD_LB_RXC */
	uint16 data_len;

#if defined(BCM_DHD_RUNNER)
	if (DHD_RNR_OFFL_RXCMPL(dhd)) {
	    /*
	     * RX_CMPLT message should not directly come from dongle when
	     * Rx is offloaded to Runner
	     */
	    DHD_ERROR(("%s: Unexpected direct RX_CMPLT when Offloaded\r\n",
	        __FUNCTION__));
	    ASSERT(FALSE);
	    return;
	}
#endif /* BCM_DHD_RUNNER */

	/* RXCMPLT HDR */
	rxcmplt_h = (host_rxbuf_cmpl_t *)msg;

	/* offset from which data starts is populated in rxstatus0 */
	/* Volatile-qualified read: rxcmplt_h is dongle-owned DMA ring memory,
	 * force a single fetch so the value checked below can't change before use
	 */
	data_offset = ltoh16(*(volatile uint16 *)&rxcmplt_h->data_offset);

	pktid = ltoh32(rxcmplt_h->cmn_hdr.request_id);

#if defined(BCM_PKTID_AUDIT_RING)
	DHD_PKTID_AUDIT(dhd, dhd->prot->pktid_map_handle, pktid,
		BCM_PKTID_DUPLICATE_FREE);
#endif /* BCM_PKTID_AUDIT_RING */

	DHD_GENERAL_LOCK(dhd, flags);
	pkt = dhd_prot_packet_get(dhd, pktid, PKTTYPE_DATA_RX, free_pktid);
	DHD_GENERAL_UNLOCK(dhd, flags);

	if (!pkt) {
		return;
	}

	/* Post another set of rxbufs to the device */
	dhd_prot_return_rxbuf(dhd, pktid, 1);

	DHD_INFO(("id 0x%04x, offset %d, len %d, ifid %d, phase 0x%02x, pktdata %p, metalen %d\n",
		ltoh32(rxcmplt_h->cmn_hdr.request_id), data_offset, ltoh16(rxcmplt_h->data_len),
		rxcmplt_h->cmn_hdr.if_id, rxcmplt_h->cmn_hdr.flags, PKTDATA(dhd->osh, pkt),
		ltoh16(rxcmplt_h->metadata_len)));

	if (rxcmplt_h->flags & BCMPCIE_PKT_FLAGS_FRAME_802_11) {
		DHD_INFO(("D11 frame rxed\n"));
	}

	/* Verify data_offset against the rx skb size to prevent OOB read */
	if (data_offset > PKTLEN(dhd->osh, pkt)) {
		DHD_ERROR(("%s: bad data_offset %d > pktlen %d\n",
			__FUNCTION__, data_offset, PKTLEN(dhd->osh, pkt)));
		PKTFREE(dhd->osh, pkt, FALSE);
		return;
	}
	/* data_offset from buf start */
	if (data_offset) {
		/* data offset given from dongle after split rx */
		PKTPULL(dhd->osh, pkt, data_offset); /* data offset */
	} else {
		/* DMA RX offset updated through shared area */
		if (dhd->prot->dma_rxoffset) {
			PKTPULL(dhd->osh, pkt, dhd->prot->dma_rxoffset);
		}
	}

	/* Verify data_len against the rx skb size to prevent OOB read */
	/* Volatile-qualified read: rxcmplt_h is dongle-owned DMA ring memory,
	 * force a single fetch so the value checked below can't change before use
	 */
	data_len = ltoh16(*(volatile uint16 *)&rxcmplt_h->data_len);
	if (data_len > PKTLEN(dhd->osh, pkt)) {
		DHD_ERROR(("%s: bad data_len %d > pktlen %d\n",
			__FUNCTION__, data_len, PKTLEN(dhd->osh, pkt)));
		PKTFREE(dhd->osh, pkt, FALSE);
		return;
	}
	/* Actual length of the packet */
	PKTSETLEN(dhd->osh, pkt, data_len);

	ifidx = rxcmplt_h->cmn_hdr.if_id;
#ifdef WL_MONITOR
	if (dhd_monitor_enabled(dhd, ifidx) &&
		(rxcmplt_h->flags & BCMPCIE_PKT_FLAGS_FRAME_802_11)) {
		dhd_rx_mon_pkt(dhd, rxcmplt_h, pkt, ifidx);
		return;
	}
#endif /* WL_MONITOR */

#if defined(DHD_LB_RXP)
	dhd_lb_rx_pkt_enqueue(dhd, pkt, ifidx);
#else  /* ! DHD_LB_RXP */
#ifdef DHD_RX_CHAINING
	if (0)
		dhd_rxchain_frame(dhd, pkt, ifidx);
	else
		dhd_bus_rx_frame(dhd->bus, pkt, ifidx, 1);
#else /* ! DHD_RX_CHAINING */
	/* offset from which data starts is populated in rxstatus0 */
	dhd_bus_rx_frame(dhd->bus, pkt, ifidx, 1);
#endif /* ! DHD_RX_CHAINING */
#endif /* ! DHD_LB_RXP */
} /* dhd_prot_rxcmplt_process */

/** Stop protocol: sync w/dongle state. */
void
dhd_prot_stop(dhd_pub_t *dhd)
{
	ASSERT(dhd);
	DHD_TRACE(("%s: Enter\n", __FUNCTION__));
}

/* Add any protocol-specific data header.
 * Caller must reserve prot_hdrlen prepend space.
 */
void BCMFASTPATH
dhd_prot_hdrpush(dhd_pub_t *dhd, int ifidx, void *PKTBUF)
{
}

/** LLCSNAP Insertion support: Used in 32bit copy with 32bit endian */
#include <802.3.h>

static const union {
	uint32 u32;
	uint16 u16[2];
	char u8[4];
} _ctl_oui3 = { .u8 = {0x00, 0x00, 0x00, 0x03} };

/** LLCSNAP: OUI[2] setting for Bridge Tunnel (Apple ARP and Novell IPX) */
#define ETHER_TYPE_APPLE_ARP    0x80f3 /* Apple Address Resolution Protocol */
#define ETHER_TYPE_NOVELL_IPX   0x8137 /* Novel IPX Protocol */

#define BRIDGE_TUNNEL_OUI2      0xf8 /* OUI[2] value for Bridge Tunnel */

#define IS_BRIDGE_TUNNEL(et) \
	(((et) == ETHER_TYPE_APPLE_ARP) || ((et) == ETHER_TYPE_NOVELL_IPX))

/* Copy 14B ethernet header: 32bit aligned source and destination. */
#define edasacopy32(s, d) \
do { \
	((uint32 *)(d))[0] = ((const uint32 *)(s))[0]; \
	((uint32 *)(d))[1] = ((const uint32 *)(s))[1]; \
	((uint32 *)(d))[2] = ((const uint32 *)(s))[2]; \
} while (0)

#if defined(BCM_ROUTER) && defined(DHD_USE_PERIM)
/**
 * Given a flow ring, the minimum of the queue length and the available pktid
 * is determined. The flowring is then queried for space (reserving the space in
 * the flowring). The flowring may have less than the requested space, and
 * returns (NULL) or the address where 'alloced' number of packets may be
 * written into. After these alloced number of packets are written, the flowring
 * WR is updated and doorbell posted. A retry for space availability is done.
 *
 * dhd_prot_txdata is not aware of PKTFWDERBUF type packets in a flowring's
 * queue, and hence dhd_prot_txqueue_flush() must be invoked to flush packets
 * out of a queue into a flowring, when PKTFWDERBUF typed packets may be placed
 * into a queue (GMAC3).
 */
int BCMFASTPATH
dhd_prot_txqueue_flush(dhd_pub_t *dhd, void *flow_ring)
{
	dhd_prot_t *prot = dhd->prot;
	flow_ring_node_t *flow_ring_node;
	unsigned long flags;
	flow_queue_t * flow_queue;
	msgbuf_ring_t *ring;
	int nitems;
	uint16 queue_avail, ring_avail;
	uint16 alloced = 0, try_once = 0;
	uint16 processed = 0;
	uint16 flowid = 0;
	uint32 txpost_hdr_offset;
	void   *txp_wi_start; /* Start address of allocated space in TxPost ring */
	uint8  *txp_wi; /* current work item being filled */
	uint32 ifid;

	flow_ring_node = (flow_ring_node_t *)flow_ring;
	flowid = flow_ring_node->flowid;
	flow_queue = &flow_ring_node->queue;
	ring = (msgbuf_ring_t*)(flow_ring_node->prot_info);

	ASSERT(prot->tx_metadata_offset == 0);

	if ((queue_avail = (uint16)DHD_FLOW_QUEUE_LEN(flow_queue)) == 0) {
		return BCME_OK;
	}

#if defined(DHD_PCIE_PKTID)
	{
		uint16 pktid_avail = (uint16)DHD_PKTID_AVAIL(prot->pktid_map_handle);
		if ((pktid_avail + queue_avail) < 2) {
			if (pktid_avail == 0) {
				DHD_INFO(("%s:%d Pktid pool depleted.\n", __FUNCTION__, __LINE__));
			}
			return BCME_NORESOURCE;
		}

		/* request ring_avail space - min of queue_avail, pktid_avail, depth */
		ring_avail = MIN(queue_avail, pktid_avail);
	}
	ring_avail = MIN(ring_avail, ring->max_items);
#else  /* ! DHD_PCIE_PKTID */
	ring_avail = MIN(queue_avail, ring->max_items);
#endif /* ! DHD_PCIE_PKTID */

retry_ring_space:
	txp_wi_start =
		dhd_prot_alloc_ring_space(dhd, ring, ring_avail, &alloced, FALSE);
	if (txp_wi_start == NULL) {
		DHD_INFO(("%s: HTOD Msgbuf Not available TxCount = %d\n",
			__FUNCTION__, prot->active_tx_count));
		dhd_prot_flow_ring_write_complete(dhd, flow_ring_node, (void*)NULL, 0);
		goto done_txpost;
	}

	ring_avail -= alloced; /* may not get requested space or wrapped */
	txp_wi = (uint8 *)txp_wi_start; /* start address in flowring */
	txpost_hdr_offset = ring->item_misc; /* EthHdr offset in work item */
	ifid = flow_ring_node->flow_info.ifindex;

	/* submit nitems of TxPost by dequeueing packets from flowring's queue */
	for (nitems = 0; nitems < alloced; nitems++)
	{
		void   *pkt; /* current packet */
		uint8  *pktdata; /* start of data ... may include rxStatus LAN */
		uint8  *pkthdr; /* 802.3 header in packet */
		uint8  *txp_wi_pkthdr; /* pointer to 802.3 hdr in current work item */
		uint8  txp_flags;
		uint16 pktlen;
		uint8  prio;
		uint32 pktid;
		dmaaddr_t pa;

		/* location in the work item, where the ether header will be placed */
		txp_wi_pkthdr = txp_wi + txpost_hdr_offset;

		DHD_PERIM_ASSERT(dhd);
		DHD_FLOWRING_LOCK(flow_ring_node->lock, flags);
		/* fetch a packet from the flowring's backup queue */
		pkt = dhd_flow_queue_dequeue(dhd, flow_queue);
		DHD_FLOWRING_UNLOCK(flow_ring_node->lock, flags);

		if (pkt == NULL) { /* flow_ring's queue is empty .... hmmm */
			DHD_ERROR(("%s: %s: NULL pkt, queue_avail<%u> alloced<%u>\n",
			           dhd_ifname(dhd, ifid), __FUNCTION__, queue_avail, alloced));
			ASSERT(pkt != NULL);
			try_once = ~0;
			goto done_queue_processing;
		}

		dhd_shortpktpad(dhd, pkt);

		pktdata = PKTDATA(dhd->osh, pkt);
		pktlen = (uint16)PKTLEN(dhd->osh, pkt);

		{
			pkthdr = pktdata;
#ifdef BCM_NBUFF_WLMCAST
			if (DHDHDR_SUPPORT(dhd) && DHD_PKT_GET_DATA_DHDHDR(pkt)) {
				pkthdr -= DOT11_LLC_SNAP_HDR_LEN;
			}

			/* if it is WMF handled mutlicast packet, its MAC is in pkttag */
			if (DHD_PKT_GET_WMF_FKB_UCAST(pkt)) {

				eacopy(DHD_PKT_GET_MAC(pkt),txp_wi_pkthdr); /* copy da address */
				if (DHD_PKT_GET_DATA_DHDHDR(pkt)) {
					/* cpy sr address */
					eacopy(pkthdr+ETHER_ADDR_LEN, txp_wi_pkthdr+ETHER_ADDR_LEN);
					/* if has to handle vlan type,here need to adjust
					accordingly, cpy type  here
					*/
					bcopy(pkthdr+2*ETHER_ADDR_LEN+DOT11_LLC_SNAP_HDR_LEN,
						txp_wi_pkthdr+2*ETHER_ADDR_LEN, sizeof(uint16));
				} else {
					bcopy(pkthdr+ETHER_ADDR_LEN, txp_wi_pkthdr+ETHER_ADDR_LEN,
						ETHER_HDR_LEN-ETHER_ADDR_LEN);
				}
			} else if (DHD_PKT_GET_DATA_DHDHDR(pkt)) {
				eacopy(pkthdr, txp_wi_pkthdr);
				eacopy(pkthdr+ETHER_ADDR_LEN, txp_wi_pkthdr+ETHER_ADDR_LEN);
				bcopy(pkthdr+2*ETHER_ADDR_LEN+DOT11_LLC_SNAP_HDR_LEN,
						txp_wi_pkthdr+2*ETHER_ADDR_LEN, sizeof(uint16));
			} else
#endif /* BCM_NBUFF_WLMCAST */
			bcopy(pkthdr, txp_wi_pkthdr, ETHER_HDR_LEN);

			pktlen -= (uint16) ETHER_HDR_LEN;
			pktdata += ETHER_HDR_LEN;

			if (DHDHDR_SUPPORT(dhd) &&
#ifdef BCM_NBUFF_WLMCAST
			        !DHD_PKT_GET_DATA_DHDHDR(pkt) &&
#endif
				TRUE) {
				uint8 *s = pkthdr;
				uint8 *d = pkthdr - DOT11_LLC_SNAP_HDR_LEN;
				uint16 ethlen = pktlen + DOT11_LLC_SNAP_HDR_LEN;
				uint16 ether_type = ((struct ether_header*)s)->ether_type;

				/* Ensure space for LLCSNAP */
				ASSERT(PKTHEADROOM(dhd->osh, pkt) >= DOT11_LLC_SNAP_HDR_LEN);

				eacopy(s, d);
				eacopy(s + ETHER_ADDR_LEN, d + ETHER_ADDR_LEN);

				((uint16 *)(d))[6] = HTON16(ethlen);

				bcopy(llc_snap_hdr, d + ETHER_HDR_LEN, SNAP_HDR_LEN);

				/* Set OUI[2] for Bridge Tunnel */
				if (IS_BRIDGE_TUNNEL(ether_type)) {
					((struct dot3_mac_llc_snap_header*)(d))->oui[2] =
						BRIDGE_TUNNEL_OUI2;
				}
#ifdef BCM_NBUFF_WLMCAST
				/* mark to tell that this FKB is DHDHDR moved */
				DHD_PKT_SET_DATA_DHDHDR(pkt);
#endif

				/* Cache flush */
				DMA_MAP(dhd->osh, d, ETHER_HDR_LEN + DOT11_LLC_SNAP_HDR_LEN,
					DMA_TX, NULL, NULL);
			}

#if defined(BCM_NBUFF) && defined(BCM_WFD)
			if (DHD_PKT_GET_WFD_BUF(pkt))
				nbuff_flush((pNBuff_t)pkt, pktdata, BCM_WFD_CACHE_FLUSH_LEN);
			else
				nbuff_flush((pNBuff_t)pkt, pktdata, pktlen);
			OSL_VIRT_TO_PHYSADDR(dhd->osh, pktdata, pa);
#else
			pa = DMA_MAP(dhd->osh, pktdata, pktlen, DMA_TX, pkt, 0);
#endif /* BCM_NBUFF && BCM_WFD */
		}

		if (PHYSADDRISZERO(pa)) {
			DHD_ERROR(("%s: Invalid physaddr 0\n", dhd_ifname(dhd, ifid)));
			DHD_PERIM_ASSERT(dhd);
			DHD_FLOWRING_LOCK(flow_ring_node->lock, flags);
			dhd_flow_queue_reinsert(dhd, flow_queue, pkt);
			DHD_FLOWRING_UNLOCK(flow_ring_node->lock, flags);
			break;
		}

		pktid = DHD_NATIVE_TO_PKTID(dhd, prot->pktid_map_handle, pkt,
			pa, pktlen, DMA_TX, PKTTYPE_DATA_TX);
#if defined(DHD_PCIE_PKTID)
		ASSERT(pktid != BCM_PKTID_INVALID);
#endif /* DHD_PCIE_PKTID */

#if defined(BCM_PKTID_AUDIT_RING)
		DHD_PKTID_AUDIT(dhd, prot->pktid_map_handle, pktid,
			BCM_PKTID_DUPLICATE_ALLOC);
#endif /* BCM_PKTID_AUDIT_RING */

		DHD_TRACE(("txpost: data_len %d, pktid 0x%04x\n", pktlen, pktid));

		/* Some common fields in legacy, cwi32 or cwi64 format */
		// ifid common to all packets ...

		txp_flags = BCMPCIE_PKT_FLAGS_FRAME_802_3;
		prio = (uint8)PKTPRIO(pkt);

		pktid = htol32(pktid);
		pktlen = htol16(pktlen);

		/* Compose the rest of the TxPost work item (etherhdr done) */
		switch (ring->item_type)
		{
			case MSGBUF_WI_WI64: /* Legacy Work item */
			{
				host_txbuf_post_t *wi64 = (host_txbuf_post_t *)txp_wi;
				wi64->cmn_hdr.msg_type = MSG_TYPE_TX_POST;
				wi64->cmn_hdr.request_id = pktid;
				wi64->cmn_hdr.if_id = ifid;
				wi64->flags = (uint8)txp_flags |
				              ((prio & 0x7) << BCMPCIE_PKT_FLAGS_PRIO_SHIFT);
				wi64->seg_cnt = 1;
				wi64->data_len = pktlen;
				HADDR64_LO_SET_HTOL(wi64->data_buf_haddr64, PHYSADDRLO(pa));
				HADDR64_HI_SET_HTOL(wi64->data_buf_haddr64, PHYSADDRHI(pa));
				// wi64->metadata_buf_len = htol16(0);
				// wi64->metadata_buf_addr.high_addr = 0;
				// wi64->metadata_buf_addr.low_addr = 0;
				break;
			}

			case MSGBUF_WI_CWI32:
			{
				hwa_txpost_cwi32_t *cwi32 = (hwa_txpost_cwi32_t *)txp_wi;
				cwi32->host_pktid = pktid;
#ifdef MLO_BCMC
				if (DHD_PKT_GET_MLO_BCMC(pkt)) {
					uint16 bcmc_seqno = DHD_MLO_BCMC_PKTTAG_SEQ(pkt);
					cwi32->u32[6] = BCM_CBF(cwi32->u32[6], HWA_TXPOST_FLOWOVRD);
					cwi32->u32[6] |= BCM_SBF(bcmc_seqno, HWA_TXPOST_FLOWOVRD);
					DHD_INFO(("dhd%d BCMCSEQ pktid:seq [0x%X:0x%X]\n",
						dhd->unit, pktid, bcmc_seqno));
					ASSERT(MLO_BCMC_SEQNO_ISVALID(bcmc_seqno));
				}
#endif /* MLO_BCMC */

				cwi32->u32[1] =
					BCM_SBF(ifid, HWA_TXPOST_IFID)
					| BCM_SBF(prio, HWA_TXPOST_PRIO)
					// | BCM_SBF(0, HWA_TXPOST_COPY)
					| BCM_SBF(txp_flags, HWA_TXPOST_FLAGS)
					| BCM_SBF(pktlen, HWA_TXPOST_DATA_BUF_HLEN);
				cwi32->data_buf_haddr32 = htol32(PHYSADDRLO(pa));
				ASSERT(PHYSADDRHI(pa) == prot->host_physaddrhi);
				break;
			}

			case MSGBUF_WI_CWI64:
			{
				hwa_txpost_cwi64_t *cwi64 = (hwa_txpost_cwi64_t *)txp_wi;
				cwi64->host_pktid = pktid;
#ifdef MLO_BCMC
				if (DHD_PKT_GET_MLO_BCMC(pkt)) {
					uint16 bcmc_seqno = DHD_MLO_BCMC_PKTTAG_SEQ(pkt);
					cwi64->u32[7] = BCM_CBF(cwi64->u32[7], HWA_TXPOST_FLOWOVRD);
					cwi64->u32[7] |= BCM_SBF(bcmc_seqno, HWA_TXPOST_FLOWOVRD);
					DHD_INFO(("dhd%d BCMCSEQ pktid:seq [0x%X:0x%X]\n",
						dhd->unit, pktid, bcmc_seqno));
					ASSERT(MLO_BCMC_SEQNO_ISVALID(bcmc_seqno));
				}
#endif /* MLO_BCMC */

				cwi64->u32[1] =
					BCM_SBF(ifid, HWA_TXPOST_IFID)
					| BCM_SBF(prio, HWA_TXPOST_PRIO)
					// | BCM_SBF(0, HWA_TXPOST_COPY)
					| BCM_SBF(txp_flags, HWA_TXPOST_FLAGS)
					| BCM_SBF(pktlen, HWA_TXPOST_DATA_BUF_HLEN);
				HADDR64_LO_SET_HTOL(cwi64->data_buf_haddr64, PHYSADDRLO(pa));
				HADDR64_HI_SET_HTOL(cwi64->data_buf_haddr64, PHYSADDRHI(pa));
				break;
			}

			default:
				DHD_ERROR(("%s: %s Invalid item_type %u\n",
				          dhd_ifname(dhd, ifid), __FUNCTION__, ring->item_type));
				ASSERT(0);

		} /* switch item_type */

		txp_wi = (uint8 *)txp_wi + ring->item_size;

	} /* for nitems */

done_queue_processing:

	/* update ring's WR index and ring doorbell to dongle */
	dhd_prot_flow_ring_write_complete(dhd, flow_ring_node, (void*)txp_wi_start, nitems);
	prot->active_tx_count += nitems;
	processed += nitems;

	/* Check if more space is available, try only once or we will loop here */
	if (ring_avail > try_once) {
		try_once = ~0; /* do not try again even if ring_avail is non zero */
		goto retry_ring_space;
	}

done_txpost:
	return (processed > 0) ? BCME_OK : BCME_NORESOURCE;
} /* dhd_prot_txqueue_flush */

#endif /* BCM_ROUTER && DHD_USE_PERIM */

#define PKTBUF pktbuf

/**
 * Called when a tx ethernet packet has been dequeued from a flow queue, and has to be inserted in
 * the corresponding flow ring.
 */
int BCMFASTPATH
dhd_prot_txdata(dhd_pub_t *dhd, void *PKTBUF, uint8 ifidx)
{
	unsigned long flags = 0;
	dhd_prot_t *prot = dhd->prot;
	uint8  *txp_wi_pkthdr; /* pointer to 802.3 hdr in current work item */
	void   *txp_wi_start; /* Start address of allocated space in TxPost ring */
	uint8  txp_flags;
	dmaaddr_t pa;
	uint8 *pktdata;
	uint32 pktlen;
	uint32 pktid;
	uint8  prio;
	uint16 flowid = 0;
	uint16 alloced = 0;
	msgbuf_ring_t *ring;
	flow_ring_table_t *flow_ring_table;
	flow_ring_node_t *flow_ring_node;

#ifdef BCMDMA64OSL
	dma_addr_t paddr;
#endif /* BCMDMA64OSL */

	ASSERT(prot->tx_metadata_offset == 0);

	if (dhd->flow_ring_table == NULL) {
		return BCME_NORESOURCE;
	}

	flowid = DHD_PKT_GET_FLOWID(PKTBUF);

	flow_ring_table = (flow_ring_table_t *)dhd->flow_ring_table;
	flow_ring_node = (flow_ring_node_t *)&flow_ring_table[flowid];

	ring = (msgbuf_ring_t *)flow_ring_node->prot_info;

#if defined(BCM_DHDHDR)
	if (DHDHDR_SUPPORT(dhd) &&
#ifdef BCM_NBUFF
		IS_SKBUFF_PTR(PKTBUF) &&
#endif /* BCM_NBUFF */
		TRUE) {
		ASSERT(skb_headroom(PKTBUF) >= DOT11_LLC_SNAP_HDR_LEN);
	}
#endif /* BCM_DHDHDR */

	DHD_GENERAL_LOCK(dhd, flags);

	/* Create a unique 32-bit packet id */
	pktid = DHD_NATIVE_TO_PKTID_RSV(dhd, prot->pktid_map_handle, PKTBUF);

#if defined(DHD_PCIE_PKTID)
	if (pktid == BCM_PKTID_INVALID) {
		DHD_ERROR(("%s: %s:%d Pktid pool depleted.\n",
			dhd_ifname(dhd, ifidx), __FUNCTION__, __LINE__));
		/*
		 * If we return error here, the caller would queue the packet
		 * again. So we'll just free the skb allocated in DMA Zone.
		 * Since we have not freed the original SKB yet the caller would
		 * requeue the same.
		 */
		goto err_no_res_pktfree;
	}
#endif /* DHD_PCIE_PKTID */

	/* Reserve space in the circular buffer */
	txp_wi_start =
		dhd_prot_alloc_ring_space(dhd, ring, 1, &alloced, FALSE);
	if (txp_wi_start == NULL) {
#if defined(DHD_PCIE_PKTID)
		/* Free up the PKTID. physaddr and pktlen will be garbage. */
		DHD_PKTID_TO_NATIVE(dhd, prot->pktid_map_handle, pktid,
			pa, pktlen, PKTTYPE_NO_CHECK);
#endif /* DHD_PCIE_PKTID */
		DHD_INFO(("%s:%d: HTOD Msgbuf Not available TxCount = %d\n",
			__FUNCTION__, __LINE__, prot->active_tx_count));
		goto err_no_res_pktfree;
	}

	/* Extract the data pointer and length information */
	pktdata = PKTDATA(dhd->osh, PKTBUF);
	pktlen  = PKTLEN(dhd->osh, PKTBUF);

	/* offset of ethderhdr in txpost is passed through flowring's flag field */
	txp_wi_pkthdr = (uint8 *)txp_wi_start + ring->item_misc;

	/* Ethernet header: Copy before we cache flush packet using DMA_MAP */
	bcopy(pktdata, txp_wi_pkthdr, ETHER_HDR_LEN);

	/* Construct SubFrame Header by inserting LLCSNAP */
	if (DHDHDR_SUPPORT(dhd)) {
		uint8 *s = pktdata;
		uint8 *d = pktdata - DOT11_LLC_SNAP_HDR_LEN;
		uint16 ethlen = pktlen - ETHER_HDR_LEN + DOT11_LLC_SNAP_HDR_LEN;
		uint16 ether_type = ((struct ether_header*)s)->ether_type;

		eacopy(s, d);
		eacopy(s + ETHER_ADDR_LEN, d + ETHER_ADDR_LEN);

		((uint16 *)(d))[6] = HTON16(ethlen);

		bcopy(llc_snap_hdr, d + ETHER_HDR_LEN, SNAP_HDR_LEN);

		if (IS_BRIDGE_TUNNEL(ether_type)) {
			((struct dot3_mac_llc_snap_header*)(d))->oui[2] =
				BRIDGE_TUNNEL_OUI2;
		}

		/* Include the LLC_SNAP into pkt data payload from headroom, for dma_map */
		pktdata -= DOT11_LLC_SNAP_HDR_LEN;
		pktlen += DOT11_LLC_SNAP_HDR_LEN;
	} else if (MACLLCOFFLOAD_SUPPORT(dhd)) {
		DHD_TRACE(("%s:d11 llc offload case, pktlen %d\n",
			dhd_ifname(dhd, ifidx), pktlen));
	} else {
		/* Extract the ethernet header and adjust the data pointer and length */
		pktdata += ETHER_HDR_LEN;
		pktlen -= ETHER_HDR_LEN;
	}

	/* Map the data pointer to a DMA-able address */
	/* Also, cache Flush including SubFrame Header */
	pa = DMA_MAP(dhd->osh, pktdata, pktlen, DMA_TX, PKTBUF, 0);

	if ((PHYSADDRHI(pa) == 0) && (PHYSADDRLO(pa) == 0)) {
		DHD_ERROR(("%s: Something really bad, unless 0 is a valid phyaddr\n",
			dhd_ifname(dhd, ifidx)));
		ASSERT(0);
	}

	/* No need to lock. Save the rest of the packet's metadata */
	DHD_NATIVE_TO_PKTID_SAVE(dhd, prot->pktid_map_handle, PKTBUF, pktid,
	    pa, pktlen, DMA_TX, PKTTYPE_DATA_TX);

#ifdef TXP_FLUSH_NITEMS
	if (ring->pend_items_count == 0) {
		ring->start_addr = txp_wi_start;
	}
	ring->pend_items_count++;
#endif /* TXP_FLUSH_NITEMS */

#if defined(BCM_PKTID_AUDIT_RING)
	DHD_PKTID_AUDIT(dhd, prot->pktid_map_handle, pktid,
		BCM_PKTID_DUPLICATE_ALLOC);
#endif /* BCM_PKTID_AUDIT_RING */

	/* Form the Tx descriptor message buffer */
	DHD_TRACE(("txpost: data_len %d, pktid 0x%04x\n", pktlen, pktid));

	/* Some common fields in legacy, cwi32 or cwi64 format */

	txp_flags  = BCMPCIE_PKT_FLAGS_FRAME_802_3;

	prio = (uint8)PKTPRIO(PKTBUF);

	/* Pass the actual eth data payload to the firmware */
	if (DHDHDR_SUPPORT(dhd)) {
#ifdef BCMDMA64OSL
		PHYSADDRTOULONG(pa, paddr);
		paddr += (ETHER_HDR_LEN + DOT11_LLC_SNAP_HDR_LEN);
		ULONGTOPHYSADDR(paddr, pa);
#else
		pa += (ETHER_HDR_LEN + DOT11_LLC_SNAP_HDR_LEN);
#endif /* BCMDMA64OSL */
		pktlen -= (ETHER_HDR_LEN + DOT11_LLC_SNAP_HDR_LEN);
	} else if (MACLLCOFFLOAD_SUPPORT(dhd)) {
#ifdef BCMDMA64OSL
		PHYSADDRTOULONG(pa, paddr);
		paddr += (ETHER_HDR_LEN);
		ULONGTOPHYSADDR(paddr, pa);
#else
		pa += (ETHER_HDR_LEN);
#endif /* BCMDMA64OSL */
		pktlen -= ETHER_HDR_LEN;
		DHD_TRACE(("txpost: pass actual data_len %d to fw, pktid 0x%04x\n",
			pktlen, pktid));
	}

	pktid = htol32(pktid);
	pktlen = htol16((uint16) pktlen);

	/* Compose the rest of the TxPost work item (etherhdr done) */
	switch (ring->item_type)
	{
		case MSGBUF_WI_WI64: /* Legacy Work item */
		{
			host_txbuf_post_t *wi64 = (host_txbuf_post_t *)txp_wi_start;
			wi64->cmn_hdr.msg_type = MSG_TYPE_TX_POST;
			wi64->cmn_hdr.request_id = pktid;
			wi64->cmn_hdr.if_id = ifidx;
			wi64->flags = txp_flags |
				(prio & 0x7) << BCMPCIE_PKT_FLAGS_PRIO_SHIFT;
			wi64->seg_cnt = 1;
			wi64->data_len = pktlen;
			HADDR64_LO_SET_HTOL(wi64->data_buf_haddr64, PHYSADDRLO(pa));
			HADDR64_HI_SET_HTOL(wi64->data_buf_haddr64, PHYSADDRHI(pa));
			// wi64->metadata_buf_len = htol16(0);
			// HADDR64_LO_SET_HTOL(wi64->metadata_buf_haddr64, 0);
			// HADDR64_HI_SET_HTOL(wi64->metadata_buf_haddr64, 0);
			break;
		}

		case MSGBUF_WI_CWI32:
		{
			hwa_txpost_cwi32_t *cwi32 = (hwa_txpost_cwi32_t *)txp_wi_start;
			cwi32->host_pktid = pktid;
#ifdef MLO_BCMC
			if (DHD_PKT_GET_MLO_BCMC(PKTBUF)) {
				uint16 bcmc_seqno = DHD_MLO_BCMC_PKTTAG_SEQ(PKTBUF);
				cwi32->u32[6] = BCM_CBF(cwi32->u32[6], HWA_TXPOST_FLOWOVRD);
				cwi32->u32[6] |= BCM_SBF(bcmc_seqno, HWA_TXPOST_FLOWOVRD);
				DHD_INFO(("dhd%d BCMCSEQ pktid:seq [0x%X:0x%X]\n",
					dhd->unit, pktid, bcmc_seqno));
				ASSERT(MLO_BCMC_SEQNO_ISVALID(bcmc_seqno));
			}
#endif /* MLO_BCMC */
			cwi32->u32[1] =
				BCM_SBF(ifidx, HWA_TXPOST_IFID)
				| BCM_SBF(prio, HWA_TXPOST_PRIO)
				// | BCM_SBF(0, HWA_TXPOST_COPY)
				| BCM_SBF(txp_flags, HWA_TXPOST_FLAGS)
				| BCM_SBF(pktlen, HWA_TXPOST_DATA_BUF_HLEN);
			cwi32->data_buf_haddr32 = htol32(PHYSADDRLO(pa));
			ASSERT(PHYSADDRHI(pa) == prot->host_physaddrhi);
			break;
		}

		case MSGBUF_WI_CWI64:
		{
			hwa_txpost_cwi64_t *cwi64 = (hwa_txpost_cwi64_t *)txp_wi_start;
			cwi64->host_pktid = pktid;
#ifdef MLO_BCMC
			if (DHD_PKT_GET_MLO_BCMC(PKTBUF)) {
				uint16 bcmc_seqno = DHD_MLO_BCMC_PKTTAG_SEQ(PKTBUF);
				cwi64->u32[7] = BCM_CBF(cwi64->u32[7], HWA_TXPOST_FLOWOVRD);
				cwi64->u32[7] |= BCM_SBF(bcmc_seqno, HWA_TXPOST_FLOWOVRD);
				DHD_INFO(("dhd%d BCMCSEQ pktid:seq [0x%X:0x%X]\n",
					dhd->unit, pktid, bcmc_seqno));
				ASSERT(MLO_BCMC_SEQNO_ISVALID(bcmc_seqno));
			}
#endif /* MLO_BCMC */
			cwi64->u32[1] =
				BCM_SBF(ifidx, HWA_TXPOST_IFID)
				| BCM_SBF(prio, HWA_TXPOST_PRIO)
				// | BCM_SBF(0, HWA_TXPOST_COPY)
				| BCM_SBF(txp_flags, HWA_TXPOST_FLAGS)
				| BCM_SBF(pktlen, HWA_TXPOST_DATA_BUF_HLEN);
			HADDR64_LO_SET_HTOL(cwi64->data_buf_haddr64, PHYSADDRLO(pa));
			HADDR64_HI_SET_HTOL(cwi64->data_buf_haddr64, PHYSADDRHI(pa));
			break;
		}

		default:
			DHD_ERROR(("%s: %s Invalid item_type %u\n",
				dhd_ifname(dhd, ifidx), __FUNCTION__,
				ring->item_type));
			ASSERT(0);

	} /* switch item_type */

	/* Update the write pointer in TCM & ring bell */
#ifdef TXP_FLUSH_NITEMS
	/* Flush if we have either hit the txp_threshold or if this msg is */
	/* occupying the last slot in the flow_ring - before wrap around.  */
	if ((ring->pend_items_count == prot->txp_threshold) ||
		((uint8 *) txp_wi_start == (uint8 *) DHD_RING_END_VA(ring))) {
		dhd_prot_txdata_write_flush(dhd, flowid, TRUE);
	}
#else
	/* update ring's WR index and ring doorbell to dongle */
	dhd_prot_flow_ring_write_complete(dhd, flow_ring_node, txp_wi_start, 1);

#endif

	prot->active_tx_count++;

	DHD_GENERAL_UNLOCK(dhd, flags);

	return BCME_OK;

err_no_res_pktfree:

	DHD_GENERAL_UNLOCK(dhd, flags);

	return BCME_NORESOURCE;

} /* dhd_prot_txdata */

/* called with a lock */
/** optimization to write "n" tx items at a time to ring */
void BCMFASTPATH
dhd_prot_txdata_write_flush(dhd_pub_t *dhd, uint16 flowid, bool in_lock)
{
#ifdef TXP_FLUSH_NITEMS
	unsigned long flags = 0;
	flow_ring_table_t *flow_ring_table;
	flow_ring_node_t *flow_ring_node;
	msgbuf_ring_t *ring;

	if (dhd->flow_ring_table == NULL) {
		return;
	}

	if (!in_lock) {
		DHD_GENERAL_LOCK(dhd, flags);
	}

	flow_ring_table = (flow_ring_table_t *)dhd->flow_ring_table;
	flow_ring_node = (flow_ring_node_t *)&flow_ring_table[flowid];
	ring = (msgbuf_ring_t *)flow_ring_node->prot_info;

	if (ring->pend_items_count) {
		/* update ring's WR index and ring doorbell to dongle */
		dhd_prot_flow_ring_write_complete(dhd, flow_ring_node, ring->start_addr,
			ring->pend_items_count);
		ring->pend_items_count = 0;
		ring->start_addr = NULL;
	}

	if (!in_lock) {
		DHD_GENERAL_UNLOCK(dhd, flags);
	}
#endif /* TXP_FLUSH_NITEMS */
}

#undef PKTBUF	/* Only defined in the above routine */

/** post a set of receive buffers to the dongle */
static void BCMFASTPATH
dhd_prot_return_rxbuf(dhd_pub_t *dhd, uint32 pktid, uint32 rxcnt)
{
	dhd_prot_t *prot = dhd->prot;
#if defined(DHD_LB_RXC)
	int elem_ix;
	uint32 *elem;
	bcm_workq_t *workq;

	workq = &prot->rx_compl_prod;

	/* Produce the work item */
	elem_ix = bcm_ring_prod(WORKQ_RING(workq), DHD_LB_WORKQ_SZ);
	if (elem_ix == BCM_RING_FULL) {
		DHD_ERROR(("%s LB RxCompl workQ is full\n", __FUNCTION__));
		ASSERT(0);
		return;
	}

	elem = WORKQ_ELEMENT(uint32, workq, elem_ix);
	*elem = pktid;

	smp_wmb();

	/* Sync WR index to consumer if the SYNC threshold has been reached */
	if (++prot->rx_compl_prod_sync >= DHD_LB_WORKQ_SYNC) {
		bcm_workq_prod_sync(workq);
		prot->rx_compl_prod_sync = 0;
	}

	DHD_INFO(("%s: rx_compl_prod pktid<%u> sync<%d>\n",
		__FUNCTION__, pktid, prot->rx_compl_prod_sync));

#endif /* DHD_LB_RXC */

	if (prot->rxbufpost >= rxcnt) {
		prot->rxbufpost -= rxcnt;
	} else {
		/* ASSERT(0); */
		prot->rxbufpost = 0;
	}

#if !defined(DHD_LB_RXC)
	if (prot->rxbufpost <= (prot->max_rxbufpost - RXBUFPOST_THRESHOLD)) {
		dhd_msgbuf_rxbuf_post(dhd, FALSE); /* alloc pkt ids */
	}
#endif /* !DHD_LB_RXC */
}

#ifdef DHD_PHY_REFRESH
/**
 * Called to move the data from a 'phy_refresh' iovar, which
 * doesn't fit in MSGBUF_IOCTL_MAX_RQSTLEN, into a custom
 * phy-refresh HME buffer.
 */
int
dhd_prot_ioctl_set_phyrefresh_buf(dhd_pub_t *dhd, int ifidx, wl_ioctl_t *ioc, void *buf, int len)
{
	int ret = BCME_OK;
	uint32 user_id = PCIE_IPC_HME_USER_RFRESH;
	dhd_hme_t * hme = &dhd->prot->hme;
	dhd_dma_buf_t * user_dma_buf;

	if (len <= 0) {
		ret = BCME_BUFTOOSHORT;
	} else if (hme == NULL) {
		DHD_ERROR(("%s: %s: ERROR: hme or user buf NULL\n",
			dhd_ifname(dhd, ifidx), __FUNCTION__));
		ret = BCME_NORESOURCE;
	} else {
		/* Get phy refresh HME entry */
		user_dma_buf = hme->user_dma_buf + user_id;
		DHD_TRACE(("dhd_prot_ioctl : RFRESH dhd_dma_buf:\n"));
		DHD_TRACE(("\t va: %p:\n", user_dma_buf->va));
		DHD_TRACE(("\t len: %d:\n", user_dma_buf->len));

		/* Error if userspace data doesnt fit in HME buffer */
		if (len > user_dma_buf->len) {
			DHD_ERROR(("%s: %s: ERROR: iovar buf %d > hme buf %d\n",
				dhd_ifname(dhd, ifidx), __FUNCTION__, len,
				user_dma_buf->len));
			ret = BCME_NORESOURCE;
		} else {
			uint8 * pBuf;
			/* Get Host addr of HME buffer */
			DHD_TRACE(("%s: %s: iovar sz %d < hme sz %d copy\n",
				dhd_ifname(dhd, ifidx), __FUNCTION__, len,
				user_dma_buf->len));
			pBuf = (uint8 *)user_dma_buf->va;

			/* Zero HME buf, then add userspace IOCTL data */
			DHD_TRACE(("%s: %s: RFRESH buf %p, zero and copy\n",
				dhd_ifname(dhd, ifidx), __FUNCTION__, pBuf));
			bzero(pBuf, user_dma_buf->len);
			memcpy(pBuf, (char *)buf, len); /* hme buf <- cpy <- ioctl buf */
			ret = BCME_OK;
		}
	}
	return ret;
}
#endif /* DHD_PHY_REFRESH */

/* called before an ioctl is sent to the dongle */
static int
dhd_prot_wlioctl_intercept(dhd_pub_t *dhd, int ifidx, wl_ioctl_t * ioc, void * buf, int len)
{
	int ret = BCME_OK;

#ifdef DHD_PHY_REFRESH
	if (ioc->cmd == WLC_SET_VAR && buf != NULL && !strcmp(buf, "phy_refresh")) {
		/* Copy phy-refresh IOVAR into the custom HME buffer */
		ret = dhd_prot_ioctl_set_phyrefresh_buf(dhd, ifidx, ioc, buf, len);
		if (ret != BCME_OK) {
			DHD_ERROR(("%s: %s: Error phy_refresh cmd %d returns %d\n",
				dhd_ifname(dhd, ifidx), __FUNCTION__, ioc->cmd, ret));
		}

		goto done;
	}
#else
	UNUSED_PARAMETER(len);
#endif /* DHD_PHY_REFRESH */

#if defined(MLO_IPC)
	if (dhd_is_mlo_ap(dhd)) {
		ret = dhd_mlo_ipc_wlioctl_intercept(dhd, ifidx, ioc, buf);
	}
#endif /* MLO_IPC */

#ifdef DHD_PHY_REFRESH
done:
#endif /* DHD_PHY_REFRESH */
	return ret;
}

/**
 * Use protocol to issue ioctl to dongle. Only one ioctl may be in transit.
 *
 * @param[out] buf  Contains output from dongle on function exit, is completely overwritten.
 */
int
dhd_prot_ioctl(dhd_pub_t *dhd, int ifidx, wl_ioctl_t *ioc, void *buf, int len)
{
	int ret = -1;
	uint8 action;
	char var_name[32] = {0};
#ifdef MLO_IPC
	uint8 retries = 0;
#endif /* MLO_IPC */

	if ((dhd->busstate == DHD_BUS_DOWN) || dhd->hang_was_sent) {
		DHD_ERROR(("%s: %s : bus is down. we have nothing to do\n",
			dhd_ifname(dhd, ifidx), __FUNCTION__));
		goto done;
	}

	if (dhd->busstate == DHD_BUS_SUSPENDING || dhd->busstate == DHD_BUS_SUSPENDED) {
		DHD_ERROR(("%s: %s : bus is suspended\n",
			dhd_ifname(dhd, ifidx), __FUNCTION__));
		goto done;
	}

	DHD_TRACE(("%s: Enter\n", __FUNCTION__));

	ASSERT(len <= WLC_IOCTL_MAXLEN);

	if (len > WLC_IOCTL_MAXLEN) {
		DHD_TRACE(("%s: %s: Error len %d > MAXLEN %d\n",
			dhd_ifname(dhd, ifidx), __FUNCTION__, len, WLC_IOCTL_MAXLEN));
		goto done;
	}

	action = ioc->set;

#ifdef MLO_IPC
wlioctl_intercept:
#endif /* MLO_IPC */
	ret = dhd_prot_wlioctl_intercept(dhd, ifidx, ioc, buf, len);

#if defined(MLO_IPC)
	if (ret == -ETIMEDOUT) {
		if (!dhd_os_rebooting) {
			DHD_ERROR(("%s: %s: cmd %d returns ETIMEDOUT\n", dhd_ifname(dhd, ifidx),
				__FUNCTION__, ioc->cmd));
		}
		goto done;
	}
#endif /* MLO_IPC */

	if (ret != BCME_OK) {
		dhd->dongle_error = ret;
		goto done;
	}

	if (buf != NULL && len > 0) {
		int name_len = MIN(len, (sizeof(var_name) - 1));
		/* var name in buf may be overwriten by dhd_msgbuf_query_ioctl */
		memcpy(var_name, (char*)buf, name_len);
		var_name[sizeof(var_name) -1] = '\0';
	}

	if (action & WL_IOCTL_ACTION_SET) {
		ret = dhd_msgbuf_set_ioctl(dhd, ifidx, ioc->cmd, buf, len, action);
	} else {
		ret = dhd_msgbuf_query_ioctl(dhd, ifidx, ioc->cmd, buf, len, action);
		if (ret > 0) {
			ioc->used = ret;
		}
	}

#ifdef MLO_IPC
	if ((ret == BCME_TRY_AGAIN) && (ioc->cmd == WLC_DOWN) &&
		(retries < BCM_MAX_ATTEMPT_TO_RETRY_IOVAR)) {

		DHD_ERROR(("%s: %s: cmd %d RETRY_AGAIN, retries[%d]\n",
			dhd_ifname(dhd, ifidx),	__FUNCTION__, ioc->cmd, retries));

		retries ++;
		goto wlioctl_intercept;
	}
#endif /* MLO_IPC */

	/* Too many programs assume ioctl() returns 0 on success */
	if (ret >= 0) {
		ret = 0;
	} else {
#ifndef DETAIL_DEBUG_LOG_FOR_IOCTL
		/*
		 * Avoid printing below error when "wl keys" is looping through every
		 * possible index (eg 1-1024) and key is not present.  Still return the
		 * error code for any applications that need it.
		 */
		if (ioc->cmd == WLC_GET_KEY && ret == BCME_BADKEYIDX) {
			dhd->dongle_error = ret;
			goto done;
		}
		/*
		 * BCME_BADADDR (-21) for sta_info is normal when a station has
		 * disassociated. The firmware returns BCME_BADADDR when the queried
		 * MAC address is not in its SCB table. Management daemons query all
		 * BSS indices for a departing client, generating hundreds of messages
		 * per second. Suppress entirely (no print at any level).
		 */
		if (((ioc->cmd == WLC_GET_VAR) || (ioc->cmd == WLC_SET_VAR)) &&
		    buf != NULL &&
		    (strcmp(var_name, "sta_info") == 0) && (ret == BCME_BADADDR)) {
			dhd->dongle_error = ret;
			goto done;
		}
		if (((ioc->cmd == WLC_GET_VAR) || (ioc->cmd == WLC_SET_VAR)) &&
		    buf != NULL &&
		    (ret == BCME_UNSUPPORTED) &&
		    ((strcmp(var_name, "mlo_enable") == 0) ||
		     (strcmp(var_name, "rrm_nbr_add_nbr") == 0) ||
		     (strcmp(var_name, "forced_inactive") == 0))) {
			dhd->dongle_error = ret;
			goto done;
		}
		if (((ioc->cmd == WLC_GET_VAR) || (ioc->cmd == WLC_SET_VAR)) && buf != NULL) {
			DHD_ERROR(("%s: %s: status ret value is %d iov=%s\n",
				dhd_ifname(dhd, ifidx), __FUNCTION__, ret, var_name));
		} else {
			DHD_ERROR(("%s: %s: status ret value is %d cmd=%d\n",
				dhd_ifname(dhd, ifidx), __FUNCTION__, ret, ioc->cmd));
		}
#endif /* !DETAIL_DEBUG_LOG_FOR_IOCTL */
		dhd->dongle_error = ret;
	}

done:
	return ret;
} /* dhd_prot_ioctl */

void
dhd_prot_ioctl_abort(dhd_pub_t * dhdp)
{
	dhd_prot_t *prot = dhdp->prot;

	ASSERT(dhdp->busstate == DHD_BUS_DOWN);

	/* higher layer may have ioctl pending */
	if (!prot->ioctl_state)
		return;

	prot->ioctl_resp_len = 0;
	prot->ioctl_status = BCME_NODEVICE;
	prot->ioctl_received = 1;
	dhd_os_ioctl_resp_wake(dhdp);
}

/** test / loopback */

int
dhdmsgbuf_lpbk_req(dhd_pub_t *dhd, uint len)
{
	unsigned long flags = 0;
	dhd_prot_t *prot = dhd->prot;
	uint16 alloced = 0;

	ioct_reqst_hdr_t *ioct_rqst;

	uint16 hdrlen = sizeof(ioct_reqst_hdr_t);
	uint16 msglen = len + hdrlen;
	msgbuf_ring_t *ring = &prot->h2dring_ctrl_subn;

	msglen = ALIGN_SIZE(msglen, DHD_MEM_ALIGNMENT_MIN);
	msglen = LIMIT_TO_MAX(msglen, MSGBUF_MAX_MSG_SIZE);

	DHD_GENERAL_LOCK(dhd, flags);

	ioct_rqst = (ioct_reqst_hdr_t *)
		dhd_prot_alloc_ring_space(dhd, ring, 1, &alloced, FALSE);

	if (ioct_rqst == NULL) {
		DHD_GENERAL_UNLOCK(dhd, flags);
		return 0;
	}

	{
		uint8 *ptr;
		uint16 i;

		ptr = (uint8 *)ioct_rqst;
		for (i = 0; i < msglen; i++) {
			ptr[i] = i % 256;
		}
	}

	/* Common msg buf hdr */
	ioct_rqst->msg.epoch = ring->seqnum % H2D_EPOCH_MODULO;
	ring->seqnum++;

	ioct_rqst->msg.msg_type = MSG_TYPE_LOOPBACK;
	ioct_rqst->msg.if_id = 0;

	bcm_print_bytes("LPBK REQ: ", (uint8 *)ioct_rqst, msglen);

	/* update ring's WR index and ring doorbell to dongle */
	dhd_prot_ring_write_complete(dhd, ring, ioct_rqst, 1);
	DHD_GENERAL_UNLOCK(dhd, flags);

	return 0;
}

/** test / loopback */
void
dmaxfer_free_dmaaddr(dhd_pub_t *dhd, dhd_dmaxfer_t *dmaxfer)
{
	dhd_dma_buf_free(dhd, &dmaxfer->src_dma_buf, "dmaxfer_src");
	dhd_dma_buf_free(dhd, &dmaxfer->dst_dma_buf, "dmaxfer_dst");
}

/** test / loopback */
int
dmaxfer_prepare_dmaaddr(dhd_pub_t *dhd, uint len,
	uint srcdelay, uint destdelay, dhd_dmaxfer_t *dmaxfer)
{
	uint i;

	/* First free up existing buffers */
	dmaxfer_free_dmaaddr(dhd, dmaxfer);

	if (dhd_dma_buf_alloc(dhd, &dmaxfer->src_dma_buf, "dmaxfer_src",
	                      len, DHD_MEM_ALIGN_BITS_MIN)) {
		return BCME_NOMEM;
	}

	if (dhd_dma_buf_alloc(dhd, &dmaxfer->dst_dma_buf, "dmaxfer_dst",
	                      len + 8, DHD_MEM_ALIGN_BITS_MIN)) {
		dhd_dma_buf_free(dhd, &dmaxfer->src_dma_buf, "dmaxfer_src");
		return BCME_NOMEM;
	}

	dmaxfer->len = len;

	/* Populate source with a pattern */
	for (i = 0; i < dmaxfer->len; i++) {
		((uint8*)dmaxfer->src_dma_buf.va)[i] = i % 256;
	}
	OSL_CACHE_FLUSH(dhd->osh, dmaxfer->src_dma_buf.va, dmaxfer->len);

	dmaxfer->srcdelay = srcdelay;
	dmaxfer->destdelay = destdelay;

	return BCME_OK;
} /* dmaxfer_prepare_dmaaddr */

static void
dhd_msgbuf_dmaxfer_process(dhd_pub_t *dhdp, void *msg)
{
	dhd_dmaxfer_t *dmaxfer = &dhdp->prot->dmaxfer;

	OSL_CACHE_INV(dhdp->osh, dmaxfer->dst_dma_buf.va, dmaxfer->len);

	if (dmaxfer->src_dma_buf.va && dmaxfer->dst_dma_buf.va) {
		if (memcmp(dmaxfer->src_dma_buf.va, dmaxfer->dst_dma_buf.va, dmaxfer->len)) {
			bcm_print_bytes("XFER SRC: ", dmaxfer->src_dma_buf.va, dmaxfer->len);
			bcm_print_bytes("XFER DST: ", dmaxfer->dst_dma_buf.va, dmaxfer->len);
		} else {
			DHD_INFO(("DMA successful\n"));
		}
	}
	dmaxfer_free_dmaaddr(dhdp, dmaxfer);
	dmaxfer->in_progress = FALSE;
}

/** Test functionality.
 * Transfers bytes from host to dongle and to host again using DMA
 * This function is not reentrant, as prot->dmaxfer.in_progress is not protected
 * by a spinlock.
 */
int
dhdmsgbuf_dmaxfer_req(dhd_pub_t *dhd, uint len, uint srcdelay, uint destdelay)
{
	unsigned long flags = 0;
	int ret = BCME_OK;
	pcie_dma_xfer_params_t *dmap;
	uint32 dmaxfer_len = LIMIT_TO_MAX(len, DHD_DMAXFER_LEN_LIMIT);
	uint16 alloced = 0;
	msgbuf_ring_t *ring = &dhd->prot->h2dring_ctrl_subn;
	dhd_dmaxfer_t *dmaxfer = &dhd->prot->dmaxfer;

	if (dmaxfer->in_progress) {
		DHD_ERROR(("DMA is in progress...\n"));
		return ret;
	}

	dmaxfer->in_progress = TRUE;
	if ((ret = dmaxfer_prepare_dmaaddr(dhd, dmaxfer_len, srcdelay, destdelay,
	        dmaxfer)) != BCME_OK) {
		dmaxfer->in_progress = FALSE;
		return ret;
	}

	DHD_GENERAL_LOCK(dhd, flags);

	dmap = (pcie_dma_xfer_params_t *)
		dhd_prot_alloc_ring_space(dhd, ring, 1, &alloced, FALSE);

	if (dmap == NULL) {
		dmaxfer_free_dmaaddr(dhd, dmaxfer);
		dmaxfer->in_progress = FALSE;
		DHD_GENERAL_UNLOCK(dhd, flags);
		return BCME_NOMEM;
	}

	/* Common msg buf hdr */
	dmap->cmn_hdr.msg_type = MSG_TYPE_LPBK_DMAXFER;
	dmap->cmn_hdr.request_id = htol32(DHD_FAKE_PKTID);
	dmap->cmn_hdr.epoch = ring->seqnum % H2D_EPOCH_MODULO;
	ring->seqnum++;

	dmap->host_input_buf_addr.high = htol32(PHYSADDRHI(dmaxfer->src_dma_buf.pa));
	dmap->host_input_buf_addr.low  = htol32(PHYSADDRLO(dmaxfer->src_dma_buf.pa));
	dmap->host_ouput_buf_addr.high = htol32(PHYSADDRHI(dmaxfer->dst_dma_buf.pa));
	dmap->host_ouput_buf_addr.low  = htol32(PHYSADDRLO(dmaxfer->dst_dma_buf.pa));
	dmap->xfer_len = htol32(dmaxfer->len);
	dmap->srcdelay = htol32(dmaxfer->srcdelay);
	dmap->destdelay = htol32(dmaxfer->destdelay);

	/* update ring's WR index and ring doorbell to dongle */
	dhd_prot_ring_write_complete(dhd, ring, dmap, 1);
	DHD_GENERAL_UNLOCK(dhd, flags);

	DHD_ERROR(("DMA Started...\n"));

	return BCME_OK;
} /* dhdmsgbuf_dmaxfer_req */

/**
 * Called in the process of 'getting' an iovar or ioctl from the dongle
 *
 * @param buf[inout] Carries e.g. iovar name on function entry
 */
static int
dhd_msgbuf_query_ioctl(dhd_pub_t *dhd, int ifidx, uint cmd, void *buf, uint len, uint8 action)
{
	int ret = 0;
	dhd_prot_t *prot = dhd->prot;

	DHD_TRACE(("%s: Enter cmd=%d len=%d action=%d\n", __FUNCTION__, cmd, len, action));

	/* Respond "bcmerror" and "bcmerrorstr" with local cache */
	if (cmd == WLC_GET_VAR && buf)
	{
		if (!strcmp((char *)buf, "bcmerrorstr"))
		{
			strlcpy((char *)buf, bcmerrorstr(dhd->dongle_error),
				MIN(BCME_STRLEN, len));
			goto done;
		}
		else if (!strcmp((char *)buf, "bcmerror"))
		{
			*(int *)buf = dhd->dongle_error;
			goto done;
		}
	}

	if (prot->cur_ioctlresp_bufs_posted) {
		ret = dhd_fwd_ioct_reqst(dhd, (uint16)len, cmd, buf, ifidx);

		DHD_CTL(("query_ioctl: ACTION %d ifdix %d cmd %d len %d\n",
			action, ifidx, cmd, len));

		if (ret == BCME_OK) {
			prot->cur_ioctlresp_bufs_posted--;
			/* wait for IOCTL completion message from dongle and get first fragment */
			ret = dhd_msgbuf_wait_ioctl_cmplt(dhd, len, buf);
		}
	} else {
		ret = -EIO;
	}

	dhd_msgbuf_rxbuf_post_ioctlresp_bufs(dhd);

done:
	return ret;
}

/**
 * Waits for IOCTL completion message from the dongle and copies this into caller provided parameter
 * 'buf'. In case of a WLC_GET_VAR, the variable name in 'buf' on function entry is not preserved.
 *
 * @param[out]  buf  Overwritten from the start with dongle output.
 */
static int
dhd_msgbuf_wait_ioctl_cmplt(dhd_pub_t *dhd, uint32 len, void *buf)
{
	dhd_prot_t *prot = dhd->prot;
	int timeleft;
	unsigned long flags = 0;
	int ret = 0;

	DHD_TRACE(("%s: Enter\n", __FUNCTION__));

	if (dhd->dongle_reset) {
		ret = -EIO;
		goto out;
	}

	timeleft = dhd_os_ioctl_resp_wait(dhd, &prot->ioctl_received);
	if (timeleft == 0) {
		if (dhd_os_rebooting) {
			ret = -ETIMEDOUT;
			goto out;
		}
		dhd->rxcnt_timeout++;
		dhd->rx_ctlerrs++;
		DHD_ERROR(("%s: resumed on timeout rxcnt_timeout %d [state %02x xtid %d] "
			"busstate %d h2d_ctrl_sub [rd=%d wr=%d] d2h_ctrl_cpl [rd=%d wr=%d]\n",
			__FUNCTION__, dhd->rxcnt_timeout, prot->ioctl_state,
			prot->ioctl_trans_id, dhd->busstate,
			prot->h2dring_ctrl_subn.rd, prot->h2dring_ctrl_subn.wr,
			prot->d2hring_ctrl_cpln.rd, prot->d2hring_ctrl_cpln.wr));
		if (dhd->busstate != DHD_BUS_DOWN) {
			dhd_bus_intr_reenable(dhd->bus);
		}
		if (dhd->rxcnt_timeout > MAX_CNTL_RX_TIMEOUT) {
			DHD_ERROR(("%s: timeout > MAX_CNTL_RX_TIMEOUT\n", __FUNCTION__));
#if defined(DHD_DEBUG)
			/* Attempt to trigger a dongle trap and collect the crash dumps.
			 * The halt command can work only if the dongle CPU is still alive.
			 * A sysmem dump would be triggered at the next timeout if
			 * the dongle CPU hanged.
			 */
			if (!dhd->halt_db_sent) {
				DHD_ERROR(("%s: send bus:halt command\n", __FUNCTION__));
				dhd_bus_console_in(dhd, "halt", strlen("halt"));
				dhd->halt_db_sent = TRUE;
				ret = -ETIMEDOUT;
				goto out;
			}
#endif /* DHD_DEBUG */
			if (!dhd->dongle_trap_occured) {
				DHD_ERROR(("%s: schedule dhd_schedule_trap_log_dump\n",
					__FUNCTION__));
				dhd->dongle_trap_occured = TRUE;
				dhd->busstate = DHD_BUS_DOWN;
				dhd_schedule_trap_log_dump(dhd, FWTRAP_DUMP_SRAM_ONLY);
			}
		}
		ret = -ETIMEDOUT;
		goto out;
	} else {
		dhd->rxcnt_timeout = 0;
		dhd->rx_ctlpkts++;
		DHD_CTL(("%s: ioctl resp resumed, got %d\n",
			__FUNCTION__, prot->ioctl_resp_len));
	}

	if (dhd->dongle_trap_occured) {
		DHD_ERROR(("%s: TRAP occurred!!\n", __FUNCTION__));
		ret = -EREMOTEIO;
		goto out;
	}

	if (prot->ioctl_resp_len > len) {
		prot->ioctl_resp_len = (uint16)len;
	}
	if (buf) {
		bcopy(prot->ioctl_resp_dma_buf.va, buf, prot->ioctl_resp_len);
	}

	ret = (int)(prot->ioctl_status);
out:
	DHD_GENERAL_LOCK(dhd, flags);
	prot->ioctl_state = 0;
	prot->ioctl_resp_len = 0;
	prot->ioctl_received = 0;
	DHD_GENERAL_UNLOCK(dhd, flags);
#if defined(MLO_IPC)
	if (dhd_is_mlo_ap(dhd)) {
		dhd_mlo_ipc_update_suspend_state(dhd);
	}
#endif /* MLO_IPC */

	return ret;
} /* dhd_msgbuf_wait_ioctl_cmplt */

/** Sends an ioctl/iovar to the dongle */
int
dhd_msgbuf_set_ioctl(dhd_pub_t *dhd, int ifidx, uint cmd, void *buf, uint len, uint8 action)
{
	int ret = 0;
	dhd_prot_t *prot = dhd->prot;

	DHD_TRACE(("%s: Enter\n", __FUNCTION__));

	if (dhd->busstate == DHD_BUS_DOWN) {
		DHD_ERROR(("%s: %s : bus is down. we have nothing to do\n",
			dhd_ifname(dhd, ifidx), __FUNCTION__));
		return -EIO;
	}

	/* don't talk to the dongle if fw is about to be reloaded */
	if (dhd->hang_was_sent) {
		DHD_ERROR(("%s: %s: HANG was sent up earlier. Not talking to the chip\n",
			dhd_ifname(dhd, ifidx), __FUNCTION__));
		return -EIO;
	}

	/* Fill up msgbuf for ioctl req */
	if (prot->cur_ioctlresp_bufs_posted) {
		ret = dhd_fwd_ioct_reqst(dhd, (uint16)len, cmd, buf, ifidx);

		DHD_CTL(("ACTION %d ifdix %d cmd %d len %d\n",
			action, ifidx, cmd, len));

		if (ret == BCME_OK) {
			prot->cur_ioctlresp_bufs_posted--;
			ret = dhd_msgbuf_wait_ioctl_cmplt(dhd, len, buf);
		}
	} else {
		ret = -EIO;
	}

	dhd_msgbuf_rxbuf_post_ioctlresp_bufs(dhd);

	return ret;
}

/** Called by upper DHD layer. Check for and handle local prot-specific iovar commands */
int
dhd_prot_iovar_op(dhd_pub_t *dhd, const char *name,
	void *params, int plen, void *arg, int len, bool set)
{
	return BCME_UNSUPPORTED;
}

/** Add prot dump output to a buffer */
void
dhd_prot_dump(dhd_pub_t *dhd, struct bcmstrbuf *b)
{
	dhd_prot_t *prot = dhd->prot;
	msgbuf_ring_t *rx_cpln;
	uint32 i;
	bool all_flowrings_ok = TRUE;
	int16 first_flr = -1, last_flr = -1;
	uint16 max_h2d_rings, max_d2h_rings, ring_cnt;

#if defined(BCM_ROUTER)
#if !defined(CMWIFI)
	bcm_bprintf(b, "DHD Router: 3GMAC forwarding mode\n");
#else
	bcm_bprintf(b, "DHD Router: 1GMAC HotBRC forwarding mode\n");
#endif /* ! CMWIFI */
#endif /* BCM_ROUTER */

#if defined(BCM_DHDHDR) && defined(PCIE_FULL_DONGLE)
	if (DHDHDR_SUPPORT(dhd))
		bcm_bprintf(b, "DHDHDR supported\n");
#endif
	bcm_bprintf(b,
		"WI Format: haddr64=%u physaddrhi=0x%08x"
		" TxP=%u,%u RxP=%u,%u TxC=%u,%u",
		prot->use_haddr64, prot->host_physaddrhi,
		prot->txpost_item_type, prot->txpost_item_size,
		prot->h2dring_rxp_subn.item_type, prot->h2dring_rxp_subn.item_size,
		prot->d2hring_tx_cpln.item_type, prot->d2hring_tx_cpln.item_size);

	FOREACH_RING_IN_D2HRING_RX_CPLN(prot, rx_cpln, i) {
		bcm_bprintf(b, " RxC%d=%u,%u", i, rx_cpln->item_type, rx_cpln->item_size);
	}
#ifdef BCM_PCAP
	if (prot->h2d_pcap_subn) {
		bcm_bprintf(b, " PCAP-Post=%u,%u", prot->h2d_pcap_subn->item_type,
			prot->h2d_pcap_subn->item_size);
	}
	if (prot->d2h_pcap_cpln) {
		bcm_bprintf(b, " PCAP-Cpl=%u,%u", prot->d2h_pcap_cpln->item_type,
			prot->d2h_pcap_cpln->item_size);
	}
#endif /* BCM_PCAP */
#ifdef BCM_HMO_EVENT_RING
	if (prot->d2h_hmo_event_cpln) {
		bcm_bprintf(b, " HMOEvt-Cpl=%u,%u", prot->d2h_hmo_event_cpln->item_type,
			prot->d2h_hmo_event_cpln->item_size);
	}
#endif /* BCM_HMO_EVENT_RING */
	bcm_bprintf(b, "\n");

#if defined(PCIE_D2H_SYNC)
	if (dhd->d2h_sync_mode & PCIE_IPC_FLAGS_D2H_SYNC_SEQNUM)
		bcm_bprintf(b, "D2H SYNC: SEQNUM:");
	else if (dhd->d2h_sync_mode & PCIE_IPC_FLAGS_D2H_SYNC_XORCSUM)
		bcm_bprintf(b, "D2H SYNC: XORCSUM:");
	else
		bcm_bprintf(b, "D2H SYNC: NONE:");
	bcm_bprintf(b, " d2h_sync_wait max<%lu> tot<%lu>\n",
		prot->d2h_sync_wait_max, prot->d2h_sync_wait_tot);
#endif  /* PCIE_D2H_SYNC */

	bcm_bprintf(b, "Dongle DMA Indices: h2d %d  d2h %d index size %d bytes\n",
		DMA_INDX_ENAB(dhd->dma_h2d_ring_upd_support),
		DMA_INDX_ENAB(dhd->dma_d2h_ring_upd_support),
		prot->rw_index_sz);

	/* dump ring map. sanity check flowrings (but don't print!) */
	max_h2d_rings = dhd_bus_max_h2d_rings(dhd->bus);
	max_d2h_rings = dhd_bus_max_d2h_rings(dhd->bus);
	ring_cnt = max_h2d_rings + max_d2h_rings;

	bcm_bprintf(b, "Ring map: count %d (H2D:%u D2H:%u) offset cnt %d\n",
		prot->ringmap.ring_count, max_h2d_rings, max_d2h_rings,
		prot->ringmap.d2h_offset_count);
	bcm_bprintf(b, "\tName\t\tRing ID\t\tDir\tDMA Idx Offset\tFlowID\n");
	for (i = 0; i < ring_cnt; i++) {
		ring_map_t * map = &prot->ringmap.map[i];
		bool flowring_ok;
		if (map->type != TXPOST_FLOWRING) {
			bcm_bprintf(b, "%s\t%8s\t%d\t\t%s\t%d\t\t%d\n",
				RING_TYPE_VALID(map->type) ? "" : "uninit",
				map->name, i,
				RING_DIR_STR(map->dir),
				map->dma_idx_offset,
				map->flowid);
		} else {
			if (first_flr < 0) {
				first_flr = i;
			}
			last_flr = i;
			flowring_ok = RING_DIR_VALID(map->dir) &&
				(map->flowid == i - BCMPCIE_D2H_COMMON_MSGRINGS) &&
				(map->dma_idx_offset == map->flowid);
			if (! flowring_ok) {
				all_flowrings_ok = FALSE;
				bcm_bprintf(b, "BAD FLOWRING: %8s\t%5d\t\t%s\t%5d\t\t%d\n",
					map->name, i,
					RING_DIR_STR(map->dir),
					map->dma_idx_offset,
					map->flowid);
			}
		}
	}
	if (all_flowrings_ok) {
		bcm_bprintf(b, "All flowrings %d - %d OK\n", first_flr, last_flr);
	}
#if defined(BCM_DHD_RUNNER)
	dhd_runner_do_iovar(dhd->runner_hlp, DHD_RNR_IOVAR_DUMP, 0, (char*)b, b->size);
#endif
}

/* Update local copy of dongle statistics */
void
dhd_prot_dstats(dhd_pub_t *dhd)
{
	return;
}

/**
 * If exactly_nitems is true, this function will allocate space for nitems or fail
 * If exactly_nitems is false, this function will allocate space for nitems or less
 */
static void * BCMFASTPATH
dhd_prot_alloc_ring_space(dhd_pub_t *dhd, msgbuf_ring_t *ring,
	uint16 nitems, uint16 * alloced, bool exactly_nitems)
{
	void * ret_buf;

	/* Alloc space for nitems in the ring */
	ret_buf = dhd_prot_get_ring_space(ring, nitems, alloced, exactly_nitems);

	if (ret_buf == NULL) {
		/* if alloc failed , invalidate cached read ptr */
		if (DMA_INDX_ENAB(dhd->dma_d2h_ring_upd_support)) {
			ring->rd = dhd_prot_dma_indx_get(dhd, H2D_DMA_INDX_RD_UPD, ring->id);
		} else {
			dhd_bus_cmn_readshared(dhd->bus, &(ring->rd), RING_RD_UPD, ring->id);
		}

		/* Try allocating once more */
		ret_buf = dhd_prot_get_ring_space(ring, nitems, alloced, exactly_nitems);

		if (ret_buf == NULL) {
			DHD_INFO(("%s: Ring space not available\n", ring->name));
			return NULL;
		}
	}

	/* Return alloced space */
	return ret_buf;
}

/**
 * Non inline ioct request.
 * Form a ioctl request first as per ioctptr_reqst_hdr_t header in the circular buffer
 * Form a separate request buffer where a 4 byte cmn header is added in the front
 * buf contents from parent function is copied to remaining section of this buffer
 *
 * Then forwards this request towards the dongle.
 *
 * @param[in] buf  buffer
 */
static int
dhd_fwd_ioct_reqst(dhd_pub_t *dhd, uint16 len, uint cmd, void* buf, int ifidx)
{
	dhd_prot_t *prot = dhd->prot;
	ioctl_req_msg_t *ioctl_req_msg;
	void * ioct_buf;	/* For ioctl payload */
	uint16  rqstlen, resplen;
	unsigned long flags = 0;
	uint16 alloced = 0;
	msgbuf_ring_t *ring = &prot->h2dring_ctrl_subn;

	rqstlen = len;
	resplen = len;

	/* Limit ioct request to MSGBUF_MAX_MSG_SIZE bytes including hdrs */
	/* 8K allocation of dongle buffer fails */
	/* dhd doesnt give separate input & output buf lens */
	/* so making the assumption that input length can never be more than 2.5k */
	rqstlen = MIN(rqstlen, MSGBUF_IOCTL_MAX_RQSTLEN(dhd->bus->pcie_ipc_revision));

	if (rqstlen < len) {
		DHD_TRACE(("%s: %s: Warning: rqstlen %d cut to %d\n",
			dhd_ifname(dhd, ifidx), __FUNCTION__, len, rqstlen));
	}

	DHD_GENERAL_LOCK(dhd, flags);

	if (prot->ioctl_state) {
		DHD_CTL(("pending ioctl %02x\n", prot->ioctl_state));
		DHD_GENERAL_UNLOCK(dhd, flags);
		return BCME_BUSY;
	} else {
		prot->ioctl_state = MSGBUF_IOCTL_ACK_PENDING | MSGBUF_IOCTL_RESP_PENDING;
	}

	/* Request for cbuf space */
	ioctl_req_msg = (ioctl_req_msg_t*)
		dhd_prot_alloc_ring_space(dhd, ring, 1, &alloced, FALSE);
	if (ioctl_req_msg == NULL) {
		DHD_ERROR(("%s: couldn't allocate space on msgring to send ioctl request\n",
			dhd_ifname(dhd, ifidx)));
		prot->ioctl_state = 0;
		DHD_GENERAL_UNLOCK(dhd, flags);
		return -1;
	}

	/* Common msg buf hdr */
	ioctl_req_msg->cmn_hdr.msg_type = MSG_TYPE_IOCTLPTR_REQ;
	ioctl_req_msg->cmn_hdr.if_id = (uint8)ifidx;
	ioctl_req_msg->cmn_hdr.flags = 0;
	ioctl_req_msg->cmn_hdr.request_id = htol32(DHD_IOCTL_REQ_PKTID);
	ioctl_req_msg->cmn_hdr.epoch = ring->seqnum % H2D_EPOCH_MODULO;
	ring->seqnum++;

	ioctl_req_msg->cmd = htol32(cmd);
	ioctl_req_msg->output_buf_len = htol16(resplen);
	prot->ioctl_trans_id++;
	ioctl_req_msg->trans_id = prot->ioctl_trans_id;

	/* populate ioctl buffer info */
	ioctl_req_msg->input_buf_len = htol16(rqstlen);
	ioctl_req_msg->host_input_buf_addr.high
		= htol32(PHYSADDRHI(prot->ioctl_rqst_dma_buf.pa));
	ioctl_req_msg->host_input_buf_addr.low
		= htol32(PHYSADDRLO(prot->ioctl_rqst_dma_buf.pa));
	/* copy ioctl payload */
	ioct_buf = (void *) prot->ioctl_rqst_dma_buf.va;

	if (buf) {
		memcpy(ioct_buf, buf, len); /* ioct_buf <- cpy <- buf */
	}

	OSL_CACHE_FLUSH(dhd->osh, (void *) prot->ioctl_rqst_dma_buf.va, len);

	if (!ISALIGNED(ioct_buf, DHD_MEM_ALIGNMENT_MIN)) {
		DHD_ERROR(("host ioct address unaligned !!!!!\n"));
	}

	DHD_CTL(("submitted IOCTL request request_id %d, cmd %d, output_buf_len %d, tx_id %d\n",
		ioctl_req_msg->cmn_hdr.request_id, cmd, ioctl_req_msg->output_buf_len,
		ioctl_req_msg->trans_id));

	/* update ring's WR index and ring doorbell to dongle */
	dhd_prot_ring_write_complete(dhd, ring, ioctl_req_msg, 1);
	DHD_GENERAL_UNLOCK(dhd, flags);

	return BCME_OK;
} /* dhd_fwd_ioct_reqst */

/* Initialize a 'ring map' table entry.
 *
 * Sets up the mappings of ring id's, flowids and DMA RD/WR array indices.
 */
static int
dhd_prot_ring_map_init(dhd_pub_t *dhd, msgbuf_ring_params_t *params)
{
	dhd_prot_t *prot = dhd->prot;
	ring_map_t *map;
	int err;
	uint16 ringid = 0, dma_offset = 0;

	ASSERT(prot->ringmap.map);
	ASSERT(params->ringid < MAX_DHD_RINGS);

	if (params->ringid >= MAX_DHD_RINGS) {
		DHD_ERROR(("wl%d: error bad ring id %d\n", dhd->unit, params->ringid));
		return  BCME_ERROR;
	}

	if (params->ring_type == DYNAMIC) {
		err = dhd_dynamic_ring_alloc(dhd, params->ring_dir, &ringid, &dma_offset);
		if (err != BCME_OK) {
			DHD_ERROR(("wl%d: error: alloc dynamic ring %s fail: %d\n",
				dhd->unit, params->name, err));
			return err;
		}
		params->ringid = ringid;
	}

	ringid = params->ringid;

	if (! RING_DIR_VALID(params->ring_dir)) {
		DHD_ERROR(("%s: error: ringid %d must be D2H or H2D\n", __FUNCTION__, ringid));
		ASSERT(0);
		return BCME_ERROR;
	}
	if (! RING_TYPE_VALID(params->ring_type)) {
		DHD_ERROR(("%s: error: ring type %d invalid\n", __FUNCTION__, params->ring_type));
		ASSERT(0);
		return BCME_ERROR;
	}
	if (params->ring_type == COMMON) {
		ASSERT(params->ringid < BCMPCIE_COMMON_MSGRINGS);
	}

	map = &prot->ringmap.map[ringid];

	/* initialize the ring's map info */
	map->type     = params->ring_type;
	map->dir      = params->ring_dir;
	strlcpy(map->name, params->name, RING_NAME_MAX_LENGTH);

	if (params->ring_type == TXPOST_FLOWRING) {
		/* H2D TX Post Flowring */
		ASSERT(map->dir == H2D);
		STATIC_ASSERT(BCMPCIE_COMMON_MSGRINGS ==
				(BCMPCIE_H2D_COMMON_MSGRINGS + BCMPCIE_D2H_COMMON_MSGRINGS));
		/* start at BCMPCIE_H2D_COMMON_MSGRINGS */
		map->flowid = ringid - BCMPCIE_D2H_COMMON_MSGRINGS;
	} else {
		/* flowid only applies to flowrings */
		map->flowid = 0;
	}
	/* host to dongle ring */
	if (params->ring_dir == H2D) {
		switch (params->ring_type) {
		case TXPOST_FLOWRING:
			/* H2D TX Post Flowring, flowid = dma idx offset */
			map->dma_idx_offset = map->flowid;
			break;
		case DYNAMIC:
			/* Use dma_offset returned from dhd_dynamic_ring_alloc */
			map->dma_idx_offset = dma_offset;
			break;
		case COMMON:
			map->dma_idx_offset = ringid;
			break;
		default:
			/* already handled */
			break;
		}
	/* dongle to host ring */
	} else if (params->ring_dir == D2H) {
		/* handle common D2H msg rings (RxCpl, TxCpl, Ctrl Cpl) */
		switch (params->ring_type) {
		case COMMON:
			map->dma_idx_offset = ringid - BCMPCIE_H2D_COMMON_MSGRINGS;
			break;
		case DYNAMIC:
			ASSERT(ringid > prot->max_h2d_rings);
			map->dma_idx_offset = dma_offset;
			break;
		default:
			/* already handled */
			break;
		}
		prot->ringmap.d2h_offset2ring[map->dma_idx_offset] = ringid;
	} else {
		/* already handled */
	}

	DHD_INFO(("%s: ringid %d dir:%d type:%s flowid %d offset %d\n",
		__FUNCTION__, ringid, map->dir, RING_TYPE_STR(map->type), map->flowid,
		map->dma_idx_offset));

	return BCME_OK;
}

/**
 * dhd_prot_ring_alloc - Initialize the msgbuf_ring object and attach a
 * DMA-able buffer to it. The ring is NOT tagged as inited until all the ring
 * information is posted to the dongle.
 *
 * returns BCME_OK=0 on success
 * returns non-zero negative error value on failure.
 */
static int
dhd_prot_ring_alloc(dhd_pub_t *dhd, msgbuf_ring_t *ring, msgbuf_ring_params_t *params)
{
	int dma_buf_alloced = BCME_NOMEM;
	uint32 dma_buf_len = params->max_items * params->item_size;
	dhd_prot_t *prot = dhd->prot;
	int err;

	ASSERT(ring);
	ASSERT(params->name);
	ASSERT(params->item_type <= MSGBUF_WI_AEWI32);

	if (params->ring_type == TXPOST_FLOWRING) {
		// offset of ethhdr
		ASSERT((params->item_misc != 0) && (params->item_misc < params->item_size));
	}
	if (params->ringid == BCMPCIE_H2D_MSGRING_RXPOST_SUBMIT) {
		// lr_shift by 0 or 2
		ASSERT((params->item_misc == 0) || (params->item_misc == 2));
	}

	/* Init name */
	strlcpy(ring->name, params->name, RING_NAME_MAX_LENGTH);

	ring->item_type = params->item_type;
	ring->item_size = params->item_size;
	ring->max_items = params->max_items;
	ring->item_misc = params->item_misc;

	if ((err = dhd_prot_ring_map_init(dhd, params)) != BCME_OK) {
		DHD_ERROR(("Failure to allocate %s ring\n", params->name));
		return BCME_ERROR;
	}

	/* Dynamic ring's ring id is written to params by dhd_prot_ring_map_init() */
	ring->id = params->ringid;

	/* A contiguous space may be reserved for all flowrings */
	if (params->ring_type == TXPOST_FLOWRING && (prot->flowrings_dma_buf.va)) {
		/* Carve out from the contiguous DMA-able flowring buffer */
		uint32 base_offset;

		dhd_dma_buf_t *dma_buf = &ring->dma_buf;
		dhd_dma_buf_t *rsv_buf = &prot->flowrings_dma_buf;
		base_offset = (DHD_RINGID_TO_FLOWID(prot, params->ringid) -
			BCMPCIE_H2D_COMMON_MSGRINGS) * dma_buf_len;

		ASSERT(base_offset + dma_buf_len <= rsv_buf->len);

		dma_buf->len = dma_buf_len;
		dma_buf->va = (void *)((uintptr)rsv_buf->va + base_offset);
		PHYSADDRHISET(dma_buf->pa, PHYSADDRHI(rsv_buf->pa));
		PHYSADDRLOSET(dma_buf->pa, PHYSADDRLO(rsv_buf->pa) + base_offset);

		/* On 64bit, contiguous space may not span across 0x00000000FFFFFFFF */
		ASSERT(PHYSADDRLO(dma_buf->pa) >= PHYSADDRLO(rsv_buf->pa));

		dma_buf->dmah   = rsv_buf->dmah;

		/* This dhd_dma_buf is not allocated by dhd_dma_buf_alloc()
		 * and, dhd_dma_buf::_alloced = 0, dhd_dma_buf::_mem = (uintptr)NULL
		 */
		(void)dhd_dma_buf_audit(dhd, &ring->dma_buf, ring->name);

	}
	/* If buffer is pre-assigned (e.g., HMO EVENT uses HME buffer), skip allocation */
	else if (ring->dma_buf.va == NULL) {
		/* Runner allocate a dhd_dma_buf */
#if defined(BCM_DHD_RUNNER)
		if (((ring->id == BCMPCIE_H2D_MSGRING_RXPOST_SUBMIT) ||
		     (ring->id == BCMPCIE_D2H_MSGRING_TX_COMPLETE) ||
		     (ring->id == BCMPCIE_D2H_MSGRING_RX_COMPLETE)))  {
	             /* TXPOST ring configuration is done in dhd_prot_runner_preinit() */
			dhd_runner_notify(dhd->runner_hlp,
				H2R_MSGRING_FORMAT_NOTIF, ring->id,
				((((unsigned long)ring->item_size) << 16) | ring->item_type));
		}

		ring->dma_buf.len = dma_buf_len;
		dma_buf_alloced = dhd_runner_notify(dhd->runner_hlp, H2R_DMA_BUF_NOTIF,
		    (uintptr)ATTACH_RING_BUF + ring->id, (uintptr)&ring->dma_buf);

		if (dma_buf_alloced == BCME_OK) {
			/* Update max_items based on latest dma_buffer length */
			ring->max_items = ring->dma_buf.len / ring->item_size;
		}

		/* This dhd_dma_buf is not allocated by dhd_dma_buf_alloc()
		 * and, dhd_dma_buf::_alloced = 0, dhd_dma_buf::_mem = (uintptr)NULL
		 */
		(void)dhd_dma_buf_audit(dhd, &ring->dma_buf, ring->name);

#else /* !BCM_DHD_RUNNER */
		dma_buf_alloced = dhd_dma_buf_alloc(dhd, &ring->dma_buf, ring->name,
		                      dma_buf_len, DHD_DMA_BUF_ALIGN_BITS);
#endif /* !BCM_DHD_RUNNER */
		if (dma_buf_alloced != BCME_OK) {
			return BCME_NOMEM;
		}
	}

	/* CAUTION: Save ring::base_addr in little endian format! */
	dhd_base_addr_htolpa(&ring->base_addr, ring->dma_buf.pa);

	DHD_INFO(("RING_ATTACH : %s Items: type %u size %u max %u misc %u, "
		"Ring: size %u start %p buf phys addr" HADDR64_FMT "\n", ring->name,
		ring->item_type, ring->item_size, ring->max_items, ring->item_misc,
		dma_buf_len, ring->dma_buf.va, HADDR64_VAL_LTOH(ring->base_addr)));

	return BCME_OK;
} /* dhd_prot_ring_alloc */

/**
 * dhd_prot_ring_init - Post the common ring information to dongle.
 *
 * Used only for common rings.
 *
 * The flowrings information is passed via the create flowring control message
 * (tx_flowring_create_request_t) sent over the H2D control submission common
 * ring.
 */
static void
dhd_prot_ring_init(dhd_pub_t *dhd, msgbuf_ring_t *ring)
{
	uint16 ringid;
	dhd_prot_t *prot = dhd->prot;
	bool h2d = DHD_IS_H2D(prot, ring->id);

	ring->wr = 0;
	ring->rd = 0;
	ring->qd = 0;

	ringid = ring->id;

	dhd_bus_cmn_writeshared(dhd->bus, &ring->id, RING_MEM_ID, ringid);
	dhd_bus_cmn_writeshared(dhd->bus, &ring->item_type, RING_ITEM_TYPE, ringid);
	dhd_bus_cmn_writeshared(dhd->bus, &ring->item_size, RING_ITEM_SIZE, ringid);
	dhd_bus_cmn_writeshared(dhd->bus, &ring->max_items, RING_MAX_ITEMS, ringid);

	/* CAUTION: ring::base_addr already in Little Endian */
	dhd_bus_cmn_writeshared(dhd->bus, &ring->base_addr, RING_BASE_ADDR, ringid);

	dhd_bus_cmn_writeshared(dhd->bus, &ring->wr, RING_WR_UPD, ringid);
	dhd_bus_cmn_writeshared(dhd->bus, &ring->rd, RING_RD_UPD, ringid);

	if (IDMA_ACTIVE(dhd)) {
		ring->idma_index = dhd_idma_flowmgr_ringid_2_index(
			dhd, h2d, DHD_RING_OFFSET(prot, ring->id));
	}

	/* ring inited */
	ring->inited = TRUE;

} /* dhd_prot_ring_init */

/**
 * dhd_prot_ring_reset - bzero a ring's DMA-ble buffer and cache flush
 * Reset WR and RD indices to 0.
 */
static void
dhd_prot_ring_reset(dhd_pub_t *dhd, msgbuf_ring_t *ring)
{
	DHD_TRACE(("%s\n", __FUNCTION__));

	dhd_dma_buf_reset(dhd, &ring->dma_buf, ring->name);

	ring->rd = ring->wr = 0;
}

/**
 * dhd_prot_ring_free - Detach the DMA-able buffer and any other objects
 * hanging off the msgbuf_ring.
 */
static void
dhd_prot_ring_free(dhd_pub_t *dhd, msgbuf_ring_t *ring)
{
	dhd_prot_t *prot = dhd->prot;
	ASSERT(ring);

	ring->inited = FALSE;
	/* rd = ~0, wr = ring->rd - 1, max_items = 0, len_item = ~0 */

	/* If the DMA-able buffer was carved out of a pre-reserved contiguous
	 * memory, then simply stop using it.
	 */
	if (DHD_IS_FLOWRING(prot, ring->id) && (prot->flowrings_dma_buf.va)) {
		(void)dhd_dma_buf_audit(dhd, &ring->dma_buf, ring->name);
		memset(&ring->dma_buf, 0, sizeof(dhd_dma_buf_t));
	} else {
#if defined(BCM_DHD_RUNNER)
		dhd_runner_notify(dhd->runner_hlp, H2R_DMA_BUF_NOTIF,
		    DETACH_RING_BUF + ring->id, (uintptr)&ring->dma_buf);
#else /* !BCM_DHD_RUNNER */
		dhd_dma_buf_free(dhd, &ring->dma_buf, ring->name);
#endif /* !BCM_DHD_RUNNER */
	}

} /* dhd_prot_ring_free */

/*
 * +----------------------------------------------------------------------------
 * Flowring Pool
 *
 * Unlike common rings, which are attached very early on (dhd_prot_attach),
 * flowrings are dynamically instantiated. Moreover, flowrings may require a
 * larger DMA-able buffer. To avoid issues with fragmented cache coherent
 * DMA-able memory, a pre-allocated pool of msgbuf_ring_t is allocated once.
 * The DMA-able buffers are attached to these pre-allocated msgbuf_ring.
 *
 * Each DMA-able buffer may be allocated independently, or may be carved out
 * of a single large contiguous region that is registered with the protocol
 * layer into flowrings_dma_buf. On a 64bit platform, this contiguous region
 * may not span 0x00000000FFFFFFFF (avoid dongle side 64bit ptr arithmetic).
 *
 * No flowring pool action is performed in dhd_prot_attach(), as the number
 * of h2d rings is not yet known.
 *
 * In dhd_prot_init(), the dongle advertized number of h2d rings is used to
 * determine the number of flowrings required, and a pool of msgbuf_rings are
 * allocated and a DMA-able buffer (carved or allocated) is attached.
 * See: dhd_prot_flowrings_pool_alloc()
 *
 * A flowring msgbuf_ring object may be fetched from this pool during flowring
 * creation, using the flowid. Likewise, flowrings may be freed back into the
 * pool on flowring deletion.
 * See: dhd_prot_flowrings_pool_fetch(), dhd_prot_flowrings_pool_release()
 *
 * In dhd_prot_detach(), the flowring pool is detached. The DMA-able buffers
 * are detached (returned back to the carved region or freed), and the pool of
 * msgbuf_ring and any objects allocated against it are freed.
 * See: dhd_prot_flowrings_pool_free()
 *
 * In dhd_prot_reset(), the flowring pool is simply reset by returning it to a
 * state as-if upon an attach. All DMA-able buffers are retained.
 * Following a dhd_prot_reset(), in a subsequent dhd_prot_init(), the flowring
 * pool attach will notice that the pool persists and continue to use it. This
 * will avoid the case of a fragmented DMA-able region.
 *
 * +----------------------------------------------------------------------------
 */

/* Fetch number of H2D flowrings given the total number of h2d rings */
#define DHD_FLOWRINGS_POOL_TOTAL(max_h2d_rings) \
	((max_h2d_rings) - BCMPCIE_H2D_COMMON_MSGRINGS)

/* Conversion of a flowid to a flowring pool index */
#define DHD_FLOWRINGS_POOL_OFFSET(flowid) \
	((flowid) - BCMPCIE_H2D_COMMON_MSGRINGS)

/* Fetch the msgbuf_ring_t from the flowring pool given a flowid */
#define DHD_RING_IN_FLOWRINGS_POOL(prot, flowid) \
	(msgbuf_ring_t*)((prot)->h2d_flowrings_pool) + DHD_FLOWRINGS_POOL_OFFSET(flowid)

#define	DHD_NON_DYN_H2D_RINGS(prot)	((prot)->max_h2d_rings - (prot)->max_h2d_dyn_rings)

/* Traverse each flowring in the flowring pool, assigning ring and flowid */
#define FOREACH_RING_IN_FLOWRINGS_POOL(prot, ring, flowid) \
	for ((flowid) = DHD_FLOWRING_START_FLOWID, \
		 (ring) = DHD_RING_IN_FLOWRINGS_POOL(prot, flowid); \
		 (flowid) < DHD_NON_DYN_H2D_RINGS((prot));	\
		 (flowid)++, (ring)++)

/**
 * dhd_prot_flowrings_pool_alloc - Initialize a pool of flowring msgbuf_ring_t.
 *
 * Allocate a pool of msgbuf_ring along with DMA-able buffers for flowrings.
 * Dongle includes common rings when it advertizes the number of H2D rings.
 * Allocates a pool of msgbuf_ring_t and invokes dhd_prot_ring_alloc to
 * allocate the DMA-able buffer and initialize each msgbuf_ring_t object.
 *
 * dhd_prot_ring_alloc is invoked to perform the actual initialization and
 * attaching the DMA-able buffer.
 *
 * Later dhd_prot_flowrings_pool_fetch() may be used to fetch a preallocated and
 * initialized msgbuf_ring_t object.
 *
 * returns BCME_OK=0 on success
 * returns non-zero negative error value on failure.
 */
static int
dhd_prot_flowrings_pool_alloc(dhd_pub_t *dhd)
{
	uint16 flowid;
	msgbuf_ring_t *ring;
	uint16 h2d_flowrings_total; /* exclude H2D common rings */
	dhd_prot_t *prot = dhd->prot;
	char ring_name[RING_NAME_MAX_LENGTH];
	msgbuf_ring_params_t params;

	if (prot->h2d_flowrings_pool != NULL) {
		return BCME_OK; /* dhd_prot_init rentry after a dhd_prot_reset */
	}

	ASSERT(prot->max_h2d_rings == 0);

	/* max_h2d_rings includes H2D common rings: ctrl and rxbuf subn */
	prot->max_h2d_rings = (uint16)dhd_bus_max_h2d_rings(dhd->bus);
	prot->max_h2d_dyn_rings = (uint16)dhd_bus_max_h2d_dynamic_rings(dhd->bus);

	if (prot->max_h2d_rings < BCMPCIE_H2D_COMMON_MSGRINGS) {
		DHD_ERROR(("%s: max_h2d_rings advertized as %u\n",
			__FUNCTION__, prot->max_h2d_rings));
		return BCME_ERROR;
	}

	/* Subtract number of H2D common rings, to determine number of flowrings */
	h2d_flowrings_total = DHD_FLOWRINGS_POOL_TOTAL(prot->max_h2d_rings);

	DHD_ERROR(("Attach flowrings pool for %d rings\n", h2d_flowrings_total));

	/* Allocate pool of msgbuf_ring_t objects for all flowrings */
	prot->h2d_flowrings_pool = (msgbuf_ring_t *)MALLOCZ(prot->osh,
		(h2d_flowrings_total * sizeof(msgbuf_ring_t)));

	if (prot->h2d_flowrings_pool == NULL) {
		DHD_ERROR(("%s: flowrings pool for %d flowrings, alloc failure\n",
			__FUNCTION__, h2d_flowrings_total));
		goto fail;
	}

#if defined(BCM_DHD_RUNNER)
	dhd_runner_notify(dhd->runner_hlp, H2R_FLRING_INIT_NOTIF,
	    prot->max_h2d_rings, (unsigned long)&prot->flring_cache);
#endif /* BCM_DHD_RUNNER */

	/* Setup & Attach a DMA-able buffer to each flowring in the flowring pool */
	FOREACH_RING_IN_FLOWRINGS_POOL(prot, ring, flowid) {
		snprintf(ring_name, sizeof(ring_name), "h2dflr_%03u", flowid);
		ring_name[RING_NAME_MAX_LENGTH - 1] = '\0';

		dhd_h2d_txpost_params_init(prot, &params, DHD_FLOWID_TO_RINGID(flowid),
			ring_name);

		if (dhd_prot_ring_alloc(dhd, ring, &params) != BCME_OK)
		{
			goto attach_fail;
		}

		if (IDMA_ACTIVE(dhd)) {
			ring->idma_index = dhd_idma_flowmgr_ringid_2_index(
				dhd, TRUE /* H2D */, flowid);
			DHD_INFO(("%s: Ring \"%s\" ringid %d flowid %d idma_index %d\n",
				__FUNCTION__, ring->name, ring->id, flowid, ring->idma_index));
		}
	}

	return BCME_OK;

attach_fail:
	dhd_prot_flowrings_pool_free(dhd); /* Free entire pool of flowrings */

fail:
	prot->max_h2d_rings = 0;

	return BCME_NOMEM;
} /* dhd_prot_flowrings_pool_alloc */

/**
 * dhd_prot_flowrings_pool_reset - Reset all msgbuf_ring_t objects in the pool.
 * Invokes dhd_prot_ring_reset to perform the actual reset.
 *
 * The DMA-able buffer is not freed during reset and neither is the flowring
 * pool freed.
 *
 * dhd_prot_flowrings_pool_reset will be invoked in dhd_prot_reset. Following
 * the dhd_prot_reset, dhd_prot_init will be re-invoked, and the flowring pool
 * from a previous flowring pool instantiation will be reused.
 *
 * This will avoid a fragmented DMA-able memory condition, if multiple
 * dhd_prot_reset were invoked to reboot the dongle without a full detach/attach
 * cycle.
 */
static void
dhd_prot_flowrings_pool_reset(dhd_pub_t *dhd)
{
	uint16 flowid;
	msgbuf_ring_t *ring;
	dhd_prot_t *prot = dhd->prot;

	if (prot->h2d_flowrings_pool == NULL) {
		ASSERT(prot->max_h2d_rings == 0);
		return;
	}

	/* Reset each flowring in the flowring pool */
	FOREACH_RING_IN_FLOWRINGS_POOL(prot, ring, flowid) {
		dhd_prot_ring_reset(dhd, ring);
		ring->inited = FALSE;
	}

	/* Flowring pool state must be as-if dhd_prot_flowrings_pool_alloc */
}

/**
 * dhd_prot_flowrings_pool_free - Free pool of msgbuf_ring along with
 * DMA-able buffers for flowrings.
 * dhd_prot_ring_free is invoked to free the DMA-able buffer and perform any
 * de-initialization of each msgbuf_ring_t.
 */
static void
dhd_prot_flowrings_pool_free(dhd_pub_t *dhd)
{
	int flowid;
	msgbuf_ring_t *ring;
	int h2d_flowrings_total; /* exclude H2D common rings */
	dhd_prot_t *prot = dhd->prot;

	if (prot->h2d_flowrings_pool == NULL) {
		ASSERT(prot->max_h2d_rings == 0);
		return;
	}

	/* Detach the DMA-able buffer for each flowring in the flowring pool */
	FOREACH_RING_IN_FLOWRINGS_POOL(prot, ring, flowid) {
		dhd_prot_ring_free(dhd, ring);
	}

	h2d_flowrings_total = DHD_FLOWRINGS_POOL_TOTAL(prot->max_h2d_rings);

	MFREE(prot->osh, prot->h2d_flowrings_pool,
		(h2d_flowrings_total * sizeof(msgbuf_ring_t)));

	prot->h2d_flowrings_pool = (msgbuf_ring_t*)NULL;
	prot->max_h2d_rings = 0;

} /* dhd_prot_flowrings_pool_free */

/**
 * dhd_prot_flowrings_pool_fetch - Fetch a preallocated and initialized
 * msgbuf_ring from the flowring pool, and assign it.
 *
 * Unlike common rings, which uses a dhd_prot_ring_init() to pass the common
 * ring information to the dongle, a flowring's information is passed via a
 * flowring create control message.
 *
 * Only the ring state (WR, RD) index are initialized.
 */
static msgbuf_ring_t *
dhd_prot_flowrings_pool_fetch(dhd_pub_t *dhd, uint16 flowid)
{
	msgbuf_ring_t *ring;
	dhd_prot_t *prot = dhd->prot;

	ASSERT(flowid >= DHD_FLOWRING_START_FLOWID);
	ASSERT(flowid < prot->max_h2d_rings);
	ASSERT(prot->h2d_flowrings_pool != NULL);

	ring = DHD_RING_IN_FLOWRINGS_POOL(prot, flowid);

	/* ASSERT flow_ring->inited == FALSE */

	ring->wr = 0;
	ring->rd = 0;
	ring->qd = 0;
	ring->inited = TRUE;

	return ring;
}

/**
 * dhd_prot_flowrings_pool_release - release a previously fetched flowring's
 * msgbuf_ring back to the flow_ring pool.
 */
void
dhd_prot_flowrings_pool_release(dhd_pub_t *dhd, uint16 flowid, void *flow_ring)
{
	msgbuf_ring_t *ring;
	dhd_prot_t *prot = dhd->prot;

	ASSERT(flowid >= DHD_FLOWRING_START_FLOWID);
	ASSERT(flowid < prot->max_h2d_rings);
	ASSERT(prot->h2d_flowrings_pool != NULL);

	ring = DHD_RING_IN_FLOWRINGS_POOL(prot, flowid);

	ASSERT(ring == (msgbuf_ring_t*)flow_ring);
	/* ASSERT flow_ring->inited == TRUE */

	(void)dhd_dma_buf_audit(dhd, &ring->dma_buf, ring->name);

	ring->wr = 0;
	ring->rd = 0;
	ring->qd = 0;
	ring->inited = FALSE;
}

/* Assumes only one index is updated at a time */
/* If exactly_nitems is true, this function will allocate space for nitems or fail */
/*    Exception: when wrap around is encountered, to prevent hangup (last nitems of ring buffer) */
/* If exactly_nitems is false, this function will allocate space for nitems or less */
static void *BCMFASTPATH
dhd_prot_get_ring_space(msgbuf_ring_t *ring, uint16 nitems, uint16 * alloced,
	bool exactly_nitems)
{
	void *ret_ptr = NULL;
	uint16 ring_avail_cnt;

	ASSERT(nitems <= ring->max_items);

	ring_avail_cnt = CHECK_WRITE_SPACE(ring->rd, ring->wr, ring->max_items);

	if ((ring_avail_cnt == 0) ||
	       (exactly_nitems && (ring_avail_cnt < nitems) &&
	       ((ring->max_items - ring->wr) >= nitems))) {
		DHD_INFO(("Space not available: ring %s items %d write %d read %d\n",
			ring->name, nitems, ring->wr, ring->rd));
		return NULL;
	}
	*alloced = MIN(nitems, ring_avail_cnt);

	/* Return next available space */
	ret_ptr = (char *)DHD_RING_BGN_VA(ring) + (ring->wr * ring->item_size);

	/* Update write index */
	if ((ring->wr + *alloced) == ring->max_items) {
		ring->wr = 0;
	} else if ((ring->wr + *alloced) < ring->max_items) {
		ring->wr += *alloced;
	} else {
		/* Should never hit this */
		ASSERT(0);
		return NULL;
	}

	return ret_ptr;
} /* dhd_prot_get_ring_space */

/**
 * dhd_prot_ring_write_complete - Host updates the new WR index on producing
 * new messages in a H2D ring. The messages are flushed from cache prior to
 * posting the new WR index. The new WR index will be updated in the DMA index
 * array or directly in the dongle's ring state memory.
 * A PCIE doorbell will be generated to wake up the dongle.
 */
static void BCMFASTPATH
dhd_prot_ring_write_complete(dhd_pub_t *dhd, msgbuf_ring_t * ring, void* p,
	uint16 nitems)
{
	uint32 db_index;
	dhd_prot_t *prot = dhd->prot;

	/* cache flush */
	OSL_CACHE_FLUSH(dhd->osh, p, ring->item_size * nitems);

	/* Update write index
	 * Except case: The HWA_RXPOST is using iDMA to update WR to HWA
	 * internal RxPost ring context.  So they don't need update to host memory nor TCM.
	 */
	if (!HWA_RXPOST_ACTIVE(ring)) {
		if (DMA_INDX_ENAB(dhd->dma_h2d_ring_upd_support) || IDMA_ACTIVE(dhd)) {
			dhd_prot_dma_indx_set(dhd, ring->wr, H2D_DMA_INDX_WR_UPD, ring->id);
		} else {
			dhd_bus_cmn_writeshared(dhd->bus, &(ring->wr), RING_WR_UPD, ring->id);
		}
	}

	/* raise h2d interrupt */
	if (HWA_RXPOST_ACTIVE(ring)) {
		db_index = BCM_SBF(ring->wr, CH2_H2DEV_DB_INDEX_VAL) |
			BCM_SBF(DMA_TYPE_HWA_RXPOST, CH2_H2DEV_DB_DMA_TYPE);
		prot->db1_2_ring_fn(dhd->bus, db_index, TRUE);
	} else if (IDMA_ACTIVE(dhd)) {
		db_index = BCM_SBF(ring->idma_index, CH2_H2DEV_DB_FRG_ID) |
			BCM_SBF((ring->idma_index >> CH2_H2DEV_DB_FRG_ID_BITS),
				CH2_H2DEV_DB_FRG_ID_EXT) |
			BCM_SBF(DMA_TYPE_IDMA, CH2_H2DEV_DB_DMA_TYPE);
		prot->mb_2_ring_fn(dhd->bus, db_index, TRUE);
	} else {
		prot->mb_ring_fn(dhd->bus, ring->wr);
	}
}

/**
 * dhd_prot_upd_read_idx - Host updates the new RD index on consuming messages
 * from a D2H ring. The new RD index will be updated in the DMA Index array or
 * directly in dongle's ring state memory.
 */
static void
dhd_prot_upd_read_idx(dhd_pub_t *dhd, msgbuf_ring_t * ring)
{
	uint32 db_index;
	dhd_prot_t *prot = dhd->prot;

	/* Update read index
	 * If DMA'ing H2D indices supported then update r -indices in the host memory o/w in TCM.
	 * Except case: Both HWA_TXCPL, HWA_RXCPL are using iDMA to update RD to HWA
	 * internal CPL ring context.  So they don't need to update to host memory nor TCM.
	 */
	if (!HWA_TXCPL_ACTIVE(ring) && !HWA_RXCPL_ACTIVE(ring)) {
		if (DMA_INDX_ENAB(dhd->dma_h2d_ring_upd_support) || IDMA_ACTIVE(dhd)) {
			dhd_prot_dma_indx_set(dhd, ring->rd, D2H_DMA_INDX_RD_UPD, ring->id);
		} else {
			dhd_bus_cmn_writeshared(dhd->bus, &(ring->rd), RING_RD_UPD, ring->id);
		}
	}

	/* raise h2d interrupt */
	if (HWA_TXCPL_ACTIVE(ring)) {
		db_index = BCM_SBF(ring->rd, CH2_H2DEV_DB_INDEX_VAL) |
			BCM_SBF(DMA_TYPE_HWA_TXCPL, CH2_H2DEV_DB_DMA_TYPE);
		prot->db1_2_ring_fn(dhd->bus, db_index, TRUE);
	} else if (HWA_RXCPL_ACTIVE(ring)) {
		db_index = BCM_SBF(ring->rd, CH2_H2DEV_DB_INDEX_VAL) |
			BCM_SBF((ring->id - BCMPCIE_D2H_MSGRING_TX_COMPLETE),
				CH2_H2DEV_DB_RINGINDEX_NUM) |
			BCM_SBF(DMA_TYPE_HWA_RXCPL, CH2_H2DEV_DB_DMA_TYPE);
		prot->db1_2_ring_fn(dhd->bus, db_index, TRUE);
	} else if (IDMA_ACTIVE(dhd)) {
		db_index = BCM_SBF(ring->idma_index, CH2_H2DEV_DB_FRG_ID) |
			BCM_SBF((ring->idma_index >> CH2_H2DEV_DB_FRG_ID_BITS),
				CH2_H2DEV_DB_FRG_ID_EXT) |
			BCM_SBF(DMA_TYPE_IDMA, CH2_H2DEV_DB_DMA_TYPE);
		prot->mb_2_ring_fn(dhd->bus, db_index, TRUE);
	}
}

/**
 * dhd_prot_flow_ring_write_complete - Host updates the flow-ring new WR index
 * and QD on arrival of new messages. WR index is updated on producing
 * new messages in a H2D flow-ring ring. QD is updated on change in the queue
 * length. The messages are flushed from cache prior to posting the new WR index
 * The Queue Depth will be updated in the DMA index array. The new WR index will
 * be updated in the DMA index array or directly in the dongle's ring state
 * memory. A PCIE doorbell will be generated to wake up the dongle.
 */
static void BCMFASTPATH
dhd_prot_flow_ring_write_complete(dhd_pub_t *dhd,
	flow_ring_node_t *flow_ring_node, void* p, uint16 nitems)
{
	uint32 db_index;
	dhd_prot_t *prot = dhd->prot;
	msgbuf_ring_t * ring = (msgbuf_ring_t*)(flow_ring_node->prot_info);
	uint32 qd_wr;

	/* cache flush  the flow-ring descriptors */
	OSL_CACHE_FLUSH(dhd->osh, p, ring->item_size * nitems);

	/* Update write index and queue length (if needed) */
	if (PCIE_HBQD(dhd)) {
		flow_queue_t  * flow_queue = &flow_ring_node->queue;

		ring->qd = DHD_FLOW_QUEUE_LEN(flow_queue);
		qd_wr = PCIE_HBQD_VAL(ring->qd, ring->wr);
		if (DMA_INDX_ENAB(dhd->dma_h2d_ring_upd_support) || IDMA_ACTIVE(dhd))
			dhd_prot_pcie_hbqd_indx_set(dhd, qd_wr, H2D_DMA_INDX_WR_UPD,
				ring->id);
		else
			dhd_bus_cmn_writeshared(dhd->bus, &(qd_wr), RING_QDWR_UPD, ring->id);
	} else {
		if (DMA_INDX_ENAB(dhd->dma_h2d_ring_upd_support) || IDMA_ACTIVE(dhd))
			dhd_prot_dma_indx_set(dhd, ring->wr, H2D_DMA_INDX_WR_UPD, ring->id);
		else
			dhd_bus_cmn_writeshared(dhd->bus, &(ring->wr), RING_WR_UPD,
				ring->id);
	}

	/* raise h2d interrupt */
	if (IDMA_ACTIVE(dhd)) {
		db_index = BCM_SBF(ring->idma_index, CH2_H2DEV_DB_FRG_ID) |
			BCM_SBF((ring->idma_index >> CH2_H2DEV_DB_FRG_ID_BITS),
				CH2_H2DEV_DB_FRG_ID_EXT) |
			BCM_SBF(DMA_TYPE_IDMA, CH2_H2DEV_DB_DMA_TYPE);
		prot->mb_2_ring_fn(dhd->bus, db_index, TRUE);
	} else {
		prot->mb_ring_fn(dhd->bus, ring->wr);
	}
}

static void
dhd_prot_dma_indx_memory_check(dhd_pub_t *dhd)
{
#if defined(BCM_DHD_RUNNER) && !defined(CMWIFI)
	uint32 *ptr;
	uint32 u32_data;
	dhd_prot_t *prot = dhd->prot;

	ptr = (uint32 *)(prot->rsvd_h2d_dma_indx_buf.va);
	u32_data = LTOH32(*(ptr));
	if ((u32_data != 0xdeadbeef)) {
		DHD_ERROR(("%s: h2d dma_indx buf is corrutped, from 0xdeadbeef to 0x%x\n",
				__FUNCTION__, u32_data));
		ASSERT(0);
	}
#endif /* BCM_DHD_RUNNER) && !CMWIFI */
}

/**
 * dhd_prot_dma_indx_set - set a new WR or RD index in the DMA index array.
 * Dongle will DMA the entire array (if DMA_INDX feature is enabled).
 * See dhd_prot_dma_indx_init()
 */
static void
dhd_prot_dma_indx_set(dhd_pub_t *dhd, uint16 new_index, uint8 type, uint16 ringid)
{
	uint8 *ptr;
	uint16 offset;
	dhd_prot_t *prot = dhd->prot;

	switch (type) {
		case H2D_DMA_INDX_WR_UPD:
			dhd_prot_dma_indx_memory_check(dhd);
			ptr = (uint8 *)(prot->h2d_dma_indx_wr_buf.va);
			break;
#ifdef BCMHWA
		case H2D_DMA_INDX_RD_UPD:
			ptr = (uint8 *)(prot->h2d_dma_indx_rd_buf.va);
			break;
#endif /* BCMHWA */
		case D2H_DMA_INDX_RD_UPD:
			ptr = (uint8 *)(prot->d2h_dma_indx_rd_buf.va);
			break;
		default:
			DHD_ERROR(("%s: Invalid option for DMAing read/write index\n",
				__FUNCTION__));
			return;
	}
	offset = DHD_RING_OFFSET(prot, ringid);

	ASSERT(prot->rw_index_sz != 0);
	ptr += offset * prot->rw_index_sz;

#if defined(BCM_DHD_RUNNER)
	dhd_runner_notify(dhd->runner_hlp, H2R_IDX_BUF_WR_REQUEST,
	    (unsigned long)ptr, (unsigned long)new_index);
#else /* ! BCM_DHD_RUNNER */

	*(uint16*)ptr = htol16(new_index);

	OSL_CACHE_FLUSH(dhd->osh, (void *)ptr, prot->rw_index_sz);
#endif /* ! BCM_DHD_RUNNER */

	DHD_TRACE(("%s: data %d type %d ringid %d ptr 0x%p offset %d\n",
		__FUNCTION__, new_index, type, ringid, ptr, offset));

} /* dhd_prot_dma_indx_set */

/**
 * dhd_prot_dma_indx_get - Fetch a WR or RD index from the dongle DMA-ed index
 * array.
 * Dongle DMAes an entire array to host memory (if the feature is enabled).
 * See dhd_prot_dma_indx_init()
 */
static uint16
dhd_prot_dma_indx_get(dhd_pub_t *dhd, uint8 type, uint16 ringid)
{
	uint8 *ptr;
	uint16 data;
	uint16 offset;
	dhd_prot_t *prot = dhd->prot;

	switch (type) {
		case H2D_DMA_INDX_WR_UPD:
			dhd_prot_dma_indx_memory_check(dhd);
			ptr = (uint8 *)(prot->h2d_dma_indx_wr_buf.va);
			break;

		case H2D_DMA_INDX_RD_UPD:
			ptr = (uint8 *)(prot->h2d_dma_indx_rd_buf.va);
			break;

		case D2H_DMA_INDX_WR_UPD:
			ptr = (uint8 *)(prot->d2h_dma_indx_wr_buf.va);
			break;

		case D2H_DMA_INDX_RD_UPD:
			ptr = (uint8 *)(prot->d2h_dma_indx_rd_buf.va);
			break;

		default:
			DHD_ERROR(("%s: Invalid option for DMAing read/write index\n",
				__FUNCTION__));
			return 0;
	}

	offset = DHD_RING_OFFSET(prot, ringid);

	ASSERT(prot->rw_index_sz != 0);
	ptr += offset * prot->rw_index_sz;

#if defined(BCM_DHD_RUNNER)
	{
		uint32 u32_data;

		/*
		 * dhd_runner needs u32 pointer if hbqd is enabled even though
		 * 16bit data is needed
		 */
		dhd_runner_notify(dhd->runner_hlp, H2R_IDX_BUF_RD_REQUEST,
			(unsigned long)ptr, (unsigned long)&u32_data);
		data = (uint16)(u32_data & 0xFFFF);
	}
#else  /* ! BCM_DHD_RUNNER */
	OSL_CACHE_INV(dhd->osh, (void *)ptr, prot->rw_index_sz);

	data = LTOH16(*((uint16*)ptr));
#endif /* ! BCM_DHD_RUNNER */

	DHD_TRACE(("%s: data %d type %d ringid %d ptr 0x%p offset %d\n",
		__FUNCTION__, data, type, ringid, ptr, offset));

	return (data);
} /* dhd_prot_dma_indx_get */

/**
 * dhd_prot_pcie_hbqd_indx_set - set a new WR or RD 16bit index and 16bit value
 * in the DMA index array. Dongle will DMA the entire array (if DMA_INDX
 * feature is enabled). See dhd_prot_dma_indx_init()
 */
static void
dhd_prot_pcie_hbqd_indx_set(dhd_pub_t *dhdp, uint32 new_index, uint8 type,
	uint16 ringid)
{
	uint8 *ptr;
	uint16 offset;
	dhd_prot_t *prot = dhdp->prot;

	switch (type) {
		case H2D_DMA_INDX_WR_UPD:
			ptr = (uint8 *)(prot->h2d_dma_indx_wr_buf.va);
			offset = DHD_RING_OFFSET(prot, ringid);
			break;
		default:
			DHD_ERROR(("%s: Invalid option for DMAing read/write index\n",
				__FUNCTION__));
			return;
	}

	ASSERT(prot->rw_index_sz != 0);
	ptr += offset * prot->rw_index_sz;

#if defined(BCM_DHD_RUNNER)
	dhd_runner_notify(dhdp->runner_hlp, H2R_IDX_BUF_WR_REQUEST,
	    (unsigned long)ptr, (unsigned long)new_index);
#else /* ! BCM_DHD_RUNNER */

	*(uint32*)ptr = htol32(new_index);

	OSL_CACHE_FLUSH(dhdp->osh, (void *)ptr, prot->rw_index_sz);
#endif /* ! BCM_DHD_RUNNER */

	DHD_TRACE(("%s: data %d type %d ringid %d ptr 0x%p offset %d\n",
		__FUNCTION__, new_index, type, ringid, ptr, offset));

} /* dhd_prot_pcie_hbqd_indx_set */

/**
 * dhd_prot_pcie_hbqd_indx_get - Fetch a split WR or RD index from the dongle
 * DMA-ed index array.
 * Dongle DMAes an entire array to host memory (if the feature is enabled).
 * See dhd_prot_dma_indx_init()
 */
static uint32
dhd_prot_pcie_hbqd_indx_get(dhd_pub_t *dhdp, uint8 type, uint16 ringid)
{
	uint8 *ptr;
	uint32 data;
	uint16 offset;
	dhd_prot_t *prot = dhdp->prot;

	switch (type) {
		case H2D_DMA_INDX_WR_UPD:
			ptr = (uint8 *)(prot->h2d_dma_indx_wr_buf.va);
			offset = DHD_RING_OFFSET(prot, ringid);
			break;

		default:
			DHD_ERROR(("%s: Invalid option for DMAing read/write index\n",
				__FUNCTION__));
			return 0;
	}

	ASSERT(prot->rw_index_sz != 0);
	ptr += offset * prot->rw_index_sz;

#if defined(BCM_DHD_RUNNER)
	dhd_runner_notify(dhdp->runner_hlp, H2R_IDX_BUF_RD_REQUEST,
	    (unsigned long)ptr, (unsigned long)&data);
#else  /* ! BCM_DHD_RUNNER */
	OSL_CACHE_INV(dhdp->osh, (void *)ptr, prot->rw_index_sz);

	data = ltoh32(*((uint32*)ptr));
#endif /* ! BCM_DHD_RUNNER */

	DHD_TRACE(("%s: data %d type %d ringid %d ptr 0x%p offset %d\n",
		__FUNCTION__, data, type, ringid, ptr, offset));

	return (data);
} /* dhd_prot_pcie_hbqd_indx_get */

/**
 * An array of DMA read/write indices, containing information about host rings, can be maintained
 * either in host memory or in device memory, dependent on preprocessor options. This function is,
 * dependent on these options, called during driver initialization. It reserves and initializes
 * blocks of DMA'able host memory containing an array of DMA read or DMA write indices. The physical
 * address of these host memory blocks are communicated to the dongle later on. By reading this host
 * memory, the dongle learns about the state of the host rings.
 */

static INLINE int
dhd_prot_dma_indx_alloc(dhd_pub_t *dhd, uint8 type,
	dhd_dma_buf_t *dma_buf, const char * str, uint32 bufsz)
{
	int rc;

	if ((dma_buf->len == bufsz) || (dma_buf->va != NULL))
		return BCME_OK;

#if defined(BCM_DHD_RUNNER)
	/* Platform specific non-cached memory allocation */
	dma_buf->len = bufsz;
	rc = dhd_runner_notify(dhd->runner_hlp, H2R_DMA_BUF_NOTIF,
		ATTACH_DMA_INDX_BUF + type, (uintptr)dma_buf);
#else /* !BCM_DHD_RUNNER */
	rc = dhd_dma_buf_alloc(dhd, dma_buf, str, bufsz, DHD_DMA_BUF_ALIGN_BITS);
#endif /* !BCM_DHD_RUNNER */

	return rc;
}

int
dhd_prot_dma_indx_init(dhd_pub_t *dhdp, uint32 rw_index_sz, uint8 type, uint32 length)
{
	uint32 bufsz;
	dhd_prot_t *prot = dhdp->prot;
	dhd_dma_buf_t *dma_buf;

	if (prot == NULL) {
		DHD_ERROR(("%s: prot is not inited\n", __FUNCTION__));
		return BCME_ERROR;
	}

	/* Dongle advertizes 2B or 4B RW index size */
	ASSERT(rw_index_sz != 0);
	prot->rw_index_sz = rw_index_sz;

	bufsz = rw_index_sz * length;

	switch (type) {
		case H2D_DMA_INDX_WR_BUF:
#if defined(BCM_DHD_RUNNER) && !defined(CMWIFI)
			dma_buf = &prot->rsvd_h2d_dma_indx_buf;
			if (dhd_prot_dma_indx_alloc(dhdp, type, dma_buf, "h2d_wr", 4096)) {
				goto ret_no_mem;
			} else {
				// set label 0xdeadbeef
				uint32 *ptr = (*dma_buf).va;
				uint32 rd_val, val = 0xdeadbeef;
				*ptr = htol32(val);
				OSL_CACHE_FLUSH(dhdp->osh, (void *)ptr, sizeof(uint32));
				rd_val = LTOH32(*(ptr));
				DHD_PCIE_IPC(("\t Protocol: "
					"[RSVD]H2D WR Indices buf set label 0x%x\n", rd_val));
			}
			DHD_PCIE_IPC(("\t Protocol: "
				"[RSVD]H2D WR Indices buf:" DHD_DMA_BUF_FMT " = %d\n",
				DHD_DMA_BUF_VAL(*dma_buf), dma_buf->len));
#endif /* BCM_DHD_RUNNER && !CMWIFI */
			dma_buf = &prot->h2d_dma_indx_wr_buf;
			if (dhd_prot_dma_indx_alloc(dhdp, type, dma_buf, "h2d_wr", bufsz)) {
				goto ret_no_mem;
			}
			DHD_PCIE_IPC(("\t Protocol: "
				"H2D WR Indices Array:" DHD_DMA_BUF_FMT " = %u * %4u\n",
				DHD_DMA_BUF_VAL(*dma_buf), rw_index_sz, length));
			break;

		case H2D_DMA_INDX_RD_BUF:
			dma_buf = &prot->h2d_dma_indx_rd_buf;
			if (dhd_prot_dma_indx_alloc(dhdp, type, dma_buf, "h2d_rd", bufsz)) {
				goto ret_no_mem;
			}
			DHD_PCIE_IPC(("\t Protocol: "
				"H2D RD Indices Array:" DHD_DMA_BUF_FMT " = %u * %4u\n",
				DHD_DMA_BUF_VAL(*dma_buf), rw_index_sz, length));
			break;

		case D2H_DMA_INDX_WR_BUF:
			dma_buf = &prot->d2h_dma_indx_wr_buf;
			if (dhd_prot_dma_indx_alloc(dhdp, type, dma_buf, "d2h_wr", bufsz)) {
				goto ret_no_mem;
			}
			DHD_PCIE_IPC(("\t Protocol: "
				"D2H WR Indices Array:" DHD_DMA_BUF_FMT " = %u * %4u\n",
				DHD_DMA_BUF_VAL(*dma_buf), rw_index_sz, length));
			break;

		case D2H_DMA_INDX_RD_BUF:
			dma_buf = &prot->d2h_dma_indx_rd_buf;
			if (dhd_prot_dma_indx_alloc(dhdp, type, dma_buf, "d2h_rd", bufsz)) {
				goto ret_no_mem;
			}
			DHD_PCIE_IPC(("\t Protocol: "
				"D2H RD Indices Array:" DHD_DMA_BUF_FMT" = %u * %4u\n",
				DHD_DMA_BUF_VAL(*dma_buf), rw_index_sz, length));
			break;

		default:
			DHD_ERROR(("%s: PCIe IPC PROTOCOL FAILURE: "
				"Indices Array type %u\n", __FUNCTION__, type));
			return BCME_BADOPTION;
	}

	return BCME_OK;

ret_no_mem:
	DHD_ERROR(("%s: PCIe IPC PROTOCOL FAILURE: "
		"Indices Array type %u size %u bufsz %u\n",
		__FUNCTION__, type, length, bufsz));

	return BCME_NOMEM;
} /* dhd_prot_dma_indx_init */

/**
 * Called on checking for 'completion' messages from the dongle. Returns next host buffer to read
 * from, or NULL if there are no more messages to read.
 */
static uint8*
dhd_prot_get_read_addr(dhd_pub_t *dhd, msgbuf_ring_t *ring, uint32 *available_len)
{
	uint16 wr;
	uint16 rd;
	uint16 depth;
	uint16 items;
	void  *read_addr = NULL; /* address of next msg to be read in ring */
	uint16 d2h_wr = 0;

	DHD_TRACE(("%s: d2h_dma_indx_rd_buf %p, d2h_dma_indx_wr_buf %p\n",
		__FUNCTION__, (uint32 *)(dhd->prot->d2h_dma_indx_rd_buf.va),
		(uint32 *)(dhd->prot->d2h_dma_indx_wr_buf.va)));

	/* update write pointer */
	if (DMA_INDX_ENAB(dhd->dma_d2h_ring_upd_support)) {
		/* DMAing write/read indices supported */
		d2h_wr = dhd_prot_dma_indx_get(dhd, D2H_DMA_INDX_WR_UPD, ring->id);
		wr = d2h_wr;
	} else {
		dhd_bus_cmn_readshared(dhd->bus, &wr, RING_WR_UPD, ring->id);
	}

	rd = ring->rd;
	depth = ring->max_items;

	/* Dongle-supplied WR index crosses trust boundary; validate into a
	 * local before committing to ring->wr, so a bad value doesn't
	 * persist in shared ring state for the next call even though this
	 * call itself already safely returns NULL.
	 */
	if (wr >= depth) {
		DHD_ERROR(("%s: PCIe IPC PROTOCOL FAILURE: "
			"ring %u bad WR %u >= depth %u (RD %u)\n",
			__FUNCTION__, ring->id, wr, depth, rd));
		return NULL;
	}
	ring->wr = wr;

	/* check for avail space, in number of ring items */
	items = READ_AVAIL_SPACE(wr, rd, depth);
	if (items == 0) {
		return NULL;
	}

	/* Bound check against the host allocated ring depth as out of range
	 * wr index can cause OOB read.
	 */
	if (items >= ring->max_items) {
		DHD_ERROR(("%s: PCIe IPC PROTOCOL FAILURE: "
			"ring %u invalid wr %u rd %u depth %u items %u\n",
			__FUNCTION__, ring->id, wr, rd, depth, items));
		*available_len = 0;
		return NULL;
	}

	ASSERT(items < ring->max_items);

	/* if space is available, calculate address to be read */
	read_addr = (char*)ring->dma_buf.va + (rd * ring->item_size);

	/* update read pointer */
	if ((ring->rd + items) >= ring->max_items) {
		ring->rd = 0;
	} else {
		ring->rd += items;
	}

	ASSERT(ring->rd < ring->max_items);

	/* convert items to bytes : available_len must be 32bits */
	*available_len = (uint32)(items * ring->item_size);

#if defined(BCM_DHD_RUNNER) && defined(CMWIFI_33940)
	if ((PHYSADDRLO(ring->dma_buf.pa) & GFAP_DMA_MASK) != GFAP_DMA_BASE) {
#endif /* BCM_DHD_RUNNER && CMWIFI_33940 */
		OSL_CACHE_INV(dhd->osh, read_addr, *available_len);
#if defined(BCM_DHD_RUNNER) && defined(CMWIFI_33940)
	}
#endif /* BCM_DHD_RUNNER && CMWIFI_33940 */

	/* return read address */
	return read_addr;
} /* dhd_prot_get_read_addr */

#ifdef DHD_IFE
/* Read current RD and WR index */
void
dhd_msgbuf_get_curr_idx(dhd_pub_t *dhdp, flow_ring_node_t *flow_ring_node, uint16 *rd, uint16 *wr)
{
	msgbuf_ring_t *flow_ring = (msgbuf_ring_t*)(flow_ring_node->prot_info);

	if (DMA_INDX_ENAB(dhdp->dma_d2h_ring_upd_support))
		*rd = dhd_prot_dma_indx_get(dhdp, H2D_DMA_INDX_RD_UPD, flow_ring->id);
	else
		*rd = flow_ring->rd;

	if (DMA_INDX_ENAB(dhdp->dma_h2d_ring_upd_support))
		*wr = dhd_prot_dma_indx_get(dhdp, H2D_DMA_INDX_WR_UPD, flow_ring->id);
	else
		*wr = flow_ring->wr;
}
#endif /* DHD_IFE */

extern int BCMFASTPATH
dhd_prot_flow_ring_avail_space(dhd_pub_t *dhdp, flow_ring_node_t *flow_ring_node)
{
	uint16 wr, rd, av;
	msgbuf_ring_t *ring = (msgbuf_ring_t*)(flow_ring_node->prot_info);

	if (DMA_INDX_ENAB(dhdp->dma_d2h_ring_upd_support))
		rd = dhd_prot_dma_indx_get(dhdp, H2D_DMA_INDX_RD_UPD, ring->id);
	else
		rd = ring->rd;

	if (DMA_INDX_ENAB(dhdp->dma_h2d_ring_upd_support))
		wr = dhd_prot_dma_indx_get(dhdp, H2D_DMA_INDX_WR_UPD, ring->id);
	else
		wr = ring->wr;

	av = WRITE_SPACE_AVAIL(rd, wr, ring->max_items);

	return av;
}

/** Creates a flow ring and informs dongle of this event */
int
dhd_prot_flow_ring_create(dhd_pub_t *dhd, flow_ring_node_t *flow_ring_node)
{
	tx_flowring_create_request_t *flow_create_rqst;
	msgbuf_ring_t *flow_ring;
	dhd_prot_t *prot = dhd->prot;
	unsigned long flags = 0;
	uint16 alloced = 0;
	msgbuf_ring_t *ctrl_ring = &prot->h2dring_ctrl_subn;

	/* Fetch a pre-initialized msgbuf_ring from the flowring pool */
	flow_ring = dhd_prot_flowrings_pool_fetch(dhd, flow_ring_node->flowid);
	if (flow_ring == NULL) {
		DHD_ERROR(("%s: dhd_prot_flowrings_pool_fetch TX Flowid %d failed\n",
			__FUNCTION__, flow_ring_node->flowid));
		return BCME_NOMEM;
	}

	DHD_GENERAL_LOCK(dhd, flags);

	/* Request for ctrl_ring buffer space */
	flow_create_rqst = (tx_flowring_create_request_t *)
		dhd_prot_alloc_ring_space(dhd, ctrl_ring, 1, &alloced, FALSE);

	if (flow_create_rqst == NULL) {
		dhd_prot_flowrings_pool_release(dhd, flow_ring_node->flowid, flow_ring);
		DHD_ERROR(("%s: Flow Create Req flowid %d - failure ring space\n",
			__FUNCTION__, flow_ring_node->flowid));
		DHD_GENERAL_UNLOCK(dhd, flags);
		return BCME_NOMEM;
	}

	flow_ring_node->prot_info = (void *)flow_ring;

	/* Common msg buf hdr */
	flow_create_rqst->msg.msg_type = MSG_TYPE_FLOW_RING_CREATE;
	flow_create_rqst->msg.if_id = (uint8)flow_ring_node->flow_info.ifindex;
	flow_create_rqst->msg.request_id = htol32(0); /* TBD */

	flow_create_rqst->msg.epoch = ctrl_ring->seqnum % H2D_EPOCH_MODULO;
	ctrl_ring->seqnum++;

	/* Update flow create message */
	flow_create_rqst->tid = flow_ring_node->flow_info.tid;
	flow_create_rqst->item_type = flow_ring->item_type;
	flow_create_rqst->flow_ring_id = htol16((uint16)flow_ring_node->flowid);
	memcpy(flow_create_rqst->sa, flow_ring_node->flow_info.sa, sizeof(flow_create_rqst->sa));
	memcpy(flow_create_rqst->da, flow_ring_node->flow_info.da, sizeof(flow_create_rqst->da));
	/* CAUTION: ring::base_addr already in Little Endian */
	HADDR64_SET(flow_create_rqst->haddr64, flow_ring->base_addr);

	flow_create_rqst->max_items = htol16(flow_ring->max_items);
	flow_create_rqst->len_item = htol16(flow_ring->item_size);

	DHD_INFO(("%s: %s: Send Flow Create Req flow ID %d for peer " MACDBG
		" prio %d ifindex %d\n", dhd_ifname(dhd, flow_ring_node->flow_info.ifindex),
		__FUNCTION__, flow_ring_node->flowid, MAC2STRDBG(flow_ring_node->flow_info.da),
		flow_ring_node->flow_info.tid, flow_ring_node->flow_info.ifindex));

	/* Update the flow_ring's WRITE index */
	dhd_prot_flow_ring_write_complete(dhd, flow_ring_node, (void*)NULL, 0);

	/* update control subn ring's WR index and ring doorbell to dongle */
	dhd_prot_ring_write_complete(dhd, ctrl_ring, flow_create_rqst, 1);

#if defined(BCM_DHD_RUNNER)
	if (DHD_FLOWRING_RNR_OFFL(flow_ring_node)) {
		ASSERT(dhd->state < DHD_STATE_DETACH_STARTED);
		dhd_runner_notify(dhd->runner_hlp, H2R_FLRING_ENAB_NOTIF,
		flow_ring_node->flowid, 0);
	}
#endif /* BCM_DHD_RUNNER */

	DHD_GENERAL_UNLOCK(dhd, flags);

	return BCME_OK;
} /* dhd_prot_flow_ring_create */

/** called on receiving MSG_TYPE_FLOW_RING_CREATE_CMPLT message from dongle */
static void
dhd_prot_flow_ring_create_response_process(dhd_pub_t *dhd, void *msg)
{
	tx_flowring_create_response_t *flow_create_resp = (tx_flowring_create_response_t *)msg;

	DHD_INFO(("%s: Flow Create Response status = %d Flow %d\n", __FUNCTION__,
		ltoh16(flow_create_resp->cmplt.status),
		ltoh16(flow_create_resp->cmplt.flow_ring_id)));

	dhd_bus_flow_ring_create_response(dhd->bus,
		ltoh16(flow_create_resp->cmplt.flow_ring_id),
		ltoh16(flow_create_resp->cmplt.status));
}

void
dhd_prot_print_flow_ring(dhd_pub_t *dhd, void *msgbuf_flow_info,
	struct bcmstrbuf *strbuf, const char * fmt)
{
	msgbuf_ring_t *flow_ring = (msgbuf_ring_t *)msgbuf_flow_info;
	uint16 rd, wr, max;
	uint16 host_rd, host_wr;
	dhd_prot_t *prot = dhd->prot;

	/* Get write/read indices from dongle's memory */
	dhd_bus_cmn_readshared(dhd->bus, &rd, RING_RD_UPD, flow_ring->id);
	dhd_bus_cmn_readshared(dhd->bus, &wr, RING_WR_UPD, flow_ring->id);
	max = flow_ring->max_items;

	/* H2D COMMON/DYNAMIC RING */
	if (DHD_IS_COMMON_H2D(prot, flow_ring->id) || DHD_IS_DYNAMIC_H2D(prot, flow_ring->id)) {
		if (DMA_INDX_ENAB(dhd->dma_d2h_ring_upd_support))
			host_rd = dhd_prot_dma_indx_get(dhd, H2D_DMA_INDX_RD_UPD, flow_ring->id);
		else
			host_rd = flow_ring->rd;

		/* Read RxPost WR from DMA index array when Runner RxCpl offload is enabled.
		 * Because the correct WR value is in DMA index array updated by Runner.
		 */
		if ((HWA_RXPOST_ACTIVE(flow_ring) &&
#if defined(BCM_DHD_RUNNER)
			!DHD_RNR_OFFL_RXCMPL(dhd) &&
#endif
			TRUE) || !DMA_INDX_ENAB(dhd->dma_h2d_ring_upd_support)) {
			host_wr = flow_ring->wr;
		}
		else
			host_wr = dhd_prot_dma_indx_get(dhd, H2D_DMA_INDX_WR_UPD, flow_ring->id);
	/* H2D FLOWRING  */
	} else if (DHD_IS_FLOWRING(prot, flow_ring->id)) {
		if (DMA_INDX_ENAB(dhd->dma_d2h_ring_upd_support))
			host_rd = dhd_prot_dma_indx_get(dhd, H2D_DMA_INDX_RD_UPD, flow_ring->id);
		else
			host_rd = flow_ring->rd;

		if (DMA_INDX_ENAB(dhd->dma_h2d_ring_upd_support))
			host_wr = dhd_prot_dma_indx_get(dhd, H2D_DMA_INDX_WR_UPD, flow_ring->id);
		else
			host_wr = flow_ring->wr;
	/* D2H RING */
	} else {
		/* Although _dhd_prot_schedule_runner() will update TXCPL and RXCPL RD index
		 * from DMA index array to flow_ring->rd, let's just print host_rd from DMA index
		 * array.  It's more accurately.
		 */
		if ((HWA_TXCPL_ACTIVE(flow_ring) &&
#if defined(BCM_DHD_RUNNER)
			!DHD_RNR_OFFL_TXSTS(dhd) &&
#endif
			TRUE) ||
			(HWA_RXCPL_ACTIVE(flow_ring) &&
#if defined(BCM_DHD_RUNNER)
			!DHD_RNR_OFFL_RXCMPL(dhd) &&
#endif
			TRUE) ||
			!DMA_INDX_ENAB(dhd->dma_h2d_ring_upd_support))
			host_rd = flow_ring->rd;
		else
			host_rd = dhd_prot_dma_indx_get(dhd, D2H_DMA_INDX_RD_UPD, flow_ring->id);

		if (DMA_INDX_ENAB(dhd->dma_d2h_ring_upd_support))
			host_wr = dhd_prot_dma_indx_get(dhd, D2H_DMA_INDX_WR_UPD, flow_ring->id);
		else
			host_wr = flow_ring->wr;
	}

	if (PCIE_HBQD(dhd) && (DHD_IS_FLOWRING(prot, flow_ring->id))) {
		uint32 qd;
		uint32 host_qd;

		dhd_bus_cmn_readshared(dhd->bus, &qd, RING_QDWR_UPD, flow_ring->id);
		qd = PCIE_HBQD_QD(qd);
		if (DMA_INDX_ENAB(dhd->dma_h2d_ring_upd_support))
			host_qd = PCIE_HBQD_QD(dhd_prot_pcie_hbqd_indx_get(dhd,
				H2D_DMA_INDX_WR_UPD, flow_ring->id));
		else
			host_qd = flow_ring->qd;

		if (fmt == NULL)
			fmt = "RD %d:%d WR %d,%d:%d,%d MAX %d\n";
		bcm_bprintf(strbuf, fmt, rd, host_rd, qd, wr, host_qd, host_wr, max);
	} else {
		if (fmt == NULL)
			fmt = "RD %d:%d WR %d:%d MAX %d\n";

		bcm_bprintf(strbuf, fmt, rd, host_rd, wr, host_wr, max);
	}
}

void
dhd_prot_print_info(dhd_pub_t *dhd, struct bcmstrbuf *strbuf)
{
	dhd_prot_t *prot = dhd->prot;
	msgbuf_ring_t *ring;
	uint32 i;

	bcm_bprintf(strbuf, "CtrlPost: ");
	dhd_prot_print_flow_ring(dhd, &prot->h2dring_ctrl_subn, strbuf, NULL);

	bcm_bprintf(strbuf, "CtrlCpl: ");
	dhd_prot_print_flow_ring(dhd, &prot->d2hring_ctrl_cpln, strbuf, NULL);

	bcm_bprintf(strbuf, "RxPost: ");
	bcm_bprintf(strbuf, "RBP %d MAX %d ", prot->rxbufpost, prot->max_rxbufpost);
	dhd_prot_print_flow_ring(dhd, &prot->h2dring_rxp_subn, strbuf, NULL);

	FOREACH_RING_IN_D2HRING_RX_CPLN(prot, ring, i) {
		bcm_bprintf(strbuf, "RxCpl[%d]: ", i);
		dhd_prot_print_flow_ring(dhd, ring, strbuf, NULL);
	}

	bcm_bprintf(strbuf, "TxCpl: ");
	dhd_prot_print_flow_ring(dhd, &prot->d2hring_tx_cpln, strbuf, NULL);

	bcm_bprintf(strbuf, "active_tx_count %d	 pktidmap_avail %d  dummy_txcpl %d\n",
		prot->active_tx_count, DHD_PKTID_AVAIL(prot->pktid_map_handle),
		prot->dummy_txcpl);
#if defined(DHD_PCIE_PKTID_PPI)
	{
		dhd_pktid_map_ppi_t *map = (dhd_pktid_map_ppi_t*)prot->pktid_map_handle;

		bcm_bprintf(strbuf, "pktidmap_ppi: mode %d hi: 0x%x idx/ptr %ld/%ld\n",
			map->ppi_mode, map->ref_addr_hi, map->pi_hits, map->pp_hits);

		if (map->pi_map) {
			bcm_pktid_map_dump(dhd->osh, map->pi_map, strbuf);
		}
	}
#endif /* DHD_PCIE_PKTID_PPI */

#ifdef BCM_PCAP
	if (prot->h2d_pcap_subn) {
		bcm_bprintf(strbuf, "PCAP-Post: ");
		dhd_prot_print_flow_ring(dhd, prot->h2d_pcap_subn, strbuf, NULL);
	}
	if (prot->d2h_pcap_cpln) {
		bcm_bprintf(strbuf, "PCAP-Cpl: ");
		dhd_prot_print_flow_ring(dhd, prot->d2h_pcap_cpln, strbuf, NULL);
	}
#endif /* BCM_PCAP */

#ifdef BCM_HMO_EVENT_RING
	if (DHD_HMO_EVENT_EN(dhd) && prot->d2h_hmo_event_cpln) {
		bcm_bprintf(strbuf, "HMOEventCpl: ");
		dhd_prot_print_flow_ring(dhd, prot->d2h_hmo_event_cpln, strbuf, NULL);
	}
#endif /* BCM_HMO_EVENT_RING */
}

/**
 * Deletes one specific flow ring
 */
int
dhd_prot_flow_ring_delete(dhd_pub_t *dhd, flow_ring_node_t *flow_ring_node)
{
	tx_flowring_delete_request_t *flow_delete_rqst;
	dhd_prot_t *prot = dhd->prot;
	unsigned long flags = 0;
	uint16 alloced = 0;
	msgbuf_ring_t *ring = &prot->h2dring_ctrl_subn;

	DHD_GENERAL_LOCK(dhd, flags);

#if defined(BCM_DHD_RUNNER)
	if (DHD_FLOWRING_RNR_OFFL(flow_ring_node)) {
		ASSERT(dhd->state < DHD_STATE_DETACH_INTERFACES_DELETED);
		dhd_runner_notify(dhd->runner_hlp, H2R_FLRING_DISAB_NOTIF,
		                  flow_ring_node->flowid, 0);
	}
#endif /* BCM_DHD_RUNNER */

	/* Request for ring buffer space */
	flow_delete_rqst = (tx_flowring_delete_request_t *)
		dhd_prot_alloc_ring_space(dhd, ring, 1, &alloced, FALSE);

	if (flow_delete_rqst == NULL) {
		DHD_GENERAL_UNLOCK(dhd, flags);
		DHD_ERROR(("%s: Flow Delete Req - failure ring space\n", __FUNCTION__));
		return BCME_NOMEM;
	}

	/* Common msg buf hdr */
	flow_delete_rqst->msg.msg_type = MSG_TYPE_FLOW_RING_DELETE;
	flow_delete_rqst->msg.if_id = (uint8)flow_ring_node->flow_info.ifindex;
	flow_delete_rqst->msg.request_id = htol32(0); /* TBD */

	flow_delete_rqst->msg.epoch = ring->seqnum % H2D_EPOCH_MODULO;
	ring->seqnum++;

	/* Update Delete info */
	flow_delete_rqst->flow_ring_id = htol16((uint16)flow_ring_node->flowid);
	flow_delete_rqst->reason = htol16(BCME_OK);

	DHD_INFO(("%s: %s: Send Flow Delete Req RING ID %d for peer " MACDBG
		" prio %d ifindex %d\n", dhd_ifname(dhd, flow_ring_node->flow_info.ifindex),
		__FUNCTION__, flow_ring_node->flowid, MAC2STRDBG(flow_ring_node->flow_info.da),
		flow_ring_node->flow_info.tid, flow_ring_node->flow_info.ifindex));

	/* update ring's WR index and ring doorbell to dongle */
	dhd_prot_ring_write_complete(dhd, ring, flow_delete_rqst, 1);
	DHD_GENERAL_UNLOCK(dhd, flags);

	return BCME_OK;
}

static void BCMFASTPATH
dhd_prot_flow_ring_fastdelete(dhd_pub_t *dhd, uint16 flowid, uint16 rd_idx)
{
	flow_ring_node_t *flow_ring_node;
	msgbuf_ring_t *ring;
	host_txbuf_cmpl_t txstatus;
	uint16 wr_idx;
	void *txp_wi_start;

	if (flowid >= dhd->num_flow_rings) {
		DHD_ERROR(("%s: invalid flowid %d from dongle (num_flow_rings %d)\n",
			__FUNCTION__, flowid, dhd->num_flow_rings));
		return;
	}

	flow_ring_node = DHD_FLOW_RING(dhd, flowid);
	ring = (msgbuf_ring_t *)flow_ring_node->prot_info;
	/* prot_info is only assigned once the flow ring is actually created
	 * (dhd_prot_flow_ring_create()); an in-range but never-created flowid
	 * still leaves it NULL, so guard against that before dereferencing.
	 */
	if (ring == NULL) {
		DHD_ERROR(("%s: flowid %d has no prot_info (never created)\n",
			__FUNCTION__, flowid));
		return;
	}
	DHD_INFO(("%s: FAST delete ring, flowid=%d, rd_idx=%d, wr_idx=%d\n",
		__FUNCTION__, flowid, rd_idx, ring->wr));

#if defined(BCM_DHD_RUNNER)
	if (DHD_FLOWRING_RNR_OFFL(flow_ring_node)) {
	    dhd_runner_notify(dhd->runner_hlp, H2R_FLRING_FLUSH_NOTIF, flowid, rd_idx);
	    return;
	}
#endif /* BCM_DHD_RUNNER */

	memset(&txstatus, 0, sizeof(txstatus));
	txstatus.compl_hdr.flow_ring_id = flowid;
	txstatus.cmn_hdr.if_id = flow_ring_node->flow_info.ifindex;
	wr_idx = ring->wr;

	/* Bound check to prevent non-terminating loop when rd_idx is greater than ring depth */
	if (rd_idx >= ring->max_items) {
		DHD_ERROR(("%s: invalid read_idx %u >= max_items %u\n",
			__FUNCTION__, rd_idx, ring->max_items));
		return;
	}

	while (wr_idx != rd_idx) {
		if (wr_idx) {
			wr_idx--;
		} else {
			wr_idx = ring->max_items - 1;
		}
		txp_wi_start = ((char *)DHD_RING_BGN_VA(ring) + (wr_idx * ring->item_size));

		switch (ring->item_type) {
			case MSGBUF_WI_WI64: /* Legacy Work item */
			{
				host_txbuf_post_t *wi64 = (host_txbuf_post_t *)txp_wi_start;
				txstatus.cmn_hdr.request_id = wi64->cmn_hdr.request_id;
				break;
			}
			case MSGBUF_WI_CWI32:
			{
				hwa_txpost_cwi32_t *cwi32 = (hwa_txpost_cwi32_t *)txp_wi_start;
				txstatus.cmn_hdr.request_id = cwi32->host_pktid;
				break;
			}
			case MSGBUF_WI_CWI64:
			{
				hwa_txpost_cwi64_t *cwi64 = (hwa_txpost_cwi64_t *)txp_wi_start;
				txstatus.cmn_hdr.request_id = cwi64->host_pktid;
				break;
			}
			default:
				DHD_ERROR(("%s Invalid item_type %u\n", __FUNCTION__,
					ring->item_type));
				ASSERT(0);
		}
		dhd_prot_txstatus_process(dhd, &txstatus);
	}
}

/** invoked after the dongle sends a delete completion response to this DHD */
static void
dhd_prot_flow_ring_delete_response_process(dhd_pub_t *dhd, void *msg)
{
	tx_flowring_delete_response_t *flow_delete_resp = (tx_flowring_delete_response_t *)msg;

	DHD_INFO(("%s: Flow Delete Response status = %d\n", __FUNCTION__,
		flow_delete_resp->cmplt.status));

	/* Ensure the flow_ring_id is less than the allocated size of the
	 * host flow-ring table
	 */
	if (flow_delete_resp->cmplt.flow_ring_id >= dhd->num_flow_rings) {
		DHD_ERROR(("%s: invalid flow_ring_id %u >= %u\n", __FUNCTION__,
			flow_delete_resp->cmplt.flow_ring_id, dhd->num_flow_rings));
		return;
	}

	if ((dhd->fast_delete_ring_support) &&
		(flow_delete_resp->cmplt.status == BCME_OK)) {
		dhd_prot_flow_ring_fastdelete(dhd, flow_delete_resp->cmplt.flow_ring_id,
			flow_delete_resp->read_idx);
	}
	dhd_bus_flow_ring_delete_response(dhd->bus, flow_delete_resp->cmplt.flow_ring_id,
		flow_delete_resp->cmplt.status);
}

int
dhd_prot_flow_ring_flush(dhd_pub_t *dhd, flow_ring_node_t *flow_ring_node)
{
	tx_flowring_flush_request_t *flow_flush_rqst;
	dhd_prot_t *prot = dhd->prot;
	unsigned long flags = 0;
	uint16 alloced = 0;
	msgbuf_ring_t *ring = &prot->h2dring_ctrl_subn;

	DHD_GENERAL_LOCK(dhd, flags);

	/* Request for ring buffer space */
	flow_flush_rqst = (tx_flowring_flush_request_t *)
		dhd_prot_alloc_ring_space(dhd, ring, 1, &alloced, FALSE);
	if (flow_flush_rqst == NULL) {
		DHD_GENERAL_UNLOCK(dhd, flags);
		DHD_ERROR(("%s: Flow Flush Req - failure ring space\n", __FUNCTION__));
		return BCME_NOMEM;
	}

	/* Common msg buf hdr */
	flow_flush_rqst->msg.msg_type = MSG_TYPE_FLOW_RING_FLUSH;
	flow_flush_rqst->msg.if_id = (uint8)flow_ring_node->flow_info.ifindex;
	flow_flush_rqst->msg.request_id = htol32(0); /* TBD */

	flow_flush_rqst->msg.epoch = ring->seqnum % H2D_EPOCH_MODULO;
	ring->seqnum++;

	flow_flush_rqst->flow_ring_id = htol16((uint16)flow_ring_node->flowid);
	flow_flush_rqst->reason = htol16(BCME_OK);

	DHD_INFO(("%s: Send Flow Flush Req\n", __FUNCTION__));

	/* update ring's WR index and ring doorbell to dongle */
	dhd_prot_ring_write_complete(dhd, ring, flow_flush_rqst, 1);
	DHD_GENERAL_UNLOCK(dhd, flags);

	return BCME_OK;
} /* dhd_prot_flow_ring_flush */

static void
dhd_prot_flow_ring_flush_response_process(dhd_pub_t *dhd, void *msg)
{
	tx_flowring_flush_response_t *flow_flush_resp = (tx_flowring_flush_response_t *)msg;

	DHD_INFO(("%s: Flow Flush Response status = %d\n", __FUNCTION__,
		flow_flush_resp->cmplt.status));

	dhd_bus_flow_ring_flush_response(dhd->bus, flow_flush_resp->cmplt.flow_ring_id,
		flow_flush_resp->cmplt.status);
}

/**
 * Request dongle to configure soft doorbells for D2H rings. Host populated soft
 * doorbell information is transferred to dongle via the d2h ring config control
 * message.
 */
void
dhd_msgbuf_ring_config_d2h_soft_doorbell(dhd_pub_t *dhd)
{
#if defined(DHD_D2H_SOFT_DOORBELL_SUPPORT)
	uint16 ring_idx;
	uint8 *msg_next;
	void *msg_start;
	uint16 alloced = 0;
	unsigned long flags = 0;
	dhd_prot_t *prot = dhd->prot;
	ring_config_req_t *ring_config_req;
	bcmpcie_soft_doorbell_t *soft_doorbell;
	msgbuf_ring_t *ctrl_ring = &prot->h2dring_ctrl_subn;
	uint16 d2h_rings = BCMPCIE_D2H_COMMON_MSGRINGS;

	/*
	 * Legacy IPC Rev or older dongle image only has 1 RxCpl, 3 D2H common rings.
	 * So here only dongle maximum D2H rings need to be configured.
	*/
	if (prot->max_rxcpln_rings == 1) {
		/* Remove 3 RxCpl rings */
		ASSERT(BCMPCIE_D2H_COMMON_MSGRINGS == 6);
		d2h_rings -= 3;
	}
	DHD_ERROR(("Config doorbell for d2h_rings <%u>\n", d2h_rings));

	/* Claim space for d2h_ring number of d2h_ring_config_req_t messages */
	DHD_GENERAL_LOCK(dhd, flags);
	msg_start = dhd_prot_alloc_ring_space(dhd, ctrl_ring, d2h_rings, &alloced, TRUE);

	if (msg_start == NULL) {
		DHD_ERROR(("%s Msgbuf no space for %d D2H ring config soft doorbells\n",
			__FUNCTION__, d2h_rings));
		DHD_GENERAL_UNLOCK(dhd, flags);
		return;
	}

	msg_next = (uint8*)msg_start;

	for (ring_idx = 0; ring_idx < d2h_rings; ring_idx++) {

		/* position the ring_config_req into the ctrl subm ring */
		ring_config_req = (ring_config_req_t *)msg_next;

		/* Common msg header */
		ring_config_req->msg.msg_type = MSG_TYPE_D2H_RING_CONFIG;
		ring_config_req->msg.if_id = 0;
		ring_config_req->msg.flags = 0;

		ring_config_req->msg.epoch = ctrl_ring->seqnum % H2D_EPOCH_MODULO;
		ctrl_ring->seqnum++;

		ring_config_req->msg.request_id = htol32(DHD_FAKE_PKTID); /* unused */

		/* Ring Config subtype and d2h ring_id */
		ring_config_req->subtype = htol16(D2H_RING_CONFIG_SUBTYPE_SOFT_DOORBELL);
		ring_config_req->ring_id = htol16(DHD_D2H_RINGID(prot, ring_idx));

		/* Host soft doorbell configuration */
		soft_doorbell = &prot->soft_doorbell[ring_idx];

		ring_config_req->soft_doorbell.value = htol32(soft_doorbell->value);
		ring_config_req->soft_doorbell.haddr.high =
			htol32(soft_doorbell->haddr.high);
		ring_config_req->soft_doorbell.haddr.low =
			htol32(soft_doorbell->haddr.low);
		ring_config_req->soft_doorbell.items = htol16(soft_doorbell->items);
		ring_config_req->soft_doorbell.msecs = htol16(soft_doorbell->msecs);

		DHD_INFO(("%s: Soft doorbell haddr 0x%08x 0x%08x value 0x%08x\n",
			__FUNCTION__, ring_config_req->soft_doorbell.haddr.high,
			ring_config_req->soft_doorbell.haddr.low,
			ring_config_req->soft_doorbell.value));

		msg_next = msg_next + ctrl_ring->item_size;
	}

	/* update control subn ring's WR index and ring doorbell to dongle */
	dhd_prot_ring_write_complete(dhd, ctrl_ring, msg_start, d2h_rings);
	DHD_GENERAL_UNLOCK(dhd, flags);
#endif /* DHD_D2H_SOFT_DOORBELL_SUPPORT */
}

static void
dhd_pcap_pkt_to_haddr64(dhd_pub_t *dhd, haddr64_t *h, void *p)
{
	dmaaddr_t pa = DMA_MAP(dhd->osh, PKTDATA(dhd->osh, p),
			PKTLEN(dhd->osh, p), DMA_TX, p, 0);
	dhd_base_addr_htolpa(h, pa);
}

static inline void
dhd_prot_pcap_send_pkt_to_dongle(dhd_pub_t *dhd, void *pkt, uint32 pktid)
{
	unsigned long flags = 0;
	uint16 alloced = 0;
	pcap_d11pkt_req_t *req;
	msgbuf_ring_t *ring = &dhd->prot->h2dring_ctrl_subn;

	DHD_GENERAL_LOCK(dhd, flags);
	req = dhd_prot_alloc_ring_space(dhd, ring, 1, &alloced, FALSE);

	if (!req) {
		DHD_ERROR(("%s: Cannot allocate ring space\n", __FUNCTION__));
		dhd_prot_packet_free(dhd, pktid, PKTTYPE_PCAP_RX);
		goto send_to_dongle_exit;
	}

	req->msg.msg_type = MSG_TYPE_PCAP_D11PKT_REQ;
	req->msg.epoch = ring->seqnum % H2D_EPOCH_MODULO;
	ring->seqnum++;

	dhd_pcap_pkt_to_haddr64(dhd, &req->data_buf_haddr64, pkt);
	req->host_pktid = pktid;
	req->pktlen = (uint32) PKTLEN(dhd->osh, pkt);
	dhd_prot_ring_write_complete(dhd, ring, req, 1);

	dhd->pcap.mgmt_pkts_sent++;

send_to_dongle_exit:
	DHD_GENERAL_UNLOCK(dhd, flags);
}

static inline void
dhd_prot_pcap_d11pkt_resp_process(dhd_pub_t *dhd, void *msg)
{
	pcap_d11pkt_resp_t *resp = (pcap_d11pkt_resp_t *)msg;
	unsigned long flags = 0;

	if (resp->host_pktid) {
		dhd->pcap.mgmt_pkts_acked++;
		DHD_GENERAL_LOCK(dhd, flags);
		dhd_prot_packet_free(dhd, resp->host_pktid, PKTTYPE_PCAP_RX);
		DHD_GENERAL_UNLOCK(dhd, flags);
	}
}

#ifdef BCM_PCAP
static inline bool
dhd_prot_pcap_is_ap_bound_pkt(dhd_pub_t *dhd, void *pkt, uint16 len)
{
	/* pkt:[ rxhdr ][ phy rxs ][ pad ][ plcp ][ mac header ... ] */
	struct dot11_header *h;
	uint16 hwrxoff;
	bool send_to_dongle;
	uint16 subtype;
	d11rxhdr_t *rxhdr = (d11rxhdr_t *)pkt;

	/* Broadcast frames also need to be sent do dongle */
	hwrxoff = sizeof(d11rxhdr_t) + D11PHYRXSTS_LEN + RXHDR_GET_PAD_LEN(rxhdr);
	h = (struct dot11_header *)(((uint8 *)rxhdr) + hwrxoff + D11_RXPLCP_LEN_GE128);
	send_to_dongle = ETHER_ISMULTI(&h->a1);

	send_to_dongle |= (RXHDR_GE129_PROMISC(rxhdr) == 0);

	send_to_dongle &= RXS_GE129_VALID_UCODE_STS(rxhdr);

	/* sanity check dma_flags - for mgmt/ctl packets that need to go to WL driver,
	 * dma_flags will be 0 always.
	 */
	 send_to_dongle &= D11RXHDR_GE129_ACCESS_VAL(rxhdr, dma_flags) == 0;

	/* filter control packets except those needed by WL: BAR, PSPOLL, NDPA.
	 * WL driver drops everything else, so reduce overhead by dropping them here.
	 * ==> fc.type != control OR BAR,PSPOLL,NDPA
	 */
	subtype = FC_SUBTYPE(h->fc);
	send_to_dongle &= (!(FC_TYPE(h->fc) == FC_TYPE_CTL)) |
		(subtype == FC_SUBTYPE_NDPA) |
		(subtype == FC_SUBTYPE_BLOCKACK_REQ) |
		(subtype == FC_SUBTYPE_PS_POLL);
	/* Do not re-send NULL data */
	send_to_dongle &= !(FC_TYPE(h->fc) == FC_TYPE_DATA && FC_SUBTYPE_ANY_NULL(subtype));

	/* Filter beamforming report action frames: the dongle does not process
	 * these and they are large, so suppressing them reduces overhead.
	 * Drop management-action frames matching:
	 *   HT  (cat=7)  action 5 (Noncompressed Beamforming)
	 *   HT  (cat=7)  action 6 (Compressed Beamforming)
	 *   VHT (cat=21) action 0 (Compressed Beamforming)
	 *   HE  (cat=30) action 0 (Compressed Beamforming)
	 *   EHT (cat=36) action 0 (Compressed Beamforming)
	 * Both protected and unprotected variants are handled.
	 */
	if (send_to_dongle &&
		FC_TYPE(h->fc) == FC_TYPE_MNG &&
		((subtype == FC_SUBTYPE_ACTION) || (subtype == FC_SUBTYPE_ACTION_NOACK))) {

		uint16 body_off = hwrxoff + D11_RXPLCP_LEN_GE128 +
			(uint16)sizeof(struct dot11_management_header);
		bool body_valid = TRUE;

		/* For protected frames (FC_WEP set), the action body is preceded
		 * by an IV field.  Determine its length by examining bit 5
		 * (DOT11_EXT_IV_FLAG) of byte 3 of the IV:
		 *   No extended IV  => Pre-RSNA / WEP      : DOT11_IV_LEN  (4 bytes)
		 *   Extended IV set => RSNA / TKIP or CCMP : DOT11_IV_TKIP_LEN (8 bytes)
		 */
		if (ltoh16(h->fc) & FC_WEP) {
			uint16 iv_len;

			/* Need at least 4 bytes to safely read the ext-IV flag */
			if ((body_off + DOT11_IV_LEN) > len) {
				body_valid = FALSE;
			} else {
				iv_len = (((const uint8 *)rxhdr)[body_off + 3] &
					DOT11_EXT_IV_FLAG) ?
					DOT11_IV_TKIP_LEN :  /* RSNA: TKIP or CCMP */
					DOT11_IV_LEN;        /* Pre-RSNA: WEP */
				body_off += iv_len;
			}
		}

		if (body_valid && (body_off + DOT11_ACTION_HDR_LEN) <= len) {
			const uint8 *body = (const uint8 *)rxhdr + body_off;
			uint8 cat = body[DOT11_ACTION_CAT_OFF];
			uint8 act = body[DOT11_ACTION_ACT_OFF];

			if ((cat == DOT11_ACTION_CAT_HT &&
			     (act == DOT11_ACTION_ID_HT_NONCBF ||
			      act == DOT11_ACTION_ID_HT_CBF)) ||
			    (cat == DOT11_ACTION_CAT_VHT &&
			     act == DOT11_VHT_ACTION_CBF) ||
			    (cat == DOT11_ACTION_CAT_HE &&
			     act == DOT11_ACTION_ID_HE_CBF) ||
			    (cat == DOT11_ACTION_CAT_EHT &&
			     act == DOT11_ACTION_ID_EHT_CBF)) {
				send_to_dongle = FALSE;
			}
		}
	}

	return send_to_dongle;
}

/* This function is returns the number of payload bytes in DATA frames */
static inline uint16
dhd_pcap_data_len(dhd_pub_t *dhd, void *pkt)
{
	/* pkt:[ rxhdr ][ phy rxs ][ pad ][ plcp ][ mac header ... ] */
	struct dot11_header *h;
	uint16 hdr_offset;
	d11rxhdr_t *rxhdr;
	uint16 type;
	uint16 subtype;
	uint16 len;

	rxhdr = (d11rxhdr_t *)PKTDATA(dhd->osh, pkt);
	hdr_offset = sizeof(d11rxhdr_t) + D11PHYRXSTS_LEN +
			RXHDR_GET_PAD_LEN(rxhdr) + D11_RXPLCP_LEN_GE128;

	h = (struct dot11_header *)(((uint8 *)rxhdr) + hdr_offset);

	type = (ltoh16(h->fc) & FC_TYPE_MASK) >> FC_TYPE_SHIFT;
	subtype = (ltoh16(h->fc) & FC_SUBTYPE_MASK) >> FC_SUBTYPE_SHIFT;

	/* Return 1 for non-data packets and NULL/QoS NULL data frames */
	if ((type != FC_TYPE_DATA) || ((type == FC_TYPE_DATA) && (FC_SUBTYPE_ANY_NULL(subtype)))) {
		return 1;
	} else {
		if (PKTLEN(dhd->osh, pkt) < (hdr_offset + sizeof(struct dot11_header))) {
			DHD_ERROR(("%s() BAD LEN %d, need at least %d\n", __FUNCTION__,
				PKTLEN(dhd->osh, pkt),
				hdr_offset + (int)sizeof(struct dot11_header)));
			return 0;
		}
		len = PKTLEN(dhd->osh, pkt) - hdr_offset - sizeof(struct dot11_header);
		ASSERT(len <= PCAP_PKT_BUFSZ);
		return (len);
	}
	return 0;
}
#else
static inline bool
dhd_prot_pcap_is_ap_bound_pkt(dhd_pub_t *dhd, void *pkt, uint16 len)
{
	BCM_REFERENCE(len);
	return FALSE;
}

static inline uint16
dhd_pcap_data_len(dhd_pub_t *dhd, void *pkt)
{
	return 0;
}
#endif /* BCM_PCAP */

#ifdef BCM_PCAP
/* If the Rx MAX Len (maxlen) is enabled and configured, this function figures out what
 * the maxlen should be for the pkt and then sets the pkt len to that value.
 *
 * Return:
 *  TRUE : PKT should be processed by the caller, maxlen applied (if configured)
 *  FALSE: Caller should drop the pkt
 */
static bool
dhd_pcap_check_maxlen(dhd_pub_t *dhd, void *pkt, d11rxhdr_t *rxh, uint16 len,
		uint8 *pcap_rx_promisc_type)
{
	uint16 pkt_data_len;

	/* If this is a simple rx promisc frame, we expect a full MAC header in the
	 * data, so we can determine the frame len of data frames
	 */
	if ((*pcap_rx_promisc_type == PCAP_PKT_RX_PROMISC)) {
		/* return 1 for mgmt, ctrl and NULL data frames */
		pkt_data_len = dhd_pcap_data_len(dhd, pkt);
	} else if ((*pcap_rx_promisc_type == PCAP_PKT_RX_PROMISC_MULTI_FIRST)) {
		/* This is the first in a multi-buffer, apply maxlen to only the first
		 * in a multi-buffer, since only the first has a MAC header, all inter
		 * and last buffers will be dropped.
		 * Set pcap_rx_promisc_type to treat this truncated first as a normal simple
		 * promisc Rx.
		 * The assumption here is that maxlen will always be less than PCAP_PKT_BUFSZ.
		 *	See PCAP_MAXLEN_BYTES
		 * The data len is the a full rx buffer less the rxstatus header, phystatus,
		 * padding, and PLCP.
		 */
		pkt_data_len = PCAP_PKT_BUFSZ -
			(sizeof(d11rxhdr_t)+ D11PHYRXSTS_LEN +
				RXHDR_GET_PAD_LEN(rxh) + D11_RXPLCP_LEN_GE128);
		*pcap_rx_promisc_type = PCAP_PKT_RX_PROMISC;

		/* Account for this as a MULIT */
		dhd->pcap.pcap_multi_succ++;

	} else {
		/* maxlen is configured force and this is an inter or last of a multi-buf,
		 * so tell the caller to drop it, we only keep the first one.
		 */
		pkt_data_len = 0;
	}

	/* Limit the PCAP copy size */
	if (pkt_data_len > dhd->pcap.pcap_maxlen) {
		if (len > (pkt_data_len - dhd->pcap.pcap_maxlen)) {
			PKTSETLEN(dhd->osh, pkt,
					len - (pkt_data_len - dhd->pcap.pcap_maxlen));
			PCAP_SKB_PKTFLAGS((struct sk_buff *)pkt) |= PCAP_PKTFLAG_TRUNC;
		} else {
			DHD_ERROR(("wl%d: %s(): bad len %d, %d\n", dhd->unit, __FUNCTION__,
					len, (pkt_data_len - dhd->pcap.pcap_maxlen)));
		}
	}

	/* maxlen has been enforced as needed, tell caller to process the pkt */
	if (pkt_data_len) {
		return TRUE;
	} else {
		return FALSE;
	}
}

static void
dhd_prot_pcap_tx_msg(dhd_pub_t *dhd, void *pkt, int8 noise)
{
	struct sk_buff *skb;
	pcap_tx_hdr_t *pcap_hdr;
	uint16 len;

	if ((!dhd->pcap.pcap_if.radiotap_enabled) || (!PCAP_CFG_TXCOPY(dhd->pcap.pcap_config))) {
		PKTFREE(dhd->osh, pkt, TRUE);
		return;
	}

	dhd->pcap.local_tx_pkts++;

	/*
	 * For local Tx Copy pkts, we need to pull the actual
	 * pkt length from the pcap_tx_hdr
	 */
	pcap_hdr = (pcap_tx_hdr_t *)PKTDATA(dhd->osh, pkt);

	/*
	 * The len in the pcap_tx_hdr is just the 802.11 frame
	 * len, so add on the size of the pcap_tx_hdr too
	 */

	ASSERT(pcap_hdr->pkt_cnt == 1);

	if (pcap_hdr->pkt_cnt != 1) {
		DHD_ERROR(("dhd%d: %s: tx pkthdr pktcnt=%d size=%d\n",
			dhd->unit, __FUNCTION__, pcap_hdr->pkt_cnt, pcap_hdr->pkt_size[0]));
		if (dhd_msg_level & DHD_ERROR_VAL) {
			prhex("bad pkt", PKTDATA(dhd->osh, pkt), 512);
		}

		PKTFREE(dhd->osh, pkt, TRUE);
		return;
	}
	/* bound packet buf size */
	len = MIN(PCAP_PKT_BUFSZ, pcap_hdr->pkt_size[0] + sizeof(pcap_tx_hdr_t));

	skb = dhd_pcap_dup(dhd, pkt, len, PCAP_PKT_TX_LOCAL_COPY);

	if (skb) {
		PCAP_SKB_PKTNOISE(skb) = noise;
		if (dhd_pcap_queue(dhd, skb) != BCME_OK) {
			PKTFREE(dhd->osh, skb, TRUE);
		}
	}

	PKTFREE(dhd->osh, pkt, TRUE);
}

static void
dhd_prot_pcap_rx_msg(dhd_pub_t *dhd, void *pkt, bool dongle_processed, int8 noise)
{
	unsigned long flags = 0;
	uint16 len;
	uint16 totlen;
	bool capture, send_to_dongle = FALSE;
	uint8 pcap_rx_promisc_type = PCAP_PKT_RX_PROMISC;
	void *pktdata = PKTDATA(dhd->osh, pkt);
	d11rxhdr_t *rxh;
	struct sk_buff *skb = NULL;
	uint16 skb_len = PCAP_MON_SCALE * PCAP_PKT_BUFSZ; /* length of (reassembled) skb data */

	/* TODO: After d11.h is split off, unify this */
	rxh = (d11rxhdr_t *) pktdata;

	len = D11RXHDR_FRAMELEN(rxh) + sizeof(d11rxhdr_t) + D11PHYRXSTS_LEN;
	totlen = len;

	PCAP_SKB_PKTFLAGS((struct sk_buff *)pkt) |= PCAP_PKTFLAG_PROMISC;

	/* Check if we're in the middle of aggregating a multi-buffer Rx */
	if (dhd->pcap.pcap_multi_cnt) {
		DHD_PKT_PCAP(("dhd%d: %s: [promisc multi] cnt = %d multi_len = %d avail %d\n",
			dhd->unit, __FUNCTION__, dhd->pcap.pcap_multi_cnt, dhd->pcap.pcap_multi_len,
			dhd_pcap_queue_avail(dhd)));
		dhd->pcap.pcap_multi_cnt--;
		/* If cnt is not 0 we are expecting more buffers, so mark
		 * this as an interim buffer. Otherwise this is the last
		 * expected for this multi-buffer aggregation
		 */
		if (dhd->pcap.pcap_multi_cnt) {
			skb_len = len = PCAP_PKT_BUFSZ;
			if (dhd->pcap.pcap_multi_len <= PCAP_PKT_BUFSZ) {
				DHD_ERROR(("dhd%d: %s multi_cnt %d multi_len %d total len %d"
					"num of desc %d\n", dhd->unit, __FUNCTION__,
					dhd->pcap.pcap_multi_cnt, dhd->pcap.pcap_multi_len, totlen,
					RXHDR_DMA_FLAGS_RXS_NUMDESC(rxh)));
			}
			ASSERT(dhd->pcap.pcap_multi_len > PCAP_PKT_BUFSZ);
			dhd->pcap.pcap_multi_len -= PCAP_PKT_BUFSZ;
			pcap_rx_promisc_type = PCAP_PKT_RX_PROMISC_MULTI_INTRM;
		} else {
			if (dhd->pcap.pcap_multi_len > PCAP_PKT_BUFSZ) {
				DHD_ERROR(("dhd%d: %s multi_cnt %d multi_len %d total len %d"
					"num of desc %d\n", dhd->unit, __FUNCTION__,
					dhd->pcap.pcap_multi_cnt, dhd->pcap.pcap_multi_len, totlen,
					RXHDR_DMA_FLAGS_RXS_NUMDESC(rxh)));
			}
			ASSERT(dhd->pcap.pcap_multi_len <= PCAP_PKT_BUFSZ);
			/* leftover len */
			skb_len = len = dhd->pcap.pcap_multi_len;
			dhd->pcap.pcap_multi_len = 0;
			pcap_rx_promisc_type = PCAP_PKT_RX_PROMISC_MULTI_LAST;
		}
	} else if (RXS_GE129_VALID_UCODE_STS(rxh)) {
		/* The RXs seems to be valid, check if this is the first in a multi-buffer promisc
		 * Rx frame
		 */
		DHD_PKT_PCAP(("dhd%d: %s: [rx] len %d desc %d avail %d\n",
			dhd->unit, __FUNCTION__, len, RXHDR_DMA_FLAGS_RXS_NUMDESC(rxh) + 1,
			dhd_pcap_queue_avail(dhd)));
		if (len > PCAP_PKT_BUFSZ) {
			if ((((RXHDR_DMA_FLAGS_RXS_NUMDESC(rxh) + 1) * PCAP_PKT_BUFSZ) >= len) &&
				((RXHDR_DMA_FLAGS_RXS_NUMDESC(rxh) * PCAP_PKT_BUFSZ) < len) &&
				(RXHDR_DMA_FLAGS_RXS_NUMDESC(rxh) <= PCAP_MON_SCALE)) {
				/* Since len is more than a single max and
				 * NUMDESC is non-zero, this must be the
				 * first in a multi-buffer frame
				 */
				pcap_rx_promisc_type = PCAP_PKT_RX_PROMISC_MULTI_FIRST;

				/* Save off expected number of descriptors
				 * (it's base 0, so 0 is 1, 1 is 2...
				 */
				dhd->pcap.pcap_multi_cnt = RXHDR_DMA_FLAGS_RXS_NUMDESC(rxh);
				dhd->pcap.pcap_multi_len = len - PCAP_PKT_BUFSZ;
				dhd->pcap.pcap_multi_capt = TRUE;
				skb_len = len;
			} else {
				/* This case can happen infrequently when the promiscuous mode is
				 * disabled and a large packet is received. It seems to be a
				 * hardware idiosyncracy when reseting the DMA in the middle of a
				 * multi buffer receive.
				 */
				DHD_PKT_PCAP(("dhd%d: %s: Bad RX length %d desc %d\n", dhd->unit,
					__FUNCTION__, len, RXHDR_DMA_FLAGS_RXS_NUMDESC(rxh)));
				if (DHD_PKT_PCAP_ON()) {
					prhex("Packet:", PKTDATA(dhd->osh, pkt), PCAP_PKT_BUFSZ);
				}
				PKTFREE(dhd->osh, pkt, FALSE);
				return;
			}
		}
	} else {
		/* The ucode header is not valid. Handle non-first buffer in a multi-buf RX */
		if (RXHDR_GET_AMSDU(rxh)) {
			skb_len = PCAP_MON_SCALE * PCAP_PKT_BUFSZ;
		} else {
			skb_len = len;
		}
		DHD_PKT_PCAP(("dhd%d: %s: [rx] len %d skb_len %d desc %d amsdu/mrxs:0x%x\n",
			dhd->unit, __FUNCTION__, len, skb_len, RXHDR_DMA_FLAGS_RXS_NUMDESC(rxh) + 1,
			RXHDR_GET_AMSDU(rxh)));

		if (len > PCAP_PKT_BUFSZ) {
			DHD_PKT_PCAP(("%s(): Bad Rx status and len!\n", __FUNCTION__));
			if (DHD_PKT_PCAP_ON()) {
				prhex("Packet:", PKTDATA(dhd->osh, pkt), PCAP_PKT_BUFSZ);
			}
			PKTFREE(dhd->osh, pkt, FALSE);
			return;
		}
	}
	len = MIN(PCAP_PKT_BUFSZ, len);
	PKTSETLEN(dhd->osh, pkt, len);
	dhd->pcap.tot_pkts_recd++;

	/* Set send_to_dongle only when RX Promisc is enabled */
	if (PCAP_CFG_PROMISC(dhd->pcap.pcap_config) && (dongle_processed == FALSE)) {
		send_to_dongle = dhd_prot_pcap_is_ap_bound_pkt(dhd, pktdata, len);
	}

	/* Only send mgmt pkts back to DHD and packets to the radiotap if
	 * if the radiotap intf is present and promisc capture is enabled.
	 */
	if (dhd->pcap.pcap_if.radiotap_enabled) {
		if (PCAP_CFG_PROMISC(dhd->pcap.pcap_config)) {
			/* If this is a simple promisc Rx or the FIRST in
			 * a multi-buffer, check the filter to see if
			 * this type should be processed.  Need to set the
			 * pcap_multi_capt appropriately so we know to keep
			 * subsequent multi-buffers or not.
			 */
			if (pcap_rx_promisc_type == PCAP_PKT_RX_PROMISC ||
				(pcap_rx_promisc_type == PCAP_PKT_RX_PROMISC_MULTI_FIRST)) {

				capture = dhd_prot_pcap_rx_filter(dhd, pkt);

				if (pcap_rx_promisc_type == PCAP_PKT_RX_PROMISC_MULTI_FIRST) {
					/* pcap_multi_cap TRUE to capture all multi-buffers */
					bool avail = dhd_pcap_queue_avail(dhd) >
						(dhd->pcap.pcap_multi_cnt + 1);

					dhd->pcap.pcap_multi_capt = capture = capture && avail;

				}
			} else {
				/* Must be in the process of reassembling a multi-buffer, so only
				 * process if pcap_mulit_cap is TRUE
				 */
				capture = dhd->pcap.pcap_multi_capt;
			}
			if (pcap_rx_promisc_type != PCAP_PKT_RX_PROMISC) {
				/* Don't send multi-buffers back down */
				send_to_dongle = FALSE;
			}

			if (send_to_dongle) {
				if (capture) {
					skb = dhd_pcap_copy(dhd, pkt, PCAP_PKT_RX_PROMISC);
					dhd->pcap.mgmt_pkts_recd++;
				}
			} else if (capture) {
				/* Since this is not going back down to the
				 * dongle this is not a mgmt frame so,
				 * check if maxlen is configured.
				 * If the packet is not filtered due to
				 * maxlen, allocate an skb, otherwise
				 * drop this pkt and pick up the next one
				 */
				if (DHD_PCAP_RXCPY_KEEP_BYTES(dhd) && dhd->pcap.pcap_maxlen) {
					if (!dhd_pcap_check_maxlen(dhd, pkt, rxh, len,
						&pcap_rx_promisc_type)) {
						/* Free pkt, get next one */
						PKTFREE(dhd->osh, pkt, FALSE);
						return;
					}
				}
				skb = dhd_pcap_dup(dhd, pkt, skb_len,
					pcap_rx_promisc_type);
			}
		} else if (PCAP_CFG_RXCOPY(dhd->pcap.pcap_config)) {
			skb = dhd_pcap_dup(dhd, pkt, len, PCAP_PKT_RX_PROMISC);
			dhd->pcap.mgmt_pkts_recd++;
		}

		if (skb) {
			PCAP_SKB_PKTNOISE(skb) = noise;
			if (dhd_pcap_queue(dhd, skb) != BCME_OK) {
				PKTFREE(dhd->osh, skb, FALSE);
			}
		}
	}
	if (send_to_dongle) {
		/*
		 * ap-bound packets are freed after they are
		 * processed by the dongle.
		 */
		uint32 new_pktid;
		dmaaddr_t pa;

		DHD_GENERAL_LOCK(dhd, flags);
		pa = DMA_MAP(dhd->osh, pktdata, len, DMA_RX, pkt, 0);
		/* Need to generate a new pktid as earlier one is freed */
		new_pktid = DHD_NATIVE_TO_PKTID(dhd, dhd->prot->pktid_map_handle, pkt, pa, len,
			DMA_RX, PKTTYPE_PCAP_RX);
		DHD_GENERAL_UNLOCK(dhd, flags);

		if (new_pktid == BCM_PKTID_INVALID) {
			DHD_ERROR(("%s: Pktid pool depleted\n", __FUNCTION__));
			DMA_UNMAP(dhd->osh, pa, len, DMA_RX, 0, DHD_DMAH_NULL);
			PKTFREE(dhd->osh, pkt, FALSE);
			return;
		}
		dhd_prot_pcap_send_pkt_to_dongle(dhd, pkt, new_pktid);
	} else {
		PKTFREE(dhd->osh, pkt, FALSE);
	}
}

static void
dhd_prot_d2h_pcap_ring_cmplt_process(dhd_pub_t *dhd, void *msg)
{
	pcap_cpl_awi64_t *awi = (pcap_cpl_awi64_t *)msg;
	int i;
	unsigned long flags = 0;
	void *pkt;
	uint8 *pktdata;
	uint32 pktid;
	bool flush = FALSE;
	uint32 pkttype = PKTTYPE_INVALID;
	bool dongle_processed = FALSE;
	bool pcap_test_pkt = FALSE;

	if (awi->msg.flags & CMN_MSG_HDR_FLAG_FLUSH) {
		/* dongle is completing unused packet; recycle it */
		flush = TRUE;
	}
	if (awi->msg.flags & CMN_MSG_HDR_FLAG_TX) {
		pkttype = PKTTYPE_PCAP_TX;
	} else if (awi->msg.flags & CMN_MSG_HDR_FLAG_PROMISC_RX) {
		pkttype = PKTTYPE_PCAP_RX;
		dongle_processed = FALSE;

		if (awi->msg.request_id == DHD_D2H_PCAP_REQ_PKTID) {
			pcap_test_pkt = TRUE;
		}

	} else if (awi->msg.flags & CMN_MSG_HDR_FLAG_RX) {
		/* Forwarded msg already processed by dongle (not "ap bound") */
		pkttype = PKTTYPE_PCAP_RX;
		dongle_processed = TRUE;
	}

	if (!flush && pkttype == PKTTYPE_INVALID) {
		int k;
		uint32 *x;
		DHD_ERROR(("%s: invalid pkt awi: msgtype=%d flags=0x%x epoch=%d reqid=0x%x\n",
		   __FUNCTION__, awi->msg.msg_type, awi->msg.flags,
		   awi->msg.epoch, awi->msg.request_id));

		for (k = 0; k < PCAP_AWI_AGGR; k++) {
			x = (uint32 *)&awi->host_pkt_info[k];
			DHD_ERROR(("{%x,%x} ", x[0], x[1]));
		}

		DHD_ERROR(("\n"));

		ASSERT(0);
		return;
	}

	/* iterated over each host packet in the aggregate work item */
	for (i = 0; i < PCAP_AWI_AGGR; i++) {
		pktid = awi->host_pkt_info[i].host_pktid;

		if (pktid) {
#if defined(BCM_PKTID_AUDIT_RING)
			DHD_PKTID_AUDIT(dhd, dhd->prot->pktid_map_handle, pktid,
				BCM_PKTID_DUPLICATE_FREE);
#endif /* BCM_PKTID_AUDIT_RING */
			DHD_GENERAL_LOCK(dhd, flags);
			/* Packets are added to the pktid map with type PKTTYPE_PCAP_RX only */
			pkt = dhd_prot_packet_get(dhd, pktid, PKTTYPE_PCAP_RX, TRUE);
			if (!pkt) {
				DHD_GENERAL_UNLOCK(dhd, flags);
				DHD_ERROR(("%s: PCAP NULL pkt\n", __FUNCTION__));
				continue;
			}

			PCAP_SKB_PKTFLAGS((struct sk_buff *)pkt) = 0;
			dhd->prot->pcap_post.cpl_count++;

			DHD_GENERAL_UNLOCK(dhd, flags);

			if (flush) {
				PKTFREE(dhd->osh, pkt, FALSE);
				continue;
			}

			if (pcap_test_pkt) {
				/* Test message pattern - wl pcap_test */
				PKTFREE(dhd->osh, pkt, FALSE);
				continue;
			}

			pktdata = PKTDATA(dhd->osh, pkt);
			if (pkttype == PKTTYPE_PCAP_RX) {
				dhd_prot_pcap_rx_msg(dhd, pkt, dongle_processed,
						awi->host_pkt_info[i].noise);
			} else if (pkttype == PKTTYPE_PCAP_TX) {
				dhd_prot_pcap_tx_msg(dhd, pkt, awi->host_pkt_info[i].noise);
			} else {
				DHD_ERROR(("%s: Invalid pkt type %d\r\n", __FUNCTION__, pkttype));
				dhd->pcap.inv_pkttype_cpl++;
				PKTFREE(dhd->osh, pkt, TRUE);
			}
		}
	}
}
#endif /* BCM_PCAP */

static void
dhd_prot_d2h_ring_config_cmplt_process(dhd_pub_t *dhd, void *msg)
{
	DHD_INFO(("%s: Ring Config Response - status %d ringid %d\n",
		__FUNCTION__, ltoh16(((ring_config_resp_t *)msg)->compl_hdr.status),
		ltoh16(((ring_config_resp_t *)msg)->compl_hdr.flow_ring_id)));
}

int
dhd_prot_ringupd_dump(dhd_pub_t *dhdp, struct bcmstrbuf *b)
{
	uint32 *ptr;
	uint32 value;
	uint32 i;
	uint32 max_h2d_rings = dhd_bus_max_h2d_rings(dhdp->bus);
	dhd_prot_t *prot = dhdp->prot;

	OSL_CACHE_INV(dhdp->osh, (void *)prot->d2h_dma_indx_wr_buf.va,
		prot->d2h_dma_indx_wr_buf.len);

	ptr = (uint32 *)(prot->d2h_dma_indx_wr_buf.va);

	bcm_bprintf(b, "\n max_tx_rings %u\n", max_h2d_rings);

	bcm_bprintf(b, "\nRPTR block H2D common rings, 0x%px\n", (void*)ptr);
	value = ltoh32(*ptr);
	bcm_bprintf(b, "\tH2D CTRL: value 0x%04x\n", value);
	ptr++;
	value = ltoh32(*ptr);
	bcm_bprintf(b, "\tH2D RXPOST: value 0x%04x\n", value);

	ptr++;
	bcm_bprintf(b, "RPTR block Flow rings , 0x%px\n", (void*)ptr);
	for (i = BCMPCIE_H2D_COMMON_MSGRINGS; i < max_h2d_rings; i++) {
		value = ltoh32(*ptr);
		bcm_bprintf(b, "\tflowring ID %u: value 0x%04x\n", i, value);
		ptr++;
	}

	OSL_CACHE_INV(dhdp->osh, (void *)prot->h2d_dma_indx_rd_buf.va,
		prot->h2d_dma_indx_rd_buf.len);

	ptr = (uint32 *)(prot->h2d_dma_indx_rd_buf.va);

	bcm_bprintf(b, "\nWPTR block D2H common rings, 0x%px\n", (void*)ptr);
	value = ltoh32(*ptr);
	bcm_bprintf(b, "\tD2H CTRLCPLT: value 0x%04x\n", value);
	ptr++;
	value = ltoh32(*ptr);
	bcm_bprintf(b, "\tD2H TXCPLT: value 0x%04x\n", value);
	ptr++;
	value = ltoh32(*ptr);
	bcm_bprintf(b, "\tD2H RXCPLT: value 0x%04x\n", value);

	return 0;
}

uint32
dhd_prot_metadata_dbg_set(dhd_pub_t *dhd, bool val)
{
	ASSERT(0);

	return 0U;
}

uint32
dhd_prot_metadata_dbg_get(dhd_pub_t *dhd)
{
	ASSERT(0);

	return 0U;
}

uint32
dhd_prot_metadatalen_set(dhd_pub_t *dhd, uint32 val, bool rx)
{
	ASSERT(0);

	return 0U;
}

uint32
dhd_prot_metadatalen_get(dhd_pub_t *dhd, bool rx)
{
	ASSERT(0);

	return 0U;
}

/** optimization to write "n" tx items at a time to ring */
uint32
dhd_prot_txp_threshold(dhd_pub_t *dhd, bool set, uint32 val)
{
	dhd_prot_t *prot = dhd->prot;

	if (set)
		prot->txp_threshold = (uint16)val;
	val = prot->txp_threshold;

	return val;
}

#ifdef DHD_RX_CHAINING

static INLINE void BCMFASTPATH
dhd_rxchain_reset(rxchain_info_t *rxchain)
{
	rxchain->pkt_count = 0;
}

static void BCMFASTPATH
dhd_rxchain_frame(dhd_pub_t *dhd, void *pkt, uint ifidx)
{
	uint8 *eh;
	uint8 prio;
	dhd_prot_t *prot = dhd->prot;
	rxchain_info_t *rxchain = &prot->rxchain;

	ASSERT(!PKTISCHAINED(pkt));
	ASSERT(PKTCLINK(pkt) == NULL);
	ASSERT(PKTCGETATTR(pkt) == 0);

	eh = PKTDATA(dhd->osh, pkt);
	prio = IP_TOS46(eh + ETHER_HDR_LEN) >> IPV4_TOS_PREC_SHIFT;

	if (rxchain->pkt_count && !(PKT_CTF_CHAINABLE(dhd, ifidx, eh, prio, rxchain->h_sa,
		rxchain->h_da, rxchain->h_prio)))
	{
		/* Different flow - First release the existing chain */
		dhd_rxchain_commit(dhd);
	}

	/* For routers, with HNDCTF, link the packets using PKTSETCLINK, */
	/* so that the chain can be handed off to CTF bridge as is. */
	if (rxchain->pkt_count == 0) {
		/* First packet in chain */
		rxchain->pkthead = rxchain->pkttail = pkt;

		/* Keep a copy of ptr to ether_da, ether_sa and prio */
		rxchain->h_da = ((struct ether_header *)eh)->ether_dhost;
		rxchain->h_sa = ((struct ether_header *)eh)->ether_shost;
		rxchain->h_prio = prio;
		rxchain->ifidx = ifidx;
		rxchain->pkt_count++;
	} else {
		/* Same flow - keep chaining */
		PKTSETCLINK(rxchain->pkttail, pkt);
		rxchain->pkttail = pkt;
		rxchain->pkt_count++;
	}

	if ((dhd_rx_pkt_chainable(dhd, ifidx)) && (!ETHER_ISMULTI(rxchain->h_da)) &&
		((((struct ether_header *)eh)->ether_type == HTON16(ETHER_TYPE_IP)) ||
		(((struct ether_header *)eh)->ether_type == HTON16(ETHER_TYPE_IPV6)))) {
		PKTSETCHAINED(dhd->osh, pkt);
		PKTCINCRCNT(rxchain->pkthead);
		PKTCADDLEN(rxchain->pkthead, PKTLEN(dhd->osh, pkt));
	} else {
		dhd_rxchain_commit(dhd);
		return;
	}

	/* If we have hit the max chain length, dispatch the chain and reset */
	if (rxchain->pkt_count >= DHD_PKT_CTF_MAX_CHAIN_LEN) {
		dhd_rxchain_commit(dhd);
	}
}

static void BCMFASTPATH
dhd_rxchain_commit(dhd_pub_t *dhd)
{
	dhd_prot_t *prot = dhd->prot;
	rxchain_info_t *rxchain = &prot->rxchain;

	if (rxchain->pkt_count == 0)
		return;

	/* Release the packets to dhd_linux */
	dhd_bus_rx_frame(dhd->bus, rxchain->pkthead, rxchain->ifidx, rxchain->pkt_count);

	/* Reset the chain */
	dhd_rxchain_reset(rxchain);
}

#endif /* DHD_RX_CHAINING */

#if defined(BCM_DHD_RUNNER)
static INLINE void _dhd_prot_schedule_runner(dhd_pub_t *dhd,
	msgbuf_ring_t *ring, int is_tx_complete);

static INLINE void
_dhd_prot_schedule_runner(dhd_pub_t *dhd, msgbuf_ring_t *ring, int is_tx_complete)
{
	uint8 *msg_addr;
	uint32 msg_len;

	msg_addr = dhd_prot_get_read_addr(dhd, ring, &msg_len);
	if (msg_addr == NULL)
		return;

	if (is_tx_complete) {
		dhd_runner_notify(dhd->runner_hlp, H2R_TX_COMPL_NOTIF, 0, 0);
	} else {
		dhd_runner_notify(dhd->runner_hlp, H2R_RX_COMPL_NOTIF, 0, 0);
	}

}

void
dhd_prot_schedule_runner(dhd_pub_t *dhd)
{
	if (DHD_RNR_OFFL_TXSTS(dhd)) {
		_dhd_prot_schedule_runner(dhd, &dhd->prot->d2hring_tx_cpln, 1);
	}

	if (DHD_RNR_OFFL_RXCMPL(dhd)) {
		_dhd_prot_schedule_runner(dhd, dhd->prot->d2hring_rx_cpln, 0);
	}
}

/** called on MSG_TYPE_TX_STATUS message received from dongle for non-accelerated packets */
void
dhd_prot_runner_txstatus_process(dhd_pub_t *dhd, void* msg)
{
	dhd_prot_t *prot = dhd->prot;
	DHD_LOCK(dhd);

	if (!DHD_RNR_OFFL_TXSTS(dhd)) {
		/* Runner should never send this message if txsts is not offloaded */
		DHD_ERROR(("%s: Unexpected TX_STATUS from Runner\r\n", __FUNCTION__));
		ASSERT(FALSE);
		DHD_UNLOCK(dhd);
		return;
	}

	if (prot->txpost_item_type == MSGBUF_WI_WI64) {
		flow_ring_node_t *flow_ring_node;
		host_txbuf_cmpl_t * txstatus;
		int	ifidx;
		uint16 flowid;
		txstatus = (host_txbuf_cmpl_t *)msg;
		flowid = ltoh16(txstatus->compl_hdr.flow_ring_id);

		/* Add bound check on flow_ring_id as the message is received from external path,
		 * reject IDs 0 and 1 (the common H2D control/rxbuf rings), which are never
		 * valid data flow ring indices.
		 */
		if ((flowid < FLOWID_RESERVED) || (flowid >= dhd->num_flow_rings)) {
			DHD_ERROR(("%s: invalid flow_ring_id %d\r\n", __FUNCTION__, flowid));
			DHD_UNLOCK(dhd);
			return;
		}
		flow_ring_node = DHD_FLOW_RING(dhd, flowid);
		ifidx = flow_ring_node->flow_info.ifindex;
		ASSERT(flow_ring_node->flowid == flowid);

		if (DHD_FLOWRING_RNR_OFFL(flow_ring_node)) {
#if defined(DHD_RNR_NO_NONACCPKT_TXSTSOFFL)
			if (DHD_RNR_OFFL_NONACCPKT_TXSTS(dhd)) {
				/* Runner should never send this message on offloaded ring */
				DHD_ERROR(("%s: %s: Unexpected TX_STATUS from Runner on flowring"
					"<%d>\r\n",
					dhd_ifname(dhd, ifidx), __FUNCTION__,
					flow_ring_node->flowid));
				ASSERT(FALSE);
				DHD_UNLOCK(dhd);
				return;
			} else {
				dmaaddr_t pa;
				void *pkt = NULL;
				uint32 pktid;

				pkt = ((dhd_runner_txsts_t*)msg)->pkt;
				if (pkt != NULL) {
					unsigned long flags = 0;

					/* If pkt pointer is specified, need to convert pkt to
					 * request_id
					 */
					OSL_VIRT_TO_PHYSADDR(dhd->osh, PKTDATA(dhd->osh, pkt), pa);

					/* locks required to protect circular buffer accesses */
					DHD_GENERAL_LOCK(dhd, flags);

					/* Create a unique 32-bit packet id */
					pktid = DHD_NATIVE_TO_PKTID(dhd, prot->pktid_map_handle,
						pkt, pa, PKTLEN(dhd->osh, pkt), DMA_TX,
						PKTTYPE_DATA_TX);

#if defined(DHD_PCIE_PKTID)
					if (pktid == BCM_PKTID_INVALID) {
						DHD_ERROR(("%s: %s Pktid pool depleted.\n",
							dhd_ifname(dhd, ifidx), __FUNCTION__));
						ASSERT(FALSE);
						/* Free the packet */
						PKTFREE(dhd->osh, pkt, TRUE);
						DHD_GENERAL_UNLOCK(dhd, flags);
						DHD_UNLOCK(dhd);
						return;
					}
#endif /* DHD_PCIE_PKTID */

					DHD_INFO(("Got pktid[0x%x] for NON accelerated TXPKT[0x%p]"
						"\r\n",
						pktid, pkt));
					txstatus->cmn_hdr.request_id = htol32(pktid);
					prot->active_tx_count++;

					DHD_GENERAL_UNLOCK(dhd, flags);
				}
			}
#else /* !DHD_RNR_NO_NONACCPKT_TXSTSOFFL */
			/* Runner should never send this message on offloaded ring */
			DHD_ERROR(("%s: %s: Unexpected TX_STATUS from Runner on flowring <%d>\r\n",
				dhd_ifname(dhd, ifidx), __FUNCTION__, flow_ring_node->flowid));
			DHD_UNLOCK(dhd);
			ASSERT(FALSE);
			return;
#endif /* !DHD_RNR_NO_NONACCPKT_TXSTSOFFL */
		}
		/*
		 * interface index is not available from Runner
		 * Fill the interface index from ring id info
		 */
		txstatus->cmn_hdr.if_id = ifidx;

		dhd_prot_txstatus_process(dhd, msg);
	} else {
		void *pkt = ((dhd_runner_txsts_t*)msg)->pkt;
		/*
		 * pkt is valid for offloaded flow ring.
		 * for non-offloaded flow-rings, convert request_id to pkt
		 */
		if (!pkt) {
			ulong pa;
			uint32 len;

			pkt = DHD_PKTID_TO_NATIVE(dhd, prot->pktid_map_handle,
				ltoh32(((dhd_runner_txsts_t*)msg)->dngl_txsts.cmn_hdr.request_id),
				pa, len, PKTTYPE_DATA_TX);
		}

		if (pkt) {
#if defined(BCMPCIE)
			OSL_PREFETCH(pkt);
			dhd_txcomplete(dhd, pkt, true); /* pass up to upper OS layer */
#endif /* BCMPCIE */
#if defined(BCM_PCAP)
			if (PCAP_CFG_TXCOPY(dhd->pcap.pcap_config)) {
				uint16 pcap = ((dhd_runner_txsts_t*)msg)->dngl_txsts.tx_status;

				dhd_prot_process_pcap_txcpln(dhd, pcap, pkt, 0, 0);
			}
#endif /* BCM_PCAP */
			PKTFREE(dhd->osh, pkt, TRUE);
		} else { /* BAD: pkt == NULL */
			DHD_ERROR(("%s pkt received from runner is NULL pkt\n",
				__FUNCTION__));
		}
	}

	DHD_UNLOCK(dhd);
} /* dhd_prot_runner_txstatus_process */

/**
 * dhd_prot_runner_preinit
 * - Configure msgring format in the runner
 * - Update tx and rx offload status
 */
int
dhd_prot_runner_preinit(dhd_pub_t *dhdp)
{
	dhd_prot_t *prot = dhdp->prot;
	dhd_helper_status_t rnr_status;
	int rc;

	/*
	 * Configure Ring format (item_type and item_size) in the runner
	 *  00:15  ring type (MSGBUF_WI_XXX)
	 *  16:31  ring item size
	 */

	/** TxPost Flowring configuration */
	rc = dhd_runner_notify(dhdp->runner_hlp, H2R_MSGRING_FORMAT_NOTIF,
	    ID16_INVALID,
	    ((((unsigned long)prot->txpost_item_size) << 16) | prot->txpost_item_type));
	if (rc != BCME_OK) {
	    DHD_ERROR(("Failed to configure H2D TxPost ring size %u type %2u in runner\r\n",
	        prot->txpost_item_size, prot->txpost_item_type));
	    return rc;
	}

	/* Get current tx and rx offload status from dhd_runner */
	rc = dhd_runner_do_iovar(dhdp->runner_hlp, DHD_RNR_IOVAR_STATUS,
	    FALSE, (char*)&rnr_status, sizeof(rnr_status));
	if (rc != BCME_OK) {
	    DHD_ERROR(("Failed to get status from dhd_runner\r\n"));
	    return rc;
	}

#if defined(DHD_D2H_SOFT_DOORBELL_SUPPORT)
	/* Update the TX and RX offload status after pre-init stage */
	/* Tx Complete and Rx Complete by default processed by DHD */
	if (rnr_status.en_features.txoffl) {
	    DHD_RNR_SET_TXSTS_OFFL(dhdp);
#if defined(DHD_RNR_NO_NONACCPKT_TXSTSOFFL)
	    /*
	     * Disable TXSTS offload for dhd originated txpost packets
	     * and enable only for accelerated packets.
	     * DHD needs to process TXSTS for non-accelerated packets
	     * (e.g 802.1x) that are origniated from DHD
	     */
	    if (dhd_runner_notify(dhdp->runner_hlp, H2R_TXSTS_CONFIG_NOTIF,
	        DHD_RNR_TXSTS_CFG_ACCPKT_OFFL, 0) != BCME_OK)
#endif /* DHD_RNR_NO_NONACCPKT_TXSTSOFFL */
	    DHD_RNR_SET_NONACCPKT_TXSTS_OFFL(dhdp);
	} else {
	    /* Clear doorbell information */
	    memset(&prot->soft_doorbell[BCMPCIE_D2H_MSGRING_TX_COMPLETE_IDX],
	        0, sizeof(bcmpcie_soft_doorbell_t));
	}

	if (rnr_status.en_features.rxoffl) {
	    DHD_RNR_SET_RXCMPL_OFFL(dhdp);
	} else {
	    /* Clear doorbell information */
	    memset(&prot->soft_doorbell[BCMPCIE_D2H_MSGRING_RX_COMPLETE_IDX],
	        0, sizeof(bcmpcie_soft_doorbell_t));
	}
#endif /* DHD_D2H_SOFT_DOORBELL_SUPPORT */

	return rc;
} /* dhd_prot_runner_preinit */
#endif /* BCM_DHD_RUNNER */

#ifdef BCMHWA

void
dhd_prot_set_hwa_caps(dhd_pub_t *dhd, uint32 caps)
{
	dhd_prot_t *prot = dhd->prot;

	prot->hwa_caps = caps;
}

/* Setup HWA attribute for RxPost, TxCpl and RxCpl rings */
void
dhd_prot_set_hwa_attributes(dhd_pub_t *dhd)
{
	uint32 i;
	msgbuf_ring_t *ring;
	dhd_prot_t *prot = dhd->prot;

	/* RxPost */
	ring = &prot->h2dring_rxp_subn;
	if (prot->hwa_caps & PCIE_IPC_HCAP1_HWA_RXPOST_IDMA)
		ring->flag |= DHD_RING_FLAG_HWA_RXPOST;
	else
		ring->flag &= ~DHD_RING_FLAG_HWA_RXPOST;

	/* TxCpl */
	ring = &prot->d2hring_tx_cpln;
	if (prot->hwa_caps & PCIE_IPC_HCAP1_HWA_TXCPL_IDMA)
		ring->flag |= DHD_RING_FLAG_HWA_TXCPL;
	else
		ring->flag &= ~DHD_RING_FLAG_HWA_TXCPL;

	/* RxCpl */
	if (prot->hwa_caps & PCIE_IPC_HCAP1_HWA_RXCPL_IDMA) {
		FOREACH_RING_IN_D2HRING_RX_CPLN(prot, ring, i) {
			ring->flag |= DHD_RING_FLAG_HWA_RXCPL;
		}
	}
	else {
		FOREACH_RING_IN_D2HRING_RX_CPLN(prot, ring, i) {
			ring->flag &= ~DHD_RING_FLAG_HWA_RXCPL;
		}
	}
}

/* Update RxPost WR manually inorder to trigger iDMA again */
void
dhd_prot_rxpost_upd(dhd_pub_t *dhd)
{
	dhd_prot_t *prot = dhd->prot;
	msgbuf_ring_t *ring = &prot->h2dring_rxp_subn;
	uint32 u32_db_index;
	uint16 wr;

	wr = ring->wr;
#if defined(BCM_DHD_RUNNER)
	if (DHD_RNR_OFFL_RXCMPL(dhd)) {
		/* Get the wr index from DMA index array */
		wr = dhd_prot_dma_indx_get(dhd, H2D_DMA_INDX_WR_UPD, ring->id);
	}
#endif  /* BCM_DHD_RUNNER */
	if (prot->hwa_caps & PCIE_IPC_HCAP1_HWA_RXPOST_IDMA) {
		/* raise h2d interrupt */
		u32_db_index = BCM_SBF(wr, CH2_H2DEV_DB_INDEX_VAL) |
			BCM_SBF(DMA_TYPE_HWA_RXPOST, CH2_H2DEV_DB_DMA_TYPE);
		prot->db1_2_ring_fn(dhd->bus, u32_db_index, TRUE);
	}
}

static INLINE void
dhd_msgbuf_rxpost_reclaim(dhd_pub_t *dhd, msgbuf_ring_t *ring)
{
	dhd_prot_ring_reset(dhd, ring);

	if (DMA_INDX_ENAB(dhd->dma_h2d_ring_upd_support)) {
		dhd_prot_dma_indx_set(dhd, ring->wr, H2D_DMA_INDX_WR_UPD, ring->id);
	} else {
		dhd_bus_cmn_writeshared(dhd->bus, &(ring->wr), RING_WR_UPD, ring->id);
	}

	if (DMA_INDX_ENAB(dhd->dma_d2h_ring_upd_support)) {
		dhd_prot_dma_indx_set(dhd, ring->rd, H2D_DMA_INDX_RD_UPD, ring->id);
	} else {
		dhd_bus_cmn_writeshared(dhd->bus, &(ring->rd), RING_RD_UPD, ring->id);
	}
}

static void
dhd_prot_rxpost_reclaim_pkt(dhd_pub_t *dhd, uint32 pktid)
{
	unsigned long flags = 0;
	void *pkt;

	DHD_INFO(("%s pktid 0x%08x\n", __FUNCTION__, pktid));
	ASSERT(pktid != 0);

#if defined(BCM_PKTID_AUDIT_RING)
	DHD_PKTID_AUDIT(dhd, dhd->prot->pktid_map_handle, pktid, BCM_PKTID_DUPLICATE_FREE);
#endif /* BCM_PKTID_AUDIT_RING */

	DHD_GENERAL_LOCK(dhd, flags);

	pkt = dhd_prot_packet_get(dhd, pktid, PKTTYPE_DATA_RX, TRUE);
	OSL_PREFETCH(pkt);

	DHD_GENERAL_UNLOCK(dhd, flags);

	if (!pkt) {
		DHD_ERROR(("%s pktid<%u> mapped to NULL pkt\n",
			__FUNCTION__, pktid));
		return;
	}

	PKTFREE(dhd->osh, pkt, FALSE);
}

/* Reclaim all RxPost workitems and free packets. */
static void
dhd_prot_rxpost_reclaim(dhd_pub_t *dhdp)
{
	dhd_prot_t *prot;
	msgbuf_ring_t *ring;
	uint16 wr;
	uint16 rd;
	uint16 depth;
	uint16 items;
	uint16 i;
	uint32 available_len;
	uint32 pktid;
	void  *rxp_wi_start, *rxp_wi_end, *rxp_wi;

	prot = dhdp->prot;
	ring = &prot->h2dring_rxp_subn;

	if (!(prot->hwa_caps & PCIE_IPC_HCAP1_HWA_RXPOST_IDMA)) {
		return;
	}

	/* Refresh the rxpost submission common ring's rd index */
	dhd_msgbuf_rxbuf_post_refresh(dhdp, ring);

	wr = ring->wr;
	rd = ring->rd;
	depth = ring->max_items;

	while (rd != wr) {
		/* check for avail space, in number of ring items */
		items = READ_AVAIL_SPACE(wr, rd, depth);
		if (items == 0) {
			break;
		}

		ASSERT(items < ring->max_items);

		prot->rxbufpost -= items;

		/* if space is available, calculate address to be read */
		rxp_wi_start = (char*)ring->dma_buf.va + (rd * ring->item_size);

		/* update read pointer */
		if ((rd + items) >= depth) {
			rd = 0;
		} else {
			rd += items;
		}

		ASSERT(ring->rd < depth);

		/* convert items to bytes : available_len must be 32bits */
		available_len = (uint32)(items * ring->item_size);

		OSL_CACHE_INV(dhdp->osh, rxp_wi_start, available_len);

		/* Prefetch data to populate the cache */
		OSL_PREFETCH(rxp_wi_start);

		rxp_wi = rxp_wi_start;
		rxp_wi_end = rxp_wi_start + available_len;

		while (rxp_wi < rxp_wi_end) {
			/* Suport for various RxPost Work Item Formats */
			switch (ring->item_type)
			{
				case MSGBUF_WI_CWI32: /* Compact Work Item with 32b haddr */
				{
					hwa_rxpost_cwi32_t *cwi32 = (hwa_rxpost_cwi32_t *)rxp_wi;
					pktid = cwi32->host_pktid;
					if (pktid != BCM_PKTID_INVALID) {
						dhd_prot_rxpost_reclaim_pkt(dhdp, pktid);
					}
					break;
				}

				case MSGBUF_WI_CWI64: /* Compact Work Item with 64b haddr */
				{
					hwa_rxpost_cwi64_t *cwi64 = (hwa_rxpost_cwi64_t *)rxp_wi;
					pktid = cwi64->host_pktid;
					if (pktid != BCM_PKTID_INVALID) {
						dhd_prot_rxpost_reclaim_pkt(dhdp, pktid);
					}
					break;
				}

				case MSGBUF_WI_ACWI32: /* Aggregated Compact with 32b haddr */
				{
					hwa_rxpost_acwi32_t *acwi32 = (hwa_rxpost_acwi32_t *)rxp_wi;
					for (i = 0; i < 4; i++) {
						pktid = acwi32->host_pktid[i];
						if (pktid != BCM_PKTID_INVALID) {
							dhd_prot_rxpost_reclaim_pkt(dhdp, pktid);
						}
					}
					break;
				}

				case MSGBUF_WI_ACWI64: /* Aggregated Compact with 64b haddr */
				{
					hwa_rxpost_acwi64_t *acwi64 = (hwa_rxpost_acwi64_t *)rxp_wi;
					for (i = 0; i < 4; i++) {
						pktid = acwi64->host_pktid[i];
						if (pktid != BCM_PKTID_INVALID) {
							dhd_prot_rxpost_reclaim_pkt(dhdp, pktid);
						}
					}
					break;
				}

				default: ASSERT(0); break;
			} /* switch item_type */

			/* prepare to process next work item */
			rxp_wi = (uint8 *)rxp_wi + ring->item_size;
			OSL_PREFETCH(rxp_wi);
		}
	}

	/* Set the rxpost submission common ring's rd index and wr index to 0 */
	dhd_msgbuf_rxpost_reclaim(dhdp, ring);
}

void
dhd_prot_process_hwa_event(dhd_pub_t *dhd, uint32 reason)
{
	dhd_prot_t *prot;

	prot = dhd->prot;

	DHD_INFO(("%s reason 0x%08x\n", __FUNCTION__, reason));

	switch (reason) {
		case WLC_E_HWA_RX_STOP_REFILL:
			prot->rxpost_stop = TRUE;
			break;

		case WLC_E_HWA_RX_STOP:
			prot->rxpost_stop = TRUE;
			/* Reclaim all RxPost workitems and free packets. */
#if defined(BCM_DHD_RUNNER)
			if (DHD_RNR_OFFL_RXCMPL(dhd)) {
				msgbuf_ring_t *ring;
				uint16 i;

				/*
				 * Make sure all RX Complete rings are processed by Runner
				 * before issuing RXPOST_REINIT
				 */
				FOREACH_RING_IN_D2HRING_RX_CPLN(prot, ring, i) {
					uint16 wr, rd;
					int timeout = DHD_RXCPL_DRAIN_WAIT_TIME;

					do {
						/* Get the rd/wr index from DMA index array */
						rd = dhd_prot_dma_indx_get(dhd, D2H_DMA_INDX_RD_UPD,
								ring->id);
						wr = dhd_prot_dma_indx_get(dhd, D2H_DMA_INDX_WR_UPD,
								ring->id);

						if (rd == wr) break;

						OSL_DELAY(1000);
					} while (--timeout);

					if (timeout == 0) {
						DHD_ERROR(("%s dhd%d RXCple[%d] Ring drain timedout"
							" rd [%d] wr [%d]\n",
							__FUNCTION__, dhd->unit, i, rd, wr));
					}
				}

				/* Reclaim and re-init the RxPost WI */
				dhd_runner_notify(dhd->runner_hlp, H2R_RXPOST_REINIT_NOTIF, 0, 0);
			} else
#endif /* BCM_DHD_RUNNER */
			{
				dhd_prot_rxpost_reclaim(dhd);
			}
			dhd_prot_rxpost_upd(dhd);
			break;

		case WLC_E_HWA_RX_POST:
			prot->rxpost_stop = FALSE;
			/* Redo rxbuf_post to dongle */
#if defined(BCM_DHD_RUNNER)
			/* Nothing to do for Rx DoR, handled during RX_POST_STOP */
			if (!DHD_RNR_OFFL_RXCMPL(dhd))
#endif /* BCM_DHD_RUNNER */
			{
				dhd_msgbuf_rxbuf_post(dhd, FALSE);
			}
			/* Update WR manually, we need it in STA mode */
			dhd_prot_rxpost_upd(dhd);
			dhd_hwa_event(dhd);
			break;

		case WLC_E_HWA_RX_REINIT:
			prot->rxpost_stop = FALSE;
			/* Redo rxbuf_post to dongle */
#if defined(BCM_DHD_RUNNER)
			/* Nothing to do for Rx DoR, handled during RX_POST_STOP */
			if (!DHD_RNR_OFFL_RXCMPL(dhd))
#endif /* BCM_DHD_RUNNER */
			{
				dhd_msgbuf_rxbuf_post(dhd, FALSE);
			}
			dhd_hwa_event(dhd);
			break;

		case WLC_E_HWA_DHD_DUMP:
			dhd_dump_to_kernelog(dhd);
			/* Update WR manually, for debug purpose */
			dhd_prot_rxpost_upd(dhd);
			break;

		default:
			DHD_ERROR(("Unknown HWA event <%u>\n", reason));
			break;
	}
}
#endif /* BCMHWA */

char *
dhd_prot_cpudbg_decode(dhd_pub_t *dhdp, wl_cpudbg_entry_t *cpudbg_entry, uint cpudbg_kconsole)
{
	char *dbgstrs_bin = NULL, *cp = NULL;
	dhd_bus_t *bus = dhdp->bus;
	char pfx_buf[32];
	char *str_p = "";
	dbgstr_id_t stringId = cpudbg_entry->stringId;
	bool valid = TRUE;
	uint32 max_id;
	uint32 *hwevt_msglevel_p = (uint32 *)((uint8*)(dhdp->cpudbg_hme) +
		OFFSETOF(cpudbg_hme_t, hwevt_msglevel));
	uint32 corerev = dhd_macdbg_corerev(dhdp);

	/* Revid > 140 includes hw-generated drop count entries */
	if ((corerev > 140) && (stringId.u32 == CPU_DBG_SID_DROP)) {
		dhdp->cpudbg_ctrs.total_drop_ct += cpudbg_entry->param1;
		goto print_entry;
	}

	/* skip empty entries */
	if (!stringId.u32) {
		++dhdp->cpudbg_ctrs.null_stringid;
		return NULL;
	}

	if ((corerev < 141) && (stringId.version != CPU_DBG_SID_VER)) {
		DHD_INFO(("wl%d: %s: Invalid stringId version (%x)\n", bus->dhd->unit,
			__FUNCTION__, stringId.u32));
		valid = FALSE;
		goto print_entry;
	}

#if defined(MLO_IPC)
	if (mlo_ipc_sys_gp && (corerev != 142) && (corerev != 143) &&
	    (corerev != 151) && (corerev != 152)) {
		uint32 mlo_unit = (uint32)mlo_ipc_sys_gp->pcie_ipc_mlo->sys.mlo_unit[dhdp->unit];
		if (mlo_unit != PCIE_IPC_MLO_UNIT_INV && stringId.link_id != mlo_unit) {
			DHD_INFO(("wl%d: %s: Invalid stringId link_id (%x)\n", bus->dhd->unit,
				__FUNCTION__, stringId.u32));
			valid = FALSE;
			goto print_entry;
		}
	}
#endif // defined(MLO_IPC)

	if (stringId.link_id > PCIE_IPC_AP_UNIT_MAX) {
		DHD_INFO(("wl%d: %s: Invalid stringId link_id (%x)\n", bus->dhd->unit,
			__FUNCTION__, stringId.u32));
		valid = FALSE;
		goto print_entry;
	}

	/* make sure only one bit is set in msglevel */
	if (!stringId.msglevel || ((stringId.msglevel & (stringId.msglevel - 1)) != 0)) {
		DHD_INFO(("wl%d: %s: Invalid stringId msglevel (%x)\n", bus->dhd->unit,
			__FUNCTION__, stringId.u32));
		valid = FALSE;
		goto print_entry;
	}

	if ((corerev == 142) || (corerev == 143) ||
	    (corerev == 151) || (corerev == 152)) {
		max_id = CPUC_ID_MAX_EX;
	} else {
		max_id = CPUC_ID_MAX;
	}
	if (stringId.cpu_id >= max_id) {
		DHD_INFO(("wl%d: %s: Invalid CPU DBG CPU Id: (%x)\n", bus->dhd->unit,
			__FUNCTION__, stringId.u32));
		valid = FALSE;
		goto print_entry;
	}

	switch (stringId.cpu_id) {
	case CPUC_ID_PHY:
	case CPUC_ID_HWEVT:
		++dhdp->cpudbg_ctrs.cpu0_entry_ct;
		break;
	case CPUC_ID_PHY2:
		++dhdp->cpudbg_ctrs.cpu4_entry_ct;
		break;
	case CPUC_ID_SMAC:
		if (dhdp->cpudbg_smac_strs_len == 0 || !dhdp->cpudbg_smac_strs_valid ||
			stringId.offset >= dhdp->cpudbg_smac_strs_len) {
			valid = FALSE;
			goto print_entry;
		}
		dbgstrs_bin = dhdp->cpudbg_smac_strs;
		++dhdp->cpudbg_ctrs.cpu1_entry_ct;
		break;
	case CPUC_ID_SMAC2:
		if (dhdp->cpudbg_smac2_strs_len == 0 || !dhdp->cpudbg_smac2_strs_valid ||
			stringId.offset >= dhdp->cpudbg_smac2_strs_len) {
			valid = FALSE;
			goto print_entry;
		}
		dbgstrs_bin = dhdp->cpudbg_smac2_strs;
		++dhdp->cpudbg_ctrs.cpu5_entry_ct;
		break;
	case CPUC_ID_MLO:
	case CPUC_ID_MLO2:
		if (dhdp->cpudbg_mlo_strs_len == 0 || !dhdp->cpudbg_mlo_strs_valid ||
			stringId.offset >= dhdp->cpudbg_mlo_strs_len) {
			valid = FALSE;
			goto print_entry;
		}
		dbgstrs_bin = dhdp->cpudbg_mlo_strs;
		++dhdp->cpudbg_ctrs.cpu2_entry_ct;
		break;
	case CPUC_ID_PSMR0:
		if (dhdp->cpudbg_psmr_labels_num != 0) {
			str_p = cpudbg_nearest_psmr_label(dhdp->cpudbg_psmr_labels,
				dhdp->cpudbg_psmr_labels_num,
				stringId.offset & ~(UCODE_FAULT_BIT | UTRACE_FLAG_BIT));
			if (str_p == NULL) {
				valid = FALSE;
				goto print_entry;
			}
		}
		++dhdp->cpudbg_ctrs.cpu3_entry_ct;
		break;
	case CPUC_ID_PSMR2:
		if (dhdp->cpudbg_psmr2_labels_num != 0) {
			str_p = cpudbg_nearest_psmr_label(dhdp->cpudbg_psmr2_labels,
				dhdp->cpudbg_psmr2_labels_num,
				stringId.offset & ~(UCODE_FAULT_BIT | UTRACE_FLAG_BIT));
			if (str_p == NULL) {
				valid = FALSE;
				goto print_entry;
			}
		}
		++dhdp->cpudbg_ctrs.cpu7_entry_ct;
		break;
	default:
		DHD_INFO(("wl%d: %s: Invalid stringId %x\n", bus->dhd->unit,
			__FUNCTION__, stringId.u32));
		valid = FALSE;
		goto print_entry;
	}

	/* dbgstrs.bin is a string vector: verify there is '\0' prior to the offset */
	if (dbgstrs_bin && !(stringId.offset == 4 || dbgstrs_bin[stringId.offset - 1] == '\0')) {
		DHD_INFO(("wl%d: %s: stringId 0x%x: Invalid %s dbgstrs input detected. Ensure "
			"dbgstrs binary is in sync with the fw\n", bus->dhd->unit, __FUNCTION__,
			stringId.u32, (stringId.cpu_id == CPUC_ID_SMAC) ? "SMAC" : "MLO"));
		valid = FALSE;
	}

print_entry:
	snprintf(pfx_buf, sizeof(pfx_buf), "MAC CONSOLE[wl%d]: ", bus->dhd->unit);
	if (valid) {
		if (dbgstrs_bin)
			str_p = &dbgstrs_bin[stringId.offset];
	} else {
		DHD_INFO(("wl%d: %s: Invalid entry: (%x)\n", bus->dhd->unit,
			__FUNCTION__, stringId.u32));
		++dhdp->cpudbg_ctrs.inval_stringid;
	}
	cpudbg_dbglog_decode(dhdp->cpudbg_printbuf, CPUDBG_BUFSZ, cpudbg_entry, str_p,
		"", pfx_buf, *hwevt_msglevel_p & HWEVT_MASK, valid);
	dhdp->cpudbg_printbuf[CPUDBG_BUFSZ - 1] = '\0';
	/* Force-print FAULT and ASSERT msgs to the kernel console */
	if (cpudbg_kconsole || (strstr(dhdp->cpudbg_printbuf, "FAULT:") ||
		strstr(dhdp->cpudbg_printbuf, "ASSERT "))) {
		printf("%s", dhdp->cpudbg_printbuf);
	}
	if (strlen(dhdp->cpudbg_printbuf) > 11) {
		cp = dhdp->cpudbg_printbuf + 11; /* strip "MAC CONSOLE" pfx from ret val */
	} else {
		cp = dhdp->cpudbg_printbuf;
	}

	return cp;
}

/*
 * Read MAC CPU Cluster debug module entries, decode and print
 *
 * Each xfer contains a variable number of entries. The metadata for each xfer is recoded in the
 * xfer's 16-byte DMA header. See
 * https://confluence.broadcom.net/display/BCAWLAN/CPU+Cluster+Debug+Logging+Feature
 */
int
dhd_prot_cpudbg_process_entries(dhd_pub_t *dhdp, int *entry_ct, uint32 **entry_p, bool d11dump,
	cpudbg_dropcts_t *dropcts)
{
	dhd_prot_t *prot = dhdp->prot;
	uint32 rdidx;
	uint32 wridx;
	uint32 xfer_size;
	uint16 wrap_idx, fifo_wrap_idx;
	uint32 max_subbuf_entry;
	uint32 corerev = dhd_macdbg_corerev(dhdp);

	*entry_ct = 0;
	bzero(dropcts, sizeof(cpudbg_dropcts_t));
	xfer_size = (1 << (dhdp->cpudbg_config & CM_CPU_DBG_CFG_SZ_MASK));
	wrap_idx = (CPUDBG_HOSTBUF_SZ / xfer_size) - 1;
	if (corerev > 140) {
		fifo_wrap_idx = (CM_CPU_DBG_BUF_SIZE_REV141 / xfer_size) - 1;
		max_subbuf_entry = xfer_size / CM_CPU_DBG_ENTRY_SIZE;
	} else {
		fifo_wrap_idx = (CM_CPU_DBG_BUF_SIZE / xfer_size) - 1;
		max_subbuf_entry = (xfer_size - CM_CPU_DBG_DMA_HDR_SIZE) / CM_CPU_DBG_ENTRY_SIZE;
	}

	rdidx = dhdp->cpudbg_rdidx;
	wridx = (volatile uint16)dhdp->cpudbg_wridx;
	if (rdidx != wridx) {
		uint8 seq_num, total_entries, total_dropped;
		uint16 word0, word1, word2;
		uint16 cpu0_entry_ct, cpu1_entry_ct, cpu2_entry_ct, cpu3_entry_ct;
		uint16 cpu0_drop_ct, cpu1_drop_ct, cpu2_drop_ct, cpu3_drop_ct;
		uint8 *RdBase;
		uint32 *EntryBase;

		++dhdp->cpudbg_rdidx;
		if (dhdp->cpudbg_rdidx > fifo_wrap_idx) {
			dhdp->cpudbg_fifowraparound = TRUE;
		}
		if (dhdp->cpudbg_rdidx > wrap_idx) {
			dhdp->cpudbg_rdidx = 0;
			dhdp->cpudbg_wraparound = TRUE;
		}
		RdBase = (uint8 *)prot->cpudbg_dma_buf.va + (rdidx * xfer_size);

		/* MAC Revid > 140 has no DMA header to parse */
		if (corerev > 140) {
			*entry_ct = xfer_size / CM_CPU_DBG_ENTRY_SIZE;
			*entry_p = (uint32 *) RdBase;
			return BCME_OK;
		}

		word0 = *((uint16*)&RdBase[0]);
		word1 = *((uint16*)&RdBase[2]);
		word2 = *((uint16*)&RdBase[4]);
		cpu0_entry_ct = word0 & 0x0fff;
		cpu1_entry_ct = ((word1 & 0x00ff) << 8)  |
			(((word0 & 0xf000) >> 12) & 0x0fff);
		cpu2_entry_ct = ((word2 & 0x000f) << 12) |
			(((word1 & 0xff00) >> 8)  & 0x0fff);
		cpu3_entry_ct = ((word2 & 0xfff0) >> 4) & 0x0fff;
		total_entries =
			cpu0_entry_ct + cpu1_entry_ct + cpu2_entry_ct + cpu3_entry_ct;
		word0 = *((uint16*)&RdBase[6]);
		word1 = *((uint16*)&RdBase[8]);
		word2 = *((uint16*)&RdBase[10]);
		cpu0_drop_ct = word0 & 0x0fff;
		cpu1_drop_ct = ((word1 & 0x00ff) << 8)  |
			(((word0 & 0xf000) >> 12) & 0x0fff);
		cpu2_drop_ct = ((word2 & 0x000f) << 12) |
			(((word1 & 0xff00) >> 8)  & 0x0fff);
		cpu3_drop_ct = ((word2 & 0xfff0) >> 4) & 0x0fff;
		total_dropped = cpu0_drop_ct + cpu1_drop_ct + cpu2_drop_ct + cpu3_drop_ct;
		seq_num = RdBase[CM_CPU_DBG_M2M_HDR_SEQNUM_IDX];
		if (!d11dump) {
			DHD_TRACE(("wl%d: %s: %x: RdIdx %u; new WrIdx -> %u\n", dhdp->unit,
				__FUNCTION__, seq_num, rdidx, wridx));
		}
		if (!d11dump && RdBase[CM_CPU_DBG_M2M_HDR_TAG_IDX] == 0xff) {
			DHD_TRACE(("wl%d: %s: header w/seq number %u was not updated\n",
				dhdp->unit, __FUNCTION__, seq_num));
			++dhdp->cpudbg_ctrs.hdr_no_update;
			return BCME_NOTFOUND;
		}
		dropcts->cpu0_drop_ct = cpu0_drop_ct;
		dropcts->cpu1_drop_ct = cpu1_drop_ct;
		dropcts->cpu2_drop_ct = cpu2_drop_ct;
		dropcts->cpu3_drop_ct = cpu3_drop_ct;
		/* check for sync required: need to sync up with the first entry? */
		if (dhdp->cpudbg_syncreq) {
			if (seq_num != 0) {
				DHD_INFO(("wl%d: %s: skipping seq_num %u\n", dhdp->unit,
					__FUNCTION__, seq_num));
				++dhdp->cpudbg_ctrs.skipped_seq;
				total_entries = 0;
			} else {
				DHD_ERROR(("wl%d: %s: sync'd @ %d\n", dhdp->unit, __FUNCTION__,
					seq_num));
				dhdp->cpudbg_syncreq = FALSE;
			}
		}
		if (!dhdp->cpudbg_syncreq) {
			uint16 next_seqnum;
			next_seqnum = (dhdp->cpudbg_seqnum + 1) & CPU_DBG_MAX_SEQNUM;
			if (next_seqnum != seq_num) {
				DHD_INFO(("wl%d: %s: gap between prev seqnum %u & curr seqnum %u\n",
					dhdp->unit, __FUNCTION__, next_seqnum, seq_num));
				++dhdp->cpudbg_ctrs.seq_gap;
			}
			dhdp->cpudbg_seqnum = seq_num;
		}
		if (total_entries > max_subbuf_entry) {
			DHD_ERROR(("wl%d: %s: total_entries (%d) > max_subbuf_entry (%d)\n",
				dhdp->unit, __FUNCTION__, total_entries, max_subbuf_entry));
			++dhdp->cpudbg_ctrs.inval_entryct;
			total_entries = 0;
		} else if (!dhdp->cpudbg_syncreq && total_dropped != 0) {
			DHD_INFO(("wl%d: %s: seq num %u cpu0_drop_ct %u cpu1_drop_ct %u "
				"cpu2_drop_ct %u cpu3_drop_ct %u\n", dhdp->unit, __FUNCTION__,
				seq_num, cpu0_drop_ct, cpu1_drop_ct, cpu2_drop_ct, cpu3_drop_ct));
		}
		dhdp->cpudbg_ctrs.cpu0_drop_ct += cpu0_drop_ct;
		dhdp->cpudbg_ctrs.cpu1_drop_ct += cpu1_drop_ct;
		dhdp->cpudbg_ctrs.cpu2_drop_ct += cpu2_drop_ct;
		dhdp->cpudbg_ctrs.cpu3_drop_ct += cpu3_drop_ct;
		dhdp->cpudbg_ctrs.total_drop_ct += total_dropped;
		EntryBase = (uint32 *)(RdBase + CM_CPU_DBG_DMA_HDR_SIZE);
		*entry_ct = total_entries;
		*entry_p = EntryBase;
		if (!d11dump) {
			/* mark the entry as having been consumed */
			RdBase[CM_CPU_DBG_M2M_HDR_TAG_IDX] = 0xff;
		}
	} else {
		return BCME_NOTFOUND;
	}

	return BCME_OK;
}

static bool
dhd_prot_cpudbg_load_hmedata_dbgstrs(dhd_pub_t *dhd, const char *name, uint32 size,
	dhd_dma_buf_t *dma_buf, daddr32_t daddr32, char **dbgstrs, uint32 *dbgstrssize)
{
	dhd_prot_t *prot = dhd->prot;
	char *cp;

	DHD_PRINT(("wl%d: %s: dongle %s size %u, daddr 0x%x\n", dhd->unit, __FUNCTION__, name,
		size, daddr32));
	if ((cp = MALLOC(prot->osh, size))) {
		if (daddr32 < SWP_PAGEABLE_START) {
			dhdpcie_bus_read_sysmem(dhd->bus, daddr32, cp, size);
		} else {
			ASSERT(dma_buf && (dma_buf->va != NULL));
			(void)memcpy_s(cp, size, dma_buf->va + (daddr32 - SWP_PAGEABLE_START),
				size);
		}
		*dbgstrs = cp;
		*dbgstrssize = size;
		return TRUE;
	} else {
		return FALSE;
	}
}

static int
dhd_prot_cpudbg_load_hmedata_labels(dhd_pub_t *dhd, const char *name, uint32 size,
	dhd_dma_buf_t *dma_buf, daddr32_t daddr32, char **label_strs_p, uint32 *label_strssize,
	psm_label_t **labels_p, uint *num_labels_p)
{
	char *label_strs;
	int ret = BCME_OK;
	dhd_prot_t *prot = dhd->prot;
	char *cp;

	DHD_PRINT(("wl%d: %s: dongle %s size: %u, daddr 0x%x\n", dhd->unit, __FUNCTION__, name,
		size, daddr32));
	if ((label_strs = MALLOC(prot->osh, size))) {
		uint num_labels = 0, i;
		uint labels_size = 0;
		psm_label_t *labels;

		*label_strs_p = label_strs;
		*label_strssize = size;

		if (daddr32 < SWP_PAGEABLE_START) {
			dhdpcie_bus_read_sysmem(dhd->bus, daddr32, label_strs, size);
		} else {
			ASSERT(dma_buf && (dma_buf->va != NULL));
			(void)memcpy_s(label_strs, size,
				dma_buf->va + (daddr32 - SWP_PAGEABLE_START), size);
		}
		/* count the labels */
		for (cp = label_strs; cp != label_strs + size; cp++)
			num_labels += (*cp == '\n');
		labels_size = sizeof(psm_label_t) * num_labels;
		labels = MALLOC(prot->osh, labels_size);
		if (labels) {
			*labels_p = labels;
			*num_labels_p = num_labels;
			cp = label_strs;
			for (i = 0; i < num_labels; ++i) {
				if (sscanf(cp, "%x", &labels[i].addr) != 1) {
					DHD_ERROR(("wl%d: %s: invalid psm labels format\n",
						dhd->unit, __FUNCTION__));
					ret = BCME_ERROR;
					break;
				}
				/* label name starts after 4-digit PSMr pc value */
				labels[i].label = cp + 5;
				while (*cp != '\n') {
					++cp; /* advance to line ending */
				}
				*cp = '\0';
				++cp;
			}
		} else {
			DHD_ERROR(("wl%d: %s: failed to allocate psm labels memory\n", dhd->unit,
				__FUNCTION__));
			ret = BCME_NOMEM;
		}

	} else {
		DHD_ERROR(("wl%d: %s: failed to allocate psm label_strs memory\n", dhd->unit,
			__FUNCTION__));
		ret = BCME_NOMEM;
	}

	return ret;
}

/*
 * Fetch embedded dbgstrs and psmr label images from dongle SysMem if their
 * info has been configured by the dongle in the host LOWMAC HME region.
 * Also cache device address of CPUDBG M2M DMA RdIdx register for efficient
 * ACK of CPUDBG entries consumed by the host.
 * Must be called prior to "wl up" since the image data is RECLAIMable
 */
int
dhd_prot_cpudbg_load_hmedata(dhd_pub_t *dhd)
{
	cpudbg_dbgstrs_info_t *cpudbg_hme_dbgstrs =
		(cpudbg_dbgstrs_info_t *)
		((uint8*)(dhd->cpudbg_hme) +
		 OFFSETOF(cpudbg_hme_t, dbgstrs_info));
	daddr32_t daddr32;
	uint32 size;
	dhd_dma_buf_t *dma_buf = NULL;
	uint32 *cpudbg_hme_rdidx_daddr32;
	int ret = BCME_OK;

	/* hybridfw_dma_buf is already handed off to the HME */
	dma_buf = dhd_prot_hme_get_dma_buf(dhd, PCIE_IPC_HME_USER_HMOSWP);

	if (dhd->cpudbg_wl_support && dhd->cpudbg_hme) {
		DHD_PRINT(("wl%d: %s\n", dhd->unit, __FUNCTION__));
		size = ltoh32(cpudbg_hme_dbgstrs->mlo_dbgstrs_size);
		daddr32 = ltoh32(cpudbg_hme_dbgstrs->mlo_dbgstrs_daddr32);
		/* BCMQT NOTE: time-consuming read can trigger kernel lock-up measures */
		if (size && dhd->cpudbg_mlo_strs_len == 0) {
			dhd->cpudbg_mlo_strs_valid = dhd_prot_cpudbg_load_hmedata_dbgstrs(
				dhd, "cpudbg_mlo_strs", size, dma_buf, daddr32,
				&dhd->cpudbg_mlo_strs, &dhd->cpudbg_mlo_strs_len);
		}
		size = ltoh32(cpudbg_hme_dbgstrs->smac_dbgstrs_size);
		daddr32 = ltoh32(cpudbg_hme_dbgstrs->smac_dbgstrs_daddr32);
		/* BCMQT NOTE: time-consuming read can trigger kernel lock-up measures */
		if (size && dhd->cpudbg_smac_strs_len == 0) {
			dhd->cpudbg_smac_strs_valid = dhd_prot_cpudbg_load_hmedata_dbgstrs(
				dhd, "cpudbg_smac_strs", size, dma_buf, daddr32,
				&dhd->cpudbg_smac_strs, &dhd->cpudbg_smac_strs_len);
		}
		size = ltoh32(cpudbg_hme_dbgstrs->smac2_dbgstrs_size);
		daddr32 = ltoh32(cpudbg_hme_dbgstrs->smac2_dbgstrs_daddr32);
		/* BCMQT NOTE: time-consuming read can trigger kernel lock-up measures */
		if (size && dhd->cpudbg_smac2_strs_len == 0) {
			dhd->cpudbg_smac2_strs_valid = dhd_prot_cpudbg_load_hmedata_dbgstrs(
				dhd, "cpudbg_smac2_strs", size, dma_buf, daddr32,
				&dhd->cpudbg_smac2_strs, &dhd->cpudbg_smac2_strs_len);
		}
		size = ltoh32(cpudbg_hme_dbgstrs->psmr_label_size);
		daddr32 = ltoh32(cpudbg_hme_dbgstrs->psmr_label_daddr32);
		/* BCMQT NOTE: time-consuming read can trigger kernel lock-up measures */
		if ((size >= MAX_PSM_LABEL_INPUT_LINE_LEN) && dhd->cpudbg_psmr_labels_num == 0) {
			ret = dhd_prot_cpudbg_load_hmedata_labels(dhd, "psmr_labels", size,
				dma_buf, daddr32, &dhd->cpudbg_label_strs,
				&dhd->cpudbg_label_strs_len, &dhd->cpudbg_psmr_labels,
				&dhd->cpudbg_psmr_labels_num);
		}
		size = ltoh32(cpudbg_hme_dbgstrs->psmr2_label_size);
		daddr32 = ltoh32(cpudbg_hme_dbgstrs->psmr2_label_daddr32);
		/* BCMQT NOTE: time-consuming read can trigger kernel lock-up measures */
		if (ret == BCME_OK && (size >= MAX_PSM_LABEL_INPUT_LINE_LEN) &&
			dhd->cpudbg_psmr2_labels_num == 0) {
			ret = dhd_prot_cpudbg_load_hmedata_labels(dhd, "psmr2_labels", size,
				dma_buf, daddr32, &dhd->cpudbg_label2_strs,
				&dhd->cpudbg_label2_strs_len, &dhd->cpudbg_psmr2_labels,
				&dhd->cpudbg_psmr2_labels_num);
		}
		/* cache CPU DBG M2M DMA RdIdx reg device addr to speed consumption of entries */
		cpudbg_hme_rdidx_daddr32 = (uint32 *)
			((uint8*)(dhd->cpudbg_hme) + OFFSETOF(cpudbg_hme_t, rdidx_daddr32));
		dhd->cpudbg_rdidx_daddr32 = ltoh32(*cpudbg_hme_rdidx_daddr32);
		ASSERT(dhd->cpudbg_rdidx_daddr32);
	}

	return ret;
}

int
dhd_proto_get_ringmem_info(dhd_pub_t *dhd, int ring_id, dhd_buf_info_t *ring_buf)
{
	if (ring_id == BCMPCIE_H2D_MSGRING_CONTROL_SUBMIT) {
		ring_buf->len = dhd->prot->h2dring_ctrl_subn.dma_buf.len;
		ring_buf->buf = dhd->prot->h2dring_ctrl_subn.dma_buf.va;
		strlcpy(ring_buf->name, "ctrlpost", sizeof(ring_buf->name));
	} else if (ring_id == BCMPCIE_D2H_MSGRING_CONTROL_COMPLETE) {
		ring_buf->len = dhd->prot->d2hring_ctrl_cpln.dma_buf.len;
		ring_buf->buf = dhd->prot->d2hring_ctrl_cpln.dma_buf.va;
		strlcpy(ring_buf->name, "ctrlcpl", sizeof(ring_buf->name));
	} else {
		return BCME_ERROR;
	}
	return BCME_OK;
}

static void
dhd_h2d_ctrl_submit_params_init(msgbuf_ring_params_t *params)
{
	params->name = "h2dctrl";
	params->ringid = BCMPCIE_H2D_MSGRING_CONTROL_SUBMIT;
	params->item_type = MSGBUF_WI_WI64;
	params->item_size = H2DRING_CTRL_SUB_ITEMSIZE;
	params->max_items = H2DRING_CTRL_SUB_MAX_ITEM;
	params->item_misc = DHD_MSGBUF_RING_ITEM_MISC;
	params->ring_dir = H2D;
	params->ring_type = COMMON;
}

static void
dhd_d2h_ctrl_completion_params_init(msgbuf_ring_params_t *params)
{
	params->name = "d2hctrl";
	params->ringid = BCMPCIE_D2H_MSGRING_CONTROL_COMPLETE;
	params->item_type = MSGBUF_WI_WI64;
	params->item_size = D2HRING_CTRL_CMPLT_ITEMSIZE;
	params->max_items = D2HRING_CTRL_CMPLT_MAX_ITEM;
	params->item_misc = DHD_MSGBUF_RING_ITEM_MISC;
	params->ring_dir = D2H;
	params->ring_type = COMMON;
}

#if defined(BCM_DHD_RUNNER) || defined(CONFIG_BCM_DHD_CROSSBOW)
/* Determine valid rxbufpost ring depth. The ring depth > 0 and 2^N.
 * Return default ring depth if it is invalid.
 */
static uint16
dhd_d2h_valid_rxpostring_depth(uint16 max_bufpostring)
{
	uint32 depth = (uint32) max_bufpostring;

	/* rxbufpost ring depth is power of 2 */
	if ((depth != 0) && (bcm_cntsetbits(depth) == 1)) {
		return (max_bufpostring);
	}
	return (H2DRING_RXPOST_MAX_ITEM_DHD);
}
#endif /* BCM_DHD_RUNNER || CONFIG_BCM_DHD_CROSSBOW */

static int
dhd_h2d_rxpost_params_init(dhd_pub_t *dhdp, msgbuf_ring_params_t *params, uint8 rxpost_format)
{
	uint16 type, misc, size; /* work item configuration */
	dhd_prot_t *prot = dhdp->prot;
#if defined(BCM_DHD_RUNNER) || defined(CONFIG_BCM_DHD_CROSSBOW)
	dhd_helper_status_t rnr_status;
	int rc;
	char *var;
	uint16 rxpostring_max, val;
#endif /* BCM_DHD_RUNNER || CONFIG_BCM_DHD_CROSSBOW */

	misc = 0; /* default, single item per message, shift of 0 */

	switch (rxpost_format)
	{
		case MSGBUF_WI_LEGACY:
			ASSERT(sizeof(host_rxbuf_post_t) == H2DRING_RXPOST_ITEMSIZE);
			type = MSGBUF_WI_WI64; size = sizeof(host_rxbuf_post_t);
			break;

		case MSGBUF_WI_COMPACT:
			if (prot->use_haddr64 == TRUE) {
				ASSERT(sizeof(hwa_rxpost_cwi64_t) == HWA_RXPOST_CWI64_BYTES);
				type = MSGBUF_WI_CWI64; size = sizeof(hwa_rxpost_cwi64_t);
			} else {
				ASSERT(sizeof(hwa_rxpost_cwi32_t) == HWA_RXPOST_CWI32_BYTES);
				type = MSGBUF_WI_CWI32; size = sizeof(hwa_rxpost_cwi32_t);
			}
			break;

		case MSGBUF_WI_AGGREGATE:
			misc = 2; /* shift-2 for multiplaction/division by HWA_AGGR_MAX */
			if (prot->use_haddr64 == TRUE) {
				ASSERT(sizeof(hwa_rxpost_acwi64_t) == HWA_RXPOST_ACWI64_BYTES);
				type = MSGBUF_WI_ACWI64; size = sizeof(hwa_rxpost_acwi64_t);
			} else {
				ASSERT(sizeof(hwa_rxpost_acwi32_t) == HWA_RXPOST_ACWI32_BYTES);
				type = MSGBUF_WI_ACWI32; size = sizeof(hwa_rxpost_acwi32_t);
			}
			break;

		default:
			DHD_ERROR(("%s: PCIe IPC PROTOCOL FAILURE: "
				"RxPost format %u invalid\n", __FUNCTION__, rxpost_format));
			ASSERT(0);
			return BCME_BADARG;
	}

	params->name = "h2drxp";
	params->ringid = BCMPCIE_H2D_MSGRING_RXPOST_SUBMIT;
	params->item_type = type;
	params->item_size = size;
	params->item_misc = misc;
	params->ring_dir = H2D;
	params->ring_type = COMMON;

#if defined(BCM_DHD_RUNNER) || defined(CONFIG_BCM_DHD_CROSSBOW)
	/* Check rx offload, use different RxPost_MAX if offload is not enbled */
	rc = dhd_runner_do_iovar(dhdp->runner_hlp, DHD_RNR_IOVAR_STATUS,
		FALSE, (char*)&rnr_status, sizeof(rnr_status));
	if ((rc == BCME_OK) && !(rnr_status.en_features.rxoffl)) {
		rxpostring_max = H2DRING_RXPOST_MAX_ITEM_DHD;
		var = getvar(NULL, "dhd_rxpostring_depth");
		if (var) {
			val = bcm_strtoul(var, NULL, 0);
			rxpostring_max = dhd_d2h_valid_rxpostring_depth(val);
		}
		params->max_items = rxpostring_max >> misc;
	} else
#endif /* BCM_DHD_RUNNER || CONFIG_BCM_DHD_CROSSBOW */
	params->max_items = H2DRING_RXPOST_MAX_ITEM >> misc;

	DHD_PCIE_IPC(("\t Protocol: H2D RxPost %u: "
		"format %u [type %u size %2u max %4u shift %u]\n",
		params->ringid, rxpost_format, type, size, params->max_items, misc));

	return BCME_OK;
}

static int
dhd_d2h_tx_completion_params_init(msgbuf_ring_params_t *params, uint8 txcpln_format)
{
	uint16 type, misc, max, size; /* work item configuration */

	misc = 0; /* default, single item per message, shift of 0 */

	switch (txcpln_format)
	{
		case MSGBUF_WI_LEGACY:
			ASSERT(sizeof(host_txbuf_cmpl_t) == D2HRING_TXCMPLT_ITEMSIZE);
			type = MSGBUF_WI_WI64; size = sizeof(host_txbuf_cmpl_t);
			break;

		case MSGBUF_WI_COMPACT:
			ASSERT(sizeof(hwa_txcple_cwi_t) == HWA_TXCPLE_CWI_BYTES);
			type = MSGBUF_WI_CWI; size = sizeof(hwa_txcple_cwi_t);
			break;

		case MSGBUF_WI_EXT:
			ASSERT(sizeof(hwa_txcple_ewi_t) == HWA_TXCPLE_EWI_BYTES);
			type = MSGBUF_WI_EWI; size = sizeof(hwa_txcple_ewi_t);
			break;

		case MSGBUF_WI_AGG_EXT:
			ASSERT(sizeof(hwa_txcple_aewi_t) == HWA_TXCPLE_AEWI_BYTES);
			type = MSGBUF_WI_AEWI; size = sizeof(hwa_txcple_aewi_t);
			break;

		case MSGBUF_WI_AGGREGATE:
			ASSERT(sizeof(hwa_txcple_acwi_t) == HWA_TXCPLE_ACWI_BYTES);
			type = MSGBUF_WI_ACWI; size = sizeof(hwa_txcple_acwi_t);
			misc = 2; /* shift-2 for multiplaction/division by HWA_AGGR_MAX */
			break;

		default:
			DHD_ERROR(("%s: PCIe IPC PROTOCOL FAILURE: "
				"D2H TxCpln format %u invalid\n", __FUNCTION__, txcpln_format));
			ASSERT(0);
			return BCME_BADARG;
	}

	max = D2HRING_TXCMPLT_MAX_ITEM;
	params->name = "d2htxcpl";
	params->ringid = BCMPCIE_D2H_MSGRING_TX_COMPLETE;
	params->item_type = type;
	params->item_size = size;
	params->max_items = max;
	params->item_misc = misc;
	params->ring_dir = D2H;
	params->ring_type = COMMON;

	DHD_PCIE_IPC(("\t Protocol: D2H TxCpln %u: "
		"format %u [type %u size %2u max %4u]\n",
		params->ringid, txcpln_format, type, size, max));

	return BCME_OK;
}

static int
dhd_d2h_rx_completion_params_init(dhd_pub_t *dhd, msgbuf_ring_params_t *params,
	uint8 rxcpln_format, uint16 ringid)
{
	uint16 type, misc, max, size; /* work item configuration */
	misc = 0; /* default, single item per message, shift of 0 */

	switch (rxcpln_format)
	{
		case MSGBUF_WI_LEGACY:
			ASSERT(sizeof(host_rxbuf_cmpl_t) == D2HRING_RXCMPLT_ITEMSIZE);
			type = MSGBUF_WI_WI64; size = sizeof(host_rxbuf_cmpl_t);
			break;

		case MSGBUF_WI_COMPACT:
			ASSERT(sizeof(hwa_rxcple_cwi_t) == HWA_RXCPLE_CWI_BYTES);
			type = MSGBUF_WI_CWI; size = sizeof(hwa_rxcple_cwi_t);
			break;

		case MSGBUF_WI_AGGREGATE:
			ASSERT(sizeof(hwa_rxcple_acwi_t) == HWA_RXCPLE_ACWI_BYTES);
			type = MSGBUF_WI_ACWI; size = sizeof(hwa_rxcple_acwi_t);
			misc = 2; /* shift-2 for multiplaction/division by HWA_AGGR_MAX */
			break;

		default:
			DHD_ERROR(("%s: PCIe IPC PROTOCOL FAILURE: "
				"RxCpln format %u invalid\n", __FUNCTION__, rxcpln_format));
			ASSERT(0);
			return BCME_BADARG;
	}

	if (dhd->bus->pcie_ipc.hcap2 & PCIE_IPC_HCAP2_BA256_CFG) {
#if defined(BCM_DHD_RUNNER) || defined(CONFIG_BCM_DHD_CROSSBOW)
		dhd_helper_status_t rnr_status;
		int rc;
		/* Check rx offload, use different RxCpln_MAX if offload is not enbled */
		rc = dhd_runner_do_iovar(dhd->runner_hlp, DHD_RNR_IOVAR_STATUS,
			FALSE, (char*)&rnr_status, sizeof(rnr_status));
		if ((rc == BCME_OK) && !(rnr_status.en_features.rxoffl)) {
			max = D2HRING_RXCMPLT_BA256_MAX_ITEM_DHD;
		} else
#endif /* BCM_DHD_RUNNER || CONFIG_BCM_DHD_CROSSBOW */
		max = D2HRING_RXCMPLT_BA256_MAX_ITEM;
	} else {
		max = D2HRING_RXCMPLT_MAX_ITEM;
	}

	DHD_PCIE_IPC(("\t Protocol: H2D RxCpln %u: "
		"format %u [type %u size %2u max %4u offset %u]\n",
		ringid, rxcpln_format, type, size, max, misc));
	params->name = "d2hrxcpl";
	params->ringid = ringid;
	params->item_type = type;
	params->item_size = size;
	params->max_items = max;
	params->item_misc = misc;
	params->ring_dir = D2H;
	params->ring_type = COMMON;

	return BCME_OK;
}

static void
dhd_h2d_txpost_params_init(dhd_prot_t *prot, msgbuf_ring_params_t *params, uint16 ringid,
	char *ring_name)
{
	params->name = ring_name;
	params->ringid = ringid;
	params->item_type = prot->txpost_item_type;
	params->item_size = prot->txpost_item_size;
	params->max_items = prot->txpost_max_items;
	params->item_misc = prot->txpost_item_misc;
	params->ring_dir = H2D;
	params->ring_type = TXPOST_FLOWRING;
}

static void
dhd_ring_map_attach(dhd_pub_t *dhd)
{
	dhd_prot_t *prot = dhd->prot;

	prot->ringmap.ring_count = MAX_DHD_RINGS;
	prot->ringmap.d2h_offset_count =
		BCMPCIE_D2H_COMMON_MSGRINGS + MAX_DHD_DYNAMIC_RINGS;
	prot->ringmap.map = MALLOCZ(dhd->osh, sizeof(ring_map_t) * prot->ringmap.ring_count);
	prot->ringmap.d2h_offset2ring =
		MALLOCZ(dhd->osh, sizeof(uint16) * prot->ringmap.d2h_offset_count);
}

/* Initialize non-flowring dynamic rings allocation information. This is used for the
 * setup and allocation/initializion of the dynamic rings. Information such as starting
 * ring id's, dma offsets, and the total number of allocated D2H and H2D dynamic rings is
 * initialized. Called from dhd_prot_init()
 */
static void
dhd_prot_dynamic_rings_init(dhd_pub_t *dhd)
{
	uint32 max_h2d_rings, max_d2h_rings;
	uint32 max_h2d_dyn_rings, max_d2h_dyn_rings;
	dhd_prot_t *prot = dhd->prot;

	if (prot->dyn_rings_inited) {
		/* re-init case */
		return;
	}

	max_h2d_rings = dhd_bus_max_h2d_rings(dhd->bus);
	ASSERT(max_h2d_rings);

	max_d2h_rings = dhd_bus_max_d2h_rings(dhd->bus);
	ASSERT(max_d2h_rings);

	/* query max dynamic ring support */
	max_h2d_dyn_rings = dhd_bus_max_h2d_dynamic_rings(dhd->bus);
	max_d2h_dyn_rings = dhd_bus_max_d2h_dynamic_rings(dhd->bus);

	prot->h2d_dyn_rings.max_cnt = max_h2d_dyn_rings;
	prot->d2h_dyn_rings.max_cnt = max_d2h_dyn_rings;

	/* Ring ID organization:
	 * -------------------------------------|-----------------------
	 * 0					|
	 * 1					| Common Rings
	 * ...					|
	 * BCMPCIE_COMMON_MSGRINGS - 1		|
	 * -------------------------------------|-----------------------
	 * BCMPCIE_COMMON_MSGRINGS		|
	 * ...					| H2D Tx Post Flowrings
	 * BCMPCIE_COMMON_MSGRINGS +		|
	 *   pcie_ipc_rings->max_flowrings - 1	|
	 * -------------------------------------|-----------------------
	 * BCMPCIE_COMMON_MSGRINGS +		|
	 *   pcie_ipc_rings->max_flowrings	|
	 * ...					| H2D Dynamic Rings
	 * "  + dhd_bus_max_h2d_rings() - 1	|
	 * -------------------------------------|-----------------------
	 * " + dhd_bus_max_h2d_rings()		|
	 * ...					| D2H Dynamic Rings
	 * " + dhd_bus_max_h2d_rings +		|
	 *    dhd_bus_max_d2h_rings - 1		|
	 * -------------------------------------|-----------------------
	 */
	prot->h2d_dyn_rings.alloc_cnt = 0;
	prot->d2h_dyn_rings.alloc_cnt = 0;
	/* dynamic rings go at the end of the RD/WR DMA indices array */
	prot->h2d_dyn_rings.dma_offset = max_h2d_rings - max_h2d_dyn_rings;
	prot->d2h_dyn_rings.dma_offset = max_d2h_rings - max_d2h_dyn_rings;

	/* h2d_dyn_ringid, d2h_dyn_ringid -- starting ring id's for dynamic allocation */
	prot->h2d_dyn_rings.ringid =
		max_h2d_rings + max_d2h_rings - max_h2d_dyn_rings - max_d2h_dyn_rings;
	prot->d2h_dyn_rings.ringid = prot->h2d_dyn_rings.ringid + max_h2d_dyn_rings;

	DHD_PCIE_IPC(("\tProtocol: Dyn rings: H2D starting ringid %u (%u) D2H ringid %u (%u)\n",
		prot->h2d_dyn_rings.ringid, prot->h2d_dyn_rings.dma_offset,
		prot->d2h_dyn_rings.ringid, prot->d2h_dyn_rings.dma_offset));

	prot->dyn_rings_inited = TRUE;
}

/* dhd_dynamic_ring_alloc:allocates a ringid, dma offset, ..? for a dynamic ring.
 * Returns BCME_OK on success, error code otherwise.
 */
static int
dhd_dynamic_ring_alloc(dhd_pub_t *dhd, uint8 ring_dir, uint16 *ringid, uint16 *dma_offset)
{
	dhd_prot_t *prot = dhd->prot;
	dynamic_ring_info_t *dri;

	if (ring_dir == H2D) {
		dri = &prot->h2d_dyn_rings;
	} else {
		dri = &prot->d2h_dyn_rings;
	}

	if (dri->alloc_cnt >= dri->max_cnt) {
		DHD_ERROR(("wl%d: error: allocated %d of max %d dynamic rings\n",
			dhd->unit, dri->alloc_cnt, dri->max_cnt));
		return BCME_NORESOURCE;
	}

	*ringid		= dri->ringid++;
	*dma_offset	= dri->dma_offset++;

	dri->alloc_cnt++;

	return BCME_OK;
}

/* Handle a H2D dynamic ring creation message. For now only PCAP feature uses this,
 * however other dynamic ring users could be added.
 */
static void
dhd_prot_process_h2d_ring_create_complete(dhd_pub_t *dhd, void *buf)
{
	dhd_prot_t *prot = dhd->prot;
	h2d_ring_create_response_t *resp = (h2d_ring_create_response_t *)buf;

	BCM_REFERENCE(prot);

	DHD_INFO(("%s ring create response status = %d ring %d, id 0x%04x\n", __FUNCTION__,
		ltoh16(resp->cmplt.status),
		ltoh16(resp->cmplt.ring_id),
		ltoh32(resp->cmn_hdr.request_id)));

	/* PCAP support. Other dynamic ring types could be added */
	if (ltoh32(resp->cmn_hdr.request_id) != DHD_H2D_PCAP_REQ_PKTID) {
		DHD_ERROR(("H2D ring create cmplt: bad request ID 0x%x\n",
			ltoh32(resp->cmn_hdr.request_id)));
		return;
	}

	if (! DHD_PCAP_ACTIVE(dhd)) {
		DHD_ERROR(("Unexpected PCAP ring creation msg received\n"));
		ASSERT(0);
		return;
	}
#ifdef BCM_PCAP
	if (prot->h2d_pcap_subn &&
		prot->h2d_pcap_subn->create_req_id == ltoh32(resp->cmn_hdr.request_id) &&
		!prot->h2d_pcap_subn->create_pending) {
		DHD_ERROR(("error: H2D pcap ring create - not pending\n"));
	}

	if (ltoh16(resp->cmplt.status) != BCMPCIE_SUCCESS) {
		DHD_ERROR(("error: H2D pcap create failed with status %d\n",
			ltoh16(resp->cmplt.status)));
		return;
	}

	if (prot->h2d_pcap_subn &&
		prot->h2d_pcap_subn->create_req_id == ltoh32(resp->cmn_hdr.request_id)) {
		prot->h2d_pcap_subn->create_pending = FALSE;
		prot->h2d_pcap_subn->inited = TRUE;
		DHD_PRINT(("H2D PCAP buffer post after ring create\n"));
		/* Post buffers to the PCAP subn ring */
		dhd_msgbuf_pcap_post(dhd);
	}
#endif /* BCM_PCAP */
}

static void
dhd_prot_process_d2h_ring_create_complete(dhd_pub_t *dhd, void *buf)
{
	dhd_prot_t *prot = dhd->prot;
	uint32 request_id;

	d2h_ring_create_response_t *resp = (d2h_ring_create_response_t *)buf;
	request_id = ltoh32(resp->cmn_hdr.request_id);

	DHD_INFO(("%s ring create Response status = %d ring %d, id 0x%04x\n", __FUNCTION__,
		ltoh16(resp->cmplt.status),
		ltoh16(resp->cmplt.ring_id),
		request_id));

	switch (request_id) {
#ifdef BCM_PCAP
	case DHD_D2H_PCAP_REQ_PKTID:
		/* Handle PCAP D2H ring creation response */
		if (! DHD_PCAP_ACTIVE(dhd)) {
			DHD_ERROR(("Unexpected PCAP ring creation msg received\n"));
			ASSERT(0);
			return;
		}

		if (!prot->d2h_pcap_cpln->create_pending) {
			DHD_ERROR(("D2H PCAP create status for not pending cpl ring\n"));
			return;
		}

		if (ltoh16(resp->cmplt.status) != BCMPCIE_SUCCESS) {
			DHD_ERROR(("D2H PCAP create failed with status %d\n",
				ltoh16(resp->cmplt.status)));
			return;
		}

		prot->d2h_pcap_cpln->create_pending = FALSE;
		prot->d2h_pcap_cpln->inited = TRUE;
		break;
#endif /* BCM_PCAP */

#ifdef BCM_HMO_EVENT_RING
	case DHD_D2H_HMO_EVENT_REQ_PKTID:
		/* Handle HMO EVENT D2H ring creation response */
		if (! DHD_HMO_EVENT_EN(dhd)) {
			DHD_ERROR(("Unexpected HMO EVENT ring creation msg received\n"));
			ASSERT(0);
			return;
		}

		if (!prot->d2h_hmo_event_cpln->create_pending) {
			DHD_ERROR(("D2H HMO EVENT create status for not pending cpl ring\n"));
			return;
		}

		if (ltoh16(resp->cmplt.status) != BCMPCIE_SUCCESS) {
			DHD_ERROR(("D2H HMO EVENT create failed with status %d\n",
				ltoh16(resp->cmplt.status)));
			return;
		}

		prot->d2h_hmo_event_cpln->create_pending = FALSE;
		prot->d2h_hmo_event_cpln->inited = TRUE;
		break;
#endif /* BCM_HMO_EVENT_RING */

	default:
		/* Unknown request ID */
		DHD_ERROR(("D2H ring create cmplt: unknown request ID 0x%x\n", request_id));
		break;
	}
}

#if defined(BCM_PCAP) || defined(BCM_HMO_EVENT_RING)
/* Common function for dynamic D2H ring creation - used by PCAP and HMO EVENT */
static int
dhd_send_d2h_ringcreate(dhd_pub_t *dhd, msgbuf_ring_t *ring_to_create,
	uint16 ring_type, uint32 req_id)
{
	d2h_ring_create_req_t  *d2h_ring;
	uint16 alloced = 0;
	msgbuf_ring_t *ctrl_ring = &dhd->prot->h2dring_ctrl_subn;

	DHD_TRACE(("%s trying to send D2H ring create Req\n", __FUNCTION__));

	if (ring_to_create == NULL) {
		DHD_ERROR(("%s: FATAL: ring_to_create is NULL\n", __FUNCTION__));
		return BCME_ERROR;
	}

	/* Request for ring buffer space */
	d2h_ring = (d2h_ring_create_req_t *) dhd_prot_alloc_ring_space(dhd,
		ctrl_ring, 1, &alloced, FALSE);

	if (d2h_ring == NULL) {
		DHD_ERROR(("%s: FATAL: No space in control ring to send D2H ring create\n",
			__FUNCTION__));
		return BCME_NOMEM;
	}
	ring_to_create->create_req_id = req_id;
	ring_to_create->create_pending = TRUE;

	/* Common msg buf hdr */
	d2h_ring->msg.msg_type = MSG_TYPE_D2H_RING_CREATE;
	d2h_ring->msg.if_id = 0;
	d2h_ring->msg.flags = 0;
	d2h_ring->msg.request_id = htol32(ring_to_create->create_req_id);
	d2h_ring->ring_id = htol16(DHD_RING_OFFSET(dhd->prot, ring_to_create->id));
	DHD_PRINT(("%s dma-offset: %d ringid: %d\n", __FUNCTION__, d2h_ring->ring_id,
			ring_to_create->id));

	d2h_ring->ring_type = ring_type;
	d2h_ring->max_items = htol16(ring_to_create->max_items);
	d2h_ring->item_size = htol16(ring_to_create->item_size);
	d2h_ring->haddr64.low_addr = ring_to_create->base_addr.low_addr;
	d2h_ring->haddr64.high_addr = ring_to_create->base_addr.high_addr;

	d2h_ring->flags = 0;
	d2h_ring->msg.epoch =
		ctrl_ring->seqnum % H2D_EPOCH_MODULO;
	ctrl_ring->seqnum++;

	/* Update the flow_ring's WRITE index */
	dhd_prot_ring_write_complete(dhd, ctrl_ring, d2h_ring, 1);

	return BCME_OK;
}
#endif /* BCM_PCAP || BCM_HMO_EVENT_RING */

#ifdef BCM_PCAP
static int
dhd_send_h2d_ringcreate(dhd_pub_t *dhd, msgbuf_ring_t *ring_to_create, uint8 ring_type, uint32 id)
{
	h2d_ring_create_req_t  *h2d_ring;
	uint16 alloced = 0;
	msgbuf_ring_t *ctrl_ring = &dhd->prot->h2dring_ctrl_subn;

	DHD_TRACE(("%s trying to send H2D ring create Req\n", __FUNCTION__));

	if (ring_to_create == NULL) {
		DHD_ERROR(("%s: FATAL: ring_to_create is NULL\n", __FUNCTION__));
		return BCME_ERROR;
	}

	/* Request for ring buffer space */
	h2d_ring = (h2d_ring_create_req_t *)dhd_prot_alloc_ring_space(dhd, ctrl_ring, 1,
		&alloced, FALSE);

	if (h2d_ring == NULL) {
		DHD_ERROR(("%s: FATAL: No space in control ring to send H2D ring create\n",
			__FUNCTION__));
		return BCME_NOMEM;
	}
	ring_to_create->create_req_id = id;
	ring_to_create->create_pending = TRUE;

	/* Common msg buf hdr */
	h2d_ring->msg.msg_type = MSG_TYPE_H2D_RING_CREATE;
	h2d_ring->msg.if_id = 0;
	h2d_ring->msg.request_id = htol32(ring_to_create->create_req_id);
	h2d_ring->msg.flags = 0;
	h2d_ring->ring_id = htol16(DHD_RING_OFFSET(dhd->prot, ring_to_create->id));
	h2d_ring->ring_type = ring_type;
	h2d_ring->max_items = htol16(ring_to_create->max_items);
	h2d_ring->item_size = htol16(ring_to_create->item_size);
	h2d_ring->haddr64.low_addr = ring_to_create->base_addr.low_addr;
	h2d_ring->haddr64.high_addr = ring_to_create->base_addr.high_addr;

	h2d_ring->flags = 0;
	h2d_ring->msg.epoch =
		ctrl_ring->seqnum % H2D_EPOCH_MODULO;
	ctrl_ring->seqnum++;

	/* Update the flow_ring's WRITE index */
	dhd_prot_ring_write_complete(dhd, ctrl_ring, h2d_ring, 1);

	return BCME_OK;
}

static void
dhd_h2d_pcap_subn_params_init(msgbuf_ring_params_t *params)
{
	params->name = "h2dpcap";
	params->ringid = 0; /* ringid is ignored for dynamic ring */
	params->item_type = MSGBUF_WI_LEGACY;
	params->item_size = sizeof(pcap_post_awi64_t);
	params->max_items = H2DRING_PCAP_SUB_MAX_ITEM;
	params->item_misc = 3; /* 3-bit shift, since PCAP_AWI_AGGR == 8 */
	STATIC_ASSERT(PCAP_AWI_AGGR == 8);
	params->ring_dir = H2D;
	params->ring_type = DYNAMIC;
}

static void
dhd_d2h_pcap_cpln_params_init(msgbuf_ring_params_t *params)
{
	params->name = "d2hpcap";
	params->ringid = 0; /* ringid is ignored for dynamic ring */
	params->item_type = MSGBUF_WI_LEGACY;
	params->item_size = sizeof(pcap_cpl_awi64_t);
	params->max_items = D2HRING_PCAP_CPLN_MAX_ITEM;
	params->item_misc = 3; /* 3-bit shift, since PCAP_AWI_AGGR == 8 */
	STATIC_ASSERT(PCAP_AWI_AGGR == 8);
	params->ring_dir = D2H;
	params->ring_type = DYNAMIC;
}

static int
dhd_prot_create_pcap_rings(dhd_pub_t *dhd)
{
	dhd_prot_t *prot = dhd->prot;
	int err = BCME_OK;
	msgbuf_ring_params_t params;
	msgbuf_ring_t *ring;

	if (prot->d2h_pcap_cpln) {
		/* re-entry/re-init */
		prot->d2h_pcap_cpln->inited = FALSE;
	}

	if (prot->h2d_pcap_subn && prot->d2h_pcap_cpln) {
		return BCME_OK; /* dhd_prot_init re-entry after dhd_prot_reset */
	}
	/* Note: there is a dependency on dhdpcie_bus_init_pcie_ipc_rings() ring_mem
	 * init, reserving ring id for H2D PCAP Subn followed by D2H PCAP Cpln.
	 */
	if (prot->h2d_pcap_subn == NULL) {
		ring = prot->h2d_pcap_subn = MALLOCZ(prot->osh, sizeof(msgbuf_ring_t));

		if (prot->h2d_pcap_subn == NULL) {
			DHD_ERROR(("%s: out of memory\n", __FUNCTION__));
			err = BCME_NOMEM;
			goto create_pcap_err;
		}

		DHD_INFO(("%s: creating pcap submit ring\n", __FUNCTION__));

		dhd_h2d_pcap_subn_params_init(&params);

		err = dhd_prot_ring_alloc(dhd, prot->h2d_pcap_subn, &params);

		if (err != BCME_OK) {
			DHD_ERROR(("wl%d: %s: failure to allocate PCAP Submit ring\n",
				dhd->unit, __FUNCTION__));
			goto create_pcap_err;
		}

		DHD_INFO(("wl%d: %s: H2D PCAP ring id %u allocated\n",
			dhd->unit, __FUNCTION__, ring->id));

		if (IDMA_ACTIVE(dhd)) {
			ring->idma_index = dhd_idma_flowmgr_ringid_2_index(
				dhd, TRUE /* H2D */, DHD_RING_OFFSET(prot, ring->id));
			DHD_ERROR(("%s: Ring \"%s\" ringid %d flowid %d idma_index %d\n",
				__FUNCTION__, ring->name, ring->id,
				DHD_RING_OFFSET(prot, ring->id), ring->idma_index));
		}
	}

	if (prot->d2h_pcap_cpln == NULL) {
		ring = prot->d2h_pcap_cpln = MALLOCZ(prot->osh, sizeof(msgbuf_ring_t));

		if (prot->d2h_pcap_cpln == NULL) {
			DHD_ERROR(("%s: out of memory\n", __FUNCTION__));
			err = BCME_NOMEM;
			goto create_pcap_err;
		}

		DHD_INFO(("%s: creating pcap completion ring\n", __FUNCTION__));

		dhd_d2h_pcap_cpln_params_init(&params);

		err = dhd_prot_ring_alloc(dhd, prot->d2h_pcap_cpln, &params);

		if (err != BCME_OK) {
			DHD_ERROR(("wl%d: %s: failure to allocate PCAP Completion ring\n",
				dhd->unit, __FUNCTION__));
			goto create_pcap_err;
		}

		DHD_INFO(("wl%d: %s: D2H PCAP ring id %u allocated\n",
			dhd->unit, __FUNCTION__, ring->id));

		if (IDMA_ACTIVE(dhd)) {
			ring->idma_index = dhd_idma_flowmgr_ringid_2_index(
				dhd, FALSE /* D2H */, DHD_RING_OFFSET(prot, ring->id));
			DHD_ERROR(("%s: Ring \"%s\" ringid %d flowid %d idma_index %d\n",
				__FUNCTION__, ring->name, ring->id,
				DHD_RING_OFFSET(prot, ring->id), ring->idma_index));
		}
	}

	return err;

create_pcap_err:
	if (prot->h2d_pcap_subn) {
		MFREE(prot->osh, prot->h2d_pcap_subn, sizeof(msgbuf_ring_t));
		prot->h2d_pcap_subn = NULL;
	}
	if (prot->d2h_pcap_cpln) {
		MFREE(prot->osh, prot->d2h_pcap_cpln, sizeof(msgbuf_ring_t));
		prot->d2h_pcap_cpln = NULL;
	}
	return err;
}

int
dhd_prot_pcap_init(dhd_pub_t *dhd)
{
	int err;
	dhd_prot_t *prot = dhd->prot;

	if ((err = dhd_prot_create_pcap_rings(dhd)) != BCME_OK) {
		DHD_ERROR(("%s: error: pcap ring create fail\n", __FUNCTION__));
		return err;
	}

	if (prot->d2h_pcap_cpln->inited || prot->d2h_pcap_cpln->create_pending) {
		DHD_INFO(("%s: PCAP completion ring was created\n", __FUNCTION__));
		return BCME_OK;
	}

	DHD_PRINT(("Creating PCAP rings...\n"));
	prot->pcap_post.max = DHD_H2D_PCAP_MAX_BUF_POST;
	prot->pcap_post.count = 0;

	err = dhd_send_d2h_ringcreate(dhd, prot->d2h_pcap_cpln,
		BCMPCIE_D2H_RING_TYPE_PCAP_CPL, DHD_D2H_PCAP_REQ_PKTID);

	if (err != BCME_OK) {
		DHD_ERROR(("%s: error creating D2H PCAP ring\n", __FUNCTION__));
		return err;
	}

	prot->h2d_pcap_subn->seqnum = H2D_EPOCH_INIT_VAL;
	prot->d2h_pcap_cpln->seqnum = D2H_EPOCH_INIT_VAL;

	err = dhd_send_h2d_ringcreate(dhd, prot->h2d_pcap_subn,
		BCMPCIE_H2D_RING_TYPE_PCAP_SUBMIT, DHD_H2D_PCAP_REQ_PKTID);

	return err;
}

static void
dhd_prot_detach_pcap_rings(dhd_pub_t * dhd)
{
	dhd_prot_t *prot = dhd->prot;

	if (prot->h2d_pcap_subn) {
		dhd_prot_ring_free(dhd, prot->h2d_pcap_subn);
		MFREE(prot->osh, prot->h2d_pcap_subn, sizeof(msgbuf_ring_t));
		prot->h2d_pcap_subn = NULL;
	}
	if (prot->d2h_pcap_cpln) {
		dhd_prot_ring_free(dhd, prot->d2h_pcap_cpln);
		MFREE(prot->osh, prot->d2h_pcap_cpln, sizeof(msgbuf_ring_t));
		prot->d2h_pcap_cpln = NULL;
	}
}

static int
dhd_prot_pcap_post_alloc_space(dhd_pub_t *dhd, pcap_post_awi64_t **wi_start, uint16 *pkt_count,
	uint16 *avail_count)
{
	dhd_prot_t *prot = dhd->prot;
	msgbuf_ring_t *pcap_ring = prot->h2d_pcap_subn;
	unsigned long flags = 0;
	int req_items = DHD_H2D_PCAP_BUF_BURST >> pcap_ring->item_misc;

	DHD_GENERAL_LOCK(dhd, flags);

	if (prot->pcap_post.inprogress) {
		DHD_GENERAL_UNLOCK(dhd, flags);
		return BCME_BUSY;
	}

	/* Avoid re-entrancy: dhd_prot_alloc_ring_space is not re-entrant */
	prot->pcap_post.inprogress = TRUE;

	*wi_start = (pcap_post_awi64_t *)dhd_prot_alloc_ring_space(dhd, pcap_ring,
			req_items, avail_count, TRUE);

	if (*wi_start == NULL) {
		prot->pcap_post.inprogress = FALSE; /* End re-entrancy */
		DHD_GENERAL_UNLOCK(dhd, flags);

		DHD_INFO(("%s: No PCAP Post Ring space\n", __FUNCTION__));
		return BCME_NORESOURCE;
	}

	DHD_GENERAL_UNLOCK(dhd, flags);

	/* Number of pkts that can fit into avail_count number of items */
	/* misc is a bit-shift.  0 = 1 packet per WI. Currently, using 3 for 8x aggregation
	 * of posted buffers per WI.
	 */
	*pkt_count = *avail_count << pcap_ring->item_misc;

	/* audit number of work items available to store pkts */
	ASSERT((*avail_count > 0) && (*pkt_count <= DHD_H2D_PCAP_BUF_BURST));

	return BCME_OK;
}

static int
dhd_prot_pcap_post_prep_buffers(dhd_pub_t *dhd, dhd_rxp_pkt_t *pcap_pktpool, uint16 pkt_count)
{
	dhd_prot_t *prot = dhd->prot;
	unsigned long flags = 0;
	uint8 *pkt_buf_va; /* virtual address of data buffer, for posting */
	dhd_rxp_pkt_t *curpkt;
	uint32 pkt_tot_len;
	int i;
	uint32 pkt_buf_len;
	uint32 *rxstatus_len;

	BCM_REFERENCE(flags);

	/* Reserve extra headroom for router builds */
	pkt_tot_len = PCAP_PKT_BUFSZ;

	for (i = 0, curpkt = &pcap_pktpool[0]; i < pkt_count; i++, curpkt++) {
		curpkt->ptr = PKTGET(dhd->osh, pkt_tot_len, FALSE);

		if (curpkt->ptr == NULL) {
			DHD_ERROR(("%s: PKTGET failed\n", __FUNCTION__));
			prot->pcap_post.pktgetfail++;
			return BCME_NORESOURCE;
		}

		/* Configure data buffer to be 8-byte aligned */
		pkt_buf_va = PKTDATA(dhd->osh, curpkt->ptr);
		if (!ISALIGNED((uintptr)pkt_buf_va, 8)) {
			uint32 headroom_align = ROUNDUP((uintptr)pkt_buf_va, 8)
				- (uintptr)pkt_buf_va; // additional headroom for 8B align
			PKTPULL(dhd->osh, curpkt->ptr, headroom_align);
			pkt_buf_va = PKTDATA(dhd->osh, curpkt->ptr);
		}
		pkt_buf_len = PKTLEN(dhd->osh, curpkt->ptr);

#ifdef DHD_PCAP_DBG
		/* Poison memory if debugging */
		memset(pkt_buf_va, PCAP_POISON_VALUE, pkt_buf_len);
#endif /* DHD_PCAP_DBG */

		/* PHY RXS PKT Data initialization - needed for 6726 but harmless on other
		 * chips.
		 */
		rxstatus_len = (uint32 *)(pkt_buf_va + D11_RXHDR_PHYRXPKT_WAR_PHYRXS_OFFSET);
		*rxstatus_len = 0;

		/* Prepare the Rx packet's data buffer for DMA  */
		curpkt->buf_pa =
			DMA_MAP(dhd->osh, pkt_buf_va, pkt_buf_len, DMA_RX, curpkt->ptr, 0);

		if (PHYSADDRISZERO(curpkt->buf_pa)) {
			DHD_ERROR(("Invalid phyaddr 0\n"));
			ASSERT(0);
			curpkt->pktid = BCM_PKTID_INVALID; /* in case of failures */
			return BCME_ERROR;
		}

#ifdef DHD_PCIE_PKTID
		DHD_GENERAL_LOCK(dhd, flags);
#endif
		curpkt->pktid =
			DHD_NATIVE_TO_PKTID(dhd, prot->pktid_map_handle,
				curpkt->ptr, curpkt->buf_pa, pkt_buf_len,
				DMA_RX, PKTTYPE_PCAP_RX);
#ifdef DHD_PCIE_PKTID
		DHD_GENERAL_UNLOCK(dhd, flags);

		if (curpkt->pktid == BCM_PKTID_INVALID) {
			prot->pcap_post.pktidfail++;
			DHD_ERROR(("Rx PktId alloc failed\n")); /* resize pktid pool? */
			return BCME_ERROR;
		}
#endif /* DHD_PCIE_PKTID */

#if defined(BCM_PKTID_AUDIT_RING)
		DHD_PKTID_AUDIT(dhd, prot->pktid_map_handle,
				curpkt->pktid, BCM_PKTID_DUPLICATE_ALLOC);
#endif /* BCM_PKTID_AUDIT_RING */

	} /* for pkt_count < AUX_BUF_BURST */

	/* Allocated and prepared AUX_BUF_BURST number of packets */
	ASSERT(i == pkt_count);

	return BCME_OK;
}

static int
dhd_prot_pcap_post_buffers(dhd_pub_t *dhd, dhd_rxp_pkt_t *pcap_pktpool,
	pcap_post_awi64_t *wi_start, uint16 pkt_count, uint16 avail_count)
{
	dhd_prot_t *prot = dhd->prot;
	msgbuf_ring_t *pcap_ring = prot->h2d_pcap_subn;
	dhd_rxp_pkt_t *curpkt;
	int i, j;
	pcap_post_awi64_t *awi = wi_start;

	ASSERT(sizeof(pcap_post_awi64_t) == pcap_ring->item_size);

	for (i = 0, curpkt = &pcap_pktpool[0]; i < pkt_count; i += PCAP_AWI_AGGR, awi++)
	{
		awi->msg.msg_type = MSG_TYPE_PCAP_POST;
		awi->msg.epoch = pcap_ring->seqnum++ % H2D_EPOCH_MODULO;
		/* Aggregated work items - batch submit */
		for (j = 0; j < PCAP_AWI_AGGR; j++, curpkt++) {
			ASSERT(curpkt->ptr && (curpkt->pktid != BCM_PKTID_INVALID));
			awi->host_pktid[j] = htol32(curpkt->pktid);
			HADDR64_LO_SET_HTOL(awi->data_buf_haddr64[j],
				PHYSADDRLO(curpkt->buf_pa));
			HADDR64_HI_SET_HTOL(awi->data_buf_haddr64[j],
				PHYSADDRHI(curpkt->buf_pa));
		}
	}   /* for loop: i < pkt_count */

	ASSERT(i == pkt_count);

	dhd_prot_ring_write_complete(dhd, pcap_ring, wi_start, avail_count);

	prot->pcap_post.inprogress = FALSE;

	/* re-post rxbuffer when intermittent running out of BPM buffer  */
	prot->pcap_post.fail = FALSE;

	return BCME_OK;
}

static int
dhd_prot_pcap_post(dhd_pub_t *dhd)
{
	unsigned long flags = 0;
	dhd_prot_t *prot = dhd->prot;
	msgbuf_ring_t *pcap_ring = prot->h2d_pcap_subn;
	int i, err;
	dhd_rxp_pkt_t *curpkt;
	pcap_post_awi64_t *wi_start; /* start address for space allocated in RxPost ring */
	uint16 avail_count = 0, pkt_count = 0;

	/* DHD_H2D_PCAP_BUF_BURST = 32. pcap_pktpool is 640-Byte on stack */
	dhd_rxp_pkt_t pcap_pktpool[DHD_H2D_PCAP_BUF_BURST]; /* pkt pool, for posting */

	/* Stage 1. Speculatively allocate space in ring */
	err = dhd_prot_pcap_post_alloc_space(dhd, &wi_start, &pkt_count, &avail_count);

	if (err != BCME_OK) {
		return err;
	}

	/* Stage 2. Alloc and prepare DHD_H2D_PCAP_BUF_BURST number of pkts */
	err = dhd_prot_pcap_post_prep_buffers(dhd, pcap_pktpool, pkt_count);

	if (err != BCME_OK) {
		goto error_free_pktpool;
	}

	/* Stage 3. Bulk post prepared packets */
	/* Post the prepared pkts from the pktpool into the PCAP Subn Ring */
	err = dhd_prot_pcap_post_buffers(dhd, pcap_pktpool, wi_start,
		pkt_count, avail_count);

	if (err != BCME_OK) {
		ASSERT(0);
	}

	return pkt_count;

error_free_pktpool: /* Restore ring's WR index without needing to flush */
	if (pcap_ring->wr == 0) {
		pcap_ring->wr = pcap_ring->max_items - avail_count;
	} else {
		pcap_ring->wr -= avail_count;
	}

	/* Release all packets */
	for (i = 0, curpkt = &pcap_pktpool[0]; i < pkt_count; i++, curpkt++)
	{
		if (curpkt->ptr == NULL)
			break;

		if (curpkt->pktid != BCM_PKTID_INVALID) {
			void *curpkt_ptr;
			DHD_GENERAL_LOCK(dhd, flags);
			curpkt_ptr = dhd_prot_packet_get(dhd, curpkt->pktid,
					PKTTYPE_PCAP_RX, TRUE);
			DHD_GENERAL_UNLOCK(dhd, flags);
			ASSERT(curpkt_ptr == curpkt->ptr);
		} else {
			PKTFREE(dhd->osh, curpkt->ptr, FALSE);
			break;
		}
		PKTFREE(dhd->osh, curpkt->ptr, FALSE);

	}

	prot->pcap_post.inprogress = FALSE; /* End re-entrancy */

	/* re-post rxbuffer when intermittent running out of BPM buffer  */
	prot->pcap_post.fail = TRUE;

	return -1;
} /* dhd_prot_pcap_post */

static void
dhd_msgbuf_pcap_post(dhd_pub_t *dhd)
{
	dhd_prot_t *prot = dhd->prot;
	int16 budget;
	int posted_count;

	/* Refresh the rxpost submission common ring's rd index */
	dhd_msgbuf_rxbuf_post_refresh(dhd, dhd->prot->h2d_pcap_subn);

	budget = prot->pcap_post.max - prot->pcap_post.count;
	ASSERT(budget >= 0);

	while (budget >= DHD_H2D_PCAP_BUF_BURST) {
		/* Post bursts of DHD_H2D_PCAP_BUF_BURST number of buffers at a time */
		posted_count = dhd_prot_pcap_post(dhd);
		/*
		 *DHD_PKT_PCAP(("dhd%d: %s posted %d (max %d count %d)\n",
		 *	dhd->unit, __FUNCTION__, posted_count, prot->pcap_post.max,
		 *	prot->pcap_post.count));
		 */
		if (posted_count > 0) {
			prot->pcap_post.count += (uint16)posted_count;
			budget = prot->pcap_post.max - prot->pcap_post.count;
		} else {
			break;
		}
	}
}
#endif /* BCM_PCAP */

#ifdef BCM_HMO_EVENT_RING
static void
dhd_d2h_hmo_event_cpln_params_init(msgbuf_ring_params_t *params)
{
	params->name = "d2hhmoevt";
	params->ringid = 0; /* ringid is ignored for dynamic ring */
	params->item_type = MSGBUF_WI_LEGACY;
	params->item_size = HMO_EVENT_RING_SIZE;  /* 512 bytes per item */
	params->max_items = HMO_EVENT_RING_DEPTH; /* Ring depth (num items) */
	params->item_misc = 0; /* No aggregation, direct memory access */
	params->ring_dir = D2H;
	params->ring_type = DYNAMIC; /* HMO EVENT is now a dynamic ring like PCAP */
}

static int
dhd_prot_create_hmo_event_rings(dhd_pub_t *dhd)
{
	dhd_prot_t *prot = dhd->prot;
	int err = BCME_OK;
	msgbuf_ring_params_t params;
	msgbuf_ring_t *ring;

	if (prot->d2h_hmo_event_cpln) {
		/* re-entry/re-init */
		prot->d2h_hmo_event_cpln->inited = FALSE;
		return BCME_OK; /* dhd_prot_init re-entry after dhd_prot_reset */
	}

	ring = prot->d2h_hmo_event_cpln = MALLOCZ(prot->osh, sizeof(msgbuf_ring_t));

	if (prot->d2h_hmo_event_cpln == NULL) {
		DHD_ERROR(("%s: out of memory for HMO event ring\n", __FUNCTION__));
		return BCME_NOMEM;
	}

	DHD_INFO(("%s: creating HMO event completion ring\n", __FUNCTION__));

	dhd_d2h_hmo_event_cpln_params_init(&params);

	/* Assign HME buffer before ring allocation - dhd_prot_ring_alloc() will skip allocation */
	{
		dhd_dma_buf_t *hme_buf = dhd_prot_hme_get_dma_buf(dhd, PCIE_IPC_HME_USER_HMOEVT);
		if (hme_buf == NULL || hme_buf->va == NULL) {
			DHD_ERROR(("%s: HME buffer not available for HMO EVENT\n", __FUNCTION__));
			MFREE(prot->osh, prot->d2h_hmo_event_cpln, sizeof(msgbuf_ring_t));
			prot->d2h_hmo_event_cpln = NULL;
			return BCME_NOMEM;
		}
		ring->dma_buf.va = hme_buf->va;
		ring->dma_buf.len = hme_buf->len;
		ring->dma_buf.pa = hme_buf->pa;
		ring->dma_buf.dmah = hme_buf->dmah;
		ring->dma_buf.secdma = hme_buf->secdma;

		/* This dhd_dma_buf is not allocated by dhd_dma_buf_alloc()
		 * and, dhd_dma_buf::_alloced = 0, dhd_dma_buf::_mem = (uintptr)NULL
		 */
		(void)dhd_dma_buf_audit(dhd, &ring->dma_buf, ring->name);
	}

	err = dhd_prot_ring_alloc(dhd, prot->d2h_hmo_event_cpln, &params);

	if (err != BCME_OK) {
		DHD_ERROR(("wl%d: %s: failure to allocate HMO EVENT Completion ring\n",
			dhd->unit, __FUNCTION__));
		MFREE(prot->osh, prot->d2h_hmo_event_cpln, sizeof(msgbuf_ring_t));
		prot->d2h_hmo_event_cpln = NULL;
		return err;
	}

	DHD_INFO(("wl%d: %s: D2H HMO EVENT ring id %u allocated\n",
		dhd->unit, __FUNCTION__, ring->id));

	if (IDMA_ACTIVE(dhd)) {
		ring->idma_index = dhd_idma_flowmgr_ringid_2_index(
			dhd, FALSE /* D2H */, DHD_RING_OFFSET(prot, ring->id));
		DHD_ERROR(("%s: Ring \"%s\" ringid %d flowid %d idma_index %d\n",
			__FUNCTION__, ring->name, ring->id,
			DHD_RING_OFFSET(prot, ring->id), ring->idma_index));
	}

	return BCME_OK;
}

static int
dhd_prot_hmo_event_init(dhd_pub_t *dhd)
{
	int err;
	dhd_prot_t *prot = dhd->prot;

	if ((err = dhd_prot_create_hmo_event_rings(dhd)) != BCME_OK) {
		DHD_ERROR(("%s: error: HMO event ring create fail\n", __FUNCTION__));
		return err;
	}

	if (prot->d2h_hmo_event_cpln->inited || prot->d2h_hmo_event_cpln->create_pending) {
		DHD_INFO(("%s: HMO EVENT completion ring was created\n", __FUNCTION__));
		return BCME_OK;
	}

	DHD_PRINT(("Creating HMO EVENT ring...\n"));

	err = dhd_send_d2h_ringcreate(dhd, prot->d2h_hmo_event_cpln,
		BCMPCIE_D2H_RING_TYPE_HMO_EVENT_CPL, DHD_D2H_HMO_EVENT_REQ_PKTID);

	if (err != BCME_OK) {
		DHD_ERROR(("%s: error creating D2H HMO EVENT ring\n", __FUNCTION__));
		return err;
	}

	prot->d2h_hmo_event_cpln->seqnum = D2H_EPOCH_INIT_VAL;

	return err;
}

/**
 * dhd_prot_d2h_hmo_event_ring_init - Initialize D2H HMO EVENT Completion Ring
 * This must be called AFTER dhd_prot_hme_init() because it requires HME buffer allocation.
 * Now uses dynamic ring creation following PCAP pattern.
 */
int
dhd_prot_d2h_hmo_event_ring_init(dhd_pub_t *dhdp)
{
	int ret;

	/* Check if HMO EVENT RING feature is enabled */
	if (!DHD_HMO_EVENT_EN(dhdp)) {
		DHD_INFO(("%s: HMO EVENT RING not enabled, skipping initialization\n",
			__FUNCTION__));
		return BCME_OK;
	}

	/* Call dynamic ring creation - this allocates the ring structure and assigns HME buffer */
	ret = dhd_prot_hmo_event_init(dhdp);
	if (ret != BCME_OK) {
		DHD_ERROR(("%s: HMO EVENT ring init failed: %d\n", __FUNCTION__, ret));
		return ret;
	}

	DHD_PCIE_IPC(("\t Protocol: D2H HMO EVENT Cpln Ring initialized (dynamic)\n"));

	return BCME_OK;
} /* dhd_prot_d2h_hmo_event_ring_init */

static void
dhd_prot_detach_hmo_event_rings(dhd_pub_t * dhd)
{
	dhd_prot_t *prot = dhd->prot;

	if (prot->d2h_hmo_event_cpln) {
		msgbuf_ring_t *ring = prot->d2h_hmo_event_cpln;

		ring->inited = FALSE;

		/* HMO EVENT ring uses HME buffer (not allocated by dhd_dma_buf_alloc)
		 * The dma_buf has va, pa, len, dmah set, but _mem and _alloced are 0/NULL.
		 * Do NOT call dhd_dma_buf_free() as it would incorrectly try to free
		 * the HME buffer. Just audit and clear the dma_buf structure.
		 */
		if (ring->dma_buf.va != NULL) {
			(void)dhd_dma_buf_audit(dhd, &ring->dma_buf, ring->name);
			bzero(&ring->dma_buf, sizeof(dhd_dma_buf_t));
		}

		MFREE(prot->osh, prot->d2h_hmo_event_cpln, sizeof(msgbuf_ring_t));
		prot->d2h_hmo_event_cpln = NULL;
	}
}

/**
 * Get the address of the next single message from the ring.
 * Similar to dhd_prot_get_read_addr() but only processes ONE item at a time
 * instead of returning ALL available items.
 *
 * This function:
 * 1. Updates the write pointer from dongle
 * 2. Checks if at least one item is available
 * 3. Returns the address of the message at current read index
 * 4. Advances the read index by ONE item (with wraparound)
 *
 * Returns: Pointer to the message, or NULL if ring is empty
 */
static INLINE uint8 *
dhd_prot_get_read_addr_single(dhd_pub_t *dhd, msgbuf_ring_t *ring)
{
	uint16 wr;
	uint16 rd;
	uint16 depth;
	uint16 items;
	void *read_addr = NULL;

	/* Update write pointer from dongle */
	if (DMA_INDX_ENAB(dhd->dma_d2h_ring_upd_support)) {
		wr = dhd_prot_dma_indx_get(dhd, D2H_DMA_INDX_WR_UPD, ring->id);
	} else {
		dhd_bus_cmn_readshared(dhd->bus, &wr, RING_WR_UPD, ring->id);
	}

	rd = ring->rd;
	depth = ring->max_items;

	/* Dongle-supplied WR index crosses trust boundary; validate into a
	 * local before committing to ring->wr, so a bad value doesn't
	 * persist in shared ring state for the next call even though this
	 * call itself already safely returns NULL.
	 */
	if (wr >= depth) {
		DHD_ERROR(("%s: PCIe IPC PROTOCOL FAILURE: "
			"ring %u bad WR %u >= depth %u (RD %u)\n",
			__FUNCTION__, ring->id, wr, depth, rd));
		return NULL;
	}
	ring->wr = wr;

	/* Check for available space, in number of ring items */
	items = READ_AVAIL_SPACE(wr, rd, depth);
	if (items == 0) {
		return NULL;
	}

	ASSERT(items < ring->max_items);

	/* If space is available, calculate address to be read */
	read_addr = (uint8 *)ring->dma_buf.va + (rd * ring->item_size);

	/* Update read pointer - advance by ONE item only */
	if ((ring->rd + 1) >= ring->max_items) {
		ring->rd = 0;
	} else {
		ring->rd += 1;
	}

	ASSERT(ring->rd < ring->max_items);

#if defined(BCM_DHD_RUNNER) && defined(CMWIFI_33940)
	if ((PHYSADDRLO(ring->dma_buf.pa) & GFAP_DMA_MASK) != GFAP_DMA_BASE) {
#endif /* BCM_DHD_RUNNER && CMWIFI_33940 */
		OSL_CACHE_INV(dhd->osh, read_addr, ring->item_size);
#if defined(BCM_DHD_RUNNER) && defined(CMWIFI_33940)
	}
#endif /* BCM_DHD_RUNNER && CMWIFI_33940 */

	return read_addr;
} /* dhd_prot_get_read_addr_single */

/**
 * Process HMO Event completion ring
 * The ring uses D2H WR/RD index mechanism
 * But actual event data is transferred via BME to the ring buffer
 *
 * This function fetches the message from the ring (which may span multiple buffers),
 * processes it, and updates the ring read index accordingly.
 *
 * Returns: Number of ring buffers consumed, or 0 on error
 */
static uint16
dhd_prot_d2h_hmo_event_ring_process(dhd_pub_t *dhd, msgbuf_ring_t *ring)
{
	hmoevent_msg_hdr_t *hdr;
	bcm_event_t *evtmsg;
	uint16 buflen;
	uint16 remain_len;
	uint16 len;
	uint16 ring_item_size;
	uint16 num_buffers;
	uint16 buffers_consumed;
	uint16 items;
	int ifidx;
	void *pkt;
	uint8 *cur_buf;
	uint8 *msg_addr;

	ring_item_size = ring->item_size;
	buffers_consumed = 0;

	/* Get the first buffer of the message (advances read index by 1) */
	msg_addr = dhd_prot_get_read_addr_single(dhd, ring);
	if (msg_addr == NULL) {
		return 0;
	}
	buffers_consumed = 1; /* First buffer consumed */

	OSL_CACHE_INV(dhd->osh, msg_addr, ring_item_size);

	hdr = (hmoevent_msg_hdr_t *)msg_addr;

	/* Process based on message type */
	if (hdr->msg_type == MSG_TYPE_WL_EVENT) {
		/* Handle WL event */
		evtmsg = (bcm_event_t *)&hdr[1];
		buflen = hton16(evtmsg->bcm_hdr.length) + sizeof(struct ether_header) + 4;
		ifidx = dhd_ifname2idx(dhd->info, evtmsg->event.ifname);
		DHD_INFO(("%s: WL_EVENT ifidx %d len %d\n", __FUNCTION__, ifidx, buflen));
	} else if (hdr->msg_type == MSG_TYPE_RX_PYLD) {
		/* Validate magic for RX_PYLD */
		if (ltoh32(hdr->magic) != HMOEVENT_MAGIC) {
			DHD_ERROR(("%s: bad msg_header magic (%x) msg_type %d\n",
				__FUNCTION__, ltoh32(hdr->magic), hdr->msg_type));
			return 1; /* Skip this buffer */
		}
		/* Validate xfer_len lower bound to prevent uint16 underflow */
		if (ltoh16(hdr->xfer_len) < sizeof(hmoevent_msg_hdr_t)) {
			DHD_ERROR(("%s: bad xfer_len %d < hdr %d\n", __FUNCTION__,
				ltoh16(hdr->xfer_len), (int)sizeof(hmoevent_msg_hdr_t)));
			return 1; /* Skip this buffer */
		}
		/* Handle RX payload */
		buflen = ltoh16(hdr->xfer_len) - sizeof(hmoevent_msg_hdr_t);
		ifidx = hdr->if_id;
		DHD_INFO(("%s: RX_PYLD ifidx %d len %d\n", __FUNCTION__, ifidx, buflen));
	} else {
		DHD_ERROR(("%s: unsupported msg_type %d\n", __FUNCTION__, hdr->msg_type));
		return 1; /* Skip this buffer */
	}

	/* Calculate number of ring buffers required for this event */
	num_buffers = (buflen + sizeof(hmoevent_msg_hdr_t) + ring_item_size - 1) /
		ring_item_size;

	/* Validate sufficient buffers are available in the ring
	 * Note: First buffer already consumed, so check for (num_buffers - 1) remaining
	 */
	items = NTXPACTIVE(ring->rd, ring->wr, ring->max_items);
	if (items < (num_buffers - 1)) {
		DHD_ERROR(("%s: insufficient ring buffers: need %d more, available %d\n",
			__FUNCTION__, num_buffers - 1, items));
		/* Adjust num_buffers to reflect total consumed (1 already + items available) */
		num_buffers = buffers_consumed + items;
		goto error_skip_buffers;
	}

	/* Allocate packet for the data */
	pkt = PKTGET(dhd->osh, buflen, FALSE);
	if (!pkt) {
		DHD_ERROR(("%s: PKTGET fail for len %d\n", __FUNCTION__, buflen));
		goto error_skip_buffers;
	}

	remain_len = buflen;
	cur_buf = PKTDATA(dhd->osh, pkt);

	/* Copy first buffer with hmoevent_msg_hdr_t */
	len = MIN(remain_len, ring_item_size - sizeof(hmoevent_msg_hdr_t));
	if (memcpy_s(cur_buf, len, (uint8 *)&hdr[1], len) != BCME_OK) {
		DHD_ERROR(("%s: memcpy_s failed for first buffer\n", __FUNCTION__));
		goto error_cleanup_pkt;
	}
	cur_buf += len;
	remain_len -= len;

	/* Fetch and copy following buffers if event spans multiple ring entries */
	while (remain_len > 0) {
		/* Get next buffer from ring (advances read index by 1) */
		msg_addr = dhd_prot_get_read_addr_single(dhd, ring);
		if (msg_addr == NULL) {
			/* This should NEVER happen after proactive buffer check */
			DHD_ERROR(("%s: ASSERT - ring empty mid-message, remain_len %d\n",
				__FUNCTION__, remain_len));
			DHD_ERROR(("%s: Buffer availability validated upfront - BUG!\n",
				__FUNCTION__));
			ASSERT(0);
			/* Ring is corrupted - don't try to skip remaining buffers */
			PKTFREE(dhd->osh, pkt, FALSE);
			return num_buffers;
		}
		buffers_consumed++; /* Track each buffer consumed */

		OSL_CACHE_INV(dhd->osh, msg_addr, ring_item_size);

		/* Copy data from this buffer */
		len = MIN(remain_len, ring_item_size);
		if (memcpy_s(cur_buf, len, msg_addr, len) != BCME_OK) {
			DHD_ERROR(("%s: memcpy_s failed for subsequent buffer\n", __FUNCTION__));
			goto error_cleanup_pkt;
		}
		cur_buf += len;
		remain_len -= len;
	}

	PKTSETLEN(dhd->osh, pkt, buflen);

	/* Send packet to bus RX frame handler */
	dhd_bus_rx_frame(dhd->bus, pkt, ifidx, 1);

	return num_buffers;

error_cleanup_pkt:
	/* Free allocated packet before skipping buffers */
	PKTFREE(dhd->osh, pkt, FALSE);

error_skip_buffers:
	/* Skip the remaining unconsumed buffers to keep ring in sync */
	if (buffers_consumed < num_buffers) {
		uint16 buffers_to_skip = num_buffers - buffers_consumed;
		ring->rd = (ring->rd + buffers_to_skip) % ring->max_items;
		DHD_ERROR(("%s: Skipped %d remaining buffers (consumed %d of %d)\n",
			__FUNCTION__, buffers_to_skip, buffers_consumed, num_buffers));
	}
	return num_buffers;
}

int BCMFASTPATH
dhd_prot_process_hmo_event_completion(dhd_pub_t *dhd)
{
	dhd_prot_t *prot = dhd->prot;
	msgbuf_ring_t *ring = prot->d2h_hmo_event_cpln;
	bool more = TRUE;
	uint n = 0;
	uint bound = DHD_HMO_EVENT_BUDGET(dhd);
	uint16 num_buffers;

	if (!ring || !ring->inited) {
		return 0;
	}

	/* Process messages from the ring */
	while ((n < bound) && !dhd_is_device_removed(dhd)) {
		/* Process one HMO event message from the ring
		 * This function fetches the message (which may span multiple buffers),
		 * processes it, and updates the ring read index
		 */
		num_buffers = dhd_prot_d2h_hmo_event_ring_process(dhd, ring);
		if (num_buffers == 0) {
			/* Ring is empty or error occurred */
			more = FALSE;
			break;
		}

		/* Account for buffers consumed */
		n += num_buffers;
	}

	/* Update read index back to hardware/dongle after processing messages */
	if (n > 0) {
		dhd_prot_upd_read_idx(dhd, ring);
	}

	return more;
}
#endif /* BCM_HMO_EVENT_RING */

bool
dhd_is_tx_fring(dhd_pub_t *dhd, uint16 ringid)
{
	dhd_prot_t *prot = dhd->prot;
	return DHD_IS_FLOWRING(prot, ringid);
}

bool
dhd_is_non_tx_fring(dhd_pub_t *dhd, uint16 ringid)
{
	dhd_prot_t *prot = dhd->prot;
	return (DHD_IS_DYNAMIC(prot, ringid) || DHD_IS_COMMON(prot, ringid));
}

bool
dhd_is_dyn_fring(dhd_pub_t *dhd, uint16 ringid)
{
	dhd_prot_t *prot = dhd->prot;
	return DHD_IS_DYNAMIC(prot, ringid);
}

int
dhd_max_tx_frings(dhd_pub_t *dhd, int max_h2d_rings)
{
	return ((max_h2d_rings) - BCMPCIE_H2D_COMMON_MSGRINGS -
			dhd_bus_max_h2d_dynamic_rings((dhd)->bus));
}

#if defined(BCM_PCAP)
static int
dhd_prot_pcap_txpkt_fixup(uint8 pcap_type)
{
	switch (pcap_type) {
	case PCAP_TXCPL_MPDU:
		/* llc/snap is 6 bytes offset */
		return ETHER_ADDR_LEN;
	case PCAP_TXCPL_AMSDU_FIRST:
	case PCAP_TXCPL_AMSDU_INTRM:
	case PCAP_TXCPL_AMSDU_LAST:
		/* msdu subframe hdr begins 8 bytes prior */
		return - (ETHER_ADDR_LEN + ETHER_TYPE_LEN);
	default:
		break;
	}
	return 0;
}

/* handles single MPDU or first MSDU of A-MSDU */
static int
dhd_prot_pcap_txcpl_process_txhdr(dhd_pub_t *dhd, pcap_tx_hdr_ext_t *txhdr)
{
	dhd_linux_pcap_t *pcap = &dhd->pcap;
	int k;

	if (pcap->tx_msdu_pending != 0) {
		/* dropped intrm/last msdu */
		DHD_PKT_PCAP(("dhd%d: %s: tx_msdu_pending=%d (should be 0)\n",
			dhd->unit, __FUNCTION__, pcap->tx_msdu_pending));
		pcap->tx_msdu_pending = 0;
	}

	if (txhdr->txhdr.pkt_cnt > PCAP_MAX_TX_MSDU) {
		goto error;
	} else if (txhdr->txhdr.pkt_cnt == 0) {
		goto error;
	}

	pcap->tx_msdu_pending = txhdr->txhdr.pkt_cnt;
	pcap->tx_msdu_idx = 0;

	pcap->tx_amsdu_size = 0;
	for (k = 0; k < txhdr->txhdr.pkt_cnt; k++) {
		if (txhdr->txhdr.pkt_size[k] > PCAP_PKT_BUFSZ) {
			ASSERT(txhdr->txhdr.pkt_size[k] <= PCAP_PKT_BUFSZ);
			goto error;
		}
		pcap->tx_msdu_size[k] = txhdr->txhdr.pkt_size[k];
		/* add 3 bytes for worst case msdu subframe padding to 4 byte alignment */
		pcap->tx_amsdu_size += pcap->tx_msdu_size[k] + 3;
	}

	return BCME_OK;
error:
	DHD_ERROR(("dhd%d: %s: error: pkt_cnt %d (max %d)\n",
		dhd->unit, __FUNCTION__, txhdr->txhdr.pkt_cnt, PCAP_MAX_TX_MSDU));
	if (dhd_msg_level & DHD_ERROR_VAL) {
		prhex("pcap_tx_hdr", (void *)txhdr, sizeof(pcap_tx_hdr_ext_t));
	}
	return BCME_ERROR;
}

static void
dhd_prot_process_pcap_txcpln(dhd_pub_t *dhd, uint16 pcap_flags, void *pkt, int16 offset,
	uint16 pktdata_lsb16)
{
	struct sk_buff *skb;
	uint8 pcap_type;
	uint16 dest_size;
	uint8 skb_flags;
	bool copy_hdr = FALSE;
	pcap_tx_hdr_ext_t *txhdr = NULL;
	uint16 size;
	dhd_linux_pcap_t *pcap = &dhd->pcap;
	void *pkt_data;
	int16 data_offset;

	if ((pcap_flags == PCAP_TXCPL_NONE) || !DHD_PCAP_ACTIVE(dhd) ||
	    !dhd->pcap.pcap_if.radiotap_enabled) {
		if (pcap_flags != PCAP_TXCPL_NONE) {
			DHD_ERROR(("dhd%d: %s: flags %d or intf not enabled\n",
				dhd->unit, __FUNCTION__, pcap_flags));
		}
		return;
	}
	ASSERT(pcap_flags <= PCAP_TXCPL_AMSDU_LAST);

	if (IS_SKBUFF_PTR(pkt)) {
		pkt_data = (uint8 *)PKTDATA(dhd->osh, pkt) -
			PKTHEADROOM(dhd->osh, pkt);
		/* offset from head to payload (or msdu subframe hdr) */
		data_offset = PKTHEADROOM(dhd->osh, pkt);
		data_offset += dhd_prot_pcap_txpkt_fixup(pcap_flags);
	} else {
		uint16 fkb_lsb16;

		pkt_data = PNBUFF_2_PBUF(pkt);
		fkb_lsb16 = (uintptr_t)pkt_data & 0xffff;
		data_offset = offset;
		if (!data_offset && (pktdata_lsb16 > fkb_lsb16)) {
			data_offset = pktdata_lsb16 - fkb_lsb16;
		}
	}

	switch (pcap_flags) {
	case PCAP_TXCPL_MPDU:
	case PCAP_TXCPL_AMSDU_FIRST:
		txhdr = dhd_prot_pcap_find_mpdu_txhdr(dhd, pkt_data, data_offset);
		if (txhdr == NULL) {
			DHD_ERROR(("dhd%d: %s: mpdu txhdr not found\n",
				dhd->unit, __FUNCTION__));
			return;
		}

		if (dhd_prot_pcap_txcpl_process_txhdr(dhd, txhdr) != BCME_OK) {
			return;
		}

		pcap->mpdu_rem = dhd->pcap.pcap_maxlen;

		/* first and only sdu size */
		size = pcap->tx_msdu_size[0];

		if (pcap_flags == PCAP_TXCPL_MPDU) {
			pcap_type = PCAP_PKT_TX_COPY;
			dest_size = size;
		} else { /* PCAP_TXCPL_AMSDU_FIRST */
			pcap_type = PCAP_PKT_TX_COPY_AMSDU_FIRST;
			dest_size = pcap->tx_amsdu_size;
		}

		/* correct the 'data_offset' to represent bytes from the
		 * start of the buffer to the payload data
		 */
		data_offset = txhdr->txhdr.payload_offset + (uint8 *)txhdr - (uint8 *)pkt_data;
		copy_hdr = TRUE;

		break;
	case PCAP_TXCPL_AMSDU_INTRM:
	case PCAP_TXCPL_AMSDU_LAST:
		if (pcap->tx_msdu_pending == 0) {
			/* first msdu was dropped - cannot reassemble */
			DHD_PKT_PCAP(("%s: error: tx_msdu_pending 0 tx_msdu_idx %d pcap_flags %d\n",
				__FUNCTION__, pcap->tx_msdu_idx, pcap_flags));
			return;
		}
		/* shortcut to discard packet avoiding needless processing */
		if (DHD_PCAP_TXCPY_KEEP_BYTES(dhd) && dhd->pcap.pcap_maxlen &&
		    pcap->mpdu_rem == 0) {
			DHD_PKT_PCAP(("%s: truncated packet - toss msdu %d\n",
				__FUNCTION__, pcap->tx_msdu_idx));
			pcap->tx_msdu_idx++;
			return;
		}

		data_offset = dhd_prot_pcap_find_sfhdr(dhd, pkt_data, data_offset);
		if (data_offset < 0) {
			DHD_ERROR(("dhd%d: %s: subframe hdr not found\n",
				dhd->unit, __FUNCTION__));
			return;
		}
		if (pcap_flags == PCAP_TXCPL_AMSDU_INTRM) {
			pcap_type = PCAP_PKT_TX_COPY_AMSDU_INTRM;
		} else { /* PCAP_TXCPL_AMSDU_LAST */
			pcap_type = PCAP_PKT_TX_COPY_AMSDU_LAST;
		}

		ASSERT(pcap->tx_msdu_idx < PCAP_MAX_TX_MSDU);

		size = pcap->tx_msdu_size[pcap->tx_msdu_idx];
		dest_size = size;
		break;
	case PCAP_TXCPL_NONE:
	default:
		DHD_ERROR(("dhd%d: %s not a packet\n", dhd->unit, __FUNCTION__));
		return;
	}

	/* update msdu idx */
	pcap->tx_msdu_idx++;

	if (pcap->tx_msdu_idx == pcap->tx_msdu_pending) {
		/* no more subframes to process (of amsdu) */
		pcap->tx_msdu_pending = 0;
		pcap->tx_msdu_idx = 0;
	}

	/* Check PCAP output queue length and discard early to avoid all the below steps */
	if (dhd_pcap_queue_full(dhd)) {
		pcap->pcap_tap_q_drop++;
		return;
	}

	/* If TX Copy len filter is enabled AND pcap_maxlen is
	 * set, subtract each msdu len from pcap->mpdu_rem.
	 * Frames are dropped when it reaches 0.
	 */
	skb_flags = 0;
	if (DHD_PCAP_TXCPY_KEEP_BYTES(dhd) && dhd->pcap.pcap_maxlen) {
		uint16 msdu_len, mpdu_rem;

		msdu_len = size;
		mpdu_rem = pcap->mpdu_rem;

		ASSERT(pcap->mpdu_rem > 0);

		if (mpdu_rem > msdu_len) {
			/* entire msdu will fit/be copied */
			pcap->mpdu_rem -= msdu_len;
		} else {
			/* last msdu */
			size = pcap->mpdu_rem;
			pcap->mpdu_rem = 0;
			dest_size = size;
			skb_flags |= PCAP_PKTFLAG_LAST;
		}
		DHD_PKT_PCAP(("%s pkt %p type %d pktlen %d/%d dest_sz %d mpdu_sz %d\n",
			__FUNCTION__, pkt_data, pcap_type, msdu_len, size, dest_size, mpdu_rem));
	}

	skb = PKTGET(dhd->osh, dest_size + BCM_PKT_HEADROOM, FALSE);

	if (unlikely(!skb)) {
		DHD_ERROR(("%s: skb alloc failure\n", __FUNCTION__));
		return;
	}

#if defined(BCM_WKB)
	ASSERT(IS_SKBUFF_PTR(skb));
#endif /* BCM_WKB */

	/* copy headroom for 1st msdu/mpdu only */
	PKTPULL(dhd->osh, skb, BCM_PKT_HEADROOM);
	if (copy_hdr) {
		PKTPUSH(dhd->osh, skb, sizeof(pcap_tx_hdr_ext_t));
		memcpy(PKTDATA(dhd->osh, skb), txhdr, sizeof(pcap_tx_hdr_ext_t));
		memcpy((uint8 *)PKTDATA(dhd->osh, skb) + sizeof(pcap_tx_hdr_ext_t),
			(uint8 *)pkt_data + data_offset, size);
		PKTSETLEN(dhd->osh, skb, size + sizeof(pcap_tx_hdr_ext_t));
	} else {
		memcpy(PKTDATA(dhd->osh, skb),
			(uint8 *)pkt_data + data_offset,
			size);
		PKTSETLEN(dhd->osh, skb, size);
	}

	PCAP_SKB_PKTTYPE(skb) = pcap_type;
	PCAP_SKB_PKTFLAGS(skb) = skb_flags;

	if (dhd_pcap_queue(dhd, skb) != BCME_OK) {
		PKTFREE(dhd->osh, skb, TRUE);
	}
	dhd->pcap.tx_data_pkts++;
}

/** Copy msdu frame with LLC header if needed, return data length copied */
static uint16
dhd_pcap_msdu_cpy(uint8 *dst, uint8 *src, uint16 data_len, uint16 msdu_len, bool is_amsdu)
{
	struct dot11_llc_snap_header *d11_llc;

	uint16 eth_type = ((struct ether_header*)src)->ether_type, ether_type;
	uint tot_len;
	uint  cpy_len = data_len - ETHER_HDR_LEN;

	ether_type = NTOH16(eth_type);
	if (ether_type > ETHER_MAX_DATA) {

		tot_len = 0;

		/* src contains ETHER_HDR_LEN + playload */
		if (is_amsdu) {
			memcpy(dst, src, ETHER_HDR_LEN);

			/* MSDU in A-MSDU, payload consists of ETHER_HDR_LEN +
			 * DOT11_LLC_SNAP_HDR_LEN + playload content +
			 * padding to 4-byte boundry
			 */
			tot_len = (data_len + DOT11_LLC_SNAP_HDR_LEN + 3) & 0xfffc;

			/* The ether_type/ether_len is set to original MSDU
			 * length, not the length limited by pcap_maxlen.
			 */
			((struct ether_header*)dst)->ether_type =
				HTON16(msdu_len - ETHER_HDR_LEN + DOT11_LLC_SNAP_HDR_LEN);
			dst += ETHER_HDR_LEN;
		} else {
			/* MPDU, payload consists of DOT11_LLC_SNAP_HDR_LEN +
			 * playload content + padding to 4-byte boundry
			 */
			tot_len = (data_len + DOT11_LLC_SNAP_HDR_LEN -
					ETHER_HDR_LEN + 3) & 0xfffc;
		}

		d11_llc = (struct dot11_llc_snap_header *)dst;

		/* Add SNAP header */
		memcpy(dst, llc_snap_hdr, SNAP_HDR_LEN);

		/* Set OUI[2] for Bridge Tunnel */
		if (IS_BRIDGE_TUNNEL(ether_type)) {
			d11_llc->oui[2] = BRIDGE_TUNNEL_OUI2;
		}
		dst += SNAP_HDR_LEN;

		/* Set type */
		d11_llc->type = eth_type;
		dst += sizeof(uint16);
	} else {
		tot_len = cpy_len;
	}

	/* Skip ethernet header and copy data contents */
	memcpy(dst, &src[ETHER_HDR_LEN], cpy_len);
	return (tot_len);
}

#if defined(BCM_DHD_RUNNER)
static void
dhd_prot_process_pcap_rxcpy(dhd_pub_t *dhd, pcap_pkt_t *pkt)
{
	bcmpcie_rxcple_rch_t *rxcple_rch_p;
	int pcap_msdu_len, mpdu_allow_sz, pcap_copy_len, pcap_allow_sz = -1;
	uint16 data_len, sdu_id;
	uint8 *p_msdu, *p_data;
	pcap_rxcopy_hdr_t *pcap_rxhdr;
	dhd_linux_pcap_t *pcap = &dhd->pcap;

	/* Check valid packet and length */
	if (!DHD_PCAP_RXCPY_EN(dhd)) {
		return;
	}

	p_data = (uint8 *)pkt->data + pkt->data_offset;
	DHD_PKT_PCAP(("dhd%d %s: pkt %p pktlen %d flags 0x%x offset %u HDRM %u seq %u\n",
		dhd->unit, __FUNCTION__, (void *)p_data, pkt->pkt_len,
		pkt->flags, pkt->data_offset, (unsigned int)BCM_PKT_HEADROOM_RSV, pkt->seq));

	/* Runner pcap packet dumps */
	if (dhd_msg_level & DHD_PKT_PCAP_VAL) {
		prhex("rx hdr", ((uint8 *)p_data - (dhd->bcmpcie_rxcple_rch_size +
			PCAP_RCH_OFFSET + PCAP_RXHDR_HEADROOM)),
			PCAP_RXHDR_HEADROOM);
		prhex("rx rch", ((uint8 *)p_data - (dhd->bcmpcie_rxcple_rch_size +
			PCAP_RCH_OFFSET)), dhd->bcmpcie_rxcple_rch_size);
		prhex("rx pkt", (uint8 *)p_data, (MIN(pkt->pkt_len, 32)));
	}

	data_len = pkt->pkt_len;
	if (data_len == 0) {
		return;
	}

	/* Limit the PCAP content copy size */
	if (DHD_PCAP_RXCPY_KEEP_BYTES(dhd)) {
		pcap_allow_sz = pcap->pcap_maxlen;
	}

	/* First-msdu has sdu_id 0 and valid rxhdr and rch */
	sdu_id = pkt->sdu_id;
	if (sdu_id == 0) {
		pcap->sdu_cnt = pkt->sdu_cnt;
		ASSERT(pcap->sdu_cnt > 0);

		/* Free previous frame if it exists */
		if (pcap->pcap_pkt != NULL) {
			PKTFREE(dhd->osh, pcap->pcap_pkt, FALSE);
		}

		/* Allocate PCAP packet */
		pcap->pcap_pkt = dhd_prot_pcap_get_rxcpy_frm(dhd, pcap->sdu_cnt,
			&pcap->pcap_mpdu_budget, pcap_allow_sz);

		if (pcap->pcap_pkt == NULL) {
			return;
		}
		pcap->pcap_data = (uint8 *)PKTDATA(dhd->osh, pcap->pcap_pkt);
		pcap->pcap_mpdu_len = 0;

		/* Check valid data_offset */
		if (pkt->data_offset != (BCM_PKT_HEADROOM_RSV + PCAP_RCH_OFFSET)) {
			DHD_ERROR(("dhd%d %s invald rch data_offset %u BCM_PKT_HEADROOM_RSV %u\n",
				dhd->unit, __FUNCTION__, pkt->data_offset,
				(unsigned int)BCM_PKT_HEADROOM_RSV));
		}

		/* Find rch and pcap headers available for first-msdu/mpdu */
		rxcple_rch_p = (bcmpcie_rxcple_rch_t *) ((uint8 *)p_data -
			(dhd->bcmpcie_rxcple_rch_size + PCAP_RCH_OFFSET));
		pcap_rxhdr = (pcap_rxcopy_hdr_t *)((uint8 *)rxcple_rch_p - PCAP_RXHDR_HEADROOM);

		/* Validate pkt_id */
		if (pcap_rxhdr->pkt_id == 0) {
			prhex("rx hdr", (uint8 *)pcap_rxhdr, PCAP_RXHDR_HEADROOM);
			prhex("rx rch", (uint8 *)rxcple_rch_p, dhd->bcmpcie_rxcple_rch_size);
			prhex("rx pkt", (uint8 *)p_data, (MIN(pkt->pkt_len, 32)));
			pcap->sdu_cnt = 0;
			pcap->pcap_data = NULL;
			PKTFREE(dhd->osh, pcap->pcap_pkt, FALSE);
			pcap->pcap_pkt = NULL;
			return;
		}
		/* Store pcap rxhdr */
		(void)memcpy_s((uint8 *)&pcap->rxhdr, PCAP_RXHDR_HEADROOM, (uint8 *)pcap_rxhdr,
			sizeof(pcap_rxcopy_hdr_t));

		dhd->pcap.rxstats.rxpkt_tot++;
		pcap->is_amsdu = pcap->sdu_cnt > 1;
		pcap->sdu_id = 0;
	} else {
		if ((uint16)(pcap->dol_rx_seq + 1) != pkt->seq) {
			DHD_PKT_PCAP(("dhd%d: ooo seq %d -> %d sdu_id %d -> %d\n",
				dhd->unit, pcap->dol_rx_seq, pkt->seq, pcap->sdu_id, pkt->sdu_id));
			return;
		}
		/* non-zero SDU ID: expected to increment */
		if (pcap->sdu_id != (sdu_id - 1)) {
			/* abort */
			DHD_PKT_PCAP(("dhd%d out of sequence sdu id %d -> %dn\n",
				dhd->unit, pcap->sdu_id, sdu_id));
			pcap->sdu_id = -1; /* force to reset */
			pcap->dol_rx_seq = -1;
			return;
		}

		/* Handle pcap_pkt alloc failure case and pcap->pcap_maxlen */
		if (pcap->pcap_pkt == NULL) {
			return;
		}

		pcap->sdu_id = sdu_id;
	}

	pcap->dol_rx_seq = pkt->seq;

	/* Copy data content to PCAP packet */
	pcap->rxstats.msdu_tot++;

	p_msdu = (uint8 *)p_data;
	pcap_msdu_len = 0;
	pcap_copy_len = 0;

	/* pcap_maxlen is enabled */
	if (pcap_allow_sz > 0) {
		/* pcap_copy_len includes ETHER_HDR_LEN */
		mpdu_allow_sz = pcap->pcap_mpdu_budget - DOT11_LLC_SNAP_HDR_LEN;
		if (mpdu_allow_sz > ETHER_HDR_LEN) {
			pcap_copy_len = MIN(data_len, mpdu_allow_sz);
		}
	} else {
		pcap_copy_len = data_len;
	}

	/* Copy data content when available */
	if (pcap_copy_len > 0) {
		pcap_msdu_len = dhd_pcap_msdu_cpy(pcap->pcap_data, p_msdu,
			pcap_copy_len, data_len, pcap->is_amsdu);
		pcap->pcap_mpdu_len += pcap_msdu_len;
		pcap->pcap_data += pcap_msdu_len;
		pcap->pcap_mpdu_budget -= pcap_msdu_len;
		pcap->rxstats.msdu_cnt++;
		pcap->rxstats.msdu_bytes += pcap_copy_len;
	}

	DHD_PKT_PCAP(("dhd%d SDU[%d] cnt %d data_len %d/%d/%d mpdu_len %d mpdu_budget %d\n",
		dhd->unit, sdu_id, pcap->sdu_cnt, data_len, pcap_copy_len, pcap_msdu_len,
		pcap->pcap_mpdu_len, pcap->pcap_mpdu_budget));

	/* Add FCS if it is the last msdu */
	if (DHD_PCAP_RX_FSTMSDU(dhd) || (sdu_id == (pcap->sdu_cnt - 1)) ||
		((pcap->pcap_mpdu_len >= pcap_allow_sz) && (pcap_allow_sz > 0))) {
		uint16 d11hdr_len;
		bzero(pcap->pcap_data, 4);
		pcap->pcap_mpdu_len += 4;
		PKTSETLEN(dhd->osh, pcap->pcap_pkt, pcap->pcap_mpdu_len);

		/* PCAP rxcopy frame is ready, send to rtap module */
		pcap_rxhdr = (pcap_rxcopy_hdr_t *)pcap->rxhdr;

		/* Ensure d11hdr_len within limit */
		d11hdr_len = MIN(PCAP_RXCPY_MAX_D11HDR, pcap_rxhdr->d11hdr_len);
		/* Converting hdr flags */
		if (pcap_rxhdr->pkt_flags & PCAP_WL_PKTFLAG_FMPDU_IN_AMPDU) {
			pcap_rxhdr->pkt_flags &= ~PCAP_WL_PKTFLAG_FMPDU_IN_AMPDU;
			pcap_rxhdr->pkt_flags |= PCAP_PKTFLAG_FMPDU_IN_AMPDU;
		}
		dhd_pcap_to_rtap_rxcpy(dhd, pcap->pcap_pkt, pcap_rxhdr->d11hdr, d11hdr_len,
			pcap_rxhdr->d11rxshdr, D11RXHDR_LEN, NULL, 0, pcap_rxhdr->pkt_flags,
			pcap_rxhdr->noise);

		DHD_PKT_PCAP(("dhd%d fwd pkt pktlen %d sdu_cnt %d is_amsdu %d flags 0x%x\n",
			dhd->unit, pcap->pcap_mpdu_len, pcap->sdu_cnt, pcap->is_amsdu,
			pcap_rxhdr->pkt_flags));

		pcap->pcap_pkt = NULL;
	}
}
#endif /* BCM_DHD_RUNNER */

/* finds the llc/snap header indicating beginning of packet payload. returns this offset */
static pcap_tx_hdr_ext_t *
dhd_prot_pcap_find_mpdu_txhdr(dhd_pub_t *dhd, void *data, uint16 data_offset)
{
	uint8 *p;
	pcap_tx_hdr_ext_t *txhdr;
	uint64 *sync;

	/* initialize to just before nominal start of packet */
	p = (uint8 *)data + data_offset - sizeof(pcap_tx_hdr_ext_t);

	/* round down to next lower boundary */
	p = (uint8 *)((uintptr)p & ~ (uintptr)(PCAP_TXCPL_HDR_ALIGN - 1));

	while (p > (uint8 *)data) {
		txhdr = (pcap_tx_hdr_ext_t *)p;
		sync = (uint64 *)p;
		if (txhdr->txhdr.txtype == PCAP_TXHDR_TYPE_TXCPL) {
			if ((uint16)(dhd->pcap.txcpl_seq_last + 1) != txhdr->txhdr.seq) {
				DHD_PKT_PCAP(("dhd%d: %s: seq %d < last %d\n",
					dhd->unit, __FUNCTION__, txhdr->txhdr.seq,
					dhd->pcap.txcpl_seq_last));
				dhd->pcap.pcap_txcpl_seq_err++;
			}
			dhd->pcap.txcpl_seq_last = txhdr->txhdr.seq;
			/* reset header */
			txhdr->txhdr.seq = 0;
			txhdr->txhdr.txtype = 0;
			return txhdr;
		} else {
			DHD_ERROR(("%s: txtype 0x%x seq %d last %d\n",
				__FUNCTION__, txhdr->txhdr.txtype, txhdr->txhdr.seq,
				dhd->pcap.txcpl_seq_last));
			dhd->pcap.pcap_txcpl_hdr_search++;
		}

		p -= PCAP_TXCPL_HDR_ALIGN;
	}

	dhd->pcap.pcap_txcpl_hdr_fail++;
	DHD_ERROR(("%s: header failure: offset %d\n", __FUNCTION__, data_offset));
	if (dhd_msg_level & DHD_PKT_PCAP_VAL) {
		prhex("pkt bad hdr", data, data_offset + 64);
	}

	return NULL;
}

/* finds an intermediate/last AMSDU subframe header. There is no pcap_tx_hdr_ext.
 * instead, dongle stitches a single 64-bit value into tx packet headroom at
 * a aligned offset preceding the pkt data pointer.
 * The 64-bit value has a txheader type, sequence number, and (most importantly)
 * offset to the actual start of packet data.
 */
static int
dhd_prot_pcap_find_sfhdr(dhd_pub_t *dhd, void *data, uint16 data_offset)
{
	uint8 *p;
	uint64 *sync;
	uint16 seq;
	uint16 txhdr_type;
	uint16 offset;
	bool found = FALSE;

	/* By convention/agrement w/ dongle, look for 64-bit identifier in pkt hdrm */
	p = (uint8 *)data + data_offset - sizeof(uint64);

	/* round down to next lower boundary */
	p = (uint8 *)((uintptr)p & ~ (uintptr)(PCAP_TXCPL_HDR_ALIGN - 1));

	while (p > (uint8 *)data) {
		sync = (uint64 *)p;
		txhdr_type = *sync & 0xffff;
		if (txhdr_type == PCAP_TXHDR_TYPE_SFRM) {
			seq = (*sync >> 32) & 0xffff;
			offset = (*sync >> 16) & 0xffff;
			found = TRUE;
			*sync = 0; /* reset to 0 */
			break;
		} else {
			DHD_ERROR(("%s: txtype 0x%x raw 64b %llx\n",
				__FUNCTION__, txhdr_type, *sync));
			dhd->pcap.pcap_txcpl_hdr_search++;
		}

		p -= PCAP_TXCPL_HDR_ALIGN;
	}

	if (found) {
		if ((uint16)(dhd->pcap.txcpl_seq_last + 1) != seq) {
			DHD_PKT_PCAP(("dhd%d: %s: seq %d < last %d\n", dhd->unit, __FUNCTION__, seq,
				dhd->pcap.txcpl_seq_last));
			dhd->pcap.pcap_txcpl_seq_err++;
		}
		dhd->pcap.txcpl_seq_last = seq;
		/* return the offset. The embedded offset represents the number of bytes
		 * from this 64-bit word to the start of the packet. Add to this the
		 * offset of this 64-bit word (p) from the beginning of the headroom (the base
		 * addr of the packet buffer - 'data')
		 */
		return (p - (uint8 *)data) + offset;
	}

	DHD_ERROR(("%s: header failure: offset %d\n", __FUNCTION__, data_offset));

	if (dhd_msg_level & DHD_PKT_PCAP_VAL) {
		prhex("pkt bad hdr", data, data_offset + 64);
	}

	dhd->pcap.pcap_txcpl_hdr_fail++;
	return -1;
}

#if defined(BCM_DHD_RUNNER)
void
dhd_prot_runner_pcap_txcopy(dhd_pub_t *dhd, pcap_pkt_t *pkt)
{
	uint16 pktdata_lsb16 = 0; /* Offload engine already offsets data address */
	dhd_linux_pcap_t *pcap = &dhd->pcap;

	switch (pkt->flags) {
	case PCAP_TXCPL_MPDU:
		pcap->dol_tx_seq = pkt->seq;
		break;
	case PCAP_TXCPL_AMSDU_FIRST:
		pcap->dol_tx_seq = pkt->seq;
		break;
	case PCAP_TXCPL_AMSDU_INTRM:
	case PCAP_TXCPL_AMSDU_LAST:
		if (pkt->seq != (uint16)(pcap->dol_tx_seq + 1)) {
			/* out of sequence, abandon amsu reassembly */
			DHD_PKT_PCAP(("dhd%d: ooo TX: %d -> %d\n", dhd->unit,
				pcap->dol_tx_seq, pkt->seq));
			return;
		}
		pcap->dol_tx_seq = pkt->seq;
		break;
	default:
		DHD_ERROR(("dhd%d: bad pkt type: %d\n", dhd->unit, pkt->flags));
		return;
	}

	dhd_prot_process_pcap_txcpln(dhd, pkt->flags, FKBUFF_2_PNBUFF(pkt->data),
			pkt->data_offset, pktdata_lsb16);
}

void
dhd_prot_runner_pcap_rxcopy(dhd_pub_t *dhd, pcap_pkt_t *pkt)
{
	dhd_prot_process_pcap_rxcpy(dhd, pkt);
}
#endif /* BCM_DHD_RUNNER */
#endif /* BCM_PCAP */

#ifdef BCM_WCM
/**
 * +--------------------------------------------------------------------------+
 * WCM handling
 * +--------------------------------------------------------------------------+
 */

static void dhd_wcm_check_state(dhd_pub_t *dhd, wcm_ipc_hme_t *ipc_hme);

/* WCM PCIE Host to Dev doorbell read_idx copy */
void
dhd_prot_wcm_rd_idx_upd(dhd_pub_t *dhd, uint32 rd_idx)
{
	dhd_prot_t *prot = dhd->prot;
	uint32 u32_db_index;

	/* raise h2d interrupt */
	u32_db_index = BCM_SBF(rd_idx, CH2_H2DEV_DB_INDEX_VAL) |
		BCM_SBF(DMA_TYPE_WCM_RD_IDX, CH2_H2DEV_DB_DMA_TYPE);
	prot->db1_2_ring_fn(dhd->bus, u32_db_index, TRUE);
}
void
dhd_wcm_handler(dhd_pub_t *dhd, void *event_info, enum dhd_wq_event event)
{
	dhd_prot_t *prot = dhd->prot;
	wcm_ipc_hme_t *ipc_hme;
	bool more_data;

	BCM_REFERENCE(event_info);

	ipc_hme = (wcm_ipc_hme_t *)
		((prot->hme.user_dma_buf + PCIE_IPC_HME_USER_WLANCM)->va);

	dhd_wcm_check_state(dhd, ipc_hme);

	more_data = wcm_process_data(dhd->wcm_host_driver);

	/* Release binary gate (was cmpxchg 0->1 on successful enqueue). */
	atomic_set(&dhd->wcm_wk_scheduled, 0);

	if (more_data) {
		(void)dhd_schedule_wcm_consume(dhd);
	}
}

/**
 * dhd_prot_wcm_meta_process - table_lookup[MSG_TYPE_WCM_META] handler.
 *
 * Runs in the same (non-sleepable) dispatch context as every other
 * table_lookup[] handler -- see dhd_prot_pcap_d11pkt_resp_process() above,
 * which does its work directly under a spinlock. wcm_metadata_host_refresh()
 * takes a mutex and may block on WL_LOCK-equivalent iovar calls, so it must
 * not be called from here; accumulate and defer instead, mirroring
 * dhd_wcm_handler()'s own ring-drain deferral.
 *
 * Only the scope bitmask and generation are accumulated (src/wif_idx/
 * wif_mask are not preserved across coalesced events) -- consistent with the
 * identical simplification in wcm_metadata_committed()'s NIC-side
 * accumulator (wlc_wcm.c): every producer wired up so far always sends
 * WCM_META_SRC_HOST_IOVAR for a single wif, so nothing is actually lost
 * today. Revisit if a WCM_META_SRC_FW_INTERNAL producer is ever added.
 */
static void
dhd_prot_wcm_meta_process(dhd_pub_t *dhd, void *msg)
{
	wcm_meta_ring_msg_t *rmsg = (wcm_meta_ring_msg_t *)msg;
	uint8 scope = rmsg->scope;
	uint32 generation = ltoh32(rmsg->generation);
	int old;

	if (scope == 0) {
		return;
	}

	/* Bump generation before publishing the scope bit: a concurrent drain
	 * in dhd_wcm_meta_handler() only synchronizes on wcm_meta_pending_scope,
	 * so it must not be able to observe the new scope bit with the old
	 * generation still in place.
	 */
	/* Wrap-safe: generation is a monotonic counter that can wrap past
	 * UINT32_MAX, at which point a plain > comparison would wrongly reject
	 * every subsequent update.
	 */
	if ((int32)(generation - dhd->wcm_meta_generation) > 0) {
		dhd->wcm_meta_generation = generation;
	}

	do {
		old = atomic_read(&dhd->wcm_meta_pending_scope);
	} while (atomic_cmpxchg(&dhd->wcm_meta_pending_scope, old, old | scope) != old);

	(void)dhd_schedule_wcm_meta_consume(dhd);
}

/**
 * dhd_wcm_meta_handler - deferred-work counterpart to
 * dhd_prot_wcm_meta_process(), mirroring dhd_wcm_handler() exactly: runs in
 * process context, drains the pending scope accumulator (CAS, race-free
 * against the dispatch-context writer above), and calls
 * wcm_metadata_host_refresh().
 */
void
dhd_wcm_meta_handler(dhd_pub_t *dhd, void *event_info, enum dhd_wq_event event)
{
	int pending;
	uint8 scope;
	wcm_meta_event_t ev;

	BCM_REFERENCE(event_info);

	/* Release binary gate (was cmpxchg 0->1 on successful enqueue) *before*
	 * draining the accumulator below. If this were done after the drain, a
	 * scope bit OR'd in by dhd_prot_wcm_meta_process() between our drain and
	 * our gate-clear would find the gate still held (schedule attempt fails,
	 * by design, on the assumption this running handler will pick it up) and
	 * then never get processed by *this* run (already drained) nor
	 * re-scheduled (gate was still 1 at OR time) -- stuck until some
	 * unrelated later event happens to retrigger a schedule. Clearing the
	 * gate first closes that window: any bit OR'd in after this point either
	 * lands before our drain (we catch it) or after our drain but with the
	 * gate already open (its own schedule call succeeds).
	 */
	atomic_set(&dhd->wcm_meta_wk_scheduled, 0);

	do {
		pending = atomic_read(&dhd->wcm_meta_pending_scope);
		if (pending == 0) {
			break;
		}
	} while (atomic_cmpxchg(&dhd->wcm_meta_pending_scope, pending, 0) != pending);

	scope = (uint8)pending;

	if (scope == 0) {
		return;
	}

	bzero(&ev, sizeof(ev));
	ev.version = WCM_META_EVENT_VERSION;
	ev.src = WCM_META_SRC_HOST_IOVAR;
	ev.scope = scope;
	ev.generation = dhd->wcm_meta_generation;
	wcm_metadata_host_refresh(dhd->wcm_host_driver, &ev);
}

/**
 * dhd_wcm_check_trigger - Check IPC HME for trigger events from dongle
 *
 * @dhd: DHD public structure
 *
 * Called from DHD interrupt handler when doorbell is received.
 * Checks IPC HME for pending trigger events and invokes WCM host driver
 * trigger handler if trigger is pending.
 */
void
dhd_wcm_check_trigger(dhd_pub_t *dhd)
{
	dhd_prot_t *prot;
	wcm_ipc_hme_t *ipc_hme;
	uint32 trigger_status;
	uint32 reason;
	uint32 sequence;
	uint64 tsf;
	uint16 data_len;
	int ret;

	if (!dhd || !dhd->prot || !dhd->wcm_host_driver) {
		return;
	}

	prot = dhd->prot;

	/* Get IPC HME pointer */
	ipc_hme = DHD_WCM_IPC_HME(prot->hme.user_dma_buf);

	if (!ipc_hme) {
		return;
	}

	/* Check for pending trigger */
	trigger_status = ltoh32(ipc_hme->trigger.status);

	if (trigger_status & WCM_TRIGGER_PENDING) {
		/* Extract trigger information from HME */
		reason = ltoh32(ipc_hme->trigger.reason);
		sequence = ltoh32(ipc_hme->trigger.sequence);
		tsf = ltoh64(ipc_hme->trigger.tsf);
		data_len = ltoh16(ipc_hme->trigger.data_len);

		/* Validate data length */
		if (data_len > WCM_TRIGGER_DATA_SIZE) {
			DHD_ERROR(("%s: Invalid data_len %d, truncating to %d\n",
				__FUNCTION__, data_len, WCM_TRIGGER_DATA_SIZE));
			data_len = WCM_TRIGGER_DATA_SIZE;
		}

		DHD_PRINT(("%s: WCM trigger detected: reason=0x%x seq=%d tsf=%llu data_len=%d\n",
			__FUNCTION__, reason, sequence, tsf, data_len));

		/* Call WCM host driver trigger handler */
		ret = wcm_trigger_capture(dhd->wcm_host_driver, reason, tsf,
			ipc_hme->trigger.data, data_len,
			/*caller_holds_lock= */FALSE);

		if (ret != BCME_OK) {
			DHD_ERROR(("%s: wcm_trigger_capture failed: %d\n",
				__FUNCTION__, ret));
		}

		/* Acknowledge trigger */
		ipc_hme->trigger.status = htol32(WCM_TRIGGER_ACK);
	}
}

/* WCM callback wrapper functions for DHD */
static int
dhd_wcm_iovar_getint(void *context, const char *name, int *val)
{
	dhd_pub_t *dhd = (dhd_pub_t *)context;
	return dhd_wl_ioctl_get_intiovar(dhd, (char *)name, (uint *)val,
		WLC_GET_VAR, FALSE, 0);
}

static int
dhd_wcm_iovar_getbuf(void *context, const char *name, void *params, int p_len,
	void *buf, int buf_len)
{
	dhd_pub_t *dhd = (dhd_pub_t *)context;
	int ret;
	int name_len;

	/* For WLC_GET_VAR, the iovar name must be in the buffer */
	name_len = strlen(name) + 1; /* include null terminator */

	if (name_len + p_len > buf_len) {
		DHD_ERROR(("%s: buffer too small for iovar %s\n", __FUNCTION__, name));
		return BCME_BUFTOOSHORT;
	}

	/* Copy iovar name to buffer */
	strlcpy((char *)buf, name, buf_len);

	/* Copy params after the name if provided.
	 * dst_size must be buf_len - name_len (remaining space), NOT sizeof(buf):
	 */
	if (params && p_len > 0) {
		(void)memcpy_s((char *)buf + name_len, (size_t)(buf_len - name_len), params, p_len);
	}

	ret = dhd_wl_ioctl_cmd(dhd, WLC_GET_VAR, buf, buf_len, FALSE, 0);

	return ret;
}

static int
dhd_wcm_ioctl(void *context, int cmd, void *buf, int len, bool set)
{
	dhd_pub_t *dhd = (dhd_pub_t *)context;
	int ret;

	ret = dhd_wl_ioctl_cmd(dhd, cmd, buf, len, set, 0);

	return ret;
}

static void
dhd_wcm_lock(void *context)
{
	dhd_pub_t *dhd = (dhd_pub_t *)context;
	BCM_REFERENCE(dhd);
	DHD_LOCK(dhd);
}

static void
dhd_wcm_unlock(void *context)
{
	dhd_pub_t *dhd = (dhd_pub_t *)context;
	BCM_REFERENCE(dhd);
	DHD_UNLOCK(dhd);
}

static int
dhd_wcm_rd_idx_upd(void *context, uint32 read_idx)
{
	dhd_pub_t *dhd = (dhd_pub_t *)context;
	dhd_prot_wcm_rd_idx_upd(dhd, read_idx);
	return BCME_OK;
}

#if defined(WL_VENDOR_EXT_SUPPORT) || defined(CONFIG_BCMDHD_VENDOR_EXT)
/*
 * dhd_wcm_vendor_event - wcm_init_params_t::vendor_event_fn (DHD path).
 * Mirrors dhd_send_uhr_event_ex()'s (dhd_linux.c) wiphy/ndev lookup exactly.
 */
static int
dhd_wcm_vendor_event(void *context, const void *data, int len)
{
	dhd_pub_t *dhd = (dhd_pub_t *)context;
	struct net_device *ndev;
	struct wiphy *wiphy;
	int ret;

	ndev = dhd_linux_get_primary_netdev(dhd);
	if (!ndev || !ndev->ieee80211_ptr) {
		DHD_ERROR(("%s: ndev or wdev is NULL\n", __FUNCTION__));
		return BCME_ERROR;
	}
	wiphy = ndev->ieee80211_ptr->wiphy;

	ret = wl_cfgvendor_send_async_event(wiphy, ndev, BRCM_VENDOR_EVENT_WCM_META, data, len);
	if (ret != 0) {
		DHD_ERROR(("%s: Failed to send WCM meta vendor event, ret=%d\n",
			__FUNCTION__, ret));
	}
	return ret;
}
#endif /* WL_VENDOR_EXT_SUPPORT || CONFIG_BCMDHD_VENDOR_EXT */

int
dhd_prot_wcm_init(dhd_pub_t *dhd)
{
	dhd_prot_t *prot	= dhd->prot;
	wcm_ipc_hme_t *ipc_hme;

	if (dhd->wcm == FALSE) {
		return BCME_UNSUPPORTED;
	}

	DHD_ERROR(("%s: DHD WCM init.\n",	__FUNCTION__));

	ASSERT(prot->hme.user_dma_buf != (dhd_dma_buf_t*)NULL);

	ipc_hme = DHD_WCM_IPC_HME(prot->hme.user_dma_buf);

	if (ipc_hme == NULL) {
		DHD_ERROR(("%s: PCIe IPC MEMORY FAILURE: "
			"WCM DMA buffer not allocated.\n", __FUNCTION__));
		return BCME_UNSUPPORTED;
	}

	if (dhd->wcm_host_driver) {
		/* Re-init after dhd_prot_reset: resync existing host driver.
		 * DHD callers do not hold the perim lock, so pass FALSE.
		 */
		wcm_host_driver_resync(dhd->wcm_host_driver, /*caller_holds_lock= */FALSE);
		DHD_INFO(("%s: DHD WCM re-init (resync)\n", __FUNCTION__));
	} else {
		/* First-time init: create host driver */
		wcm_init_params_t params;

		params.osh = dhd->osh;
		params.context = (void *)dhd;
		params.headroom = ipc_hme->headroom;
		params.tailroom = ipc_hme->tailroom;
		params.buffer_size = ipc_hme->payload_size;

		params.unit = dhd->unit;
		params.corerev = dhd_macdbg_corerev(dhd);
		params.ifname = dhd_ifname(dhd, 0);

		params.iovar_getint_fn = dhd_wcm_iovar_getint;
		params.iovar_getbuf_fn = dhd_wcm_iovar_getbuf;
		params.ioctl_fn = dhd_wcm_ioctl;
		params.lock_fn = dhd_wcm_lock;
		params.unlock_fn = dhd_wcm_unlock;
		params.rd_idx_upd_fn = dhd_wcm_rd_idx_upd;
#if defined(WL_VENDOR_EXT_SUPPORT) || defined(CONFIG_BCMDHD_VENDOR_EXT)
		params.vendor_event_fn = dhd_wcm_vendor_event;
#else
		params.vendor_event_fn = NULL;
#endif /* WL_VENDOR_EXT_SUPPORT || CONFIG_BCMDHD_VENDOR_EXT */

		dhd->wcm_host_driver = wcm_host_driver_init(&params);

		if (dhd->wcm_host_driver == NULL) {
			DHD_ERROR(("%s: ERROR. wcm_host_driver_init() failed\n", __FUNCTION__));
			return BCME_ERROR;
		}

		/* Phase 2: wire the DMA ring (HME contiguous path) */
		wcm_host_driver_set_ring(dhd->wcm_host_driver,
			ipc_hme->circular_buffer.table,
			&ipc_hme->circular_buffer.write_idx,
			&ipc_hme->circular_buffer.read_idx,
			ipc_hme->circular_buffer_length,
			ipc_hme->circular_buffer_bytes);
	}

	/* Initialize host state and check if FW is already waiting */
	ipc_hme->host_state = WCM_STATE_IDLE;
	if (ipc_hme->fw_state == WCM_STATE_GO_UP) {
		wcm_host_driver_resync(dhd->wcm_host_driver, /*caller_holds_lock= */FALSE);
		ipc_hme->host_state = WCM_STATE_UP;
		DHD_INFO(("%s: FW already in GO_UP, acking UP\n", __FUNCTION__));
	}

	return BCME_OK;
}  /* dhd_prot_wcm_init() */

int
dhd_prot_wcm_fini(dhd_pub_t *dhd)
{
	if (dhd->wcm_host_driver) {
		wcm_host_driver_fini(dhd->wcm_host_driver);
		dhd->wcm_host_driver = NULL;
	}

	return BCME_OK;
} // dhd_prot_wcm_fini()

static void
dhd_wcm_check_state(dhd_pub_t *dhd, wcm_ipc_hme_t *ipc_hme)
{
	uint32 fw_state = ipc_hme->fw_state;
	uint32 host_state = ipc_hme->host_state;

	if (fw_state == WCM_STATE_GO_UP && host_state == WCM_STATE_IDLE) {
		/* Watchdog context does not hold the DHD perim lock */
		wcm_host_driver_resync(dhd->wcm_host_driver, /*caller_holds_lock= */FALSE);
		ipc_hme->host_state = WCM_STATE_UP;
#ifdef BCMQT
		/*
		 * On QT/Veloce the FW watchdog runs in simulated dongle
		 * time and cannot complete GO_UP->UP promptly.  Advance
		 * fw_state from the DHD side so the handshake finishes.
		 */
		ipc_hme->fw_state = WCM_STATE_UP;
#endif /* BCMQT */
		DHD_INFO(("dhd%d: %s: WCM host IDLE->UP\n",
			dhd->unit, __FUNCTION__));
	} else if (fw_state == WCM_STATE_DOWN && host_state == WCM_STATE_UP) {
		wcm_flush_and_reset(dhd->wcm_host_driver);
		ipc_hme->host_state = WCM_STATE_IDLE;
#ifdef BCMQT
		ipc_hme->fw_state = WCM_STATE_IDLE;
#endif /* BCMQT */
		DHD_INFO(("dhd%d: %s: WCM host UP->IDLE\n",
			dhd->unit, __FUNCTION__));
	}
}

void
dhd_wcm_watchdog(dhd_pub_t *dhd)
{
	dhd_prot_t *prot;
	wcm_ipc_hme_t *ipc_hme;

	if (!DHD_WCM_ENAB(dhd) || !dhd->wcm_host_driver) {
		return;
	}

	prot = dhd->prot;
	if (!prot || !prot->hme.user_dma_buf) {
		return;
	}

	ipc_hme = (wcm_ipc_hme_t *)
		((prot->hme.user_dma_buf + PCIE_IPC_HME_USER_WLANCM)->va);
	if (!ipc_hme) {
		return;
	}

	dhd_wcm_check_state(dhd, ipc_hme);

	/* Performance counter 1-second bucket advancement. */
	wcm_perf_watchdog(dhd->wcm_host_driver);
#ifdef WCM_STREAM
	/* dhd_watchdog_thread is NOT under DHD_LOCK at this call site, so
	 * caller_holds_lock=FALSE - wcm_session_watchdog() takes wcm->lock_fn
	 * itself.
	 */
	wcm_session_watchdog(dhd->wcm_host_driver, /* caller_holds_lock */ FALSE);
#endif /* WCM_STREAM */
}

bool
dhd_wcm_state_pending(dhd_pub_t *dhd)
{
	dhd_prot_t *prot;
	wcm_ipc_hme_t *ipc_hme;

	if (!DHD_WCM_ENAB(dhd) || !dhd->wcm_host_driver) {
		return FALSE;
	}

	prot = dhd->prot;
	if (!prot || !prot->hme.user_dma_buf) {
		return FALSE;
	}

	ipc_hme = (wcm_ipc_hme_t *)
		((prot->hme.user_dma_buf + PCIE_IPC_HME_USER_WLANCM)->va);
	if (!ipc_hme) {
		return FALSE;
	}

	return (ipc_hme->fw_state != ipc_hme->host_state);
}

void
dhd_prot_wcm_dump_state(dhd_pub_t *dhd, struct bcmstrbuf *b)
{
	dhd_prot_t *prot;
	wcm_ipc_hme_t *ipc_hme;

	if (!dhd || !dhd->prot) {
		return;
	}

	prot = dhd->prot;
	if (!prot->hme.user_dma_buf) {
		return;
	}

	ipc_hme = (wcm_ipc_hme_t *)
		((prot->hme.user_dma_buf + PCIE_IPC_HME_USER_WLANCM)->va);
	if (!ipc_hme) {
		bcm_bprintf(b, "WCM IPC HME: not allocated\n");
		return;
	}

	bcm_bprintf(b, "WCM fw_state:%s(%d) host_state:%s(%d)\n",
		wcm_state_str((wcm_state_t)ipc_hme->fw_state), ipc_hme->fw_state,
		wcm_state_str((wcm_state_t)ipc_hme->host_state), ipc_hme->host_state);
}
#endif /* BCM_WCM */

uint16
dhd_msgbuf_get_max_items(dhd_pub_t *dhdp, uint16 flowid)
{
	msgbuf_ring_t *ring;

	ASSERT(dhdp);
	ASSERT(dhdp->prot);
	ring = DHD_RING_IN_FLOWRINGS_POOL(dhdp->prot, flowid);
	ASSERT(ring);

	return ring->max_items;
}

#ifdef DHD_11BN_SBT_PKT_DRAIN
/**
 * dhd_msgbuf_disable_flowring_and_push_pkts_to_app - Extract packets from flowring
 * @dhdp: DHD public structure pointer
 * @flowid: Flow ring ID to drain
 *
 * Extracts packets from the specified flowring and stores them in the SPSC buffer
 * for hostapd consumption before disabling the flowring.
 *
 * Return: BCME_OK on success, error code otherwise
 */
int
dhd_msgbuf_disable_flowring_and_push_pkts_to_app(dhd_pub_t *dhdp, uint16 flowid)
{
	msgbuf_ring_t *flow_ring;
	uint16 pkt_stored = 0;
	dhd_prot_t *prot = dhdp->prot;

	uint16 rd, wr;
	uint16 host_rd, host_wr;

	/* Get the msgbuf_ring_t for this flowring */
	flow_ring = DHD_RING_IN_FLOWRINGS_POOL(dhdp->prot, flowid);

	if (flow_ring) {
		/* Get write/read indices from dongle's memory */
		dhd_bus_cmn_readshared(dhdp->bus, &rd, RING_RD_UPD, flow_ring->id);
		dhd_bus_cmn_readshared(dhdp->bus, &wr, RING_WR_UPD, flow_ring->id);

	if (DHD_IS_FLOWRING(prot, flow_ring->id)) {
		if (DMA_INDX_ENAB(dhdp->dma_d2h_ring_upd_support))
			host_rd = dhd_prot_dma_indx_get(dhdp, H2D_DMA_INDX_RD_UPD,
				flow_ring->id);
		else
			host_rd = flow_ring->rd;

		if (DMA_INDX_ENAB(dhdp->dma_h2d_ring_upd_support))
			host_wr = dhd_prot_dma_indx_get(dhdp, H2D_DMA_INDX_WR_UPD,
				flow_ring->id);
		else
			host_wr = flow_ring->wr;

	}
	DHD_ERROR(("%s: flowid[%d] dongle_rd[%d]:host_rd[%d] dongle_wr[%d] "
		"host_wr[%d] at line %d\n", __FUNCTION__, flowid, rd, host_rd, wr,
		host_wr, __LINE__));

	}

	if (flow_ring && flow_ring->inited) {

		DHD_ERROR(("%s: Extracting packets from flowring at line %d\n",
			__FUNCTION__, __LINE__));
		pkt_stored = dhd_pkt_store_add_from_flowring(dhdp, (void*)flow_ring);

		if (pkt_stored >= 0) {
			DHD_ERROR(("%s: Successfully stored %d packets from flowring %d, "
				"send event to HAPD\n", __FUNCTION__, pkt_stored, flowid));
#ifdef WL_CFG80211
			dhd_send_flowring_info_to_hostapd(dhd_linux_get_primary_netdev(dhdp));
#endif /* WL_CFG80211 */

		} else {
			DHD_ERROR(("%s: Failed to store packets from flowring %d, ret=%d\n",
				__FUNCTION__, flowid, pkt_stored));
		}
	} else {
		DHD_ERROR(("%s: Invalid or uninitialized ring for flowid %d\n",
			__FUNCTION__, flowid));
	}

	//dhd_flow_ring_id_delete(dhdp, flowid);
	return BCME_OK;

}

static
void push_packet(dhd_pub_t *dhdp, void *incoming_pkt, uint32 pkt_len,
                 uint8 *dst_mac, uint8 *src_mac, uint16 eth_type) {
	dhd_pkt_store_t *pkt_store;
	uint32 wr_idx;
	uint32 rd_idx;
	uint8 *data_ptr;
	uint32 total_len;

	pkt_store = (dhd_pkt_store_t *)dhdp->pkt_store;

	wr_idx = pkt_store->hdr->wr_idx;
	rd_idx = pkt_store->hdr->rd_idx;

	// 1. Check if next slot is the tail (Buffer Full)
	if (((wr_idx + 1) & RING_MASK) == rd_idx) {
		return; // Drop packet or handle overflow
	}

	/* Total length = 14 bytes ethernet header + packet data */
	/* Ethernet header: 6 bytes DA + 6 bytes SA + 2 bytes EtherType */
	total_len = 14 + pkt_len;
	data_ptr = pkt_store->hdr->slots[wr_idx].data;

	/* Copy Destination MAC (6 bytes) */
	eacopy(dst_mac, data_ptr);
	data_ptr += 6;

	/* Copy Source MAC (6 bytes) */
	eacopy(src_mac, data_ptr);
	data_ptr += 6;

	/* Copy EtherType (2 bytes) - already in network byte order */
	(void)memcpy_s(data_ptr, 2, &eth_type, 2);
	data_ptr += 2;

	prhex(" *** first 20 bytes of packetdata:\n", incoming_pkt, 20);

	/* Copy packet data */
	(void)memcpy_s(data_ptr, pkt_len, incoming_pkt, pkt_len);

	/* Store total length including ethernet header */
	pkt_store->hdr->slots[wr_idx].len = total_len;

	// 3. Commit the write
	smp_wmb(); // Memory barrier: Ensure data is in RAM before head updates
	pkt_store->hdr->wr_idx = (wr_idx + 1) & RING_MASK;
}

/**
 * dhd_pkt_store_add_from_flowring - Extract and store packets from flow ring
 * @dhdp: DHD public structure pointer
 * @ring: Flow ring structure
 *
 * Extracts packets from the specified flow ring in batches and stores them
 * in the packet store buffer for consumption by hostapd.
 * Uses saved indices from pkt_store for batched operation.
 * Flowid is obtained from ring->id.
 *
 * Return: Number of packets stored in this batch, or negative error code
 */
int
dhd_pkt_store_add_from_flowring(dhd_pub_t *dhdp, void* param)
{
	msgbuf_ring_t *ring = (msgbuf_ring_t*)param;
	flow_ring_node_t *flow_ring_node;
	uint16 flowid;
	uint16 wr_idx;
	uint16 rd_idx;
	void *txp_wi_start;
	uint32 pktid;
	uint8 ifidx;
	int pkt_count = 0;
	void *pkt;
	uint8 *pkt_data;
	uint16 pkt_len;
	uint8 prio;
	dmaaddr_t pa;
	uint32 dma_len;
	dhd_pkt_store_t *pkt_store;
	hwa_txpost_cwi64_t *wi64;
	unsigned long flags;
	void *pktdata = NULL;
	unsigned long long phys_addr;
	uint32 remaining_packets;

	BCM_REFERENCE(dma_len);
	BCM_REFERENCE(ifidx);
	BCM_REFERENCE(pktid);
	BCM_REFERENCE(pa);
	BCM_REFERENCE(pkt_data);
	BCM_REFERENCE(pkt_len);
	BCM_REFERENCE(prio);
	BCM_REFERENCE(phys_addr);
	BCM_REFERENCE(pkt);

	if (!dhdp || !ring || !dhdp->pkt_store) {
		DHD_ERROR(("%s: Invalid parameters\n", __FUNCTION__));
		return BCME_BADARG;
	}

	/* Get flowid from ring */
	flowid = ring->id;

	pkt_store = (dhd_pkt_store_t *)dhdp->pkt_store;

	if (!pkt_store->initialized) {
		DHD_ERROR(("%s: Packet store not initialized\n", __FUNCTION__));
		return BCME_NOTREADY;
	}

	/* Check if waiting for consume done from previous batch */
	if (pkt_store->batch_wait_consume) {
		DHD_ERROR(("%s: Waiting for SPSC_NOTIFY_BATCH_CONSUME_DONE, "
			"cannot start new batch\n", __FUNCTION__));
		spin_unlock_irqrestore(&pkt_store->lock, flags);
		return 0;
	}

	flow_ring_node = DHD_FLOW_RING(dhdp, flowid);
	if (!flow_ring_node) {
		DHD_ERROR(("%s: Invalid flow_ring_node for flowid %u\n",
		           __FUNCTION__, flowid));
		return BCME_BADARG;
	}

	ifidx = flow_ring_node->flow_info.ifindex;

	/* Store flowid in header for consumer reference */
	pkt_store->hdr->flowid = flowid;
	smp_wmb();

	DHD_ERROR(("%s: ring->item_type[%d] at line %d\n", __FUNCTION__, ring->item_type,
		__LINE__));

	/* Initialize batch if starting new drain operation */
	if (!pkt_store->batch_in_progress) {
		/* Get current ring indices - save as drain start reference */
		if (DMA_INDX_ENAB(dhdp->dma_h2d_ring_upd_support))
			wr_idx = dhd_prot_dma_indx_get(dhdp, H2D_DMA_INDX_WR_UPD, ring->id);
		else
			wr_idx = ring->wr;

		if (DMA_INDX_ENAB(dhdp->dma_d2h_ring_upd_support))
			rd_idx = dhd_prot_dma_indx_get(dhdp, H2D_DMA_INDX_RD_UPD, ring->id);
		else
			rd_idx = ring->rd;

		/* Check if ring is empty */
		if (rd_idx == wr_idx) {
			DHD_ERROR(("%s: Flowring is EMPTY (rd_idx == wr_idx == %d)\n",
				__FUNCTION__, rd_idx));
			spin_unlock_irqrestore(&pkt_store->lock, flags);
			return 0;
		}

		/* Save drain start indices - these remain fixed for entire drain */
		pkt_store->drain_start_rd_idx = rd_idx;
		pkt_store->drain_start_wr_idx = wr_idx;
		pkt_store->batch_current_rd_idx = rd_idx;
		pkt_store->batch_count = 0;
		pkt_store->batch_in_progress = TRUE;
		pkt_store->active_ring = ring;

		if (wr_idx >= rd_idx) {
			pkt_store->total_packets_to_drain = wr_idx - rd_idx;
		} else {
			/* Wraparound case: packets from rd_idx to ring_max + packets from 0 to
			 * wr_idx
			 */
			pkt_store->total_packets_to_drain = (ring->max_items - rd_idx) + wr_idx;
		}
		pkt_store->total_packets_drained = 0;  /* Reset total drained counter */
		pkt_store->total_batches_processed = 0; /* Reset batch counter */

		DHD_ERROR(("%s: Starting NEW DRAIN - ring max=%d drain_start_rd=%d "
			"drain_start_wr=%d (total=%d pkts)\n",
			__FUNCTION__, ring->max_items, rd_idx, wr_idx,
			pkt_store->total_packets_to_drain));
	} else {
		/* Resume from where we left off */
		rd_idx = pkt_store->batch_current_rd_idx;
		wr_idx = pkt_store->drain_start_wr_idx;

		DHD_ERROR(("%s: Resuming batch #%d - current_rd=%d drain_start_wr=%d "
			"batch_count=%d total_drained=%d/%d\n", __FUNCTION__,
			pkt_store->total_batches_processed + 1, rd_idx, wr_idx,
			pkt_store->batch_count,	pkt_store->total_packets_drained,
			pkt_store->total_packets_to_drain));
	}

	remaining_packets = pkt_store->total_packets_to_drain - pkt_store->total_packets_drained;

	/* Process packets in batches - FIXED termination condition */
	while (remaining_packets > 0 && pkt_store->batch_count < DHD_PKT_STORE_BATCH_SIZE) {
		uint8 dst_mac[6], src_mac[6];
		uint16 eth_type;
		uint32 word4, word5, word6, word7;
		uint16 data_len;

		//DHD_ERROR(("%s: Reading from rd_idx = %d\n", __FUNCTION__, rd_idx));
		txp_wi_start = ((char *)DHD_RING_BGN_VA(ring) +  (rd_idx * ring->item_size));
		wi64 = (hwa_txpost_cwi64_t *)txp_wi_start;
		/* Extract packet ID based on work item type */
		switch (ring->item_type) {
			case MSGBUF_WI_CWI64:
			{
				wi64 = (hwa_txpost_cwi64_t *)txp_wi_start;
				break;
			}
		}

		/* Lock for producer side (DHD) */
		spin_lock_irqsave(&pkt_store->lock, flags);

		PHYSADDRTOULONG(wi64->data_buf_haddr64, phys_addr);
		phys_addr = ((phys_addr_t)wi64->data_buf_haddr64.hiaddr << 32) |
		     wi64->data_buf_haddr64.loaddr;

		/* Extract packet length from word 1 */
		data_len = (wi64->u32[1] & 0xffff0000) >> 16;
		/* Extract MAC addresses and EtherType from words 4, 5, 6, 7 */
		word4 = ltoh32(wi64->u32[4]);  /* Convert to host byte order */
		word5 = ltoh32(wi64->u32[5]);
		word6 = ltoh32(wi64->u32[6]);
		word7 = ltoh32(wi64->u32[7]);

		/* Extract Destination MAC from word 4 and lower 2 bytes of word 5 */
		/* word4: DA[0-3], word5: DA[4-5] in lower 2 bytes */
		dst_mac[0] = (word4 >> 0) & 0xFF;
		dst_mac[1] = (word4 >> 8) & 0xFF;
		dst_mac[2] = (word4 >> 16) & 0xFF;
		dst_mac[3] = (word4 >> 24) & 0xFF;
		dst_mac[4] = (word5 >> 0) & 0xFF;
		dst_mac[5] = (word5 >> 8) & 0xFF;

		/* Extract Source MAC from upper 2 bytes of word 5 and word 6 */
		/* word5: SA[0-1] in upper 2 bytes, word6: SA[2-5] */
		src_mac[0] = (word5 >> 16) & 0xFF;
		src_mac[1] = (word5 >> 24) & 0xFF;
		src_mac[2] = (word6 >> 0) & 0xFF;
		src_mac[3] = (word6 >> 8) & 0xFF;
		src_mac[4] = (word6 >> 16) & 0xFF;
		src_mac[5] = (word6 >> 24) & 0xFF;

		/* Extract EtherType from lower 2 bytes of word 7 */
		/* word7: EtherType in lower 2 bytes */
		eth_type = hton16((word7 >> 0) & 0xFFFF);  /* Convert to network byte order */
		pktdata = PHYS_TO_VIRT((void*)phys_addr);
		push_packet(dhdp, pktdata, data_len, dst_mac, src_mac, eth_type);

		rd_idx++;
		if (rd_idx >= ring->max_items) {
			rd_idx = 0;  /* Wrap around to beginning of ring */
		}

		pkt_store->batch_count++;
		pkt_store->total_packets_drained++;
		pkt_count++;

		/* Update statistics */
		pkt_store->hdr->pkt_cnt++;

		spin_unlock_irqrestore(&pkt_store->lock, flags);

		/* Update remaining packets count */
		remaining_packets = pkt_store->total_packets_to_drain -
					pkt_store->total_packets_drained;
	}

	/* Update current rd_idx based on this execution */
	pkt_store->batch_current_rd_idx = rd_idx;

	/* Check completion conditions */
	if (pkt_store->batch_count >= DHD_PKT_STORE_BATCH_SIZE) {
		/* Batch complete - wait for hostapd to consume */
		pkt_store->total_batches_processed++; /* Increment batch counter */

		DHD_ERROR(("%s: Batch complete (%d pkts), total_drained=%d/%d, "
			"batch #%d, waiting for consume done\n", __FUNCTION__,
			pkt_store->batch_count, pkt_store->total_packets_drained,
			pkt_store->total_packets_to_drain, pkt_store->total_batches_processed));

		pkt_store->batch_wait_consume = TRUE;

#ifdef WL_CFG80211
		/* Notify user-space that batch is ready */
		dhd_send_uhr_event(dhdp, UHR_EVENT_BATCH_READY, flowid,
			pkt_store->batch_count, BCME_OK);
#endif /* WL_CFG80211 */

	} else if (pkt_store->total_packets_drained >= pkt_store->total_packets_to_drain) {
		/* INFINITE LOOP FIX: All packets drained based on total count */
		DHD_ERROR(("%s: DRAIN COMPLETE - initial_rd=%d initial_wr=%d "
			"total_packets=%d batches_processed=%d packets_drained=%d\n",
			__FUNCTION__, pkt_store->drain_start_rd_idx, pkt_store->drain_start_wr_idx,
			pkt_store->total_packets_to_drain, pkt_store->total_batches_processed,
			pkt_store->total_packets_drained));

		/* Reset batch state */
		pkt_store->batch_in_progress = FALSE;
		pkt_store->batch_count = 0;
		pkt_store->total_packets_drained = 0;
		pkt_store->total_packets_to_drain = 0;
		pkt_store->total_batches_processed = 0;
		pkt_store->active_ring = NULL;

#ifdef WL_CFG80211
		/* Final notification to user-space - all drain done */
		dhd_send_uhr_event(dhdp, UHR_EVENT_BATCH_STOPPED, flowid,
			pkt_store->total_packets_drained, BCME_OK);
#endif /* WL_CFG80211 */
	}

	DHD_ERROR(("%s: Returning %d packets processed, total progress: %d/%d, "
		"batches processed: %d\n", __FUNCTION__, pkt_count,
		pkt_store->total_packets_drained, pkt_store->total_packets_to_drain,
		pkt_store->total_batches_processed));

	return pkt_count;
}
#endif /* DHD_11BN_SBT_PKT_DRAIN */
