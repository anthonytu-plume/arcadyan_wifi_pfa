/*
 * HWSPC library routines for BUS and MAC facing blocks.
 *
 * Block level management:
 *
 * Each block needs to implement an attach, detach, init and fini handler.
 * A split in "attach" and "init" phase allows reclaimation of attach text
 * segment and permits an intermediary stage, e.g. HWSPC (drivers) Syncs with
 * the WL_MSGBUF layer.
 * Attach phase will be followed by WL_MSGBUF handshake during which WL_MSGBUF
 * layer will convey to HWSPC various host side addresses e.g. RD and WR
 * indices arrays, and advertize its capabilities(?).
 * Blocks are enabled in init phase.
 *
 * Design Disclaimers:
 * - Used per-radio hwspc_dev_t.
 * - Defaults to HWSPC/HWA-4.0 support, in particular WI (CWI64) formats.
 *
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
 * $Id: $
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 */
#ifndef _HWSPC_LIB_H
#define _HWSPC_LIB_H

// Platform RTE Header
#include <osl.h>
#include <bcm_ring.h>

// HWSPC Device Driver Headers
#include <hwspc_export.h>
#include <hwspc_regs.h>
#include <hwspc_defs.h>
#include <hwspc_intr.h>

// 802.11 UpperMAC Headers
#include <sbhnddma.h>
#include <d11_hc_hin.h>

#ifdef BCMMLC
#include <mlc_export.h>
#endif /* BCMMLC */
#ifdef HWSPC_MLO_BUILD
#include <mlc_lib.h>
#endif /* HWSPC_MLO_BUILD */
#include <hwa_common.h>

// 802.3 Facing Headers
#include <bcmmsgbuf.h>
#include <linux/wkbuff_prefetch.h>

/* 6721A0 HWSPC VLSI v4.0 + Device Driver TOB(0x0000) Rel6.2(0x0602) */
#define HWSPC_DRIVER_VERSION        0x04000602  /* 0x04 0x00 0x0602 4.0.602 */

// HW Coherency support
#define HWSPC_SW_COHERENCY          (0U)        // SW coherency model
#define HWSPC_HW_COHERENCY          (1U)        // HW coherency model

// Addressing scheme: Do not change below values
#define HWSPC_64BIT_ADDRESSING      (0U)        // 64bit addressing scheme
#define HWSPC_32BIT_ADDRESSING      (1U)        // 32bit addressing scheme

#define HWSPC_SUPPORTED_COREREV	     142

/*
 * -----------------------------------------------------------------------------
 * Section: Common macros and helper utilities
 * -----------------------------------------------------------------------------
 */

// Compute an element index, given a table base and an element pointer
#define HWSPC_TABLE_INDX(_type_, _base_, _elem_) \
	((int)(((_type_ *)(_elem_)) - ((_type_ *)(_base_))))

// Compute an element pointer, given a table base and the element's index
#define HWSPC_TABLE_ELEM(_type_, _base_, _index_) \
	(((_type_ *)(_base_)) + (_index_))

// Compute an element address, given a table base and the element's index
#define HWSPC_TABLE_ADDR(_type_, _base_, _index_) \
	((_base_) + ((_index_) * sizeof(_type_)))

/*
 * -----------------------------------------------------------------------------
 *
 * Section: hwspc_ring_t
 *
 * hwspc_ring_t abstracts a SW to/from HWSPC interface implemented as a circular
 * ring. It uses a producer consumer paradigm with read and write indices as
 * implemented in bcm_ring.h.
 *
 * Producer updates WR index and fetches RD index from consumer context.
 * Consumer updates RD index and fetches WR index from producer context.
 *
 * Producer or Consumer may be HWSPC depending on H2S and S2H ring direction,
 * respectively. HWSPC maintains its local RD and WR index in registers, that SW
 * needs to fetch or flush.
 *
 * Get and Put APIs are provided to fetch and flush a HW register respectively.
 * These APIs allow SW to sync up with a HWSPC managed (register based) RD or WR
 * index. In the S2H direction, as a producer, SW gets the RD index from a HW
 * register and puts the WR index to a HW register. In the H2S direction, SW as
 * a consumer, gets the WR index from a HW register and puts its RD index to HW.
 *
 * Each hwspc_ring, maintains a local bcm_ring state and is initialized with the
 * locations of the HW RD and WR registers, the ring memory base and depth and
 * debug info.
 *
 * Design Note:
 * hwspc_ring_prod_upd() allows the caller to commit the WR index to HWSPC.
 * hwspc_ring_cons_upd() does not allow the caller to commit RD index.
 * An explicit invocation of hwspc_ring_cons_put() is required.
 *
 * -----------------------------------------------------------------------------
 */

#define HWSPC_RING_DEBUG                // Enable HWSPC_RING debug support
#if defined(HWSPC_RING_DEBUG)
#define HWSPC_RING_ASSERT(exp)      ASSERT(exp)
#else  /* ! HWSPC_RING_DEBUG */
#define HWSPC_RING_ASSERT(exp)      HWSPC_NOOP
#endif /* ! HWSPC_RING_DEBUG */

// SPC IPC: List of all circular ring interfaces between SW and HWSPC.
typedef enum hwspc_ring_num
{
	// SPC Request Response Messaging Rings must have RING_NUM value < 4
	HWSPC_IN_S2H_RING_NUM       = 0,    // SPC_IN S2H(Request) ring
	HWSPC_IN_H2S_RING_NUM       = 1,    // SPC_IN H2S(Response) ring
	HWSPC_OUT_S2H_RING_NUM      = 2,    // SPC_OUT S2H(Request) ring
	HWSPC_OUT_H2S_RING_NUM      = 3,    // SPC_OUT H2S(Response) ring

	HWSPC_MSG_RING_NUM_MAX      = 4,    // Total number of SPC Message rings

	// Miscellaneous circular rings facing D3 and D11 blocks
	HWSPC_RXPOST_H2D_RING_NUM   = 4,    // Host->Dev(1a): RxPost WorkItems
	HWSPC_RXFIFO_H2S_RING_NUM   = 5,    // 1b self-maintained "D11BDEST"

	HWSPC_RXCPLE_D2H_RING_NUM   = 6,    // Dev(2b)->Host: Cmpl Entry Desc ring
	HWSPC_TXCPLE_D2H_RING_NUM   = 7,    // Dev(4b)->Host: Cmpl Entry Desc ring

	HWSPC_ALL_RING_NUM_MAX      = 8     // 5 bit ring_num: hence < 31
} hwspc_ring_num_t;

// 16-bit hwspc_ring_id encodes: encodeing a ring number, direction and HWSPC block
typedef union hwspc_ring_id
{
	uint16 u16;                         // 16bit hwspc_ring_id
	struct {
		uint16 ring_num         : 5;    // hwspc_ring_num_t lsb5
		uint16 ring_dir         : 3;    // S2H or H2S
		uint16 block_id         : 8;    // HWSPC block id
	};
} hwspc_ring_id_t;

// Encode/Decode macros for a hwspc_ring_id
#define HWSPC_RING_NUM_SHIFT    0
#define HWSPC_RING_NUM_MASK     (0x1f << HWSPC_RING_NUM_SHIFT)
#define HWSPC_RING_DIR_SHIFT    5
#define HWSPC_RING_DIR_MASK     (0x7 << HWSPC_RING_DIR_SHIFT)
#define HWSPC_BLOCK_ID_SHIFT    8
#define HWSPC_BLOCK_ID_MASK     (0xff << HWSPC_BLOCK_ID_SHIFT)

#define HWSPC_RING_ID(block_id, ring_dir, ring_num) \
	(((block_id) << HWSPC_BLOCK_ID_SHIFT) \
	| (((ring_dir) << HWSPC_RING_DIR_SHIFT) & HWSPC_RING_DIR_MASK) \
	| (((ring_num) << HWSPC_RING_NUM_SHIFT) & HWSPC_RING_NUM_MASK))

// Miscellaneous macros
#define HWSPC_RING_NULL         ((hwspc_ring_t *)NULL)
#define HWSPC_RING_NAME_SIZE    4
#define HWSPC_RING_STATE(hwspc_ring)    (&((hwspc_ring)->state))

// hwspc_ring object to implement an interface between HWSPC and SW
typedef struct hwspc_ring               // Producer/Consumer circular ring
{
	bcm_ring_t          state;          // SW context: read and write state
	hwspc_reg_addr_t    reg_wr;         // HW context: write register H2S ring
	hwspc_reg_addr_t    reg_rd;         // HW context: read register S2H ring
	int                 read_hw;        // SW context: cached HW read pointer

	void                *memory;        // (Virtual) memory for ring
	dma_addr64_t        paddr64;        // Physical addr of the ring memory
	uint32              alloced;        // Alloced size of the ring memory

	uint16              depth;          // ring depth: num elements in ring
	hwspc_ring_id_t     id;             // ring identifier for debug
	char                name[HWSPC_RING_NAME_SIZE]; // debug
} hwspc_ring_t;

// Locate an element of specified type in a hwspc_ring at a given index.
#define HWSPC_RING_ELEM(type, hwspc_ring, index) \
({ \
	HWSPC_RING_ASSERT((hwspc_ring) != HWSPC_RING_NULL); \
	HWSPC_RING_ASSERT((index) < ((hwspc_ring)->depth)); \
	((type*)((hwspc_ring)->memory)) + (index); \
})

// Locate the position where the next element may be produced.
#define HWSPC_RING_PROD_ELEM(type, hwspc_ring) \
({ \
	HWSPC_RING_ASSERT((hwspc_ring) != HWSPC_RING_NULL); \
	HWSPC_RING_ELEM(type, (hwspc_ring), (hwspc_ring)->state.write); \
})

// Locate the position from where the next element may be consumed
#define HWSPC_RING_CONS_ELEM(type, hwspc_ring) \
({ \
	HWSPC_RING_ASSERT((hwspc_ring) != HWSPC_RING_NULL); \
	HWSPC_RING_ELEM(type, (hwspc_ring), (hwspc_ring)->state.read); \
})

/* Lazy timer/count configuration for HWSPC in MPDU mode */
#define HWSPC_TIMER_CTRL_TIMERCNT_LAZY_CNT_MPDU		5
#define HWSPC_TIMER_CTRL_TIMERCNT_TIMER_MPDU		90

// Exported HWSPC Ring API

// Ring construction, destruction and debug dump
void    hwspc_ring_init(hwspc_dev_t *dev, hwspc_ring_t *ring, const char *name,
	uint8 block_id, uint8 ring_dir, uint8 ring_num, uint16 depth,
	void *memory, dma_addr64_t pa, uint32 alloced,
	hwspc_reg_addr_t reg_wr, hwspc_reg_addr_t reg_rd);
void    hwspc_ring_fini(hwspc_dev_t *dev, hwspc_ring_t *ring);
void    hwspc_ring_dump(hwspc_dev_t *dev, hwspc_ring_t *ring, struct bcmstrbuf *b,
	const char *prefix);

// SW is producer and HWSPC is consumer in a S2H direction ring
// Flush WR to HWSPC
static INLINE void hwspc_ring_prod_put(hwspc_dev_t *dev, hwspc_ring_t *s2h_ring);
// Fetch RD from HWSPC
static INLINE void hwspc_ring_prod_get(hwspc_dev_t *dev, hwspc_ring_t *s2h_ring);
// Produce elements
static INLINE void hwspc_ring_prod_upd(hwspc_dev_t *dev, hwspc_ring_t *s2h_ring,
	const uint16 items, const bool commit);

// SW is consumer and HWSPC is producer in a H2S direction ring
// Flush RD to HWSPC
static INLINE void hwspc_ring_cons_put(hwspc_dev_t *dev, hwspc_ring_t *h2s_ring);
// Fetch WR from HWSPC
static INLINE void hwspc_ring_cons_get(hwspc_dev_t *dev, hwspc_ring_t *h2s_ring);
// Consume 1 element
static INLINE int  hwspc_ring_cons_upd(hwspc_ring_t *h2s_ring);

// SW tests whether elements are available for consumption in a H2S ring
static INLINE bool hwspc_ring_is_empty(hwspc_ring_t *h2s_ring);
// SW tests whether space is available for production of elements in a S2H ring
static INLINE bool hwspc_ring_is_full(hwspc_dev_t *dev, hwspc_ring_t *s2h_ring);
// Given a S2H ring, SW checks whether work is available
static INLINE bool hwspc_ring_is_cons_all(hwspc_dev_t *dev, hwspc_ring_t *s2h_ring);
// Given a H2S ring, SW checks how many availables.
static INLINE int hwspc_ring_cons_avail(hwspc_ring_t *h2s_ring);

static INLINE void hwspc_ring_next_index(int *index, int ring_size);

static INLINE void // Given a S2H ring, SW flushes WR index to HWSPC
hwspc_ring_prod_put(hwspc_dev_t *dev, hwspc_ring_t *s2h_ring)
{
	HWSPC_RING_ASSERT(s2h_ring != HWSPC_RING_NULL);
	HWSPC_RING_ASSERT(s2h_ring->reg_wr != NULL);
	HWSPC_WR_REG_ADDR(dev, s2h_ring->name,  // flush WR index from SW local state to HWSPC
		s2h_ring->reg_wr, HWSPC_RING_STATE(s2h_ring)->write);
}

static INLINE void // Given a S2H ring, SW fetches RD index from HWSPC
hwspc_ring_prod_get(hwspc_dev_t *dev, hwspc_ring_t *s2h_ring)
{
	HWSPC_RING_ASSERT(s2h_ring != HWSPC_RING_NULL);
	HWSPC_RING_ASSERT(s2h_ring->reg_rd != NULL);
	//HWSPC_RING_STATE(s2h_ring)->read =  // fetch HWSPC RD index into SW local state
	//	HWSPC_RD_REG_ADDR(dev, s2h_ring->name, s2h_ring->reg_rd);
	/* read index is updated after SW processing the response */
	s2h_ring->read_hw = HWSPC_RD_REG_ADDR(dev, s2h_ring->name, s2h_ring->reg_rd);
}

static INLINE void // Produce elements into a ring, and commit WR index to HWSPC
hwspc_ring_prod_upd(hwspc_dev_t *dev, hwspc_ring_t *s2h_ring, const uint16 items,
	const bool commit)
{
	HWSPC_RING_ASSERT(s2h_ring != HWSPC_RING_NULL);
	HWSPC_RING_STATE(s2h_ring)->write = (HWSPC_RING_STATE(s2h_ring)->write + items)
		                                % s2h_ring->depth;
	if (commit == TRUE) {
		// Memory barrier before posting the descriptor
		DMB();
		hwspc_ring_prod_put(dev, s2h_ring); // CAUTION: WR index register is updated!
	}
}

static INLINE void // Produce elements into a ring, and commit WR index to HWSPC
hwspc_ring_prod_replace(hwspc_dev_t *dev, hwspc_ring_t *s2h_ring, int write_index,
	const bool commit)
{
	HWSPC_RING_ASSERT(s2h_ring != HWSPC_RING_NULL);
	HWSPC_RING_STATE(s2h_ring)->write = write_index;

	if (commit == TRUE) {
		// Memory barrier before posting the descriptor
		DMB();
		hwspc_ring_prod_put(dev, s2h_ring); // CAUTION: WR index register is updated!
	}
}

// NOTE: caller need to update s2h_ring SW context
static INLINE int // Given a S2H ring, SW fetches RD index from HWSPC
hwspc_ring_prod_avail(hwspc_ring_t *s2h_ring)
{
	HWSPC_RING_ASSERT(s2h_ring != HWSPC_RING_NULL);
	return bcm_ring_prod_avail(HWSPC_RING_STATE(s2h_ring), s2h_ring->depth);
}

static INLINE void // Given a H2S ring, SW flushes RD index to HWSPC
hwspc_ring_cons_put(hwspc_dev_t *dev, hwspc_ring_t *h2s_ring)
{
	HWSPC_RING_ASSERT(h2s_ring != HWSPC_RING_NULL);
	HWSPC_RING_ASSERT(h2s_ring->reg_rd != NULL);
	HWSPC_WR_REG_ADDR(dev, h2s_ring->name,   // flush RD index from SW local state to HWSPC
	                h2s_ring->reg_rd, HWSPC_RING_STATE(h2s_ring)->read);
}

static INLINE void // Given a H2S ring, SW update user specified RD index to HWSPC
hwspc_ring_cons_put_rd(hwspc_dev_t *dev, hwspc_ring_t *h2s_ring, int read_index)
{
	HWSPC_RING_ASSERT(h2s_ring != HWSPC_RING_NULL);
	HWSPC_RING_ASSERT(h2s_ring->reg_rd != NULL);
	HWSPC_WR_REG_ADDR(dev, h2s_ring->name,   // flush RD index from SW local state to HWSPC
	                h2s_ring->reg_rd, read_index);
}

static INLINE void // Given a H2S ring, SW fetches WR index from HWSPC
hwspc_ring_cons_get(hwspc_dev_t *dev, hwspc_ring_t *h2s_ring)
{
	HWSPC_RING_ASSERT(h2s_ring != HWSPC_RING_NULL);
	HWSPC_RING_ASSERT(h2s_ring->reg_wr != NULL);
	HWSPC_RING_STATE(h2s_ring)->write = // fetch HWSPC WR index into local SW state
		HWSPC_RD_REG_ADDR(dev, h2s_ring->name, h2s_ring->reg_wr);
}

static INLINE int // Given a H2S ring, SW fetches the next element to consume
hwspc_ring_cons_upd(hwspc_ring_t *h2s_ring)
{
	HWSPC_RING_ASSERT(h2s_ring != HWSPC_RING_NULL);
	// NOTE: HWSPC's RD index is NOT updated. May return empty.
	return bcm_ring_cons(HWSPC_RING_STATE(h2s_ring), h2s_ring->depth);
}

static INLINE int // Given a H2S ring, SW fetches the next element to consume in "pend" mode
hwspc_ring_cons_pend(hwspc_ring_t *h2s_ring, int *pend_read)
{
	HWSPC_RING_ASSERT(h2s_ring != HWSPC_RING_NULL);
	// NOTE: HWSPC's RD index is NOT updated. May return empty.
	return bcm_ring_cons_pend(HWSPC_RING_STATE(h2s_ring), pend_read, h2s_ring->depth);
}

static INLINE void // Given a H2S ring, SW commit a previously pending read
hwspc_ring_cons_done(hwspc_ring_t *h2s_ring, int read_index)
{
	HWSPC_RING_ASSERT(h2s_ring != HWSPC_RING_NULL);
	bcm_ring_cons_done(HWSPC_RING_STATE(h2s_ring), read_index);
}

static INLINE void // Given a H2S ring, SW set ring in state where all elements are consumed.
hwspc_ring_cons_all(hwspc_ring_t *h2s_ring)
{
	HWSPC_RING_ASSERT(h2s_ring != HWSPC_RING_NULL);
	bcm_ring_cons_all(HWSPC_RING_STATE(h2s_ring));
}

static INLINE bool // Given a H2S ring, SW checks whether work available
hwspc_ring_is_empty(hwspc_ring_t *h2s_ring)
{
	HWSPC_RING_ASSERT(h2s_ring != HWSPC_RING_NULL);
	return bcm_ring_is_empty(HWSPC_RING_STATE(h2s_ring));
}

static INLINE bool // Given a S2H ring, SW checks whether space is available
hwspc_ring_is_full(hwspc_dev_t *dev, hwspc_ring_t *s2h_ring)
{
	HWSPC_RING_ASSERT(s2h_ring != HWSPC_RING_NULL);

	//if (bcm_ring_is_full(HWSPC_RING_STATE(s2h_ring), s2h_ring->depth)) {
	//	hwspc_ring_prod_get(dev, s2h_ring);  // lazy RD update
	//}

	return bcm_ring_is_full(HWSPC_RING_STATE(s2h_ring), s2h_ring->depth);
}

static INLINE bool // Given a S2H ring, SW checks whether work is available
hwspc_ring_is_cons_all(hwspc_dev_t *dev, hwspc_ring_t *s2h_ring)
{
	HWSPC_RING_ASSERT(s2h_ring != HWSPC_RING_NULL);

	//hwspc_ring_prod_get(dev, s2h_ring);

	return hwspc_ring_is_empty(s2h_ring);
}

// NOTE: caller need to update h2s_ring SW context
static INLINE int // Given a H2S ring, SW checks how many availables.
hwspc_ring_cons_avail(hwspc_ring_t *h2s_ring)
{
	HWSPC_RING_ASSERT(h2s_ring != HWSPC_RING_NULL);
	return bcm_ring_cons_avail(HWSPC_RING_STATE(h2s_ring), h2s_ring->depth);
}

static INLINE void
hwspc_ring_next_index(int *index, int ring_size)
{
	*index = (*index + 1) % ring_size;
}

/*
 * -----------------------------------------------------------------------------
 *
 * Section: Callback Function Registration
 *
 * HWSPC uses closed Request/Response transactions. All SPC_IN/SPC_OUT Requests
 * share the same SPC_IN/SPC_OUT Request Message Ring, whereas all Responses share
 * the same SPC_IN/SPC_OUT Response Message Ring.
 * Different Requests use different transaction commands as specified in the
 * Transaction Attributes Word. As HWSPC would echo the same Transaction
 * Attributes Word in the corresponding Responses, the registered callback
 * function can get invoked by looking up the handler[] array that maps the
 * trans_cmd id to a callback function.
 *
 * -----------------------------------------------------------------------------
 */
typedef enum hwspc_callback
{
	HWSPC_CALLBACK_NOOP     = HWSPC_TRANS_CMD_NOOP,     // 0.  System Reserved

	// RPH PktPOOL Packet List Alloc/Free
	HWSPC_CALLBACK_RPHGET   = HWSPC_TRANS_CMD_RPHGET,   // 1.  1a  DB alloc
	HWSPC_CALLBACK_RPHPUT   = HWSPC_TRANS_CMD_RPHPUT,   // 2.  1b~ DB free

	// UpLINK DATAPATH
	HWSPC_CALLBACK_RXDATA   = HWSPC_TRANS_CMD_RXDATA,   // 3.  2a~ D11 ingress
	HWSPC_CALLBACK_RXCPLE   = HWSPC_TRANS_CMD_RXCPLE,   // 4.  2b  D3  egress

	// DnLINK DATAPATH
	HWSPC_CALLBACK_TXPOST   = HWSPC_TRANS_CMD_TXPOST,   // 5.  3a  D3  ingress
	HWSPC_CALLBACK_TXFIFO   = HWSPC_TRANS_CMD_TXFIFO,   // 6.  3b  D11 egress
	HWSPC_CALLBACK_TXCPLE   = HWSPC_TRANS_CMD_TXCPLE,   // 7.  4b  D3  recycle

	// RxCPLE and TxCPLE requests without HW committing the write indices
	HWSPC_CALLBACK_RXCPLE_NOCOMMIT  = HWSPC_TRANS_CMD_RXCPLE_NOCOMMIT,  // 8.
	HWSPC_CALLBACK_TXCPLE_NOCOMMIT  = HWSPC_TRANS_CMD_TXCPLE_NOCOMMIT,  // 9.

	// END OF TRANSACTION: UpLINK SPC_IN(RxDATA), DnLINK SPC_IN(TxPOST)
	HWSPC_EOT_RXDATA,                                   // 10.  UpLINK D11 EoT
	HWSPC_EOT_TXPOST,                                   // 11.  DnLINK D3  EoT

	HWSPC_CALLBACK_MAX                                  // 12. total callbacks

} hwspc_callback_t;

#if !defined(HWSPC_SOUP_BUILD)
// When HWSPC_SOUP_BUILD is enabled, response handlers are registered via SOUP UMAC plane
typedef int (*hwspc_callback_fn_t)(void *context, hwspc_dev_t *dev,
	hwspc_message_t *rqst_msg, hwspc_message_t *resp_msg);

typedef struct hwspc_handler {
	void                *context;
	hwspc_callback_fn_t callback;
} hwspc_handler_t;

void hwspc_register(hwspc_dev_t *dev, hwspc_callback_t cb, void *cb_ctx,
	hwspc_callback_fn_t cb_fn);
#endif /* ! HWSPC_SOUP_BUILD */

/*
 * -----------------------------------------------------------------------------
 *
 * Section: HWSPC1a RxPost block
 *
 * Library of functions to manage HWSPC1a RxPost block
 * - HWSPC1a block bringup: attach, detach and init phases
 *
 * -----------------------------------------------------------------------------
 */
#if defined(HWSPC_RXPATH_BUILD)

// RXPSRC RD index update interrupt aggregation
#define HWSPC_RXPSRC_INTRAGGR_COUNT     32
#define HWSPC_RXPSRC_INTRAGGR_TMOUT     100 // usecs

struct hwspc_rxpost;

typedef struct hwspc_rxpost
{
	HWSPC_STATS_EXPR(uint32 rph_alloc_cnt);
	HWSPC_STATS_EXPR(uint32 rph_fails_cnt);

	// RxPost WI configuration
	uint16 wi_size;         // size of workitem
	uint16 wi_addr_offset;  // offset of Host RxBuffer address field in RxPost WI

	hwspc_mem_addr_t            rxpost_addr;    // AXI address of HWSPC1b RxPost memory
} hwspc_rxpost_t;

int     hwspc_rxpost_preinit(hwspc_rxpost_t *rxpost);
void    hwspc_rxpost_free(hwspc_rxpost_t *rxpost);
int     hwspc_rxpost_init(hwspc_rxpost_t *rxpost);
int     hwspc_rxpost_deinit(hwspc_rxpost_t *rxpost);
//void    hwspc_rph_reclaim(hwspc_rxpost_t *rxpost, uint32 core);
//void    hwspc_rph_reclaim_pktpgr(hwspc_rxpost_t *rxpost, uint32 core);
uint16  hwspc_rxpost_localfifo_avail_rph(hwspc_dev_t *dev);

// RxPost Write index update
void    hwspc_rxpost_wridx_update(hwspc_dev_t *dev);

#if defined(BCMDBG) || defined(HWSPC_DUMP)
void    hwspc_rxpost_dump(hwspc_rxpost_t *rxpost, struct bcmstrbuf *b, bool verbose);
#endif

/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC1b RxFill block
 *
 * Library of functions to manage HWSPC1b RxFill block
 * - HWSPC1b block bringup: attach, detach and init phases
 * - Support for freeing Host RxBuffers for posting to RxFIFO(0)
 * - Support for freeing Dongle SysMem RxBuffers for posting to RxFIFO(1)
 * - Debug support: block level, traffic status, localfifo status
 *
 * HWSPC1b Terminology used:
 *  "FREEIDXSRC" refers to RXFREE S2H Interface. SW frees Simple or Paired
 *      RxBuffers by posting the RxBuffer's index into Rx BufferManager into
 *      the S2H Interface ring. "SRC" implies HWSPC1b is destination, i.e. S2H.
 *  "D11BDEST" refers to RXFIFO H2S Interface. For each RxBuffer posted to a
 *      MAC FIFO0, HWSPC1b will post the RxBuffer's index in the Rx BufferManager
 *      into the H2S Interface ring. SW uses this ring similar to how di->rxp
 *      is used in hnddma, to save a shadow array of pointers to the packets.
 *      "DEST" implies HWSPC1b is the source of this interface, i.e. H2S.
 *
 * PCIe Full Dongle Mode Notes:
 *  - MAC FIFO0 and FIFO1 are configure for SplitHdr PCIE Full Dongle
 *  - Single S2H RxBuffer (Simple/Paired) Index Interface "FREEIDXSRC"
 *  - Single H2S RXFIFO Interface "D11BDEST"
 *
 * NIC Mode:
 *  - MAC FIFO0 only is configured
 *  - Single S2H RxBuffer (Simple/Paired) Index Interface "FREEIDXSRC"
 *  - Single H2S RXFIFO Interface "D11BDEST"
 *
 * -----------------------------------------------------------------------------
 */

// MAC FIFO0 and FIFO1 Configuration
#define HWSPC_RXFIFO_MAX                    2
#define HWSPC_RXFIFO_DESC_SIZE              sizeof(dma64dd_t)

// Number of Host RxBuffers to be reserved for SW
#define HWSPC_RPH_RESERVE_COUNT(corerev)    0
#define HWSPC_RPH_RESERVE_COUNT_MAX         255

// The max depth of free_rph prefifo
#define HWSPC_PRE_FREE_RPH_MAX              4

// S2H Free RxBuf Index ring aka "FREEIDXSRC"
#define HWSPC_RXFILL_RXFREE_DEPTH           512

// Interrupt aggregation specification for H2S and S2H ring interfaces
#define HWSPC_RXFILL_RING_INTRAGGR_COUNT    4
#define HWSPC_RXFILL_RING_INTRAGGR_TMOUT    16     // usecs

// Interrupt aggregation specification for MAC FIFOs
#define HWSPC_RXFILL_FIFO_INTRAGGR_COUNT    4
#define HWSPC_RXFILL_FIFO_INTRAGGR_TMOUT    24      // usecs

#define HWSPC_RXFILL_FIFO_MIN_THRESHOLD     256     // min FIFO fill threshold

// Alert software is FIFO depth stays below threshold for duration
#define HWSPC_RXFILL_FIFO_ALERT_THRESHOLD   64
#define HWSPC_RXFILL_FIFO_ALERT_DURATION    1000    // 1 millisec

// Lazy update of the RxFIFO RD Index
#define HWSPC_RXFILL_LAZY_RD_UPDATE         64

// Value of low threshold compared to RxPost workitem count
#define HWSPC_ALLOC_RPH_LOW_TH_MLO          4
#define HWSPC_ALLOC_RPH_LOW_TH              2

typedef struct hwspc_rxfill_config
{
	uint8 rph_size;         // Size of RxPost Host Info
	uint8 wrxh_offset;      // rph_size + 8B alignment pad for OFFSETOF(wlc_d11rxhdr_t, rxhdr)
	uint8 d11_offset;       // OFFSETOF(wlc_d11rxhdr_t, rxhdr)
	uint8 len_offset;       // offset of length field in RPH = ~0 in HWSPC-2.0
	uint8 addr_offset;      // offset of data_buf_haddr 32|64 field in RPH
	uint16 rx_size;         // maximum rx buffer size to save rxhdr
	uint16 d11b_offset;      // offset is start from base address of rxlfrag.
	uint16 d11b_length;      // len to program the MAC descriptor
} hwspc_rxfill_config_t;

typedef struct hwspc_rxfill
{
	hwspc_ring_t        rxfifo_ring[HWSPC_RX_CORES_MAX]; // H2S interface "D11BDEST"
	hwspc_ring_t        rxfree_ring[HWSPC_RX_CORES_MAX]; // S2H interface "FREEIDXSRC"

	HWSPC_STATS_EXPR(uint32 rxfree_cnt[HWSPC_RX_CORES_MAX]);
	HWSPC_STATS_EXPR(uint32 rxfifo_cnt[HWSPC_RX_CORES_MAX]);

	// MAC RxFIFOs configuration for HWSPC1b
	dma_addr64_t        fifo_addr[HWSPC_RX_CORES_MAX][HWSPC_RXFIFO_MAX];
	uint32              fifo_depth[HWSPC_RX_CORES_MAX][HWSPC_RXFIFO_MAX];
	uintptr             dmarcv_ptr[HWSPC_RX_CORES_MAX][HWSPC_RXFIFO_MAX];
	uint32              rcvptrbase[HWSPC_RX_CORES_MAX][HWSPC_RXFIFO_MAX];
	bool                inited[HWSPC_RX_CORES_MAX][HWSPC_RXFIFO_MAX];

	uint32		    resp_sdu_backlog[HWSPC_RX_CORES_MAX];

	hwspc_rxfill_config_t config;

	void                *rx_head;
	void                *rx_tail;

	// Pending rx_list to be processed in hwspc_rxfill_bmac_done
	void                *rx_pend_head;
	void                *rx_pend_tail;

	// Transaction ID tracking for pktlist accumulation
	uint8                trans_id;

	uint32              tsf_l; // TSF Low counter
	uint16              rxp_data_buf_len;    // A copy from pcie_ipc_rings

	// PageIn Rx recv histogram
	HWSPC_BCMDBG_EXPR(uint32 rx_recv_histogram[HWSPC_IN_RX_RECV_HISTOGRAM_MAX]);
#ifdef HWSPC_MLO_BUILD
	HWSPC_BCMDBG_EXPR(uint32 mlo_recv_count[HWSPC_RX_CORES_MAX]);
#endif
	/* rx error counters */
	uint32              rxgiants[HWSPC_RX_CORES_MAX]; // rx giant frames
	bool                rch_to_host;
#ifdef HWSPC_MLO_BUILD
	hwspc_mlo_rxmode_ctx_t mlo_rxmode;
#endif

#if defined(BCM_WKB_LITE)
	void			*rxpost_host_mem; // dummy host memory to test RxPost RD idx update
#endif /* BCM_WKB_LITE */
} hwspc_rxfill_t;

hwspc_rxfill_t *hwspc_rxfill_attach(hwspc_dev_t *dev);
void    hwspc_rxfill_detach(hwspc_rxfill_t *rxfill);
int     hwspc_rxfill_preinit(hwspc_rxfill_t *rxfill);
void    hwspc_rxfill_free(hwspc_rxfill_t *rxfill);

int     hwspc_rxfill_init(hwspc_rxfill_t *rxfill);
int     hwspc_rxfill_deinit(hwspc_rxfill_t *rxfill);

#if defined(BCMDBG) || defined(HWSPC_DUMP)
// Debug support for HWSPC1b block
void    hwspc_rxfill_dump(hwspc_rxfill_t *rxfill, struct bcmstrbuf *b, bool verbose, uint32 core);
#if defined(WLTEST) || defined(HWSPC_DUMP)
// Debug dump of various transfer status
#define HWSPC_RXFILL_TFRSTATUS_DEFINE(mgr) \
void hwspc_rxfill_##mgr##_tfrstatus(hwspc_rxfill_t *rxfill, uint32 core)
HWSPC_RXFILL_TFRSTATUS_DEFINE(rxpmgr);    // hwspc_rxfill_rxpmgr_tfrstatus
HWSPC_RXFILL_TFRSTATUS_DEFINE(d0mgr);     // hwspc_rxfill_d0mgr_tfrstatus
HWSPC_RXFILL_TFRSTATUS_DEFINE(d1mgr);     // hwspc_rxfill_d1mgr_tfrstatus
HWSPC_RXFILL_TFRSTATUS_DEFINE(d11bmgr);   // hwspc_rxfill_d11bmgr_tfrstatus
HWSPC_RXFILL_TFRSTATUS_DEFINE(freeidxmgr); // hwspc_rxfill_freeidxmgr_tfrstatus

// Debug dump of various localfifo configurations
#define HWSPC_RXFILL_LOCALFIFO_STATUS_DEFINE(mgr) \
void hwspc_rxfill_##mgr##_localfifo_status(hwspc_rxfill_t *rxfill, uint32 core)
HWSPC_RXFILL_LOCALFIFO_STATUS_DEFINE(rxp);
HWSPC_RXFILL_LOCALFIFO_STATUS_DEFINE(d0);
HWSPC_RXFILL_LOCALFIFO_STATUS_DEFINE(d1);
HWSPC_RXFILL_LOCALFIFO_STATUS_DEFINE(d11b);
HWSPC_RXFILL_LOCALFIFO_STATUS_DEFINE(freeidx);

// Dump the current status of RxFILL
void    hwspc_rxfill_status(hwspc_rxfill_t *rxfill, uint32 core);
#endif
#endif /* BCMDBG */

#define HWSPC_RX_CORE_IS_MAP(_core) ((_core) == 1)
#define HWSPC_RX_CORE_IS_AAP(_core) (((_core) > 1) && ((_core) < HWSPC_RX_CORES_MAX))
#define HWSPC_RX_CORE_IS_MLO(_core) (((_core) > 0) && ((_core) < HWSPC_RX_CORES_MAX))
#define HWSPC_RX_CORE_IS_NON_MLO(_core) ((_core) == 0)

#if defined(BCMMLC) && defined(HWSPC_MLO_BUILD)
#define FOREACH_ACTIVE_HWSPC_RX_CORE(_dev, _core) \
	for ((_core) = 0; (_core) < HWSPC_RX_CORES_MAX; (_core)++) \
		if (((_dev)->rxfill.inited[(_core)][0] == TRUE) && \
			(HWSPC_RX_CORE_IS_NON_MLO((_core)) || \
			MLO_UNIT_IS_ACTIVE((_dev)->mlc_dev, (_core) - 1)))

#define FOREACH_ACTIVE_MLO_AP_HWSPC_RX_CORE(_dev, _core) \
	for ((_core) = 1; (_core) < HWSPC_RX_CORES_MAX; (_core)++) \
		if (((_dev)->rxfill.inited[(_core)][0] == TRUE) && \
			MLO_UNIT_IS_ACTIVE((_dev)->mlc_dev, (_core) - 1))

#define FOREACH_ACTIVE_MLO_AAP_HWSPC_RX_CORE(_dev, _core) \
	for ((_core) = 2; (_core) < HWSPC_RX_CORES_MAX; (_core)++) \
		if (((_dev)->rxfill.inited[(_core)][0] == TRUE) && \
			MLO_UNIT_IS_ACTIVE((_dev)->mlc_dev, (_core) - 1))
#else /* ! (BCMMLC && HWSPC_MLO_BUILD) */
#define FOREACH_ACTIVE_HWSPC_RX_CORE(_dev, _core) \
	for ((_core) = 0; (_core) < HWSPC_RX_CORES_MAX; (_core)++) \
		if ((_dev)->rxfill.inited[(_core)][0] == TRUE)
#endif /* ! (BCMMLC && HWSPC_MLO_BUILD) */

/*
 * -----------------------------------------------------------------------------
 *
 * Section: HWSPC RxPATH Blocks 1a and 1b related common functions
 *
 * - Manage various RxPath blocks: 1a and 1b.
 *
 * -----------------------------------------------------------------------------
 */

#define HWSPC_RXFILL_MIN_FETCH_THRESH_RXP       3 // 2^^3 = 8 ???

#define HWSPC_RXFILL_SPC_RQST_PDU_THRESHOLD	64

typedef struct hwspc_rxpath
{
	hwspc_regs_t        *blk_regs; // block registers base (regs or vregs), shared by 1a+1b+2a
	hwspc_rxpath_stats_t stats[HWSPC_RX_CORES_MAX]; // Common block stats 1a + 1b
} hwspc_rxpath_t;

// RxPath block level management for HWSPC1x blocks 1a + 1b
void    BCMATTACHFN(hwspc_rxpath_detach)(hwspc_rxpath_t *rxpath);
hwspc_rxpath_t *BCMATTACHFN(hwspc_rxpath_attach)(hwspc_dev_t *dev);

// HWSPC_CALLBACK_RPHGET handler: consume RxPost WIs and return PktLIST of LDR-wkbs
int	hwspc_in_rphget(void *ctx, hwspc_dev_t *dev,
	hwspc_message_t *rqst_msg, hwspc_message_t *resp_msg);
// Send RPHGET requests for rph_alloc_count buffers
int	hwspc_rphget_req(hwspc_dev_t *dev, uint16 rph_alloc_count);
// Send RPHPUT requests
int	hwspc_rphput_req(hwspc_dev_t *dev, void *head, void *tail, uint16 rph_free_count);

// HWSPC_CALLBACK_RXDATA handler
int	hwspc_in_rxdata(void *ctx, hwspc_dev_t *dev,
	hwspc_message_t *rqst_msg, hwspc_message_t *resp_msg);

// Add rxcple workitems to a rxcple pktlist.
//int     hwspc_rxpath_queue_rxcomplete_fast(hwspc_dev_t *dev, uint32 pktid);
int     hwspc_rxpath_queue_rxcomplete_fast(hwspc_dev_t *dev, hwspc_rxfill_rxfifo_t *wi);
// Xmit rxcple workitems from pciedev to host
void    hwspc_rxpath_xmit_rxcomplete_fast(hwspc_dev_t *dev);

// Determine if any Rx path block HWSPC1a or HWSPC1b has an error
int     hwspc_rxpath_error(hwspc_dev_t *dev, uint32 core); // return 0 = no error

#if defined(BCMDBG) || defined(HWSPC_DUMP)
// Debug support for HWSPC1x blocks 1a + 1b
void    hwspc_rxpath_dump(hwspc_rxpath_t *rxpath, struct bcmstrbuf *b, bool verbose, bool dump_regs,
	uint32 core);
#if defined(WLTEST) || defined(HWSPC_DUMP)
void    hwspc_rxpath_regs_dump(hwspc_rxpath_t *rxpath, struct bcmstrbuf *b, uint32 core);
#endif
#else /* BCMDBG || BCMDBG_DUMP || HWSPC_DUMP */
void    hwspc_rxpath_dump_ext(hwspc_rxpath_t *rxpath, struct bcmstrbuf *b);
#endif
#endif /* HWSPC_RXPATH_BUILD */

#ifdef HWSPC_TXPOST_BUILD

/* We define a HWA FRC like flowring table to store the flowring attributes
 * to be used in TxPost Rqst. The WL_MSGBUF layer will store the information in this table.
 */
#define HWSPC_TXPOST_FRC_WORDS        5
#define HWSPC_TXPOST_FRC_BYTES        (HWSPC_TXPOST_FRC_WORDS * NBU32)

typedef union hwspc_txpost_frc                  // Flow Ring Context configuration
{
	uint8   u8[HWSPC_TXPOST_FRC_BYTES];         // 20 Bytes
	uint32 u32[HWSPC_TXPOST_FRC_WORDS];         //  5 Words

	struct {
		struct {                              // +----- word#0
			uint32  max_pdu_length          : 16;
			uint32  max_sdu_num             :  6;
			uint32  RSVD_FIELD              :  2;
			uint32  RSVD_FIELD              :  3;
			uint32  ifid                    :  5;
		}; // u32[0]
		struct {                              // +----- word#1
			uint16  flow_id;                  // SCB flow_id
			uint16  fifo_id;                  // Flowring ID
		}; // u32[1]
		struct {                              // +----- word#2
			uint16  fifo_wi_index;
			uint16  fifo_depth;
		}; // u32 [2]
		dma_addr64_t fifo_base_paddr64;       // +----- word#3 #4
	};
} hwspc_txpost_frc_t;

/* WL_HWSPC: TODO: Use PKTLIST_ACC by default */
#define HWSPC_TXPOST_PKTLIST_ACC

#ifdef HWSPC_TXPOST_PKTLIST_ACC
#define HWSPC_TXPOST_PKTLIST_POOL_SIZE    256     // Pre-allocated pool size for pktlist entries

// Structure to link pktlists from multiple responses with same trans_id
typedef struct hwspc_txpost_pktlist {
	dll_t                   node;                 // DLL node for linking
	void                    *head;                // PktLIST head
	void                    *tail;                // PktLIST tail
	uint16                  pdu_count;            // Accumulated PDU count
	uint16                  sdu_count;            // Accumulated SDU count
} hwspc_txpost_pktlist_t;
#endif /* HWSPC_TXPOST_PKTLIST_ACC */

typedef struct hwspc_txpost               // HWSPC3a TxPost state
{
	hwspc_regs_t            *blk_regs;            // block registers base (regs or vregs)
	// Flow Ring Contexts(FRC)
	hwspc_txpost_frc_t      *frc_table;           // FlowRing Contexts in the HWSPC driver
	uint8                   wi_size;	      // size of a TxPost WI
	hwspc_assist_enables_t  assist_enables;
	uint32                  wi_count_tot;         // Total transfer WI count
#ifdef HWSPC_TXPOST_PKTLIST_ACC
	// List of accumulated pktlists per transaction
	dll_t                   pktlist_list;         // List of hwspc_txpost_pktlist_t
	// Pre-allocated pool for pktlist entries
	dll_t                   pktlist_pool;        // Free list of hwspc_txpost_pktlist_t
	hwspc_txpost_pktlist_t  *pktlist_pool_array; // Pre-allocated pool array
#else /* ! HWSPC_TXPOST_PKTLIST_ACC */
	// Used to store the pktlist from response
	void                    *pktlist_head;        // PktLIST head for packets from response
	void                    *pktlist_tail;        // PktLIST tail for packets from response
	uint16                  pktlist_pdu_count;    // PDU count from response
	uint16                  pktlist_sdu_count;    // SDU count from response
#endif /* ! HWSPC_TXPOST_PKTLIST_ACC */
	uint8                   trans_id;             // Transaction ID for auditing
} hwspc_txpost_t;

void    BCMATTACHFN(hwspc_txpost_detach)(hwspc_txpost_t *txpost);
hwspc_txpost_t *BCMATTACHFN(hwspc_txpost_attach)(hwspc_dev_t *dev);
int     hwspc_txpost_preinit(hwspc_txpost_t *txpost);
void    hwspc_txpost_init(hwspc_txpost_t *txpost);
void    hwspc_txpost_deinit(hwspc_txpost_t *txpost);
void    hwspc_txpost_frc_table_init(hwspc_txpost_t *txpost);
void	hwspc_txpost_in_rsp(hwspc_dev_t *dev, hwspc_in_rqst_d3_txpost_t *rqst,
	hwspc_in_resp_d3_txpost_t *resp, void *pktlist_head, void *pktlist_tail);
int	hwspc_txpost_sendup(void *context,
	hwspc_in_rqst_d3_txpost_t *rqst, hwspc_in_resp_d3_txpost_t *resp);
// HWSPC_CALLBACK_TXPOST handler
int	hwspc_in_txpost(void *ctx, hwspc_dev_t *dev,
	hwspc_message_t *rqst_msg, hwspc_message_t *resp_msg);

#if defined(BCMDBG) || defined(HWSPC_DUMP)
void    hwspc_txpost_frc_table_dump(hwspc_txpost_t *txpost, struct bcmstrbuf *b, bool verbose);
// Dump all SW and HWSPC3a state
void    hwspc_txpost_dump(hwspc_txpost_t *txpost, struct bcmstrbuf *b, bool verbose,
	bool dump_regs);
#if defined(WLTEST) || defined(HWSPC_DUMP)
void    hwspc_txpost_regs_dump(hwspc_txpost_t *txpost, struct bcmstrbuf *b);
void    hwspc_txpost_dump_pkt(void *pkt, struct bcmstrbuf *b,
	const char *title, uint32 pkt_index, bool one_shot);
#endif
#endif /* BCMDBG */

void    hwspc_txpost_wl_sendup(hwspc_dev_t *dev, void *info, uint32 type, void* head, void* tail,
	uint32 pkt_count, uint32 wi_count, uint8 sqs_client);
#endif /* HWSPC_TXPOST_BUILD */

#if defined(HWSPC_CPLENG_BUILD)
#define HWSPC_CPLE_SUBLIST_POOL_SIZE      256        // cple sublist pool size

// One instance per D2H Completion ring
typedef enum hwspc_cpleng_idx
{
	HWSPC_CPLENG_TX = 0,
	HWSPC_CPLENG_RX = 1,
	HWSPC_CPLENG_TOT = 2
} hwspc_cpleng_idx_t;

typedef struct hwspc_cplintr {
	hwspc_reg_addr_t addrlo;
	hwspc_reg_addr_t addrhi;
	hwspc_reg_addr_t val;
} hwspc_cplintr_t;

// Sub-list structure for cple packet lists
typedef struct hwspc_cple_sublist {
	dll_t                   node;               // dll node for linking sub-lists
	void                    *head;              // PktLIST head
	void                    *tail;              // PktLIST tail
	uint16                  pdu_count;          // PktLIST LDR-WKB count
	uint16                  sdu_count;          // Total number of fragments in PktLIST
	uint16			resp_wi_cnt;	    // No of WIs this sublist to consume
} hwspc_cple_sublist_t;

// Generic Rx and Tx completion engine SW state
typedef struct hwspc_cple
{
	hwspc_regs_t            *blk_regs;          // block registers base (regs or vregs)
	uint16                  cpl_ring_idx;       // D2H cpl ring index
	uint16                  wi_size;            // D2H cpl ring workitem size
	uint16                  ring_depth;         // D2H cpl ring depth
	dma_addr64_t            ring_addr;          // D2H cpl ring base address (pa)
	dma_addr64_t            dma_index_wr;       // D2H cpl dma wr index buf (pa)

	/* Similar to the rxcpl_info lists in dongle, but uses multiple sub-lists to accumlate
	 * the packets before issue a hwspc rqst
	 */
	dll_t                   sublist_list;       // List of hwspc_cple_sublist_t (dll_t)
	hwspc_cple_sublist_t    *active_sublist;    // Currently active sub-list for adding packets
	dll_t                   free_sublist;       // Free list of hwspc_cple_sublist_t
	hwspc_cple_sublist_t    *sublist_array;     // Pre-allocated pool array

#if defined(HWSPC_STATS_BUILD)
	uint16                  sublist_inuse;      // Current number of in-use sublists
	uint16                  sublist_inuse_hwm;  // Peak in-use sublists seen so far
	uint32                  rqst_fail;          // Number of times cple rqst failed
	uint16                  sublist_pdu_hwm;    // Peak PDU count ever packed into a sublist
	uint16                  sublist_sdu_hwm;    // Peak SDU count ever packed into a sublist
#endif /* HWSPC_STATS_BUILD */

	hwspc_assist_enables_t  assist_enables;
	uint16                  fifo_wr_idx;        // The write index in the cple ring
	uint16                  cached_rd_idx;      // Cached read index from indices array
#if defined(HWSPC_DUMP)
	uint32                  tot_pending_pdu_cnt; // Current total pending PDUs in all sublists
	uint32                  tot_pending_sdu_cnt; // Current total pending SDUs in all sublists
	uint32                  tot_pending_pdu_hwm; // Peak total pending PDUs seen in queue so far
	uint32                  tot_pending_sdu_hwm; // Peak total pending SDUs seen in queue so far
#endif /* HWSPC_DUMP */
} hwspc_cple_t;

typedef struct hwspc_cpleng
{
	hwspc_cple_t		txcple;     // 1 Tx Completion Engine
	hwspc_cple_t		rxcple;     // 1 Rx Completion Engine
	hwspc_cplintr_t         *cplintr;

	//hwspc_cpleng_common_stats_t common_stats;
	//hwspc_cpleng_ring_stats_t ring_stats[HWSPC_CPLENG_TOT];
} hwspc_cpleng_t;

// HWSPC2b and HWSPC4b block level management
void    BCMATTACHFN(hwspc_cpleng_detach)(hwspc_cpleng_t *cpleng);
hwspc_cpleng_t *BCMATTACHFN(hwspc_cpleng_attach)(hwspc_dev_t *dev);
int     hwspc_cpleng_preinit(hwspc_cpleng_t *cpleng);
int     hwspc_cpleng_init(hwspc_cpleng_t *cpleng);
void    hwspc_cpleng_deinit(hwspc_cpleng_t *cpleng);

#if defined(WL_FWSPC)
/* FWSPC: issue one SPC_OUT cple request from the cple_idx-selected
 * accumulator. Structural mirror of the internal hwspc_cple_request(): peeks
 * the head sublist, checks D2H completion-ring room, partial-sends the whole
 * PDUs that fit, submits via the NPO layer, and only consumes the sublist (and
 * advances the shadow write index) once the submit was accepted. See the
 * definition in hwspc_d3.c for the backend-specific details.
 *
 * Returns 1 if a full or partial request was accepted (call again), 0 if the
 * accumulator is drained, -1 if blocked and the caller should reschedule.
 */
int     hwspc_cple_fwspc_request(hwspc_dev_t *dev, hwspc_cpleng_idx_t cple_idx);
#endif /* WL_FWSPC */

#if defined(HWSPC_SOUP_BUILD)
// HWSPC Model Doorbell Notification
void	hwspc_out_xxcple_notif(hwspc_dev_t *dev,
	hwspc_message_t *rqst_msg, uint32 fifo_wr_idx);
#endif /* HWSPC_SOUP_BUILD */
// HWSPC Model Doorbel Interrupt
void	hwspc_xxcple_doorbell_intr(hwspc_dev_t *dev, uint16 index);
#if defined(HWSPC_RXCPLE_BUILD)
// HWSPC_CALLBACK_RXCPLE/HWSPC_CALLBACK_RXCPLE_NOCOMMIT response handler
int	hwspc_out_rxcple(void *ctx, hwspc_dev_t *dev,
	hwspc_message_t *rqst_msg, hwspc_message_t *resp_msg);
#endif /* HWSPC_RXCPLE_BUILD */

#if defined(HWSPC_TXCPLE_BUILD)
// HWSPC_CALLBACK_TXCPLE/HWSPC_CALLBACK_TXCPLE_NOCOMMIT response handler
int	hwspc_out_txcple(void *ctx, hwspc_dev_t *dev,
	hwspc_message_t *rqst_msg, hwspc_message_t *resp_msg);
#endif /* HWSPC_TXCPLE_BUILD */

#if defined(BCMDBG) || defined(HWSPC_DUMP)
// Debug support for HWSPC2b and HWSPC4b
void    hwspc_cpleng_dump(hwspc_cpleng_t *cpleng, struct bcmstrbuf *b, bool verbose,
	bool dump_regs);
#if defined(WLTEST) || defined(HWSPC_DUMP)
void    hwspc_cpleng_regs_dump(hwspc_cpleng_t *cpleng, struct bcmstrbuf *b);
#endif
#endif /* BCMDBG */
#endif /* HWSPC_CPLENG_BUILD */

/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC3b TxFIFO block
 * -----------------------------------------------------------------------------
 */
#if defined(HWSPC_TXFIFO_BUILD)

#define HWSPC_TX_FIFOS_BITMAP_U16         CEIL(HWSPC_TX_FIFOS, NUM_BITS_U16)

// Depth of S2H packet chain transmit interface to HWSPC3b
#define HWSPC_TXFIFO_PKTCHAIN_RING_DEPTH  64

#define HWSPC_TXFIFO_PKTCNT_THRESHOLD     0

#define HWSPC_TXFIFO_AGGR_AQM_DESC_THRESHOLD  7
#define HWSPC_TXFIFO_AGGR_AQM_DESC_THRESHOLD2 3
#define HWSPC_TXFIFO_AQM_DESC_FREE_SPACE \
	((HWSPC_TXFIFO_AGGR_AQM_DESC_THRESHOLD2 << 3) + HWSPC_TXFIFO_AGGR_AQM_DESC_THRESHOLD + 1)

typedef struct hwspc_txfifo_pktlist
{
	void    *head;             // pktlist head
	void    *tail;             // pktlist tail
	uint16  pkt_count;         // pkt/sdu count
	uint16  mpdu_count;        // mpdu count
	uint16  txdescs;           // txdescs
	uint32  fifo;              // fifo index
} hwspc_txfifo_pktlist_t;

typedef struct hwspc_txfifo
{
	hwspc_regs_t            *blk_regs;      // block registers base (regs or vregs)
	uint16                  fifo_config;    // total TxFIFOs configured
	uint16                  fifo_total;     // total TxFIFOs supported
	uint16                  fifo_enab[HWSPC_TX_FIFOS_BITMAP_U16]; // bitmap

	// MAC TxFIFOs configuration for HWSPC3b
	dma_addr64_t            fifo_base[HWSPC_TX_FIFOS];
	uint32                  fifo_depth[HWSPC_TX_FIFOS];
	dma_addr64_t            aqm_fifo_base[HWSPC_TX_FIFOS];
	uint32                  aqm_fifo_depth[HWSPC_TX_FIFOS];

	// HWSPC3a AXI memory addresses
	hwspc_mem_addr_t        txfifo_addr;    // AXI address of HWSPC3b AQM, TXFIFOs

	void                    *txfifo_shadow; // TxFIFOs shadow context
	uint16                  shadow_inited[HWSPC_TX_FIFOS_BITMAP_U16];   // bitmap

	hwspc_txfifo_pktlist_t  *pktlist;       // pktlist for SPC-Out RQST
} hwspc_txfifo_t;

// HWSPC3b block level management
void    BCMATTACHFN(hwspc_txfifo_detach)(hwspc_txfifo_t *txfifo);
hwspc_txfifo_t *BCMATTACHFN(hwspc_txfifo_attach)(hwspc_dev_t *dev);
void    hwspc_txfifo_init(hwspc_txfifo_t *txfifo);
void    hwspc_txfifo_deinit(hwspc_txfifo_t *txfifo);

#if defined(HWSPC_SOUP_BUILD)
// HWSPC Model Doorbell Notification
void	hwspc_out_txfifo_notif(hwspc_dev_t *dev, hwspc_message_t *rqst_msg,
	uint32 pkt_fifo_wr_idx);
#endif /* HWSPC_SOUP_BUILD */
// HWSPC_CALLBACK_TXFIFO handler
int	hwspc_out_txfifo(void *ctx, hwspc_dev_t *dev,
        hwspc_message_t *rqst_msg, hwspc_message_t *resp_msg);

// HWSPC3b Debug Support
#if defined(BCMDBG) || defined(HWSPC_DUMP)
// Dump HWSPC3b state
void    hwspc_txfifo_state(hwspc_dev_t *dev);
// Dump all SW and HWSPC3b state
void    hwspc_txfifo_dump(hwspc_txfifo_t *txfifo, struct bcmstrbuf *b, bool verbose,
	bool dump_regs, bool dump_txfifo_shadow, uint8 *fifo_bitmap);

#if defined(WLTEST) || defined(HWSPC_DUMP)
// Dump HWSPC3b registers
void    hwspc_txfifo_regs_dump(hwspc_txfifo_t *txfifo, struct bcmstrbuf *b);
void    hwspc_txfifo_dump_pkt(void *pkt, struct bcmstrbuf *b,
	const char *title, bool one_shot);
#endif
#else
// Dump HWSPC3b state for release build
void    hwspc_txfifo_dump_ext(hwspc_txfifo_t *txfifo, struct bcmstrbuf *b);
#endif

// Increase TX/AQM available descriptor count.
void    hwspc_txfifo_descs_inc(hwspc_txfifo_t *txfifo, uint32 fifo_idx, uint16 txdescs,
        uint16 aqmdescs);

// Decrease TX/AQM available descriptor count.
void    hwspc_txfifo_descs_dec(hwspc_txfifo_t *txfifo, uint32 fifo_idx, uint16 txdescs,
        uint16 aqmdescs);

// Audit PUQID in a single PDU before SPC_OUT request
void    hwspc_txfifo_audit_puqid(struct hwspc_dev *dev, void *pdu, uint32 fifo_idx);
#endif /* HWSPC_TXFIFO_BUILD */

/*
 * -----------------------------------------------------------------------------
 * Section: HWSPC Internal FastDMA Engine managing multiple DMA channels
 * -----------------------------------------------------------------------------
 */
typedef struct hwspc_fastdma
{
	uint8 channels_max;                     // channel count
	uint8 burst_length_max;                 // burst length
	struct {
		uint8 tx;                       // tx burst length
		uint8 rx;                       // rx burst length
	} burst_length[HWSPC_FASTDMA_CHANNELS_MAX];
	struct {
		uint16 tx;
		uint16 rx;
	} arbitration;                          // 1 = RR, 0 = fixed Chnl# prio
	bool  enabled;                          // all channels, tx and rx
} hwspc_fastdma_t;

void hwspc_dma_rx_burstlen_adjust(hwspc_dev_t *dev);

/* RX2MLC tunables */
/* Gives the minimum threshold to pack the frame request of mac to a message of mlc.
 * HWSPC: mac_cnt_mlc_th is a "minimum threshold", so value 1 means triggered by 2
 */
#define HWSPC_MLO_R2M_MAC_CNT_MLC_TH_MSDU       31  // 31 + 1 = 32
/* In mpdu mode, the setting of mac_cnt_mlc_th should be 0-5.
 * In MLC message format, at most 6 mpdu can be encapsulated in one MLC message.
 */
#define HWSPC_MLO_R2M_MAC_CNT_MLC_TH_MPDU       5   // 5 + 1 = 6
#define HWSPC_MLO_R2M_MAC_CNT_MLC_TIMER_16US    16  // us
#define HWSPC_MLO_R2M_MAC_CNT_MLC_TIMER_4US     4   // default 4us timeout

/*
 * -----------------------------------------------------------------------------
 * MLO support for HWSPC
 * -----------------------------------------------------------------------------
 */
#ifdef HWSPC_MLO_BUILD
// Producer Queue Mapping Table
#define HWSPC_MLO_PQMT_QID_WIDTH            8
#define HWSPC_MLO_PQMT_QID_MASK             0xff
#define HWSPC_MLO_PQMT_EXT_VALID_WIDTH      1
#define HWSPC_MLO_PQMT_MAP_QID_SHIFT        0
#define HWSPC_MLO_PQMT_MAP_QID_MASK \
	(0xff << HWSPC_MLO_PQMT_MAP_QID_SHIFT)
#define HWSPC_MLO_PQMT_AAP1_QID_SHIFT       8
#define HWSPC_MLO_PQMT_AAP1_QID_MASK \
	(0xff << HWSPC_MLO_PQMT_AAP1_QID_SHIFT)
#define HWSPC_MLO_PQMT_AAP2_QID_SHIFT       16
#define HWSPC_MLO_PQMT_AAP2_QID_MASK \
	(0xff << HWSPC_MLO_PQMT_AAP2_QID_SHIFT)
#define HWSPC_MLO_PQMT_AAP3_QID_SHIFT       24
#define HWSPC_MLO_PQMT_AAP3_QID_MASK \
	(0xff << HWSPC_MLO_PQMT_AAP3_QID_SHIFT)
#define HWSPC_MLO_PQMT_EXT_MAP_VALID_SHIFT  0
#define HWSPC_MLO_PQMT_EXT_MAP_VALID_MASK \
	(0x1 << HWSPC_MLO_PQMT_EXT_MAP_VALID_SHIFT)
#define HWSPC_MLO_PQMT_EXT_AAP1_VALID_SHIFT 1
#define HWSPC_MLO_PQMT_EXT_AAP1_VALID_MASK \
	(0x1 << HWSPC_MLO_PQMT_EXT_AAP1_VALID_SHIFT)
#define HWSPC_MLO_PQMT_EXT_AAP2_VALID_SHIFT 2
#define HWSPC_MLO_PQMT_EXT_AAP2_VALID_MASK \
	(0x1 << HWSPC_MLO_PQMT_EXT_AAP2_VALID_SHIFT)
#define HWSPC_MLO_PQMT_EXT_AAP3_VALID_SHIFT 3
#define HWSPC_MLO_PQMT_EXT_AAP3_VALID_MASK \
	(0x1 << HWSPC_MLO_PQMT_EXT_AAP3_VALID_SHIFT)

// Consumer Queue Mapping Table
#define HWSPC_MLO_CQMT_TXSHADOWQ_SHIFT      0
#define HWSPC_MLO_CQMT_TXSHADOWQ_MASK \
	(0xff << HWSPC_MLO_CQMT_TXSHADOWQ_SHIFT)
#define HWSPC_MLO_CQMT_ID_SHIFT      8
#define HWSPC_MLO_CQMT_ID_MASK \
	(0x3 << HWSPC_MLO_CQMT_ID_SHIFT)
#define HWSPC_MLO_CQMT_VALID_SHIFT      10
#define HWSPC_MLO_CQMT_VALID_MASK \
	(0x1 << HWSPC_MLO_CQMT_VALID_SHIFT)

typedef enum hwspc_mlo_cqmt_id {
	HWSPC_MLO_CQMT_ID_CAP =  0, // Current AP
	HWSPC_MLO_CQMT_ID_MAP =  1, // Main AP
	HWSPC_MLO_CQMT_ID_AAP =  2  // Aux AP
} hwspc_mlo_cqmt_id_t;

#if defined(BCMMLC)
int     hwspc_mlc_s2s_cb_register(hwspc_dev_t *dev);
int     hwspc_mlc_s2s_cmd_send(hwspc_dev_t *dev, uint32 peer_unit, uint32 cmd,
	uint8 *param, uint param_len);
void    hwspc_mlc_s2s_cmd_recv(enum mlc_s2s_svc_e svc_idx, void *svc_cbdata,
	mlc_s2s_msg_t *s2s_msg, S2S_CONSUME_E *consumed);
#endif /* BCMMLC */

#if defined(HWSPC_TXFIFO_BUILD)
void    hwspc_mlo_txfifo_queue_mapping(hwspc_txfifo_t *txfifo);
void    hwspc_mlo_txfifo_config(hwspc_txfifo_t *txfifo, uint32 fifo_map,
	uint32 peer_unit, uint32 fifo_aap);
void    hwspc_mlo_txfifo_process_fifo_ctx(hwspc_txfifo_t *txfifo, uint8 *param,
	uint16 param_len);
#endif /* HWSPC_TXFIFO_BUILD */

#if defined(HWSPC_RXPATH_BUILD)
int     hwspc_mlo_rxfill_preinit(hwspc_rxfill_t *rxfill, uint32 core);
void    hwspc_mlo_rxfill_config(hwspc_rxfill_t *rxfill);
void    hwspc_mlo_rxfill_process_fifo_ctx(hwspc_rxfill_t *rxfill, uint32 peer_unit,
	uint8 *param, uint16 param_len);
void    hwspc_mlo_rxmode_config(hwspc_rxfill_t *rxfill);
void    hwspc_mlo_rxmode_process(hwspc_rxfill_t *rxfill, uint8 *param, uint16 param_len);
#endif /* HWSPC_RXPATH_BUILD */

#endif /* HWSPC_MLO_BUILD */

/*
 * -----------------------------------------------------------------------------
 *
 * Section: hwspc_spc_t
 *
 * Control structure of the HWSPC core design, including the various command
 * rings, attributes, and SW maintained variables.
 *
 * SPC (Single Packet Context) uses the wkbuff format to create PktLIST with
 * PACKING (LDR and FTE WKBs with wkb::frag[] wkb::next) and FOLDING (wkb::link).
 * So "spc" is used to denote the central design of this HW Assisting engine(s).
 * The hwspc_spc_t gives accesses to the most critical ADTs and interfaces
 * between HW and SW.
 *
 * -----------------------------------------------------------------------------
 */

#define HWSPC_COMMON_IN_INTMASK \
	HWSPC_COMMON_INTMASK_IN_RQST_DONE_MASK

#define HWSPC_COMMON_OUT_INTMASK \
	HWSPC_COMMON_INTMASK_OUT_RQST_DONE_MASK

/* Depth of SPC S2H Request and H2S Response rings */
#ifndef HWSPC_MSG_RING_DEPTH
#define HWSPC_MSG_RING_DEPTH    512
#endif
#define HWSPC_MSG_RING_DEPTH_BITS	((HWSPC_MSG_RING_DEPTH + NBBY - 1) / NBBY)

// The max pages of sub-page mechanism
#define HWSPC_SUB_CNT_MAX	3

// No order of D11BDEST threshold level, they are independent.
#define HWSPC_D11BDEST_TH0      16
#define HWSPC_D11BDEST_TH1      32
#define HWSPC_D11BDEST_TH2      128

// TXDMA
#define HWSPC_MACAQM_EMPTY_CNT       HWSPC_TXFIFO_AQM_DESC_FREE_SPACE
#define HWSPC_MACFIFO_EMPTY_CNT      HWSPC_TXFIFO_EMPTY_THRESHOLD

typedef enum hwspc_msg_ring
{
	hwspc_in_rqst_ring      = 0,
	hwspc_out_rqst_ring     = 1,
	hwspc_rqst_ring_max     = 2,

	hwspc_in_resp_ring      = 0,
	hwspc_out_resp_ring     = 1,
	hwspc_resp_ring_max     = 2,

	hwspc_ring_max          = hwspc_rqst_ring_max
	                        + hwspc_resp_ring_max
} hwspc_msg_ring_t;

typedef struct hwspc_spc
{
	hwspc_ring_t            *rqst_ring[hwspc_rqst_ring_max];
	hwspc_ring_t            *resp_ring[hwspc_resp_ring_max];
	uint32                  resp_ring_int_mask[hwspc_resp_ring_max];
	uint8                   trans_id[hwspc_rqst_ring_max];

	hwspc_ring_t            in_rqst_ring;
	hwspc_ring_t            in_resp_ring;
	hwspc_ring_t            out_rqst_ring;
	hwspc_ring_t            out_resp_ring;

#ifdef HWSPC_SPC_DISPATCH_MODE
	uint8			spc_rqst_pending_bm[hwspc_rqst_ring_max][HWSPC_MSG_RING_DEPTH_BITS];
#endif /* HWSPC_SPC_DISPATCH_MODE */

	// SW maintained variables
	int16                   out_tx_rqst;                // Counter of spc-out requests
	uint32                  txdma_desc_cnt_mismatch;    // Counter of sdu_cnt mismatch
	bool                    rx_reclaim_audit_en;
	// HWSPC_RXDATA rxpkt accounting in total
	hwspc_in_rxpkt_t        in_rxpkt_tot;
#ifdef HWSPC_MLO_BUILD
	// HWSPC_RXDATA rxpkt accounting per core
	hwspc_in_rxpkt_t        in_rxpkt[HWSPC_RX_CORES_MAX];
#endif
	hwspc_spc_ring_regs_t   *rqst_ring_regs[hwspc_rqst_ring_max];
	hwspc_assist_enables_t  assist_enables;
	uint16                  rqst_ring_stop_bmp;         // Bitmap of stopped request ring
	uint16                  resp_ring_in_process_bmp;   // Bitmap of inprocess response ring
#if defined(HWSPC_SOUP_BUILD)
	bool                    eot_d3_enab;                // TXPOST SPC resp carries EOT
	bool                    eotd11_enab;                // RXDATA SPC resp carries EOT
#endif /* HWSPC_SOUP_BUILD */
} hwspc_spc_t;

#if defined(HWSPC_SOUP_BUILD)
#define HWSPC_EOT_D3_ENAB(dev)	((dev)->spc.eot_d3_enab)
#define HWSPC_EOTD11_ENAB(dev)	((dev)->spc.eotd11_enab)
#else /* ! HWSPC_SOUP_BUILD */
#define HWSPC_EOT_D3_ENAB(dev)	(FALSE)
#define HWSPC_EOTD11_ENAB(dev)	(FALSE)
#endif /* ! HWSPC_SOUP_BUILD */

// Process the responses
bool    hwspc_spc_response(hwspc_dev_t *dev, hwspc_msg_ring_t ring);
// Post a request command
int     hwspc_spc_request(hwspc_dev_t *dev, hwspc_msg_ring_t ring, void *cmd);
// Sync sw read index of SPC_OUT req ring
void    hwspc_spc_rqst_ring_rd_upd(hwspc_dev_t *dev, hwspc_msg_ring_t ring);
// Resolve the SPC ring handle for a (ring, block) pair, honoring virtual-vs-physical
hwspc_ring_t * hwspc_spc_blk_ring_obj(hwspc_dev_t *dev, hwspc_msg_ring_t ring,
	uint32 block_id, bool is_rqst);
void	hwspc_spc_req_wait_to_finish(hwspc_dev_t *dev, int16 *req_cnt_p,
	hwspc_msg_ring_t ring, const char *who, uint8 cmdtype, bool has_phys, bool has_virt);
void    hwspc_spc_out_wait_to_finish(hwspc_dev_t *dev);
void    hwspc_spc_rqst_ring_stop(hwspc_dev_t *dev, const char *who, hwspc_msg_ring_t ring);
void    hwspc_spc_rqst_ring_start(hwspc_dev_t *dev, const char *who, hwspc_msg_ring_t ring);
void	hwspc_spc_in_resp_wait_to_finish(hwspc_dev_t *dev);
void	hwspc_spc_out_resp_wait_to_finish(hwspc_dev_t *dev);
void    hwspc_map_pkts_prep(hwspc_dev_t *dev);
void    hwspc_map_pkts_done(hwspc_dev_t *dev);

#if defined(HWSPC_RXPATH_BUILD)
// SPC-In Rx
int     hwspc_rxfill_in_rx_req(hwspc_dev_t *dev, uint32 core, bool bound, bool *reschedule);
int     hwspc_rxfill_in_rx_rsp(hwspc_dev_t *dev, uint32 core, hwspc_in_resp_d11_rxfifo_t *resp,
	uint16 req_sdu_cnt);
void    hwspc_rxfill_process(hwspc_dev_t *dev, uint32 core);
void    hwspc_rxdata_wait_to_finish(hwspc_dev_t *dev);
void    hwspc_rxdata_rqst_invalidate(hwspc_dev_t *dev, uint32 core);
void    hwspc_rxdata_dump_pkt(void *pkt, struct bcmstrbuf *b, const char *title,
	bool one_shot, bool force);
// Debug for Rx reclaim path
#define RX_RECLAIM_AUDIT_ON		0x1
#define RX_RECLAIM_AUDIT_OFF		0x2
#define RX_RECLAIM_AUDIT_PGI_REQ	0x3
#define RX_RECLAIM_AUDIT_MUST_ON	0x4
#define RX_RECLAIM_AUDIT_MUST_PGI_DONE	0x5

bool    hwspc_rxdata_reclaim_audit(hwspc_dev_t *dev, uint32 flag);

// Fetch all RxBuffers
int     hwspc_rxfill_d11b_fetch_all(hwspc_dev_t *dev, uint32 core);

// SPP RXP
uint16	hwspc_rxp_in(void* ctx, uint8 trans, uint16 core, uint16 pkt_count, uint32 flags);

#if defined(HWSPC_SOUP_BUILD)
int	hwspc_rxfill_ld_upd(hwspc_dev_t *dev, uint8 core, uint16 fifo_ld);
int	hwspc_rxfill_get_cd(hwspc_dev_t *dev, uint32 core,
	uint16 *d0_fifo_cd, uint16 *d1_fifo_cd);
#endif /* HWSPC_SOUP_BUILD */

#endif /* HWSPC_RXPATH_BUILD */

/*
 * -----------------------------------------------------------------------------
 * HWSPC Initialization Function
 * -----------------------------------------------------------------------------
 */
hwspc_ring_t *hwspc_spc_ring_init(hwspc_dev_t *dev, hwspc_ring_t *hwspc_ring,
	const char *ring_name, uint8 ring_dir, uint8 ring_num, uint16 depth,
	void *memory, dma_addr64_t pa, uint32 alloced,
	hwspc_regs_t *regs, hwspc_spc_ring_regs_t *spc_ring_regs);

hwspc_spc_t *hwspc_spc_attach(hwspc_dev_t *dev);
void    hwspc_spc_detach(hwspc_spc_t *spc);
void    hwspc_fastdma_attach(hwspc_dev_t *dev);
void    hwspc_spc_preinit(hwspc_spc_t *spc);
void    hwspc_spc_init(hwspc_spc_t *spc);
void    hwspc_spc_deinit(hwspc_spc_t *spc);
#if defined(BCMDBG) || defined(HWSPC_DUMP)
void    hwspc_spc_regs_dump(hwspc_spc_t *spc, struct bcmstrbuf *b);
// Dump all SW and HWSPC SPC state
void    hwspc_spc_dump(hwspc_spc_t *spc, struct bcmstrbuf *b,
	bool verbose, bool dump_regs, uint8 *fifo_bitmap);
#endif

/*
 * -----------------------------------------------------------------------------
 *  Section: SOUP Module
 * -----------------------------------------------------------------------------
 */
#if defined(HWSPC_SOUP_BUILD)
#include <soup_lib.h>                   // SOUP Module public interface
#include <soup_priv.h>                  // SOUP Framework private interface

#define SOUP_EXPR(expr)             expr
#define NO_SOUP_EXPR(expr)          /* whitespace C expression */

#else   /* ! HWSPC_SOUP_BUILD */

#define SOUP_EXPR(expr)             /* whitespace C expression */
#define NO_SOUP_EXPR(expr)          expr

#endif  /* ! HWSPC_SOUP_BUILD */

#define HWSPC_SOUP_EXPR(expr)       SOUP_EXPR(expr)
#define NO_HWSPC_SOUP_EXPR(expr)    NO_SOUP_EXPR(expr)

// HWSPC core state: Real HW core, Partial Model, Full Model
typedef enum hwspc_core_state
{
	HWSPC_CORE_INVALID          = 0, // INVALID Core state
	HWSPC_CORE_NONE             = 1, // No HWSPC core or Model
	HWSPC_CORE_PHYS_CORE        = 2, // Physical HW core (6721, 6775)
	// Following modes are supported only with SOUP
	HWSPC_CORE_FULL_MODEL       = 3, // No PHY core and uses SOUP model (6776, 6712)
	HWSPC_CORE_HYBR_MODEL       = 4, // HYBRID: Physical HW core with SOUP model for some blocks

	HWSPC_CORE_STATE_MAX
} hwspc_core_state_t;

#define HWSPC_CORE_STATE_IS_INVALID(_state)		((_state) == HWSPC_CORE_INVALID)
#define HWSPC_CORE_STATE_IS_NONE(_state)		((_state) == HWSPC_CORE_NONE)
#define HWSPC_CORE_STATE_IS_PHYS_CORE(_state)		((_state) == HWSPC_CORE_PHYS_CORE)
#if defined(HWSPC_SOUP_BUILD)
#define HWSPC_CORE_STATE_IS_FULL_MODEL(_state)		((_state) == HWSPC_CORE_FULL_MODEL)
#define HWSPC_CORE_STATE_IS_HYBR_MODEL(_state)		((_state) == HWSPC_CORE_HYBR_MODEL)
#else /* !  HWSPC_SOUP_BUILD */
#define HWSPC_CORE_STATE_IS_FULL_MODEL(_state)		({ BCM_REFERENCE(_state); (FALSE); })
#define HWSPC_CORE_STATE_IS_HYBR_MODEL(_state)		({ BCM_REFERENCE(_state); (FALSE); })
#endif /* ! HWSPC_SOUP_BUILD */

#define HWSPC_CORE_STATE_IS_ACTIVE(_state)		((_state) > HWSPC_CORE_NONE)

#if defined(HWSPC_SOUP_BUILD)
//  HWSPC Device driver (privately exported to SOUP Model) for doorbells
void	hwspc_peer_notif(hwspc_dev_t * dev, hwspc_message_t * rqst_msg,
	hwspc_message_t * resp_msg, uint32 wr_index);

// Helper function to invoke response handler for a SPC response message
void	hwspc_resp_handler(hwspc_dev_t * dev, hwspc_message_t * rqst_msg,
	hwspc_message_t * resp_msg);

// EOT handler for SPC response messages
void	hwspc_resp_eot_handler(hwspc_dev_t * dev, hwspc_message_t * rqst_msg,
	hwspc_message_t * resp_msg);
#endif /* HWSPC_SOUP_BUILD */

// HWSPC Module Control: list of registers using same bit settings for blocks
typedef enum hwspc_module_cmd
{
	HWSPC_MODULE_CLK_ENABLE  = 0, // common::module_clk_enable
	HWSPC_MODULE_CLK_GATING  = 1, // common::module_clkgating_enable
	HWSPC_MODULE_RESET       = 2, // common::moudle_reset
	HWSPC_MODULE_CLK_AVAIL   = 3, // common::module_clkavail
	HWSPC_MODULE_ENABLE      = 4, // common::module_enable
	HWSPC_MODULE_IDLE        = 5  // common::module_idle
} hwspc_module_cmd_t;

// HWSPC Module block: enum values picked from register common::module_enable
typedef enum hwspc_module_block
{
	HWSPC_MODULE_RXCORE0    = 0, // Core0: HWSPC1a RxPost HWSPC1b RxFILL HWSPC2a RxDATA
	HWSPC_MODULE_RXCORE1    = 1, // Core1: HWSPC1a RxPost HWSPC1b RxFILL HWSPC2a RxDATA
	HWSPC_MODULE_CPLENG     = 3, // HWSPC2b RxCPLE and HWSPC4b TxCPLE
	HWSPC_MODULE_TXPOST     = 5, // HWSPC3a TxPOST
	HWSPC_MODULE_TXFIFO     = 6, // HWSPC3b TxFIFO
	HWSPC_MODULE_HWSPC      = 9, // HWSPC
	HWSPC_MODULE_RXCORE2    = 10, // Core2: HWSPC1a RxPost HWSPC1b RxFILL HWSPC2a RxDATA
	HWSPC_MODULE_RXCORE3    = 11, // Core3: HWSPC1a RxPost HWSPC1b RxFILL HWSPC2a RxDATA
} hwspc_module_block_t;

#if defined(HWSPC_6721B0_WAR) && defined(HWSPC_RXCPLE_BUILD)
typedef enum hwspc_rxcpl_wi_format
{
	HWSPC_RXCPLE_CWI,             // RxCPL compact WI
	HWSPC_RXCPLE_WI_RCH,          // RxCPL RSH WI
	HWSPC_RXCPLE_WI_MAX,
} hwspc_rxcpl_wi_format_t;
#endif /* HWSPC_6721B0_WAR && HWSPC_RXCPLE_BUILD */

// Control a HWSPC module by programming the corresponding common register
uint32  hwspc_module_request(hwspc_dev_t *dev, hwspc_module_block_t blk,
        hwspc_module_cmd_t cmd, bool enable);

/*
 * -----------------------------------------------------------------------------
 *
 * Section: HWSPC Device carrying SW driver state of all HWSPC blocks
 *
 * A hwspc_dev_t object is instantiated for each radio (wl) device and accessible
 * via HWSPC_DEVP(wlc).
 *
 * HWSPC SW driver does not have its own private hnd_dev (or linux netdevice).
 * All HWSPC library routines may be invoked in the context of existing of an
 * existing hnd_dev/DPC.
 * Example: the D3 (WFD) deivce and D11 (MAC) device and corresponding DPC.
 *
 * -----------------------------------------------------------------------------
 */
struct hwspc_dev
{
	hwspc_regs_t                *regs;          // HWSPC registers in APB space
	hwspc_regs_t                *vregs;         // SOUP virtual regs
	volatile hc_hin_regs_t      *mac_regs;      // Handcoded Host Interface regs
	volatile hc_mlo_hin_regs_t  *mlo_mac_regs;  // Handcoded mlo mac regs
	hwspc_rx_regs_t     *rx_regs[HWSPC_RX_CORES_MAX];   // physical rx regs for each rx core.
	hwspc_rx_regs_t     *rx_vregs[HWSPC_RX_CORES_MAX];  // SOUP virtual rx regs for each core.

	// Platform contexts
	wlc_info_t          *wlc;                   // pointer to private os-independent data
	wl_info_t           *wl;                    // pointer to private os-specific data
	si_t                *sih;
	osl_t               *osh;
	uint32              coreid, corerev;
	uint32              core_unit;
	uint32              device;                 // device ID
	enum bustype_e      bustype;                // HWSPC bustype
	uint32              unit;

	hwspc_mem_addr_t    axi_mem_base;           // HWSPC physical axi memory base address
	hwspc_mem_addr_t    vaxi_mem_base;          // SOUP virtual axi memory base address
#if !defined(HWSPC_SOUP_BUILD)
	// When HWSPC_SOUP_BUILD is enabled, response handlers are registered via SOUP UMAC plane
	hwspc_handler_t     handlers[HWSPC_CALLBACK_MAX];
#endif /* ! HWSPC_SOUP_BUILD */
	hwspc_fastdma_t     fastdma;
	hwspc_spc_t         spc;

	HWSPC_RXPATH_EXPR(hwspc_rxpath_t rxpath);   // SW state HWSPC1a, HWSPC1b and HWSPC2a

	// HWSPC D11 facing blocks
	HWSPC_RXPOST_EXPR(hwspc_rxpost_t rxpost);   // SW state HWSPC1a
	HWSPC_RXFILL_EXPR(hwspc_rxfill_t rxfill);   // SW state HWSPC1b
	HWSPC_TXFIFO_EXPR(hwspc_txfifo_t txfifo);   // SW state HWSPC3b

	// HWSPC D3 facing blocks
	HWSPC_TXPOST_EXPR(hwspc_txpost_t txpost);   // SW state HWSPC3a
	HWSPC_CPLENG_EXPR(hwspc_cpleng_t cpleng);   // SW state HWSPC2b and HWSPC4b
#if defined(HWSPC_6721B0_WAR) && defined(HWSPC_RXCPLE_BUILD)
	hwspc_rxcpl_wi_format_t rxcpl_wi_format;
#endif /* HWSPC_6721B0_WAR && HWSPC_RXCPLE_BUILD */

	HWSPC_SOUP_EXPR(soup_t soup);               // SW state SOUP Module
	hwspc_core_state_t  core_state;             // HWSPC core state (Phys or Model)
#if defined(SOUP_MODEL_BUILD)
	uint32 virt_blk_cfg;                        // build-filtered: blocks resolved to virtual
	uint32 phys_blk_cfg;                        // build-filtered: blocks resolved to physical
#endif /* SOUP_MODEL_BUILD */
	uint8               wi_aggr_cnt;            // WorkItem Aggregation     - INIT

	pvmap_t             pvmap;		    // pvmap::xlate P2V() and V2P()

#ifdef HWSPC_MLO_BUILD
	int8                mlo_unit;
	int8                mlo_role;
	uint8               mlo_total;
	bool                mlo_enab;
	hwspc_mlc_s2s_msg_t s2s_msg;
	mlc_dev_t           *mlc_dev;
#endif /* HWSPC_MLO_BUILD */

	uint32		    pcie_dma_h32;           // PCIE Address Ext (63rd bit)
	uint8               host_coherency;         // Host HW coherency support
	uint8               host_addressing;        // 32bit or 64bit addresses

	// New DMA Descriptor ring format control.
	// 1: descriptor basis on Index programmed for the Descriptor ring.
	// 0: byte basis on Index programmed for the Descriptor ring.
	uint8               dma_idx_unit_mode;

	// If need to reclaim hwspc rxpost wi(for dpd).
	bool                need_rxpost_reclaim;
	/* After flush in deinit, reject new rxcple adds/commit
	 * (e.g. from wl_msgbuf_pkt_recycle_fn).
	 */
	bool                cpleng_teardown;

	/* After flush in deinit, reject new rxcple adds (e.g. from wl_msgbuf_pkt_recycle_fn) */
	bool                rxcple_teardown;

	bool                inited;
	bool                up;
	bool                reinit;
	bool                rxpath_enab;
	bool                rxpath_is_virt;	// TRUE if RXPOST/RXFILL/RXDATA are virtual
	bool		    rch_enab;		// TRUE if RCH is enabled
	bool		    rxcmpl_v2_enab;	// TRUE if prio in RxCpl WI is enabled
#if defined(HWSPC_AUDIT)
	uint32		    audit_level;	// Radio specific audit level
	uint32              audit_error_found;  // Number of audit errors
#endif /* HWSPC_AUDIT */
	uint32              txpost_error_cnt;	// Number of txpost errors
	bool		    pvmap_enab;		// TRUE if PVMAP is enabled
	bool                has_d3_iface;       // FALSE: no D3 HW
	bool		    spc_dispatch_en;    // TRUE is SPC dispatch mode is enabled
	/* d3 side understands and can process cpu_formatted wkbs */
	bool                d3_cpu_format_enab;
	/* d11 side understands and can process cpu_formatted wkbs */
	bool                d11_cpu_format_enab;
	uint8               mpdu_mode;          // MPDU mode
};

#define HWSPC_DEV_NULL              ((hwspc_dev_t *)NULL)

#define HWSPC_DEV_AUDIT(DEV) \
({ \
	HWSPC_ASSERT((DEV) != HWSPC_DEV_NULL); \
	HWSPC_ASSERT(((DEV)->regs != HWSPC_REGS_NULL) || \
		HWSPC_CORE_IS_FULL_MODEL(DEV)); \
})

// Locate the parent hwspc_dev_t object given a pointer to a member.
#define HWSPC_DEV(CHILD) \
({  /* child: a pointer to member, must match member's name in hwspc_dev_t */ \
	hwspc_dev_t *devptr; \
	typeof(((hwspc_dev_t*)0)->CHILD) *__mptr = (CHILD); \
	HWSPC_ASSERT(CHILD != NULL); \
	devptr = (hwspc_dev_t*)((char*)__mptr - ((size_t)&((hwspc_dev_t*)0)->CHILD)); \
	HWSPC_DEV_AUDIT(devptr); \
	devptr; \
})

#if defined(HWSPC_SPC_DISPATCH_MODE)
#define HWSPC_SPC_DISPATCH_ENAB(dev)		((dev)->spc_dispatch_en)
#else
#define HWSPC_SPC_DISPATCH_ENAB(dev)		(FALSE)
#endif

#define HWSPC_CORE_IS_INVALID(dev)		HWSPC_CORE_STATE_IS_INVALID((dev)->core_state)
#define HWSPC_CORE_IS_NONE(dev)			HWSPC_CORE_STATE_IS_NONE((dev)->core_state)
#define HWSPC_CORE_IS_PHYS_CORE(dev)		HWSPC_CORE_STATE_IS_PHYS_CORE((dev)->core_state)
#define HWSPC_CORE_IS_FULL_MODEL(dev)		HWSPC_CORE_STATE_IS_FULL_MODEL((dev)->core_state)
#define HWSPC_CORE_IS_HYBR_MODEL(dev)		HWSPC_CORE_STATE_IS_HYBR_MODEL((dev)->core_state)

#define HWSPC_CORE_IS_ACTIVE(dev)		HWSPC_CORE_STATE_IS_ACTIVE((dev)->core_state)

#define HWSPC_CORE_IS_NOT_FULL_MODEL(dev)	(!HWSPC_CORE_IS_FULL_MODEL(dev))
#define HWSPC_CORE_IS_NOT_PHYS_CORE(dev)	(!HWSPC_CORE_IS_PHYS_CORE(dev))

#if defined(SOUP_MODEL_BUILD)
// Is this (compiled-in) block owned by physical HW / by virtual (SOUP)?
#define HWSPC_BLK_IS_PHYS(dev, block_id)        (((dev)->phys_blk_cfg & (1u << (block_id))) != 0)
#define HWSPC_BLK_IS_VIRT(dev, block_id)        (((dev)->virt_blk_cfg & (1u << (block_id))) != 0)
#else /* ! SOUP_MODEL_BUILD */
#define HWSPC_BLK_IS_PHYS(dev, block_id)        (TRUE)
#define HWSPC_BLK_IS_VIRT(dev, block_id)        (FALSE)
#endif /* ! SOUP_MODEL_BUILD */

// Effective regs for a block: vregs if SOUP-modeled, phys regs otherwise
#define HWSPC_DEV_BLK_REGS(dev, block_id) \
	(HWSPC_BLK_IS_VIRT(dev, block_id) ? (dev)->vregs : (dev)->regs)

// Effective per-core RX regs: rx_vregs if the RX group resolved to vregs, rx_regs otherwise
#define HWSPC_DEV_RX_REGS(dev, core) \
	((dev)->rxpath_is_virt ? (dev)->rx_vregs[core] : (dev)->rx_regs[core])

// TRUE if RXPOST/RXFILL/RXDATA (blk1a+1b+2a) all resolved to SOUP-modeled (virtual)
#define HWSPC_RXPATH_IS_VIRT(dev)		((dev)->rxpath_is_virt)

// Does any cpleng block (TXCPLE/RXCPLE) still need physical HW bring-up?
#define HWSPC_CPLENG_ANY_PHYS(dev) \
	(HWSPC_BLK_IS_PHYS(dev, HWSPC_TXCPLE_ID) || HWSPC_BLK_IS_PHYS(dev, HWSPC_RXCPLE_ID))
// Does any cpleng block (TXCPLE/RXCPLE) run in virtual?
#define HWSPC_CPLENG_ANY_VIRT(dev) \
	(HWSPC_BLK_IS_VIRT(dev, HWSPC_TXCPLE_ID) || HWSPC_BLK_IS_VIRT(dev, HWSPC_RXCPLE_ID))

/* hwspc_resp rings are shared by mulitple blocks; In HYBR_MODEL
 * each may run in phys or virt independently, so both the real HW ring and
 * the SOUP virtual ring may hold live responses at the same time.
 */
// hwspc_in_resp_ring is shared by TXPOST(3a)/RXDATA(2a)
#define HWSPC_IN_RESP_RING_HAS_PHYS(dev) \
	(HWSPC_BLK_IS_PHYS(dev, HWSPC_TXPOST_ID) || !HWSPC_RXPATH_IS_VIRT(dev))
#define HWSPC_IN_RESP_RING_HAS_VIRT(dev) \
	(HWSPC_BLK_IS_VIRT(dev, HWSPC_TXPOST_ID) || HWSPC_RXPATH_IS_VIRT(dev))

// hwspc_out_resp_ring is shared by TXFIFO(3b)/TXCPLE(4b)/RXCPLE(2b)
#define HWSPC_OUT_RESP_RING_HAS_PHYS(dev) \
	(HWSPC_BLK_IS_PHYS(dev, HWSPC_TXFIFO_ID) || HWSPC_CPLENG_ANY_PHYS(dev))
#define HWSPC_OUT_RESP_RING_HAS_VIRT(dev) \
	(HWSPC_BLK_IS_VIRT(dev, HWSPC_TXFIFO_ID) || HWSPC_CPLENG_ANY_VIRT(dev))

/*
 * -----------------------------------------------------------------------------
 * BPM/MPM and PA <-> VA accessor and macros
 * -----------------------------------------------------------------------------
 */
#define HWSPC_PVMAP_PABASE_U64(dev)		((dev)->pvmap.p64_base.u64)
#define HWSPC_PVMAP_PACEIL_U64(dev)		((dev)->pvmap.p64_ceil.u64)
#define HWSPC_PVMAP_VABASE_U64(dev)		((dev)->pvmap.v64_base.u64)
#define HWSPC_PVMAP_VACEIL_U64(dev)		((dev)->pvmap.v64_ceil.u64)
#define HWSPC_PVMAP_WIN_SIZE(dev)		((dev)->pvmap.win_size)

#define HWSPC_PVMAP_VABASE_LO(dev)		((dev)->pvmap.v64_base.va64.lo)
#define HWSPC_PVMAP_VABASE_HI(dev)		((dev)->pvmap.v64_base.va64.hi)

#define HWSPC_PVMAP_PABASE_LO(dev)		((dev)->pvmap.p64_base.pa64.lo)
#define HWSPC_PVMAP_PABASE_HI(dev)		((dev)->pvmap.p64_base.pa64.hi)

#define HWSPC_PVMAP_CONFIGURED(dev)		((dev)->pvmap.win_size != 0)

/*
 * ----------------------------------------------------------------------------
 *  Low-level PVMAP helpers  (operate on a bare pvmap_t)
 *
 *  The PVMAP hardware assist defines a virtual-address window that the
 *  hardware translates autonomously:
 *
 *    to_dev: if the VA falls inside the window, present it as-is to HW and
 *            let HW perform the V2P.  Otherwise call virt_to_phys() in SW
 *            and set pcie_dma_h32 on the resulting PA.
 *
 *    to_cpu: if the incoming address (already translated by HW) still looks
 *            like a VA (i.e. it falls in the VA window), pass it through.
 *            Otherwise strip pcie_dma_h32 and call phys_to_virt() in SW.
 *
 * ----------------------------------------------------------------------------
 */

static inline void  /* Defer VirtADDR to PhysADDR to PVMAP Assist in HW */
__pvmap_xlate_to_dev(hwspc_dev_t * dev, pv64_t * cpu_v64_p, pv64_t * dev_a64_p)
{
	pvmap_t * pvmap_p = &dev->pvmap;
	if (dev->pvmap_enab && __pvmap_in_v64_win(pvmap_p, cpu_v64_p)) {
		PV64_P_ASSERT(dev_a64_p);
		dev_a64_p->pu64 = cpu_v64_p->u64;  /* Use cpu_v64 as PhysADDR */
	} else {
		/* Driver explicitly performs V2P(). Present PhysADDR to_dev HW */
		__pv64_va2pa(cpu_v64_p, dev_a64_p);
		dev_a64_p->pa64.hi |= dev->pcie_dma_h32;
	}
}

static inline void  /* Skip PhysADDR to VirtADDR for PVMAP Assist in HW */
__pvmap_xlate_to_cpu(hwspc_dev_t * dev, pv64_t * dev_a64_p, pv64_t * cpu_v64_p)
{
	pvmap_t * pvmap_p = &dev->pvmap;
	if (dev->pvmap_enab && __pvmap_in_v64_win(pvmap_p, dev_a64_p)) {
		PV64_P_ASSERT(cpu_v64_p);
		cpu_v64_p->vu64 = dev_a64_p->u64;  /* Use dev_a64 as VirtADDR */
	} else {
		/* BPM/regular PA: strip pcie_dma_h32 tag, then explicit SW P2V() */
		pv64_t stripped;
		stripped.u64 = dev_a64_p->u64;
		stripped.pa64.hi &= ~dev->pcie_dma_h32;
		__pv64_pa2va(&stripped, cpu_v64_p);
	}
}

/*
 * ----------------------------------------------------------------------------
 *  HWSPC Driver PVMAP Assist Helpers  (operate on hwspc_dev_t)
 *
 *  +   WKB_PTR Encoded Address:
 *      Both below assert that the specified address is WKB_PTR form
 *      to_HW: __hwspc_wkb_to_dev() : using PVMAP xlate V2P() of WKB_PTR addr
 *      to_SW: __hwspc_wkb_to_cpu() : using PVMAP xlate P2V() of WKB_PTR addr
 *
 *  +   BUF Raw Byte Address
 *      to_HW: __hwspc_buf_to_dev() : using PVMAP xlate V2P() of WKB_PTR addr
 *      to_SW: __hwspc_buf_to_cpu() : using PVMAP xlate P2V() of WKB_PTR addr
 *
 * ----------------------------------------------------------------------------
 */

static INLINE void  /* Asserts WKB_PTR encoded; pvmap xlate V2P() assist */
__hwspc_wkb_to_dev(hwspc_dev_t * dev, pv64_t * cpu_wkb, pv64_t * dev_wkb)
{
	HWSPC_ASSERT(PV64_IS_WKB_LO2(cpu_wkb));
	__pvmap_xlate_to_dev(dev, cpu_wkb, dev_wkb);
}

static INLINE void  /* Asserts WKB_PTR encoded; pvmap xlate P2V() assist */
__hwspc_wkb_to_cpu(hwspc_dev_t * dev, pv64_t * dev_wkb, pv64_t * cpu_wkb)
{
	HWSPC_ASSERT(PV64_IS_WKB_LO2(dev_wkb));
	__pvmap_xlate_to_cpu(dev, dev_wkb, cpu_wkb);
}

static INLINE void  /* Byte Address encoding; pvmap xlate V2P() assist */
__hwspc_buf_to_dev(hwspc_dev_t * dev, pv64_t * cpu_buf, pv64_t * dev_buf)
{
	__pvmap_xlate_to_dev(dev, cpu_buf, dev_buf);
}

static INLINE void  /* Byte Address encoding; pvmap xlate P2V() assist */
__hwspc_buf_to_cpu(hwspc_dev_t * dev, pv64_t * dev_buf, pv64_t * cpu_buf)
{
	__pvmap_xlate_to_cpu(dev, dev_buf, cpu_buf);
}

/*
 * ----------------------------------------------------------------------------
 *  HWSPC Driver PVMAP Assist Helpers  (operate on hwspc_dev_t)
 *
 *  PCIE HI32 (63rd bit) Encoded Physical Address:
 *      __hwspc_pv64_pa2va() : using PVMAP xlate P2V() of PCIE HI32 encoded address
 *      __hwspc_pv64_va2pa() : using PVMAP xlate V2P() and encode PCIE HI32
 *
 * ----------------------------------------------------------------------------
 */

static INLINE void // Physical address to Virtual address for CPU
__hwspc_pv64_pa2va(hwspc_dev_t * dev, pv64_t * pa64_p, pv64_t * va64_p)
{
	pv64_t	pa64_tmp;

	pa64_tmp.u64         = pa64_p->u64;
	pa64_tmp.pa64.hi    &= ~dev->pcie_dma_h32;     // Reset 63rd bit (PCIE HI32)
	__pv64_pa2va(&pa64_tmp, va64_p);
}

static INLINE void // Virtual address to Physical address for DEV
__hwspc_pv64_va2pa(hwspc_dev_t * dev, pv64_t * va64_p, pv64_t * pa64_p)
{
	__pv64_va2pa(va64_p, pa64_p);
	pa64_p->pa64.hi     |= dev->pcie_dma_h32;     // Set 63rd bit (PCIE HI32)
}

typedef int (*hwspc_pvmap_ldr_proc_cb_t)(hwspc_dev_t *dev, void *pkt, void *arg);
typedef void (*hwspc_wkb_ops_cb_t)(hwspc_dev_t *dev, void *p);

void hwspc_pktlist_pvmap_to_dev(hwspc_dev_t *dev, void *head);
void hwspc_pktlist_pvmap_to_cpu(hwspc_dev_t *dev, void *head);
/**
 * Function     : hwspc_pktlist_pvmap_to_cpu_ldr_proc
 * Description  : Translate physical addresses in WKB packet list for CPU access
 *		  and invokes the cb for each ldr
 *
 * @param dev        : Pointer to HWSPC device structure
 * @param head       : Pointer to the head of the WKB packet list
 * @param cb         : Callback function invoked for each LDR after translation
 * @param cb_arg     : Argument passed to the LDR callback function
 * @param wkb_ops_cb : Optional callback invoked on each fragment (e.g., for prefetching)
 */
void hwspc_pktlist_pvmap_to_cpu_ldr_proc(hwspc_dev_t *dev, void *head,
	hwspc_pvmap_ldr_proc_cb_t cb, void *cb_arg,
	hwspc_wkb_ops_cb_t wkb_ops_cb);

#define HWSPC_MODULE_IDLE_BURNLOOP	256
#define HWSPC_FSM_IDLE_POLLLOOP		1000 * 1000

/*
 * -----------------------------------------------------------------------------
 * HWSPC interrupt serivice and handler routines
 * -----------------------------------------------------------------------------
 */
void    hwspc_intr_control(hwspc_dev_t *dev, bool enable);
bool    hwspc_isr_primary(void *cbdata);
#if defined(HWSPC_RXPATH_BUILD)
uint32  hwspc_handler_rxfill_d11bdest0(uint32 intstatus, void *cbdata);
uint32  hwspc_handler_rxfill_d11bdest1(uint32 intstatus, void *cbdata);
uint32  hwspc_handler_rxfill_d11bdest2(uint32 intstatus, void *cbdata);
uint32  hwspc_handler_rxfill_d11bdest3(uint32 intstatus, void *cbdata);
uint32  hwspc_schedule_rxfill(hwspc_dev_t *dev, uint32 rx_fifos_bitmap);
#endif /* HWSPC_RXPATH_BUILD */
uint32  hwspc_handler_spc_in_rqst_done(uint32 intstatus, void *cbdata);
uint32  hwspc_handler_spc_out_rqst_done(uint32 intstatus, void *cbdata);
uint32  hwspc_handler_diag(uint32 intstatus, void *cbdata);

/*
 * -----------------------------------------------------------------------------
 * HWSPC Device exported API
 * -----------------------------------------------------------------------------
 */
void    hwspc_init(hwspc_dev_t *dev);
void    hwspc_deinit(hwspc_dev_t *dev);
void    hwspc_deinit_cpl(hwspc_dev_t *dev);
void    hwspc_reinit(hwspc_dev_t *dev);
void    hwspc_enable(hwspc_dev_t *dev);
void    hwspc_disable(hwspc_dev_t *dev);
void    hwspc_disable_cpl(hwspc_dev_t *dev);

void    hwspc_init_axi_addr(hwspc_dev_t *dev);
hwspc_mem_addr_t hwspc_axi_addr(hwspc_dev_t *dev, uint32 block_id,
	const uint32 hwspc_mem_offset);

void    hwspc_error(hwspc_dev_t *dev);

#if defined(BCMDBG) || defined(HWSPC_DUMP)
void    hwspc_regs_dump(hwspc_dev_t *dev, struct bcmstrbuf *b, uint32 block_bitmap);
void    hwspc_reg_read(hwspc_dev_t *dev, uint32 reg_offset);
#endif

void    hwspc_wl_reclaim_rx_packets(hwspc_dev_t *dev);
void    hwspc_wlc_mac_event(hwspc_dev_t *dev, uint reason);
int     hwspc_wlc_module_register(hwspc_dev_t *dev);

uint32	hwspc_axi_base_addr(osl_t *osh, uint32 chipid);

/* Does this corerev have physical D3 HW (2b/4b/3a)? */
bool    hwspc_hw_has_d3_iface(uint corerev);

/*
 * WAR for HWSPC corerev < 139: 3B block does not accept an MPM virtual address in
 * pktlist head/tail.  Call after filling rqst.pktlist_head/tail_paddr64 via
 * __hwspc_wkb_to_dev() when HWSPCREV_LT(dev->corerev, 139).
 */
void    hwspc_head_tail_war_to_dev(hwspc_dev_t *dev,
	pv64_t *head, pv64_t *tail,
	pv64_t *head_pa, pv64_t *tail_pa,
	const char *block_name);

#endif /* _HWSPC_LIB_H */
