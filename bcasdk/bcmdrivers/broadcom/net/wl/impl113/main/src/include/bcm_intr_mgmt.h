/** \file bcm_intr_mgmt.h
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
 * $Id: bcm_intr_mgmt.h 877473 2026-08-17 11:03:11Z $
 */

#ifndef _bcm_intr_mgmt_h_
#define _bcm_intr_mgmt_h_

#include <typedefs.h>
#include <siutils.h>
#include <osl_decl.h>
#include <bcm_intstats.h>
#include <bcm_scheduler_s3.h>

#define ASSERT_STATE_VALID(state)	ASSERT((state) != NULL)

#define IS_SUBSET_OF(a, b)		(((a) & ~(b)) == 0)	/* A is a subset of B */
#define OVERLAPS(a, b)			(((a) & (b)) != 0)	/* A overlaps B */

/* Default interrupt group */
#define INTR_GROUP_DEFAULT		0

/* Indicate all interrupts */
#define INTR_INTMASK_ALL		0xffffffff

/* Indicate invalid interrupt state/mask */
#define INTR_INTSTATUS_INVALID		INTR_INTMASK_ALL
#define INTR_INTMASK_INVALID		INTR_INTMASK_ALL

/* Interrupt module configuration flags */
typedef enum
{
	INTR_MODULE_FLAG_NONE		= 0x00,
	INTR_MODULE_FLAG_TRACE		= 0x01		/* Enable debug trace output */
} intr_module_flag_t;

/* Interrupt core configuration flags */
typedef enum
{
	INTR_CORE_FLAG_NONE		= 0x00,
	INTR_CORE_FLAG_TRACE		= 0x01		/* Enable debug trace output */
} intr_core_flag_t;

/* Interrupt group configuration flags */
typedef enum
{
	INTR_GROUP_FLAG_NONE		= 0x00,
	INTR_GROUP_FLAG_TRACE		= 0x01,		/* Enable debug trace output */
	INTR_GROUP_FLAG_NORESET		= 0x02,		/* Don't reset registers on init/deinit */
	INTR_GROUP_FLAG_CLEAR_EARLY	= 0x04,		/* Clear interrupt in ISR i.s.o. at the
							 * start of worklet processing in order to
							 * reset lazy interrupt processing.
							 */
	INTR_GROUP_FLAG_SYNC		= 0x08,		/* Wait for interrupt clearing complete */
	INTR_GROUP_FLAG_IRQ		= 0x80		/* Enable IRQ during initialisation */
} intr_group_flag_t;

/* Interrupt handler configuration flags */
typedef enum
{
	INTR_HANDLER_FLAG_NONE		= 0x00,
	INTR_HANDLER_FLAG_RAW		= 0x01,		/* Disable interrupt state management */
	INTR_HANDLER_FLAG_UPDATE	= 0x02		/* Update intstatus in handler */
} intr_handler_flag_t;

typedef struct intr_instance	intr_instance_t;
typedef struct intr_core	intr_core_t;
typedef struct intr_handler_pri intr_handler_pri_t;
typedef struct intr_handler	intr_handler_t;

typedef bool   (*pri_isr_fn_t)(void *cbdata);			/* Primary ISR */
typedef bool   (*pri_handler_fn_t)(void *cbdata);		/* Primary handler function */
typedef void   (*pri_unhandled_fn_t)(uint32 interrupts, void *cbdata);

typedef bool   (*isr_fn_t)(uint32 intstatus, void *cbdata);	/* Secondary ISR */
typedef uint32 (*handler_fn_t)(uint32 intstatus, void *cbdata);	/* Secondary handler function */

/* Locking */
#if !defined(DONGLEBUILD)
typedef unsigned long				intr_module_lock_state_t;
#define intr_module_lock(instance, state)	spin_lock_irqsave(&(instance)->lock, (state))
#define intr_module_unlock(instance, state)	spin_unlock_irqrestore(&(instance)->lock, (state))
#define intr_module_is_locked(instance)		spin_is_locked(&(instance)->lock)
#else /* !DONGLEBUILD */
typedef int_lock_state_t			intr_module_lock_state_t;
#define intr_module_lock(instance, state)	int_lock((instance)->osh, (state))
#define intr_module_unlock(instance, state)	int_unlock((instance)->osh, (state))
#define intr_module_is_locked(instance)		int_is_locked(&(instance)->osh)
#endif /* !DONGLEBUILD */

/* Interrupt module initialization */
bool		 intr_module_init(osl_t *osh, intr_module_flag_t flags);
void		 intr_module_deinit(intr_instance_t *instance);
intr_instance_t* intr_get_inst(osl_t *osh);
void		 intr_module_command_register(osl_t *osh);
void		 intr_module_pri_unhandled_register(osl_t *osh,
	/* */		pri_unhandled_fn_t fn, void *cbdata);

/* Helpers */
volatile void*	intr_regs_for_core(si_t *sih, uint coreid, uint coreunit);
uint		intr_siflag_for_core(si_t *sih, uint coreid, uint coreunit);
uint32		intr_intmask_for_core(si_t *sih, uint coreid, uint coreunit);

/* Interrupt handler registration */
#define intr_register_primary(core, intmask, isr_fn, isr_cbdata, handler_fn, handler_cbdata)	\
	intr_register_primary_internal((core), (intmask), (isr_fn), (isr_cbdata),		\
	(handler_fn), (handler_cbdata),								\
	SCHEDULER_DEFAULT_INT_PRIORITY, SCHEDULER_DEFAULT_INT_QUOTA,				\
	NULL, OBJECT_ID(isr_fn), OBJECT_ID(handler_fn))

#define intr_register_primary_ex(core, intmask, isr_fn, isr_cbdata,				\
	handler_fn, handler_cbdata, priority, quota, thread)					\
	intr_register_primary_internal((core), (intmask), (isr_fn), (isr_cbdata),		\
	(handler_fn), (handler_cbdata), (priority), (quota), (thread),				\
	OBJECT_ID(isr_fn), OBJECT_ID(handler_fn))

#define intr_register(core, group_index, intmask, isr_fn, isr_cbdata, handler_fn, handler_cbdata) \
	intr_register_internal((core), (group_index), (intmask), (isr_fn), (isr_cbdata),	\
	(handler_fn), (handler_cbdata),								\
	SCHEDULER_DEFAULT_INT_PRIORITY, SCHEDULER_DEFAULT_INT_QUOTA,				\
	NULL, INTR_HANDLER_FLAG_NONE, OBJECT_ID(isr_fn), OBJECT_ID(handler_fn))

#define intr_register_ex(core, group_index, intmask, isr_fn, isr_cbdata, handler_fn,		\
	handler_cbdata, priority, quota, thread, flags)						\
	intr_register_internal((core), (group_index), (intmask), (isr_fn), (isr_cbdata),	\
	(handler_fn), (handler_cbdata), (priority), (quota), (thread), (flags)			\
	OBJECT_ID(isr_fn), OBJECT_ID(handler_fn))

intr_handler_pri_t* intr_register_primary_internal(intr_core_t *core, uint32 intmask,
	pri_isr_fn_t isr_fn, void *isr_cbdata,
	pri_handler_fn_t handler_fn, void *handler_cbdata,
	priority_t priority, time_us_t quota, osl_ext_task_t *thread,
	const char *isr_id, const char *worklet_id);
intr_handler_t* intr_register_internal(intr_core_t *core, uint group_index, uint32 intmask,
	isr_fn_t isr_fn, void *isr_cbdata,
	handler_fn_t handler_fn, void *handler_cbdata,
	priority_t priority, time_us_t quota, osl_ext_task_t *thread, intr_handler_flag_t flags,
	const char *isr_id, const char *handler_id);

/* Interrupt processing */
bool   intr_process_pri_interrupts(intr_instance_t *instance, uint32 interrupts);
uint32 intr_process_sec_interrupts(intr_core_t *core, uint group_index, uint32 interrupts,
	uint32 *scheduled, uint32 *pending);
uint32 intr_schedule_sec_handlers(intr_core_t *core, uint group_index, uint32 interrupts,
	uint32 *scheduled, uint32 *pending);

/* Helpers */
void	   intr_claim_interrupt(osl_t *osh);
void	   intr_handle_fatal(intr_instance_t *instance, bool disable);

#endif /* _bcm_intr_mgmt_h_ */
