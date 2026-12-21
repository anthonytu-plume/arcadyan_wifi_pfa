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

#ifndef __QOS_UTILS_H__
#define __QOS_UTILS_H__

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

typedef enum {
    QOS_SUCCESS = 0,

    QOS_ERR_INVALID_PARAM = -1,
    QOS_ERR_INVALID_INTERFACE = -2,
    QOS_ERR_INVALID_QUEUE_ID = -3,
    QOS_ERR_INVALID_CLASS_KEY = -4,
    QOS_ERR_INVALID_ORDER = -5,

    QOS_ERR_INTERFACE_NOT_UP = -100,
    QOS_ERR_INTERFACE_NOT_FOUND = -101,
    QOS_ERR_QUEUE_NOT_FOUND = -102,
    QOS_ERR_QUEUE_NOT_ENABLED = -103,
    QOS_ERR_POLICER_REFERENCED = -104,
    QOS_ERR_QUEUE_REFERENCED = -105,

    QOS_ERR_TMCTL_INIT_FAILED = -200,
    QOS_ERR_TMCTL_QUEUE_FAILED = -201,
    QOS_ERR_TMCTL_SHAPER_FAILED = -202,
    QOS_ERR_TMCTL_STATS_FAILED = -203,

    QOS_ERR_NETFILTER_FAILED = -300,
    QOS_ERR_NFTABLES_FAILED = -301,
    QOS_ERR_EBTABLES_FAILED = -302,
    QOS_ERR_IPTABLES_FAILED = -303,

    QOS_ERR_OUT_OF_MEMORY = -400,
    QOS_ERR_MAX_QUEUES_REACHED = -401,
    QOS_ERR_MAX_CLASSIFICATIONS_REACHED = -402,

    QOS_ERR_INTERNAL = -500,
    QOS_ERR_NOT_SUPPORTED = -501
} qos_ret_t;

typedef enum {
    QOS_CMD_CONFIG,
    QOS_CMD_UNCONFIG
} qos_cmd_t;

/*
 * Single source of truth for interface-name-prefix based classification.
 * Shared by qos_tm_get_dev_type() (qos_tmctl.c), qos_util_is_xtm_interface(),
 * qos_util_is_pon_interface(), qos_util_is_shaper_capable_interface(), and
 * qos_util_fullpath_to_ifname()'s "already an ifname" detection, so the
 * interface prefix list is maintained in exactly one place.
 */
typedef enum {
    QOS_IF_FAMILY_UNKNOWN = 0,
    QOS_IF_FAMILY_ETH,
    QOS_IF_FAMILY_VEIP_GPON,
    QOS_IF_FAMILY_EPON,
    QOS_IF_FAMILY_XTM,
    QOS_IF_FAMILY_WLAN
} qos_if_family_t;

const char *qos_strerror(qos_ret_t err);

void qos_log(const char *fmt, ...);

int qos_util_run_cmd(const char *cmd);

/*
 * Temporary workaround: syslog is not available yet, so we redirect
 * SAH_TRACEZ_INFO/SAH_TRACEZ_ERROR to qos_log.
 * TODO: Remove this section when syslog becomes available,
 *       and use <debug/sahtrace.h> directly.
 */
#ifdef SAH_TRACEZ_INFO
#undef SAH_TRACEZ_INFO
#endif
#ifdef SAH_TRACEZ_ERROR
#undef SAH_TRACEZ_ERROR
#endif
#ifdef SAH_TRACEZ_WARNING
#undef SAH_TRACEZ_WARNING
#endif

#define SAH_TRACEZ_INFO(zone, fmt, ...)    qos_log("[%-10s] " fmt, zone, ##__VA_ARGS__)
#define SAH_TRACEZ_ERROR(zone, fmt, ...)   qos_log("[%-10s] ERROR: " fmt, zone, ##__VA_ARGS__)
#define SAH_TRACEZ_WARNING(zone, fmt, ...) qos_log("[%-10s] WARNING: " fmt, zone, ##__VA_ARGS__)

int qos_util_fullpath_to_ifname(const char *fullpath, char *ifname, size_t size);
int qos_util_ifname_to_fullpath(const char *ifname, char *fullpath, size_t size);
qos_if_family_t qos_util_get_interface_family(const char *ifname);
bool qos_util_is_xtm_interface(const char *ifname);
bool qos_util_is_pon_interface(const char *ifname);
bool qos_util_is_shaper_capable_interface(const char *ifname);
bool qos_util_is_wan_interface(const char *ifname);
bool qos_util_is_interface_up(const char *ifname);
uint32_t qos_util_path_to_instance(const char *path);

#endif /* __QOS_UTILS_H__ */
