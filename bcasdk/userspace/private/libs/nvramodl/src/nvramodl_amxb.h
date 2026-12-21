/*
 * Copyright (c) 2026 Broadcom Corporation
 * All Rights Reserved
 *
 *<:label-BRCM:2026:proprietary:standard
 *
 * This program is the proprietary software of Broadcom and/or its
 * licensors, and may only be used, duplicated, modified or distributed pursuant
 * to the terms and conditions of a separate, written license agreement executed
 * between you and Broadcom (an "Authorized License").  Except as set forth in
 * an Authorized License, Broadcom grants no license (express or implied), right
 * to use, or waiver of any kind with respect to the Software, and Broadcom
 * expressly reserves all rights in and to the Software and all intellectual
 * property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 * NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 * BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 *    constitutes the valuable trade secrets of Broadcom, and you shall use
 *    all reasonable efforts to protect the confidentiality thereof, and to
 *    use this information only in connection with your use of Broadcom
 *    integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *    PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *    LIMITED REMEDY.
 *:>
 *
 * nvramodl_amxb.h - Ambiorix bus context management
 *
 * This module manages the Ambiorix (amxb) bus connection used to
 * communicate with tr181-wifi via UBUS. It provides helper functions
 * for reading and writing TR-181 parameters.
 *
 * Callers pass full TR-181 paths (e.g. "Device.WiFi.Radio.1.");
 * the "Device." prefix is stripped internally before UBUS calls,
 * since tr181-wifi registers its data model without that prefix.
 */

#ifndef __NVRAMODL_AMXB_H__
#define __NVRAMODL_AMXB_H__

#include <nvxlate/nvxlate_ret.h>
#include <amxc/amxc.h>

/* Maximum TR-181 path length (object path + parameter name) */
#define NVRAMODL_MAX_TR181_PATH 256

/**
 * Initialize the Ambiorix bus connection.
 *
 * Loads the UBUS backend module and connects to the UBUS socket.
 * Must be called before any amxb_get/set operations.
 *
 * @return NVXLATE_OK on success, error code otherwise
 */
NvxlateRet nvramodl_amxb_init(void);

/**
 * Cleanup the Ambiorix bus connection.
 *
 * Disconnects from UBUS and unloads the backend module.
 */
void nvramodl_amxb_cleanup(void);

/**
 * Read a single parameter from a TR-181 object via UBUS.
 *
 * @param object_path  TR-181 object path with trailing dot (e.g., "Device.WiFi.SSID.1.")
 * @param param_name   Parameter name (e.g., "SSID")
 * @param value        Output buffer for the parameter value
 * @param size         Size of the output buffer
 * @return NVXLATE_OK on success, NVXLATE_NOT_FOUND if parameter doesn't exist,
 *         error code otherwise
 */
NvxlateRet nvramodl_amxb_get_param(const char *object_path,
                                    const char *param_name,
                                    char *value, size_t size);

/**
 * Read a single parameter from a TR-181 object via UBUS.
 * Returns a heap-allocated string that the caller must free().
 *
 * @param object_path  TR-181 object path with trailing dot (e.g., "Device.WiFi.")
 * @param param_name   Parameter name (e.g., "X_BROADCOM_COM_WlNvram")
 * @param p_value      Output pointer; on success, set to a malloc'd string
 * @return NVXLATE_OK on success, NVXLATE_NOT_FOUND if parameter doesn't exist,
 *         error code otherwise
 */
NvxlateRet nvramodl_amxb_get_param_alloc(const char *object_path,
                                          const char *param_name,
                                          char **p_value);

/**
 * Read an entire TR-181 object via UBUS.
 *
 * @param object_path  TR-181 object path (e.g., "Device.WiFi.")
 * @param depth        Depth of the query (0 means just the object itself, no children)
 * @param result       Output amxc_var_t which will contain the result. Caller must amxc_var_clean it.
 * @return NVXLATE_OK on success, error code otherwise
 */
NvxlateRet nvramodl_amxb_get_object(const char *object_path, int32_t depth, amxc_var_t *result);

/**
 * Write a single parameter to a TR-181 object via UBUS.
 *
 * @param object_path  TR-181 object path with trailing dot (e.g., "Device.WiFi.Radio.1.")
 * @param param_name   Parameter name (e.g., "Channel")
 * @param value        Value to set (as string)
 * @return NVXLATE_OK on success, error code otherwise
 */
NvxlateRet nvramodl_amxb_set_param(const char *object_path,
                                    const char *param_name,
                                    const char *value);

/**
 * Callback for nvramodl_amxb_wildcard_param_foreach().
 *
 * Called once for each instance that matches the wildcard query.
 *
 * @param instance_path  Resolved object path with "Device." prefix
 *                       (e.g., "Device.WiFi.AccessPoint.3.Security.")
 * @param value          Parameter value as a string
 * @param ctx            Caller-provided context
 */
typedef void (*nvramodl_amxb_wildcard_cb)(const char *instance_path,
                                           const char *value,
                                           void *ctx);

/**
 * Retrieve a parameter from all instances matching a wildcard object path,
 * calling a callback for each result.
 *
 * The object_path must contain a wildcard "*" where the instance number
 * would be (e.g., "Device.WiFi.AccessPoint.*.Security.").
 *
 * @param object_path  TR-181 object path with wildcard and trailing dot
 * @param param_name   Parameter name (e.g., "KeyPassphrase")
 * @param cb           Callback invoked for each matching instance
 * @param ctx          Opaque context passed to cb
 * @return NVXLATE_OK on success, error code otherwise
 */
NvxlateRet nvramodl_amxb_wildcard_param_foreach(const char *object_path,
                                                 const char *param_name,
                                                 nvramodl_amxb_wildcard_cb cb,
                                                 void *ctx);

/**
 * Invoke an arbitrary UBUS method on a named UBUS object.
 *
 * Unlike the get/set helpers (which target Ambiorix data model objects and
 * strip the "Device." prefix), this function passes the object name and
 * method directly to amxb_call().  Use it for non-data-model UBUS services
 * such as sys_directory.
 *
 * @param ubus_object  UBUS object name (e.g., "sys_directory")
 * @param method       Method name (e.g., "queryEventStatus")
 * @param args         Input arguments (amxc_var_t htable, caller-owned)
 * @param result       Output result (amxc_var_t, caller must clean)
 * @return NVXLATE_OK on success, error code otherwise
 */
NvxlateRet nvramodl_amxb_ubus_call(const char *ubus_object,
                                     const char *method,
                                     amxc_var_t *args,
                                     amxc_var_t *result);

/**
 * Add a new instance to a TR-181 multi-instance object via UBUS.
 *
 * @param object_path  TR-181 object path (e.g., "Device.WiFi.X_BROADCOM_COM_WBD.MBSS.")
 * @param index        The requested index (0 for auto-assign)
 * @param name         The alias name (can be NULL)
 * @param values       Initial parameter values (can be NULL)
 * @param result       Output amxc_var_t which will contain the result. Caller must clean.
 * @return NVXLATE_OK on success, error code otherwise
 */
NvxlateRet nvramodl_amxb_add_instance(const char *object_path,
                                      uint32_t index,
                                      const char *name,
                                      amxc_var_t *values,
                                      amxc_var_t *result);

/**
 * Delete an instance from a TR-181 multi-instance object via UBUS.
 *
 * @param object_path  TR-181 object path (e.g., "Device.WiFi.X_BROADCOM_COM_WBD.MBSS.")
 * @param index        The index to delete
 * @param name         The alias name to delete
 * @return NVXLATE_OK on success, error code otherwise
 */
NvxlateRet nvramodl_amxb_del_instance(const char *object_path,
                                      uint32_t index,
                                      const char *name);

#endif /* __NVRAMODL_AMXB_H__ */
