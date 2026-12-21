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

#ifndef __BAS_EPON_H__
#define __BAS_EPON_H__

#include <unistd.h>
#include <math.h>


#include "bas.h"
#include "bas_client.h"
#include "bas_debug_log.h"


#define EPON_STATUS_NAME                "eponStatus"
#define EPON_STATS_NAME                 "eponStats"
#define EPON_TELEMETRY_VERSION          1

#define EPON_TELEMETRY_DESCRIPTION      "Plugin that returns epon data"

#define EPON_EVENT_NAME                 "eponEvent"
#define EPON_EVENT_VERSION              1

#define EPON_INIT_DATA_FILE             "/data/bas_epon_init_data"
#define EPON_INIT_DATA_VERSION          1
#define CRC_CODE_LEN                    4
#define INIT_DATA_OPTTRX_RXPOWER        "optTrxRxPowerdBm"

#define BUFFER_LEN_16   16
#define BUFFER_LEN_32   32
#define BUFFER_LEN_64   64
#define BUFFER_LEN_512  512

#define U32_MAX         ((uint32_t)~0U)
#define U64_MAX         ((uint64_t)~0ULL)
#define RollOverDiff(a, b, max)   (((a) >= (b)) ? ((a) - (b)) : ((max) - (b) + (a) + 1))
#define RollOverDiff32(a, b)      RollOverDiff(a, b, U32_MAX)
#define RollOverDiff64(a, b)      RollOverDiff(a, b, U64_MAX)


#define msleep(t) usleep((t) * 1000)


typedef enum
{
    TELEMETRY_RET_SUCCESS   = 0,
    TELEMETRY_RET_ERROR     = -1,
    TELEMETRY_RET_WARNING   = -10,
} telemetryRetCode_t;

/* epon custom service */
#define EPON_CS_NAME                    "epon"
typedef enum
{
    CS_METHOD_MIN,
    CS_METHOD_INIT_DATA = CS_METHOD_MIN,    /* add/del initData */
    CS_METHOD_MAX
} EponCsMethod_t;

typedef struct eponCsMethodTable
{
    const char *method;
    BAS_ServiceCallback callback;
} eponCsMethodTable_t;


typedef struct initData_s
{
    bool   isInited;        /* initialized? */
    double optTrx_rxPwr;    /* dBm, optTrxRxPower */
} initData_t;


void epon_schedule_start(void);
void epon_schedule_stop(void);
void epon_schedule_update(void);
void epon_status_handler(BAS_MessageHandle req, BAS_MessageHandle resp);
void epon_stats_handler(BAS_MessageHandle req, BAS_MessageHandle resp);
int  epon_get_initData(initData_t *initData);
void appendInitData(BAS_ObjectHandle rawData);
void start_evtProc_trxStatus(BAS_EventLoop loop);
void stop_evtProc_trxStatus(BAS_EventLoop loop);
void update_evtProc_trxStatus(BAS_EventLoop loop);
void epon_evtProc_start(BAS_EventLoop loop);
void epon_evtProc_stop(BAS_EventLoop loop);
void epon_evtProc_update(BAS_EventLoop loop);
double precisionLimit(double x, int8_t weightLen);
void start_evtProc_eponStatus(BAS_EventLoop loop);
void stop_evtProc_eponStatus(BAS_EventLoop loop);
void update_evtProc_eponStatus(BAS_EventLoop loop);

/* JSON doesn't support infinity. Use the value -1000 as the very low power */
#define NO_LASER_POWER_DBM   -1000.0
#define LASER_POWER_PROTECT(x) do{ \
                            if (x == -HUGE_VAL) \
                                x = NO_LASER_POWER_DBM; \
                            }while(0)                   

#endif // __BAS_EPON_H__
