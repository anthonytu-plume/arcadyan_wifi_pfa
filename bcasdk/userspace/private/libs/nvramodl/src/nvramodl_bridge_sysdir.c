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
 * nvramodl_bridge_sysdir.c - Neo BDK bridge backend (com.broadcom.sys_directory)
 *
 * Bridge indices are the raw 0-based sys_directory "bridgeIndex" value.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <amxc/amxc.h>
#include <json-c/json.h>

#include "nvramodl_bridge.h"
#include "nvramodl_amxb.h"
#include "nvramodl_instance_resolver.h"
#include "nvramodl.h"
#include "bcm_ulog.h"

#define SYSDIR_UBUS_OBJECT      "com.broadcom.sys_directory"
#define SYSDIR_QUERY_METHOD     "queryEventStatus"
#define SYSDIR_GET_METHOD       "getEventStatus"
#define PUBSUB_EVENT_INTERFACE  3

static int sysdir_index_valid(int bi)
{
    return bi >= 0 && bi < NVRAMODL_MAX_WIFI_BRIDGES;
}

static int sysdir_num_instances(void)
{
    return NVRAMODL_MAX_WIFI_BRIDGES;
}

static NvxlateRet sysdir_query_name(int bi, char *br_name, size_t size)
{
    amxc_var_t args;
    amxc_var_t result;
    amxc_var_t *resp_data;
    char *str_out;
    char query_str[64];
    NvxlateRet ret;

    snprintf(query_str, sizeof(query_str), "bridgeIndex=%d", bi);

    amxc_var_init(&args);
    amxc_var_init(&result);

    amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(uint32_t, &args, "eventType", PUBSUB_EVENT_INTERFACE);
    amxc_var_add_key(uint32_t, &args, "flags", 0);
    amxc_var_add_key(cstring_t, &args, "strDataIn", query_str);

    ret = nvramodl_amxb_ubus_call(SYSDIR_UBUS_OBJECT, SYSDIR_QUERY_METHOD,
                                   &args, &result);
    if (ret != NVXLATE_OK) {
        bcmuLog_debug("%s: queryEventStatus failed for bi=%d", __FUNCTION__, bi);
        goto out;
    }

    /*
     * amxb_call result structure:
     *   [ { "strDataOut": "br0", "result": 0 } ]
     */
    resp_data = GETP_ARG(&result, "0.strDataOut");
    if (resp_data == NULL) {
        bcmuLog_debug("%s: No strDataOut for bi=%d", __FUNCTION__, bi);
        ret = NVXLATE_NOT_FOUND;
        goto out;
    }

    str_out = amxc_var_dyncast(cstring_t, resp_data);
    if (str_out == NULL || str_out[0] == '\0') {
        free(str_out);
        ret = NVXLATE_NOT_FOUND;
        goto out;
    }

    snprintf(br_name, size, "%s", str_out);
    free(str_out);
    ret = NVXLATE_OK;

out:
    amxc_var_clean(&args);
    amxc_var_clean(&result);
    return ret;
}

static NvxlateRet sysdir_query_children(int bi, char *children, size_t size)
{
    amxc_var_t args;
    amxc_var_t result;
    amxc_var_t *resp_data;
    char br_name[NVRAMODL_MAX_IFNAME_LEN] = {0};
    char *str_out = NULL;
    char json_buf[256];
    struct json_object *jobj = NULL;
    struct json_object *jchildren = NULL;
    const char *children_csv;
    char *p;
    NvxlateRet ret;

    ret = sysdir_query_name(bi, br_name, sizeof(br_name));
    if (ret != NVXLATE_OK) {
        return ret;
    }

    snprintf(json_buf, sizeof(json_buf), "{\"intfName\":\"%s\"}", br_name);

    amxc_var_init(&args);
    amxc_var_init(&result);

    amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(uint32_t, &args, "eventType", PUBSUB_EVENT_INTERFACE);
    amxc_var_add_key(uint32_t, &args, "flags", 0);
    amxc_var_add_key(cstring_t, &args, "strDataIn", json_buf);

    ret = nvramodl_amxb_ubus_call(SYSDIR_UBUS_OBJECT, SYSDIR_GET_METHOD,
                                   &args, &result);
    if (ret != NVXLATE_OK) {
        bcmuLog_error("%s: getEventStatus failed for %s", __FUNCTION__, br_name);
        goto out;
    }

    resp_data = GETP_ARG(&result, "0.strDataOut");
    if (resp_data == NULL) {
        bcmuLog_debug("%s: No strDataOut for %s", __FUNCTION__, br_name);
        ret = NVXLATE_NOT_FOUND;
        goto out;
    }

    str_out = amxc_var_dyncast(cstring_t, resp_data);
    if (str_out == NULL || str_out[0] == '\0') {
        free(str_out);
        ret = NVXLATE_NOT_FOUND;
        goto out;
    }

    jobj = json_tokener_parse(str_out);
    if (jobj == NULL) {
        bcmuLog_error("%s: Failed to parse JSON: %s", __FUNCTION__, str_out);
        free(str_out);
        ret = NVXLATE_GENERIC_ERROR;
        goto out;
    }
    free(str_out);

    if (!json_object_object_get_ex(jobj, "childrenIntfNames", &jchildren)) {
        bcmuLog_debug("%s: No childrenIntfNames for %s", __FUNCTION__, br_name);
        children[0] = '\0';
        ret = NVXLATE_OK;
        goto out;
    }

    children_csv = json_object_get_string(jchildren);
    if (children_csv == NULL) {
        children[0] = '\0';
        ret = NVXLATE_OK;
        goto out;
    }

    snprintf(children, size, "%s", children_csv);

    /* Convert comma-separated to space-separated */
    for (p = children; *p != '\0'; p++) {
        if (*p == ',')
            *p = ' ';
    }

    ret = NVXLATE_OK;

out:
    if (jobj != NULL)
        json_object_put(jobj);
    amxc_var_clean(&args);
    amxc_var_clean(&result);
    return ret;
}

static NvxlateRet sysdir_query_ipv4_addr(int bi, char *ip_addr, size_t size)
{
    amxc_var_t args;
    amxc_var_t result;
    amxc_var_t *resp_data;
    char br_name[NVRAMODL_MAX_IFNAME_LEN] = {0};
    char *str_out;
    char query_str[128];
    struct json_object *jobj = NULL;
    struct json_object *jip = NULL;
    const char *ip_str;
    NvxlateRet ret;

    if (ip_addr == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    ret = sysdir_query_name(bi, br_name, sizeof(br_name));
    if (ret != NVXLATE_OK) {
        return ret;
    }

    snprintf(query_str, sizeof(query_str), "{\"intfName\":\"%s\"}", br_name);

    amxc_var_init(&args);
    amxc_var_init(&result);

    amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(uint32_t, &args, "eventType", PUBSUB_EVENT_INTERFACE);
    amxc_var_add_key(uint32_t, &args, "flags", 0);
    amxc_var_add_key(cstring_t, &args, "strDataIn", query_str);

    ret = nvramodl_amxb_ubus_call(SYSDIR_UBUS_OBJECT, SYSDIR_GET_METHOD,
                                   &args, &result);
    if (ret != NVXLATE_OK) {
        bcmuLog_debug("%s: getEventStatus failed for br_name=%s", __FUNCTION__, br_name);
        goto out;
    }

    resp_data = GETP_ARG(&result, "0.strDataOut");
    if (resp_data == NULL) {
        bcmuLog_debug("%s: No strDataOut for br_name=%s", __FUNCTION__, br_name);
        ret = NVXLATE_NOT_FOUND;
        goto out;
    }

    str_out = amxc_var_dyncast(cstring_t, resp_data);
    if (str_out == NULL || str_out[0] == '\0') {
        free(str_out);
        ret = NVXLATE_NOT_FOUND;
        goto out;
    }

    jobj = json_tokener_parse(str_out);
    if (jobj == NULL) {
        bcmuLog_error("%s: Failed to parse JSON: %s", __FUNCTION__, str_out);
        free(str_out);
        ret = NVXLATE_GENERIC_ERROR;
        goto out;
    }
    free(str_out);

    if (!json_object_object_get_ex(jobj, "ipv4Addr", &jip)) {
        bcmuLog_error("%s: No ipv4Addr found in JSON for %s", __FUNCTION__, br_name);
        ret = NVXLATE_NOT_FOUND;
        goto out;
    }

    ip_str = json_object_get_string(jip);
    if (ip_str == NULL || ip_str[0] == '\0') {
        ret = NVXLATE_NOT_FOUND;
        goto out;
    }

    snprintf(ip_addr, size, "%s", ip_str);
    bcmuLog_debug("got ipv4 addr:%s", ip_str);
    ret = NVXLATE_OK;

out:
    if (jobj != NULL) {
        json_object_put(jobj);
    }
    amxc_var_clean(&args);
    amxc_var_clean(&result);
    return ret;
}

static NvxlateRet sysdir_ssid_path_to_bridge_index(const char *ssid_object_path, int *bi)
{
    char *str_val = NULL;
    NvxlateRet ret;

    if (ssid_object_path == NULL || bi == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    ret = nvramodl_amxb_get_param_alloc(ssid_object_path,
                                         "X_BROADCOM_COM_WlBrIndex", &str_val);
    if (ret != NVXLATE_OK) {
        return ret;
    }

    *bi = atoi(str_val);
    free(str_val);
    return NVXLATE_OK;
}

static NvxlateRet sysdir_set_ssid_bridge_by_ifname(const char *ifname, int bi)
{
    char search_path[NVRAMODL_MAX_TR181_PATH];
    char br_str[16];
    NvxlateRet ret;

    if (ifname == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    snprintf(search_path, sizeof(search_path),
             "Device.WiFi.SSID.[Name=='%s'].", ifname);
    snprintf(br_str, sizeof(br_str), "%d", bi);

    bcmuLog_notice("%s: Setting WlBrIndex=%s on %s",
                  __FUNCTION__, br_str, search_path);

    ret = nvramodl_amxb_set_param(search_path,
                                   "X_BROADCOM_COM_WlBrIndex", br_str);
    if (ret != NVXLATE_OK) {
        bcmuLog_debug("%s: No SSID instance found for %s (ret=%d)",
                     __FUNCTION__, ifname, ret);
    }
    return ret;
}

typedef struct {
    int target_bi;
    int *out_indices;
    int max_count;
    int count;
} sysdir_resolve_ctx_t;

static void sysdir_resolve_ssid_indices_cb(const char *instance_path,
                                            const char *value, void *ctx)
{
    sysdir_resolve_ctx_t *rctx = (sysdir_resolve_ctx_t *)ctx;
    long int wlbrindex;
    int instance;

    if (rctx->count >= rctx->max_count) {
        return;
    }

    wlbrindex = strtol(value, NULL, 10);
    if ((int)wlbrindex != rctx->target_bi) {
        return;
    }

    /* instance_path is e.g. "Device.WiFi.SSID.3." */
    instance = nvramodl_instance_extract_number("Device.WiFi.SSID.{i}", instance_path);
    if (instance < 1) {
        return;
    }

    rctx->out_indices[rctx->count++] = instance;
}

static int sysdir_resolve_ssid_indices_for_bridge(int bi, int *out_indices, int max_count)
{
    sysdir_resolve_ctx_t ctx = { .target_bi = bi, .out_indices = out_indices,
                                  .max_count = max_count, .count = 0 };
    NvxlateRet ret;

    if (out_indices == NULL || max_count <= 0) {
        return -1;
    }

    ret = nvramodl_amxb_wildcard_param_foreach("Device.WiFi.SSID.*.",
                                                "X_BROADCOM_COM_WlBrIndex",
                                                sysdir_resolve_ssid_indices_cb, &ctx);
    if (ret != NVXLATE_OK) {
        return -1;
    }

    return ctx.count;
}

static const NvramodlBridgeOps s_sysdir_ops = {
    .index_valid = sysdir_index_valid,
    .num_instances = sysdir_num_instances,
    .query_name = sysdir_query_name,
    .query_children = sysdir_query_children,
    .query_ipv4_addr = sysdir_query_ipv4_addr,
    .ssid_path_to_bridge_index = sysdir_ssid_path_to_bridge_index,
    .set_ssid_bridge_by_ifname = sysdir_set_ssid_bridge_by_ifname,
    .resolve_ssid_indices_for_bridge = sysdir_resolve_ssid_indices_for_bridge,
};

const NvramodlBridgeOps *nvramodl_bridge_get_ops(void)
{
    return &s_sysdir_ops;
}
