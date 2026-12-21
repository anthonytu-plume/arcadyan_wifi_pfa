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
 * nvramodl_unset.c - Unset list management
 *
 * Tracks NVRAM variables that have been explicitly unset via nvram_unset().
 * When a variable is in the unset list, nvxlate_get() returns NOT_FOUND
 * regardless of what the underlying TR-181 data model contains.
 *
 * Storage: Device.WiFi.X_BROADCOM_COM_UnsetList as JSON object:
 *   {"wl0_maclist": null, "wl1_wme": null}
 *
 * This is the equivalent of wlmdm's Device.WiFi.X_BROADCOM_COM_WlUnsetNvram.
 *
 * As with nvramodl_unmapped.c, the nvxlate upper layer loads this once per
 * commit and mutates the resulting json_object in place -- only load/save
 * pay for a JSON parse/serialize against the UBUS string.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "nvramodl_unset.h"
#include "nvramodl_amxb.h"
#include "nvramodl.h"
#include "bcm_ulog.h"
#include "nvc.h"
#include "os_defs.h"

/*=============================================================================
 * Load / Save (UBUS string <-> parsed JSON object)
 *============================================================================*/

NvxlateRet nvramodl_unset_load(json_object **p_list)
{
    NvxlateRet ret;
    char *raw = NULL;

    if (p_list == NULL) {
        bcmuLog_error("nvramodl_unset_load: NULL list pointer");
        return NVXLATE_INVALID_PARAM;
    }

    ret = nvramodl_amxb_get_param_alloc(NVRAMODL_UNSET_OBJECT,
                                         NVRAMODL_UNSET_PARAM,
                                         &raw);
    if (ret != NVXLATE_OK || raw == NULL || raw[0] == '\0') {
        /* No unset list yet (param unset or "") - start with an empty JSON object */
        free(raw);
        *p_list = json_object_new_object();
        return (*p_list != NULL) ? NVXLATE_OK : NVXLATE_GENERIC_ERROR;
    }

    *p_list = nvc_list_parse(raw);
    if (*p_list == NULL) {
        bcmuLog_error("%s: failed to parse unset list: %s", __FUNCTION__, raw);
        ret = NVXLATE_GENERIC_ERROR;
    }

    free(raw);
    return ret;
}

NvxlateRet nvramodl_unset_save(json_object *list)
{
    char *raw;
    NvxlateRet ret;

    if (list == NULL) {
        bcmuLog_error("nvramodl_unset_save: NULL list pointer");
        return NVXLATE_INVALID_PARAM;
    }

    raw = nvc_list_object_to_string(list);
    if (raw == NULL) {
        return NVXLATE_GENERIC_ERROR;
    }

    ret = nvramodl_amxb_set_param(NVRAMODL_UNSET_OBJECT,
                                   NVRAMODL_UNSET_PARAM,
                                   raw);
    free(raw);
    return ret;
}

/*=============================================================================
 * In-memory NVC list operations
 *
 * These operate on the parsed JSON object managed by the nvxlate upper
 * layer, using the nvc_list_*_jlist API from the staged library.
 * The JSON format is: {"nvname1": null, "nvname2": null}
 *============================================================================*/

NvxlateRet nvramodl_unset_get(json_object *list, const char *nvname)
{
    UBOOL8 exist = FALSE;
    char *val = NULL;

    if (list == NULL || nvname == NULL) {
        bcmuLog_error("nvramodl_unset_get: NULL list or nvname pointer");
        return NVXLATE_INVALID_PARAM;
    }

    val = nvc_list_get_from_jlist(list, nvname, &exist);
    if (val != NULL) {
        free(val);
    }

    return exist ? NVXLATE_OK : NVXLATE_NOT_FOUND;
}

NvxlateRet nvramodl_unset_add(json_object *list, const char *nvname)
{
    if (list == NULL || nvname == NULL) {
        bcmuLog_error("nvramodl_unset_add: NULL list or nvname pointer");
        return NVXLATE_INVALID_PARAM;
    }

    nvc_list_update_from_jlist(list, nvname, NULL);
    return NVXLATE_OK;
}

NvxlateRet nvramodl_unset_del(json_object *list, const char *nvname)
{
    if (list == NULL || nvname == NULL) {
        bcmuLog_error("nvramodl_unset_del: NULL list or nvname pointer");
        return NVXLATE_INVALID_PARAM;
    }

    nvc_list_delete_from_jlist(list, nvname);
    return NVXLATE_OK;
}

