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

#include "wlssk_bus.h"
#include "bus_services.h"
#include "debug.h"
#include "wlssk_common.h"

#if defined(BUILD_NEO_BDK) || defined(CONFIG_WLSSK_UBUS)
#include "bus_srv_common.h"

static struct ubus_context *ubus_ctx = NULL;

static void ubus_fd_handler(void *data)
{
	(void)data;
	if (ubus_ctx) {
		ubus_handle_event(ubus_ctx);
	}
}

int wlssk_bus_wait_for_object(const char *name, int timeout_sec)
{
	uint32_t id = 0;
	int waited_ms = 0;
	int poll_interval_ms = 200;
	int max_wait_ms = timeout_sec * 1000;
	int ret = -1;
	struct ubus_context *ctx = ubus_ctx;
	int local_ctx = 0;
	char dot_name[128];
	char temp_clean[64];
	const char *clean_name = name;
	size_t len;

	if (!name || timeout_sec <= 0) {
		ERROR("wlssk: Invalid arguments to %s\n", __FUNCTION__);
		return -1;
	}

	len = strlen(name);
	while (len > 0 && name[len - 1] == '.') {
		len--;
	}
	if (len < sizeof(temp_clean)) {
		memcpy(temp_clean, name, len);
		temp_clean[len] = '\0';
		clean_name = temp_clean;
		snprintf(dot_name, sizeof(dot_name), "%s.", clean_name);
	} else {
		snprintf(dot_name, sizeof(dot_name), "%s", name);
	}

	if (!ctx) {
		ctx = ubus_connect(NULL);
		if (!ctx) {
			ERROR("wlssk: Cannot connect to UBUS to wait for '%s'\n", dot_name);
			return -1;
		}
		local_ctx = 1;
	}

	DEBUG("wlssk: Waiting up to %ds for '%s' on UBUS...\n", timeout_sec, dot_name);

	while (waited_ms < max_wait_ms) {
		ret = ubus_lookup_id(ctx, clean_name, &id);
		if (ret == 0) {
			break;
		}
		ret = ubus_lookup_id(ctx, dot_name, &id);
		if (ret == 0) {
			break;
		}

		usleep(poll_interval_ms * 1000);
		waited_ms += poll_interval_ms;

		if (waited_ms % 5000 == 0) {
			NOTICE("wlssk: Still waiting for '%s' on UBUS (%d/%ds)...\n",
			      dot_name, waited_ms / 1000, timeout_sec);
		}
	}

	if (ret == 0) {
		NOTICE("wlssk: Found '%s' on UBUS (id=0x%08x) after %dms\n",
		      dot_name, id, waited_ms);
	} else {
		ERROR("wlssk: WARNING: Timeout (%ds) waiting for '%s' on UBUS\n",
		      timeout_sec, dot_name);
	}

	if (local_ctx) {
		ubus_free(ctx);
	}

	return (ret == 0) ? 0 : -1;
}

#if defined(BUILD_NEO_BDK)
#include "amxb_bus.h"
#include <amxp/amxp_signal.h>

static int bus_fd = -1;
static int sig_fd = -1;

static void amxp_signal_handler(void *data)
{
	(void)data;
	while (amxp_signal_read() == 0) {}
}

int wlssk_bus_init(void)
{
	int rc;

	rc = amxb_bus_connect();
	if (rc != 0) {
		ERROR("Failed to connect to UBUS: %d\n", rc);
		return rc;
	}

	bus_fd = amxb_bus_get_fd();
	NOTICE("Registering UBUS fd=%d with event loop", bus_fd);
	wlssk_register_listener(bus_fd, (EventListenerFunc)amxb_bus_read, NULL);

	sig_fd = amxp_signal_fd();
	NOTICE("Registering amxp signal fd=%d with event loop", sig_fd);
	wlssk_register_listener(sig_fd, amxp_signal_handler, NULL);

	/* Connect to ubus for RPC services */
	ubus_ctx = ubus_connect(NULL);
	if (!ubus_ctx) {
		ERROR("Failed to connect to ubus for RPC services\n");
		return -1;
	}

	if (wlssk_bus_services_register(ubus_ctx) != 0) {
		ERROR("Failed to register NEO BDK bus services\n");
		ubus_free(ubus_ctx);
		ubus_ctx = NULL;
		return -1;
	}

	/* Register ubus FD with event loop */
	wlssk_register_listener(ubus_ctx->sock.fd, ubus_fd_handler, NULL);

	NOTICE("UBUS initialized successfully, bus_fd=%d sig_fd=%d ubus_fd=%d",
		bus_fd, sig_fd, ubus_ctx->sock.fd);
	ubus_initialized = 1;
	return 0;
}

void wlssk_bus_cleanup(void)
{
	wlssk_bus_services_deregister(ubus_ctx);

	if (ubus_ctx) {
		wlssk_deregister_listener(ubus_ctx->sock.fd);
		ubus_free(ubus_ctx);
		ubus_ctx = NULL;
	}

	if (sig_fd >= 0) {
		wlssk_deregister_listener(sig_fd);
		sig_fd = -1;
	}
	if (bus_fd >= 0) {
		wlssk_deregister_listener(bus_fd);
		bus_fd = -1;
	}
	amxb_bus_disconnect();
	NOTICE("UBUS cleanup completed\n");
	ubus_initialized = 0;
}

void wlssk_bus_poll(void)
{
	/* NEO BDK uses amxp event loop, no polling or manual reconnect loops needed */
}

#else /* CONFIG_WLSSK_UBUS */

int wlssk_bus_init(void)
{
	int ret;

	if (ubus_ctx) {
		DEBUG("ubus already initialized\n");
		return 0;
	}

	ubus_ctx = ubus_connect(NULL);
	if (!ubus_ctx) {
		ERROR("Failed to connect to ubus\n");
		return -1;
	}

	/* Register objects/methods policy */
	ret = wlssk_bus_services_register(ubus_ctx);
	if (ret != 0) {
		ERROR("Failed to register BCMSMESH bus services\n");
		ubus_free(ubus_ctx);
		ubus_ctx = NULL;
		return -1;
	}

	/* Register ubus FD with event loop */
	wlssk_register_listener(ubus_ctx->sock.fd, ubus_fd_handler, NULL);

	DEBUG("ubus initialized, registered wlssk.hotplug and wlssk.service objects\n");
	ubus_initialized = 1;
	return 0;
}

void wlssk_bus_cleanup(void)
{
	if (ubus_ctx) {
		wlssk_deregister_listener(ubus_ctx->sock.fd);
		wlssk_bus_services_deregister(ubus_ctx);
		ubus_free(ubus_ctx);
		ubus_ctx = NULL;
	}
	ubus_initialized = 0;
}

void wlssk_bus_poll(void)
{
	if (!ubus_initialized) {
		if (ubus_ctx) {
			/* Check if still connected */
			if (ubus_ctx->sock.fd >= 0) {
				ubus_initialized = 1;
				return;
			}
			/* Disconnected, cleanup and retry */
			wlssk_bus_cleanup();
		}

		if (wlssk_bus_init() == 0) {
			ubus_initialized = 1;
		}
	}
}

#endif /* !BUILD_NEO_BDK */

#else /* Stub definitions when UBUS is completely disabled */

int wlssk_bus_init(void)
{
	return 0;
}

void wlssk_bus_cleanup(void)
{
}

void wlssk_bus_poll(void)
{
}

int wlssk_bus_wait_for_object(const char *name, int timeout_sec)
{
	(void)name;
	(void)timeout_sec;
	return 0;
}
#endif /* BUILD_NEO_BDK || CONFIG_WLSSK_UBUS */
