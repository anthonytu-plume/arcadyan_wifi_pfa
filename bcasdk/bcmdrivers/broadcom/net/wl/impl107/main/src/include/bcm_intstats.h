/** \file bcm_intstats.h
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
 * $Id: bcm_intstats.h 864122 2025-11-14 14:56:57Z $
 */

#ifndef	_bcm_intstats_h_
#define	_bcm_intstats_h_

#include <typedefs.h>
#include <osl_ext.h>

#define INTSTATS_OVERFLOW			0xFFFFFFFF

typedef struct intstats_instance intstats_instance_t;
typedef struct intstats_object   intstats_t;

/* A single statistics value that records min/avg/max/total counts */
typedef struct intstats_value
{
	uint8			avg_count;	/* Average value count */
	uint8			unused1;
	uint16			unused2;
	uint32			total;		/* Total value */
	uint32			min;		/* Minimum value */
	uint32			max;		/* Maximum value */
	uint32			avg;		/* Average value accumulator */
} intstats_val_t;

/* A statistics interval measurement */
typedef struct intstats_interval
{
	bool			active;		/* Interval measurement in progress */
	uint32			enter_value;	/* Interval start value */
	uint32			total_value;	/* Accumulated value */
	intstats_val_t		stats;		/* Interval statistics */
} intstats_interval_t;

/* Statistics value helper functions. These are also available for non-BCM_INTSTATS builds. */
void	intstats_value_reset(intstats_val_t *value);
void	intstats_value_update(intstats_val_t *value, uint32 new);
uint32	intstats_value_avg(intstats_val_t *value);
#define intstats_value_overflow(value)		((value)->total == INTSTATS_OVERFLOW)
#define intstats_value_tot(value)		((value)->total)
#define intstats_value_min(value)		((value)->min)
#define intstats_value_max(value)		((value)->max)

/* Interval helper functions. These are also available for non-BCM_INTSTATS builds. */
void		intstats_interval_reset(intstats_interval_t *interval);
void		intstats_interval_start(intstats_interval_t *interval, uint32 value);
uint32		intstats_interval_pause(intstats_interval_t *interval, uint32 value);
void		intstats_interval_resume(intstats_interval_t *interval, uint32 value);
uint32		intstats_interval_end(intstats_interval_t *interval, uint32 value);
intstats_val_t*	intstats_interval_get_stats(intstats_interval_t *interval);

/* Statistics module initialization */
bool			intstats_module_init(osl_t *osh);
void			intstats_module_deinit(intstats_instance_t *instance);
intstats_instance_t*	intstats_get_inst(osl_t *osh);
void			intstats_module_command_register(osl_t *osh);
time_us_t		intstats_get_time(void);

/* Statistics object types */
typedef enum intstats_type
{
	OBJ_TYPE_THREAD = 0,		/* Thread */
	OBJ_TYPE_ISR,			/* Main ISR */
	OBJ_TYPE_TMR_FN,		/* Timer function */
	OBJ_TYPE_WORKLET,		/* Worklet */
	OBJ_TYPE_PRI_ISR,		/* Primary ISR */
	OBJ_TYPE_PRI_HANDLER,		/* Primary handler function */
	OBJ_TYPE_SEC_ISR,		/* Secondary ISR */
	OBJ_TYPE_SEC_HANDLER,		/* Secondary handler function */
	OBJ_TYPE_CALLBACK,		/* Callback function */
	OBJ_TYPE_FUNCTION,		/* Regular function */
	OBJ_TYPE_USR,			/* User-defined measurement */
	OBJ_TYPE_LAST
} intstats_type_t;

#if defined(BCM_INTSTATS)

/* Statistics control */
void		intstats_reset(intstats_instance_t *instance);
void		intstats_enable(intstats_instance_t *instance, bool enable, bool usr_only,
	/* */		time_ms_t interval);
bool		intstats_get_enabled(intstats_instance_t *instance);

/* Statistics object management */
intstats_t*	intstats_create(osl_t *osh, intstats_type_t type,
	/* */		const char *id, void *target, intstats_t *parent);
void		intstats_destroy(intstats_t *stats);

/* Statistics object accessors */
const char*	intstats_get_id(intstats_t *stats);
void*		intstats_get_target(intstats_t *stats);

/**
 * User-defined measurements can be implemented by following these steps:
 *
 * 1. Add a intstats_t* member to an applicable module-level data structure.
 *
 *	struct module_info {
 *		// ... existing members
 *
 *		intstats_t *stats;
 *	};
 *
 * 2. Create a statistics object using @see intstats_create_usr and assign to member created in 1.
 *
 *	BCMATTACHFN(module_attach)(...) {
 *
 *		// ... existing init code
 *
 *		module->stats = intstats_create_usr(osh, "name", NULL);
 *	}
 *
 * 3. Mark section to gather statistics using either of the following methods:
 *
 * 3.1 Using start and end macros:
 *
 *	STATS_USR_START(module->stats)
 *	// ... existing code
 *	STATS_USR_END(module->stats)
 *
 *
 * 3.2 Using a scope:
 *
 *	STATS_USR_SECTION(module->stats)
 *	{
 *		// ... existing code
 *	}
 *
 *
 * Measurement results will be added to the output of intr_stats_dump() as 'USR' entries.
 */

#define intstats_create_usr(osh, id, parent)							\
	(intstats_create(osh), OBJ_TYPE_USR, (id), NULL, (parent))
#define intstats_destroy_usr(stats)								\
	do { intstats_destroy(stats); } while (0)
#define STATS_USR_SECTION(stats)								\
	for (intstats_t *save __attribute__ ((__cleanup__(intstats_notify_end_user_ex))) =	\
		intstats_notify_start_user_ex(stats), *check = stats; check; check = NULL)
#define STATS_USR_START(stats)									\
	if ((stats) && (stats)->instance->stats_enable) {					\
		intstats_notify_usr_start_internal(stats); }
#define STATS_USR_END(stats)									\
	if ((stats) && (stats)->instance->stats_enable) {					\
		intstats_notify_usr_end_internal(stats); }

/* Context change notifications */
void		intstats_notify_usr_start_internal(intstats_t *stats);
void		intstats_notify_usr_end_internal(intstats_t *stats);
intstats_t*	intstats_notify_start_user_ex(intstats_t *stats);
void		intstats_notify_end_user_ex(intstats_t **pstats);

#else /* BCM_INTSTATS */

/* Statistics control */
#define intstats_reset(instance)
#define intstats_enable(instance, enable, usr_only, interval)
#define intstats_get_enabled(instance)				(FALSE)

/* Statistics object management */
#define intstats_create(osh, type, id, target, parent)		(NULL)
#define intstats_destroy(stats)

/* Statistics object accessors */
#define intstats_get_id(stats)					""
#define intstats_get_target(stats)				(NULL)

/* USer defined measurements */
#define intstats_create_usr(osh, id, parent)
#define intstats_destroy_usr(stats)
#define STATS_USR_SECTION(stats)
#define STATS_USR_START(stats)
#define STATS_USR_END(stats)

#endif /* BCM_INTSTATS */

#endif	/* _bcm_intstats_h_ */
