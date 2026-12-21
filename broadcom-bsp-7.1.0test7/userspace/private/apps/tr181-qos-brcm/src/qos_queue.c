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
 * @file qos_queue.c
 * @brief QoS Queue management with tmctl integration
 *
 * Manages Queue instances through Ambiorix ODL callbacks and applies the
 * resulting configuration to hardware via the tmctl wrapper.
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
#include <amxd/amxd_transaction.h>

#include <debug/sahtrace.h>

#include "qos_queue.h"
#include "qos_tmctl.h"
#include "qos_utils.h"
#include "qos_classification.h"
#include "qos_netfilter.h"

#define ME "qos-queue"

static amxd_dm_t *s_dm = NULL;


/**
 * @brief Extends and parses TR-181 Queue parameters into the internal struct.
 *
 * This helper function queries the parameters of a QoS.Queue.{i}. instance,
 * resolves its Interface fullpath to a Linux interface name, and populates
 * the internal qos_queue_info_t structure.
 *
 * @param object Pointer to the amxd_object_t representing the Queue.
 * @param info   Pointer to the qos_queue_info_t structure to populate.
 */
static void qos_queue_get_params(amxd_object_t *object, qos_queue_info_t *info)
{
    const char *intf_path;
    const char *algo;
    const char *qname;

    memset(info, 0, sizeof(*info));

    info->enable = amxd_object_get_value(bool, object, "Enable", NULL);
    info->precedence = amxd_object_get_value(uint32_t, object, "Precedence", NULL);
    info->weight = amxd_object_get_value(uint32_t, object, "Weight", NULL);
    info->shaping_rate = (int32_t)amxd_object_get_value(int32_t, object, "ShapingRate", NULL);
    info->shaping_burst = amxd_object_get_value(uint32_t, object, "ShapingBurstSize", NULL);
    info->queue_id = amxd_object_get_value(uint32_t, object,
                                            "X_BROADCOM_COM_QueueId", NULL);
    info->min_bit_rate = (int32_t)amxd_object_get_value(int32_t, object,
                                                         "AssuredRate", NULL);
    info->dsl_latency = (int32_t)amxd_object_get_value(int32_t, object,
                                                        "X_BROADCOM_COM_DslLatency", NULL);
    info->ptm_priority = (int32_t)amxd_object_get_value(int32_t, object,
                                                         "X_BROADCOM_COM_PtmPriority", NULL);

    algo = amxd_object_get_value(cstring_t, object, "SchedulerAlgorithm", NULL);
    if (algo != NULL) {
        strlcpy(info->sched_algo, algo, sizeof(info->sched_algo));
    } else {
        strlcpy(info->sched_algo, "SP", sizeof(info->sched_algo));
    }

    qname = amxd_object_get_value(cstring_t, object, "Alias", NULL);
    if (qname != NULL) {
        strlcpy(info->queue_name, qname, sizeof(info->queue_name));
    }

    intf_path = amxd_object_get_value(cstring_t, object, "Interface", NULL);
    if (intf_path != NULL && intf_path[0] != '\0') {
        qos_util_fullpath_to_ifname(intf_path, info->intf_name, sizeof(info->intf_name));
    }
}


/**
 * @brief Configures a single Queue instance into the Broadcom tmctl layer.
 *
 * This function retrieves the Queue configuration, verifies if the physical link
 * (DSL or PON) is active, registers/configures the queue with Broadcom tmctl,
 * and updates the instance status to Enabled, Disabled, Pending, or Error.
 *
 * @param object Pointer to the amxd_object_t representing the Queue.
 *
 * @return qos_ret_t QOS_SUCCESS on success, or a negative error code on failure.
 */
static qos_ret_t qos_queue_do_config(amxd_object_t *object)
{
    qos_queue_info_t info;
    qos_ret_t ret;

    qos_queue_get_params(object, &info);

    if (!info.enable) {
        /* If transitioning from Enabled to Disabled, _queue_evt_instance_changed
         * already handled the UNCONFIG. If newly created, no UNCONFIG needed. */
        amxd_object_set_value(cstring_t, object, "Status", "Disabled");
        return QOS_SUCCESS;
    }

    if (qos_util_is_xtm_interface(info.intf_name) ||
        qos_util_is_pon_interface(info.intf_name)) {
        if (!qos_util_is_interface_up(info.intf_name)) {
            amxd_object_set_value(cstring_t, object, "Status", "Pending");
            SAH_TRACEZ_INFO(ME, "Queue %u pending - waiting for %s link up",
                            info.queue_id, info.intf_name);
            return QOS_SUCCESS;
        }
    }

    ret = qos_tm_queue_config(QOS_CMD_CONFIG, &info);
    if (ret == QOS_SUCCESS) {
        amxd_object_set_value(cstring_t, object, "Status", "Enabled");

        qos_class_reconfig_all(NULL);
    } else {
        amxd_object_set_value(cstring_t, object, "Status", "Error");
        SAH_TRACEZ_ERROR(ME, "Queue %u config failed: %s",
                         info.queue_id, qos_strerror(ret));
    }

    return ret;
}

/**
 * @brief Initialize the Queue module on plugin startup.
 *
 * Stores the data model pointer, registers the module, and configures all
 * loaded standard Queue instances in the data model (skipping the special
 * range indices above 900001 reserved for WiFi/WMM).
 *
 * @param dm Pointer to the amxd_dm_t data model instance.
 */
void qos_queue_init(amxd_dm_t *dm)
{
    amxd_object_t *queue_root;

    s_dm = dm;
    SAH_TRACEZ_INFO(ME, "Queue module initialized");

    /* Configure all existing queue instances on startup */
    queue_root = amxd_dm_findf(s_dm, "QoS.Queue.");
    if (queue_root != NULL) {
        SAH_TRACEZ_INFO(ME, "Configuring existing queue instances on startup");
        amxd_object_for_each(instance, it, queue_root) {
            amxd_object_t *obj = amxc_container_of(it, amxd_object_t, it);
            uint32_t index = amxd_object_get_index(obj);

            /* Skip queue init for index starting from 900001 */
            if (index >= 900001) {
                //SAH_TRACEZ_INFO(ME, "Skipping queue %u configuration (special range)", index);
                continue;
            }

            SAH_TRACEZ_INFO(ME, "Configuring loaded queue instance %u", index);
            qos_queue_do_config(obj);
        }
    }
}

/**
 * @brief Clean up the Queue module on plugin shutdown.
 */
void qos_queue_cleanup(void)
{
    s_dm = NULL;
    SAH_TRACEZ_INFO(ME, "Queue module cleanup");
}

/**
 * @brief Ensures default queues are created for a resolved interface.
 *
 * This function is called dynamically on link change. If no queues are currently
 * bound to the interface, it creates default SP (Strict Priority) queues matching
 * the number of priority levels (typically 8 for Ethernet).
 *
 * @param intf_name Resolved Linux interface name (e.g., eth0, ptm0).
 */
void qos_queue_ensure_defaults(const char *intf_name)
{
    amxd_object_t *queue_root;
    char fullpath[256];
    const char *q_intf;
    char q_ifname[32];
    bool has_queues = false;
    uint32_t max_queues = ETH_QOS_LEVELS;
    uint32_t prec;

    if (s_dm == NULL || intf_name == NULL || intf_name[0] == '\0') {
        return;
    }

    queue_root = amxd_dm_findf(s_dm, "QoS.Queue.");
    if (queue_root == NULL) {
        return;
    }

    /* Check if any queue already bound to this interface */
    amxd_object_for_each(instance, it, queue_root) {
        amxd_object_t *obj = amxc_container_of(it, amxd_object_t, it);
        q_intf = amxd_object_get_value(cstring_t, obj, "Interface", NULL);
        if (q_intf != NULL && q_intf[0] != '\0') {
            qos_util_fullpath_to_ifname(q_intf, q_ifname, sizeof(q_ifname));
            if (strcmp(q_ifname, intf_name) == 0) {
                has_queues = true;
                break;
            }
        }
    }

    if (has_queues) {
        SAH_TRACEZ_INFO(ME, "Queues already exist for %s, skip default creation",
                        intf_name);
        return;
    }

    /* Build full path for the interface */
    if (qos_util_ifname_to_fullpath(intf_name, fullpath,
                                     sizeof(fullpath)) != QOS_SUCCESS) {
        SAH_TRACEZ_WARNING(ME, "Cannot resolve fullpath for %s", intf_name);
        return;
    }

    SAH_TRACEZ_INFO(ME, "Creating %u default queues for %s (path=%s)",
                    max_queues, intf_name, fullpath);

    {
        amxd_object_t *new_obj;
        uint32_t new_idx;
        char qname[16];

        for (prec = 1; prec <= max_queues; prec++) {
            new_obj = NULL;

            if (amxd_object_add_instance(&new_obj, queue_root, NULL,
                                          0, NULL) != amxd_status_ok) {
                SAH_TRACEZ_ERROR(ME,
                    "Failed to add Queue instance for %s prec=%u",
                    intf_name, prec);
                break;
            }

            new_idx = amxd_object_get_index(new_obj);
            snprintf(qname, sizeof(qname), "q%u", prec);

            amxd_object_set_value(bool, new_obj, "Enable", true);
            amxd_object_set_value(cstring_t, new_obj, "Interface", fullpath);
            amxd_object_set_value(uint32_t, new_obj, "Precedence", prec);
            amxd_object_set_value(uint32_t, new_obj, "Weight", 0);
            amxd_object_set_value(cstring_t, new_obj, "SchedulerAlgorithm",
                                  "SP");
            amxd_object_set_value(int32_t, new_obj, "ShapingRate", -1);

            char alias[64];
            snprintf(alias, sizeof(alias), "%s-q%u", intf_name, prec);
            amxd_object_set_value(cstring_t, new_obj, "Alias", alias);

            SAH_TRACEZ_INFO(ME, "Created Queue %u for %s prec=%u",
                            new_idx, intf_name, prec);
        }
    }
}

/**
 * @brief Configures all queues that are marked in "Pending" status for a given interface.
 *
 * Called when an interface link comes up, resolving and attempting to configure
 * any queues that were waiting for link-up.
 *
 * @param intf_name Resolved Linux interface name.
 */
void qos_queue_config_pending_on_intf(const char *intf_name)
{
    amxd_object_t *queue_root;
    const char *status;
    const char *intf_path;
    char obj_intf[32];

    if (s_dm == NULL || intf_name == NULL) {
        return;
    }

    queue_root = amxd_dm_findf(s_dm, "QoS.Queue.");
    if (queue_root == NULL) {
        return;
    }

    SAH_TRACEZ_INFO(ME, "Configuring pending queues for %s", intf_name);

    amxd_object_for_each(instance, it, queue_root) {
        amxd_object_t *obj = amxc_container_of(it, amxd_object_t, it);
        status = amxd_object_get_value(cstring_t, obj, "Status", NULL);
        if (status == NULL || strcmp(status, "Pending") != 0) {
            continue;
        }

        intf_path = amxd_object_get_value(cstring_t, obj, "Interface", NULL);
        if (intf_path != NULL) {
            qos_util_fullpath_to_ifname(intf_path, obj_intf, sizeof(obj_intf));
            if (strcmp(obj_intf, intf_name) == 0) {
                qos_queue_do_config(obj);
            }
        }
    }
}

/**
 * @brief Marks all currently "Enabled" queues on an interface as "Pending".
 *
 * Typically called when an interface link goes down, ensuring queues are
 * marked to wait for a subsequent link-up event.
 *
 * @param intf_name Resolved Linux interface name.
 */
void qos_queue_mark_pending_on_intf(const char *intf_name)
{
    amxd_object_t *queue_root;
    char obj_intf[32];

    if (s_dm == NULL || intf_name == NULL) {
        return;
    }

    queue_root = amxd_dm_findf(s_dm, "QoS.Queue.");
    if (queue_root == NULL) {
        return;
    }

    SAH_TRACEZ_INFO(ME, "Marking queues as pending for %s", intf_name);

    amxd_object_for_each(instance, it, queue_root) {
        amxd_object_t *obj = amxc_container_of(it, amxd_object_t, it);
        const char *intf_path = amxd_object_get_value(cstring_t, obj, "Interface", NULL);
        if (intf_path != NULL) {
            qos_util_fullpath_to_ifname(intf_path, obj_intf, sizeof(obj_intf));
            if (strcmp(obj_intf, intf_name) == 0) {
                const char *status = amxd_object_get_value(cstring_t, obj, "Status", NULL);
                if (status != NULL && strcmp(status, "Enabled") == 0) {
                    amxd_object_set_value(cstring_t, obj, "Status", "Pending");
                }
            }
        }
    }
}

/**
 * @brief Ambiorix ODL del-inst action callback for QoS.Queue.
 *
 * Always allows the deletion to proceed. Classification rules referencing this
 * Queue are cleaned up afterwards by the cascade delete in
 * _queue_evt_instance_removed().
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
amxd_status_t _queue_action_del_inst(amxd_object_t *object,
                                     UNUSED amxd_param_t *param,
                                     UNUSED amxd_action_t reason,
                                     UNUSED const amxc_var_t *const args,
                                     UNUSED amxc_var_t *const retval,
                                     UNUSED void *priv)
{
    const char *path = amxd_object_get_path(object, AMXD_OBJECT_INDEXED);

    SAH_TRACEZ_INFO(ME, "_queue_action_del_inst: path=%s", path ? path : "NULL");

    return amxd_status_ok;
}

/**
 * @brief Ambiorix event callback triggered when a Queue instance is removed.
 *
 * Performs cascade deletion of any Classification rules referencing this Queue
 * to maintain relational integrity in the data model.
 *
 * @param sig_name Event signal name (unused).
 * @param data     Event payload containing the deleted instance index.
 * @param priv     Private data pointer (unused).
 */
void _queue_evt_instance_removed(UNUSED const char *const sig_name,
                                 const amxc_var_t *const data,
                                 UNUSED void *const priv)
{
    const char *path = GETP_CHAR(data, "path");
    uint32_t index = GET_UINT32(data, "index");

    SAH_TRACEZ_INFO(ME, "_queue_evt_instance_removed: path=%s, index=%u",
                    path ? path : "NULL", index);

    if (s_dm == NULL) {
        return;
    }

    /*
     * Cascade delete Classifications referencing this Queue.
     *
     * X_BROADCOM_COM_ClassQueue may store:
     *   "Device.QoS.Queue.<index>"    (numeric index path)
     *   "Device.QoS.Queue.<alias>"    (alias-based path, e.g. "eth4-queue1")
     *
     * The Alias value is available in the event data under "keys.Alias"
     * (Ambiorix includes key parameters in dm:instance-removed event data).
     * We build both path prefixes and do a full string prefix comparison.
     */
    /* Build numeric index path prefix: "Device.QoS.Queue.<index>" */
    char idx_prefix[128];
    snprintf(idx_prefix, sizeof(idx_prefix), "Device.QoS.Queue.%u", index);

    /* Build alias-based path prefix using Alias from event keys */
    char alias_prefix[300];
    alias_prefix[0] = '\0';
    const char *alias = GETP_CHAR(data, "keys.Alias");
    if (alias != NULL && alias[0] != '\0') {
        snprintf(alias_prefix, sizeof(alias_prefix),
                 "Device.QoS.Queue.%s", alias);
    }

    SAH_TRACEZ_INFO(ME, "_queue_evt_instance_removed: idx_prefix=%s alias_prefix=%s",
                    idx_prefix, alias_prefix[0] ? alias_prefix : "(none)");

    amxd_object_t *class_root = amxd_dm_findf(s_dm, "QoS.Classification.");
    if (class_root == NULL) {
        return;
    }

    amxd_trans_t transaction;
    bool found_any = false;
    amxd_trans_init(&transaction);
    amxd_trans_set_attr(&transaction, amxd_tattr_change_ro, true);
    amxd_trans_select_object(&transaction, class_root);

    amxd_object_for_each(instance, it, class_root) {
        amxd_object_t *obj = amxc_container_of(it, amxd_object_t, it);
        const char *queue_path = amxd_object_get_value(cstring_t, obj,
                                                       "X_BROADCOM_COM_ClassQueue",
                                                       NULL);
        if (queue_path == NULL || queue_path[0] == '\0') {
            continue;
        }

        /* Match by numeric index path OR alias-based path */
        bool match = (strncmp(queue_path, idx_prefix,
                              strlen(idx_prefix)) == 0);
        if (!match && alias_prefix[0] != '\0') {
            match = (strncmp(queue_path, alias_prefix,
                             strlen(alias_prefix)) == 0);
        }

        if (match) {
            uint32_t class_idx = amxd_object_get_index(obj);
            SAH_TRACEZ_INFO(ME,
                "Cascade-deleting classification %u (queue_path=%s) "
                "referencing removed queue index=%u",
                class_idx, queue_path, index);
            amxd_trans_del_inst(&transaction, class_idx, NULL);
            found_any = true;
        }
    }

    if (found_any) {
        amxd_status_t status = amxd_trans_apply(&transaction, s_dm);
        if (status != amxd_status_ok) {
            SAH_TRACEZ_ERROR(ME,
                "Failed to apply cascade deletion transaction: %d", status);
        } else {
            SAH_TRACEZ_INFO(ME,
                "Successfully cascade deleted classifications referencing queue %u",
                index);
        }
    }
    amxd_trans_clean(&transaction);
}

/**
 * @brief Ambiorix ODL destroy action callback for QoS.Queue.
 *
 * Cleans up and unconfigures the queue in the hardware tmctl layer.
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
amxd_status_t _queue_action_destroy(amxd_object_t *object,
                                    UNUSED amxd_param_t *param,
                                    UNUSED amxd_action_t reason,
                                    UNUSED const amxc_var_t *const args,
                                    UNUSED amxc_var_t *const retval,
                                    UNUSED void *priv)
{
    qos_queue_info_t info;
    const char *path = amxd_object_get_path(object, AMXD_OBJECT_INDEXED);
    uint32_t index;

    /* Skip configuration for queue instances starting from 900001 */
    index = amxd_object_get_index(object);
    if (index >= 900001) {
        //SAH_TRACEZ_INFO(ME, "Skipping queue %u destroy (special range)", index);
        return amxd_status_ok;
    }

    SAH_TRACEZ_INFO(ME, "_queue_action_destroy: path=%s", path ? path : "NULL");

    qos_queue_get_params(object, &info);
    if (info.intf_name[0] != '\0') {
        qos_tm_queue_config(QOS_CMD_UNCONFIG, &info);
    }

    return amxd_status_ok;
}

/**
 * @brief Ambiorix event callback triggered when a new Queue instance is added.
 *
 * Configures the newly added queue instance on the hardware tmctl layer.
 *
 * @param sig_name Event signal name (unused).
 * @param data     Event payload.
 * @param priv     Private data pointer (unused).
 */
void _queue_evt_instance_added(UNUSED const char *const sig_name,
                               const amxc_var_t *const data,
                               UNUSED void *const priv)
{
    const char *path = GETP_CHAR(data, "path");
    uint32_t index = GET_UINT32(data, "index");
    amxd_object_t *object;

    if (index >= 900001) {
        //SAH_TRACEZ_INFO(ME, "Skipping queue %u configuration (special range)", index);
        return;
    }

    SAH_TRACEZ_INFO(ME, "_queue_evt_instance_added: path=%s, index=%u",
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

    /* Apply initial configuration for the newly added queue */
    qos_queue_do_config(object);
}

/**
 * @brief Ambiorix event callback triggered when a Queue instance parameter is changed.
 *
 * Unconfigures the old queue settings if previously enabled, and applies
 * the newly configured parameters to the hardware tmctl layer.
 *
 * @param sig_name Event signal name (unused).
 * @param data     Event payload containing old and new parameters.
 * @param priv     Private data pointer (unused).
 */
void _queue_evt_instance_changed(UNUSED const char *const sig_name,
                                 const amxc_var_t *const data,
                                 UNUSED void *const priv)
{
    const char *path = GETP_CHAR(data, "path");
    const char *status;
    qos_queue_info_t old_info;
    amxd_object_t *object = NULL;

    SAH_TRACEZ_INFO(ME, "_queue_evt_instance_changed: path=%s", path ? path : "NULL");

    if (s_dm == NULL || path == NULL) {
        return;
    }

    object = amxd_dm_findf(s_dm, "%s", path);
    if (object == NULL) {
        return;
    }

    /*
     * Any parameter change (Enable, Interface, ShapingRate, Precedence, Weight,
     * SchedulerAlgorithm, etc.) may require tmctl reconfiguration.
     * Unconfig existing queue first, then reconfig with new parameters.
     */
    status = amxd_object_get_value(cstring_t, object, "Status", NULL);
    if (status != NULL && strcmp(status, "Enabled") == 0) {
        qos_queue_get_params(object, &old_info);
        qos_tm_queue_config(QOS_CMD_UNCONFIG, &old_info);
    }

    qos_queue_do_config(object);
}

