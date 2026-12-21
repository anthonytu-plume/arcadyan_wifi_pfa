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

#include "wlssk.h"
#include "wlssk_common.h"
#include "bus_services.h"
#include "amxb_bus.h"
#include "event_neo_bdk.h"
#include "bus_srv_common.h"

int wlssk_bus_services_register(void *bus_ctx)
{
	struct ubus_context *ubus_ctx = (struct ubus_context *)bus_ctx;
	int rc;

	if (!ubus_ctx) {
		ERROR("No ubus context provided\n");
		return -1;
	}

	/* 1. Register Ambiorix subscriptions for remote data model events */
	rc = amxb_bus_subscribe(WIFI_SSID_OBJECT, OBJECT_CHANGED_FILTER,
	                        wifi_ssid_event_handler, NULL);
	if (rc != 0) {
		ERROR("Failed to subscribe to %s object-changed: rc=%d\n", WIFI_SSID_OBJECT, rc);
		return rc;
	}
	NOTICE("Subscribed to %s dm:object-changed events\n", WIFI_SSID_OBJECT);

	rc = amxb_bus_subscribe(WIFI_AP_OBJECT, ASSOCDEV_ADDED_FILTER,
	                        wifi_ap_assocdev_event_handler, NULL);
	if (rc != 0) {
		ERROR("Failed to subscribe to %s dm:instance-added: rc=%d\n", WIFI_AP_OBJECT, rc);
		return rc;
	}
	NOTICE("Subscribed to %s dm:instance-added (AssociatedDevice) events\n", WIFI_AP_OBJECT);

	rc = amxb_bus_subscribe(WIFI_AP_OBJECT, ASSOCDEV_REMOVED_FILTER,
	                        wifi_ap_assocdev_event_handler, NULL);
	if (rc != 0) {
		ERROR("Failed to subscribe to %s dm:instance-removed: rc=%d\n", WIFI_AP_OBJECT, rc);
		return rc;
	}
	NOTICE("Subscribed to %s dm:instance-removed (AssociatedDevice) events\n", WIFI_AP_OBJECT);

	/* 2. Register ubus objects using shared implementations */
	rc = ubus_add_object(ubus_ctx, &wlssk_hotplug_object);
	if (rc) {
		ERROR("Failed to add ubus object 'wlssk.hotplug': %s\n", ubus_strerror(rc));
		return -1;
	}

	rc = ubus_add_object(ubus_ctx, &wlssk_service_object);
	if (rc) {
		ERROR("Failed to add ubus object 'wlssk.service': %s\n", ubus_strerror(rc));
		ubus_remove_object(ubus_ctx, &wlssk_hotplug_object);
		return -1;
	}

	NOTICE("NEO BDK ubus RPC services registered successfully (fd=%d)\n", ubus_ctx->sock.fd);
	return 0;
}

void wlssk_bus_services_deregister(void *bus_ctx)
{
	struct ubus_context *ubus_ctx = (struct ubus_context *)bus_ctx;

	if (ubus_ctx) {
		/* Remove ubus objects */
		ubus_remove_object(ubus_ctx, &wlssk_service_object);
		ubus_remove_object(ubus_ctx, &wlssk_hotplug_object);
	}

	/* amxb_bus handles automatic subscription removal on connection disconnect */
}
