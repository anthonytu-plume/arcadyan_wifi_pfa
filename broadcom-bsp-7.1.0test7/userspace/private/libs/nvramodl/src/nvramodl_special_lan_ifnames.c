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
 * nvramodl_special_lan_ifnames.c - Special handlers for lan_ifname / lan_ifnames
 *
 * Resolves bridge names and children interfaces through the
 * NvramodlBridgeOps abstraction (nvramodl_bridge.h), so this file is
 * identical whether the backing bridge topology comes from Neo BDK's
 * sys_directory or prplOS's TR-181 Bridging data model.
 *
 * All callers (wifi_md, wlssk, httpd, ...) get the same uniform flow:
 *   nvram_get/set -> nvramodl -> NvramodlBridgeOps -> backend transport
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <net/if.h>

#include <amxc/amxc.h>
#include <nvxlate/nvxlate_nvn.h>

#include "nvramodl_special_lan_ifnames.h"
#include "nvramodl_bridge.h"
#include "nvramodl.h"
#include "bcm_ulog.h"

/*=============================================================================
 * Internal helpers: interface list manipulation
 *
 * Ported from wlmdm's tr181_special.c valueStringToIntfNameArray(),
 * isInIntfNameArray(), compareIntfNameArray().
 *============================================================================*/

/*
 * Parse a space-separated interface list into a NULL-terminated array of
 * pointers into the (modified) input buffer.  Caller must free the returned
 * array but NOT the individual strings (they point into 'buf').
 */
static char **value_to_intf_array(char *buf)
{
    char *saveptr = NULL;
    unsigned int len, max, i;
    char **arr;

    len = (unsigned int)strlen(buf);
    max = len / 3 + 2;
    arr = calloc(1, max * sizeof(char *));
    if (arr == NULL)
        return NULL;

    arr[0] = strtok_r(buf, " ", &saveptr);
    if (arr[0] != NULL) {
        i = 1;
        while ((arr[i] = strtok_r(NULL, " ", &saveptr)) != NULL)
            i++;
    }

    return arr;
}

static int is_in_intf_array(const char *name, const char **arr)
{
    unsigned int i;
    for (i = 0; arr[i] != NULL; i++) {
        if (strcmp(name, arr[i]) == 0)
            return 1;
    }
    return 0;
}

/*=============================================================================
 * Public handlers: lan_ifname (singular — bridge name, read-only)
 *============================================================================*/

NvxlateRet nvramodl_special_lan_ifname_get(const char *nvname,
                                            char *value, size_t size)
{
    int bi;
    char br_name[NVRAMODL_MAX_IFNAME_LEN] = {0};
    NvxlateRet ret;
    const NvramodlBridgeOps *ops = nvramodl_bridge_get_ops();

    if (value == NULL || size == 0)
        return NVXLATE_INVALID_PARAM;

    memset(value, 0, size);

    if (nvxlate_nvn_parse_lan_bridge_index(nvname, "lan", "_ifname", &bi) != NVXLATE_OK) {
        bcmuLog_error("%s: Failed to parse bridge index from: %s",
                     __FUNCTION__, nvname);
        return NVXLATE_INVALID_PARAM;
    }
    if (!ops->index_valid(bi)) {
        bcmuLog_error("%s: Bridge index %d out of bounds (max %d)",
                     __FUNCTION__, bi, ops->num_instances());
        return NVXLATE_INVALID_PARAM;
    }

    ret = ops->query_name(bi, br_name, sizeof(br_name));
    if (ret != NVXLATE_OK)
        /* NVXLATE_OK (not NOT_FOUND): this variable is exclusively owned by
         * this special handler, so NOT_FOUND would make the nvxlate dispatcher
         * fall through to mapped/unmapped storage lookups instead of stopping
         * here with an empty value. */
        return NVXLATE_OK;

    if (if_nametoindex(br_name) == 0) {
        bcmuLog_debug("%s: Bridge %s not present on system", __FUNCTION__, br_name);
        return NVXLATE_OK;
    }

    snprintf(value, size, "%s", br_name);
    return NVXLATE_OK;
}

NvxlateRet nvramodl_special_lan_ifname_foreach(nvxlate_foreach_func cb,
                                                void *data)
{
    char nvname[64];
    char br_name[NVRAMODL_MAX_IFNAME_LEN];
    int bi;
    const NvramodlBridgeOps *ops = nvramodl_bridge_get_ops();

    for (bi = 0; bi < ops->num_instances(); bi++) {
        if (ops->query_name(bi, br_name, sizeof(br_name)) != NVXLATE_OK)
            continue;

        if (if_nametoindex(br_name) == 0)
            continue;

        if (bi == 0)
            snprintf(nvname, sizeof(nvname), "lan_ifname");
        else
            snprintf(nvname, sizeof(nvname), "lan%d_ifname", bi);

        if (cb(nvname, br_name, data) != 0)
            break;
    }

    return NVXLATE_OK;
}

/*=============================================================================
 * Public handlers: lan_ifnames (plural — bridge children, read/write)
 *============================================================================*/

NvxlateRet nvramodl_special_lan_ifnames_get(const char *nvname,
                                             char *value, size_t size)
{
    int bi;
    char br_name[NVRAMODL_MAX_IFNAME_LEN] = {0};
    char children[NVXLATE_MAX_NVVALUE_SIZE] = {0};
    NvxlateRet ret;
    const NvramodlBridgeOps *ops = nvramodl_bridge_get_ops();

    if (value == NULL || size == 0)
        return NVXLATE_INVALID_PARAM;

    memset(value, 0, size);

    if (nvxlate_nvn_parse_lan_bridge_index(nvname, "lan", "_ifnames", &bi) != NVXLATE_OK) {
        bcmuLog_error("%s: Failed to parse bridge index from: %s",
                     __FUNCTION__, nvname);
        return NVXLATE_INVALID_PARAM;
    }
    if (!ops->index_valid(bi)) {
        bcmuLog_error("%s: Bridge index %d out of bounds (max %d)",
                     __FUNCTION__, bi, ops->num_instances());
        return NVXLATE_INVALID_PARAM;
    }

    ret = ops->query_name(bi, br_name, sizeof(br_name));
    if (ret != NVXLATE_OK) {
        bcmuLog_debug("%s: Can't get bridge name for index %d", __FUNCTION__, bi);
        return NVXLATE_OK;
    }

    if (if_nametoindex(br_name) == 0) {
        bcmuLog_debug("%s: Bridge %s not present on system", __FUNCTION__, br_name);
        return NVXLATE_OK;
    }

    ret = ops->query_children(bi, children, sizeof(children));
    if (ret != NVXLATE_OK) {
        bcmuLog_debug("%s: Can't get children for %s", __FUNCTION__, br_name);
        return NVXLATE_OK;
    }

    snprintf(value, size, "%s", children);
    return NVXLATE_OK;
}

/*
 * Diff current vs requested wifi interface sets and update the SSID-to-
 * bridge assignment accordingly.  Interfaces added to the bridge get
 * moved into it; interfaces removed get detached (bi = -1).  A backend
 * with no live write mechanism (e.g. prplOS today) returns
 * NVXLATE_NOT_IMPLEMENTED per interface; that's logged and the loop keeps
 * going rather than aborting, matching this handler's existing top-level
 * "always return OK" contract.
 */
static void apply_intf_delta(char **curr_arr, char **req_arr, int bi)
{
    unsigned int i;
    const NvramodlBridgeOps *ops = nvramodl_bridge_get_ops();
    NvxlateRet ret;

    for (i = 0; req_arr[i] != NULL; i++) {
        if (strncmp(req_arr[i], "wl", 2) != 0)
            continue;
        if (!is_in_intf_array(req_arr[i], (const char **)curr_arr)) {
            bcmuLog_notice("%s: Moving %s into bridge %d",
                          __FUNCTION__, req_arr[i], bi);
            ret = ops->set_ssid_bridge_by_ifname(req_arr[i], bi);
            if (ret != NVXLATE_OK) {
                bcmuLog_notice("%s: Could not move %s into bridge %d (ret=%d)",
                              __FUNCTION__, req_arr[i], bi, ret);
            }
        }
    }

    for (i = 0; curr_arr[i] != NULL; i++) {
        if (strncmp(curr_arr[i], "wl", 2) != 0)
            continue;
        if (!is_in_intf_array(curr_arr[i], (const char **)req_arr)) {
            bcmuLog_notice("%s: Moving %s out of bridge %d",
                          __FUNCTION__, curr_arr[i], bi);
            ret = ops->set_ssid_bridge_by_ifname(curr_arr[i], -1);
            if (ret != NVXLATE_OK) {
                bcmuLog_notice("%s: Could not move %s out of bridge %d (ret=%d)",
                              __FUNCTION__, curr_arr[i], bi, ret);
            }
        }
    }
}

NvxlateRet nvramodl_special_lan_ifnames_set(const char *nvname,
                                             const char *value)
{
    int bi;
    char curr_children[NVXLATE_MAX_NVVALUE_SIZE] = {0};
    char req_buf[NVXLATE_MAX_NVVALUE_SIZE] = {0};
    char **curr_arr = NULL;
    char **req_arr = NULL;
    NvxlateRet ret;
    const NvramodlBridgeOps *ops = nvramodl_bridge_get_ops();

    if (value == NULL)
        return NVXLATE_INVALID_PARAM;

    if (nvxlate_nvn_parse_lan_bridge_index(nvname, "lan", "_ifnames", &bi) != NVXLATE_OK) {
        bcmuLog_error("%s: Failed to parse bridge index from: %s",
                     __FUNCTION__, nvname);
        return NVXLATE_INVALID_PARAM;
    }
    if (!ops->index_valid(bi)) {
        bcmuLog_error("%s: Bridge index %d out of bounds (max %d)",
                     __FUNCTION__, bi, ops->num_instances());
        return NVXLATE_INVALID_PARAM;
    }

    bcmuLog_notice("%s: nvname=%s bi=%d value=%s", __FUNCTION__, nvname, bi, value);

    ret = nvramodl_special_lan_ifnames_get(nvname, curr_children,
                                            sizeof(curr_children));
    if (ret != NVXLATE_OK) {
        bcmuLog_error("%s: Failed to get current lan_ifnames for %s",
                     __FUNCTION__, nvname);
        return ret;
    }

    curr_arr = value_to_intf_array(curr_children);
    if (curr_arr == NULL) {
        bcmuLog_error("%s: Failed to parse current children", __FUNCTION__);
        return NVXLATE_GENERIC_ERROR;
    }

    snprintf(req_buf, sizeof(req_buf), "%s", value);
    req_arr = value_to_intf_array(req_buf);
    if (req_arr == NULL) {
        free(curr_arr);
        return NVXLATE_GENERIC_ERROR;
    }

    apply_intf_delta(curr_arr, req_arr, bi);
    free(curr_arr);
    free(req_arr);
    return NVXLATE_OK;
}

NvxlateRet nvramodl_special_lan_ifnames_foreach(nvxlate_foreach_func cb,
                                                 void *data)
{
    char nvname[64];
    char br_name[NVRAMODL_MAX_IFNAME_LEN];
    char children[NVXLATE_MAX_NVVALUE_SIZE];
    int bi;
    const NvramodlBridgeOps *ops = nvramodl_bridge_get_ops();

    for (bi = 0; bi < ops->num_instances(); bi++) {
        if (ops->query_name(bi, br_name, sizeof(br_name)) != NVXLATE_OK)
            continue;

        if (if_nametoindex(br_name) == 0)
            continue;

        memset(children, 0, sizeof(children));
        if (ops->query_children(bi, children, sizeof(children)) != NVXLATE_OK)
            continue;

        if (bi == 0)
            snprintf(nvname, sizeof(nvname), "lan_ifnames");
        else
            snprintf(nvname, sizeof(nvname), "lan%d_ifnames", bi);

        if (cb(nvname, children, data) != 0)
            break;
    }

    return NVXLATE_OK;
}
