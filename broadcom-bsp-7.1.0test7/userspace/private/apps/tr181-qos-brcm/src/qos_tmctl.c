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
 * @file qos_tmctl.c
 * @brief tmctl hardware abstraction wrapper
 *
 * Provides a clean abstraction over the tmctl library for queue
 * configuration, port shaper, and statistics.
 */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "qos_tmctl.h"
#include "qos_utils.h"
#include "qos_netfilter.h"

/* Prevent re-definition conflicts between Linux headers and bcmtypes.h */
#define _LINUX_IF_H

#ifdef SUPPORT_TMCTL
#include <tmctl_api.h>
#endif

#define ME "qos-tmctl"

/* Forward declaration */
static uint32_t qos_tm_calculate_qid(const qos_queue_info_t *info);

/*
 * Platform QoS level constants.
 * All platforms now support 8 levels (no legacy platforms).
 * MAX_QOS_LEVELS (qos_netfilter.h) is the single source of truth for this
 * value; the constants below derive from it so it only needs to change
 * in one place.
 */
#define QOS_ETH_LEVELS       MAX_QOS_LEVELS
#define QOS_ETHWAN_LEVELS    MAX_QOS_LEVELS

#define QOS_XTM_LEVELS       MAX_QOS_LEVELS
#define QOS_DEFAULT_QSIZE    (-1)
#define QOS_DEFAULT_NUM_Q    MAX_QOS_LEVELS

#ifdef SUPPORT_TMCTL

/**
 * @brief Resolves the tmctl_devType_e for a given interface name.
 *
 * Delegates the interface-name-prefix classification to the single shared
 * source of truth, qos_util_get_interface_family() (qos_utils.c), so this
 * mapping stays consistent with qos_util_is_xtm_interface(),
 * qos_util_is_pon_interface(), qos_util_is_shaper_capable_interface(), and
 * qos_shaper.c's Port Shaper capability check.
 *
 * @param ifname Network interface name.
 *
 * @return tmctl_devType_e Device type enum.
 */
static tmctl_devType_e qos_tm_get_dev_type(const char *ifname)
{
    qos_if_family_t family;

    if (ifname == NULL) {
        return TMCTL_DEV_NONE;
    }

    family = qos_util_get_interface_family(ifname);
    switch (family) {
    case QOS_IF_FAMILY_XTM:
        return TMCTL_DEV_XTM;
    case QOS_IF_FAMILY_EPON:
        return TMCTL_DEV_EPON;
    case QOS_IF_FAMILY_WLAN:
        return TMCTL_DEV_WLAN;
    case QOS_IF_FAMILY_ETH:
    case QOS_IF_FAMILY_VEIP_GPON:
    case QOS_IF_FAMILY_UNKNOWN:
    default:
        /* Unknown prefixes conservatively default to TMCTL_DEV_ETH. */
        return TMCTL_DEV_ETH;
    }
}

/**
 * @brief Populates the tmctl_if_t structure with the interface name.
 *
 * @param devType Device type enum.
 * @param if_p    Pointer to the tmctl_if_t struct to populate.
 * @param ifname  Interface name.
 */
static void qos_tm_fill_if(tmctl_devType_e devType, tmctl_if_t *if_p,
                            const char *ifname)
{
    memset(if_p, 0, sizeof(*if_p));
    switch (devType) {
    case TMCTL_DEV_XTM:
        if_p->xtmIf.ifname = ifname;
        break;
    default:
        if_p->ethIf.ifname = ifname;
        break;
    }
}

/**
 * @brief Maps TR-181 SchedulerAlgorithm string to tmctl_sched_e enum.
 *
 * @param algo Algorithm string (e.g. "WRR", "WFQ", or "SP").
 *
 * @return tmctl_sched_e Sched mode enum.
 */
static tmctl_sched_e qos_tm_get_sched_mode(const char *algo)
{
    if (algo == NULL) {
        return TMCTL_SCHED_SP;
    }
    if (strcmp(algo, "WRR") == 0) {
        return TMCTL_SCHED_WRR;
    }
    if (strcmp(algo, "WFQ") == 0) {
        return TMCTL_SCHED_WFQ;
    }
    return TMCTL_SCHED_SP;
}

#endif /* SUPPORT_TMCTL */

/**
 * @brief Initializes Traffic Management (TM) on the specified network interface port.
 *
 * This function registers the interface port with the Broadcom tmctl subsystem, setting
 * the default priority-to-queue mappings.
 *
 * @param l2ifname Egress layer 2 interface name (e.g. eth0, ptm0).
 *
 * @return int 0 on success, or non-zero on failure.
 */
int qos_tm_port_init(const char *l2ifname)
{
#ifdef SUPPORT_TMCTL
    tmctl_devType_e devType;
    tmctl_if_t intf;
    uint32_t cfgFlags;
    tmctl_ret_e ret;

    if (l2ifname == NULL) {
        return QOS_ERR_INVALID_PARAM;
    }

    devType = qos_tm_get_dev_type(l2ifname);
    qos_tm_fill_if(devType, &intf, l2ifname);

    cfgFlags = TMCTL_INIT_DEFAULT_QUEUES | TMCTL_QIDPRIO_MAP_Q7P7;

    SAH_TRACEZ_INFO(ME, "Port TM init: %s (devType=%d, cfgFlags=0x%x)",
                    l2ifname, (int)devType, cfgFlags);

    ret = tmctl_portTmInit(devType, &intf, cfgFlags, QOS_DEFAULT_NUM_Q);
    if (ret != TMCTL_SUCCESS) {
        SAH_TRACEZ_ERROR(ME, "tmctl_portTmInit failed: %s ret=%d",
                         l2ifname, (int)ret);
        return QOS_ERR_TMCTL_INIT_FAILED;
    }

    return QOS_SUCCESS;
#else
    if (l2ifname == NULL) {
        return QOS_ERR_INVALID_PARAM;
    }
    SAH_TRACEZ_INFO(ME, "Port TM init (stub): %s", l2ifname);
    return QOS_SUCCESS;
#endif
}

/**
 * @brief Un-initializes and releases Traffic Management (TM) on the specified network interface port.
 *
 * @param l2ifname Egress layer 2 interface name.
 *
 * @return int 0 on success, or non-zero on failure.
 */
int qos_tm_port_uninit(const char *l2ifname)
{
#ifdef SUPPORT_TMCTL
    tmctl_devType_e devType;
    tmctl_if_t intf;
    tmctl_ret_e ret;

    if (l2ifname == NULL) {
        return QOS_ERR_INVALID_PARAM;
    }

    devType = qos_tm_get_dev_type(l2ifname);
    qos_tm_fill_if(devType, &intf, l2ifname);

    SAH_TRACEZ_INFO(ME, "Port TM uninit: %s", l2ifname);

    ret = tmctl_portTmUninit(devType, &intf);
    if (ret != TMCTL_SUCCESS) {
        SAH_TRACEZ_ERROR(ME, "tmctl_portTmUninit failed: %s ret=%d",
                         l2ifname, (int)ret);
        return QOS_ERR_TMCTL_INIT_FAILED;
    }

    return QOS_SUCCESS;
#else
    if (l2ifname == NULL) {
        return QOS_ERR_INVALID_PARAM;
    }
    SAH_TRACEZ_INFO(ME, "Port TM uninit (stub): %s", l2ifname);
    return QOS_SUCCESS;
#endif
}

/**
 * @brief Configures or deletes a single Queue configuration in the Broadcom tmctl layer.
 *
 * This handles mapping parameters like scheduler algorithm, precedence/priority,
 * weight, and shaping rate/burst, then calls `tmctl_setQueueCfg` or `tmctl_delQueueCfg`.
 *
 * @param cmd  Command type (QOS_CMD_CONFIG or QOS_CMD_UNCONFIG).
 * @param info Pointer to the Queue parameters struct.
 *
 * @return int 0 on success, or non-zero on failure.
 */
int qos_tm_queue_config(qos_cmd_t cmd, const qos_queue_info_t *info)
{
#ifdef SUPPORT_TMCTL
    tmctl_devType_e devType;
    tmctl_if_t intf;
    tmctl_ret_e ret;

    if (info == NULL) {
        SAH_TRACEZ_ERROR(ME, "NULL queue info");
        return QOS_ERR_INVALID_PARAM;
    }

    if (info->intf_name[0] == '\0') {
        SAH_TRACEZ_ERROR(ME, "Empty interface name");
        return QOS_ERR_INVALID_INTERFACE;
    }

    devType = qos_tm_get_dev_type(info->intf_name);
    qos_tm_fill_if(devType, &intf, info->intf_name);

    if (cmd == QOS_CMD_CONFIG) {
        tmctl_queueCfg_t qcfg;
        tmctl_sched_e schedMode;
        uint32_t qid;
        int priority;

        memset(&qcfg, 0, sizeof(qcfg));
        schedMode = qos_tm_get_sched_mode(info->sched_algo);

        /* Map X_BROADCOM_COM_QueueId (1-8) to the 0-indexed hardware qid (0-7) */
        qid = qos_tm_calculate_qid(info);
        /* Map TR-181 precedence (1-8, 1 is highest) to Broadcom priority (0-7, 7 is highest) */
        priority = (info->precedence > 0 && info->precedence <= 8)
                   ? (8 - info->precedence) : 0;

        qcfg.qid = (int)qid;
        qcfg.priority = priority;
        qcfg.schedMode = schedMode;
        qcfg.weight = (int)info->weight;
        qcfg.qsize = QOS_DEFAULT_QSIZE;

        qcfg.shaper.shapingRate = (info->shaping_rate > 0) ? info->shaping_rate : 0;
        qcfg.shaper.shapingBurstSize = (info->shaping_rate > 0) ? (int)info->shaping_burst : 0;
        qcfg.shaper.minRate = (info->min_bit_rate > 0) ? info->min_bit_rate : 0;

        SAH_TRACEZ_INFO(ME, "Queue CONFIG: intf=%s qid=%d prio=%d algo=%s "
                        "rate=%d weight=%u x_brcm_qid=%u devType=%d",
                        info->intf_name, qcfg.qid, qcfg.priority,
                        info->sched_algo, info->shaping_rate,
                        info->weight, info->queue_id, (int)devType);

        ret = tmctl_setQueueCfg(devType, &intf, &qcfg);
        if (ret != TMCTL_SUCCESS) {
            SAH_TRACEZ_ERROR(ME, "tmctl_setQueueCfg failed: intf=%s qid=%d ret=%d",
                             info->intf_name, qcfg.qid, (int)ret);
            return QOS_ERR_TMCTL_QUEUE_FAILED;
        }
    } else {
        uint32_t qid;

        /* Use same qid calculation for unconfig */
        qid = qos_tm_calculate_qid(info);

        SAH_TRACEZ_INFO(ME, "Queue UNCONFIG: intf=%s qid=%u",
                        info->intf_name, qid);

        ret = tmctl_delQueueCfg(devType, &intf, (int)qid);
        if (ret != TMCTL_SUCCESS) {
            SAH_TRACEZ_ERROR(ME, "tmctl_delQueueCfg failed: intf=%s qid=%u ret=%d",
                             info->intf_name, qid, (int)ret);
            return QOS_ERR_TMCTL_QUEUE_FAILED;
        }
    }

    return QOS_SUCCESS;
#else
    if (info == NULL) {
        return QOS_ERR_INVALID_PARAM;
    }
    if (info->intf_name[0] == '\0') {
        return QOS_ERR_INVALID_INTERFACE;
    }
    if (cmd == QOS_CMD_CONFIG) {
        SAH_TRACEZ_INFO(ME, "Queue CONFIG (stub): intf=%s qid=%u prec=%u",
                        info->intf_name, info->queue_id, info->precedence);
    } else {
        SAH_TRACEZ_INFO(ME, "Queue UNCONFIG (stub): intf=%s qid=%u",
                        info->intf_name, info->queue_id);
    }
    return QOS_SUCCESS;
#endif
}

/**
 * @brief Configures port-level traffic shaping rate and burst size in tmctl.
 *
 * @param l2ifname    Egress interface name.
 * @param rate_kbps   Shaping rate in kbps (-1 to disable).
 * @param burst_bytes Shaping burst size in bytes.
 *
 * @return int 0 on success, or non-zero on failure.
 */
int qos_tm_port_shaper_config(const char *l2ifname,
                               int32_t rate_kbps,
                               uint32_t burst_bytes)
{
#ifdef SUPPORT_TMCTL
    tmctl_devType_e devType;
    tmctl_if_t intf;
    tmctl_shaper_t shaper;
    tmctl_ret_e ret;

    if (l2ifname == NULL) {
        return QOS_ERR_INVALID_PARAM;
    }

    devType = qos_tm_get_dev_type(l2ifname);
    qos_tm_fill_if(devType, &intf, l2ifname);

    memset(&shaper, 0, sizeof(shaper));
    shaper.shapingRate = (rate_kbps > 0) ? rate_kbps : 0;
    shaper.shapingBurstSize = (int)burst_bytes;
    shaper.minRate = 0;

    if (rate_kbps < 0) {
        SAH_TRACEZ_INFO(ME, "Port shaper DISABLE: %s", l2ifname);
    } else {
        SAH_TRACEZ_INFO(ME, "Port shaper CONFIG: %s rate=%d kbps burst=%u bytes",
                        l2ifname, rate_kbps, burst_bytes);
    }

    ret = tmctl_setPortShaper(devType, &intf, &shaper);
    if (ret != TMCTL_SUCCESS) {
        SAH_TRACEZ_ERROR(ME, "tmctl_setPortShaper failed: %s ret=%d",
                         l2ifname, (int)ret);
        return QOS_ERR_TMCTL_SHAPER_FAILED;
    }

    return QOS_SUCCESS;
#else
    if (l2ifname == NULL) {
        return QOS_ERR_INVALID_PARAM;
    }
    if (rate_kbps < 0) {
        SAH_TRACEZ_INFO(ME, "Port shaper DISABLE (stub): %s", l2ifname);
    } else {
        SAH_TRACEZ_INFO(ME, "Port shaper CONFIG (stub): %s rate=%d burst=%u",
                        l2ifname, rate_kbps, burst_bytes);
    }
    (void)burst_bytes;
    return QOS_SUCCESS;
#endif
}

/**
 * @brief Retrieves transmission, dropped, and occupancy statistics for a specific queue from tmctl.
 *
 * @param l2ifname Egress interface name.
 * @param queue_id Queue identifier.
 * @param stats    Pointer to the stats structure to populate.
 *
 * @return int 0 on success, or non-zero on failure.
 */
int qos_tm_get_queue_stats(const char *l2ifname,
                            uint32_t queue_id,
                            qos_queue_stats_t *stats)
{
#ifdef SUPPORT_TMCTL
    tmctl_devType_e devType;
    tmctl_if_t intf;
    tmctl_queueStats_t tmStats;
    tmctl_ret_e ret;

    if (l2ifname == NULL || stats == NULL) {
        return QOS_ERR_INVALID_PARAM;
    }

    memset(stats, 0, sizeof(*stats));

    devType = qos_tm_get_dev_type(l2ifname);
    qos_tm_fill_if(devType, &intf, l2ifname);

    ret = tmctl_getQueueStats(devType, &intf, (int)queue_id, &tmStats);
    if (ret != TMCTL_SUCCESS) {
        SAH_TRACEZ_ERROR(ME, "tmctl_getQueueStats failed: %s qid=%u ret=%d",
                         l2ifname, queue_id, (int)ret);
        return QOS_ERR_TMCTL_STATS_FAILED;
    }

    stats->output_packets  = (tmStats.txPackets      == TMCTL_COUNTER_NOT_AVAIL) ? 0 : tmStats.txPackets;
    stats->output_bytes    = (tmStats.txBytes        == TMCTL_COUNTER_NOT_AVAIL) ? 0 : tmStats.txBytes;
    stats->dropped_packets = (tmStats.droppedPackets == TMCTL_COUNTER_NOT_AVAIL) ? 0 : tmStats.droppedPackets;
    stats->dropped_bytes   = (tmStats.droppedBytes   == TMCTL_COUNTER_NOT_AVAIL) ? 0 : tmStats.droppedBytes;

    return QOS_SUCCESS;
#else
    if (l2ifname == NULL || stats == NULL) {
        return QOS_ERR_INVALID_PARAM;
    }
    memset(stats, 0, sizeof(*stats));
    SAH_TRACEZ_INFO(ME, "Queue stats (stub): intf=%s qid=%u", l2ifname, queue_id);
    return QOS_SUCCESS;
#endif
}

/**
 * @brief Internal helper to calculate standard Broadcom queue ID mapping.
 *
 * Translates X_BROADCOM_COM_QueueId (1-8) to actual 0-indexed hardware queue ID (0-7).
 *
 * @param info Pointer to queue parameters.
 *
 * @return uint32_t Calculated 0-indexed queue ID.
 */
static uint32_t qos_tm_calculate_qid(const qos_queue_info_t *info)
{
    uint32_t queue_id = info->queue_id;  /* This is X_BROADCOM_COM_QueueId */
    uint32_t qid = (queue_id > 0) ? (queue_id - 1) : 0;

    SAH_TRACEZ_INFO(ME, "QID calc: intf=%s queue_id=%u -> qid=%u",
                    info->intf_name, queue_id, qid);

    return qid;
}

/**
 * @brief Resolves physical queue ID and returns the socket mark value.
 *
 * Encodes DSL Latency, PTM priority, and physical queue ID into an XTM-specific or
 * standard queue mark used for packet classification and egress routing.
 *
 * @param intf_name    Egress interface name.
 * @param queue_id     Queue reference ID (X_BROADCOM_COM_QueueId).
 * @param precedence   TR-181 Precedence.
 * @param sched_algo   Scheduling algorithm.
 * @param dsl_lat      DSL latency path (0: fast, 1: interleave).
 * @param ptm_priority PTM priority path.
 *
 * @return uint32_t Formatted socket mark value.
 */
uint32_t qos_tm_get_qid_mark(const char *intf_name,
                               uint32_t queue_id,
                               uint32_t precedence,
                               const char *sched_algo,
                               int32_t dsl_lat,
                               int32_t ptm_priority)
{
    uint32_t qid = 0;
    uint32_t dsl_latency = 0;
    uint32_t ptm_prio = 0;
    uint32_t qid_mark = 0;

    if (intf_name == NULL) {
        return 0;
    }

    /* Create temporary info structure for qid calculation */
    qos_queue_info_t temp_info = {0};
    strlcpy(temp_info.intf_name, intf_name, sizeof(temp_info.intf_name));
    temp_info.queue_id = queue_id;  /* This is X_BROADCOM_COM_QueueId */
    temp_info.precedence = precedence;
    if (sched_algo) {
        strlcpy(temp_info.sched_algo, sched_algo, sizeof(temp_info.sched_algo));
    } else {
        strlcpy(temp_info.sched_algo, "SP", sizeof(temp_info.sched_algo));
    }

    qid = qos_tm_calculate_qid(&temp_info);

    /* Apply XTM-specific bit field encoding for qid mark */
    if (strncmp(intf_name, "atm", 3) == 0 ||
        strncmp(intf_name, "ptm", 3) == 0) {
        if (ptm_priority == 1) {
            ptm_prio = 1;
        }
        if (dsl_lat == 1) {
            dsl_latency = 1;
        }
        
        /* qid mark bit fields:
         *   ATM- dslLatency(bit4), qid(bit3-0)
         *   PTM- dslLatency(bit4), ptmPriority(bit3), qid(bit2-0)
         */
        qid_mark = ((dsl_latency << 4) | (ptm_prio << 3) | (qid & 0xf)) & 0x1f;
    } else {
        qid_mark = qid;
    }

    return qid_mark;
}
