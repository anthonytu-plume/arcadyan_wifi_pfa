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
 * @file qos_utils.c
 * @brief Data model query, conversion, and general utility helper functions
 *
 * Merges general helper utilities and TR-181 interface path conversions.
 * Interface fullpath <-> ifname resolution is bus-based (amxb_get against
 * the TR-181 data model); if the Interface Stack / IP.Interface data model
 * is not yet ready, resolution fails (QOS_ERR_INTERFACE_NOT_FOUND / false).
 */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>
#include <amxp/amxp.h>
#include <amxd/amxd_types.h>
#include <amxd/amxd_dm.h>
#include <amxb/amxb.h>

#include "qos_utils.h"

#define ME "qos-utils"
#define QOS_LOG_FILE "/tmp/tr181-qos-brcm.log"

/**
 * @brief Returns the error message string corresponding to a QoS return code.
 *
 * @param err QoS return code.
 *
 * @return const char* Static error message string.
 */
const char *qos_strerror(qos_ret_t err)
{
    switch (err) {
    case QOS_SUCCESS:                       return "Success";
    case QOS_ERR_INVALID_PARAM:             return "Invalid parameter";
    case QOS_ERR_INVALID_INTERFACE:         return "Invalid interface";
    case QOS_ERR_INVALID_QUEUE_ID:          return "Invalid queue ID";
    case QOS_ERR_INVALID_CLASS_KEY:         return "Invalid classification key";
    case QOS_ERR_INVALID_ORDER:             return "Invalid order";
    case QOS_ERR_INTERFACE_NOT_UP:          return "Interface not up";
    case QOS_ERR_INTERFACE_NOT_FOUND:       return "Interface not found";
    case QOS_ERR_QUEUE_NOT_FOUND:           return "Queue not found";
    case QOS_ERR_QUEUE_NOT_ENABLED:         return "Queue not enabled";
    case QOS_ERR_POLICER_REFERENCED:        return "Policer is referenced";
    case QOS_ERR_QUEUE_REFERENCED:          return "Queue is referenced";
    case QOS_ERR_TMCTL_INIT_FAILED:         return "tmctl init failed";
    case QOS_ERR_TMCTL_QUEUE_FAILED:        return "tmctl queue config failed";
    case QOS_ERR_TMCTL_SHAPER_FAILED:       return "tmctl shaper config failed";
    case QOS_ERR_TMCTL_STATS_FAILED:        return "tmctl stats failed";
    case QOS_ERR_NETFILTER_FAILED:          return "Netfilter operation failed";
    case QOS_ERR_NFTABLES_FAILED:           return "nftables operation failed";
    case QOS_ERR_EBTABLES_FAILED:           return "ebtables operation failed";
    case QOS_ERR_IPTABLES_FAILED:           return "iptables operation failed";
    case QOS_ERR_OUT_OF_MEMORY:             return "Out of memory";
    case QOS_ERR_MAX_QUEUES_REACHED:        return "Max queues reached";
    case QOS_ERR_MAX_CLASSIFICATIONS_REACHED: return "Max classifications reached";
    case QOS_ERR_INTERNAL:                  return "Internal error";
    case QOS_ERR_NOT_SUPPORTED:             return "Not supported";
    default:                                return "Unknown error";
    }
}

/**
 * @brief Appends a formatted timestamped message to the local log file.
 *
 * @param fmt Formatted string.
 * @param ... Variable argument list.
 */
void qos_log(const char *fmt, ...)
{
    FILE *fp;
    time_t now;
    struct tm *tm_info;
    char time_buf[32];
    va_list args;

    fp = fopen(QOS_LOG_FILE, "a");
    if (fp) {
        now = time(NULL);
        tm_info = localtime(&now);
        strftime(time_buf, sizeof(time_buf), "%H:%M:%S", tm_info);

        fprintf(fp, "[%s] ", time_buf);
        va_start(args, fmt);
        vfprintf(fp, fmt, args);
        va_end(args);
        fprintf(fp, "\n");
        fclose(fp);
    }
}

/**
 * @brief Executes a shell command via system() and logs it.
 *
 * @param cmd The shell command string to execute.
 *
 * @return int Exit status code of the command, or -1 on failure.
 */
int qos_util_run_cmd(const char *cmd)
{
    if (cmd == NULL || cmd[0] == '\0') {
        qos_log("ERROR: qos_util_run_cmd called with empty command");
        return -1;
    }

    qos_log("Executing: %s", cmd);
    return system(cmd);
}

/**
 * @brief Resolves a TR-181 interface fullpath to the Linux ifname via amxb_get call.
 *
 * Try to resolve a TR-181 interface fullpath (e.g. "Ethernet.Interface.1.")
 * to the Linux ifname (e.g. "eth0") via an amxb_get call to the data model.
 *
 * @param fullpath  TR-181 path (e.g. "Device.Ethernet.Interface.1.").
 * @param ifname    Destination buffer to hold resolved ifname (e.g. "eth0").
 * @param size      Size of destination buffer.
 *
 * @return int 0 on success, or -1 if not resolvable.
 */
static int qos_util_bus_resolve_ifname(const char *fullpath,
                                       char *ifname, size_t size)
{
    amxb_bus_ctx_t *bus_ctx;
    amxc_var_t result;
    const char *name;
    char query[512];
    int ret = -1;

    amxc_var_init(&result);

    /*
     * The Linux interface name is published as the "Name" parameter
     * under each interface instance. Build a query path like:
     * "Ethernet.Interface.1." -> query "Name" param.
     */
    bus_ctx = amxb_be_who_has(fullpath);
    if (bus_ctx == NULL) {
        goto exit;
    }

    snprintf(query, sizeof(query), "%sName", fullpath);

    if (amxb_get(bus_ctx, query, 0, &result, 5) != 0) {
        goto exit;
    }

    name = GETP_CHAR(&result, "0.0.Name");
    if (name == NULL || name[0] == '\0') {
        goto exit;
    }

    strlcpy(ifname, name, size);
    ret = 0;

    exit:
    amxc_var_clean(&result);
    return ret;
}

/**
 * @brief Classifies a Linux interface name into its interface family.
 *
 * Single source of truth for interface-name-prefix based classification.
 * Shared by qos_tm_get_dev_type() (qos_tmctl.c), qos_util_is_xtm_interface(),
 * qos_util_is_pon_interface(), qos_util_is_shaper_capable_interface(), and
 * the "already an ifname" detection in qos_util_fullpath_to_ifname().
 *
 * @param ifname Interface name to classify.
 *
 * @return qos_if_family_t Resolved interface family, or QOS_IF_FAMILY_UNKNOWN
 *         if ifname is NULL or does not match any known prefix.
 */
qos_if_family_t qos_util_get_interface_family(const char *ifname)
{
    if (ifname == NULL) {
        return QOS_IF_FAMILY_UNKNOWN;
    }
    if (strncmp(ifname, "eth", 3) == 0) {
        return QOS_IF_FAMILY_ETH;
    }
    if (strncmp(ifname, "veip", 4) == 0 ||
        strncmp(ifname, "gpon", 4) == 0) {
        return QOS_IF_FAMILY_VEIP_GPON;
    }
    if (strncmp(ifname, "epon", 4) == 0) {
        return QOS_IF_FAMILY_EPON;
    }
    if (strncmp(ifname, "atm", 3) == 0 ||
        strncmp(ifname, "ptm", 3) == 0) {
        return QOS_IF_FAMILY_XTM;
    }
    if (strncmp(ifname, "wl", 2) == 0) {
        return QOS_IF_FAMILY_WLAN;
    }
    return QOS_IF_FAMILY_UNKNOWN;
}

/**
 * @brief Resolves a TR-181 interface fullpath to the Linux interface name.
 *
 * This function first checks if the input is already a Linux interface name,
 * and if not, queries the data model bus. If the bus query fails, this
 * returns QOS_ERR_INTERFACE_NOT_FOUND, since the Interface Stack / data
 * model is not ready to answer the query.
 *
 * @param fullpath  TR-181 interface path.
 * @param ifname    Destination buffer to hold resolved ifname.
 * @param size      Size of destination buffer.
 *
 * @return int QOS_SUCCESS on success, or error code on failure.
 */
int qos_util_fullpath_to_ifname(const char *fullpath, char *ifname, size_t size)
{
    char normalized_path[256];

    if (fullpath == NULL || ifname == NULL || size == 0) {
        return QOS_ERR_INVALID_PARAM;
    }

    if (strncmp(fullpath, "Device.", 7) == 0) {
        fullpath += 7;
    }

    /* Check if input is already an interface name (e.g., eth0, eth1) */
    if (qos_util_get_interface_family(fullpath) != QOS_IF_FAMILY_UNKNOWN) {
        /* Input is already an interface name, copy directly */
        strlcpy(ifname, fullpath, size);
        SAH_TRACEZ_INFO(ME, "Direct ifname: %s", ifname);
        return QOS_SUCCESS;
    }

    /* Normalize: ensure trailing dot */
    size_t len = strlen(fullpath);
    if (len > 0 && fullpath[len - 1] != '.') {
        snprintf(normalized_path, sizeof(normalized_path), "%s.", fullpath);
    } else {
        strlcpy(normalized_path, fullpath, sizeof(normalized_path));
    }

    if (qos_util_bus_resolve_ifname(normalized_path, ifname, size) == 0) {
        SAH_TRACEZ_INFO(ME, "Bus resolved: %s -> %s", normalized_path, ifname);
        return QOS_SUCCESS;
    }

    SAH_TRACEZ_WARNING(ME, "Cannot resolve fullpath: %s (Interface Stack not ready?)",
                        normalized_path);
    ifname[0] = '\0';
    return QOS_ERR_INTERFACE_NOT_FOUND;
}

/**
 * @brief Performs reverse mapping of a Linux interface name to TR-181 fullpath.
 *
 * Queries the Ethernet.Interface., ATM.Link., and PTM.Link. data model tables
 * via the bus, comparing each instance's "Name" parameter against ifname, and
 * returns the object path of the first match. If the Interface Stack / data
 * model is not yet ready, the lookup fails (QOS_ERR_INTERFACE_NOT_FOUND).
 *
 * @param ifname    Linux interface name (e.g. "eth0").
 * @param fullpath  Destination buffer to hold TR-181 path.
 * @param size      Size of destination buffer.
 *
 * @return int QOS_SUCCESS on success, or error code on failure.
 */
int qos_util_ifname_to_fullpath(const char *ifname, char *fullpath, size_t size)
{
    static const char *const tables[] = {
        "Ethernet.Interface.",
        "ATM.Link.",
        "PTM.Link.",
    };
    size_t i;

    if (ifname == NULL || fullpath == NULL || size == 0) {
        return QOS_ERR_INVALID_PARAM;
    }

    fullpath[0] = '\0';

    for (i = 0; i < sizeof(tables) / sizeof(tables[0]); i++) {
        amxb_bus_ctx_t *bus_ctx;
        amxc_var_t result;
        amxc_var_t *instances;
        bool found = false;

        bus_ctx = amxb_be_who_has(tables[i]);
        if (bus_ctx == NULL) {
            continue;
        }

        amxc_var_init(&result);

        if (amxb_get(bus_ctx, tables[i], 0, &result, 5) == 0) {
            instances = GETP_ARG(&result, "0");
            if (instances != NULL) {
                amxc_var_for_each(instance, instances) {
                    const char *name;
                    const char *key;

                    if (instance == NULL) {
                        continue;
                    }
                    name = GET_CHAR(instance, "Name");
                    if (name == NULL || strcmp(name, ifname) != 0) {
                        continue;
                    }
                    key = amxc_var_key(instance);
                    if (key != NULL && key[0] != '\0') {
                        strlcpy(fullpath, key, size);
                    } else {
                        strlcpy(fullpath, tables[i], size);
                    }
                    found = true;
                    break;
                }
            }
        }

        amxc_var_clean(&result);

        if (found) {
            SAH_TRACEZ_INFO(ME, "Bus reverse resolved: %s -> %s", ifname, fullpath);
            return QOS_SUCCESS;
        }
    }

    SAH_TRACEZ_WARNING(ME, "Cannot resolve fullpath for ifname: %s (Interface Stack not ready?)",
                        ifname);
    return QOS_ERR_INTERFACE_NOT_FOUND;
}

/**
 * @brief Checks if a given interface is an XTM (DSL) interface.
 *
 * @param ifname Interface name to check.
 *
 * @return true if ATM or PTM, false otherwise.
 */
bool qos_util_is_xtm_interface(const char *ifname)
{
    return qos_util_get_interface_family(ifname) == QOS_IF_FAMILY_XTM;
}

/**
 * @brief Checks if a given interface is a PON (Optical) interface.
 *
 * @param ifname Interface name to check.
 *
 * @return true if VEIP, GPON, or EPON, false otherwise.
 */
bool qos_util_is_pon_interface(const char *ifname)
{
    qos_if_family_t family = qos_util_get_interface_family(ifname);

    return (family == QOS_IF_FAMILY_VEIP_GPON || family == QOS_IF_FAMILY_EPON);
}

/**
 * @brief Checks if a given interface family supports the Port Shaper feature.
 *
 * Port Shaper is supported on Ethernet-like device families: native
 * Ethernet, plus VEIP/GPON (which qos_tm_get_dev_type() also maps to
 * TMCTL_DEV_ETH). Kept in sync with qos_tm_get_dev_type() so that Port
 * Shaper capability and TMCTL device-type classification never diverge.
 *
 * @param ifname Interface name to check.
 *
 * @return true if the interface family supports Port Shaper, false otherwise.
 */
bool qos_util_is_shaper_capable_interface(const char *ifname)
{
    qos_if_family_t family = qos_util_get_interface_family(ifname);

    return (family == QOS_IF_FAMILY_ETH || family == QOS_IF_FAMILY_VEIP_GPON);
}

/**
 * @brief Checks if a given interface is the WAN (upstream) interface.
 *
 * Queries the "IP.Interface." data model table for instances flagged with
 * X_BROADCOM_COM_Upstream == true, resolves the ifname referenced by each
 * instance's "LowerLayers" stack entry (reusing the same "Name" parameter
 * bus-query logic as qos_util_bus_resolve_ifname()), and compares it against
 * the given ifname.
 *
 * NOTE: This depends on the Interface Stack / NetDev module and the
 * IP.Interface data model being fully implemented. Until that infrastructure
 * is ready, the bus query below fails and this function returns false, with
 * a warning log recorded.
 *
 * @param ifname Interface name to check.
 *
 * @return true if ifname is the WAN (upstream) interface, false otherwise.
 */
bool qos_util_is_wan_interface(const char *ifname)
{
    amxb_bus_ctx_t *bus_ctx;
    amxc_var_t result;
    amxc_var_t *instances;
    bool is_wan = false;

    if (ifname == NULL) {
        return false;
    }

    bus_ctx = amxb_be_who_has("IP.Interface.");
    if (bus_ctx == NULL) {
        SAH_TRACEZ_WARNING(ME, "IP.Interface. bus context unavailable; "
                            "cannot resolve WAN status for %s (Interface Stack not ready?)",
                            ifname);
        return false;
    }

    amxc_var_init(&result);

    if (amxb_get(bus_ctx, "IP.Interface.", 0, &result, 5) != 0) {
        SAH_TRACEZ_WARNING(ME, "amxb_get(IP.Interface.) failed; "
                            "cannot resolve WAN status for %s (Interface Stack not ready?)",
                            ifname);
        goto exit;
    }

    instances = GETP_ARG(&result, "0");
    if (instances == NULL) {
        SAH_TRACEZ_WARNING(ME, "No IP.Interface instances found; "
                            "cannot resolve WAN status for %s", ifname);
        goto exit;
    }

    amxc_var_for_each(intf, instances) {
        bool upstream;
        const char *lower_layers;
        char lower_path[256];
        char lower_ifname[32];
        char *comma;

        if (intf == NULL) {
            continue;
        }

        upstream = GET_BOOL(intf, "X_BROADCOM_COM_Upstream");
        if (!upstream) {
            continue;
        }

        lower_layers = GET_CHAR(intf, "LowerLayers");
        if (lower_layers == NULL || lower_layers[0] == '\0') {
            continue;
        }

        strlcpy(lower_path, lower_layers, sizeof(lower_path));

        /* LowerLayers may list multiple comma-separated stack entries; only
         * the first entry (the immediately underlying layer) is needed here. */
        comma = strchr(lower_path, ',');
        if (comma != NULL) {
            *comma = '\0';
        }
        if (strncmp(lower_path, "Device.", 7) == 0) {
            memmove(lower_path, lower_path + 7, strlen(lower_path + 7) + 1);
        }

        if (qos_util_bus_resolve_ifname(lower_path, lower_ifname, sizeof(lower_ifname)) != 0) {
            continue;
        }

        if (strcmp(lower_ifname, ifname) == 0) {
            is_wan = true;
            break;
        }
    }

exit:
    amxc_var_clean(&result);
    return is_wan;
}

/**
 * @brief Queries the Linux socket flags to check if a network interface is up.
 *
 * @param ifname Interface name to check.
 *
 * @return true if interface is administratively UP, false otherwise.
 */
bool qos_util_is_interface_up(const char *ifname)
{
    int sockfd;
    struct ifreq ifr;

    if (ifname == NULL || ifname[0] == '\0') {
        return false;
    }

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        return false;
    }

    memset(&ifr, 0, sizeof(ifr));
    strlcpy(ifr.ifr_name, ifname, sizeof(ifr.ifr_name));

    if (ioctl(sockfd, SIOCGIFFLAGS, &ifr) < 0) {
        close(sockfd);
        return false;
    }

    close(sockfd);
    return (ifr.ifr_flags & IFF_UP) != 0;
}

/**
 * @brief Extracts the instance index from a TR-181 data model path.
 *
 * Parses path strings like "QoS.Queue.1." or "Device.QoS.Classification.2" and returns
 * the instance number (1 or 2).
 *
 * @param path Data model path string.
 *
 * @return uint32_t Resolved instance index, or 0 if not found.
 */
uint32_t qos_util_path_to_instance(const char *path)
{
    if (path == NULL || path[0] == '\0') {
        return 0;
    }
    int len = strlen(path);
    int end = len - 1;
    while (end >= 0 && (path[end] == '.' || path[end] < '0' || path[end] > '9')) {
        end--;
    }
    if (end < 0) {
        return 0;
    }
    int start = end;
    while (start >= 0 && path[start] >= '0' && path[start] <= '9') {
        start--;
    }
    start++;
    uint32_t inst = 0;
    for (int i = start; i <= end; i++) {
        inst = inst * 10 + (path[i] - '0');
    }
    return inst;
}
