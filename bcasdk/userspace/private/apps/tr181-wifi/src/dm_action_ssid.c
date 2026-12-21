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
#include "wifi_ssid.h"

#include <amxutils/amx_utils.h>

static amxd_status_t handler_get_ssid_last_change(const amxd_object_t* ssid_object, const char* ssid_name, amxc_var_t* const action_retval);


static wifi_get_handler_t ssid_get_handlers[] = {
    { PARAM_SSID_LAST_CHANGE, handler_get_ssid_last_change },
};

static amxd_status_t handler_get_ssid_last_change(const amxd_object_t* ssid_object, UNUSED const char* ssid_name, amxc_var_t* const action_retval)
{
    amxd_status_t status = amxd_status_invalid_function_argument;
    uint32_t last_change = 0;

    when_null(ssid_object, exit);
    when_null(action_retval, exit);

    when_failed_trace(ssid_get_last_changed_timestamp(ssid_object, &last_change), exit, ERROR, "Failed to get last change timestamp for SSID");
    amxc_var_set(uint32_t, action_retval, last_change);
    status = amxd_status_ok;

exit:
    return status;
}

/**
 * @brief Handle the action "add-inst" for the SSID instance added. Create the private data for the SSID instance.
 * @param template_object The template object of "WiFi.SSID."
 * @param param The parameter
 * @param reason The reason for the action
 * @param args The arguments for the action
 * @param retval The return value
 * @param priv The private data
 * Note: This method will be called in three cases: add SSID instance in hardware adjustment, external user or
 *       or from configuration file. If added from configuration file, there is only one parameter "Alias" in the args.
 */
amxd_status_t _ssid_instance_add(amxd_object_t* template_object,
    amxd_param_t* param,
    amxd_action_t reason,
    const amxc_var_t* const args,
    amxc_var_t* const retval,
    void* priv)
{
    amxd_status_t status = amxd_status_unknown_error;
    const char* object_path = NULL;

    status = amxd_action_object_add_inst(template_object, param, reason, args, retval, priv);
    when_false_trace(status == amxd_status_ok, exit, ERROR, "Failed to add SSID instance. status:%d", status);

    object_path = GET_CHAR(retval, "path");
    when_null_trace(object_path, exit, ERROR, "Not specified SSID path");
    amxd_object_t* ssid_object = amxd_dm_findf(wifi_get_dm(), "%s", object_path);
    when_null_trace(ssid_object, exit, ERROR, "Failed to find SSID instance");

    when_failed_trace(ssid_create_private_data(ssid_object), exit, ERROR, "Failed to create SSID private data");
    ssid_add_qos_queues(ssid_object);
    ssid_add_interface_stack(ssid_object);

    /* Reconcile this new instance's bridge-port membership against its
     * (possibly just-restored/default) WlBrIndex. Covers every creation
     * path generically - mirrors the cleanup in _ssid_instance_destroy(). */
    {
        const char* ifname = amxutil_object_get_string(ssid_object, PARAM_SSID_NAME);
        if (ifname != NULL) {
            int32_t wl_br_index = 0;
            amxc_string_t str_fullpath;
            amxutil_object_get_int32(ssid_object, PARAM_SSID_WLBRINDEX, &wl_br_index);
            amxc_string_init(&str_fullpath, 64);
            amxc_string_setf(&str_fullpath, "%s%s", PREFIX_DEVICE, object_path);
            manager_bridge_reconcile_port(ifname, amxc_string_get(&str_fullpath, 0), wl_br_index);
            amxc_string_clean(&str_fullpath);
        }
    }

    SAH_TRACEZ_NOTICE(ME, "SSID instance %s added", object_path);

exit:
    return status;
}

/**
 * @brief Handle the action "destroy" for the SSID instance destroyed. Destroy the private data for the SSID instance.
 * @param instance_object The instance object of "WiFi.SSID."
 * @param param The parameter
 * @param reason The reason for the action
 * @param args The arguments for the action
 * @param retval The return value
 * @param priv The private data
 */
amxd_status_t _ssid_instance_destroy(amxd_object_t* object,
    amxd_param_t* param,
    amxd_action_t reason,
    const amxc_var_t* const args,
    amxc_var_t* const retval,
    void* priv)
{
    amxd_status_t status = amxd_status_invalid_function_argument;
    char* ssid_path = NULL;

    if (reason != action_object_destroy) {
        goto exit;
    }

    if (amxd_object_get_type(object) != amxd_object_instance) {
        goto exit;
    }

    ssid_path = amxd_object_get_path(object, AMXD_OBJECT_INDEXED | AMXD_OBJECT_TERMINATE);

    /* Best effort to remove the interface stack and QoS queues.
     * Must run before ssid_destroy_private_data(): QoS queue removal depends
     * on the SSID's private data (queue_state) to know what to remove. */
    ssid_remove_interface_stack(object);
    ssid_remove_qos_queues(object, NULL);

    /* Force bridge-port removal regardless of configured WlBrIndex - this
     * instance is going away, so it has no future WlBrIndex-changed or
     * link-up event left to trigger cleanup itself. Runs here (rather than
     * only in manager_delete_ssid_instances()) so it catches every deletion
     * path, e.g. an external SetInstance/DeleteObject on WiFi.SSID directly. */
    if (ssid_path != NULL) {
        const char* ifname = amxutil_object_get_string(object, PARAM_SSID_NAME);
        if (ifname != NULL) {
            amxc_string_t str_ssid_ref;
            amxc_string_init(&str_ssid_ref, 64);
            amxc_string_setf(&str_ssid_ref, "%s%s", PREFIX_DEVICE, ssid_path);
            manager_bridge_reconcile_port(ifname, amxc_string_get(&str_ssid_ref, 0), -1);
            amxc_string_clean(&str_ssid_ref);
        }
    }

    ssid_destroy_private_data(object);

    if (manager_delete_access_point_instance(object) != amxd_status_ok) {
        SAH_TRACEZ_ERROR(ME, "Failed to delete access point instance under SSID instance %s", ssid_path ? ssid_path : "");
    }

    status = amxd_action_object_destroy(object, param, reason, args, retval, priv);
    when_false_trace(status == amxd_status_ok, exit, ERROR, "Failed to delete SSID instance. status:%d", status);

exit:
    if (ssid_path) {
        free(ssid_path);
    }
    return status;
}

/**
 * @brief Handle the action "read" for the SSID instance. Get the parameter value for the SSID instance.
 * @param ssid_object The object of "WiFi.SSID.", which carries the private data (if any)
 * @param param The parameter. the parameter holds the name and the previous value
 * @param reason The reason for the action
 * @param args The arguments for the action
 * @param retval The return value
 * @param priv The private data
 */
amxd_status_t _ssid_get_parameter(amxd_object_t* ssid_object,
    amxd_param_t* param,
    amxd_action_t reason,
    UNUSED const amxc_var_t* const args,
    amxc_var_t* const retval,
    UNUSED void* priv)
{
    amxd_status_t status = amxd_status_invalid_function_argument;
    wifi_get_handler_fn handler = NULL;
    const char* param_name = NULL;
    const char* ssid_name = NULL;

    when_null(ssid_object, exit);
    when_null(param, exit);
    when_null(retval, exit);
    when_false(reason == action_param_read, exit);
    when_false(amxd_object_get_type(ssid_object) == amxd_object_instance, exit);

    param_name = amxd_param_get_name(param);
    when_null(param_name, exit);

    SAH_TRACEZ_INFO(ME, "Get parameter %s", param_name);

    for (uint32_t i = 0; i < ARRAY_SIZE(ssid_get_handlers); i++) {
        if (strcmp(param_name, ssid_get_handlers[i].parameter) == 0) {
            handler = ssid_get_handlers[i].handler;
            break;
        }
    }

    if (handler) {
        ssid_name = amxutil_object_get_string(ssid_object, PARAM_SSID_NAME);
        status = handler(ssid_object, ssid_name, retval);
    } else {
        SAH_TRACEZ_WARNING(ME, "No handler for parameter %s", param_name);
        status = amxd_status_function_not_implemented;
    }

exit:
    if ((status != amxd_status_ok) && param_name) {
        SAH_TRACEZ_ERROR(ME, "Failed to get parameter %s. status=%d", param_name, status);
    }
    return status;
}

amxd_status_t _ssid_get_stats(amxd_object_t* const object,
    amxd_param_t* const param,
    amxd_action_t reason,
    const amxc_var_t* const args,
    amxc_var_t* const action_retval,
    void* priv)
{
    amxd_object_t* ssid_object = NULL;
    amxd_status_t status = amxd_status_invalid_function_argument;
    ssid_stats_t stats = {0};

    when_null(object, exit);
    when_null(args, exit);
    when_null(action_retval, exit);
    when_false(reason == action_object_read, exit);

    ssid_object = amxd_object_get_parent(object);
    when_null(ssid_object, exit);

    /* Get the filtered parameters based on args (handles parameter filtering) 
     * for example, if args = ["BytesSent"], only BytesSent will be in action_retval.
     * if args = [], all parameters will be in action_retval.
    */
    status = amxd_action_object_read(object, param, reason, args, action_retval, priv);
    when_failed(status, exit);

    if (ssid_get_stats(ssid_object, &stats) != 0) {
        char* ssid_fullpath = amxd_object_get_path(ssid_object, AMXD_OBJECT_INDEXED);
        if (ssid_fullpath) {
            SAH_TRACEZ_ERROR(ME, "Failed to get stats for SSID %s", ssid_fullpath);
            free(ssid_fullpath);
        }
        status = amxd_status_unknown_error;
        goto exit;
    }

    /* Merge driver stats into action_retval */
    struct {
        const char* param_name;
        void* value_ptr;
        uint32_t type;
    } stats_map[] = {
        { "BytesSent", &stats.bytes_sent, AMXC_VAR_ID_UINT64 },
        { "BytesReceived", &stats.bytes_received, AMXC_VAR_ID_UINT64 },
        { "PacketsSent", &stats.packets_sent, AMXC_VAR_ID_UINT64 },
        { "PacketsReceived", &stats.packets_received, AMXC_VAR_ID_UINT64 },
        { "MulticastPacketsSent", &stats.multicast_packets_sent, AMXC_VAR_ID_UINT64 },
        { "MulticastPacketsReceived", &stats.multicast_packets_received, AMXC_VAR_ID_UINT64 },
        { "UnicastPacketsSent", &stats.unicast_packets_sent, AMXC_VAR_ID_UINT64 },
        { "UnicastPacketsReceived", &stats.unicast_packets_received, AMXC_VAR_ID_UINT64 },
        { "BroadcastPacketsSent", &stats.broadcast_packets_sent, AMXC_VAR_ID_UINT64 },
        { "BroadcastPacketsReceived", &stats.broadcast_packets_received, AMXC_VAR_ID_UINT64 },
        { "ErrorsSent", &stats.errors_sent, AMXC_VAR_ID_UINT32 },
        { "ErrorsReceived", &stats.errors_received, AMXC_VAR_ID_UINT32 },
        { "DiscardPacketsSent", &stats.discard_packets_sent, AMXC_VAR_ID_UINT32 },
        { "DiscardPacketsReceived", &stats.discard_packets_received, AMXC_VAR_ID_UINT32 },
        { "UnknownProtoPacketsReceived", &stats.unknown_proto_packets_received, AMXC_VAR_ID_UINT32 },
        { "RetransCount", &stats.retrans_count, AMXC_VAR_ID_UINT32 },
        { "FailedRetransCount", &stats.failed_retrans_count, AMXC_VAR_ID_UINT32 },
        { "RetryCount", &stats.retry_count, AMXC_VAR_ID_UINT32 },
        { "MultipleRetryCount", &stats.multiple_retry_count, AMXC_VAR_ID_UINT32 },
        { "ACKFailureCount", &stats.ack_failure_count, AMXC_VAR_ID_UINT32 },
        { "AggregatedPacketCount", &stats.aggregated_packet_count, AMXC_VAR_ID_UINT32 },
    };

    /**
     * Update only the statistics that were requested (already present in action_retval).
     * If user specifies parameters = ["BytesSent"], only BytesSent will be in action_retval.
     * If parameters = [], all parameters will be in action_retval.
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
                default:
                    SAH_TRACEZ_WARNING(ME, "%s: unsupported type %s", stats_map[i].param_name, amxc_var_get_type_name_from_id(stats_map[i].type));
                    break;
            }
        }
    }

exit:
    return status;
}
