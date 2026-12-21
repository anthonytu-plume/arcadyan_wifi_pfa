
/* Health check module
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
 * $Id: wlc_health_check.h 877421 2026-08-14 10:51:24Z $
 */

/* This has to hold module specifc call back
 */

#ifndef _HEALTH_CHECK_H
#define _HEALTH_CHECK_H

#include <typedefs.h>
#include <dnglevent.h>

/* Client's health check. This is the function each client registers to the framework.
 * The actual health check of the client's module in performed in this function, and
 * any issue detected is reported back with debug data to the framework.
 * Parameters:
 * buffer[Out] - The client fill this buffer with the debug info.
 * length[In] - The total length of the buffer
 * context[In] - The context of the client as sent during module register.
 * bytes_written[Out] - The actual bytes of debug data written(if).
 * uint[out] - unit/interface to which the client belongs to(if needed to pass to the host).
 * returns 'WL_HEALTH_CHECK_STATUS_XX'.
 */
typedef int (*health_check_fn)(uint8 *buffer, uint16 length, void *context,
	int16 *bytes_written, uint8 *unit);

typedef int (*health_check_event_mask_fn)(void *context, bool get, uint32 *evt_bits);

typedef struct health_check_client_info health_check_client_info_t;

typedef struct health_check_info health_check_info_t;

/* Health check is registered as a module to wlc. A watch dog is also
 * registered to call the client's health check function regularly.
 */
extern health_check_info_t* wlc_hchk_attach(void* ctx);
extern void wlc_hchk_detach(health_check_info_t *hc);

/* Every entity calls this function to register its health check callback.
 * A report buffer is also requested by the entity to the HC module.
 * The health check callback is a strict observer in the system and should
 * not alter state of the system.
 * The callback returns appropriate health check status as mentioned above.
 * When an error is detected, the module could populate any data that it feels
 * is required for debugging in XTLV format.
 * Parameters:
 * ctx: The wlc info handle which contains the HC module info, and all the clients info.
 * fn: A module specific health check callback function that will be registered in
 * the descriptor provided
 * evt_fn: Function to configure the HC events.
 * context: Any contextual information that module needs to execute its health check
 * module_id: A module identifier in a entity.
 * buffer size: The size of the report buffer to be filled by client
 * in case of bad health state.
 * return value: health_check_client_info_t*
 */
extern health_check_client_info_t*
	wlc_hchk_module_register(void* ctx, health_check_fn fn,
	health_check_event_mask_fn evt_fn, void* context, int module_id, uint16 buffer_size);

/* Unregister a module from health check */
extern int
wlc_hchk_module_unregister(void *ctx, health_check_client_info_t *client);

/* Execute health check. This function calls registered callbacks of each client every sec.
 * Parameters:
 * client_hc_info: Handle of each registered health check client.
 * returns BCME status codes.
 */
extern int wlc_hchk_execute(health_check_client_info_t *client_hc_info);

extern int
wlc_hchk_event_mask_update(void* ctx, int module_id, bool get, uint32 *evt_bits);

/* The function to send a prenotification(cevent) in between the regular hc */
extern int
wlc_hchk_send_pre_notif(health_check_client_info_t *client_hc_info,
	int health_status, uint8 *evdata, int16 datalen, uint8 unit,
	struct ether_addr *ea);

#endif /* _HEALTH_CHECK_H */
