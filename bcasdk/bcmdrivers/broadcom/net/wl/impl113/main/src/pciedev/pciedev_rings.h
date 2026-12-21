/*
 * PCIEDEV iomsg data structures and macro definitions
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
 * $Id$
 */

#ifndef _pciedev_rings_h_
#define _pciedev_rings_h_

#include <typedefs.h>
#include <osl.h>
#include <d11_cfg.h>

/**
 * State of a H2D consumer or D2H producer in dongle.
 *
 * Common structure used for both common rings and dynamic rings. Most fields
 * in the structure pertain to the H2D dynamic ring, aka Tx Post flow ring.
 *
 * lcl_buf or cir_buf may be used for managing local storage for mem2mem DMA
 * transfer of work items from the host.
 */
typedef struct msgring_cmn_s
{
	uint16		init:1;		/* msgring init */
	uint16		curr_phase:1;	/* current init phase */
	uint16		category:1;	/* msgring or flowring */
	uint16		bcmc:1;		/* bcmc flowring */
	uint16		ringid:12;	/* ring id */
	uint8		flowring_type;	/* flowring_type */
#ifdef HWA_PKTPGR_PACKING_N_WI
	uint8		aggsf;		/* max aggsf per MPDU which contruct by HWA */
#else
	uint8		pad;		/* for WiFi8 */
#endif
	pcie_rw_index_t *wr_ptr; /**< into array of WR indices, maybe shared */
	pcie_rw_index_t *rd_ptr; /**< into array of RD indices, maybe shared */
	pcie_rw_index_t	wr_peeked;
	uint16		wr_pending;
	uint16		fetch_ptr;	/**< flow fetch pointer */
} msgring_cmn_t;

struct lcl_buf_pool;
typedef struct lcl_buf_pool lcl_buf_pool_t;

typedef struct msgring_s
{
	msgring_cmn_t	cmn;	/**< ring common structure, must be the first */
	pcie_ipc_ring_mem_t	*pcie_ipc_ring_mem; /**< ptr into PCIE IPC ring_mem */
	uint16		work_item_fetch_limit;	/* Limit work item fetch: */
	bool		paused;
	uint8		status;	/**< dynamic ring status */
	lcl_buf_pool_t	*buf_pool;	/**< local buffer pool */
#ifdef H2D_CHECK_SEQNUM
	uint32		h2d_seqnum;
#endif /* H2D_CHECK_SEQNUM */
} msgring_t;

typedef struct flowring_s
{
	msgring_cmn_t	cmn;	/**< ring common structure, must be the first */

	dll_t		node;		/* Double link list to next flowring */

	/* flow_info_t */
	uint8		sa[ETHER_ADDR_LEN];
	uint8		da[ETHER_ADDR_LEN];
	uint8		tid_ac;
	uint8		ifindex;
	uint16		status;

	uint16		scb_flowid;
	uint16		pktinflight;

	/** Store for request id if we are going to send responses later */
	uint32		request_id;

	uint16		d2h_q_txs_pending;
	uint16		delete_idx;	/**< fast delete ring rd idx */
	/* sqs_counters variable defined uncoditionally so that related access */
	/* functions and macros compile regardsless where the counters actaually are */
	sqs_virt_q_t	sqs_q;
} flowring_t;

extern pcie_ipc_ring_mem_t *g_flowring_ipc_ring_mem;

/*
 * Macros for msgring operation
 * Use MSGBUF_XYZ macros, especially when accessing PCIE IPC structures.
 */
#define RING_INITED		1
#define RING_INIT_PHASE		1

#define RING_MSGRING		0
#define	RING_FLOWRING		1

#define MSGBUF_INITED(msgbuf)			((msgbuf)->cmn.init)
#define MSGBUF_SET_INITED(msgbuf, val)		((msgbuf)->cmn.init = val)
#define MSGBUF_CURPHASE(msgbuf)			((msgbuf)->cmn.curr_phase)
#define MSGBUF_SET_CURPHASE(msgbuf, val)	((msgbuf)->cmn.curr_phase = val)
#define MSGBUF_IS_FLOWRING(msgbuf)		((msgbuf)->cmn.category == RING_FLOWRING)
#define MSGBUF_IS_MSGRING(msgbuf)		((msgbuf)->cmn.category == RING_MSGRING)
#define MSGBUF_SET_CATEGORY(msgbuf, val)	((msgbuf)->cmn.category = val)

#define MSGBUF_BCMC(msgbuf)			((msgbuf)->cmn.bcmc)
#define MSGBUF_FLOW_TYPE(msgbuf)		((msgbuf)->cmn.flowring_type)

#ifdef HWA_PKTPGR_PACKING_N_WI
#define MSGBUF_AGGSF(msgbuf)			((msgbuf)->cmn.aggsf)
#endif

/** PCIE IPC Accessors for msgring_cmn_t::pcie_ipc_ring_mem */
static inline pcie_ipc_ring_mem_t *
get_ipc_ring_mem(msgring_cmn_t *cmn)
{
	msgring_t *ring = (msgring_t *)cmn;

	if (MSGBUF_IS_FLOWRING(ring)) {
		return g_flowring_ipc_ring_mem + cmn->ringid;
	} else {
		return ring->pcie_ipc_ring_mem;
	}
}

/* msgbuf pointer into array of PCIE IPC ring mem */
#define MSGBUF_IPC_RING_MEM(msgbuf)	(get_ipc_ring_mem(&(msgbuf)->cmn))

#define MSGBUF_IPC_RING_ID(msgbuf)  MSGBUF_IPC_RING_MEM(msgbuf)->id

/* msgbuf 64bit host address of the host resident ring buffer */
#define MSGBUF_HADDR64(msgbuf)      (MSGBUF_IPC_RING_MEM(msgbuf)->haddr64)

/* msgbuf low 32bit of host address, used in offset computations in dongle */
#define MSGBUF_BASE(msgbuf)         (HADDR64_LO(MSGBUF_HADDR64(msgbuf)))

/* item_type specifies, legacy, cwi32, cwi64, acwi32, acwi64 format usage */
#define MSGBUF_ITEM_TYPE(msgbuf)    (MSGBUF_IPC_RING_MEM(msgbuf)->item_type)

/* max number of items in the msgbuf rings (a ring may store max-1 items) */
#define MSGBUF_MAX(msgbuf)	        (MSGBUF_IPC_RING_MEM(msgbuf)->max_items)

/* length of a message (aka work item) in the msgbuf ring */
#define MSGBUF_LEN(msgbuf)	        (MSGBUF_IPC_RING_MEM(msgbuf)->item_size)
#define MSGBUF_ITEM_SIZE(msgbuf)    MSGBUF_LEN(msgbuf)

/** Fetch RD,WR pcie_rw_index_t pointers into array of indices */
/* Pointer into the array of rd indices in dongle's memory */
#define MSGBUF_RD_PTR(msgbuf)       (((msgbuf)->cmn.rd_ptr))
/* Pointer into the array of wr indices in dongle's memory */
#define MSGBUF_WR_PTR(msgbuf)       (((msgbuf)->cmn.wr_ptr))

/* RD and WR index values fetched from the PCIE IPC state */
#ifdef PCIE_HBQD
/* When PCIE_HBQD is enabled, value: 16bit:qd and 16bit:idx */
#define MSGBUF_RD(msgbuf)               (MSGBUF_RD_PTR(msgbuf)->idx)
#define MSGBUF_WR(msgbuf)               (MSGBUF_WR_PTR(msgbuf)->idx)
#define MSGBUF_QD(msgbuf)               (MSGBUF_WR_PTR(msgbuf)->qd)
#define MSGBUF_QDWR(msgbuf)             (MSGBUF_WR_PTR(msgbuf)->value)
#define MSGBUF_QDRD(msgbuf)             (MSGBUF_RD_PTR(msgbuf)->value)

/* SQS: Value of WR index since the last time vpkts were computed */
#define MSGBUF_WR_PEEKED(msgbuf)        ((msgbuf)->cmn.wr_peeked.value)
#define MSGBUF_WR_IDX_PEEKED(msgbuf)    ((msgbuf)->cmn.wr_peeked.idx)
#define MSGBUF_WR_QD_PEEKED(msgbuf)     ((msgbuf)->cmn.wr_peeked.qd)
#else /* !PCIE_HBQD */
#define MSGBUF_RD(msgbuf)               (*(MSGBUF_RD_PTR(msgbuf)))
#define MSGBUF_WR(msgbuf)               (*(MSGBUF_WR_PTR(msgbuf)))
#define MSGBUF_QD(msgbuf)		0

/* SQS: Value of WR index since the last time vpkts were computed */
#define MSGBUF_WR_PEEKED(msgbuf)        ((msgbuf)->cmn.wr_peeked)
#define MSGBUF_WR_IDX_PEEKED(msgbuf)    MSGBUF_WR_PEEKED(msgbuf)
#define MSGBUF_WR_QD_PEEKED(msgbuf)	0
#endif /* !PCIE_HBQD */

#define MSGBUF_TID(msgbuf)	((msgbuf)->tid_ac)

/** Address arithmetic in dongle is only the low 32bit address from host */

/** Miscellaneous Accessors of msgring_cmn_t (local unshared) indices */
#define MSGBUF_WR_PEND(msgbuf)      ((msgbuf)->cmn.wr_pending)
/* #define MSGBUF_RD_PEND(msgbuf) ((msgbuf)->cmn.fetch_ptr) */

/** Used to implement a sliding window in a ring */
#define MSGBUF_MODULO_IDX(msgbuf, index)   ((index) % (msgbuf)->bitmap_size)

/** Space availability macros on a msgring_t */
/* Used in H2D consumer path */
#define MSGBUF_READ_AVAIL_SPACE(msgbuf) \
	READ_AVAIL_SPACE(MSGBUF_WR(msgbuf), (msgbuf)->cmn.fetch_ptr, MSGBUF_MAX(msgbuf))

#define PCIEDEV_SCB_FLOWID_INVALID(pciedev)  ((pciedev)->scb_max_flows)
#define PCIEDEV_SCB_FLOWID_VALID(pciedev, flowid) \
	SCB_FLOWID_VALID((flowid), (pciedev)->scb_max_flows)

#if defined(BCM_BUZZZ_KPI) || defined(BCM_BUZZZ_LAT)
#define PD_BUZZZ_LOG_BUS_WR(pciedev, msgbuf, vpkts) \
	({ \
		if (vpkts && PCIEDEV_SCB_FLOWID_VALID(pciedev, \
				(msgbuf)->scb_flowid)) { \
			BUZZZ_KPI_QUE1(KPI_QUE_BUS_WR_UPD, 2, MSGBUF_WR(msgbuf), \
				msgbuf->cmn.ringid); \
			BUZZZ_KPI_LAT(KPI_QUE_BUS_WR_UPD, 2, MSGBUF_WR(msgbuf), \
				msgbuf->cmn.ringid); \
		} \
	 })
#else
#define PD_BUZZZ_LOG_BUS_WR(pciedev, msgbuf, vpkts) do { /* noop */ } while (0)
#endif /* BCM_BUZZZ_KPI) || BCM_BUZZZ_LAT */

/* If WR index changes since last peek, then new pkts have arrived */
#ifdef PCIE_HBQD
#define MSGBUF_HOST_PKTS(msgbuf) \
	({ \
		pcie_rw_index_t wr = {.value = MSGBUF_WR_PEEKED(msgbuf)}; \
		int avail = \
			NTXPACTIVE((msgbuf)->cmn.fetch_ptr, wr.idx, MSGBUF_MAX(msgbuf)); \
		avail = avail + wr.qd; \
		(avail); \
	})
/* Return virtual packet count available in the flow ring.
 * Accounting only till write peeked and not the current write
 */
#define MSGBUF_FLRNG_PKTS(msgbuf) \
	({ \
		pcie_rw_index_t wr = {.value = MSGBUF_WR_PEEKED(msgbuf)}; \
		int avail = \
			NTXPACTIVE((msgbuf)->cmn.fetch_ptr, wr.idx, MSGBUF_MAX(msgbuf)); \
		ASSERT(avail >= 0); \
		(avail); \
	})
#else /* !PCIE_HBQD */
#define MSGBUF_FLRNG_PKTS(msgbuf) \
	NTXPACTIVE((msgbuf)->cmn.fetch_ptr, MSGBUF_WR_PEEKED(msgbuf), MSGBUF_MAX(msgbuf))
#endif /* !PCIE_HBQD */

//extern uint16 msgbuf_vpkts_enq(struct dngl_bus *pciedev, flowring_t *flow_ring);

/* Used in D2H producer path */
#define MSGBUF_WRITE_SPACE_AVAIL(msgbuf) \
	WRITE_SPACE_AVAIL(MSGBUF_RD(msgbuf), MSGBUF_WR_PEND(msgbuf), MSGBUF_MAX(msgbuf))

#define MSGBUF_CHECK_WRITE_SPACE(msgbuf) \
	CHECK_WRITE_SPACE(MSGBUF_RD(msgbuf), MSGBUF_WR_PEND(msgbuf), MSGBUF_MAX(msgbuf))

#define MSGBUF_CHECK_NOWRITE_SPACE(msgbuf) \
	CHECK_NOWRITE_SPACE(MSGBUF_RD(msgbuf), MSGBUF_WR_PEND(msgbuf), MSGBUF_MAX(msgbuf))

#define FETCH_PEND_CNT(msgbuf) \
	({ \
		uint16 _pend_cnt = 0; \
		if (msgbuf->cmn.fetch_ptr >= MSGBUF_RD(msgbuf)) { \
			_pend_cnt = msgbuf->cmn.fetch_ptr - MSGBUF_RD(msgbuf); \
		} else { \
			_pend_cnt = (MSGBUF_MAX(msgbuf) - MSGBUF_RD(msgbuf)) + \
				msgbuf->cmn.fetch_ptr; \
		} \
		_pend_cnt; \
	})

#define H2D_DYNAMIC_RINGID_VALID(pciedev, ring_id) \
	((ring_id) < (pciedev)->max_h2d_rings && \
	(ring_id) >= ((pciedev)->max_h2d_rings - (pciedev)->max_h2d_dyn_rings))
#define D2H_DYNAMIC_RINGID_VALID(pciedev, ring_id) \
	((ring_id) < (pciedev)->max_d2h_rings && \
	(ring_id) >= ((pciedev)->max_d2h_rings - (pciedev)->max_d2h_dyn_rings))

#define FLOWRING_ID_VALID(pciedev, ring_id) \
	((ring_id) >= BCMPCIE_H2D_MSGRING_TXFLOW_IDX_START && \
	(ring_id) < (pciedev)->max_submitrings)

#endif /* _pciedev_rings_h_ */
