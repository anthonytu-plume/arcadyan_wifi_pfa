/*****************************************************************************
 *
 *  Copyright (c) 2025  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2025:proprietary:standard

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

#ifndef __BAS_POWER_H__
#define __BAS_POWER_H__

#include <inttypes.h>

#include "bas.h"
#include "bas_defines.h"
#include "bas_client.h"
#include "bas_debug_log.h"

#include "power_vendor.h"

/* For memcpy_s */
#include "genutil_bcmstdlib_s.h" 


#define MAX(a,b)        (((a) > (b)) ? (a) : (b))
#define MIN(a,b)        (((a) < (b)) ? (a) : (b))

#define SAFE_DIV(a, b)  (((b) != 0) ? ((a) / (b)) : 0)
#define SAFE_LOG10(x)   (((x) != 0) ? log10(x) : (-1000))
#define ARRAY_SIZE(x)   ((unsigned)(sizeof(x) / sizeof((x)[0])))

/* Unit: min. The duration of pwr mon records.
*  Need a bit bigger than powerHistory scheduler interval (15 min)
*/
#define PWR_MON_RECORD_DURATION_M 16

#define TIMER_PWR_MON_TIMEOUT_S          8
#define TIMER_PWR_MON_REPEAT_DEFAULT_S   60
#define TIMER_PWR_MON_REPEAT_MIN_S       2
#define TIMER_PWR_MON_REPEAT_MAX_S       180


/* If records are not all populated, init ptr to the beginning, otherwise init ptr to the oldest */
#define INIT_PWR_STATS_PTR(ptr) do                                             \
{                                                                              \
    if (g_pwrMonStats.pWr == NULL)                                             \
        ptr = NULL;                                                            \
    else if (g_pwrMonStats.pWr->uptime == 0)                                   \
        ptr = g_pwrMonStats.records;                                           \
    else                                                                       \
        ptr = g_pwrMonStats.pWr;                                               \
} while (0)

/* Increase */
#define INC_PWR_STATS_PTR(ptr) do                                              \
{                                                                              \
    ptr++;                                                                     \
    if (ptr > (g_pwrMonStats.records + g_pwrMonStats.maxNum - 1)) /* reach end */\
    {                                                                          \
        ptr = g_pwrMonStats.records; /* back to start */                       \
    }                                                                          \
} while (0)

/* Decrease */
#define DEC_PWR_STATS_PTR(ptr) do                                              \
{                                                                              \
    ptr--;                                                                     \
    if (ptr < g_pwrMonStats.records) /* reach head */                          \
    {                                                                          \
        ptr = g_pwrMonStats.records + g_pwrMonStats.maxNum - 1; /* back to end */\
    }                                                                          \
} while (0)


typedef struct pwrStats
{
    uint64_t uptime; /* millisec */
    float power;  /* watt */
    pwrState_t state;
    coreDvfs_t dvfs;
    double cpuTotalUsage; /* percent */
    uint16_t ifNum;
    ifStats_t *ifStats;
} pwrStats_t;

/* Power mon stats records */
typedef struct pwrMonStats
{
    uint16_t maxNum;       /* records max number */
    pwrStats_t *records;   /* records cache entry */
    pwrStats_t *pWr;       /* write pointer used in onPwrMonTimer() */
    pwrStats_t *pRd_evt;   /* read pointer used in onPwrEvtTimer() */
    pwrStats_t *pRd_hist;  /* read pointer used in tel_get_history() */
} pwrMonStats_t;


double precisionLimit(double x, int8_t weightLen);
bool isNumber(const char *str);
int do_cmd(char *cmd, char *out, int *outLen);
int find_arrayU16_maxValIdx(uint16_t *arr, int size);
BAS_ObjectHandle get_pwrCfgObj(void);
void pwrMonStats_lock(void);
void pwrMonStats_unlock(void);
void pwr_mon_start(BAS_EventLoop loop);
void pwr_mon_stop(BAS_EventLoop loop);
void pwr_mon_update(BAS_EventLoop loop);
void pwr_hist_sched_start(void);
void pwr_hist_sched_stop(void);
void pwr_hist_sched_update(void);
void bas_pwr_init(void);
void bas_pwr_unInit(void);

#endif /* ifndef __BAS_POWER_H__ */
