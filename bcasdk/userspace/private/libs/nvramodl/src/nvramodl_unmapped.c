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
 * nvramodl_unmapped.c - Unmapped NVRAM storage handler
 *
 * Handles NVRAM variables that have no TR-181 mapping (neither normal
 * nor special). Stores them as a JSON blob in
 * Device.WiFi.X_BROADCOM_COM_UnmappedNvram on tr181-wifi via UBUS.
 *
 * This is the equivalent of wlmdm's Device.WiFi.X_BROADCOM_COM_WlNvram
 * parameter, but using JSON format instead of serialized name=value list.
 *
 * The nvxlate upper layer loads this once per commit and mutates the
 * resulting json_object in place for every staged nvram in that commit
 * (see nvc_list_get_from_jlist()/nvc_list_update_from_jlist()/
 * nvc_list_delete_from_jlist() in nvc.h) -- only load/save pay for a JSON
 * parse/serialize against the UBUS string.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nvramodl_unmapped.h"
#include "nvramodl_amxb.h"
#include "nvramodl.h"
#include "bcm_ulog.h"
#include "nvc.h"
#include "os_defs.h"

/*=============================================================================
 * Load / Save (UBUS string <-> parsed JSON object)
 *============================================================================*/

NvxlateRet nvramodl_unmapped_load(json_object **p_list)
{
    NvxlateRet ret;
    char *raw = NULL;

    if (p_list == NULL) {
        return NVXLATE_GENERIC_ERROR;
    }

    ret = nvramodl_amxb_get_param_alloc(NVRAMODL_UNMAPPED_OBJECT,
                                         NVRAMODL_UNMAPPED_PARAM,
                                         &raw);
    if (ret != NVXLATE_OK || raw == NULL || raw[0] == '\0') {
        /* No unmapped data yet (param unset or "") - start with an empty JSON object */
        free(raw);
        *p_list = json_object_new_object();
        return (*p_list != NULL) ? NVXLATE_OK : NVXLATE_GENERIC_ERROR;
    }

    *p_list = nvc_list_parse(raw);
    if (*p_list == NULL) {
        bcmuLog_error("%s: failed to parse unmapped list: %s", __FUNCTION__, raw);
        ret = NVXLATE_GENERIC_ERROR;
    }

    free(raw);
    return ret;
}

NvxlateRet nvramodl_unmapped_save(json_object *list)
{
    char *raw;
    NvxlateRet ret;

    if (list == NULL) {
        return NVXLATE_GENERIC_ERROR;
    }

    raw = nvc_list_object_to_string(list);
    if (raw == NULL) {
        return NVXLATE_GENERIC_ERROR;
    }

    ret = nvramodl_amxb_set_param(NVRAMODL_UNMAPPED_OBJECT,
                                   NVRAMODL_UNMAPPED_PARAM,
                                   raw);
    free(raw);
    return ret;
}

/*=============================================================================
 * In-memory NVC list operations
 *
 * These operate on the parsed JSON object managed by the nvxlate upper
 * layer, using the nvc_list_*_jlist API from the staged library.
 * The JSON format is: {"nvname1": "value1", "nvname2": "value2"}
 *============================================================================*/

NvxlateRet nvramodl_unmapped_get(json_object *list, const char *nvname,
                                  char *value, size_t size)
{
    UBOOL8 exist = FALSE;
    char *val = NULL;

    if (nvname == NULL || value == NULL || size == 0) {
        return NVXLATE_GENERIC_ERROR;
    }

    if (list == NULL) {
        return NVXLATE_NOT_FOUND;
    }

    val = nvc_list_get_from_jlist(list, nvname, &exist);

    if (exist) {
        if (val != NULL) {
            snprintf(value, size, "%s", val);
            free(val);
        } else {
            value[0] = '\0';
        }
        return NVXLATE_OK;
    }

    if (val != NULL) {
        free(val);
    }
    return NVXLATE_NOT_FOUND;
}

NvxlateRet nvramodl_unmapped_set(json_object *list, const char *nvname,
                                  const char *value)
{
    if (list == NULL || nvname == NULL || value == NULL) {
        return NVXLATE_GENERIC_ERROR;
    }

    nvc_list_update_from_jlist(list, nvname, value);
    return NVXLATE_OK;
}

NvxlateRet nvramodl_unmapped_unset(json_object *list, const char *nvname)
{
    if (list == NULL || nvname == NULL) {
        return NVXLATE_OK;
    }

    nvc_list_delete_from_jlist(list, nvname);
    return NVXLATE_OK;
}

NvxlateRet nvramodl_unmapped_foreach(nvxlate_foreach_func func, void *data)
{
    json_object *unmapped_list = NULL;
    NvxlateRet ret;

    if (func == NULL) {
        bcmuLog_error("%s: NULL callback function", __FUNCTION__);
        return NVXLATE_INVALID_PARAM;
    }

    ret = nvramodl_unmapped_load(&unmapped_list);
    if (ret != NVXLATE_OK) {
        bcmuLog_error("%s: Failed to load unmapped list", __FUNCTION__);
        return ret;
    }

    nvc_list_for_each_jlist(unmapped_list, func, data);

    json_object_put(unmapped_list);
    return NVXLATE_OK;
}
