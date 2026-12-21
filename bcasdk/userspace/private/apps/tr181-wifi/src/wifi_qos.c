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
 * @brief QoS queue management functions
 * @details This file contains the implementation of the QoS queue management functions.
 * It provides functionality to add, activate, and deactivate QoS queues.
 * In BDK-1.5, tr181-qos-lite is used. tr181-wifi needs to manage the QoS queues
 * through the QoS.Queue object. tr181-wifi will create 8 QoS queues for each SSID, and 
 * update their Enable value based on the SSID Status.
 * In BDK-2.0, tr181-qos-brcm is used. tr181-wifi only creates the QoS.Queue object. Activate
 * and deactivate the QoS queues are handled by tr181-qos-brcm
 */

#include <asm-generic/errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "wifi_qos.h"
#include "wifi_ssid.h"
#include "debug.h"
#include "keys.h"
#include <amxutils/amx_utils.h>

#include <amxc/amxc.h>
#include <amxp/amxp.h>
#include <amxb/amxb.h>

#ifdef BUILD_NEO_BDK

#define OBJECT_QOS "QoS."
#define OBJECT_QOS_QUEUE "QoS.Queue."
#define OBJECT_QOS_QUEUE_WITH_PREFIX "Device.QoS.Queue."
#define WAIT_FOR_QOS_QUEUE "wait:"OBJECT_QOS_QUEUE

/* Retry a timed-out QoS.Queue add: tr181-qos-brcm-lite may still be busy with
 * its own startup (e.g. populating its static queue instances) when this
 * request lands, and 5s isn't always enough margin. */
#define QOS_ADD_QUEUE_MAX_RETRIES 2
#define QOS_ADD_QUEUE_RETRY_DELAY_US (500 * 1000)


typedef enum _qos_queue_action_t {
    QOS_QUEUE_ACTION_INVALID = 0,

    /* Add a new queue, fields enable, precedence, interface, name should be set */
    QOS_QUEUE_ACTION_ADD,

    /* Batch action. remove/activate/deactivate all queues which belog to the owner */
    QOS_QUEUE_ACTION_REMOVE,
    QOS_QUEUE_ACTION_ACTIVATE,
    QOS_QUEUE_ACTION_DEACTIVATE,

    QOS_QUEUE_ACTION_MAX,
} qos_queue_action_t;

typedef struct _qos_queue_t {
    bool enable;
    uint32_t precedence;

    /* X_BROADCOM_COM_QueueId */
    uint32_t queue_id;
    amxc_string_t str_interface;

    /* X_BROADCOM_COM_QueueName */
    amxc_string_t str_name;
} qos_queue_t;

typedef struct _qos_action_t {
    amxc_llist_it_t lit;
    qos_queue_action_t action;
    qos_queue_t queue;
    const amxd_object_t* owner;
    qos_queue_callback callback;
} qos_action_t;

/**
 * Cached bus context
 * libamxb provides cache for the bus context, but there is a bug in the cache mechanism.
 * For example, if "QoS.Queue" is looked up and added to the cache, cache still miss for 
 * next query.
 * Just cache this context here to avoid cache loogup and ubus lookup each time
 *
 * @Note: even the returned qos_context is same as the context returned by amxb_connect, 
 * amxb_be_who_has(OBJECT_QOS_QUEUE) should be called once to make sure the Qos.Queue object is online
 */
static amxb_bus_ctx_t* qos_context = NULL;
static amxc_llist_t qos_action_list;

static qos_action_t* qos_action_create(void)
{
    qos_action_t* action = calloc(1, sizeof(qos_action_t));
    when_null(action, exit);

    action->action = QOS_QUEUE_ACTION_INVALID;
    amxc_llist_it_init(&action->lit);
    amxc_string_init(&action->queue.str_interface, LEN_QUEUE_INTERFACE);
    amxc_string_init(&action->queue.str_name, LEN_QUEUE_NAME);

exit:
    return action;
}

static void qos_action_destroy(qos_action_t** const action)
{
    if (!action || !*action) {
        return;
    }

    qos_action_t* a = *action;

    amxc_string_clean(&a->queue.str_interface);
    amxc_string_clean(&a->queue.str_name);

    free((void*)a);
    *action = NULL;
}

static void handle_qos_action_clean(amxc_llist_it_t* it)
{
    qos_action_t* action = amxc_llist_it_get_data(it, qos_action_t, lit);
    qos_action_destroy(&action);
}

#ifdef BDK_15
#define QOS_QUEUE_INDEX_BASE 900000

/* Deterministic per-SSID block: each SSID owns a fixed, non-overlapping range
 * of SSID_MAX_QUEUES indices, keyed by its own instance index -- NOT creation
 * order. A plain incrementing counter looks correct only as long as every
 * queue for every SSID is created fresh in one uninterrupted ascending pass;
 * it collides with already-existing queues as soon as any earlier one is
 * skipped (already exists) while a later one still needs to be created. */
static inline uint32_t allocate_queue_index_pool(uint32_t ssid_index, uint32_t precedence)
{
    if (ssid_index == 0) {
        return 0;
    }
    return QOS_QUEUE_INDEX_BASE + (ssid_index - 1) * SSID_MAX_QUEUES + precedence;
}
#else
static inline uint32_t allocate_queue_index_pool(UNUSED uint32_t ssid_index, UNUSED uint32_t precedence)
{
    /* For BDK-2.0, There is no queue index range. Just let tr181-qos to allocate the index */
    return 0;
}
#endif

static int qos_add_queue(amxb_bus_ctx_t* const context, 
    bool enable,
    uint32_t precedence,
    uint32_t queue_id,
    const char* interface,
    const char* name,
    const amxd_object_t* owner,
    qos_queue_callback callback)
{
    int rc = -1;
    int attempt;
    amxc_var_t args;
    amxc_var_t result;
    amxc_var_t get_result;
    amxc_string_t str_queue_search;
    bool added = false;

    amxc_var_init(&args);
    amxc_var_init(&result);
    amxc_var_init(&get_result);
    amxc_string_init(&str_queue_search, 64);

    when_null(context, exit);
    when_null(interface, exit);
    when_null(name, exit);

    amxc_string_setf(&str_queue_search, "%s[Interface==\"%s\" && Precedence==%d].", OBJECT_QOS_QUEUE, interface, precedence);
    rc = amxb_get(context, amxc_string_get(&str_queue_search, 0), 0, &get_result, TIMEOUT_METHOD_CALL);
    /* TODO: remove it later. Here is what get_result looks like: 
    [
        {
            QoS.Queue.900001. = {
                Alias = "cpe-Queue-900001",
                ...
                Enable = 1,
                HardwareAssisted = 0,
                Interface = "Device.WiFi.SSID.1",
                Precedence = 1,
                ...
                Status = "Disabled",
                ...
                X_BROADCOM_COM_QueueId = 8,
                X_BROADCOM_COM_QueueName = "WMM Voice Priority"
            }
        }
    ]    
    */
    if (rc == 0) {
        amxc_var_t* p = GETP_ARG(&get_result, "0.0");
        if (p) {
            /* A queue already exists for this Interface+Precedence. Treat it as
             * authoritative and skip (re-)creating it: it may have been changed
             * since by a user or another management client, and must not be
             * overwritten here. */
            SAH_TRACEZ_INFO(ME, "QoS queue already exists for %s, precedence %d. Skipping creation.", interface, precedence);
            added = true;
            rc = 0;
            goto exit;
        }
    }

    amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);

    amxc_var_add_key(bool, &args, "Enable", enable);
    amxc_var_add_key(uint32_t, &args, "Precedence", precedence);
    amxc_var_add_key(uint32_t, &args, "X_BROADCOM_COM_QueueId", queue_id);
    amxc_var_add_key(cstring_t, &args, "Interface", interface);
    amxc_var_add_key(cstring_t, &args, "X_BROADCOM_COM_QueueName", name);

    uint32_t index = allocate_queue_index_pool(owner ? amxd_object_get_index(owner) : 0, precedence);
    for (attempt = 0; attempt <= QOS_ADD_QUEUE_MAX_RETRIES; attempt++) {
        if (attempt > 0) {
            amxc_var_clean(&result);
            SAH_TRACEZ_WARNING(ME, "Timed out adding QoS queue for %s, precedence %d. Retrying (attempt %d/%d)",
                interface, precedence, attempt + 1, QOS_ADD_QUEUE_MAX_RETRIES + 1);
            usleep(QOS_ADD_QUEUE_RETRY_DELAY_US);
        }

        rc = amxb_add(context, OBJECT_QOS_QUEUE, index, NULL, &args, &result, TIMEOUT_METHOD_CALL);
        if (rc != amxd_status_timeout) {
            break;
        }
    }

    if (rc == 0) {
        //SAH_TRACEZ_INFO(ME, "%s added for %s", GETP_CHAR(&result, "0.path"), interface);

        /* TODO: remove it later
        [
            {
                index = 900001,
                name = "cpe-Queue-900001",
                object = "QoS.Queue.cpe-Queue-900001.",
                parameters = {
                    Alias = "cpe-Queue-900001"
                },
                path = "QoS.Queue.900001."
            }
        ]

        amxutil_dump_var(&result, ME);
        */
        added = true;
    } else if (rc == amxd_status_duplicate) {
        /* amxb_add() reporting a duplicate is authoritative proof the queue
         * already exists -- the existence pre-check above can miss it under
         * transient bus congestion (it has no retry of its own). Treat this
         * the same as "already exists, skip" rather than a real failure. */
        SAH_TRACEZ_INFO(ME, "QoS queue add for %s, precedence %d returned duplicate; treating as already existing.",
            interface, precedence);
        added = true;
        rc = 0;
    } else {
        SAH_TRACEZ_ERROR(ME, "Failed to add QoS queue for %s. %d", interface, rc);
        SAH_TRACEZ_WARNING(ME, "Parameters: Index=%d,Enable=%d,Precedence=%d,QueueID=%d,Interface=[%s],Name=[%s]",
                index,
                enable,
                precedence,
                queue_id,
                interface,
                name);
    }

exit:
    if (owner && callback) {
        callback(owner, added? 0 : -1);
    }
    amxc_var_clean(&result);
    amxc_var_clean(&args);
    amxc_var_clean(&get_result);
    amxc_string_clean(&str_queue_search);
    return rc;
}


static int qos_activate_queue(amxb_bus_ctx_t* const context, const amxd_object_t* owner, qos_queue_callback callback)
{
    int rc = -1;
    amxc_var_t get_result;
    amxc_string_t str_queue_search;
    char* ssid_fullpath = NULL;
    uint32_t queue_activated = 0;

    amxc_var_init(&get_result);
    amxc_string_init(&str_queue_search, 64);

    when_null(context, exit);
    when_null(owner, exit);

    ssid_fullpath = amxd_object_get_path(owner, AMXD_OBJECT_INDEXED);
    when_null_trace(ssid_fullpath, exit, ERROR, "Failed to get SSID fullpath");

    SAH_TRACEZ_INFO(ME, "Activate QoS queues for %s", ssid_fullpath); //TODO: remove it later

    amxc_string_setf(&str_queue_search, "%s[Interface==\"Device.%s\"]", OBJECT_QOS_QUEUE, ssid_fullpath);
    rc = amxb_get(context, amxc_string_get(&str_queue_search, 0), 0, &get_result, TIMEOUT_METHOD_CALL);
    if (rc == 0) {
        amxc_var_t* queues = GETP_ARG(&get_result, "0");
        amxc_var_for_each(queue, queues) {
            /* "QoS.Queue.900008." as an example */
            const char* queue_path = amxc_var_key(queue);            

            bool enable = GET_BOOL(queue, "Enable");
            SAH_TRACEZ_INFO(ME, "Queue %s enable: %d", queue_path, enable);

            if (!enable) {
                amxc_var_t args;
                amxc_var_t result;

                amxc_var_init(&args);
                amxc_var_init(&result);

                amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);
                amxc_var_add_key(bool, &args, "Enable", true);

                int ret = amxb_set(context, queue_path, &args, &result, TIMEOUT_METHOD_CALL);
                if (ret == 0) {
                    SAH_TRACEZ_INFO(ME, "QoS queue %s activated", queue_path);
                    queue_activated++;
                } else {
                    SAH_TRACEZ_ERROR(ME, "Failed to activate QoS queue %s. %d", queue_path, ret);
                }

                amxc_var_clean(&args);
                amxc_var_clean(&result);
            } else {
                SAH_TRACEZ_INFO(ME, "Queue %s already enabled", queue_path);
                queue_activated++;
            }
        }
    } else {
        SAH_TRACEZ_ERROR(ME, "Failed to get QoS queues for %s. %d", ssid_fullpath, rc);
    }

exit:
    amxc_var_clean(&get_result);
    amxc_string_clean(&str_queue_search);
    if (ssid_fullpath) {
        free(ssid_fullpath);
    }
    if (owner && callback) {
        callback(owner, queue_activated == SSID_MAX_QUEUES ? 0 : -1);
    }
    return rc;
}

static int qos_deactivate_queue(amxb_bus_ctx_t* const context, const amxd_object_t* owner, qos_queue_callback callback)
{
    int rc = -1;
    amxc_var_t get_result;
    amxc_string_t str_queue_search;
    char* ssid_fullpath = NULL;
    uint32_t queue_deactivated = 0;

    amxc_var_init(&get_result);
    amxc_string_init(&str_queue_search, 64);

    when_null(context, exit);
    when_null(owner, exit);

    ssid_fullpath = amxd_object_get_path(owner, AMXD_OBJECT_INDEXED);
    when_null_trace(ssid_fullpath, exit, ERROR, "Failed to get SSID fullpath");

    SAH_TRACEZ_INFO(ME, "Deactivate QoS queues for %s", ssid_fullpath);

    amxc_string_setf(&str_queue_search, "%s[Interface==\"Device.%s\"]", OBJECT_QOS_QUEUE, ssid_fullpath);
    rc = amxb_get(context, amxc_string_get(&str_queue_search, 0), 0, &get_result, TIMEOUT_METHOD_CALL);
    if (rc == 0) {
        amxc_var_t* queues = GETP_ARG(&get_result, "0");
        amxc_var_for_each(queue, queues) {
            /* "QoS.Queue.900008." as an example */
            const char* queue_path = amxc_var_key(queue);

            bool enable = GET_BOOL(queue, "Enable");
            SAH_TRACEZ_INFO(ME, "Queue %s enable: %d", queue_path, enable);

            if (enable) {
                amxc_var_t args;
                amxc_var_t result;

                amxc_var_init(&args);
                amxc_var_init(&result);

                amxc_var_set_type(&args, AMXC_VAR_ID_HTABLE);
                amxc_var_add_key(bool, &args, "Enable", false);

                int ret = amxb_set(context, queue_path, &args, &result, TIMEOUT_METHOD_CALL);
                if (ret == 0) {
                    SAH_TRACEZ_INFO(ME, "QoS queue %s deactivated", queue_path);
                    queue_deactivated++;
                } else {
                    SAH_TRACEZ_ERROR(ME, "Failed to deactivate QoS queue %s. %d", queue_path, ret);
                }

                amxc_var_clean(&args);
                amxc_var_clean(&result);
            } else {
                SAH_TRACEZ_INFO(ME, "Queue %s already disabled", queue_path);
                queue_deactivated++;
            }
        }
    } else {
        SAH_TRACEZ_ERROR(ME, "Failed to get QoS queues for %s. %d", ssid_fullpath, rc);
    }

exit:
    amxc_var_clean(&get_result);
    amxc_string_clean(&str_queue_search);
    if (ssid_fullpath) {
        free(ssid_fullpath);
    }
    if (owner && callback) {
        callback(owner, queue_deactivated == SSID_MAX_QUEUES ? 0 : -1);
    }
    return rc;
}

static void handle_qos_action_list(void)
{
    if (amxc_llist_is_empty(&qos_action_list)) {
        return;
    }

    qos_action_t* action = NULL;

    amxc_llist_for_each(it, &qos_action_list) {
        action = amxc_llist_it_get_data(it, qos_action_t, lit);
        if (!action) {
            continue;
        }

        switch (action->action) {
            case QOS_QUEUE_ACTION_ADD:
                qos_add_queue(qos_context, action->queue.enable, 
                    action->queue.precedence,
                    action->queue.queue_id,
                    amxc_string_get(&action->queue.str_interface, 0),
                    amxc_string_get(&action->queue.str_name, 0),
                    action->owner,
                    action->callback);
                break;

            case QOS_QUEUE_ACTION_ACTIVATE:
                qos_activate_queue(qos_context, action->owner, action->callback);
                break;

            case QOS_QUEUE_ACTION_DEACTIVATE:
                qos_deactivate_queue(qos_context, action->owner, action->callback);
                break;

            default:
                break;
        }

        amxc_llist_it_take(it);
        qos_action_destroy(&action);
    }
}

static bool update_qos_add_action(const amxd_object_t* owner, qos_queue_action_t new_action)
{
    qos_action_t* qos_act = NULL;
    uint32_t action_updated = 0;
    bool enable_value = (new_action == QOS_QUEUE_ACTION_ACTIVATE) ? true : false;

    amxc_llist_for_each(it, &qos_action_list) {
        qos_act = amxc_llist_it_get_data(it, qos_action_t, lit);
        if (!qos_act || qos_act->owner != owner) {
            continue;
        }

        if (qos_act->action == QOS_QUEUE_ACTION_ADD) {
            qos_act->queue.enable = enable_value;
            action_updated++;
        }

        if (action_updated == SSID_MAX_QUEUES) {
            /* Update the owner's queues_enabled to match the new enable value.
             * This ensures add_queue_callback sets the correct queue_state. */
            ssid_set_queues_enabled(owner, enable_value);
            return true;
        }
    }

    return false;
}

/**
 * @brief Check for and update existing pending actions for the same owner.
 *
 * This function searches the pending action list for existing actions belonging to
 * the same owner. If pending ADD actions are found, it updates their enable value
 * based on the new action (enable=true for ACTIVATE, enable=false for DEACTIVATE).
 * If a pending ACTIVATE/DEACTIVATE action is found, it updates the action type
 * to the new requested type instead of adding a duplicate entry.
 *
 * @param owner The SSID object that owns the QoS queues
 * @param new_action The new action to apply (must be ACTIVATE or DEACTIVATE)
 * @param new_callback The callback to use if updating an existing action
 * @return true if existing actions were found and updated, false otherwise
 */
static bool update_pending_qos_action(const amxd_object_t* owner, qos_queue_action_t new_action, qos_queue_callback new_callback)
{
    qos_action_t* qos_act = NULL;
    bool duplicated = false;

    when_null(owner, exit);
    /* Only applicable for activate/deactivate actions */
    when_false(new_action == QOS_QUEUE_ACTION_ACTIVATE || new_action == QOS_QUEUE_ACTION_DEACTIVATE, exit);
    when_true(amxc_llist_is_empty(&qos_action_list), exit);

    amxc_llist_for_each(it, &qos_action_list) {
        qos_act = amxc_llist_it_get_data(it, qos_action_t, lit);
        if (!qos_act || qos_act->owner != owner) {
            continue;
        }

        if (qos_act->action == QOS_QUEUE_ACTION_ADD) {
            /* Found pending ADD actions - update their enable value */
            if(update_qos_add_action(owner, new_action)) {
                SAH_TRACEZ_INFO(ME, "Found existing ADD actions, updated their Enable value");
                duplicated = true;
                break;
            }
            /* If update_qos_add_action returns false, it means not all 8 ADD actions
             * were found. This shouldn't happen in normal operation, but continue
             * searching in case there are other actions for this owner. */
            continue;
        }

        if (qos_act->action == QOS_QUEUE_ACTION_ACTIVATE || 
            qos_act->action == QOS_QUEUE_ACTION_DEACTIVATE) {
            if (qos_act->action != new_action) {
                /* Update the pending action to the new requested action type.
                 * For example, if a pending activate exists and deactivate is now requested,
                 * update the pending action to deactivate.
                 */
                qos_act->action = new_action;   
                qos_act->callback = new_callback;
            }
            duplicated = true;
            break;
        }
    }

exit:
    return duplicated;
}

static void wait_qos_objects_cb(UNUSED const char* const signal,
                                 UNUSED const amxc_var_t* const data,
                                 UNUSED void* const priv)
{
    int rc = -1;

    rc = amxp_slot_disconnect(NULL, WAIT_FOR_QOS_QUEUE, wait_qos_objects_cb);
    when_failed_trace(rc, exit, ERROR, "Failed to disconnect slot");
    SAH_TRACEZ_INFO(ME, "Disconnected slot for %s", WAIT_FOR_QOS_QUEUE);

    qos_context = amxb_be_who_has(OBJECT_QOS_QUEUE);
    if (qos_context != NULL) {
        SAH_TRACEZ_INFO(ME, "%s object comes online", OBJECT_QOS_QUEUE);
        handle_qos_action_list();
    }

exit:
    return;
}

int wifi_qos_init(void)
{
    int rc = 0;

    rc = amxc_llist_init(&qos_action_list);
    when_failed(rc, exit);

    /**
     * Check if the QoS.Queue object is available. if not, wait for it.
     * This mechanism does not handle this case: there is no notification
     * when the QoS object is removed.
     */
    qos_context = amxb_be_who_has(OBJECT_QOS_QUEUE);
    if(qos_context == NULL) {
        SAH_TRACEZ_NOTICE(ME, "%s object not available", OBJECT_QOS_QUEUE);

        rc = amxp_slot_connect_filtered(NULL, WAIT_FOR_QOS_QUEUE, NULL, wait_qos_objects_cb, NULL);
        when_failed(rc, exit);

        rc = amxb_wait_for_object(OBJECT_QOS_QUEUE);
        when_failed(rc, exit);
    } else {
        SAH_TRACEZ_INFO(ME, "%s object is already available", OBJECT_QOS_QUEUE);
    }

exit:
    return rc;
}

int wifi_qos_cleanup(void)
{
    amxp_slot_disconnect(NULL, WAIT_FOR_QOS_QUEUE, wait_qos_objects_cb);
    qos_context = NULL;

    amxc_llist_clean(&qos_action_list, handle_qos_action_clean);

    SAH_TRACEZ_INFO(ME, "WiFi QoS monitoring cleaned up");

    return 0;
}

/**
 * @brief Check whether QoS queues already exist for a given owner's interface.
 *
 * QoS.Queue is owned by another plugin (e.g. tr181-qos-brcm-lite), which may have
 * already created queue instances for this SSID's interface -- e.g. restored from
 * its own saved config -- independently of this plugin. Callers should skip
 * (re-)creating the queues when this returns true.
 *
 * @param owner The SSID object that owns the QoS queues
 * @param count If any queue is found, set to the number of matching queues found
 *        (regardless of whether that reaches SSID_MAX_QUEUES). Untouched if the
 *        query can't be performed.
 * @param enabled If any queue is found, set to true if at least one of them is
 *        enabled (mixed per-queue state is not distinguished). Untouched if the
 *        query can't be performed.
 * @return true if SSID_MAX_QUEUES matching queues already exist, false if fewer
 *         exist or this cannot be determined yet (QoS.Queue not online)
 */
bool wifi_qos_queues_exist(const amxd_object_t* owner, uint32_t* count, bool* enabled)
{
    amxc_string_t str_queue_search;
    char* ssid_fullpath = NULL;
    amxc_var_t get_result;
    bool exists = false;
    int rc = -1;

    amxc_string_init(&str_queue_search, 64);
    amxc_var_init(&get_result);

    when_null(owner, exit);
    when_null(qos_context, exit);

    ssid_fullpath = amxd_object_get_path(owner, AMXD_OBJECT_INDEXED);
    when_null_trace(ssid_fullpath, exit, ERROR, "Failed to get SSID fullpath");

    amxc_string_setf(&str_queue_search, "%s[Interface==\"Device.%s\"].", OBJECT_QOS_QUEUE, ssid_fullpath);
    rc = amxb_get(qos_context, amxc_string_get(&str_queue_search, 0), 0, &get_result, TIMEOUT_METHOD_CALL);
    if (rc == 0) {
        amxc_var_t* queues = GETP_ARG(&get_result, "0");
        uint32_t found = 0;
        bool any_enabled = false;

        amxc_var_for_each(queue, queues) {
            found++;
            if (GET_BOOL(queue, "Enable")) {
                any_enabled = true;
            }
        }

        exists = (found >= SSID_MAX_QUEUES);
        SAH_TRACEZ_INFO(ME, "Found %d existing QoS queue(s) for %s (need %d), any_enabled=%d",
            found, ssid_fullpath, SSID_MAX_QUEUES, any_enabled);
        if (count) {
            *count = found;
        }
        if (enabled) {
            *enabled = any_enabled;
        }
    }

exit:
    if (ssid_fullpath) {
        free(ssid_fullpath);
    }
    amxc_var_clean(&get_result);
    amxc_string_clean(&str_queue_search);
    return exists;
}

/**
 * @brief Add a new QoS queue for a given owner.
 * @param enable The enable value for the queue
 * @param precedence The precedence for the queue
 * @param queue_id The queue ID
 * @param interface The interface for the queue
 * @param name The name for the queue
 * @param owner The SSID object that owns the QoS queues
 * @param callback The callback to use if adding the queue
 * @return 0 on success, -1 on failure
 */
int wifi_qos_queue_add(bool enable, uint32_t precedence,
    uint32_t queue_id,
    const char* interface,
    const char* name,
    const amxd_object_t* owner,
    qos_queue_callback callback)
{
    int rc = -1;

    when_null(interface, exit);

    if (qos_context == NULL) {
        qos_action_t* action = qos_action_create();
        when_null_trace(action, exit, ERROR, "Failed to create QoS action");

        action->action = QOS_QUEUE_ACTION_ADD;

        action->queue.enable = enable;
        action->queue.precedence = precedence;
        action->queue.queue_id = queue_id;
        amxc_string_setf(&action->queue.str_interface, "%s", interface);
        if (name) {
            amxc_string_setf(&action->queue.str_name, "%s", name);
        }
        action->owner = owner;
        action->callback = callback;

        rc = amxc_llist_append(&qos_action_list, &action->lit);
        if (rc != 0) {
            qos_action_destroy(&action);
        }
    } else {
        rc = qos_add_queue(qos_context, enable, precedence, queue_id, interface, name, owner, callback);
        when_failed(rc, exit);
    }

exit:
    return rc;
}


/**
 * @brief Remove all QoS queues for a given owner.
 * @param owner The SSID object that owns the QoS queues
 * @param callback The callback to use if removing the queues
 * @return 0 on success, -1 on failure
 */
int wifi_qos_queue_remove(const amxd_object_t* owner, qos_queue_callback callback)
{
    amxc_string_t str_queue_search;
    char* ssid_fullpath = NULL;
    amxc_var_t get_result;
    int rc = -1;

    amxc_string_init(&str_queue_search, 64);
    amxc_var_init(&get_result);

    when_null(owner, exit);
    ssid_fullpath = amxd_object_get_path(owner, AMXD_OBJECT_INDEXED);
    when_null_trace(ssid_fullpath, exit, ERROR, "Failed to get SSID fullpath");
    when_null(qos_context, exit);

    amxc_string_setf(&str_queue_search, "%s[Interface==\"Device.%s\"].", OBJECT_QOS_QUEUE, ssid_fullpath);
    rc = amxb_get(qos_context, amxc_string_get(&str_queue_search, 0), 0, &get_result, TIMEOUT_METHOD_CALL);
    if (rc == 0) {
        amxc_var_t* queues = GETP_ARG(&get_result, "0");
        amxc_var_for_each(queue, queues) {
            const char* queue_path = amxc_var_key(queue);
            amxc_var_t del_ret;

            amxc_var_init(&del_ret);

            //TODO: remove it later
            amxutil_dump_var(queue, ME);
            SAH_TRACEZ_INFO(ME, "Removing QoS queue %s", queue_path);

            rc = amxb_del(qos_context, queue_path, 0, NULL, &del_ret, TIMEOUT_METHOD_CALL);
            if (rc != 0) {
                amxutil_dump_var(&del_ret, ME);
                /* Best effort to remove the queue */
                SAH_TRACEZ_ERROR(ME, "Failed to remove QoS queue %s. %d", queue_path, rc);
            } else if (callback) {
                callback(owner, 0);
            }
            amxc_var_clean(&del_ret);
        }
    } else {
        SAH_TRACEZ_ERROR(ME, "Failed to get QoS queues for %s. %d", ssid_fullpath, rc);
    }

exit:
    amxc_string_clean(&str_queue_search);
    amxc_var_clean(&get_result);
    if (ssid_fullpath) {
        free(ssid_fullpath);
    }
    return rc;
}

/**
 * @brief Activate all QoS queues for a given owner.
 * @param owner The SSID object that owns the QoS queues
 * @param callback The callback to use if removing the queues
 * @return 0 on success, -1 on failure
 */
int wifi_qos_queue_activate(const amxd_object_t* owner, qos_queue_callback callback)
{
    int rc = -1;

    when_null(owner, exit);

    if (qos_context == NULL) {
        if (!update_pending_qos_action(owner, QOS_QUEUE_ACTION_ACTIVATE, callback)) {
            SAH_TRACEZ_WARNING(ME, "No pending QoS actions to activate for this owner");
        }

        rc = 0;
    } else {
        rc = qos_activate_queue(qos_context, owner, callback);
        when_failed(rc, exit);
    }

exit:
    return rc;
}

int wifi_qos_queue_deactivate(const amxd_object_t* owner, qos_queue_callback callback)
{
    int rc = -1;

    when_null(owner, exit);

    if (qos_context == NULL) {
        if (!update_pending_qos_action(owner, QOS_QUEUE_ACTION_DEACTIVATE, callback)) {
            SAH_TRACEZ_WARNING(ME, "No pending QoS actions to deactivate for this owner");
        }

        rc = 0;
    } else {
        rc = qos_deactivate_queue(qos_context, owner, callback);
        when_failed(rc, exit);
    }

exit:
    return rc;
}

#endif // BUILD_NEO_BDK
