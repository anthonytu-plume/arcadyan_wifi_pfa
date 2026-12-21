/** \file bcm_timers_sw.h
 *
 * Software timer and stopwatch services for passive time measurement and deadline polling.
 *
 * Provides lightweight, lock-free, zero-allocation software timers implemented as type-safe
 * inline functions. Uses monotonic system uptime counters (OSL_SYSUPTIME and OSL_SYSUPTIME_US)
 * and provides counter wraparound handling via unsigned modular arithmetic.
 *
 * Timer types and selection criteria:
 *
 * 1. 32-bit millisecond timer (bcm_swtimer_t, 8 bytes):
 *    - Time base: OSL_SYSUPTIME() (milliseconds)
 *    - Memory footprint: 8 bytes per instance
 *    - Maximum range: 2,147,483,647 ms (~24.85 days)
 *    - Selection criteria: High-density data structures (such as Station Control Blocks (SCBs),
 *      flow rings, or BSS contexts) where memory usage must be minimized and deadlines do not
 *      exceed 24.8 days.
 *    - Runtime overhead: Uses native 32-bit arithmetic. On embedded ARM platforms, OSL_SYSUPTIME()
 *      evaluates via a fast ~7-cycle shift-sum approximation with zero division instructions,
 *      incurring negligible overhead (~10-14 ns at 800 MHz) during polling.
 *
 * 2. 64-bit microsecond timer (bcm_swtimer64_us_t, 16 bytes):
 *    - Time base: OSL_SYSUPTIME_US() (64-bit microseconds)
 *    - Memory footprint: 16 bytes per instance
 *    - Maximum range: 9,223,372,036,854,775,807 us (~292,471 years)
 *    - Selection criteria: High-precision microsecond deadlines, execution stopwatches, packet
 *      or PHY performance profiling, and long-duration session benchmarking where 24.8-day
 *      wraparound immunity is required.
 *    - Runtime overhead: Direct 64-bit subtraction and comparison (2 CPU cycles on 32-bit ARM).
 *      Permanent immunity to microsecond wraparound hazards.
 *
 * Common usage patterns:
 *
 * 1. High-precision elapsed duration measurement (microsecond stopwatch):
 *
 *    bcm_swtimer64_us_t us_timer;
 *
 *    swtimer64_us_start(&us_timer, 0);
 *    (Perform operation)
 *    time64_us_t elapsed_us = swtimer64_us_get_elapsed(&us_timer);
 *
 * 2. One-shot millisecond deadline polling:
 *
 *    (Timer instance embedded in persistent module structure)
 *    bcm_swtimer_t timer;
 *
 *    swtimer_start(&timer, TIMEOUT_MS);
 *
 *    (In periodic callback or polling loop)
 *    if (swtimer_is_expired(&timer)) {
 *        (Handle timeout)
 *    }
 *
 * 3. Anti-drift periodic execution guard:
 *
 *    (Timer instance embedded in persistent module structure)
 *    bcm_swtimer_t rate_timer;
 *
 *    swtimer_start(&rate_timer, PERIOD_MS);
 *
 *    (In periodic callback or event handler)
 *    if (swtimer_is_expired(&rate_timer)) {
 *        (Execute periodic task)
 *        swtimer_rearm(&rate_timer, PERIOD_MS);
 *    }
 *
 * 4. Multi-month session uptime tracking:
 *
 *    bcm_swtimer64_us_t session_timer;
 *
 *    swtimer64_us_start(&session_timer, 0);
 *    (Inspect session uptime across weeks or months without 24.8-day rollover)
 *    time64_us_t uptime_us = swtimer64_us_get_elapsed(&session_timer);
 *    time64_ms_t uptime_ms = (time64_ms_t)swtimer_div1000(uptime_us);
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

#ifndef _bcm_timers_sw_h_
#define _bcm_timers_sw_h_

#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>

#define SWTIMER_INLINE			static inline __attribute__((always_inline))
#define SWTIMER32_MAX_TIMEOUT		0x7FFFFFFFu
#define SWTIMER64_MAX_TIMEOUT		0x7FFFFFFFFFFFFFFFull

/**
 * 32-bit software timer structure in milliseconds.
 */
typedef struct bcm_swtimer
{
	time_ms_t	start_time;	/* Start timestamp in milliseconds (4 bytes) */
	uint32		timeout:31;	/* Configured timeout in ms, 0 = stopwatch (31 bits) */
	uint32		running:1;	/* Active status flag: 0 = inactive, 1 = running (1 bit) */
} bcm_swtimer_t;

/**
 * 64-bit software timer structure in microseconds.
 */
typedef struct bcm_swtimer64_us
{
	time64_us_t	start_time;	/* Start timestamp in microseconds (8 bytes) */
	uint64		timeout:63;	/* Configured timeout in us, 0 = stopwatch (63 bits) */
	uint64		running:1;	/* Active status flag: 0 = inactive, 1 = running (1 bit) */
} bcm_swtimer64_us_t;

/* Compile-time verification of type sizes and unsigned integer contracts */
STATIC_ASSERT((time_ms_t)-1 > 0);
STATIC_ASSERT((time64_ms_t)-1 > 0);
STATIC_ASSERT((time64_us_t)-1 > 0);
STATIC_ASSERT(sizeof(bcm_swtimer_t) == 8);
STATIC_ASSERT(sizeof(bcm_swtimer64_us_t) == 16);

/**
 * Convert 64-bit microseconds to milliseconds using a 5-term binary shift-sum approximation.
 *
 * Implements fast division by 1000 using the 5-term shift expansion:
 * (val >> 10) + (val >> 16) + (val >> 17) + (val >> 21) + (val >> 24), which evaluates to
 * 16777 * val / 2^24 (~0.000999987 * val).
 *
 * @param val		64-bit unsigned microsecond value.
 * @return		Approximate quotient of val / 1000 in milliseconds.
 *
 * @note Accuracy is ~13 ppm (~0.0013% error, ~1.1 seconds over 24 hours). For sub-millisecond
 *	 values (val < 1024 us), each shift term evaluates to 0, returning 0 ms. Small values
 *	 experience integer floor truncation of up to 1-2 ms. For sub-millisecond precision or
 *	 exact microsecond timing, use bcm_swtimer64_us_t in native microseconds without division.
 */
SWTIMER_INLINE uint64
swtimer_div1000(uint64 val)
{
	return (val >> 10) + (val >> 16) + (val >> 17) + (val >> 21) + (val >> 24);
}

/**
 * Start or restart millisecond software timer.
 *
 * Sets start_time to current uptime and sets configured timeout. For periodic execution where
 * timing drift must be avoided, use @ref swtimer_rearm() instead.
 *
 * @param timer		Pointer to millisecond software timer instance.
 * @param timeout	Configured timeout in milliseconds, or 0 for continuous stopwatch mode.
 */
SWTIMER_INLINE void
swtimer_start(bcm_swtimer_t *timer, time_ms_t timeout)
{
	ASSERT(timer != NULL);
	ASSERT(timeout <= SWTIMER32_MAX_TIMEOUT);

	timer->start_time = (time_ms_t)OSL_SYSUPTIME();
	timer->timeout    = timeout;
	timer->running    = TRUE;
}

/**
 * Get elapsed time since millisecond software timer was started.
 *
 * Calculates elapsed duration using two's complement modular subtraction.
 *
 * @param timer		Pointer to millisecond software timer instance.
 * @return		Elapsed time in milliseconds, or 0 if inactive.
 */
SWTIMER_INLINE time_ms_t
swtimer_get_elapsed(const bcm_swtimer_t *timer)
{
	ASSERT(timer != NULL);

	return timer->running ? ((time_ms_t)OSL_SYSUPTIME() - timer->start_time) : 0;
}

/**
 * Stop active millisecond software timer and return elapsed time.
 *
 * Deactivates timer by setting running to FALSE while preserving start_time and timeout values
 * for diagnostic inspection. Calculates and returns elapsed duration in milliseconds.
 *
 * @param timer		Pointer to millisecond software timer instance.
 * @return		Elapsed time in milliseconds since start, or 0 if inactive.
 */
SWTIMER_INLINE time_ms_t
swtimer_stop(bcm_swtimer_t *timer)
{
	time_ms_t elapsed;

	ASSERT(timer != NULL);

	elapsed = swtimer_get_elapsed(timer);
	timer->running = FALSE;

	return elapsed;
}

/**
 * Reset millisecond software timer to default cleared state.
 *
 * Clears start_time, timeout, and running flag to 0/FALSE.
 *
 * @param timer		Pointer to millisecond software timer instance.
 */
SWTIMER_INLINE void
swtimer_reset(bcm_swtimer_t *timer)
{
	ASSERT(timer != NULL);

	timer->start_time = 0;
	timer->timeout    = 0;
	timer->running    = FALSE;
}

/**
 * Check if millisecond software timer is currently active.
 *
 * @param timer		Pointer to millisecond software timer instance.
 * @return		TRUE if running, FALSE otherwise.
 */
SWTIMER_INLINE bool
swtimer_is_active(const bcm_swtimer_t *timer)
{
	ASSERT(timer != NULL);

	return timer->running;
}

/**
 * Check if millisecond software timer with configured timeout has expired.
 *
 * Calculates elapsed time using two's complement modular subtraction.
 *
 * @param timer		Pointer to millisecond software timer instance.
 * @return		TRUE if active, timeout > 0, and elapsed time >= timeout; FALSE otherwise.
 */
SWTIMER_INLINE bool
swtimer_is_expired(const bcm_swtimer_t *timer)
{
	ASSERT(timer != NULL);

	if (timer->running && timer->timeout != 0) {
		return swtimer_get_elapsed(timer) >= timer->timeout;
	}
	return FALSE;
}

/**
 * Check if millisecond software timer is expired or inactive.
 *
 * Evaluates to TRUE if the timer is inactive (running == FALSE), or if active with a non-zero
 * timeout and the configured timeout duration has elapsed. An active stopwatch (running == TRUE
 * and timeout == 0) evaluates to FALSE.
 *
 * @param timer		Pointer to millisecond software timer instance.
 * @return		TRUE if inactive or expired, FALSE if active and deadline has not passed.
 */
SWTIMER_INLINE bool
swtimer_is_expired_or_inactive(const bcm_swtimer_t *timer)
{
	ASSERT(timer != NULL);

	if (timer->running) {
		return (timer->timeout != 0) && (swtimer_get_elapsed(timer) >= timer->timeout);
	}
	return TRUE;
}

/**
 * Get remaining time before configured millisecond timeout expires.
 *
 * Calculates remaining duration before timeout deadline.
 *
 * @param timer		Pointer to millisecond software timer instance.
 * @return		Remaining time in milliseconds, or 0 if expired, inactive, or unconfigured.
 */
SWTIMER_INLINE time_ms_t
swtimer_get_remaining(const bcm_swtimer_t *timer)
{
	time_ms_t elapsed;

	ASSERT(timer != NULL);

	if (timer->running && timer->timeout != 0) {
		elapsed = swtimer_get_elapsed(timer);
		return (elapsed < timer->timeout) ? (timer->timeout - elapsed) : 0;
	}
	return 0;
}

/**
 * Get configured timeout value of millisecond software timer.
 *
 * @param timer		Pointer to millisecond software timer instance.
 * @return		Configured timeout in milliseconds, or 0 if unconfigured.
 */
SWTIMER_INLINE time_ms_t
swtimer_get_timeout(const bcm_swtimer_t *timer)
{
	ASSERT(timer != NULL);

	return timer->timeout;
}

/**
 * Get start timestamp of millisecond software timer.
 *
 * @param timer		Pointer to millisecond software timer instance.
 * @return		Start timestamp in milliseconds.
 */
SWTIMER_INLINE time_ms_t
swtimer_get_start_time(const bcm_swtimer_t *timer)
{
	ASSERT(timer != NULL);

	return timer->start_time;
}

/**
 * Rearm periodic millisecond software timer without execution drift.
 *
 * If the timer is inactive (running == FALSE) or was operating as an untimed stopwatch
 * (timeout == 0), initializes start_time to current millisecond uptime and sets configured
 * timeout. If the timer is active (running == TRUE), advances start_time by previous timeout
 * duration and updates configured timeout.
 *
 * @note Advancing start_time by timeout preserves exact periodic phase without cumulative drift
 *       under minor scheduling jitter. If multiple intervals were missed due to execution delays,
 *       rearm advances start_time by one period and returns TRUE to indicate that the subsequent
 *       deadline has already passed. Callers wishing to drop missed intervals and snap to current
 *       uptime should call @ref swtimer_start() instead.
 *
 * @param timer		Pointer to millisecond software timer instance.
 * @param timeout	Configured timeout duration in milliseconds for subsequent interval.
 * @return		TRUE if timer is already expired at rearm time (due to execution overrun
 *			exceeding subsequent deadline), FALSE if subsequent deadline is in future.
 */
SWTIMER_INLINE bool
swtimer_rearm(bcm_swtimer_t *timer, time_ms_t timeout)
{
	ASSERT(timer != NULL);
	ASSERT(timeout <= SWTIMER32_MAX_TIMEOUT);

	if (timer->running && timer->timeout != 0) {
		timer->start_time += timer->timeout;
	} else {
		timer->start_time = (time_ms_t)OSL_SYSUPTIME();
	}

	timer->timeout = timeout;
	timer->running = TRUE;

	return swtimer_is_expired(timer);
}

/**
 * Start or restart 64-bit microsecond software timer.
 *
 * Sets start_time to current uptime in microseconds and sets configured timeout. For periodic
 * execution where timing drift must be avoided, use @ref swtimer64_us_rearm() instead.
 *
 * @param timer		Pointer to 64-bit microsecond software timer instance.
 * @param timeout	Configured timeout in microseconds, or 0 for continuous stopwatch mode.
 */
SWTIMER_INLINE void
swtimer64_us_start(bcm_swtimer64_us_t *timer, time64_us_t timeout)
{
	ASSERT(timer != NULL);
	ASSERT(timeout <= SWTIMER64_MAX_TIMEOUT);

	timer->start_time = (time64_us_t)OSL_SYSUPTIME_US();
	timer->timeout    = timeout;
	timer->running    = TRUE;
}

/**
 * Get elapsed time since 64-bit microsecond software timer was started.
 *
 * Calculates elapsed duration using two's complement modular subtraction.
 *
 * @param timer		Pointer to 64-bit microsecond software timer instance.
 * @return		Elapsed time in microseconds, or 0 if inactive.
 */
SWTIMER_INLINE time64_us_t
swtimer64_us_get_elapsed(const bcm_swtimer64_us_t *timer)
{
	ASSERT(timer != NULL);

	return timer->running ? ((time64_us_t)OSL_SYSUPTIME_US() - timer->start_time) : 0;
}

/**
 * Stop active 64-bit microsecond software timer and return elapsed time.
 *
 * Deactivates timer by setting running to FALSE while preserving start_time and timeout values
 * for diagnostic inspection. Calculates and returns elapsed duration in microseconds.
 *
 * @param timer		Pointer to 64-bit microsecond software timer instance.
 * @return		Elapsed time in microseconds since start, or 0 if inactive.
 */
SWTIMER_INLINE time64_us_t
swtimer64_us_stop(bcm_swtimer64_us_t *timer)
{
	time64_us_t elapsed;

	ASSERT(timer != NULL);

	elapsed = swtimer64_us_get_elapsed(timer);
	timer->running = FALSE;

	return elapsed;
}

/**
 * Reset 64-bit microsecond software timer to default cleared state.
 *
 * Clears start_time, timeout, and running flag to 0/FALSE.
 *
 * @param timer		Pointer to 64-bit microsecond software timer instance.
 */
SWTIMER_INLINE void
swtimer64_us_reset(bcm_swtimer64_us_t *timer)
{
	ASSERT(timer != NULL);

	timer->start_time = 0;
	timer->timeout    = 0;
	timer->running    = FALSE;
}

/**
 * Check if 64-bit microsecond software timer is currently active.
 *
 * @param timer		Pointer to 64-bit microsecond software timer instance.
 * @return		TRUE if running, FALSE otherwise.
 */
SWTIMER_INLINE bool
swtimer64_us_is_active(const bcm_swtimer64_us_t *timer)
{
	ASSERT(timer != NULL);

	return timer->running;
}

/**
 * Check if 64-bit microsecond software timer with configured timeout has expired.
 *
 * Calculates elapsed time using two's complement modular subtraction.
 *
 * @param timer		Pointer to 64-bit microsecond software timer instance.
 * @return		TRUE if active, timeout > 0, and elapsed time >= timeout; FALSE otherwise.
 */
SWTIMER_INLINE bool
swtimer64_us_is_expired(const bcm_swtimer64_us_t *timer)
{
	ASSERT(timer != NULL);

	if (timer->running && timer->timeout != 0) {
		return swtimer64_us_get_elapsed(timer) >= timer->timeout;
	}
	return FALSE;
}

/**
 * Check if 64-bit microsecond software timer is expired or inactive.
 *
 * Evaluates to TRUE if the timer is inactive (running == FALSE), or if active with a non-zero
 * timeout and the configured timeout duration has elapsed. An active stopwatch (running == TRUE
 * and timeout == 0) evaluates to FALSE.
 *
 * @param timer		Pointer to 64-bit microsecond software timer instance.
 * @return		TRUE if inactive or expired, FALSE if active and deadline has not passed.
 */
SWTIMER_INLINE bool
swtimer64_us_is_expired_or_inactive(const bcm_swtimer64_us_t *timer)
{
	ASSERT(timer != NULL);

	if (timer->running) {
		return (timer->timeout != 0) && (swtimer64_us_get_elapsed(timer) >= timer->timeout);
	}
	return TRUE;
}

/**
 * Get remaining time before configured 64-bit microsecond timeout expires.
 *
 * Calculates remaining duration before timeout deadline.
 *
 * @param timer		Pointer to 64-bit microsecond software timer instance.
 * @return		Remaining time in microseconds, or 0 if expired, inactive, or unconfigured.
 */
SWTIMER_INLINE time64_us_t
swtimer64_us_get_remaining(const bcm_swtimer64_us_t *timer)
{
	time64_us_t elapsed;

	ASSERT(timer != NULL);

	if (timer->running && timer->timeout != 0) {
		elapsed = swtimer64_us_get_elapsed(timer);
		return (elapsed < timer->timeout) ? (timer->timeout - elapsed) : 0;
	}
	return 0;
}

/**
 * Get configured timeout value of 64-bit microsecond software timer.
 *
 * @param timer		Pointer to 64-bit microsecond software timer instance.
 * @return		Configured timeout in microseconds, or 0 if unconfigured.
 */
SWTIMER_INLINE time64_us_t
swtimer64_us_get_timeout(const bcm_swtimer64_us_t *timer)
{
	ASSERT(timer != NULL);

	return timer->timeout;
}

/**
 * Get start timestamp of 64-bit microsecond software timer.
 *
 * @param timer		Pointer to 64-bit microsecond software timer instance.
 * @return		Start timestamp in microseconds.
 */
SWTIMER_INLINE time64_us_t
swtimer64_us_get_start_time(const bcm_swtimer64_us_t *timer)
{
	ASSERT(timer != NULL);

	return timer->start_time;
}

/**
 * Rearm periodic 64-bit microsecond software timer without execution drift.
 *
 * If the timer is inactive (running == FALSE) or was operating as an untimed stopwatch
 * (timeout == 0), initializes start_time to current microsecond uptime and sets configured
 * timeout. If the timer is active (running == TRUE), advances start_time by previous timeout
 * duration and updates configured timeout.
 *
 * @note Advancing start_time by timeout preserves exact periodic phase without cumulative drift
 *       under minor scheduling jitter. If multiple intervals were missed due to execution delays,
 *       rearm advances start_time by one period and returns TRUE to indicate that the subsequent
 *       deadline has already passed. Callers wishing to drop missed intervals and snap to current
 *       uptime should call @ref swtimer64_us_start() instead.
 *
 * @param timer		Pointer to 64-bit microsecond software timer instance.
 * @param timeout	Configured timeout duration in microseconds for subsequent interval.
 * @return		TRUE if timer is already expired at rearm time (due to execution overrun
 *			exceeding subsequent deadline), FALSE if subsequent deadline is in future.
 */
SWTIMER_INLINE bool
swtimer64_us_rearm(bcm_swtimer64_us_t *timer, time64_us_t timeout)
{
	ASSERT(timer != NULL);
	ASSERT(timeout <= SWTIMER64_MAX_TIMEOUT);

	if (timer->running && timer->timeout != 0) {
		timer->start_time += timer->timeout;
	} else {
		timer->start_time = (time64_us_t)OSL_SYSUPTIME_US();
	}

	timer->timeout = timeout;
	timer->running = TRUE;

	return swtimer64_us_is_expired(timer);
}

#endif /* _bcm_timers_sw_h_ */
