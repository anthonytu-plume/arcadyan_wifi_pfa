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

#include "dm_action.h"
#include "wifi_main.h"
#include "manager.h"
#include "debug.h"
#include "keys.h"
#include "wifi_radio.h"

#include <amxutils/amx_utils.h>
#include <wlsysutil.h>
#include <os_defs.h>

static amxd_status_t handler_get_max_bit_rate(const amxd_object_t* radio_object, const char* radio_name, amxc_var_t* const action_retval);
static amxd_status_t handler_get_transmit_power(const amxd_object_t* radio_object, const char* radio_name, amxc_var_t* const action_retval);
static amxd_status_t handler_get_current_operating_channel_bandwidth(const amxd_object_t* radio_object, const char* radio_name, amxc_var_t* const action_retval);
static amxd_status_t handler_get_possible_channels(const amxd_object_t* radio_object, const char* radio_name, amxc_var_t* const action_retval);
static amxd_status_t handler_get_channel(const amxd_object_t* radio_object, const char* radio_name, amxc_var_t* const action_retval);
static amxd_status_t handler_get_channels_in_use(const amxd_object_t* radio_object, const char* radio_name, amxc_var_t* const action_retval);
static amxd_status_t handler_get_last_change(const amxd_object_t* radio_object, const char* radio_name, amxc_var_t* const action_retval);

static wifi_get_handler_t radio_get_handlers[] = {
    { PARAM_RADIO_MAX_BIT_RATE, handler_get_max_bit_rate },
    { PARAM_RADIO_TRANSMIT_POWER, handler_get_transmit_power },
    { PARAM_RADIO_CURRENT_OPERATING_CHANNEL_BANDWIDTH, handler_get_current_operating_channel_bandwidth },
    { PARAM_RADIO_POSSIBLE_CHANNELS, handler_get_possible_channels },
    { PARAM_RADIO_CHANNEL, handler_get_channel },
    { PARAM_RADIO_CHANNELS_IN_USE, handler_get_channels_in_use },
    { PARAM_RADIO_LAST_CHANGE, handler_get_last_change },
};

static amxd_status_t handler_get_max_bit_rate(UNUSED const amxd_object_t* radio_object, const char* radio_name, amxc_var_t* const action_retval)
{
    amxd_status_t status = amxd_status_invalid_function_argument;
    uint32_t rate = 0;

    when_null(radio_name, exit);
    when_null(action_retval, exit);

    when_failed_trace(radio_get_rate(radio_name, &rate), exit, ERROR, "Failed to get rate for radio %s", radio_name);
    amxc_var_set(uint32_t, action_retval, rate);
    status = amxd_status_ok;

exit:
    return status;
}

static amxd_status_t handler_get_transmit_power(UNUSED const amxd_object_t* radio_object, const char* radio_name, amxc_var_t* const action_retval)
{
    amxd_status_t status = amxd_status_invalid_function_argument;
    uint32_t power = 0;

    when_null(radio_name, exit);
    when_null(action_retval, exit);

    when_failed_trace(radio_get_transmit_power(radio_name, &power), exit, ERROR, "Failed to get transmit power for radio %s", radio_name);
    amxc_var_set(uint32_t, action_retval, power);
    status = amxd_status_ok;

exit:
    return status;
}

static amxd_status_t handler_get_current_operating_channel_bandwidth(UNUSED const amxd_object_t* radio_object, const char* radio_name, amxc_var_t* const action_retval)
{
    amxd_status_t status = amxd_status_invalid_function_argument;
    amxc_string_t str_bandwidth;
    amxc_string_init(&str_bandwidth, 64);

    when_null(radio_name, exit);
    when_null(action_retval, exit);

    when_failed_trace(radio_get_channelspec(radio_name, NULL, &str_bandwidth), exit, ERROR, "Failed to get channel bandwidth for radio %s", radio_name);
    amxc_var_set(cstring_t, action_retval, amxc_string_get(&str_bandwidth, 0));

    status = amxd_status_ok;

exit:
    amxc_string_clean(&str_bandwidth);
    return status;
}

static amxd_status_t handler_get_possible_channels(UNUSED const amxd_object_t* radio_object, const char* radio_name, amxc_var_t* const action_retval)
{
    amxd_status_t status = amxd_status_invalid_function_argument;
    amxc_string_t str_channels;
    amxc_string_init(&str_channels, 128);

    when_null(radio_name, exit);
    when_null(action_retval, exit);

    when_failed_trace(radio_get_possible_channels(radio_name, &str_channels), exit, ERROR, "Failed to get possible channels for radio %s", radio_name);
    amxc_var_set(cstring_t, action_retval, amxc_string_get(&str_channels, 0));
    status = amxd_status_ok;

exit:
    amxc_string_clean(&str_channels);
    return status;
}

static amxd_status_t handler_get_channel(const amxd_object_t* radio_object, const char* radio_name, amxc_var_t* const action_retval)
{
    amxd_status_t status = amxd_status_invalid_function_argument;
    uint32_t channel = 0;
    bool auto_channel_enable = false;

    when_null(radio_object, exit);
    when_null(radio_name, exit);
    when_null(action_retval, exit);

    when_failed(amxutil_object_get_bool(radio_object, PARAM_RADIO_AUTO_CHANNEL_ENABLE, &auto_channel_enable), exit);
    if (auto_channel_enable) {
        SAH_TRACEZ_INFO(ME, "Auto channel enable is true. return 0");
        amxc_var_set(uint32_t, action_retval, 0);
    } else {
        when_failed_trace(radio_get_channelspec(radio_name, &channel, NULL), exit, ERROR, "Failed to get channel for radio %s", radio_name);
        amxc_var_set(uint32_t, action_retval, channel);
    }

    status = amxd_status_ok;

exit:
    return status;
}

static amxd_status_t handler_get_channels_in_use(UNUSED const amxd_object_t* radio_object, const char* radio_name, amxc_var_t* const action_retval)
{
    amxd_status_t status = amxd_status_invalid_function_argument;
    uint32_t channel = 0;
    char buffer[128] = {0};

    when_null(radio_name, exit);
    when_null(action_retval, exit);

    when_failed_trace(radio_get_channelspec(radio_name, &channel, NULL), exit, ERROR, "Failed to get channel for radio %s", radio_name);
    snprintf(buffer, sizeof(buffer), "%d", channel);
    amxc_var_set(cstring_t, action_retval, buffer);
    status = amxd_status_ok;

exit:
    return status;
}

static amxd_status_t handler_get_last_change(const amxd_object_t* radio_object, UNUSED const char* radio_name, amxc_var_t* const action_retval)
{
    amxd_status_t status = amxd_status_invalid_function_argument;
    uint32_t last_change = 0;

    when_null(radio_object, exit);
    when_null(action_retval, exit);

    when_failed_trace(radio_get_last_changed_timestamp(radio_object, &last_change), exit, ERROR, "Failed to get last change timestamp for radio");
    amxc_var_set(uint32_t, action_retval, last_change);
    status = amxd_status_ok;

exit:
    return status;
}

/**
 * @brief Handle the action "add-inst" for the radio instance added. Create the private data for the radio instance.
 * @param template_object The template object of "WiFi.Radio."
 * @param param The parameter
 * @param reason The reason for the action
 * @param args The arguments for the action
 * @param retval The return value
 * @param priv The private data
 *
 * Note: when loading from saved configuration, the "Name" parameter does not appear in the "parameters" field
 * {
 *   access = 2,  //Note, if object is added from manager, the access is 1
 *   index = 1,
 *   name = "cpe-Radio-1",
 *   parameters = {
 *     Alias = "cpe-Radio-1",
 *     ...
 *   },
 *   set_read_only = true
 * }
 */
amxd_status_t _radio_instance_add(amxd_object_t* template_object,
    amxd_param_t* param,
    amxd_action_t reason,
    const amxc_var_t* const args,
    amxc_var_t* const retval,
    void* priv)
{
    amxd_status_t status = amxd_status_unknown_error;
    const char* object_path = NULL;
    amxd_dm_t* dm = NULL;
    amxd_object_t* intf_object = NULL;

    status = amxd_action_object_add_inst(template_object, param, reason, args, retval, priv);
    when_false_trace(status == amxd_status_ok, exit, ERROR, "Failed to add Radio instance. status:%d", status);
    object_path = GET_CHAR(retval, "path");
    when_null_trace(object_path, exit, ERROR, "Not specified radio path");

    dm = wifi_get_dm();
    /* This will fail if adding instance from configuration file because the entry point is not called yet.
     * In this case, the radio private data will be created in manager_init.
     * Don't reset status because this is OK in this case
     */
    when_null(dm, exit);
    intf_object = amxd_dm_findf(dm, "%s", object_path);
    when_null(intf_object, exit);

    if (radio_create_private_data(intf_object)) {
        SAH_TRACEZ_ERROR(ME, "Failed to create radio private data");
    }

    SAH_TRACEZ_NOTICE(ME, "Radio instance %s added", object_path);

exit:
    return status;
}

/**
 * @brief Handle the action "destroy" for the radio instance destroyed. Destroy the private data for the radio instance.
 * @param instance_object The instance object of "WiFi.Radio."
 * @param param The parameter
 * @param reason The reason for the action
 * @param args The arguments for the action
 * @param retval The return value
 * @param priv The private data. always NULL even private data is created for this instance
 */
amxd_status_t _radio_instance_destroy(amxd_object_t* object,
    amxd_param_t* param,
    amxd_action_t reason,
    const amxc_var_t* const args,
    amxc_var_t* const retval,
    void* priv)
{
    amxd_status_t status = amxd_status_invalid_function_argument;
    amxd_status_t ret = amxd_status_unknown_error;

    if (reason != action_object_destroy) {
        goto exit;
    }

    if (amxd_object_get_type(object) != amxd_object_instance) {
        goto exit;
    }

    radio_destroy_private_data(object);

    ret = manager_delete_ssid_instances(object, wifi_get_dm());
    if (ret != amxd_status_ok) {
        char* radio_path = amxd_object_get_path(object, AMXD_OBJECT_INDEXED);
        if (radio_path) {
            SAH_TRACEZ_ERROR(ME, "Failed to delete all the SSID instances under Radio instance %s. status: %d", radio_path, ret);
            free(radio_path);
        }
    }

    status = amxd_action_object_destroy(object, param, reason, args, retval, priv);
    when_false_trace(status == amxd_status_ok, exit, ERROR, "Failed to delete Radio instance. status:%d", status);
    SAH_TRACEZ_INFO(ME, "Exiting radio_instance_destroy");

exit:
    return status;
}

/**
 * @brief Handle the action "write" for the radio instance. Verify the new value to write is valid.
 * @param object The object of "WiFi.Radio.", which carries the private data (if any)
 * @param param The parameter. the parameter holds the name and the previous value
 * @param reason The reason for the action
 * @param args The arguments for the action, the new value to write. its type is cstring_t.
 * @param retval The return value
 * @param priv The private data, which is NULL
 */
amxd_status_t _radio_set_operating_standards(amxd_object_t* object,
    amxd_param_t* param,
    amxd_action_t reason,
    const amxc_var_t* const args,
    amxc_var_t* const retval,
    void* priv)
{
    amxd_status_t status = amxd_status_invalid_function_argument;
    const char* name = NULL;
    const char* old_value = NULL;
    const char* new_value = NULL;

    bool support11be = false;
    bool support11ax = false;
    bool support11ac = false;

    when_null(args, exit);
    when_null(param, exit);
    new_value = amxc_var_constcast(cstring_t, args);
    when_null(new_value, exit);
    when_null(object, exit);
    name = amxutil_object_get_string(object, PARAM_RADIO_NAME);
    when_true(string_is_empty(name), exit);
    old_value = amxc_var_constcast(cstring_t, &param->value);

    /*
     * Skip validation during config file loading (before entry point is called).
     * At that point, parameters are applied one-by-one in file order, so dependent
     * parameters like OperatingFrequencyBand may not yet be set, causing
     * radio_get_capabilities to return incorrect results.
     */
    if (wifi_get_dm() == NULL) {
        status = amxd_action_object_write(object, param, reason, args, retval, priv);
        goto exit;
    }

    /* Best effort to verify the new value is valid. */
    if (radio_get_capabilities(object, &support11be, &support11ax, &support11ac) == 0) {
        if (!support11be && strstr(new_value, "be") != NULL) {
            SAH_TRACEZ_ERROR(ME, "Radio %s does not support 11be. Cannot set to %s", name, new_value);
            goto exit;
        }
        if (!support11ax && strstr(new_value, "ax") != NULL) {
            SAH_TRACEZ_ERROR(ME, "Radio %s does not support 11ax. Cannot set to %s", name, new_value);
            goto exit;
        }
        if (!support11ac && strstr(new_value, "ac") != NULL) {
            SAH_TRACEZ_ERROR(ME, "Radio %s does not support 11ac. Cannot set to %s", name, new_value);
            goto exit;
        }
    }

    status = amxd_action_object_write(object, param, reason, args, retval, priv);
    when_failed(status, exit);
    SAH_TRACEZ_INFO(ME, "Set Operating Standards for radio %s. %s -> %s", name, old_value, new_value);

exit:
    return status;
}

/**
 * @brief Handle the action "read" for the radio instance. Get the parameter value for the radio instance.
 * @param object The object of "WiFi.Radio.", which carries the private data (if any)
 * @param param The parameter. the parameter holds the name and the previous value
 * @param reason The reason for the action
 * @param args The arguments for the action
 * @param action_retval The return value
 * @param priv The private data
 */
amxd_status_t _radio_get_parameter(amxd_object_t* const object,
    amxd_param_t* const param,
    amxd_action_t reason,
    UNUSED const amxc_var_t* const args,
    amxc_var_t* const action_retval,
    UNUSED void* priv)
{
    amxd_status_t status = amxd_status_invalid_function_argument;
    wifi_get_handler_fn handler = NULL;
    const char* param_name = NULL;
    const char* radio_name = NULL;
    const char* radio_status = NULL;

    when_null(object, exit);
    when_null(param, exit);
    when_null(action_retval, exit);
    when_false(reason == action_param_read, exit);
    when_false(amxd_object_get_type(object) == amxd_object_instance, exit);

    param_name = amxd_param_get_name(param);
    when_null(param_name, exit);

    SAH_TRACEZ_INFO(ME, "Get parameter %s", param_name);

    radio_status = amxutil_object_get_string(object, PARAM_RADIO_STATUS);
    when_null(radio_status, exit);

    if (strcmp(radio_status, VALUE_RADIO_DOWN) == 0) {
        /* If the radio is down, return the default value */
        const amxc_var_t* var = amxd_object_get_param_value(object, param_name);
        if (var) {
            amxc_var_copy(action_retval, var);
            status = amxd_status_ok;
        }
    } else {
        for (uint32_t i = 0; i < ARRAY_SIZE(radio_get_handlers); i++) {
            if (strcmp(param_name, radio_get_handlers[i].parameter) == 0) {
                handler = radio_get_handlers[i].handler;
                break;
            }
        }

        if (handler) {
            radio_name = amxutil_object_get_string(object, PARAM_RADIO_NAME);
            status = handler(object, radio_name, action_retval);
        } else {
            SAH_TRACEZ_WARNING(ME, "No handler for parameter %s", param_name);
            status = amxd_status_function_not_implemented;
        }
    }

exit:
    if ((status != amxd_status_ok) && param_name) {
        SAH_TRACEZ_ERROR(ME, "Failed to get parameter %s. status=%d", param_name, status);
    }
    return status;
}

/**
 * @brief Handle the action "read" for the Stats object
 * @param object The object of "WiFi.Radio.x.Stats."
 * @param param The parameter(NULL in this case)
 * @param reason The reason for the action
 * @param args The arguments for the action. It carries the parameters to get the statistics, empty for all
 * @param action_retval The return value
 * @param priv The private data
 */
amxd_status_t _radio_get_stats(amxd_object_t* const object,
    UNUSED amxd_param_t* const param,
    amxd_action_t reason,
    const amxc_var_t* const args,
    amxc_var_t* const action_retval,
    UNUSED void* priv)
{
    amxd_object_t* radio_object = NULL;
    amxd_status_t status = amxd_status_invalid_function_argument;
    char* radio_fullpath = NULL;
    radio_stats_t stats = {0};

    when_null(object, exit);
    when_null(args, exit);
    when_null(action_retval, exit);
    when_false(reason == action_object_read, exit);

    radio_object = amxd_object_get_parent(object);
    when_null(radio_object, exit);

    /* Fullpath of the radio object: without dot and prefix "Device." */
    radio_fullpath = amxd_object_get_path(radio_object, AMXD_OBJECT_INDEXED);
    when_null(radio_fullpath, exit);

    /* Get the stats from data model, for example, "ManualChannelChangeCount" */
    status = amxd_action_object_read(object, param, reason, args, action_retval, priv);

    /* Get the stats from the driver */
    when_failed_trace(radio_get_stats(radio_object, &stats), exit, ERROR, "Failed to get stats for radio %s", radio_fullpath);

    /* Merge them into action_retval */
    struct {
        const char* param_name;
        void* value_ptr;
        uint32_t type;
    } stats_map[] = {
        { "BytesSent", &stats.bytes_sent, AMXC_VAR_ID_UINT64 },
        { "BytesReceived", &stats.bytes_received, AMXC_VAR_ID_UINT64 },
        { "PacketsSent", &stats.packets_sent, AMXC_VAR_ID_UINT64 },
        { "PacketsReceived", &stats.packets_received, AMXC_VAR_ID_UINT64 },
        { "ErrorsSent", &stats.errors_sent, AMXC_VAR_ID_UINT32 },
        { "ErrorsReceived", &stats.errors_received, AMXC_VAR_ID_UINT32 },
        { "DiscardPacketsSent", &stats.discard_packets_sent, AMXC_VAR_ID_UINT32 },
        { "DiscardPacketsReceived", &stats.discard_packets_received, AMXC_VAR_ID_UINT32 },
        { "ManualChannelChangeCount", &stats.manual_channel_change_count, AMXC_VAR_ID_UINT32 },
        { "PLCPErrorCount", &stats.PLCP_error_count, AMXC_VAR_ID_UINT32 },
        { "FCSErrorCount", &stats.FCS_error_count, AMXC_VAR_ID_UINT32 },
        { "InvalidMACCount", &stats.invalid_mac_count, AMXC_VAR_ID_UINT32 },
        { "PacketsOtherReceived", &stats.packets_other_received, AMXC_VAR_ID_UINT32 },
        { "Noise", &stats.noise, AMXC_VAR_ID_INT32 },
    };

    /**
     * Add all returned statistics to action_retval. don't check the content of args. For example, if user only wants to
     * get "BytesSent", the args will look like { access = 1, depth = 0, parameters = [ "BytesSent" ] }
     */
    for (uint32_t i = 0; i < ARRAY_SIZE(stats_map); i++) {
        amxc_var_t* var = GET_ARG(action_retval, stats_map[i].param_name);
        if (var) {
            switch (stats_map[i].type) {
                case AMXC_VAR_ID_UINT64:
                    amxc_var_set(uint64_t, var, *(uint64_t*)stats_map[i].value_ptr);
                    break;
                case AMXC_VAR_ID_UINT32:
                    amxc_var_set(uint32_t, var, *(uint32_t*)stats_map[i].value_ptr);
                    break;
                case AMXC_VAR_ID_INT32:
                    amxc_var_set(int32_t, var, *(int32_t*)stats_map[i].value_ptr);
                    break;
                default:
                    SAH_TRACEZ_WARNING(ME, "Unsupported type %s", amxc_var_get_type_name_from_id(stats_map[i].type));
                    break;
            }
        }
    }

    status = amxd_status_ok;

exit:
    if (radio_fullpath) {
        free(radio_fullpath);
    }

    return status;
}
