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

/**
 * @file qos_queuestats.c
 * @brief QoS QueueStats collection via tmctl
 *
 * Reads queue statistics from tmctl on demand, resolving the referenced
 * QoS.Queue instance for each read.
 */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxp/amxp.h>
#include <amxd/amxd_types.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>
#include <amxd/amxd_action.h>

#include <debug/sahtrace.h>

#include "qos_queuestats.h"
#include "qos_tmctl.h"
#include "qos_utils.h"

#define ME "qos-stats"

static amxd_dm_t *s_dm = NULL;

/**
 * @brief Initialize the QueueStats module on plugin startup.
 *
 * @param dm Pointer to the amxd_dm_t data model.
 */
void qos_queuestats_init(amxd_dm_t *dm)
{
    amxd_object_t *stats_root;

    s_dm = dm;
    SAH_TRACEZ_INFO(ME, "QueueStats module initialized");

    /* Initialize status for all loaded QueueStats instances on startup */
    stats_root = amxd_dm_findf(s_dm, "QoS.QueueStats.");
    if (stats_root != NULL) {
        amxd_object_for_each(instance, it, stats_root) {
            amxd_object_t *obj = amxc_container_of(it, amxd_object_t, it);
            bool enable = amxd_object_get_value(bool, obj, "Enable", NULL);
            if (enable) {
                amxd_object_set_value(cstring_t, obj, "Status", "Enabled");
            } else {
                amxd_object_set_value(cstring_t, obj, "Status", "Disabled");
            }
        }
    }
}

/**
 * @brief Clean up the QueueStats module on plugin shutdown.
 */
void qos_queuestats_cleanup(void)
{
    s_dm = NULL;
    SAH_TRACEZ_INFO(ME, "QueueStats module cleanup");
}

/**
 * @brief Ambiorix ODL del-inst action callback for QoS.QueueStats.
 *
 * @param object Pointer to the instance object being deleted.
 * @param param  Action parameter (unused).
 * @param reason Action reason (unused).
 * @param args   Action arguments (unused).
 * @param retval Action return value (unused).
 * @param priv   Private data pointer (unused).
 *
 * @return amxd_status_t amxd_status_ok on success.
 */
amxd_status_t _queuestats_action_del_inst(amxd_object_t *object,
                                          UNUSED amxd_param_t *param,
                                          UNUSED amxd_action_t reason,
                                          UNUSED const amxc_var_t *const args,
                                          UNUSED amxc_var_t *const retval,
                                          UNUSED void *priv)
{
    const char *path = amxd_object_get_path(object, AMXD_OBJECT_INDEXED);
    SAH_TRACEZ_INFO(ME, "_queuestats_action_del_inst: path=%s", path ? path : "NULL");
    return amxd_status_ok;
}

/**
 * @brief Ambiorix ODL destroy action callback for QoS.QueueStats.
 *
 * @param object Pointer to the instance object being destroyed.
 * @param param  Action parameter (unused).
 * @param reason Action reason (unused).
 * @param args   Action arguments (unused).
 * @param retval Action return value (unused).
 * @param priv   Private data pointer (unused).
 *
 * @return amxd_status_t amxd_status_ok on success.
 */
amxd_status_t _queuestats_action_destroy(amxd_object_t *object,
                                         UNUSED amxd_param_t *param,
                                         UNUSED amxd_action_t reason,
                                         UNUSED const amxc_var_t *const args,
                                         UNUSED amxc_var_t *const retval,
                                         UNUSED void *priv)
{
    const char *path = amxd_object_get_path(object, AMXD_OBJECT_INDEXED);
    SAH_TRACEZ_INFO(ME, "_queuestats_action_destroy: path=%s", path ? path : "NULL");
    return amxd_status_ok;
}

/**
 * @brief Helper to update/add a 64-bit unsigned integer value in an amxc_var_t map.
 *
 * @param map Pointer to the amxc_var_t map.
 * @param key Key string.
 * @param val 64-bit value.
 */
static void qos_stats_update_var(amxc_var_t *map, const char *key, uint64_t val)
{
    amxc_var_t *var = amxc_var_get_key(map, key, AMXC_VAR_FLAG_DEFAULT);
    if (var) {
        amxc_var_set(uint64_t, var, val);
    } else {
        amxc_var_add_key(uint64_t, map, key, val);
    }
}

/**
 * @brief Helper to update/add a 32-bit unsigned integer value in an amxc_var_t map.
 *
 * @param map Pointer to the amxc_var_t map.
 * @param key Key string.
 * @param val 32-bit value.
 */
static void qos_stats_update_var32(amxc_var_t *map, const char *key, uint32_t val)
{
    amxc_var_t *var = amxc_var_get_key(map, key, AMXC_VAR_FLAG_DEFAULT);
    if (var) {
        amxc_var_set(uint32_t, var, val);
    } else {
        amxc_var_add_key(uint32_t, map, key, val);
    }
}

/**
 * @brief Ambiorix ODL action read callback for QoS.QueueStats.{i}.
 *
 * Dynamically queries the Broadcom tmctl queue statistics on demand whenever a parameter
 * in the QueueStats object or its instance is read. It resolves the referenced Queue's parameters,
 * gets the hardware queue ID, queries tmctl_getQueueStats, and returns the stats.
 *
 * @param object Pointer to the QoS.QueueStats instance object.
 * @param param  Pointer to the parameter context.
 * @param reason Action reason (e.g. amxd_action_object_read).
 * @param args   Action read arguments.
 * @param retval Return variant holding read parameter values.
 * @param priv   Private data pointer.
 *
 * @return amxd_status_t amxd_status_ok on success, or error status.
 */
amxd_status_t _queuestats_action_read(amxd_object_t *object,
                                      amxd_param_t *param,
                                      amxd_action_t reason,
                                      const amxc_var_t *const args,
                                      amxc_var_t *const retval,
                                      void *priv)
{
    char intf_name[32];
    qos_queue_stats_t stats;
    const char *queue_path = NULL;
    const char *intf_path = NULL;
    uint32_t q_id = 0;
    uint32_t q_prec = 1;
    int32_t q_dsl_lat = 0;
    int32_t q_ptm_prio = 1;
    const char *q_algo = "SP";
    int ret = -1;
    amxd_status_t status = amxd_status_ok;

    /* Get the filtered parameters based on args (handles parameter filtering) */
    status = amxd_action_object_read(object, param, reason, args, retval, priv);
    if (status != amxd_status_ok) {
        return status;
    }

    queue_path = amxd_object_get_value(cstring_t, object, "Queue", NULL);
    if (queue_path == NULL || queue_path[0] == '\0') {
        SAH_TRACEZ_WARNING(ME, "Queue path is empty, cannot query stats");
        goto exit;
    }

    /* Normalize referenced QoS.Queue path */
    const char *p = queue_path;
    if (strncmp(p, "Device.", 7) == 0) {
        p += 7;
    }

    char clean_path[256];
    size_t len = strlen(p);
    /* Reserve room for the trailing dot and NUL terminator */
    if (len >= sizeof(clean_path) - 1) {
        goto exit;
    }
    if (len > 0 && p[len - 1] != '.') {
        snprintf(clean_path, sizeof(clean_path), "%s.", p);
    } else {
        strlcpy(clean_path, p, sizeof(clean_path));
    }

    /* Find the referenced QoS.Queue. object */
    amxd_object_t *queue_obj = amxd_dm_findf(s_dm, "%s", clean_path);
    if (queue_obj == NULL) {
        SAH_TRACEZ_WARNING(ME, "Referenced Queue object %s not found", clean_path);
        goto exit;
    }

    /* Retrieve parameters from the found QoS.Queue object */
    intf_path = amxd_object_get_value(cstring_t, queue_obj, "Interface", NULL);
    q_id = amxd_object_get_value(uint32_t, queue_obj, "X_BROADCOM_COM_QueueId", NULL);
    q_prec = amxd_object_get_value(uint32_t, queue_obj, "Precedence", NULL);
    q_dsl_lat = amxd_object_get_value(int32_t, queue_obj, "X_BROADCOM_COM_DslLatency", NULL);
    q_ptm_prio = amxd_object_get_value(int32_t, queue_obj, "X_BROADCOM_COM_PtmPriority", NULL);
    q_algo = amxd_object_get_value(cstring_t, queue_obj, "SchedulerAlgorithm", NULL);

    if (intf_path == NULL || intf_path[0] == '\0' || q_id == 0) {
        SAH_TRACEZ_WARNING(ME, "Referenced Queue has invalid Interface or QueueId");
        goto exit;
    }

    if (qos_util_fullpath_to_ifname(intf_path, intf_name, sizeof(intf_name)) != QOS_SUCCESS) {
        SAH_TRACEZ_WARNING(ME, "Failed to resolve interface name for %s", intf_path);
        goto exit;
    }

    uint32_t physical_qid = qos_tm_get_qid_mark(intf_name, q_id, q_prec, q_algo, q_dsl_lat, q_ptm_prio);

    ret = qos_tm_get_queue_stats(intf_name, physical_qid, &stats);
    if (ret == QOS_SUCCESS) {
        bool enable = amxd_object_get_value(bool, object, "Enable", NULL);
        const char *status_str = enable ? "Enabled" : "Disabled";

        amxd_object_set_value(cstring_t, object, "Status", status_str);
        amxc_var_t *status_var = amxc_var_get_key(retval, "Status", AMXC_VAR_FLAG_DEFAULT);
        if (status_var) {
            amxc_var_set(cstring_t, status_var, status_str);
        } else {
            amxc_var_add_key(cstring_t, retval, "Status", status_str);
        }

        /* Modify both the object parameters and the action read retval */
        amxd_object_set_value(uint64_t, object, "OutputPackets", stats.output_packets);
        amxd_object_set_value(uint64_t, object, "OutputBytes", stats.output_bytes);
        amxd_object_set_value(uint64_t, object, "DroppedPackets", stats.dropped_packets);
        amxd_object_set_value(uint64_t, object, "DroppedBytes", stats.dropped_bytes);
        amxd_object_set_value(uint32_t, object, "QueueOccupancyPackets", stats.queue_occupancy_packets);
        amxd_object_set_value(uint32_t, object, "QueueOccupancyPercentage", stats.queue_occupancy_percentage);

        qos_stats_update_var(retval, "OutputPackets", stats.output_packets);
        qos_stats_update_var(retval, "OutputBytes", stats.output_bytes);
        qos_stats_update_var(retval, "DroppedPackets", stats.dropped_packets);
        qos_stats_update_var(retval, "DroppedBytes", stats.dropped_bytes);
        qos_stats_update_var32(retval, "QueueOccupancyPackets", stats.queue_occupancy_packets);
        qos_stats_update_var32(retval, "QueueOccupancyPercentage", stats.queue_occupancy_percentage);
    }

exit:
    return status;
}

/**
 * @brief Ambiorix event callback triggered when a new QueueStats instance is added.
 *
 * @param sig_name Event signal name (unused).
 * @param data     Event payload.
 * @param priv     Private data pointer (unused).
 */
void _queuestats_evt_instance_added(UNUSED const char *const sig_name,
                                    const amxc_var_t *const data,
                                    UNUSED void *const priv)
{
    const char *path = GETP_CHAR(data, "path");
    uint32_t index = GET_UINT32(data, "index");
    amxd_object_t *object;
    bool enable;

    SAH_TRACEZ_INFO(ME, "_queuestats_evt_instance_added: path=%s, index=%u",
                    path ? path : "NULL", index);

    if (s_dm == NULL || path == NULL) {
        return;
    }

    object = amxd_dm_findf(s_dm, "%s", path);
    if (object == NULL) {
        return;
    }

    if (amxd_object_get_type(object) == amxd_object_template) {
        object = amxd_object_get_instance(object, NULL, index);
    }

    if (object == NULL) {
        return;
    }

    enable = amxd_object_get_value(bool, object, "Enable", NULL);
    if (enable) {
        amxd_object_set_value(cstring_t, object, "Status", "Enabled");
    }
}

/**
 * @brief Ambiorix event callback triggered when a QueueStats instance is modified.
 *
 * @param sig_name Event signal name (unused).
 * @param data     Event payload.
 * @param priv     Private data pointer (unused).
 */
void _queuestats_evt_instance_changed(UNUSED const char *const sig_name,
                                      const amxc_var_t *const data,
                                      UNUSED void *const priv)
{
    const char *path = GETP_CHAR(data, "path");
    amxd_object_t *object;
    bool enable;

    SAH_TRACEZ_INFO(ME, "_queuestats_evt_instance_changed: path=%s",
                    path ? path : "NULL");

    if (s_dm == NULL || path == NULL) {
        return;
    }

    object = amxd_dm_findf(s_dm, "%s", path);
    if (object == NULL) {
        return;
    }

    enable = amxd_object_get_value(bool, object, "Enable", NULL);
    if (enable) {
        amxd_object_set_value(cstring_t, object, "Status", "Enabled");
    } else {
        amxd_object_set_value(cstring_t, object, "Status", "Disabled");
    }
}
