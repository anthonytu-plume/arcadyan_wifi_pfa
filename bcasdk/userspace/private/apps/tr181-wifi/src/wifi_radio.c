/***********************************************************************
 *
 *
<:copyright-BRCM:2026:proprietary:standard

   Copyright (c) 2026 Broadcom
   All Rights Reserved

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
 ************************************************************************/
#include <string.h>

#include <wlsysutil.h>

#include "wifi_radio.h"
#include "wifi_main.h"
#include "keys.h"
#include "debug.h"

#include <amxutils/amx_utils.h>
#include <os_defs.h>
#include "wifi_util.h"

#define MDMVS_BELOWCONTROLCHANNEL "BelowControlChannel"
#define MDMVS_ABOVECONTROLCHANNEL "AboveControlChannel"

#define MDMVS_X_BROADCOM_COM_ABOVECTRLCHLL "X_BROADCOM_COM_AboveCtrlChLL"
#define MDMVS_X_BROADCOM_COM_ABOVECTRLCHLU "X_BROADCOM_COM_AboveCtrlChLU"
#define MDMVS_X_BROADCOM_COM_CTRLCHLLLLL "X_BROADCOM_COM_CtrlChLLLLL"
#define MDMVS_X_BROADCOM_COM_BELOWCTRLCHUL "X_BROADCOM_COM_BelowCtrlChUL"
#define MDMVS_X_BROADCOM_COM_BELOWCTRLCHUU "X_BROADCOM_COM_BelowCtrlChUU"
#define MDMVS_X_BROADCOM_COM_ABOVECTRLCHLLL "X_BROADCOM_COM_AboveCtrlChLLL"
#define MDMVS_X_BROADCOM_COM_ABOVECTRLCHLLU "X_BROADCOM_COM_AboveCtrlChLLU"
#define MDMVS_X_BROADCOM_COM_ABOVECTRLCHLUL "X_BROADCOM_COM_AboveCtrlChLUL"
#define MDMVS_X_BROADCOM_COM_ABOVECTRLCHLUU "X_BROADCOM_COM_AboveCtrlChLUU"
#define MDMVS_X_BROADCOM_COM_BELOWCTRLCHULL "X_BROADCOM_COM_BelowCtrlChULL"
#define MDMVS_X_BROADCOM_COM_BELOWCTRLCHULU "X_BROADCOM_COM_BelowCtrlChULU"
#define MDMVS_X_BROADCOM_COM_BELOWCTRLCHUUL "X_BROADCOM_COM_BelowCtrlChUUL"
#define MDMVS_X_BROADCOM_COM_BELOWCTRLCHUUU "X_BROADCOM_COM_BelowCtrlChUUU"

#define CH_MIN_2G_CHANNEL     1u  /* Min channel in 2G band */
#define CH_MAX_2G_CHANNEL    14u  /* Max channel in 2G band */

#define CH_MIN_5G_CHANNEL    36u  /* Min channel in 5G band */
#define CH_MAX_5G_CHANNEL   181u  /* Max channel in 5G band */

#define CH_MIN_6G_CHANNEL     1u  /* Min channel in 6G band */
#define CH_MAX_6G_CHANNEL   233u  /* Max channel in 6G band */

/* One channel is 5MHz wide. These defines return the number of channels in a given bandwidth: */
#define CH_320MHZ_APART      64u
#define CH_160MHZ_APART      32u
#define CH_80MHZ_APART       16u
#define CH_40MHZ_APART        8u
#define CH_20MHZ_APART        4u
#define CH_10MHZ_APART        2u


#define MAGIC_RADIO (0x5241444F)

typedef struct _radio_counters_t {
    uint32_t PLCP_error_count;
    uint32_t FCS_error_count;
    uint32_t invalid_mac_count;
    uint32_t packets_other_received;
    int32_t noise;
} radio_counters_t;

static const char* SB_40M_TABLE[] =
{
    MDMVS_BELOWCONTROLCHANNEL,
    MDMVS_ABOVECONTROLCHANNEL,
};

static const char* SB_80M_TABLE[] =
{
    MDMVS_X_BROADCOM_COM_ABOVECTRLCHLL,
    MDMVS_X_BROADCOM_COM_ABOVECTRLCHLU,
    MDMVS_X_BROADCOM_COM_BELOWCTRLCHUL,
    MDMVS_X_BROADCOM_COM_BELOWCTRLCHUU,
};

static const char* SB_160M_TABLE[] =
{
    MDMVS_X_BROADCOM_COM_ABOVECTRLCHLLL,
    MDMVS_X_BROADCOM_COM_ABOVECTRLCHLLU,
    MDMVS_X_BROADCOM_COM_ABOVECTRLCHLUL,
    MDMVS_X_BROADCOM_COM_ABOVECTRLCHLUU,
    MDMVS_X_BROADCOM_COM_BELOWCTRLCHULL,
    MDMVS_X_BROADCOM_COM_BELOWCTRLCHULU,
    MDMVS_X_BROADCOM_COM_BELOWCTRLCHUUL,
    MDMVS_X_BROADCOM_COM_BELOWCTRLCHUUU,
};

typedef struct _radio_priv_t {
    uint32_t magic;
    uint32_t last_changed_timestamp;

    /* TODO: Add more private data */
} radio_priv_t;

static radio_priv_t* radio_priv_create(void)
{
    radio_priv_t* priv = (radio_priv_t*)calloc(1, sizeof(radio_priv_t));
    if (priv) {
        priv->magic = MAGIC_RADIO;
        priv->last_changed_timestamp = amxutil_get_system_uptime();
    }

    return priv;
}

static void radio_priv_destroy(radio_priv_t* priv)
{
    if (priv && (priv->magic == MAGIC_RADIO)) {
        free(priv);
    }
}

/* Borrowed from rutWifi_channelToSideband */
static int radio_get_sideband_from_channel(uint32_t channel, uint32_t bw, uint32_t band, amxc_string_t* str_sideband)
{
    unsigned int begin_ch, max_ch, ch_interval;
    unsigned int sb_idx = 0, found = 0;

    if (str_sideband == NULL) {
        return -1;
    }

    if (bw == 20 || bw == 0) { // auto bandwidth or 20MHz, ignore it
        return 0;
    }

    if (band == 2)
    {
        if (bw == 40)
        {
            if (channel < 3 || channel > 13) /* channel < 3 or > 13*/ {
                amxc_string_setf(str_sideband, "%s", MDMVS_BELOWCONTROLCHANNEL);
                return 0;
            }

            if (channel < 10 && strcmp(amxc_string_get(str_sideband, 0), MDMVS_BELOWCONTROLCHANNEL) == 0) { /* channel:1~9, lower */
                return 0;
            }
            else if (channel > 4 && strcmp(amxc_string_get(str_sideband, 0), MDMVS_ABOVECONTROLCHANNEL) == 0) { /* channel:5~13, upper */
                return 0;
            } else if (channel < 10) {
                amxc_string_setf(str_sideband, "%s", MDMVS_BELOWCONTROLCHANNEL);
            } else {
                amxc_string_setf(str_sideband, "%s", MDMVS_ABOVECONTROLCHANNEL);
            }

            return 0;
        }

        if (channel < CH_MIN_2G_CHANNEL || channel > CH_MAX_2G_CHANNEL){
            amxc_string_setf(str_sideband, "%s", MDMVS_BELOWCONTROLCHANNEL);
            return 0;
        }

        begin_ch = CH_MIN_2G_CHANNEL; // 1
        max_ch = CH_MAX_2G_CHANNEL;   // 14
    }
    else if (band == 5)
    {
        if (channel < CH_MIN_5G_CHANNEL || channel > CH_MAX_5G_CHANNEL) {
            amxc_string_setf(str_sideband, "%s", MDMVS_BELOWCONTROLCHANNEL);
            return 0;
        }
        begin_ch = CH_MIN_5G_CHANNEL; // 36
        max_ch = CH_MAX_5G_CHANNEL;   // 181
    }
    else if (band == 6)
    {
        if (channel < CH_MIN_6G_CHANNEL || channel > CH_MAX_6G_CHANNEL) {
            return -1;
        }
        begin_ch = CH_MIN_6G_CHANNEL; // 1
        max_ch = CH_MAX_6G_CHANNEL;   // 233
    }
    else {
        amxc_string_setf(str_sideband, "%s", MDMVS_BELOWCONTROLCHANNEL);
        return 0;
    }

    ch_interval = (bw == 160 ? CH_160MHZ_APART :
                  (bw == 80 ? CH_80MHZ_APART : CH_40MHZ_APART));

    while (begin_ch < max_ch)
    {
        if ((channel - begin_ch) < ch_interval) //found
        {
            sb_idx = (channel - begin_ch) / CH_20MHZ_APART;
            found = 1;
            break;
        }
        else {
            begin_ch += ch_interval;
        }
    }

    if (!found) {
        amxc_string_setf(str_sideband, "%s", MDMVS_BELOWCONTROLCHANNEL);
        return 0;
    }

    if (bw == 40 && sb_idx < ARRAY_SIZE(SB_40M_TABLE))
        amxc_string_setf(str_sideband, "%s", SB_40M_TABLE[sb_idx]);
    else if (bw == 80 && sb_idx < ARRAY_SIZE(SB_80M_TABLE))
        amxc_string_setf(str_sideband, "%s", SB_80M_TABLE[sb_idx]);
    else if (bw == 160 && sb_idx < ARRAY_SIZE(SB_160M_TABLE))
        amxc_string_setf(str_sideband, "%s", SB_160M_TABLE[sb_idx]);

    return 0;
}

static void radio_adjust_extension_channel(const amxd_object_t* radio_object,
        amxc_var_t* operating_frequency_band,
        amxc_var_t* operating_channel_bandwidth,
        amxc_var_t* auto_channel_enable,
        amxc_var_t* channel,
        amxc_var_t* extension_channel,
        amxc_var_t* args_to_update)
{
    uint32_t ch = 0, band = 0, bw = 0;
    bool auto_ch_enable;
    const char* ofb = NULL;
    const char* ocbw = NULL;

    when_null(radio_object, exit);
    when_null(args_to_update, exit);

    if (channel) {
        ch = GET_UINT32(channel, KEY_TO);
    } else {
        when_failed(amxutil_object_get_uint32(radio_object, PARAM_RADIO_CHANNEL, &ch), exit);
    }

    if (auto_channel_enable) {
        auto_ch_enable = GET_BOOL(auto_channel_enable, KEY_TO);
    } else {
        when_failed_trace(amxutil_object_get_bool(radio_object, PARAM_RADIO_AUTO_CHANNEL_ENABLE, &auto_ch_enable),
            exit, ERROR, "Failed to get %s", PARAM_RADIO_AUTO_CHANNEL_ENABLE);
    }

    if (operating_frequency_band) {
        ofb = GET_CHAR(operating_frequency_band, KEY_TO);
    } else {
        ofb = amxutil_object_get_string(radio_object, PARAM_RADIO_OPERATING_FREQUENCY_BAND);
    }
    when_true(string_is_empty(ofb), exit);
    sscanf(ofb, "%u", &band);

    if (operating_channel_bandwidth) {
        ocbw = GET_CHAR(operating_channel_bandwidth, KEY_TO);
    } else {
        ocbw = amxutil_object_get_string(radio_object, PARAM_RADIO_OPERATING_CHANNEL_BANDWIDTH);
    }
    when_true(string_is_empty(ocbw), exit);
    sscanf(ocbw, "%u", &bw);

    /* Disable AutoChannel but keep old ExtensionChannel */
    if (ch && !auto_ch_enable && !extension_channel) {
        /* If band, bandwidth, channel is changed, adjust ExtensionChannel */
        if (channel || operating_channel_bandwidth || operating_frequency_band) {
            amxc_string_t str_sideband;
            const char* ext_ch = amxutil_object_get_string(radio_object, PARAM_RADIO_EXTENSION_CHANNEL);
            when_true(string_is_empty(ext_ch), exit);

            amxc_string_init(&str_sideband, 64);
            amxc_string_setf(&str_sideband, "%s", ext_ch);
            when_failed(radio_get_sideband_from_channel(ch, bw, band, &str_sideband), exit_clean_str);
            if (strcmp(amxc_string_get(&str_sideband, 0), ext_ch) != 0) {
                amxc_var_add_key(cstring_t, args_to_update, PARAM_RADIO_EXTENSION_CHANNEL, amxc_string_get(&str_sideband, 0));
            }
exit_clean_str:
            amxc_string_clean(&str_sideband);
        }
    }

exit:
    return;
}

/* Handle the Channel Changed event for the radio */
static void handle_radio_channel_changed(const amxd_object_t* radio_object, const amxc_var_t* const channel, amxc_var_t* args_to_update)
{
    uint32_t current_channel = GET_UINT32(channel, KEY_TO);
    uint32_t last_channel = GET_UINT32(channel, KEY_FROM);
    char* fullpath = NULL;
    amxc_string_t str_fullpath;
    amxd_dm_t* dm = wifi_get_dm();
    bool auto_channel_enable;

    amxc_string_init(&str_fullpath, 64);

    when_null(radio_object, exit);
    when_null(channel, exit);
    when_null(args_to_update, exit);
    when_null(dm, exit);
    when_failed(amxutil_object_get_bool(radio_object, PARAM_RADIO_AUTO_CHANNEL_ENABLE, &auto_channel_enable), exit);

    SAH_TRACEZ_INFO(ME, "Radio channel changed from %d to %d", last_channel, current_channel);

    /*
     * Channel's own read action live-queries the driver and never persists
     * that value back into the datamodel (see handler_get_channel()), so
     * the datamodel's stored Channel is the only place "what was written"
     * survives. Mirror every write here, regardless of caller (nvramodl,
     * TR-069/USP, or a direct ubus call), so X_BROADCOM_COM_ChannelConfigured
     * always reflects the latest configured value independent of whether
     * the driver has applied it yet.
     */
    amxc_var_add_key(uint32_t, args_to_update, PARAM_RADIO_X_BROADCOM_COM_CHANNELCONFIGURED, current_channel);

    if (auto_channel_enable) {
        /* If channel changed to a valid value, disable auto channel */
        if (current_channel > 0) {
            amxc_var_add_key(bool, args_to_update, PARAM_RADIO_AUTO_CHANNEL_ENABLE, false);
        }
    } else {
        /* If AutoChannelEnable is false, update the manual channel change count */
        fullpath = amxd_object_get_path(radio_object, AMXD_OBJECT_INDEXED);
        when_null(fullpath, exit);

        amxc_string_setf(&str_fullpath, "%s.Stats.", fullpath);

        amxd_object_t* stats_object = amxd_dm_findf(dm, "%s", amxc_string_get(&str_fullpath, 0));
        when_null(stats_object, exit);

        amxc_var_t params;
        amxc_var_init(&params);
        amxc_var_set_type(&params, AMXC_VAR_ID_HTABLE);
        uint32_t manual_chchange_cnt = 0;
        if (!amxutil_object_get_uint32(stats_object, PARAM_RADIO_STATS_MANUAL_CHANNEL_CHANGE_COUNT, &manual_chchange_cnt)) {
            amxc_var_add_key(uint32_t, &params, PARAM_RADIO_STATS_MANUAL_CHANNEL_CHANGE_COUNT, manual_chchange_cnt + 1);
            amxd_status_t status = amxutil_object_update(stats_object, &params, dm);
            if (status != amxd_status_ok) {
                SAH_TRACEZ_ERROR(ME, "Failed to update %s with %d", amxc_string_get(&str_fullpath, 0), manual_chchange_cnt + 1);
            }
        }
        amxc_var_clean(&params);
    }

exit:
    if (fullpath) {
        free(fullpath);
    }
    amxc_string_clean(&str_fullpath);
    return;
}

/* Handle the enable changed event for the radio. The caller should make sure all input arguments are valid. */
static void handle_radio_enable_changed(const amxd_object_t* radio_object, const amxc_var_t* const enable, amxc_var_t* args_to_update)
{
    bool current_enable = GET_BOOL(enable, KEY_TO);
    bool last_enable = GET_BOOL(enable, KEY_FROM);
    radio_priv_t* priv = (radio_priv_t*)radio_object->priv;
    SAH_TRACEZ_INFO(ME, "Radio enable changed from %s to %s", last_enable ? "true" : "false", current_enable ? "true" : "false");

    const char* status = current_enable ? VALUE_RADIO_UP : VALUE_RADIO_DOWN;
    amxc_var_add_key(cstring_t, args_to_update, "Status", status);

    if (priv) {
        priv->last_changed_timestamp = amxutil_get_system_uptime();
    }
}

/* Handle the OperatingFrequencyBand or SupportedChannelBandwidth changed event for the radio */
static bool handle_radio_ofb_n_scbw_changed(const amxd_object_t* radio_object, const amxc_var_t* ofb, const amxc_var_t* scbw, amxc_var_t* args_to_update)
{
    const char* operating_frequency_band = NULL;
    const char* supported_channel_bandwidth = NULL;
    amxc_string_t str_bandwidths;
    uint32_t band = 0;
    //const char* operating_standards = NULL;
    bool update_rate = true;

    amxc_string_init(&str_bandwidths, 64);

    when_null(radio_object, exit);
    when_null(args_to_update, exit);

    if (ofb) {
        operating_frequency_band = GET_CHAR(ofb, KEY_TO);
    } else {
        operating_frequency_band = amxutil_object_get_string(radio_object, PARAM_RADIO_OPERATING_FREQUENCY_BAND);
    }
    when_true(string_is_empty(operating_frequency_band), exit);
    sscanf(operating_frequency_band, "%u", &band);

    if (scbw) {
        supported_channel_bandwidth = GET_CHAR(scbw, KEY_TO);
    } else {
        supported_channel_bandwidth = amxutil_object_get_string(radio_object, PARAM_RADIO_SUPPORTED_CHANNEL_BANDWIDTH);
    }
    when_true(string_is_empty(supported_channel_bandwidth), exit);

    if (!radio_get_supported_operating_channel_bandwidths(radio_object, supported_channel_bandwidth, operating_frequency_band, &str_bandwidths)) {
        amxc_var_add_key(cstring_t, args_to_update, PARAM_RADIO_SUPPORTED_OPERATING_CHANNEL_BANDWIDTHS, amxc_string_get(&str_bandwidths, 0));
    } else {
        update_rate = false;
        SAH_TRACEZ_ERROR(ME, "Failed to get supported operating channel bandwidths for radio %s", amxutil_object_get_string(radio_object, PARAM_RADIO_NAME));
    }

exit:
    amxc_string_clean(&str_bandwidths);
    return update_rate;
}

/* Handle the OperatingStandards changed event for the radio. The caller should make sure all input arguments are valid. */
static bool handle_operating_standards_changed(const amxd_object_t* radio_object, const amxc_var_t* operating_standards, amxc_var_t* args_to_update)
{
    bool support11be = false;
    bool support11ax = false;
    bool support11ac = false;
    bool update_rate = false;

    when_null(radio_object, exit);
    when_null(operating_standards, exit);
    when_null(args_to_update, exit);

    const char* current_operating_standards = GET_CHAR(operating_standards, KEY_TO);
    const char* last_operating_standards = GET_CHAR(operating_standards, KEY_FROM);
    when_null(current_operating_standards, exit);
    when_null(last_operating_standards, exit);

    when_failed(radio_get_capabilities(radio_object, &support11be, &support11ax, &support11ac), exit);

    if (support11be) {
        if ((strstr(current_operating_standards, "be") != NULL) && (strstr(last_operating_standards, "be") == NULL)) {
            int32_t eht_features;
            if (amxutil_object_get_int32(radio_object, PARAM_RADIO_X_BROADCOM_COM_WLEHTFEATURES, &eht_features) == 0) {
                if (eht_features == 0) {
                    /* Enable to auto */
                    amxc_var_add_key(int32_t, args_to_update, PARAM_RADIO_X_BROADCOM_COM_WLEHTFEATURES, -1);
                }
            }
        }

        if ((strstr(current_operating_standards, "be") == NULL) && (strstr(last_operating_standards, "be") != NULL)) {
            /* Disable */
            amxc_var_add_key(int32_t, args_to_update, PARAM_RADIO_X_BROADCOM_COM_WLEHTFEATURES, 0);
        }
    }

    if (support11ax) {
        if ((strstr(current_operating_standards, "ax") != NULL) && (strstr(last_operating_standards, "ax") == NULL)) {
            int32_t he_features;
            if (amxutil_object_get_int32(radio_object, PARAM_RADIO_X_BROADCOM_COM_WLHEFEATURES, &he_features) == 0) {
                if (he_features == 0) {
                    /* Enable to auto */
                    amxc_var_add_key(int32_t, args_to_update, PARAM_RADIO_X_BROADCOM_COM_WLHEFEATURES, -1);
                }
            }
        }

        if ((strstr(current_operating_standards, "ax") == NULL) && (strstr(last_operating_standards, "ax") != NULL)) {
            /* Disable */
            amxc_var_add_key(int32_t, args_to_update, PARAM_RADIO_X_BROADCOM_COM_WLHEFEATURES, 0);
        }
    }

    if (support11ac) {
        if ((strstr(current_operating_standards, "ac") != NULL) && (strstr(last_operating_standards, "ac") == NULL)) {
            int32_t vht_features, vht_mode;
            if (amxutil_object_get_int32(radio_object, PARAM_RADIO_X_BROADCOM_COM_WLVHTFEATURES, &vht_features) == 0) {
                if (vht_features == 0) {
                    /* Enable to auto */
                    amxc_var_add_key(int32_t, args_to_update, PARAM_RADIO_X_BROADCOM_COM_WLVHTFEATURES, -1);
                    if (amxutil_object_get_int32(radio_object, PARAM_RADIO_X_BROADCOM_COM_WLVHTMODE, &vht_mode) == 0) {
                        if (vht_mode == 0) {
                            amxc_var_add_key(int32_t, args_to_update, PARAM_RADIO_X_BROADCOM_COM_WLVHTMODE, -1);
                        }
                    }
                }
            }
        }
    }

    update_rate = true;

exit:
    return update_rate;
}

/**
* Get the counters for the radio.
* @param[in] radio_name: The radio name
* @param[out] counters: The counters
* @return: 0 if successful, -1 if error
* Note: this part of code is borrowed from rutWifi_getRadioCounters. Looks like the original code
*   has one bug: else if ((rCounters->packetsOtherReceived == 0) && (ptr = strstr(buf, "rxbadda")) != NULL)
*   For rxbadda: here "da" may mean destination address, so this part should go to invalid_mac_count instead
*   of packets_other_received. This bug is not fixed in the original code.
*/
static int radio_get_counters(const char* radio_name, radio_counters_t* counters)
{
    int ret = -1;
    char cmdBuf[BUFLEN_128] = {0};
    char file_path[BUFLEN_64] = {0};
    FILE *fp = NULL;

    when_null(radio_name, exit);
    when_null(counters, exit);
    when_false(radio_name[0] == 'w', exit);

    when_false_trace((wifi_util_is_device_found(radio_name) == 1), exit, ERROR, "Device %s not found", radio_name);

    snprintf(cmdBuf, sizeof(cmdBuf), "wlctl -i %s counters > %s/var/%scounters", radio_name, PREFIX_FS, radio_name);
    wifi_util_do_system_action("wifi_radio", cmdBuf);
    snprintf(cmdBuf, sizeof(cmdBuf), "wlctl -i %s status >> %s/var/%scounters", radio_name, PREFIX_FS, radio_name);
    wifi_util_do_system_action("wifi_radio", cmdBuf);

    snprintf(file_path, sizeof(file_path), "%s/var/%scounters", PREFIX_FS, radio_name);
    fp = fopen(file_path, "r");
    when_null_trace(fp, exit, ERROR, "Failed to open file %s", file_path);

    char buf[BUFLEN_1024];
    while(fgets(buf, 1024, fp))
    {
        char *ptr;
        if ((counters->invalid_mac_count == 0) && (ptr = strstr(buf, "rxbadda")) != NULL)
            sscanf(ptr+11, "%u", &(counters->invalid_mac_count));
        else if ((counters->packets_other_received == 0) && (ptr = strstr(buf, "rxbadproto")) != NULL)
            sscanf(ptr+8, "%u", &(counters->packets_other_received));
        else if ((counters->PLCP_error_count == 0) && (ptr = strstr(buf, "rxbadplcp")) != NULL)
            sscanf(ptr+10, "%u", &(counters->PLCP_error_count));
        else if ((counters->FCS_error_count == 0) && (ptr = strstr(buf, "rxbadfcs")) != NULL)
            sscanf(ptr+9, "%u", &(counters->FCS_error_count));
        else if ((counters->noise == 0) && (ptr = strstr(buf, "noise:")) != NULL)
            sscanf(ptr+6, "%d", &(counters->noise));
    }

    ret = 0;

exit:
    if (fp) {
        fclose(fp);
    }
    if (strlen(file_path) > 0) {
        #ifndef RUN_SIMULATION
        unlink(file_path);
        #endif
    }
    return ret;
}

/* Get the standards for the radio.
* @param[in] radio_name: The radio name
* @param[in] operating_frequency_band: The operating frequency band
* @param[out] str_standards: The standards
* @return: 0 if successful, -1 if error
*/
int radio_get_standards(const amxd_object_t* radio_object, const char* operating_frequency_band, amxc_string_t* str_standards)
{
    int ret = -1;
    uint32_t band = 0;
    bool support_11ax = false;
    bool support_11be = false;
    bool support_11ac = false;

    when_null(radio_object, exit);
    when_null(operating_frequency_band, exit);
    when_null(str_standards, exit);

    when_failed(radio_get_capabilities(radio_object, &support_11be, &support_11ax, &support_11ac), exit);
    sscanf(operating_frequency_band, "%u", &band);

    if (band == 2) // switch to 2.4G
        amxc_string_setf(str_standards, "b,g,n%s%s", support_11ax?",ax":"", support_11be?",be":"");
    else if (band == 5)
        amxc_string_setf(str_standards, "a,n,ac%s%s", support_11ax?",ax":"", support_11be?",be":"");
    else if (band == 6)
        amxc_string_setf(str_standards, "%s%s", support_11ax?"ax":"", support_11be?",be":"");

    ret = 0;

exit:
    return ret;
}

/* Update the values of rate(BasicDataTransmitRates, SupportedDataTransmitRates, OperationalDataTransmitRates) for the radio.
* @param[in] name: The radio name
* @param[in] args_to_update(hashtable): The arguments to update
* @return: 0 if successful, -1 if error
*/
int radio_update_rate(const char* name, amxc_var_t* args_to_update)
{
    int ret = -1;
    char rateBuffer[BUFLEN_1024] = {0};

    when_true(string_is_empty(name), exit);
    when_null(args_to_update, exit);
    when_false(amxc_var_type_of(args_to_update) == AMXC_VAR_ID_HTABLE, exit);

    if (wlgetBasicRateset(name, rateBuffer, sizeof(rateBuffer)) != NULL) {
        amxc_var_add_key(cstring_t, args_to_update, "BasicDataTransmitRates", rateBuffer);
    }

    memset(rateBuffer, 0, sizeof(rateBuffer));
    if (wlgetSupportRateset(name, rateBuffer, sizeof(rateBuffer)) != NULL) {
        amxc_var_add_key(cstring_t, args_to_update, "SupportedDataTransmitRates", rateBuffer);
    }

    memset(rateBuffer, 0, sizeof(rateBuffer));
    if (wlgetCurrentRateset(name, rateBuffer, sizeof(rateBuffer)) != NULL) {
        amxc_var_add_key(cstring_t, args_to_update, "OperationalDataTransmitRates", rateBuffer);
    }

    ret = 0;

exit:
    return ret;
}

/* Get the supported operating channel bandwidths for the radio. An example(comma separated string): "20MHz,40MHz,80MHz,160MHz,Auto"
* @param[in] radio_object: The radio object
* @param[in] supported_channel_bandwidth: The supported channel bandwidth
* @param[in] operating_frequency_band: The operating frequency band
* @param[out] str_bandwidths: The supported operating channel bandwidths
* @return: 0 if successful, -1 if error
*/
int radio_get_supported_operating_channel_bandwidths(const amxd_object_t* radio_object, const char* supported_channel_bandwidth,
    const char* operating_frequency_band,
    amxc_string_t* str_bandwidths)
{
    int ret = -1;

    when_null(radio_object, exit);
    when_null(str_bandwidths, exit);
    when_null(supported_channel_bandwidth, exit);
    when_null(operating_frequency_band, exit);

    // Get the radio name to query capabilities
    const char* radio_name = amxutil_object_get_string((amxd_object_t*)radio_object, PARAM_RADIO_NAME);
    when_true_trace(string_is_empty(radio_name), exit, ERROR, "Failed to get radio name");
    
    // Implement the bandwidth logic based on SupportedChannelBandwidth
    if (strcmp(supported_channel_bandwidth, "20MHz") == 0) // bw_cap = 1
    {
        amxc_string_setf(str_bandwidths, "20MHz");
    }
    else if (strcmp(supported_channel_bandwidth, "40MHz") == 0) // bw_cap = 3
    {
        amxc_string_setf(str_bandwidths, "20MHz,40MHz,Auto");
    }
    else if (strcmp(supported_channel_bandwidth, "80MHz") == 0) // bw_cap = 7
    {
        amxc_string_setf(str_bandwidths, "20MHz,40MHz,80MHz,Auto");
    }
    else if (strcmp(supported_channel_bandwidth, "160MHz") == 0) // bw_cap = 15
    {
        amxc_string_setf(str_bandwidths, "20MHz,40MHz,80MHz,160MHz,Auto");
    }
    else if (strcmp(supported_channel_bandwidth, "320MHz") == 0) // bw_cap = 31
    {
        amxc_string_setf(str_bandwidths, "20MHz,40MHz,80MHz,160MHz,320MHz-1,320MHz-2,Auto");
    }
    else // bw_cap == -1 (auto)
    {
        if (strcmp(operating_frequency_band, "2.4GHz") == 0)
        {
            amxc_string_setf(str_bandwidths, "20MHz,40MHz,Auto");
        }
        else // 5GHz or 6GHz
        {
            // Get WiFi capabilities to check for 320MHz support
            char capBuffer[BUFLEN_1024] = {0};
            wlgetCapability(radio_name, capBuffer, sizeof(capBuffer));
            if (strstr(capBuffer, "320"))
            {
                amxc_string_setf(str_bandwidths, "20MHz,40MHz,80MHz,160MHz,320MHz-1,320MHz-2,Auto");
            }
            else
            {
                amxc_string_setf(str_bandwidths, "20MHz,40MHz,80MHz,160MHz,Auto");
            }
        }
    }

    ret = 0;

exit:
    return ret;
}

void radio_handle_object_changed(const amxc_var_t* const data)
{
    amxd_object_t* radio_object = NULL;
    amxc_var_t args_to_update;
    amxd_dm_t* dm = wifi_get_dm();
    bool update_rate = false;

    amxc_var_init(&args_to_update);

    when_null(data, exit);
    const char* fullpath = GET_CHAR(data, "path");
    when_null(fullpath, exit);

    /* Debug the data. Remove it later. */
    SAH_TRACEZ_NOTICE(ME, "Handle Radio changed: %s", fullpath);
    amxutil_dump_var(data, ME);

    radio_object = amxd_dm_findf(dm, "%s", fullpath);
    when_null(radio_object, exit);

    amxc_var_t* parameters = amxc_var_get_key(data, KEY_PARAMETERS, AMXC_VAR_FLAG_DEFAULT);
    when_null(parameters, exit);

    amxc_var_set_type(&args_to_update, AMXC_VAR_ID_HTABLE);

    /* Handle channel changed */
    amxc_var_t* channel = amxc_var_get_key(parameters, PARAM_RADIO_CHANNEL, AMXC_VAR_FLAG_DEFAULT);
    if (channel) {
        handle_radio_channel_changed(radio_object, channel, &args_to_update);
    }

    amxc_var_t* enable = amxc_var_get_key(parameters, PARAM_RADIO_ENABLE, AMXC_VAR_FLAG_DEFAULT);
    if (enable) {
        handle_radio_enable_changed(radio_object, enable, &args_to_update);
    }

    amxc_var_t* ofb = amxc_var_get_key(parameters, PARAM_RADIO_OPERATING_FREQUENCY_BAND, AMXC_VAR_FLAG_DEFAULT);
    amxc_var_t* scbw = amxc_var_get_key(parameters, PARAM_RADIO_SUPPORTED_CHANNEL_BANDWIDTH, AMXC_VAR_FLAG_DEFAULT);
    if (ofb || scbw) {
        update_rate = handle_radio_ofb_n_scbw_changed(radio_object, ofb, scbw, &args_to_update);
    }

    amxc_var_t* operating_standards = amxc_var_get_key(parameters, PARAM_RADIO_OPERATING_STANDARDS, AMXC_VAR_FLAG_DEFAULT);
    if (operating_standards) {
        update_rate = handle_operating_standards_changed(radio_object, operating_standards, &args_to_update);
    }

    amxc_var_t* basic_rate = amxc_var_get_key(parameters, PARAM_RADIO_X_BROADCOM_COM_WLBASICRATE, AMXC_VAR_FLAG_DEFAULT);
    if (basic_rate) {
        update_rate = true;
    }

    amxc_var_t* operating_frequency_band = amxc_var_get_key(parameters, PARAM_RADIO_OPERATING_FREQUENCY_BAND, AMXC_VAR_FLAG_DEFAULT);
    amxc_var_t* operating_channel_bandwidth = amxc_var_get_key(parameters, PARAM_RADIO_OPERATING_CHANNEL_BANDWIDTH, AMXC_VAR_FLAG_DEFAULT);
    amxc_var_t* extension_channel = amxc_var_get_key(parameters, PARAM_RADIO_EXTENSION_CHANNEL, AMXC_VAR_FLAG_DEFAULT);
    amxc_var_t* auto_channel_enable = amxc_var_get_key(parameters, PARAM_RADIO_AUTO_CHANNEL_ENABLE, AMXC_VAR_FLAG_DEFAULT);
    radio_adjust_extension_channel(radio_object, operating_frequency_band, 
                operating_channel_bandwidth,
                auto_channel_enable,
                channel,
                extension_channel,
                &args_to_update);

    amxc_var_t* transmit_power = amxc_var_get_key(parameters, PARAM_RADIO_TRANSMIT_POWER, AMXC_VAR_FLAG_DEFAULT);
    if (transmit_power) {
        int32_t transmit_power_value = GET_INT32(transmit_power, KEY_TO);
        const char* name = amxutil_object_get_string(radio_object, PARAM_RADIO_NAME);
        wlsetTransmitPower(name, transmit_power_value);
    }

    if (update_rate) {
        radio_update_rate(amxutil_object_get_string(radio_object, PARAM_RADIO_NAME), &args_to_update);
    }

    when_false(amxutil_get_number_of_keys(&args_to_update) > 0, exit);
    /* Debug the arguments to update. Remove it later. */
    SAH_TRACEZ_INFO(ME, "Args to update: ");
    amxutil_dump_var(&args_to_update, ME);

    amxd_status_t status = amxutil_object_update(radio_object, &args_to_update, dm);
    when_false_trace(status == amxd_status_ok, exit, ERROR, "Failed to update radio instance %s. status:%d", fullpath, status);
    SAH_TRACEZ_INFO(ME, "Radio instance %s updated", fullpath);

exit:
    amxc_var_clean(&args_to_update);
    return;
}

int radio_create_private_data(amxd_object_t* radio_object)
{
    int ret = -1;

    when_null(radio_object, exit);

    radio_priv_t* radio_priv = radio_priv_create();
    if (radio_priv) {
        radio_object->priv = (void*)radio_priv;
        ret = 0;
    }

exit:
    return ret;
}

int radio_destroy_private_data(amxd_object_t* radio_object)
{
    int ret = -1;
    if (radio_object) {
        radio_priv_t* radio_priv = (radio_priv_t*)radio_object->priv;
        if (radio_priv && (radio_priv->magic == MAGIC_RADIO)) {
            radio_priv_destroy(radio_priv);
            radio_object->priv = NULL;
            ret = 0;
        } else {
            SAH_TRACEZ_WARNING(ME, "Radio private data not found");
        }
    }

    return ret;
}

/* If capability string does not change during runtime, cache it, then rewrite this API */
int radio_get_capabilities(const amxd_object_t* radio_object, 
            bool* support11be,
            bool* support11ax,
            bool* support11ac)
{
    int ret = -1;
    const char* name = NULL;
    const char* operating_frequency_band = NULL;
    
    when_null(radio_object, exit);
    when_null(support11be, exit);
    when_null(support11ax, exit);
    when_null(support11ac, exit);

    *support11be = false;
    *support11ax = false; 
    *support11ac = false;

    name = amxutil_object_get_string(radio_object, PARAM_RADIO_NAME);
    operating_frequency_band = amxutil_object_get_string(radio_object, PARAM_RADIO_OPERATING_FREQUENCY_BAND);
    if (name && operating_frequency_band) {
        char capBuffer[BUFLEN_1024] = {0};
        wlgetCapability(name, capBuffer, sizeof(capBuffer));

        /*TODO: remove it later */
        SAH_TRACEZ_INFO(ME, "Capability string for %s: [%s]", name, capBuffer);

        *support11ax = strstr(capBuffer, "11ax") != NULL;
        *support11be = strstr(capBuffer, "11be") != NULL;
        if (strcmp(operating_frequency_band, VALUE_FREQUENCY_BAND_5GHZ) == 0) {
            *support11ac = true;
        }

        ret = 0;
    }

exit:
    return ret;
}

int radio_get_possible_channels(const char* name, amxc_string_t* str_channels)
{
    char buffer[BUFLEN_1024] = {0};
    int ret = -1;

    when_null(name, exit);
    when_null(str_channels, exit);

    wlgetChannelList(name, buffer, sizeof(buffer));
    when_str_empty(buffer, exit);
    amxc_string_setf(str_channels, "%s", buffer);
    ret = 0;

exit:
    return ret;
}

/* Get the channel and bandwidth from WiFi driver for the radio. At least one of channel or str_bandwidth is not NULL.
* @param[in] name: The radio name
* @param[out] channel: The channel
* @param[out] str_bandwidth: The bandwidth
* @return: 0 if successful, -1 if error
*/
int radio_get_channelspec(const char* name, uint32_t* channel, amxc_string_t* str_bandwidth)
{
    int ret = -1;
    uint32_t tmp_channel = 0;

    when_null(name, exit);
    if (!channel && !str_bandwidth) {
        goto exit;
    }

    char buffer[BUFLEN_1024] = {0};
    wlgetChanspec(name, &tmp_channel, buffer, sizeof(buffer));
    when_false_trace(tmp_channel > 0, exit, ERROR, "Failed to get channel for radio %s", name);
    //TODO: remove it later
    SAH_TRACEZ_INFO(ME, "Channel: %d, Bandwidth: %s", tmp_channel, buffer);
    if (channel) {
        *channel = tmp_channel;
    }
    if (str_bandwidth) {
        amxc_string_setf(str_bandwidth, "%s", buffer);
    }
    ret = 0;

exit:
    return ret;
}

int radio_get_rate(const char* name, uint32_t* rate)
{
    int ret = -1;
    uint32_t tmp_rate = 0;

    when_null(name, exit);
    when_null(rate, exit);

    tmp_rate = wlgetRate(name);
    when_false(tmp_rate > 0, exit);
    *rate = tmp_rate;

    ret = 0;

exit:
    return ret;
}

int radio_get_transmit_power(const char* name, uint32_t* power)
{
    int ret = -1;
    uint32_t tmp_power = 0;

    when_null(name, exit);
    when_null(power, exit);

    tmp_power = wlgetTransmitPower(name);
    when_false(tmp_power > 0, exit);
    *power = tmp_power;

    ret = 0;

exit:
    return ret;
}

int radio_get_last_changed_timestamp(const amxd_object_t* radio_object, uint32_t* timestamp)
{
    int ret = -1;
    radio_priv_t* priv = NULL;
    uint32_t current_timestamp = 0;

    when_null(radio_object, exit);
    when_null(timestamp, exit);
    priv = (radio_priv_t*)radio_object->priv;
    when_null(priv, exit);

    current_timestamp = amxutil_get_system_uptime();
    when_false(current_timestamp >= priv->last_changed_timestamp, exit);
    *timestamp = current_timestamp - priv->last_changed_timestamp;
    ret = 0;

exit:
    return ret;
}

int radio_get_stats(const amxd_object_t* radio_object, radio_stats_t* stats)
{
    int ret = -1;
    char* radio_fullpath = NULL;  /* Fullpath without dot */
    amxd_dm_t* dm = wifi_get_dm();
    amxd_object_t* ssid_template = NULL;
    amxd_object_t* ssid_instance = NULL;
    const char* ssid_lower_layers = NULL;
    const char* radio_name = NULL;

    when_null(radio_object, exit);
    when_null(stats, exit);
    when_null(dm, exit);

    ssid_template = amxd_dm_findf(dm, "%s", FULLPATH_SSID);
    when_null_trace(ssid_template, exit, ERROR, "Failed to find ssid template");

    memset(stats, 0, sizeof(radio_stats_t));

    radio_fullpath = amxd_object_get_path(radio_object, AMXD_OBJECT_INDEXED);
    when_null(radio_fullpath, exit);
    radio_name = amxutil_object_get_string(radio_object, PARAM_RADIO_NAME);
    when_null(radio_name, exit);

    amxd_object_iterate(instance, ssid_it, ssid_template) {
        const char* ssid_name = NULL;
        UINT64 bytesReceived = 0, packetsReceived = 0;
        UINT64 multicastBytesReceived = 0, multicastPacketsReceived = 0;
        UINT64 unicastPacketsReceived = 0, broadcastPacketsReceived = 0;
        UINT64 errorsReceived = 0, discardPacketsReceived = 0;
        UINT64 bytesSent = 0, packetsSent = 0;
        UINT64 multicastBytesSent = 0, multicastPacketsSent = 0;
        UINT64 unicastPacketsSent = 0, broadcastPacketsSent = 0;
        UINT64 errorsSent = 0, discardPacketsSent = 0;

        ssid_instance = amxc_container_of(ssid_it, amxd_object_t, it);
        if(!ssid_instance) {
            continue;
        }

        ssid_lower_layers = amxutil_object_get_string(ssid_instance, PARAM_SSID_LOWER_LAYERS);
        if (string_is_empty(ssid_lower_layers) || (strcmp(ssid_lower_layers + strlen(PREFIX_DEVICE), radio_fullpath) != 0)) {
            continue;
        }

        ssid_name = amxutil_object_get_string(ssid_instance, PARAM_SSID_NAME);
        if(string_is_empty(ssid_name)) {
            continue;
        }

        wifi_util_get_intf_stats_uint64(ssid_name, &bytesReceived, &packetsReceived,
            &multicastBytesReceived, &multicastPacketsReceived, &unicastPacketsReceived, &broadcastPacketsReceived,
            &errorsReceived, &discardPacketsReceived,
            &bytesSent, &packetsSent,
            &multicastBytesSent, &multicastPacketsSent, &unicastPacketsSent, &broadcastPacketsSent,
            &errorsSent, &discardPacketsSent);

        stats->bytes_received += bytesReceived;
        stats->packets_received += packetsReceived;
        stats->errors_received += errorsReceived;
        stats->discard_packets_received += discardPacketsReceived;

        stats->bytes_sent += bytesSent;
        stats->packets_sent += packetsSent;
        stats->errors_sent += (uint32_t)errorsSent;
        stats->discard_packets_sent += (uint32_t)discardPacketsSent;
    }

    radio_counters_t counters = {0};
    /* Get wifi only statistical counters with best effort */
    if (radio_get_counters(radio_name, &counters) == 0) {
        stats->PLCP_error_count = counters.PLCP_error_count;
        stats->FCS_error_count = counters.FCS_error_count;
        stats->invalid_mac_count = counters.invalid_mac_count;
        stats->packets_other_received = counters.packets_other_received;
        stats->noise = counters.noise;
    } else {
        SAH_TRACEZ_WARNING(ME, "Failed to get wifi only statistical counters for radio %s", radio_name);
    }

    ret = 0;

exit:
    if (radio_fullpath) {
        free(radio_fullpath);
    }
    return ret;
}

int radio_get_version(const char* name, amxc_string_t* str_version)
{
    int ret = -1;
    char version[BUFLEN_128] = {0};

    when_null(name, exit);
    when_null(str_version, exit);
    
    wlgetVer(name, version, sizeof(version));
    when_str_empty(version, exit);
    amxc_string_setf(str_version, "%s", version);
    ret = 0;

exit:
    return ret;
}

int radio_dump_private_data(const amxd_object_t* radio_object, amxc_var_t* data)
{
    int rv = -1;
    radio_priv_t* priv = NULL;
    char* fullpath = NULL;
    amxc_var_t* radio_data = NULL;

    when_null(radio_object, exit);
    when_null(data, exit);
    when_false(amxc_var_type_of(data) == AMXC_VAR_ID_HTABLE, exit);

    priv = (radio_priv_t*)radio_object->priv;
    when_null(priv, exit);

    fullpath = amxd_object_get_path(radio_object, AMXD_OBJECT_INDEXED);
    when_null(fullpath, exit);

    radio_data = amxc_var_add_key(amxc_htable_t, data, fullpath, NULL);
    when_null(radio_data, exit);

    amxc_var_add_key(uint32_t, radio_data, "LastChange", priv->last_changed_timestamp);

    rv = 0;

exit:
    if (fullpath) {
        free(fullpath);
    }
    return rv;
}

int radio_adjust_existing_instances(void)
{
    int ret = 0;
    amxd_dm_t* dm = wifi_get_dm();
    amxd_object_t* radio_template = NULL;
    amxd_object_t* radio_instance = NULL;
    bool enable = false;

    when_null(dm, exit);

    radio_template = amxd_dm_findf(dm, "%s", FULLPATH_RADIO);
    when_null_trace(radio_template, exit, ERROR, "Failed to find radio template");

    amxd_object_iterate(instance, radio_it, radio_template) {
        radio_instance = amxc_container_of(radio_it, amxd_object_t, it);
        if (radio_instance && radio_instance->priv == NULL) {
            if (radio_create_private_data(radio_instance) != 0) {
                SAH_TRACEZ_ERROR(ME, "Failed to create private data for radio instance %d",
                    amxd_object_get_index(radio_instance));
                ret = -1;
            } else {
                SAH_TRACEZ_INFO(ME, "Created private data for radio instance %d",
                    amxd_object_get_index(radio_instance));
            }
        }

        when_failed(amxutil_object_get_bool(radio_instance, PARAM_RADIO_ENABLE, &enable), exit);
        if (enable) {
            amxutil_object_set_string(radio_instance, PARAM_RADIO_STATUS, VALUE_RADIO_UP, dm);
        }
    }

exit:
    return ret;
}