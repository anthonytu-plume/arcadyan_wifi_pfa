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

#ifndef __AMXB_BUS_H__
#define __AMXB_BUS_H__

#include <amxc/amxc.h>
#include <amxp/amxp.h>
#include <amxd/amxd_dm.h>

/**
 * @brief Callback function type for event subscriptions
 *
 * This callback is invoked when a subscribed event is received from
 * a remote data model. The callback signature matches the amxp_slot_fn_t
 * type required by the Ambiorix bus subscription API.
 *
 * @param sig_name  The signal name or subscribed object path
 * @param data      Event data containing notification details:
 *                  - "path": Object path (indexed, e.g., "WiFi.SSID.1.")
 *                  - "notification": Event type (e.g., "dm:object-changed")
 *                  - "parameters": For object-changed, hash of {param: {from, to}}
 *                  - "index", "name": For instance-added/removed events
 * @param priv      Private data pointer passed during subscription
 */
typedef void (*cb_event_t)(const char* const sig_name,
                           const amxc_var_t* const data,
                           void* const priv);

/**
 * @brief Connect to the Ambiorix bus
 *
 * Loads the configured/default backend and connects to the bus using the configured/default URI.
 * On success, the file descriptor of the connection is returned. This fd can be used in an event
 * loop to detect when data is available on the bus.
 *
 * @return 0 on success, negative error code on failure
 *         -1: Failed to load backend
 *         -2: Failed to connect to bus
 *         -3: Failed to get file descriptor
 */
int amxb_bus_connect(void);

/**
 * @brief Disconnect from the Ambiorix bus
 *
 * Disconnects from the bus and frees the connection context.
 *
 * @return 0 on success, negative error code on failure
 */
int amxb_bus_disconnect(void);

/**
 * @brief Get the connection file descriptor
 *
 * Returns the file descriptor of the current bus connection.
 *
 * @return File descriptor, or -1 if not connected
 */
int amxb_bus_get_fd(void);

/**
 * @brief Get the bus context pointer
 *
 * Returns the internal bus context pointer. This can be passed to
 * nvramodl_set_bus_ctx() to share the connection with nvramodl,
 * avoiding conflicts between multiple UBUS connections in the same process.
 *
 * @return Bus context pointer (amxb_bus_ctx_t*), or NULL if not connected
 */
void* amxb_bus_get_ctx(void);

/**
 * @brief Register the data model to the Ambiorix bus
 *
 * Registers the data model to the bus.
 *
 * @param dm The data model to register
 * @return 0 on success, negative error code on failure
 */
int amxb_bus_register_dm(amxd_dm_t* dm);

/**
 * @brief Get object/parameter values from the bus
 *
 * Uses the internal bus context to retrieve values for the given path.
 *
 * @param fullpath Full path to the object/parameter
 * @param result Variable to store the result
 * @return 0 on success, negative error code on failure
 */
int amxb_bus_get(const char* fullpath, amxc_var_t* result);

/**
 * @brief Describe an object path to get parameter metadata
 *
 * Uses the internal bus context to describe the object at the given path,
 * returning parameter type information and other metadata.
 *
 * @param fullpath Full path to the object
 * @param result Variable to store the description result
 * @return 0 on success, negative error code on failure
 */
int amxb_bus_describe(const char* fullpath, amxc_var_t* result);

/**
 * @brief Read and process incoming bus messages
 *
 * Should be called when the bus file descriptor has data available.
 * This function reads incoming messages and dispatches them to the
 * appropriate method handlers.
 *
 * @return 0 on success, negative error code on failure
 */
int amxb_bus_read(void);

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
                       void* priv);

#endif /* __AMXB_BUS_H__ */
