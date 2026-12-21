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
#include <asm-generic/errno.h>
#include <string.h>

#include "wifi_ssid.h"
#include "wifi_main.h"
#include "keys.h"
#include "debug.h"
#include "wifi_qos.h"
#include "wifi_interfacestack.h"
#include "wifi_ap.h"
#include "manager.h"

#include <wlsysutil.h>
#include <os_defs.h>
#include "wifi_util.h"

#include <amxutils/amx_utils.h>

#define BSS_STATUS_CHECK_INTERVAL_MS 500
#define BSS_STATUS_CHECK_TIMEOUT_MS 20000

typedef enum _ssid_queue_state_t {
    SSID_QUEUE_STATE_NOQUEUE = 0,   /* 8 QoS queues not added */
    SSID_QUEUE_STATE_ACTIVATED,     /* 8 QoS queues added and activated/enabled */
    SSID_QUEUE_STATE_DEACTIVATED,   /* 8 QoS queues added but not enabled */
} ssid_queue_state_t;

typedef struct _ssid_priv_t {
    /* Same data type as in ODL */
    uint32_t last_changed_timestamp;

    /* Number of queues already added */
    uint32_t queues;

    /* Track if queues were added with Enable=true */
    bool queues_enabled;

    /**
     * The initial state is NOQUEUE. When all queues are added with Enable=true,
     * the state will be SSID_QUEUE_STATE_ACTIVATED. When added with Enable=false,
     * the state will be SSID_QUEUE_STATE_DEACTIVATED. After that, the state will
     * switch between ACTIVATED and DEACTIVATED based on SSID Status.
     */
    ssid_queue_state_t queue_state;

    bool linkup;
} ssid_priv_t;

typedef struct _ssid_counters_t {
    uint32_t RetransCount;
    uint32_t FailedRetransCount;
    uint32_t RetryCount;
    uint32_t MultipleRetryCount;
    uint32_t ACKFailureCount;
    uint32_t AggregatedPacketCount;
} ssid_counters_t;

typedef struct _ssid_link_info_t {
    char ifname[BUFLEN_16];
    bool linkup;
} ssid_link_info_t;

static int update_ssid_status_param(const amxd_object_t* ssid_object, const ssid_priv_t* priv);

static int ssid_get_counters(const char* ssid_name, ssid_counters_t* counters)
{
    int ret = -1;
    char cmdBuf[BUFLEN_128] = {0};
    char file_path[BUFLEN_64] = {0};
    FILE *fp = NULL;

    when_null(ssid_name, exit);
    when_null(counters, exit);
    when_false(ssid_name[0] == 'w', exit);

    /* Caller (ssid_get_stats) only invokes this for enabled SSIDs, so a missing
     * device here is genuinely unexpected. */
    when_false_trace((wifi_util_is_device_found(ssid_name) == 1), exit, ERROR, "Device %s not found", ssid_name);

    snprintf(cmdBuf, sizeof(cmdBuf), "wlctl -i %s counters > %s/var/%scounters", ssid_name, PREFIX_FS, ssid_name);
    wifi_util_do_system_action("wifi_ssid", cmdBuf);

    snprintf(file_path, sizeof(file_path), "%s/var/%scounters", PREFIX_FS, ssid_name);
    fp = fopen(file_path, "r");
    when_null_trace(fp, exit, ERROR, "Failed to open file %s", file_path);

    char buf[BUFLEN_1024];
    while (fgets(buf, sizeof(buf), fp)) {
        char *ptr;
        if ((ptr = strstr(buf, "txretrans")) != NULL)
            sscanf(ptr + 10, "%u", &(counters->RetransCount));
        if ((ptr = strstr(buf, "txfail")) != NULL)
            sscanf(ptr + 7, "%u", &(counters->FailedRetransCount));
        if ((ptr = strstr(buf, "d11_txretry")) != NULL)
            sscanf(ptr + 12, "%u", &(counters->RetryCount));
        if ((ptr = strstr(buf, "d11_txretrie")) != NULL)
            sscanf(ptr + 13, "%u", &(counters->MultipleRetryCount));
        if ((ptr = strstr(buf, "d11_txnoack")) != NULL)
            sscanf(ptr + 12, "%u", &(counters->ACKFailureCount));
        if ((ptr = strstr(buf, "txampdu")) != NULL)
            sscanf(ptr + 8, "%u", &(counters->AggregatedPacketCount));
    }

    ret = 0;

exit:
    if (fp) {
        fclose(fp);
    }
    if (file_path[0] != '\0') {
        #ifndef RUN_SIMULATION
        unlink(file_path);
        #endif
    }
    return ret;
}

static void add_queue_callback(const amxd_object_t* object, int rc)
{
    ssid_priv_t* priv = NULL;

    when_null(object, exit);
    priv = (ssid_priv_t*)object->priv;
    if (priv) {
        if (rc == 0) {
            priv->queues++;
            if (priv->queues == SSID_MAX_QUEUES) {
                char* ssid_fullpath = amxd_object_get_path(object, AMXD_OBJECT_INDEXED);
                /* Set state based on whether queues were added with Enable=true */
                if (priv->queues_enabled) {
                    priv->queue_state = SSID_QUEUE_STATE_ACTIVATED;
                } else {
                    priv->queue_state = SSID_QUEUE_STATE_DEACTIVATED;
                }
                if (ssid_fullpath) {
                    SAH_TRACEZ_INFO(ME, "All QoS queues added for %s (state: %s)",
                        ssid_fullpath,
                        priv->queues_enabled ? "ACTIVATED" : "DEACTIVATED");
                    free(ssid_fullpath);
                }
            }
        }
    }

exit:
    return;
}

static void remove_queue_callback(const amxd_object_t* object, int rc)
{
    ssid_priv_t* priv = NULL;

    when_null(object, exit);

    priv = (ssid_priv_t*)object->priv;
    if (priv) {
        if (rc == 0) {
            if (priv->queues > 0) {
                priv->queues--;
            }

            if (priv->queues == 0) {
                priv->queue_state = SSID_QUEUE_STATE_NOQUEUE;
                char* ssid_fullpath = amxd_object_get_path(object, AMXD_OBJECT_INDEXED);
                if (ssid_fullpath) {
                    SAH_TRACEZ_INFO(ME, "All QoS queues removed for %s", ssid_fullpath);
                    free(ssid_fullpath);
                }
            }
        } else {
            SAH_TRACEZ_WARNING(ME, "Failed to remove QoS queue. Remaining queues: %d", priv->queues);
        }
    }

exit:
    return;
}

static void activate_queues_callback(const amxd_object_t* object, int rc)
{
    ssid_priv_t* priv = NULL;

    when_null(object, exit);
    priv = (ssid_priv_t*)object->priv;
    if (priv) {
        if (rc == 0) {
            priv->queue_state = SSID_QUEUE_STATE_ACTIVATED;
            char* ssid_fullpath = amxd_object_get_path(object, AMXD_OBJECT_INDEXED);
            if (ssid_fullpath) {
                SAH_TRACEZ_INFO(ME, "All QoS queues activated for %s", ssid_fullpath);
                free(ssid_fullpath);
            }
        } else {
            SAH_TRACEZ_WARNING(ME, "Failed to activate all QoS queues");
        }
    }

exit:
    return;
}

static void deactivate_queues_callback(const amxd_object_t* object, int rc)
{
    ssid_priv_t* priv = NULL;

    when_null(object, exit);
    priv = (ssid_priv_t*)object->priv;
    if (priv) {
        SAH_TRACEZ_INFO(ME, "Deactivate QoS queues callback");
        if (rc == 0) {
            priv->queue_state = SSID_QUEUE_STATE_DEACTIVATED;
            char* ssid_fullpath = amxd_object_get_path(object, AMXD_OBJECT_INDEXED);
            if (ssid_fullpath) {
                SAH_TRACEZ_INFO(ME, "All QoS queues deactivated for %s", ssid_fullpath);
                free(ssid_fullpath);
            }
        } else {
            SAH_TRACEZ_WARNING(ME, "Failed to deactivate all QoS queues");
        }
    }

exit:
    return;
}

/**
 * Update the status of the SSID (keep in private data, not update to data model).
 * @param ssid_object: The SSID object.
 * @param status: The status to update.
 * @return: 0 if successful, -1 otherwise.
 */
static int handle_ssid_status_changed(const amxd_object_t* ssid_object, const amxc_var_t* status_changed)
{
    int ret = -1;
    const char* new_status = NULL;
    ssid_priv_t* priv = NULL;

    when_null(ssid_object, exit);
    when_null(status_changed, exit);

    priv = (ssid_priv_t*)ssid_object->priv;
    when_null(priv, exit);

    new_status = GET_CHAR(status_changed, KEY_TO);
    when_null(new_status, exit);

    priv->last_changed_timestamp = amxutil_get_system_uptime();
    SAH_TRACEZ_INFO(ME, "SSID status updated to %s. Queue state: %d", new_status, priv->queue_state);
    if (strcmp(new_status, VALUE_SSID_UP) == 0) {
        if (priv->queue_state != SSID_QUEUE_STATE_ACTIVATED) {
            wifi_qos_queue_activate(ssid_object, activate_queues_callback);
        }
        wifi_ap_update_status(ssid_object, true);
    } else {
        if (priv->queue_state != SSID_QUEUE_STATE_DEACTIVATED) {
            wifi_qos_queue_deactivate(ssid_object, deactivate_queues_callback);
        }
        wifi_ap_update_status(ssid_object, false);
    }

    ret = 0;

exit:
    return ret;
}

static void handle_ssid_enable_changed(const amxd_object_t* ssid_object, const amxc_var_t* enable)
{
    bool ssid_enabled = false;
    amxc_string_t str_fullpath;
    char* fullpath = NULL;
    amxd_object_t* ap_object = NULL;
    const char* ifname = NULL;

    amxc_string_init(&str_fullpath, 64);

    when_null(ssid_object, exit);
    when_null(enable, exit);

    ssid_enabled = GET_BOOL(enable, KEY_TO);
    if (ssid_enabled) {
        update_ssid_status_param(ssid_object, ssid_object->priv);
    }

    fullpath = amxd_object_get_path(ssid_object, AMXD_OBJECT_INDEXED | AMXD_OBJECT_TERMINATE);
    when_null(fullpath, exit);
    amxc_string_setf(&str_fullpath, "%s%s", PREFIX_DEVICE, fullpath);

    /* Bridge-port membership (which bridge) is driven by WlBrIndex, while
     * Port.Enable tracks SSID.Enable. */
    ifname = amxutil_object_get_string(ssid_object, PARAM_SSID_NAME);
    if (ifname != NULL) {
        int32_t wl_br_index = 0;
        amxutil_object_get_int32(ssid_object, PARAM_SSID_WLBRINDEX, &wl_br_index);
        manager_bridge_reconcile_port(ifname, amxc_string_get(&str_fullpath, 0), wl_br_index);
    }

    ap_object = amxd_dm_findf(wifi_get_dm(), "%s[SSIDReference == '%s'].", FULLPATH_ACCESS_POINT, amxc_string_get(&str_fullpath, 0));
    when_null(ap_object, exit);

    /* Just update the data model, no need to trigger any event */
    amxc_var_t* var = (amxc_var_t*)amxd_object_get_param_value(ap_object, PARAM_ACCESS_POINT_ENABLE);
    when_null(var, exit);
    amxc_var_set(bool, var, ssid_enabled);

exit:
    amxc_string_clean(&str_fullpath);
    if (fullpath) {
        free(fullpath);
    }
    return;
}

/**
 * Reconcile this SSID's bridge-port membership when its configured WlBrIndex
 * (config intent: which bridge this interface should be attached to) changes.
 */
static void handle_ssid_wlbrindex_changed(const amxd_object_t* ssid_object, const amxc_var_t* wlbrindex)
{
    amxc_string_t str_fullpath;
    char* fullpath = NULL;
    int32_t wl_br_index = 0;
    const char* ifname = NULL;

    amxc_string_init(&str_fullpath, 64);

    when_null(ssid_object, exit);
    when_null(wlbrindex, exit);

    wl_br_index = GET_INT32(wlbrindex, KEY_TO);
    ifname = amxutil_object_get_string(ssid_object, PARAM_SSID_NAME);
    when_null(ifname, exit);

    fullpath = amxd_object_get_path(ssid_object, AMXD_OBJECT_INDEXED | AMXD_OBJECT_TERMINATE);
    when_null(fullpath, exit);
    amxc_string_setf(&str_fullpath, "%s%s", PREFIX_DEVICE, fullpath);

    manager_bridge_reconcile_port(ifname, amxc_string_get(&str_fullpath, 0), wl_br_index);

exit:
    amxc_string_clean(&str_fullpath);
    if (fullpath) {
        free(fullpath);
    }
    return;
}

/**
 * The current operational state of the interface (see [Section 4.2.2/TR-181i2]). Enumeration of:
 * - Up
 * - Down
 * - Unknown
 * - Dormant
 * - NotPresent
 * - LowerLayerDown
 * - Error (OPTIONAL)
 *
 * When Enable is false then Status SHOULD normally be Down (or NotPresent or Error if there is a 
 * fault condition on the interface).
 * When Enable is changed to true then Status SHOULD change to Up if and only if the interface is 
 * able to transmit and receive network traffic; it SHOULD change to Dormant if and only if the 
 * interface is operable but is waiting for external actions before it can transmit and receive 
 * network traffic (and subsequently change to Up if still operable when the expected actions have0
 * completed); it SHOULD change to LowerLayerDown if and only if the interface is prevented from 
 * entering the Up state because one or more of the interfaces beneath it is down; it SHOULD remain 
 * in the Error state if there is an error or other fault condition detected on the interface; it 
 * SHOULD remain in the NotPresent state if the interface has missing (typically hardware) components; 
 * it SHOULD change to Unknown if the state of the interface can not be determined for some reason.
 *
 * Here we only support the following statuses: Up, Down, Dormant, LowerLayerDown, Error
 */
static const char* get_status_string(bool radio_enabled, bool ssid_enabled, bool linkup)
{
    const char* ssid_status = VALUE_SSID_ERROR;

    if (radio_enabled) {
        if (ssid_enabled) {
            if (linkup) {
                ssid_status = VALUE_SSID_UP;
            } else {
                ssid_status = VALUE_SSID_DORMANT;
            }
        } else {
            ssid_status = VALUE_SSID_DOWN;
        }
    } else {
        ssid_status = VALUE_SSID_LOWER_LAYER_DOWN;
    }

    return ssid_status;
}

/**
 * Update the SSID status parameter based on current link state.
 * @param ssid_object: The SSID object.
 * @param priv: The SSID private data.
 * @return: 0 if successful, -1 otherwise.
 */
static int update_ssid_status_param(const amxd_object_t* ssid_object, const ssid_priv_t* priv)
{
    int ret = -1;
    const char* ssid_name = NULL;
    const char* lowerlayers = NULL;
    amxd_object_t* radio_object = NULL;
    amxc_string_t str_lowerlayers;
    bool radio_enabled = false;
    bool ssid_enabled = false;
    amxd_dm_t* dm = NULL;
    const char* ssid_status = VALUE_SSID_ERROR;
    const char* prev_status = NULL;

    amxc_string_init(&str_lowerlayers, 64);

    when_null(ssid_object, exit);
    when_null(priv, exit);
    dm = wifi_get_dm();
    when_null(dm, exit);

    ssid_name = amxutil_object_get_string(ssid_object, PARAM_SSID_NAME);
    when_true(string_is_empty(ssid_name), exit);

    lowerlayers = amxutil_object_get_string(ssid_object, PARAM_SSID_LOWER_LAYERS);
    when_true_trace(string_is_empty(lowerlayers), exit, ERROR, "Failed to get LowerLayers for %s", ssid_name);

    amxc_string_setf(&str_lowerlayers, "%s.", lowerlayers + strlen(PREFIX_DEVICE));
    radio_object = amxd_dm_findf(dm, "%s", amxc_string_get(&str_lowerlayers, 0));
    when_null_trace(radio_object, exit, ERROR, "Failed to find radio object for %s", ssid_name);

    when_failed(amxutil_object_get_bool(radio_object, PARAM_RADIO_ENABLE, &radio_enabled), exit);
    when_failed(amxutil_object_get_bool(ssid_object, PARAM_SSID_ENABLE, &ssid_enabled), exit);

    prev_status = amxutil_object_get_string(ssid_object, PARAM_SSID_STATUS);
    ssid_status = get_status_string(radio_enabled, ssid_enabled, priv->linkup);

    if (strcmp(prev_status, ssid_status) != 0) {
        if (amxutil_object_set_string(ssid_object, PARAM_SSID_STATUS, ssid_status, dm) != 0) {
            /* We are in the action handler context, just update its status directly */
            amxc_var_t* var = (amxc_var_t*)amxd_object_get_param_value(ssid_object, PARAM_SSID_STATUS);
            if (var) {
                int rc = amxc_var_set(cstring_t, var, ssid_status);
                /* unlikely to fail */
                when_failed(rc, exit);
            }
        }
        SAH_TRACEZ_NOTICE(ME, "The status of SSID %s has been updated to [%s]", ssid_name, ssid_status);
    }

    ret = 0;

exit:
    amxc_string_clean(&str_lowerlayers);
    return ret;
}

/**
 * Update the status of the SSID based on linkup state change.
 * - If linkup does not change, no action.
 * - If linkup changes from true to false: set bss_up to false, update status immediately.
 * - If linkup changes from false to true: start the BSS status check timer.
 *   The timer will periodically check if BSS is up and update status when it is.
 */
static void update_status_based_on_linkup(const char* ssid_name, bool linkup)
{
    amxd_object_t* ssid_object = NULL;
    ssid_priv_t* priv = NULL;

    when_true(string_is_empty(ssid_name), exit);

    ssid_object = amxd_dm_findf(wifi_get_dm(), "%s[Name == '%s'].", FULLPATH_SSID, ssid_name);
    when_null_trace(ssid_object, exit, ERROR, "Failed to find SSID object for %s", ssid_name);

    priv = (ssid_priv_t*)ssid_object->priv;
    when_null_trace(priv, exit, ERROR, "Failed to get SSID private data for %s", ssid_name);

    if (priv->linkup == linkup) {
        goto exit;
    }

    priv->linkup = linkup;

    update_ssid_status_param(ssid_object, priv);

exit:
    return;
}

int ssid_create_private_data(amxd_object_t* ssid_object)
{
    int ret = -1;

    when_null(ssid_object, exit);

    ssid_priv_t* ssid_priv = (ssid_priv_t*)calloc(1, sizeof(ssid_priv_t));
    if (ssid_priv) {
        ssid_object->priv = (void*)ssid_priv;
        ssid_priv->last_changed_timestamp = amxutil_get_system_uptime();

        /* Initialize linkup state and update status */
        const char* ssid_name = amxutil_object_get_string(ssid_object, PARAM_SSID_NAME);
        bool linkup = wifi_util_is_interface_link_up(ssid_name);
        if (linkup) {
            ssid_priv->linkup = linkup;
            update_ssid_status_param(ssid_object, ssid_priv);
        }

        ret = 0;
    }

exit:
    return ret;
}

int ssid_destroy_private_data(amxd_object_t* ssid_object)
{
    int ret = -1;

    when_null(ssid_object, exit);

    ssid_priv_t* ssid_priv = (ssid_priv_t*)ssid_object->priv;
    if (ssid_priv) {
        free(ssid_priv);
        ssid_object->priv = NULL;
        ret = 0;
    }

exit:
    return ret;
}

int ssid_get_last_changed_timestamp(const amxd_object_t* ssid_object, uint32_t* timestamp)
{
    int ret = -1;
    ssid_priv_t* priv = NULL;
    uint32_t current_timestamp = 0;

    when_null(ssid_object, exit);
    when_null(timestamp, exit);
    priv = (ssid_priv_t*)ssid_object->priv;
    when_null(priv, exit);

    current_timestamp = amxutil_get_system_uptime();
    when_false(current_timestamp >= priv->last_changed_timestamp, exit);
    *timestamp = current_timestamp - priv->last_changed_timestamp;
    ret = 0;

exit:
    return ret;
}

int ssid_get_stats(const amxd_object_t* ssid_object, ssid_stats_t* stats)
{
    int ret = -1;
    const char* ssid_name = NULL;

    when_null(ssid_object, exit);
    when_null(stats, exit);

    ssid_name = amxutil_object_get_string(ssid_object, PARAM_SSID_NAME);
    when_true(string_is_empty(ssid_name), exit);

    memset(stats, 0, sizeof(ssid_stats_t));

    /* Get interface statistics */
    UINT64 bytes_received = 0, packets_received = 0;
    UINT64 multicast_bytes_received = 0, multicast_packets_received = 0;
    UINT64 unicast_packets_received = 0, broadcast_packets_received = 0;
    UINT64 errors_received = 0, discard_packets_received = 0;
    UINT64 bytes_sent = 0, packets_sent = 0;
    UINT64 multicast_bytes_sent = 0, multicast_packets_sent = 0;
    UINT64 unicast_packets_sent = 0, broadcast_packets_sent = 0;
    UINT64 errors_sent = 0, discard_packets_sent = 0;

    wifi_util_get_intf_stats_uint64(ssid_name, &bytes_received, &packets_received,
                            &multicast_bytes_received, &multicast_packets_received,
                            &unicast_packets_received, &broadcast_packets_received,
                            &errors_received, &discard_packets_received,
                            &bytes_sent, &packets_sent,
                            &multicast_bytes_sent, &multicast_packets_sent,
                            &unicast_packets_sent, &broadcast_packets_sent,
                            &errors_sent, &discard_packets_sent);

    stats->bytes_received = bytes_received;
    stats->packets_received = packets_received;
    stats->multicast_packets_received = multicast_packets_received;
    stats->unicast_packets_received = unicast_packets_received;
    stats->broadcast_packets_received = broadcast_packets_received;
    stats->errors_received = (uint32_t)errors_received;
    stats->discard_packets_received = (uint32_t)discard_packets_received;

    stats->bytes_sent = bytes_sent;
    stats->packets_sent = packets_sent;
    stats->multicast_packets_sent = multicast_packets_sent;
    stats->unicast_packets_sent = unicast_packets_sent;
    stats->broadcast_packets_sent = broadcast_packets_sent;
    stats->errors_sent = (uint32_t)errors_sent;
    stats->discard_packets_sent = (uint32_t)discard_packets_sent;

    stats->unknown_proto_packets_received = 0;

    /* Get wifi only statistical counters. Skip for disabled SSIDs (e.g. guest/MBSS
     * SSIDs with no backing netdevice) - there is nothing to fetch and no device
     * absence to report. */
    bool ssid_enabled = false;
    ssid_counters_t counters = {0};
    if ((amxutil_object_get_bool(ssid_object, PARAM_SSID_ENABLE, &ssid_enabled) == 0) && ssid_enabled) {
        if (ssid_get_counters(ssid_name, &counters) == 0) {
            stats->retrans_count = counters.RetransCount;
            stats->failed_retrans_count = counters.FailedRetransCount;
            stats->retry_count = counters.RetryCount;
            stats->multiple_retry_count = counters.MultipleRetryCount;
            stats->ack_failure_count = counters.ACKFailureCount;
            stats->aggregated_packet_count = counters.AggregatedPacketCount;
        } else {
            SAH_TRACEZ_WARNING(ME, "Failed to get wifi only statistical counters for radio %s", ssid_name);
        }
    }

    ret = 0;

exit:
    return ret;
}

int ssid_set_queues_enabled(const amxd_object_t* ssid_object, bool enabled)
{
    int ret = -1;
    ssid_priv_t* priv = NULL;

    when_null(ssid_object, exit);
    priv = (ssid_priv_t*)ssid_object->priv;
    when_null(priv, exit);

    priv->queues_enabled = enabled;
    ret = 0;

exit:
    return ret;
}

int ssid_add_qos_queues(const amxd_object_t* ssid_object)
{
    int ret = -1;
    uint32_t qid;
    uint32_t precedence;
    char* ssid_fullpath = NULL;
    amxc_string_t str_ssid_fullpath;
    const char* queue_name = NULL;
    bool ssid_enabled = false;

    amxc_string_init(&str_ssid_fullpath, 64);

    when_null(ssid_object, exit);

    ssid_fullpath = amxd_object_get_path(ssid_object, AMXD_OBJECT_INDEXED);
    when_null(ssid_fullpath, exit);

    {
        bool queues_enabled = false;
        uint32_t existing_queues = 0;

        if (wifi_qos_queues_exist(ssid_object, &existing_queues, &queues_enabled)) {
            ssid_priv_t* priv = (ssid_priv_t*)ssid_object->priv;

            SAH_TRACEZ_INFO(ME, "QoS queues already exist for %s, skipping creation", ssid_fullpath);
            if (priv) {
                priv->queues = existing_queues;
                priv->queues_enabled = queues_enabled;
                priv->queue_state = queues_enabled ? SSID_QUEUE_STATE_ACTIVATED : SSID_QUEUE_STATE_DEACTIVATED;
            }
            ret = 0;
            goto exit;
        }
    }

    when_failed(amxutil_object_get_bool(ssid_object, PARAM_SSID_ENABLE, &ssid_enabled), exit);

    /* Store the enabled state for use in add_queue_callback */
    {
        ssid_priv_t* priv = (ssid_priv_t*)ssid_object->priv;
        if (priv) {
            priv->queues_enabled = ssid_enabled;
        }
    }

    amxc_string_setf(&str_ssid_fullpath, "%s%s", PREFIX_DEVICE, ssid_fullpath);

    for (precedence = 1; precedence <= SSID_MAX_QUEUES; precedence++) {
        qid = 1 + SSID_MAX_QUEUES - precedence;

        if (precedence == 6 || precedence == 7) {
            queue_name = "WMM Background";
        } else if (precedence == 3 || precedence == 4) {
            queue_name = "WMM Video Priority";
        } else if (precedence == 1 || precedence == 2) {
            queue_name = "WMM Voice Priority";
        } else {
            queue_name = "WMM Best Effort";
        }

        ret = wifi_qos_queue_add(ssid_enabled, precedence,
            qid,
            amxc_string_get(&str_ssid_fullpath, 0),
            queue_name,
            ssid_object,
            add_queue_callback);

        if (ret != 0) {
            SAH_TRACEZ_ERROR(ME, "Failed to add QoS queue %d for %s. Remove all queues added so far.", precedence, ssid_fullpath);
            if (precedence > 1) {
                /* Already added some queues, remove them all */
                ssid_remove_qos_queues(ssid_object, NULL);
            }
            goto exit;
        }
    }

exit:
    amxc_string_clean(&str_ssid_fullpath);
    if (ssid_fullpath) {
        free(ssid_fullpath);
    }

    return ret;
}

int ssid_remove_qos_queues(const amxd_object_t* ssid_object, uint32_t* removed)
{
    ssid_priv_t* priv = NULL;
    char* ssid_fullpath = NULL;
    int ret = -1;

    when_null(ssid_object, exit);
    priv = (ssid_priv_t*)ssid_object->priv;
    when_null(priv, exit);

    ssid_fullpath = amxd_object_get_path(ssid_object, AMXD_OBJECT_INDEXED);
    when_null(ssid_fullpath, exit);

    if (removed) {
        *removed = 0;
    }

    if (priv->queue_state == SSID_QUEUE_STATE_NOQUEUE && priv->queues == 0) {
        ret = 0;
        SAH_TRACEZ_INFO(ME, "No QoS queues to remove for %s", ssid_fullpath);
        goto exit;
    }

    ret = wifi_qos_queue_remove(ssid_object, remove_queue_callback);
    when_failed_trace(ret, exit, ERROR, "Failed to remove QoS queues for %s", ssid_fullpath);
    if (priv->queues == 0 && priv->queue_state == SSID_QUEUE_STATE_NOQUEUE) {
        SAH_TRACEZ_INFO(ME, "All QoS queues removed for %s", ssid_fullpath);
        if (removed) {
            *removed = SSID_MAX_QUEUES;
        }
    } else {
        SAH_TRACEZ_ERROR(ME, "Failed to remove QoS queues for %s. Remaining queues: %d, state: %d", 
            ssid_fullpath,
            priv->queues,
            priv->queue_state);
        if (removed) {
            *removed = SSID_MAX_QUEUES - priv->queues;
        }
    }

    /* Best effort to remove the queues */
    ret = 0;

exit:
    if (ssid_fullpath) {
        free(ssid_fullpath);
    }
    return ret;
}

int ssid_add_interface_stack(const amxd_object_t* ssid_object)
{
    int ret = -1;
    char* ssid_fullpath = NULL;
    /* "Device.Radio.1" */
    const char* lowerlayer = NULL;
    const char* higherlayer_alias = NULL;
    const char* lowerlayer_alias = NULL;
    amxd_object_t* radio_object = NULL;
    amxc_string_t str_higherlayer;

    amxc_string_init(&str_higherlayer, 64);

    when_null(ssid_object, exit);
    ssid_fullpath = amxd_object_get_path(ssid_object, AMXD_OBJECT_INDEXED);
    when_null(ssid_fullpath, exit);

    amxc_string_setf(&str_higherlayer, "%s%s", PREFIX_DEVICE, ssid_fullpath);
    higherlayer_alias = amxutil_object_get_string(ssid_object, "Alias");

    lowerlayer = amxutil_object_get_string(ssid_object, PARAM_SSID_LOWER_LAYERS);
    when_null(lowerlayer, exit);
    /* Validate lowerlayer starts with PREFIX_DEVICE before stripping the prefix */
    if (strncmp(lowerlayer, PREFIX_DEVICE, strlen(PREFIX_DEVICE)) == 0) {
        radio_object = amxd_dm_findf(wifi_get_dm(), "%s", lowerlayer + strlen(PREFIX_DEVICE));
        if (radio_object) {
            lowerlayer_alias = amxutil_object_get_string(radio_object, "Alias");
        }
    }

    ret = wifi_interfacestack_add(amxc_string_get(&str_higherlayer, 0), higherlayer_alias,
        lowerlayer,
        lowerlayer_alias);
    when_failed(ret, exit);

    SAH_TRACEZ_NOTICE(ME, "Added interface stack for %s", ssid_fullpath);

exit:
    if (ssid_fullpath) {
        free(ssid_fullpath);
    }
    amxc_string_clean(&str_higherlayer);
    return ret;
}

int ssid_remove_interface_stack(const amxd_object_t* ssid_object)
{
    int ret = -1;
    char* ssid_fullpath = NULL;
    const char* lowerlayer = NULL;
    amxc_string_t str_higherlayer;

    amxc_string_init(&str_higherlayer, 64);

    when_null(ssid_object, exit);
    ssid_fullpath = amxd_object_get_path(ssid_object, AMXD_OBJECT_INDEXED);
    when_null(ssid_fullpath, exit);

    amxc_string_setf(&str_higherlayer, "%s%s", PREFIX_DEVICE, ssid_fullpath);
    lowerlayer = amxutil_object_get_string(ssid_object, PARAM_SSID_LOWER_LAYERS);

    ret = wifi_interfacestack_remove(amxc_string_get(&str_higherlayer, 0), lowerlayer);
    when_failed(ret, exit);

    SAH_TRACEZ_NOTICE(ME, "Removed interface stack for %s", ssid_fullpath);

exit:
    if (ssid_fullpath) {
        free(ssid_fullpath);
    }
    amxc_string_clean(&str_higherlayer);
    return ret;
}

/**
 * @brief Handle the SSID object changed event.
 * @param data The data of the event. it looks like this:
 * {
 *   eobject = "WiFi.SSID.[cpe-SSID-1].",
 *   object = "WiFi.SSID.cpe-SSID-1.",
 *   parameters = {
 *     Status = {
 *       from = "Down",
 *       to = "Up"
 *     }
 *   },
 *   path = "WiFi.SSID.1."
 * }
 */
void ssid_handle_object_changed(const amxc_var_t* const data)
{
    amxd_object_t* ssid_object = NULL;
    amxc_var_t* parameters = NULL;
    amxd_dm_t* dm = wifi_get_dm();

    when_null(data, exit);
    when_null(dm, exit);

    const char* fullpath = GET_CHAR(data, "path");
    when_null(fullpath, exit);

    SAH_TRACEZ_NOTICE(ME, "Handle SSID changed: %s", fullpath);
    amxutil_dump_var(data, ME);

    ssid_object = amxd_dm_findf(dm, "%s", fullpath);
    when_null(ssid_object, exit);

    parameters = amxc_var_get_key(data, KEY_PARAMETERS, AMXC_VAR_FLAG_DEFAULT);
    when_null(parameters, exit);

    const amxc_var_t* status = amxc_var_get_key(parameters, PARAM_SSID_STATUS, AMXC_VAR_FLAG_DEFAULT);
    if (status) {
        handle_ssid_status_changed(ssid_object, status);
    }

    const amxc_var_t* var_enable = amxc_var_get_key(parameters, PARAM_SSID_ENABLE, AMXC_VAR_FLAG_DEFAULT);
    if (var_enable) {
        handle_ssid_enable_changed(ssid_object, var_enable);
    }

    const amxc_var_t* var_wlbrindex = amxc_var_get_key(parameters, PARAM_SSID_WLBRINDEX, AMXC_VAR_FLAG_DEFAULT);
    if (var_wlbrindex) {
        handle_ssid_wlbrindex_changed(ssid_object, var_wlbrindex);
    }

exit:
    return;
}

/**
 * Handle netlink events for the SSID 
 * @param ifname: The name of the interface.
 * @param linkup: The linkup status of the interface.
 */
void ssid_handle_netlink_event(const char* ifname, bool linkup)
{
    static ssid_link_info_t last_link_info = {0};

    when_true(string_is_empty(ifname), exit);

    if ((last_link_info.ifname[0] == '\0') 
        || (strcmp(last_link_info.ifname, ifname) != 0)
        || (last_link_info.linkup != linkup)) {
        snprintf(last_link_info.ifname, sizeof(last_link_info.ifname), "%s", ifname);
        last_link_info.linkup = linkup;
        update_status_based_on_linkup(ifname, linkup);
    } else {
        //SAH_TRACEZ_INFO(ME, "Netlink event received for %s: no relevant state change, skip", ifname);
        goto exit;
    }

exit:
    return;
}

int ssid_dump_private_data(const amxd_object_t* ssid_object, amxc_var_t* data)
{
    int rv = -1;
    ssid_priv_t* priv = NULL;
    char* fullpath = NULL;
    amxc_var_t* ssid_data = NULL;

    when_null(ssid_object, exit);
    when_null(data, exit);
    when_false(amxc_var_type_of(data) == AMXC_VAR_ID_HTABLE, exit);

    priv = (ssid_priv_t*)ssid_object->priv;
    when_null(priv, exit);

    fullpath = amxd_object_get_path(ssid_object, AMXD_OBJECT_INDEXED);
    when_null(fullpath, exit);

    ssid_data = amxc_var_add_key(amxc_htable_t, data, fullpath, NULL);
    when_null(ssid_data, exit);

    amxc_var_add_key(uint32_t, ssid_data, "LastChange", priv->last_changed_timestamp);
    amxc_var_add_key(uint32_t, ssid_data, "Queues", priv->queues);
    amxc_var_add_key(bool, ssid_data, "QueuesEnabled", priv->queues_enabled);
    amxc_var_add_key(uint32_t, ssid_data, "QueueState", (uint32_t)priv->queue_state);
    amxc_var_add_key(bool, ssid_data, "LinkUp", priv->linkup);

    rv = 0;

exit:
    if (fullpath) {
        free(fullpath);
    }
    return rv;
}

int ssid_adjust_existing_instances(void)
{
    int ret = 0;
    amxd_dm_t* dm = wifi_get_dm();
    amxd_object_t* ssid_template = NULL;
    amxd_object_t* ssid_instance = NULL;

    when_null(dm, exit);

    ssid_template = amxd_dm_findf(dm, "%s", FULLPATH_SSID);
    when_null_trace(ssid_template, exit, ERROR, "Failed to find ssid template");

    amxd_object_iterate(instance, ssid_it, ssid_template) {
        ssid_instance = amxc_container_of(ssid_it, amxd_object_t, it);
        if (ssid_instance && ssid_instance->priv == NULL) {
            if (ssid_create_private_data(ssid_instance) != 0) {
                SAH_TRACEZ_ERROR(ME, "Failed to create private data for ssid instance %d",
                    amxd_object_get_index(ssid_instance));
                ret = -1;
            } else {
                SAH_TRACEZ_INFO(ME, "Created private data for ssid instance %d",
                    amxd_object_get_index(ssid_instance));
                /* This instance never went through _ssid_instance_add() (e.g.
                 * restored directly from persistent storage rather than via the
                 * add-inst action), so this is the only chance to create its QoS
                 * queues. Instances that DID go through _ssid_instance_add()
                 * already have priv != NULL here and skip this branch. */
                ssid_add_qos_queues(ssid_instance);
            }
        }

        ssid_add_interface_stack(ssid_instance);

        /* Bridge-port reconciliation for all SSIDs (driven by WlBrIndex) is
         * done once by manager_bridge_poll_all(), called from manager_init()
         * right after this function returns - no need to duplicate it here. */
    }

exit:
    return ret;
}
