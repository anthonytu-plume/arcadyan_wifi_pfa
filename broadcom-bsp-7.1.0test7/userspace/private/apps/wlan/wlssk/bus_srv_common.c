/***********************************************************************
 *
 *  Copyright (c) 2026  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2026:proprietary:standard

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "debug.h"

#include <libubus.h>
#include <libubox/blobmsg_json.h>
#include "cms.h"
#include "cms_tmr.h"

#include "wlssk.h"
#include "wlssk_common.h"
#include "bus_srv_common.h"

/* External variables from main.c for restart control */
extern int restartRequired;
extern unsigned long restartTargetMask;
extern void *tmrHandle;

/* Restart debounce mechanism */
#define RESTART_DEBOUNCE_DELAY_MS 1000  /* 1 second delay */

/**
 * Timer callback function for debounced restart
 * This function is called after the debounce delay expires
 */
static void wlssk_restart_debounce_callback(void *handle)
{
	(void)handle;

	DEBUG("Debounced restart timer expired - triggering actual restart\n");

	/* Set restart flags - same as SIGUSR2 signal handler */
	restartRequired = 1;
	restartTargetMask |= RESTART_ALL;
}

/* Policy for hotplug notify method arguments */
const struct blobmsg_policy wlssk_hotplug_policy[__WLSSK_HOTPLUG_MAX] = {
	[WLSSK_HOTPLUG_IFNAME] = { .name = "ifname", .type = BLOBMSG_TYPE_STRING },
	[WLSSK_HOTPLUG_ACTION] = { .name = "action", .type = BLOBMSG_TYPE_STRING },
};

/**
 * Handler for wlssk.hotplug notify method
 *
 * Called when hotplug script executes:
 *   ubus call wlssk.hotplug notify '{"ifname":"wds0.1.2","action":"add"}'
 */
int wlssk_ubus_hotplug_notify_handler(struct ubus_context *ctx,
                                      struct ubus_object *obj,
                                      struct ubus_request_data *req,
                                      const char *method,
                                      struct blob_attr *msg)
{
	struct blob_attr *tb[__WLSSK_HOTPLUG_MAX];
	const char *ifname = NULL;
	const char *action = NULL;

	(void)ctx;
	(void)obj;
	(void)req;
	(void)method;

	blobmsg_parse(wlssk_hotplug_policy, __WLSSK_HOTPLUG_MAX, tb, blob_data(msg), blob_len(msg));

	if (!tb[WLSSK_HOTPLUG_IFNAME] || !tb[WLSSK_HOTPLUG_ACTION]) {
		ERROR("ubus hotplug notify: missing ifname or action\n");
		return UBUS_STATUS_INVALID_ARGUMENT;
	}

	ifname = blobmsg_get_string(tb[WLSSK_HOTPLUG_IFNAME]);
	action = blobmsg_get_string(tb[WLSSK_HOTPLUG_ACTION]);

	DEBUG("ubus hotplug notify: ifname=%s action=%s\n", ifname, action);

	/* Call the existing hotplug handler */
	wlssk_hotplug_handler((char *)ifname, (char *)action);

	return UBUS_STATUS_OK;
}

/**
 * Handler for wlssk.service restart method
 *
 * Called to trigger wlssk restart via ubus:
 *   ubus call wlssk.service restart '{}'
 *
 * This uses a debounce mechanism to prevent rapid successive restarts.
 * If there's already a pending restart, the previous timer is cancelled
 * and a new timer is started.
 */
int wlssk_ubus_service_restart_handler(struct ubus_context *ctx,
                                       struct ubus_object *obj,
                                       struct ubus_request_data *req,
                                       const char *method,
                                       struct blob_attr *msg)
{
	CmsRet ret;

	(void)ctx;
	(void)obj;
	(void)req;
	(void)method;
	(void)msg;

	DEBUG("ubus wlssk.service restart requested with debounce\n");

	/* Cancel any pending restart timer */
	DEBUG("Cancelling any previous restart timer\n");
	cmsTmr_cancel(tmrHandle, wlssk_restart_debounce_callback, NULL);

	/* Start a new debounce timer */
	ret = cmsTmr_set(tmrHandle, wlssk_restart_debounce_callback, NULL,
	                 RESTART_DEBOUNCE_DELAY_MS, "wlssk_restart_debounce");
	if (ret != CMSRET_SUCCESS) {
		ERROR("Failed to set restart debounce timer: %d\n", ret);
		/* Fallback to immediate restart if timer fails */
		DEBUG("Falling back to immediate restart\n");
		restartRequired = 1;
		restartTargetMask |= RESTART_ALL;
	} else {
		DEBUG("Restart debounce timer set for %d ms\n", RESTART_DEBOUNCE_DELAY_MS);
	}

	return UBUS_STATUS_OK;
}

/**
 * Cancel any pending debounced restart timer and clear restart flags.
 * Used at the end of wlssk_init() to discard restart requests that arrived
 * while wlssk was already executing its initial full bringup.
 */
void wlssk_bus_srv_cancel_pending_restart(void)
{
	DEBUG("Cancelling any pending restart timer and flags\n");
	cmsTmr_cancel(tmrHandle, wlssk_restart_debounce_callback, NULL);
	restartRequired = 0;
	restartTargetMask = 0;
}

/* wlssk.hotplug object methods */
const struct ubus_method wlssk_hotplug_methods[] = {
	UBUS_METHOD("notify", wlssk_ubus_hotplug_notify_handler, wlssk_hotplug_policy),
};

struct ubus_object_type wlssk_hotplug_object_type =
	UBUS_OBJECT_TYPE("wlssk.hotplug", wlssk_hotplug_methods);

struct ubus_object wlssk_hotplug_object = {
	.name = "wlssk.hotplug",
	.type = &wlssk_hotplug_object_type,
	.methods = wlssk_hotplug_methods,
	.n_methods = ARRAY_SIZE(wlssk_hotplug_methods),
};

/* wlssk.service object methods */
const struct ubus_method wlssk_service_methods[] = {
	UBUS_METHOD_NOARG("restart", wlssk_ubus_service_restart_handler),
};

struct ubus_object_type wlssk_service_object_type =
	UBUS_OBJECT_TYPE("wlssk.service", wlssk_service_methods);

struct ubus_object wlssk_service_object = {
	.name = "wlssk.service",
	.type = &wlssk_service_object_type,
	.methods = wlssk_service_methods,
	.n_methods = ARRAY_SIZE(wlssk_service_methods),
};
