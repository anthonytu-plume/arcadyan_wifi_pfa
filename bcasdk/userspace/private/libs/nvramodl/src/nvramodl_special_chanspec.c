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
 * nvramodl_special_chanspec.c - Special handlers for wl%d_chanspec NVRAM variables
 *
 * Implements chanspec (channel specification) handlers that convert between
 * chanspec string format and TR-181 data model parameters. Handles complex
 * multi-field logic for channel, band, bandwidth, and sideband configuration.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <limits.h>

#include <nvxlate/nvxlate_ret.h>
#include <nvxlate/nvxlate_chanspec.h>
#include <nvxlate/nvxlate_nvn.h>
#include "nvramodl_special_chanspec.h"
#include "nvramodl_helper.h"
#include "nvramodl_amxb.h"
#include "nvramodl_mapping.h"
#include "nvramodl.h"
#include "gen_value_mappers.h"
#include "bcm_ulog.h"

static NvxlateRet _get_auto_channel(int radio_index, int *autoChannel);
static NvxlateRet _set_auto_channel(int radio_index, int enable);
static NvxlateRet _retrieve_chanspec_from_odl(int radio_index, NvxlateChanspec *chanspec);
static NvxlateRet _set_chanspec_to_odl(int radio_index, const NvxlateChanspec *chanspec);
static const char *_sb_string_to_tr181_extension(const char *sb_string);
static const char *_tr181_extension_to_sb_string(const char *extension_ch, NvxlateBandwidth bandwidth);
static NvxlateBandwidth _parse_tr181_bandwidth(const char *bw_str, NvxlateBand band);

NvxlateRet nvramodl_special_chanspec_get(const char *nvname, char *value, size_t size)
{
    int radio_index, bssid_index;
    char buf[32] = {0};
    NvxlateChanspec chanspec = {0};
    NvxlateRet ret;

    assert(nvname);
    assert(value);

    ret = nvxlate_nvn_disassemble(nvname, &radio_index, &bssid_index, buf, sizeof(buf));
    if (ret != NVXLATE_OK) {
        bcmuLog_error("Failed to parse nvname: %s", nvname);
        return ret;
    }

    ret = _retrieve_chanspec_from_odl(radio_index, &chanspec);
    if (ret != NVXLATE_OK) {
        bcmuLog_error("Failed to retrieve chanspec information from odl!");
        return ret;
    }
    ret = nvxlate_chanspec_to_string(&chanspec, value, size);
    return ret;
}

NvxlateRet nvramodl_special_chanspec_set(const char *nvname, const char *value)
{
    int radio_index, bssid_index;
    char buf[32] = {0};
    NvxlateChanspec chanspec = {0};
    NvxlateRet ret;

    assert(nvname);
    assert(value);

    ret = nvxlate_nvn_disassemble(nvname, &radio_index, &bssid_index, buf, sizeof(buf));
    if (ret != NVXLATE_OK) {
        bcmuLog_error("Failed to parse nvname: %s", nvname);
        return ret;
    }

    /* Parse chanspec string */
    ret = nvxlate_chanspec_parse(value, &chanspec);
    if (ret != NVXLATE_OK) {
        bcmuLog_error("Failed to parse chanspec from %s, ret=%d", value, ret);
        return ret;
    }

    if (chanspec.channel != 0) {
        /* Set specific channel configuration */
        ret = _set_chanspec_to_odl(radio_index, &chanspec);
        if (ret != NVXLATE_OK) {
            bcmuLog_error("Failed to set chanspec to ODL!");
            return ret;
        }

        /* Disable auto channel */
        ret = _set_auto_channel(radio_index, 0);
        if (ret != NVXLATE_OK) {
            bcmuLog_error("Failed to disable auto channel");
            return ret;
        }
    } else {
        /* Channel 0 means enable auto channel */
        ret = _set_auto_channel(radio_index, 1);
        if (ret != NVXLATE_OK) {
            bcmuLog_error("Failed to enable auto channel");
            return ret;
        }
    }

    return NVXLATE_OK;
}

/*
 * Channel's own TR-181 read action (radio_get_parameter -> handler_get_channel)
 * live-queries the wl driver on every read, so a plain 1:1 mapping to
 * "Channel" races wlssk's apply pass exactly like chanspec/nctrlsb do. Unlike
 * those, "channel" needs no composite parsing - it only needs to read a
 * different, race-free parameter (NVRAMODL_RADIO_CHANNEL_READ_PARAM):
 * X_BROADCOM_COM_ChannelConfigured, which tr181-wifi mirrors from every
 * "Channel" write (nvram-originated or external) independent of whether the
 * driver has applied it yet. pwhm has no such mirror, so it reads "Channel". SET is
 * unchanged from the plain mapping this replaces - it still writes "Channel"
 * directly, going through Channel's own validation and staying the single
 * write entry point external entities (e.g. TR-069) also use.
 */
NvxlateRet nvramodl_special_channel_get(const char *nvname, char *value, size_t size)
{
    int radio_index, bssid_index;
    char buf[32] = {0};
    char obj_path[NVRAMODL_MAX_TR181_PATH];
    NvxlateRet ret;

    assert(nvname);
    assert(value);

    ret = nvxlate_nvn_disassemble(nvname, &radio_index, &bssid_index, buf, sizeof(buf));
    if (ret != NVXLATE_OK) {
        bcmuLog_error("Failed to parse nvname: %s", nvname);
        return ret;
    }

    snprintf(obj_path, sizeof(obj_path), "Device.WiFi.Radio.%d.", radio_index + 1);

    return nvramodl_amxb_get_param(obj_path, NVRAMODL_RADIO_CHANNEL_READ_PARAM, value, size);
}

NvxlateRet nvramodl_special_channel_set(const char *nvname, const char *value)
{
    int radio_index, bssid_index;
    char buf[32] = {0};
    char obj_path[NVRAMODL_MAX_TR181_PATH];
    NvxlateRet ret;

    assert(nvname);
    assert(value);

    ret = nvxlate_nvn_disassemble(nvname, &radio_index, &bssid_index, buf, sizeof(buf));
    if (ret != NVXLATE_OK) {
        bcmuLog_error("Failed to parse nvname: %s", nvname);
        return ret;
    }

    snprintf(obj_path, sizeof(obj_path), "Device.WiFi.Radio.%d.", radio_index + 1);

    return nvramodl_amxb_set_param(obj_path, "Channel", value);
}

NvxlateRet nvramodl_special_channel_foreach(nvxlate_foreach_func foreach_func, void *data)
{
    int num_radios, i;
    char obj_path[NVRAMODL_MAX_TR181_PATH];
    char nvname[NVXLATE_MAX_NVNAME_SIZE];
    char value[NVXLATE_MAX_NVVALUE_SIZE];

    num_radios = nvramodl_get_num_radio_instances();
    for (i = 0; i < num_radios; i++)
    {
        NvxlateRet ret;

        snprintf(obj_path, sizeof(obj_path), "Device.WiFi.Radio.%d.", i + 1);
        ret = nvramodl_amxb_get_param(obj_path, NVRAMODL_RADIO_CHANNEL_READ_PARAM,
                                      value, sizeof(value));
        if (ret != NVXLATE_OK) continue;

        ret = nvxlate_nvn_generate("channel", i, -1, (char *)&nvname, sizeof(nvname));
        if (ret == NVXLATE_OK)
        {
            foreach_func(nvname, value, data);
        }
    }
    return NVXLATE_OK;
}

NvxlateRet nvramodl_special_chanspec_foreach(nvxlate_foreach_func foreach_func, void *data)
{
    int num_radios, i;
    NvxlateChanspec chanspec;
    char nvname[NVXLATE_MAX_NVNAME_SIZE];
    char value[NVXLATE_MAX_NVVALUE_SIZE];

    num_radios = nvramodl_get_num_radio_instances();
    for (i = 0; i < num_radios; i++)
    {
        NvxlateRet ret;

        ret = _retrieve_chanspec_from_odl(i, &chanspec);
        if (ret != NVXLATE_OK) continue;
        ret = nvxlate_chanspec_to_string(&chanspec, (char *)&value, sizeof(value));
        if (ret != NVXLATE_OK) continue;

        ret = nvxlate_nvn_generate("chanspec", i, -1, (char *)&nvname, sizeof(nvname));
        if (ret == NVXLATE_OK)
        {
            foreach_func(nvname, value, data);
        }
    }
    return NVXLATE_OK;
}

NvxlateRet nvramodl_special_nctrlsb_get(const char *nvname, char *value, size_t size)
{
    int radio_index, bssid_index;
    char buf[64] = {0};
    char obj_path[NVRAMODL_MAX_TR181_PATH];
    NvxlateRet ret;

    assert(nvname);
    assert(value);

    ret = nvxlate_nvn_disassemble(nvname, &radio_index, &bssid_index, buf, sizeof(buf));
    if (ret != NVXLATE_OK) {
        bcmuLog_error("Failed to parse nvname: %s", nvname);
        return ret;
    }

    snprintf(obj_path, sizeof(obj_path), "Device.WiFi.Radio.%d.", radio_index + 1);

    /* Get mdmsideband (ExtensionChannel) */
    ret = nvramodl_amxb_get_param(obj_path, "ExtensionChannel", buf, sizeof(buf));
    if (ret != NVXLATE_OK) {
        return ret;
    }

    /* Convert TR-181 ExtensionChannel to nvram value */
    ret = vmap_WLCTRLSB(buf, value, size, TR181_TO_NVRAM);
    if (ret != NVXLATE_OK) {
        return NVXLATE_INVALID_PARAM;
    }

    bcmuLog_debug("%s=%s", nvname, value);

    if (strcmp(value, "Auto") != 0) {
        /* Control Sideband != "Auto" */
        return NVXLATE_OK;
    }

    /* Handle Control Sideband == "Auto" */
    NvxlateChanspec chanspec = {0};

    bcmuLog_debug("Auto Control Sideband : %s=%s", nvname, value);

    ret = _retrieve_chanspec_from_odl(radio_index, &chanspec);
    if (ret != NVXLATE_OK) {
        bcmuLog_error("Failed to retrieve chanspec for wl%d, ret=%d", radio_index, ret);
        return ret;
    }

    const char *str = nvxlate_sb_to_string(chanspec.ctlsb_index, chanspec.bandwidth);
    if (str != NULL) {
        strncpy(value, str, size - 1);
        value[size - 1] = '\0';
        return NVXLATE_OK;
    }

    return NVXLATE_GENERIC_ERROR;
}

NvxlateRet nvramodl_special_nctrlsb_set(const char *nvname, const char *value)
{
    int radio_index, bssid_index;
    char buf[32] = {0};
    char obj_path[NVRAMODL_MAX_TR181_PATH];
    NvxlateRet ret;

    assert(nvname);
    assert(value);

    ret = nvxlate_nvn_disassemble(nvname, &radio_index, &bssid_index, buf, sizeof(buf));
    if (ret != NVXLATE_OK) {
        bcmuLog_error("Failed to parse nvname: %s", nvname);
        return ret;
    }

    snprintf(obj_path, sizeof(obj_path), "Device.WiFi.Radio.%d.", radio_index + 1);

    /* Convert nvram value to TR-181 ExtensionChannel */
    char ext_buf[64] = {0};
    ret = vmap_WLCTRLSB(value, ext_buf, sizeof(ext_buf), NVRAM_TO_TR181);
    if (ret != NVXLATE_OK) {
        return NVXLATE_INVALID_PARAM;
    }

    return nvramodl_amxb_set_param(obj_path, "ExtensionChannel", ext_buf);
}

NvxlateRet nvramodl_special_nctrlsb_foreach(nvxlate_foreach_func foreach_func, void *data)
{
    int num_radios, i;
    char nvname[NVXLATE_MAX_NVNAME_SIZE];
    char value[NVXLATE_MAX_NVVALUE_SIZE];

    num_radios = nvramodl_get_num_radio_instances();
    for (i = 0; i < num_radios; i++)
    {
        NvxlateRet ret = nvxlate_nvn_generate("nctrlsb", i, -1, nvname, sizeof(nvname));
        if (ret == NVXLATE_OK)
        {
            ret = nvramodl_special_nctrlsb_get(nvname, value, sizeof(value));
            if (ret == NVXLATE_OK)
            {
                foreach_func(nvname, value, data);
            }
        }
    }
    return NVXLATE_OK;
}

/*=============================================================================
 * Internal Utility Function Implementations
 *============================================================================*/

static const char *_band_to_tr181_string(NvxlateBand band)
{
    switch (band) {
        case NVXLATE_BAND_2G:
            return "2.4GHz";
        case NVXLATE_BAND_5G:
            return "5GHz";
        case NVXLATE_BAND_6G:
            return "6GHz";
        default:
            return NULL;
    }
}

static NvxlateRet _get_auto_channel(int radio_index, int *autoChannel)
{
    char buf[32] = {0};
    char obj_path[NVRAMODL_MAX_TR181_PATH];
    NvxlateRet ret;

    snprintf(obj_path, sizeof(obj_path), "Device.WiFi.Radio.%d.", radio_index + 1);
    ret = nvramodl_amxb_get_param(obj_path, "AutoChannelEnable", buf, sizeof(buf));
    if (ret != NVXLATE_OK) {
        return ret;
    }

    *autoChannel = (strcmp(buf, "true") == 0 || strcmp(buf, "1") == 0) ? 1 : 0;
    return NVXLATE_OK;
}

static NvxlateRet _set_auto_channel(int radio_index, int enable)
{
    char buf[32] = {0};
    char obj_path[NVRAMODL_MAX_TR181_PATH];

    snprintf(obj_path, sizeof(obj_path), "Device.WiFi.Radio.%d.", radio_index + 1);
    snprintf(buf, sizeof(buf), "%s", enable ? "true" : "false");

    return nvramodl_amxb_set_param(obj_path, "AutoChannelEnable", buf);
}

static NvxlateRet _retrieve_chanspec_from_odl(int radio_index, NvxlateChanspec *chanspec)
{
    char buf[64] = {0};
    char obj_path[NVRAMODL_MAX_TR181_PATH];
    char vendor_obj_path[NVRAMODL_MAX_TR181_PATH];
    NvxlateRet ret;
    unsigned int control_channel = 0;

    snprintf(obj_path, sizeof(obj_path), "Device.WiFi.Radio.%d.", radio_index + 1);
    snprintf(vendor_obj_path, sizeof(vendor_obj_path), "%s%s", obj_path, NVRAMODL_RADIO_VENDOR_SUBOBJ);

    /* OperatingFrequencyBand (band) */
    ret = nvramodl_amxb_get_param(obj_path, "OperatingFrequencyBand", buf, sizeof(buf));
    if (ret != NVXLATE_OK) {
        bcmuLog_error("Failed to retrieve OperatingFrequencyBand from odl!");
        return ret;
    }

    chanspec->band = nvxlate_string_to_band(buf);

    /* SupportedChannelBandwidth (bw_cap), fallback to OperatingChannelBandwidth (bw) */
    ret = nvramodl_amxb_get_param(vendor_obj_path, "SupportedChannelBandwidth", buf, sizeof(buf));
    if (ret != NVXLATE_OK) {
        bcmuLog_error("Failed to retrieve SupportedChannelBandwidth from odl!");
        return ret;
    }

    if (strcmp(buf, "Auto") == 0) {
        /* If SupportedChannelBandwidth is Auto, use the value stored in OperatingChannelBandwidth ("bw") */
        ret = nvramodl_amxb_get_param(obj_path, "OperatingChannelBandwidth", buf, sizeof(buf));
    }
    if (ret == NVXLATE_OK) {
        chanspec->bandwidth = _parse_tr181_bandwidth(buf, chanspec->band);
    } else {
        bcmuLog_error("Failed to extract bandwidth from odl!");
        return ret;
    }

    /*
     * Channel (control/primary channel) - read before ExtensionChannel calculation.
     * On tr181-wifi, NVRAMODL_RADIO_CHANNEL_READ_PARAM is
     * X_BROADCOM_COM_ChannelConfigured rather than Channel itself: Channel's
     * own read action live-queries the wl driver on every read (see
     * handler_get_channel() in tr181-wifi), which races wlssk's apply pass after
     * a commit. ChannelConfigured is mirrored from every Channel write (see
     * handle_radio_channel_changed() in tr181-wifi) and reflects the configured
     * value independent of whether the driver has caught up yet.
     */
    int autoChannel = 0;
    ret = _get_auto_channel(radio_index, &autoChannel);
    if (ret == NVXLATE_OK && autoChannel != 0) {
        /* If AutoChannel is enabled, control_channel is 0 */
        control_channel = 0;
    } else {
        ret = nvramodl_amxb_get_param(obj_path, NVRAMODL_RADIO_CHANNEL_READ_PARAM,
                                      buf, sizeof(buf));
        if (ret == NVXLATE_OK) {
            long int ch = strtol(buf, NULL, 10);
            if (ch > 0 && ch < LONG_MAX) {
                control_channel = (unsigned int)ch;
            }
        } else {
            bcmuLog_error("Failed to retrieve configured channel from odl!");
            return ret;
        }
    }

    /* ExtensionChannel (nctrlsb) */
    ret = nvramodl_amxb_get_param(obj_path, "ExtensionChannel", buf, sizeof(buf));
    if (ret == NVXLATE_OK)
    {
        if (strcmp(buf, "Auto") == 0 && chanspec->bandwidth == NVXLATE_BW_40 && chanspec->band == NVXLATE_BAND_2G) {
            /* Handle Auto Side Band Select for 2.4GHz 40MHz */
            int sb_index = nvxlate_string_to_sb((control_channel < 8) ? "lower" : "upper", NVXLATE_BW_40);
            chanspec->ctlsb_index = (sb_index >= 0) ? (unsigned int)sb_index : 0;
        } else {
            /* Convert TR-181 ExtensionChannel to sideband string, then to sb_index
             * This handles both basic TR-181 values and Broadcom extensions
             */
            const char *sb_string = _tr181_extension_to_sb_string(buf, chanspec->bandwidth);

            if (sb_string != NULL)
            {
                int sb_index = nvxlate_string_to_sb(sb_string, chanspec->bandwidth);
                if (sb_index >= 0)
                {
                    chanspec->ctlsb_index = (unsigned int)sb_index;
                }
                else
                {
                    /* If conversion fails, ctlsb_index remains 0 (default) */
                    chanspec->ctlsb_index = 0;
                }
            }
        }
    }

    /* Convert control channel to center channel using nvxlate utility */
    if (control_channel > 0) {
        nvxlate_chanspec_set_ctrl_channel(chanspec, control_channel);
    }

    /* For 80+80 channels, read segment information */
    if (chanspec->bandwidth == NVXLATE_BW_8080) {
        unsigned int seg0 = 0, seg1 = 0;
        ret = nvramodl_amxb_get_param(obj_path, "CenterFrequencySegment0", buf, sizeof(buf));
        if (ret == NVXLATE_OK) {
            long int ch = strtol(buf, NULL, 10);
            if (ch > 0 && ch < LONG_MAX) {
                seg0 = (unsigned int)ch;
            }
        }

        ret = nvramodl_amxb_get_param(obj_path, "CenterFrequencySegment1", buf, sizeof(buf));
        if (ret == NVXLATE_OK) {
            long int ch = strtol(buf, NULL, 10);
            if (ch > 0 && ch < LONG_MAX) {
                seg1 = (unsigned int)ch;
            }
        }

        if (seg0 > 0 && seg1 > 0) {
            nvxlate_chanspec_set_8080_segments(chanspec, seg0, seg1);
        } else {
            /* Fallback defaults if not found or invalid */
            nvxlate_chanspec_set_8080_segments(chanspec, 42, 155);
        }
    }

    /* For 320MHz 6GHz channels, read bandscheme */
    if (chanspec->bandwidth == NVXLATE_BW_320 && chanspec->band == NVXLATE_BAND_6G) {
        ret = nvramodl_amxb_get_param(vendor_obj_path, NVRAMODL_RADIO_BANDSCHEME_PARAM,
                                      buf, sizeof(buf));
        if (ret == NVXLATE_OK) {
            long int scheme = strtol(buf, NULL, 10);
            if (scheme >= 0 && scheme < LONG_MAX) {
                chanspec->bandscheme = (unsigned int)scheme;
            }
        }
    }

    return NVXLATE_OK;
}

static NvxlateRet _set_chanspec_to_odl(int radio_index, const NvxlateChanspec *chanspec)
{
    char buf[64] = {0};
    char obj_path[NVRAMODL_MAX_TR181_PATH];
    char vendor_obj_path[NVRAMODL_MAX_TR181_PATH];
    NvxlateRet ret;
    unsigned int control_channel;
    const char *band_str, *bw_str;

    snprintf(obj_path, sizeof(obj_path), "Device.WiFi.Radio.%d.", radio_index + 1);
    snprintf(vendor_obj_path, sizeof(vendor_obj_path), "%s%s", obj_path, NVRAMODL_RADIO_VENDOR_SUBOBJ);

    /* Set OperatingFrequencyBand */
    band_str = _band_to_tr181_string(chanspec->band);
    if (!band_str)
    {
        bcmuLog_error("Unknown band in chanspec: %d", chanspec->band);
        return NVXLATE_INVALID_PARAM;
    }

    ret = nvramodl_amxb_set_param(obj_path, "OperatingFrequencyBand", band_str);
    if (ret != NVXLATE_OK)
    {
        bcmuLog_error("Failed to set OperatingFrequencyBand");
        return ret;
    }

    /* Set OperatingChannelBandwidth */
    bw_str = nvxlate_bw_to_string(chanspec->bandwidth);
    if (chanspec->bandscheme != 0)
    {
        /* We assume if bandscheme is not 0, the bandwidth must be NVXLATE_BW_320. */
        snprintf(buf, sizeof(buf), "%sMHz-%u", bw_str, chanspec->bandscheme);
    }
    else
    {
        snprintf(buf, sizeof(buf), "%sMHz", bw_str);
    }

    ret = nvramodl_amxb_set_param(obj_path, "OperatingChannelBandwidth", buf);
    if (ret != NVXLATE_OK)
    {
        bcmuLog_error("Failed to set OperatingChannelBandwidth");
        return ret;
    }

    /* Set SupportedChannelBandwidth if it's not Auto */
    ret = nvramodl_amxb_get_param(vendor_obj_path, "SupportedChannelBandwidth", buf, sizeof(buf));
    if (ret == NVXLATE_OK && strcmp(buf, "Auto") != 0)
    {
        unsigned int bw_cap = nvxlate_bw_to_mhz(chanspec->bandwidth);
        snprintf(buf, sizeof(buf), "%uMHz", bw_cap);
        ret = nvramodl_amxb_set_param(vendor_obj_path, "SupportedChannelBandwidth", buf);
        if (ret != NVXLATE_OK)
        {
            bcmuLog_error("Failed to set SupportedChannelBandwidth");
            return ret;
        }
    }

    /* Set ExtensionChannel (sideband) */
    const char *sb_string = nvxlate_sb_to_string(chanspec->ctlsb_index, chanspec->bandwidth);
    const char *extension_ch = _sb_string_to_tr181_extension(sb_string);

    if (extension_ch != NULL)
    {
        ret = nvramodl_amxb_set_param(obj_path, "ExtensionChannel", extension_ch);
        if (ret != NVXLATE_OK)
        {
            bcmuLog_error("Failed to set ExtensionChannel with %s", extension_ch);
            return ret;
        }
    }

    /* Set Channel (control/primary channel) */
    control_channel = nvxlate_chanspec_get_ctrl_channel(chanspec);
    snprintf(buf, sizeof(buf), "%u", control_channel);
    ret = nvramodl_amxb_set_param(obj_path, "Channel", buf);
    if (ret != NVXLATE_OK)
    {
        bcmuLog_error("Failed to set Channel");
        return ret;
    }

    /* Set seg0 and seg1 for 80+80MHz channels */
    if (chanspec->bandwidth == NVXLATE_BW_8080 && chanspec->band == NVXLATE_BAND_5G)
    {
        unsigned int seg0 = 42;
        unsigned int seg1 = 155;

        ret = nvxlate_chanspec_get_8080_segments(chanspec, &seg0, &seg1);
        if (ret != NVXLATE_OK)
        {
            bcmuLog_error("Failed to get 80+80 segments");
            return ret;
        }

        snprintf(buf, sizeof(buf), "%u", seg0);
        ret = nvramodl_amxb_set_param(obj_path, "CenterFrequencySegment0", buf);
        if (ret != NVXLATE_OK)
        {
            bcmuLog_error("Failed to set CenterFrequencySegment0");
            return ret;
        }

        snprintf(buf, sizeof(buf), "%u", seg1);
        ret = nvramodl_amxb_set_param(obj_path, "CenterFrequencySegment1", buf);
        if (ret != NVXLATE_OK)
        {
            bcmuLog_error("Failed to set CenterFrequencySegment1");
            return ret;
        }
    }

    /* Set bandscheme for 320MHz 6GHz channels */
    if (chanspec->bandwidth == NVXLATE_BW_320 && chanspec->band == NVXLATE_BAND_6G)
    {
        snprintf(buf, sizeof(buf), "%u", chanspec->bandscheme);
        ret = nvramodl_amxb_set_param(vendor_obj_path, NVRAMODL_RADIO_BANDSCHEME_PARAM, buf);
        if (ret != NVXLATE_OK)
        {
            bcmuLog_error("Failed to set BandScheme");
            return ret;
        }
    }

    return NVXLATE_OK;
}

static const char *_tr181_extension_to_sb_string(const char *extension_ch, NvxlateBandwidth bandwidth)
{
    static char sb_buf[32];

    if (!extension_ch || extension_ch[0] == '\0') {
        return NULL;
    }

    if (vmap_WLCTRLSB(extension_ch, sb_buf, sizeof(sb_buf), TR181_TO_NVRAM) == NVXLATE_OK) {
        return sb_buf;
    }

    /* Default for unrecognized values */
    return NULL;
}

static const char *_sb_string_to_tr181_extension(const char *sb_string)
{
    static char ext_buf[64];

    if (!sb_string) {
        return "Auto";
    }

    if (vmap_WLCTRLSB(sb_string, ext_buf, sizeof(ext_buf), NVRAM_TO_TR181) == NVXLATE_OK) {
        return ext_buf;
    }

    return "Auto"; /* Default fallback */
}

static NvxlateBandwidth _parse_tr181_bandwidth(const char *bw_str, NvxlateBand band)
{
    if (!bw_str || strcmp(bw_str, "Auto") == 0) {
        goto use_default;
    }

    if (strcmp(bw_str, "80+80MHz") == 0) {
        return NVXLATE_BW_8080;
    }

    long int bw_mhz = strtol(bw_str, NULL, 10);
    if (bw_mhz > 0 && bw_mhz < LONG_MAX) {
        return nvxlate_mhz_to_bw((unsigned int)bw_mhz);
    }

use_default:
    return nvxlate_get_default_bw(band);
}
