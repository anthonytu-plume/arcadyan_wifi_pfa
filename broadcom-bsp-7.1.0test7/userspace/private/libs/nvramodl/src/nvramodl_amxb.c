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
 * nvramodl_amxb.c - Ambiorix bus context management
 *
 * Manages the Ambiorix (amxb) bus connection to communicate with
 * tr181-wifi via UBUS. Provides helper functions for reading and
 * writing TR-181 parameters.
 *
 * The tr181-wifi data model registers on UBUS without the "Device."
 * prefix (e.g. "WiFi.Radio.1." instead of "Device.WiFi.Radio.1.").
 * All public helpers in this module accept full TR-181 paths
 * (with "Device." prefix) and strip it before issuing UBUS calls.
 *
 * When libnvramodl runs inside the process that owns the WiFi data model
 * (e.g. wld for pwhm), the bus context reused from that process carries
 * its registered data model, and libamxb serves requests for objects in
 * it in-process instead of over UBUS; everything else still goes over
 * UBUS. Values read in-process keep their native types, so bools are
 * normalized to the "1"/"0" form they have when they come over UBUS.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <amxc/amxc.h>
#include <amxp/amxp_signal.h>
#include <amxp/amxp_slot.h>
#include <amxd/amxd_types.h>
#include <amxb/amxb.h>

#include "nvramodl_amxb.h"
#include "bcm_ulog.h"

/* UBUS socket URI */
#define NVRAMODL_UBUS_URI   "ubus:/var/run/ubus/ubus.sock"

/* UBUS backend shared library */
#define NVRAMODL_UBUS_BE    "/usr/bin/mods/amxb/mod-amxb-ubus.so"

/* UBUS request timeout in seconds */
#define NVRAMODL_UBUS_TIMEOUT  5

/* "Device." prefix that must be stripped for UBUS paths */
#define DEVICE_PREFIX       "Device."
#define DEVICE_PREFIX_LEN   7

/* Global bus context */
static amxb_bus_ctx_t *s_bus_ctx = NULL;
static int s_ctx_owned = 0;

/*=============================================================================
 * Internal helpers
 *============================================================================*/

/*
 * Strip the "Device." prefix from a TR-181 path.
 * Returns a pointer into the original string (no allocation).
 * If the path doesn't start with "Device.", returns it as-is.
 */
static const char *strip_device_prefix(const char *path)
{
    if (path != NULL && strncmp(path, DEVICE_PREFIX, DEVICE_PREFIX_LEN) == 0) {
        return path + DEVICE_PREFIX_LEN;
    }
    return path;
}

/*
 * Convert a parameter value to a heap-allocated string (caller frees).
 * Over UBUS a bool arrives as an int8 and converts to "1"/"0"; a value
 * read in-process is a real bool, which amxc would convert to
 * "true"/"false". Normalize to "1"/"0" so both paths agree with the
 * value mappers and with nvram consumers.
 */
static char *var_to_cstring(const amxc_var_t *var)
{
    if (amxc_var_type_of(var) == AMXC_VAR_ID_BOOL) {
        return strdup(amxc_var_constcast(bool, var) ? "1" : "0");
    }
    return amxc_var_dyncast(cstring_t, var);
}

/*=============================================================================
 * Init / Cleanup
 *============================================================================*/

NvxlateRet nvramodl_amxb_init(void)
{
    int rv;

    if (s_bus_ctx != NULL) {
        return NVXLATE_OK;
    }

    /*
     * If another component in this process (e.g. wlssk) already connected
     * to the same UBUS socket, reuse that context.  Having two separate
     * amxb_bus_ctx_t contexts on the same socket in one process breaks
     * Ambiorix event delivery for subscriptions. In an Ambiorix runtime
     * (e.g. wld) the reused context also carries the process's own data
     * model, which lets libamxb serve local objects in-process.
     */
    s_bus_ctx = amxb_find_uri(NVRAMODL_UBUS_URI);
    if (s_bus_ctx != NULL) {
        s_ctx_owned = 0;
        bcmuLog_notice("%s: Reusing existing UBUS connection", __FUNCTION__);
        return NVXLATE_OK;
    }

    rv = amxb_be_load(NVRAMODL_UBUS_BE);
    if (rv != 0) {
        bcmuLog_error("%s: amxb_be_load(%s) failed: %d",
                     __FUNCTION__, NVRAMODL_UBUS_BE, rv);
        return NVXLATE_GENERIC_ERROR;
    }

    rv = amxb_connect(&s_bus_ctx, NVRAMODL_UBUS_URI);
    if (rv != 0) {
        bcmuLog_error("%s: amxb_connect(%s) failed: %d",
                     __FUNCTION__, NVRAMODL_UBUS_URI, rv);
        amxb_be_remove_all();
        return NVXLATE_GENERIC_ERROR;
    }

    s_ctx_owned = 1;
    bcmuLog_notice("%s: Created new UBUS connection", __FUNCTION__);
    return NVXLATE_OK;
}

void nvramodl_amxb_cleanup(void)
{
    if (s_bus_ctx != NULL && s_ctx_owned) {
        amxb_free(&s_bus_ctx);
        bcmuLog_debug("%s: Disconnected from UBUS", __FUNCTION__);
    }
    s_bus_ctx = NULL;
    s_ctx_owned = 0;
}

/*=============================================================================
 * Parameter Read / Write Helpers
 *
 * amxb_get result structure for an object path "WiFi.Radio.1.":
 *
 *   [                                    <-- list (index 0)
 *     {                                  <-- htable
 *       "WiFi.Radio.1." = {              <-- object htable
 *         "Channel" = "6",
 *         "OperatingFrequencyBand" = "5GHz",
 *         ...
 *       }
 *     }
 *   ]
 *
 * To extract param "Channel":
 *   GETP_ARG(&result, "0.WiFi.Radio.1..Channel")
 * or navigate step by step.
 *============================================================================*/

NvxlateRet nvramodl_amxb_get_param(const char *object_path,
                                    const char *param_name,
                                    char *value, size_t size)
{
    int wlen;
    char *str_val = NULL;
    NvxlateRet ret;

    if (value == NULL || size == 0) {
        return NVXLATE_INVALID_PARAM;
    }

    ret = nvramodl_amxb_get_param_alloc(object_path, param_name, &str_val);
    if (ret != NVXLATE_OK) {
        bcmuLog_notice("%s: Failed to get param %s%s, ret=%d", __FUNCTION__,
                                              object_path, param_name, ret);
        return ret;
    }

    wlen = snprintf(value, size, "%s", str_val);
    if (wlen < 0 || wlen >= size) {
        bcmuLog_error("%s: Failed to copy %s", __FUNCTION__, str_val);
        ret = NVXLATE_GENERIC_ERROR;
    }
    free(str_val);

    return ret;
}

NvxlateRet nvramodl_amxb_get_param_alloc(const char *object_path,
                                          const char *param_name,
                                          char **p_value)
{
    NvxlateRet ret;
    const char *bus_path;
    char param_path[NVRAMODL_MAX_TR181_PATH];
    amxc_var_t result;
    amxc_var_t *obj_data;
    amxc_var_t *param_var;
    char *str_val;
    int rv;

    if (object_path == NULL || param_name == NULL || p_value == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    ret = nvramodl_amxb_init();
    if (ret != NVXLATE_OK)
    {
        bcmuLog_error("%s: Not connected to UBUS", __FUNCTION__);
        return ret;
    }

    bus_path = strip_device_prefix(object_path);

    rv = snprintf(param_path, sizeof(param_path), "%s%s", bus_path, param_name);
    if (rv < 0 || (size_t)rv >= sizeof(param_path)) {
        bcmuLog_error("%s: param path too long: %s%s",
                     __FUNCTION__, bus_path, param_name);
        return NVXLATE_GENERIC_ERROR;
    }

    amxc_var_init(&result);

    rv = amxb_get(s_bus_ctx, param_path, 0, &result, NVRAMODL_UBUS_TIMEOUT);
    if (rv != 0) {
        bcmuLog_notice("%s: amxb_get(%s) failed: %d",
                     __FUNCTION__, param_path, rv);
        amxc_var_clean(&result);
        return NVXLATE_NOT_FOUND;
    }

    obj_data = GETP_ARG(&result, "0");
    if (obj_data == NULL) {
        bcmuLog_debug("%s: Empty result for %s", __FUNCTION__, param_path);
        amxc_var_clean(&result);
        return NVXLATE_NOT_FOUND;
    }

    /* Try to get by exact path first */
    amxc_var_t *resolved_obj = GET_ARG(obj_data, bus_path);
    if (resolved_obj == NULL) {
        /* If a search path was used, the result key will be the resolved path.
         * Take the first object in the htable. */
        resolved_obj = amxc_var_get_first(obj_data);
    }

    if (resolved_obj == NULL) {
        bcmuLog_error("%s: Object %s not found in result", __FUNCTION__, bus_path);
        amxc_var_clean(&result);
        return NVXLATE_NOT_FOUND;
    }

    param_var = GET_ARG(resolved_obj, param_name);
    if (param_var == NULL) {
        bcmuLog_error("%s: Param %s not found in %s", __FUNCTION__, param_name, bus_path);
        amxc_var_clean(&result);
        return NVXLATE_NOT_FOUND;
    }

    str_val = var_to_cstring(param_var);
    if (str_val == NULL) {
        bcmuLog_error("%s: Failed to convert %s.%s to string",
                     __FUNCTION__, bus_path, param_name);
        amxc_var_clean(&result);
        return NVXLATE_GENERIC_ERROR;
    }

    bcmuLog_debug("%s: %s%s = %s", __FUNCTION__, bus_path, param_name, str_val);

    /* Transfer ownership of the dyncast string to the caller. */
    *p_value = str_val;

    amxc_var_clean(&result);
    return NVXLATE_OK;
}

NvxlateRet nvramodl_amxb_get_object(const char *object_path, int32_t depth, amxc_var_t *result)
{
    NvxlateRet ret;
    const char *bus_path;
    int rv;

    if (object_path == NULL || result == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    ret = nvramodl_amxb_init();
    if (ret != NVXLATE_OK) {
        bcmuLog_error("%s: Not connected to UBUS", __FUNCTION__);
        return ret;
    }

    bus_path = strip_device_prefix(object_path);

    amxc_var_init(result);

    rv = amxb_get(s_bus_ctx, bus_path, depth, result, NVRAMODL_UBUS_TIMEOUT);
    if (rv != 0) {
        /* Not an error: bracket-filter probes (e.g. "[Name=='%s']") routinely
         * "fail" when no instance matches, which is expected control flow
         * for callers doing existence checks. */
        bcmuLog_notice("%s: amxb_get(%s) failed: %d", __FUNCTION__, bus_path, rv);
        amxc_var_clean(result);
        return NVXLATE_NOT_FOUND;
    }

    return NVXLATE_OK;
}

NvxlateRet nvramodl_amxb_wildcard_param_foreach(const char *object_path,
                                                 const char *param_name,
                                                 nvramodl_amxb_wildcard_cb cb,
                                                 void *ctx)
{
    NvxlateRet ret;
    const char *bus_path;
    char param_path[NVRAMODL_MAX_TR181_PATH];
    amxc_var_t result;
    amxc_var_t *obj_data;
    int rv;

    if (object_path == NULL || param_name == NULL || cb == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    ret = nvramodl_amxb_init();
    if (ret != NVXLATE_OK) {
        bcmuLog_error("%s: Not connected to UBUS", __FUNCTION__);
        return ret;
    }

    bus_path = strip_device_prefix(object_path);

    rv = snprintf(param_path, sizeof(param_path), "%s%s", bus_path, param_name);
    if (rv < 0 || (size_t)rv >= sizeof(param_path)) {
        bcmuLog_error("%s: param path too long: %s%s",
                     __FUNCTION__, bus_path, param_name);
        return NVXLATE_GENERIC_ERROR;
    }

    amxc_var_init(&result);

    rv = amxb_get(s_bus_ctx, param_path, 0, &result, NVRAMODL_UBUS_TIMEOUT);
    if (rv != 0) {
        bcmuLog_notice("%s: amxb_get(%s) failed: %d",
                     __FUNCTION__, param_path, rv);
        amxc_var_clean(&result);
        return NVXLATE_NOT_FOUND;
    }

    obj_data = GETP_ARG(&result, "0");
    if (obj_data == NULL) {
        bcmuLog_debug("%s: Empty result for %s", __FUNCTION__, param_path);
        amxc_var_clean(&result);
        return NVXLATE_OK;
    }

    /*
     * obj_data is an htable with one entry per matched instance:
     *   { "WiFi.AccessPoint.1.Security." = { "KeyPassphrase" = "xxx" },
     *     "WiFi.AccessPoint.2.Security." = { "KeyPassphrase" = "yyy" }, ... }
     *
     * Iterate the htable, extract the parameter, and re-add the "Device."
     * prefix for the callback so it receives full TR-181 paths.
     */
    amxc_var_for_each(instance, obj_data) {
        const char *bus_instance_path = amxc_var_key(instance);
        amxc_var_t *param_var;
        char *str_val;
        char full_path[NVRAMODL_MAX_TR181_PATH];

        if (bus_instance_path == NULL) {
            continue;
        }

        param_var = GET_ARG(instance, param_name);
        if (param_var == NULL) {
            bcmuLog_debug("%s: Param %s not found in %s, skipping",
                         __FUNCTION__, param_name, bus_instance_path);
            continue;
        }

        str_val = var_to_cstring(param_var);
        if (str_val == NULL) {
            bcmuLog_error("%s: Failed to convert %s.%s to string",
                         __FUNCTION__, bus_instance_path, param_name);
            continue;
        }

        snprintf(full_path, sizeof(full_path), "%s%s",
                 DEVICE_PREFIX, bus_instance_path);

        cb(full_path, str_val, ctx);

        free(str_val);
    }

    amxc_var_clean(&result);
    return NVXLATE_OK;
}

NvxlateRet nvramodl_amxb_ubus_call(const char *ubus_object,
                                     const char *method,
                                     amxc_var_t *args,
                                     amxc_var_t *result)
{
    NvxlateRet ret;
    int rv;

    if (ubus_object == NULL || method == NULL || args == NULL || result == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    ret = nvramodl_amxb_init();
    if (ret != NVXLATE_OK) {
        bcmuLog_error("%s: Not connected to UBUS", __FUNCTION__);
        return ret;
    }

    rv = amxb_call(s_bus_ctx, ubus_object, method, args, result,
                   NVRAMODL_UBUS_TIMEOUT);
    if (rv != 0) {
        bcmuLog_error("%s: amxb_call(%s.%s) failed: %d",
                     __FUNCTION__, ubus_object, method, rv);
        return NVXLATE_GENERIC_ERROR;
    }

    return NVXLATE_OK;
}

NvxlateRet nvramodl_amxb_set_param(const char *object_path,
                                    const char *param_name,
                                    const char *value)
{
    NvxlateRet ret;
    const char *bus_path;
    amxc_var_t params;
    amxc_var_t result;
    int rv;

    if (object_path == NULL || param_name == NULL || value == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    /* Lazy init of amxb ubus client connection. */
    ret = nvramodl_amxb_init();
    if (ret != NVXLATE_OK)
    {
        bcmuLog_error("%s: Not connected to UBUS", __FUNCTION__);
        return ret;
    }

    bus_path = strip_device_prefix(object_path);

#ifdef NVRAMODL_DATAMODEL_OWNER_TR181WIFI
    /* Route WiFi parameters through the custom nvram_set_param method to
     * suppress restarts. This is a tr181-wifi specific RPC; pwhm has no
     * equivalent, so all sets fall through to the generic amxb_set() path
     * below. */
    if (strncmp(bus_path, "WiFi.", 5) == 0) {
        amxc_var_init(&params);
        amxc_var_init(&result);

        amxc_var_set_type(&params, AMXC_VAR_ID_HTABLE);
        amxc_var_add_key(cstring_t, &params, "obj", bus_path);
        amxc_var_add_key(cstring_t, &params, "param", param_name);
        amxc_var_add_key(cstring_t, &params, "value", value);

        ret = nvramodl_amxb_ubus_call("WiFi.", "nvram_set_param", &params, &result);

        amxc_var_clean(&params);
        amxc_var_clean(&result);

        if (ret != NVXLATE_OK) {
            bcmuLog_error("%s: nvram_set_param(%s%s=%s) failed: %d",
                         __FUNCTION__, bus_path, param_name, value, ret);
            return ret;
        }

        bcmuLog_debug("%s: %s%s = %s (nvram_set_param OK)", __FUNCTION__, bus_path, param_name, value);
        return NVXLATE_OK;
    }
#endif

    amxc_var_init(&params);
    amxc_var_init(&result);

    amxc_var_set_type(&params, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(cstring_t, &params, param_name, value);

    rv = amxb_set(s_bus_ctx, bus_path, &params, &result, NVRAMODL_UBUS_TIMEOUT);
    if (rv != 0) {
        bcmuLog_error("%s: amxb_set(%s%s=%s) failed: %d",
                     __FUNCTION__, bus_path, param_name, value, rv);
        amxc_var_clean(&params);
        amxc_var_clean(&result);
        return NVXLATE_GENERIC_ERROR;
    }

    bcmuLog_debug("%s: %s%s = %s (set OK)", __FUNCTION__, bus_path, param_name, value);

    amxc_var_clean(&params);
    amxc_var_clean(&result);
    return NVXLATE_OK;
}

NvxlateRet nvramodl_amxb_add_instance(const char *object_path,
                                      uint32_t index,
                                      const char *name,
                                      amxc_var_t *values,
                                      amxc_var_t *result)
{
    NvxlateRet ret;
    const char *bus_path;
    int rv;

    if (object_path == NULL || result == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    ret = nvramodl_amxb_init();
    if (ret != NVXLATE_OK) {
        bcmuLog_error("%s: Not connected to UBUS", __FUNCTION__);
        return ret;
    }

    bus_path = strip_device_prefix(object_path);

    amxc_var_init(result);

    rv = amxb_add(s_bus_ctx, bus_path, index, name, values, result, NVRAMODL_UBUS_TIMEOUT);
    if (rv != 0) {
        bcmuLog_error("%s: amxb_add(%s) failed: %d", __FUNCTION__, bus_path, rv);
        amxc_var_clean(result);
        return NVXLATE_GENERIC_ERROR;
    }

    return NVXLATE_OK;
}

NvxlateRet nvramodl_amxb_del_instance(const char *object_path,
                                      uint32_t index,
                                      const char *name)
{
    NvxlateRet ret;
    const char *bus_path;
    amxc_var_t result;
    int rv;

    if (object_path == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    ret = nvramodl_amxb_init();
    if (ret != NVXLATE_OK) {
        bcmuLog_error("%s: Not connected to UBUS", __FUNCTION__);
        return ret;
    }

    bus_path = strip_device_prefix(object_path);

    amxc_var_init(&result);

    rv = amxb_del(s_bus_ctx, bus_path, index, name, &result, NVRAMODL_UBUS_TIMEOUT);
    if (rv != 0) {
        bcmuLog_error("%s: amxb_del(%s) failed: %d", __FUNCTION__, bus_path, rv);
        amxc_var_clean(&result);
        return NVXLATE_GENERIC_ERROR;
    }

    amxc_var_clean(&result);
    return NVXLATE_OK;
}
