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

#ifndef __BUS_SRV_COMMON_H__
#define __BUS_SRV_COMMON_H__

#include <libubus.h>
#include <libubox/blobmsg_json.h>

/**
 * Common bus service definitions and handlers for wlssk
 * Shared between bcmsmesh and neo bdk builds
 */

/* Policy for hotplug notify method arguments */
enum {
	WLSSK_HOTPLUG_IFNAME,
	WLSSK_HOTPLUG_ACTION,
	__WLSSK_HOTPLUG_MAX
};

extern const struct blobmsg_policy wlssk_hotplug_policy[__WLSSK_HOTPLUG_MAX];

/* ubus method handlers - implemented in bus_srv_common.c */
extern int wlssk_ubus_hotplug_notify_handler(struct ubus_context *ctx,
                                             struct ubus_object *obj,
                                             struct ubus_request_data *req,
                                             const char *method,
                                             struct blob_attr *msg);

extern int wlssk_ubus_service_restart_handler(struct ubus_context *ctx,
                                              struct ubus_object *obj,
                                              struct ubus_request_data *req,
                                              const char *method,
                                              struct blob_attr *msg);

void wlssk_bus_srv_cancel_pending_restart(void);

/* ubus object definitions */
extern const struct ubus_method wlssk_hotplug_methods[];
extern const struct ubus_method wlssk_service_methods[];

extern struct ubus_object_type wlssk_hotplug_object_type;
extern struct ubus_object_type wlssk_service_object_type;

extern struct ubus_object wlssk_hotplug_object;
extern struct ubus_object wlssk_service_object;

#endif /* __BUS_SRV_COMMON_H__ */
