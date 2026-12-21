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

#include "dm_event.h"
#include "wifi_main.h"
#include "debug.h"
#include "keys.h"
#include "manager.h"
#include "wifi_radio.h"
#include "wifi_ap.h"
#include "wifi_ssid.h"
#include "wifi_diagnostic.h"
#include "wifi_restart_manager.h"
#include "amxutils/amx_utils.h"

/**
 * Adjust the parameters of the radio instance: OperatingStandards, SupportedStandards, SupportedOperatingChannelBandwidths
 * @param[in] radio_instance: The radio instance
 * @return: 0 if successful, -1 if error
 */
static int adjust_radio_parameters(const amxd_object_t* radio_instance)
{
    int ret = -1;
    amxc_string_t str_bandwidths;
    amxc_var_t params;
    amxc_string_t str_standards;
    const char* name = NULL;
    const char* operating_frequency_band = NULL;

    amxc_string_init(&str_bandwidths, 64);
    amxc_var_init(&params);
    amxc_string_init(&str_standards, 64);

    when_null(radio_instance, exit);
    name = amxutil_object_get_string(radio_instance, PARAM_RADIO_NAME);
    when_true(string_is_empty(name), exit);

    amxc_var_set_type(&params, AMXC_VAR_ID_HTABLE);
    operating_frequency_band = amxutil_object_get_string(radio_instance, PARAM_RADIO_OPERATING_FREQUENCY_BAND);
    when_null(operating_frequency_band, exit);

    if (radio_get_standards(radio_instance, operating_frequency_band, &str_standards) == 0) {
        const char* standards = amxc_string_get(&str_standards, 0);
        SAH_TRACEZ_INFO(ME, "Operating Standards and frequency band for radio %s: [%s, %s]", name, standards, operating_frequency_band);
        amxc_var_add_key(cstring_t, &params, PARAM_RADIO_OPERATING_STANDARDS, standards);
        amxc_var_add_key(cstring_t, &params, PARAM_RADIO_SUPPORTED_STANDARDS, standards);
    }

    const char* supported_operating_channel_bandwidth = amxutil_object_get_string(radio_instance, PARAM_RADIO_SUPPORTED_OPERATING_CHANNEL_BANDWIDTHS);
    if (!supported_operating_channel_bandwidth || strlen(supported_operating_channel_bandwidth) == 0) {
        const char* supported_channel_bandwidth = amxutil_object_get_string(radio_instance, PARAM_RADIO_SUPPORTED_CHANNEL_BANDWIDTH);
        when_null(supported_channel_bandwidth, exit);
        when_failed(radio_get_supported_operating_channel_bandwidths(radio_instance, supported_channel_bandwidth, operating_frequency_band, &str_bandwidths), exit);
        supported_operating_channel_bandwidth = amxc_string_get(&str_bandwidths, 0);

        amxc_var_add_key(cstring_t, &params, PARAM_RADIO_SUPPORTED_OPERATING_CHANNEL_BANDWIDTHS, supported_operating_channel_bandwidth);
    }

    if (amxutil_get_number_of_keys(&params) > 0) {
        amxd_status_t status = amxutil_object_update(radio_instance, &params, wifi_get_dm());
        when_failed(status, exit);
    }

    ret = 0;

exit:
    amxc_string_clean(&str_bandwidths);
    amxc_var_clean(&params);
    amxc_string_clean(&str_standards);
    return ret;
}

/**
 * @brief Handle the signal for the SSID instance added. Add the Access Point instance for the SSID.
 * @param sig_name The name of the signal: "dm:instance-added"
 * @param data The data of the signal
 * @param priv The private data: not used
 */
void _ssid_instance_added(UNUSED const char* const sig_name,
    const amxc_var_t* const data,
    UNUSED void* const priv)
{
    amxd_object_t* ssid_template = NULL;
    amxd_object_t* ssid_instance = NULL;
    const char* name = GET_CHAR(data, "name");
    const char* template_path = GET_CHAR(data, "path");
    uint32_t index = GET_UINT32(data, "index"); // index of the SSID instance in data model: 1-based
    uint32_t ssid_index = index - 1;
    amxd_status_t status = amxd_status_unknown_error;
    amxc_string_t str_ssid_path;
    const char* ssid_path = NULL;

    amxc_string_init(&str_ssid_path, 64);

    when_null(template_path, exit);
    when_null(name, exit);
    when_false_trace(index > 0, exit, ERROR, "Invalid index: %u", index);

    amxc_string_setf(&str_ssid_path, "%s%d", template_path, index);
    ssid_path = amxc_string_get(&str_ssid_path, 0);

    SAH_TRACEZ_INFO(ME, "SSID instance %s added", ssid_path);

    ssid_template = amxd_dm_signal_get_object(wifi_get_dm(), data);
    when_null(ssid_template, exit);
    ssid_instance = amxd_object_findf(ssid_template, "%s", name);
    when_null(ssid_instance, exit);

    uint32_t radio_index = (uint32_t)-1;
    amxutil_object_get_uint32(ssid_instance, PARAM_SSID_ADAPTER, &radio_index);
    status = manager_add_access_point_instance(radio_index, ssid_instance, ssid_index);
    when_false_trace(status == amxd_status_ok, exit, ERROR, "Failed to add Access Point instance for SSID instance %s. status:%d", ssid_path, status);

    SAH_TRACEZ_NOTICE(ME, "Access Point instance for SSID instance %s has been added", ssid_path);

exit:
    amxc_string_clean(&str_ssid_path);
    return;
}

/**
 * @brief Handle the signal for the radio instance added. Add all the SSID instances for the radio.
 * @param sig_name The name of the signal: "dm:instance-added"
 * @param data The data of the signal
 * @param priv The private data: not used
 */
void _radio_instance_added(UNUSED const char* const sig_name,
    const amxc_var_t* const data,
    UNUSED void* const priv)
{
    amxd_object_t* radio_template = NULL;
    amxd_object_t* radio_instance = NULL;
    const char* name = GET_CHAR(data, "name");
    const char* template_path = GET_CHAR(data, "path");
    uint32_t index = GET_UINT32(data, "index"); // index of the radio instance: 1-based
    uint32_t ssid_index = 0;
    amxd_status_t status = amxd_status_unknown_error;
    amxc_string_t str_radio_path;
    const char* radio_path = NULL;

    amxc_string_init(&str_radio_path, 64);

    when_null(template_path, exit);
    when_null(name, exit);
    when_false_trace(index > 0, exit, ERROR, "Invalid index: %u", index);

    amxc_string_setf(&str_radio_path, "%s%d", template_path, index);
    radio_path = amxc_string_get(&str_radio_path, 0);

    SAH_TRACEZ_INFO(ME, "Radio instance %s added", radio_path);

    amxd_dm_t* dm = wifi_get_dm();
    /* When adding radio instance from configuration file, the dm is not initialized yet. exit silently */
    when_null(dm, exit);
    radio_template = amxd_dm_signal_get_object(dm, data);
    when_null(radio_template, exit);
    radio_instance = amxd_object_findf(radio_template, "%s", name);
    when_null(radio_instance, exit);

    if (adjust_radio_parameters(radio_instance) != 0) {
        SAH_TRACEZ_WARNING(ME, "Failed to adjust supported operating channel bandwidths for radio instance %s", radio_path);
    }

    uint32_t max_supported_ssids = 0;
    amxutil_object_get_uint32(radio_instance, PARAM_RADIO_MAX_SUPPORTED_SSIDS, &max_supported_ssids);
    if (max_supported_ssids > MAX_SUPPORTED_SSIDS) {
        max_supported_ssids = MAX_SUPPORTED_SSIDS;
    }

    /* Here index is 1-based, the real radio index is index - 1 */
    uint32_t real_radio_index = index - 1;
    for (ssid_index = 0; ssid_index < max_supported_ssids; ssid_index++) {
        status = manager_add_ssid_instance(real_radio_index, radio_instance, ssid_index);
        when_false_trace(status == amxd_status_ok, exit, ERROR, "Failed to add SSID instance %u for radio instance %s. status:%d", ssid_index, radio_path, status);
    }

    SAH_TRACEZ_NOTICE(ME, "All SSIDs for this radio %s have been added", radio_path);

exit:
    amxc_string_clean(&str_radio_path);
    return;
}

void _radio_changed(UNUSED const char* const sig_name,
    const amxc_var_t* const data,
    UNUSED void* const priv)
{
    radio_handle_object_changed(data);
    wifi_restart_manager_check_and_request_restart(data);
}

void _ap_security_changed(UNUSED const char* const sig_name,
    const amxc_var_t* const data,
    UNUSED void* const priv)
{
    security_handle_object_changed(data);
    wifi_restart_manager_check_and_request_restart(data);
}

void _ssid_changed(UNUSED const char* const sig_name,
    const amxc_var_t* const data,
    UNUSED void* const priv)
{
    ssid_handle_object_changed(data);
    wifi_restart_manager_check_and_request_restart(data);
}

void _diag_state_changed(UNUSED const char* const sig_name,
    const amxc_var_t* const data,
    UNUSED void* const priv)
{
    amxc_var_t* params = GET_ARG(data, KEY_PARAMETERS);
    when_null(params, exit);

    amxc_var_t* diag_state = GET_ARG(params, "DiagnosticsState");
    when_null(diag_state, exit);

    const char* new_value = GET_CHAR(diag_state, KEY_TO);
    when_null(new_value, exit);

    if (strcmp(new_value, "Requested") == 0) {
        SAH_TRACEZ_INFO(ME, "DiagnosticsState set to Requested, triggering scan");
        wifi_diagnostic_start(NULL, NULL);
    }

exit:
    return;
}
