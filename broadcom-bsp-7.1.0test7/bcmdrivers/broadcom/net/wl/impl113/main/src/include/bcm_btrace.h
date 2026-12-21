/** \file bcm_btrace.h
 *
 * Binary event tracing module.
 *
 * See https://confluence.broadcom.net/display/BCAWLAN/Binary+event+tracing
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
 * $Id: bcm_btrace.h 878235 2026-08-30 14:13:24Z $
 */

#ifndef _bcm_trace_h_
#define _bcm_trace_h_

#if defined(BCM_BTRACE)

#include <typedefs.h>
#include <bcmutils.h>
#include <bcm_btrace_shared.h>

/*
 * Event categories
 *
 * Each category groups related trace events. Enable categories via btrace cat command
 * or use the btrace calculator on the btrace Confluence page (see link at the top of this file)
 * to find relevant categories by keyword search.
 */

#define BTRACE_EVT_CAT_ALL			0xffffffff	/* Always enabled */

/*	========== AI PROMPT - UPDATE BTRACE CATEGORY DOCUMENTATION ==========

	WORKFLOW: This is a two-phase process with bcm_btrace.h as the single source of truth.

	PHASE 1: Update bcm_btrace.h category descriptions and keywords
	-------
	For each BTRACE_EVT_CAT_* definition in this file:

	1. Read existing description and keywords (if present in comments above the #define)
	2. Validate against actual btrace() usage in the codebase (grep for btrace() calls)
	3. Merge and extend:
		- Keep all existing user-written descriptions and keywords
		- Add new keywords found from code analysis
		- Enhance descriptions with code-based insights
		- Remove only obviously incorrect or obsolete entries
	4. Update the comment block above each category #define with:
		- Description: What events belong to this category
		- Keywords: Comprehensive search terms for category matching

	Comment format for each category:
		Category: <Generic Name>
		Description: <What this category traces>
		Keywords: keyword1, keyword2, keyword3, ...

	Keyword generation requirements:
	- Include category name tokens (e.g., 'scheduler', 'schedule', 'scheduling')
	- Include event type names from BTRACE_EVT_TYPE_* associated with this category
	- Include synonyms and variations (e.g., 'timer'/'timers'/'timing'/'timed')
	- Include related concepts (e.g., for TIMERS: 'timeout', 'expire', 'delay')
	- Include plural/singular forms, verb forms for comprehensive matching
	- Be specific: avoid keyword collisions between unrelated categories
	- Analyze actual btrace() calls to understand real-world usage patterns

	PHASE 2: Generate JavaScript array from bcm_btrace.h
	-------
	After Phase 1 is complete, generate a JavaScript array by parsing the updated
	bcm_btrace.h category definitions and their comment blocks:

	let categories = [
		 {
			  name: 'BTRACE_EVT_CAT_SCHEDULER',
			  value: 0x00000001,
			  generic: 'Scheduling',
			  desc: '<Description from bcm_btrace.h comment>',
			  keywords: ['<Keywords from bcm_btrace.h comment>']
		 },
		 ...
	];

	The JavaScript array will be pasted into the btrace Confluence page to populate
	the event categories table of the btrace trace categories calculator.

	IMPORTANT: bcm_btrace.h is the authoritative source. The JavaScript array is
	generated from this file, not the other way around.

	========== END AI PROMPT ==========
 */

/* Scheduling - S3 scheduler run periods, worklet schedule/cancel, callback execution
 * [scheduler, s3, worklet, callback, schedule, task, execution, period, txq]
 */
#define BTRACE_EVT_CAT_SCHEDULER		0x00000001

/* Scheduling Extended - Worklet quota monitoring, worklet_should_stop() calls
 * [scheduler, quota, stop, worklet, extended, detailed]
 */
#define BTRACE_EVT_CAT_SCHEDULER_EXT		0x00000002

/* Timers - Timer start/stop/expire events, callback execution, processing periods
 * [timer, timeout, expire, callback, delay, periodic, oneshot]
 */
#define BTRACE_EVT_CAT_TIMERS			0x00000004

/* Timers Extended - HRT timer processing, high-resolution timer events
 * [timer, hrt, high-resolution, extended, precise]
 */
#define BTRACE_EVT_CAT_TIMERS_EXT		0x00000008

/* Interrupts - Primary/secondary ISR and callback execution
 * [interrupt, isr, handler, primary, secondary, callback, irq]
 */
#define BTRACE_EVT_CAT_INTRS			0x00000010

/* Interrupts Extended - Interrupt context enter/exit, triggering, processing periods
 * [interrupt, context, trigger, process, extended, detailed, isr]
 */
#define BTRACE_EVT_CAT_INTRS_EXT		0x00000020

/* Threading - Thread context switches, thread state changes
 * [thread, context, switch, multithreading, task]
 */
#define BTRACE_EVT_CAT_THREADS			0x00000040

/* IOCTLs - IOCTL and IOVAR processing, driver configuration commands
 * [ioctl, iovar, command, config, control, wl, dhd]
 */
#define BTRACE_EVT_CAT_IOCTLS			0x00000080

/* Interrupt Posture - Global interrupt posture changes, enable/disable state
 * [interrupt, posture, enable, disable, global, state]
 */
#define BTRACE_EVT_CAT_INTRS_POSTURE		0x00000100

/* Voltage Scaling - Adaptive Voltage Scaling, voltage adjustments, temperature tracking
 * [avs, voltage, power, temperature, scaling, thermal, dvfs]
 */
#define BTRACE_EVT_CAT_AVS			0x00000200

/* Paging - Pagefault processing, software paging events
 * [page, fault, paging, memory, mmu, tlb]
 */
#define BTRACE_EVT_CAT_SWPAGING			0x00000400

/* Memory - Memory allocation/free events, heap usage tracking
 * [memory, malloc, free, alloc, heap, leak, usage]
 */
#define BTRACE_EVT_CAT_MEMORY			0x00000800

/* Interrupt Groups (DEBUG) - Interrupt module internal state, enable/disable/mask/trigger
 * [interrupt, group, state, debug, internal, mask, enable, disable]
 */
#define BTRACE_EVT_CAT_INTR_GROUPS		0x00001000

/* MAC Layer - MSCH callbacks, RX FIFO, scan state, MAC suspend/enable, chanspec changes
 * [mac, msch, rxfifo, scan, suspend, enable, disable, channel, chanspec, wifi]
 */
#define BTRACE_EVT_CAT_MAC			0x00002000

/* Maintenance - Periodic services, watchdogs, housekeeping tasks
 * [maintenance, periodic, watchdog, housekeeping, background]
 */
#define BTRACE_EVT_CAT_MAINTENANCE		0x00004000

/* Function Tracing - Function enter/exit for manual/automatic tracing, call stacks
 * [function, trace, enter, exit, call, stack, profiling]
 */
#define BTRACE_EVT_CAT_FUNCTIONS		0x00008000

/* Locking - Lock/unlock operations, spinlock events, mutex operations
 * [lock, unlock, spinlock, mutex, synchronization, deadlock]
 */
#define BTRACE_EVT_CAT_LOCKING			0x00010000

/* Deferred Processing - Deferred processing, workqueue operations, AMPDU txeval
 * [deferred, workqueue, ampdu, txeval, async, delayed]
 */
#define BTRACE_EVT_CAT_DEFERRED			0x00020000

/* Reserved - Reserved for future use
 * [reserved]
 */
#define BTRACE_EVT_CAT_RESERVED			0x00040000

/* PHY Layer - PHY chanspec changes, TX power limits, calibrations, IQ estimation
 * [phy, physical, calibration, txpwr, power, channel, iqest, radio]
 */
#define BTRACE_EVT_CAT_PHY			0x00080000

/* MLO/MLC - MLO/MLC sync/push, message queue, link suspend/resume, TXFIFO flush
 * [mlo, mlc, multilink, sync, push, consume, message, link]
 */
#define BTRACE_EVT_CAT_MLO_MLC			0x00100000

/* Temporary - Temporary user events for debugging, can be committed
 * [temporary, temp, debug, user, test]
 */
#define BTRACE_EVT_CAT_TEMPORARY		0x00200000

/* PCIe - PCIe BAR window operations, mapping/unmapping, save/restore
 * [pcie, bar, window, map, bus, dma]
 */
#define BTRACE_EVT_CAT_PCIE			0x00400000

/* UMA - Unified Memory Access command execution, memory access operations, debug interface
 * [uma, memory, access, debug, read, write, register]
 */
#define BTRACE_EVT_CAT_UMA			0x00800000

/* Markers - User-defined markers for trace visualization
 * [marker, user, annotation, label, custom]
 */
#define BTRACE_EVT_CAT_MARKERS			0x40000000

/* User Events - User-defined events, temporary and not to be committed
 * [user, custom, temporary, debug, test]
 */
#define BTRACE_EVT_CAT_USER			0x80000000

/*
 * Event types
 */

/* Tracing */
#define BTRACE_EVT_TYPE_NULL			0
#define BTRACE_EVT_TYPE_OVERFLOW		1	// [start_ts][lost_count]
#define BTRACE_EVT_TYPE_MARKER_START		2	// [name:16*8]
#define BTRACE_EVT_TYPE_MARKER_END		3
#define BTRACE_EVT_TYPE_MARKER_INSTANT		4	// [name:16*8]
#define BTRACE_EVT_TYPE_MEASUREMENT		5	// [dummy]

/* Threading */
#define BTRACE_EVT_TYPE_THREAD_SWITCH		10	// [id]

/* Timers */
#define BTRACE_EVT_TYPE_TIMER_START		20	// [id][timeout]
#define BTRACE_EVT_TYPE_TIMER_STOP		21	// [id]
#define BTRACE_EVT_TYPE_TIMER_EXPIRE		22	// [id]
#define BTRACE_EVT_TYPE_TIMER_HRT_START		23
#define BTRACE_EVT_TYPE_TIMER_HRT_END		24	// [expired_count][delta_next]
#define BTRACE_EVT_TYPE_TIMER_HRT_EXPIRED	25	// [id][delay]
#define BTRACE_EVT_TYPE_TIMER_HRT_SET		26	// [timeout]

/* Scheduler */
#define BTRACE_EVT_TYPE_SCHEDULER_START		30
#define BTRACE_EVT_TYPE_SCHEDULER_END		31	// [reschedule]
#define BTRACE_EVT_TYPE_WORKLET_CB_START	32	// [id][cbdata][user_state]
#define BTRACE_EVT_TYPE_WORKLET_CB_END		33	// [user_state][reschedule:8][stop_reason:8]
#define BTRACE_EVT_TYPE_INTR_CB_START		34	// [intstatus][group_id][id][handler]
#define BTRACE_EVT_TYPE_INTR_CB_END		35	// [reschedule]
#define BTRACE_EVT_TYPE_TIMER_CB_START		36	// [id][timer]
#define BTRACE_EVT_TYPE_TIMER_CB_END		37	// [id]
#define BTRACE_EVT_TYPE_WORKLET_SCHEDULE	38	// [id][cbdata]
#define BTRACE_EVT_TYPE_WORKLET_CANCEL		39	// [id][cbdata]
#define BTRACE_EVT_TYPE_WORKLET_QUERY_STOP	42	// [id][quota_used_period][quota_used_cur]
							//	[scheduler_period][stop_reason:8]
#define BTRACE_EVT_TYPE_TXQ_START		44	// [enqueued]
#define BTRACE_EVT_TYPE_TXQ_END			45	// [enqueued][processed][reschedule]

/* Interrupts */
#define BTRACE_EVT_TYPE_INTR_TIMER_ISR_START	50
#define BTRACE_EVT_TYPE_INTR_TIMER_ISR_END	51
#define BTRACE_EVT_TYPE_INTR_MAIN_ISR_START	52
#define BTRACE_EVT_TYPE_INTR_MAIN_ISR_END	53	// [ours]
#define BTRACE_EVT_TYPE_INTR_PRI_START		54	// [intstatus]
#define BTRACE_EVT_TYPE_INTR_PRI_END		55
#define BTRACE_EVT_TYPE_INTR_PRI_ISR_START	56	// [intstatus][id]
#define BTRACE_EVT_TYPE_INTR_PRI_ISR_END	57
#define BTRACE_EVT_TYPE_INTR_SEC_START		58	// [intstatus][group_id]
#define BTRACE_EVT_TYPE_INTR_SEC_END		59	// [scheduled][pending]
#define BTRACE_EVT_TYPE_INTR_SEC_ISR_START	60	// [intstatus][group_id][id]
#define BTRACE_EVT_TYPE_INTR_SEC_ISR_END	61
#define BTRACE_EVT_TYPE_INTR_TRIGGER_START	62	// [interrupts][group_id][pending]
#define BTRACE_EVT_TYPE_INTR_TRIGGER_END	63	// [scheduled][pending]
#define BTRACE_EVT_TYPE_INTR_PRI_UNHANDLED	64	// [intstatus]
#define BTRACE_EVT_TYPE_INTR_SEC_UNHANDLED	65	// (reserved)
#define BTRACE_EVT_TYPE_INTR_POSTURE_START	70	// [new]
#define BTRACE_EVT_TYPE_INTR_POSTURE_END	71

/* IOCTLs */
#define BTRACE_EVT_TYPE_IOCTL_START		90	// [cmd]
#define BTRACE_EVT_TYPE_IOCTL_END		91	// [result]
#define BTRACE_EVT_TYPE_IOVAR_START		92	// [name:16*8]
#define BTRACE_EVT_TYPE_IOVAR_END		93	// [result]

/* AVS */
#define BTRACE_EVT_TYPE_AVS_VADJUST		100	// [voltage]
#define BTRACE_EVT_TYPE_AVS_TRACK		101	// [avs_temp][arm_temp]

/* Paging */
#define BTRACE_EVT_TYPE_PAGEFAULT_START		110	// [fault_addr][access_type][pc][spsr]
#define BTRACE_EVT_TYPE_PAGEFAULT_END		111

/* Memory */
#define BTRACE_EVT_TYPE_ALLOC			120	// [address][size][inuse][caller_id]
#define BTRACE_EVT_TYPE_FREE			121	// [address][size][inuse][caller_id]

/* User events */
#define BTRACE_EVT_TYPE_USER_START		130	// [name:16*8][...]
#define BTRACE_EVT_TYPE_USER_END		131	// [...]
#define BTRACE_EVT_TYPE_USER_INSTANT		132	// [name:16*8][...]

/* Interrupt groups */
#define BTRACE_EVT_TYPE_INTR_SYNC		140	// [group_id][intmask][intmask_prev]
#define BTRACE_EVT_TYPE_INTR_IRQ_ENABLE		141	// [group_id]
#define BTRACE_EVT_TYPE_INTR_IRQ_DISABLE	142	// [group_id]
#define BTRACE_EVT_TYPE_INTR_ENABLE		143	// [group_id][interrupts]
#define BTRACE_EVT_TYPE_INTR_DISABLE		144	// [group_id][interrupts]
#define BTRACE_EVT_TYPE_INTR_PROCESS		145	// [group_id][intstatus_raw][enabled]
							//	[masked][pending][intstatus]
#define BTRACE_EVT_TYPE_INTR_CANCEL		146	// [group_id][interrupts]
#define BTRACE_EVT_TYPE_INTR_WORKLET_START	147	// [group_id][pending]
#define BTRACE_EVT_TYPE_INTR_WORKLET_END	148	// [group_id][reschedule]
#define BTRACE_EVT_TYPE_INTR_GET_INTSTATUS	149	// [group_id][intstatus_raw][enabled]
							//	[intstatus]
#define BTRACE_EVT_TYPE_INTR_CLEAR_INTSTATUS	150	// [group_id][interrupts]
#define BTRACE_EVT_TYPE_INTR_MASK		151	// [group_id][interrupts][masked]
#define BTRACE_EVT_TYPE_INTR_UNMASK		152	// [group_id][interrupts][masked]
#define BTRACE_EVT_TYPE_INTR_SET_PENDING	153	// [group_id][interrupts][pending]
#define BTRACE_EVT_TYPE_INTR_CLEAR_PENDING	154	// [group_id][interrupts][pending]

/* MAC */
#define BTRACE_EVT_TYPE_MAC_RXFIFO_START	170	// [process_fifos]
#define BTRACE_EVT_TYPE_MAC_RXFIFO_END		171	// [reschedule_fifos]
#define BTRACE_EVT_TYPE_MAC_SCAN_STATE_CHANGE	172	// [event][old_state][new_state]
#define BTRACE_EVT_TYPE_MAC_CHANSPEC_SET_START	200	// [chanspec]
#define BTRACE_EVT_TYPE_MAC_CHANSPEC_SET_END	201
#define BTRACE_EVT_TYPE_MAC_SUSPEND_START	202	// [mac_enabled][suspend_depth][caller_id]
#define BTRACE_EVT_TYPE_MAC_SUSPEND_END		203	// [mac_enabled][suspend_depth]
#define BTRACE_EVT_TYPE_MAC_ENABLE_START	204	// [mac_enabled][suspend_depth][caller_id]
#define BTRACE_EVT_TYPE_MAC_ENABLE_END		205	// [mac_enabled][suspend_depth]
#define BTRACE_EVT_TYPE_MAC_MSCH_CB_START	210	// [fn][type][chanspec]
#define BTRACE_EVT_TYPE_MAC_MSCH_CB_END		211
#define BTRACE_EVT_TYPE_MAC_SCAN_WATCHDOG	212
#define BTRACE_EVT_TYPE_MAC_SCAN_TIMERFN	213
#define BTRACE_EVT_TYPE_MAC_SCAN_WLC_SCAN	214
#define BTRACE_EVT_TYPE_MAC_SCAN_MSCH_TSLOT_REG 215
#define BTRACE_EVT_TYPE_MAC_SCAN_MSCH_TSLOT_UNREG 216

/* Function tracing */
#define BTRACE_EVT_TYPE_FUNC_MAN_ENTER		230	// [fn][caller_fn][stack_ptr][cyclecnt][...]
#define BTRACE_EVT_TYPE_FUNC_MAN_EXIT		231	// [cyclecnt][duration]
#define BTRACE_EVT_TYPE_FUNC_AUTO_ENTER		232	// [fn][caller_fn][stack_ptr][cyclecnt]
#define BTRACE_EVT_TYPE_FUNC_AUTO_EXIT		233	// [cyclecnt]

/* Periodic services  */
#define BTRACE_EVT_TYPE_PERIODIC_START_FN	240	// [fn]
#define BTRACE_EVT_TYPE_PERIODIC_STOP_FN	241	// [result]

/* Deferered processing */
#define BTRACE_EVT_TYPE_DEFERRED_START		250	// [id][list_count]
#define BTRACE_EVT_TYPE_DEFERRED_END		251	// [id][list_count][stop_reason:8]
#define BTRACE_EVT_TYPE_DEFERRED_SCHEDULE	252	// [id][list_count]
#define BTRACE_EVT_TYPE_DEFERRED_CANCEL		253	// [id][list_count]

/* Locking */
#define BTRACE_EVT_TYPE_LOCK_START		300	// [lock_fn][caller_id]
#define BTRACE_EVT_TYPE_LOCK_END		301
#define BTRACE_EVT_TYPE_UNLOCK_START		302	// [unlock_fn][caller_id]
#define BTRACE_EVT_TYPE_UNLOCK_END		303

/* PHY */
#define BTRACE_EVT_TYPE_PHY_CHANSPEC_START	500	// [chanspec][scan_inprog]
#define BTRACE_EVT_TYPE_PHY_CHANSPEC_END	501
#define BTRACE_EVT_TYPE_PHY_TXPWR_LIM_SET_START	502
#define BTRACE_EVT_TYPE_PHY_TXPWR_LIM_SET_STOP	503
#define BTRACE_EVT_TYPE_PHY_CALS_START		504
#define BTRACE_EVT_TYPE_PHY_CALS_STOP		505
#define BTRACE_EVT_TYPE_PHY_IQEST_START		506	// [samples]
#define BTRACE_EVT_TYPE_PHY_IQEST_STOP		507

/* MLO/MLC */
#define BTRACE_EVT_TYPE_MLC_SYNC_START		600	// [transaction_id:8]
#define BTRACE_EVT_TYPE_MLC_SYNC_END		601	// [complete:8]
#define BTRACE_EVT_TYPE_MLC_PUSH_START		610	// [transaction_id:8]
#define BTRACE_EVT_TYPE_MLC_PUSH_END		611	// [complete:8][retry_cnt:8]
#define BTRACE_EVT_TYPE_MLC_CONSUME_START	620	// [ring_id][available][process]
#define BTRACE_EVT_TYPE_MLC_CONSUME_END		621	// [more]
#define BTRACE_EVT_TYPE_MLO_MAP_MSG_ENQUEUE	700	// [src_unit:8][dst_unit:8][id:8][prio:8]
#define BTRACE_EVT_TYPE_MLO_MAP_MSG_DEQUEUE	701	// [src_unit:8][dst_unit:8][id:8][prio:8]
#define BTRACE_EVT_TYPE_MLO_EVT_ENQUEUE		710	// [src_unit:8][dst_unit:8][id:16]
#define BTRACE_EVT_TYPE_MLO_EVT_DEQUEUE		711	// [src_unit:8][dst_unit:8][id:16]
#define BTRACE_EVT_TYPE_MLO_STATE_CHANGE_START	720	// [unit:8][state_new:8][state_old:8]
#define BTRACE_EVT_TYPE_MLO_STATE_CHANGE_END	721
#define BTRACE_EVT_TYPE_MLO_LINK_SR_START	722	// [id][force]
#define BTRACE_EVT_TYPE_MLO_LINK_SR_END		723
#define BTRACE_EVT_TYPE_MLO_TXFIFO_FLUSH_START	724	// [start_idx:8][nfifo:8][linkid:8]
							//	[unused:8][bitmap_lo][bitmap_hi]
#define BTRACE_EVT_TYPE_MLO_TXFIFO_FLUSH_END	725

/* PCIe */
#define BTRACE_EVT_TYPE_PCIE_BAR_SET		800	// [bar:8][window:8][unused:16][address]
							//	[region_old][region_new]
							//	[caller_id][duration]
#define BTRACE_EVT_TYPE_PCIE_BAR_MAP_FIXED	801	// [bar:8][window:8][assigned:8][unused:8]
							//	[address][caller_id]
#define BTRACE_EVT_TYPE_PCIE_BAR_MAP_DYNAMIC	802	// [bar:8][window:8][assigned:8][unused:8]
							//	[address][caller_id]
#define BTRACE_EVT_TYPE_PCIE_BAR_SAVE		803	// [bar:8][window:8][unused:16]
							//	[addr_pa][caller_id]
#define BTRACE_EVT_TYPE_PCIE_BAR_RESTORE	804	// [bar:8][window:8][unused:16]
							//	[addr_pa][caller_id]

/* Unified Memory Access */
#define BTRACE_EVT_TYPE_UMA_READ		820	// [window_id][addr_va][addr_pa][size]
							//	[caller_id]
#define BTRACE_EVT_TYPE_UMA_READ16		822	// [window_id][addr_va][addr_pa][value]
							//	[caller_id]
#define BTRACE_EVT_TYPE_UMA_READ32		823	// [window_id][addr_va][addr_pa][value]
#define BTRACE_EVT_TYPE_UMA_READ64		824	// [window_id][addr_va][addr_pa][value_lo]
							//	[caller_id]
#define BTRACE_EVT_TYPE_UMA_WRITE		830	// [window_id][addr_va][addr_pa][size]
							//	[caller_id]
#define BTRACE_EVT_TYPE_UMA_WRITE16		832	// [window_id][addr_va][addr_pa][value]
							//	[caller_id]
#define BTRACE_EVT_TYPE_UMA_WRITE32		833	// [window_id][addr_va][addr_pa][value]
#define BTRACE_EVT_TYPE_UMA_WRITE64		834	// [window_id][addr_va][addr_pa][value_lo]
							//	[caller_id]
#define BTRACE_EVT_TYPE_UMA_WINDOW_CREATE_START	840	// [window_id][addr_pa][size:16]
							//	[flags:16][caller_id]
#define BTRACE_EVT_TYPE_UMA_WINDOW_CREATE_END	841	// [window_id][mapping_id][addr_va]
							//	[chan:8][subchan:8][unused:16]
#define BTRACE_EVT_TYPE_UMA_WINDOW_SET_START	842	// [window_id][addr_pa][caller_id]
#define BTRACE_EVT_TYPE_UMA_WINDOW_SET_END	843	// [window_id][addr_va][chan:8][subchan:8]
							//	[unused:16]
#define BTRACE_EVT_TYPE_UMA_ACCESS_CHECK_ERROR	850	// [window_id][addr_pa][size][error]
							//	[caller_id]
#define BTRACE_EVT_TYPE_UMA_MAPPING_CREATE	860	// [mapping_id][dynamic:8][chan:8]
							//	[subchan:8][unused:16]
#define BTRACE_EVT_TYPE_UMA_MAPPING_DESTROY	861	// [mapping_id]
#define BTRACE_EVT_TYPE_UMA_MAPPING_SET_START	862	// [mapping_id][addr_pa][size]
							//	[chan:8][subchan:8][unused:16]
#define BTRACE_EVT_TYPE_UMA_MAPPING_SET_END	863	// [mapping_id][addr_va]

/* Faults */
#define BTRACE_EVT_TYPE_FAULT_PSMWD_ISR		900
#define BTRACE_EVT_TYPE_FAULT_PSMWD_HANDLER	901
#define BTRACE_EVT_TYPE_FAULT_MLO_ISR		902
#define BTRACE_EVT_TYPE_FAULT_MLO_HANDLER	903
#define BTRACE_EVT_TYPE_FAULT_TRAP		904	// [type][pc][lr][sp][cpsr][spsr]
							//	[abt_fsr][abt_far]
#define BTRACE_EVT_TYPE_FAULT_FIQ		905	// [pc][spsr][worklet_id][fn_id]
#define BTRACE_EVT_TYPE_FAULT_ASSERT		906

/* Reserved temporary events range */
#define BTRACE_EVT_TYPE_TEMP_START		10000
#define BTRACE_EVT_TYPE_TEMP_END		20000

/* Thread identifiers */
typedef enum {
	BTRACE_THREAD_UNKNOWN	= 0,
	BTRACE_THREAD_ISR	= 1,
	BTRACE_THREAD_IDLE	= 2,
	BTRACE_THREAD_MAIN	= 3,
	BTRACE_THREAD_AVS	= 4,
	BTRACE_THREAD_MLO	= 5,
	BTRACE_THREAD_TXQ	= 6,
	BTRACE_THREAD_LAST
} btrace_thread_id_t;

/* Tracing modes */
typedef enum {
	BTRACE_MODE_CONTINUOUS	= 0,		/* Continuous tracing */
	BTRACE_MODE_LIMITED,			/* Limit output trace file to a certain size */
	BTRACE_MODE_ROTATING,			/* Discard oldest trace data if limit reached */
	BTRACE_MODE_LAST
} btrace_mode_t;

typedef struct btrace_info btrace_info_t;

/**
 * Function tracing context used by @ref btrace_func() and @ref btrace_func_cat().
 */
typedef struct {
	btrace_info_t	*btrace;
	uint32		enter_ts;
} btrace_func_info_t;

btrace_info_t*	btrace_get_inst(osl_t *osh);
bool		btrace_init(osl_t *osh, uint unit);
void		btrace_deinit(osl_t *osh);
void		btrace_tracedata_header(osl_t *osh, const char *module, struct bcmstrbuf *buf);
bool		btrace_enable(osl_t *osh, bool enable);
void		btrace_set_categories(osl_t *osh, uint32 categories);
void		btrace_set_mode(osl_t *osh, btrace_mode_t mode, uint limit);
void		btrace_enable_for_thread(osl_t *osh, void *thread, btrace_thread_id_t thread_id);
btrace_thread_id_t btrace_get_thread_id(osl_t *osh, void *thread);
btrace_info_t*	btrace_check(osl_t *osh, uint32 categories);
btrace_info_t*	btrace_check_ex(btrace_info_t *trace, uint32 categories);
bool		btrace_write(btrace_info_t *trace, uint16 type, uint32 *event, uint length);
void		btrace_func_internal(btrace_func_info_t *pinfo);
bool		btrace_flush_internal(btrace_info_t *trace, time_ms_t timeout);
void		btrace_notify_in_isr(osl_t *osh);

/* Get caller address as a trace id. */
#define btrace_get_caller()									\
	btrace_get_id(__builtin_extract_return_addr(__builtin_return_address(0)))

/* Get caller address as a trace id if no caller trace id is specified */
#define btrace_get_caller_ex(caller_id)								\
	(caller_id ? caller_id : btrace_get_caller())

/* Convert an object pointer to a trace id. In NIC drivers on 64-bit platforms this strips the
 * upper 32-bits from the address. In FD drivers this clears the ARM Thumb bit of the address.
 */
#define btrace_get_id(ptr)		(((uint32)(uintptr)ptr) & ~0x1)

/* Convert any pointer to a 32-bit btrace argument. In NIC drivers on 64-bit platforms this
 * strips the upper 32-bits from the address.
 */
#define btrace_get_arg(ptr)		((uint32)(uintptr)ptr)

/* Get frame address of the current function as an indicator of current stack level */
#if defined(DONGLEBUILD)
#define btrace_get_stackptr()		((uint32)__builtin_frame_address(0))
#else /* DONGLEBUILD */
#define btrace_get_stackptr()		(0)
#endif /* DONGLEBUILD */

/* Get value of CPU cycle counter */
#if defined(DONGLEBUILD)
#define btrace_get_cyclecount()		get_arm_cyclecount()
#else /* DONGLEBUILD */
#define btrace_get_cyclecount()		(0)
#endif /* DONGLEBUILD */

/* Get value of the best available clock */
#if defined(DONGLEBUILD)
#define btrace_get_best_clock()		get_arm_cyclecount()
#else /* DONGLEBUILD */
#define btrace_get_best_clock()		OSL_SYSUPTIME_NS()
#endif /* DONGLEBUILD */

#if defined(DONGLEBUILD)
#define btrace_could_block(osh)		(btrace_check(osh, BTRACE_EVT_CAT_ALL) != NULL)
#else /* DONGLEBUILD */
#define btrace_could_block(osh)		(FALSE)
#endif /* DONGLEBUILD */

/* Macro for disabling function inlining, eg. when using btrace_get_caller() */
#define BTRACE_NOINLINE			noinline

/* Macro for disabling automatic function tracing (BCM_BTRACE_FUNC) for a specific function */
#define BTRACE_NOINSTR_FUNC		__attribute__ ((no_instrument_function))

/**
 * Macro for unconditionally inserting a trace event into the buffer.
 *
 * @param osh		Pointer to OS handle, may be NULL in FD drivers.
 * @param type		Trace event type (@ref BTRACE_EVT_TYPE_*).
 * @param ...		Optional event arguments.
 */
#define btrace_always(osh, type, ...)								\
	do {	btrace_info_t *_btrace = btrace_get_inst(osh);					\
		if (_btrace) {									\
			uint32 _btrace_event[] = { 0, 0, 0, ##__VA_ARGS__ };			\
			btrace_write(_btrace, (type), _btrace_event, sizeof(_btrace_event));	\
		}										\
	} while (0)

/**
 * Macro for inserting a trace event into the buffer if tracing is enabled and the specified
 * trace categories match the currently active trace categories.
 *
 * @param osh		Pointer to OS handle, may be NULL in FD drivers.
 * @param categories	Trace event categories bitmap (@ref BTRACE_EVT_CAT_*).
 * @param type		Trace event type (@ref BTRACE_EVT_TYPE_*).
 * @param ...		Optional event arguments.
 */
#define btrace(osh, categories, type, ...)							\
	do {	btrace_info_t *_btrace = btrace_check((osh), (categories));			\
		if (_btrace) {									\
			uint32 _btrace_event[] = { 0, 0, 0, ##__VA_ARGS__ };			\
			btrace_write(_btrace, (type), _btrace_event, sizeof(_btrace_event));	\
		}										\
	} while (0)

/**
 * Same as the @ref btrace() macro above, but also insert the first 16 characters of the
 * specified event identifier.
 *
 * @param osh		Pointer to OS handle, may be NULL in FD drivers.
 * @param categories	Trace event categories bitmap (@ref BTRACE_EVT_CAT_*).
 * @param type		Trace event type (@ref BTRACE_EVT_TYPE_*).
 * @param id		Pointer to identifier string.
 * @param ...		Optional event arguments.
 */
#define btrace_id(osh, categories, type, id, ...)						\
	do {	btrace_info_t *_btrace = btrace_check((osh), (categories));			\
		if (_btrace) {									\
			uint32 _btrace_event[] = { 0, 0, 0, 0, 0, 0, 0, ##__VA_ARGS__ };	\
			char *src = (id), *dst = (char*)&_btrace_event[3], *end = dst + 16;	\
			while (*src && dst != end) { *dst++ = *src++; }				\
			btrace_write(_btrace, (type), _btrace_event, sizeof(_btrace_event));	\
		}										\
	} while (0)

/**
 * Macro for inserting function enter and exit trace events into the buffer.
 *
 * This macro accepts a trace event categories bitmap to allow more control over which event
 * categories are checked against. For function tracing controlled by the @ref
 * BTRACE_EVT_CAT_FUNCTIONS category, @ref btrace_func().
 *
 * @param osh		Pointer to OS handle, may be NULL in FD drivers.
 * @param categories	Trace event categories bitmap (@ref BTRACE_EVT_CAT_*).
 * @param function	Pointer to current function.
 * @param ...		Optional event arguments.
 */
#define btrace_func_cat(osh, categories, function, ...)						\
	btrace_func_info_t __btrace_func __attribute__ ((__cleanup__(btrace_func_internal))) =	\
		{ btrace_check((osh), categories), btrace_get_cyclecount() };			\
	if (__btrace_func.btrace) {								\
		uint32 _btrace_event[] = { 0, 0, 0,						\
			btrace_get_id(function), btrace_get_caller(),				\
			btrace_get_stackptr(), btrace_get_cyclecount(), ##__VA_ARGS__ };	\
		btrace_write(__btrace_func.btrace, BTRACE_EVT_TYPE_FUNC_MAN_ENTER,		\
			_btrace_event, sizeof(_btrace_event));					\
	}

/**
 * Macro for inserting function enter and exit trace events into the buffer.
 *
 * This macro is controlled by the @ref BTRACE_EVT_CAT_FUNCTIONS category. For more control over
 * which event categories are checked against, @ref btrace_func_cat().
 *
 * @param osh		Pointer to OS handle, may be NULL in FD drivers.
 * @param function	Pointer to current function.
 * @param ...		Optional event arguments.
 */
#define btrace_func(osh, function, ...)								\
	btrace_func_info_t __btrace_func __attribute__ ((__cleanup__(btrace_func_internal))) =	\
		{ btrace_check((osh), BTRACE_EVT_CAT_FUNCTIONS), btrace_get_cyclecount() };	\
	if (__btrace_func.btrace) {								\
		uint32 _btrace_event[] = { 0, 0, 0,						\
			btrace_get_id(function), btrace_get_caller(),				\
			btrace_get_stackptr(), btrace_get_cyclecount(), ##__VA_ARGS__ };	\
		btrace_write(__btrace_func.btrace, BTRACE_EVT_TYPE_FUNC_MAN_ENTER,		\
			_btrace_event, sizeof(_btrace_event));					\
	}

/**
 * Macro for flushing the trace event buffer.
 *
 * This is a blocking function and non-zero timeout values should only be used in halting paths.
 *
 * @param osh		Pointer to OS handle, may be NULL in FD drivers.
 * @param timeout_ms	Flush timeout in milliseconds.
 */
#define btrace_flush(osh, timeout_ms)								\
	do {	btrace_info_t *_btrace = btrace_check((osh), BTRACE_EVT_CAT_ALL);		\
		if (_btrace) {									\
			(void)btrace_flush_internal(_btrace, timeout_ms);			\
		}										\
	} while (0)

#else /* BCM_BTRACE */

#define BTRACE_NOINLINE
#define BTRACE_NOINSTR_FUNC

#define btrace_get_caller()			(0)
#define btrace_get_caller_ex(caller_id)		(0)
#define btrace_could_block(osh)			(FALSE)
#define btrace_always(osh, type, ...)
#define btrace(osh, categories, type, ...)
#define btrace_id(osh, id, ...)
#define btrace_func(osh, function, ...)
#define btrace_flush(osh, timeout_ms)

#endif /* BCM_BTRACE */

typedef uint32 btrace_id_t;

#if !defined(BCM_BTRACE) || !defined(BCM_BTRACE_FUNC)
#define btrace_notify_in_isr(osh)
#endif /* !BCM_BTRACE || !BCM_BTRACE_FUNC */

/**
 * Macro for inserting a user-defined START trace event into the buffer.
 *
 * @note These events are meant for TEMPORARY use and may NOT be committed.
 *
 * @param osh		Pointer to OS handle, may be NULL in FD drivers.
 * @param id		Pointer to identifier string.
 * @param ...		Optional event arguments.
 */
#define btrace_user_start(osh, id, ...)								\
	btrace_id((osh), BTRACE_EVT_CAT_USER, BTRACE_EVT_TYPE_USER_START, (id), ##__VA_ARGS__)

/**
 * Macro for inserting a user-defined END trace event into the buffer.
 *
 * @note These events are meant for TEMPORARY use and may NOT be committed.
 *
 * @param osh		Pointer to OS handle, may be NULL in FD drivers.
 * @param ...		Optional event arguments.
 */
#define btrace_user_end(osh, ...)								\
	btrace((osh), BTRACE_EVT_CAT_USER, BTRACE_EVT_TYPE_USER_END, ##__VA_ARGS__)

/**
 * Macro for inserting a user-defined INSTANT trace event into the buffer.
 *
 * @note These events are meant for TEMPORARY use and may NOT be committed.
 *
 * @param osh		Pointer to OS handle, may be NULL in FD drivers.
 * @param id		Pointer to identifier string.
 * @param ...		Optional event arguments.
 */
#define btrace_user_instant(osh, id, ...)							\
	btrace_id((osh), BTRACE_EVT_CAT_USER, BTRACE_EVT_TYPE_USER_INSTANT, (id), ##__VA_ARGS__)

/**
 * Macro for inserting a user-defined START trace event into the buffer.
 *
 * @note These events are meant for TEMPORARY use and may be committed.
 *
 * @param osh		Pointer to OS handle, may be NULL in FD drivers.
 * @param id		Pointer to identifier string.
 * @param ...		Optional event arguments.
 */
#define btrace_temporary_start(osh, id, ...)							\
	btrace_id((osh), BTRACE_EVT_CAT_TEMPORARY, BTRACE_EVT_TYPE_USER_START, (id), ##__VA_ARGS__)

/**
 * Macro for inserting a user-defined END trace event into the buffer.
 *
 * @note These events are meant for TEMPORARY use and may be committed.
 *
 * @param osh		Pointer to OS handle, may be NULL in FD drivers.
 * @param ...		Optional event arguments.
 */
#define btrace_temporary_end(osh, ...)								\
	btrace((osh), BTRACE_EVT_CAT_TEMPORARY, BTRACE_EVT_TYPE_USER_END, ##__VA_ARGS__)

/**
 * Macro for inserting a user-defined INSTANT trace event into the buffer.
 *
 * @note These events are meant for TEMPORARY use and may be committed.
 *
 * @param osh		Pointer to OS handle, may be NULL in FD drivers.
 * @param id		Pointer to identifier string.
 * @param ...		Optional event arguments.
 */
#define btrace_temporary_instant(osh, id, ...)							\
	btrace_id((osh), BTRACE_EVT_CAT_TEMPORARY, BTRACE_EVT_TYPE_USER_INSTANT,		\
	(id), ##__VA_ARGS__)

/**
 * Macro for inserting a trace marker START trace event into the buffer.
 *
 * @param osh		Pointer to OS handle, may be NULL in FD drivers.
 * @param id		Pointer to identifier string.
 */
#define btrace_marker_start(osh, id)								\
	btrace_id((osh), BTRACE_EVT_CAT_MARKERS, BTRACE_EVT_TYPE_MARKER_START, (id))

/**
 * Macro for inserting a trace marker END trace event into the buffer.
 *
 * @param osh		Pointer to OS handle, may be NULL in FD drivers.
 */
#define btrace_marker_end(osh)									\
	btrace((osh), BTRACE_EVT_CAT_MARKERS, BTRACE_EVT_TYPE_MARKER_END)

/**
 * Macro for inserting a trace marker INSTANT trace event into the buffer.
 *
 * @param osh		Pointer to OS handle, may be NULL in FD drivers.
 * @param id		Pointer to identifier string.
 */
#define btrace_marker_instant(osh, id)								\
	btrace_id((osh), BTRACE_EVT_CAT_MARKERS, BTRACE_EVT_TYPE_MARKER_INSTANT, (id))

#endif /* _bcm_trace_h_ */
