/** \file pciedev_intr.h
 *
 * PCIEDEV interrupt management.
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
 * $Id: pciedev_intr.h 841201 2024-06-12 12:01:58Z $
 */

/*
 * This file was generated from the template components/codegen/IMM/pciedev_intr.template.h
 *
 * Changes should ideally be made to the template, after which this file should be regenerated
 * by running the components/codegen/IMM/generate_all.sh script. Alternatively, changes made to
 * this file should be merged back to the template to avoid them being lost when this file is
 * generated again. For more information, see
 * https://confluence.broadcom.net/display/BCAWLAN/Code+generation+tool
 */

#ifndef _pciedev_intr_h_
#define _pciedev_intr_h_

#include <bcm_intr_mgmt_priv.h>
#include <bcm_intr_common_priv.h>
#include <pcie_core.h>

/* Core instance indices */
typedef enum {
	PCIEDEV_INTR_CORE_0 = 0,
	PCIEDEV_INTR_CORE_COUNT
} pciedev_intr_instance_idx_t;

/* Interrupt group indices */
typedef enum {
	PCIEDEV_INTR_MAIN = 0,
	PCIEDEV_INTR_DMA_H2D_0,
	PCIEDEV_INTR_DMA_H2D_1,
	PCIEDEV_INTR_DMA_H2D_2,
	PCIEDEV_INTR_DMA_D2H_0,
	PCIEDEV_INTR_DMA_D2H_1,
	PCIEDEV_INTR_DMA_D2H_2,
	PCIEDEV_INTR_DMA_H2D_FRG,
	PCIEDEV_INTR_DMA_H2D_FRG1,
	PCIEDEV_INTR_GROUP_COUNT
} pciedev_intr_group_idx_t;

/* Core interrupt context */
typedef struct pciedev_intr_hal_info
{
	osl_t		*osh;
	sbpcieregs_t	*regs;
	struct _autoreg	*autoregs;
} pciedev_intr_hal_info_t;

/* Core interrupt context initialization */
intr_core_t* pciedev_intr_get_core(osl_t *osh);
bool pciedev_intr_core_init(osl_t *osh, sbpcieregs_t *regs, struct _autoreg *autoregs,
	intr_core_flag_t flags);
void pciedev_intr_core_deinit(osl_t *osh);

/* Interrupt group initialization */
void pciedev_intr_group_init(osl_t *osh, pciedev_intr_group_idx_t group_index, intr_group_flag_t
	flags);
void pciedev_intr_group_deinit(osl_t *osh, pciedev_intr_group_idx_t group_index);

/* Interrupt handler registration */
#define pciedev_intr_register_primary(osh, intmask, isr_fn, isr_cbdata, handler_fn,		   \
	handler_cbdata)										   \
	pciedev_intr_register_primary_internal((osh), (intmask), (isr_fn), (isr_cbdata),	   \
		(handler_fn), (handler_cbdata), SCHEDULER_DEFAULT_INT_PRIORITY,			   \
		SCHEDULER_DEFAULT_INT_QUOTA, NULL, OBJECT_ID(isr_fn), OBJECT_ID(handler_fn))

#define pciedev_intr_register_primary_ex(osh, intmask, isr_fn, isr_cbdata, handler_fn,		   \
	handler_cbdata, priority, quota, thread)						   \
	pciedev_intr_register_primary_internal((osh), (intmask), (isr_fn), (isr_cbdata),	   \
		(handler_fn), (handler_cbdata), (priority), (quota), (thread), OBJECT_ID(isr_fn),  \
		OBJECT_ID(handler_fn))

#define pciedev_intr_register(osh, group_index, intmask, isr_fn, isr_cbdata, handler_fn,	   \
	handler_cbdata)										   \
	pciedev_intr_register_internal((osh), (group_index), (intmask), (isr_fn), (isr_cbdata),	   \
		(handler_fn), (handler_cbdata), SCHEDULER_DEFAULT_INT_PRIORITY,			   \
		SCHEDULER_DEFAULT_INT_QUOTA, NULL, INTR_HANDLER_FLAG_NONE, OBJECT_ID(isr_fn),	   \
		OBJECT_ID(handler_fn))

#define pciedev_intr_register_ex(osh, group_index, intmask, isr_fn, isr_cbdata, handler_fn,	   \
	handler_cbdata, priority, quota, thread, flags)						   \
	pciedev_intr_register_internal((osh), (group_index), (intmask), (isr_fn), (isr_cbdata),	   \
		(handler_fn), (handler_cbdata), (priority), (quota), (thread), (flags),		   \
		OBJECT_ID(isr_fn), OBJECT_ID(handler_fn))

#define pciedev_intr_register_and_enable(osh, group_index, intmask, isr_fn, isr_cbdata,		   \
	handler_fn, handler_cbdata)								   \
	pciedev_intr_register_and_enable_internal((osh), (group_index), (intmask), (isr_fn),	   \
		(isr_cbdata), (handler_fn), (handler_cbdata), SCHEDULER_DEFAULT_INT_PRIORITY,	   \
		SCHEDULER_DEFAULT_INT_QUOTA, NULL, INTR_HANDLER_FLAG_NONE, OBJECT_ID(isr_fn),	   \
		OBJECT_ID(handler_fn))

#define pciedev_intr_register_and_enable_ex(osh, group_index, intmask, isr_fn, isr_cbdata,	   \
	handler_fn, handler_cbdata, priority, quota, thread, flags)				   \
	pciedev_intr_register_and_enable_internal((osh), (group_index), (intmask), (isr_fn),	   \
		(isr_cbdata), (handler_fn), (handler_cbdata), (priority), (quota), (thread),	   \
		(flags), OBJECT_ID(isr_fn), OBJECT_ID(handler_fn))

intr_handler_pri_t* pciedev_intr_register_primary_internal(osl_t *osh, uint32 intmask, pri_isr_fn_t
	isr_fn, void *isr_cbdata, pri_handler_fn_t handler_fn, void *handler_cbdata, priority_t
	priority, time_us_t quota, osl_ext_task_t *thread, const char *isr_id, const char
	*handler_id);
intr_handler_t*     pciedev_intr_register_internal(osl_t *osh, pciedev_intr_group_idx_t
	group_index, uint32 intmask, isr_fn_t isr_fn, void *isr_cbdata, handler_fn_t handler_fn,
	void *handler_cbdata, priority_t priority, time_us_t quota, osl_ext_task_t *thread,
	intr_handler_flag_t flags, const char *isr_id, const char *handler_id);
intr_handler_t*     pciedev_intr_register_and_enable_internal(osl_t *osh, pciedev_intr_group_idx_t
	group_index, uint32 intmask, isr_fn_t isr_fn, void *isr_cbdata, handler_fn_t handler_fn,
	void *handler_cbdata, priority_t priority, time_us_t quota, osl_ext_task_t *thread,
	intr_handler_flag_t flags, const char *isr_id, const char *handler_id);

/* IRQ generation */
bool   pciedev_intr_irq_enable(osl_t *osh, pciedev_intr_group_idx_t group_index);
bool   pciedev_intr_irq_disable(osl_t *osh, pciedev_intr_group_idx_t group_index, bool cancel);
bool   pciedev_intr_irq_control(osl_t *osh, pciedev_intr_group_idx_t group_index, bool enable, bool
	cancel);
bool   pciedev_intr_get_irq_enabled(osl_t *osh, pciedev_intr_group_idx_t group_index);

/* Individual interrupts enable */
uint32 pciedev_intr_enable(osl_t *osh, pciedev_intr_group_idx_t group_index, uint32 interrupts);
uint32 pciedev_intr_disable(osl_t *osh, pciedev_intr_group_idx_t group_index, uint32 interrupts);
uint32 pciedev_intr_get_enabled(osl_t *osh, pciedev_intr_group_idx_t group_index);

/* Interrupt processing */
uint32 pciedev_intr_process(osl_t *osh, pciedev_intr_group_idx_t group_index);
uint32 pciedev_intr_trigger(osl_t *osh, pciedev_intr_group_idx_t group_index, uint32 interrupts);
uint32 pciedev_intr_trigger_nolock(osl_t *osh, pciedev_intr_group_idx_t group_index, uint32
	interrupts);
uint32 pciedev_intr_cancel(osl_t *osh, pciedev_intr_group_idx_t group_index, uint32 interrupts);
bool   pciedev_intr_cancel_primary(osl_t *osh);

/* Helper functions */
void	    pciedev_intr_sync(osl_t *osh, pciedev_intr_group_idx_t group_index);
void	    pciedev_intr_core_trace(osl_t *osh, bool enable);
void	    pciedev_intr_group_trace(osl_t *osh, pciedev_intr_group_idx_t group_index, bool enable);
const char* pciedev_intr_get_instance_id(osl_t *osh);
const char* pciedev_intr_get_group_id(osl_t *osh, pciedev_intr_group_idx_t group_index);

/* Internal state helper functions, use with care */
intr_state_t* pciedev_intr_get_state(osl_t *osh, pciedev_intr_group_idx_t group_index);
uint32 pciedev_intr_get_status(osl_t *osh, pciedev_intr_group_idx_t group_index, bool clear);
void   pciedev_intr_clear_status(osl_t *osh, pciedev_intr_group_idx_t group_index, uint32
	interrupts);
void   pciedev_intr_mask(osl_t *osh, pciedev_intr_group_idx_t group_index, uint32 interrupts);
void   pciedev_intr_unmask(osl_t *osh, pciedev_intr_group_idx_t group_index, uint32 interrupts);
uint32 pciedev_intr_get_masked(osl_t *osh, pciedev_intr_group_idx_t group_index);
void   pciedev_intr_set_pending(osl_t *osh, pciedev_intr_group_idx_t group_index, uint32
	interrupts);
void   pciedev_intr_clear_pending(osl_t *osh, pciedev_intr_group_idx_t group_index, uint32
	interrupts);
uint32 pciedev_intr_get_pending(osl_t *osh, pciedev_intr_group_idx_t group_index);
void   pciedev_intr_reset(osl_t *osh, pciedev_intr_group_idx_t group_index);
void   pciedev_intr_reset_all(osl_t *osh);

#endif /* _pciedev_intr_h_ */
