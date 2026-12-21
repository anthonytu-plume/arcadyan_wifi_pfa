/** \file bcm_intr_common_priv.h
 *
 * Common interrupt management.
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
 * $Id: bcm_intr_common_priv.h 844250 2024-09-03 11:53:00Z $
 */

#ifndef _bcm_intr_common_priv_h_
#define _bcm_intr_common_priv_h_

#include <typedefs.h>
#include <osl_decl.h>
#include <bcm_intr_mgmt.h>

typedef struct intr_state intr_state_t;

/* Interrupt software state */
struct intr_state
{
	uint32			irq_enabled;	/* IRQ generating interrupts */
	uint32			enabled;	/* Programatically enabled interrupts */
	uint32			masked;		/* Masked interrupts (worklet scheduled) */
	uint32			pending;	/* Pending interrupts (subset of masked) */

	uint32			status_last;	/* Last read intstatus register value */
	uint32			mask_last;	/* Last written intmask register value */

	uint32			status_fatal;	/* Fatal interrupt status register value */
	uint32			mask_fatal;	/* Fatal interrupt mask register value */
};

/* Interrupt state initialization */
void   intr_state_init(intr_state_t *state);

/* IRQ generation */
bool   intr_irq_enable(intr_core_t *core, uint group_index);
bool   intr_irq_disable(intr_core_t *core, uint group_index, bool cancel);
bool   intr_get_irq_enabled(intr_core_t *core, uint group_index);

/* Individual interrupts enable */
uint32 intr_enable(intr_core_t *core, uint group_index, uint32 interrupts);
uint32 intr_disable(intr_core_t *core, uint group_index, uint32 interrupts);
uint32 intr_get_enabled(intr_core_t *core, uint group_index);

/* Interrupt processing */
uint32 intr_process(intr_core_t *core, uint group_index);
uint32 intr_trigger(intr_core_t *core, uint group_index, uint32 interrupts);
uint32 intr_trigger_nolock(intr_core_t *core, uint group_index, uint32 interrupts);
uint32 intr_cancel(intr_core_t *core, uint group_index, uint32 interrupts);
bool   intr_cancel_primary(intr_core_t *core);

/* Helper functions */
void   intr_sync(intr_core_t *core, uint group_index);
void   intr_module_trace(intr_instance_t *instance, bool enable);
void   intr_core_trace(intr_core_t *core, bool enable);
void   intr_group_trace(intr_core_t *core, uint group_index, bool enable);

/* Internal state helper functions, use with care */
uint32 intr_get_status(intr_core_t *core, uint group_index, bool clear);
void   intr_clear_status(intr_core_t *core, uint group_index, uint32 interrupts);
void   intr_mask(intr_core_t *core, uint group_index, uint32 interrupts);
void   intr_unmask(intr_core_t *core, uint group_index, uint32 interrupts);
uint32 intr_get_masked(intr_core_t *core, uint group_index);
void   intr_set_pending(intr_core_t *core, uint group_index, uint32 interrupts);
void   intr_clear_pending(intr_core_t *core, uint group_index, uint32 interrupts);
uint32 intr_get_pending(intr_core_t *core, uint group_index);
void   intr_reset(intr_core_t *core, uint group_index);
void   intr_reset_all(intr_core_t *core);

#endif /* _bcm_intr_common_priv_h_ */
