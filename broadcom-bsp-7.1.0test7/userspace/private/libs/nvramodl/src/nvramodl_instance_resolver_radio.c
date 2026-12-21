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
 * nvramodl_instance_resolver_radio.c - Radio instance resolver
 *
 *   Radio: radio_idx -> Radio.(radio_idx + 1)
 *
 * Radio instances are dense and 1:1 with the board's configured radios
 * (BD.Radios), so a plain arithmetic mapping is correct here, unlike
 * SSID/AccessPoint (see nvramodl_instance_resolver_ssid.c and
 * nvramodl_instance_resolver_accesspoint.c), which are resolved by live
 * discovery instead.
 *
 * RadioNumberOfEntries is queried once and cached for the process
 * lifetime via nvramodl_instance_get_num_radios(), which the SSID resolver
 * also calls to bound its own per-radio discovery.
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "nvramodl_instance_resolver.h"
#include "nvramodl_helper.h"
#include "nvramodl_amxb.h"
#include "nvramodl.h"
#include "bcm_ulog.h"

/*=============================================================================
 * Cached radio count
 *============================================================================*/

static struct {
    bool valid;
    int  count;   /* RadioNumberOfEntries */
} g_radio_cache = { .valid = false, .count = -1 };

static NvxlateRet ensure_num_radios(void)
{
    char buf[64];
    NvxlateRet ret;

    if (g_radio_cache.valid) {
        return NVXLATE_OK;
    }

    ret = nvramodl_amxb_get_param("Device.WiFi.", "RadioNumberOfEntries",
                                   buf, sizeof(buf));
    if (ret != NVXLATE_OK) {
        bcmuLog_error("%s: Failed to get RadioNumberOfEntries", __FUNCTION__);
        return ret;
    }

    g_radio_cache.count = atoi(buf);
    if (g_radio_cache.count <= 0 || g_radio_cache.count > NVRAMODL_MAX_RADIOS) {
        bcmuLog_error("%s: Invalid RadioNumberOfEntries=%d",
                     __FUNCTION__, g_radio_cache.count);
        g_radio_cache.count = -1;
        return NVXLATE_GENERIC_ERROR;
    }

    bcmuLog_notice("%s: RadioNumberOfEntries=%d", __FUNCTION__, g_radio_cache.count);
    g_radio_cache.valid = true;
    return NVXLATE_OK;
}

static NvxlateRet radio_resolve(const char *tr181_object,
                                 int radio_idx, int vif_idx,
                                 char *path, size_t path_size)
{
    NvxlateRet ret;
    (void)vif_idx;

    if (tr181_object == NULL || path == NULL || path_size == 0) {
        return NVXLATE_INVALID_PARAM;
    }

    ret = ensure_num_radios();
    if (ret != NVXLATE_OK) {
        return ret;
    }

    if (radio_idx < 0 || radio_idx >= g_radio_cache.count) {
        bcmuLog_notice("%s: radio_idx=%d out of range (num_radios=%d)",
                      __FUNCTION__, radio_idx, g_radio_cache.count);
        return NVXLATE_NOT_FOUND;
    }

    int instance = radio_idx + 1;

    nvramodl_instance_build_path(tr181_object, instance, path, path_size);

    bcmuLog_debug("%s: radio_idx=%d -> %s", __FUNCTION__, radio_idx, path);
    return NVXLATE_OK;
}

static NvxlateRet radio_reverse(const char *tr181_object,
                                 const char *instance_path,
                                 int *radio_idx, int *vif_idx)
{
    NvxlateRet ret;
    int instance;

    if (radio_idx == NULL || vif_idx == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    instance = nvramodl_instance_extract_number(tr181_object, instance_path);
    if (instance < 1) {
        bcmuLog_error("%s: failed to extract instance from %s",
                     __FUNCTION__, instance_path);
        return NVXLATE_GENERIC_ERROR;
    }

    ret = ensure_num_radios();
    if (ret != NVXLATE_OK) {
        return ret;
    }

    if (instance > g_radio_cache.count) {
        bcmuLog_notice("%s: instance=%d out of range (num_radios=%d)",
                      __FUNCTION__, instance, g_radio_cache.count);
        return NVXLATE_NOT_FOUND;
    }

    *radio_idx = instance - 1;
    *vif_idx = -1;

    bcmuLog_debug("%s: %s -> radio=%d", __FUNCTION__, instance_path, *radio_idx);
    return NVXLATE_OK;
}

const NvramodlInstanceResolver radio_instance_resolver = {
    .resolve         = radio_resolve,
    .reverse_resolve = radio_reverse,
};

int nvramodl_instance_get_num_radios(void)
{
    if (ensure_num_radios() != NVXLATE_OK) {
        return 0;
    }
    return g_radio_cache.count;
}
