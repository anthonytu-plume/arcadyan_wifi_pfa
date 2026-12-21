/*
* <:copyright-BRCM:2024:proprietary:standard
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

/*
*******************************************************************************
*
* File Name  : archer_score.c
*
* Description: Archer Score Driver
*
*******************************************************************************
*/

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/kthread.h>
#include <linux/bcm_log.h>
#include "archer_gpl.h"
#include "archer_gpl_hooks.h"
#define CC_ARCHER_DRIVER_BASIC
#include "archer_driver.h"
#include "blog_net.h"
#include "sysport_rsb.h"
#define CC_SYSPORT_PARSER_CONFIG_DEFAULTS
#include "sysport_parser.h"
#include "sysport_classifier.h"
#include "archer_score.h"

#if IS_ENABLED(CONFIG_BCM_SCORE)

#define ARCHER_SCORE_PROFILE_MAX  8

typedef struct {
    score_profile_cfg_t cfg;
    int valid;
} archer_score_profile_t;

typedef struct {
    archer_score_profile_t dcp[ARCHER_SCORE_PROFILE_MAX];
} archer_score_t;

static archer_score_t archer_score_g;

/**********************************************************************************
 *
 * SCORE HAL
 *
 **********************************************************************************/

#include "crossbow_telemetry.h"

#if defined(CC_CROSSBOW_TELEMETRY)

static int archer_score_hw_dcp_set(score_dcp_type_t score_dcp_type,
                                   uint32_t dcp_id, int enable)
{
    crossbow_telemetry_dcp_type_t crossbow_dcp_type;

    switch(score_dcp_type)
    {
        case DCP_TYPE_SCORE:
            crossbow_dcp_type = CROSSBOW_TELEMETRY_DCP_TYPE_SCORE;
            break;

        case DCP_TYPE_QSTAT:
            crossbow_dcp_type = CROSSBOW_TELEMETRY_DCP_TYPE_QSTAT;
            break;

        case DCP_TYPE_BNL:
            crossbow_dcp_type = CROSSBOW_TELEMETRY_DCP_TYPE_BNL;
            break;

        default:
            __logError("Invalid score_dcp_type %u", score_dcp_type);
            return -1;
    }

    return crossbow_telemetry_dcp_set(crossbow_dcp_type, dcp_id, enable);
}

#else /* !CC_CROSSBOW_TELEMETRY */

static int archer_score_hw_dcp_set(score_dcp_type_t score_dcp_type,
                                   uint32_t dcp_id, int enable)
{
    __logInfo("No Hardware support\n");

    return 0;
}

#endif /* CC_CROSSBOW_TELEMETRY */

/**********************************************************************************
 *
 * SCORE Profile
 *
 **********************************************************************************/

static int archer_score_profile_add(uint32_t *dcp_id_p,
                                    const score_profile_cfg_t *dcp_cfg_p)
{
    uint32_t dcp_id;

    for(dcp_id=0; dcp_id<ARCHER_SCORE_PROFILE_MAX; ++dcp_id)
    {
        archer_score_profile_t *dcp_p = &archer_score_g.dcp[dcp_id];

        if(!dcp_p->valid)
        {
            int ret;

            ret = archer_score_hw_dcp_set(dcp_cfg_p->common.dcp_type,
                                          dcp_cfg_p->common.dcp_id, 1);
            if(ret)
            {
                return ret;
            }

            dcp_p->cfg = *dcp_cfg_p;

            dcp_p->valid = 1;

            *dcp_id_p = dcp_id;

            return 0;
        }
    }

    return -1;
}

static int archer_score_profile_get(uint32_t dcp_id,
                                    score_profile_cfg_t *dcp_cfg_p)
{
    archer_score_profile_t *dcp_p = &archer_score_g.dcp[dcp_id];

    if(dcp_id >= ARCHER_SCORE_PROFILE_MAX)
    {
        __logError("Invalid dcp_id %u", dcp_id);

        return -1;
    }

    if(dcp_p->valid)
    {
        *dcp_cfg_p = dcp_p->cfg;

        return 0;
    }
    else
    {
        __logError("dcp_id %u is not in use", dcp_id);

        return -1;
    }
}

static int archer_score_profile_delete(uint32_t dcp_id)
{
    archer_score_profile_t *dcp_p = &archer_score_g.dcp[dcp_id];

    if(dcp_id >= ARCHER_SCORE_PROFILE_MAX)
    {
        __logError("Invalid dcp_id %u", dcp_id);

        return -1;
    }

    if(dcp_p->valid)
    {
        int ret;

        ret = archer_score_hw_dcp_set(dcp_p->cfg.common.dcp_type,
                                      dcp_p->cfg.common.dcp_id, 0);
        if(ret)
        {
            return ret;
        }

        dcp_p->valid = 0;

        return 0;
    }
    else
    {
        __logError("dcp_id %u is not in use", dcp_id);

        return -1;
    }
}

int archer_score_profile_apply(void)
{
    uint32_t dcp_id;

    for(dcp_id=0; dcp_id<ARCHER_SCORE_PROFILE_MAX; ++dcp_id)
    {
        archer_score_profile_t *dcp_p = &archer_score_g.dcp[dcp_id];

        if(dcp_p->valid)
        {
            int ret;

            ret = archer_score_hw_dcp_set(dcp_p->cfg.common.dcp_type,
                                          dcp_p->cfg.common.dcp_id, 1);
            if(ret)
            {
                return ret;
            }
        }
    }

    return 0;
}

int archer_score_is_qstat_enabled(uint32_t dcp_bitmap)
{
    uint32_t dcp_id;

    for(dcp_id=0; dcp_id<ARCHER_SCORE_PROFILE_MAX; ++dcp_id)
    {
        archer_score_profile_t *dcp_p = &archer_score_g.dcp[dcp_id];

        if(dcp_p->valid)
        {
            if(dcp_bitmap & (1 << dcp_p->cfg.common.dcp_id))
            {
                if(DCP_TYPE_QSTAT == dcp_p->cfg.common.dcp_type)
                {
                    return 1;
                }
            }
        }
    }

    return 0;
}

/**********************************************************************************
 *
 * SCORE Test
 *
 **********************************************************************************/

#if defined(CC_ARCHER_SCORE_TEST)

#define ARCHER_SCORE_TEST_QSTAT_DCP_ID  5

static void archer_score_test_qstat_profile_add(void)
{
    score_profile_cfg_t dcp_cfg;
    uint32_t dcp_id;

    dcp_cfg.common.dcp_id = ARCHER_SCORE_TEST_QSTAT_DCP_ID;
    dcp_cfg.common.dcp_type = DCP_TYPE_QSTAT;
//    dcp_cfg.common.dcp_type = DCP_TYPE_BNL;

    archer_gpl_score_profile_add(&dcp_id, &dcp_cfg);

    bcm_print("\n\tSCORE Test QSTAT: dcp_id %u\n\n", dcp_id);
}

void archer_score_test_context_set(void *arg_p)
{
    sysport_classifier_flow_context_t *context_p = arg_p;

    context_p->telemetry.score_key = 0xCAFE;
    context_p->telemetry.dcp_bitmap = (1 << ARCHER_SCORE_TEST_QSTAT_DCP_ID);
}

#endif /* CC_ARCHER_SCORE_TEST */

/**********************************************************************************
 *
 * Archer SCORE QSTAT (local)
 *
 **********************************************************************************/

#if defined(CC_ARCHER_SCORE_QSTAT)

#define ARCHER_SCORE_QSTAT_STREAM_MAX      4

#define ARCHER_SCORE_HISTOGRAM_COUNTER_0   1   // msec
#define ARCHER_SCORE_HISTOGRAM_COUNTER_1   5  // msec
#define ARCHER_SCORE_HISTOGRAM_COUNTER_2   10  // msec
#define ARCHER_SCORE_HISTOGRAM_COUNTER_3   15  // msec
#define ARCHER_SCORE_HISTOGRAM_COUNTER_4   20  // msec
#define ARCHER_SCORE_HISTOGRAM_COUNTER_5   25  // msec
#define ARCHER_SCORE_HISTOGRAM_COUNTER_6   30  // msec
#define ARCHER_SCORE_HISTOGRAM_COUNTER_7   40 // msec
#define ARCHER_SCORE_HISTOGRAM_COUNTER_8   50 // msec
#define ARCHER_SCORE_HISTOGRAM_COUNTER_9   200 // msec
#define ARCHER_SCORE_HISTOGRAM_COUNTER_10  600 // msec
//#define ARCHER_SCORE_HISTOGRAM_COUNTER_11  // msec

#define ARCHER_SCORE_HISTOGRAM_COUNTER_MAX 12

typedef struct {
    uint32_t counter[ARCHER_SCORE_HISTOGRAM_COUNTER_MAX];
} archer_score_histogram_t;

typedef struct {
    archer_score_histogram_t backup_queue;
    archer_score_histogram_t flow_ring;
    archer_score_histogram_t total;
} archer_score_dhd_histogram_t;

typedef struct {
    archer_score_dhd_histogram_t dhd;
    uint16_t valid;
    uint16_t score_stream_id;
} archer_score_qstat_stream_t;

typedef struct {
    archer_score_qstat_stream_t stream[ARCHER_SCORE_QSTAT_STREAM_MAX];
    int stream_index;
    int enabled;
} archer_score_qstat_t;

static archer_score_qstat_t archer_score_qstat_g;

static void archer_score_histogram_update(archer_score_histogram_t *histogram_p,
                                   uint16_t delay_ms)
{
    if(delay_ms < ARCHER_SCORE_HISTOGRAM_COUNTER_0)
    {
        histogram_p->counter[0]++;
    }
    else if(delay_ms < ARCHER_SCORE_HISTOGRAM_COUNTER_1)
    {
        histogram_p->counter[1]++;
    }
    else if(delay_ms < ARCHER_SCORE_HISTOGRAM_COUNTER_2)
    {
        histogram_p->counter[2]++;
    }
    else if(delay_ms < ARCHER_SCORE_HISTOGRAM_COUNTER_3)
    {
        histogram_p->counter[3]++;
    }
    else if(delay_ms < ARCHER_SCORE_HISTOGRAM_COUNTER_4)
    {
        histogram_p->counter[4]++;
    }
    else if(delay_ms < ARCHER_SCORE_HISTOGRAM_COUNTER_5)
    {
        histogram_p->counter[5]++;
    }
    else if(delay_ms < ARCHER_SCORE_HISTOGRAM_COUNTER_6)
    {
        histogram_p->counter[6]++;
    }
    else if(delay_ms < ARCHER_SCORE_HISTOGRAM_COUNTER_7)
    {
        histogram_p->counter[7]++;
    }
    else if(delay_ms < ARCHER_SCORE_HISTOGRAM_COUNTER_8)
    {
        histogram_p->counter[8]++;
    }
    else if(delay_ms < ARCHER_SCORE_HISTOGRAM_COUNTER_9)
    {
        histogram_p->counter[9]++;
    }
    else if(delay_ms < ARCHER_SCORE_HISTOGRAM_COUNTER_10)
    {
        histogram_p->counter[10]++;
    }
    else
    {
        histogram_p->counter[11]++;
    }
}

static void archer_score_histogram_dump(archer_score_histogram_t *histogram_p,
                                 const char *name)
{
    uint64_t samples = 0;
    int i;

    for(i=0; i<ARCHER_SCORE_HISTOGRAM_COUNTER_MAX; ++i)
    {
        samples += histogram_p->counter[i];
    }

    bcm_print("\n%s\n"
              "\t%ums : %u\n"
              "\t%ums : %u\n"
              "\t%ums : %u\n"
              "\t%ums : %u\n"
              "\t%ums : %u\n"
              "\t%ums : %u\n"
              "\t%ums : %u\n"
              "\t%ums : %u\n"
              "\t%ums : %u\n"
              "\t%ums : %u\n"
              "\t%ums : %u\n"
              "\t>%ums : %u\n"
              "\tSamples : %llu\n", name,
              ARCHER_SCORE_HISTOGRAM_COUNTER_0, histogram_p->counter[0],
              ARCHER_SCORE_HISTOGRAM_COUNTER_1, histogram_p->counter[1],
              ARCHER_SCORE_HISTOGRAM_COUNTER_2, histogram_p->counter[2],
              ARCHER_SCORE_HISTOGRAM_COUNTER_3, histogram_p->counter[3],
              ARCHER_SCORE_HISTOGRAM_COUNTER_4, histogram_p->counter[4],
              ARCHER_SCORE_HISTOGRAM_COUNTER_5, histogram_p->counter[5],
              ARCHER_SCORE_HISTOGRAM_COUNTER_6, histogram_p->counter[6],
              ARCHER_SCORE_HISTOGRAM_COUNTER_7, histogram_p->counter[7],
              ARCHER_SCORE_HISTOGRAM_COUNTER_8, histogram_p->counter[8],
              ARCHER_SCORE_HISTOGRAM_COUNTER_9, histogram_p->counter[9],
              ARCHER_SCORE_HISTOGRAM_COUNTER_10, histogram_p->counter[10],
              ARCHER_SCORE_HISTOGRAM_COUNTER_10, histogram_p->counter[11],
              samples);
}

static archer_score_qstat_stream_t *
archer_score_qstat_stream_get(score_hw_archer_qstat_data_dhd_t *qstat_p)
{
    uint32_t score_stream_id = qstat_p->score_stream_id;
    int free_stream_index = ARCHER_SCORE_QSTAT_STREAM_MAX;
    archer_score_qstat_stream_t *stream_p;
    int i;

    for(i=0; i<ARCHER_SCORE_QSTAT_STREAM_MAX; ++i)
    {
        stream_p = &archer_score_qstat_g.stream[i];

        if(stream_p->valid)
        {
            if(stream_p->score_stream_id == score_stream_id)
            {
                return stream_p;
            }
        }
        else
        {
            free_stream_index = i;
        }
    }

    if(free_stream_index != ARCHER_SCORE_QSTAT_STREAM_MAX)
    {
        stream_p = &archer_score_qstat_g.stream[free_stream_index];
    }
    else
    {
        stream_p = &archer_score_qstat_g.stream[archer_score_qstat_g.stream_index];

        if(++archer_score_qstat_g.stream_index == ARCHER_SCORE_QSTAT_STREAM_MAX)
        {
            archer_score_qstat_g.stream_index = 0;
        }
    }

    stream_p->valid = 1;

    stream_p->score_stream_id = score_stream_id;

    memset(&stream_p->dhd, 0, sizeof(archer_score_dhd_histogram_t));

    return stream_p;
}

static void archer_score_qstat_dump(void)
{
    int i;

    for(i=0; i<ARCHER_SCORE_QSTAT_STREAM_MAX; ++i)
    {
        archer_score_qstat_stream_t *stream_p = &archer_score_qstat_g.stream[i];

        if(stream_p->valid)
        {
            bcm_print("\nQSTAT_DHD[%d]: score_stream_id 0x%04X\n",
                      i, stream_p->score_stream_id);

            archer_score_histogram_dump(&stream_p->dhd.backup_queue, "Backup Queue");

            archer_score_histogram_dump(&stream_p->dhd.flow_ring, "Flow Ring");

            archer_score_histogram_dump(&stream_p->dhd.total, "Total");
        }
    }
}

void archer_score_qstat_dhd_push(score_hw_archer_qstat_data_dhd_t *qstat_p)
{
    if(archer_score_qstat_g.enabled)
    {
        archer_score_qstat_stream_t *stream_p = archer_score_qstat_stream_get(qstat_p);
        uint16_t backup_queue_delay = qstat_p->flow_ring_ts - qstat_p->backup_queue_ts;
        uint16_t flow_ring_delay = qstat_p->egress_ts - qstat_p->flow_ring_ts;
        uint16_t total_delay = qstat_p->egress_ts - qstat_p->ingress_ts;

        if(backup_queue_delay)
        {
            archer_score_histogram_update(&stream_p->dhd.backup_queue,
                                          ARCHER_TIMESTAMP_2_MSEC(backup_queue_delay));
        }

        archer_score_histogram_update(&stream_p->dhd.flow_ring,
                                      ARCHER_TIMESTAMP_2_MSEC(flow_ring_delay));

        archer_score_histogram_update(&stream_p->dhd.total,
                                      ARCHER_TIMESTAMP_2_MSEC(total_delay));

#if 0
        {
            uint16_t fwq_delay = qstat_p->backup_queue_ts - qstat_p->ingress_ts;

            bcm_print("TELEMETRY[%u][%u]: ID [0x%04x] TS [ING %u, BQ %u, FR %u, CMPL %u] "
                      "DELAY [FWQ %u, BQ %u, FR %u, TOTAL %u]\n",
                      qstat_p->radio_idx, qstat_p->flow_ring_id, qstat_p->score_stream_id,
                      qstat_p->ingress_ts, qstat_p->backup_queue_ts,
                      qstat_p->flow_ring_ts, qstat_p->egress_ts,
                      fwq_delay, backup_queue_delay, flow_ring_delay, total_delay);
        }
#endif
    }
}

static void archer_score_qstat_init(void)
{
    memset(&archer_score_qstat_g, 0, sizeof(archer_score_qstat_t));
}

static void archer_score_qstat_enable(int enable)
{
    if(enable)
    {
        archer_score_qstat_g.enabled = 1;
    }
    else
    {
        archer_score_qstat_init();

        archer_score_qstat_g.enabled = 0;
    }

    bcm_print("Archer QSTAT %s\n",
              archer_score_qstat_g.enabled ? "Enabled" : "Disabled");
}

#else /* !CC_ARCHER_SCORE_QSTAT */

static void archer_score_qstat_dump(void)
{
    __logError("Unavailable");
}

static void archer_score_qstat_enable(int enable)
{
    __logError("Unavailable");
}

#endif /* CC_ARCHER_SCORE_QSTAT */

/**********************************************************************************
 *
 * Initialization
 *
 **********************************************************************************/

int archer_score_construct(void)
{
    archer_gpl_score_hooks_t hooks;
    int ret;

    memset(&archer_score_g, 0, sizeof(archer_score_t));

#if defined(CC_ARCHER_SCORE_QSTAT)
    archer_score_qstat_init();
#endif

    hooks.profile_add = archer_score_profile_add;
    hooks.profile_get = archer_score_profile_get;
    hooks.profile_delete = archer_score_profile_delete;

    hooks.qstat_enable = archer_score_qstat_enable;
    hooks.qstat_dump = archer_score_qstat_dump;

    ret = archer_gpl_score_bind(&hooks);
    if(ret)
    {
        return ret;
    }

#if defined(CC_ARCHER_SCORE_TEST)
    archer_score_test_qstat_profile_add();
#endif

    return 0;
}

#else // !IS_ENABLED(CONFIG_BCM_SCORE)

int archer_score_is_qstat_enabled(uint32_t dcp_bitmap) {return 0;}
int archer_score_profile_apply(void) {return 0;}

#endif // !IS_ENABLED(CONFIG_BCM_SCORE)
