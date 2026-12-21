/** \file bcm_intr_mgmt_priv.h
 *
 * Interrupt management module.
 *
 * See https://confluence.broadcom.net/display/BCAWLAN/Interrupt+services
 * See https://confluence.broadcom.net/display/WLAN/WLAN+DataPathDispatcher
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
 * $Id: bcm_intr_mgmt_priv.h 878235 2026-08-30 14:13:24Z $
 */

#ifndef _bcm_intr_mgmt_priv_h_
#define _bcm_intr_mgmt_priv_h_

#include <bcm_intr_mgmt.h>
#include <bcm_intr_common_priv.h>

// #region Tracing

#define INTR_PREFIX	"\e[0;35m[INT]\e[0m"

#if defined(BCMDBG)

#define INTR_ERROR(args)									\
		do {										\
			printf(INTR_PREFIX CI_ERROR_PREFIX "%s: ", __FUNCTION__);		\
			printf args;								\
			printf(CI_ERROR_POSTFIX);						\
		 } while (0)
#define INTR_ERROR_IF(cond, args)								\
		do { if (cond) INTR_ERROR(args); } while (0)

#define INTR_ERROR_CORE(core, args)								\
		do {										\
			printf(INTR_PREFIX CI_ERROR_PREFIX "[%s] %s: ",				\
				intr_get_core_id(core), __FUNCTION__);				\
			printf args;								\
			printf(CI_ERROR_POSTFIX);						\
		 } while (0)
#define INTR_ERROR_CORE_IF(core, cond, args)							\
		do { if (cond) INTR_ERROR_CORE(core, args); } while (0)

#define INTR_ERROR_GROUP(core, group_index, args)						\
		do {										\
			printf(INTR_PREFIX CI_ERROR_PREFIX "[%s.%s] %s: ",			\
				intr_get_core_id(core),						\
				intr_get_group_id((core), (group_index)),			\
				__FUNCTION__);							\
			printf args;								\
			printf(CI_ERROR_POSTFIX);						\
		 } while (0)
#define INTR_ERROR_GROUP_IF(core, group_index, cond, args)					\
		do { if (cond) INTR_ERROR_GROUP(core, group_index, args); } while (0)

#else /* BCMDBG */

#define INTR_ERROR(args)
#define INTR_ERROR_IF(cond, args)
#define INTR_ERROR_CORE(core, args)
#define INTR_ERROR_CORE_IF(core, cond, args)
#define INTR_ERROR_GROUP(core, group_index, args)
#define INTR_ERROR_GROUP_IF(core, group_index, cond, args)

#endif /* BCMDBG */

#if defined(BCM_INTR_TRACING)

#define INTR_TRACE(args)									\
		do {										\
			printf(INTR_PREFIX "%s: ", __FUNCTION__);				\
			printf args;								\
		} while (0)
#define INTR_TRACE_IF(cond, args)								\
		do { if (cond) INTR_TRACE(args); } while (0)

#define INTR_TRACE_MODULE(instance, args)							\
		do {										\
			ASSERT((instance) != NULL);						\
			if ((instance)->flags & INTR_MODULE_FLAG_TRACE) {			\
				printf(INTR_PREFIX "%s: ", __FUNCTION__);			\
				printf args;							\
			}									\
		} while (0)
#define INTR_TRACE_MODULE_IF(instance, cond, args)						\
		do { if (cond) INTR_TRACE_MODULE((instance), args); } while (0)

#define INTR_TRACE_CORE(core, args)								\
		do {										\
			ASSERT((core) != NULL);							\
			if ((core)->flags & INTR_CORE_FLAG_TRACE) {				\
				printf(INTR_PREFIX "[%s] %s: ",					\
					intr_get_core_id(core), __FUNCTION__);			\
				printf args;							\
			}									\
		} while (0)
#define INTR_TRACE_CORE_IF(core, cond, args)							\
		do { if (cond) INTR_TRACE_CORE((core), args); } while (0)

#define INTR_TRACE_GROUP(core, group_index, args)						\
		do {										\
			intr_group_t *__group = intr_get_group((core), (group_index));		\
			ASSERT(__group != NULL);						\
			if (__group->flags & INTR_GROUP_FLAG_TRACE) {				\
				printf(INTR_PREFIX "[%s.%s] %s: ",				\
					intr_get_core_id(core),					\
					intr_get_group_id((core), (group_index)),		\
					__FUNCTION__);						\
				printf args;							\
			}									\
		} while (0)
#define INTR_TRACE_GROUP_IF(core, group_index, cond, args)					\
		do { if (cond) INTR_TRACE_GROUP((core), (group_index), args); } while (0)

#else /* BCM_INTR_TRACING */

#define INTR_TRACE_MODULE(instance, args)
#define INTR_TRACE_MODULE_IF(instance, cond, args)
#define INTR_TRACE_CORE(core, args)
#define INTR_TRACE_CORE_IF(core, cond, args)
#define INTR_TRACE_GROUP(core, group_index, args)
#define INTR_TRACE_GROUP_IF(core, group_index, cond, args)

#endif /* BCM_INTR_TRACING */

// #endregion

#define ASSERT_INTR_MODULE_LOCKED_EX(instance, core, group_index, data)				\
	ASSERT_LOCKED_EX(intr_module_is_locked(instance),					\
		intr_get_group_id((core), (group_index)), (data))
#define ASSERT_INTR_MODULE_LOCKED(instance)							\
	ASSERT_LOCKED(intr_module_is_locked(instance))

typedef struct intr_group intr_group_t;

/* Hardware abstraction layer for accessing interrupt mask and status registers. */
typedef struct intr_hal
{
	uint32 (*intmask_read)(void *hal_info, uint group_index);
	void   (*intmask_write)(void *hal_info, uint group_index, uint32 value);
	uint32 (*intstatus_read)(void *hal_info, uint group_index);
	void   (*intstatus_write)(void *hal_info, uint group_index, uint32 value);
} intr_hal_t;

/* NULL HAL instance */
extern intr_hal_t intr_hal_null;

/* Interrupt group context */
struct intr_group
{
	intr_core_t		*core;			/* Reference to associated core */
	uint			group_index;		/* Interrupt group index */
	uint32			intmask;		/* Cumulative mask of secondary handlers */
	intr_handler_t		*handlers;		/* Secondary handlers */
	intr_state_t		state;			/* Interrupt state */
	intr_group_flag_t	flags;			/* Flags, @ref intr_group_init */
	bool			initialized;		/* Initialized flag, @ref intr_group_init */
	const char		*id;			/* Group ID */
};

/* Secondary interrupt handler context */
struct intr_handler
{
	intr_handler_t		*next;			/* Next secondary handler */
	intr_group_t		*group;			/* Interrupt group */
	uint32			intmask;		/* Interrupt mask */
	intr_handler_flag_t	flags;			/* Flags */
	struct {
		handler_fn_t	fn;			/* Handler function */
		void		*cbdata;		/* Handler function context data */
	} handler;
	worklet_t		*worklet;		/* Handler worklet */
	struct {
		isr_fn_t	fn;			/* ISR function */
		void		*cbdata;		/* ISR context data */
		const char	*id;			/* ISR ID */
#if defined(BCM_INTSTATS)
		intstats_t	*stats;			/* ISR statistics */
#endif /* BCM_INTSTATS */
	} isr;
};

/* Primary interrupt handler context */
struct intr_handler_pri
{
	intr_core_t		*core;			/* Reference to associated core */
	intr_handler_pri_t	*next;			/* Next primary handler */
	uint32			intmask;		/* Interrupt mask */
	struct {
		pri_isr_fn_t	fn;			/* ISR function */
		void		*cbdata;		/* ISR context data */
		const char	*id;			/* ISR ID */
#if defined(BCM_INTSTATS)
		intstats_t	*stats;			/* ISR statistics */
#endif /* BCM_INTSTATS */
	} isr;
	worklet_t		*worklet;		/* Handler worklet */
};

/* Interrupt core context */
struct intr_core
{
	osl_t			*osh;			/* Pointer to OS handle */
	intr_instance_t		*instance;		/* Interrupt management module */
	intr_core_flag_t	flags;			/* Flags, @ref intr_core_init */
	intr_core_t		*next;			/* Next core */
	intr_handler_pri_t	primary_handler;	/* Primary interrupt handler for core */
	const char		*id;			/* Core ID */

	intr_hal_t		*hal;			/* Core HAL */
	void			*hal_info;		/* Core HAL context */
	uint			hal_info_size;

	uint			group_count;		/* Number of interrupt groups */
	intr_group_t		group[] __counted_by(group_count);	/* Interrupt groups array */
};

/* Interrupt module context */
struct intr_instance
{
	osl_t			*osh;			/* Pointer to OS handle */
	intr_module_flag_t	flags;			/* Flags, @ref intr_module_init */
	uint32			intmask;		/* Cumulative mask of primary handlers */
	intr_handler_pri_t	*handlers;		/* List of all primary handlers */
	intr_core_t		*cores;			/* List of all cores */
	bool			claimed;		/* Interrupt claimed flag */

#if !defined(DONGLEBUILD)
	spinlock_t		lock;			/* Module-level lock */
#endif /* !DONGLEBUILD */

#if defined(DONGLEBUILD)
	pri_unhandled_fn_t	unhandled_pri_fn;	/* Unhandled interrupt handler fn */
	void			*unhandled_pri_context;	/* Unhandled interrupt handler fn context */
#endif /* DONGLEBUILD */
};

/* Interrupt core initialization */
intr_core_t*	intr_core_init(intr_instance_t *instance, uint group_count, intr_hal_t *hal,
	/* */		uint hal_info_size, const char *id, intr_core_flag_t flags);
void		intr_core_deinit(intr_core_t *core);

/* Interrupt group initialization */
void intr_group_init(intr_core_t *core, uint group_index, const char *id, intr_group_flag_t flags);
void intr_group_deinit(intr_core_t *core, uint group_index);

/* Accessors */
const char*	intr_get_core_id(intr_core_t *core);
intr_group_t*	intr_get_group(intr_core_t *core, uint group_index);
const char*	intr_get_group_id(intr_core_t *core, uint group_index);
intr_state_t*	intr_get_state(intr_core_t *core, uint group_index);

/* Debugging helper functions */
intr_core_t*	intr_find_core(intr_instance_t *instance, const char *id);
intr_group_t*	intr_find_group(intr_instance_t *instance, const char *id);

#endif /* _bcm_intr_mgmt_priv_h_ */
