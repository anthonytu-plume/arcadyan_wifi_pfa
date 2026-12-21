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
 * nvramodl_special_lan_ipv4addr.c - Special handler for wl_lan_ipv4addr
 *
 * Resolves the SSID's owning bridge and that bridge's IPv4 address through
 * the NvramodlBridgeOps abstraction (nvramodl_bridge.h) - forward lookup
 * (SSID -> WlBrIndex) on Neo BDK, reverse lookup (Bridging Port LowerLayers
 * search) on prplOS, but this file doesn't need to know which.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#include <nvxlate/nvxlate_ret.h>
#include <nvxlate/nvxlate_nvn.h>
#include "nvramodl_special_lan_ipv4addr.h"
#include "nvramodl_instance_resolver.h"
#include "nvramodl_bridge.h"
#include "bcm_ulog.h"

NvxlateRet nvramodl_special_wl_lan_ipv4addr_get(const char *nvname, char *value, size_t size)
{
    NvxlateRet ret;
    int radio_index = -1, bssid_index = -1, bi = -1;
    char object_path[256];
    char buf[32];
    const NvramodlBridgeOps *ops;

    if (nvname == NULL || value == NULL || size == 0) {
        return NVXLATE_INVALID_PARAM;
    }

    memset(value, 0, size);

    /* Parse nvname to extract radio_index and bssid_index */
    ret = nvxlate_nvn_disassemble(nvname, &radio_index, &bssid_index, buf, sizeof(buf));
    if (ret != NVXLATE_OK) {
        bcmuLog_notice("Failed to parse nvname: %s", nvname);
        return ret;
    }

    /* Query dynamic instance resolver to resolve correct TR-181 SSID object path */
    ret = ssid_instance_resolver.resolve("Device.WiFi.SSID.{i}", radio_index, bssid_index,
                                         object_path, sizeof(object_path));
    if (ret != NVXLATE_OK) {
        /*
         * This handler is exclusively owned (no mapped-table fallback), so
         * NOT_FOUND here would only send nvxlate_conv_get on a pointless
         * detour through mapped/unmapped storage lookups that will also
         * come up empty. Return OK with an empty value instead.
         */
        bcmuLog_notice("Failed to resolve SSID instance path for radio_idx=%d, vif_idx=%d",
                       radio_index, bssid_index);
        return NVXLATE_OK;
    }

    ops = nvramodl_bridge_get_ops();

    ret = ops->ssid_path_to_bridge_index(object_path, &bi);
    if (ret != NVXLATE_OK) {
        bcmuLog_notice("Failed to resolve bridge index for SSID path %s", object_path);
        return NVXLATE_OK;
    }

    bcmuLog_debug("Bridge index for %s is %d", nvname, bi);

    ret = ops->query_ipv4_addr(bi, value, size);
    if (ret != NVXLATE_OK) {
        bcmuLog_debug("Failed to get IP address for bridge index %d", bi);
        value[0] = '\0';
        return NVXLATE_OK;
    }

    bcmuLog_debug("IP address for bridge index %d is %s", bi, value);

    return NVXLATE_OK;
}
