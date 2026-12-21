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
 * nvramodl_special_mobappd.c - Special handler for mobappd pairing parameters
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nvramodl.h"
#include "nvramodl_special_mobappd.h"
#include "nvramodl_amxb.h"
#include "nvramodl_helper.h"
#include "bcm_ulog.h"

static NvxlateRet parse_mobappd_pairing_name(const char *nvname, int *index, char *param_name, size_t param_size)
{
    int ret;
    char fmt[64];

    if (nvname == NULL || index == NULL || param_name == NULL || param_size == 0) {
        return NVXLATE_INVALID_PARAM;
    }

    /* Bound the %s conversion to param_size - 1 (room for the NUL) so this
     * stays safe regardless of the caller's actual buffer size. */
    snprintf(fmt, sizeof(fmt), "mobappd_pairing_%%d_%%%zus", param_size - 1);

    ret = sscanf(nvname, fmt, index, param_name);
    if (ret != 2) {
        bcmuLog_error("expecting format mobappd_pairing_<index>_<param_name>, got %s", nvname);
        return NVXLATE_INVALID_PARAM;
    }

    if (*index < 0) {
        bcmuLog_error("invalid pairing index: %d", *index);
        return NVXLATE_INVALID_PARAM;
    }

    return NVXLATE_OK;
}

struct mobappd_param_map {
    const char *nv_suffix;
    const char *tr181_param;
};

static const struct mobappd_param_map s_mobappd_params[] = {
    {"status", "Status"},
    {"dev_id", "DeviceID"},
    {"dev_type", "DeviceType"},
    {"name", "FriendlyName"},
    {"push_token", "PushToken"},
    {"attestation_key", "AttestationKey"},
    {"dev_model", "DeviceModel"},
    {"os_version", "OsVersion"},
    {"date_added", "DateAdded"},
    {NULL, NULL}
};

static const char* mobappd_lookup_param_name(const char *nv_subname)
{
    if (nv_subname == NULL) {
        return NULL;
    }
    for (int i = 0; s_mobappd_params[i].nv_suffix != NULL; i++) {
        if (strcmp(nv_subname, s_mobappd_params[i].nv_suffix) == 0) {
            return s_mobappd_params[i].tr181_param;
        }
    }
    return NULL;
}

NvxlateRet nvramodl_special_mobappd_pairing_get(const char *nvname, char *value, size_t size)
{
    int index = 0;
    char nv_subname[128] = {0};
    const char *tr181_param;
    char path[NVRAMODL_MAX_TR181_PATH];
    NvxlateRet ret;

    if (nvname == NULL || value == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    ret = parse_mobappd_pairing_name(nvname, &index, nv_subname, sizeof(nv_subname));
    if (ret != NVXLATE_OK) {
        return ret;
    }

    tr181_param = mobappd_lookup_param_name(nv_subname);
    if (tr181_param == NULL) {
        bcmuLog_error("unknown mobappd pairing parameter: %s", nv_subname);
        return NVXLATE_NOT_FOUND;
    }

    /* TR-181 path is 1-based, index is 0-based */
    snprintf(path, sizeof(path), "Device.WiFi." NVRAMODL_WIFI_VENDOR_SUBOBJ "AFC.MobappDaemon.Pairings.%d.", index + 1);

    return nvramodl_amxb_get_param(path, tr181_param, value, size);
}

NvxlateRet nvramodl_special_mobappd_pairing_set(const char *nvname, const char *value)
{
    int index = 0;
    char nv_subname[128] = {0};
    const char *tr181_param;
    char path[NVRAMODL_MAX_TR181_PATH];
    NvxlateRet ret;

    if (nvname == NULL || value == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    ret = parse_mobappd_pairing_name(nvname, &index, nv_subname, sizeof(nv_subname));
    if (ret != NVXLATE_OK) {
        return ret;
    }

    tr181_param = mobappd_lookup_param_name(nv_subname);
    if (tr181_param == NULL) {
        bcmuLog_error("unknown mobappd pairing parameter: %s", nv_subname);
        return NVXLATE_NOT_FOUND;
    }

    /* TR-181 path is 1-based, index is 0-based */
    snprintf(path, sizeof(path), "Device.WiFi." NVRAMODL_WIFI_VENDOR_SUBOBJ "AFC.MobappDaemon.Pairings.%d.", index + 1);

    return nvramodl_amxb_set_param(path, tr181_param, value);
}

struct mobappd_foreach_ctx {
    nvxlate_foreach_func cb;
    void *data;
};

static void mobappd_pairing_foreach_cb(const char *instance_path, const char *value, void *ctx_void)
{
    struct mobappd_foreach_ctx *ctx = (struct mobappd_foreach_ctx *)ctx_void;
    uint32_t instance_id = 0;
    const char *p;

    (void)value; /* unused */

    if (instance_path == NULL || ctx == NULL || ctx->cb == NULL) {
        return;
    }

    /* Extract instance ID from instance_path, e.g., "Device.WiFi." NVRAMODL_WIFI_VENDOR_SUBOBJ "AFC.MobappDaemon.Pairings.1." */
    p = strrchr(instance_path, '.');
    if (p) {
        p--;
        while (p > instance_path && *p != '.') {
            p--;
        }
        if (*p == '.') {
            instance_id = strtoul(p + 1, NULL, 10);
        }
    }

    if (instance_id == 0) {
        bcmuLog_error("failed to extract instance ID from path: %s", instance_path);
        return;
    }

    uint32_t index = instance_id - 1;
    char nv_name[256];
    char val_buf[512];

    for (int j = 0; s_mobappd_params[j].nv_suffix != NULL; j++) {
        snprintf(nv_name, sizeof(nv_name), "mobappd_pairing_%u_%s", index, s_mobappd_params[j].nv_suffix);
        if (nvramodl_amxb_get_param(instance_path, s_mobappd_params[j].tr181_param,
                                    val_buf, sizeof(val_buf)) == NVXLATE_OK) {
            ctx->cb(nv_name, val_buf, ctx->data);
        }
    }
}

NvxlateRet nvramodl_special_mobappd_pairing_foreach(nvxlate_foreach_func cb, void *data)
{
    struct mobappd_foreach_ctx ctx;
    NvxlateRet ret;

    if (cb == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    ctx.cb = cb;
    ctx.data = data;

    ret = nvramodl_amxb_wildcard_param_foreach(
        "Device.WiFi." NVRAMODL_WIFI_VENDOR_SUBOBJ "AFC.MobappDaemon.Pairings.*.",
        "Status",
        mobappd_pairing_foreach_cb,
        &ctx
    );

    if (ret == NVXLATE_NOT_FOUND) {
        /* No pairings exist yet, not an error */
        return NVXLATE_OK;
    }

    return ret;
}
