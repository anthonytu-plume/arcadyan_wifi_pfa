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

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxp/amxp.h>
#include <amxd/amxd_dm.h>
#include <amxb/amxb.h>
#include <amxb/amxb_register.h>

#include "amxb_bus.h"
#include "debug.h"

#include <amxutils/amx_utils.h>

#define DEFAULT_BACKEND "/usr/bin/mods/amxb/mod-amxb-ubus.so"
#define DEFAULT_URI     "ubus:/var/run/ubus/ubus.sock"

static amxb_bus_ctx_t* s_bus_ctx = NULL;
static int s_bus_fd = -1;

int amxb_bus_connect(void)
{
	int retval = -1;
	const char* be_path = NULL;
	const char* uri_str = NULL;

	if (s_bus_ctx != NULL) {
		ERROR("Already connected to bus");
		return 0;
	}

	be_path = DEFAULT_BACKEND;
	uri_str = DEFAULT_URI;

	NOTICE("Connecting with backend [%s] uri [%s]", be_path, uri_str);

	if (amxb_be_load(be_path) != 0) {
		ERROR("Failed to load backend [%s]", be_path);
		goto exit;
	}
	if (amxb_connect(&s_bus_ctx, uri_str) != 0) {
		ERROR("Failed to connect to bus [%s]", uri_str);
		goto exit_unload;
	}
	s_bus_fd = amxb_get_fd(s_bus_ctx);
	if (s_bus_fd < 0) {
		ERROR("Failed to get file descriptor for bus connection");
		goto exit_disconnect;
	}

	NOTICE("Connected to bus, fd=%d, ctx=%p, uri='%s'",
		s_bus_fd, (void*)s_bus_ctx, uri_str);

	return 0;

exit_disconnect:
	amxb_free(&s_bus_ctx);
	s_bus_ctx = NULL;

exit_unload:
	amxb_be_remove_all();

exit:
	return retval;
}

int amxb_bus_register_dm(amxd_dm_t* dm)
{
	int rc = -1;

	if (s_bus_ctx == NULL) {
		ERROR("Not connected to bus");
		goto exit;
	}

	if (dm == NULL) {
		goto exit;
	}
	if (amxb_register(s_bus_ctx, dm) != 0) {
		ERROR("Failed to register data model to bus");
		goto exit;
	}
	NOTICE("Data model registered to bus");
	rc = 0;

exit:
	return rc;
}

int amxb_bus_disconnect(void)
{
	if (s_bus_ctx == NULL) {
		return 0;
	}

	amxb_free(&s_bus_ctx);
	amxb_be_remove_all();

	s_bus_ctx = NULL;
	s_bus_fd = -1;

	NOTICE("Disconnected from bus");
	return 0;
}

int amxb_bus_get_fd(void)
{
	return s_bus_fd;
}

void* amxb_bus_get_ctx(void)
{
	return s_bus_ctx;
}

int amxb_bus_get(const char* fullpath, amxc_var_t* result)
{
	int rc = -1;

	if (s_bus_ctx == NULL || fullpath == NULL || result == NULL) {
		return rc;
	}

	rc = amxb_get(s_bus_ctx, fullpath, 0, result, 5);
	return rc;
}

int amxb_bus_describe(const char* fullpath, amxc_var_t* result)
{
	int rc = -1;

	if (s_bus_ctx == NULL || fullpath == NULL || result == NULL) {
		return rc;
	}

	rc = amxb_describe(s_bus_ctx, fullpath, AMXB_FLAG_PARAMETERS, result, 5);
	return rc;
}

int amxb_bus_read(void)
{
	if (s_bus_ctx == NULL) {
		return 0;
	}
	amxb_read(s_bus_ctx);
	while (amxp_signal_read() == 0) {}
	return 0;
}

/**
 * @brief Subscribe to remote data model events
 *
 * Subscribes to events from a remote data model object path. When events occur
 * on the subscribed object path that match the filter expression, the provided
 * callback handler is invoked.
 *
 * Common event types include:
 *   - "dm:object-changed"   : Parameter values changed
 *   - "dm:instance-added"   : Instance added to template object
 *   - "dm:instance-removed" : Instance removed from template object
 *
 * Example filter expressions:
 *   - NULL or ""                              : Receive all events
 *   - "notification == 'dm:object-changed'"   : Only object-changed events
 *   - "contains('parameters.Enable')"         : Events that modify Enable param
 *
 * @param object     Object path to subscribe to (e.g., "Device.WiFi.SSID.")
 *                   Must be a valid data model path ending with "."
 * @param expression Filter expression to select specific events (can be NULL)
 * @param handler    Callback function invoked when matching events are received
 * @param priv       Private data pointer passed to the callback handler
 *
 * @return 0 on success, negative error code on failure
 *         -1: Invalid arguments or not connected to bus
 *         -2: Failed to find data model owner on bus
 *         Other: Error from amxb_subscribe()
 */
int amxb_bus_subscribe(const char* object,
	const char* expression,
	cb_event_t handler,
	void* priv)
{
	int rc = -1;
	amxb_bus_ctx_t* ctx = NULL;

	if (object == NULL || handler == NULL || expression == NULL) {
		goto exit;
	}

	NOTICE("Subscribing to '%s' with expression '%s'", object, expression);

	/* Find the bus context that owns the remote object path.
	 * amxb_be_who_has() searches all connected backends to locate
	 * which process/service owns this data model object.
	 * If the system has only one bus(ubus), these two bus contexts are the same.
	 * If the system has multiple buses, these two bus contexts are different.
	 * In this case, the bus context returned by amxb_be_who_has() is the bus
	 * context that owns the remote object path.
	 */
	ctx = amxb_be_who_has(object);
	if (ctx == NULL) {
		DEBUG("Object path '%s' not found on any bus", object);
		rc = -2;
		goto exit;
	}

	rc = amxb_subscribe(ctx, object, expression, handler, priv);
	if (rc != 0) {
		ERROR("Failed to subscribe to '%s': rc=%d", object, rc);
	} else {
		NOTICE("Subscribed to '%s' with expression '%s'",
			object, expression ? expression : "(none)");
	}

exit:
	return rc;
}
