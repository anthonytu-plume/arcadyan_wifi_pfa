/** \file bcm_btrace.h
 *
 * Binary event tracing module.
 *
 * See https://confluence.broadcom.net/display/BCAWLAN/Binary+event+tracing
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
 * $Id: bcm_btrace.h 872240 2026-05-12 02:13:16Z $
 */

#ifndef _bcm_trace_h_
#define _bcm_trace_h_

#if defined(BCM_BTRACE)

#include <typedefs.h>
#include <bcmutils.h>
#include <bcm_btrace_shared.h>

/*
 * Event categories
 */

#define BTRACE_EVT_CAT_ALL			0xffffffff
#define BTRACE_EVT_CAT_SCHEDULER		0x00000001	/* Scheduler */
#define BTRACE_EVT_CAT_SCHEDULER_EXT		0x00000002	/* Scheduler extended */
#define BTRACE_EVT_CAT_TIMERS			0x00000004	/* Timers */
#define BTRACE_EVT_CAT_TIMERS_EXT		0x00000008	/* Timers extended */
#define BTRACE_EVT_CAT_INTRS			0x00000010	/* Interrupt handling */
#define BTRACE_EVT_CAT_INTRS_EXT		0x00000020	/* Interrupt handling extended */
#define BTRACE_EVT_CAT_THREADS			0x00000040	/* Thread switches */
#define BTRACE_EVT_CAT_IOCTLS			0x00000080	/* IOCTLs */
#define BTRACE_EVT_CAT_INTRS_POSTURE		0x00000100	/* Global interrupt posture */
#define BTRACE_EVT_CAT_AVS			0x00000200	/* Adaptive Voltage Scaling */
#define BTRACE_EVT_CAT_SWPAGING			0x00000400	/* Software paging */
#define BTRACE_EVT_CAT_MEMORY			0x00000800	/* Memory management */
#define BTRACE_EVT_CAT_INTR_GROUPS		0x00001000	/* Interrupt group state */
#define BTRACE_EVT_CAT_MAC			0x00002000	/* MAC events */
#define BTRACE_EVT_CAT_MAINTENANCE		0x00004000	/* Various housekeeping events */
#define BTRACE_EVT_CAT_FUNCTIONS		0x00008000	/* Function tracing events */
#define BTRACE_EVT_CAT_LOCKING			0x00010000	/* Locking events */
#define BTRACE_EVT_CAT_DEFERRED			0x00020000	/* Deferred processing events */
#define BTRACE_EVT_CAT_RESERVED			0x00040000	/* Reserved for future use */
#define BTRACE_EVT_CAT_PHY			0x00080000	/* PHY events */
#define BTRACE_EVT_CAT_MLO_MLC			0x00100000	/* MLO/MLC events */
#define BTRACE_EVT_CAT_TEMPORARY		0x00200000	/* For temporary use */
#define BTRACE_EVT_CAT_PCIE			0x00400000	/* PCIe events */
#define BTRACE_EVT_CAT_MARKERS			0x40000000	/* Markers */
#define BTRACE_EVT_CAT_USER			0x80000000	/* User-defined events */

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
#define BTRACE_EVT_TYPE_MAC_SCAN_WATCHDOG       212
#define BTRACE_EVT_TYPE_MAC_SCAN_TIMERFN        213
#define BTRACE_EVT_TYPE_MAC_SCAN_WLC_SCAN       214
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

/* MLO */
#define BTRACE_EVT_TYPE_MLO_SYNC_START		400	// [transaction_id:8]
#define BTRACE_EVT_TYPE_MLO_SYNC_END		401	// [complete:8]
#define BTRACE_EVT_TYPE_MLO_PUSH_START		410	// [transaction_id:8]
#define BTRACE_EVT_TYPE_MLO_PUSH_END		411	// [complete:8][retry_cnt:8]
#define BTRACE_EVT_TYPE_MLO_CONSUME_START	420	// [ring_id][available][process]
#define BTRACE_EVT_TYPE_MLO_CONSUME_END		421	// [more]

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
#define BTRACE_EVT_TYPE_MLO_LINK_SR_START	722	// [fn][force]
#define BTRACE_EVT_TYPE_MLO_LINK_SR_END		723
#define BTRACE_EVT_TYPE_MLO_TXFIFO_FLUSH_START	724	// [start_idx:8][nfifo:8][linkid:8]
							//	[unused:8][bitmap_lo][bitmap_hi]
#define BTRACE_EVT_TYPE_MLO_TXFIFO_FLUSH_END	725

/* PCIe */
#define BTRACE_EVT_TYPE_PCIE_BAR_SET		800	// [bar:8][window:8][unused:16][address]
							//	[region_old][region_new]
							//	[caller_id][duration]

/* Temporary events range */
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
void		btrace_set_alt_location(osl_t *osh, bool enable);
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
 * @param type		Trace event type (@see BTRACE_EVT_TYPE_*)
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
 * trace categories match the currently active trace categories
 *
 * @param osh		Pointer to OS handle, may be NULL in FD drivers.
 * @param categories	Trace event categories bitmap (@see BTRACE_EVT_CAT_*)
 * @param type		Trace event type (@see BTRACE_EVT_TYPE_*)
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
 * Same as the @see btrace macro above, but also insert the first 16 characteds of the specified
 * event identifier.
 *
 * @param osh		Pointer to OS handle, may be NULL in FD drivers.
 * @param categories	Trace event categories bitmap (@see BTRACE_EVT_CAT_*)
 * @param type		Trace event type (@see BTRACE_EVT_TYPE_*)
 * @param id		Pointer to identifier string.
 * @param ...		Optional event arguments.
 */
#define btrace_id(osh, categories, type, id, ...)						\
	do {	btrace_info_t *_btrace = btrace_check((osh), (categories));			\
		if (_btrace) {									\
			uint32 _btrace_event[] = { 0, 0, 0, 0, 0, 0, 0, ##__VA_ARGS__ };	\
			/* coverity[dont_call] */						\
			strncpy((char*)&_btrace_event[3], (id), MIN(strlen(id), 16));		\
			btrace_write(_btrace, (type), _btrace_event, sizeof(_btrace_event));	\
		}										\
	} while (0)

/**
 * Macro for inserting function enter and exit trace events into the buffer.
 *
 * This macro accepts a trace event categories bitmap to allow more control over which event
 * categories are checked against. For function tracing controlled by the @see
 * BTRACE_EVT_CAT_FUNCTIONS category, @see btrace_func.
 *
 *
 * @param osh		Pointer to OS handle, may be NULL in FD drivers.
 * @param categories	Trace event categories bitmap (@see BTRACE_EVT_CAT_*)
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
 * This macro s controlled by the @see BTRACE_EVT_CAT_FUNCTIONS category. For more control over
 * which event categories are checked against, @see btrace_func_cat.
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
 * @param timeout_ms	Flush timeout.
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
