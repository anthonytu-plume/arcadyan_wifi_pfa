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
 * @file ddns_client.c
 * @brief DDNS Client object callbacks and management
 *
 * Implements DynamicDNS.Client.{i} object lifecycle callbacks.
 * Subscribes to data model changes and manages inadyn process state.
 *
 * Copyright (c) 2026 Broadcom. All Rights Reserved.
 */

#include <stdlib.h>
#include <string.h>

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxp/amxp.h>
#include <amxd/amxd_types.h>
#include <amxd/amxd_dm.h>
#include <amxd/amxd_object.h>
#include <amxd/amxd_action.h>
#include <amxd/amxd_parameter.h>
#include <amxb/amxb.h>

#include <debug/sahtrace.h>

#include "ddns_client.h"
#include "ddns_inadyn.h"

#define ME "ddns-client"

/* Global state */
static amxd_dm_t *g_dm = NULL;

/**
 * @brief Apply current DDNS configuration to inadyn
 *
 * Reads Enable, Domain, Username, Password, Interface, Server from object
 * and starts/stops inadyn accordingly.
 *
 * @param obj Client instance object
 * @return 0 on success, -1 on failure
 */
static int ddns_client_apply_config(amxd_object_t *obj) {
    const char *domain = NULL;
    const char *username = NULL;
    const char *password = NULL;
    const char *iface = NULL;
    const char *server = NULL;
    bool enable = false;
    uint32_t idx;
    int rv = -1;

    if (!obj) {
        SAH_TRACEZ_ERROR(ME, "Invalid object");
        return -1;
    }

    /* Get instance index using direct API */
    idx = amxd_object_get_index(obj);
    if (idx == 0 || idx > 8) {
        SAH_TRACEZ_ERROR(ME, "Invalid instance index %u", idx);
        return -1;
    }
    /* Convert 1-based AMX index to 0-based for inadyn */
    idx = idx - 1;

    /* Read parameters directly from object using amxd_object_get_value() macro */
    enable = amxd_object_get_value(bool, obj, "Enable", NULL);
    domain = amxd_object_get_value(cstring_t, obj, "Domain", NULL);
    username = amxd_object_get_value(cstring_t, obj, "Username", NULL);
    password = amxd_object_get_value(cstring_t, obj, "Password", NULL);
    iface = amxd_object_get_value(cstring_t, obj, "Interface", NULL);
    server = amxd_object_get_value(cstring_t, obj, "Server", NULL);

    if (enable && domain && username && password && iface && server) {
        SAH_TRACEZ_INFO(ME, "Client[%u] enabled: domain=%s, iface=%s, server=%s",
                        idx, domain, iface, server);
        rv = ddns_inadyn_start(idx, domain, username, password, iface, server);
    } else {
        SAH_TRACEZ_INFO(ME, "Client[%u] disabled or incomplete config", idx);
        ddns_inadyn_stop(idx);
        rv = 0;
    }

    /* amxd_object_get_value(cstring_t, ...) dyncasts and hands over ownership */
    free((void *)domain);
    free((void *)username);
    free((void *)password);
    free((void *)iface);
    free((void *)server);

    return rv;
}

/**
 * @brief Callback: Object added (add-inst action)
 *
 * Called when a new Client instance is added.
 */
amxd_status_t _ddns_client_add_inst(amxd_object_t *object, amxd_param_t *param,
                                   amxd_action_t reason, const amxc_var_t *const args,
                                   amxc_var_t *const retval, void *priv) {
    amxd_status_t status;
    const char *object_path = NULL;
    amxd_object_t *instance = NULL;

    /* Call default action first */
    status = amxd_action_object_add_inst(object, param, reason, args, retval, priv);
    if (status != amxd_status_ok) {
        return status;
    }

    /* `object` is the Client[] template, not the new instance -- look the
     * instance up by the path the default action wrote into retval, same
     * pattern as tr181-wifi/src/dm_action_ssid.c. */
    object_path = GET_CHAR(retval, "path");
    if (!object_path) {
        SAH_TRACEZ_WARNING(ME, "No path returned for new Client instance");
        return amxd_status_ok;
    }

    instance = amxd_dm_findf(g_dm, "%s", object_path);
    if (!instance) {
        SAH_TRACEZ_WARNING(ME, "Failed to find new Client instance at %s", object_path);
        return amxd_status_ok;
    }

    /* Apply configuration after instance is created */
    if (ddns_client_apply_config(instance) != 0) {
        SAH_TRACEZ_WARNING(ME, "Failed to apply config for new instance");
    }

    return amxd_status_ok;
}

/**
 * @brief Callback: Object deleted (del-inst action)
 *
 * Called when a Client instance is deleted.
 */
amxd_status_t _ddns_client_del_inst(amxd_object_t *object, amxd_param_t *param,
                                   amxd_action_t reason, const amxc_var_t *const args,
                                   amxc_var_t *const retval, void *priv) {
    uint32_t idx;
    amxd_status_t status;

    if (reason != action_object_del_inst) {
        return amxd_status_ok;
    }

    /* Stop inadyn before deletion */
    idx = amxd_object_get_index(object);
    if (idx > 0 && idx <= 8) {
        ddns_inadyn_stop(idx - 1);
    }

    /* Call default action */
    status = amxd_action_object_del_inst(object, param, reason, args, retval, priv);
    return status;
}

/**
 * @brief Callback: Object destroyed
 *
 * Called when a Client instance is destroyed.
 */
amxd_status_t _ddns_client_destroy(amxd_object_t *object, amxd_param_t *param,
                                  amxd_action_t reason, const amxc_var_t *const args,
                                  amxc_var_t *const retval, void *priv) {
    uint32_t idx;
    amxd_status_t status;

    if (reason != action_object_destroy) {
        return amxd_status_ok;
    }

    if (amxd_object_get_type(object) != amxd_object_instance) {
        return amxd_status_ok;
    }

    /* Stop inadyn before destruction */
    idx = amxd_object_get_index(object);
    if (idx > 0 && idx <= 8) {
        ddns_inadyn_stop(idx - 1);
    }

    /* Call default action */
    status = amxd_action_object_destroy(object, param, reason, args, retval, priv);
    return status;
}

/**
 * @brief Callback: Object parameter changed
 *
 * Called when a parameter in a Client instance is modified.
 * Re-applies the configuration (restart inadyn if needed).
 */
static void ddns_client_object_changed(UNUSED const char *const sig_name,
                                       const amxc_var_t *const data,
                                       UNUSED void *const priv) {
    amxd_object_t *obj = NULL;
    const char *path = NULL;

    if (!g_dm || !data) {
        return;
    }

    /* Get the object path from event data */
    path = amxc_var_constcast(cstring_t, amxc_var_get_key(data, "object", AMXC_VAR_FLAG_DEFAULT));
    if (!path) {
        return;
    }

    /* Only handle DynamicDNS.Client.{i}. changes (not parent or sub-objects) */
    if (strncmp(path, "DynamicDNS.Client.", strlen("DynamicDNS.Client.")) != 0) {
        return;
    }

    /* Extract instance from path and find object */
    unsigned int idx = 0;
    if (sscanf(path, "DynamicDNS.Client.%u.", &idx) != 1 || idx < 1 || idx > 8) {
        return;
    }

    /* Use the already-validated event path directly (includes the trailing
     * dot amxd object paths require) instead of reformatting it -- the
     * prior "DynamicDNS.Client.%u" (no trailing dot) never resolved. */
    obj = amxd_dm_findf(g_dm, "%s", path);
    if (obj) {
        SAH_TRACEZ_INFO(ME, "Client[%u] parameters changed, re-applying config", idx);
        ddns_client_apply_config(obj);
    }
}

/**
 * @brief Initialize the DDNS Client module
 *
 * Sets up callbacks and event subscriptions for Client objects.
 *
 * @param dm Pointer to data model
 * @return 0 on success, -1 on failure
 */
int ddns_client_init(amxd_dm_t *dm) {
    amxd_object_t *ddns_obj = NULL;

    g_dm = dm;

    if (!g_dm) {
        SAH_TRACEZ_ERROR(ME, "Invalid data model");
        return -1;
    }

    /* Get the DynamicDNS object */
    ddns_obj = amxd_dm_findf(g_dm, "DynamicDNS");
    if (!ddns_obj) {
        SAH_TRACEZ_WARNING(ME, "DynamicDNS object not found in data model");
        return -1;
    }

    /* Subscribe to object-changed events on DynamicDNS.Client.{i}. */
    if (amxp_slot_connect(NULL, "dm:object-changed", NULL,
                          ddns_client_object_changed, NULL) != 0) {
        SAH_TRACEZ_WARNING(ME, "Failed to subscribe to dm:object-changed events");
    }

    SAH_TRACEZ_INFO(ME, "Client module initialized");
    return 0;
}

/**
 * @brief Cleanup the DDNS Client module
 *
 * Stops all running inadyn processes and cleans up subscriptions.
 */
void ddns_client_cleanup(void) {
    int idx;

    SAH_TRACEZ_INFO(ME, "Cleaning up Client module");

    /* Stop all inadyn processes */
    for (idx = 0; idx < 8; idx++) {
        ddns_inadyn_stop(idx);
    }

    /* Disconnect slot */
    amxp_slot_disconnect_all(ddns_client_object_changed);

    g_dm = NULL;
}
