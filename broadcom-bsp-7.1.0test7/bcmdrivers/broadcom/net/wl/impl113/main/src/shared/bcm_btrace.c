/** \file bcm_btrace.c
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
 * $Id: bcm_btrace.c 878235 2026-08-30 14:13:24Z $
 */

#include <bcm_btrace.h>
#include <bcm_btrace_shared.h>
#include <bcm_globals.h>
#include <bcm_context.h>
#include <bcm_cmd.h>
#include <bcm_build_manifest.h>

#if defined(DONGLEBUILD)
#include <rte_cfg.h>
extern uint32 c0counts_per_us;
#endif /* DONGLEBUILD */

// #region Private definitions

#if !defined(BTRACE_BUFSIZE_BYTES)
#if defined(DONGLEBUILD)
#define BTRACE_BUFSIZE_BYTES		(1024 * 64)		/* Must be power of two */
#else /* DONGLEBUILD */
#define BTRACE_BUFSIZE_BYTES		(1024 * 1024)		/* Must be power of two */
#endif /* DONGLEBUILD */
#endif /* !BTRACE_BUFSIZE_BYTES */

STATIC_ASSERT((BTRACE_BUFSIZE_BYTES & (BTRACE_BUFSIZE_BYTES-1)) == 0);

#define BTRACE_RESERVED_SIZE		(16 * sizeof(uint32))	/* Reserved for extra (bytes) */
#define BTRACE_EVT_HEADER_LENGTH	(3  * sizeof(uint32))	/* Size of event header (bytes) */
#define BTRACE_EVT_MAX_ARGS_LENGTH	(15 * sizeof(uint32))	/* Max arguments size (bytes) */
#define BTRACE_FLUSH_TIMEOUT_MS		200
#define BTRACE_SHUTDOWN_TIMEOUT_MS	2000
#define BTRACE_FLUSH_INTERVAL_MS	1000			/* Periodic flush every 1 second */
#define BTRACE_MODE_DEFAULT		BTRACE_MODE_LIMITED
#define BTRACE_SIZE_LIMIT_DEFAULT	(1024 * 1024)

/*
 * Event header memory layout, assuming litte-endian ordering:
 *
 * [type:16][unused:4][args_length:4][thread_id:4][buflevel:4]
 *
 * arg_length: length of event arguments in 32-bit words. Maximum value is 15.
 * thread_id:  0 for unknown, 1..15 for mapped threads.
 * buflevel:  0..10 for 0%..100% fill level.
 */
#define EVENT_HEADER(type, args_len, thread_id, buflevel)	\
	((type) | ((args_len) >> 2 << 16) | \
	(((buflevel+1) & 0x0f) << 24) | (((thread_id) & 0xf) << 28))

/* Trace module instance data */
struct btrace_info
{
	osl_t			*osh;
	uint			unit;
	uint32			categories;		/* Enabled category bitmap */
	btrace_mode_t		mode;			/* Trace mode */
	time64_ns_t		overflow_start_ts;	/* Timestamp of last overflow start */
	uint			overflow_count;		/* Number of times overflowed */
	uint			overflow_lost_count;	/* Messages lost since last overflow */
	uint			total_lost_count;	/* Total messages lost */
	uint8			trace_seq;		/* Trace file sequence, for truncating */
	uint			trace_size;		/* Current trace size */
	uint			trace_limit;		/* Trace limit, 0 for no limit */
	uint			event_count;		/* Number of events */

#if !defined(DONGLEBUILD)
	spinlock_t		lock;			/* Trace module lock */
	struct work_struct	work;			/* Work item for file access */
	struct completion	flush_done;		/* Signals flush completion */
	struct timer_list	flush_timer;		/* Periodic flush timer */
	pid_t			thread_ids[BTRACE_THREAD_LAST]; /* Thread identifiers */
	uint32			base_address;		/* Kernel module base address */
	char			filename[64];		/* Current output filename */
	bool			sync_write;		/* Synchronous file writing */
#endif /* !DONGLEBUILD */

	btrace_ipc_t		ipc;			/* Local buffer, must be last member */
};

#if !defined(DONGLEBUILD) && defined(BCM_BTRACE_FUNC)

#define BTRACE_MAX_PROCESSES	4
#define BTRACE_MAX_PROCESSORS	4

/* Declare global variables for looking up the trace module instance for the current process in
 * contexts where we don't have access to the OS handle, e.g., @ref __cyg_profile_func_enter().
 */

/* Process ID map, for use in thread context */
struct btrace_pid_map {
	pid_t		pid;			/* Process ID, or 0 for unused entry */
	btrace_info_t	*trace;			/* Trace module instance, or 0 for unused entry */
} g_btrace_pid_map[BTRACE_MAX_PROCESSES] = { };

/* Processor number map, for use in interrupt context */
struct btrace_proc_map {
	btrace_info_t	*trace;			/* Trace module instance, or 0 for unused entry */
} g_btrace_proc_map[BTRACE_MAX_PROCESSORS] = { };

#endif /* !DONGLEBUILD && BCM_BTRACE_FUNC */

#if !defined(DONGLEBUILD)
static void btrace_worker(struct work_struct *work);
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 15, 0)
static void BTRACE_NOINSTR_FUNC btrace_flush_timer_cb(struct timer_list *t);
#else /* LINUX_VERSION_CODE >= KERNEL_VERSION(4, 15, 0) */
static void BTRACE_NOINSTR_FUNC btrace_flush_timer_cb(unsigned long data);
#endif /* LINUX_VERSION_CODE >= KERNEL_VERSION(4, 15, 0) */
#endif /* DONGLEBUILD */

/* Locking */
#if !defined(DONGLEBUILD)
typedef unsigned long				btrace_lock_state_t;
#define btrace_lock(trace_info, state)		spin_lock_irqsave(&(trace_info)->lock, (state))
#define btrace_unlock(trace_info, state)	spin_unlock_irqrestore(&(trace_info)->lock, (state))
#else /* !DONGLEBUILD */
typedef int_lock_state_t			btrace_lock_state_t;
#define btrace_lock(trace_info, state)		int_lock((trace_info)->osh, (state))
#define btrace_unlock(trace_info, state)	int_unlock((trace_info)->osh, (state))
#endif /* !DONGLEBUILD */

// #endregion

// #region Command handlers

/**
 * Handle 'btrace measure' sub-command.
 *
 * @param trace		Pointer to btrace module instance.
 * @param buf		Pointer to response buffer for command output.
 */
static void
btrace_cmd_measure(btrace_info_t *trace, struct bcmstrbuf *buf)
{
	int_lock_state_t saved;
	uint32 time;
	const int event_count = 16;
	int i = event_count;

	int_lock(trace->osh, saved);

	/* Skip the first measurement for caching effects */
	btrace(trace->osh, BTRACE_EVT_CAT_ALL, BTRACE_EVT_TYPE_MEASUREMENT, 0);

#if defined(DONGLEBUILD)
	time = get_arm_cyclecount();
#else /* DONGLEBUILD */
	time = OSL_SYSUPTIME_NS();
#endif /* DONGLEBUILD */
	do {
		btrace(trace->osh, BTRACE_EVT_CAT_ALL, BTRACE_EVT_TYPE_MEASUREMENT, i);
	} while (--i);
#if defined(DONGLEBUILD)
	time = get_arm_cyclecount() - time;
	time = (time * 1000 / c0counts_per_us);
#else /* DONGLEBUILD */
	time = OSL_SYSUPTIME_NS() - time;
#endif /* DONGLEBUILD */

	int_unlock(trace->osh, saved);

	bcm_bprintf(buf, "trace overhead: %uns%s\n", time / event_count,
		trace->ipc.flags_d2h & BTRACE_IPC_D2H_FLAGS_ENABLED ?
			"" : " (tracing disabled)");
}

/**
 * Handle 'btrace' command.
 *
 * Provides binary trace system control.
 *
 * btrace status
 *	Show current trace status including enabled/disabled state, buffer size,
 *	category mask, mode, and sequence number.
 *
 * btrace cat <category_mask>
 *	Set trace category mask to filter which events are captured.
 *
 * btrace mode <mode> <limit_in_kB>
 *	Set trace mode and buffer size limit in kilobytes.
 *
 * btrace enable [cat:<category_mask>]
 *	Enable tracing. Optionally set category mask with 'cat' option.
 *
 * btrace disable
 *	Disable tracing and stop event capture.
 *
 * btrace flush
 *	Flush trace buffer to ensure all events are written to output.
 *
 * btrace mark <marker>
 *	Start a marked section in trace output for easier analysis.
 *
 * btrace unmark
 *	End the current marked section in trace output.
 *
 * btrace mark_instant <marker>
 *	Insert an instant marker at current point in trace.
 *
 * btrace measure
 *	Insert tracing overhead measurement events for performance analysis.
 *
 * btrace sync_write {enable|disable}
 *	Enable or disable synchronous writes to ensure events are written
 *	to disk immediately in case of crash.
 *
 * @param context	Pointer to context as specified when registering with @ref
 *			bcm_cmd_add_handler.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 * @return		BCME_OK on success.
 */
static int BTRACE_NOINSTR_FUNC
btrace_cmd(void *context, uint argc, char **argv, struct bcmstrbuf *buf)
{
	osl_t *osh = (osl_t*)context;
	btrace_info_t *trace = btrace_get_inst(osh);

	if (!bcm_cmd_is_cry_for_help(argc, argv, FALSE, TRUE)) {
		if (bcm_cmd_is_arg(argc, argv, 1, "status")) {
			bcm_bprintf(buf,
				"%s, receiver %s, buffer=%u, "
				"categories=0x%08x, mode=%u, seq=%u\n",
				trace->ipc.flags_d2h & BTRACE_IPC_D2H_FLAGS_ENABLED ?
				"enabled" : "disabled",
				trace->ipc.flags_h2d & BTRACE_IPC_H2D_FLAGS_ENABLED ?
				"enabled" : "disabled",
				trace->ipc.buf != 0 ? BTRACE_BUFSIZE_BYTES : 0,
				trace->categories, trace->mode, trace->ipc.file_seq);
			bcm_bprintf(buf,
				"trace_size=%u/%u (%u%%), %u events, %u overflows, %u lost\n",
				trace->trace_size, trace->trace_limit,
				(trace->trace_size * 100) / trace->trace_limit,
				trace->event_count, trace->overflow_count,
				trace->total_lost_count);
#if !defined(DONGLEBUILD)
			bcm_bprintf(buf, "base=%08x\n", trace->base_address);
#endif /* !DONGLEBUILD */
		} else if (bcm_cmd_is_arg(argc, argv, 1, "cat")) {
			if (bcm_cmd_is_cry_for_help(argc-1, argv+1, TRUE, TRUE)) {
				bcm_bprintf(buf, "usage: %s %s <category_mask>\n",
					argv[0], argv[1]);
			} else {
				uint32 categories = bcm_strtoul(argv[2], NULL, 16);
				btrace_set_categories(osh, categories);
			}
		} else if (bcm_cmd_is_arg(argc, argv, 1, "mode")) {
			if (bcm_cmd_is_cry_for_help(argc-1, argv+1, TRUE, TRUE)) {
				bcm_bprintf(buf, "usage: %s %s <mode> <limit_kB>\n",
					argv[0], argv[1]);
				bcm_bprintf(buf, "\tmode: {0:continuous|1:limit|2:rotating}\n");
			} else {
				uint mode = bcm_strtoul(argv[2], NULL, 10);
				uint limit = bcm_strtoul(argv[3], NULL, 10);
				btrace_set_mode(osh, mode, limit);
			}
		} else if (bcm_cmd_is_arg(argc, argv, 1, "enable")) {
			uint32 categories = 0;
			if (bcm_cmd_has_option(argc-2, argv+2, "cat", &categories)) {
				btrace_set_categories(osh, categories);
			}
			if (btrace_enable(osh, TRUE) == TRUE) {
				bcm_bprintf(buf, "enabled, categories=0x%08x\n", trace->categories);
				if ((trace->ipc.flags_h2d & BTRACE_IPC_H2D_FLAGS_ENABLED) == 0) {
					bcm_bprintf(buf, "warning: receiver is disabled, "
						"enable with 'dhd btrace_enable 1'\n");
				}
				if (trace->categories == 0) {
					bcm_bprintf(buf, "warning: no trace categories enabled\n");
				}
			} else {
				bcm_bprintf(buf, "could not enable\n");
			}
		} else if (bcm_cmd_is_arg(argc, argv, 1, "disable")) {
			btrace_enable(osh, FALSE);
			bcm_bprintf(buf, "disabled\n");
		} else if (bcm_cmd_is_arg(argc, argv, 1, "flush")) {
			if (!btrace_flush_internal(trace, BTRACE_FLUSH_TIMEOUT_MS)) {
				bcm_bprintf(buf, "flush timeout\n");
			}
		} else if (bcm_cmd_is_arg(argc, argv, 1, "mark")) {
			if (bcm_cmd_is_cry_for_help(argc-1, argv+1, TRUE, TRUE)) {
				bcm_bprintf(buf, "usage: %s %s <marker>\n", argv[0], argv[1]);
			} else {
				bcm_bprintf(buf, "started marker [%s]\n", argv[2]);
				btrace_marker_start(osh, argv[2]);
			}
		} else if (bcm_cmd_is_arg(argc, argv, 1, "unmark")) {
			bcm_bprintf(buf, "ended marker\n");
			btrace_marker_end(osh);
		} else if (bcm_cmd_is_arg(argc, argv, 1, "mark_instant")) {
			if (bcm_cmd_is_cry_for_help(argc-1, argv+1, TRUE, TRUE)) {
				bcm_bprintf(buf, "usage: %s %s <marker>\n", argv[0], argv[1]);
			} else {
				bcm_bprintf(buf, "inserted marker [%s]\n", argv[2]);
				btrace_marker_instant(osh, argv[2]);
			}
		} else if (bcm_cmd_is_arg(argc, argv, 1, "measure")) {
			btrace_cmd_measure(trace, buf);
#if !defined(DONGLEBUILD)
		} else if (bcm_cmd_is_arg(argc, argv, 1, "sync_write")) {
			if (bcm_cmd_is_cry_for_help(argc-1, argv+1, TRUE, TRUE)) {
				bcm_bprintf(buf, "usage: %s %s {enable|disable}\n",
					argv[0], argv[1]);
			} else {
				trace->sync_write = !strncmp(argv[2], "enable", INT_MAX);
				bcm_bprintf(buf, trace->sync_write ? "enabled\n" : "disabled\n");
			}
#endif /* !DONGLEBUILD */
		} else {
			bcm_bprintf(buf, "unknown command\n");
		}
	} else {
		bcm_bprintf(buf,
			"usage: %s {status|enable|disable|flush|cat|"
			"mode|mark|unmark|mark_instant|measure|sync_write}\n", argv[0]);
	}

	return BCME_OK;
}

// #endregion

// #region Internal functions

/**
 * Get the current time.
 *
 * @return		Current time in nanoseconds.
 */
static time64_ns_t BTRACE_NOINSTR_FUNC
btrace_now(void)
{
	return OSL_SYSUPTIME_NS();
}

/**
 * Get the current thread context.
 *
 * @param osh		Pointer to OS handle.
 * @return		Pointer to current thread context, or NULL when in interrupt context.
 */
static void* BTRACE_NOINSTR_FUNC
btrace_get_thread(osl_t *osh)
{
	if (!in_isr(osh)) {
#if defined(DONGLEBUILD)
		return tx_thread_identify();
#else /* DONGLEBUILD */
		return current;
#endif /* DONGLEBUILD */
	}

	return NULL;
}

#if defined(DONGLEBUILD)

/**
 * Busy-wait for a specific time.
 *
 * @param delay		Delay time in microseconds.
 */
static void BTRACE_NOINSTR_FUNC
btrace_delay(time_us_t delay)
{
	time_us_t start = OSL_SYSUPTIME_US();
	while ((int)(OSL_SYSUPTIME_US() - start) < delay) { }
}

#endif /* DONGLECBUILD */

#if !defined(DONGLEBUILD)

/**
 * Get the module base address.
 *
 * @return		Module base address.
 */
static void* BTRACE_NOINSTR_FUNC
btrace_get_module_base(void)
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 4, 0)
	return THIS_MODULE->mem[MOD_TEXT].base;
#elif LINUX_VERSION_CODE >= KERNEL_VERSION(4, 5, 0)
	return THIS_MODULE->core_layout.base;
#else
	return THIS_MODULE->module_core;
#endif
}

/**
 * Open the trace output file and write out the local trace buffer.
 *
 * @param trace		Pointer to btrace module instance.
 * @param filename	Pointer to output filename.
 * @param truncate	Output file truncate request.
 * @return		BCME_OK on success.
 */
static int BTRACE_NOINSTR_FUNC
btrace_write_file(btrace_info_t *trace, const char *filename, bool truncate)
{
	uint rd_offset = trace->ipc.rd_offset;
	uint wr_offset = trace->ipc.wr_offset;
	uint available, part;
	int flags = O_WRONLY | O_CREAT;
	int ret = BCME_OK;
	struct file *file;
	loff_t offset;
	uint8 *buf = (uint8*)(uintptr)trace->ipc.buf;

	available = (rd_offset <= wr_offset) ?
		(wr_offset - rd_offset) : BTRACE_BUFSIZE_BYTES - (rd_offset - wr_offset);

	if (available == 0 && truncate == FALSE) {
		return BCME_OK;
	}

	if (truncate) {
		flags |= O_TRUNC;
	}
	if (trace->sync_write) {
		flags |= O_SYNC;
	}

	ASSERT(*filename);
	file = filp_open(filename, flags, BTRACE_FILE_MODE);
	if (IS_ERR(file)) {
		printf("btrace: file %s open error %ld\n", filename, PTR_ERR(file));
		return BCME_ERROR;
	}

	offset = default_llseek(file, 0, SEEK_END);
	if (offset < 0) {
		printf("btrace: file %s seek error %lld\n", filename, offset);
		ret = BCME_ERROR;
		goto exit;
	}

	if (offset < sizeof(btrace_header_t)) {
		btrace_header_t header;
		bcm_build_manifest_t build_manifest = bcm_build_manifest_get_minimal();
		uint build_manifest_size = build_manifest ? strlen(build_manifest) : 0;

		memcpy(header.magic, BTRACE_FILE_MAGIC, sizeof(header.magic));
		header.version             = BTRACE_HEADER_VERSION;
		header.unit                = trace->unit;
		header.base_address        = trace->base_address;
		header.build_manifest_size = build_manifest_size;

		if (kernel_write(file, &header, sizeof(header), &offset) != sizeof(header)) {
			printf("btrace: file %s header write error\n", filename);
			ret = BCME_ERROR;
			goto exit;
		}

		if (build_manifest_size != 0) {
			void *manifest_buf = (void*)(uintptr)build_manifest;
			if (kernel_write(file, manifest_buf, build_manifest_size, &offset)
				!= build_manifest_size)
			{
				printf("btrace: file %s build manifest write error\n", filename);
				ret = BCME_ERROR;
				goto exit;
			}
		}
	}

	if (available != 0) {
		part = MIN(BTRACE_BUFSIZE_BYTES - rd_offset, available);
		if (kernel_write(file, buf + rd_offset, part, &offset) != part) {
			printf("btrace: file %s write error\n", filename);
			ret = BCME_ERROR;
			goto exit;
		}

		if (part != available) {
			uint part_size = available - part;
			if (kernel_write(file, buf, part_size, &offset) != part_size) {
				printf("btrace: file %s write error\n", filename);
				ret = BCME_ERROR;
				goto exit;
			}
		}

		trace->ipc.rd_offset = (rd_offset + available) % BTRACE_BUFSIZE_BYTES;
	}

exit:
	filp_close(file, NULL);
	return ret;
}

/**
 * Linux work item function for writing trace buffer data to the trace output file.
 *
 * @param work		Pointer to work item.
 */
static void BTRACE_NOINSTR_FUNC
btrace_worker(struct work_struct *work)
{
	btrace_info_t *trace = container_of(work, btrace_info_t, work);
	bool truncate = FALSE, rearm;

	/* Read and process trace buffer */
	if (trace->ipc.rd_offset != trace->ipc.wr_offset) {
		/* Monitor changes in trace sequence number for implementing trace file
		 * truncation and rotation
		 */
		if (trace->trace_seq != trace->ipc.trace_seq) {
			uint file_seq = 0;
			trace->trace_seq = trace->ipc.trace_seq;
			if (trace->ipc.flags_d2h & BTRACE_IPC_D2H_FLAGS_ROTATING_TRACE) {
				file_seq = trace->ipc.file_seq;
			}
			snprintf(trace->filename, sizeof(trace->filename)-1,
				BTRACE_FILE_NAME, trace->unit, file_seq);
			truncate = TRUE;
		}

		/* Write trace data to file */
		if (btrace_write_file(trace, trace->filename, truncate) != BCME_OK) {
			trace->ipc.flags_d2h &= ~BTRACE_IPC_D2H_FLAGS_ENABLED;
		}
	}

	/* Capture rearm decision BEFORE signaling completion. After complete() returns,
	 * btrace_deinit() may free the trace structure. Reading trace->ipc.flags_d2h after
	 * complete() could access freed memory.
	 */
	rearm = trace->ipc.flags_d2h & BTRACE_IPC_D2H_FLAGS_ENABLED;

	complete(&trace->flush_done);

	if (rearm) {
		/* Rearm timer for next periodic flush */
		mod_timer(&trace->flush_timer,
			jiffies + msecs_to_jiffies(BTRACE_FLUSH_INTERVAL_MS));
	}
}

/**
 * Timer callback for periodic trace buffer flushing.
 *
 * Schedules worker to flush trace buffer to disk. Timer will be rearmed by worker after flush
 * completes.
 *
 * @param t		Pointer to timer list (kernel 4.15+), or callback data (older kernels).
 */
static void BTRACE_NOINSTR_FUNC
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 15, 0)
btrace_flush_timer_cb(struct timer_list *t)
{
	btrace_info_t *trace = from_timer(trace, t, flush_timer);
#else /* LINUX_VERSION_CODE >= KERNEL_VERSION(4, 15, 0) */
btrace_flush_timer_cb(unsigned long data)
{
	btrace_info_t *trace = (btrace_info_t*)data;
#endif /* LINUX_VERSION_CODE >= KERNEL_VERSION(4, 15, 0) */

	/* Schedule worker to flush trace buffer */
	schedule_work(&trace->work);
}

#endif /* !DONGLEBUILD */

/**
 * Enable or disable tracing, internal function.
 *
 * @note Enabling tracing while already enabled will truncate the current trace output file.
 * @note Assumes caller holds btrace lock, see @ref btrace_lock().
 *
 * @param trace		Pointer to btrace module instance.
 * @param enable	TRUE to enable tracing.
 * @return		TRUE on success, FALSE if trace buffer could not be allocated.
 */
static bool BTRACE_NOINSTR_FUNC
btrace_enable_internal(btrace_info_t *trace, bool enable)
{
	ASSERT(trace != NULL);
	ASSERT(trace->ipc.flags_d2h & BTRACE_IPC_D2H_FLAGS_INITIALIZED);

	trace->ipc.flags_d2h &= ~BTRACE_IPC_D2H_FLAGS_ENABLED;

#if !defined(DONGLEBUILD)
	BCM_TIMER_DELETE(&trace->flush_timer);
#endif /* !DONGLEBUILD */

	if (enable) {
		/* Enable tracing */
		trace->ipc.rd_offset = trace->ipc.wr_offset = 0;
		trace->ipc.file_seq = 0;
		trace->ipc.trace_seq++;
		trace->trace_size = 0;
		trace->event_count = 0;
		trace->overflow_start_ts = 0;
		trace->total_lost_count = 0;
		trace->overflow_count = 0;

		/* Do lazy trace buffer allocation if needed */
		if (trace->ipc.buf == 0) {
			trace->ipc.buf = (uint64)(uintptr)MALLOCZ(trace->osh, BTRACE_BUFSIZE_BYTES);
			if (trace->ipc.buf == 0) {
				return FALSE;
			}
		}

		trace->ipc.flags_d2h |= BTRACE_IPC_D2H_FLAGS_ENABLED;

#if !defined(DONGLEBUILD)
		/* Start periodic flush timer */
		mod_timer(&trace->flush_timer,
			jiffies + msecs_to_jiffies(BTRACE_FLUSH_INTERVAL_MS));
#endif /* !DONGLEBUILD */
	}

	btrace_flush_internal(trace, 0);

	return TRUE;
}

/**
 * Look up a thread identifier by thread pointer.
 *
 * A unique thread identifier should be associated with each thread that generates trace
 * events (@ref btrace_enable_for_thread()).
 *
 * @param trace		Pointer to btrace module instance.
 * @param thread	Pointer to thread, or NULL for ISR context.
 * @return		Thread identifier, or BTRACE_THREAD_UNKNOWN.
 */
static btrace_thread_id_t BTRACE_NOINSTR_FUNC
btrace_get_thread_id_internal(btrace_info_t *trace, void *thread)
{
	int i UNUSED_VAR;

	if (thread == NULL) {
		return BTRACE_THREAD_ISR;
	}

#if defined(DONGLEBUILD)
	return ((osl_ext_task_t*)thread)->btrace_thread_id;
#else /* DONGLEBUILD */
	for (i = 0; i < BTRACE_THREAD_LAST; i++) {
		if (trace->thread_ids[i] == ((struct task_struct*)thread)->pid) {
			return i;
		}
	}
#endif /* DONGLEBUILD */

	return BTRACE_THREAD_UNKNOWN;
}

#if defined(BCM_BTRACE_FUNC)

/**
 * Look up the trace module instance for the current thread.
 *
 * Lookup is done based on the current process ID (thread context) or processor number (interrupt
 * context).
 *
 * Since a lookup is involved, only use this function when no pointer to OS handle is available
 * in the caller context. Otherwise, use @ref btrace_get_inst().
 *
 * @note Tracing must have been enabled for the current thread, @ref btrace_enable_for_thread().
 * @note The trace module instance must have been set for the current interrupt,
 *	 @ref btrace_notify_in_isr().
 *
 * @return		Pointer to trace module instance, or NULL if not initialized yet.
 */
static btrace_info_t* BTRACE_NOINSTR_FUNC
btrace_lookup_inst(void)
{
#if defined(DONGLEBUILD)

	/* For FD builds there is only a single trace module instance */
	return btrace_get_inst(NULL);

#else /* DONGLEBUILD */

	if (in_irq()) {
		/* Look up trace module instance by processor number */
		uint processor = smp_processor_id();
		if (processor < BTRACE_MAX_PROCESSORS) {
			return g_btrace_proc_map[processor].trace;
		}
	} else {
		/* Look up trace module instance by process ID */
		pid_t pid = current->pid;
		for (int i = 0;  i < BTRACE_MAX_PROCESSES; i++) {
			if (g_btrace_pid_map[i].pid == pid) {
				return g_btrace_pid_map[i].trace;
			}
		}
	}

	return NULL;

#endif /* DONGLEBUILD */
}

#if !defined(DONGLEBUILD)

/**
 * Enable tracing for the current interrupt.
 *
 * This sets the trace module instance for the current interrupt, and should be called at the
 * start of the interrupt handler.
 *
 * @param osh		Pointer to OS handle.
 */
void BTRACE_NOINSTR_FUNC
btrace_notify_in_isr(osl_t *osh)
{
	ASSERT(in_irq());

	uint processor = smp_processor_id();
	if (processor < BTRACE_MAX_PROCESSORS) {
		g_btrace_proc_map[processor].trace = btrace_get_inst(osh);
	}
}

#endif /* !DONGLEBUILD */
#endif /* BCM_BTRACE_FUNC */

/**
 * Helper function for inserting trace data into the trace buffer.
 *
 * @note This function assumes enough free space is available in the trace buffer.
 * @note This function updates IPC write offset, making the inserted data available to
 *	 consumers.
 * @note Assumes caller holds btrace lock, see @ref btrace_lock().
 *
 * @param trace		Pointer to btrace module instance.
 * @param data		Pointer to trace data.
 * @param length	Trace data length in bytes.
 */
static void BTRACE_NOINSTR_FUNC
btrace_insert_event(btrace_info_t *trace, const uint32 *data, uint length)
{
	uint wr_offset = trace->ipc.wr_offset;
	uint8 *buf = (uint8*)(uintptr)trace->ipc.buf;
	uint part;

	ASSERT(length != 0);
	ASSERT(length < BTRACE_BUFSIZE_BYTES);
	ASSERT((length & 0x3) == 0);
	ASSERT(wr_offset < BTRACE_BUFSIZE_BYTES);

	/* Write into buffer */
	part = MIN(BTRACE_BUFSIZE_BYTES - wr_offset, length);
	memcpy(buf + wr_offset, data, part);
	wr_offset = (wr_offset + part) % BTRACE_BUFSIZE_BYTES;
	if (part != length) {
		memcpy(buf, (const uint8*)data + part, length - part);
		wr_offset = length - part;
	}

	/* Commit to buffer */
	trace->ipc.wr_offset = wr_offset;

	/* Check if trace rotation or disabling is needed */
	trace->trace_size += length;
	if (trace->mode == BTRACE_MODE_ROTATING) {
		if (trace->trace_size >= trace->trace_limit) {
			/* Rotate trace */
			trace->ipc.file_seq = (trace->ipc.file_seq + 1) % 2;
			trace->ipc.trace_seq++;
			trace->trace_size = 0;
		}
	} else if (trace->mode == BTRACE_MODE_LIMITED) {
		if (trace->trace_size >= trace->trace_limit) {
			/* Disable tracing */
			btrace_enable_internal(trace, FALSE);
		}
	}
}

// #endregion

// #region External functions

/**
 * Get trace module instance.
 *
 * @param osh		Pointer to OS handle, can be NULL when called from FD-specific code.
 * @return		Pointer to trace module instance, or NULL if not initialized yet.
 */
btrace_info_t* BTRACE_NOINSTR_FUNC
btrace_get_inst(osl_t *osh)
{
	globals_t *g = globals(osh);

	/* coverity[deadcode] */
	return g ? g->btrace : NULL;
}

/**
 * Initialize trace services module.
 *
 * @param osh		Pointer to OS handle.
 * @param unit		Radio index.
 * @return		TRUE on success.
 */
bool BTRACE_NOINSTR_FUNC
BCMINITFN(btrace_init)(osl_t *osh, uint unit)
{
	btrace_info_t *trace;
	uint32 categories UNUSED_VAR = 0;
	bcm_build_manifest_t manifest;

	ASSERT(btrace_get_inst(osh) == NULL);
	ASSERT(BTRACE_THREAD_LAST-1 <= 0xf);

	trace = (btrace_info_t*)MALLOCZ(osh, sizeof(btrace_info_t));
	if (trace != NULL) {
		trace->osh           = osh;
		trace->unit          = unit;
		trace->trace_seq     = -1;
		trace->mode          = BTRACE_MODE_DEFAULT;
		trace->trace_limit   = BTRACE_SIZE_LIMIT_DEFAULT;
		globals(osh)->btrace = trace;

		trace->ipc.ipc_version = BTRACE_IPC_VERSION;
		trace->ipc.flags_d2h   = BTRACE_IPC_D2H_FLAGS_INITIALIZED;
		trace->ipc.buf_size    = BTRACE_BUFSIZE_BYTES;

		manifest = bcm_build_manifest_get_full();
		if (manifest) {
			trace->ipc.build_manifest_full_ptr = (uint64)(uintptr)manifest;
			trace->ipc.build_manifest_full_size = strlen(manifest);
		}
		manifest = bcm_build_manifest_get_minimal();
		if (manifest) {
			trace->ipc.build_manifest_minimal_ptr = (uint64)(uintptr)manifest;
			trace->ipc.build_manifest_minimal_size = strlen(manifest);
		}

#if defined(DONGLEBUILD)
		/* Make trace IPC area visible to host */
		hnd_get_pcie_ipc()->btrace_daddr32 = (daddr32_t)&trace->ipc;
#else /* DONGLEBUILD */
		spin_lock_init(&trace->lock);
		INIT_WORK(&trace->work, (work_func_t)btrace_worker);
		init_completion(&trace->flush_done);
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4, 15, 0)
		timer_setup(&trace->flush_timer, btrace_flush_timer_cb, 0);
#else /* LINUX_VERSION_CODE >= KERNEL_VERSION(4, 15, 0) */
		init_timer(&trace->flush_timer);
		trace->flush_timer.function = btrace_flush_timer_cb;
		trace->flush_timer.data = (unsigned long)trace;
#endif /* LINUX_VERSION_CODE >= KERNEL_VERSION(4, 15, 0) */
		trace->ipc.flags_h2d = BTRACE_IPC_H2D_FLAGS_ENABLED;

		trace->base_address = (uint32)(uintptr)btrace_get_module_base();
#endif /* DONGLEBUILD */

		bcm_cmd_add_handler(osh, "btrace", btrace_cmd, osh);

#if defined(BCM_BTRACE_ENABLE)
		/* Define trace categories and start tracing as soon as the driver initializes */
		categories |= BTRACE_EVT_CAT_PCIE;
		btrace_set_categories(osh, categories);
		btrace_set_mode(osh, BTRACE_MODE_LIMITED, 1024);
		btrace_enable(osh, TRUE);
#endif /* BCM_BTRACE_ENABLE */
	}

	return trace != NULL;
}

/**
 * Deinitialize trace services module.
 *
 * @param osh		Pointer to OS handle.
 */
void BTRACE_NOINSTR_FUNC
BCMINITFN(btrace_deinit)(osl_t *osh)
{
	btrace_info_t *trace = btrace_get_inst(osh);

#if defined(DONGLEBUILD)
	hnd_get_pcie_ipc()->btrace_daddr32 = NULL;
#endif /* DONGLEBUILD */

	if (trace != NULL) {
#if !defined(DONGLEBUILD)
		/* Disable tracing to prevent btrace_worker from rearming the timer */
		trace->ipc.flags_d2h &= ~BTRACE_IPC_D2H_FLAGS_ENABLED;
		BCM_TIMER_DELETE_SYNC(&trace->flush_timer);
#endif /* !DONGLEBUILD */

		if (!btrace_flush_internal(trace, BTRACE_SHUTDOWN_TIMEOUT_MS)) {
			/* If flush times out, we proceed anyway. This may cause UAF in
			 * extreme cases where worker is still running, but avoids GPL symbol
			 * issues and complex cancellation logic. Smart flush logic in
			 * btrace_flush_internal() minimizes this risk. No risk if btrace was
			 * not enabled.
			 */
			printf("btrace: final flush timed out during shutdown\n");
		}

		if (trace->ipc.buf != 0) {
			MFREE(osh, (void*)(uintptr)trace->ipc.buf, BTRACE_BUFSIZE_BYTES);
		}
		memset(&trace->ipc, 0, sizeof(btrace_ipc_t));
		MFREE(osh, trace, sizeof(btrace_info_t));

		globals(osh)->btrace = NULL;
	}
}

/**
 * Get a default header for trace metadata files.
 *
 * @param osh		Pointer to OS handle.
 * @param module	Pointer to calling module identifier string.
 * @param buf		Pointer to target buffer.
 */
void BTRACE_NOINSTR_FUNC
btrace_tracedata_header(osl_t *osh, const char *module, struct bcmstrbuf *buf)
{
	btrace_info_t *trace = btrace_get_inst(osh);

	if (trace != NULL) {
#if !defined(DONGLEBUILD)
		bcm_bprintf(buf, "# unit=%u module=%s base=0x%08x\n",
			trace->unit, module, trace->base_address);
#else
		bcm_bprintf(buf, "# unit=%u module=%s\n", trace->unit, module);
#endif /* !DONGLEBUILD */
		bcm_bprintf(buf, "# build_manifest:\n");
		bcm_build_manifest_print_raw(buf, bcm_build_manifest_get_minimal(), "#   ");
		bcm_bprintf(buf, "\n");
	}
}

/**
 * Enable or disable tracing.
 *
 * @note Enabling tracing while already enabled will truncate the current trace output file.
 *
 * @param osh		Pointer to OS handle.
 * @param enable	TRUE to enable tracing.
 * @return		TRUE on success, FALSE if trace buffer could not be allocated.
 */
bool BTRACE_NOINSTR_FUNC
btrace_enable(osl_t *osh, bool enable)
{
	btrace_info_t *trace = btrace_get_inst(osh);
	btrace_lock_state_t saved;
	bool result;

	btrace_lock(trace, saved);

	result = btrace_enable_internal(trace, enable);

	btrace_unlock(trace, saved);

	return result;
}

/**
 * Set active trace categories.
 *
 * @param osh		Pointer to OS handle.
 * @param categories	Active trace categories bitmap.
 */
void BTRACE_NOINSTR_FUNC
btrace_set_categories(osl_t *osh, uint32 categories)
{
	btrace_info_t *trace = btrace_get_inst(osh);

	ASSERT(trace != NULL);
	ASSERT(trace->ipc.flags_d2h & BTRACE_IPC_D2H_FLAGS_INITIALIZED);

	trace->categories = categories;
}

/**
 * Set tracing mode.
 *
 * Supported tracing modes are:
 * - Continuous		The trace output file will grow as long as trace events
 *			are generated (default mode).
 * - Limited		Tracing will be disabled once the specified trace file size limit
 *			is reached.
 * - Rotating		Two trace output files will be used. Once the specified trace file
 *			size limit is reached for one file, trace data in the other file is
 *			discarded and tracing will continue in that file.
 *
 * @note Generated trace file size may exceed any specified trace file size limit due to
 *	 buffering effects.
 *
 * @param osh		Pointer to OS handle.
 * @param mode		Tracing mode.
 * @param limit		Trace limit in kilobytes.
 */
void BTRACE_NOINSTR_FUNC
btrace_set_mode(osl_t *osh, btrace_mode_t mode, uint limit)
{
	btrace_info_t *trace = btrace_get_inst(osh);
	btrace_lock_state_t saved;

	ASSERT(trace != NULL);

	btrace_lock(trace, saved);

	ASSERT(trace->ipc.flags_d2h & BTRACE_IPC_D2H_FLAGS_INITIALIZED);

	trace->mode = mode < BTRACE_MODE_LAST ? mode : BTRACE_MODE_CONTINUOUS;
	trace->trace_limit = limit ? limit * 1024U : BTRACE_SIZE_LIMIT_DEFAULT;

	if (trace->mode == BTRACE_MODE_ROTATING) {
		trace->ipc.flags_d2h |= BTRACE_IPC_D2H_FLAGS_ROTATING_TRACE;
	} else {
		trace->ipc.flags_d2h &= ~BTRACE_IPC_D2H_FLAGS_ROTATING_TRACE;
	}

	btrace_unlock(trace, saved);
}

/**
 * Enable tracing for the specified thread.
 *
 * This function must be called once for each thread that generates trace events.
 *
 * The unique thread identifier is used to map threads between the driver (@ref btrace_thread_id_t)
 * and the trace converter script (btracec.py, thread_map).
 *
 * This function also maps the specified thread to the corresponding trace module instance,
 * allowing us to lookup the trace module instance from contexts where the OS handle is not
 * known (e.g., for function tracing).
 *
 * @param osh		Pointer to OS handle.
 * @param thread	Pointer to thread.
 * @param thread_id	Unique thread identifier, @ref btrace_thread_id_t.
 */
void BTRACE_NOINSTR_FUNC
btrace_enable_for_thread(osl_t *osh, void *thread, btrace_thread_id_t thread_id)
{
	int i UNUSED_VAR;

	ASSERT(thread != NULL);
	ASSERT(thread_id < BTRACE_THREAD_LAST);
	ASSERT(!in_isr(NULL));

#if defined(DONGLEBUILD)
	/* Store the identifier directly in the ThreadX thread structure */
	((osl_ext_task_t*)thread)->btrace_thread_id = (unsigned char)thread_id;
#else /* DONGLEBUILD */
	/* Store the identifier in a module-level array */
	btrace_get_inst(osh)->thread_ids[thread_id] = ((struct task_struct*)thread)->pid;

#if defined(BCM_BTRACE_FUNC)
	/* Store the trace module instance for the specified thread */
	for (i = 0;  i < BTRACE_MAX_PROCESSES; i++) {
		if (g_btrace_pid_map[i].trace == NULL) {
			g_btrace_pid_map[i].pid   = ((struct task_struct*)thread)->pid;
			g_btrace_pid_map[i].trace = btrace_get_inst(osh);
			break;
		}
	}
	if (i == BTRACE_MAX_PROCESSES) {
		printf("btrace: maximum process count reached\n");
	}
#endif /* BCM_BTRACE_FUNC */
#endif /* DONGLEBUILD */
}

/**
 * Look up a thread identifier by thread pointer.
 *
 * A unique thread identifier should be associated with each thread that generates trace
 * events (@ref btrace_enable_for_thread()).
 *
 * @param osh		Pointer to OS handle.
 * @param thread	Pointer to thread, or NULL for ISR context.
 * @return		Thread identifier, or BTRACE_THREAD_UNKNOWN.
 */
btrace_thread_id_t BTRACE_NOINSTR_FUNC
btrace_get_thread_id(osl_t *osh, void *thread)
{
	return btrace_get_thread_id_internal(btrace_get_inst(osh), thread);
}

/**
 * Helper function for checking trace state and active trace categories.
 *
 * @param trace		Pointer to btrace module instance.
 * @param categories	Trace event categories bitmap.
 * @return		Pointer to btrace module instance, or NULL if tracing is disabled, the
 *			specified event categories bitmap does not match the active trace
 *			categories, or the trace event receiver is not ready.
 */
btrace_info_t* BTRACE_NOINSTR_FUNC
btrace_check_ex(btrace_info_t *trace, uint32 categories)
{
	return	(trace != NULL) &&
		(categories == BTRACE_EVT_CAT_ALL || (trace->categories & categories)) &&
		(trace->ipc.flags_d2h & BTRACE_IPC_D2H_FLAGS_ENABLED) &&
		(trace->ipc.flags_h2d & BTRACE_IPC_H2D_FLAGS_ENABLED) ? trace : NULL;
}

/**
 * Helper function for checking trace state and active trace categories.
 *
 * @param osh		Pointer to OS handle.
 * @param categories	Trace event categories bitmap.
 * @return		Pointer to btrace module instance, or NULL if tracing is disabled, the
 *			specified event categories bitmap does not match the active trace
 *			categories, or the trace event receiver is not ready.
 */
btrace_info_t* BTRACE_NOINSTR_FUNC
btrace_check(osl_t *osh, uint32 categories)
{
	return btrace_check_ex(btrace_get_inst(osh), categories);
}

/**
 * Insert a trace event into the trace buffer.
 *
 * This function is normally used in conjunction with @ref btrace_check() to filter if and which
 * events are inserted into the buffer. Also see the tracing macros in bcm_btrace.h.
 *
 * @param trace		Pointer to btrace module instance.
 * @param type		Event type (BTRACE_EVT_TYPE_*).
 * @param event		Pointer to event data.
 * @param length	Total event data length in bytes, must be multiple of 4.
 * @return		TRUE on success.
 */
bool BTRACE_NOINSTR_FUNC
btrace_write(btrace_info_t *trace, uint16 type, uint32 *event, uint length)
{
	btrace_lock_state_t saved;
	uint rd_offset, free_size = 0, level = 0;
	time64_ns_t now;
	time_ms_t wait_time UNUSED_VAR = 250;
	bool success = TRUE, waited = FALSE, available = FALSE;
	btrace_thread_id_t thread_id;

	ASSERT(event != NULL);
	ASSERT((length & 0x3) == 0);
	ASSERT(length >= BTRACE_EVT_HEADER_LENGTH);
	ASSERT(length - BTRACE_EVT_HEADER_LENGTH <= BTRACE_EVT_MAX_ARGS_LENGTH);

	if (trace == NULL || (trace->ipc.flags_d2h & BTRACE_IPC_D2H_FLAGS_ENABLED) == 0) {
		return FALSE;
	}

	ASSERT(trace->ipc.buf != 0);

	now = btrace_now();

	btrace_lock(trace, saved);

	do {
		/* Get FIFO free space */
		rd_offset = trace->ipc.rd_offset;
		free_size = (rd_offset <= trace->ipc.wr_offset) ?
			BTRACE_BUFSIZE_BYTES - (trace->ipc.wr_offset - rd_offset) :
			(rd_offset - trace->ipc.wr_offset);

		/* Always keep one free element for indicating FIFO full condition */
		ASSERT(free_size >= sizeof(uint32));
		free_size -= sizeof(uint32);

		available = (free_size >= length + BTRACE_RESERVED_SIZE);
		if (available) {
			break;
		}

#if !defined(DONGLEBUILD)
		/* In NIC driver we can't wait for the reader */
		break;
#else /* !DONGLEBUILD */
		/* In FD driver we wait and check FIFO space again */
		waited = TRUE;
		btrace_delay(1000);	/* 1ms */
#endif /* !DONGLEBUILD */
	/* coverity[unreachable] */
	} while (wait_time--);

#if !defined(DONGLEBUILD)
	/* Schedule buffer flush as soon as we hit 50% capacity */
	if (free_size <= BTRACE_BUFSIZE_BYTES / 2) {
		btrace_flush_internal(trace, 0);
	}
#endif /* DONGLEBUILD */

	/* Track overflow period */
	if ((waited || !available) && trace->overflow_start_ts == 0) {
		trace->overflow_start_ts = now;
		trace->overflow_lost_count = 0;
		trace->overflow_count++;
	}

	/* Abort if there is no room in the buffer, message is lost */
	if (!available) {
		trace->overflow_lost_count++;
		trace->total_lost_count++;
		success = FALSE;
		goto exit;
	}

	level = ((BTRACE_BUFSIZE_BYTES - free_size) * 10) / BTRACE_BUFSIZE_BYTES;

	/* Check if we have become unblocked */
	if (available && trace->overflow_start_ts != 0) {
		time64_ns_t overflow_start_ts = trace->overflow_start_ts;
		time64_ns_t overflow_end_ts   = btrace_now();
		uint32 blocked_event[] = {
			EVENT_HEADER(BTRACE_EVT_TYPE_OVERFLOW, 12, BTRACE_THREAD_UNKNOWN, level),
			(uint32)overflow_end_ts,   (uint32)(overflow_end_ts >> 32),
			(uint32)overflow_start_ts, (uint32)(overflow_start_ts >> 32),
			trace->overflow_lost_count };
		btrace_insert_event(trace, (void*)blocked_event, sizeof(blocked_event));
		trace->overflow_start_ts = 0;
	}

	/* Lookup thread identifier */
	thread_id = btrace_get_thread_id_internal(trace, btrace_get_thread(trace->osh));

	/* Fill in trace event header */
	event[0] = EVENT_HEADER(type, length - BTRACE_EVT_HEADER_LENGTH, thread_id, level);
	event[1] = (uint32)now;
	event[2] = (uint32)(now >> 32);

	btrace_insert_event(trace, (void*)event, length);
	trace->event_count++;
exit:
	btrace_unlock(trace, saved);
	return success;
}

/**
 * Internal helper function for inserting function exit events into the buffer.
 *
 * @note Do not use this function directly, use @ref btrace_func() instead.
 *
 * @param pinfo		Pointer to traced function context.
 */
void BTRACE_NOINSTR_FUNC
btrace_func_internal(btrace_func_info_t *pinfo)
{
	if (pinfo->btrace) {
		uint32 cyclecnt = btrace_get_cyclecount();
		uint32 _btrace_event[] = { 0, 0, 0, cyclecnt, cyclecnt - pinfo->enter_ts};
		btrace_write(pinfo->btrace, BTRACE_EVT_TYPE_FUNC_MAN_EXIT,
			_btrace_event, sizeof(_btrace_event));
	}
}

/**
 * Internal helper function to flush the trace buffer to the trace output file.
 *
 * @note Do not use this function directly, use @ref btrace_flush() instead.
 *
 * @param trace		Pointer to btrace module instance.
 * @param timeout	Optional flush wait timeout in milliseconds, or 0 to disable waiting.
 * @return		TRUE on success.
 */
bool BTRACE_NOINSTR_FUNC
btrace_flush_internal(btrace_info_t *trace, time_ms_t timeout)
{
#if defined(DONGLEBUILD)
	/* Wait until DHD has consumed all available trace data */
	while (timeout--) {
		if (trace->ipc.rd_offset == trace->ipc.wr_offset) {
			return TRUE;
		}
		btrace_delay(1000);	/* 1ms */
	}
	return FALSE;
#else /* DONGLEBUILD */
	if (trace->ipc.rd_offset != trace->ipc.wr_offset) {
		BCM_REINIT_COMPLETION(trace->flush_done);
		schedule_work(&trace->work);

		if (timeout != 0) {
			return wait_for_completion_timeout(&trace->flush_done,
				msecs_to_jiffies(timeout)) != 0;
		}
	}

	return TRUE;
#endif /* DONGLEBUILD */
}

#if defined(BCM_BTRACE_FUNC)

/**
 * GCC/Clang function instrumentation hook, called on entry to every non-excluded function.
 *
 * @param called	Pointer to the function being entered.
 * @param caller	Pointer to the calling function.
 */
void BTRACE_NOINSTR_FUNC
__cyg_profile_func_enter(void *called, void *caller)
{
	/* We don't have an OS handle so we need to look up the trace module instance */
	btrace_info_t *trace = btrace_lookup_inst();

	if (btrace_check_ex(trace, BTRACE_EVT_CAT_FUNCTIONS)) {
		uint32 event[] = { 0, 0, 0,
			btrace_get_id(called), btrace_get_id(caller),
			btrace_get_stackptr(), btrace_get_cyclecount() };
		btrace_write(trace, BTRACE_EVT_TYPE_FUNC_AUTO_ENTER, event, sizeof(event));
	}
}

/**
 * GCC/Clang function instrumentation hook, called on exit from every non-excluded function.
 *
 * @param called	Pointer to the function being exited.
 * @param caller	Pointer to the calling function.
 */
void BTRACE_NOINSTR_FUNC
__cyg_profile_func_exit(void *called, void *caller)
{
	/* We don't have an OS handle so we need to look up the trace module instance */
	btrace_info_t *trace = btrace_lookup_inst();

	if (btrace_check_ex(trace, BTRACE_EVT_CAT_FUNCTIONS)) {
		uint32 event[] = { 0, 0, 0, btrace_get_cyclecount() };
		btrace_write(trace, BTRACE_EVT_TYPE_FUNC_AUTO_EXIT, event, sizeof(event));
	}
}

#endif /* BCM_BTRACE_FUNC */

// #endregion
