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

#ifndef __EVENT_NEO_BDK_H__
#define __EVENT_NEO_BDK_H__

#include <amxc/amxc.h>

/* WiFi.SSID subscriptions */
#define WIFI_SSID_OBJECT        "WiFi.SSID."
#define OBJECT_CHANGED_FILTER   "notification == \'dm:object-changed\'"

#define STATUS_UP   "Up"
#define STATUS_DOWN "Down"

/* WiFi.AccessPoint AssociatedDevice subscriptions */
#define WIFI_AP_OBJECT "WiFi.AccessPoint."
#define ASSOCDEV_ADDED_FILTER \
	"notification == 'dm:instance-added' && " \
	"path matches 'WiFi\\.AccessPoint\\.[0-9]+\\.AssociatedDevice\\.'"
#define ASSOCDEV_REMOVED_FILTER \
	"notification == 'dm:instance-removed' && " \
	"path matches 'WiFi\\.AccessPoint\\.[0-9]+\\.AssociatedDevice\\.'"

/* AssociatedDevice operation codes (mirror ACTIVE_ENTRY/INACTIVE_ENTRY from rut2_wifi.h) */
#define ASSOCDEV_OP_ACTIVE   1
#define ASSOCDEV_OP_INACTIVE 2

/**
 * @brief Event handler for WiFi SSID object change notifications
 *
 * Callback for dm:object-changed events on WiFi.SSID. objects.
 * Dispatches to specific handlers for Status and WlBrIndex changes.
 */
void wifi_ssid_event_handler(const char* const sig_name,
                             const amxc_var_t* const data,
                             void* const priv);

/**
 * @brief Event handler for WiFi AccessPoint AssociatedDevice instance events
 *
 * Callback for dm:instance-added and dm:instance-removed events on
 * WiFi.AccessPoint.{i}.AssociatedDevice. objects. Publishes
 * AP_CLIENT_ASSOC_CHANGED events to sys_directory.
 */
void wifi_ap_assocdev_event_handler(const char* const sig_name,
                                    const amxc_var_t* const data,
                                    void* const priv);

/**
 * @brief Publish Layer2 interface event for a given SSID object
 *
 * Queries the SSID object for Name, Status, and WlBrIndex, then
 * publishes a Layer2 interface event to sys_directory.
 *
 * @param path             Object path (e.g., "WiFi.SSID.1.")
 * @param status_override  If non-NULL, use instead of querying Status
 * @param brindex_override If >= 0, use instead of querying WlBrIndex
 */
void publish_ssid_layer2_event(const char* path,
                               const char* status_override,
                               int brindex_override);

#endif /* __EVENT_NEO_BDK_H__ */
