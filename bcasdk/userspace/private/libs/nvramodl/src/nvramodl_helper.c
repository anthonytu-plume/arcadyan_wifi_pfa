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
 * nvramodl_helper.c - Helper functions for nvramodl
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <amxc/amxc.h>
#include <bcm_ulog.h>

#include "nvramodl_helper.h"
#include "nvramodl_amxb.h"

#if defined(BUILD_NEO_BDK)
#define OGF_LOCAL_MDM_ONLY 0x0004
#endif

typedef struct {
    unsigned int radioNumberOfEntries;
    unsigned int SSIDNumberOfEntries;
    unsigned int accessPointNumberOfEntries;
    unsigned int endPointNumberOfEntries;
} NvramodlWifiObj;

static NvramodlWifiObj local_wifi_obj = {0};
static bool local_obj_cached = false;

static void _cache_wifi_obj_counts(void)
{
    amxc_var_t result;
    NvxlateRet ret;
    static const struct {
        const char *name;
        unsigned int *target;
    } param_map[] = {
        { "RadioNumberOfEntries", &local_wifi_obj.radioNumberOfEntries },
        { "SSIDNumberOfEntries", &local_wifi_obj.SSIDNumberOfEntries },
        { "AccessPointNumberOfEntries", &local_wifi_obj.accessPointNumberOfEntries },
        { "EndPointNumberOfEntries", &local_wifi_obj.endPointNumberOfEntries }
    };

    if (local_obj_cached) {
        return;
    }

    memset(&local_wifi_obj, 0, sizeof(local_wifi_obj));

    /* Fetch the Device.WiFi. object with depth=0 (no subtrees) */
    ret = nvramodl_amxb_get_object("Device.WiFi.", 0, &result);
    if (ret == NVXLATE_OK) {
        amxc_var_t *obj_data = GETP_ARG(&result, "0");
        if (obj_data) {
            obj_data = GET_ARG(obj_data, "WiFi.");
        }

        if (obj_data) {
            size_t i;
            for (i = 0; i < sizeof(param_map) / sizeof(param_map[0]); i++) {
                amxc_var_t *param_var = GET_ARG(obj_data, param_map[i].name);
                if (param_var) {
                    *(param_map[i].target) = amxc_var_dyncast(uint32_t, param_var);
                } else {
                    bcmuLog_error("Failed to get %s", param_map[i].name);
                }
            }
            local_obj_cached = true;
        } else {
            bcmuLog_error("Failed to find WiFi. object in result");
        }
        amxc_var_clean(&result);
    } else {
        bcmuLog_error("Failed to get WiFi object");
    }
}

void nvramodl_instance_build_path(const char *tr181_object, int instance,
                                   char *path, size_t path_size)
{
    const char *placeholder = strstr(tr181_object, ".{i}");
    if (placeholder != NULL) {
        size_t prefix_len = (size_t)(placeholder - tr181_object);
        const char *suffix = placeholder + 4;  /* skip ".{i}" */
        if (suffix[0] != '\0') {
            /* There is a suffix after {i}, e.g. ".Security" */
            snprintf(path, path_size, "%.*s.%d%s.",
                     (int)prefix_len, tr181_object, instance, suffix);
        } else {
            /* {i} is at the end */
            snprintf(path, path_size, "%.*s.%d.",
                     (int)prefix_len, tr181_object, instance);
        }
    } else {
        snprintf(path, path_size, "%s.%d.", tr181_object, instance);
    }
}

int nvramodl_instance_extract_number(const char *tr181_object,
                                      const char *instance_path)
{
    const char *placeholder;
    size_t prefix_len;
    int instance = -1;

    if (tr181_object == NULL || instance_path == NULL) {
        return -1;
    }

    placeholder = strstr(tr181_object, ".{i}");
    if (placeholder == NULL) {
        return -1;
    }

    /* prefix_len covers everything up to and including the dot before {i}:
     * "Device.WiFi.Radio" for template "Device.WiFi.Radio.{i}" */
    prefix_len = (size_t)(placeholder - tr181_object);

    /* Verify the resolved path starts with the same prefix + "." */
    if (strncmp(instance_path, tr181_object, prefix_len) != 0) {
        return -1;
    }
    if (instance_path[prefix_len] != '.') {
        return -1;
    }

    if (sscanf(instance_path + prefix_len + 1, "%d", &instance) != 1) {
        return -1;
    }

    return instance;
}

int nvramodl_get_num_radio_instances(void)
{
    _cache_wifi_obj_counts();
    bcmuLog_debug("Got %u radio instances", local_wifi_obj.radioNumberOfEntries);
    return (int)local_wifi_obj.radioNumberOfEntries;
}

#if defined(BUILD_NEO_BDK)
NvxlateRet nvramodl_query_md_parameter(const char *comp, const char *fullpath, char *value, size_t size)
{
    amxc_var_t args;
    amxc_var_t result;
    amxc_var_t *fullpath_array;
    amxc_var_t *param_array;
    amxc_var_t *param_obj;
    amxc_var_t *val_obj;
    char *str_val;
    NvxlateRet ret = NVXLATE_GENERIC_ERROR;

    if (comp == NULL || fullpath == NULL || value == NULL || size == 0) {
        return NVXLATE_INVALID_PARAM;
    }

    amxc_var_init(&args);
    amxc_var_init(&result);
    amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);

    fullpath_array = amxc_var_add_key(amxc_llist_t, &args, "fullpath_array", NULL);
    amxc_var_add(cstring_t, fullpath_array, fullpath);

    amxc_var_add_key(bool, &args, "nextlevel", false);
    amxc_var_add_key(int32_t, &args, "flags", OGF_LOCAL_MDM_ONLY);

    ret = nvramodl_amxb_ubus_call(comp, "getParameterValues", &args, &result);
    if (ret != NVXLATE_OK) {
        bcmuLog_debug("%s: getParameterValues failed for %s", __FUNCTION__, fullpath);
        goto out;
    }

    /*
     * amxb_call result structure:
     *   [ { "fullpath_type_value_profile_writable_isPassword_array": [
     *         { "fullpath": "...", "type": "...", "value": "..." ... }
     *       ]
     *   } ]
     */
    param_array = GETP_ARG(&result, "0.fullpath_type_value_profile_writable_isPassword_array");
    if (param_array == NULL) {
        bcmuLog_error("%s: Missing parameter array in response for %s", __FUNCTION__, fullpath);
        ret = NVXLATE_GENERIC_ERROR;
        goto out;
    }

    param_obj = amxc_var_get_first(param_array);
    if (param_obj == NULL) {
        bcmuLog_error("%s: Parameter array is empty for %s", __FUNCTION__, fullpath);
        ret = NVXLATE_NOT_FOUND;
        goto out;
    }

    val_obj = GET_ARG(param_obj, "value");
    if (val_obj == NULL) {
        bcmuLog_error("%s: Value missing in parameter object for %s", __FUNCTION__, fullpath);
        ret = NVXLATE_GENERIC_ERROR;
        goto out;
    }

    str_val = amxc_var_dyncast(cstring_t, val_obj);
    if (str_val != NULL) {
        snprintf(value, size, "%s", str_val);
        free(str_val);
    } else {
        value[0] = '\0';
    }

    ret = NVXLATE_OK;

out:
    amxc_var_clean(&args);
    amxc_var_clean(&result);
    return ret;
}
#endif
