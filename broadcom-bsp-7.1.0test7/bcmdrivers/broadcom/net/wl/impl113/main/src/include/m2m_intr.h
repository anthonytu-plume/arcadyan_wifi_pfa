/** \file m2m_intr.h
 *
 * M2M interrupt management.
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
 * $Id: m2m_intr.h 873321 2026-05-28 17:30:48Z $
 */

/*
 * This file was generated from the template components/codegen/IMM/m2m_intr.template.h
 *
 * Changes should ideally be made to the template, after which this file should be regenerated
 * by running the components/codegen/IMM/generate_all.sh script. Alternatively, changes made to
 * this file should be merged back to the template to avoid them being lost when this file is
 * generated again. For more information, see
 * https://confluence.broadcom.net/display/BCAWLAN/Code+generation+tool
 */

#ifndef _m2m_intr_h_
#define _m2m_intr_h_

#include <bcm_intr_mgmt_priv.h>
#include <bcm_intr_common_priv.h>
#include <bcm_uma.h>
#include <m2mdma_core.h>

/* Core instance indices */
typedef enum {
	M2M_INTR_CORE_0 = 0,
	M2M_INTR_CORE_1,
	M2M_INTR_CORE_COUNT
} m2m_intr_instance_idx_t;

/* Interrupt group indices */
typedef enum {
	M2M_INTR_MAIN = 0,
	M2M_INTR_DMA_0,
	M2M_INTR_DMA_1,
	M2M_INTR_DMA_2,
	M2M_INTR_DMA_3,
	M2M_INTR_DMA_4,
	M2M_INTR_DMA_5,
	M2M_INTR_DMA_6,
	M2M_INTR_DMA_7,
	M2M_INTR_GROUP_COUNT
} m2m_intr_group_idx_t;

/* Core interrupt context */
typedef struct m2m_intr_hal_info
{
	osl_t		*osh;
	uma_window_t	*window;
	m2m_core_regs_t	*regs_va;
} m2m_intr_hal_info_t;

/* Core interrupt context initialization */
intr_core_t* m2m_intr_get_core(osl_t *osh, m2m_intr_instance_idx_t instance);
bool m2m_intr_core_init(osl_t *osh, m2m_intr_instance_idx_t instance, uma_window_t *window,
	intr_core_flag_t flags);
void m2m_intr_core_deinit(osl_t *osh, m2m_intr_instance_idx_t instance);

/* Interrupt group initialization */
void m2m_intr_group_init(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index, intr_group_flag_t flags);
void m2m_intr_group_deinit(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index);

/* Interrupt handler registration */
#define m2m_intr_register_primary(osh, instance, intmask, isr_fn, isr_cbdata, handler_fn,	   \
	handler_cbdata)										   \
	m2m_intr_register_primary_internal((osh), (instance), (intmask), (isr_fn), (isr_cbdata),   \
		(handler_fn), (handler_cbdata), SCHEDULER_DEFAULT_INT_PRIORITY,			   \
		SCHEDULER_DEFAULT_INT_QUOTA, NULL, OBJECT_ID(isr_fn), OBJECT_ID(handler_fn))

#define m2m_intr_register_primary_ex(osh, instance, intmask, isr_fn, isr_cbdata, handler_fn,	   \
	handler_cbdata, priority, quota, thread)						   \
	m2m_intr_register_primary_internal((osh), (instance), (intmask), (isr_fn), (isr_cbdata),   \
		(handler_fn), (handler_cbdata), (priority), (quota), (thread), OBJECT_ID(isr_fn),  \
		OBJECT_ID(handler_fn))

#define m2m_intr_register(osh, instance, group_index, intmask, isr_fn, isr_cbdata, handler_fn,	   \
	handler_cbdata)										   \
	m2m_intr_register_internal((osh), (instance), (group_index), (intmask), (isr_fn),	   \
		(isr_cbdata), (handler_fn), (handler_cbdata), SCHEDULER_DEFAULT_INT_PRIORITY,	   \
		SCHEDULER_DEFAULT_INT_QUOTA, NULL, INTR_HANDLER_FLAG_NONE, OBJECT_ID(isr_fn),	   \
		OBJECT_ID(handler_fn))

#define m2m_intr_register_ex(osh, instance, group_index, intmask, isr_fn, isr_cbdata, handler_fn,  \
	handler_cbdata, priority, quota, thread, flags)						   \
	m2m_intr_register_internal((osh), (instance), (group_index), (intmask), (isr_fn),	   \
		(isr_cbdata), (handler_fn), (handler_cbdata), (priority), (quota), (thread),	   \
		(flags), OBJECT_ID(isr_fn), OBJECT_ID(handler_fn))

#define m2m_intr_register_and_enable(osh, instance, group_index, intmask, isr_fn, isr_cbdata,	   \
	handler_fn, handler_cbdata)								   \
	m2m_intr_register_and_enable_internal((osh), (instance), (group_index), (intmask),	   \
		(isr_fn), (isr_cbdata), (handler_fn), (handler_cbdata),				   \
		SCHEDULER_DEFAULT_INT_PRIORITY, SCHEDULER_DEFAULT_INT_QUOTA, NULL,		   \
		INTR_HANDLER_FLAG_NONE, OBJECT_ID(isr_fn), OBJECT_ID(handler_fn))

#define m2m_intr_register_and_enable_ex(osh, instance, group_index, intmask, isr_fn, isr_cbdata,   \
	handler_fn, handler_cbdata, priority, quota, thread, flags)				   \
	m2m_intr_register_and_enable_internal((osh), (instance), (group_index), (intmask),	   \
		(isr_fn), (isr_cbdata), (handler_fn), (handler_cbdata), (priority), (quota),	   \
		(thread), (flags), OBJECT_ID(isr_fn), OBJECT_ID(handler_fn))

intr_handler_pri_t* m2m_intr_register_primary_internal(osl_t *osh, m2m_intr_instance_idx_t
	instance, uint32 intmask, pri_isr_fn_t isr_fn, void *isr_cbdata, pri_handler_fn_t
	handler_fn, void *handler_cbdata, priority_t priority, time_us_t quota, osl_ext_task_t
	*thread, const char *isr_id, const char *handler_id);
intr_handler_t*     m2m_intr_register_internal(osl_t *osh, m2m_intr_instance_idx_t instance,
	m2m_intr_group_idx_t group_index, uint32 intmask, isr_fn_t isr_fn, void *isr_cbdata,
	handler_fn_t handler_fn, void *handler_cbdata, priority_t priority, time_us_t quota,
	osl_ext_task_t *thread, intr_handler_flag_t flags, const char *isr_id, const char
	*handler_id);
intr_handler_t*     m2m_intr_register_and_enable_internal(osl_t *osh, m2m_intr_instance_idx_t
	instance, m2m_intr_group_idx_t group_index, uint32 intmask, isr_fn_t isr_fn, void
	*isr_cbdata, handler_fn_t handler_fn, void *handler_cbdata, priority_t priority, time_us_t
	quota, osl_ext_task_t *thread, intr_handler_flag_t flags, const char *isr_id, const char
	*handler_id);

/* IRQ generation */
bool   m2m_intr_irq_enable(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index);
bool   m2m_intr_irq_disable(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index, bool cancel);
bool   m2m_intr_irq_control(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index, bool enable, bool cancel);
bool   m2m_intr_get_irq_enabled(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index);

/* Individual interrupts enable */
uint32 m2m_intr_enable(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index, uint32 interrupts);
uint32 m2m_intr_disable(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index, uint32 interrupts);
uint32 m2m_intr_get_enabled(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index);

/* Interrupt processing */
uint32 m2m_intr_process(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index);
uint32 m2m_intr_trigger(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index, uint32 interrupts);
uint32 m2m_intr_trigger_nolock(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index, uint32 interrupts);
uint32 m2m_intr_cancel(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index, uint32 interrupts);
bool   m2m_intr_cancel_primary(osl_t *osh, m2m_intr_instance_idx_t instance);

/* Helper functions */
void	    m2m_intr_sync(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index);
void	    m2m_intr_core_trace(osl_t *osh, m2m_intr_instance_idx_t instance, bool enable);
void	    m2m_intr_group_trace(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index, bool enable);
const char* m2m_intr_get_instance_id(osl_t *osh, m2m_intr_instance_idx_t instance);
const char* m2m_intr_get_group_id(osl_t *osh, m2m_intr_group_idx_t group_index);

/* Internal state helper functions, use with care */
intr_state_t* m2m_intr_get_state(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index);
uint32 m2m_intr_get_status(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index, bool clear);
void   m2m_intr_clear_status(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index, uint32 interrupts);
void   m2m_intr_mask(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index, uint32 interrupts);
void   m2m_intr_unmask(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index, uint32 interrupts);
uint32 m2m_intr_get_masked(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index);
void   m2m_intr_set_pending(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index, uint32 interrupts);
void   m2m_intr_clear_pending(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index, uint32 interrupts);
uint32 m2m_intr_get_pending(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index);
void   m2m_intr_reset(osl_t *osh, m2m_intr_instance_idx_t instance, m2m_intr_group_idx_t
	group_index);
void   m2m_intr_reset_all(osl_t *osh, m2m_intr_instance_idx_t instance);

#endif /* _m2m_intr_h_ */
