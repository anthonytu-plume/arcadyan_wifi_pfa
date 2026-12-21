/*
 * +--------------------------------------------------------------------------+
 *
 *  Implementation of Upper MAC Per User Queue (PUQ) Manager Abstract Data Type
 *
 *  The wlc_puqmgr.[hc] implements a wlc_puqmgr module
 *  (WLAN module #229). This module wraps the PUQMGR ADT implemented
 *  in puqmgr.[h,c]. This puqmgr.[hc] library is agnostic of WLAN protocol
 *  stack datatypes, like scb or schedulers.  Two opaque handlers, namely,
 *      - the WLAN interface handler (wlc_info_t pointer), and,
 *      - the OSL (osl_t pointer) handler,
 *  are known to the PUQ Manager Library.
 *
 *  WLAN protocol stack uses the wlc_puqmgr module to invoke PUQMGR services.
 *
 *  The terms, PUQ Identifier and PUQ Index are the same. The later is used in
 *  the implementation, by managing PUQ Contexts in a table, indexed by the ID.
 *  The term LMAC refers to D11 core and the SW entities managing the D11 core.
 *
 *
 *  A Physical PUQ is essentially a TxFIFO (AQM/TxDMA) descriptor ring interface
 *  between the UMAC and LMAC. Such a TxFIFO is described by a dma_info_t object
 *  in a hnddma_priv.h. In the context of a PUQMGR, a PUQ simply refers to a
 *  16Byte PUQ Context, which primarily has a PUQ Key[puq_idx, puq_type],
 *  a set of FSM flag used by the Manager to track PUQ Context in several lists.
 *  PUQ Manager is agnostic of the pair of AQM and TxDMA descriptor.
 *
 *  A Physical PUQ (TxFIFO) has two properties:
 *      - Ring Depth: shallow rings for BA64 or deeper rings for BA256
 *      - Single or Multiple LMAC Consumer, as in NonMLO and MLO, respectively.
 *  Physical PUQs are identified by (per-chip) PUQ IDs[0..255],
 *  are assigned to 4 sets of contiguous PUQ IDs, and managed by corresponding
 *  4 puqmgr_pool_t objects.
 *
 *  A PUQ Manager may include a built-in PUQ Pager feature. With a PUQ Pager, a
 *  notion of a "virtual" PUQ is introduced. While the total number of physical
 *  PUQs in the system is governed by the chipset (VLSI limit), the total number
 *  virtual PUQs can grow to 1024 or 2048, with SysMem storage utilized to
 *  track each 16B Virtual PUQ contexts.
 *
 *  A PUQ Pager Service is built-in, allowing to transfer a Physical PUQ into
 *  a Virtual PUQ. As PUQs do not allow multiplexing of station's traffic, when
 *  Physical PUQ carries a few "crumbs", the Physical PUQ needs to be held until
 *  the LMAC drains the packets. With a PUQ Pager, a Physical PUQ is transformed
 *  into a Queue of packets previous held in the Physical PUQ descriptor ring.
 *
 *  This Queue of packets representation is the basis of HWA/PQP. PUQ Pager
 *  uses the same HWA PQP HW Feature to instantiate Virtual PUQ Queue
 *  instances (puqmgr_queue_t), which represent the in-place list of HDBM
 *  packets. A Virtual PUQ can be transformed back to a Physical PUQ, by having
 *  all packets held in the Virtual PUQ to be re-enqueued into a Physical PUQs
 *  descriptor ring, via a PageOUT to the HWA 3b.
 *
 *  +  PUQMGR_PAGEOUT : Transform a Physical PUQ to a Virtual PUQ
 *  +  PUQMGR_PAGEIN  : Transform a Virtual PUQ a Physical PUQ.
 *                      The Physical PUQ handed to PUQMGR must be initialized
 *                      (i.e. LD/AD/CD and other LinkMem settings are not
 *                      in the domain of a PUQ Manager, [see hnddma_tx lib].
 *
 * +--------------------------------------------------------------------------+
 *  Design Notes
 * +--------------------------------------------------------------------------+
 *
 *  +   A singleton puqmgr_t object is instantiated at WLAN module attach phase.
 *      a puqmgr_t has a handle to the wlc_info_t and its osh, and adopts the
 *      wlan interface's unit number.
 *  +   A puqmgr_t object has a table of 4 puqmgr_pool_t objects.
 *  +   A puqmgr_t object has a table of puqmgr_puq_t. The index of each PUQ in
 *      the puqmgr::puq_table is also the PUQ's key::puq_idx. Based on the user
 *      defined puqmgr_pool_config[4]<idx_lo, total>, a puq is assigned to its
 *      puqmgr::pool.
 *  +   Each puqmgr_puq_t instance has a 16b unique key[puq_idx, puq_type].
 *      A well known PUQ_KEY=((uint16)~0) is used to indicate INVALID[ID, type].
 *  +   A puqmgr_puq_t object is 16B in size and only serves as a "context" to
 *      an actual TxFIFO that is tracked by a dma_info_t object in hnddma_priv.h
 *      So essentially, a PUQ Manager actually manages PUQ_IDs and not
 *      necessarily, actual TxFIFOs with their AQM and TxDMA  descriptor rings.
 *  +   PUQ Manager uses HWA/PP and PQP to implement a PUQ Pager.The HWA/PQP
 *      library is used to interact with HDBM resident packets and DMA TxFIFO
 *      descriptor rings.
 *  +   PUQ Manager infers a PUQ Context ownership by WLAN Protocol Stack, or
 *      WLAN Scheduler or LMAC D11 core.
 *  +   A PUQ Manager manages PUQ Contexts in one of several PUQ Context Lists
 *      on a per PUQ Type Pool.
 *  +   A PUQ Context List is described by a puqmgr_list_t, and is made up of
 *      a double linked list, a list index and a runtime count of PUQ Contexts
 *      in the list.
 *  +   A PUQ Context List is maintained per PUQ FSM State, namely IDLE, CLEAR,
 *      SCHED and LMAC. PUQ Pager feature introduces two additional states,
 *      PAGEOUT and PAGEIN. A PUQ Context moves from one PUQ Context List to
 *      another under the gavernance of the per PUQ Pool's FSM.
 *      Implementation Caveat: Since a PUQ Context may only reside in a single
 *      PUQ Context List, a 4bit PUQ Context List Index is used instead of
 *      flag bits. A PUQ Context includes 4 flag bits and spare 16 bit fsm_param
 *      to aid in resuming an asynchronous transition.
 *
 *  +   In a PUQ based UMAC to LMAC, as epoch flips (SCB or prio) are not
 *      permitted within a PUQ, an actual PUQ flip is needed between flows. The
 *      total number of flows is SCB_MAX x TID_MAX which is significantly larger
 *      than the total number of Physical PUQs in the system.
 *  +   Two forms of PUQ flip algorithms exists:
 *          - Locate PUQ Contexts that had been previously assigned to WLAN
 *            protocol stack and are presently empty.
 *            An "assigned-but-empty" PUQ is said to be CLEAR and are candidates
 *            for un-assigning from stack and re-assignment to a different flow.
 *          - PUQ Pager based transferring (crumbs) packets held in a Physical
 *            PUQ to a Virtual PUQ (HWA PQP). This activity is intrusive and
 *            CPU/DMA intensive, as it may require (MAC suspend-flush)
 *            interactions with the LMAC, followed by HWA/PQP transfers
 *            of packets into a Virtual PUQ. MAC suspend-flush algorithm is in
 *            place to ensure that the LMAC does not have a AQM hooked to a PUQ.
 *
 *  +   PUQ Context States:
 *          - IDLE    unknown externally, ownership PUQMGR.
 *          - CLEAR   known to WLAN Protocol stack, ownership SCB.
 *          - SCHED   known to the scheduler, ownership Traffic scheduler
 *                    Traffic scheduler may schedule a CLEAR PUQ
 *          - LMAC    known to LMAC (AQM may be hooked) requiring unhooking.
 *                An LMAC PUQ is said to be owned by LMAC.
 *      A PUQ may be co-owned by multiple subsystems, e.g SCHED + LMAC.
 *
 *  +   PUQ Manager FSM:
 *      All PUQ Contexts start in IDLE state at puqmgr_init(). WLAN Protocol
 *      stack takes ownership of a PUQ_IDX using puqmgr_alloc_puq() and the
 *      PUQ is said to be in an assigned-but-empty (CLEAR) state. PUQ Manager
 *      services allocation requests, by selecting a PUQ from either the IDLE
 *      PUQ or the CLEAR PUQ Context List.
 *  +   Scheduler may prevent a CLEAR PUQ from getting un-assigned, by linking
 *      the CLEAR PUQ to the scheduler.
 *      Such CLEAR PUQs transition into the SCHED list.
 *  +   A PUQ must be linked to LMAC, before the first packet is enqueued
 *      to it. Enqueueing involves a UMAC to LMAC transaction (LD update signal
 *      to D11 AQM getting hooked). An LMAC owned PUQ may have an AQM hooked.
 *      An explicit D11 MAC Suspend-Flush sequence is needed to ensure no AQM
 *      is currently hooked. Unhooking may span multiple APs for MLO puq_type.
 *      Only upon unlinking a LMAC PUQ, may a PUQ be flipped to another flow.
 *
 *  +   PUQ Pager Lists:
 *      Only LMAC PUQ are eligible for PAGEOUT/PAGEIN.
 *      Non-empty LMAC PUQs are eligible for Physical to Virtual Paging ONLY-IF
 *      the LMAC PUQ is not co-owned by the Scheduler.
 *
 *      PUQ Pager tracks Pager owned PUQs in a PAGEOUT or PAGEIN.
 *
 *      - PAGEOUT Owned by PUQMGR's PAGER and is known to the SCB.
 *                Need to invoke an unhook of an LMAC's AQM, before paging out
 *                the few "crumbs" from the unhooked Physical PUQ into a Virtual
 *                PUQ. The PUQ Key in WLAN Protocol Stack needs to be linked
 *                with the new Virtual PUQ Key. The previous Physical PUQ is
 *                returned to the IDLE list.
 *                Physical PUQs move from LMAC to PAGEOUT list, if there were
 *                packets in the unhooked LMAC PUQ. On PAGEOUT completion,
 *                the Physical PUQ moves from PAGEOUT to CLEAR.
 *      - PAGEIN  An allocated Physical PUQ is placed into the PAGEIN list
 *                while all the packets from a Virtual PUQ are being
 *                transferred into the Physical PUQ.
 *
 * +--------------------------------------------------------------------------+
 *  Debug Section
 * +--------------------------------------------------------------------------+
 *  +   Two forms are debug dump are provided, a wl dump iovar and an exported
 *      C-interface.
 *  +   Commands invoked via wl dump iovar would perform a dump into the wl
 *      provided bstrbuf. This wl dump implementation performs a verbose dump.
 *  +   Commands invoked though externed C interface in subsystems that have
 *      access to the singleton perAP puqmgr_t instance. This interface may
 *      be integrated into the RTOS' HND cons command. Cons command-line
 *      should allow a verbose debug dump of entire PUQ Manager, a specific
 *      PUQ Pool Type, with a verbose listing of PUQs in various Pool based
 *      lists.
 *  +   Implementation uses a table based verbose dumps or standalone PUQs
 *      specified by puq_idx. During a debug session one may perform one
 *      verbose dump of entire PUQ Manager to identify a puq_idx paired with
 *      a [flowid, prio], and then subsequently only dump the identified PUQ.
 *      A flowid of a scb is SCB_FLOWID(scb)
 *
 *
 * +---------------------------------------------------+
 *  PUQ Manager Construction and Initialization Section
 * +---------------------------------------------------+
 *
 *  +   In wlc_attach_module, wlc_puqmgr_attach() wrapper invokes puqmgr_init()
 *      during attach phase when the singleton PUQMGR gets instantiated.
 *
 *      A puqmgr object is allocated, and with dynamic allocation of:
 *         - a table of PUQMGR_PUQ_TYPE_MAX number of puqmgr_pool_t
 *         - a table of parameter puqmgr_config::puqs_total number of
 *           puqmgr_pool_t objects, identified by their PUQ_IDX.
 *
 *      The puqmgr_config::pool_config is used to assign PUQ Contexts to Pools
 *      based on their table index. The puq::key[puq_idx, puq_type] is setup
 *      and the puq is placed in the IDLE list.
 *      PUQMGR is assigned the same unit as the wlan interface, and shares the
 *      interface's OS handle with a wlc_info_t back pointer.
 *
 *
 * +--------------------------------------------------------------------------+
 *  Implementation Notes
 * +--------------------------------------------------------------------------+
 *
 *   1. Do not includes any src/wl/sys/header.h file in src/shared/puqmgr.[h,c]
 *   2. Do not include private interfaces like shared/hnddma_priv.h
 *   3. Follow the namespace conventions: puqmgr_<verb>_<noun>
 *
 * Portions generated by GENAI:<claude-4-sonnet>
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
 *  $Id$
 *
 * +--------------------------------------------------------------------------+
 */

#include <puqmgr.h>
#include <wlc_types.h>
#include <wlc_dump.h>

#define PUQMGR_REVISION         "PUQ Manager Rev1.0"

/*
 * +--------------------------------------------------------------------------+
 *  Section: PUQ Manager compile time conditionals for DEBUG, AUDIT and STATS
 *
 *  Prior to submission, ensure that compiles work for all _BUILD enabled.
 *  These BUILD options are for PUQ Manager ADT sanity, and not for internal or
 *  release builds. Debug and Audit algorithms are CPU intensive.
 * +--------------------------------------------------------------------------+
 */
#define PUQMGR_DEBUG_BUILD  /* Enables PUQMGR_ASSERT */
#undef PUQMGR_TRACE_BUILD
#define PUQMGR_STATS_BUILD
#define PUQMGR_AUDIT_BUILD

#if defined(BCMDBG) || defined(WLTEST) || defined(BCMDBG_AMPDU) || defined(BCMDBG_MU) \
	|| defined(PUQMGR_DEBUG_BUILD)
#define PUQMGR_BCMDBG_DUMP
#endif

#define PUQMGR_NOOP                                 do { /* noop */ } while (0)
#define PUQMGR_ERROR(fmt, ...)                      printf(fmt, ##__VA_ARGS__)

//  Enables PUQ Manager debug features
#if defined(PUQMGR_DEBUG_BUILD)
#undef PUQMGR_DEBUG_EVENT
#define PUQMGR_PRINT(fmt, ...)                      printf(fmt, ##__VA_ARGS__)
#define PUQMGR_DEBUG(_debug_expr_)                  _debug_expr_
#define PUQMGR_ASSERT(_assert_expr_) \
({ \
	if (!(_assert_expr_)) { \
		PUQMGR_ERROR("ASSERT %s.%d\n", __FUNCTION__, __LINE__); \
		ASSERT(0); \
	} \
})
#if defined(PUQMGR_DEBUG_EVENT)
#define PUQMGR_POOL_EVENT(_puqmgr, _pool, fmt, ...) \
	PUQMGR_PRINT(PUQMGR_FMT PUQMGR_POOL_FMT fmt, \
		PUQMGR_VAL(_puqmgr), PUQMGR_POOL_VAL(_pool), ##__VA_ARGS__)
#define PUQMGR_PUQ_EVENT(_puqmgr, _pool, _puq, fmt, ...) \
	PUQMGR_PRINT(PUQMGR_FMT PUQMGR_POOL_FMT "\n\t" PUQMGR_PUQ_FMT fmt, \
		PUQMGR_VAL(_puqmgr), PUQMGR_POOL_VAL(_pool), PUQMGR_PUQ_VAL(_puq), \
		##__VA_ARGS__)
#else /* ! PUQMGR_DEBUG_EVENT */
#define PUQMGR_POOL_EVENT(_puqmgr, _pool, fmt, ...) PUQMGR_NOOP
#define PUQMGR_PUQ_EVENT(_puqmgr, _pool, _puq, fmt, ...) PUQMGR_NOOP
#endif /* ! PUQMGR_DEBUG_EVENT */
#else   /* !PUQMGR_DEBUG_BUILD */
#define PUQMGR_PRINT(fmt, ...)                      PUQMGR_NOOP
#define PUQMGR_DEBUG(_debug_expr_)                  PUQMGR_NOOP
#define PUQMGR_ASSERT(_assert_expr_)                PUQMGR_NOOP
#define PUQMGR_POOL_EVENT(_puqmgr, _pool, fmt, ...) PUQMGR_NOOP
#define PUQMGR_PUQ_EVENT(_puqmgr, _pool, _puq, fmt, ...) PUQMGR_NOOP
#endif  /* !PUQMGR_DEBUG_BUILD */

//  Enables Verbose Tracing of internal FSM transitions, Function entry / exit
#if defined(PUQMGR_TRACE_BUILD)
#define PUQMGR_TRACE_FUNC(_puqmgr) \
	PUQMGR_PRINT(PUQMGR_FMT "\n", PUQMGR_VAL(_puqmgr))
#define PUQMGR_TRACE(_trace_expr_)                  _trace_expr_
#else   /* !PUQMGR_TRACE_BUILD */
#define PUQMGR_TRACE_FUNC(_puqmgr)                  PUQMGR_NOOP
#define PUQMGR_TRACE(_trace_expr_)                  PUQMGR_NOOP
#endif  /* !PUQMGR_TRACE_BUILD */

//  Statistics Counters
#if defined(PUQMGR_STATS_BUILD)
#define PUQMGR_STATS(_stats_expr_)                  _stats_expr_
#define PUQMGR_POOL_STAT_INCR(_puqmgr_pool, _var) \
	((_puqmgr_pool)->stats._var++)
#else
#define PUQMGR_STATS(_stats_expr_)                  PUQMGR_NOOP
#define PUQMGR_POOL_STAT_INCR(_puqmgr_pool, _var)   PUQMGR_NOOP
#endif

//  Audit PUQMGR opaque pointer is valid.
#if defined(PUQMGR_AUDIT_BUILD)
#define PUQMGR_AUDIT(_audit_expr_)                  _audit_expr_
#define PUQMGR_AUDIT_MGR(_puqmgr) \
	ASSERT(((_puqmgr) != (puqmgr_t *)NULL) && ((_puqmgr)->self == (_puqmgr)));
#else   /* !PUQMGR_AUDIT_BUILD */
#define PUQMGR_AUDIT(_audit_expr_)                  PUQMGR_NOOP
#define PUQMGR_AUDIT_MGR(_puqmgr)                   PUQMGR_NOOP
#endif  /* !PUQMGR_AUDIT_BUILD */

/*
 * +--------------------------------------------------------------------------+
 *  Section Consistent Debug Formatting
 *  - Support for Buffered bprintf or Line printf
 *  - Support for table/column form or "label value" form
 *
 *  For Tabulated Column form: PUQMGR_###_HDR PUQMGR_###_TAB PUQMGR_###_VAL()
 *  For label value pair form: PUQMGR_###_FMT, PUQMGR_###_VAL()
 * +--------------------------------------------------------------------------+
 */

//  Buffered bprintf
#define PUQMGR_BPRINT(_buf, fmt, ...) ((_buf) ? \
	bcm_bprintf((_buf), fmt, ##__VA_ARGS__) : printf(fmt, ##__VA_ARGS__))

//  PUQ Manager Formatting
#define PUQMGR_FMT              "wl%d: %s:%u"
#define PUQMGR_VAL(_puqmgr)     PUQMGR_UNIT(_puqmgr), __FUNCTION__, __LINE__

//  PUQ Context Formatting
#define PUQMGR_PUQ_HDR          " IDX POOL_TYPE LIST FLAGS SCB PRIO"
#define PUQMGR_PUQ_TAB          " %3u %9s %4s 0x%3x %3u %4u"
#define PUQMGR_PUQ_FMT          " puq idx:%3u %9s %3s flags:0x%2x " \
	                            " flowid:%3u prio:%u"
#define PUQMGR_PUQ_VAL(_puq)    PUQMGR_PUQ_IDX(_puq), \
	                            (PUQMGR_PUQ_TYPE(_puq) < PUQMGR_PUQ_TYPE_MAX) \
	                                ? _puqmgr_pool_name[PUQMGR_PUQ_TYPE(_puq)] \
	                                : "UNK", \
	                            (PUQMGR_PUQ_LIST_IDX(_puq) < PUQMGR_LIST_MAX) \
	                                ? _puqmgr_list_name[PUQMGR_PUQ_LIST_IDX(_puq)] \
	                                : "UNK", \
	                            PUQMGR_PUQ_FLAGS(_puq), \
	                            (_puq)->flowid, (_puq)->prio

//  PUQ Pool Statistics Formatting
#define PUQMGR_STATS_HDR        " A_RQST A_FAIL F_RQST F_PGOS F_FLSH F_CLRS"
#define PUQMGR_STATS_TAB        " %6u %6u %6u %6u %6u %6u"
#define PUQMGR_STATS_FMT        " alloc[rqst %u fail %u]" \
	                            " free[rqst %u pout %u clrs %u]"
#define PUQMGR_STATS_VAL(_stats) \
	(_stats)->alloc.requests, (_stats)->alloc.failures, \
	(_stats)->free.requests, (_stats)->free.pageouts, \
	(_stats)->free.clears

//  PUQ Pool Formatting
#define PUQMGR_POOL_FMT         " pool %s range[%d:%d] total %u IDL %u" \
	                            " CLR %u SCH %u D11 %u [D11_SCH %u] ORP %u PGI %u PGO %u"
#define PUQMGR_POOL_VAL(_pool) _puqmgr_pool_name[(_pool)->puq_type], \
	                            (_pool)->idx_lo, (_pool)->idx_hi, \
	                            ((_pool)->idx_hi - (_pool)->idx_lo + 1), \
	                            (_pool)->fsm_lists[PUQMGR_LIST_IDL].cnt, \
	                            (_pool)->fsm_lists[PUQMGR_LIST_CLR].cnt, \
	                            (_pool)->fsm_lists[PUQMGR_LIST_SCH].cnt, \
	                            (_pool)->fsm_lists[PUQMGR_LIST_D11].cnt, \
	                            (_pool)->d11_sch_link_cnt, \
	                            (_pool)->fsm_lists[PUQMGR_LIST_ORP].cnt, \
	                            (_pool)->fsm_lists[PUQMGR_LIST_PGI].cnt, \
	                            (_pool)->fsm_lists[PUQMGR_LIST_PGO].cnt

/*
 * +--------------------------------------------------------------------------+
 *  Section: PUQ Manager macros and constants
 * +--------------------------------------------------------------------------+
 */

//  See puqmgr_key_t: 12b puq_idx and 4bit puq_type, are both set to ~0.
#define PUQMGR_PUQ_KEY_INV      ((uint16)~0) /* See puqmgr_puq_key_t */
#define PUQMGR_LIST_IDX_INV     (0xF)        /* See 4b puqmgr_puq_t::list_idx */

//  Use BCM_SBF, BCM_GBF, for multiple field operations, otherwise use bitfields
//  Reference puqmgr_puq_key_t
#define PUQMGR_PUQ_KEY_PUQ_IDX_SHIFT                0
#define PUQMGR_PUQ_KEY_PUQ_IDX_MASK \
	(0x0FFF << PUQMGR_PUQ_KEY_PUQ_IDX_SHIFT)
#define PUQMGR_PUQ_KEY_PUQ_TYPE_SHIFT               12
#define PUQMGR_PUQ_KEY_PUQ_TYPE_MASK \
	(0x000F << PUQMGR_PUQ_KEY_PUQ_TYPE_SHIFT)
//  Reference puqmgr_puq_t::fsm[list_idx:4, flags:4]
#define PUQMGR_PUQ_FSM_LIST_IDX_SHIFT               0
#define PUQMGR_PUQ_FSM_LIST_IDX_MASK \
	(0xF << PUQMGR_PUQ_FSM_LIST_IDX_SHIFT)
#define PUQMGR_PUQ_FSM_FLAGS_SHIFT                  4
#define PUQMGR_PUQ_FSM_FLAGS_MASK \
	(0xF << PUQMGR_PUQ_FSM_FLAGS_SHIFT)

#define PUQMGR_PUQ_SCH_MAP_MASK                     0xF

/*
 * +--------------------------------------------------------------------------+
 *  Section: PUQ Manager structure definitions
 * +--------------------------------------------------------------------------+
 *
 *  A PUQ Manager puqmgr_t has PUQMGR_PUQ_TYPE_MAX number of PUQ-Type Pools in
 *  puqmgr_pool_t pool_table indexed by puqmgr_puq_type_t.
 *
 *  Each PUQ ID is tracked in a PUQ Context puqmgr_puq_t, of size 16Bytes. The
 *  PUQ Manager instantiates the total puqmgr_puq_t objects, and initializes
 *  the PUQ Contexts with the designated PUQ_ID. Each PUQ Context has a dll_t
 *  puqmgr_puq_t::node.
 *
 *  The PUQ Manager uses a per-Pool Finite State Machine, comprised of a set of
 *  PUQ Lists puqmgr_list_t, and a per PUQ Context FSM flags. A PUQ Context
 *  transitions between Lists with self contained flags and list_idx to encode
 *  FSM run-time state (asynchronous programming paradigm particularly in dongle
 *  mode).
 * +--------------------------------------------------------------------------+
 */
typedef enum puqmgr_free_policy
{
	PUQMGR_FREE_POLICY_ON_DEMAND,       // Free a PUQ on demand
	PUQMGR_FREE_POLICY_ON_CLR           // Free a PUQ upon entering clr dll
} puqmgr_free_policy_t;
#define PUQMGR_FREE_POLICY_DEFAULT  PUQMGR_FREE_POLICY_ON_DEMAND

/*
 * +--------------------------------------------------------------------------+
 *  FSM flags carried in a PUQ Context
 *
 *  Flags pertaining to PUQs in CLR List
 *  #0. PUQMGR_CLR_PCB_UPD_PEND: PUQ is flagged as PUQ Control Block Update pending
 *
 *  Flags pertaining to PUQs in SCHED List
 *  #0. PUQMGR_SCH_PCB_UPD_PEND: PUQ is flagged as PUQ Control Block Update pending
 *  #1. PUQMGR_SCH_FREE_PEND: PUQ Free pending a Scheduler Unlink
 *
 *  Flags pertaining to PUQs in LMAC D11 List
 *  #0. PUQMGR_D11_SCH_LINK : PUQ is flagged as SCH linked
 *  #1. PUQMGR_D11_FREE_PEND: PUQ Free pending a LMAC Unlink
 *
 * +--------------------------------------------------------------------------+
 */
typedef enum puqmgr_fsm_flags           // PUQ Manager Finite State Machine Flag
{
	PUQMGR_FSM_FLAG0    = (1 << 0),     // Flag #0
	PUQMGR_FSM_FLAG1    = (1 << 1),     // Flag #1
	PUQMGR_FSM_FLAG2    = (1 << 2),     // Flag #2
	PUQMGR_FSM_FLAG3    = (1 << 3),     // Flag #3

	// PUQ Context FSM Flags while a PUQ Context resides in CLR List
	PUQMGR_CLR_PCB_UPD_PEND = PUQMGR_FSM_FLAG0,

	// PUQ Context FSM Flags while a PUQ Context resides in SCH List
	PUQMGR_SCH_PCB_UPD_PEND = PUQMGR_FSM_FLAG0,
	PUQMGR_SCH_FREE_PEND    = PUQMGR_FSM_FLAG1,

	// PUQ Context FSM Flags while a PUQ Context resides in D11 List
	PUQMGR_D11_SCH_LINK     = PUQMGR_FSM_FLAG0,
	PUQMGR_D11_FREE_PEND    = PUQMGR_FSM_FLAG1,

	// Implementation Caveat: Maximum number of fsm_flags = 4 !
} puqmgr_fsm_flags_t;

/*
 * +--------------------------------------------------------------------------+
 *  Types of PUQ Lists maintained per Pool, used by PUQ Manager FSM.
 * +--------------------------------------------------------------------------+
 */
typedef enum puqmgr_list_idx            // OWNED-BY | PUQ STATUS
{                                       // -------- | -------------------------
	PUQMGR_LIST_IDL     = 0,            //  PUQMGR  | is idling

	PUQMGR_LIST_CLR     = 1,            //  UMAC    | is empty and SCB Linked
	PUQMGR_LIST_SCH     = 2,            //  Sched   | is empty and SCH reserved

	PUQMGR_LIST_D11     = 3,            //  LMAC    | has pkts and LMAC linked

	PUQMGR_LIST_PGI     = 4,            //  PUQPGR  | under PAGEIN  by HWA/PQP
	PUQMGR_LIST_PGO     = 5,            //  PUQPGR  | under PAGEOUT by HWA/PQP

	PUQMGR_LIST_ORP     = 6,            //  Orphan  | is idl but can't be reused

	PUQMGR_LIST_MAX     = 7             //  Total lists must be less than 15

} puqmgr_list_idx_t;

#define PUQMGR_LIST_INV         (~0)

/*
 * +--------------------------------------------------------------------------+
 *  An instance of a PUQ List in a PUQ Pool, used by PUQ Manager FSM.
 *  A PUQ List includes: a double linked list-head; a puqmgr_list_idx_t to self
 *  identify and used as an index into puqmgr_pool_t::list[]; and a count of
 *  number of PUQ Contexts held in the dll.
 *
 *  See PUQ Manager Helper routine with prefix __puqmgr_list
 * +--------------------------------------------------------------------------+
 */
typedef struct puqmgr_list
{
	dll_t               dll;            // list[head, tail]
	uint16              idx;            // List index, see puqmgr_list_idx_t
	uint16              cnt;            // Count of PUQs Context in List
} puqmgr_list_t;                        // 12B per List

/*
 * +--------------------------------------------------------------------------+
 *  Encode PUQ_IDX and puqmgr_puq_t in a uint16 puq_key_t.
 *  Maximum number of PUQ_ID is 4096 and Maximum number of PUQ type Pools is 16.
 * +--------------------------------------------------------------------------+
 */
typedef union puqmgr_puq_key
{
	uint16              u16;
	struct {
		uint16          puq_idx   : 12; // PUQ Idx in low 12bits of 16b key
		uint16          puq_type  :  4; // PUQ Type in upper 4bits of 16b key
	};
} puqmgr_puq_key_t;

#if defined(PUQMGR_STATS_BUILD)
/*
 * +--------------------------------------------------------------------------+
 *  PUQ Statistics maintained in a PUQ Manager's Pool
 * +--------------------------------------------------------------------------+
 */
typedef struct puqmgr_stats
{
	struct {
		uint32          requests;
		uint32          failures;
	} alloc;                            // Stats related to puqmgr_alloc_puq()
	struct {
		uint32          requests;
		uint32          pageouts;
		uint32          scheduler;      // Scheduler reserved
		uint32          clears;
	} free;                             // Stats related to puqmgr_free_puq()

} puqmgr_stats_t;
#endif /* PUQMGR_STATS_BUILD */

/*
 * +--------------------------------------------------------------------------+
 *  A PUQ Context, is composed of: Handle(s) and FSM
 *
 *  HANDLE:
 *      puqmgr_puq_key_t key : A 16bit PUQ key is opaquely carried in the WLAN
 *          protocol stack and identifies a PUQ Context. This puq_key is saved
 *          in each PUQ Context and may be used by the PUQ Manager to locate
 *          the PUQ Context and the PUQ type (BA and MLO Pool variants of the
 *          Physical PUQ).
 *      tuple<u16 flowid, u8 prio> : Handle in a PUQ Context to identify the
 *          SCB Queue (reverse handle into WLAN protocol stack, for call backs).
 *
 *  FSM:
 *      dll_t node : for managing a PUQ Context in one of the PUQ Pool's List.
 *      list_idx :  used by FSM to identify back the Pool's List in which the
 *          PUQ Context resides,
 *      flags : 4 flags per List type, to help FSM transitions
 *      param : 16 bit runtime state, as scratch pad for FSM transitions.
 * +--------------------------------------------------------------------------+
 */
typedef struct puqmgr_puq               // PUQ Context
{
	dll_t               node;           // dll::node to manage PUQ ctxs in dlls

	union {
		struct {
			uint16     sch_map    : 4;  // Scheduled Link MAP for the PUQ
			uint16     unused     : 12; // Unused bits
		};
		uint16          u16;
	} fsm_param;      // params used in fsm
	union {
		struct {
			uint8       list_idx  : 4;  // Index into puqmgr_pool_t::fsm_lists[]
			uint8       flags     : 4;  // See puqmgr_puq_flags_t
		};
		uint8           u8;             // 8bit fsm state
	} fsm;

	// Handles: tuple[flowid, prio] identifies a SCB priority queue
	uint8               prio;           // Traffic priority
	uint16              flowid;         // Flowid is same as SCB_FLOWID(scb)

	// u16 key carried by WLAN Protocol stack to identify a PUQ Context.
	puqmgr_puq_key_t    key;            // identifies self [puq_idx, puq_type]

} puqmgr_puq_t;

/*
 * +--------------------------------------------------------------------------+
 *  PUQ Manager manages a set of PUQs with contiguous PUQ indices in a PUQ pool.
 *  PUQ Manager uses a set of FSM PUQ Lists to track the PUQ Contexts and a
 *  set of FSM policy / feature flags.
 *  PUQ Contexts, whose PUQ IDs have been statically reserved are counted in a
 *  the Pool.
 *  All statically reserved PUQ Contexts from all Pools are transferred to the
 *  PUQ Manager's reserved list, see puqmgr_t::list_rsv
 * +--------------------------------------------------------------------------+
 */
typedef struct puqmgr_pool              // PUQ Pool Context
{
	puqmgr_list_t       fsm_lists[PUQMGR_LIST_MAX];
	uint8               policy;         // Pool Feature flags or policies
	uint8               puq_type;       // Type of the pool
	uint16              rsv_cnt;        // Statically reserved PUQs count
	uint16              idx_lo;         // PUQ pool start index
	uint16              idx_hi;         // PUQ pool end index
	uint16              d11_sch_link_cnt; // PUQ count in D11, co-owned by sched
#if defined(PUQMGR_STATS_BUILD)
	puqmgr_stats_t      stats;          // Alloc and Free stats per pool
#endif
} puqmgr_pool_t;

/*
 * +--------------------------------------------------------------------------+
 *  Singleton PUQ Manager
 *
 *  Implementation Note: Table of PUQs and PUQ_POOL, with array indexed access
 *     e.g. puqmgr_puq_t  * puq  = puqmgr::puq_table[puq_idx]
 *     e.g. puqmgr_pool_t * pool = puqmgr::pool_table[puq_type]
 *  See PUQ Manager Accessor Macros: __puqmgr_puq() and __puqmgr_pool()
 * +--------------------------------------------------------------------------+
 */
struct puqmgr                           // PUQ Manager Context
{
	uint                unit;           // wlc->pub->unit
	wlc_info_t        * wlc;            // Handle to AP's wlc_info_t
	osl_t             * osh;            // Handle to AP's osl_t

	puqmgr_callback_fn_t cb_fn;         // PUQ cb fn
	puqmgr_audit_cb_fn_t audit_cb_fn;   // PUQ Audit cb fn

	puqmgr_puq_t      * puq_table;      // Table of puqmgr_puq_t objects
	puqmgr_pool_t     * pool_table;     // Table of puqmgr_pool_t objects
	uint16              puqs_total;     // PUQ index [0..puqs_total)

	puqmgr_list_t       list_rsv;       // List of Pool's reserved PUQ Contexts

	puqmgr_t          * self;           // Audit of exported puqmgr_t handle
};  // See puqmgr_t in wlc_types.h

/*
 * +--------------------------------------------------------------------------+
 *  Section: PUQ Manager Global variables
 * +--------------------------------------------------------------------------+
 */

//  Debug string corresponding to enum listing in puqmgr_puq_type_t
static const char * _puqmgr_pool_name[PUQMGR_PUQ_TYPE_MAX] = {
	"LCL_SMALL", "LCL_MED", "LCL_LARGE", "LCL_EXTRA_LARGE",
	"MLO_SMALL", "MLO_MED", "MLO_LARGE", "MLO_EXTRA_LARGE"
};

#if defined(PUQMGR_DEBUG_BUILD) && defined(PUQMGR_DEBUG_EVENT)
//  Debug string corresponding to enum listing in puqmgr_free_op_t
static const char * _puqmgr_free_op_name[PUQMGR_FREE_OP_MAX] = {
	"DEALLOC", "UNLINK", "CHGTYPE", "FORCE"
};
#endif /* PUQMGR_DEBUG_BUILD && PUQMGR_DEBUG_EVENT */

//  Debug string corresponding to enum listing in puqmgr_puq_link_t
static const char * _puqmgr_puq_link_name[PUQMGR_PUQ_LINK_MAX] = {
	"MGR", "SCB", "SCH", "D11", "ORP", "PGR"
};

//  Debug string corresponding to enum listing in puqmgr_list_idx_t
static const char * _puqmgr_list_name[PUQMGR_LIST_MAX] = {
	"IDL", "CLR", "SCH", "ACT", "PGI", "PGO", "ORP"
};

/*
 * +--------------------------------------------------------------------------+
 *  Section: PUQ Manager accessors and helper macros
 * +--------------------------------------------------------------------------+
 */

//  PUQ Manager shares the same wl::unit
#define PUQMGR_UNIT(_puqmgr)        ((_puqmgr)->unit)

//  PUQ Context Accessors
#define PUQMGR_PUQ_IDX(_puq)        (_puq)->key.puq_idx
#define PUQMGR_PUQ_TYPE(_puq)       (_puq)->key.puq_type
#define PUQMGR_PUQ_KEY(_puq)        (_puq)->key.u16

//  PUQ Context FSM Accessors
#define PUQMGR_PUQ_LIST_IDX(_puq)   (_puq)->fsm.list_idx
#define PUQMGR_PUQ_FLAGS(_puq)      (_puq)->fsm.flags
#define PUQMGR_PUQ_PARAM(_puq)      (_puq)->fsm_param
#define PUQMGR_PUQ_PARAM_SCH_MAP(_puq) (_puq)->fsm_param.sch_map

//  PUQ is reserved and stayed in list_rsv
#define PUQMGR_PUQ_RESERVED(_puq) \
	((PUQMGR_PUQ_LIST_IDX((_puq)) == PUQMGR_LIST_D11) && ((_puq)->flowid == ID16_INVALID))

/*
 * +--------------------------------------------------------------------------+
 *  Section: PUQ Manager Helper Routines forward declaration
 * +--------------------------------------------------------------------------+
 */

#if defined(PUQMGR_BCMDBG_DUMP)
// PUQ Manager: Debug dump Forward declarations
static void _puqmgr_dump_puq(puqmgr_t * puqmgr, puqmgr_puq_t * puq,
                             struct bcmstrbuf * b, bool tabulated);
static void _puqmgr_dump_list(puqmgr_t * puqmgr, puqmgr_list_t * list,
                              struct bcmstrbuf * b);
static void _puqmgr_dump_pool(puqmgr_t * puqmgr, puqmgr_pool_t * pool,
                              struct bcmstrbuf * b, bool verbose);
#endif  /*  PUQMGR_BCMDBG_DUMP */

//  PUQ Manager: Constructor and Destructor
static void _puqmgr_reset_puq(puqmgr_t * puqmgr, puqmgr_puq_t * puq);
#if defined(PUQMGR_DEBUG_BUILD)
static void __puqmgr_config_print(puqmgr_config_t * puqmgr_config);
#endif  /*  PUQMGR_DEBUG_BUILD */
static puqmgr_t * _puqmgr_init(puqmgr_t * puqmgr,
                                puqmgr_config_t * puqmgr_config);

//  PUQ Manager Allocation Deallocation Helpers
static void _puqmgr_free_op(puqmgr_t * puqmgr,
                            puqmgr_pool_t * pool, puqmgr_puq_t * puq,
                            puqmgr_free_op_t free_op);

//  PUQ Manager FSM Helper Routines to link / unlink subsystem ownerships
static void _puqmgr_link_sch(puqmgr_t * puqmgr, puqmgr_puq_t * puq,
                             puqmgr_pool_t *pool, puqmgr_list_idx_t list_idx);
static void _puqmgr_link_d11(puqmgr_t  * puqmgr, puqmgr_puq_t * puq,
                              puqmgr_pool_t * pool, puqmgr_list_idx_t list_idx);

static void _puqmgr_unlink_sch(puqmgr_t * puqmgr, puqmgr_puq_t * puq,
                               puqmgr_pool_t * pool);
static void _puqmgr_unlink_d11(puqmgr_t  * puqmgr, puqmgr_puq_t * puq,
                                puqmgr_pool_t * pool);

/*
 * +--------------------------------------------------------------------------+
 *  Section: Fetch various table-managed PUQ Manager entities.
 *  Built in audit, when PUQMGR_DEBUG_BUILD is defined, with revese audit.
 * +--------------------------------------------------------------------------+
 */
static INLINE puqmgr_puq_t * // Fetch a puqmgr_puq_t given its puq_idx
__puqmgr_puq(puqmgr_t * puqmgr, uint16 puq_idx)
{
	puqmgr_puq_t * puq;
	PUQMGR_ASSERT(puq_idx < puqmgr->puqs_total);
	puq = &puqmgr->puq_table[puq_idx];
	PUQMGR_ASSERT(puq_idx == PUQMGR_PUQ_IDX(puq)); // reverse audit
	return puq;
}   // __puqmgr_puq()

static INLINE puqmgr_pool_t * // Fetch PUQ Pool given the Pool's PUQ Type
__puqmgr_pool(puqmgr_t * puqmgr, puqmgr_puq_type_t puq_type)
{
	puqmgr_pool_t * pool;
	PUQMGR_ASSERT(puq_type < PUQMGR_PUQ_TYPE_MAX);
	pool = &puqmgr->pool_table[puq_type];
	PUQMGR_ASSERT(puq_type == pool->puq_type); // reverse audit
	return pool;
}   // __puqmgr_pool()

static INLINE puqmgr_list_t * // Fetch puqmgr_list_t, given puqmgr_list_idx_t
__puqmgr_list(puqmgr_pool_t * pool, puqmgr_list_idx_t list_idx)
{
	puqmgr_list_t * list;
	PUQMGR_ASSERT(list_idx < PUQMGR_LIST_MAX);
	list = &pool->fsm_lists[list_idx];
	PUQMGR_ASSERT(list_idx == list->idx); // reverse audit
	return list;
}   // __puqmgr_list()

static INLINE uint16 // Total PUQ Contexts designated to a Pool, not incld rsv
__puqmgr_pool_puq_total(puqmgr_pool_t * pool)
{
	return ((pool->idx_hi - pool->idx_lo + 1) - pool->rsv_cnt);
}   // __puqmgr_pool_puq_total()

/*
 * +--------------------------------------------------------------------------+
 *  Section: PUQ Manager's List puqmgr_list_t abstract data type
 *  Built in audit, when PUQMGR_DEBUG_BUILD is defined.
 * +--------------------------------------------------------------------------+
 */
static INLINE void // Initialize a PUQ Manager List
__puqmgr_list_init(puqmgr_list_t * list, uint16 list_idx)
{
	dll_init(&list->dll);
	list->cnt = 0;
	list->idx = list_idx;
}   // __puqmgr_list_init()

static INLINE uint16 // Determine number of PUQ contexts residing in List
__puqmgr_list_cnt(puqmgr_list_t * list)
{
	if (list->cnt == 0) {
		PUQMGR_ASSERT(dll_empty(&list->dll));
	}
	return list->cnt;
}   // __puqmgr_list_cnt()

static INLINE puqmgr_puq_t * // Locate PUQ Context at head of a non-empty List
__puqmgr_list_head(puqmgr_list_t * list)
{
	dll_t * dll_node = dll_head_p(&list->dll); // Locate List's head node
	puqmgr_puq_t * puq  = CONTAINEROF(dll_node, puqmgr_puq_t, node);
	PUQMGR_ASSERT(__puqmgr_list_cnt(list) != 0); // non-empty list
	PUQMGR_ASSERT(list->idx == PUQMGR_PUQ_LIST_IDX(puq));
	return puq;
}   // __puqmgr_list_head()

static INLINE void // Delete the PUQ Context from a specified PUQ list
__puqmgr_list_delete(puqmgr_list_t * list, puqmgr_puq_t * puq)
{
	PUQMGR_ASSERT(list->idx == PUQMGR_PUQ_LIST_IDX(puq));
	PUQMGR_ASSERT(list->cnt > 0);
	// PUQMGR_AUDIT_BUILD: reset PUQ's list_idx while PUQ Context is
	// temporarily not in any list.
	PUQMGR_AUDIT(PUQMGR_PUQ_LIST_IDX(puq) = PUQMGR_LIST_INV);
	dll_delete(&puq->node);
	list->cnt--;
}   // __puqmgr_list_delete()

static INLINE void // Append a PUQ Context to List
__puqmgr_list_append(puqmgr_list_t * list, puqmgr_puq_t * puq)
{
	PUQMGR_PUQ_LIST_IDX(puq) = list->idx;
	dll_append(&list->dll, &puq->node); // at List tail
	list->cnt++;
}   // __puqmgr_list_append()

static INLINE void // Transfer a PUQ Context from src list and to dst List
__puqmgr_list_transfer(puqmgr_list_t * list_src, puqmgr_list_t * list_dst,
    puqmgr_puq_t * puq) // int list_op
{
	__puqmgr_list_delete(list_src, puq);
	__puqmgr_list_append(list_dst, puq);
}   // __puqmgr_list_transfer()

/*
 * +--------------------------------------------------------------------------+
 *  Section PUQ Manager: Audit
 *
 *  These Audit exported APIs, implementation needs to be explicitly enabled
 *  at compile-time by defining PUQMGR_AUDIT_BUILD, see above.
 *
 *  Enable PUQMGR_AUDIT_BUILD during PUQMGR development and integration.
 *
 *  Return: BCME_OK for Audit Success
 * +--------------------------------------------------------------------------+
 */

#ifdef PUQMGR_AUDIT_BUILD
//  Placeholder audits of PUQ Context, PUQ Lists and PUQ Pools
static int _puqmgr_audit_puq(puqmgr_t * puqmgr, puqmgr_puq_t * puq,
                             puqmgr_puq_type_t puq_type,
                             puqmgr_list_idx_t list_idx);
static int _puqmgr_audit_list(puqmgr_t * puqmgr, puqmgr_list_t * list,
                              puqmgr_puq_type_t puq_type);
static int _puqmgr_audit_pool(puqmgr_t * puqmgr, puqmgr_pool_t * pool);

static int // Audit a PUQ Context
_puqmgr_audit_puq(puqmgr_t * puqmgr, puqmgr_puq_t * puq,
                  puqmgr_puq_type_t puq_type, puqmgr_list_idx_t list_idx)
{
	int ret = BCME_OK;

	ASSERT(puq >= &puqmgr->puq_table[0] &&
		puq <= &puqmgr->puq_table[puqmgr->puqs_total]);
	ASSERT(puq_type == PUQMGR_PUQ_TYPE(puq));
	ret |= (puq_type == PUQMGR_PUQ_TYPE(puq)) ? BCME_OK : BCME_ERROR;
	ASSERT(list_idx == PUQMGR_PUQ_LIST_IDX(puq));
	ret |= (list_idx == PUQMGR_PUQ_LIST_IDX(puq)) ? BCME_OK : BCME_ERROR;

	return ret;
}   // _puqmgr_audit_puq()

static int // Audit a Pool's List of PUQ Contexts
_puqmgr_audit_list(puqmgr_t * puqmgr, puqmgr_list_t * list,
                   puqmgr_puq_type_t puq_type)
{
	int ret = BCME_OK;
	dll_t * dll_iter;
	uint32 puqs_cnt = 0;
	uint16 list_idx = list->idx;
	uint16 list_cnt = __puqmgr_list_cnt(list);

	ASSERT(list_idx < PUQMGR_LIST_MAX);
	dll_for_each(dll_iter, &list->dll) // iterate over each PUQ in the List
	{
		puqmgr_puq_t * puq = CONTAINEROF(dll_iter, puqmgr_puq_t, node);

		ret |= _puqmgr_audit_puq(puqmgr, puq, puq_type, list_idx);
		puqs_cnt++; // iterated over one more puq

		ASSERT(puqs_cnt <= list_cnt);
		if (puqs_cnt > list_cnt) break; // break out of a possible dll loop
	}
	ASSERT(puqs_cnt == list_cnt);
	ret = ((puqs_cnt == list_cnt) && (ret == BCME_OK))
	    ? BCME_OK : BCME_ERROR;

	return ret;
}   // _puqmgr_audit_list()

static int // Audit a PUQ pool
_puqmgr_audit_pool(puqmgr_t * puqmgr, puqmgr_pool_t * pool)
{
	int ret = BCME_OK;
	int tracked, designated;
	puqmgr_list_idx_t list_idx;

	if (pool->idx_lo == PUQMGR_PUQ_IDX_INV) { // Empty Pool
		return ret;
	}

	tracked = 0;
	for (list_idx = 0; list_idx < PUQMGR_LIST_MAX; ++list_idx)
	{
		puqmgr_list_t * list = __puqmgr_list(pool, list_idx);
		ret |= _puqmgr_audit_list(puqmgr, list, pool->puq_type);
		tracked += list->cnt; // cummulate PUQs tracked in Pool's list
	}

	// Pool designated: excluding the reserved moved into Manager's rsv_dll
	designated  = __puqmgr_pool_puq_total(pool);

	ASSERT(tracked == designated);
	ret = ((tracked == designated) && (ret == BCME_OK)) ? BCME_OK : BCME_ERROR;

	return ret;
}   // _puqmgr_audit_pool()
#endif /* PUQMGR_AUDIT_BUILD */

int // Audit a PUQ Manager, to include, one or all of its pools
puqmgr_audit(puqmgr_t * puqmgr, puqmgr_puq_type_t puq_type)
{
	int ret = BCME_OK;
	if (!puqmgr) return BCME_NOTUP;
	PUQMGR_AUDIT_MGR(puqmgr); // exported API, audit puqmgr handle

#ifdef PUQMGR_AUDIT_BUILD
	ASSERT(puq_type <= PUQMGR_PUQ_TYPE_MAX);

	// Audit selected or all pools
	if (puq_type < PUQMGR_PUQ_TYPE_MAX) // Explicitly selected pool
	{
		puqmgr_pool_t * pool = __puqmgr_pool(puqmgr, puq_type);
		ret |= _puqmgr_audit_pool(puqmgr, pool);
	}
	else if (puq_type == PUQMGR_PUQ_TYPE_ALL) // implying all Pools
	{
		for (puq_type = 0; puq_type < PUQMGR_PUQ_TYPE_MAX; ++puq_type)
		{
			puqmgr_pool_t * pool = __puqmgr_pool(puqmgr, puq_type);
			ret |= _puqmgr_audit_pool(puqmgr, pool);
		}
	} else {
		ret = BCME_BADARG; // invalid puq_type argument
	}
#endif /* PUQMGR_AUDIT_BUILD */

	return ret;
}   // puqmgr_audit()

static void // Clear PUQ_ID binding to SCB
_puqmgr_reset_puq(puqmgr_t * puqmgr, puqmgr_puq_t * puq)
{
	puq->fsm_param.u16 = 0;
	puq->fsm.flags  = 0;
	// Invalidate reverse links just before transitiong to IDLE List
	puq->flowid = ~0;
	puq->prio = ~0;
}   // _puqmgr_reset_puq()

/*
 * +--------------------------------------------------------------------------+
 *  Section PUQ Manager: Debug dump
 * +--------------------------------------------------------------------------+
 */
#if defined(PUQMGR_BCMDBG_DUMP)
static void // dump a puq, in either tabulated or "label:value" format
BCMPAGEABLEFN(_puqmgr_dump_puq)(puqmgr_t * puqmgr, puqmgr_puq_t * puq,
                 struct bcmstrbuf * b, bool tabulated)
{
	if (tabulated) {
		PUQMGR_BPRINT(b, "\t\t" PUQMGR_PUQ_TAB, PUQMGR_PUQ_VAL(puq));
	}
	else {
		PUQMGR_BPRINT(b, "\t\t" PUQMGR_PUQ_FMT, PUQMGR_PUQ_VAL(puq));
	}
	PUQMGR_BPRINT(b, "\n");
}   // _puqmgr_dump_puq()

static void // dump all puq(s) in a list in tabulated format
BCMPAGEABLEFN(_puqmgr_dump_list)(puqmgr_t * puqmgr, puqmgr_list_t * list,
                  struct bcmstrbuf * b)
{
	bool tabulated = TRUE;
	dll_t * dll_iter;

	PUQMGR_BPRINT(b, "\tPUQ LIST %s:\n", _puqmgr_list_name[list->idx]);
	PUQMGR_BPRINT(b, "\t\t" PUQMGR_PUQ_HDR);
	PUQMGR_BPRINT(b, "\n");

	dll_for_each(dll_iter, &list->dll)
	{
		puqmgr_puq_t * puq = CONTAINEROF(dll_iter, puqmgr_puq_t, node);
		_puqmgr_dump_puq(puqmgr, puq, b, tabulated);
	}
}   // _puqmgr_dump_list()

static void // Dump Pool, and if verbose, dump all non-empty pool's puq(s)
BCMPAGEABLEFN(_puqmgr_dump_pool)(puqmgr_t * puqmgr, puqmgr_pool_t * pool,
                  struct bcmstrbuf * b, bool verbose)
{
	puqmgr_list_idx_t list_idx;
	PUQMGR_BPRINT(b, PUQMGR_POOL_FMT "\n", PUQMGR_POOL_VAL(pool));

	PUQMGR_STATS(PUQMGR_BPRINT(b, "\tSTATS:: " PUQMGR_STATS_FMT "\n",
	                              PUQMGR_STATS_VAL(&pool->stats)));
	if (!verbose) // if not verbose return
		return;

	// Iterate over all lists, dumping non-empty List(s)
	for (list_idx = 1 /* skip IDL */; list_idx < PUQMGR_LIST_MAX; ++list_idx)
	{
		puqmgr_list_t * list = &pool->fsm_lists[list_idx];
		if (__puqmgr_list_cnt(list)) { // Dump non-empty List
			_puqmgr_dump_list(puqmgr, list, b);
		}
	}
}   // _puqmgr_dump_pool()

static void // dump the puqmgr, if verbose dump the pools with same verbosity
BCMPAGEABLEFN(_puqmgr_dump)(puqmgr_t * puqmgr, struct bcmstrbuf * b, bool verbose)
{
	puqmgr_puq_type_t puq_type;

	PUQMGR_BPRINT(b, PUQMGR_REVISION ": PUQ Total:%u Reserved:%u\n",
	                 puqmgr->puqs_total, puqmgr->list_rsv.cnt);
	for (puq_type = 0; puq_type < PUQMGR_PUQ_TYPE_MAX; puq_type++)
	{
		puqmgr_pool_t * pool = __puqmgr_pool(puqmgr, puq_type);
		_puqmgr_dump_pool(puqmgr, pool, b, verbose);
	}
}   // _puqmgr_dump()

void // Dump a PUQ, specified by it's puq_idx in  "label:value" format
BCMPAGEABLEFN(puqmgr_dump_puq)(puqmgr_t * puqmgr, uint16 puq_idx)
{
	puqmgr_puq_t * puq;
	struct bcmstrbuf * b = NULL;
	bool tabulated = FALSE;

	if (!puqmgr) return;
	PUQMGR_AUDIT_MGR(puqmgr); // exported API, audit puqmgr handle

	if (puq_idx > puqmgr->puqs_total) {
		PUQMGR_BPRINT(b, "PUQMGR: Invalid %u, max = %d\n", puq_idx,
		                 (int)(puqmgr->puqs_total - 1));
		return;
	}
	puq = __puqmgr_puq(puqmgr, puq_idx);
	_puqmgr_dump_puq(puqmgr, puq, b, tabulated);
}   // puqmgr_dump_puq()

int // Dump a PUQ Manager in verbose into bcmstrbuf
BCMPAGEABLEFN(puqmgr_dump_buf)(void * puqmgr_handle, struct bcmstrbuf * b)
{
	bool verbose = TRUE;
	puqmgr_t * puqmgr = puqmgr_handle;
	PUQMGR_AUDIT_MGR(puqmgr);
	_puqmgr_dump(puqmgr, b, verbose);
	return BCME_OK;
}   // puqmgr_dump_buf()

void // Dump a specific PUQ Pool or entire PUQ Manager
BCMPAGEABLEFN(puqmgr_dump)(puqmgr_t * puqmgr, puqmgr_puq_type_t puq_type, bool verbose)
{
	struct bcmstrbuf * b = NULL;
	if (!puqmgr) return;
	PUQMGR_AUDIT_MGR(puqmgr); // exported API, audit puqmgr handle
	if (puq_type < PUQMGR_PUQ_TYPE_MAX) {
		puqmgr_pool_t * pool = __puqmgr_pool(puqmgr, puq_type);
		_puqmgr_dump_pool(puqmgr, pool, b, verbose);
		return;
	}
	_puqmgr_dump(puqmgr, b, verbose);
}   // puqmgr_dump()

#endif  /* PUQMGR_BCMDBG_DUMP */

/*
 * +--------------------------------------------------------------------------+
 *  Section PUQ Manager: Constructor / Configuration and Destructor
 * +--------------------------------------------------------------------------+
 */
#if defined(PUQMGR_DEBUG_BUILD)
static void
BCMATTACHFN(__puqmgr_config_print)(puqmgr_config_t * puqmgr_config)
{
	puqmgr_puq_type_t puq_type;
	for (puq_type = 0; puq_type < PUQMGR_PUQ_TYPE_MAX; ++puq_type)
	{
		PUQMGR_PRINT("\t\tPool[%s] Config: idx_lo:%u total:%u\n",
		             _puqmgr_pool_name[puq_type],
		             puqmgr_config->pool_config[puq_type].idx_lo,
		             puqmgr_config->pool_config[puq_type].total);
	}
}   // __puqmgr_config_print()
#endif  /*  PUQMGR_DEBUG_BUILD */

static puqmgr_t *
BCMATTACHFN(_puqmgr_init)(puqmgr_t * puqmgr, puqmgr_config_t * puqmgr_config)
{
	int puqs_total;
	uint16 puq_idx, rsv_idx;
	puqmgr_puq_type_t puq_type;

	PUQMGR_TRACE_FUNC(puqmgr);

	puqs_total = (int)puqmgr_config->puqs_total;

	// Mark all PUQs with an invalid puq_key, to audit a puq is not initialized
	// in mulitple pools.
	for (puq_idx = 0; puq_idx < puqs_total; ++puq_idx)
	{
		puqmgr_puq_t * puq = &puqmgr->puq_table[puq_idx];
		PUQMGR_PUQ_KEY(puq) = PUQMGR_PUQ_KEY_INV; // see below PUQ_AUDIT
	}

	/*
	 * All statically reserved PUQ Contexts for well known PUQ_IDs are tracked
	 * in the PUQMGR's list_rsv. The puqmgr_puq_t::key::type will identify the
	 * original PUQ type Pool from where the PUQ_ID was reserved.
	 * Technically, well known (reserved) TxFIFOs do not abide by <scb, prio>
	 * property of a PUQ. All PUQ Contexts corresponding to a reserved TxFIFO
	 * are placed in the puqmgr_t::list_rsv and flagged as an LMAC List.
	 */
	__puqmgr_list_init(&puqmgr->list_rsv, PUQMGR_LIST_D11);

	for (puq_type = 0; puq_type < PUQMGR_PUQ_TYPE_MAX; ++puq_type)
	{
		puqmgr_list_idx_t list_idx;
		puqmgr_pool_t * pool;
		puqmgr_pool_config_t * pool_config;

		// Setup the PUQ Type Pool given the pool's user configuration
		pool = &puqmgr->pool_table[puq_type];
		pool_config = &puqmgr_config->pool_config[puq_type];

		for (list_idx = 0; list_idx < PUQMGR_LIST_MAX; ++list_idx)
		{
			puqmgr_list_t * list = &pool->fsm_lists[list_idx];
			__puqmgr_list_init(list, list_idx); // Initialize Pool FSM lists
		}
		pool->policy = PUQMGR_FREE_POLICY_DEFAULT;
		pool->puq_type = puq_type;
		pool->rsv_cnt = 0;

		if (pool_config->total == 0) // No PUQ_IDs designated for pool
		{
			pool->idx_lo = PUQMGR_PUQ_IDX_INV;
			pool->idx_hi = PUQMGR_PUQ_IDX_INV - 1;
		}
		else // Assign PUQ Context into Pools IDLE list
		{
			pool->idx_lo = pool_config->idx_lo;
			pool->idx_hi = pool->idx_lo + (pool_config->total - 1);

			/* Initialize PUQ objects with puq_idx in range [idx_lo, idx_hi]
			 * and add these PUQs to the pool's idle list
			 */
			for (puq_idx = pool->idx_lo; puq_idx <= pool->idx_hi; ++puq_idx)
			{
				puqmgr_puq_t * puq = &puqmgr->puq_table[puq_idx];
				puqmgr_list_t * list_idl = __puqmgr_list(pool, PUQMGR_LIST_IDL);

				PUQMGR_ASSERT(PUQMGR_PUQ_KEY(puq) == PUQMGR_PUQ_KEY_INV);

				dll_init(&puq->node);

				PUQMGR_PUQ_IDX(puq) = puq_idx;
				PUQMGR_PUQ_TYPE(puq) = puq_type;
				// puq::key is READ_ONLY from now on !

				// Reset the PUQ Context: fsm.flags = 0, flow_id = ~0, prio = ~0
				_puqmgr_reset_puq(puqmgr, puq);
				__puqmgr_list_append(list_idl, puq); // Append to Idle list

			} // for puq_idx
		}

	} // for puq_type

	// Reserve PUQ_IDXs for well known TxFIFOs(MGMT, BCMC, SCAN, ...)
	ASSERT(puqmgr_config->puqs_reserve_total <= PUQMGR_PUQS_RESERVE_MAX);
	for (rsv_idx = 0; rsv_idx < puqmgr_config->puqs_reserve_total; ++rsv_idx)
	{
		puqmgr_puq_t * puq;
		puqmgr_pool_t * pool;
		puqmgr_list_t * list_idl;
		puqmgr_list_t * list_rsv;

		puq_idx = puqmgr_config->puqs_reserve[rsv_idx];
		puq = __puqmgr_puq(puqmgr, puq_idx);

		PUQMGR_ASSERT(PUQMGR_PUQ_KEY(puq) != PUQMGR_PUQ_KEY_INV);
		PUQMGR_ASSERT(PUQMGR_PUQ_TYPE(puq) < PUQMGR_PUQ_TYPE_MAX);

		// Remove puq from pool's idle dll and place into puqmgr reserve list
		pool = __puqmgr_pool(puqmgr, PUQMGR_PUQ_TYPE(puq));
		list_idl = __puqmgr_list(pool, PUQMGR_LIST_IDL); // Source list
		list_rsv = &puqmgr->list_rsv; // Destination list

		__puqmgr_list_transfer(list_idl, list_rsv, puq);
		pool->rsv_cnt++;
	}

	PUQMGR_TRACE_FUNC(puqmgr);

	return puqmgr;
}   // _puqmgr_init()

/*
 * +--------------------------------------------------------------------------+
 * Instantiate a PUQ Manager by allocating Pool and PUQ resources.
 * User defined puqmgr_config_t configuration is used to size up resources
 * and initialize the PUQ Manager and policy overrides.
 *
 * puqmgr_init() is invoked from scb module during scb attach, and uses the
 * helper routine _puqmgr_init() to complete initialization of PUQ Pools and
 * PUQ Contexts assigned to each PUQ Pool.
 *
 * Returns
 *      A puqmgr_t structure, or NULL in case of failure.
 * +--------------------------------------------------------------------------+
 */
puqmgr_t *
BCMATTACHFN(puqmgr_init)(wlc_info_t * wlc,
                         osl_t * osh,
                         uint unit,
                         puqmgr_config_t * puqmgr_config,
                         puqmgr_callback_fn_t puqmgr_cb_fn,
                         puqmgr_audit_cb_fn_t puqmgr_audit_cb_fn)
{
	puqmgr_t * puqmgr = NULL;
	void * memory = NULL;
	uint16 bytes, total_bytes;

	PUQMGR_ASSERT(wlc != (wlc_info_t*)NULL);
	PUQMGR_ASSERT(puqmgr_config != (puqmgr_config_t*)NULL);
	PUQMGR_ASSERT(puqmgr_config->puqs_total != 0);
	PUQMGR_ASSERT(puqmgr_cb_fn != NULL);
	PUQMGR_ASSERT(puqmgr_audit_cb_fn != NULL);

	PUQMGR_DEBUG(__puqmgr_config_print(puqmgr_config));

	total_bytes = 0;

	// Allocate a puqmgr_t
	bytes = sizeof(puqmgr_t);
	if ((memory = MALLOCZ(osh, bytes)) == NULL) {
		PUQMGR_ERROR(PUQMGR_FMT " OOM puqmgr %u bytes, malloced %d bytes\n",
			unit, __FUNCTION__, __LINE__, bytes, MALLOCED(osh));
		goto puqmgr_init_failure;
	}
	total_bytes += bytes;

	puqmgr = (puqmgr_t*)memory;

	puqmgr->wlc = wlc;
	puqmgr->osh = osh;
	puqmgr->unit = unit;

	PUQMGR_TRACE_FUNC(puqmgr);

	puqmgr->cb_fn = puqmgr_cb_fn;
	puqmgr->audit_cb_fn = puqmgr_audit_cb_fn;

	puqmgr->puqs_total = puqmgr_config->puqs_total;

	// Allocate a Table of puqmgr_puq_t objects
	bytes = sizeof(puqmgr_puq_t) * puqmgr->puqs_total;
	if ((memory = MALLOCZ(osh, bytes)) == NULL) {
		PUQMGR_ERROR(PUQMGR_FMT " OOM puq_table %u bytes, malloced %d bytes\n",
			PUQMGR_VAL(puqmgr), bytes, MALLOCED(osh));
		goto puqmgr_init_failure;
	}
	total_bytes += bytes;

	puqmgr->puq_table = (puqmgr_puq_t*)memory;

	// Allocate a table of puqmgr_pool_t objects
	bytes = sizeof(puqmgr_pool_t) * PUQMGR_PUQ_TYPE_MAX;
	if ((memory = MALLOCZ(osh, bytes)) == NULL) {
		PUQMGR_ERROR(PUQMGR_FMT " OOM pool_table %u bytes, malloced %d bytes\n",
			PUQMGR_VAL(puqmgr), bytes, MALLOCED(osh));
		goto puqmgr_init_failure;
	}
	total_bytes += bytes;

	puqmgr->pool_table = (puqmgr_pool_t*)memory;

	// Initialize PUQ pools and PUQs
	puqmgr->self = _puqmgr_init(puqmgr, puqmgr_config);

	// Now we can use PUQ Manager Accessor Macros, audit and debug dump

	if (puqmgr_audit(puqmgr, PUQMGR_PUQ_TYPE_MAX) == BCME_ERROR) {
		PUQMGR_ERROR(PUQMGR_FMT " puqmgr_audit failure\n", PUQMGR_VAL(puqmgr));
		goto puqmgr_init_failure;
	}

#if defined(PUQMGR_BCMDBG_DUMP)
	puqmgr_dump(puqmgr, PUQMGR_PUQ_TYPE_MAX, /* verbose = */ FALSE);
#endif

	printf("wl%d: %s Initialized. %u bytes\n",
		unit, PUQMGR_REVISION, total_bytes);
	PUQMGR_TRACE_FUNC(puqmgr);

	return puqmgr;

puqmgr_init_failure:

	if (puqmgr) {
		PUQMGR_ERROR(PUQMGR_FMT " puqmgr_init failure\n", PUQMGR_VAL(puqmgr));
	}

	puqmgr_fini(puqmgr);
	ASSERT(0);

	return NULL;
}   // puqmgr_init()

/*
 * Free all resources associated with the puq manager. This is done
 * at the cleanup stage when freeing the driver.
 *
 * puqmgr    puq manager context structure
 */
void
BCMATTACHFN(puqmgr_fini)(puqmgr_t *puqmgr)
{
	void * memory;
	int bytes;

	if (!puqmgr) return;
	PUQMGR_TRACE_FUNC(puqmgr);

	// PUQ Manager construction failed, release all memory resources

	if (puqmgr->pool_table) {       // Free PUQ Manager pool_table memory
		memory = puqmgr->pool_table;
		bytes = sizeof(puqmgr_pool_t) * PUQMGR_PUQ_TYPE_MAX;
		MFREE(puqmgr->osh, memory, bytes);
	}

	if (puqmgr->puq_table) {        // Free PUQ Manager puq_table memory
		memory = puqmgr->puq_table;
		bytes = sizeof(puqmgr_puq_t) * puqmgr->puqs_total;
		PUQMGR_ASSERT(puqmgr->puqs_total != 0);
		MFREE(puqmgr->osh, memory, bytes);
	}

	// Free PUQ Manager Memory
	MFREE(puqmgr->osh, puqmgr, sizeof(puqmgr_t));

}   // puqmgr_fini()

/*
 * +--------------------------------------------------------------------------+
 *  Section: PUQ Manager Allocation and Deallocation
 * +--------------------------------------------------------------------------+
 */
uint16
puqmgr_alloc_puq(puqmgr_t * puqmgr, puqmgr_puq_type_t puq_type,
             uint16 flowid, uint8 prio)
{
	puqmgr_puq_t * puq;
	puqmgr_pool_t * pool;
	puqmgr_list_t * list_idl, * list_clr;

	PUQMGR_AUDIT_MGR(puqmgr); // exported API, audit puqmgr handle
	PUQMGR_TRACE_FUNC(puqmgr);

	if (puq_type >= PUQMGR_PUQ_TYPE_MAX) {
		PUQMGR_ASSERT(puq_type < PUQMGR_PUQ_TYPE_MAX);
		goto puqmgr_alloc_puq_failure;
	}

	pool = __puqmgr_pool(puqmgr, puq_type);
	PUQMGR_POOL_EVENT(puqmgr, pool, "flowid %u prio %u\n", flowid, prio);

	PUQMGR_POOL_STAT_INCR(pool, alloc.requests);

	list_idl = __puqmgr_list(pool, PUQMGR_LIST_IDL);
	list_clr = __puqmgr_list(pool, PUQMGR_LIST_CLR);

	while ((__puqmgr_list_cnt(list_idl) == 0) &&
		(__puqmgr_list_cnt(list_clr) > 0))
	{   // Clear list has at least one PUQ
		puq = __puqmgr_list_head(list_clr);
		// Request WLAN stack to unlink [flowid, prio] from this "clear" PUQ,
		// and, transfer from Clear List to Idle/Orphan list
		_puqmgr_free_op(puqmgr, pool, puq, PUQMGR_FREE_OP_UNLINK);
	}

	if (!__puqmgr_list_cnt(list_idl)) {
		PUQMGR_POOL_STAT_INCR(pool, alloc.failures);
		goto puqmgr_alloc_puq_failure;
	}

	puq = __puqmgr_list_head(list_idl);

	/* Initialize PUQ content */
	puq->flowid         = flowid;
	puq->prio           = prio;
	puq->fsm.flags      = 0;

	__puqmgr_list_transfer(list_idl, list_clr, puq);

	PUQMGR_PUQ_EVENT(puqmgr, pool, puq, "\n");

	return PUQMGR_PUQ_IDX(puq);

puqmgr_alloc_puq_failure:

	PUQMGR_DEBUG(
		PUQMGR_ERROR(PUQMGR_FMT " alloc failure\n", PUQMGR_VAL(puqmgr));
		puqmgr_dump_buf(puqmgr, NULL); );

	return PUQMGR_PUQ_IDX_INV;

}   // puqmgr_alloc_puq()

/*
 * +--------------------------------------------------------------------------+
 *  _puqmgr_free_op()
 *
 *  Optionally invoke the registered UMAC callback handler to unlink the UMAC
 *  from the PUQ.
 *  PUQ callback handler can indicate not to make PUQ available for rellocation
 *  The PUQ is then reset and transferred from the current List into the
 *         - IDLE List and available for allocation, if puq reuse is allowed
 *         - ORPHAN List and not available for allocation, if puq reuse not allowed
 *  .
 * +--------------------------------------------------------------------------+
 */
static void
_puqmgr_free_op(puqmgr_t * puqmgr, puqmgr_pool_t * pool, puqmgr_puq_t * puq,
                puqmgr_free_op_t free_op)
{
	puqmgr_list_idx_t list_idx;
	puqmgr_list_t * list_src, * list_dst;
	uint8 puq_inuse_map = 0;

	if (free_op == PUQMGR_FREE_OP_FORCE) {
		// Request WLAN stack to unlink a PUQ without LMAC unhooking
		// The PUQ is already flushed and unhooked before freeing
		puqmgr->cb_fn(puqmgr->wlc, PUQMGR_PUQ_IDX(puq),
			puq->flowid, puq->prio, PUQMGR_UNLINK_PUQ_UMAC, &puq_inuse_map);
	} else {
		ASSERT(free_op == PUQMGR_FREE_OP_UNLINK);
		// Request WLAN stack to unlink a PUQ
		puqmgr->cb_fn(puqmgr->wlc, PUQMGR_PUQ_IDX(puq),
			puq->flowid, puq->prio, PUQMGR_UNLINK_PUQ, &puq_inuse_map);
	}

	list_idx = PUQMGR_PUQ_LIST_IDX(puq);
	list_src = __puqmgr_list(pool, list_idx);
	if (!puq_inuse_map) {
		list_dst = __puqmgr_list(pool, PUQMGR_LIST_IDL);
	}
	else {
		list_dst = __puqmgr_list(pool, PUQMGR_LIST_ORP);
	}

	_puqmgr_reset_puq(puqmgr, puq);
	__puqmgr_list_transfer(list_src, list_dst, puq);

	if (PUQMGR_PUQ_LIST_IDX(puq) == PUQMGR_LIST_ORP) {
		puqmgr_set_puq_orp_link_map(puqmgr, PUQMGR_PUQ_IDX(puq),
			puq_inuse_map, TRUE);
	}

	PUQMGR_POOL_STAT_INCR(pool, free.clears);

	PUQMGR_PUQ_EVENT(puqmgr, pool, puq, "\n");

}   // _puqmgr_free_op()

void
puqmgr_free_puq(puqmgr_t * puqmgr, uint16 puq_idx, puqmgr_free_op_t free_op)
{
	puqmgr_puq_t      * puq;
	puqmgr_pool_t     * pool;
	puqmgr_list_idx_t   list_idx;

	PUQMGR_AUDIT_MGR(puqmgr); // exported API, audit puqmgr handle
	PUQMGR_TRACE_FUNC(puqmgr);

	if ((puq_idx >= puqmgr->puqs_total) || (free_op >= PUQMGR_FREE_OP_MAX)) {
		PUQMGR_ASSERT(puq_idx < puqmgr->puqs_total);
		PUQMGR_ASSERT(free_op < PUQMGR_FREE_OP_MAX);
		PUQMGR_ERROR(PUQMGR_FMT " invalid options puq_idx %u free_op %u\n",
		             PUQMGR_VAL(puqmgr), puq_idx, free_op);
		return;
	}

	puq  = __puqmgr_puq(puqmgr, puq_idx);
	pool = __puqmgr_pool(puqmgr, PUQMGR_PUQ_TYPE(puq));
	if (PUQMGR_PUQ_RESERVED(puq)) {
		PUQMGR_PUQ_EVENT(puqmgr, pool, puq, " ignore for the reserved PUQs\n");
		return;
	}

	PUQMGR_POOL_STAT_INCR(pool, free.requests);

	PUQMGR_PUQ_EVENT(puqmgr, pool, puq, " op:%s\n",
	                 _puqmgr_free_op_name[free_op]);

	list_idx = PUQMGR_PUQ_LIST_IDX(puq);

	switch (list_idx)
	{
		case PUQMGR_LIST_IDL: // Cannot free an idle PUQ. Possible double free
			ASSERT(PUQMGR_PUQ_LIST_IDX(puq) != PUQMGR_LIST_IDL);
			break;
		case PUQMGR_LIST_CLR: // Invoke UMAC callback and transfer to IDLE List
			_puqmgr_free_op(puqmgr, pool, puq, PUQMGR_FREE_OP_UNLINK);
			break;
		case PUQMGR_LIST_SCH:
			if (free_op == PUQMGR_FREE_OP_FORCE) {
				// Retain PUQ Context in SCH List, awaiting an explicit SCH unlink
				PUQMGR_PUQ_FLAGS(puq) &= ~(PUQMGR_SCH_FREE_PEND);
				// Invoke UMAC callback and transfer to IDLE List
				_puqmgr_free_op(puqmgr, pool, puq, PUQMGR_FREE_OP_FORCE);
			} else {
				// Retain PUQ Context in SCH List, awaiting an explicit SCH unlink
				PUQMGR_PUQ_FLAGS(puq) |= PUQMGR_SCH_FREE_PEND;
			}
			break;
		case PUQMGR_LIST_D11: // UMAC: PUQMGR_FREE_OP_DEALLOC
			if (free_op == PUQMGR_FREE_OP_FORCE) {
				ASSERT(0);
			}
			// Retain PUQ Context in D11 List, awaiting an explicit D11 unlink
			PUQMGR_PUQ_FLAGS(puq) |= PUQMGR_D11_FREE_PEND;
			break;
		default:
			break;
	}

	PUQMGR_PUQ_EVENT(puqmgr, pool, puq, "\n");

	return;

}   // puqmgr_free_puq()

/*
 * +--------------------------------------------------------------------------+
 *  Section: PUQ Ownership Management
 * +--------------------------------------------------------------------------+
 */

/*
 * +--------------------------------------------------------------------------+
 *  _puqmgr_link_sch() : Add Scheduler ownership
 * +--------------------------------------------------------------------------+
 */
static void // Link a PUQ to Scheduler
_puqmgr_link_sch(puqmgr_t * puqmgr, puqmgr_puq_t * puq,
                   puqmgr_pool_t * pool, puqmgr_list_idx_t list_idx)
{
	switch (list_idx)
	{
		case PUQMGR_LIST_CLR: // Transfer PUQ from CLR list to SCH list
		{
			puqmgr_list_t * list_clr = __puqmgr_list(pool, PUQMGR_LIST_CLR);
			puqmgr_list_t * list_sch = __puqmgr_list(pool, PUQMGR_LIST_SCH);
			__puqmgr_list_transfer(list_clr, list_sch, puq);
			break;
		}
		case PUQMGR_LIST_SCH: // NO-OP as already in SCH List
			break;

		case PUQMGR_LIST_D11: // Tag the D11 List resident PUQ as SCH co-owned
		{
			if (!(PUQMGR_PUQ_FLAGS(puq) & PUQMGR_D11_SCH_LINK)) {
				PUQMGR_PUQ_FLAGS(puq) |= PUQMGR_D11_SCH_LINK; // D11 & SCH owned
				pool->d11_sch_link_cnt++;
			}
			break;
		}

		// case PUQMGR_LIST_PGI:
		// case PUQMGR_LIST_PGO:
		default:
			PUQMGR_ERROR(PUQMGR_FMT " invalid list %s\n",
			             PUQMGR_VAL(puqmgr), _puqmgr_list_name[list_idx]);
			break;
	}
}   // _puqmgr_link_sch()

/*
 * +--------------------------------------------------------------------------+
 *  _puqmgr_link_d11(): Add LMAC D11 ownership
 * +--------------------------------------------------------------------------+
 */
static void
_puqmgr_link_d11(puqmgr_t * puqmgr, puqmgr_puq_t * puq,
                 puqmgr_pool_t * pool, puqmgr_list_idx_t list_idx)
{
	puqmgr_list_t * list_src = __puqmgr_list(pool, list_idx);
	puqmgr_list_t * list_d11 = __puqmgr_list(pool, PUQMGR_LIST_D11);

	if ((list_idx == PUQMGR_LIST_SCH) || (list_idx == PUQMGR_LIST_CLR)) {
		PUQMGR_ASSERT(!(PUQMGR_PUQ_FLAGS(puq) & PUQMGR_CLR_PCB_UPD_PEND));
	}

	switch (list_idx)
	{
		case PUQMGR_LIST_SCH: // Flag scheduler co-own and transfer to D11 List
			PUQMGR_ASSERT(!(PUQMGR_PUQ_FLAGS(puq) & PUQMGR_D11_SCH_LINK));
			PUQMGR_PUQ_FLAGS(puq) |= PUQMGR_D11_SCH_LINK;
			pool->d11_sch_link_cnt++;
			// continue into next case statement, to transfer to D11 List
			/* fallthrough */
		case PUQMGR_LIST_CLR:
			/* fallthrough */
		case PUQMGR_LIST_D11: // Transfer to D11 List
			__puqmgr_list_transfer(list_src, list_d11, puq);
			break;

		// case PUQMGR_LIST_PGI:
		// case PUQMGR_LIST_PGO:
		default:
			PUQMGR_ERROR(PUQMGR_FMT " invalid list %s\n",
			             PUQMGR_VAL(puqmgr), _puqmgr_list_name[list_idx]);
			break;
	}
}   // _puqmgr_link_d11()

/*
 * +--------------------------------------------------------------------------+
 *  _puqmgr_link_orp(): Add UMAC ORP ownership
 * +--------------------------------------------------------------------------+
 */
static void
_puqmgr_link_orp(puqmgr_t * puqmgr, puqmgr_puq_t * puq,
                 puqmgr_pool_t * pool, puqmgr_list_idx_t list_idx)
{
	puqmgr_list_t * list_src = __puqmgr_list(pool, list_idx);
	puqmgr_list_t * list_orp = __puqmgr_list(pool, PUQMGR_LIST_ORP);

	if (list_idx != PUQMGR_LIST_IDL) {
		PUQMGR_ASSERT(0);
		return;
	}

	// Transfer to Orphan List
	__puqmgr_list_transfer(list_src, list_orp, puq);

}   // _puqmgr_link_orp()

/*
 * +--------------------------------------------------------------------------+
 *  API: puqmgr_link_puq()
 *  Link a PUQ Context to Scheduler or LMAC D11 subsystem.
 * +--------------------------------------------------------------------------+
 */
int // Wrapper to helper routines: _puqmgr_link_sch() and _puqmgr_link_d11()
puqmgr_link_puq(puqmgr_t * puqmgr, uint16 puq_idx, puqmgr_puq_link_t puq_link)
{
	puqmgr_puq_t * puq;
	puqmgr_pool_t * pool;
	puqmgr_list_idx_t list_idx;

	PUQMGR_AUDIT_MGR(puqmgr); // exported API, audit puqmgr handle
	PUQMGR_TRACE_FUNC(puqmgr);

	if ((puq_idx >= puqmgr->puqs_total) || (puq_link >= PUQMGR_PUQ_LINK_MAX)) {
		PUQMGR_ASSERT(puq_idx  < puqmgr->puqs_total);
		PUQMGR_ASSERT(puq_link < PUQMGR_PUQ_LINK_MAX);
		return BCME_ERROR;
	}

	puq  = __puqmgr_puq(puqmgr, puq_idx);
	pool = __puqmgr_pool(puqmgr, PUQMGR_PUQ_TYPE(puq));
	if (PUQMGR_PUQ_RESERVED(puq)) {
		PUQMGR_PUQ_EVENT(puqmgr, pool, puq, " ignore for the reserved PUQs\n");
		return BCME_OK;
	}

	PUQMGR_PUQ_EVENT(puqmgr, pool, puq, "\n");

	list_idx = PUQMGR_PUQ_LIST_IDX(puq);
	if (list_idx == PUQMGR_LIST_IDL && puq_link != PUQMGR_PUQ_LINK_ORP) {
		PUQMGR_ASSERT(list_idx != PUQMGR_LIST_IDL);
		return BCME_ERROR;
	}

	switch (puq_link)
	{
		case PUQMGR_PUQ_LINK_SCH:
			_puqmgr_link_sch(puqmgr, puq, pool, list_idx);
			break;
		case PUQMGR_PUQ_LINK_D11:
			_puqmgr_link_d11(puqmgr, puq, pool, list_idx);
			break;
		case PUQMGR_PUQ_LINK_ORP:
			_puqmgr_link_orp(puqmgr, puq, pool, list_idx);
			break;
		default:
			PUQMGR_ERROR(PUQMGR_FMT " invalid puq_link %s\n",
			             PUQMGR_VAL(puqmgr), _puqmgr_puq_link_name[puq_link]);
			return BCME_ERROR;
	}

	PUQMGR_PUQ_EVENT(puqmgr, pool, puq, "\n");

	return BCME_OK;

}   // puqmgr_link_puq()

/*
 * +--------------------------------------------------------------------------+
 *  _puqmgr_unlink_sch()
 * +--------------------------------------------------------------------------+
 */
static void
_puqmgr_unlink_sch(puqmgr_t * puqmgr, puqmgr_puq_t * puq,
                     puqmgr_pool_t * pool)
{
	bool free_pend = PUQMGR_PUQ_FLAGS(puq) & PUQMGR_SCH_FREE_PEND;
	puqmgr_list_t * list_sch = __puqmgr_list(pool, PUQMGR_LIST_SCH);
	uint8 puq_inuse_map = 0;

	puqmgr->cb_fn(puqmgr->wlc, PUQMGR_PUQ_IDX(puq),
		puq->flowid, puq->prio, PUQMGR_UNLINK_SCH, &puq_inuse_map);

	// If co-owned by D11, clear the D11_SCH_LINK flag only.
	if ((PUQMGR_PUQ_LIST_IDX(puq) == PUQMGR_LIST_D11) &&
		(PUQMGR_PUQ_FLAGS(puq) & PUQMGR_D11_SCH_LINK)) {
		PUQMGR_PUQ_FLAGS(puq) &= ~PUQMGR_D11_SCH_LINK;
		PUQMGR_ASSERT(pool->d11_sch_link_cnt > 0);
		if (pool->d11_sch_link_cnt > 0) {
			pool->d11_sch_link_cnt--;
		}
		return;
	}

#ifdef PUQMGR_AUDIT_BUILD
	puqmgr->audit_cb_fn(puqmgr->wlc, PUQMGR_PUQ_IDX(puq),
		puq->flowid, puq->prio, PUQMGR_AUDIT_EMPTY);
#endif /* PUQMGR_AUDIT_BUILD */
	if (free_pend)
	{
		_puqmgr_free_op(puqmgr, pool, puq, PUQMGR_FREE_OP_UNLINK);
	}
	else
	{
		puqmgr_list_t * list_clr = __puqmgr_list(pool, PUQMGR_LIST_CLR);
		/* Preserve PCB_UP_PEND flag */
		PUQMGR_PUQ_FLAGS(puq) &= PUQMGR_CLR_PCB_UPD_PEND;
		__puqmgr_list_transfer(list_sch, list_clr, puq);
	}
}   // _puqmgr_unlink_sch()

/*
 * +--------------------------------------------------------------------------+
 *  _puqmgr_unlink_d11() : Unlink LMAC D11.
 *  If PUQ was co-owned by SCH, then transfer the PUQ to SCH list, along with
 *  the free pending flag.
 *  If the PUQ was not co-owned by SCH, then depending upon the free_pend flag
 *  the PUQ would need to be unlinked from the UMAC and freed into the IDLE
 *  List or saved into the CLR list.
 * +--------------------------------------------------------------------------+
 */
static void
_puqmgr_unlink_d11(puqmgr_t  * puqmgr, puqmgr_puq_t * puq,
                    puqmgr_pool_t * pool)
{
	bool free_pend = PUQMGR_PUQ_FLAGS(puq) & PUQMGR_D11_FREE_PEND;
	puqmgr_list_t * list_d11 = __puqmgr_list(pool, PUQMGR_LIST_D11);

#ifdef PUQMGR_AUDIT_BUILD
	puqmgr->audit_cb_fn(puqmgr->wlc, PUQMGR_PUQ_IDX(puq),
		puq->flowid, puq->prio, PUQMGR_AUDIT_EMPTY);
#endif /* PUQMGR_AUDIT_BUILD */

	// If co-owned by SCH, transfer to SCH List along with SCH's free_pend flag
	if (PUQMGR_PUQ_FLAGS(puq) & PUQMGR_D11_SCH_LINK)
	{
		puqmgr_list_t * list_sch = __puqmgr_list(pool, PUQMGR_LIST_SCH);

		PUQMGR_PUQ_FLAGS(puq) &= ~PUQMGR_D11_SCH_LINK;
		PUQMGR_ASSERT(pool->d11_sch_link_cnt > 0);
		pool->d11_sch_link_cnt--;

		__puqmgr_list_transfer(list_d11, list_sch, puq);
		return;
	}

	if (free_pend) // Free the PUQ into IDLE list after unlinking from UMAC
	{
		_puqmgr_free_op(puqmgr, pool, puq, PUQMGR_FREE_OP_UNLINK);
	}
	else // Clear all flags and transfer to CLR List
	{
		puqmgr_list_t * list_clr = __puqmgr_list(pool, PUQMGR_LIST_CLR);
		PUQMGR_PUQ_FLAGS(puq) = 0;
		__puqmgr_list_transfer(list_d11, list_clr, puq);
	}

}   // _puqmgr_unlink_d11()

/*
 * +--------------------------------------------------------------------------+
 *  _puqmgr_unlink_orp() : Unlink Orphan.
 *
 *  Transfer the orphaned PUQ to IDL list.
 * +--------------------------------------------------------------------------+
 */
static void
_puqmgr_unlink_orp(puqmgr_t  * puqmgr, puqmgr_puq_t * puq,
                    puqmgr_pool_t * pool)
{
	puqmgr_list_t * list_orp = __puqmgr_list(pool, PUQMGR_LIST_ORP);
	puqmgr_list_t * list_idl = __puqmgr_list(pool, PUQMGR_LIST_IDL);

	// Reset the PUQ Context: fsm.flags = 0, flow_id = ~0, prio = ~0
	_puqmgr_reset_puq(puqmgr, puq);
	__puqmgr_list_transfer(list_orp, list_idl, puq);

}   // _puqmgr_unlink_orp()

/*
 * +--------------------------------------------------------------------------+
 *  API: puqmgr_unlink_puq()
 *  Link a PUQ Context to Scheduler or LMAC D11 subsystem.
 *  A PUQ may be freed to the IDLE list upon an unlink, if the PUQ was flagged
 *  as FREE Pending.
 * +--------------------------------------------------------------------------+
 */
int
puqmgr_unlink_puq(puqmgr_t * puqmgr, uint16 puq_idx, puqmgr_puq_link_t puq_link)
{
	puqmgr_puq_t * puq;
	puqmgr_pool_t * pool;
	puqmgr_list_idx_t list_idx;

	PUQMGR_AUDIT_MGR(puqmgr); // exported API, audit puqmgr handle
	PUQMGR_TRACE_FUNC(puqmgr);

	if ((puq_idx >= puqmgr->puqs_total) || (puq_link >= PUQMGR_PUQ_LINK_MAX)) {
		PUQMGR_ASSERT(puq_idx  < puqmgr->puqs_total);
		PUQMGR_ASSERT(puq_link < PUQMGR_PUQ_LINK_MAX);
		return BCME_ERROR;
	}

	puq  = __puqmgr_puq(puqmgr, puq_idx);
	pool = __puqmgr_pool(puqmgr, PUQMGR_PUQ_TYPE(puq));
	if (PUQMGR_PUQ_RESERVED(puq)) {
		PUQMGR_PUQ_EVENT(puqmgr, pool, puq, " ignore for the reserved PUQs\n");
		return BCME_OK;
	}

	PUQMGR_PUQ_EVENT(puqmgr, pool, puq, "\n");

	list_idx = PUQMGR_PUQ_LIST_IDX(puq);
	if (list_idx == PUQMGR_LIST_IDL) {
		PUQMGR_ASSERT(list_idx != PUQMGR_LIST_IDL);
		return BCME_ERROR;
	}

	switch (puq_link)
	{
		case PUQMGR_PUQ_LINK_SCH:
			_puqmgr_unlink_sch(puqmgr, puq, pool);
			break;
		case PUQMGR_PUQ_LINK_D11:
			PUQMGR_ASSERT(list_idx == PUQMGR_LIST_D11);
			_puqmgr_unlink_d11(puqmgr, puq, pool);
			break;
		case PUQMGR_PUQ_LINK_ORP:
			PUQMGR_ASSERT(list_idx == PUQMGR_LIST_ORP);
			_puqmgr_unlink_orp(puqmgr, puq, pool);
			break;
		default:
			PUQMGR_ERROR(PUQMGR_FMT " invalid puq_link %s\n",
			             PUQMGR_VAL(puqmgr), _puqmgr_puq_link_name[puq_link]);
			return BCME_ERROR;
	}

	PUQMGR_PUQ_EVENT(puqmgr, pool, puq, "\n");

	return BCME_OK;

}   // puqmgr_unlink_puq()

/*
 * +--------------------------------------------------------------------------+
 *  Section: PUQ Manager Accessors
 * +--------------------------------------------------------------------------+
 */

/*
 * +--------------------------------------------------------------------------+
 *  API: puqmgr_get_free_cnt()
 *  Determine how many PUQ(s) of a PUQ Type are available for allocation.
 *  PUQ Contexts in IDLE List and CLEAR List, are available for allocation
 *
 *  PUQ Contexts in the CLEAR List are considered eligible for allocation, as
 *  such PUQs are not known to any other subsystem and can be freed by an
 *  unlink request to UMAC.
 * +--------------------------------------------------------------------------+
 */
uint16
puqmgr_get_free_cnt(puqmgr_t * puqmgr, puqmgr_puq_type_t puq_type)
{
	puqmgr_pool_t * pool;
	puqmgr_list_t * list_idl, * list_clr;

	PUQMGR_AUDIT_MGR(puqmgr); // exported API, audit puqmgr handle
	if (puq_type >= PUQMGR_PUQ_TYPE_MAX) {
		PUQMGR_ASSERT(puq_type < PUQMGR_PUQ_TYPE_MAX);
		return 0;
	}

	pool = __puqmgr_pool(puqmgr, puq_type);
	list_idl = __puqmgr_list(pool, PUQMGR_LIST_IDL);
	list_clr = __puqmgr_list(pool, PUQMGR_LIST_CLR);

	return __puqmgr_list_cnt(list_idl) + __puqmgr_list_cnt(list_clr);

}   // puqmgr_get_free_cnt()

/*
 * +--------------------------------------------------------------------------+
 *  API: puqmgr_get_sched_cnt()
 *
 *  Count the number of PUQ Contexts of a specified PUQ Type, that are known
 *  to the traffic scheduler. This includes the PUQ Contexts that reside in the
 *  SCH List as well as those residing in the D11 List that have been tagged as
 *  SCH pending, i.e. co-owned by the traffic scheduler.
 * +--------------------------------------------------------------------------+
 */
uint16
puqmgr_get_sched_cnt(puqmgr_t * puqmgr, puqmgr_puq_type_t puq_type)
{
	uint16 ret_cnt = 0;
	puqmgr_pool_t * pool;
	puqmgr_list_t * list_sch;

	PUQMGR_AUDIT_MGR(puqmgr); // exported API, audit puqmgr handle
	if (puq_type >= PUQMGR_PUQ_TYPE_MAX) {
		PUQMGR_ASSERT(puq_type < PUQMGR_PUQ_TYPE_MAX);
		return ret_cnt;
	}

	pool = __puqmgr_pool(puqmgr, puq_type);
	list_sch = __puqmgr_list(pool, PUQMGR_LIST_SCH);

	ret_cnt += __puqmgr_list_cnt(list_sch);
	// Count of PUQs in D11 list, tagged as co-owned by scheduler
	ret_cnt += pool->d11_sch_link_cnt;

	return ret_cnt;

}   // puqmgr_get_sched_cnt()

/*
 * +--------------------------------------------------------------------------+
 *  API: puqmgr_get_puq_link_cnt()
 *
 *  Count the number of PUQ Contexts, in all PUQ Type Pools, that match the
 *  requested PUQ linkage, i.e. count of PUQs for a specified ownership.
 * +--------------------------------------------------------------------------+
 */
uint16
puqmgr_get_puq_link_cnt(puqmgr_t * puqmgr, puqmgr_puq_link_t puq_link)
{
	uint16 ret_cnt = 0;
	puqmgr_puq_type_t puq_type;

	PUQMGR_AUDIT_MGR(puqmgr); // exported API, audit puqmgr handle
	if (puq_link >= PUQMGR_PUQ_LINK_MAX) {
		PUQMGR_ASSERT(puq_link < PUQMGR_PUQ_LINK_MAX);
		return ret_cnt;
	}

	// Iterate over all PUQ Type Pools, accumulating counts
	for (puq_type = 0; puq_type < PUQMGR_PUQ_TYPE_MAX; ++puq_type)
	{
		puqmgr_pool_t * pool;
		puqmgr_list_t * puq_list;

		pool = __puqmgr_pool(puqmgr, puq_type);

		switch (puq_link)   // linkage
		{
			case PUQMGR_PUQ_LINK_MGR:
				puq_list = __puqmgr_list(pool, PUQMGR_LIST_IDL);
				ret_cnt += __puqmgr_list_cnt(puq_list);
				break;
			case PUQMGR_PUQ_LINK_SCB:
				puq_list = __puqmgr_list(pool, PUQMGR_LIST_IDL);
				ret_cnt += (__puqmgr_pool_puq_total(pool)   // excluding rsv_cnt
					        - __puqmgr_list_cnt(puq_list)); // and not idle
				break;
			case PUQMGR_PUQ_LINK_SCH:
				ret_cnt += puqmgr_get_sched_cnt(puqmgr, puq_type);
				break;
			case PUQMGR_PUQ_LINK_D11:
				puq_list = __puqmgr_list(pool, PUQMGR_LIST_D11);
				ret_cnt += __puqmgr_list_cnt(puq_list);
				break;
			case PUQMGR_PUQ_LINK_ORP:
				puq_list = __puqmgr_list(pool, PUQMGR_LIST_ORP);
				ret_cnt += __puqmgr_list_cnt(puq_list);
				break;
			case PUQMGR_PUQ_LINK_PGR:
			default:
				break;
		}
	}

	return ret_cnt;

}   // puqmgr_get_puq_link_cnt()

/*
 * +--------------------------------------------------------------------------+
 *  API: puqmgr_get_puq_attributes()
 *
 *  Locate the PUQ Context for a given PUQ_IDX, and get the PUQ context
 *  attributes, like the PUQ Type, and SCB linkage attributes.
 *  Returns:
 *      BCME_BADOPTION : invalid puq_idx parameter
 *      BCME_NOTUP     : PUQ has not been allocated
 *      BCME_OK        : attributes are returned from PUQ Context
 * +--------------------------------------------------------------------------+
 */
int
puqmgr_get_puq_attributes(puqmgr_t * puqmgr, uint16 puq_idx,
                      puqmgr_puq_type_t * puq_type_p,
                      uint16 * flowid_p, uint8 * prio_p)
{
	puqmgr_puq_t * puq;
	int ret = BCME_OK;

	PUQMGR_AUDIT_MGR(puqmgr); // exported API, audit puqmgr handle
	if (puq_idx >= puqmgr->puqs_total) {
		PUQMGR_ASSERT(puq_idx < puqmgr->puqs_total);
		ret = BCME_BADOPTION;
		goto puqmgr_get_puq_attributes_fail;
	}

	puq = __puqmgr_puq(puqmgr, puq_idx);

	if (PUQMGR_PUQ_LIST_IDX(puq) != PUQMGR_LIST_IDL) // has SCB attributes
	{
		PUQMGR_ASSERT(PUQMGR_PUQ_TYPE(puq) < PUQMGR_PUQ_TYPE_MAX);
		*puq_type_p = PUQMGR_PUQ_TYPE(puq);
		*flowid_p   = puq->flowid;
		*prio_p     = puq->prio;

		return ret; // BCME_OK
	}

	ret = BCME_NOTUP; // PUQ Context has not been allocated by UMAC

puqmgr_get_puq_attributes_fail:

	*puq_type_p = PUQMGR_PUQ_TYPE_MAX;
	*flowid_p   = ~0;
	*prio_p     = ~0;

	return ret;

}   // puqmgr_get_puq_attributes()

/*
 * +--------------------------------------------------------------------------+
 *  Section: PUQ Manager Test a PUQ's linkage, PUQ type pool
 * +--------------------------------------------------------------------------+
 */

/*
 * +--------------------------------------------------------------------------+
 *  API: puqmgr_is_puq_link()
 *
 *  Locate the PUQ Context for a given PUQ_IDX, and determine whether the
 *  corresponding PUQ Context's linkage matches the requested puqmgr_puq_link_t
 *
 *  PUQ Context linkage refers to a subsystem that co-owns a PUQ_IDX.
 *      - PUQMGR_PUQ_LINK_MGR: PUQ must be in IDLE List
 *      - PUQMGR_PUQ_LINK_SCB: PUQ must NOT be in IDLE List
 *      - PUQMGR_PUQ_LINK_SCH: PUQ is in SCH List, or, tagged as SCH in D11 List
 *      - PUQMGR_PUQ_LINK_D11: PUQ must be in D11 List
 * +--------------------------------------------------------------------------+
 */
bool
puqmgr_is_puq_link(puqmgr_t * puqmgr, uint16 puq_idx,
                   puqmgr_puq_link_t puq_link)
{
	puqmgr_puq_t * puq;
	puqmgr_list_idx_t list_idx;
	puqmgr_fsm_flags_t fsm_flags;

	bool is_puq_link = FALSE;

	PUQMGR_AUDIT_MGR(puqmgr); // exported API, audit puqmgr handle
	if ((puq_idx >= puqmgr->puqs_total) || (puq_link >= PUQMGR_PUQ_LINK_MAX)) {
		PUQMGR_ASSERT(puq_idx < puqmgr->puqs_total);
		PUQMGR_ASSERT(puq_link < PUQMGR_PUQ_LINK_MAX);
		return is_puq_link;
	}

	puq = __puqmgr_puq(puqmgr, puq_idx);
	list_idx = PUQMGR_PUQ_LIST_IDX(puq);

	switch (puq_link)             // requested linkage(aka ownership)
	{
		case PUQMGR_PUQ_LINK_MGR: // test if in IDLE List, i.e PUQ Manager owned
			is_puq_link = (list_idx == PUQMGR_LIST_IDL);
			break;

		case PUQMGR_PUQ_LINK_SCB: // test if not in IDLE List, i.e. UMAC owned
			is_puq_link = (!PUQMGR_PUQ_RESERVED(puq) &&
				(list_idx != PUQMGR_LIST_IDL));

			break;

		case PUQMGR_PUQ_LINK_SCH: // is in SCH list, or, is in D11 with SCH pend
			fsm_flags   = PUQMGR_PUQ_FLAGS(puq);
			is_puq_link = ((list_idx == PUQMGR_LIST_SCH) ||
				((list_idx == PUQMGR_LIST_D11) &&
					(fsm_flags & PUQMGR_D11_SCH_LINK)));
			break;

		case PUQMGR_PUQ_LINK_D11: // test if in D11 List
			is_puq_link = (list_idx == PUQMGR_LIST_D11);
			break;

		case PUQMGR_PUQ_LINK_ORP: // test if in ORP List
			is_puq_link = (list_idx == PUQMGR_LIST_ORP);
			break;

		case PUQMGR_PUQ_LINK_PGR: break;
		default: break;
	}

	return is_puq_link;

}   // puqmgr_is_puq_link()

/*
 * +--------------------------------------------------------------------------+
 *  API: puqmgr_is_puq_type()
 *
 *  Locate the PUQ context for a given puq_idx, and, determine whether the
 *  corresponding PUQ Context matches the specified puqmgr_puq_type_t.
 * +--------------------------------------------------------------------------+
 */
bool
puqmgr_is_puq_type(puqmgr_t * puqmgr, uint16 puq_idx,
                   puqmgr_puq_type_t puq_type)
{
	puqmgr_puq_t * puq;

	PUQMGR_AUDIT_MGR(puqmgr); // exported API, audit puqmgr handle
	if ((puq_idx >= puqmgr->puqs_total) || (puq_type >= PUQMGR_PUQ_TYPE_MAX)) {
		PUQMGR_ASSERT(puq_idx < puqmgr->puqs_total);
		PUQMGR_ASSERT(puq_type < PUQMGR_PUQ_TYPE_MAX);
		return FALSE;
	}

	puq = __puqmgr_puq(puqmgr, puq_idx);

	return (PUQMGR_PUQ_TYPE(puq) == puq_type);

}   // puqmgr_is_puq_type()

/*
 * +--------------------------------------------------------------------------+
 *  Section: Miscellaneous
 * +--------------------------------------------------------------------------+
 */

void
puqmgr_unlink_sched_puqs(puqmgr_t * puqmgr, uint8 sch_map)
{
	puqmgr_puq_type_t puq_type;
	puqmgr_puq_t * puq;

	PUQMGR_AUDIT_MGR(puqmgr); // exported API, audit puqmgr handle

	for (puq_type = 0; puq_type < PUQMGR_PUQ_TYPE_MAX; ++puq_type)
	{
		dll_t * dll_iter, * dll_next;
		puqmgr_list_t * list_sch, *list_d11;
		puqmgr_pool_t * pool = __puqmgr_pool(puqmgr, puq_type);

		list_sch = __puqmgr_list(pool, PUQMGR_LIST_SCH);
		list_d11 = __puqmgr_list(pool, PUQMGR_LIST_D11);

		if (__puqmgr_list_cnt(list_sch))
		{
			for (dll_iter = dll_head_p(&list_sch->dll);
				!dll_end(&list_sch->dll, dll_iter); dll_iter = dll_next)
			{
				puq = CONTAINEROF(dll_iter, puqmgr_puq_t, node);
				dll_next = dll_next_p(dll_iter);

				PUQMGR_PUQ_EVENT(puqmgr, pool, puq, "\n");
#ifdef PUQMGR_AUDIT_BUILD
				puqmgr->audit_cb_fn(puqmgr->wlc, PUQMGR_PUQ_IDX(puq),
					puq->flowid, puq->prio, PUQMGR_AUDIT_EMPTY);
#endif /* PUQMGR_AUDIT_BUILD */
				puqmgr_set_puq_sched_link_map(puqmgr,
					PUQMGR_PUQ_IDX(puq), sch_map, FALSE);
			}

		}

		if (pool->d11_sch_link_cnt)
		{
			dll_for_each(dll_iter, &list_d11->dll)
			{
				puq = CONTAINEROF(dll_iter, puqmgr_puq_t, node);
				PUQMGR_PUQ_EVENT(puqmgr, pool, puq, "\n");
				if (PUQMGR_PUQ_FLAGS(puq) & PUQMGR_D11_SCH_LINK) {
					puqmgr_set_puq_sched_link_map(puqmgr,
						PUQMGR_PUQ_IDX(puq), sch_map, FALSE);
					if (pool->d11_sch_link_cnt == 0) break;
				}
			}
		}
	}

}   // puqmgr_unlink_sched_puqs()

void
puqmgr_set_puq_pcb_upd_pend(puqmgr_t * puqmgr, uint16 puq_idx, bool set)
{
	puqmgr_puq_t * puq;
	puqmgr_list_idx_t list_idx;

	PUQMGR_AUDIT_MGR(puqmgr); // exported API, audit puqmgr handle
	if (puq_idx >= puqmgr->puqs_total) {
		PUQMGR_ASSERT(puq_idx < puqmgr->puqs_total);
		return;
	}

	puq = __puqmgr_puq(puqmgr, puq_idx);

	list_idx = PUQMGR_PUQ_LIST_IDX(puq);

	// Set or clear flag should only happen when PUQ is in CLR or SCH list
	if ((list_idx != PUQMGR_LIST_CLR) && (list_idx != PUQMGR_LIST_SCH)) {
		PUQMGR_ASSERT(0);
		return;
	}

	if (set) {
		PUQMGR_PUQ_FLAGS(puq) |= PUQMGR_CLR_PCB_UPD_PEND;
	}
	else {
		PUQMGR_PUQ_FLAGS(puq) &= ~PUQMGR_CLR_PCB_UPD_PEND;
	}

	return;

}   // puqmgr_set_puq_pcb_upd_pend()

bool
puqmgr_is_puq_pcb_upd_pend(puqmgr_t * puqmgr, uint16 puq_idx)
{
	puqmgr_puq_t * puq;

	PUQMGR_AUDIT_MGR(puqmgr); // exported API, audit puqmgr handle
	if (puq_idx >= puqmgr->puqs_total) {
		PUQMGR_ASSERT(puq_idx < puqmgr->puqs_total);
		return FALSE;
	}

	puq = __puqmgr_puq(puqmgr, puq_idx);

	// PCB_UPD_PEND flag is valid only when PUQ is in CLR or SCH list
	if ((PUQMGR_PUQ_LIST_IDX(puq) != PUQMGR_LIST_CLR) &&
		(PUQMGR_PUQ_LIST_IDX(puq) != PUQMGR_LIST_SCH)) {
		return FALSE;
	}

	return (PUQMGR_PUQ_FLAGS(puq) & PUQMGR_CLR_PCB_UPD_PEND);

}   // puqmgr_is_puq_pcb_upd_pend()

bool
puqmgr_is_puq_free_pend(puqmgr_t * puqmgr, uint16 puq_idx)
{
	puqmgr_puq_t * puq;

	PUQMGR_AUDIT_MGR(puqmgr); // exported API, audit puqmgr handle
	if (puq_idx >= puqmgr->puqs_total) {
		PUQMGR_ASSERT(puq_idx < puqmgr->puqs_total);
		return FALSE;
	}

	puq = __puqmgr_puq(puqmgr, puq_idx);

	// FREE_PEND flag is valid only when PUQ is in SCH or D11 list
	if ((PUQMGR_PUQ_LIST_IDX(puq) != PUQMGR_LIST_D11) &&
		(PUQMGR_PUQ_LIST_IDX(puq) != PUQMGR_LIST_SCH)) {
		return FALSE;
	}

	return (PUQMGR_PUQ_FLAGS(puq) & PUQMGR_D11_FREE_PEND);

}   // puqmgr_is_puq_free_pend()

void
puqmgr_set_puq_sched_link_map(puqmgr_t * puqmgr, uint16 puq_idx,
                              uint8 sch_map, bool set)
{
	puqmgr_puq_t * puq;
	puqmgr_list_idx_t list_idx;

	PUQMGR_AUDIT_MGR(puqmgr); // exported API, audit puqmgr handle
	if (puq_idx >= puqmgr->puqs_total) {
		PUQMGR_ASSERT(puq_idx < puqmgr->puqs_total);
		return;
	}

	puq = __puqmgr_puq(puqmgr, puq_idx);

	list_idx = PUQMGR_PUQ_LIST_IDX(puq);

	// Set or clear flag should only happen when PUQ is in CLR or SCH or ACT list
	if ((list_idx != PUQMGR_LIST_CLR) && (list_idx != PUQMGR_LIST_SCH) &&
		(list_idx != PUQMGR_LIST_D11)) {
		PUQMGR_ASSERT(0);
		return;
	}

	ASSERT(!(sch_map & ~PUQMGR_PUQ_SCH_MAP_MASK));
	sch_map = sch_map & PUQMGR_PUQ_SCH_MAP_MASK;

	if (set) {
		PUQMGR_PUQ_PARAM_SCH_MAP(puq) |= sch_map;
		if (PUQMGR_PUQ_PARAM_SCH_MAP(puq) &&
			!puqmgr_is_puq_link(puqmgr, puq_idx, PUQMGR_PUQ_LINK_SCH)) {
			puqmgr_link_puq(puqmgr, puq_idx, PUQMGR_PUQ_LINK_SCH);
		}
	}
	else {
		PUQMGR_PUQ_PARAM_SCH_MAP(puq) &= ~sch_map;
		if (!PUQMGR_PUQ_PARAM_SCH_MAP(puq) &&
			puqmgr_is_puq_link(puqmgr, puq_idx, PUQMGR_PUQ_LINK_SCH)) {
			puqmgr_unlink_puq(puqmgr, puq_idx, PUQMGR_PUQ_LINK_SCH);
		}
	}

	return;

}   // puqmgr_set_puq_sched_link_map()

uint8
puqmgr_get_puq_sched_link_map(puqmgr_t * puqmgr, uint16 puq_idx)
{
	puqmgr_puq_t * puq;

	PUQMGR_AUDIT_MGR(puqmgr); // exported API, audit puqmgr handle
	if (puq_idx >= puqmgr->puqs_total) {
		PUQMGR_ASSERT(puq_idx < puqmgr->puqs_total);
		return 0;
	}

	puq = __puqmgr_puq(puqmgr, puq_idx);

	return (PUQMGR_PUQ_PARAM_SCH_MAP(puq));
}

void
puqmgr_set_puq_orp_link_map(puqmgr_t * puqmgr, uint16 puq_idx,
                              uint8 link_map, bool set)
{
	puqmgr_puq_t * puq;
	puqmgr_list_idx_t list_idx;

	PUQMGR_AUDIT_MGR(puqmgr); // exported API, audit puqmgr handle
	if (puq_idx >= puqmgr->puqs_total) {
		PUQMGR_ASSERT(puq_idx < puqmgr->puqs_total);
		return;
	}

	puq = __puqmgr_puq(puqmgr, puq_idx);

	list_idx = PUQMGR_PUQ_LIST_IDX(puq);

	// Set or clear flag should only happen when PUQ is in ORP list
	if ((list_idx != PUQMGR_LIST_ORP) && (list_idx != PUQMGR_LIST_SCH) &&
		(list_idx != PUQMGR_LIST_D11)) {
		PUQMGR_ASSERT(0);
		return;
	}

	ASSERT(!(link_map & ~PUQMGR_PUQ_SCH_MAP_MASK));
	link_map = link_map & PUQMGR_PUQ_SCH_MAP_MASK;

	if (set) {
		PUQMGR_PUQ_PARAM_SCH_MAP(puq) |= link_map;
	}
	else {
		PUQMGR_PUQ_PARAM_SCH_MAP(puq) &= ~link_map;
	}

	return;

}   // puqmgr_set_puq_sched_link_map()

uint8
puqmgr_get_puq_orp_link_map(puqmgr_t * puqmgr, uint16 puq_idx)
{
	puqmgr_puq_t * puq;

	PUQMGR_AUDIT_MGR(puqmgr); // exported API, audit puqmgr handle
	if (puq_idx >= puqmgr->puqs_total) {
		PUQMGR_ASSERT(puq_idx < puqmgr->puqs_total);
		return 0;
	}

	puq = __puqmgr_puq(puqmgr, puq_idx);

	if (PUQMGR_PUQ_LIST_IDX(puq) != PUQMGR_LIST_ORP) {
		return 0;
	}

	return (PUQMGR_PUQ_PARAM_SCH_MAP(puq));
}
