/**
 * -----------------------------------------------------------------------------
 * Generic Broadcom Home Networking Division (HND) M2M module.
 *
 * M2MCORE (m2mdma_core.h) may instantiate descriptor based mem2mem DMA engines
 * (DMA Channels #0 and #1), in addition to the Byte Move Engines (hndbme.[hc]).
 *
 * hndbme.[hc] provide a synchronous (poll for DONE) HW assisted memcpy API.
 * hndm2m.[hc] provides an asynchronous HW assisted mem2mem copy API, with an
 * explicit DMA Done Interrupt driven callback to resume an application's
 * processing.
 *
 * Disclaimer:
 * Descriptor based M2M channels #0 and #1 may only be used in Dongle Mode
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
 * $Id: hndm2m_priv.h 821234 2023-02-06 14:16:52Z $
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * -----------------------------------------------------------------------------
 */

#ifndef _HNDM2M_PRIV_H_
#define _HNDM2M_PRIV_H_

#include <bcm_globals.h>
#include <hndm2m.h>
#include <bcm_ring.h>
#include <bcmutils.h>
#include <m2mdma_core.h>

//#define M2M_DEBUG_BUILD
#define M2M_STATS_BUILD
#define M2M_RDCLR_BUILD             /* Counters: Clear On Read */

/**
 * +--------------------------------------------------------------------------+
 * Section: M2M Statistics
 * +--------------------------------------------------------------------------+
 */
#if defined(M2M_STATS_BUILD)
#define M2M_STATS(expr)             expr
#define M2M_STATS_ADD(L, R, name)   (L).name += (R).name
#else  /* ! M2M_STATS_BUILD */
#define M2M_STATS(expr)
#define M2M_STATS_ADD(L, R, name)   M2M_NOOP
#endif /* ! M2M_STATS_BUILD */

#if defined(M2M_RDCLR_BUILD)
#define M2M_CTR_ZERO(ctr)           (ctr) = 0U
#else
#define M2M_CTR_ZERO(ctr)           M2M_NOOP
#endif

#define M2M_STATS_ZERO(S)           \
({  M2M_CTR_ZERO((S).bytes);        \
    M2M_CTR_ZERO((S).xfers);        \
    M2M_CTR_ZERO((S).cbfns);        \
    M2M_CTR_ZERO((S).fails);        \
})

#define M2M_STATS_ACCUM(L, R)       \
({  M2M_STATS_ADD(L, R, bytes);     \
    M2M_STATS_ADD(L, R, xfers);     \
    M2M_STATS_ADD(L, R, cbfns);     \
    M2M_STATS_ADD(L, R, fails);     \
})

#define M2M_STATS_FMT               "%12d %12d %12d %12d "
#define M2M_STATS_VAL(S)            (S).bytes, (S).xfers, (S).cbfns, (S).fails

typedef struct m2m_stats {
	uint32      bytes;                      // bytes transferred
	uint32      xfers;                      // transfers initiated
	uint32      cbfns;                      // callbacks invoked
	uint32      fails;                      // failures: no resource or other
} m2m_stats_t;

/**
 * +--------------------------------------------------------------------------+
 * M2M DD descriptor layout (Non Volatile version of dma64dd_t)
 * +--------------------------------------------------------------------------+
 */

typedef struct m2m_dd_d64 { /* non volatile version of dma64dd_t */
	uint32            ctrl1;
	uint32            ctrl2;
	dma64addr_t       addr64;
} m2m_dd_d64_t;

/**
 * +--------------------------------------------------------------------------+
 * M2M DD per transfer request information maintained in a shadow ring.
 * +--------------------------------------------------------------------------+
 */

typedef struct m2m_dd_xid {
	uint8             key;                 // identifies m2m_dd_usr_t::cb
	uint8             xop;                 // transfer op: commit, resume
	uint16            len;                 // length of DMA xfer
	void            * arg;                 // callback parameter
} m2m_dd_xid_t;

/**
 * +--------------------------------------------------------------------------+
 * M2M DD Engine context
 * +--------------------------------------------------------------------------+
 */
typedef struct m2m_dd_eng {
	uint8             idx;                  // engine index
	uint16            xd_idx;               // xfer index in xid ring
	bcm_ring_t        ring_state;           // ring WR and RD indices state
	uintptr           txdd_ptr;             // Next TxDD to produce - XmtPtr
	uintptr           rxdd_ptr;             // Next RxDD to produce - RcvPtr
	dll_t             wake_list;            // users requiring a wake callback
	struct m2m_sys  * m2m_sys;              // backpointer to m2m system state
	m2m_dd_d64_t    * txd_table;            // (aligned) table of Tx DDs
	m2m_dd_d64_t    * rxd_table;            // (aligned) table of Rx DDs
	void            * txd_table_orig;       // unaligned buffer containing table of Tx DDs
	void            * rxd_table_orig;       // unaligned buffer containing table of Rx DDs
	dmaaddr_t         txd_table_pa_orig;    // unaligned physical addr of the table of Tx DDs
	dmaaddr_t         rxd_table_pa_orig;    // unaligned physical addr of the table of Rx DDs
	uint32            txd_alloced;          // allocated buffersize for Tx DDs
	uint32            rxd_alloced;          // allocated buffersize for Rx DDs
#if !defined(DONGLEBUILD)
	uint64           txd_table_pa;         // physical addr of the table of Tx DDs
	uint64           rxd_table_pa;         // physical addr of the table of Rx DDs
#endif /* ! DONGLEBUILD */
	m2m_dd_xid_t    * xid_table;            // table of user xfer requests
	m2m_eng_regs_t  * eng_regs;             // DMA processor registers
} m2m_dd_eng_t;

/**
 * +--------------------------------------------------------------------------+
 * M2M DD User context.
 * Several application may leverage a single DD Channel. When an application
 * registers itself for a mem2mem service, callback state and DMA channel's
 * information is maintained here.
 * +--------------------------------------------------------------------------+
 */
typedef struct m2m_dd_usr {
	dll_t             wake;                 // dll node for user wake list
	m2m_dd_eng_t    * eng;                  // channel's engine context
	void            * cbdata;               // usr_ctx passed to callback
	m2m_dd_done_cb_t  done_cb;              // registered DMA DONE callback
	m2m_dd_wake_cb_t  wake_cb;              // registered User WAKE up callback
	uint16            wake_thr;             // WAKE up DD avail threshold
	M2M_STATS(m2m_stats_t stats);
} m2m_dd_usr_t;

/**
 * +--------------------------------------------------------------------------+
 * M2M DD System Context
 * +--------------------------------------------------------------------------+
 */
typedef struct m2m_sys {
	m2m_dd_eng_t      eng[M2M_DD_ENG];      // descriptor based M2M engines
	m2m_dd_usr_t      usr[M2M_DD_USR];      // registered user contexts
	m2m_core_regs_t * core_regs[M2M_CORE_COUNT];   // m2m core registers
	uint32            core_id;              // m2m core id
	uint32            core_rev;             // m2m core revision
	osl_t           * osh;                  // OS abstraction layer handler
	si_t            * sih;                  // SoC Interconnect handler
	bool              pci64addr_high;       // high 63rd bit for (PCIe) address
	uint32            sec_isr_enab;         // map of engines with secondary isr
	uint              si_flag[M2M_CORE_COUNT];	// M2M core bitmap in oobselouta30 reg
} m2m_sys_t;

#endif  /* _HNDM2M_PRIV_H_ */
