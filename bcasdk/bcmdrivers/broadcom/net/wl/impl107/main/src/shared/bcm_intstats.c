/** \file bcm_intstats.c
 *
 * Statistics support.
 *
 * See https://confluence.broadcom.net/display/BCAWLAN/Statistics+services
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
 * $Id: bcm_intstats.c 864122 2025-11-14 14:56:57Z $
 */

#include <typedefs.h>
#include <bcmutils.h>
#include <bcmlimits.h>
#include <bcm_math64.h>
#include <bcm_context.h>
#include <bcm_globals.h>
#include <bcm_cmd.h>
#include <bcm_intstats_priv.h>

#if defined(BCM_INTSTATS)

#if defined(DONGLEBUILD)
#if !defined(BCM_ENABLE_THREAD_CHANGE_NOTIFY)
#error "BCM_ENABLE_THREAD_CHANGE_NOTIFY not defined"
#endif /* !BCM_ENABLE_THREAD_CHANGE_NOTIFY */
#include <rte.h>
#endif /* DONGLEBUILD */

// #region Private definitions

#define INTSTATS_INTERVAL_MIN_MS	1000		/* Minimum statistics measurement time */
#define INTSTATS_INTERVAL_MAX_MS	3600000		/* Maximum statistics measurement time */

/* Locking */
#if !defined(DONGLEBUILD)
typedef unsigned long				intstats_lock_state_t;
#define intstats_lock(instance, state)		spin_lock_irqsave(&(instance)->lock, (state))
#define intstats_unlock(instance, state)	spin_unlock_irqrestore(&(instance)->lock, (state))
#else /* !DONGLEBUILD */
typedef int_lock_state_t			intstats_lock_state_t;
#define intstats_lock(instance, state)		int_lock((instance)->osh, (state))
#define intstats_unlock(instance, state)	int_unlock((instance)->osh, (state))
#endif /* !DONGLEBUILD */

static void intstats_reset_internal(intstats_instance_t *instance);
static void intstats_enable_internal(intstats_instance_t *instance, bool enable,
	bool usr_only, time_ms_t interval);

// #endregion

// #region Command handlers

static void
dump_stats_header(intstats_t *stats, uint page, struct bcmstrbuf *buf)
{
	bcm_bprintf(buf, "\n" "%-14s ", "TYPE");

	if (page == 0 || page == 1) {
		bcm_bprintf(buf,
			"%10s %10s %7s %10s %10s %10s %10s %10s %10s ",
			"RUNCOUNT",  "ACT_TOTAL", "PERCENT",
			"ACT_MIN",   "ACT_AVG",   "ACT_MAX",
			"DUR_MIN",   "DUR_AVG",   "DUR_MAX");
	}

	if (page == 0 || page == 2) {
		bcm_bprintf(buf,
			"%10s %10s %10s %10s %10s %10s ",
			"INT_MIN",   "INT_AVG",   "INT_MAX",
			"DELAY_MIN", "DELAY_AVG", "DELAY_MAX");
	}

#if defined(BCM_INTSTATS_TIMESTAMPS)
	if (page == 0 || page == 3) {
		bcm_bprintf(buf,
			"%10s %10s %10s %10s ",
			"TS_START", "TS_PAUSE", "TS_RESUME", "TS_END");
	}
#endif /* BCM_INTSTATS_TIMESTAMPS */

#if defined(DONGLEBUILD) && defined(BCM_INTSTATS_PAGEFAULTS)
	if (page == 0 || page == 4) {
		bcm_bprintf(buf,
			"%10s %10s %10s %10s %10s %10s %10s %10s %10s ",
			"TEXT_AVG",   "TEXT_MAX",   "TEXT_TOT",
			"RODATA_AVG", "RODATA_MAX", "RODATA_TOT",
			"ROSTR_AVG",  "ROSTR_MAX",  "ROSTR_TOT");
	}
#endif /* DONGLEBUILD && BCM_INTSTATS_PAGEFAULTS */

#if defined(DONGLEBUILD) && defined(BCM_INTSTATS_RAC)
	if (page == 0 || page == 5) {
		bcm_bprintf(buf,
			"%10s %10s %10s %10s %10s %10s ",
			"CMISS_AVG",  "CMISS_MAX",  "CMISS_TOT",
			"CHIT_AVG",   "CHIT_MAX",   "CHIT_TOT");
	}
#endif /* DONGLEBUILD && BCM_INTSTATS_RAC */

	bcm_bprintf(buf, "%s\n", "TARGET");
}

/**
 * @note Assumes non-interruptible context.
 */

static void
dump_stats_single(intstats_t *stats, uint page, uint level, time64_us_t duration,
	struct bcmstrbuf *buf)
{
	static const char *spaces  = "    ";
	static const char *types[] = { "    THREAD",      "    ISR",
				       "    TIMER_FN",    "    WORKLET",
				       "    PRI_ISR",     "    PRI_HANDLER",
				       "    SEC_ISR",     "    SEC_HANDLER",
				       "    CALLBACK_FN", "    FUNCTION",
				       "    USR" };
	uint percent = 0;
	char percent_str[10] = "N/A";

	/* Only calculate runtime percentage for small measurement intervals and only if
	 * the runtime counter hasn't overflowed.
	 */
	if (duration != 0 && duration <= BCM_UINT32_MAX) {
		if (!intstats_value_overflow(&stats->active.stats)) {
			uint64 total = (uint64)intstats_value_tot(&stats->active.stats) * 10000;
			percent = math_div_64(total >> 32, total, (uint32)duration);
			percent = MIN(percent, 10000);
			snprintf(percent_str, sizeof(percent_str), "%3u.%02u%%",
				percent / 100, percent % 100);
		}
	}

	level = 4 - MIN(level, 4);

	bcm_bprintf(buf, "%-14s ",
		stats->type < OBJ_TYPE_LAST ? types[stats->type] + level : "");

	if (page == 0 || page == 1) {
		bcm_bprintf(buf,
			"%10u %10u %7s %10u %10u %10u %10u %10u %10u ",
			stats->count,
			intstats_value_tot(&stats->active.stats),
			percent_str,
			intstats_value_min(&stats->active.stats),
			intstats_value_avg(&stats->active.stats),
			intstats_value_max(&stats->active.stats),
			intstats_value_min(&stats->duration.stats),
			intstats_value_avg(&stats->duration.stats),
			intstats_value_max(&stats->duration.stats));
	}

	if (page == 0 || page == 2) {
		bcm_bprintf(buf,
			"%10u %10u %10u %10u %10u %10u ",
			intstats_value_min(&stats->interval.stats),
			intstats_value_avg(&stats->interval.stats),
			intstats_value_max(&stats->interval.stats),
			intstats_value_min(&stats->delay.stats),
			intstats_value_avg(&stats->delay.stats),
			intstats_value_max(&stats->delay.stats));
	}

#if defined(BCM_INTSTATS_TIMESTAMPS)
	if (page == 0 || page == 3) {
		bcm_bprintf(buf,
			"%10u %10u %10u %10u ",
			stats->ts.start_last,
			stats->ts.pause_last,
			stats->ts.resume_last,
			stats->ts.end_last);
	}
#endif /* BCM_INTSTATS_TIMESTAMPS */

#if defined(DONGLEBUILD) && defined(BCM_INTSTATS_PAGEFAULTS)
	if (page == 0 || page == 4) {
		int i;
		for (i = 0; i < ARRAYSIZE(stats->pagefaults); i++) {
			bcm_bprintf(buf, "%10u %10u %10u ",
				intstats_value_avg(&stats->pagefaults[i].stats),
				intstats_value_max(&stats->pagefaults[i].stats),
				intstats_value_tot(&stats->pagefaults[i].stats));
		}
	}
#endif /* DONGLEBUILD && BCM_INTSTATS_PAGEFAULTS */

#if defined(DONGLEBUILD) && defined(BCM_INTSTATS_RAC)
	if (page == 0 || page == 5) {
		int i;
		for (i = 0; i < ARRAYSIZE(stats->rac); i++) {
			bcm_bprintf(buf, "%10u %10u %10u ",
				intstats_value_avg(&stats->rac[i].stats),
				intstats_value_max(&stats->rac[i].stats),
				intstats_value_tot(&stats->rac[i].stats));
		}
	}
#endif /* DONGLEBUILD && BCM_INTSTATS_RAC */

	bcm_bprintf(buf, "[%p] %s%s\n",
		stats->target,
		spaces + level,
		stats->id && *stats->id ? stats->id : "(unnamed)");
}

/**
 * @note Assumes non-interruptible context.
 */

static void
dump_stats_internal(intstats_instance_t *instance, intstats_t *stats, uint page, uint max_depth,
	uint level, bool dump_all, time64_us_t duration, struct bcmstrbuf *buf)
{
	intstats_t *cur;

	ASSERT(instance != NULL);

	if (dump_all || stats->count != 0) {
		if (max_depth == 0 || level < max_depth) {
			dump_stats_single(stats, page, level, duration, buf);
		}
		for (cur = instance->stats_list; cur; cur = cur->next) {
			if (cur->reserved == 1 && cur->parent == stats) {
				cur->reserved = 0;
				dump_stats_internal(instance, cur, page, max_depth, level + 1,
					dump_all, duration, buf);
			}
		}
	}
	stats->reserved = 0;
}

/**
 * Handle 'show' command.
 *
 * @note Assumes non-interruptible context.
 *
 * @param instance	Statistics module instance.
 * @param argc		Argument count.
 * @param argv		Pointer to argument strings.
 * @param buf		Target buffer.
 */

static void
stats_cmd_show(intstats_instance_t *instance, uint argc, char **argv, struct bcmstrbuf *buf)
{
	intstats_t *stats;
	time64_us_t duration;
	uint page = 0, depth = 0;
	bool dump_all, dump_usr, reset;

	ASSERT(instance != NULL);

	if (bcm_has_option_str("?", argc-2, argv+2, NULL)) {
		bcm_bprintf(buf, "['all'] ['usr'] ['reset'] ['page':page] ['depth':depth]\n");
		return;
	}

	duration = instance->stats_duration_current;

	dump_all = bcm_has_option("all",   argc-2, argv+2, NULL);
	dump_usr = bcm_has_option("usr",   argc-2, argv+2, NULL);
	reset    = bcm_has_option("reset", argc-2, argv+2, NULL);
	(void)     bcm_has_option("page",  argc-2, argv+2, &page);
	(void)     bcm_has_option("depth", argc-2, argv+2, &depth);

	if (page > 5) {
		bcm_bprintf(buf, "invalid page %u\n", page);
		return;
	}

	bcm_bprintf(buf, "state:     %s\n", instance->stats_enable ? "active" : "stopped");
	bcm_bprintf(buf, "timestamp: %u\n", intstats_get_time());
	if (instance->stats_interval != 0) {
		bcm_bprintf(buf, "interval:  %uus\n", instance->stats_interval);
	}
	bcm_bprintf(buf, "duration:  %luus\n", duration);

	for (stats = instance->stats_list; stats; stats = stats->next) {
		stats->reserved = 1;
	}

	dump_stats_header(stats, page, buf);

	if (dump_usr) {
		for (stats = instance->stats_list; stats; stats = stats->next) {
			if (dump_all || stats->count != 0) {
				if (stats->type == OBJ_TYPE_USR) {
					dump_stats_single(stats, page, 0, duration, buf);
				}
			}
		}
	} else {
		for (stats = instance->stats_list; stats; stats = stats->next) {
			if (stats->reserved == 1 && stats->parent == NULL) {
				dump_stats_internal(instance, stats, page, depth, 0, dump_all,
					duration, buf);
			}
		}
	}

	if (page != 0) {
		bcm_bprintf(buf, "[page %u]\n", page);
	} else {
		bcm_bprintf(buf, "Use the page:n option to only display subset\n");
	}

	if (reset) {
		intstats_reset_internal(instance);
	}
}

/**
 * Handle statistics command.
 *
 * intstats enable ['interval':[msec]] ['usr']
 *	Reset and enable statistics gathering.
 *	- Option 'interval' will automatically disable statistics gathering after the specified
 *	  time. The maximum time limit that can be specified is 1 hour.
 *	- Option 'usr' causes only user-defined statistics to be gathered.
 *
 * intstats disable
 *	Disable statistics gathering.
 *
 * intstats show ['all'] ['usr'] ['reset'] ['page':n] ['depth':n]
 *	Show current statistics for objects with non-zero runcount.
 *	- Option 'all' shows statistics for object with zero runcount also.
 *	- Option 'usr' shows user-defined statistics only.
 *	- Option 'reset' causes statistics to be reset after showing.
 *	- Option 'page' shows only a subset of columns.
 *	- Option 'depth' shows only event types up to the specified depth.
 *
 * intstats reset
 *	Reset statistics.
 *
 * @param context	Context as specified to @see bcm_cmd_add_handler.
 * @param argc		Argument count.
 * @param argv		Pointer to argument strings.
 * @param buf		Pointer to response buffer.
 * @return		BCME_OK to indicate success.
 */

static int
stats_cmd(void *context, uint argc, char **argv, struct bcmstrbuf *buf)
{
	intstats_instance_t *instance = (intstats_instance_t*)context;
	intstats_lock_state_t saved;

	ASSERT(instance != NULL);

	intstats_lock(instance, saved);

	if (argc > 1) {
		if (!strncmp(argv[1], "enable", INT_MAX)) {
			if (bcm_has_option_str("?", argc-2, argv+2, NULL)) {
				bcm_bprintf(buf, "['interval':[msec]] ['usr']\n");
			} else {
				uint interval = 0;
				bool usr_only;

				(void)     bcm_has_option("interval", argc-2, argv+2, &interval);
				usr_only = bcm_has_option("usr", argc-2, argv+2, NULL);
				intstats_enable_internal(instance, TRUE, usr_only, interval);
			}
		} else if (!strncmp(argv[1], "disable", INT_MAX)) {
			intstats_enable_internal(instance, FALSE, FALSE, 0);
		} else if (!strncmp(argv[1], "show", INT_MAX)) {
			stats_cmd_show(instance, argc, argv, buf);
		} else if (!strncmp(argv[1], "reset", INT_MAX)) {
			intstats_reset_internal(instance);
		} else {
			bcm_bprintf(buf, "unknown command\n");
		}
	} else {
		bcm_bprintf(buf, "usage: %s ['enable'|'disable'|'show'|'reset']\n", argv[0]);
	}

	intstats_unlock(instance, saved);

	return BCME_OK;
}

// #endregion

// #region Internal functions

/**
 * Get the current time in microseconds, as 64-bit quantity.
 *
 * @return		Current time as indicated by system timebase.
 */

static time64_us_t
intstats_get_time64(void)
{
	return OSL_SYSUPTIME_US();
}

/**
 * Check if the current measurement interval has elapsed.
 *
 * @note Assumes non-interruptible context.
 *
 * @param instance	Statistics module instance.
 */

static void
intstats_check_measurement_interval(intstats_instance_t *instance)
{
	time64_us_t time = intstats_get_time64();

	ASSERT(instance != NULL);

	/* Store start time if needed */
	if (instance->stats_interval_start == 0) {
		instance->stats_interval_start = time;
	}

	/* Calculate current measurement duration */
	instance->stats_duration_current = time - instance->stats_interval_start;

	/* Check if interval measuring is active */
	if (instance->stats_interval != 0) {
		if (instance->stats_duration_current > instance->stats_interval) {
			instance->stats_enable = FALSE;
			printf("statistics ready\n");
		}
	}
}

/**
 * Reset all statistics.
 *
 * @note Assumes non-interruptible context.
 *
 *
 * @param instance	Statistics module instance.
 */

static void
intstats_reset_internal(intstats_instance_t *instance)
{
	intstats_t *stats;

	ASSERT(instance != NULL);

	for (stats = instance->stats_list; stats; stats = stats->next) {
		stats->count = 0;
		intstats_interval_reset(&stats->active);
		intstats_interval_reset(&stats->duration);
		intstats_interval_reset(&stats->interval);
		intstats_interval_reset(&stats->delay);

#if defined(DONGLEBUILD) && defined(BCM_INTSTATS_PAGEFAULTS)
		intstats_interval_reset(&stats->pagefaults[0]);
		intstats_interval_reset(&stats->pagefaults[1]);
		intstats_interval_reset(&stats->pagefaults[2]);
#endif /* DONGLEBUILD && BCM_INTSTATS_PAGEFAULTS */

#if defined(DONGLEBUILD) && defined(BCM_INTSTATS_RAC)
		intstats_interval_reset(&stats->rac[0]);
		intstats_interval_reset(&stats->rac[1]);
#endif /* DONGLEBUILD && BCM_INTSTATS_RAC */

#if defined(BCM_INTSTATS_TIMESTAMPS)
		memset(&stats->ts, 0, sizeof(stats->ts));
#endif /* BCM_INTSTATS_TIMESTAMPS */
	}

	instance->stats_interval	 = 0;
	instance->stats_interval_start	 = 0;
	instance->stats_duration_current = 0;
}

/**
 * Enable or disable statistics gathering.
 *
 * @note Assumes non-interruptible context.
 *
 * @param instance	Statistics module instance.
 * @param enable	TRUE to enable. Enabling will also reset statistics.
 * @param usr_only	Only measure user-defined measurements.
 * @param interval	Interval measurement duration, or 0 for unlimited.
 */

static void
intstats_enable_internal(intstats_instance_t *instance, bool enable,
	bool usr_only, time_ms_t interval)
{
	ASSERT(instance != NULL);

	instance->stats_enable = enable;
	if (enable) {
		if (interval != 0) {
			interval = MIN(MAX(interval, INTSTATS_INTERVAL_MIN_MS),
				INTSTATS_INTERVAL_MAX_MS);
		}

		intstats_reset_internal(instance);
		instance->stats_usr_only         = usr_only;
		instance->stats_interval         = interval * 1000U;
		instance->stats_interval_start   = intstats_get_time64();
		instance->stats_duration_current = 0;
	}
}

#if defined(DONGLEBUILD) && defined(BCM_INTSTATS_PAGEFAULTS)

/**
 * Helper for getting page fault counters.
 *
 * @param type		Counter type.
 * @return		Counter value.
 */

static uint32
intstats_get_pagefaults(int type)
{
#if defined(SW_PAGING)
#if defined(SW_PAGING_DEBUG_BUILD)
	return sw_paging_get_page_fault_cnt(type);
#endif
#endif /* SW_PAGING */

	return 0;
}

#endif /* DONGLEBUILD && BCM_INTSTATS_PAGEFAULTS */

#if defined(DONGLEBUILD) && defined(BCM_INTSTATS_RAC)

/**
 * Helper for getting RAC counters.
 *
 * @param type		Counter type.
 * @return		Counter value.
 */

static uint32
intstats_get_rac_stats(int type)
{
#if defined(WLRAC) && defined(WLRAC_DEBUG)
	wlrac_stats_t stats = { 0 };
	ASSERT(type < WLRAC_STATCOUNTERSEL_ACCUM_MAX);

	wlrac_get_stats(&stats);
	return stats.evt_cntr[type];
#endif /* WLRAG && WLRAC_REBUG */

	return 0;
}

#endif /* DONGLEBUILD && BCM_INTSTATS_RAC */

// #endregion

#endif /* BCM_INTSTATS */

// #region External functions

#define INTSTATS_AVG_COUNT	32	/* Value averaging count, must be power of two */

/**
 * Get the current time in microseconds.
 *
 * @return		Current time as indicated by system timebase.
 */

time_us_t
intstats_get_time(void)
{
	return (time_us_t)OSL_SYSUPTIME_US();
}

/**
 * Update a statistics value.
 *
 * @param value		Pointer to statistics value object.
 * @param new		New value.
 */

void
intstats_value_update(intstats_val_t *value, uint32 new)
{
	uint32 prev_value;

	ASSERT(value != NULL);

	prev_value = value->total;
	value->total += new;
	if (value->total < prev_value) {
		value->total = INTSTATS_OVERFLOW;
	}
	if (new > value->max) {
		value->max = new;
	}
	if (prev_value == 0 || new < value->min) {
		value->min = new;
	}
	if (value->avg_count == INTSTATS_AVG_COUNT) {
		value->avg -= (value->avg / INTSTATS_AVG_COUNT);
	} else {
		value->avg_count++;
	}

	prev_value = value->avg;
	value->avg += new;
	if (value->avg < prev_value) {
		value->avg = value->avg_count = 0;
	}
}

/**
 * Reset statistics value.
 *
 * @param value		Pointer to statistics value object.
 */

void
intstats_value_reset(intstats_val_t *value)
{
	ASSERT(value != NULL);

	memset(value, 0, sizeof(intstats_val_t));
}

/**
 * Get statistics value average.
 *
 * @param value		Pointer to statistics value object.
 * @return		Average value.
 */

uint32
intstats_value_avg(intstats_val_t *value)
{
	ASSERT(value != NULL);

	return value->avg_count ? value->avg / value->avg_count : 0;
}

/**
 * Reset interval measurement and associated statistics.
 *
 * @note Assumes non-interruptible context.
 *
 * @param interval	Pointer to interval object.
 */

void
intstats_interval_reset(intstats_interval_t *interval)
{
	ASSERT(interval != NULL);

	memset(interval, 0, sizeof(intstats_interval_t));
}

/**
 * Start interval measurement.
 *
 * @note Assumes non-interruptible context.
 *
 * @param interval	Pointer to interval object.
 * @param value		Current value.
 */

void
intstats_interval_start(intstats_interval_t *interval, uint32 value)
{
	ASSERT(interval != NULL);

	interval->enter_value = value;
	interval->total_value = 0;
	interval->active      = TRUE;
}

/**
 * Pause interval measurement.
 *
 * @note Assumes non-interruptible context.
 *
 * @param interval	Pointer to interval object.
 * @param value		Current value.
 * @return		Interval total value.
 */

uint32
intstats_interval_pause(intstats_interval_t *interval, uint32 value)
{
	ASSERT(interval != NULL);

	if (interval->active == TRUE) {
		interval->total_value += value - interval->enter_value;
	}

	return interval->total_value;
}

/**
 * Resume interval measurement.
 *
 * @note Assumes non-interruptible context.
 *
 * @param interval	Pointer to interval object.
 * @param value		Current value.
 */

void
intstats_interval_resume(intstats_interval_t *interval, uint32 value)
{
	ASSERT(interval != NULL);

	if (interval->active == TRUE) {
		interval->enter_value = value;
	}
}

/**
 * End interval measurement.
 *
 * @note Assumes non-interruptible context.
 *
 * @param interval	Pointer to interval object.
 * @param value		Current value.
 * @return		Interval total value.
 */

uint32
intstats_interval_end(intstats_interval_t *interval, uint32 value)
{
	ASSERT(interval != NULL);

	if (interval->active == TRUE) {
		if (value >= interval->enter_value) {
			interval->total_value += (value - interval->enter_value);
			intstats_value_update(&interval->stats, interval->total_value);
		}
		interval->active = FALSE;
	}

	return interval->total_value;
}

/**
 * Get interval measurement statistics.
 *
 * @note Assumes non-interruptible context.
 *
 * @param interval	Pointer to interval object.
 * @return		Pointer to interval statistics object.
 */

intstats_val_t*
intstats_interval_get_stats(intstats_interval_t *interval)
{
	ASSERT(interval != NULL);

	return &interval->stats;
}

/**
 * Initialize statistics module.
 *
 * @param osh		Pointer to OS handle.
 * @return		TRUE on success.
 */

bool
BCMATTACHFN(intstats_module_init)(osl_t *osh)
{
#if defined(BCM_INTSTATS)
	intstats_instance_t *instance;

	ASSERT(osh != NULL);
	ASSERT(globals(osh)->stats_instance == NULL);	/* Only one instance allowed */

	instance = (intstats_instance_t*)MALLOCZ(osh, sizeof(intstats_instance_t));
	if (instance != NULL) {
		instance->osh = osh;

#if !defined(DONGLEBUILD)
		spin_lock_init(&instance->lock);
#endif /* !DONGLEBUILD */

		/* Store handle in per-driver storage */
		globals(osh)->stats_instance = instance;
	}

	ASSERT(instance != NULL);
	return instance != NULL;
#else
	return TRUE;
#endif /* BCM_INTSTATS */
}

/**
 * Deinitialize statistics module.
 *
 * @param instance	Statistics module instance.
 */

void
BCMATTACHFN(intstats_module_deinit)(intstats_instance_t *instance)
{
#if defined(BCM_INTSTATS)
	intstats_t *stats;

	if (instance != NULL) {
		/* Free all remaining statistics objects */
		stats = instance->stats_list;
		while (stats != NULL) {
			instance->stats_list = stats->next;
			MFREE(instance->osh, stats, sizeof(intstats_t));
			stats = instance->stats_list;
		}

		/* Clear instance handle in per-driver storage */
		globals(instance->osh)->stats_instance = NULL;

		MFREE(instance->osh, instance, sizeof(intstats_instance_t));
	}
#endif /* BCM_INTSTATS */
}

/**
 * Get statistics module instance.
 *
 * @param osh		Pointer to OS handle.
 * @return		Pointer to statistics module instance.
 */

intstats_instance_t*
intstats_get_inst(osl_t *osh)
{
#if defined(BCM_INTSTATS)
	/* Get handle from per-driver storage */
	return globals(osh)->stats_instance;
#else
	return NULL;
#endif /* BCM_INTSTATS */
}

/**
 * Register statistics module command handler.
 *
 * @param osh		Pointer to OS handle.
 */

void
BCMATTACHFN(intstats_module_command_register)(osl_t *osh)
{
#if defined(BCM_INTSTATS)
	bcm_cmd_add_handler(osh, "intstats", stats_cmd, intstats_get_inst(osh));
#endif /* BCM_INTSTATS */
}

#if defined(BCM_INTSTATS)

/**
 * Reset all statistics.
 *
 * @param instance	Statistics module instance.
 */

void
intstats_reset(intstats_instance_t *instance)
{
	intstats_lock_state_t saved;

	ASSERT(instance != NULL);

	intstats_lock(instance, saved);

	intstats_reset_internal(instance);

	intstats_unlock(instance, saved);
}

/**
 * Enable or disable statistics gathering.
 *
 * @param instance	Statistics module instance.
 * @param enable	TRUE to enable. Enabling will also reset statistics.
 * @param usr_only	Only measure user-defined measurements.
 * @param interval	Interval measurement duration, or 0 for unlimited.
 */

void
intstats_enable(intstats_instance_t *instance, bool enable, bool usr_only, time_ms_t interval)
{
	intstats_lock_state_t saved;

	ASSERT(instance != NULL);

	intstats_lock(instance, saved);

	intstats_enable_internal(instance, enable, usr_only, interval);

	intstats_unlock(instance, saved);
}

/**
 * Get statistics gathering status.
 *
 * @param instance	Statistics module instance.
 * @return		TRUE if active.
 */

bool
intstats_get_enabled(intstats_instance_t *instance)
{
	return instance != NULL && instance->stats_enable;
}

/**
 * Create a statistics object.
 *
 * @param osh		Pointer to OS handle.
 * @param type		Type of associated object.
 * @param id		Pointer to object identifier string, or NULL.
 * @param target	Associated object.
 * @param parent	Parent statistics object.
 * @returns		New statistics object.
 */

intstats_t*
intstats_create(osl_t *osh, intstats_type_t type, const char *id, void *target, intstats_t *parent)
{
	intstats_instance_t *instance;
	intstats_lock_state_t saved;
	intstats_t *stats = NULL;

	instance = intstats_get_inst(osh);

	ASSERT(instance != NULL);
	ASSERT_NOT_ISR(osh);

	stats = (intstats_t*)MALLOCZ(osh, sizeof(intstats_t));
	if (stats != NULL) {
		stats->instance = instance;
		stats->type     = type;
		stats->id       = id;
		stats->target   = target;
		stats->parent   = parent;

		intstats_lock(instance, saved);

		stats->next = instance->stats_list;
		instance->stats_list = stats;

		intstats_unlock(instance, saved);
	}

	return stats;
}

/**
 * Destroy a statistics object.
 *
 * @param value		Pointer to statistics object.
 */

void
intstats_destroy(intstats_t *stats)
{
	intstats_instance_t *instance;
	intstats_lock_state_t saved;
	intstats_t *cur;

	if (stats == NULL) {
		return;
	}

	ASSERT(stats->instance != NULL);
	ASSERT_NOT_ISR(stats->instance->osh);

	instance = stats->instance;

	intstats_lock(instance, saved);

	cur = instance->stats_list;
	if (stats != cur) {
		while (cur != NULL) {
			if (cur->next == stats) {
				cur->next = stats->next;
				MFREE(instance->osh, stats, sizeof(intstats_t));
				break;
			}
			cur = cur->next;
		}
	} else {
		instance->stats_list = stats->next;
		MFREE(instance->osh, stats, sizeof(intstats_t));
	}

	intstats_unlock(instance, saved);
}

/**
 * Return the id associated to the specified statistics object.
 *
 * @param stats		Statistics object.
 * @return		Id, or NULL if not available.
 */

const char*
intstats_get_id(intstats_t *stats)
{
	return stats != NULL && stats->id != NULL ? stats->id : "";
}

/**
 * Return the target associated to the specified statistics object.
 *
 * @param stats		Statistics object.
 * @return		Target, or NULL if not available.
 */

void*
intstats_get_target(intstats_t *stats)
{
	return stats != NULL ? stats->target : NULL;
}

/**
 * Handle a start execute interval notification.
 *
 * @param stats		Pointer to statistics object.
 */

void
intstats_notify_execute_start_internal(intstats_t *stats)
{
	intstats_lock_state_t saved;
	time_us_t time = intstats_get_time();

	ASSERT(stats != NULL);

	intstats_lock(stats->instance, saved);

	if (stats->instance->stats_usr_only == FALSE) {
		if (stats->count < INTSTATS_OVERFLOW) {
			stats->count++;
		}
		intstats_interval_end(&stats->interval, time);
		intstats_interval_start(&stats->active, time);
		intstats_interval_start(&stats->duration, time);
		intstats_interval_start(&stats->interval, time);

#if defined(DONGLEBUILD) && defined(BCM_INTSTATS_PAGEFAULTS)
		intstats_interval_start(&stats->pagefaults[0], intstats_get_pagefaults(0));
		intstats_interval_start(&stats->pagefaults[1], intstats_get_pagefaults(1));
		intstats_interval_start(&stats->pagefaults[2], intstats_get_pagefaults(2));
#endif /* DONGLEBUILD && BCM_INTSTATS_PAGEFAULTS */

#if defined(DONGLEBUILD) && defined(BCM_INTSTATS_RAC)
		intstats_interval_start(&stats->rac[0], intstats_get_rac_stats(2));
		intstats_interval_start(&stats->rac[1], intstats_get_rac_stats(3));
#endif /* DONGLEBUILD && BCM_INTSTATS_RAC */

#if defined(BCM_INTSTATS_TIMESTAMPS)
		stats->ts.start_last = time;
#endif /* BCM_INTSTATS_TIMESTAMPS */
	}

	intstats_unlock(stats->instance, saved);
}

/**
 * Handle a pause execute interval notification.
 *
 * @param stats		Pointer to statistics object.
 */

void
intstats_notify_execute_pause_internal(intstats_t *stats)
{
	intstats_lock_state_t saved;
	time_us_t time = intstats_get_time();

	ASSERT(stats != NULL);

	intstats_lock(stats->instance, saved);

	if (stats->instance->stats_usr_only == FALSE) {
		intstats_interval_pause(&stats->active, time);

#if defined(DONGLEBUILD) && defined(BCM_INTSTATS_PAGEFAULTS)
		intstats_interval_pause(&stats->pagefaults[0], intstats_get_pagefaults(0));
		intstats_interval_pause(&stats->pagefaults[1], intstats_get_pagefaults(1));
		intstats_interval_pause(&stats->pagefaults[2], intstats_get_pagefaults(2));
#endif /* DONGLEBUILD && BCM_INTSTATS_PAGEFAULTS */

#if defined(DONGLEBUILD) && defined(BCM_INTSTATS_RAC)
		intstats_interval_pause(&stats->rac[0], intstats_get_rac_stats(2));
		intstats_interval_pause(&stats->rac[1], intstats_get_rac_stats(3));
#endif /* DONGLEBUILD && BCM_INTSTATS_RAC */

#if defined(BCM_INTSTATS_TIMESTAMPS)
		stats->ts.pause_last = time;
#endif /* BCM_INTSTATS_TIMESTAMPS */
	}

	intstats_unlock(stats->instance, saved);
}

/**
 * Handle a resume execute interval notification.
 *
 * @param stats		Pointer to statistics object.
 */

void
intstats_notify_execute_resume_internal(intstats_t *stats)
{
	intstats_lock_state_t saved;
	time_us_t time = intstats_get_time();

	ASSERT(stats != NULL);

	intstats_lock(stats->instance, saved);

	if (stats->instance->stats_usr_only == FALSE) {
		intstats_interval_resume(&stats->active, time);

#if defined(DONGLEBUILD) && defined(BCM_INTSTATS_PAGEFAULTS)
		intstats_interval_resume(&stats->pagefaults[0], intstats_get_pagefaults(0));
		intstats_interval_resume(&stats->pagefaults[1], intstats_get_pagefaults(1));
		intstats_interval_resume(&stats->pagefaults[2], intstats_get_pagefaults(2));
#endif /* DONGLEBUILD && BCM_INTSTATS_PAGEFAULTS */

#if defined(DONGLEBUILD) && defined(BCM_INTSTATS_RAC)
		intstats_interval_resume(&stats->rac[0], intstats_get_rac_stats(2));
		intstats_interval_resume(&stats->rac[1], intstats_get_rac_stats(3));
#endif /* DONGLEBUILD && BCM_INTSTATS_RAC */

#if defined(BCM_INTSTATS_TIMESTAMPS)
		stats->ts.resume_last = time;
#endif /* BCM_INTSTATS_TIMESTAMPS */
	}

	intstats_unlock(stats->instance, saved);
}

/**
 * Handle an end execute interval notification.
 *
 * @param stats		Pointer to statistics object.
 */

void
intstats_notify_execute_end_internal(intstats_t *stats)
{
	intstats_lock_state_t saved;
	time_us_t time = intstats_get_time();

	ASSERT(stats != NULL);

	intstats_lock(stats->instance, saved);

	if (stats->instance->stats_usr_only == FALSE) {
		intstats_interval_end(&stats->active, time);
		intstats_interval_end(&stats->duration, time);

#if defined(DONGLEBUILD) && defined(BCM_INTSTATS_PAGEFAULTS)
		intstats_interval_end(&stats->pagefaults[0], intstats_get_pagefaults(0));
		intstats_interval_end(&stats->pagefaults[1], intstats_get_pagefaults(1));
		intstats_interval_end(&stats->pagefaults[2], intstats_get_pagefaults(2));
#endif /* DONGLEBUILD && BCM_INTSTATS_PAGEFAULTS */

#if defined(DONGLEBUILD) && defined(BCM_INTSTATS_RAC)
		intstats_interval_end(&stats->rac[0], intstats_get_rac_stats(2));
		intstats_interval_end(&stats->rac[1], intstats_get_rac_stats(3));
#endif /* DONGLEBUILD && BCM_INTSTATS_RAC */

#if defined(BCM_INTSTATS_TIMESTAMPS)
		stats->ts.end_last = time;
#endif /* BCM_INTSTATS_TIMESTAMPS */

		intstats_check_measurement_interval(stats->instance);
	}

	intstats_unlock(stats->instance, saved);
}

/**
 * Handle a start user interval notification.
 *
 * @param stats		Pointer to statistics object.
 */

void
intstats_notify_usr_start_internal(intstats_t *stats)
{
	intstats_lock_state_t saved;
	time_us_t time;

	ASSERT(stats != NULL);

	intstats_lock(stats->instance, saved);

	if (stats->count < INTSTATS_OVERFLOW) {
		stats->count++;
	}
	time = intstats_get_time();
	intstats_interval_end(&stats->interval, time);
	intstats_interval_start(&stats->duration, time);
	intstats_interval_start(&stats->interval, time);

	intstats_unlock(stats->instance, saved);
}

/**
 * Handle an end user interval notification.
 *
 * @param stats		Pointer to statistics object.
 */

void
intstats_notify_usr_end_internal(intstats_t *stats)
{
	intstats_lock_state_t saved;

	ASSERT(stats != NULL);

	intstats_lock(stats->instance, saved);

	intstats_interval_end(&stats->duration, intstats_get_time());
	intstats_check_measurement_interval(stats->instance);

	intstats_unlock(stats->instance, saved);
}

/**
 * Handle a start user interval notification, for use by STATS_USR_SECTION.
 *
 * @param stats		Pointer to statistics object.
 * @return		Pointer to statistics object.
 */

intstats_t*
intstats_notify_start_user_ex(intstats_t *stats)
{
	if (stats && stats->instance->stats_enable) {
		intstats_notify_usr_start_internal(stats);
	}
	return stats;
}

/**
 *  Handle an end user interval notification, for use by STATS_USR_SECTION.
 *
 * @param pstats	Pointer to previous statistics object as returned by
 *			@see intstats_notify_start_user_ex.
 */

void
intstats_notify_end_user_ex(intstats_t **pstats)
{
	intstats_t *stats = *pstats;
	if (stats && stats->instance->stats_enable) {
		intstats_notify_usr_end_internal(stats);
	}
}

/**
 * Handle a delay interval start notification.
 *
 * @param stats		Pointer to statistics object.
 */

void
intstats_notify_delay_start_internal(intstats_t *stats)
{
	intstats_lock_state_t saved;

	ASSERT(stats != NULL);

	intstats_lock(stats->instance, saved);

	intstats_interval_start(&stats->delay, intstats_get_time());

	intstats_unlock(stats->instance, saved);
}

/**
 * Handle a delay interval end notification.
 *
 * @param stats		Pointer to statistics object.
 */

void
intstats_notify_delay_end_internal(intstats_t *stats)
{
	intstats_lock_state_t saved;

	ASSERT(stats != NULL);

	intstats_lock(stats->instance, saved);

	intstats_interval_end(&stats->delay, intstats_get_time());

	intstats_unlock(stats->instance, saved);
}

#if defined(DONGLEBUILD)

/**
 * Handle a thread switch notification.
 *
 * @note Thread switch notifications and the corresponding interval corrections are not
 *       supported on NIC.
 *
 * @param instance		Statistics module instance.
 * @param current_thread	Pointer to thread being preemtped.
 * @param next_thread		Pointer to thread being activated.
 */

void
intstats_notify_thread_internal(intstats_instance_t *instance,
	osl_ext_task_t *current_thread, osl_ext_task_t *next_thread)
{
	intstats_lock_state_t saved;
	worklet_t *worklet;

	intstats_lock(instance, saved);

	if (current_thread != NULL) {
		intstats_notify_execute_end((intstats_t*)current_thread->stats);
		worklet = THREAD_WORKLET(current_thread);
		if (worklet != NULL) {
			intstats_notify_execute_pause(worklet_get_stats(worklet));
		}
	}
	ASSERT(next_thread != NULL);
	intstats_notify_execute_start((intstats_t*)next_thread->stats);
	worklet = THREAD_WORKLET(next_thread);
	if (worklet != NULL) {
		intstats_notify_execute_resume(worklet_get_stats(worklet));
	}

	intstats_unlock(instance, saved);
}

/**
 * Handle an ISR enter notification.
 *
 * @param instance		Statistics module instance.
 * @param current_thread	Pointer to thread being preemtped.
 */

void
intstats_notify_isr_enter_internal(intstats_instance_t *instance, osl_ext_task_t *current_thread)
{
	intstats_lock_state_t saved;
	worklet_t *worklet;

	intstats_lock(instance, saved);

	if (current_thread != NULL) {
		intstats_notify_execute_pause((intstats_t*)current_thread->stats);
		worklet = THREAD_WORKLET(current_thread);
		if (worklet != NULL) {
			intstats_notify_execute_pause(worklet_get_stats(worklet));
		}
	}

	intstats_unlock(instance, saved);
}

/**
 * Handle an ISR exit notification.
 *
 * @param instance		Statistics module instance.
 * @param next_thread		Pointer to thread being activated.
 */

void
intstats_notify_isr_exit_internal(intstats_instance_t *instance, osl_ext_task_t *next_thread)
{
	intstats_lock_state_t saved;
	worklet_t *worklet;

	intstats_lock(instance, saved);

	if (next_thread != NULL) {
		intstats_notify_execute_resume((intstats_t*)next_thread->stats);
		worklet = THREAD_WORKLET(next_thread);
		if (worklet != NULL) {
			intstats_notify_execute_resume(worklet_get_stats(worklet));
		}
	}

	intstats_unlock(instance, saved);
}

#endif /* DONGLEBUILD */

#endif /* BCM_INTSTATS */

// #endregion
