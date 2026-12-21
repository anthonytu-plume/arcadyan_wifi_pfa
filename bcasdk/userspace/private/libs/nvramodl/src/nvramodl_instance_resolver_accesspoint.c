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
 * nvramodl_instance_resolver_accesspoint.c - AccessPoint instance resolver
 *
 * AccessPoint instances are a *filtered subset* of SSID instances - pwhm's
 * board-driven provisioning (wld_defaults/30_wld-defaults-vaps.odl.uc) only
 * creates an AccessPoint instance where the interface also has a configured
 * SSID name - and are auto-numbered independently of SSID's own (board-
 * interface-index-based) numbering. Ranking AccessPoint instances by their
 * own instance number per radio (the same technique ssid_resolve() uses)
 * would therefore pick a *different* physical VIF than ssid_resolve() does
 * for the same (radio_idx, vif_idx) whenever a radio has an SSID instance
 * with no matching AccessPoint (i.e. no SSID name configured yet).
 *
 * Instead, AccessPoint is always resolved *through* the SSID resolver, so
 * the two can never disagree on which VIF they mean:
 *   - resolve:  ssid_instance_resolver.resolve() -> SSID path, then find
 *     the AccessPoint whose SSIDReference matches it.
 *   - reverse:  read the AccessPoint's own SSIDReference, then
 *     ssid_instance_resolver.reverse_resolve() on that SSID path.
 *
 * The full AccessPoint<->SSID association is discovered and cached once per
 * process lifetime (SSIDReference -> instance number is stored *with* a
 * trailing dot, unlike LowerLayers/RadioReference), so this costs one extra
 * UBUS round trip on first use and none afterward - the same lazy-once
 * lifetime as every other resolver cache here.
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
 * Discovery cache: AccessPoint <-> SSID instance-number associations
 *============================================================================*/

#define AP_CACHE_MAX_ENTRIES (NVRAMODL_MAX_RADIOS * NVRAMODL_MAX_VIFS_PER_RADIO)

struct ap_ssid_pair {
    int ssid_instance;
    int ap_instance;
};

static struct {
    bool valid;
    struct ap_ssid_pair entries[AP_CACHE_MAX_ENTRIES];
    int count;
} g_ap_cache = { .valid = false };

static void ap_discover_cb(const char *instance_path, const char *value, void *ctx)
{
    int ap_instance;
    int ssid_instance;

    (void)ctx;

    ap_instance = nvramodl_instance_extract_number("Device.WiFi.AccessPoint.{i}", instance_path);
    if (ap_instance < 1) {
        return;
    }

    /* SSIDReference is stored *with* a trailing dot, e.g. "Device.WiFi.SSID.3." */
    ssid_instance = nvramodl_instance_extract_number("Device.WiFi.SSID.{i}", value);
    if (ssid_instance < 1) {
        return;
    }

    if (g_ap_cache.count >= AP_CACHE_MAX_ENTRIES) {
        bcmuLog_notice("%s: too many AccessPoint instances discovered, dropping %s",
                      __FUNCTION__, instance_path);
        return;
    }

    g_ap_cache.entries[g_ap_cache.count].ssid_instance = ssid_instance;
    g_ap_cache.entries[g_ap_cache.count].ap_instance = ap_instance;
    g_ap_cache.count++;
}

static NvxlateRet ensure_ap_discovered(void)
{
    NvxlateRet ret;

    if (g_ap_cache.valid) {
        return NVXLATE_OK;
    }

    g_ap_cache.count = 0;

    ret = nvramodl_amxb_wildcard_param_foreach("Device.WiFi.AccessPoint.*.", "SSIDReference",
                                                ap_discover_cb, NULL);
    if (ret != NVXLATE_OK) {
        bcmuLog_error("%s: Failed to discover AccessPoint instances", __FUNCTION__);
        return ret;
    }

    bcmuLog_notice("%s: discovered %d AccessPoint instance(s)", __FUNCTION__, g_ap_cache.count);
    g_ap_cache.valid = true;
    return NVXLATE_OK;
}

static int lookup_ap_by_ssid(int ssid_instance)
{
    int i;

    for (i = 0; i < g_ap_cache.count; i++) {
        if (g_ap_cache.entries[i].ssid_instance == ssid_instance) {
            return g_ap_cache.entries[i].ap_instance;
        }
    }
    return -1;
}

static int lookup_ssid_by_ap(int ap_instance)
{
    int i;

    for (i = 0; i < g_ap_cache.count; i++) {
        if (g_ap_cache.entries[i].ap_instance == ap_instance) {
            return g_ap_cache.entries[i].ssid_instance;
        }
    }
    return -1;
}

static NvxlateRet ap_resolve(const char *tr181_object, int radio_idx, int vif_idx,
                              char *path, size_t path_size)
{
    char ssid_path[NVRAMODL_MAX_TR181_PATH];
    int ssid_instance, ap_instance;
    NvxlateRet ret;

    if (tr181_object == NULL || path == NULL || path_size == 0) {
        return NVXLATE_INVALID_PARAM;
    }

    ret = ensure_ap_discovered();
    if (ret != NVXLATE_OK) {
        return ret;
    }

    ret = ssid_instance_resolver.resolve("Device.WiFi.SSID.{i}", radio_idx, vif_idx,
                                          ssid_path, sizeof(ssid_path));
    if (ret != NVXLATE_OK) {
        return ret;
    }

    ssid_instance = nvramodl_instance_extract_number("Device.WiFi.SSID.{i}", ssid_path);
    if (ssid_instance < 1) {
        bcmuLog_error("%s: failed to extract instance from %s", __FUNCTION__, ssid_path);
        return NVXLATE_GENERIC_ERROR;
    }

    ap_instance = lookup_ap_by_ssid(ssid_instance);
    if (ap_instance < 0) {
        bcmuLog_notice("%s: no AccessPoint found for SSID instance %d",
                      __FUNCTION__, ssid_instance);
        return NVXLATE_NOT_FOUND;
    }

    nvramodl_instance_build_path(tr181_object, ap_instance, path, path_size);

    bcmuLog_debug("%s: radio=%d vif=%d -> %s", __FUNCTION__, radio_idx, vif_idx, path);
    return NVXLATE_OK;
}

static NvxlateRet ap_reverse(const char *tr181_object, const char *instance_path,
                              int *radio_idx, int *vif_idx)
{
    int ap_instance, ssid_instance;
    char ssid_path[NVRAMODL_MAX_TR181_PATH];
    NvxlateRet ret;

    if (radio_idx == NULL || vif_idx == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    ap_instance = nvramodl_instance_extract_number(tr181_object, instance_path);
    if (ap_instance < 1) {
        bcmuLog_error("%s: failed to extract instance from %s",
                     __FUNCTION__, instance_path);
        return NVXLATE_GENERIC_ERROR;
    }

    ret = ensure_ap_discovered();
    if (ret != NVXLATE_OK) {
        return ret;
    }

    ssid_instance = lookup_ssid_by_ap(ap_instance);
    if (ssid_instance < 0) {
        bcmuLog_notice("%s: no SSID found for AccessPoint instance %d",
                      __FUNCTION__, ap_instance);
        return NVXLATE_NOT_FOUND;
    }

    nvramodl_instance_build_path("Device.WiFi.SSID.{i}", ssid_instance,
                                  ssid_path, sizeof(ssid_path));

    return ssid_instance_resolver.reverse_resolve("Device.WiFi.SSID.{i}", ssid_path,
                                                   radio_idx, vif_idx);
}

const NvramodlInstanceResolver accesspoint_instance_resolver = {
    .resolve         = ap_resolve,
    .reverse_resolve = ap_reverse,
};
