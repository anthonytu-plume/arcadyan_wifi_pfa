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
 * @file qos_shaper.c
 * @brief QoS Shaper management with tmctl port shaper
 *
 * Manages Shaper instances through Ambiorix ODL callbacks and applies port
 * shaping to hardware via the tmctl wrapper.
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

#include "qos_shaper.h"
#include "qos_tmctl.h"
#include "qos_utils.h"

#define ME "qos-shaper"

static amxd_dm_t *s_dm = NULL;

/**
 * @brief Configures a single port Shaper instance.
 *
 * Resolves the fullpath interface to the actual Linux interface name and configures
 * the tmctl port rate-limit and burst size accordingly.
 *
 * @param object Pointer to the amxd_object_t representing the Shaper.
 *
 * @return qos_ret_t QOS_SUCCESS on success, or a negative error code on failure.
 */
static qos_ret_t qos_shaper_do_config(amxd_object_t *object)
{
    char intf_name[32];
    const char *intf_path;
    bool enable;
    int32_t shaping_rate;
    uint32_t burst_size;
    int ret;

    intf_path = amxd_object_get_value(cstring_t, object, "Interface", NULL);
    if (intf_path == NULL || intf_path[0] == '\0') {
        return QOS_ERR_INVALID_INTERFACE;
    }

    if (qos_util_fullpath_to_ifname(intf_path, intf_name, sizeof(intf_name)) != QOS_SUCCESS) {
        return QOS_ERR_INVALID_INTERFACE;
    }

    if (!qos_util_is_shaper_capable_interface(intf_name)) {
        SAH_TRACEZ_ERROR(ME, "Port shaper only supported on Ethernet-family interfaces "
                          "(eth/veip/gpon), got: %s", intf_name);
        return QOS_ERR_INVALID_INTERFACE;
    }

    enable = amxd_object_get_value(bool, object, "Enable", NULL);
    shaping_rate = (int32_t)amxd_object_get_value(int32_t, object, "ShapingRate", NULL);
    burst_size = amxd_object_get_value(uint32_t, object, "ShapingBurstSize", NULL);

    if (enable) {
        ret = qos_tm_port_shaper_config(intf_name, shaping_rate, burst_size);
        if (ret == QOS_SUCCESS) {
            amxd_object_set_value(cstring_t, object, "Status", "Enabled");
        }
    } else {
        ret = qos_tm_port_shaper_config(intf_name, -1, burst_size);
        amxd_object_set_value(cstring_t, object, "Status", "Disabled");
    }

    return ret;
}

/**
 * @brief Initialize the Shaper module on plugin startup.
 *
 * @param dm Pointer to the amxd_dm_t.
 */
void qos_shaper_init(amxd_dm_t *dm)
{
    amxd_object_t *shaper_root;

    s_dm = dm;
    SAH_TRACEZ_INFO(ME, "Shaper module initialized");

    /* Configure all existing shaper instances on startup */
    shaper_root = amxd_dm_findf(s_dm, "QoS.Shaper.");
    if (shaper_root != NULL) {
        SAH_TRACEZ_INFO(ME, "Configuring existing shaper instances on startup");
        amxd_object_for_each(instance, it, shaper_root) {
            amxd_object_t *obj = amxc_container_of(it, amxd_object_t, it);
            qos_shaper_do_config(obj);
        }
    }
}

/**
 * @brief Clean up the Shaper module on plugin shutdown.
 */
void qos_shaper_cleanup(void)
{
    s_dm = NULL;
    SAH_TRACEZ_INFO(ME, "Shaper module cleanup");
}

/**
 * @brief Reconfigures any Shaper instance associated with a specific interface.
 *
 * @param intf_name Linux interface name.
 */
void qos_shaper_config_on_intf(const char *intf_name)
{
    amxd_object_t *shaper_root;
    char obj_intf[32];

    if (s_dm == NULL || intf_name == NULL) {
        return;
    }

    shaper_root = amxd_dm_findf(s_dm, "QoS.Shaper.");
    if (shaper_root == NULL) {
        return;
    }

    amxd_object_for_each(instance, it, shaper_root) {
        amxd_object_t *obj = amxc_container_of(it, amxd_object_t, it);
        const char *intf_path = amxd_object_get_value(cstring_t, obj, "Interface", NULL);
        if (intf_path != NULL) {
            qos_util_fullpath_to_ifname(intf_path, obj_intf, sizeof(obj_intf));
            if (strcmp(obj_intf, intf_name) == 0) {
                qos_shaper_do_config(obj);
            }
        }
    }
}

/**
 * @brief Ambiorix ODL del-inst action callback for QoS.Shaper.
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
amxd_status_t _shaper_action_del_inst(amxd_object_t *object,
                                      UNUSED amxd_param_t *param,
                                      UNUSED amxd_action_t reason,
                                      UNUSED const amxc_var_t *const args,
                                      UNUSED amxc_var_t *const retval,
                                      UNUSED void *priv)
{
    const char *path = amxd_object_get_path(object, AMXD_OBJECT_INDEXED);
    SAH_TRACEZ_INFO(ME, "_shaper_action_del_inst: path=%s", path ? path : "NULL");
    return amxd_status_ok;
}

/**
 * @brief Ambiorix ODL destroy action callback for QoS.Shaper.
 *
 * Unconfigures the port rate limit in tmctl.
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
amxd_status_t _shaper_action_destroy(amxd_object_t *object,
                                     UNUSED amxd_param_t *param,
                                     UNUSED amxd_action_t reason,
                                     UNUSED const amxc_var_t *const args,
                                     UNUSED amxc_var_t *const retval,
                                     UNUSED void *priv)
{
    char intf_name[32];
    const char *intf_path;
    const char *path = amxd_object_get_path(object, AMXD_OBJECT_INDEXED);

    SAH_TRACEZ_INFO(ME, "_shaper_action_destroy: path=%s", path ? path : "NULL");

    intf_path = amxd_object_get_value(cstring_t, object, "Interface", NULL);
    if (intf_path != NULL && intf_path[0] != '\0') {
        if (qos_util_fullpath_to_ifname(intf_path, intf_name, sizeof(intf_name)) == QOS_SUCCESS) {
            qos_tm_port_shaper_config(intf_name, -1, 0);
        }
    }

    return amxd_status_ok;
}

/**
 * @brief Ambiorix event callback triggered when a new Shaper instance is added.
 *
 * @param sig_name Event signal name (unused).
 * @param data     Event payload.
 * @param priv     Private data pointer (unused).
 */
void _shaper_evt_instance_added(UNUSED const char *const sig_name,
                                const amxc_var_t *const data,
                                UNUSED void *const priv)
{
    const char *path = GETP_CHAR(data, "path");
    uint32_t index = GET_UINT32(data, "index");
    amxd_object_t *object;

    SAH_TRACEZ_INFO(ME, "_shaper_evt_instance_added: path=%s, index=%u",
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

    qos_shaper_do_config(object);
}

/**
 * @brief Ambiorix event callback triggered when a Shaper instance is modified.
 *
 * @param sig_name Event signal name (unused).
 * @param data     Event payload.
 * @param priv     Private data pointer (unused).
 */
void _shaper_evt_instance_changed(UNUSED const char *const sig_name,
                                  const amxc_var_t *const data,
                                  UNUSED void *const priv)
{
    const char *path = GETP_CHAR(data, "path");
    amxd_object_t *object;

    SAH_TRACEZ_INFO(ME, "_shaper_evt_instance_changed: path=%s", path ? path : "NULL");

    if (s_dm == NULL || path == NULL) {
        return;
    }

    object = amxd_dm_findf(s_dm, "%s", path);
    if (object == NULL) {
        return;
    }

    /*
     * Any parameter change (Enable, ShapingRate, ShapingBurstSize, Interface)
     * requires tmctl port shaper reconfiguration.
     */
    qos_shaper_do_config(object);
}
