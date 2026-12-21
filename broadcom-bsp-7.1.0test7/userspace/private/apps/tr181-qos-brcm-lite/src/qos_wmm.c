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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxp/amxp.h>
#include <amxd/amxd_types.h>
#include <amxb/amxb.h>

#include "qos_common.h"
#include "qos_wmm.h"

#define ME "qos-wmm"

/* WiFi interface prefix */
#define WLAN_IFC_STR "wl"

/* Static variables */
static amxb_bus_ctx_t* s_bus_ctx = NULL;
static bool s_subscribed = false;

/**
 * @brief Set WMM marking rules for a WiFi interface
 *
 * Behavior depends on build configuration:
 * - ebtables mode (!SUPPORT_NF_TABLES): Installs default WMM policy rules
 * - nftables mode (SUPPORT_NF_TABLES): No-op, WMM handled by Classification
 *
 * This mirrors rutQos_doDefaultWlPolicy() behavior from cms_core/rut_qos.c
 *
 * @param ifname Interface name (e.g., "wl0", "wl0.1")
 * @param enable TRUE to add rules, FALSE to remove
 * @return 0 on success, non-zero on failure
 */
int qos_wmm_set_policy(const char* ifname, bool enable)
{
    if (ifname == NULL || ifname[0] == '\0') {
        SAH_TRACEZ_ERROR(ME, "Error: Invalid interface name");
        return -1;
    }

    /* Verify this is a WiFi interface */
    if (strncmp(ifname, WLAN_IFC_STR, strlen(WLAN_IFC_STR)) != 0) {
        return 0;
    }

#ifndef SUPPORT_NF_TABLES
    /* ebtables mode: Install/remove default WMM policy */
    char cmd[512];
    
    SAH_TRACEZ_INFO(ME, "%s WMM marking for %s (ebtables mode)",
                    enable ? "Enabling" : "Disabling", ifname);

    /* Always delete existing rules first to avoid duplicates */
    snprintf(cmd, sizeof(cmd), 
             "ebtables --concurrent -t nat -D POSTROUTING -o %s -p IPV4 "
             "-j wmm-mark --wmm-mark-target CONTINUE 2>/dev/null", ifname);
    exec_qos_cmd(cmd);

    snprintf(cmd, sizeof(cmd), 
             "ebtables --concurrent -t nat -D POSTROUTING -o %s -p IPV6 "
             "-j wmm-mark --wmm-mark-target CONTINUE 2>/dev/null", ifname);
    exec_qos_cmd(cmd);

    snprintf(cmd, sizeof(cmd), 
             "ebtables --concurrent -t nat -D POSTROUTING -o %s -p 802_1Q "
             "-j wmm-mark --wmm-marktag vlan --wmm-mark-target CONTINUE 2>/dev/null", ifname);
    exec_qos_cmd(cmd);

    if (enable) {
        /* Add WMM marking rules */
        snprintf(cmd, sizeof(cmd), 
                 "ebtables --concurrent -t nat -A POSTROUTING -o %s -p IPV4 "
                 "-j wmm-mark --wmm-mark-target CONTINUE", ifname);
        exec_qos_cmd(cmd);

        snprintf(cmd, sizeof(cmd), 
                 "ebtables --concurrent -t nat -A POSTROUTING -o %s -p IPV6 "
                 "-j wmm-mark --wmm-mark-target CONTINUE", ifname);
        exec_qos_cmd(cmd);

        snprintf(cmd, sizeof(cmd), 
                 "ebtables --concurrent -t nat -A POSTROUTING -o %s -p 802_1Q "
                 "-j wmm-mark --wmm-marktag vlan --wmm-mark-target CONTINUE", ifname);
        exec_qos_cmd(cmd);
    }
#else
    /* nftables mode: WMM marking handled by Classification rules only */
    SAH_TRACEZ_INFO(ME, "nftables mode: WMM handled by Classification rules (interface: %s)", 
                    ifname);
    (void)enable; /* Suppress unused parameter warning */
#endif /* SUPPORT_NF_TABLES */

    return 0;
}

/**
 * @brief Get interface name from SSID path
 *
 * @param ssid_path SSID path (e.g., "WiFi.SSID.1.")
 * @param ifname Buffer to store interface name
 * @param size Buffer size
 * @return 0 on success, non-zero on failure
 */
static int get_ifname_from_ssid(const char* ssid_path, char* ifname, size_t size)
{
    amxc_var_t ret;
    amxc_var_t* results = NULL;
    amxc_var_t* ssid_obj = NULL;
    amxc_var_t* name_var = NULL;
    const char* name = NULL;
    int rv = -1;

    if (s_bus_ctx == NULL || ssid_path == NULL || ifname == NULL) {
        return -1;
    }

    amxc_var_init(&ret);

    if (amxb_get(s_bus_ctx, ssid_path, 0, &ret, 5) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to get %s", ssid_path);
        goto exit;
    }

    results = GETI_ARG(&ret, 0);
    if (results == NULL) {
        SAH_TRACEZ_ERROR(ME, "No results for %s", ssid_path);
        goto exit;
    }

    ssid_obj = GETP_ARG(results, ssid_path);
    if (ssid_obj == NULL) {
        char path_no_dot[256];
        size_t len = strlen(ssid_path);
        if (len > 0 && ssid_path[len - 1] == '.') {
            strncpy(path_no_dot, ssid_path, len - 1);
            path_no_dot[len - 1] = '\0';
            ssid_obj = GETP_ARG(results, path_no_dot);
        }
    }

    if (ssid_obj == NULL) {
        SAH_TRACEZ_ERROR(ME, "Cannot find SSID object in results");
        goto exit;
    }

    name_var = GETP_ARG(ssid_obj, "Name");
    if (name_var == NULL) {
        SAH_TRACEZ_ERROR(ME, "Name parameter not found for %s", ssid_path);
        goto exit;
    }

    name = amxc_var_constcast(cstring_t, name_var);
    if (name != NULL && name[0] != '\0') {
        strncpy(ifname, name, size - 1);
        ifname[size - 1] = '\0';
        rv = 0;
    }

exit:
    amxc_var_clean(&ret);
    return rv;
}

/**
 * @brief Event handler for WiFi SSID status changes
 *
 * Called via ODL event subscription when WiFi.SSID.{i}. object changes.
 * Checks if Status parameter changed and applies/removes WMM rules.
 *
 * @param dm Data model pointer
 * @param so Signal origin (unused)
 * @param sig_name Signal name (unused)
 * @param data Event data containing path and parameters
 * @param priv Private data (unused)
 */
void _wifi_ssid_status_handler(UNUSED const char* const sig_name,
                               const amxc_var_t* const data,
                               UNUSED void* const priv)
{
    const char* path = NULL;
    amxc_var_t* parameters = NULL;
    amxc_var_t* status_param = NULL;
    const char* status_to = NULL;
    char ifname[64] = {0};
    bool enable;

    if (data == NULL) {
        return;
    }

    path = GETP_CHAR(data, "path");
    if (path == NULL) {
        return;
    }

    parameters = GETP_ARG(data, "parameters");
    if (parameters == NULL) {
        return;
    }

    /* Check if Status parameter is in the changed parameters */
    status_param = GETP_ARG(parameters, "Status");
    if (status_param == NULL) {
        /* Status not changed, ignore this event */
        return;
    }

    /* Get the new Status value (could be in "to" field or direct value) */
    status_to = GETP_CHAR(status_param, "to");
    if (status_to == NULL) {
        status_to = amxc_var_constcast(cstring_t, status_param);
    }

    if (status_to == NULL) {
        return;
    }

    SAH_TRACEZ_INFO(ME, "WiFi SSID status event: %s Status -> %s", path, status_to);

    /* Ensure bus context is available */
    if (s_bus_ctx == NULL) {
        s_bus_ctx = amxb_be_who_has("WiFi.SSID.");
        if (s_bus_ctx == NULL) {
            SAH_TRACEZ_ERROR(ME, "Cannot find bus context for WiFi.SSID.");
            return;
        }
    }

    /* Get interface name from SSID path */
    if (get_ifname_from_ssid(path, ifname, sizeof(ifname)) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to get interface name for %s", path);
        return;
    }

    /* Apply or remove WMM policy based on status */
    enable = (strcmp(status_to, "Up") == 0);
    qos_wmm_set_policy(ifname, enable);
}

/**
 * @brief Apply WMM marking for all active WiFi SSIDs
 *
 * @return 0 on success, non-zero on failure
 */
static int qos_wmm_apply_existing(void)
{
    amxc_var_t ret;
    amxc_var_t* results = NULL;
    int rv = 0;

    if (s_bus_ctx == NULL) {
        return -1;
    }

    amxc_var_init(&ret);

    SAH_TRACEZ_INFO(ME, "Scanning for existing WiFi SSIDs...");

    /* Query all SSID instances */
    rv = amxb_get(s_bus_ctx, "WiFi.SSID.", 0, &ret, 5);
    
    if (rv != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to get WiFi.SSID., error code: %d", rv);
        rv = -1;
        goto exit;
    }

    /* Iterate through results */
    results = GETI_ARG(&ret, 0);
    
    if (results == NULL) {
        goto exit;
    }

    /* For each SSID, check status and apply WMM if Up */
    amxc_var_for_each(ssid_entry, results) {
        const char* ssid_path = amxc_var_key(ssid_entry);
        amxc_var_t* status_var = GETP_ARG(ssid_entry, "Status");
        amxc_var_t* name_var = GETP_ARG(ssid_entry, "Name");

        if (ssid_path == NULL || status_var == NULL || name_var == NULL) {
            continue;
        }

        const char* status = amxc_var_constcast(cstring_t, status_var);
        const char* name = amxc_var_constcast(cstring_t, name_var);

        /* Apply WMM only for SSID with Status "Up" */
        if (status != NULL && name != NULL && strcmp(status, "Up") == 0) {
            SAH_TRACEZ_INFO(ME, "Applying WMM for %s (%s)", ssid_path, name);
            qos_wmm_set_policy(name, true);
        }
    }

exit:
    amxc_var_clean(&ret);
    return rv;
}

/**
 * @brief Callback when WiFi.SSID object becomes available
 *
 * This is called via amxp signal "wait:done" when WiFi.SSID. appears on the bus.
 * We then subscribe to status change events and apply WMM for existing SSIDs.
 *
 * @param sig_name Signal name
 * @param data Signal data (unused)
 * @param priv Private data (unused)
 */
static void wifi_ssid_available_handler(const char* const sig_name,
                                        const amxc_var_t* const data,
                                        void* priv)
{
    (void)sig_name;
    (void)data;
    (void)priv;

    if (s_subscribed) {
        /* Already subscribed, ignore duplicate notifications */
        return;
    }

    SAH_TRACEZ_INFO(ME, "WiFi.SSID. object is now available");

    /* Get bus context for WiFi */
    s_bus_ctx = amxb_be_who_has("WiFi.SSID.");
    if (s_bus_ctx == NULL) {
        SAH_TRACEZ_ERROR(ME, "Cannot find bus context for WiFi.SSID.");
        return;
    }

    /*
     * Note: Dynamic SSID status change events are now handled via ODL
     * event subscription in %populate section (_wifi_ssid_status_handler).
     * No need for explicit amxb_subscribe() here.
     */

    s_subscribed = true;

    /* Apply WMM marking for SSIDs that are already UP */
    qos_wmm_apply_existing();
}

/**
 * @brief Initialize WMM marking handler
 *
 * Uses amxb_wait_for_object to wait for WiFi.SSID. to become available,
 * then subscribes to status change events. This allows QoS module to start
 * before WiFi module is ready.
 *
 * @return 0 on success, non-zero on failure
 */
int qos_wmm_init(void)
{
    int rv = 0;

    s_bus_ctx = NULL;
    s_subscribed = false;

    SAH_TRACEZ_INFO(ME, "WMM module initialized");

    /*
     * Register signal for "wait:done" - this will be emitted when
     * all waited objects become available.
     */
    amxp_sigmngr_add_signal(NULL, "wait:done");
    amxp_slot_connect(NULL, "wait:done", NULL, wifi_ssid_available_handler, NULL);

    /*
     * Wait for WiFi.SSID. object to become available.
     * This is non-blocking - wifi_ssid_available_handler will be called
     * via the "wait:done" signal when the object appears on the bus.
     * If WiFi.SSID. already exists, the signal is emitted immediately.
     */
    rv = amxb_wait_for_object("WiFi.SSID.");

    if (rv != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to wait for WiFi.SSID.: %d", rv);
        /* Not fatal - QoS module can still work without WMM */
        return 0;
    }

    SAH_TRACEZ_INFO(ME, "Waiting for WiFi.SSID. to become available...");

    return 0;
}

/**
 * @brief Cleanup WMM marking handler
 */
void qos_wmm_cleanup(void)
{
    SAH_TRACEZ_INFO(ME, "WMM module cleanup");

    /* Disconnect from wait:done signal */
    amxp_slot_disconnect(NULL, "wait:done", wifi_ssid_available_handler);

    /* Note: Unsubscription is handled automatically when bus context is closed
     * We just need to clear our reference
     */
    s_bus_ctx = NULL;
    s_subscribed = false;
}
