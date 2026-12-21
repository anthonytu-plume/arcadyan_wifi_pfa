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
#include <stdio.h>
#include <ctype.h>
#include <unistd.h>
#include <inttypes.h>

#include "wifi_ap.h"
#include "wifi_main.h"
#include "keys.h"
#include "debug.h"

#include <amxutils/amx_utils.h>
#include <os_defs.h>
#include "wifi_util.h"

/**
 * For instance object, we can get its default values from its template object, but we can NOT
 * get default values of singleton object at runtime.
 * Just hardcode the default values for now.
 */
#define DEFAULT_MODE_ENABLED       "None"
#define DEFAULT_WL_AUTH_AKM       "open"
#define DEFAULT_WL_AUTH_MODE      "open"
#define DEFAULT_WEP_KEY           ""
#define DEFAULT_PRE_SHARED_KEY    ""
#define DEFAULT_KEY_PASSPHRASE    "1234567890"
#define DEFAULT_SAE_PASSPHRASE    "1234567890"
#define DEFAULT_WL_KEY1           "1234567890"
#define DEFAULT_WL_KEY2           "1234567890"
#define DEFAULT_WL_KEY3           "1234567890"
#define DEFAULT_WL_KEY4           "1234567890"
#define DEFAULT_WL_KEY_INDEX      1

#define MDMVS_WEP_64                   "WEP-64"
#define MDMVS_WEP_128                  "WEP-128"
#define MDMVS_NONE                     "None"
#define MDMVS_WPA_PERSONAL             "WPA-Personal"
#define MDMVS_WPA2_PERSONAL            "WPA2-Personal"
#define MDMVS_WPA_WPA2_PERSONAL        "WPA-WPA2-Personal"
#define MDMVS_WPA3_PERSONAL_TRANSITION "WPA3-Personal-Transition"
#define MDMVS_WPA3_PERSONAL            "WPA3-Personal"
#define MDMVS_WPA2_ENTERPRISE          "WPA2-Enterprise"
#define MDMVS_WPA_WPA2_ENTERPRISE      "WPA-WPA2-Enterprise"

#define STA_INFO_KEY_LASTRXRATE      "rate of last rx pkt:"
#define STA_INFO_KEY_LASTTXRATE      "rate of last tx pkt:"
#define STA_INFO_KEY_RSSI            "rssi of rx data frames:"
#define STA_INFO_KEY_NOISE           "noise floor:"

#ifdef RUN_SIMULATION
#define TMP_PATH PREFIX_FS"/var"
#else
#define TMP_PATH "/var"
#endif

static char* getNumber(char* source, int32_t* value)
{
    char *ptr = source;
    int negative = 0;
    int ans = 0;

    while ((*ptr != '\0') && (*ptr != ' '))
    {
        if (isdigit(*ptr))
            ans = 10 * ans + (*ptr - '0');
        else if (!negative && *ptr == '-')
            negative = 1;

        ptr++;
    }
    *value = negative ? ans * -1 : ans;

    if (*ptr == '\0')
        return NULL;
    else
        return ptr + 1;
}

static int convert_binary_to_hex(const char* binary_buf, uint32_t binary_buf_len, amxc_string_t* str_hex)
{
    int retval = -1;

    when_null(binary_buf, exit);
    when_null(str_hex, exit);
    when_false(binary_buf_len > 0, exit);

    amxc_string_reset(str_hex);

    for (uint32_t i = 0; i < binary_buf_len; i++) {
        int rc = amxc_string_appendf(str_hex, "%02x", (unsigned char)binary_buf[i]);
        if (rc != 0) {
            amxc_string_reset(str_hex);
            goto exit;
        }
    }
    retval = 0;

exit:
    return retval;
}

static amxd_object_t* get_radio_object(amxd_object_t* security_object)
{
    amxd_object_t* ap_object = NULL;
    amxd_object_t* radio_object = NULL;
    amxd_dm_t* dm = wifi_get_dm();

    when_null(security_object, exit);
    when_null(dm, exit);

    ap_object = amxd_object_get_parent(security_object);
    when_null(ap_object, exit);

    uint32_t adaptor;
    when_failed(amxutil_object_get_uint32(ap_object, PARAM_ACCESS_POINT_ADAPTER, &adaptor), exit);

    radio_object = amxd_dm_findf(dm, "%s%d", FULLPATH_RADIO, adaptor + 1);
    when_null(radio_object, exit);

exit:
    return radio_object;
}

static void handle_security_reset(amxd_object_t* security_object, const amxc_var_t* reset, amxc_var_t* args_to_update)
{
    bool current_reset = false;

    when_null(security_object, exit);
    when_null(reset, exit);
    when_null(args_to_update, exit);

    current_reset = GET_BOOL(reset, KEY_TO);
    /* Do nothing if the reset is not true */
    when_false(current_reset, exit);

    /*
     * Set Security.Reset back to false without transaction so no dm:object-changed is emitted.
     * This avoids infinite recursion since Reset triggers this handler.
     * Using amxd_object_set_value to properly update the parameter through the data model API
     * with the access flag set to avoid triggering events.
     */
    amxd_object_set_value(bool, security_object, PARAM_SECURITY_RESET, false);

    /* Reset security parameters to their default values */
    amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_MODE_ENABLED, DEFAULT_MODE_ENABLED);
    amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTAKM, DEFAULT_WL_AUTH_AKM);
    amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTMODE, DEFAULT_WL_AUTH_MODE);
    amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WEP_KEY, DEFAULT_WEP_KEY);
    amxc_var_add_key(cstring_t, args_to_update, "PreSharedKey", DEFAULT_PRE_SHARED_KEY);
    amxc_var_add_key(cstring_t, args_to_update, "KeyPassphrase", DEFAULT_KEY_PASSPHRASE);
    amxc_var_add_key(cstring_t, args_to_update, "SAEPassphrase", DEFAULT_SAE_PASSPHRASE);
    amxc_var_add_key(cstring_t, args_to_update, "X_BROADCOM_COM_WlKey1", DEFAULT_WL_KEY1);
    amxc_var_add_key(cstring_t, args_to_update, "X_BROADCOM_COM_WlKey2", DEFAULT_WL_KEY2);
    amxc_var_add_key(cstring_t, args_to_update, "X_BROADCOM_COM_WlKey3", DEFAULT_WL_KEY3);
    amxc_var_add_key(cstring_t, args_to_update, "X_BROADCOM_COM_WlKey4", DEFAULT_WL_KEY4);
    amxc_var_add_key(int32_t, args_to_update, PARAM_SECURITY_X_BROADCOM_COM_WLKEYINDEX, DEFAULT_WL_KEY_INDEX);

exit:
    return;
}

static void handle_security_mode_enabled(amxd_object_t* security_object, const amxc_var_t* mode_enabled, amxc_var_t* args_to_update)
{
    const char* new_mode_enabled = NULL;
    amxd_object_t* radio_object = NULL;
    amxd_dm_t* dm = wifi_get_dm();
    bool sha256_enabled = false;
    amxc_var_t radio_parameters;

    amxc_var_init(&radio_parameters);

    when_null(security_object, exit);
    when_null(mode_enabled, exit);
    when_null(args_to_update, exit);
    when_null(dm, exit);

    new_mode_enabled = GET_CHAR(mode_enabled, KEY_TO);
    when_null(new_mode_enabled, exit);

    when_failed(amxutil_object_get_bool(security_object, PARAM_SECURITY_SHA256_ENABLED, &sha256_enabled), exit);

    radio_object = get_radio_object(security_object);
    when_null(radio_object, exit);

    amxc_var_set_type(&radio_parameters, AMXC_VAR_ID_HTABLE);

    if (strcmp(new_mode_enabled, MDMVS_WEP_64) == 0 || strcmp(new_mode_enabled, MDMVS_WEP_128) == 0) {
        amxc_var_add_key(cstring_t, &radio_parameters, PARAM_RADIO_X_BROADCOM_COM_WLNMODE, "off");

        amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTMODE, "open");
        amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTAKM, "open");
        amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLWEP, "enabled");
    } else {
        amxc_var_add_key(cstring_t, &radio_parameters, PARAM_RADIO_X_BROADCOM_COM_WLNMODE, "auto");

        amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLWEP, "disabled");
        if (strcmp(new_mode_enabled, MDMVS_NONE) == 0) {
            amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTMODE, "open");
            amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTAKM, "open");
        } else if (strcmp(new_mode_enabled, MDMVS_WPA_PERSONAL) == 0) {
            amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTMODE, "open");
            amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTAKM, "psk");
        } else if (strcmp(new_mode_enabled, MDMVS_WPA2_PERSONAL) == 0) {
            amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTMODE, "open");

            if (sha256_enabled) {
                amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTAKM, "psk2 psk2sha256");
            } else {
                amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTAKM, "psk2");
            }
        } else if (strcmp(new_mode_enabled, MDMVS_WPA_WPA2_PERSONAL) == 0) {
            amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTMODE, "open");
            amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTAKM, "psk psk2");
        } else if (strcmp(new_mode_enabled, MDMVS_WPA3_PERSONAL_TRANSITION) == 0) {
            amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTMODE, "open");
            if (sha256_enabled) {
                amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTAKM, "psk2 psk2sha256 sae");
            } else {
                amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTAKM, "psk2 sae");
            }
        } else if (strcmp(new_mode_enabled, MDMVS_WPA3_PERSONAL) == 0) {
            amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTMODE, "open");
            amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTAKM, "sae");
        } else if (strcmp(new_mode_enabled, MDMVS_WPA2_ENTERPRISE) == 0) {
            amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTMODE, "radius");
            amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTAKM, "wpa2");
        } else if (strcmp(new_mode_enabled, MDMVS_WPA_WPA2_ENTERPRISE) == 0) {
            amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTMODE, "radius");
            amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTAKM, "wpa wpa2");
        } else {
            // Do nothing
        }
    }

    if (amxutil_object_update(radio_object, &radio_parameters, dm) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to update radio object");
        goto exit;
    }

exit:
    amxc_var_clean(&radio_parameters);
    return;
}

static void handle_security_sha256_enabled(amxd_object_t* security_object, const amxc_var_t* sha256_enabled, amxc_var_t* args_to_update)
{
    bool current_sha256_enabled = false;
    const char* mode_enabled = NULL;

    when_null(security_object, exit);
    when_null(sha256_enabled, exit);
    when_null(args_to_update, exit);

    current_sha256_enabled = GET_BOOL(sha256_enabled, KEY_TO);

    mode_enabled = amxutil_object_get_string(security_object, PARAM_SECURITY_MODE_ENABLED);
    when_true(string_is_empty(mode_enabled), exit);

    if (strcmp(mode_enabled, MDMVS_WPA2_PERSONAL) == 0) {
        if (current_sha256_enabled) {
            amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTAKM, "psk2 psk2sha256");
        } else {
            amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTAKM, "psk2");
        }
    } else if (strcmp(mode_enabled, MDMVS_WPA3_PERSONAL_TRANSITION) == 0) {
        if (current_sha256_enabled) {
            amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTAKM, "psk2 psk2sha256 sae");
        } else {
            amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLAUTAKM, "psk2 sae");
        }
    }

exit:
    return;
}

static void handle_security_auth_akm(amxd_object_t* security_object, const amxc_var_t* auth_akm, amxc_var_t* args_to_update)
{
    const char* current_auth_akm = NULL;
    /* Possible values: open, psk, psk2, sae, wpa, wpa2, 256 bytes is long enough for the string */
    char strAkm[BUFLEN_256] = {0};

    when_null(security_object, exit);
    when_null(auth_akm, exit);
    when_null(args_to_update, exit);

    current_auth_akm = GET_CHAR(auth_akm, KEY_TO);
    when_null(current_auth_akm, exit);

    /* Note: the checking sequence does matter. */
    snprintf(strAkm, sizeof(strAkm), "%s ", current_auth_akm);

    if (strstr(strAkm, "psk2 ") && strstr(strAkm, "psk ")) {
        amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_MODE_ENABLED, MDMVS_WPA_WPA2_PERSONAL);
        amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLWEP, "disabled");
    } else if (strstr(strAkm, "psk2 ") && strstr(strAkm, "sae ")) {
        amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_MODE_ENABLED, MDMVS_WPA3_PERSONAL_TRANSITION);
        amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLWEP, "disabled");
    } else if (strstr(strAkm, "psk2 ")) {
        amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_MODE_ENABLED, MDMVS_WPA2_PERSONAL);
        amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLWEP, "disabled");
    } else if (strstr(strAkm, "psk ")) {
        amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_MODE_ENABLED, MDMVS_WPA_PERSONAL);
        amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLWEP, "disabled");
    } else if (strstr(strAkm, "sae ")) {
        amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_MODE_ENABLED, MDMVS_WPA3_PERSONAL);
        amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLWEP, "disabled");
    } else if (strstr(strAkm, "wpa2 ") && strstr(strAkm, "wpa ")) {
        amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_MODE_ENABLED, MDMVS_WPA_WPA2_ENTERPRISE);
        amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLWEP, "disabled");
    } else if (strstr(strAkm, "wpa2 ")) {
        amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_MODE_ENABLED, MDMVS_WPA2_ENTERPRISE);
        amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_WLWEP, "disabled");
    } else if ((strcmp(current_auth_akm, "open") == 0) || (strcmp(current_auth_akm, "") == 0)) {
        amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_MODE_ENABLED, "None");
    }

    amxc_var_add_key(bool, args_to_update, PARAM_SECURITY_SHA256_ENABLED, (strstr(strAkm, "psk2sha256 ")) ? true : false);

exit:
    return;
}

static void handle_security_wep_key(amxd_object_t* security_object, const amxc_var_t* wep_key, amxc_var_t* args_to_update)
{
    const char* current_wep_key = NULL;
    int32_t wlkey_index = -1;
    char param_wlkey[BUFLEN_64] = {0};

    when_null(security_object, exit);
    when_null(wep_key, exit);
    when_null(args_to_update, exit);

    current_wep_key = GET_CHAR(wep_key, KEY_TO);
    when_null(current_wep_key, exit);

    when_failed(amxutil_object_get_int32(security_object, PARAM_SECURITY_X_BROADCOM_COM_WLKEYINDEX, &wlkey_index), exit);
    /*Even the value range is checked in the amxd/ODL, we still need to check it here to be safe*/
    when_false(wlkey_index >= 1 && wlkey_index <= 4, exit);
    snprintf(param_wlkey, sizeof(param_wlkey), "X_BROADCOM_COM_WlKey%d", wlkey_index);

    amxc_var_add_key(cstring_t, args_to_update, param_wlkey, current_wep_key);

exit:
    return;
}

static void handle_security_wlwep(amxd_object_t* security_object, const amxc_var_t* wlwep, amxc_var_t* args_to_update)
{
    const char* current_wlwep = NULL;

    when_null(security_object, exit);
    when_null(wlwep, exit);
    when_null(args_to_update, exit);

    current_wlwep = GET_CHAR(wlwep, KEY_TO);
    when_null(current_wlwep, exit);

    if (strcmp(current_wlwep, "enabled") == 0) {
        amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_MODE_ENABLED, MDMVS_WEP_64);
    } else if (strcmp(current_wlwep, "disabled") == 0) {
        amxc_var_add_key(cstring_t, args_to_update, PARAM_SECURITY_MODE_ENABLED, "None");
    } else {
        SAH_TRACEZ_WARNING(ME, "Unknown WEP mode: %s", current_wlwep);
        goto exit;
    }

exit:
    return;
}

static void handle_security_wlkey_index(amxd_object_t* security_object, const amxc_var_t* wlkey_index, amxc_var_t* args_to_update)
{
    int32_t current_wlkey_index = 0;
    const char* current_key = NULL;
    amxc_string_t str_hex;

    amxc_string_init(&str_hex, 128);

    when_null(security_object, exit);
    when_null(wlkey_index, exit);
    when_null(args_to_update, exit);

    current_wlkey_index = GET_INT32(wlkey_index, KEY_TO);
    when_false(current_wlkey_index >= 1 && current_wlkey_index <= 4, exit);

    switch (current_wlkey_index) {
        /* The wlkey index is limited to 1-4 */
        case 1:
            current_key = amxutil_object_get_string(security_object, "X_BROADCOM_COM_WlKey1");
            break;
        case 2:
            current_key = amxutil_object_get_string(security_object, "X_BROADCOM_COM_WlKey2");
            break;
        case 3:
            current_key = amxutil_object_get_string(security_object, "X_BROADCOM_COM_WlKey3");
            break;
        case 4:
            current_key = amxutil_object_get_string(security_object, "X_BROADCOM_COM_WlKey4");
            break;
    }

    when_true(string_is_empty(current_key), exit);
    when_failed(convert_binary_to_hex(current_key, strlen(current_key), &str_hex), exit);

    amxc_var_add_key(cstring_t, args_to_update, "WEPKey", amxc_string_get(&str_hex, 0));

exit:
    amxc_string_clean(&str_hex);
    return;
}
/**
 * @brief Set the percentage (ATF) for an associated device.
 * @param ssid_name The SSID name
 * @param mac The MAC address of the associated device
 * @param percentage The percentage value to set (0-100, this is defined in odl)
 * @return 0 if successful, -1 if error
 */
int wifi_ap_set_percentage(const char* ssid_name, const char* mac, uint32_t percentage)
{
    int ret = -1;
    amxc_string_t str_cmd;

    amxc_string_init(&str_cmd, 128);

    when_null(ssid_name, exit);
    when_null(mac, exit);
    when_false_trace(percentage <= 100, exit, ERROR, "Invalid percentage: %u", percentage);

    amxc_string_setf(&str_cmd, "wl -i %s atm_staperc %s %u", ssid_name, mac, percentage);
    wifi_util_do_system_action("wifi_ap", (char*)amxc_string_get(&str_cmd, 0));

    ret = 0;

exit:
    amxc_string_clean(&str_cmd);
    return ret;
}

/**
 * @brief Handle the security object changed event.
 * @param data The data of the event. it looks like this:
 * {
 *   eobject = "WiFi.AccessPoint.[cpe-AccessPoint-1].Security.",
 *   object = "WiFi.AccessPoint.cpe-AccessPoint-1.Security.",
 *   parameters = {
 *     Reset = {
 *       from = false,
 *       to = true
 *     }
 *   },
 *   path = "WiFi.AccessPoint.1.Security."
 * }
 */
void security_handle_object_changed(const amxc_var_t* const data)
{
    amxd_object_t* security_object = NULL;
    amxc_var_t args_to_update;
    amxd_dm_t* dm = wifi_get_dm();
    amxc_var_t* parameters = NULL;

    amxc_var_init(&args_to_update);

    when_null(data, exit);
    when_null(dm, exit);

    const char* fullpath = GET_CHAR(data, "path");
    when_null(fullpath, exit);

    /* Debug the data. Remove it later. */
    SAH_TRACEZ_NOTICE(ME, "Handle Security changed: %s", fullpath);
    amxutil_dump_var(data, ME);

    security_object = amxd_dm_findf(dm, "%s", fullpath);
    when_null(security_object, exit);

    parameters = amxc_var_get_key(data, KEY_PARAMETERS, AMXC_VAR_FLAG_DEFAULT);
    when_null(parameters, exit);

    amxc_var_set_type(&args_to_update, AMXC_VAR_ID_HTABLE);

    /**
     * Add Security-specific parameter handling here (e.g. Reset, ModeEnabled, etc.)
     * and push to driver/manager or add derived values to args_to_update.
     */
    const amxc_var_t* reset = amxc_var_get_key(parameters, PARAM_SECURITY_RESET, AMXC_VAR_FLAG_DEFAULT);
    if (reset) {
        handle_security_reset(security_object, reset, &args_to_update);
    }

    const amxc_var_t* mode_enabled = amxc_var_get_key(parameters, PARAM_SECURITY_MODE_ENABLED, AMXC_VAR_FLAG_DEFAULT);
    if (mode_enabled) {
        handle_security_mode_enabled(security_object, mode_enabled, &args_to_update);
    }

    const amxc_var_t* sha256_enabled = amxc_var_get_key(parameters, PARAM_SECURITY_SHA256_ENABLED, AMXC_VAR_FLAG_DEFAULT);
    if (sha256_enabled) {
        handle_security_sha256_enabled(security_object, sha256_enabled, &args_to_update);
    }

    const amxc_var_t* auth_akm = amxc_var_get_key(parameters, PARAM_SECURITY_WLAUTAKM, AMXC_VAR_FLAG_DEFAULT);
    if (auth_akm) {
        handle_security_auth_akm(security_object, auth_akm, &args_to_update);
    }

    const amxc_var_t* wep_key = amxc_var_get_key(parameters, PARAM_SECURITY_WEP_KEY, AMXC_VAR_FLAG_DEFAULT);
    if (wep_key) {
        handle_security_wep_key(security_object, wep_key, &args_to_update);
    }

    const amxc_var_t* wlwep = amxc_var_get_key(parameters, PARAM_SECURITY_WLWEP, AMXC_VAR_FLAG_DEFAULT);
    if (wlwep) {
        handle_security_wlwep(security_object, wlwep, &args_to_update);
    }

    const amxc_var_t* wlkey_index = amxc_var_get_key(parameters, PARAM_SECURITY_X_BROADCOM_COM_WLKEYINDEX, AMXC_VAR_FLAG_DEFAULT);
    if (wlkey_index) {
        handle_security_wlkey_index(security_object, wlkey_index, &args_to_update);
    }

    when_false(amxutil_get_number_of_keys(&args_to_update) > 0, exit);
    SAH_TRACEZ_INFO(ME, "Args to update: ");
    amxutil_dump_var(&args_to_update, ME);

    amxd_status_t status = amxutil_object_update(security_object, &args_to_update, dm);
    when_false_trace(status == amxd_status_ok, exit, ERROR, "Failed to update Security instance %s. status:%d", fullpath, status);
    SAH_TRACEZ_INFO(ME, "Security instance %s updated", fullpath);

exit:
    amxc_var_clean(&args_to_update);
    return;
}

/**
 * @brief Update the status of the Access Point based on the SSID status
 * @param ssid_object The SSID object
 * @param up The status to update
 * @return 0 if successful, -1 if error
 */
int wifi_ap_update_status(const amxd_object_t* ssid_object, bool up)
{
    int ret = -1;
    amxc_string_t str_reference;
    amxd_object_t* ap_object = NULL;
    amxd_dm_t* dm = wifi_get_dm();
    char* ssid_fullpath = NULL;

    amxc_string_init(&str_reference, 64);

    when_null(dm, exit);
    when_null(ssid_object, exit);

    ssid_fullpath = amxd_object_get_path(ssid_object, AMXD_OBJECT_INDEXED | AMXD_OBJECT_TERMINATE);
    when_null(ssid_fullpath, exit);
    amxc_string_setf(&str_reference, "%s%s", PREFIX_DEVICE, ssid_fullpath);

    ap_object = amxd_dm_findf(dm, "%s[SSIDReference == '%s'].", FULLPATH_ACCESS_POINT, amxc_string_get(&str_reference, 0));
    when_null(ap_object, exit);

    amxc_var_t* var = (amxc_var_t*)amxd_object_get_param_value(ap_object, PARAM_ACCESS_POINT_STATUS);
    when_null(var, exit);
    /* Only update the status in data model (will not trigger any event) */
    if (up) {
        amxc_var_set(cstring_t, var, "Enabled");
    } else {
        amxc_var_set(cstring_t, var, "Disabled");
    }

    ret = 0;

exit:
    amxc_string_clean(&str_reference);
    if (ssid_fullpath) {
        free(ssid_fullpath);
    }
    return ret;
}

/**
 * @brief Get the counters for an associated device
 * @param ifname The interface name
 * @param mac The MAC address of the associated device
 * @param counters The counters to update
 * @return 0 if successful, -1 if error
 * Note: borrowed from rutWifi_getAssocDevCounters    
 */
int wifi_ap_get_associated_dev_counters(const char* ifname, const char* mac, associated_dev_counters_t* counters)
{
    int ret = -1;
    amxc_string_t str_cmd;
    amxc_string_t str_file_path;
    FILE *fp = NULL;
    char* file_path = NULL;

    amxc_string_init(&str_cmd, 128);
    amxc_string_init(&str_file_path, 128);

    when_null(ifname, exit);
    when_null(mac, exit);
    when_null(counters, exit);

    memset(counters, 0, sizeof(associated_dev_counters_t));

    amxc_string_setf(&str_cmd, "wlctl -i %s sta_info %s > %s/%s_%scounters", ifname, mac, TMP_PATH, ifname, mac);
    wifi_util_do_system_action("wifi_ap", (char*)amxc_string_get(&str_cmd, 0));

    amxc_string_setf(&str_file_path, "%s/%s_%scounters", TMP_PATH, ifname, mac);
    file_path = (char*)amxc_string_get(&str_file_path, 0);
    fp = fopen(file_path, "r");
    when_null(fp, exit);

    char buf[BUFLEN_1024];
    while (fgets(buf, sizeof(buf), fp)) {
        char *ptr;
        if ((ptr = strstr(buf, STA_INFO_KEY_LASTRXRATE)) != NULL)
            sscanf(ptr + strlen(STA_INFO_KEY_LASTRXRATE), "%u", &(counters->last_data_downlink_rate));
        else if ((ptr = strstr(buf, STA_INFO_KEY_LASTTXRATE)) != NULL)
            sscanf(ptr + strlen(STA_INFO_KEY_LASTTXRATE), "%u", &(counters->last_data_uplink_rate));
        else if ((ptr = strstr(buf, STA_INFO_KEY_RSSI)) != NULL) {
            /* This is per antenna average data, take the first non-zero as result. */
            counters->signal_strength = 0;
            ptr += strlen(STA_INFO_KEY_RSSI);
            while (!counters->signal_strength && ptr != NULL)
                ptr = getNumber(ptr, &(counters->signal_strength));
        }
        else if ((ptr = strstr(buf, STA_INFO_KEY_NOISE)) != NULL) {
            /* This is per antenna noise floor, take the first non-zero as result. */
            counters->noise = 0;
            ptr += strlen(STA_INFO_KEY_NOISE);
            while (!counters->noise && ptr != NULL)
                ptr = getNumber(ptr, &(counters->noise));
        }
    }

    ret = 0;

exit:
#ifndef RUN_SIMULATION
    if (file_path) {
        unlink(file_path);
    }
#endif
    amxc_string_clean(&str_cmd);
    amxc_string_clean(&str_file_path);
    if (fp) {
        fclose(fp);
    }
    return ret;
}

/**
 * @brief Get the statistics for an associated device
 * @param ifname The interface name
 * @param mac The MAC address of the associated device
 * @param stat The statistics to update
 * @return 0 if successful, -1 if error
 */
int wifi_ap_get_associated_dev_stat(const char* ifname, const char* mac, associated_dev_stat_t* stat)
{
    int ret = -1;
    amxc_string_t str_cmd;
    amxc_string_t str_file_path;
    FILE *fp = NULL;
    char* file_path = NULL;

    amxc_string_init(&str_cmd, 128);
    amxc_string_init(&str_file_path, 128);

    when_null(ifname, exit);
    when_null(mac, exit);
    when_null(stat, exit);

    memset(stat, 0, sizeof(associated_dev_stat_t));

    amxc_string_setf(&str_cmd, "wlctl -i %s sta_info %s > %s/%s_%sstat", ifname, mac, TMP_PATH, ifname, mac);
    wifi_util_do_system_action("wifi_ap", (char*)amxc_string_get(&str_cmd, 0));

    amxc_string_setf(&str_file_path, "%s/%s_%sstat", TMP_PATH, ifname, mac);
    file_path = (char*)amxc_string_get(&str_file_path, 0);
    fp = fopen(file_path, "r");
    when_null(fp, exit);

    char buf[BUFLEN_1024];
    char *ptr;
    while (fgets(buf, sizeof(buf), fp)) {
        if (!stat->packets_sent && (ptr = strstr(buf, "tx total pkts: ")) != NULL)
            sscanf(ptr + 15, "%" PRIu64, &stat->packets_sent);
        else if (!stat->bytes_sent && (ptr = strstr(buf, "tx total bytes: ")) != NULL)
            sscanf(ptr + 16, "%" PRIu64, &stat->bytes_sent);
        else if (!stat->errors_sent && (ptr = strstr(buf, "tx failures: ")) != NULL)
            sscanf(ptr + 13, "%u", &stat->errors_sent);
        else if (!stat->packets_received && (ptr = strstr(buf, "rx data pkts: ")) != NULL)
            sscanf(ptr + 14, "%" PRIu64, &stat->packets_received);
        else if (!stat->bytes_received && (ptr = strstr(buf, "rx data bytes: ")) != NULL)
            sscanf(ptr + 15, "%" PRIu64, &stat->bytes_received);
        else if (!stat->retrans_count && (ptr = strstr(buf, "tx data pkts retried: ")) != NULL)
            sscanf(ptr + 22, "%u", &stat->retrans_count);
        else if (!stat->failed_retrans_count && (ptr = strstr(buf, "tx pkts retry exhausted: ")) != NULL)
            sscanf(ptr + 25, "%u", &stat->failed_retrans_count);
        else if (!stat->retry_count && (ptr = strstr(buf, "tx pkts retries: ")) != NULL)
            sscanf(ptr + 17, "%u", &stat->retry_count);
    }

    ret = 0;

exit:
#ifndef RUN_SIMULATION
    if (file_path) {
        unlink(file_path);
    }
#endif
    amxc_string_clean(&str_cmd);
    amxc_string_clean(&str_file_path);
    if (fp) {
        fclose(fp);
    }
    return ret;
}
