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
 * nvramodl_special.c - Special handlers for complex NVRAM variables
 *
 * Handles NVRAM variables that require complex, multi-field logic and
 * cannot be expressed as simple 1:1 mappings. Uses POSIX regex + custom
 * match functions for dispatch (following nvramuci's pattern).
 *
 * Handler implementations are ported from wlmdm's tr181_special.c,
 * replacing CMS/PHL calls with Ambiorix UBUS calls.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <regex.h>
#include <assert.h>
#include <limits.h>

#include <nvxlate/nvxlate_ret.h>
#include <nvxlate/nvxlate_chanspec.h>
#include <nvxlate/nvxlate_nvn.h>
#include "nvramodl_special.h"
#include "nvramodl_special_chanspec.h"
#include "nvramodl_special_lan_ifnames.h"
#include "nvramodl_special_lan_wps_oob.h"
#include "nvramodl_special_lan_ipv4addr.h"
#include "nvramodl_special_mbss.h"
#include "nvramodl_special_mobappd.h"
#include "nvramodl_amxb.h"
#include "nvramodl_mapping.h"
#include "nvramodl_helper.h"
#include "bcm_ulog.h"

/* DeviceInfo handlers (read-only) */
static NvxlateRet handle_ap_friendly_name_get(const char *nvname, char *value, size_t size);
static NvxlateRet handle_ap_serial_number_get(const char *nvname, char *value, size_t size);
static NvxlateRet handle_ap_vendor_get(const char *nvname, char *value, size_t size);

/* Generic read-only set handler - returns error for all read-only variables */
static NvxlateRet handle_read_only_set(const char *nvname, const char *value)
{
    (void)value;  /* Unused parameter */
    
    bcmuLog_notice("Attempt to set read-only variable '%s' - operation not supported", 
                   nvname ? nvname : "NULL");
    
    return NVXLATE_NOT_IMPLEMENTED;
}

static NvramodlSpecialHandler s_special_handlers[] = {
    {
        .pattern = "^wl[0-9]+_chanspec$",
        .get = nvramodl_special_chanspec_get,
        .set = nvramodl_special_chanspec_set,
        .foreach = nvramodl_special_chanspec_foreach,
        .description = "Chanspec (channel/band/bw/sideband composite)"
    },
    {
        .pattern = "^wl[0-9]+_nctrlsb$",
        .get = nvramodl_special_nctrlsb_get,
        .set = nvramodl_special_nctrlsb_set,
        .foreach = nvramodl_special_nctrlsb_foreach,
        .description = "Control sideband with auto-calculation"
    },
    {
        .pattern = "^wl[0-9]+_channel$",
        .get = nvramodl_special_channel_get,
        .set = nvramodl_special_channel_set,
        .foreach = nvramodl_special_channel_foreach,
        .description = "Radio channel (race-free ChannelConfigured mirror on Neo BDK, direct Channel read on prplOS)"
    },
    {
        .pattern = "^lan[0-9a-fA-F]*_wps_oob$",
        .get = nvramodl_special_lan_wps_oob_get,
        .set = nvramodl_special_lan_wps_oob_set,
        .foreach = nvramodl_special_lan_wps_oob_foreach,
        .description = "WPS out-of-band config per bridge"
    },
    {
        .pattern = "^lan[0-9a-fA-F]*_ifname$",
        .get = nvramodl_special_lan_ifname_get,
        .set = handle_read_only_set,  /* returns NVXLATE_NOT_IMPLEMENTED */
        .foreach = nvramodl_special_lan_ifname_foreach,
        .description = "Bridge interface name by index (read-only)"
    },
    {
        .pattern = "^lan[0-9a-fA-F]*_ifnames$",
        .get = nvramodl_special_lan_ifnames_get,
        .set = nvramodl_special_lan_ifnames_set,
        .foreach = nvramodl_special_lan_ifnames_foreach,
        .description = "Bridge children interfaces"
    },
    {
        .pattern = "^map_bss_names$",
        .get = nvramodl_special_mbss_names_get,
        .set = nvramodl_special_mbss_names_set,
        .foreach = nvramodl_special_mbss_names_foreach,
        .description = "WBD Multi-AP BSS Names list"
    },
    {
        .pattern = NULL,
        .match_func = nvramodl_special_mbss_param_match,
        .get = nvramodl_special_mbss_param_get,
        .set = nvramodl_special_mbss_param_set,
        .foreach = nvramodl_special_mbss_param_foreach,
        .cleanup = nvramodl_special_mbss_param_cleanup,
        .description = "WBD Multi-AP mapbss parameters (e.g. <prefix>_ssid)"
    },
    {
        .pattern = "^ap_friendly_name$",
        .get = handle_ap_friendly_name_get,
        .set = handle_read_only_set,  /* returns NVXLATE_NOT_IMPLEMENTED */
        .description = "Device friendly name from Device.DeviceInfo"
    },
    {
        .pattern = "^ap_serial_number$",
        .get = handle_ap_serial_number_get,
        .set = handle_read_only_set,  /* returns NVXLATE_NOT_IMPLEMENTED */
        .description = "Device serial number from Device.DeviceInfo"
    },
    {
        .pattern = "^ap_vendor$",
        .get = handle_ap_vendor_get,
        .set = handle_read_only_set,  /* returns NVXLATE_NOT_IMPLEMENTED */
        .description = "Device manufacturer from Device.DeviceInfo"
    },
    {
        .pattern = "^wl([0-9]+(\\.[0-9]+)?)?_lan_ipv4addr$",
        .get = nvramodl_special_wl_lan_ipv4addr_get,
        .set = handle_read_only_set,  /* returns NVXLATE_NOT_IMPLEMENTED */
        .foreach = NULL,  /* read-only runtime state, no foreach needed */
        .description = "WiFi interface bridge IPv4 address"
    },
    {
        .pattern = "^mobappd_pairing_([0-9]+)_([a-z]+)(_[a-z]+)?$",
        .get = nvramodl_special_mobappd_pairing_get,
        .set = nvramodl_special_mobappd_pairing_set,
        .foreach = nvramodl_special_mobappd_pairing_foreach,
        .description = "Mobile App pairing parameters"
    },
    /* Sentinel */
    { .pattern = NULL }
};

/*=============================================================================
 * Init / Cleanup (compile regex patterns)
 *============================================================================*/

NvxlateRet nvramodl_special_init(void)
{
    NvramodlSpecialHandler *h;

    for (h = s_special_handlers; h->pattern != NULL || h->match_func != NULL; h++) {
        h->is_compiled = 0;
        if (h->pattern != NULL) {
            int rc = regcomp(&h->regex, h->pattern, REG_EXTENDED | REG_NOSUB);
            if (rc != 0) {
                char errbuf[128];
                regerror(rc, &h->regex, errbuf, sizeof(errbuf));
                bcmuLog_error("nvramodl_special_init: Failed to compile regex '%s': %s",
                              h->pattern, errbuf);
                /* Continue - this handler just won't match */
            } else {
                h->is_compiled = 1;
            }
        }
    }

    return NVXLATE_OK;
}

void nvramodl_special_cleanup(void)
{
    NvramodlSpecialHandler *h;

    for (h = s_special_handlers; h->pattern != NULL || h->match_func != NULL; h++) {
        if (h->is_compiled) {
            regfree(&h->regex);
            h->is_compiled = 0;
        }
        if (h->cleanup != NULL) {
            h->cleanup();
        }
    }
}

/*=============================================================================
 * Dispatch (match NVRAM name to handler)
 *============================================================================*/

static NvramodlSpecialHandler *find_handler(const char *nvname)
{
    NvramodlSpecialHandler *h;

    for (h = s_special_handlers; h->pattern != NULL || h->match_func != NULL; h++) {
        /* Try custom match function first */
        if (h->match_func != NULL) {
            if (h->match_func(nvname)) {
                return h;
            }
            continue;
        }
        /* Try regex match */
        if (h->pattern != NULL && h->is_compiled) {
            if (regexec(&h->regex, nvname, 0, NULL, 0) == 0) {
                return h;
            }
        }
    }

    return NULL;
}

NvxlateRet nvramodl_special_get(const char *nvname, char *value, size_t size)
{
    NvramodlSpecialHandler *h = find_handler(nvname);
    if (h == NULL || h->get == NULL) {
        return NVXLATE_NOT_FOUND;
    }
    return h->get(nvname, value, size);
}

NvxlateRet nvramodl_special_set(const char *nvname, const char *value)
{
    NvramodlSpecialHandler *h = find_handler(nvname);
    if (h == NULL || h->set == NULL) {
        return NVXLATE_NOT_FOUND;
    }
    return h->set(nvname, value);
}

NvxlateRet nvramodl_special_unset(const char *nvname)
{
    const NvramodlSpecialHandler *h = find_handler(nvname);
    if (h == NULL) {
        return NVXLATE_NOT_FOUND;
    }
    /* For special handlers, unset is tracked by the unset list.
     * The special handler itself doesn't need to do anything. */
    return NVXLATE_OK;
}

NvxlateRet nvramodl_special_foreach(nvxlate_foreach_func func, void *data)
{
    NvramodlSpecialHandler *h;

    for (h = s_special_handlers; h->pattern != NULL || h->match_func != NULL; h++) {
        if (h->foreach != NULL) {
            NvxlateRet ret = h->foreach(func, data);
            if (ret != NVXLATE_OK) {
                return ret;
            }
        }
    }

    return NVXLATE_OK;
}

static NvxlateRet handle_ap_friendly_name_get(const char *nvname, char *value, size_t size)
{
    (void)nvname;
#ifdef BUILD_NEO_BDK
    return nvramodl_query_md_parameter("com.broadcom.devinfo_md", "Device.DeviceInfo.FriendlyName", value, size);
#else
    if (value != NULL && size > 0) {
        value[0] = '\0';
    }
    bcmuLog_notice("%s: not implemented under prplOS build", __FUNCTION__);
    return NVXLATE_NOT_IMPLEMENTED;
#endif
}

static NvxlateRet handle_ap_serial_number_get(const char *nvname, char *value, size_t size)
{
    (void)nvname;
#ifdef BUILD_NEO_BDK
    return nvramodl_query_md_parameter("com.broadcom.devinfo_md", "Device.DeviceInfo.SerialNumber", value, size);
#else
    if (value != NULL && size > 0) {
        value[0] = '\0';
    }
    bcmuLog_notice("%s: not implemented under prplOS build", __FUNCTION__);
    return NVXLATE_NOT_IMPLEMENTED;
#endif
}

static NvxlateRet handle_ap_vendor_get(const char *nvname, char *value, size_t size)
{
    (void)nvname;
#ifdef BUILD_NEO_BDK
    return nvramodl_query_md_parameter("com.broadcom.devinfo_md", "Device.DeviceInfo.Manufacturer", value, size);
#else
    if (value != NULL && size > 0) {
        value[0] = '\0';
    }
    bcmuLog_notice("%s: not implemented under prplOS build", __FUNCTION__);
    return NVXLATE_NOT_IMPLEMENTED;
#endif
}

