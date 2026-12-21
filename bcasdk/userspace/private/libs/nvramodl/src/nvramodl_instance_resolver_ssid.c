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
 * nvramodl_instance_resolver_ssid.c - SSID instance resolver
 *
 *   SSID: (radio_idx, vif_idx) -> live-discovered instance
 *
 * SSID instances are NOT guaranteed to be densely numbered 1..N per radio:
 * pwhm's board-driven provisioning (wld_defaults/30_wld-defaults-vaps.odl.uc)
 * creates one SSID instance per configured wireless-AP board interface,
 * numbered by board interface index - sparse whenever board interfaces
 * aren't contiguously indexed. A capability-based folding formula (e.g.
 * summing MaxSupportedSSIDs across radios) silently resolves to the wrong
 * or nonexistent instance whenever a radio's actual VAP count is less than
 * its capability.
 *
 * Instead, (radio_idx, vif_idx) is resolved by discovering, once per
 * process lifetime, which live SSID instances belong to each radio via
 * their own back-reference parameter:
 *   - Device.WiFi.SSID.{i}.LowerLayers -> Device.WiFi.Radio.{j}.
 * (LowerLayers is stored *without* a trailing dot.) Instances discovered
 * for a radio are sorted ascending and indexed by vif_idx into that list -
 * this is correct under sparse/gapped numbering by construction, since
 * only instances that actually exist are ever discovered.
 *
 * See nvramodl_instance_resolver_accesspoint.c for why AccessPoint is
 * deliberately NOT resolved the same independent way.
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "nvramodl_instance_resolver.h"
#include "nvramodl_helper.h"
#include "nvramodl_amxb.h"
#include "nvramodl.h"
#include "bcm_ulog.h"

/*=============================================================================
 * Discovery cache: live SSID instances per radio, sorted ascending
 *============================================================================*/

static struct {
    bool valid;
    int  instances[NVRAMODL_MAX_RADIOS][NVRAMODL_MAX_VIFS_PER_RADIO]; /* sorted ascending */
    int  count[NVRAMODL_MAX_RADIOS];
} g_ssid_cache = { .valid = false };

static void ssid_discover_cb(const char *instance_path, const char *value, void *ctx)
{
    int num_radios = *(const int *)ctx;
    int instance;
    char norm_value[NVRAMODL_MAX_TR181_PATH];
    size_t len;
    int i;

    instance = nvramodl_instance_extract_number("Device.WiFi.SSID.{i}", instance_path);
    if (instance < 1) {
        return;
    }

    /* LowerLayers is stored without a trailing dot; strip one if present
     * so the comparison below is robust either way. */
    snprintf(norm_value, sizeof(norm_value), "%s", value);
    len = strlen(norm_value);
    if (len > 0 && norm_value[len - 1] == '.') {
        norm_value[len - 1] = '\0';
    }

    for (i = 0; i < num_radios; i++) {
        char radio_path[64];
        size_t radio_len;

        snprintf(radio_path, sizeof(radio_path), "Device.WiFi.Radio.%d", i + 1);
        radio_len = strlen(radio_path);

        if (strncmp(norm_value, radio_path, radio_len) != 0 ||
            norm_value[radio_len] != '\0') {
            continue;
        }

        if (g_ssid_cache.count[i] >= NVRAMODL_MAX_VIFS_PER_RADIO) {
            bcmuLog_notice("%s: too many SSID instances discovered for radio %d, dropping %s",
                          __FUNCTION__, i, instance_path);
            return;
        }

        g_ssid_cache.instances[i][g_ssid_cache.count[i]++] = instance;
        return;
    }
}

static int int_cmp(const void *a, const void *b)
{
    return (*(const int *)a) - (*(const int *)b);
}

static NvxlateRet ensure_ssid_discovered(void)
{
    NvxlateRet ret;
    int num_radios;
    int i;

    if (g_ssid_cache.valid) {
        return NVXLATE_OK;
    }

    num_radios = nvramodl_instance_get_num_radios();
    if (num_radios <= 0) {
        return NVXLATE_GENERIC_ERROR;
    }

    memset(g_ssid_cache.instances, 0, sizeof(g_ssid_cache.instances));
    memset(g_ssid_cache.count, 0, sizeof(g_ssid_cache.count));

    ret = nvramodl_amxb_wildcard_param_foreach("Device.WiFi.SSID.*.", "LowerLayers",
                                                ssid_discover_cb, &num_radios);
    if (ret != NVXLATE_OK) {
        bcmuLog_error("%s: Failed to discover SSID instances", __FUNCTION__);
        return ret;
    }

    for (i = 0; i < num_radios; i++) {
        qsort(g_ssid_cache.instances[i], (size_t)g_ssid_cache.count[i], sizeof(int), int_cmp);
        bcmuLog_notice("%s: radio %d: discovered %d SSID instance(s)",
                      __FUNCTION__, i, g_ssid_cache.count[i]);
    }

    g_ssid_cache.valid = true;
    return NVXLATE_OK;
}

static NvxlateRet ssid_resolve(const char *tr181_object, int radio_idx, int vif_idx,
                                char *path, size_t path_size)
{
    NvxlateRet ret;
    int instance;
    int num_radios;

    if (tr181_object == NULL || path == NULL || path_size == 0) {
        return NVXLATE_INVALID_PARAM;
    }

    ret = ensure_ssid_discovered();
    if (ret != NVXLATE_OK) {
        return ret;
    }

    num_radios = nvramodl_instance_get_num_radios();
    if (radio_idx < 0 || radio_idx >= num_radios) {
        bcmuLog_notice("%s: radio_idx=%d out of range (num_radios=%d)",
                      __FUNCTION__, radio_idx, num_radios);
        return NVXLATE_NOT_FOUND;
    }

    /* Primary interface (wl0_ssid) has vif_idx=-1 from nvxlate_nvn_disassemble;
     * treat it as vif 0. */
    if (vif_idx < 0) {
        vif_idx = 0;
    }

    if (vif_idx >= g_ssid_cache.count[radio_idx]) {
        bcmuLog_notice("%s: vif_idx=%d out of range for radio %d (discovered=%d)",
                      __FUNCTION__, vif_idx, radio_idx, g_ssid_cache.count[radio_idx]);
        return NVXLATE_NOT_FOUND;
    }

    instance = g_ssid_cache.instances[radio_idx][vif_idx];
    nvramodl_instance_build_path(tr181_object, instance, path, path_size);

    bcmuLog_debug("%s: radio=%d vif=%d -> %s", __FUNCTION__, radio_idx, vif_idx, path);
    return NVXLATE_OK;
}

static NvxlateRet ssid_reverse_resolve(const char *tr181_object, const char *instance_path,
                                       int *radio_idx, int *vif_idx)
{
    NvxlateRet ret;
    int instance;
    int num_radios;
    int i, j;

    if (radio_idx == NULL || vif_idx == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    instance = nvramodl_instance_extract_number(tr181_object, instance_path);
    if (instance < 1) {
        bcmuLog_error("%s: failed to extract instance from %s",
                     __FUNCTION__, instance_path);
        return NVXLATE_GENERIC_ERROR;
    }

    ret = ensure_ssid_discovered();
    if (ret != NVXLATE_OK) {
        return ret;
    }

    num_radios = nvramodl_instance_get_num_radios();
    for (i = 0; i < num_radios; i++) {
        for (j = 0; j < g_ssid_cache.count[i]; j++) {
            if (g_ssid_cache.instances[i][j] == instance) {
                *radio_idx = i;
                *vif_idx = j;
                bcmuLog_debug("%s: %s -> radio=%d vif=%d",
                             __FUNCTION__, instance_path, i, j);
                return NVXLATE_OK;
            }
        }
    }

    bcmuLog_notice("%s: instance=%d not found among discovered SSID instances",
                  __FUNCTION__, instance);
    return NVXLATE_NOT_FOUND;
}

const NvramodlInstanceResolver ssid_instance_resolver = {
    .resolve         = ssid_resolve,
    .reverse_resolve = ssid_reverse_resolve,
};
