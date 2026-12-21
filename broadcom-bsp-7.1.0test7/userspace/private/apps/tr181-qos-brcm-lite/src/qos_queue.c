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
 * @brief QoS Queue object ODL callbacks implementation
 *
 * This module implements callback functions for QoS.Queue.{i}. objects.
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

#include <debug/sahtrace.h>

#include "qos_common.h"
#include "qos_queue.h"

#define ME "qos-queue"

/* Module-local data model pointer */
static amxd_dm_t* s_dm = NULL;

/*
 * ============================================================================
 * Module Init/Cleanup
 * ============================================================================
 */

void qos_queue_init(amxd_dm_t* dm) {
    s_dm = dm;
    SAH_TRACEZ_INFO(ME, "Queue module initialized");
}

void qos_queue_cleanup(void) {
    s_dm = NULL;
    SAH_TRACEZ_INFO(ME, "Queue module cleanup");
}

/*
 * ============================================================================
 * Queue Action Callbacks (registered in ODL %define)
 * ============================================================================
 * Action callbacks are called SYNCHRONOUSLY during the operation.
 * They can return an error to REJECT the operation.
 */

amxd_status_t _queue_action_del_inst(amxd_object_t* object,
                                     UNUSED amxd_param_t* param,
                                     UNUSED amxd_action_t reason,
                                     UNUSED const amxc_var_t* const args,
                                     UNUSED amxc_var_t* const retval,
                                     UNUSED void* priv) {
    const char* path = amxd_object_get_path(object, AMXD_OBJECT_INDEXED);
    SAH_TRACEZ_INFO(ME, "_queue_action_del_inst called: path=%s", path ? path : "NULL");

    /* TODO: Add validation logic here if needed
     * Example: Check if queue is referenced by Classification rules
     * Return amxd_status_invalid_action to reject deletion
     */

    return amxd_status_ok;
}

amxd_status_t _queue_action_destroy(amxd_object_t* object,
                                    UNUSED amxd_param_t* param,
                                    UNUSED amxd_action_t reason,
                                    UNUSED const amxc_var_t* const args,
                                    UNUSED amxc_var_t* const retval,
                                    UNUSED void* priv) {
    const char* path = amxd_object_get_path(object, AMXD_OBJECT_INDEXED);
    SAH_TRACEZ_INFO(ME, "_queue_action_destroy called: path=%s", path ? path : "NULL");

    /* TODO: Add cleanup logic here if needed
     * Example: Release hardware resources (tmctl) in BDK 2.0
     */

    return amxd_status_ok;
}

/*
 * ============================================================================
 * Queue Event Callbacks (registered in ODL %populate)
 * ============================================================================
 * Event callbacks are called ASYNCHRONOUSLY after the operation completes.
 * They cannot reject the operation - use for notification/synchronization.
 */

void _queue_evt_instance_added(UNUSED const char* const sig_name,
                               const amxc_var_t* const data,
                               UNUSED void* const priv) {
    const char* path = GETP_CHAR(data, "path");
    uint32_t index = GET_UINT32(data, "index");

    SAH_TRACEZ_INFO(ME, "_queue_evt_instance_added called: path=%s, index=%u",
                    path ? path : "NULL", index);

    /* TODO: Add initialization logic here if needed
     * Example: Configure tmctl hardware queue in BDK 2.0
     */
}

void _queue_evt_instance_changed(UNUSED const char* const sig_name,
                                 const amxc_var_t* const data,
                                 UNUSED void* const priv) {
    const char* path = GETP_CHAR(data, "path");
    SAH_TRACEZ_INFO(ME, "_queue_evt_instance_changed called: path=%s", path ? path : "NULL");

    /*
     * Ambiorix dm:object-changed event data structure:
     *   parameters: {
     *       <ParamName>: {
     *           from: <old_value>,
     *           to: <new_value>
     *       }
     *   }
     *
     * Use GETP_xxx(data, "parameters.<ParamName>.from") for old value
     * Use GETP_xxx(data, "parameters.<ParamName>.to") for new value
     */

    /* Get the actual object from data model */
    amxd_object_t* object = NULL;
    if (s_dm != NULL && path != NULL) {
        object = amxd_dm_findf(s_dm, "%s", path);
    }

    /*
     * Example: Detect Enable parameter change and log old/new values
     * This demonstrates the ability to unconfig based on old value
     */
    const amxc_var_t* enable_to = GETP_ARG(data, "parameters.Enable.to");
    if (enable_to != NULL) {
        bool new_enable = amxc_var_dyncast(bool, enable_to);
        const amxc_var_t* enable_from = GETP_ARG(data, "parameters.Enable.from");

        if (enable_from != NULL) {
            bool old_enable = amxc_var_dyncast(bool, enable_from);
            SAH_TRACEZ_INFO(ME, "Enable changed: %s -> %s",
                            old_enable ? "true" : "false",
                            new_enable ? "true" : "false");
        } else {
            SAH_TRACEZ_INFO(ME, "Enable set to: %s", new_enable ? "true" : "false");
        }

        /* Update Status based on new Enable value */
        if (object != NULL) {
            amxd_object_set_value(cstring_t, object, "Status",
                                  new_enable ? "Enabled" : "Disabled");
            SAH_TRACEZ_INFO(ME, "Status updated to: %s",
                            new_enable ? "Enabled" : "Disabled");
        }
        return;
    }

    /*
     * Example: Detect Interface parameter change
     * Use old value to remove old config, new value to apply new config
     */
    if (GETP_ARG(data, "parameters.Interface.to") != NULL) {
        const char* new_iface = GETP_CHAR(data, "parameters.Interface.to");
        const char* old_iface = GETP_CHAR(data, "parameters.Interface.from");

        if (old_iface != NULL) {
            SAH_TRACEZ_INFO(ME, "Interface changed: '%s' -> '%s'",
                            old_iface, new_iface ? new_iface : "(null)");
            /*
             * TODO: Unconfig example
             * if (old_iface[0]) {
             *     remove_queue_from_interface(old_iface);
             * }
             * if (new_iface && new_iface[0]) {
             *     add_queue_to_interface(new_iface);
             * }
             */
        } else {
            SAH_TRACEZ_INFO(ME, "Interface set to: '%s'", new_iface ? new_iface : "(null)");
        }
        return;
    }

    SAH_TRACEZ_INFO(ME, "other parameters changed (not Enable or Interface)");
}
