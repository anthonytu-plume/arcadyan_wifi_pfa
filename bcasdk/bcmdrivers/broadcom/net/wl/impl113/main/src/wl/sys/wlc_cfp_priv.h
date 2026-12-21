/*
 * Cached Flow Processing module internal header file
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
 * $Id: wlc_cfp_priv.h 879349 2026-09-21 08:19:32Z $
 */

#ifndef _WLC_CFP_PRIV_H_
#define _WLC_CFP_PRIV_H_
#include <wlc_types.h>
#include <wlc_cfp.h>
#include <wlc_key.h>

/** SCB CFP Utility Macros */
/** SCB CFP Accessors given an SCB. Use these Accessors! */
#define SCB_CFP_FLAGS(scb)			(scb)->crit.cfp_flags
#define SCB_CFP_AMSDU_CUBBY(scb)		(scb)->crit.scb_amsdu
#define SCB_CFP_KEY(scb)			(scb)->crit.key
#define SCB_CFP_IV_LEN(scb)			(scb)->crit.iv_len
#define SCB_CFP_ICV_LEN(scb)			(scb)->crit.icv_len

/** SCB CFP STATS Accessors */
#define SCB_CFP_PKT_CNT(txflow)			(txflow)->cfp_pkt_cnt
#define SCB_CFP_MUPKT_CNT(txflow)		(txflow)->cfp_mupkt_cnt
#define SCB_CFP_TX_LEGACYPKT_CNT(txflow)	(txflow)->cfp_tx_legacypkt_cnt
#define SCB_CFP_RX_CHAINED_CNT(rxflow)		(rxflow)->cfp_rx_chained_pktcnt
#define SCB_CFP_RX_UN_CHAINED_CNT(rxflow)	(rxflow)->cfp_rx_un_chained_pktcnt
#if defined(BCM_SPC_RX) || defined(BCM_WKB)
#define SCB_CFP_RX_SPC_CNT(rxflow)		(rxflow)->cfp_rx_spc_cnt
#define SCB_CFP_RX_SPC_DETRANSFORM_CNT(rxflow)	(rxflow)->cfp_rx_spc_detransform_cnt
#endif /* BCM_SPC_RX || BCM_WKB */
#define SCB_CFP_CQ_BLK_CNT(txflow)		(txflow)->cfp_cq_block_cnt

/** SCB CFP TCB Accessors */
#define SCB_CFP_TCB_STATE(txflow)		(txflow)->cfp_state

/** SCB CFP RCB Accessors */
#define SCB_CFP_RCB_STATE(rxflow)		(rxflow)->cfp_state
#define SCB_CFP_RCB_DLL_NODE(scb)		(&((scb)->cfp_rx_node))
#define SCB_CFP_RCB_NODE_IS_PENDING(scb)	(scb)->crit.cfp_rx_pending
#define SCB_CFP_RCB_CHAINEDQ(rxflow)		(rxflow)->cfp_chained_spktq

#define SCB_CFP_RX_PRIO_BITMAP(scb)		(scb)->crit.cfp_rx_prio_bitmap
#define SCB_CFP_RX_PRIO_CNT(scb)		(scb)->crit.cfp_rx_prio_cnt
#define SCB_CFP_RX_PRIO_LIST(scb, idx)		((scb)->crit.cfp_rx_prio[idx])
#define SCB_CFP_RX_PRIO_LIST_ADD(scb, prio)	\
	({ \
		ASSERT(SCB_CFP_RX_PRIO_CNT(scb) < NUMPRIO); \
		SCB_CFP_RX_PRIO_LIST((scb), SCB_CFP_RX_PRIO_CNT(scb)) = prio; \
		SCB_CFP_RX_PRIO_CNT(scb)++; \
		SCB_CFP_RX_PRIO_BITMAP(scb) |= (1 << prio); \
	})

/**
 * TCB State Management ; Current states available are
 * 1. AMPDU initiator
 * 2. TX Cache
 * 3. SCB CFP Pause
 * 4. DATA Fifo Block
 */
#define SCB_CFP_TCB_INI		0x01		/* Bit position in state for ini */
#define SCB_CFP_TCB_CACHE	0x02		/* Bit position in state for cache */
#define SCB_CFP_TCB_PAUSED	0x04		/* Bit position in state for paused state
						 * This could be any used as a generic way
						 * to suspend CFP flow operation for a scb
						 * from any layer or from user
						 */
#define SCB_CFP_TCB_INIT_STATE	(SCB_CFP_TCB_CACHE | SCB_CFP_TCB_INI)

/**
 * Check if cache valid for cfp
 * Check on any prio [0 .. 7] since cache state is common across all prio
 */
#define SCB_CFP_TCB_SET_CACHE(txflow, valid) \
	({ \
		uint8 state = SCB_CFP_TCB_STATE(txflow) & ~SCB_CFP_TCB_CACHE; \
		uint8 cache_bit = (valid) ? 0 : SCB_CFP_TCB_CACHE; \
		SCB_CFP_TCB_STATE(txflow) = state | cache_bit; \
	})
#define SCB_CFP_TCB_IS_CACHE_VALID(txflow) \
	((SCB_CFP_TCB_STATE(txflow) & SCB_CFP_TCB_CACHE) == 0)

#define SCB_CFP_TCB_SET_PAUSE(txflow, pause) \
	({ \
		uint8 state = SCB_CFP_TCB_STATE(txflow) & ~SCB_CFP_TCB_PAUSED; \
		uint8 pause_bit = (pause) ? SCB_CFP_TCB_PAUSED : 0; \
		SCB_CFP_TCB_STATE(txflow) = state | pause_bit; \
	})

/* Ini Updates */
#define SCB_CFP_TCB_SET_INI_VALID(txflow) \
	({ \
		SCB_CFP_TCB_STATE(txflow) &= ~SCB_CFP_TCB_INI; \
	})
#define SCB_CFP_TCB_SET_INI_INVALID(txflow) \
	({ \
		SCB_CFP_TCB_STATE(txflow) |= SCB_CFP_TCB_INI; \
	})
#define SCB_CFP_TCB_IS_INI_VALID(txflow) \
	((SCB_CFP_TCB_STATE(txflow) & SCB_CFP_TCB_INI) == 0)

/** Various states of a Cached Flow Processing Transmit Control Block */
typedef enum wlc_cfp_cubby_tcb_state {
	CFP_TCB_STATE_ESTABLISHED = 0,
	CFP_TCB_STATE_NEW = (SCB_CFP_TCB_CACHE | SCB_CFP_TCB_INI),
	CFP_TCB_STATE_LAST
} wlc_cfp_cubby_tcb_state_t;

/* TCB EST state */
#define SCB_CFP_TCB_IS_EST(txflow) \
	((SCB_CFP_TCB_STATE(txflow) == CFP_TCB_STATE_ESTABLISHED))

/**
 * RCB STATE MANAGEMENT
 * Available states for RCB is as follows
 * 1. Responder available
 */
#define SCB_CFP_RCB_RESPONDER	0x1		/* Bit position in state for resp */
#define SCB_CFP_RCB_INIT_STATE	SCB_CFP_RCB_RESPONDER

/* Responder Updates */
#define SCB_CFP_RCB_SET_RESP_VALID(rxflow) \
	SCB_CFP_RCB_STATE(rxflow) &= (~SCB_CFP_RCB_RESPONDER)
#define SCB_CFP_RCB_SET_RESP_INVALID(rxflow) \
	SCB_CFP_RCB_STATE(rxflow) |= (SCB_CFP_RCB_RESPONDER)

/** Various states of a Cached Flow Processing Recieve Control Block */
typedef enum wlc_cfp_cubby_rcb_state {
	CFP_RCB_STATE_ESTABLISHED = 0,
	CFP_RCB_STATE_NEW = (SCB_CFP_RCB_RESPONDER),
	CFP_RCB_STATE_LAST
} wlc_cfp_cubby_rcb_state_t;

/* RCB Established state */
#define SCB_CFP_RCB_IS_EST(rxflow) \
	((SCB_CFP_RCB_STATE(rxflow)) == CFP_RCB_STATE_ESTABLISHED)

/**
 * SCB CFP flag definitions
 * to remain private to wlc_cfp.c  for various state management
 */
#define SCB_CFP_FLAGS_TX_ENABLE		0x0001	/* CFP TX capable scb cubby */
#define SCB_CFP_FLAGS_RX_ENABLE		0x0002	/* CFP TX capable scb cubby */

/* CFP TX capable flow */
#define SCB_CFP_TX_ENABLE(scb)		\
		((SCB_CFP_FLAGS(scb)) |= SCB_CFP_FLAGS_TX_ENABLE)
#define SCB_CFP_TX_DISABLE(scb)		\
		((SCB_CFP_FLAGS(scb)) &= (~SCB_CFP_FLAGS_TX_ENABLE))
#define	SCB_CFP_TX_ENABLED(scb)		\
		((scb) ? ((SCB_CFP_FLAGS(scb)) & (SCB_CFP_FLAGS_TX_ENABLE)) : FALSE)

/* CFP RX capable flow */
#define SCB_CFP_RX_ENABLE(scb)		\
		((SCB_CFP_FLAGS(scb)) |= SCB_CFP_FLAGS_RX_ENABLE)
#define SCB_CFP_RX_DISABLE(scb)		\
		((SCB_CFP_FLAGS(scb)) &= (~SCB_CFP_FLAGS_RX_ENABLE))
#define	SCB_CFP_RX_ENABLED(scb)		\
		((scb) ? ((SCB_CFP_FLAGS(scb)) & (SCB_CFP_FLAGS_RX_ENABLE)) : FALSE)

typedef enum {
	CFP_AMSDU,	/* amsdu */
	CFP_NAMSDU,	/* non-amsdu */
	CFP_AMSDU_NA,	/* unknown, not applicable */
} amsdu_type_t;

/* CFP Rx binning queue */
typedef struct cfp_rcb_bin {
	dll_t	node;			/** Manage a list of bins in the freelist */
	struct spktq	chainedq;	/* CFP Rx queue linked to active SCB/TID flow */
} cfp_rcb_bin_t;

#define CFP_RCB_NUM_BINS_MAX	32	/* Maximum num of bins in the pool */

/** Cached Flow Processing module's private structure */
typedef struct wlc_cfp_priv {
	wlc_info_t      *wlc;       /**< Back pointer to wl */

	dll_t           rcb_pend;   /* pending list of RCBs to be processed */
	dll_t           rcb_bins;   /* Free list of RCB bins */
	void            *rcb_bins_mem;   /* RCB bins memory */
	int             rcb_num_bins;    /* Num of RCB bins */
	bool		prev_pkt_chained;
	amsdu_type_t	prev_chain_amsdu_type;
} wlc_cfp_priv_t;

/** Cached Flow Processing module */
typedef struct wlc_cfp {
	wlc_cfp_info_t info;        /**< Public exported structure */
	wlc_cfp_priv_t priv;        /**< Private structure */
} wlc_cfp_t;

#define WLC_CFP_SIZE          sizeof(wlc_cfp_t)

#define BCM_CONTAINER_OF(ptr, type, member) \
	({ \
		typeof(((type *)0)->member) *_mptr = (ptr); \
		(type *)((char *)_mptr - OFFSETOF(type, member)); \
	})

/** Cached Flow Processing module public and private structures */
#define WLC_CFP_INFO(cfp)     (&(((wlc_cfp_t *)cfp)->info))
#define WLC_CFP_PRIV(cfp)     (&(((wlc_cfp_t *)cfp)->priv))

/** Cached flow processing module private structures */
#define WLC_CFP_WLC(cfp)      WLC_CFP_PRIV(cfp)->wlc

/** Fetch CFP module pointer from pointer to module's public structure. */
#define WLC_CFP(cfp_info) \
	({ \
		struct wlc_cfp *cfp_module = \
		    (struct wlc_cfp *)BCM_CONTAINER_OF((cfp_info), wlc_cfp_t, info); \
		cfp_module; \
	})

/** Pending RCB list */
#define CFP_RCB_PEND_LIST(cfp)		(&((cfp)->rcb_pend))
/** RCB BINS free list */
#define CFP_RCB_BINS_LIST(cfp)		(&((cfp)->rcb_bins))

#endif /* _WLC_CFP_PRIV_H_ */
