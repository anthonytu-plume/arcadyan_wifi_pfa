/*
* <:copyright-BRCM:2024:proprietary:gpon
* 
*    Copyright (c) 2024 Broadcom 
*    All Rights Reserved
* 
*  This program is the proprietary software of Broadcom and/or its
*  licensors, and may only be used, duplicated, modified or distributed pursuant
*  to the terms and conditions of a separate, written license agreement executed
*  between you and Broadcom (an "Authorized License").  Except as set forth in
*  an Authorized License, Broadcom grants no license (express or implied), right
*  to use, or waiver of any kind with respect to the Software, and Broadcom
*  expressly reserves all rights in and to the Software and all intellectual
*  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
* 
*  Except as expressly set forth in the Authorized License,
* 
*  1. This program, including its structure, sequence and organization,
*     constitutes the valuable trade secrets of Broadcom, and you shall use
*     all reasonable efforts to protect the confidentiality thereof, and to
*     use this information only in connection with your use of Broadcom
*     integrated circuit products.
* 
*  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*     PERFORMANCE OF THE SOFTWARE.
* 
*  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*     LIMITED REMEDY.
* :>
*/
/**
 * @file pon_pwm_ws_mon.c
 * @brief Generic X/GPON PWM Sleep Monitoring API
 * @date 2024-05-01
 */

#include <net/genetlink.h>
#include <bdmf_system.h>
#include <bdmf_dev.h>
#include <linux/time64.h>
#include "wan_drv.h"
#include "pon_sm_common.h"
#include "pon_pwm_ws_mon.h"
#include "nl_pon_burst_policy.h"
#include "rdpa_api.h"

/***************** T Y P E S  D E F I N I T I O N S ***************/
#ifdef BDMF_TRACE_DBG
#undef BDMF_TRACE_DBG
#endif
#define BDMF_TRACE_DBG printk

#define GPON_ROOT                                   "gpondef"

#define PON_PWM_WS_MONITOR_START                    BDMF_TRUE
#define PON_PWM_WS_MONITOR_STOP                     BDMF_FALSE

#define PON_APP_PID_NO_SUBSCRIPTION                 0

/**/
typedef struct 
{
    /* The Pon PWM state at the begining of the monitoring round */
    BCM_Ploam_Pwm_States start_state;
    /* Timestamp at the begining of the monitoring round */
    uint64_t start_ts_us;
    /* Previous Tx Packet discard counter */ 
    uint32_t tx_packets_discard;
    /* Previous Tx bytes counter */
    uint32_t tx_bytes;
} ws_stats_t;
/**/
typedef struct
{
    /* Number of samples higher than last_occupancy sample */
    uint32_t nb_samples_count;
    /* Multidute of the last tx sample to compare with*/
    uint64_t last_occupancy;
} pon_trf_burst_stats_t;
/**/
typedef struct 
{
    pon_trf_burst_stats_t trf_burst_stats;
    bdmf_boolean is_us;
} pon_gem_entry_t;
/**/
typedef struct 
{
    /* Max number of samples higher than last_sample sample allowed */
    uint32_t max_nb_samples;
    /* Burst Threshholder in Bps*/
    uint32_t rate_treshold_bps;
    /* Interval between two consecutive rate samples */
    uint32_t sampling_interval_usec;
} ws_mon_cfg_t;
/**/
typedef struct 
{
    /* Monitoring Application pid */
    uint64_t app_pid; 
    /* Watchful Sleep Monitoring Timer Id */
    bdmf_timer_t *timer_id;
    /* Pointer to active (n/gpon) gems table */
    pon_gem_entry_t *gems_table;
    /**/
    uint32_t gems_table_length;
    /* Monitor contfiguration */
    ws_mon_cfg_t cfg;
    /* Monitor statistics */
    ws_stats_t stats;
    /* Flag to track if the PON stack is initialized and ready to process netlink messages */
    bdmf_boolean initialized;
} ws_mon_gd_t;

/************* F O R W A R D  D E C L A R A T I O N S *************/
static int              netlink_handle_request      (struct sk_buff *skb, struct genl_info* info);
static bdmf_boolean     init_gems_flow_table        (void);
static int              netlink_reply               (const nl_gburst_request_type_t request);
static bdmf_boolean     is_traffic_burst_expected   (void);
static bdmf_boolean     analyse_queue_occupancy     (uint64_t queue_occupancy, pon_trf_burst_stats_t *trf_burst_stats);
static bdmf_boolean     get_check_gem_stats         (ws_stats_t *stats, bdmf_boolean is_check_occupancy);
static void             set_start_ws_mon_data_cb    (const BCM_Ploam_Pwm_States state, const uint64_t ts_us);

/********************** S T A T I C  D A T A **********************/
static ws_mon_gd_t ws_gdata = {
    .app_pid = PON_APP_PID_NO_SUBSCRIPTION,
    .timer_id = NULL,
    .gems_table = NULL,
    .initialized = BDMF_FALSE,
    .cfg = 
    {
        .max_nb_samples = PON_WS_MON_UNASSIGNED_VALUE,
        .rate_treshold_bps = PON_WS_MON_UNASSIGNED_VALUE,
        .sampling_interval_usec = PON_WS_MON_UNASSIGNED_VALUE,
    }
};

static const struct genl_multicast_group genl_burst_mcgrps[] = {
	[0] = { .name = GENL_BURST_MCGRP0_NAME, }
};

static const struct genl_ops genl_burst_ops[] = {
    {
        .cmd = GENL_BURST_C_MSG,
        .policy = genl_burst_policy,
        .doit = netlink_handle_request,
        .dumpit = NULL,
        .flags = GENL_ADMIN_PERM,
    },
};

static struct genl_family genl_burst_family = {
    .name = GENL_BURST_FAMILY_NAME,
    .version = 1,
    .maxattr = GENL_BURST_ATTR_MAX,
    .netnsok = false,
    .module = THIS_MODULE,
    .ops = genl_burst_ops,
    .n_ops = ARRAY_SIZE(genl_burst_ops),
    .mcgrps = genl_burst_mcgrps,
    .n_mcgrps = ARRAY_SIZE(genl_burst_mcgrps),
};

/**************** I N L I N E  F U N C T I O N S ******************/

/******************************** A P I ***************************/
/**
 * @brief 
 * @param max_nb_samples 
 * @param rate_treshold_bps 
 * @param sampling_interval_usec 
 */
void ws_us_mon_params_set (const uint32_t rate_treshold_bps ,const uint32_t max_nb_samples, const uint32_t sampling_interval_usec)
{
    ws_gdata.cfg.max_nb_samples = max_nb_samples;
    ws_gdata.cfg.rate_treshold_bps = rate_treshold_bps;
    ws_gdata.cfg.sampling_interval_usec = sampling_interval_usec;
}
/**
 * @brief 
 * @param max_nb_samples 
 * @param rate_treshold_bps 
 * @param sampling_interval_usec 
 */
void ws_us_mon_params_get (uint32_t *rate_treshold_bps ,uint32_t *max_nb_samples, uint32_t *sampling_interval_usec)
{
    *rate_treshold_bps =      ws_gdata.cfg.rate_treshold_bps;
    *max_nb_samples =         ws_gdata.cfg.max_nb_samples;
    *sampling_interval_usec = ws_gdata.cfg.sampling_interval_usec;
}
/**
 * @brief called when WSleep monitor timer is expired
 * @param params 
 */
void ws_us_mon_timer_callback(bdmf_timer_t *timer __attribute__ ((unused)), unsigned long params __attribute__ ((unused)))
{
    if (unlikely(PON_APP_PID_NO_SUBSCRIPTION != ws_gdata.app_pid))
    {
        if (BDMF_FALSE == is_traffic_burst_expected())
        {
            api_pwm_ws_mon_start();
        }
        else
        {
            netlink_reply(_NRT_UNSUBSCRIBE);
            api_pwm_ws_mon_abort();
        }
    }
}
/**
 * @brief Registers generic netlink family for PON Sleep monitoring (called at module init)
 * @return int 0 on success, error code otherwise
 */
int ws_us_mon_netlink_register(void)
{
    return genl_register_family(&genl_burst_family);
}
/**
 * @brief Sets up GPON Sleep monitoring parameters and marks module as initialized
 * @param timer_id Pointer to timer structure
 * @return int 0 on success, error code otherwise
 */
int ws_us_mon_netlink_register_notifier(bdmf_timer_t *timer_id)
{
    ws_gdata.timer_id = timer_id;
    if ((PON_WS_MON_UNASSIGNED_VALUE == ws_gdata.cfg.rate_treshold_bps) || 
        (PON_WS_MON_UNASSIGNED_VALUE == ws_gdata.cfg.max_nb_samples)    || 
        (PON_WS_MON_UNASSIGNED_VALUE == ws_gdata.cfg.sampling_interval_usec))
    {
        pon_mon_params_default_get(&ws_gdata.cfg.rate_treshold_bps, &ws_gdata.cfg.max_nb_samples, &ws_gdata.cfg.sampling_interval_usec);
    }

    /* Mark module as initialized and ready to process netlink messages */
    ws_gdata.initialized = BDMF_TRUE;

    return 0;
}
/**
 * @brief 
 * @return int 
 */
int  ws_us_mon_netlink_unregister_notifier(void)
{
    ws_gdata.app_pid = PON_APP_PID_NO_SUBSCRIPTION;
    ws_gdata.initialized = BDMF_FALSE;
    if (NULL != ws_gdata.gems_table)
    {
        kfree(ws_gdata.gems_table);
        ws_gdata.gems_table = NULL;
    }
    /* Unregister the family */
    return genl_unregister_family(&genl_burst_family);
}

/**************************** H E L P E R S ***********************/
/**
 * @brief 
 * @return bdmf_boolean 
 */
static bdmf_boolean is_traffic_burst_expected(void) 
{
    bdmf_boolean ret = BDMF_FALSE;
    ws_stats_t stats = {0};

    if (BDMF_TRUE == get_check_gem_stats(&stats, BDMF_TRUE))
    {
        uint64_t rate_bps, real_sleep_us;

        stats.tx_bytes = ROLL_OVER_DIFF_U32(stats.tx_bytes, ws_gdata.stats.tx_bytes);
        stats.tx_packets_discard = ROLL_OVER_DIFF_U32(stats.tx_packets_discard, ws_gdata.stats.tx_packets_discard);
        real_sleep_us = ROLL_OVER_DIFF_U64(get_wan_time_stamp_us(), ws_gdata.stats.start_ts_us);
        rate_bps = div_u64(((uint64_t)stats.tx_bytes) * USEC_PER_SEC, likely(real_sleep_us) ? real_sleep_us : 1);

        if ((0 != stats.tx_packets_discard) || 
            (rate_bps >= ws_gdata.cfg.rate_treshold_bps))
        {
            ret = BDMF_TRUE;
            BDMF_TRACE_DBG("RATE: %llu, sample: %u, idle mon time us %llu, discarded Tx packets %u, state: %s\n", 
                rate_bps, stats.tx_bytes, real_sleep_us, stats.tx_packets_discard, 
                (PON_PWM_STATE_LOW_POWER == ws_gdata.stats.start_state) ? "tolowpower" : "taware");
        }
    }
    else
    {
        BDMF_TRACE_DBG("Burst is expected");
        ret = BDMF_TRUE;
    }

    return ret;
}
/**
 * @brief Free previous gems table, allocate and set a new (updated) one
 * @return bdmf_boolean 
 */
static bdmf_boolean init_gems_flow_table(void)
{
    bdmf_object_handle gem = NULL;
    uint32_t gem_cnt = 0;

    /* Free previous table allocation */
    if (NULL != ws_gdata.gems_table)
    {
        kfree(ws_gdata.gems_table);
        ws_gdata.gems_table = NULL;
    }
    ws_gdata.gems_table_length = 0;

    /* Count all gems */
    for (gem_cnt = 0; 
            NULL != (gem = bdmf_get_next(rdpa_gem_drv(), gem, NULL)); 
                gem_cnt++)
        ;

    if (NULL != gem)
    {
        bdmf_put(gem);
        gem = NULL;
    }

    /* Allocate and populate */
    if (0 != gem_cnt)
    {
        if (NULL != (ws_gdata.gems_table = kzalloc(gem_cnt * sizeof(pon_gem_entry_t), GFP_ATOMIC)))
        {
            uint32_t gem_id;
            rdpa_gem_flow_us_cfg_t gem_us_cfg;

            ws_gdata.gems_table_length = gem_cnt;
            for (gem_id = 0 ;
                    (gem_id < ws_gdata.gems_table_length) && (NULL != (gem = bdmf_get_next(rdpa_gem_drv(), gem, NULL))); 
                        gem_id++)
            {
                ws_gdata.gems_table[gem_id].is_us = (0 >= rdpa_gem_us_cfg_get(gem, &gem_us_cfg)) && 
                                                    (NULL != gem_us_cfg.tcont);
            }

            if (NULL != gem)
            {
                bdmf_put(gem);
            }
        }
    }

    return (NULL != ws_gdata.gems_table);
}
/**
 * @brief 
 * @param request 
 * @return int 
 */
static int netlink_reply(const nl_gburst_request_type_t request)
{
    void *hdr;
    int res = 0, flags = GFP_NOWAIT;
 
    struct sk_buff *skb = genlmsg_new(NLMSG_DEFAULT_SIZE, flags);
    if (!skb)
    {
        BDMF_TRACE_ERR("Failed to alloc. SKB.\n");
        return -1;
    }
    hdr = genlmsg_put(skb, 0, 0, &genl_burst_family, flags, (_NRT_UNSUBSCRIBE == request) ? GENL_BURST_C_MSG : GENL_BURST_C_STATS);
    if (!hdr)
    {
        BDMF_TRACE_ERR("Unknown error!\n");
        goto nlmsg_fail;
    }
    if (_NRT_UNSUBSCRIBE == request) 
    {
        res = nla_put_string(skb, GENL_BURST_ATTR_MSG, (char [GENL_BURST_ATTR_MSG_MAX]){0});
    }
    if (res)
    {
        BDMF_TRACE_ERR("err %d\n", res);
        goto nlmsg_fail;
    }
    genlmsg_end(skb, hdr);
    res = genlmsg_multicast(&genl_burst_family, skb, 0, 0, flags);
    if (res && -ESRCH != res)
    {
        BDMF_TRACE_ERR("Failed to genlmsg_multicast\n");
    }
    return 0;
nlmsg_fail:
    genlmsg_cancel(skb, hdr);
    nlmsg_free(skb);
    return -1;
}
/**
 * @brief Get the check gem stats object
 * @param us_port_tx_bytes 
 * @param is_check_occupancy 
 * @return bdmf_boolean 
 */
static bdmf_boolean get_check_gem_stats(ws_stats_t *stats, bdmf_boolean is_check_occupancy)
{
    /**
     * @brief Get the next gem stat object and promote to the next gem
     * @param gem
     * @param gem_stat
     * @param rc
     * @return bdmf_boolean
     */
    bdmf_boolean get_next_gem_stat(bdmf_object_handle *gem, rdpa_gem_stat_t *gem_stat, bdmf_boolean rc)
    {
        return (BDMF_TRUE == rc) &&
               (NULL != (*gem = bdmf_get_next(rdpa_gem_drv(), *gem, NULL))) &&
               (0 == rdpa_gem_stat_get(*gem, gem_stat));
    }
    /**
     * @brief 
     * @param stats 
     * @param is_check_occupancy 
     * @param gem_stat 
     * @param gem_id 
     * @return bdmf_boolean 
     */
    bdmf_boolean sum_check_gem_queue_stats(ws_stats_t *stats, const rdpa_gem_stat_t *gem_stat, const bdmf_boolean is_check_occupancy, const uint32_t gem_id)
    {
        bdmf_boolean rc = BDMF_TRUE;

        stats->tx_bytes += (uint32_t)gem_stat->tx_bytes;
        stats->tx_packets_discard += gem_stat->tx_packets_discard;

        if ((BDMF_TRUE == is_check_occupancy) &&
            (gem_id < ws_gdata.gems_table_length) && 
            (BDMF_TRUE == ws_gdata.gems_table[gem_id].is_us))
        {
            rc = analyse_queue_occupancy((uint64_t)gem_stat->tx_bytes, &ws_gdata.gems_table[gem_id].trf_burst_stats);
        }

        return rc;
    }

    bdmf_boolean rc = BDMF_TRUE;
    rdpa_gem_stat_t gem_stat = {0};
    bdmf_object_handle gem = NULL;
    uint32_t gem_id = 0;

    for (stats->tx_bytes = 0, stats->tx_packets_discard = 0, gem = NULL;
            (BDMF_TRUE == get_next_gem_stat(&gem, &gem_stat, rc));
                rc = sum_check_gem_queue_stats(stats, &gem_stat, is_check_occupancy, gem_id), gem_id++)
        ;

    if (NULL != gem)
    {
        bdmf_put(gem);
    }

    return rc;
}
/**
 * @brief Set the start mon data callback object
 * @param state 
 * @param ts_us 
 */
static void set_start_ws_mon_data_cb(const BCM_Ploam_Pwm_States state, const uint64_t ts_us)
{
    ws_gdata.stats.start_state = state;
    ws_gdata.stats.start_ts_us = ts_us;
    get_check_gem_stats(&ws_gdata.stats, BDMF_FALSE);
}
/**
 * @brief netlink un/subscription to GPON Sleep mode monitoring method or read gpon pwm params
 * @param skb 
 * @param info 
 * @return int 
 */
static int netlink_handle_request(struct sk_buff *skb, struct genl_info* info)
{
    int rc = -1;

    /* Ignore messages if PON stack is not initialized yet */
    if (BDMF_FALSE == ws_gdata.initialized)
    {
        BDMF_TRACE_DBG("PON stack not initialized, ignoring netlink message\n");
        return -EAGAIN;
    }

    /* Subscribe */
    if (PON_APP_PID_NO_SUBSCRIPTION == ws_gdata.app_pid && 
        info && info->nlhdr &&
        NETLINK_UNSUBSCRIBE_BURST_PID != info->nlhdr->nlmsg_pid)
    {
        if (BDMF_TRUE == init_gems_flow_table())
        {
            api_pwm_set_tx_mon_data(ws_gdata.timer_id,
                                    &ws_gdata.cfg.sampling_interval_usec,
                                    set_start_ws_mon_data_cb);
            ws_gdata.app_pid = info->nlhdr->nlmsg_pid;
            rc = 0;
        }

    }
    else if ((NULL != info) && (NULL != info->attrs[GENL_BURST_ATTR_GET_PRMS]) && 
             (0 != nla_get_u8(info->attrs[GENL_BURST_ATTR_GET_PRMS]))) /* get params request*/
    {
        rc = netlink_reply(_NRT_GET_PARAMS);
    } 
    else /* Unsubscribe command is received from a subscriber */
    {
        ws_gdata.app_pid = PON_APP_PID_NO_SUBSCRIPTION;
        api_pwm_ws_mon_abort();
    }

    return rc;
}
/**
 * @brief analyzes current queue occupancy against last nb_samples_count samples to discover upstream climbing tendency
 * @param queue_occupancy 
 * @param trf_burst_stats 
 * @return bdmf_boolean BDMF_TRUE climbing tendency is not discovered, BDMF_FALSE otherwise
 */
static bdmf_boolean analyse_queue_occupancy(uint64_t queue_occupancy, pon_trf_burst_stats_t *trf_burst_stats)
{
    bdmf_boolean rc = BDMF_TRUE;

    /* TODO: consider using hysteresis +/ avg of nb_samples_count + 1 samples */
    if (trf_burst_stats->last_occupancy < queue_occupancy)
    {
        trf_burst_stats->nb_samples_count++;

        /* last max_nb_samples samples are greater than the last_sample i.e. burst detected */
        if (ws_gdata.cfg.max_nb_samples <= trf_burst_stats->nb_samples_count) 
        {
            BDMF_TRACE_DBG("Queue occupancy %llu, last_sample %llu, nb_samples_count %u, burst is detected!\n", 
                        queue_occupancy,  trf_burst_stats->last_occupancy, trf_burst_stats->nb_samples_count);
            trf_burst_stats->nb_samples_count = 0;
            rc = BDMF_FALSE;
        }
    }
    else /* no climbing in upstream rate from previous sample */
    {
        trf_burst_stats->nb_samples_count = 0;
    }

    /* Update / clean statistics */
    trf_burst_stats->last_occupancy = rc ? queue_occupancy : 0;

    return rc;
}
