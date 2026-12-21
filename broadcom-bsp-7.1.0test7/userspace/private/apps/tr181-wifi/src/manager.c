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

#include "wifi_main.h"
#include "wifi_radio.h"
#include "wifi_ssid.h"
#include "manager.h"
#include "keys.h"
#include "debug.h"

#include <amxutils/amx_utils.h>
#include <os_defs.h>

static uint32_t get_number_of_ssids_per_radio(uint32_t radio_index)
{
    uint32_t ssid_per_radio = 0;

    amxd_object_t* ssid_template = amxd_dm_findf(wifi_get_dm(), "%s", FULLPATH_SSID);
    when_null_trace(ssid_template, exit, ERROR, "Failed to find ssid template");

    amxd_object_t* ssid_instance = NULL;
    amxd_object_iterate(instance, ssid_it, ssid_template) {
        ssid_instance = amxc_container_of(ssid_it, amxd_object_t, it);
        uint32_t adapter_index = (uint32_t)-1;
        amxutil_object_get_uint32(ssid_instance, "X_BROADCOM_COM_Adapter", &adapter_index);
        if (adapter_index == radio_index) {
            ssid_per_radio++;
        }
    }

exit:
    return ssid_per_radio;
}

/**
 * @brief Validate the radio instance in the data model
 * @param index_in_dm The index of the radio instance: 1-based
 * @return amxd_status_t The status of the validate operation
 */
static amxd_status_t validate_radio_instance(uint32_t index_in_dm)
{
    amxd_status_t status = amxd_status_unknown_error;
    /* The max length of the supported frequency bands: "2.4GHz, 5GHz, 6GHz". 32 characters is enough */
    char bands[BUFLEN_32] = {0};
    amxc_var_t params;
    amxc_var_init(&params);

    when_false_trace(index_in_dm > 0, exit, ERROR, "Invalid radio index: %d", index_in_dm);

    amxd_object_t* radio_template = amxd_dm_findf(wifi_get_dm(), "%s", FULLPATH_RADIO);
    when_null_trace(radio_template, exit, ERROR, "Failed to find radio template");

    amxd_object_t* radio_instance = amxd_object_get_instance(radio_template, NULL, index_in_dm);
    if (radio_instance == NULL) {
        SAH_TRACEZ_NOTICE(ME, "Radio instance %d not found, create it later", index_in_dm);
        status = amxd_status_ok;
        goto exit;
    }

    bool need_update = false;
    amxc_var_set_type(&params, AMXC_VAR_ID_HTABLE);

    uint32_t radio_index = index_in_dm - 1;
    uint32_t max_supported_ssids = 0;
    amxutil_object_get_uint32(radio_instance, PARAM_RADIO_MAX_SUPPORTED_SSIDS, &max_supported_ssids);
    if (max_supported_ssids == 0) {
        uint32_t ssid_per_radio = wlgetVirtIntfNo(radio_index);
        if (ssid_per_radio == 0) {
            /* Could not retrieve from wifi driver. Maybe DPD is on */
            ssid_per_radio = get_number_of_ssids_per_radio(radio_index);
        }

        if (ssid_per_radio != max_supported_ssids) {
            amxc_var_add_key(uint32_t, &params, PARAM_RADIO_MAX_SUPPORTED_SSIDS, ssid_per_radio);
            need_update = true;
        }
    }

    const char* radio_name = amxutil_object_get_string(radio_instance, PARAM_RADIO_NAME);
    when_true_trace(string_is_empty(radio_name), exit, ERROR, "Failed to get radio name");
    wlgetBands(radio_name, bands);
    if (bands[0] != '\0') {
        amxc_var_add_key(cstring_t, &params, PARAM_RADIO_SUPPORTED_FREQUENCY_BANDS, bands);
        need_update = true;
    }

    if (need_update) {
        status = amxutil_object_update(radio_instance, &params, wifi_get_dm());
        if (status != amxd_status_ok) {
            SAH_TRACEZ_ERROR(ME, "Failed to update radio instance %d: %d", index_in_dm, status);
            goto exit;
        }
    }
    status = amxd_status_ok;

exit:
    amxc_var_clean(&params);
    return status;
}

/**
 * @brief Add a radio instance to the data model
 * @param radio_name The name of the radio
 * @param radio_index The index of the radio: 1-based index
 * @return amxd_status_t The status of the add operation
 */
static amxd_status_t add_radio_instance(const char* radio_name, uint32_t radio_index)
{
    amxd_status_t status = amxd_status_ok;
    char bands[BUFLEN_32] = {0};
    uint32_t ssid_per_radio;
    amxc_var_t args;
    amxc_string_t str_version;

    amxc_var_init(&args);
    amxc_string_init(&str_version, 64);

    SAH_TRACEZ_INFO(ME, "Entering add_radio_instance: %s, %d", radio_name, radio_index);

    when_true(string_is_empty(radio_name), exit);
    when_false_trace(radio_index > 0, exit, ERROR, "Invalid radio index: %d", radio_index);

    ssid_per_radio = wlgetVirtIntfNo(radio_index - 1);
    wlgetBands(radio_name, bands);

    amxd_object_t* radio_template = amxd_dm_findf(wifi_get_dm(), "%s", FULLPATH_RADIO);
    when_null_trace(radio_template, exit, ERROR, "Failed to find radio template");

    amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(bool, &args, PARAM_RADIO_ENABLE, true);
    amxc_var_add_key(cstring_t, &args, PARAM_RADIO_STATUS, VALUE_RADIO_UP);
    /* The default value is true */
    amxc_var_add_key(bool, &args, PARAM_RADIO_AUTO_CHANNEL_SUPPORTED, true);
    amxc_var_add_key(cstring_t, &args, PARAM_RADIO_NAME, radio_name);
    amxc_var_add_key(cstring_t, &args, PARAM_RADIO_GUARD_INTERVAL, VALUE_AUTO);
    amxc_var_add_key(cstring_t, &args, PARAM_RADIO_TRANSMIT_POWER_SUPPORTED, "0,20,40,60,80,100");
    if (bands[0] != '\0') {
        amxc_var_add_key(cstring_t, &args, PARAM_RADIO_SUPPORTED_FREQUENCY_BANDS, bands);

        // Extract the first band from the bands string to initialize OperatingFrequencyBand
        char first_band[BUFLEN_32] = {0};
        const char* comma_pos = strchr(bands, ',');
        if (comma_pos != NULL) {
            size_t first_band_len = comma_pos - bands;
            if (first_band_len < sizeof(first_band)) {
                strncpy(first_band, bands, first_band_len);
                first_band[first_band_len] = '\0';
            }
        } else {
            strncpy(first_band, bands, sizeof(first_band) - 1);
        }

        if (first_band[0] != '\0') {
            amxc_var_add_key(cstring_t, &args, PARAM_RADIO_OPERATING_FREQUENCY_BAND, first_band);
        }
    }
    amxc_var_add_key(uint32_t, &args, PARAM_RADIO_MAX_SUPPORTED_SSIDS, ssid_per_radio);

    if (radio_get_version(radio_name, &str_version) == 0) {
        amxc_var_add_key(cstring_t, &args, "FirmwareVersion", amxc_string_get(&str_version, 0));
    }
    radio_update_rate(radio_name, &args);

    status = amxutil_object_add_instance(radio_template, radio_index, &args, wifi_get_dm());
    if (status != amxd_status_ok) {
        SAH_TRACEZ_ERROR(ME, "Failed to create radio instance %d: %d", radio_index, status);
        goto exit;
    }

exit:
    amxc_var_clean(&args);
    amxc_string_clean(&str_version);
    return status;
}

/**
 * @brief Adjust the data model for the hardware.
 *        If the actual number of hardware instances is greater than
 *        what is in the data model, add new instances in the data model.
 *        If the actual number of hardware instances is less than
 *        what is in the data model, remove the extra instances from the data model.
 *        SSID instances will be created by the event handler of Radio instances
 * @return amxd_status_t The status of the adjust for hardware
 */
static amxd_status_t dm_adjust_for_hardware(void)
{
    amxd_status_t status = amxd_status_ok; /* Don't change the initial value */
    uint32_t i = 0;
    uint32_t wl_cnt = (uint32_t)wlgetintfNo();
    amxc_string_t radio_name;
#if defined(BUILD_BCM_WLAN_DPDCTL)
    /* Include dummy interfaces due to DPD powered down interfaces */
    wl_cnt += wlgetdummyintfNo();
#endif

    SAH_TRACEZ_INFO(ME, "Entering dm_adjust_for_hardware: %d", wl_cnt);

    amxc_string_init(&radio_name, 32);
    amxd_object_t* wifi_object = amxd_dm_findf(wifi_get_dm(), "%s", FULLPATH_WIFI);
    when_null_trace(wifi_object, exit, ERROR, "Failed to find wifi object");

    uint32_t radio_cnt = 0, ssid_cnt = 0, ap_cnt = 0;
    amxutil_object_get_uint32(wifi_object, "RadioNumberOfEntries", &radio_cnt);
    amxutil_object_get_uint32(wifi_object, "SSIDNumberOfEntries", &ssid_cnt);
    amxutil_object_get_uint32(wifi_object, "AccessPointNumberOfEntries", &ap_cnt);
    SAH_TRACEZ_INFO(ME, "Data model: radio instances: %d, ssid instances: %d, ap instances: %d; Actual radio: %d", radio_cnt, ssid_cnt, ap_cnt, wl_cnt);

    for (i = 0; (i < radio_cnt && i < wl_cnt) && (status == amxd_status_ok); i++) {
        status = validate_radio_instance(i + 1);
    }
    when_false_trace(status == amxd_status_ok, exit, ERROR, "Failed to validate radio instances");

    /**
     * If we get here, actual count of hardware instances is greater than
     * what is in the data model, so add new instances in the data model.
     */
    uint32_t index_in_dm;
    for (i = radio_cnt; (i < wl_cnt) && (status == amxd_status_ok); i++) {
        amxc_string_setf(&radio_name, "wl%d", i);
        index_in_dm = i + 1;
        status = add_radio_instance(amxc_string_get(&radio_name, 0), index_in_dm);
        when_false_trace(status == amxd_status_ok, exit, ERROR, "Failed to add radio instance %d: status:%d", index_in_dm, status);
    }

    SAH_TRACEZ_NOTICE(ME, "dm_adjust_for_hardware: success");

exit:
    amxc_string_clean(&radio_name);
    return status;
}

/**
 * @brief Find the AssociatedDevice template object under the AccessPoint
 *        that corresponds to the given interface name.
 * @param ifname The interface name (e.g. "wl0", "wl1.1")
 * @return amxd_object_t* The AssociatedDevice template, or NULL on failure
 */
static amxd_object_t* find_associated_device_template_from_ifname(const char* ifname)
{
    amxd_object_t* associated_device_template = NULL;
    amxd_object_t* ssid_object = NULL;
    amxd_object_t* ap_object = NULL;
    amxd_dm_t* dm = wifi_get_dm();
    char* ssid_fullpath = NULL;
    amxc_string_t str_fullpath;

    amxc_string_init(&str_fullpath, 64);

    when_true(string_is_empty(ifname), exit);

    ssid_object = amxd_dm_findf(dm, "%s[Name == '%s'].", FULLPATH_SSID, ifname);
    when_null_trace(ssid_object, exit, ERROR, "Failed to find SSID instance for %s", ifname);

    ssid_fullpath = amxd_object_get_path(ssid_object, AMXD_OBJECT_INDEXED | AMXD_OBJECT_TERMINATE);
    when_null(ssid_fullpath, exit);
    amxc_string_setf(&str_fullpath, "%s%s", PREFIX_DEVICE, ssid_fullpath);

    ap_object = amxd_dm_findf(dm, "%s[SSIDReference == '%s'].", FULLPATH_ACCESS_POINT, amxc_string_get(&str_fullpath, 0));
    when_null_trace(ap_object, exit, ERROR, "Failed to find Access Point instance for %s", amxc_string_get(&str_fullpath, 0));

    associated_device_template = amxd_object_findf(ap_object, ".AssociatedDevice.");
    when_null_trace(associated_device_template, exit, ERROR, "Failed to find Associated Device template");

exit:
    amxc_string_clean(&str_fullpath);
    if (ssid_fullpath) {
        free(ssid_fullpath);
    }
    return associated_device_template;
}

/**
 * @brief Add an Access Point instance to the data model
 * @param radio_index The index of the radio: 0-based index
 * @param ssid_instance The SSID instance object
 * @param ssid_index The index of the SSID: 0-based index
 * @return amxd_status_t The status of the add operation
 */
amxd_status_t manager_add_access_point_instance(uint32_t radio_index, amxd_object_t* ssid_instance, uint32_t ssid_index)
{
    amxd_status_t status = amxd_status_unknown_error;
    amxc_var_t params;
    amxd_object_t* access_point_template = NULL;
    char* ssid_fullpath = NULL;
    amxc_string_t str_ssidreference;

    amxc_var_init(&params);
    amxc_string_init(&str_ssidreference, 64);

    when_null(ssid_instance, exit);
    ssid_fullpath = amxd_object_get_path(ssid_instance, AMXD_OBJECT_INDEXED | AMXD_OBJECT_TERMINATE);
    when_null(ssid_fullpath, exit);
    access_point_template = amxd_dm_findf(wifi_get_dm(), "%s", FULLPATH_ACCESS_POINT);
    when_null_trace(access_point_template, exit, ERROR, "Failed to find access point template");

    amxc_var_set_type(&params, AMXC_VAR_ID_HTABLE);
    bool ssid_enabled = false;
    if (amxutil_object_get_bool(ssid_instance, PARAM_SSID_ENABLE, &ssid_enabled) == 0) {
        amxc_var_add_key(bool, &params, PARAM_ACCESS_POINT_ENABLE, ssid_enabled);
    } else {
        SAH_TRACEZ_ERROR(ME, "Failed to get SSID enable status");
        goto exit;
    }
    amxc_var_add_key(uint32_t, &params, PARAM_ACCESS_POINT_ADAPTER, radio_index);
    amxc_var_add_key(uint32_t, &params, PARAM_ACCESS_POINT_INDEX, ssid_index);
    amxc_string_setf(&str_ssidreference, "%s%s", PREFIX_DEVICE, ssid_fullpath);
    amxc_var_add_key(cstring_t, &params, PARAM_ACCESS_POINT_SSID_REFERENCE, amxc_string_get(&str_ssidreference, 0));

    status = amxutil_object_add_instance(access_point_template, 0, &params, wifi_get_dm());
    if (status != amxd_status_ok) {
        SAH_TRACEZ_ERROR(ME, "Failed to create access point instance for SSID %d under radio %d: %d", ssid_index + 1, radio_index + 1, status);
        goto exit;
    }

exit:
    amxc_var_clean(&params);
    amxc_string_clean(&str_ssidreference);
    if (ssid_fullpath) {
        free(ssid_fullpath);
    }
    return status;
}

/**
 * @brief Delete the access point instances under a SSID instance
 * @param ssid_instance The SSID instance object
 * @return amxd_status_t The status of the delete operation
 */
amxd_status_t manager_delete_access_point_instance(amxd_object_t* ssid_instance)
{
    amxd_status_t status = amxd_status_invalid_arg;
    amxd_object_t* ap_template = NULL;
    amxd_object_t* ap_instance = NULL;
    char* ssid_fullpath = NULL;
    amxc_string_t str_ssid_reference;
    const char* ssid_reference = NULL;
    amxd_dm_t* dm = wifi_get_dm();

    amxc_string_init(&str_ssid_reference, 64);

    when_null(ssid_instance, exit);

    ap_template = amxd_dm_findf(wifi_get_dm(), "%s", FULLPATH_ACCESS_POINT);
    when_null_trace(ap_template, exit, ERROR, "Failed to find access point template");

    ssid_fullpath = amxd_object_get_path(ssid_instance, AMXD_OBJECT_INDEXED | AMXD_OBJECT_TERMINATE);
    when_null(ssid_fullpath, exit);
    amxc_string_setf(&str_ssid_reference, "%s%s", PREFIX_DEVICE, ssid_fullpath);
    ssid_reference = amxc_string_get(&str_ssid_reference, 0);

    amxd_object_iterate(instance, ap_it, ap_template) {
        ap_instance = amxc_container_of(ap_it, amxd_object_t, it);
        const char* ap_ssid_reference = amxutil_object_get_string(ap_instance, PARAM_ACCESS_POINT_SSID_REFERENCE);
        if (ap_ssid_reference && (strcmp(ap_ssid_reference, ssid_reference) == 0)) {
            status = amxutil_object_delete_instance(ap_instance, dm);
            if (status != amxd_status_ok) {
                SAH_TRACEZ_ERROR(ME, "Failed to delete access point instance %d under %s. status:%d", amxd_object_get_index(ap_instance), ssid_reference, status);
            }
            /* The access point instance is 1:1 mapping to the SSID instance, so we can exit after deleting one instance */
            goto exit;
        }
    }

    status = amxd_status_object_not_found;

exit:
    if (ssid_fullpath) {
        free(ssid_fullpath);
    }
    amxc_string_clean(&str_ssid_reference);
    return status;
}

/**
 * @brief Add a SSID instance to the data model
 * @param radio_index The index of the radio: 0-based index
 * @param radio_instance The radio instance object
 * @param ssid_index The index of the SSID: 0-based index
 * @return amxd_status_t The status of the add operation
 */
amxd_status_t manager_add_ssid_instance(uint32_t radio_index, amxd_object_t* radio_instance, uint32_t ssid_index)
{
    amxd_status_t status = amxd_status_invalid_arg;
    amxc_var_t params;
    char* radio_fullpath = NULL;
    amxc_string_t str_intf;
    amxc_string_t str_ssid;
    amxc_string_t str_lower_layers;
    amxd_object_t* ssid_template = NULL;

    amxc_var_init(&params);
    amxc_string_init(&str_intf, 64);
    amxc_string_init(&str_ssid, 64);
    amxc_string_init(&str_lower_layers, 64);

    when_null(radio_instance, exit);
    ssid_template = amxd_dm_findf(wifi_get_dm(), "%s", FULLPATH_SSID);
    when_null_trace(ssid_template, exit, ERROR, "Failed to find SSID template");

    radio_fullpath = amxd_object_get_path(radio_instance, AMXD_OBJECT_INDEXED);
    when_null(radio_fullpath, exit);

    amxc_var_set_type(&params, AMXC_VAR_ID_HTABLE);
    if (ssid_index == 0) {
        amxc_string_setf(&str_intf, "wl%d", radio_index);
        amxc_string_setf(&str_ssid, "BrcmAP%d", radio_index);
        amxc_var_add_key(bool, &params, PARAM_SSID_ENABLE, true);
    } else {
        amxc_string_setf(&str_intf, "wl%d.%d", radio_index, ssid_index);
        amxc_string_setf(&str_ssid, "wl%d_Guest%d", radio_index, ssid_index);
        amxc_var_add_key(bool, &params, PARAM_SSID_ENABLE, false);
    }

    amxc_var_add_key(cstring_t, &params, PARAM_SSID_NAME, amxc_string_get(&str_intf, 0));
    amxc_var_add_key(cstring_t, &params, PARAM_SSID_SSID, amxc_string_get(&str_ssid, 0));
    amxc_string_setf(&str_lower_layers, "%s%s", PREFIX_DEVICE, radio_fullpath);
    amxc_var_add_key(cstring_t, &params, PARAM_SSID_LOWER_LAYERS, amxc_string_get(&str_lower_layers, 0));
    amxc_var_add_key(uint32_t, &params, PARAM_SSID_ADAPTER, radio_index);
    amxc_var_add_key(uint32_t, &params, PARAM_SSID_INDEX, ssid_index);

    amxd_object_t* ssid_existing = amxd_dm_findf(wifi_get_dm(), "%s[Name == '%s'].", FULLPATH_SSID, amxc_string_get(&str_intf, 0));
    if (ssid_existing != NULL) {
        /* Bridge-port reconciliation for this instance is handled by
         * manager_bridge_poll_all() at boot and by the WlBrIndex-changed/
         * link-up triggers afterwards - no need to duplicate it here. */
        status = amxd_status_ok;
        goto exit;
    }

    status = amxutil_object_add_instance(ssid_template, 0, &params, wifi_get_dm());
    if (status != amxd_status_ok) {
        SAH_TRACEZ_ERROR(ME, "Failed to create SSID instance %d: %d", ssid_index + 1, status);
        goto exit;
    }

exit:
    amxc_var_clean(&params);
    amxc_string_clean(&str_intf);
    amxc_string_clean(&str_ssid);
    amxc_string_clean(&str_lower_layers);
    if (radio_fullpath) {
        free(radio_fullpath);
    }

    return status;
}

/**
 * @brief Delete all the SSID instances under a radio instance
 * @param radio_instance The radio instance object
 * @param dm The data model
 * @return amxd_status_t The status of the delete operation
 */
amxd_status_t manager_delete_ssid_instances(amxd_object_t* radio_instance, amxd_dm_t* const dm)
{
    amxd_status_t status = amxd_status_invalid_arg;
    amxd_object_t* ssid_template = NULL;
    amxd_object_t* ssid_instance = NULL;
    char* radio_fullpath = NULL;
    amxc_string_t str_lower_layers;
    const char* lower_layers = NULL;
    amxd_trans_t transaction;
    uint32_t ssid_count = 0;

    amxc_string_init(&str_lower_layers, 64);
    amxd_trans_init(&transaction);

    when_null(radio_instance, exit);
    when_null(dm, exit);

    radio_fullpath = amxd_object_get_path(radio_instance, AMXD_OBJECT_INDEXED);
    when_null(radio_fullpath, exit);
    amxc_string_setf(&str_lower_layers, "%s%s", PREFIX_DEVICE, radio_fullpath);
    lower_layers = amxc_string_get(&str_lower_layers, 0);

    ssid_template = amxd_dm_findf(dm, "%s", FULLPATH_SSID);
    when_null_trace(ssid_template, exit, ERROR, "Failed to find SSID template");

    amxd_trans_set_attr(&transaction, amxd_tattr_change_ro, true);
    amxd_trans_select_object(&transaction, ssid_template);

    amxd_object_iterate(instance, ssid_it, ssid_template) {
        ssid_instance = amxc_container_of(ssid_it, amxd_object_t, it);
        const char* ssid_lower_layers = amxutil_object_get_string(ssid_instance, PARAM_SSID_LOWER_LAYERS);
        if (ssid_lower_layers && (strcmp(ssid_lower_layers, lower_layers) == 0)) {
            /* Bridge-port cleanup happens generically in _ssid_instance_destroy()
             * (dm_action_ssid.c), which fires for every SSID deletion path, not
             * just this one - no need to duplicate it here. */
            status = amxd_trans_del_inst(&transaction, amxd_object_get_index(ssid_instance), NULL);
            when_false_trace(status == amxd_status_ok, exit, ERROR, "Failed to delete SSID instance %d under %s. status:%d", amxd_object_get_index(ssid_instance), lower_layers, status);
            ssid_count++;
        }
    }
    if (ssid_count == 0) {
        status = amxd_status_object_not_found;
    } else {
        status = amxd_trans_apply(&transaction, dm);
        if (status == amxd_status_ok) {
            SAH_TRACEZ_NOTICE(ME, "Deleted %d SSID instances under %s", ssid_count, lower_layers);
        }
    }

exit:
    amxc_string_clean(&str_lower_layers);
    amxd_trans_clean(&transaction);
    if (radio_fullpath) {
        free(radio_fullpath);
    }
    return status;
}

/**
 * @brief Add or update an associated device instance to the data model
 * @param ifname The interface name
 * @param client_mac The client MAC address
 * @param auth_type The authentication type
 * @return amxd_status_t The status of the add operation
 */
amxd_status_t manager_add_associated_device_instance(const char* ifname,
                                                     const char* client_mac,
                                                     uint32_t auth_type)
{
    amxd_status_t status = amxd_status_invalid_arg;
    amxd_object_t* associated_device_template = NULL;
    amxd_object_t* associated_device_object = NULL;
    amxd_dm_t* dm = wifi_get_dm();
    amxc_var_t params;

    amxc_var_init(&params);

    when_true(string_is_empty(ifname), exit);
    when_true(string_is_empty(client_mac), exit);

    associated_device_template = find_associated_device_template_from_ifname(ifname);
    when_null(associated_device_template, exit);

    bool new_auth_state = auth_type > 0 ? true : false;

    associated_device_object = amxd_object_findf(associated_device_template, ".[MACAddress == '%s'].", client_mac);
    if (associated_device_object) {
        bool auth_state = false;
        when_failed(amxutil_object_get_bool(associated_device_object, "AuthenticationState", &auth_state), exit);
        status = amxd_status_ok;
        if (new_auth_state != auth_state) {
            /* Don't trigger event "dm:object-changed" for AuthenticationState */
            amxc_var_t* var = (amxc_var_t*)amxd_object_get_param_value(associated_device_object, "AuthenticationState");
            if (var) {
                amxc_var_set_bool(var, new_auth_state);
                SAH_TRACEZ_NOTICE(ME, "Updated AuthenticationState for %s to %s", client_mac, new_auth_state ? "true" : "false");
            } else {
                status = amxd_status_unknown_error;
            }
        }
        goto exit;
    }

    amxc_var_set_type(&params, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(cstring_t, &params, "MACAddress", client_mac);
    amxc_var_add_key(cstring_t, &params, "X_BROADCOM_COM_BssIfname", ifname);
    amxc_var_add_key(bool, &params, "AuthenticationState", new_auth_state);
    amxc_var_add_key(bool, &params, "Active", true);
    /* Will trigger event "dm:instance-added" */
    status = amxutil_object_add_instance(associated_device_template, 0, &params, dm);
    when_false_trace(status == amxd_status_ok, exit, ERROR, "Failed to create Associated Device instance for %s: %d", client_mac, status);
    SAH_TRACEZ_NOTICE(ME, "Created Associated Device instance for %s", client_mac);

exit:
    amxc_var_clean(&params);
    return status;
}

/**
 * @brief Delete an associated device instance from the data model
 * @param ifname The interface name
 * @param client_mac The client MAC address
 * @return amxd_status_t The status of the delete operation
 */
amxd_status_t manager_delete_associated_device_instance(const char* ifname,
                                                        const char* client_mac)
{
    amxd_status_t status = amxd_status_invalid_arg;
    amxd_object_t* associated_device_template = NULL;
    amxd_object_t* associated_device_object = NULL;
    amxd_dm_t* dm = wifi_get_dm();

    when_true(string_is_empty(ifname), exit);
    when_true(string_is_empty(client_mac), exit);

    associated_device_template = find_associated_device_template_from_ifname(ifname);
    when_null(associated_device_template, exit);

    associated_device_object = amxd_object_findf(associated_device_template, ".[MACAddress == '%s'].", client_mac);
    when_null_trace(associated_device_object, exit, ERROR, "Associated Device instance not found for %s", client_mac);

    status = amxutil_object_delete_instance(associated_device_object, dm);
    if (status != amxd_status_ok) {
        SAH_TRACEZ_ERROR(ME, "Failed to delete Associated Device instance for %s: %d", client_mac, status);
        goto exit;
    }
    SAH_TRACEZ_NOTICE(ME, "Deleted Associated Device instance for %s", client_mac);

exit:
    return status;
}

const char* manager_get_mode_based_on_ifname(const char* ifname)
{
    const char* mode = NULL;
    amxd_object_t* ssid_object = NULL;

    when_true(string_is_empty(ifname), exit);

    ssid_object = amxd_dm_findf(wifi_get_dm(), "%s[Name == '%s'].", FULLPATH_SSID, ifname);
    when_null_trace(ssid_object, exit, ERROR, "Failed to find SSID instance for %s", ifname);

    mode = amxutil_object_get_string(ssid_object, "X_BROADCOM_COM_WlMode");

exit:
    return mode;
}

#ifdef BUILD_SMARTMESH_FOR_PRPL

/*
 * Bridge-port reconciliation (prplOS + bcmsmesh only - tr181-bridging does not
 * exist on Neo BDK builds, see BUILD_SMARTMESH_FOR_PRPL guard below).
 *
 * Membership is a pure function of WlBrIndex; link state is not a factor at
 * all. An interface can be enslaved to a bridge while link-down and will
 * simply not forward traffic until it comes up - no add/remove churn is
 * needed for link transitions. Creating a Bridging.Bridge.Port entry is a
 * datamodel-only operation; it's tr181-bridging's job to defer actually
 * enslaving the netdevice until it exists, not something to wait for here.
 *
 * Reconciliation is triggered from: _ssid_instance_add()/_ssid_instance_destroy()
 * (dm_action_ssid.c, cover every create/delete path), manager_bridge_poll_all()
 * below (covers instances restored from persistent storage, which skip both
 * action hooks), and handle_ssid_wlbrindex_changed() (wifi_ssid.c, covers
 * later config changes).
 *
 * Bridging. itself is guaranteed to already exist by the time manager_init()
 * runs: odl/prplos/tr181-wifi.odl declares requires "Bridging.", which makes
 * amxrt defer this app's entry-point (wifi_main -> manager_init) until
 * Bridging. is on the bus - no hand-rolled wait/poll is needed here.
 */

static bool bridge_port_path_get_index(const char* path, uint32_t* bridge_idx)
{
    const char* p = path ? strstr(path, "Bridge.") : NULL;

    if ((p == NULL) || (bridge_idx == NULL)) {
        return false;
    }
    return sscanf(p, "Bridge.%u.", bridge_idx) == 1;
}

/* Compares two object paths ignoring any trailing dot. tr181-bridging stores
 * Port.LowerLayers without the final dot (its write action trims it), whereas
 * paths built here via amxd_object_get_path(..., AMXD_OBJECT_TERMINATE) end
 * in one - a plain strcmp() would never match and leave stale ports behind. */
static bool bridge_path_equal(const char* a, const char* b)
{
    size_t len_a = strlen(a);
    size_t len_b = strlen(b);

    while ((len_a > 0) && (a[len_a - 1] == '.')) {
        len_a--;
    }
    while ((len_b > 0) && (b[len_b - 1] == '.')) {
        len_b--;
    }
    return (len_a == len_b) && (strncmp(a, b, len_a) == 0);
}

static const amxc_var_t* bridge_find_port_in_table(const amxc_var_t* table, const char* ssid_fullpath, const char** out_path)
{
    if (amxc_var_type_of(table) != AMXC_VAR_ID_HTABLE) {
        return NULL;
    }

    amxc_var_for_each(obj, table) {
        const char* port_ll = GET_CHAR(obj, "LowerLayers");
        if (port_ll && bridge_path_equal(port_ll, ssid_fullpath)) {
            if (out_path) {
                *out_path = amxc_var_key(obj);
            }
            return obj;
        }
    }

    return NULL;
}

/* Matches purely on LowerLayers (the TR-181-defined link between a bridge
 * port and its underlying interface) - no Alias/WirelessSectionName guessing. */
static const amxc_var_t* bridge_find_port_by_lowerlayers(const amxc_var_t* get_result, const char* ssid_fullpath, const char** out_path)
{
    const amxc_var_t* port_map = NULL;
    if (out_path) {
        *out_path = NULL;
    }
    when_null(get_result, exit);
    when_str_empty(ssid_fullpath, exit);

    if (amxc_var_type_of(get_result) == AMXC_VAR_ID_HTABLE) {
        port_map = bridge_find_port_in_table(get_result, ssid_fullpath, out_path);
    } else if (amxc_var_type_of(get_result) == AMXC_VAR_ID_LIST) {
        amxc_var_for_each(table_entry, get_result) {
            port_map = bridge_find_port_in_table(table_entry, ssid_fullpath, out_path);
            if (port_map != NULL) {
                break;
            }
        }
    }

exit:
    return port_map;
}

static int manager_bridge_poll_all(void)
{
    amxd_object_t* ssid_template = amxd_dm_findf(wifi_get_dm(), "%s", FULLPATH_SSID);
    when_null(ssid_template, exit);

    amxd_object_iterate(instance, ssid_it, ssid_template) {
        amxd_object_t* ssid_instance = amxc_container_of(ssid_it, amxd_object_t, it);
        const char* ifname = amxutil_object_get_string(ssid_instance, PARAM_SSID_NAME);
        char* ssid_path = amxd_object_get_path(ssid_instance, AMXD_OBJECT_INDEXED | AMXD_OBJECT_TERMINATE);
        int32_t wl_br_index = 0;
        amxutil_object_get_int32(ssid_instance, PARAM_SSID_WLBRINDEX, &wl_br_index);
        if (ifname && ssid_path) {
            amxc_string_t str_ssid_ref;
            amxc_string_init(&str_ssid_ref, 64);
            amxc_string_setf(&str_ssid_ref, "%s%s", PREFIX_DEVICE, ssid_path);
            manager_bridge_reconcile_port(ifname, amxc_string_get(&str_ssid_ref, 0), wl_br_index);
            amxc_string_clean(&str_ssid_ref);
        }
        if (ssid_path) {
            free(ssid_path);
        }
    }

exit:
    return 0;
}

#endif /* BUILD_SMARTMESH_FOR_PRPL */

/**
 * @brief Initialize the manager
 * @return int 0 if successful, -1 otherwise
 */
int manager_init(void)
{
    int rc = -1;
    amxd_status_t status = amxd_status_ok;

    radio_adjust_existing_instances();
    ssid_adjust_existing_instances();

    /* Hardware adjustment for WiFi */
    status = dm_adjust_for_hardware();
    if (status != amxd_status_ok) {
        SAH_TRACEZ_ERROR(ME, "Failed to adjust for hardware: %d", status);
        /* Init WiFi AFC? */
        goto exit;
    }

    rc = 0;
    /* Using WARNING level for sub modules */
    SAH_TRACEZ_WARNING(ME, "manager_init: success");

#ifdef BUILD_SMARTMESH_FOR_PRPL
    /* Bridging. is guaranteed to already be on the bus here (see
     * requires "Bridging."; in odl/prplos/tr181-wifi.odl). Poll the current
     * state of all wl interfaces once, then rely on WlBrIndex-changed/link-up
     * events afterwards (see manager_bridge_reconcile_port). */
    manager_bridge_poll_all();
#endif

exit:
    return rc;
}

#ifdef BUILD_SMARTMESH_FOR_PRPL
int manager_bridge_reconcile_port(const char* ifname, const char* ssid_fullpath, int32_t wl_br_index)
{
    amxb_bus_ctx_t* bus_ctx = NULL;
    amxc_string_t search_path;
    amxc_string_t add_path;
    amxc_var_t get_result;
    amxc_var_t args;
    amxc_var_t result;
    const char* prefix = "";
    const char* existing_path = NULL;
    const amxc_var_t* port_data = NULL;
    uint32_t current_bridge_idx = 0;
    bool found = false;
    bool ssid_enabled = false;
    amxd_object_t* ssid_obj = NULL;
    int rc = -1;

    amxc_string_init(&search_path, 128);
    amxc_string_init(&add_path, 64);
    amxc_var_init(&get_result);
    amxc_var_init(&args);
    amxc_var_init(&result);

    when_true(string_is_empty(ifname), exit);
    when_true(string_is_empty(ssid_fullpath), exit);

    ssid_obj = amxd_dm_findf(wifi_get_dm(), "%s[Name == '%s'].", FULLPATH_SSID, ifname);
    if ((ssid_obj == NULL) && (strncmp(ssid_fullpath, "Device.", 7) == 0)) {
        ssid_obj = amxd_dm_findf(wifi_get_dm(), "%s", ssid_fullpath + 7);
    }
    if (ssid_obj != NULL) {
        amxutil_object_get_bool(ssid_obj, PARAM_SSID_ENABLE, &ssid_enabled);
    }

    bus_ctx = amxb_be_who_has("Bridging.");
    if (bus_ctx == NULL) {
        bus_ctx = amxb_be_who_has("Device.Bridging.");
        prefix = "Device.";
    }

    if (bus_ctx == NULL) {
        SAH_TRACEZ_INFO(ME, "Bridging not present on bus yet, skipping bridge reconcile for %s", ifname);
        rc = 0;
        goto exit;
    }

    amxc_string_setf(&search_path, "%sBridging.Bridge.*.Port.", prefix);
    rc = amxb_get(bus_ctx, amxc_string_get(&search_path, 0), 0, &get_result, 5);
    port_data = bridge_find_port_by_lowerlayers(&get_result, ssid_fullpath, &existing_path);
    found = (rc == 0) && (port_data != NULL) && (existing_path != NULL) &&
            bridge_port_path_get_index(existing_path, &current_bridge_idx);

    if (wl_br_index < 0) {
        /* Config says this interface should not be under any bridge */
        if (found) {
            amxc_var_t del_result;
            amxc_var_init(&del_result);
            rc = amxb_del(bus_ctx, existing_path, 0, NULL, &del_result, 5);
            if (rc == 0) {
                SAH_TRACEZ_NOTICE(ME, "Removed bridge port %s for %s (WlBrIndex=-1)", existing_path, ifname);
            } else {
                SAH_TRACEZ_WARNING(ME, "Failed to remove bridge port %s for %s: %d", existing_path, ifname, rc);
            }
            amxc_var_clean(&del_result);
        }
        rc = 0;
        goto exit;
    }

    uint32_t desired_idx = (uint32_t)wl_br_index + 1;

    if (found && (current_bridge_idx == desired_idx)) {
        /* Already in the right bridge - update Enable if needed */
        bool current_enable = GET_BOOL(port_data, "Enable");
        if (current_enable != ssid_enabled) {
            amxc_var_t update_args;
            amxc_var_t update_res;
            amxc_var_init(&update_args);
            amxc_var_init(&update_res);
            amxc_var_set_type(&update_args, AMXC_VAR_ID_HTABLE);
            amxc_var_add_key(bool, &update_args, "Enable", ssid_enabled);
            rc = amxb_set(bus_ctx, existing_path, &update_args, &update_res, 5);
            if (rc == 0) {
                SAH_TRACEZ_NOTICE(ME, "Updated bridge port %s Enable=%d for %s", existing_path, ssid_enabled, ifname);
            } else {
                SAH_TRACEZ_WARNING(ME, "Failed to update bridge port %s Enable for %s: %d", existing_path, ifname, rc);
            }
            amxc_var_clean(&update_args);
            amxc_var_clean(&update_res);
        }
        rc = 0;
        goto exit;
    }

    if (found) {
        amxc_var_t del_result;
        amxc_var_init(&del_result);
        rc = amxb_del(bus_ctx, existing_path, 0, NULL, &del_result, 5);
        if (rc == 0) {
            SAH_TRACEZ_NOTICE(ME, "Removed bridge port %s for %s (moving to bridge %u)", existing_path, ifname, desired_idx);
        } else {
            SAH_TRACEZ_WARNING(ME, "Failed to remove bridge port %s for %s: %d", existing_path, ifname, rc);
        }
        amxc_var_clean(&del_result);
    }

    amxc_string_setf(&add_path, "%sBridging.Bridge.%u.Port.", prefix, desired_idx);
    amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);
    amxc_var_add_key(cstring_t, &args, "LowerLayers", ssid_fullpath);
    amxc_var_add_key(bool, &args, "Enable", ssid_enabled);

    rc = amxb_add(bus_ctx, amxc_string_get(&add_path, 0), 0, NULL, &args, &result, 5);
    if (rc == 0) {
        SAH_TRACEZ_NOTICE(ME, "Added bridge port for %s (LowerLayers='%s', Enable=%d) to %s",
                          ifname, ssid_fullpath, ssid_enabled, amxc_string_get(&add_path, 0));
    } else {
        SAH_TRACEZ_WARNING(ME, "Failed to add bridge port for %s to %s: %d", ifname, amxc_string_get(&add_path, 0), rc);
    }

exit:
    amxc_var_clean(&get_result);
    amxc_var_clean(&args);
    amxc_var_clean(&result);
    amxc_string_clean(&search_path);
    amxc_string_clean(&add_path);
    return rc;
}
#else
int manager_bridge_reconcile_port(UNUSED const char* ifname, UNUSED const char* ssid_fullpath, UNUSED int32_t wl_br_index)
{
    /* No tr181-bridging component on Neo BDK builds */
    return 0;
}
#endif /* BUILD_SMARTMESH_FOR_PRPL */

int manager_cleanup(void)
{
    return 0;
}

