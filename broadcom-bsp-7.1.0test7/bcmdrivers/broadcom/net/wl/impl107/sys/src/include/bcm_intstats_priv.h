/** \file bcm_intstats_priv.h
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
 * $Id: bcm_intstats_priv.h 864122 2025-11-14 14:56:57Z $
 */

#ifndef	_bcm_intstats_priv_h_
#define	_bcm_intstats_priv_h_

#include <typedefs.h>
#include <bcm_intstats.h>

#if defined(BCM_INTSTATS)

#if defined(DONGLEBUILD) && defined(BCM_INTSTATS_PAGEFAULTS)
#include <swpaging.h>
#endif /* DONGLEBUILD && BCM_INTSTATS_PAGEFAULTS */

#if defined(DONGLEBUILD) && defined(BCM_INTSTATS_RAC)
#include <rte_arm.h>
#endif /* DONGLEBUILD && BCM_INTSTATS_RAC */

/* A statistics object that records active/duration/interval/delay data */
struct intstats_object
{
	intstats_instance_t	*instance;
	intstats_t		*next;		/* List of all statistics */
	intstats_t		*parent;	/* Parent statistics, or NULL */
	const char		*id;		/* Statistics identifier */
	void			*target;	/* Target function */
	intstats_type_t		type;		/* Statistics object type */
	uint8			reserved;	/* Internal use */
	uint32			count;		/* Invoke counter */

	intstats_interval_t	active;		/* Execute active time */
	intstats_interval_t	duration;	/* Execute duration */
	intstats_interval_t	interval;	/* Execute interval */
	intstats_interval_t	delay;		/* Scheduling delay */

#if defined(DONGLEBUILD) && defined(BCM_INTSTATS_PAGEFAULTS)
	intstats_interval_t	pagefaults[3];	/* Pagefaults TEXT/RODATA/ROSTRING */
#endif /* DONGLEBUILD && BCM_INTSTATS_PAGEFAULTS */

#if defined(DONGLEBUILD) && defined(BCM_INTSTATS_RAC)
	intstats_interval_t	rac[2];		/* RAC misses/hits */
#endif /* DONGLEBUILD && BCM_INTSTATS_RAC */

#if defined(BCM_INTSTATS_TIMESTAMPS)
	struct {
		time_us_t	start_last;	/* Last active start timestamp */
		time_us_t	pause_last;	/* Lsat active pause timestamp */
		time_us_t	resume_last;	/* Last active resume timestamp */
		time_us_t	end_last;	/* Last active end timestamp */
	} ts;
#endif /* BCM_INTSTATS_TIMESTAMPS */
};

/* Statistics module context */
struct intstats_instance
{
	osl_t		*osh;			/* Pointer to OS handle */
	intstats_t	*stats_list;		/* Statistics objects */
	bool		stats_enable;		/* Statistics collection enable flag */
	bool		stats_usr_only;		/* Only collect user-defined statistics */
	time_us_t	stats_interval;		/* Interval measurement duration, or 0 */
	time64_us_t	stats_interval_start;	/* Interval measurement start, or 0 */
	time64_us_t	stats_duration_current;	/* Current measurement duration */
#if !defined(DONGLEBUILD)
	spinlock_t	lock;			/* Module-level lock */
#endif /* !DONGLEBUILD */
};

/* Context change notifications */
#define intstats_notify_execute_start(stats)							\
	if ((stats) && (stats)->instance->stats_enable) {					\
		intstats_notify_execute_start_internal(stats); }
#define intstats_notify_execute_pause(stats)							\
	if ((stats) && (stats)->instance->stats_enable) {					\
		intstats_notify_execute_pause_internal(stats); }
#define intstats_notify_execute_resume(stats)							\
	if ((stats) && (stats)->instance->stats_enable) {					\
		intstats_notify_execute_resume_internal(stats); }
#define intstats_notify_execute_end(stats)							\
	if ((stats) && (stats)->instance->stats_enable) {					\
		intstats_notify_execute_end_internal(stats); }
#define intstats_notify_delay_start(stats)							\
	if ((stats) && (stats)->instance->stats_enable) {					\
		intstats_notify_delay_start_internal(stats); }
#define intstats_notify_delay_end(stats)							\
	if ((stats) && (stats)->instance->stats_enable) {					\
		intstats_notify_delay_end_internal(stats); }

void intstats_notify_execute_start_internal(intstats_t *stats);
void intstats_notify_execute_pause_internal(intstats_t *stats);
void intstats_notify_execute_resume_internal(intstats_t *stats);
void intstats_notify_execute_end_internal(intstats_t *stats);
void intstats_notify_delay_start_internal(intstats_t *stats);
void intstats_notify_delay_end_internal(intstats_t *stats);

/* OS synchronization */
#define intstats_notify_thread(instance, current_thread, next_thread)				\
	if ((instance)->stats_enable) {								\
		intstats_notify_thread_internal((instance), (current_thread), (next_thread)); }
#define intstats_notify_isr_enter(instance, current_thread)					\
	if ((instance)->stats_enable) {								\
		intstats_notify_isr_enter_internal((instance), (current_thread)); }
#define intstats_notify_isr_exit(instance, next_thread)						\
	if ((instance)->stats_enable) {								\
		intstats_notify_isr_exit_internal((instance), (next_thread)); }

void intstats_notify_thread_internal(intstats_instance_t *instance,
	osl_ext_task_t *current_thread, osl_ext_task_t *next_thread);
void intstats_notify_isr_enter_internal(intstats_instance_t *instance,
	osl_ext_task_t *current_thread);
void intstats_notify_isr_exit_internal(intstats_instance_t *instance,
	osl_ext_task_t *next_thread);

#else /* BCM_INTSTATS */

/* Context change notifications */
#define intstats_notify_execute_start(stats)
#define intstats_notify_execute_pause(stats)
#define intstats_notify_execute_resume(stats)
#define intstats_notify_execute_end(stats)
#define intstats_notify_delay_start(stats)
#define intstats_notify_delay_end(stats)

/* OS synchronization */
#define intstats_notify_thread(instance, current_thread, next_thread)
#define intstats_notify_isr_enter(instance, current_thread)
#define intstats_notify_isr_exit(instance, next_thread)

#endif /* BCM_INTSTATS */

#endif /* _bcm_intstats_priv_h_ */
