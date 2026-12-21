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
 * @file qos_classification.c
 * @brief QoS Classification management with netfilter integration
 *
 * Manages Classification instances through Ambiorix ODL callbacks and the
 * netfilter backend abstraction. Also handles WMM wildcard rules integration.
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

#include "qos_utils.h"
#include "qos_classification.h"
#include "qos_netfilter.h"
#include "qos_policer.h"

#define ME "qos-class"

static amxd_dm_t *s_dm = NULL;

typedef struct {
    amxd_object_t *obj;
    uint32_t order;
    uint32_t key;
} cls_entry_t;

#define MAX_CLASS_ENTRIES 256

/**
 * @brief Helper function to retrieve a string parameter from an object.
 *
 * @param obj   Pointer to the amxd_object_t.
 * @param param Parameter name string.
 * @param dst   Destination buffer to copy the string into.
 * @param sz    Size of the destination buffer.
 */
static void qos_class_get_str(amxd_object_t *obj, const char *param,
                              char *dst, size_t sz)
{
    const char *s = amxd_object_get_value(cstring_t, obj, param, NULL);
    if (s != NULL) {
        strlcpy(dst, s, sz);
    }
}

/**
 * @brief Parses all TR-181 Classification parameters into the internal struct.
 *
 * This function handles identity, interfaces, EtherType, IP addresses, protocols,
 * ICMPv6, ports, MAC addresses, DSCP, VLANs, and bindings.
 *
 * @param object Pointer to the amxd_object_t representing the Classification.
 * @param info   Pointer to the qos_class_info_t structure to populate.
 */
static void qos_class_get_params(amxd_object_t *object, qos_class_info_t *info)
{
    memset(info, 0, sizeof(*info));

    /* Initialise sentinel values for "unused" fields */
    info->ether_type            = QOS_CRITERION_UNUSED;
    info->protocol              = QOS_CRITERION_UNUSED;
    info->source_port           = QOS_CRITERION_UNUSED;
    info->source_port_end       = QOS_CRITERION_UNUSED;
    info->dest_port             = QOS_CRITERION_UNUSED;
    info->dest_port_end         = QOS_CRITERION_UNUSED;
    info->dscp_check            = QOS_CRITERION_UNUSED;
    info->dscp_mark             = QOS_RESULT_NO_CHANGE;
    info->eth_priority_check    = QOS_CRITERION_UNUSED;
    info->eth_priority_mark     = QOS_RESULT_NO_CHANGE;
    info->vlan_id_tag           = QOS_RESULT_NO_CHANGE;
    info->icmpv6_type           = QOS_CRITERION_UNUSED;
    info->icmpv6_code           = QOS_CRITERION_UNUSED;
    info->egress_queue_instance = QOS_CRITERION_UNUSED;
    info->policer_id            = QOS_CRITERION_UNUSED;
    info->class_rate            = QOS_RESULT_NO_CHANGE;

    /* Identity */
    info->enable   = amxd_object_get_value(bool, object, "Enable", NULL);
    info->instance = amxd_object_get_index(object);
    info->order    = amxd_object_get_value(uint32_t, object, "Order", NULL);
    info->key      = amxd_object_get_value(uint32_t, object,
                                           "X_BROADCOM_COM_ClassKey", NULL);

    qos_class_get_str(object, "Alias",
                      info->name, sizeof(info->name));

    /* Ingress / Egress interfaces */
    char ingress[256] = {0};
    qos_class_get_str(object, "Interface", ingress, sizeof(ingress));
    if (strcmp(ingress, "Local") == 0 || strcmp(ingress, "LAN") == 0 || strcmp(ingress, "WAN") == 0) {
        strlcpy(info->ingress_intf, ingress, sizeof(info->ingress_intf));
    } else if (ingress[0] != '\0') {
        char ifname[32] = {0};
        if (qos_util_fullpath_to_ifname(ingress, ifname, sizeof(ifname)) == QOS_SUCCESS) {
            strlcpy(info->ingress_intf, ifname, sizeof(info->ingress_intf));
            if (qos_util_is_wan_interface(ifname)) {
                info->ingress_is_specific_wan = true;
            } else {
                info->ingress_is_specific_lan = true;
            }
        } else {
            strlcpy(info->ingress_intf, ingress, sizeof(info->ingress_intf));
        }
    }

    char egress[256] = {0};
    qos_class_get_str(object, "X_BROADCOM_COM_EgressInterface", egress, sizeof(egress));
    if (strcmp(egress, "Local") == 0 || strcmp(egress, "LAN") == 0 || strcmp(egress, "WAN") == 0) {
        strlcpy(info->egress_intf, egress, sizeof(info->egress_intf));
    } else if (egress[0] != '\0') {
        char ifname[32] = {0};
        if (qos_util_fullpath_to_ifname(egress, ifname, sizeof(ifname)) == QOS_SUCCESS) {
            strlcpy(info->egress_intf, ifname, sizeof(info->egress_intf));
        } else {
            strlcpy(info->egress_intf, egress, sizeof(info->egress_intf));
        }
    }

    /* EtherType */
    info->ether_type = amxd_object_get_value(int32_t, object,
                                             "EtherType", NULL);
    info->ether_type_exclude = amxd_object_get_value(bool, object,
                                                     "EtherTypeExclude", NULL);

    /* IP addresses */
    qos_class_get_str(object, "SourceIP",
                      info->source_ip, sizeof(info->source_ip));
    qos_class_get_str(object, "SourceMask",
                      info->source_mask, sizeof(info->source_mask));
    info->source_ip_exclude = amxd_object_get_value(bool, object,
                                                    "SourceIPExclude", NULL);
    qos_class_get_str(object, "DestIP",
                      info->dest_ip, sizeof(info->dest_ip));
    qos_class_get_str(object, "DestMask",
                      info->dest_mask, sizeof(info->dest_mask));
    info->dest_ip_exclude = amxd_object_get_value(bool, object,
                                                  "DestIPExclude", NULL);

    /* Protocol */
    info->protocol = amxd_object_get_value(int32_t, object,
                                           "Protocol", NULL);
    info->protocol_exclude = amxd_object_get_value(bool, object,
                                                   "ProtocolExclude", NULL);

    /* ICMPv6 */
    info->icmpv6_type = amxd_object_get_value(int32_t, object,
                                              "ICMPv6Type", NULL);
    info->icmpv6_code = amxd_object_get_value(int32_t, object,
                                              "ICMPv6Code", NULL);
    info->icmpv6_type_code_exclude = amxd_object_get_value(bool, object,
                                        "ICMPv6TypeCodeExclude", NULL);

    /* Ports */
    info->source_port = amxd_object_get_value(int32_t, object,
                                              "SourcePort", NULL);
    info->source_port_end = amxd_object_get_value(int32_t, object,
                                                  "SourcePortRangeMax", NULL);
    info->source_port_exclude = amxd_object_get_value(bool, object,
                                                      "SourcePortExclude",
                                                      NULL);
    info->dest_port = amxd_object_get_value(int32_t, object,
                                            "DestPort", NULL);
    info->dest_port_end = amxd_object_get_value(int32_t, object,
                                                "DestPortRangeMax", NULL);
    info->dest_port_exclude = amxd_object_get_value(bool, object,
                                                    "DestPortExclude", NULL);

    /* MAC addresses */
    qos_class_get_str(object, "SourceMACAddress",
                      info->source_mac, sizeof(info->source_mac));
    qos_class_get_str(object, "SourceMACMask",
                      info->source_mac_mask, sizeof(info->source_mac_mask));
    info->source_mac_exclude = amxd_object_get_value(bool, object,
                                                     "SourceMACExclude", NULL);
    qos_class_get_str(object, "DestMACAddress",
                      info->dest_mac, sizeof(info->dest_mac));
    qos_class_get_str(object, "DestMACMask",
                      info->dest_mac_mask, sizeof(info->dest_mac_mask));
    info->dest_mac_exclude = amxd_object_get_value(bool, object,
                                                   "DestMACExclude", NULL);

    /* DSCP */
    info->dscp_check = amxd_object_get_value(int32_t, object,
                                             "DSCPCheck", NULL);
    info->dscp_check_exclude = amxd_object_get_value(bool, object,
                                                     "DSCPExclude", NULL);
    info->dscp_mark = amxd_object_get_value(int32_t, object,
                                            "DSCPMark", NULL);

    /* Ethernet priority / VLAN */
    info->eth_priority_check = amxd_object_get_value(int32_t, object,
                                    "EthernetPriorityCheck", NULL);
    info->eth_priority_check_exclude = amxd_object_get_value(bool, object,
                                        "EthernetPriorityExclude", NULL);
    info->eth_priority_mark = amxd_object_get_value(int32_t, object,
                                    "EthernetPriorityMark", NULL);
    info->vlan_id_tag = amxd_object_get_value(int32_t, object,
                                              "X_BROADCOM_COM_VlanIdTag",
                                              NULL);

    /* Queue / Policer binding */
    const char *queue_path = amxd_object_get_value(cstring_t, object,
                                                   "X_BROADCOM_COM_ClassQueue", NULL);
    info->queue_id = qos_util_path_to_instance(queue_path);
    info->egress_queue_instance = (int32_t)info->queue_id;

    const char *pol_path = amxd_object_get_value(cstring_t, object,
                                                 "Policer", NULL);
    if (pol_path != NULL && pol_path[0] != '\0') {
        info->policer_id = (int32_t)qos_util_path_to_instance(pol_path);
    } else {
        info->policer_id = QOS_CRITERION_UNUSED;
    }

    info->class_rate = amxd_object_get_value(int32_t, object,
                                             "X_BROADCOM_COM_ClassRate", NULL);
}

/**
 * @brief Resolves queue details for a Classification binding.
 *
 * Looks up the Queue object at @p queue_path and populates @p info with
 * the target Linux interface name, hardware queue priority, WLAN flag,
 * and clears queue_id if the Queue is disabled.
 *
 * @param queue_path  Full data-model path to the referenced QoS.Queue instance.
 * @param info        Classification info structure to update.
 */
static void qos_class_resolve_queue(const char *queue_path,
                                    qos_class_info_t *info)
{
    char clean_path[256];
    char l2_intf[32];
    amxd_object_t *q;
    const char *p;
    const char *intf_path;
    bool q_enable;
    uint32_t hw_qid;
    size_t plen;

    if (queue_path == NULL || queue_path[0] == '\0' || s_dm == NULL) {
        return;
    }

    /* Strip "Device." prefix and ensure trailing dot for amxd_dm_findf */
    p = queue_path;
    if (strncmp(p, "Device.", 7) == 0) {
        p += 7;
    }
    plen = strlen(p);
    /* Reserve room for the trailing dot and NUL terminator */
    if (plen == 0 || plen >= sizeof(clean_path) - 1) {
        return;
    }
    if (p[plen - 1] != '.') {
        snprintf(clean_path, sizeof(clean_path), "%s.", p);
    } else {
        strlcpy(clean_path, p, sizeof(clean_path));
    }

    /* Direct path lookup — works for both numeric and alias-based paths */
    q = amxd_dm_findf(s_dm, "%s", clean_path);
    if (q == NULL) {
        SAH_TRACEZ_WARNING(ME, "Queue %s not found for class %s",
                           clean_path, info->name);
        return;
    }

    hw_qid     = amxd_object_get_value(uint32_t,  q, "X_BROADCOM_COM_QueueId", NULL);
    q_enable   = amxd_object_get_value(bool,       q, "Enable",    NULL);
    intf_path  = amxd_object_get_value(cstring_t,  q, "Interface", NULL);

    info->queue_priority = (hw_qid > 0) ? hw_qid - 1 : 0;
    info->egress_is_wlan = false;
    if (intf_path != NULL && intf_path[0] != '\0') {
        qos_util_fullpath_to_ifname(intf_path, l2_intf, sizeof(l2_intf));
        if (strncmp(l2_intf, "wl", 2) == 0) {
            info->egress_is_wlan = true;
        }
        if (info->egress_intf[0] == '\0') {
            snprintf(info->egress_intf, sizeof(info->egress_intf), "%s", l2_intf);
        }
    }

    if (!q_enable) {
        info->queue_id = 0;
    }
}

/**
 * @brief Configures a single Classification instance into the Netfilter layer.
 *
 * Configures the netfilter rules, tc rate limits, VLAN tags, and policer bindings
 * for an active classification.
 *
 * @param object Pointer to the amxd_object_t representing the Classification.
 *
 * @return qos_ret_t QOS_SUCCESS on success, or error code on failure.
 */
static qos_ret_t qos_class_config_single(amxd_object_t *object)
{
    qos_class_info_t info;
    qos_ret_t ret;

    qos_class_get_params(object, &info);

    qos_class_resolve_queue(
        amxd_object_get_value(cstring_t, object, "X_BROADCOM_COM_ClassQueue", NULL),
        &info);

    if (!info.enable) {
        qos_nf_class_config(QOS_CMD_UNCONFIG, &info);
        qos_nf_rate_limit(QOS_CMD_UNCONFIG, info.egress_intf,
                          info.key, info.class_rate);
        amxd_object_set_value(cstring_t, object, "Status", "Disabled");
        return QOS_SUCCESS;
    }

    if (info.queue_id > 0) {
        /* Skip if egress queue disabled (resolved to 0 above) */
    } else if (info.egress_queue_instance > 0) {
        SAH_TRACEZ_INFO(ME, "Class %s: egress queue disabled, skip",
                        info.name);
        return QOS_SUCCESS;
    }

    ret = qos_nf_class_config(QOS_CMD_CONFIG, &info);
    if (ret == QOS_SUCCESS) {
        amxd_object_set_value(cstring_t, object, "Status", "Enabled");

        /* Rate limit (tc HTB) */
        if (info.class_rate > 0 &&
            info.class_rate != QOS_RESULT_NO_CHANGE) {
            qos_nf_rate_limit(QOS_CMD_CONFIG, info.egress_intf,
                              info.key, info.class_rate);
        }

        /* VLAN tag for VLAN sub-interfaces (upstream) */
        if (info.eth_priority_mark != QOS_RESULT_NO_CHANGE &&
            info.egress_intf[0] != '\0' &&
            strchr(info.egress_intf, '.') != NULL) {
            char l2_intf[32];
            const char *intf_val;

            intf_val = amxd_object_get_value(cstring_t, object,
                                             "Interface", NULL);
            if (intf_val != NULL) {
                qos_util_fullpath_to_ifname(intf_val, l2_intf,
                                            sizeof(l2_intf));
                if (l2_intf[0] != '\0') {
                    qos_nf_vlan_tag(QOS_CMD_CONFIG, &info, l2_intf);
                }
            }
        }

        /* Apply policer configuration (agnostic of HW or SW implementation) */
        if (info.policer_id > 0) {
            qos_policer_apply(QOS_CMD_CONFIG, info.policer_id, info.key, info.egress_intf);
        }
    } else {
        amxd_object_set_value(cstring_t, object, "Status", "Error");
    }

    return ret;
}

/**
 * @brief Initializes WMM wildcard rules on WiFi interfaces.
 *
 * Configures wildcard rules for wl+ interfaces in ebtables nat POSTROUTING,
 * avoiding the need for per-SSID event tracking.
 *
 * @return int QOS_SUCCESS on success.
 */
static int qos_class_wmm_init(void)
{
#ifndef SUPPORT_NF_TABLES
    int i;
    const char *cmds[] = {
        "ebtables --concurrent -t nat -D POSTROUTING -o wl+ -p IPV4 "
            "-j wmm-mark --wmm-mark-target CONTINUE 2>/dev/null",
        "ebtables --concurrent -t nat -D POSTROUTING -o wl+ -p IPV6 "
            "-j wmm-mark --wmm-mark-target CONTINUE 2>/dev/null",
        "ebtables --concurrent -t nat -D POSTROUTING -o wl+ -p 802_1Q "
            "-j wmm-mark --wmm-marktag vlan --wmm-mark-target CONTINUE 2>/dev/null",

        "ebtables --concurrent -t nat -A POSTROUTING -o wl+ -p IPV4 "
            "-j wmm-mark --wmm-mark-target CONTINUE",
        "ebtables --concurrent -t nat -A POSTROUTING -o wl+ -p IPV6 "
            "-j wmm-mark --wmm-mark-target CONTINUE",
        "ebtables --concurrent -t nat -A POSTROUTING -o wl+ -p 802_1Q "
            "-j wmm-mark --wmm-marktag vlan --wmm-mark-target CONTINUE",
        NULL
    };

    SAH_TRACEZ_INFO(ME, "Installing WMM wildcard rules for wl+ interfaces");

    for (i = 0; cmds[i] != NULL; i++) {
        qos_util_run_cmd(cmds[i]);
    }
#else
    SAH_TRACEZ_INFO(ME, "nftables mode: WMM handled by Classification rules");
#endif

    return QOS_SUCCESS;
}

/**
 * @brief Cleans up and removes WMM wildcard rules.
 */
static void qos_class_wmm_cleanup(void)
{
    SAH_TRACEZ_INFO(ME, "WMM module cleanup");

#ifndef SUPPORT_NF_TABLES
    qos_util_run_cmd("ebtables --concurrent -t nat -D POSTROUTING -o wl+ "
                     "-p IPV4 -j wmm-mark --wmm-mark-target CONTINUE 2>/dev/null");
    qos_util_run_cmd("ebtables --concurrent -t nat -D POSTROUTING -o wl+ "
                     "-p IPV6 -j wmm-mark --wmm-mark-target CONTINUE 2>/dev/null");
    qos_util_run_cmd("ebtables --concurrent -t nat -D POSTROUTING -o wl+ "
                     "-p 802_1Q -j wmm-mark --wmm-marktag vlan "
                     "--wmm-mark-target CONTINUE 2>/dev/null");
#endif
}

/**
 * @brief Initializes the Classification module and WMM wildcard rules on startup.
 *
 * @param dm Pointer to the amxd_dm_t.
 */
void qos_class_init(amxd_dm_t *dm)
{
    s_dm = dm;
    SAH_TRACEZ_INFO(ME, "Classification module initialized");

    qos_class_wmm_init();

    /* Configure and sort all existing classification instances on startup */
    qos_class_reconfig_all(NULL);
}

/**
 * @brief Cleans up the Classification module and WMM wildcard rules on shutdown.
 */
void qos_class_cleanup(void)
{
    qos_class_wmm_cleanup();
    s_dm = NULL;
    SAH_TRACEZ_INFO(ME, ME " module cleanup");
}

/**
 * @brief Reconfigures and sorts all active Classification rules in netfilter.
 *
 * This function is the core of rule ordering. It unconfigures all active rules,
 * collects all enabled ones, sorts them by (Order ASC, key ASC) using insertion sort,
 * and reinstalls them in the correct sequential order. It then applies default policies
 * and flushes the flow cache.
 *
 * @param trigger_intf Interface name that triggered this reconfiguration (unused).
 *
 * @return qos_ret_t QOS_SUCCESS on success, or error code on failure.
 */
qos_ret_t qos_class_reconfig_all(const char *trigger_intf)
{
    amxd_object_t *class_root;
    cls_entry_t entries[MAX_CLASS_ENTRIES];
    cls_entry_t tmp;
    qos_class_info_t unconfig_info;
    const char *status;
    bool enable;
    int n_entries = 0;
    int n_dropped = 0;
    int i;
    int j;

    (void)trigger_intf;

    if (s_dm == NULL) {
        return QOS_ERR_INTERNAL;
    }

    class_root = amxd_dm_findf(s_dm, "QoS.Classification.");
    if (class_root == NULL) {
        return QOS_SUCCESS;
    }

    SAH_TRACEZ_INFO(ME, "Reconfiguring all classifications");

    /*
     * Phase 1: Unconfig all classifications that have a non-zero key,
     * regardless of Status. This ensures ghost rules (leftover rules from
     * previously configured instances whose Status was not properly reset
     * or from pre-existing objects) are also removed from nftables chains
     * before re-inserting in the correct order.
     */
    amxd_object_for_each(instance, it, class_root) {
        amxd_object_t *obj = amxc_container_of(it, amxd_object_t, it);
        qos_class_get_params(obj, &unconfig_info);
        if (unconfig_info.key > 0) {
            qos_nf_class_config(QOS_CMD_UNCONFIG, &unconfig_info);
            qos_policer_apply(QOS_CMD_UNCONFIG, 0, unconfig_info.key, unconfig_info.egress_intf);
        }
        status = amxd_object_get_value(cstring_t, obj, "Status", NULL);
        if (status != NULL && strcmp(status, "Enabled") == 0) {
            amxd_object_set_value(cstring_t, obj, "Status", "Disabled");
        }
    }

    /*
     * Phase 2: Collect all enabled classifications and sort by Order.
     * Lower Order value = higher priority = installed first.
     */

    amxd_object_for_each(instance, it2, class_root) {
        amxd_object_t *obj = amxc_container_of(it2, amxd_object_t, it);
        enable = amxd_object_get_value(bool, obj, "Enable", NULL);
        if (!enable) {
            continue;
        }
        if (n_entries < MAX_CLASS_ENTRIES) {
            entries[n_entries].obj = obj;
            entries[n_entries].order = amxd_object_get_value(uint32_t, obj, "Order", NULL);
            entries[n_entries].key = amxd_object_get_value(uint32_t, obj,
                                                            "X_BROADCOM_COM_ClassKey", NULL);
            n_entries++;
        } else {
            /*
             * MAX_CLASS_ENTRIES reached: this rule cannot be installed.
             * Log an explicit warning so the user has visibility into
             * rules that failed to take effect.
             */
            n_dropped++;
            SAH_TRACEZ_ERROR(ME, "Classification rule %s dropped: MAX_CLASS_ENTRIES (%d) reached",
                              amxd_object_get_path(obj, AMXD_OBJECT_INDEXED), MAX_CLASS_ENTRIES);
        }
    }

    if (n_dropped > 0) {
        SAH_TRACEZ_ERROR(ME, "%d enabled Classification rule(s) exceeded MAX_CLASS_ENTRIES (%d) "
                          "and were not installed", n_dropped, MAX_CLASS_ENTRIES);
    }

    /* Insertion sort by (order ASC, key ASC) */
    for (i = 1; i < n_entries; i++) {
        tmp = entries[i];
        j = i - 1;
        while (j >= 0 && (entries[j].order > tmp.order ||
               (entries[j].order == tmp.order && entries[j].key > tmp.key))) {
            entries[j + 1] = entries[j];
            j--;
        }
        entries[j + 1] = tmp;
    }

    for (i = 0; i < n_entries; i++) {
        qos_class_config_single(entries[i].obj);
    }

    /* Phase 3: Apply default policies */
    qos_nf_default_policies();

    /* Phase 4: Apply DefaultDSCPMark if configured */
    {
        amxd_object_t *qos_root;
        qos_root = amxd_dm_findf(s_dm, "QoS.");
        if (qos_root != NULL) {
            int32_t dscp;
            dscp = amxd_object_get_value(int32_t, qos_root,
                                          "DefaultDSCPMark", NULL);
            if (dscp != QOS_RESULT_NO_CHANGE) {
                qos_nf_default_dscp_mark(QOS_CMD_CONFIG, dscp);
            }
        }
    }

    /* Phase 5: Flush flow cache */
#ifdef SUPPORT_FCCTL
    qos_util_run_cmd("fcctl flush --silent");
#endif

    return QOS_SUCCESS;
}

/**
 * @brief Ambiorix ODL del-inst action callback for QoS.Classification.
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
amxd_status_t _class_action_del_inst(amxd_object_t *object,
                                     UNUSED amxd_param_t *param,
                                     UNUSED amxd_action_t reason,
                                     UNUSED const amxc_var_t *const args,
                                     UNUSED amxc_var_t *const retval,
                                     UNUSED void *priv)
{
    const char *path = amxd_object_get_path(object, AMXD_OBJECT_INDEXED);
    SAH_TRACEZ_INFO(ME, "_class_action_del_inst: path=%s", path ? path : "NULL");
    return amxd_status_ok;
}

/**
 * @brief Ambiorix ODL destroy action callback for QoS.Classification.
 *
 * Unconfigures the classification rules and associated policers from the netfilter layer.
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
amxd_status_t _class_action_destroy(amxd_object_t *object,
                                    UNUSED amxd_param_t *param,
                                    UNUSED amxd_action_t reason,
                                    UNUSED const amxc_var_t *const args,
                                    UNUSED amxc_var_t *const retval,
                                    UNUSED void *priv)
{
    qos_class_info_t info;
    const char *path = amxd_object_get_path(object, AMXD_OBJECT_INDEXED);

    SAH_TRACEZ_INFO(ME, "_class_action_destroy: path=%s", path ? path : "NULL");

    qos_class_get_params(object, &info);
    qos_nf_class_config(QOS_CMD_UNCONFIG, &info);
    if (info.key > 0) {
        qos_policer_apply(QOS_CMD_UNCONFIG, 0, info.key, info.egress_intf);
    }

    return amxd_status_ok;
}

/**
 * @brief Ambiorix event callback triggered when a new Classification instance is added.
 *
 * Reconfigures and resorts all rules to ensure correct sequential ordering of rules.
 *
 * @param sig_name Event signal name (unused).
 * @param data     Event payload.
 * @param priv     Private data pointer (unused).
 */
void _class_evt_instance_added(UNUSED const char *const sig_name,
                               const amxc_var_t *const data,
                               UNUSED void *const priv)
{
    const char *path = GETP_CHAR(data, "path");
    uint32_t index = GET_UINT32(data, "index");
    amxd_object_t *object;
    char inst_path[256];
    size_t len;

    SAH_TRACEZ_INFO(ME, "_class_evt_instance_added: path=%s, index=%u",
                    path ? path : "NULL", index);

    if (s_dm == NULL || path == NULL) {
        return;
    }

    len = strlen(path);
    if (len > 0 && path[len - 1] == '.' && (len < 2 || path[len - 2] < '0' || path[len - 2] > '9')) {
        snprintf(inst_path, sizeof(inst_path), "%s%u.", path, index);
    } else {
        snprintf(inst_path, sizeof(inst_path), "%s", path);
    }

    object = amxd_dm_findf(s_dm, "%s", inst_path);
    if (object == NULL) {
        return;
    }

    /* Apply initial configuration and ensure correct sorting order */
    qos_class_reconfig_all(NULL);
}

/**
 * @brief Ambiorix event callback triggered when a Classification instance is modified.
 *
 * Reconfigures and resorts all rules to ensure correct sequential ordering of rules.
 *
 * @param sig_name Event signal name (unused).
 * @param data     Event payload.
 * @param priv     Private data pointer (unused).
 */
void _class_evt_instance_changed(UNUSED const char *const sig_name,
                                 const amxc_var_t *const data,
                                 UNUSED void *const priv)
{
    const char *path = GETP_CHAR(data, "path");
    amxd_object_t *object;

    SAH_TRACEZ_INFO(ME, "_class_evt_instance_changed: path=%s", path ? path : "NULL");

    if (s_dm == NULL || path == NULL) {
        return;
    }

    object = amxd_dm_findf(s_dm, "%s", path);
    if (object == NULL) {
        return;
    }

    /*
     * Any parameter change may affect classification behavior or ordering.
     * Reconfig all classifications to maintain correct netfilter rule order
     * (Phase 1: unconfig all, Phase 2: sort by Order, Phase 3: reconfig,
     * Phase 4: default policies). This is required because Order changes
     * affect the position of ALL rules, not just the changed one.
     */
    qos_class_reconfig_all(NULL);
}

/**
 * @brief Ambiorix event callback triggered when global QoS parameters change (e.g., DefaultDSCPMark).
 *
 * Updates global DSCPMark rules and triggers full classification re-ordering.
 *
 * @param sig_name Event signal name (unused).
 * @param data     Event payload.
 * @param priv     Private data pointer (unused).
 */
void _qos_evt_changed(UNUSED const char *const sig_name,
                      const amxc_var_t *const data,
                      UNUSED void *const priv)
{
    const char *path = GETP_CHAR(data, "path");
    const amxc_var_t *params;
    amxd_object_t *qos_root;

    SAH_TRACEZ_INFO(ME, "_qos_evt_changed: path=%s", path ? path : "NULL");

    if (s_dm == NULL) {
        return;
    }

    params = GETP_ARG(data, "parameters");
    if (params != NULL && GETP_ARG(params, "DefaultDSCPMark") != NULL) {
        qos_root = amxd_dm_findf(s_dm, "QoS.");
        if (qos_root != NULL) {
            int32_t new_dscp;
            new_dscp = amxd_object_get_value(int32_t, qos_root,
                                              "DefaultDSCPMark", NULL);
            int32_t old_dscp = GETP_INT32(data, "parameters.DefaultDSCPMark.from");
            SAH_TRACEZ_INFO(ME, "DefaultDSCPMark changed from %d to %d", old_dscp, new_dscp);

            if (old_dscp != -1) {
                qos_nf_default_dscp_mark(QOS_CMD_UNCONFIG, old_dscp);
            }
            qos_class_reconfig_all(NULL);
        }
    }
}
