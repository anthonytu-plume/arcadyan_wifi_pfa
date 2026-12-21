/*****************************************************************************
 *
 *  Copyright (c) 2022  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard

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
*********************************************************************/

#include <sys/time.h>
#include <pthread.h>
#include <errno.h>

#include "bas_gpon.h"
#include "gpon_ubm.h"

/* define _TYPEDEFS_H_ to protect against re-definition 'bool' in bcmtypes.h */
#define _TYPEDEFS_H_
#include "gponctl_api.h"


/* GPON UBM Events */
#define XPON_UBM_ALM         "gponUbmAlarms"
#define TIMER_UBM_TIMEOUT_S  10
#define TIMER_UBM_REPEAT_S   1

#define ALLOC_BURSTY_MON_WIN_S        300 /* the window for monitoring allocBursty */
#define ALLOC_BURSTY_MON_TIMER_ROUND (ALLOC_BURSTY_MON_WIN_S / TIMER_UBM_REPEAT_S) /* the time round for monitoring allocBursty */
#define T_NAME_REPORTS_THROTTLE      "reportsThrottleNumPerHour"

#define DIST_STEP_ALLOC_SIZE    3000  /* byte */
#define DEFAULT_RECORD_PERIOD_S 2     /* default sample record period */
#define SEC_IN_USEC 1000000ULL        /* time unit conversion */

#define MIN(a, b) ((a) < (b) ? (a) : (b))

typedef enum
{
    THRESH_INT32 = 1,
    THRESH_DOUBLE
} threshType_t;

typedef enum
{
    LBSS_INIT = 1,
    LBSS_IN_PROGRESS,
    LBSS_DONE
} linkBwScanStatus_t;

typedef struct evtStats
{
    struct timeval tvStart; /* start time */
    uint32_t num;           /* active number */
    uint32_t duration;      /* sec, active duration */
    uint32_t reportPairNum; /* report pair(raise/clear) number during an hour */
    bool     isRaised;      /* is raised to server */
} evtStats_t;

typedef struct ubmEventTable
{
    bool alert[MAX_UBM_MON_ALLOC_ID_NUM];
    const char *name;
    const char *tName;  /* threshold name */
    threshType_t tType; /* threshold type */
    uint32_t intvl;     /* sec, check interval*/
    evtStats_t stats[MAX_UBM_MON_ALLOC_ID_NUM];
} ubmEventTable_t;

typedef struct ubmEvtWorstState
{
    uint64_t reqUsRate;     /* bps */
    uint64_t allocUsRate;   /* bps */
    uint32_t allocLatency;  /* us */
    uint64_t aboveThreshByte;
    double   allocLessRate;
    double   pktDropRate;
    uint16_t allocBurstyRate;
} ubmEvtWorstState_t;

/* the derivatives from ubm sample */
typedef struct ubmSampleDerives
{
    uint32_t allocLatency;  /* us */
    uint64_t reqUsRate;     /* bps */
    double   queueDropRate; /* packet drop rate*/
} ubmSampleDerives_t;

typedef struct ubmConfig
{
    BAS_Mutex mutex; /* mutex to protect g_ubmConf */
    uint32_t t2Ms;   /* gpon client polling interval */
    uint32_t t3Ms;   /* gpon driver sampling interval */
    uint32_t t3cMs;  /* gpon client aggregation interval */
    bool     isUbmEnable;
    uint32_t recordSec; /* gpon record period */
    uint32_t allocIdNum; /* monitor allocIds Number */
    allocId_mon_t allocIds[MAX_UBM_MON_ALLOC_ID_NUM]; /* monitor allocIds */
} ubmConfig_t;

typedef struct
{
    int idx;
    ubmRtStats_t *rtSts;
    ubmHistStats_t *htSts;
    ubmSample_t aggSample;
    uint16_t maxAggNum;
    uint16_t aggNum;
    uint64_t rateDistStep;     /* bps, for reqUsRate_dist and allocUsRate_dist calculation */
    uint32_t maxAllocLatency;  /* us */
    uint64_t lastTs;
}
ubm_dump_ctx_t;


static ubmConfig_t g_ubmConf =
{
    .mutex = NULL,
    .t2Ms = 1000,
    .t3Ms = 10,
    .t3cMs = 200,
    .isUbmEnable = false,
    .recordSec = DEFAULT_RECORD_PERIOD_S /* require > BAS-P polling interval, otherwise samples may be lost due to inaccurate timers */
};

static ubmEventTable_t g_ubmEventTable [] =
{
    [UBM_ALM_ALLOC_LESS]     = {.name  = "allocLessThanExpect",
                                .tName = "allocLessRate",
                                .tType = THRESH_DOUBLE,
                                .intvl = DEFAULT_RECORD_PERIOD_S /* may update according to g_ubmConf.recordSec */
                               },
    [UBM_ALM_ALLOC_LATENCY]  = {.name  = "allocLargeLatency",
                                .tName = "allocLatencyMicroSec",
                                .tType = THRESH_INT32,
                                .intvl = 10,
                               },
    [UBM_ALM_ALLOC_BURSTY]   = {.name  = "allocBursty",
                                .tName = "allocBurstyRate",
                                .tType = THRESH_INT32,
                                .intvl = 10,
                               },
    [UBM_ALM_PKT_DROP]       = {.name  = "packetsDrop",
                                .tName = "packetsDropRate",
                                .tType = THRESH_DOUBLE,
                                .intvl = 5,
                               },
    [UBM_ALM_Q_OVER_THRESH]  = {.name  = "queueOverThresh",
                                .tName = "queueThreshPercent",
                                .tType = THRESH_INT32,
                                .intvl = 5,
                               }
};

/* physical LinkUsRate */
static uint64_t g_phyLinkUsRate[] = {
    [BCM_PLOAM_MODE_XGPON]       = (25  * RATE_1G_BPS / 10),
    [BCM_PLOAM_MODE_NGPON2_10G]  = (10  * RATE_1G_BPS),
    [BCM_PLOAM_MODE_NGPON2_2_5G] = (25  * RATE_1G_BPS / 10),
    [BCM_PLOAM_MODE_XGS]         = (10  * RATE_1G_BPS),
    [BCM_PLOAM_MODE_GPON]        = (125 * RATE_1G_BPS / 100),
    [BCM_PLOAM_MODE_HSP_12_5G]   = (125 * RATE_1G_BPS / 10),
    [BCM_PLOAM_MODE_HSP_25G]     = (25  * RATE_1G_BPS),
    [BCM_PLOAM_MODE_HSP_50G]     = (50  * RATE_1G_BPS)
};


static BAS_Timer _timer_ubmSampling = NULL;
static BAS_Timer _timer_ubmEvt;
static bool      g_isUbmStarted = false;
static ubmStats_t *g_ubmStats[MAX_UBM_MON_ALLOC_ID_NUM];
static BAS_Mutex g_ubmStatsMutex = NULL; /* Mutex to protect ubmStats */
static BAS_Mutex g_ubmEventMutex = NULL; /* Mutex to protect ubmEvent */
static pthread_t g_linkBwScanThreadId = 0;
static linkBwScanStatus_t g_linkBwScanStatus = LBSS_INIT;
static BCM_Ploam_BW_Mon_Link_Stats g_linkBwStats;
static BCM_Ploam_StackMode g_stackMode = {.stackMode = BCM_PLOAM_MODE_XGS};

extern BAS_ClientHandle g_client;
extern BAS_EventLoop g_loop;
extern BAS_ServiceHandle g_gponService;


static void clean_ubmStatsCache(void)
{
    int i;

    BAS_LOG_MSG(("UBM: Clean stats cache\n"));
    for (i = 0; i < MAX_UBM_MON_ALLOC_ID_NUM; i++)
    {
        if (g_ubmStats[i] == NULL)
        {
            continue;
        }

        /* Free sample cache */
        if (g_ubmStats[i]->rtSts.sample != NULL)
        {
            free(g_ubmStats[i]->rtSts.sample);
            g_ubmStats[i]->rtSts.pWr = g_ubmStats[i]->rtSts.sample = NULL;
        }

        /* Free stats cache */
        free(g_ubmStats[i]);
        g_ubmStats[i] = NULL;
    }
}

static void alloc_ubmStatsCache(void)
{
    int i;
    uint32_t totalSampleNum = 1;
    uint32_t recordMs;

    recordMs = (g_ubmConf.recordSec * 1000);
    if (recordMs > g_ubmConf.t3cMs)
    {
        totalSampleNum = recordMs / g_ubmConf.t3cMs;
    }

    BAS_LOG_MSG(("UBM: Alloc stats cache. allocIdNum=%d, sampleNum=%d\n", g_ubmConf.allocIdNum, totalSampleNum));
    for (i = 0; i < g_ubmConf.allocIdNum; i++)
    {
        g_ubmStats[i] = (ubmStats_t*)calloc(1, sizeof(ubmStats_t));
        if (g_ubmStats[i] == NULL)
        {
            BAS_LOG_ERROR(("Failed to alloc stats cache for mon allocId(%d)!\n", g_ubmConf.allocIds[i].allocId));
            continue;
        }
        g_ubmStats[i]->allocId_mon = &g_ubmConf.allocIds[i];
        g_ubmStats[i]->rtSts.smp_maxNum = totalSampleNum;
        g_ubmStats[i]->rtSts.allocLatencyDist.last = &g_ubmStats[i]->rtSts.allocLatencyDist.data[0];
        g_ubmStats[i]->rtSts.allocLatencyDist.curr = &g_ubmStats[i]->rtSts.allocLatencyDist.data[1];
        g_ubmStats[i]->rtSts.pWr = g_ubmStats[i]->rtSts.sample = \
            (ubmSample_t*)calloc(totalSampleNum, sizeof(ubmSample_t)); /* Alloc sample cache */
    }
}

/* Pick a worst state from aggregated samples */
static int pick_worstState(int index_mon, ubmEvtWorstState_t *wState)
{
    ubmRtStats_t *rtSts = NULL;
    ubmSample_t *sample;
    ubmSample_t *sampleEnd;
    ubmEvtWorstState_t worstState;
    bool isUsRateSet = false;
    uint64_t slaMax = 0;
    double rate = 0.0;
    uint16_t allocBurstyRate;

    if ((index_mon >= MAX_UBM_MON_ALLOC_ID_NUM) || !wState)
    {
        BAS_LOG_ERROR(("Invalid params! index_mon(in: %d, max: %d), wState=%p\n",
            index_mon, MAX_UBM_MON_ALLOC_ID_NUM, wState));
        return -1;
    }

    memset(&worstState, 0, sizeof(ubmEvtWorstState_t));

    gpon_ubmStats_lock();

    slaMax = g_ubmStats[index_mon]->allocId_mon->slaMax;
    rtSts = &g_ubmStats[index_mon]->rtSts;
    sample = rtSts->sample;
    sampleEnd = rtSts->sample + rtSts->smp_maxNum;
    for (; sample < sampleEnd; sample++)
    {
        /* here use additional condition (aboveThreshByte > 0) rather than (queueDropRate > 0) to remove jitter, */
        /* because queueDrop happens later than (reqUsRate > allocUsRate) based on current reqUsRate calculation algorithm */
        if ((slaMax != 0) && (sample->reqUsRate < slaMax) &&
            (sample->reqUsRate > sample->allocUsRate) &&
            (sample->aboveThreshByte > 0))
        {
            rate = SAFE_DIV((double)(sample->reqUsRate - sample->allocUsRate), sample->reqUsRate);
        }
        else
        {
            rate = 0.0;
        }
        if (rate > worstState.allocLessRate)
        {
            worstState.allocLessRate = rate;
        }

        if (sample->allocLatency > worstState.allocLatency)
        {
            worstState.allocLatency = sample->allocLatency;
        }

        if (sample->aboveThreshByte > worstState.aboveThreshByte)
        {
            worstState.aboveThreshByte = sample->aboveThreshByte;
        }

        if (sample->queueDropRate > worstState.pktDropRate)
        {
            worstState.pktDropRate = sample->queueDropRate;
        }

        allocBurstyRate = SAFE_DIV(sample->maxAllocLatency, sample->allocLatency);
        if (allocBurstyRate > worstState.allocBurstyRate)
        {
            worstState.allocBurstyRate = allocBurstyRate;
        }

        if (!isUsRateSet ||
            ((sample->reqUsRate > sample->allocUsRate) &&
            ((sample->reqUsRate - sample->allocUsRate) > (worstState.reqUsRate - worstState.allocUsRate))))
        {
            worstState.reqUsRate = sample->reqUsRate;
            worstState.allocUsRate = sample->allocUsRate;
            isUsRateSet = true;
        }
    }

    gpon_ubmStats_unlock();

    memcpy(wState, &worstState, sizeof(ubmEvtWorstState_t));
    return 0;
}

static uint64_t get_phyLinkUsRate(void)
{
    uint64_t rate;

    if (g_stackMode.stackMode < sizeof(g_phyLinkUsRate)/sizeof(uint64_t))
    {
        rate = g_phyLinkUsRate[g_stackMode.stackMode];
    }
    else
    {
        BAS_LOG_ERROR(("Invalid stackMode=%d\n", g_stackMode.stackMode));
        rate = 0;
    }

    return rate;
}

static void *linkBwScanThread(void *arg)
{
#define MAX_SCAN_TIME 2000 /* ms */
#define MAX_SCAN_NUM  100
#define MAX_RETRY_NUM 50
#define STATS_POLLING_WAIT_TIME 10 /* ms */
    BCM_Ploam_BW_Mon_Link_StartStop info_startStop;
    BCM_Ploam_BW_Mon_Link_Stats info_stats;
    int ret = 0;
    uint16_t scanTime = 0; /* roughly, only count stats polling wait time, ignore SW execution time */
    uint16_t reTryCnt = 0;
    uint16_t scanCnt = 0;
    int i;

    BAS_LOG_TRACE(("%s Start\n", __FUNCTION__));

    atomic_set(&g_linkBwScanStatus, LBSS_IN_PROGRESS);

    for (i = 0; (scanTime < MAX_SCAN_TIME) && (i < MAX_SCAN_NUM); i++)
    {
        if (((i + 1) % 10) == 0)
        {
            /* yeild CPU */
            sched_yield();
        }

        /* start scan */
        info_startStop.is_start = 1;
        info_startStop.stop_mode = 0; /* Stop record on memory end */
        info_startStop.rcd_mode = 0; /* all_accesses */
        info_startStop.alloc_id = 0;
        ret = gponCtl_startStopUsLinkBwMonitor(&info_startStop);
        if (ret != 0)
        {
            BAS_LOG_ERROR(("Failed to start UsLinkBwMon, i=%d, ret=%d\n", i, ret));
            break;
        }

        /* collect stats */
        reTryCnt = 0;

re_try:
        reTryCnt++;
        ret = gponCtl_getStatsUsLinkBwMonitor(&info_stats);
        if (ret != 0)
        {
            if ((ret == EINVAL_PLOAM_RESOURCE_UNAVAIL) && (reTryCnt < MAX_RETRY_NUM))
            {
                msleep(STATS_POLLING_WAIT_TIME);
                scanTime += STATS_POLLING_WAIT_TIME;
                goto re_try;
            }
            BAS_LOG_ERROR(("Failed to get UsLinkBwMon stats, i=%d, ret=%d, reTryCnt=%d\n", i, ret, reTryCnt));
        }
        else
        {
            BAS_LOG_TRACE2(("OK to get UsLinkBwMon stats, i=%d, scanTime=%d, reTryCnt=%d, total_bw_mixed=%lluMbps\n", i, scanTime, reTryCnt, info_stats.total_bw_mixed >> 20));
            g_linkBwStats.total_bw_mixed += info_stats.total_bw_mixed;
            g_linkBwStats.access_read_num += info_stats.access_read_num;
            g_linkBwStats.ds_frame_num += info_stats.ds_frame_num;
            scanCnt++;
        }

        /* stop scan */
        info_startStop.is_start = 0;
        ret = gponCtl_startStopUsLinkBwMonitor(&info_startStop);
        if (ret != 0)
        {
            BAS_LOG_ERROR(("Failed to stop UsLinkBwMon, i=%d, ret=%d\n", i, ret));
            break;
        }
    }

    g_linkBwStats.total_bw_mixed = SAFE_DIV(g_linkBwStats.total_bw_mixed, scanCnt);

    atomic_set(&g_linkBwScanStatus, LBSS_DONE);

    BAS_LOG_TRACE(("%s Stop, scanCnt=%d, scanTime=%d, total_bw_mixed=%lluMbps, access_read_num=%u, ds_frame_num=%u\n", __FUNCTION__,
        scanCnt, scanTime, g_linkBwStats.total_bw_mixed >> 20, g_linkBwStats.access_read_num, g_linkBwStats.ds_frame_num));
    return NULL;
}

static void start_linkBwScan(void)
{
#define TIME_OUT 10 /* ms */
#define SLEEP_TIME 1 /* ms */
    uint16_t wait_time = 0; /* ms */

    if (atomic_read(&g_linkBwScanStatus) != LBSS_INIT)
    {
        return;
    }

    if (pthread_create(&g_linkBwScanThreadId, NULL, linkBwScanThread, NULL))
    {
        BAS_LOG_ERROR(("Failed to create Link BW scan thread! ERR: %s\n", strerror(errno)));
        return;
    }

    /* detach thread to automatically release its resources(avoid memory leak) after the thread exists */
    if (pthread_detach(g_linkBwScanThreadId))
    {
        BAS_LOG_ERROR(("Failed to detach Link BW scan thread! ERR: %s\n", strerror(errno)));
        return;
    }

    /* wait a moment for the child thread running before go ahead */
    while (wait_time < TIME_OUT)
    {
        if (atomic_read(&g_linkBwScanStatus) == LBSS_INIT)
        {
            msleep(SLEEP_TIME);
            wait_time += SLEEP_TIME;
        }
        else
        {
            break;
        }
    }

    if (wait_time >= TIME_OUT)
    {
        BAS_LOG_ERROR(("Failed to run Link BW scan thread!\n"));
    }
}

/* Calculate distribution with fixed step
** dist[last]: cnts for val >= max.
** dist[0, ..., (last -1)]: cnts for val in range [0, max].
*/
static void calc_dist(uint64_t step, uint32_t *dist, uint64_t val)
{
    uint8_t co = 0; /* coefficient against step */

    if (step == 0)
    {
        return;
    }

    co = SAFE_DIV(val, step);
    if (co >= (MAX_UBM_DATA_DIST_NUM - 1))
    {
        dist[MAX_UBM_DATA_DIST_NUM - 1]++;
    }
    else
    {
        dist[co]++;
    }
}

/* Calculate allocLatency distribution, which uses non-fixed step
** dist[last]: cnts for val >= max.
** dist[0, ..., (last -1)]: cnts for val in range [0, max].
*/
static void calc_dist_allocLatency(uint32_t *dist, uint32_t val)
{
    uint32_t range[MAX_UBM_DATA_DIST_NUM - 1] = {100, 200, 300, 400, 600, 800, 1000, 3000, 5000, 10000}; /* us */
    int i;

    if (val < range[0]) /* smaller than the first one */
    {
        dist[0]++;
    }
    else if (val >= range[MAX_UBM_DATA_DIST_NUM - 2]) /* larger than the last one */
    {
        dist[MAX_UBM_DATA_DIST_NUM - 1]++;
    }
    else /* between the first/last one */
    {
        for (i = 1; i < (MAX_UBM_DATA_DIST_NUM - 1); i++)
        {
            if ((val >= range[i-1]) && (val < range[i]))
            {
                dist[i]++;
                break;
            }
        }
    }
}

static void process_ubmRtStats(ubmSample_t *aggSample, uint32_t *allocLatency_dist,
    ubmSampleDerives_t *derives, BCM_Ploam_BW_Mon_Stat_Rec *sample)
{
    int64_t byte_delta = 0;

    /* calculate derivatives from sample */
    derives->allocLatency = SAFE_DIV(g_ubmConf.t3Ms * 1000, sample->num_of_allocs);
    byte_delta = sample->queue_pass_byte + sample->queue_drop_byte + sample->queue_occ_delta;
    if (byte_delta < 0)
    {
        byte_delta = 0;
    }
    derives->reqUsRate = SAFE_DIV(1000 * 8 * byte_delta, g_ubmConf.t3Ms); /* 1000 for t3Ms from ms to s, 8 for byte to bit */
    derives->queueDropRate = SAFE_DIV((double)sample->queue_drop_pkt,
                                (sample->queue_pass_pkt + sample->queue_drop_pkt));

    /* aggregate  samples */
    aggSample->tsToday.tv_sec += (sample->hours * 3600 + sample->minutes * 60 + sample->sec);
    aggSample->tsToday.tv_usec += sample->usec;
    aggSample->reqUsRate += derives->reqUsRate;
    aggSample->allocUsRate += sample->avg_us_rate;
    aggSample->allocSize += sample->avg_alloc_size;
    aggSample->allocLatency += derives->allocLatency;
    aggSample->allocNum += sample->num_of_allocs;
    aggSample->aboveThreshByte += sample->above_thr_or_dropped_pkt;
    aggSample->queueOcc += sample->queue_occ;
    aggSample->queuePassPkt += sample->queue_pass_pkt;
    aggSample->queuePassByte += sample->queue_pass_byte;
    aggSample->queueDropPkt += sample->queue_drop_pkt;
    aggSample->queueDropByte += sample->queue_drop_byte;
    aggSample->queueDropRate += derives->queueDropRate;

    /* allocLatency_dist */
    calc_dist_allocLatency(allocLatency_dist, derives->allocLatency);
}

/* UBM sample statistical analysis for history stats*/
static void process_ubmHistStats(ubmHistStats_t *ubmHistStats, uint64_t rateDistStep,
    ubmSampleDerives_t *derives, BCM_Ploam_BW_Mon_Stat_Rec *sample)
{
    ubmHistStats->sample_num++;

    /* reqUsRate */
    if (derives->reqUsRate > ubmHistStats->reqUsRate_max)
    {
        ubmHistStats->reqUsRate_max = derives->reqUsRate;
    }
    else if (derives->reqUsRate < ubmHistStats->reqUsRate_min)
    {
        ubmHistStats->reqUsRate_min = derives->reqUsRate;
    }
    ubmHistStats->reqUsRate_sum += (derives->reqUsRate >> 13); /* bps -> KB(Byte)ps */
    calc_dist(rateDistStep, ubmHistStats->reqUsRate_dist, derives->reqUsRate);

    /* allocUsRate */
    if (sample->avg_us_rate > ubmHistStats->allocUsRate_max)
    {
        ubmHistStats->allocUsRate_max = sample->avg_us_rate;
    }
    else if (sample->avg_us_rate < ubmHistStats->allocUsRate_min)
    {
        ubmHistStats->allocUsRate_min = sample->avg_us_rate;
    }
    ubmHistStats->allocUsRate_sum += (sample->avg_us_rate >> 13); /* bps -> KB(Byte)ps */
    calc_dist(rateDistStep, ubmHistStats->allocUsRate_dist, sample->avg_us_rate);

    /* allocSize */
    if (sample->avg_alloc_size > ubmHistStats->allocSize_max)
    {
        ubmHistStats->allocSize_max = sample->avg_alloc_size;
    }
    else if (sample->avg_alloc_size < ubmHistStats->allocSize_min)
    {
        ubmHistStats->allocSize_min = sample->avg_alloc_size;
    }
    ubmHistStats->allocSize_sum += sample->avg_alloc_size;
    calc_dist(DIST_STEP_ALLOC_SIZE, ubmHistStats->allocSize_dist, sample->avg_alloc_size);

    /* allocLatency */
    if (derives->allocLatency > ubmHistStats->allocLatency_max)
    {
        ubmHistStats->allocLatency_max = derives->allocLatency;
    }
    else if (derives->allocLatency < ubmHistStats->allocLatency_min)
    {
        ubmHistStats->allocLatency_min = derives->allocLatency;
    }
    ubmHistStats->allocLatency_sum += derives->allocLatency;
    calc_dist_allocLatency(ubmHistStats->allocLatency_dist, derives->allocLatency);

    /* aboveThreshByte */
    if (sample->above_thr_or_dropped_pkt > ubmHistStats->aboveThreshByte_max)
    {
        ubmHistStats->aboveThreshByte_max = sample->above_thr_or_dropped_pkt;
    }
    else if (sample->above_thr_or_dropped_pkt < ubmHistStats->aboveThreshByte_min)
    {
        ubmHistStats->aboveThreshByte_min = sample->above_thr_or_dropped_pkt;
    }
    ubmHistStats->aboveThreshByte_sum += sample->above_thr_or_dropped_pkt;
    calc_dist(100, ubmHistStats->aboveThreshByte_dist, sample->above_thr_or_dropped_pkt); /* TODO: update step according to test data */

    ubmHistStats->allocNum_sum += sample->num_of_allocs;
    ubmHistStats->queueOcc_sum += sample->queue_occ;
    ubmHistStats->queuePassPkt_sum += sample->queue_pass_pkt;
    ubmHistStats->queuePassByte_sum += sample->queue_pass_byte;
    ubmHistStats->queueDropPkt_sum += sample->queue_drop_pkt;
    ubmHistStats->queueDropByte_sum += sample->queue_drop_byte;
    ubmHistStats->queueDropRate_sum += derives->queueDropRate;
}

static void aggregate_sample(ubmRtStats_t *rtSts, ubmSample_t *aggSample, uint16_t *aggNum,
    uint32_t maxAllocLatency)
{
#define AVR_SAMPLE(a) (sample_out->a = SAFE_DIV(aggSample->a, *aggNum))
    ubmDataDist_t *allocLatency_dist = rtSts->allocLatencyDist.curr;
    ubmSample_t *sample_out = NULL;
    uint64_t tv_usec = 0;

    sample_out = rtSts->pWr;

    AVR_SAMPLE(reqUsRate);
    AVR_SAMPLE(allocUsRate);
    AVR_SAMPLE(allocSize);
    AVR_SAMPLE(allocLatency);
    AVR_SAMPLE(aboveThreshByte);
    AVR_SAMPLE(queueOcc);
    AVR_SAMPLE(queueDropRate);

    tv_usec = SAFE_DIV(aggSample->tsToday.tv_sec * SEC_IN_USEC + aggSample->tsToday.tv_usec, *aggNum);
    sample_out->tsToday.tv_sec = tv_usec / SEC_IN_USEC;
    sample_out->tsToday.tv_usec = tv_usec % SEC_IN_USEC;

    sample_out->allocNum = aggSample->allocNum;
    sample_out->queuePassPkt = aggSample->queuePassPkt;
    sample_out->queuePassByte = aggSample->queuePassByte;
    sample_out->queueDropPkt = aggSample->queueDropPkt;
    sample_out->queueDropByte = aggSample->queueDropByte;
    sample_out->maxAllocLatency = maxAllocLatency;

    memset(aggSample, 0, sizeof(ubmSample_t));
    *aggNum = 0;

    rtSts->pWr++;
    if (rtSts->pWr > (rtSts->sample + rtSts->smp_maxNum - 1)) /* reach end */
    {
        rtSts->pWr = rtSts->sample; /* back to start */

        /* switch curr/last allocLatencyDist */
        memset(rtSts->allocLatencyDist.last, 0, sizeof(ubmDataDist_t));
        rtSts->allocLatencyDist.curr = rtSts->allocLatencyDist.last;
        rtSts->allocLatencyDist.last = allocLatency_dist;
    }
}

/* Process a single ubm stat each time */
static int process_ubmStats(void *data, void *arg)
{
    BCM_Ploam_BW_Mon_Stat_Rec *sample_in = (BCM_Ploam_BW_Mon_Stat_Rec *)data;
    ubm_dump_ctx_t *dump_ctx = (ubm_dump_ctx_t *)arg;
    ubmSample_t *aggSample = &dump_ctx->aggSample;
    ubmDataDist_t *allocLatency_dist = dump_ctx->rtSts->allocLatencyDist.curr;
    ubmSampleDerives_t derives;

    if (sample_in->avg_alloc_size > dump_ctx->maxAllocLatency)
    {
        dump_ctx->maxAllocLatency = sample_in->avg_alloc_size;
    }

    /* aggregate the original sample if its resolution too high(i.e. g_ubmConf.t3Ms too small) and calculate allocLatency_dist */
    process_ubmRtStats(aggSample, allocLatency_dist->numDist, &derives, sample_in);
    allocLatency_dist->numTotal++;
    dump_ctx->aggNum++;
    if (((dump_ctx->idx + 1) % dump_ctx->maxAggNum) == 0)
    {
        /* the last small section will be aggregated after calling gponCtl_getStatRecordsUsBwMonitor() */
        aggregate_sample(dump_ctx->rtSts, aggSample, &dump_ctx->aggNum, dump_ctx->maxAllocLatency);
    }

    process_ubmHistStats(dump_ctx->htSts, dump_ctx->rateDistStep, &derives, sample_in);

    dump_ctx->lastTs = sample_in->timestamp;
    dump_ctx->idx++;

    return 0;
}

static void ubmSamplingCallback(BAS_Timer timer)
{
    BCM_Ploam_BW_Mon_Stat_Recs info_statRecs;
    uint16_t maxAggNum;
    uint16_t rec_num;
    int ret;
    int i;

    UNUSED(timer);

    if (!atomic_read(&g_is_connected))
        return;

    BAS_LOG_TRACE2(("UBM: sampling\n"));

    /* rec_num: use MAX_STAT_REC to avoid missing records due to timer jitter.
    ** Because the UBM driver filters out old records based on the lastTs timestamp anyway, passing
    ** the maximum size is perfectly safe. It guarantees that the driver will return all new records
    ** since the last sampling timestamp, even if the timer experiences significant jitter.
    */
    rec_num = BCM_Ploam_BW_Mon_MAX_STAT_REC;
    maxAggNum = g_ubmConf.t3cMs / g_ubmConf.t3Ms;
    for (i = 0; i < g_ubmConf.allocIdNum; i++)
    {
        gponctl_dump_ops_t dump_ops = {0};
        ubm_dump_ctx_t dump_ctx;

        if (!g_ubmStats[i]->allocId_mon->isExisted)
        {
            continue;
        }

        gpon_ubmStats_lock();

        info_statRecs.tcont_idx = g_ubmStats[i]->allocId_mon->tcontId;
        info_statRecs.rec_num = rec_num;
        info_statRecs.timestamp = g_ubmStats[i]->allocId_mon->lastTs;

        memset(&dump_ctx, 0, sizeof(dump_ctx));
        dump_ctx.rtSts = &g_ubmStats[i]->rtSts;
        dump_ctx.htSts = &g_ubmStats[i]->htSts;
        dump_ctx.maxAggNum = maxAggNum;
        dump_ctx.rateDistStep = SAFE_DIV(g_ubmStats[i]->allocId_mon->slaMax, (MAX_UBM_DATA_DIST_NUM - 1));

        dump_ops.fun = process_ubmStats;
        dump_ops.itemsize = sizeof(BCM_Ploam_BW_Mon_Stat_Rec);
        dump_ops.arg = &dump_ctx;

        ret = gponCtl_getStatRecordsUsBwMonitor(&info_statRecs, &dump_ops);
        if (ret != 0)
        {
            BAS_LOG_ERROR(("Failed to get ubm stat records for allocId(%d)/tcontId(%d) timestamp(%llu), ret=%d!\n",
                            g_ubmStats[i]->allocId_mon->allocId,
                            g_ubmStats[i]->allocId_mon->tcontId,
                            info_statRecs.timestamp,
                            ret));
            if (ret == EINVAL_PLOAM_NOENT)
            {
                BAS_LOG_MSG(("UBM: Remove allocId(%d) from mon\n", g_ubmStats[i]->allocId_mon->allocId));
                g_ubmStats[i]->allocId_mon->isExisted = false;
            }
            goto round_end;
        }

        /* aggregate the last section that does not reach maxAggNum */
        if (dump_ctx.aggNum != 0)
        {
            aggregate_sample(dump_ctx.rtSts, &dump_ctx.aggSample, &dump_ctx.aggNum, dump_ctx.maxAllocLatency);
        }

        g_ubmStats[i]->allocId_mon->lastTs = dump_ctx.lastTs;

round_end:
        gpon_ubmStats_unlock();
    }

    return;
}

/* Refresh allocIds to be monintored.
** check if the mon allocId existed in driver, and complete tcontId info.
*/
static int refresh_allocId_mon(void)
{
    BCM_Ploam_AllocIDs info_allocIDs;
    int ret = 0;
    int i, j;

    ret = gponCtl_getAllocIds(&info_allocIDs);
    if (ret != 0)
    {
        BAS_LOG_ERROR(("Failed to get AllocIds from driver!\n"));
        return -1;
    }

    for (i = 0; i < g_ubmConf.allocIdNum; i++)
    {
        for (j = 0; j < info_allocIDs.numAllocIDs && j < BCM_PLOAM_NUM_DATA_TCONTS; j++)
        {
            if (g_ubmStats[i]->allocId_mon->allocId == info_allocIDs.allocIDs[j])
            {
                if (info_allocIDs.management[j])
                {
                    BAS_LOG_ERROR(("UBM: management allocId(%d) is unsupported!\n", g_ubmStats[i]->allocId_mon->allocId));
                    break;
                }

                g_ubmStats[i]->allocId_mon->tcontId = info_allocIDs.tcontIDs[j];
                g_ubmStats[i]->allocId_mon->isExisted = true;
                break;
            }
        }

        if (!g_ubmStats[i]->allocId_mon->isExisted)
        {
            BAS_LOG_ERROR(("UBM: The mon allocId(%d) not existed!\n", g_ubmStats[i]->allocId_mon->allocId));
            ret = -1;
        }
    }

    return ret;
}

static int start_ubm(void)
{
    BCM_Ploam_BwMonStartStop info_startStop;
    BCM_Ploam_BwMonSetTcont  info_setTcont;
    int reTryCnt = 0;
    int ret = 0;
    int i;

    if (g_isUbmStarted)
    {
        BAS_LOG_WARNING(("UBM already started. do nothing!\n"));
        return 0;
    }

global_start:

    /* Start ubm */
    info_startStop.bw_mon_start_req = 1;
    info_startStop.period_in_usec = g_ubmConf.t3Ms * 1000;
    ret = gponCtl_startStopUsBwMonitor(&info_startStop);
    if (ret != 0)
    {
        if (ret == EINVAL_PLOAM_STATE) /* already started */
        {
            BAS_LOG_WARNING(("UBM already started in driver with period(%u usec)!\n", info_startStop.period_in_usec));
            if (info_startStop.period_in_usec == g_ubmConf.t3Ms * 1000) /* match expectation */
            {
                BAS_LOG_WARNING(("The running period match expectation!\n"));
                goto global_start_done;
            }
            else
            {
                /* stop first, then start again,
                ** because bas_gpon client has the highest privilege, can stop UBM that was started by others.
                */
                BAS_LOG_WARNING(("The running period not match! Try to stop UBM in driver first!\n"));
                info_startStop.bw_mon_start_req = 0;
                ret = gponCtl_startStopUsBwMonitor(&info_startStop);
                if (ret != 0)
                {
                    BAS_LOG_ERROR(("Failed to stop UBM in driver!\n"));
                }
                else if (reTryCnt == 0)
                {
                    BAS_LOG_WARNING(("Try to re-start UBM in driver!\n"));
                    reTryCnt++;                    
                    goto global_start;
                }
            }
        }

        BAS_LOG_ERROR(("Failed to start UBM in driver!\n"));
        return ret;
    }

global_start_done:

    ret = refresh_allocId_mon();
    if (ret != 0)
    {
        BAS_LOG_ERROR(("Failed to refresh allocId mon!\n"));
        return ret;
    }

    /* Enable ubm for allocId/tcontId */
    for (i = 0; i < g_ubmConf.allocIdNum; i++)
    {
        if (!g_ubmStats[i]->allocId_mon->isExisted)
        {
            continue;
        }

        info_setTcont.tcont_idx = g_ubmStats[i]->allocId_mon->tcontId;
        info_setTcont.tcont_status = 1;
        ret = gponCtl_enableTcontUsBwMonitor(&info_setTcont);
        if (ret != 0)
        {
            BAS_LOG_ERROR(("Failed to enable ubm for allocId(%d)/tcontId(%d)!\n",
                            g_ubmStats[i]->allocId_mon->allocId,
                            g_ubmStats[i]->allocId_mon->tcontId));
            continue;
        }

        gettimeofday(&g_ubmStats[i]->htSts.tvStart, NULL);
    }

    /* Start sampling timer */
    BAS_LOG_MSG(("UBM: Start Sampling Timer\n"));
    _timer_ubmSampling = BAS_EventLoop_StartTimer(g_loop, ubmSamplingCallback, 2*1000, g_ubmConf.t2Ms, NULL);

    atomic_set(&g_isUbmStarted, true);

    /* Start event processing */
    start_evtProc_gponUbm(g_loop);

    return ret;
}

static void stop_ubm(void)
{
    BCM_Ploam_BwMonStartStop info_startStop;
    BCM_Ploam_BwMonSetTcont  info_setTcont;
    int ret;
    int i;

    if (!g_isUbmStarted)
    {
        BAS_LOG_WARNING(("UBM already stopped. do nothing!\n"));
        return;
    }

    /* Stop event processing */
    stop_evtProc_gponUbm(g_loop);

    /* Stop timer */
    BAS_LOG_MSG(("UBM: Stop Sampling Timer\n"));
    if (_timer_ubmSampling)
    {
        BAS_EventLoop_StopTimer(g_loop, _timer_ubmSampling);
        _timer_ubmSampling = NULL;
    }

    /* Disable ubm for allocId/tcontId */
    for (i = 0; i < g_ubmConf.allocIdNum; i++)
    {
        if (!g_ubmStats[i]->allocId_mon->isExisted)
        {
            continue;
        }

        info_setTcont.tcont_idx = g_ubmStats[i]->allocId_mon->tcontId;
        info_setTcont.tcont_status = 0;
        ret = gponCtl_enableTcontUsBwMonitor(&info_setTcont);
        if (ret != 0)
        {
            BAS_LOG_ERROR(("Failed to disable ubm for allocId(%d)/tcontId(%d)!\n",
                            g_ubmStats[i]->allocId_mon->allocId,
                            g_ubmStats[i]->allocId_mon->tcontId));
            continue;
        }
    }

    /* Stop ubm */
    info_startStop.bw_mon_start_req = 0;
    ret = gponCtl_startStopUsBwMonitor(&info_startStop);
    if (ret != 0)
    {
        if (ret == EINVAL_PLOAM_STATE) /* already stopped */
        {
            BAS_LOG_WARNING(("UBM already stopped in driver!\n"));
            goto exit;
        }

        BAS_LOG_ERROR(("Failed to stop UBM in driver!\n"));
        return;
    }

exit:

    atomic_set(&g_isUbmStarted, false);
}

static void onUbmEvtTimer(BAS_Timer timer)
{
    static uint32_t round = 0;
    BCM_Ploam_AllocId_Events_Map evtSts;
    BCM_Ploam_BW_Mon_Link_Stats linkBwStats;
    bool is_linkBwStats_valid = false;
    ubmEventTable_t *evtTbl;
    double threshold_dbl;
    int32_t threshold_int;
    int32_t reportsThrottle = 0; /* pair(raise/clear) number per hour. 0 means no limit */
    bool isAlarmOn, isAlarmOn_tmp;
    int i, j;
    int rc;

    UNUSED(timer);

    if (!atomic_read(&g_is_connected))
        return;

    round++;

    rc = BAS_Events_GetParamNumber(g_client, XPON_UBM_ALM, T_NAME_REPORTS_THROTTLE, &reportsThrottle);
    if (rc != Bcc_Success)
    {
        BAS_LOG_ERROR(("Invalid cfg for UBM %s!\n", T_NAME_REPORTS_THROTTLE));
    }
    BAS_LOG_TRACE2(("UBM Evt: reportsThrottle=%d\n", reportsThrottle));

    if (gponCtl_getEventsUsBwMonitor(&evtSts) != 0)
    {
        BAS_LOG_ERROR(("Get ubm event status failed!\n"));
        return;
    }

    memset(&linkBwStats, 0, sizeof(BCM_Ploam_BW_Mon_Link_Stats));

    /* not all events are detected in the same round, so read linkBwStats here for non-UBM_ALM_PKT_DROP events */
    if (atomic_read(&g_linkBwScanStatus) == LBSS_DONE)
    {
        memcpy(&linkBwStats, &g_linkBwStats, sizeof(BCM_Ploam_BW_Mon_Link_Stats));
        is_linkBwStats_valid = true;
    }

    for (j = 0; j < g_ubmConf.allocIdNum; j++)
    {
        BAS_ObjectHandle info = NULL;
        BAS_ObjectHandle rawData = NULL;
        BAS_MessageHandle message = NULL;
        ubmStats_t *ubmStats = NULL;
        ubmEvtWorstState_t worstState;
        int32_t allocBurstyRate = 0;
        uint64_t tcont_pos = 0;

        ubmStats = g_ubmStats[j];
        if (!ubmStats->allocId_mon->isExisted)
        {
            continue;
        }

        pick_worstState(j, &worstState);
        tcont_pos = ((uint64_t)1) << ubmStats->allocId_mon->tcontId;
        for (i = UBM_ALM_MIN; i < UBM_ALM_MAX; i++)
        {
            uint32_t checkPoint;

            evtTbl = &g_ubmEventTable[i];

            checkPoint = evtTbl->intvl / TIMER_UBM_REPEAT_S;
            if (round % checkPoint != 0) /* not check point */
            {
                continue;
            }

            /* clear reportPairNum per hour */
            if ((round * TIMER_UBM_REPEAT_S) % 3600 == 0)
            {
                evtTbl->stats[j].reportPairNum = 0;
            }

            isAlarmOn = isAlarmOn_tmp = false;
            threshold_dbl = 0.0;
            threshold_int = 0;

            if (evtTbl->tType == THRESH_DOUBLE)
            {
                rc = BAS_Events_GetParamDouble(g_client, XPON_UBM_ALM, evtTbl->tName, &threshold_dbl);
            }
            else if (evtTbl->tType == THRESH_INT32)
            {
                rc = BAS_Events_GetParamNumber(g_client, XPON_UBM_ALM, evtTbl->tName, &threshold_int);
            }
            else
            {
                BAS_LOG_ERROR(("Invalid tType(%d) for UBM %s alerts!\n", evtTbl->tType, evtTbl->tName));
                continue;
            }

            if (rc != Bcc_Success)
            {
                BAS_LOG_ERROR(("Invalid cfg for UBM %s alerts!\n", evtTbl->tName));
                continue;
            }
            BAS_LOG_TRACE2(("UBM Evt: %s, threshold_dbl=%.9f, threshold_int=%d\n", evtTbl->name, threshold_dbl, threshold_int));

            switch (i)
            {
            case UBM_ALM_ALLOC_LESS:
                /* further remove jitter with additional (pktDropRate > 0) */
                if ((worstState.allocLessRate > threshold_dbl) && (worstState.pktDropRate > 0))
                {
                    isAlarmOn = true;
                }
                break;

            case UBM_ALM_ALLOC_LATENCY:
                /* Only check allocLatency in non-idle state(i.e. reqUsRate > 0) */
                isAlarmOn = evtTbl->alert[j]; /* keep old alarm state before check point */
                if (worstState.reqUsRate > 0) /* check point */
                {
                    if (worstState.allocLatency > threshold_int)
                    {
                        isAlarmOn = true;
                    }
                    else
                    {
                        isAlarmOn = false;
                    }
                }
                break;

            case UBM_ALM_ALLOC_BURSTY:
                allocBurstyRate = worstState.allocBurstyRate;
                if (allocBurstyRate > threshold_int)
                {
                    /* don't get gpon_ubmStats_lock, because ubmSamplingCallback never touch ubmStats->abSts */
                    ubmStats->abSts.cnt++;
                    ubmStats->abSts.totalRate += allocBurstyRate;
                }

                /* remove  jitter */
                isAlarmOn = evtTbl->alert[j]; /* keep old alarm state before round to check point */
                if (round % (ALLOC_BURSTY_MON_TIMER_ROUND) == 0) /* check point */
                {
                    /* if allocBurstyCnt exceeds half, report true */
                    if (ubmStats->abSts.cnt > (ALLOC_BURSTY_MON_TIMER_ROUND / 2 ))
                    {
                        isAlarmOn = true;
                    }
                    else
                    {
                        isAlarmOn = false;
                    }

                    ubmStats->abSts.cnt = 0;
                    ubmStats->abSts.totalRate = 0;
                }
                break;

            case UBM_ALM_PKT_DROP:
                isAlarmOn = evtTbl->alert[j]; /* keep old status */
                if (worstState.pktDropRate > threshold_dbl)
                {
                    isAlarmOn_tmp = true;
                }

                /* break if pktDrop status not changed */
                if (isAlarmOn == isAlarmOn_tmp)
                {
                    break;
                }

                /* go ahead if pktDrop status changed */
                if (!is_linkBwStats_valid)
                {
                    start_linkBwScan();

                    if (atomic_read(&g_linkBwScanStatus) == LBSS_DONE)
                    {
                        memcpy(&linkBwStats, &g_linkBwStats, sizeof(BCM_Ploam_BW_Mon_Link_Stats));
                        is_linkBwStats_valid = true;
                    }
                }

                if (is_linkBwStats_valid)
                {
                    isAlarmOn = isAlarmOn_tmp;

                    /* only restore to init state when linkBwStats is valid from the first allocId */
                    if (j == 0)
                    {
                        memset(&g_linkBwStats, 0, sizeof(BCM_Ploam_BW_Mon_Link_Stats));
                        g_linkBwScanStatus = LBSS_INIT;
                    }
                }
                break;

            case UBM_ALM_Q_OVER_THRESH:
                if (evtSts.alloc_id_queue_occupancy & tcont_pos)
                {
                    isAlarmOn = true;
                }
                break;

            default:
                BAS_LOG_ERROR(("Invalid ubm event index(%d)!\n", i));
                continue;
            }

            if (evtTbl->alert[j] != isAlarmOn)
            {
                struct timeval tvCurr = {0};
                evtStats_t *stats = NULL;

                BAS_Mutex_Lock(g_ubmEventMutex);

                evtTbl->alert[j] = isAlarmOn;
                stats = &evtTbl->stats[j];
                gettimeofday(&tvCurr, NULL);
                if (isAlarmOn)
                {
                    stats->tvStart.tv_sec = tvCurr.tv_sec;
                    stats->num++;
                }
                else
                {
                    stats->duration += (tvCurr.tv_sec - stats->tvStart.tv_sec);
                    stats->tvStart.tv_sec = 0;
                }

                BAS_Mutex_Unlock(g_ubmEventMutex);

                /* suppress UBM event storms.
                ** don't need to get g_ubmEventMutex to protect reportPairNum and isRaised because no other threads access them.
                */
                if (((reportsThrottle != 0) && ((stats->reportPairNum + 1) > reportsThrottle)) ||
                    (!isAlarmOn && !stats->isRaised))
                {
                    /* skip reporting to server, only update event stats */
                    BAS_LOG_TRACE(("UBM Evt: allocId=%d, suppress %s(%d), reportPairNum=%d\n", ubmStats->allocId_mon->allocId, evtTbl->name, isAlarmOn, stats->reportPairNum));
                    continue;
                }

                if (isAlarmOn)
                {
                    stats->isRaised = true;
                }
                else
                {
                    stats->isRaised = false;
                    stats->reportPairNum++;
                }

                if (info == NULL)
                {
                    info = BAS_Object_Create();
                    BAS_Object_AddUint32(info, "tcontId", ubmStats->allocId_mon->tcontId);
                    BAS_Object_AddUint32(info, "allocId", ubmStats->allocId_mon->allocId);
                }
                BAS_Object_AddBool(info, evtTbl->name, isAlarmOn);
                BAS_LOG_TRACE(("UBM Evt: allocId=%d, %s(%d)\n", ubmStats->allocId_mon->allocId, evtTbl->name, isAlarmOn));
            }
        }

        /* continue to check next allocId if no any alarm */
        if (info == NULL)
        {
            continue;
        }

        /* go ahead if an alarm occurs */
        rawData = BAS_Object_AddObject(info, "rawData");
        if ((rawData != NULL) && (ubmStats != NULL))
        {
            /* populate all event's current status */
            for (i = UBM_ALM_MIN; i < UBM_ALM_MAX; i++)
            {
                evtTbl = &g_ubmEventTable[i];
                BAS_Object_AddBool(rawData, evtTbl->name, evtTbl->alert[j]);
            }

            BAS_Object_AddUint64(rawData, "avgReqUsRatebps", worstState.reqUsRate);
            BAS_Object_AddUint64(rawData, "avgAllocUsRatebps", worstState.allocUsRate);
            BAS_Object_AddDouble(rawData, "avgAllocLessRate", precisionLimit(worstState.allocLessRate, 3));
            BAS_Object_AddUint64(rawData, "avgAllocLinkUsRatebps", linkBwStats.total_bw_mixed);
            BAS_Object_AddUint64(rawData, "physicalLinkUsRatebps", get_phyLinkUsRate());
            BAS_Object_AddUint32(rawData, "avgAllocLatencyMicroSec", worstState.allocLatency);
            BAS_Object_AddDouble(rawData, "avgAllocBurstyRate", precisionLimit(SAFE_DIV(ubmStats->abSts.totalRate, ubmStats->abSts.cnt), 3));
            BAS_Object_AddDouble(rawData, "avgPacketsDropRate", precisionLimit(worstState.pktDropRate, 6));
            BAS_Object_AddUint64(rawData, "avgAboveOccThreshByte", worstState.aboveThreshByte);
        }

        message = BAS_Message_Create();
        BAS_Message_SetVersion(message, GPON_EVENT_VERSION);
        BAS_Message_SetName(message, XPON_UBM_ALM);
        BAS_Message_SetData(message, info);

        BAS_LOG_TRACE(("Send event: %s\n", XPON_UBM_ALM));
        BAS_Service_SendEvent(g_client, g_gponService, message);
    }
}

static bool onUbmEvt(void)
{
    ubmEventTable_t *evtTbl;
    BCM_Ploam_BwMonSetReporting info;
    int32_t q_thr_in_percents;
    int ret = 0;

    if (!g_isUbmStarted)
    {
        BAS_LOG_MSG(("%s: UBM not enabled. do nothing!\n", __FUNCTION__));
        return false;
    }

    evtTbl = &g_ubmEventTable[UBM_ALM_Q_OVER_THRESH];

    ret = BAS_Events_GetParamNumber(g_client, XPON_UBM_ALM, evtTbl->tName, &q_thr_in_percents);
    if (ret != Bcc_Success)
    {
        BAS_LOG_ERROR(("Invalid cfg for UBM %s alerts!\n", evtTbl->tName));
        return false;
    }

    memset(&info, 0, sizeof(info));
    info.report = report_q_occ; /* only use report_q_occ type in ubm */
    info.holdoff_time_in_usec = g_ubmConf.t3Ms * 1000 * BCM_Ploam_BW_Mon_MAX_STAT_REC;
    info.q_thr_in_percents = (uint32_t)q_thr_in_percents;
    ret = gponCtl_setReportingUsBwMonitor(&info);
    if (ret != 0)
    {
        BAS_LOG_ERROR(("Set ubm event reporting failed!\n"));
        return false;
    }

    return true;
}

int get_ubmActiveEvts(int index, char *activeEvents, int size)
{
    ubmEventTable_t *evtTbl;
    bool isAlarmOn;
    int off = 0, freeSize = 0;
    int i;

    BAS_Mutex_Lock(g_ubmEventMutex);

    for (i = UBM_ALM_MIN; i < UBM_ALM_MAX; i++)
    {
        evtTbl = &g_ubmEventTable[i];
        isAlarmOn = evtTbl->alert[index];
        if (isAlarmOn)
        {
            freeSize = size - off;
            if (freeSize == 0)
            {
                BAS_LOG_ERROR(("Buff Overrun!\n"));
                off = -1;
                goto exit;
            }

            off += snprintf(&activeEvents[off], freeSize, "%s%s", (off != 0) ? ", " : "", evtTbl->name);
        }
    }

exit:
    BAS_Mutex_Unlock(g_ubmEventMutex);
    return off;
}

void get_ubmEvtStats(int index, ubmEvtStats_t *evtStats)
{
    ubmEventTable_t *evtTbl;
    evtStats_t *stats_in;
    ubmEvtStats_t *stats_out;
    bool isAlarmOn;
    int i;

    BAS_Mutex_Lock(g_ubmEventMutex);

    for (i = UBM_ALM_MIN; i < UBM_ALM_MAX; i++)
    {
        evtTbl = &g_ubmEventTable[i];
        stats_in = &evtTbl->stats[index];
        stats_out = &evtStats[i];

        stats_out->name = evtTbl->name;
        stats_out->duration = stats_in->duration;
        stats_out->num = stats_in->num;

        isAlarmOn = evtTbl->alert[index];
        if (isAlarmOn)
        {
            struct timeval tvCurr = {0};

            gettimeofday(&tvCurr, NULL);
            stats_out->duration += (tvCurr.tv_sec - stats_in->tvStart.tv_sec);
        }
    }

    BAS_Mutex_Unlock(g_ubmEventMutex);
}

static BAS_Timer start_timer_ubmEvt(BAS_EventLoop loop)
{
    BAS_LOG_MSG(("Start UBM EVT Timer\n"));
    return BAS_EventLoop_StartTimer(loop, onUbmEvtTimer,
                TIMER_UBM_TIMEOUT_S * 1000, TIMER_UBM_REPEAT_S * 1000, NULL);
}

static void stop_timer_ubmEvt(BAS_EventLoop loop)
{
    BAS_LOG_MSG(("Stop UBM EVT Timer\n"));
    BAS_EventLoop_StopTimer(loop, _timer_ubmEvt);
    _timer_ubmEvt = NULL;
}

void start_evtProc_gponUbm(BAS_EventLoop loop)
{
    if (BAS_Events_GetEnabled(g_client, XPON_UBM_ALM) && (_timer_ubmEvt == NULL) && onUbmEvt())
    {
        _timer_ubmEvt = start_timer_ubmEvt(loop);
    }
}

void stop_evtProc_gponUbm(BAS_EventLoop loop)
{
    if (_timer_ubmEvt)
    {
        stop_timer_ubmEvt(loop);
    }
}

void update_evtProc_gponUbm(BAS_EventLoop loop)
{
    if (BAS_Events_GetEnabled(g_client, XPON_UBM_ALM) && (_timer_ubmEvt == NULL) && onUbmEvt())
    {
        _timer_ubmEvt = start_timer_ubmEvt(loop);
    }
    else if (!BAS_Events_GetEnabled(g_client, XPON_UBM_ALM) && _timer_ubmEvt)
    {
        stop_timer_ubmEvt(loop);
    }
}

bool gpon_isUbmStarted(void)
{
    return atomic_read(&g_isUbmStarted);
}

void gpon_ubmStats_lock(void)
{
    BAS_Mutex_Lock(g_ubmStatsMutex);
}

void gpon_ubmStats_unlock(void)
{
    BAS_Mutex_Unlock(g_ubmStatsMutex);
}

ubmStats_t *gpon_ubmStats_get(int index)
{
    if (index >= MAX_UBM_MON_ALLOC_ID_NUM)
    {
        BAS_LOG_ERROR(("ERR: index(%d) out of range(%d)\n", index, MAX_UBM_MON_ALLOC_ID_NUM));
        return NULL;
    }

    return g_ubmStats[index];
}

/* Clear and re-init ubmHistStats
** Note: requires to invoke when holding gpon_ubmStats_lock
*/
void gpon_ubmHistStats_clear(ubmHistStats_t *ubmHtSts, ubmEvtStats_t *evtStats)
{
    if (ubmHtSts == NULL)
    {
        BAS_LOG_ERROR(("ERR: NULL pointer!\n"));
        return;
    }

    BAS_LOG_TRACE(("clear ubmHistStats\n"));

    /* clear */
    memset(ubmHtSts, 0, sizeof(ubmHistStats_t));

    /* re-init */
    ubmHtSts->reqUsRate_min = U64_MAX;
    ubmHtSts->allocUsRate_min = U64_MAX;
    ubmHtSts->allocSize_min = U64_MAX;
    ubmHtSts->allocLatency_min = U32_MAX;
    ubmHtSts->aboveThreshByte_min = U64_MAX;
    memcpy(ubmHtSts->evtStats, evtStats, sizeof(ubmEvtStats_t) * UBM_ALM_MAX);
}

/*
 * Custom service: get ubm configuration, e.g.
 * bas-s> request gpon ubmGet
 */
void gpon_csHandler_ubmGet(BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    BAS_ArrayHandle arrAllocIds;
    int i;

    // MetadataHandle is the actual data that goes up to portal
    BAS_ObjectHandle root = BAS_Object_Create();

    BAS_Mutex_Lock(g_ubmConf.mutex);

    BAS_Object_AddUint32(root, "enable", g_ubmConf.isUbmEnable);
    BAS_Object_AddUint32(root, "t2Ms", g_ubmConf.t2Ms);
    BAS_Object_AddUint32(root, "t3Ms", g_ubmConf.t3Ms);
    BAS_Object_AddUint32(root, "t3cMs", g_ubmConf.t3cMs);
    BAS_Object_AddUint32(root, "recordSec", g_ubmConf.recordSec);
    arrAllocIds = BAS_Object_AddArray(root, "allocIds");
    for (i = 0; i < g_ubmConf.allocIdNum; i++)
    {
        BAS_ObjectHandle objItem = NULL;

        objItem = BAS_Array_AddObject(arrAllocIds);
        if (objItem == NULL)
        {
            BAS_LOG_WARNING(("Failed to add objItem(%d)!\n", i));
            continue;
        }

        BAS_Object_AddUint32(objItem, "allocId", g_ubmConf.allocIds[i].allocId);
        BAS_Object_AddUint32(objItem, "slaMinMbps", (uint32_t)(g_ubmConf.allocIds[i].slaMin >> 20)); /* bps -> Mbps */
        BAS_Object_AddUint32(objItem, "slaMaxMbps", (uint32_t)(g_ubmConf.allocIds[i].slaMax >> 20)); /* bps -> Mbps */
    }

    BAS_Mutex_Unlock(g_ubmConf.mutex);

    // passes ownership to caller so no need to close
    BAS_Message_SetData(resp, root);
}

/*
 * Custom service: set ubm configuration, e.g.
 * bas-s> request gpon ubmSet enable=1 t2Ms=1000 t3Ms=10 t3cMs=100 recordSec=2 \
 *            allocIds=[{"allocId":1024,"slaMinMbps":10,"slaMaxMbps":100},{"allocId":1025,"slaMinMbps":10,"slaMaxMbps":100}]
 * A subset of params is supported.
 */
void gpon_csHandler_ubmSet(BAS_MessageHandle req, BAS_MessageHandle resp, void *context)
{
    BAS_ObjectHandle root = NULL;
    BAS_ObjectHandle objReq = NULL;
    BAS_ArrayHandle arrAllocIds = NULL;
    uint32_t t2Ms;
    uint32_t t3Ms;
    uint32_t t3cMs;
    uint32_t isUbmEnable = false;
    uint32_t recordSec;
    int allocIdNum;
    int i, ret = 0;

    bool t2Ms_change = false;
    bool t3Ms_change = false;
    bool t3cMs_change = false;
    bool isUbmEnable_change = false;
    bool recordSec_change = false;
    bool allocId_change = false;
    bool cache_change = false;


    objReq = BAS_Message_GetData(req);

    BAS_Mutex_Lock(g_ubmConf.mutex);

    if (BAS_Object_GetUint32(objReq, "enable", &isUbmEnable) && (isUbmEnable != g_ubmConf.isUbmEnable))
    {
        isUbmEnable_change = true;
        g_ubmConf.isUbmEnable = isUbmEnable;
    }
    if (BAS_Object_GetUint32(objReq, "t2Ms", &t2Ms) && (t2Ms != g_ubmConf.t2Ms))
    {
        t2Ms_change = true;
        g_ubmConf.t2Ms = t2Ms;
    }
    if (BAS_Object_GetUint32(objReq, "t3Ms", &t3Ms) && (t3Ms != g_ubmConf.t3Ms))
    {
        t3Ms_change = true;
        g_ubmConf.t3Ms = t3Ms;
    }
    if (BAS_Object_GetUint32(objReq, "t3cMs", &t3cMs) && (t3cMs != g_ubmConf.t3cMs))
    {
        t3cMs_change = true;
        if (t3cMs < g_ubmConf.t3Ms)
        {
            BAS_LOG_WARNING(("Invalid setting! t3cMs(%d) < t3Ms(%d). Force t3cMs = t3Ms.\n", t3cMs, g_ubmConf.t3Ms));
            g_ubmConf.t3cMs = g_ubmConf.t3Ms;
        }
        else
        {
            g_ubmConf.t3cMs = t3cMs;
        }
    }
    if (BAS_Object_GetUint32(objReq, "recordSec", &recordSec) && (recordSec != g_ubmConf.recordSec))
    {
        recordSec_change = true;
        g_ubmConf.recordSec = recordSec;
        g_ubmEventTable[UBM_ALM_ALLOC_LESS].intvl = recordSec;
    }
    BAS_LOG_MSG(("UBM: enable=%d, t2Ms=%d, t3Ms=%d, t3cMs=%d, recordSec=%d\n",
        g_ubmConf.isUbmEnable, g_ubmConf.t2Ms, g_ubmConf.t3Ms, g_ubmConf.t3cMs, g_ubmConf.recordSec));

    if (g_ubmConf.t2Ms > (g_ubmConf.recordSec * 1000))
    {
        BAS_LOG_ERROR(("Invalid params! t2Ms should < (recordSec * 1000)\n"));
        ret = -1;
        goto exit;
    }

    arrAllocIds = BAS_Object_GetArray(objReq, "allocIds");
    if (arrAllocIds != NULL)
    {
        allocId_change = true;

        if (!BAS_Array_GetSize(arrAllocIds, &allocIdNum) || (allocIdNum == 0))
        {
            BAS_LOG_ERROR(("Failed to get allocId Num!\n"));
            ret = -1;
            goto exit;
        }

        if (allocIdNum > (int)(sizeof(g_ubmConf.allocIds) / sizeof(g_ubmConf.allocIds[0])))
        {
            BAS_LOG_ERROR(("Invalid allocId Num %d exceeds capacity!\n", allocIdNum));
            ret = -1;
            goto exit;
        }

        for (i = 0; i < allocIdNum; i++)
        {
            BAS_ObjectHandle objItem = NULL;
            uint32_t val32;

            objItem = BAS_Array_GetObject(arrAllocIds, i);
            if (objItem == NULL)
            {
                BAS_LOG_WARNING(("Failed to get allocId(%d) object!\n", i));
                continue;
            }

            if (BAS_Object_GetUint32(objItem, "allocId", &val32))
            {
                g_ubmConf.allocIds[i].allocId = val32;
                BAS_LOG_MSG(("UBM: mon allocId=%d\n", val32));
            }

            if (BAS_Object_GetUint32(objItem, "slaMinMbps", &val32))
            {
                g_ubmConf.allocIds[i].slaMin = (uint64_t)(val32 << 20); /* Mbps -> bps */
            }

            if (BAS_Object_GetUint32(objItem, "slaMaxMbps", &val32))
            {
                g_ubmConf.allocIds[i].slaMax = (uint64_t)(val32 << 20); /* Mbps -> bps */
            }

            BAS_Object_Destroy(objItem);
        }
    }

    if (allocId_change || t3cMs_change || recordSec_change)
    {
        cache_change = true;
        /* stop ubm first */
        if (g_isUbmStarted)
        {
            stop_ubm();
        }

        if (allocId_change)
        {
            /* don't change g_ubmConf.allocIdNum before stop_ubm!! */
            g_ubmConf.allocIdNum = (uint32_t)allocIdNum;
        }

        /* re-allocate ubm stats cache */
        clean_ubmStatsCache();
        alloc_ubmStatsCache();
    }

    if (t3Ms_change)
    {
        /* stop ubm, then re-start */
        if (g_isUbmStarted)
        {
            stop_ubm();
        }
    }

    if (isUbmEnable_change || cache_change || t3Ms_change)
    {
        if (g_ubmConf.isUbmEnable && (g_ubmConf.t2Ms > 0)) /* disable -> enable */
        {
            ret = start_ubm();
        }
        else if (!g_ubmConf.isUbmEnable) /* enable -> disable  */
        {
            stop_ubm();
        }
    }
    else if (g_ubmConf.isUbmEnable && t2Ms_change) /* modify */
    {
        BAS_LOG_MSG(("UBM: UpdateTimer\n"));
        BAS_EventLoop_UpdateTimer(_timer_ubmSampling, t2Ms);
    }

exit:

    if (arrAllocIds != NULL)
    {
        BAS_Array_Destroy(arrAllocIds);
    }

    BAS_Mutex_Unlock(g_ubmConf.mutex);

    // MetadataHandle is the actual data that goes up to portal
    root = BAS_Object_Create();
    BAS_Object_AddString(root, "ret", (ret == 0) ? "SUCC" : "FAIL");

    // passes ownership to caller so no need to close
    BAS_Message_SetData(resp, root);
}

/*
 * Set ubm configuration via bas profile(optional)
 * - "cfgActived": ture/false, use/ignore ubm configurations from profile
 * - "enabled": ture/false, enable/disable UBM on ALL Tconts
 * - "tcontIds": SLA info, if missing, use default SLA
 */
void gpon_ubm_set(BAS_EventLoop loop)
{
    BCM_Ploam_AllocIDs info_allocIDs;
    BAS_ObjectHandle objUbmCfg = NULL;
    BAS_ArrayHandle arrTcontIds = NULL;
    bool isUbmCfgActived = false;
    bool isUbmEnable = false;
    int tcontIdNum = 0;
    uint32_t allocIdNum = 0;
    int i, j;
    int ret = 0;

    bool isUbmEnable_change = false;
    bool cache_change = false;

    objUbmCfg = BAS_Client_GetConfiguration(g_client, "services:gpon:ubm");
    if (objUbmCfg == NULL)
    {
        BAS_LOG_TRACE(("Unable to retrieve UBM services configuration\n"));
        return;
    }

    BAS_Mutex_Lock(g_ubmConf.mutex);

    if (!BAS_Object_GetBool(objUbmCfg, "cfgActived", &isUbmCfgActived) || (!isUbmCfgActived))
    {
        /* do nothing */
        goto exit;
    }

    BAS_LOG_MSG(("UBM: config from profile\n"));

    if (BAS_Object_GetBool(objUbmCfg, "enabled", &isUbmEnable) && (isUbmEnable != g_ubmConf.isUbmEnable))
    {
        BAS_LOG_MSG(("UBM: enabled=%d\n", isUbmEnable));
        isUbmEnable_change = true;
        g_ubmConf.isUbmEnable = isUbmEnable;
    }

    /* enable UBM on ALL Tconts */
    if (isUbmEnable_change && isUbmEnable)
    {
        ret = gponCtl_getAllocIds(&info_allocIDs);
        if (ret != 0)
        {
            BAS_LOG_ERROR(("Fail to get AllocIds from driver! ret=%d\n", ret));
            goto exit;
        }

        if (info_allocIDs.numAllocIDs == 0)
        {
            BAS_LOG_WARNING(("No any AllocIDs in driver!\n"));
            goto exit;
        }

        for (j = 0; j < info_allocIDs.numAllocIDs && j < BCM_PLOAM_NUM_DATA_TCONTS; j++)
        {
            /* skip management allocId */
            if (info_allocIDs.management[j])
            {
                continue;
            }

            BAS_LOG_MSG(("UBM: mon tcontId=%d allocId=%d\n",
                        info_allocIDs.tcontIDs[j], info_allocIDs.allocIDs[j]));
            g_ubmConf.allocIds[allocIdNum].tcontId = info_allocIDs.tcontIDs[j];
            g_ubmConf.allocIds[allocIdNum].allocId = info_allocIDs.allocIDs[j];
            allocIdNum++;
        }

        if (allocIdNum == 0)
        {
            BAS_LOG_WARNING(("No any data AllocIDs in driver!\n"));
            g_ubmConf.isUbmEnable = false;
            goto exit;
        }

        /* allocate cache */
        cache_change = true;

        /* stop ubm first */
        if (g_isUbmStarted)
        {
            stop_ubm();
        }

        /* don't change g_ubmConf.allocIdNum before stop_ubm!! */
        g_ubmConf.allocIdNum = allocIdNum;

        /* re-allocate ubm stats cache */
        clean_ubmStatsCache();
        alloc_ubmStatsCache();
    }

    /* try to fetch SLA setting from profile: tcontIds array.
    ** if missing,  use default SLA settings.
    */
    if (!isUbmEnable)
    {
        goto skip_fetch_sla;
    }

    arrTcontIds = BAS_Object_GetArray(objUbmCfg, "tcontIds");
    if (arrTcontIds == NULL)
    {
        BAS_LOG_WARNING(("Fail to get tcontIds array object!\n"));
        goto skip_fetch_sla;
    }

    if (!BAS_Array_GetSize(arrTcontIds, &tcontIdNum))
    {
        BAS_LOG_WARNING(("Failed to get tcontIds array size!\n"));
        goto skip_fetch_sla;
    }

    if (tcontIdNum == 0)
    {
        BAS_LOG_WARNING(("Failed to get tcontIdNum!\n"));
        goto skip_fetch_sla;
    }

    for (i = 0; i < g_ubmConf.allocIdNum; i++)
    {
        for (j = 0; j < tcontIdNum; j++)
        {
            BAS_ObjectHandle objItem = NULL;
            uint32_t val32;

            objItem = BAS_Array_GetObject(arrTcontIds, j);
            if (objItem == NULL)
            {
                BAS_LOG_WARNING(("Failed to get tcontId(%d) object!\n", j));
                continue;
            }

            if ((BAS_Object_GetUint32(objItem, "tcontId", &val32)) &&
                (g_ubmConf.allocIds[i].tcontId == val32))
            {
                if (BAS_Object_GetUint32(objItem, "slaMinMbps", &val32))
                {
                    g_ubmConf.allocIds[i].slaMin = (uint64_t)(val32 << 20); /* Mbps -> bps */
                }

                if (BAS_Object_GetUint32(objItem, "slaMaxMbps", &val32))
                {
                    g_ubmConf.allocIds[i].slaMax = (uint64_t)(val32 << 20); /* Mbps -> bps */
                }

                BAS_Object_Destroy(objItem);
                break;
            }

            BAS_Object_Destroy(objItem);
        }
    }

skip_fetch_sla:

    if (isUbmEnable_change || cache_change)
    {
        if (g_ubmConf.isUbmEnable && (g_ubmConf.t2Ms > 0)) /* disable -> enable */
        {
            ret = start_ubm();
        }
        else if (!g_ubmConf.isUbmEnable) /* enable -> disable  */
        {
            stop_ubm();
        }
    }

exit:

    BAS_Mutex_Unlock(g_ubmConf.mutex);

    if (arrTcontIds != NULL)
    {
        BAS_Array_Destroy(arrTcontIds);
    }

    if (objUbmCfg != NULL)
    {
        BAS_Object_Destroy(objUbmCfg);
    }
}

void gpon_ubmInit(void)
{
    if (g_ubmConf.mutex == NULL)
    {
        g_ubmConf.mutex = BAS_Mutex_Create();
    }

    if (g_ubmStatsMutex == NULL)
    {
        g_ubmStatsMutex = BAS_Mutex_Create();
    }

    if (g_ubmEventMutex == NULL)
    {
        g_ubmEventMutex = BAS_Mutex_Create();
    }

    if (gponCtl_getStackMode(&g_stackMode) != 0)
    {
        BAS_LOG_ERROR(("Get stackMode failed!"));
    }
}

void gpon_ubmUnInit(void)
{
    if (g_isUbmStarted)
    {
        stop_ubm();
    }

    if (g_ubmConf.mutex != NULL)
    {
        BAS_Mutex_Destroy(g_ubmConf.mutex);
    }

    if (g_ubmStatsMutex != NULL)
    {
        BAS_Mutex_Destroy(g_ubmStatsMutex);
    }

    if (g_ubmEventMutex != NULL)
    {
        BAS_Mutex_Destroy(g_ubmEventMutex);
    }
}
