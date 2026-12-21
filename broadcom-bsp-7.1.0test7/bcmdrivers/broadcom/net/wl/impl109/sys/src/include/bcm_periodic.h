/** \file bcm_periodic.h
 *
 * Periodic services support.
 *
 * See https://confluence.broadcom.net/display/BCAWLAN/Periodic+services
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
 * $Id: bcm_periodic.h 848379 2024-11-20 10:59:05Z $
 */

#ifndef _bcm_periodic_h_
#define _bcm_periodic_h_

#include <typedefs.h>
#include <bcmutils.h>
#include <bcm_scheduler_s3.h>

/* Periodic callback function configuration flags */
typedef enum
{
	PERIODIC_FLAG_NONE	= 0x00,		/* No flags */
						/* Available for client-defined flags */
	PERIODIC_FLAG_HEAD	= 0x40000000,	/* Insert as head entry */
	PERIODIC_FLAG_TAIL	= 0x80000000	/* Insert as tail entry */
} periodic_callback_flag_t;

/* Periodic callback function return codes */
typedef enum
{
	PERIODIC_RESULT_OK		= 0,	/* Success, continue with next callback */
	PERIODIC_RESULT_ABORT		= 1,	/* Abort processing, rewind to first callback
						 * function and wait for the next interval
						 */
	PERIODIC_RESULT_RESCHEDULE	= 2,	/* Request immediate callback rescheduling */
	PERIODIC_RESULT_LAST			/* Don't use */
} periodic_result_t;

typedef struct periodic_info periodic_info_t;

/* Periodic callback function signature */
typedef periodic_result_t (*periodic_fn_t)(void *context);

/* Run eligibility check function signature */
typedef bool (*periodic_can_run_fn_t)(void *context);

/* Interval elapsed callback function signature */
typedef void (*periodic_interval_fn_t)(void *context);

/* Periodic instance creation and destruction */
periodic_info_t* periodic_attach(osl_t *osh, periodic_can_run_fn_t can_run_fn,
	void *can_run_context, time_ms_t interval, priority_t priority, time_us_t quota);
void periodic_detach(periodic_info_t *pi);
void periodic_set_interval_fn(periodic_info_t *pi, periodic_interval_fn_t fn, void *context);

/* Periodic instance control */
bool periodic_is_active(periodic_info_t *pi);
void periodic_start(periodic_info_t *pi);
void periodic_stop(periodic_info_t *pi);
bool periodic_disable(periodic_info_t *pi, bool disable);
bool periodic_is_disabled(periodic_info_t *pi);

/* Registering periodic callback functions */
#define	periodic_add(osh, fn, context)								\
	periodic_add_internal((osh), (fn), (context), PERIODIC_FLAG_NONE, OBJECT_ID(fn))
#define	periodic_add_ex(osh, fn, context, flags)						\
	periodic_add_internal((osh), (fn), (context), (flags), OBJECT_ID(fn))
int  periodic_add_internal(periodic_info_t *pi, periodic_fn_t fn, void *context,
	periodic_callback_flag_t flags, const char *id);

#endif /* _bcm_periodic_h_ */
