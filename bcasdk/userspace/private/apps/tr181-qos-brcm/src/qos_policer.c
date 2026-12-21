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
 * @file qos_policer.c
 * @brief QoS Policer management
 *
 * Manages Policer instances through Ambiorix ODL callbacks. Integrates with
 * the tmctl policer API for hardware token-bucket policing.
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
#include <amxd/amxd_transaction.h>

#include <debug/sahtrace.h>

#include "qos_policer.h"
#include "qos_netfilter.h"
#include "qos_utils.h"

#define _LINUX_IF_H

#ifdef HW_POLICING
#include <tmctl_api.h>
#endif

#define ME "qos-policer"

static amxd_dm_t *s_dm = NULL;

/**
 * @brief Parses TR-181 Policer parameters into the internal struct.
 *
 * @param object Pointer to the amxd_object_t representing the Policer.
 * @param info   Pointer to the qos_policer_info_t structure to populate.
 */
static void qos_policer_get_params(amxd_object_t *object,
                                   qos_policer_info_t *info)
{
    const char *str;

    memset(info, 0, sizeof(*info));

    info->enable = amxd_object_get_value(bool, object, "Enable", NULL);
    info->instance = amxd_object_get_index(object);
    info->committed_rate = amxd_object_get_value(uint32_t, object,
                                                  "CommittedRate", NULL);
    info->committed_burst = amxd_object_get_value(uint32_t, object,
                                                   "CommittedBurstSize", NULL);
    info->excess_burst = amxd_object_get_value(uint32_t, object,
                                                "ExcessBurstSize", NULL);
    info->peak_rate = amxd_object_get_value(uint32_t, object,
                                             "PeakRate", NULL);
    info->peak_burst = amxd_object_get_value(uint32_t, object,
                                              "PeakBurstSize", NULL);

    str = amxd_object_get_value(cstring_t, object, "Alias", NULL);
    if (str != NULL) {
        strlcpy(info->name, str, sizeof(info->name));
    }

    str = amxd_object_get_value(cstring_t, object, "MeterType", NULL);
    if (str != NULL) {
        strlcpy(info->meter_type, str, sizeof(info->meter_type));
    }

    str = amxd_object_get_value(cstring_t, object, "ConformingAction", NULL);
    if (str != NULL) {
        strlcpy(info->conforming_action, str,
                sizeof(info->conforming_action));
    }

    str = amxd_object_get_value(cstring_t, object,
                                "NonConformingAction", NULL);
    if (str != NULL) {
        strlcpy(info->non_conforming_action, str,
                sizeof(info->non_conforming_action));
    }
}

#ifdef HW_POLICING
/**
 * @brief Map standard TR-181 MeterType string to tmctl_policerType_e enum.
 *
 * @param meter_type MeterType string.
 *
 * @return tmctl_policerType_e Hardware policer type.
 */
static tmctl_policerType_e qos_policer_map_type(const char *meter_type)
{
    if (meter_type == NULL) {
        return TMCTL_POLICER_SINGLE_TOKEN_BUCKET;
    }
    if (strcmp(meter_type, "SingleRateThreeColor") == 0) {
        return TMCTL_POLICER_SINGLE_RATE_TCM;
    }
    if (strcmp(meter_type, "TwoRateThreeColor") == 0) {
        return TMCTL_POLICER_TWO_RATE_TCM;
    }
    return TMCTL_POLICER_SINGLE_TOKEN_BUCKET;
}

/**
 * @brief Creates a hardware-level policer in tmctl.
 *
 * @param info Pointer to the Policer configuration struct.
 *
 * @return int QOS_SUCCESS on success, or error code on failure.
 */
static int qos_policer_hw_create(const qos_policer_info_t *info)
{
    tmctl_policer_t pol;
    tmctl_ret_e ret;

    memset(&pol, 0, sizeof(pol));
    pol.policerId = (int)info->instance;
    pol.type = qos_policer_map_type(info->meter_type);
    pol.cir = (tmctl_policerRate_t)info->committed_rate * 1000ULL;
    pol.cbs = info->committed_burst;
    pol.ebs = info->excess_burst;
    pol.pir = (tmctl_policerRate_t)info->peak_rate * 1000ULL;
    pol.pbs = info->peak_burst;

    ret = tmctl_createPolicer(&pol);
    if (ret != TMCTL_SUCCESS) {
        SAH_TRACEZ_ERROR(ME, "tmctl_createPolicer failed: id=%u ret=%d",
                         info->instance, (int)ret);
        return QOS_ERR_TMCTL_QUEUE_FAILED;
    }
    return QOS_SUCCESS;
}

/**
 * @brief Modifies an existing hardware-level policer in tmctl.
 *
 * @param info Pointer to the Policer configuration struct.
 *
 * @return int QOS_SUCCESS on success, or error code on failure.
 */
static int qos_policer_hw_modify(const qos_policer_info_t *info)
{
    tmctl_policer_t pol;
    tmctl_ret_e ret;

    memset(&pol, 0, sizeof(pol));
    pol.policerId = (int)info->instance;
    pol.type = qos_policer_map_type(info->meter_type);
    pol.cir = (tmctl_policerRate_t)info->committed_rate * 1000ULL;
    pol.cbs = info->committed_burst;
    pol.ebs = info->excess_burst;
    pol.pir = (tmctl_policerRate_t)info->peak_rate * 1000ULL;
    pol.pbs = info->peak_burst;

    ret = tmctl_modifyPolicer(&pol);
    if (ret != TMCTL_SUCCESS) {
        SAH_TRACEZ_ERROR(ME, "tmctl_modifyPolicer failed: id=%u ret=%d",
                         info->instance, (int)ret);
        return QOS_ERR_TMCTL_QUEUE_FAILED;
    }
    return QOS_SUCCESS;
}

/**
 * @brief Deletes a hardware-level policer from tmctl.
 *
 * @param instance The Policer instance index/ID.
 *
 * @return int QOS_SUCCESS on success, or error code on failure.
 */
static int qos_policer_hw_delete(uint32_t instance)
{
    tmctl_ret_e ret;

    ret = tmctl_deletePolicer((int)instance);
    if (ret != TMCTL_SUCCESS) {
        SAH_TRACEZ_WARNING(ME, "tmctl_deletePolicer failed: id=%u ret=%d",
                           instance, (int)ret);
    }
    return QOS_SUCCESS;
}
#endif /* HW_POLICING */

/**
 * @brief Initialize the Policer module on startup.
 *
 * Iterates all existing Policer instances persisted in UCI and re-applies
 * them to hardware so that Enabled policers are restored after a reboot.
 *
 * @param dm Pointer to the amxd_dm_t data model.
 */
void qos_policer_init(amxd_dm_t *dm)
{
    amxd_object_t *pol_root;

    s_dm = dm;
    SAH_TRACEZ_INFO(ME, "Policer module initialized");

    /* Re-apply all existing Enabled policer instances to hardware on startup */
    pol_root = amxd_dm_findf(s_dm, "QoS.Policer.");
    if (pol_root != NULL) {
        SAH_TRACEZ_INFO(ME, "Configuring existing policer instances on startup");
        amxd_object_for_each(instance, it, pol_root) {
            amxd_object_t *obj = amxc_container_of(it, amxd_object_t, it);
            bool enable = amxd_object_get_value(bool, obj, "Enable", NULL);
            if (enable) {
                qos_policer_info_t info;
                qos_policer_get_params(obj, &info);
#ifdef HW_POLICING
                if (qos_policer_hw_create(&info) == QOS_SUCCESS) {
                    amxd_object_set_value(cstring_t, obj, "Status", "Enabled");
                    SAH_TRACEZ_INFO(ME, "Policer %u created (rate=%u)",
                                    info.instance, info.committed_rate);
                } else {
                    amxd_object_set_value(cstring_t, obj, "Status", "Error");
                    SAH_TRACEZ_ERROR(ME,
                        "Policer %u startup hw_create failed", info.instance);
                }
#else
                amxd_object_set_value(cstring_t, obj, "Status", "Enabled");
                SAH_TRACEZ_INFO(ME, "Policer %u created (rate=%u)",
                                info.instance, info.committed_rate);
#endif
            }
        }
    }
}

/**
 * @brief Clean up the Policer module on shutdown.
 */
void qos_policer_cleanup(void)
{
    s_dm = NULL;
    SAH_TRACEZ_INFO(ME, "Policer module cleanup");
}

/**
 * @brief Check if a Policer instance is currently referenced by any active Classification rules.
 *
 * Supports both index-based paths (e.g. "Device.QoS.Policer.3") and
 * alias-based paths (e.g. "Device.QoS.Policer.test-policer-1") stored in
 * Classification.Policer by building both prefixes from the Policer object
 * and matching with strncmp().
 *
 * @param pol_inst Policer instance index to check.
 *
 * @return true if referenced, false otherwise.
 */
bool qos_policer_is_referenced(uint32_t pol_inst)
{
    amxd_object_t *pol_root;
    amxd_object_t *pol_obj = NULL;
    amxd_object_t *class_root;
    char idx_prefix[128];
    char alias_prefix[300];

    if (s_dm == NULL) {
        return false;
    }

    /* Build numeric index prefix: "Device.QoS.Policer.<index>" */
    snprintf(idx_prefix, sizeof(idx_prefix), "Device.QoS.Policer.%u", pol_inst);

    /* Build alias-based prefix by finding the Policer object and reading its Alias */
    alias_prefix[0] = '\0';
    pol_root = amxd_dm_findf(s_dm, "QoS.Policer.");
    if (pol_root != NULL) {
        amxd_object_for_each(instance, pit, pol_root) {
            amxd_object_t *pobj = amxc_container_of(pit, amxd_object_t, it);
            if (amxd_object_get_index(pobj) == pol_inst) {
                pol_obj = pobj;
                break;
            }
        }
    }
    if (pol_obj != NULL) {
        const char *alias = amxd_object_get_value(cstring_t, pol_obj,
                                                  "Alias", NULL);
        if (alias != NULL && alias[0] != '\0') {
            snprintf(alias_prefix, sizeof(alias_prefix),
                     "Device.QoS.Policer.%s", alias);
        }
    }

    SAH_TRACEZ_INFO(ME,
        "qos_policer_is_referenced: inst=%u idx_prefix=%s alias_prefix=%s",
        pol_inst, idx_prefix, alias_prefix[0] ? alias_prefix : "(none)");

    class_root = amxd_dm_findf(s_dm, "QoS.Classification.");
    if (class_root == NULL) {
        return false;
    }

    amxd_object_for_each(instance, it, class_root) {
        amxd_object_t *obj = amxc_container_of(it, amxd_object_t, it);
        const char *pol_path = amxd_object_get_value(cstring_t, obj,
                                                     "Policer", NULL);
        if (pol_path == NULL || pol_path[0] == '\0') {
            continue;
        }

        /* Match by numeric index path OR alias-based path */
        bool match = (strncmp(pol_path, idx_prefix, strlen(idx_prefix)) == 0);
        if (!match && alias_prefix[0] != '\0') {
            match = (strncmp(pol_path, alias_prefix,
                             strlen(alias_prefix)) == 0);
        }
        if (match) {
            return true;
        }
    }

    return false;
}

/**
 * @brief Ambiorix ODL del-inst action callback for QoS.Policer.
 *
 * Always allows the deletion to proceed. Classification rules referencing this
 * Policer are cleaned up afterwards by the cascade delete in
 * _policer_evt_instance_removed().
 *
 * @param object Pointer to the instance object being deleted.
 * @param param  Action parameter (unused).
 * @param reason Action reason (unused).
 * @param args   Action arguments containing the deleted index.
 * @param retval Action return value (unused).
 * @param priv   Private data pointer (unused).
 *
 * @return amxd_status_t amxd_status_ok.
 */
amxd_status_t _policer_action_del_inst(amxd_object_t *object,
                                       UNUSED amxd_param_t *param,
                                       UNUSED amxd_action_t reason,
                                       const amxc_var_t *const args,
                                       UNUSED amxc_var_t *const retval,
                                       UNUSED void *priv)
{
    uint32_t inst = GET_UINT32(args, "index");
    const char *path = amxd_object_get_path(object, AMXD_OBJECT_INDEXED);

    SAH_TRACEZ_INFO(ME, "_policer_action_del_inst: path=%s, inst=%u",
                    path ? path : "NULL", inst);

    /* Do NOT block deletion when Policer is referenced by Classifications.
     * The cascade delete in _policer_evt_instance_removed() (dm:instance-removed
     * event handler) will delete referencing Classifications after the Policer is
     * removed. Blocking here prevents the event from ever firing.
     */
    return amxd_status_ok;
}

/**
 * @brief Ambiorix event callback triggered when a Policer instance is removed.
 *
 * Performs cascade deletion of any Classification rules referencing this Policer.
 *
 * @param sig_name Event signal name (unused).
 * @param data     Event payload.
 * @param priv     Private data pointer (unused).
 */
void _policer_evt_instance_removed(UNUSED const char *const sig_name,
                                   const amxc_var_t *const data,
                                   UNUSED void *const priv)
{
    const char *path = GETP_CHAR(data, "path");
    uint32_t index = GET_UINT32(data, "index");

    SAH_TRACEZ_INFO(ME, "_policer_evt_instance_removed: path=%s, index=%u",
                    path ? path : "NULL", index);

    if (s_dm == NULL) {
        return;
    }

    /*
     * Cascade delete Classifications referencing this Policer.
     *
     * Classification.Policer may store:
     *   "Device.QoS.Policer.<index>"   (numeric index path)
     *   "Device.QoS.Policer.<alias>"   (alias-based path, e.g. "policer-1")
     *
     * qos_util_path_to_instance() only extracts trailing digits, so it fails
     * for alias paths.  The Policer Alias is declared as %unique %key in the
     * ODL, so Ambiorix includes it in data.keys.Alias of the
     * dm:instance-removed event even after the object is gone.
     * We build both prefixes and match with strncmp().
     */
    char idx_prefix[128];
    snprintf(idx_prefix, sizeof(idx_prefix), "Device.QoS.Policer.%u", index);

    char alias_prefix[300];
    alias_prefix[0] = '\0';
    const char *alias = GETP_CHAR(data, "keys.Alias");
    if (alias != NULL && alias[0] != '\0') {
        snprintf(alias_prefix, sizeof(alias_prefix),
                 "Device.QoS.Policer.%s", alias);
    }

    SAH_TRACEZ_INFO(ME,
        "_policer_evt_instance_removed: idx_prefix=%s alias_prefix=%s",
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
        const char *pol_path = amxd_object_get_value(cstring_t, obj,
                                                     "Policer", NULL);
        if (pol_path == NULL || pol_path[0] == '\0') {
            continue;
        }

        bool match = (strncmp(pol_path, idx_prefix, strlen(idx_prefix)) == 0);
        if (!match && alias_prefix[0] != '\0') {
            match = (strncmp(pol_path, alias_prefix,
                             strlen(alias_prefix)) == 0);
        }

        if (match) {
            uint32_t class_idx = amxd_object_get_index(obj);
            SAH_TRACEZ_INFO(ME,
                "Cascade-deleting classification %u (policer_path=%s) "
                "referencing removed policer index=%u",
                class_idx, pol_path, index);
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
                "Successfully cascade deleted classifications referencing policer %u",
                index);
        }
    }
    amxd_trans_clean(&transaction);
}

/**
 * @brief Ambiorix ODL destroy action callback for QoS.Policer.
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
amxd_status_t _policer_action_destroy(amxd_object_t *object,
                                      UNUSED amxd_param_t *param,
                                      UNUSED amxd_action_t reason,
                                      UNUSED const amxc_var_t *const args,
                                      UNUSED amxc_var_t *const retval,
                                      UNUSED void *priv)
{
    const char *path = amxd_object_get_path(object, AMXD_OBJECT_INDEXED);
    SAH_TRACEZ_INFO(ME, "_policer_action_destroy: path=%s",
                    path ? path : "NULL");

#ifdef HW_POLICING
    {
        uint32_t inst = amxd_object_get_index(object);
        qos_policer_hw_delete(inst);
    }
#endif

    return amxd_status_ok;
}

/**
 * @brief Ambiorix event callback triggered when a new Policer instance is added.
 *
 * @param sig_name Event signal name (unused).
 * @param data     Event payload.
 * @param priv     Private data pointer (unused).
 */
void _policer_evt_instance_added(UNUSED const char *const sig_name,
                                 const amxc_var_t *const data,
                                 UNUSED void *const priv)
{
    const char *path = GETP_CHAR(data, "path");
    uint32_t index = GET_UINT32(data, "index");
    amxd_object_t *object;
    bool enable;
    qos_policer_info_t info;

    SAH_TRACEZ_INFO(ME, "_policer_evt_instance_added: path=%s, index=%u",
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
        qos_policer_get_params(object, &info);
#ifdef HW_POLICING
        if (qos_policer_hw_create(&info) == QOS_SUCCESS) {
            amxd_object_set_value(cstring_t, object, "Status", "Enabled");
        } else {
            amxd_object_set_value(cstring_t, object, "Status", "Error");
        }
#else
        amxd_object_set_value(cstring_t, object, "Status", "Enabled");
#endif
    }
}

/**
 * @brief Ambiorix event callback triggered when a Policer instance is modified.
 *
 * Handles modifying existing hardware or software policer parameters, and blocks
 * disabling if the policer is currently referenced.
 *
 * @param sig_name Event signal name (unused).
 * @param data     Event payload.
 * @param priv     Private data pointer (unused).
 */
void _policer_evt_instance_changed(UNUSED const char *const sig_name,
                                   const amxc_var_t *const data,
                                   UNUSED void *const priv)
{
    const char *path = GETP_CHAR(data, "path");
    amxd_object_t *object;
    bool enable;
    const char *prev_status;
    bool was_enabled = false;
    qos_policer_info_t info;

    SAH_TRACEZ_INFO(ME, "_policer_evt_instance_changed: path=%s",
                    path ? path : "NULL");

    if (s_dm == NULL || path == NULL) {
        return;
    }

    object = amxd_dm_findf(s_dm, "%s", path);
    if (object == NULL) {
        return;
    }

    prev_status = amxd_object_get_value(cstring_t, object, "Status", NULL);
    if (prev_status != NULL && strcmp(prev_status, "Enabled") == 0) {
        was_enabled = true;
    }

    enable = amxd_object_get_value(bool, object, "Enable", NULL);

    if (enable) {
        qos_policer_get_params(object, &info);

#ifdef HW_POLICING
        {
            int hw_ret;
            if (was_enabled) {
                hw_ret = qos_policer_hw_modify(&info);
            } else {
                hw_ret = qos_policer_hw_create(&info);
            }
            if (hw_ret == QOS_SUCCESS) {
                amxd_object_set_value(cstring_t, object, "Status", "Enabled");
            } else {
                amxd_object_set_value(cstring_t, object, "Status", "Error");
            }
        }
#else
        amxd_object_set_value(cstring_t, object, "Status", "Enabled");
#endif
        SAH_TRACEZ_INFO(ME, "Policer %u %s (rate=%u)",
                        info.instance,
                        was_enabled ? "modified" : "created",
                        info.committed_rate);
    } else {
        uint32_t inst = amxd_object_get_index(object);

        if (qos_policer_is_referenced(inst)) {
            SAH_TRACEZ_ERROR(ME,
                "Cannot disable policer %u - referenced by classification",
                inst);
            amxd_object_set_value(bool, object, "Enable", true);
            return;
        }
#ifdef HW_POLICING
        if (was_enabled) {
            qos_policer_hw_delete(inst);
        }
#endif
        amxd_object_set_value(cstring_t, object, "Status", "Disabled");
        SAH_TRACEZ_INFO(ME, "Policer disabled");
    }
}

#ifndef HW_POLICING
/**
 * @brief Local helper to find a Policer instance by index ID (when fallback soft policing is used).
 *
 * @param policer_instance Index ID of the Policer.
 *
 * @return amxd_object_t* Pointer to the Policer object, or NULL if not found.
 */
static amxd_object_t *qos_policer_find(int32_t policer_instance)
{
    amxd_object_t *pol_root;

    if (s_dm == NULL || policer_instance <= 0) {
        return NULL;
    }

    pol_root = amxd_dm_findf(s_dm, "QoS.Policer.");
    if (pol_root == NULL) {
        return NULL;
    }

    amxd_object_for_each(instance, it, pol_root) {
        amxd_object_t *obj = amxc_container_of(it, amxd_object_t, it);
        uint32_t idx = amxd_object_get_index(obj);
        if ((int32_t)idx == policer_instance) {
            return obj;
        }
    }
    return NULL;
}
#endif

/**
 * @brief Applies or unconfigures a Policer to a Netfilter classification rule.
 *
 * Translates Policer and class keys into netfilter/TC soft-policing configuration
 * (e.g. rate limit, conforming/non-conforming actions) when HW policing is not used.
 *
 * @param cmd         Command (CONFIG or UNCONFIG).
 * @param policer_id  The Policer ID/index.
 * @param class_key   The Classification key.
 * @param egress_intf The target Linux egress interface.
 *
 * @return int QOS_SUCCESS on success.
 */
int qos_policer_apply(qos_cmd_t cmd, uint32_t policer_id, uint32_t class_key, const char *egress_intf)
{
#ifdef HW_POLICING
    /* HW_POLICING platform: policer configuration is handled dynamically on the hardware level */
    (void)cmd;
    (void)policer_id;
    (void)class_key;
    (void)egress_intf;
    return QOS_SUCCESS;
#else
    /* TC Policer fallback */
    if (cmd == QOS_CMD_UNCONFIG) {
        /* Always unconfigure to prevent filter leak */
        return qos_nf_sw_policer(QOS_CMD_UNCONFIG, egress_intf, class_key,
                                 NULL, 0, 0, 0, 0, 0, NULL, NULL, NULL);
    }

    if (policer_id > 0) {
        amxd_object_t *pol = qos_policer_find(policer_id);
        if (pol != NULL) {
            qos_policer_info_t pinfo;
            qos_policer_get_params(pol, &pinfo);
            if (pinfo.enable) {
                return qos_nf_sw_policer(cmd, egress_intf, class_key,
                                         pinfo.meter_type,
                                         pinfo.committed_rate,
                                         pinfo.committed_burst,
                                         pinfo.excess_burst,
                                         pinfo.peak_rate,
                                         pinfo.peak_burst,
                                         pinfo.conforming_action,
                                         "", pinfo.non_conforming_action);
            }
        }
    }
    return QOS_SUCCESS;
#endif
}
