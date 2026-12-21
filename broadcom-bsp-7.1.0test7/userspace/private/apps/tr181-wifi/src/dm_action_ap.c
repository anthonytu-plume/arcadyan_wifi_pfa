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

#include "wifi_main.h"
#include "dm_action.h"
#include "debug.h"
#include "keys.h"
#include "wifi_ap.h"

#include <amxutils/amx_utils.h>

static int set_station_atf(const amxd_object_t* associated_device_object)
{
    int ret = -1;
    const char* mac = NULL;
    uint32_t percentage = 0;
    const char* ssid_name = NULL;

    when_null(associated_device_object, exit);

    mac = amxutil_object_get_string(associated_device_object, "MACAddress");
    when_true(string_is_empty(mac), exit);
    amxutil_object_get_uint32(associated_device_object, "SetStaATF", &percentage);

    ssid_name = amxutil_object_get_string(associated_device_object, "X_BROADCOM_COM_BssIfname");
    when_true(string_is_empty(ssid_name), exit);

    if (percentage == 0) {
        bool ssid_found = false;
        uint32_t ssid_aft = 0;

        amxd_object_t* ssid_template = amxd_dm_findf(wifi_get_dm(), "%s", FULLPATH_SSID);
        when_null(ssid_template, exit);

        amxd_object_iterate(instance, ssid_it, ssid_template) {
            amxd_object_t* ssid_instance = amxc_container_of(ssid_it, amxd_object_t, it);
            const char* name = amxutil_object_get_string(ssid_instance, PARAM_SSID_NAME);
            if ((name != NULL) && (strcmp(name, ssid_name) == 0)) {
                amxutil_object_get_uint32(ssid_instance, "SetATF", &ssid_aft);
                ssid_found = true;
                break;
            }
        }

        if (!ssid_found) {
            /* Best effort. don't exit */
            SAH_TRACEZ_WARNING(ME, "SSID %s not found", ssid_name);
        } else {
            percentage = ssid_aft;
        }
    }

    /* Set the ATF even the value is 0
     * 0     Auto mode - Driver automatically distributes remaining airtime equally among all "auto" stations
     * 1-100 Fixed percentage - The station is capped at this percentage of airtime (overrides BSS-level SetATF)
     */
    ret = wifi_ap_set_percentage(ssid_name, mac, percentage);

exit:
    return ret;
}

/**
 * @brief Handle the action for the associated device instance added.
 * @param template_object The template object of the associated device
 * @param param The parameter of the action
 * @param reason The reason of the action
 * @param args The arguments of the action
 *  it looks like this (just an example):
 *  {
 *   access = 1,
 *   parameters = {
 *     MACAddress = "ec:2a:72:35:89:8e",
 *     X_BROADCOM_COM_BssIfname = "wl0.3"
 *   }
 * }
 * @param retval The return value of the action
 * @param priv The private data of the action
 */
amxd_status_t _associated_device_instance_add(amxd_object_t* template_object,
                                              amxd_param_t* param,
                                              amxd_action_t reason,
                                              const amxc_var_t* const args,
                                              amxc_var_t* const retval,
                                              void* priv)
{
    amxd_status_t status = amxd_status_unknown_error;
    amxc_var_t* parameters = NULL;

    parameters = amxc_var_get_key(args, KEY_PARAMETERS, AMXC_VAR_FLAG_DEFAULT);
    when_null(parameters, exit);

    if (amxc_var_get_key(parameters, PARAM_ACCESS_POINT_ASSOCIATION_TIME, AMXC_VAR_FLAG_DEFAULT) == NULL) {
        amxc_ts_t now;
        amxc_ts_now(&now);
        amxc_var_add_key(amxc_ts_t, parameters, PARAM_ACCESS_POINT_ASSOCIATION_TIME, &now);
    }

    amxd_status_t rc = amxd_action_object_add_inst(template_object, param, reason, args, retval, priv);
    when_false_trace(rc == amxd_status_ok, exit, ERROR, "Failed to add associated device instance. status:%d", rc);

    const char* instance_path = GET_CHAR(retval, "path");
    when_null(instance_path, exit);
    const amxd_object_t* instance_object = amxd_dm_findf(wifi_get_dm(), "%s", instance_path);
    when_null(instance_object, exit);

    if (set_station_atf(instance_object) != 0) {
        SAH_TRACEZ_WARNING(ME, "Failed to set station ATF");
    }
    SAH_TRACEZ_INFO(ME, "Associated device instance added: %s", instance_path);

    status = amxd_status_ok;

exit:
    return status;
}

/**
 * @brief Handle the action "read" for the AssociatedDevice instance. Get the parameter values
 *        from data model first, then get counters from wifi driver and merge them together.
 * @param object The object of "WiFi.AccessPoint.x.AssociatedDevice.x."
 * @param param The parameter
 * @param reason The reason for the action
 * @param args The arguments for the action
 * @param action_retval The return value
 * @param priv The private data
 */
amxd_status_t _associated_device_get_params(amxd_object_t* const object,
    amxd_param_t* const param,
    amxd_action_t reason,
    const amxc_var_t* const args,
    amxc_var_t* const action_retval,
    void* priv)
{
    amxd_status_t status = amxd_status_invalid_function_argument;
    associated_dev_counters_t counters = {0};
    const char* ifname = NULL;
    const char* mac = NULL;

    when_null(object, exit);
    when_null(args, exit);
    when_null(action_retval, exit);
    when_false(reason == action_object_read, exit);
    when_false(amxd_object_get_type(object) == amxd_object_instance, exit);

    status = amxd_action_object_read(object, param, reason, args, action_retval, priv);
    when_failed(status, exit);

    ifname = amxutil_object_get_string(object, "X_BROADCOM_COM_BssIfname");
    when_true(string_is_empty(ifname), exit);
    mac = amxutil_object_get_string(object, "MACAddress");
    when_true(string_is_empty(mac), exit);

    status = amxd_status_unknown_error;
    when_failed_trace(wifi_ap_get_associated_dev_counters(ifname, mac, &counters), exit, 
                        ERROR, "Failed to get counters for AssociatedDevice: ifname='%s', mac='%s'", ifname, mac);

    struct {
        const char* param_name;
        void* value_ptr;
        uint32_t type;
    } counters_map[] = {
        { "LastDataDownlinkRate", &counters.last_data_downlink_rate, AMXC_VAR_ID_UINT32 },
        { "LastDataUplinkRate", &counters.last_data_uplink_rate, AMXC_VAR_ID_UINT32 },
        { "SignalStrength", &counters.signal_strength, AMXC_VAR_ID_INT32 },
        { "Noise", &counters.noise, AMXC_VAR_ID_INT32 },
    };

    for (uint32_t i = 0; i < ARRAY_SIZE(counters_map); i++) {
        amxc_var_t* var = GET_ARG(action_retval, counters_map[i].param_name);
        if (var) {
            switch (counters_map[i].type) {
                case AMXC_VAR_ID_UINT32:
                    amxc_var_set(uint32_t, var, *(uint32_t*)counters_map[i].value_ptr);
                    break;
                case AMXC_VAR_ID_INT32:
                    amxc_var_set(int32_t, var, *(int32_t*)counters_map[i].value_ptr);
                    break;
                default:
                    SAH_TRACEZ_WARNING(ME, "%s: unsupported type %s", counters_map[i].param_name, amxc_var_get_type_name_from_id(counters_map[i].type));
                    break;
            }
        }
    }

    status = amxd_status_ok;

exit:
    return status;
}

/**
 * @brief Handle the action "read" for the AssociatedDevice.Stats object. Get the statistics
 *        from wifi driver.
 * @param object The object of "WiFi.AccessPoint.x.AssociatedDevice.x.Stats."
 * @param param The parameter
 * @param reason The reason for the action
 * @param args The arguments for the action
 * @param ret_val The return value
 * @param priv The private data
 */
amxd_status_t _associated_device_get_stats(UNUSED amxd_object_t* const object,
    UNUSED amxd_param_t* const param,
    UNUSED amxd_action_t reason,
    UNUSED const amxc_var_t* const args,
    amxc_var_t* const ret_val,
    UNUSED void* priv)
{
    amxd_status_t status = amxd_status_invalid_function_argument;
    amxd_object_t* associated_device_object = NULL;
    associated_dev_stat_t stat = {0};
    const char* ifname = NULL;
    const char* mac = NULL;

    when_null(object, exit);
    when_null(ret_val, exit);
    when_false(reason == action_object_read, exit);

    associated_device_object = amxd_object_get_parent(object);
    when_null(associated_device_object, exit);

    ifname = amxutil_object_get_string(associated_device_object, "X_BROADCOM_COM_BssIfname");
    when_true(string_is_empty(ifname), exit);
    mac = amxutil_object_get_string(associated_device_object, "MACAddress");
    when_true(string_is_empty(mac), exit);

    status = amxd_status_unknown_error;
    when_failed_trace(wifi_ap_get_associated_dev_stat(ifname, mac, &stat), exit, ERROR, "Failed to get stats for AssociatedDevice");

    amxc_var_set_type(ret_val, AMXC_VAR_ID_HTABLE);

    amxc_var_add_key(uint64_t, ret_val, "BytesSent", stat.bytes_sent);
    amxc_var_add_key(uint64_t, ret_val, "BytesReceived", stat.bytes_received);
    amxc_var_add_key(uint64_t, ret_val, "PacketsSent", stat.packets_sent);
    amxc_var_add_key(uint64_t, ret_val, "PacketsReceived", stat.packets_received);
    amxc_var_add_key(uint32_t, ret_val, "ErrorsSent", stat.errors_sent);
    amxc_var_add_key(uint32_t, ret_val, "RetransCount", stat.retrans_count);
    amxc_var_add_key(uint32_t, ret_val, "FailedRetransCount", stat.failed_retrans_count);
    amxc_var_add_key(uint32_t, ret_val, "RetryCount", stat.retry_count);
    amxc_var_add_key(uint32_t, ret_val, "MultipleRetryCount", stat.multiple_retry_count);

    status = amxd_status_ok;

exit:
    return status;
}

