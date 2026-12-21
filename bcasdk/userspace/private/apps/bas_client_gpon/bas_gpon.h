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

#ifndef __BAS_GPON_H__
#define __BAS_GPON_H__

#include <unistd.h>
#include <math.h>


#include "bas.h"
#include "bas_client.h"
#include "bas_debug_log.h"


#define GPON_TELEMETRY_NAME             "gpon"
#define GPON_TELEMETRY_VERSION          2.0
#define GPON_TELEMETRY_DESCRIPTION      "Plugin that returns gpon data"

#define GPON_EVENT_NAME                 "gponEvent"
#define GPON_EVENT_VERSION              2.0

#define GPON_INIT_DATA_FILE             "/data/bas_gpon_init_data"
#define GPON_INIT_DATA_VERSION          2.0
#define CRC_CODE_LEN                    4
#define INIT_DATA_OPTTRX_RXPOWER        "optTrxRxPowerdBm"

#define BUFFER_LEN_16   16
#define BUFFER_LEN_32   32
#define BUFFER_LEN_64   64
#define BUFFER_LEN_512  512
#define SAFE_DIV(a, b)  (((b) != 0) ? ((a) / (b)) : 0)

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(x)   ((unsigned)(sizeof(x) / sizeof((x)[0])))
#endif

#define RATE_1G_BPS     (0x40000000ULL)

#define U32_MAX         ((uint32_t)~0U)
#define U64_MAX         ((uint64_t)~0ULL)
#define RollOverDiff(a, b, max)   (((a) >= (b)) ? ((a) - (b)) : ((max) - (b) + (a) + 1))
#define RollOverDiff32(a, b)      RollOverDiff(a, b, U32_MAX)
#define RollOverDiff64(a, b)      RollOverDiff(a, b, U64_MAX)

#define atomic_read(p)            __atomic_load_n(p, __ATOMIC_ACQUIRE)
#define atomic_set(p, val)        __atomic_store_n(p, val, __ATOMIC_RELEASE)
#define atomic_add(p, val)        __atomic_add_fetch(p, val, __ATOMIC_RELEASE)
#define atomic_sub(p, val)        __atomic_sub_fetch(p, val, __ATOMIC_RELEASE)
#define atomic_inc(p)             __atomic_add_fetch(p, 1, __ATOMIC_RELEASE)
#define atomic_dec(p)             __atomic_sub_fetch(p, 1, __ATOMIC_RELEASE)
#define atomic_sync()             __atomic_thread_fence(__ATOMIC_RELEASE)
#define atomic_sync_signal()      __atomic_signal_fence(__ATOMIC_RELEASE)

#define msleep(t) usleep((t) * 1000)


typedef enum
{
    TELEMETRY_RET_SUCCESS   = 0,
    TELEMETRY_RET_ERROR     = -1,
    TELEMETRY_RET_WARNING   = -10,
} telemetryRetCode_t;

/* gpon custom service */
#define GPON_CS_NAME                    GPON_TELEMETRY_NAME
typedef enum
{
    CS_METHOD_MIN,
    CS_METHOD_UBM_HELP = CS_METHOD_MIN,
    CS_METHOD_UBM_GET,
    CS_METHOD_UBM_SET,
    CS_METHOD_ALLOC_ID_GET, /* get Alloc Ids list */
    CS_METHOD_INIT_DATA,    /* add/del initData */
    CS_METHOD_MAX
} GponCsMethod_t;

typedef struct gponCsMethodTable
{
    const char *method;
    BAS_ServiceCallback callback;
} gponCsMethodTable_t;

typedef struct TrxStatus_s
{
    char type[10];
    char vn[18];      /* vendorName */
    char pn[18];      /* partNumber  */
    char rev[6];      /* vendorRevision */
    double temp;     /* temperature, celsius */
    double txPwr;    /* dBm */
    double rxPwr;    /* dBm */
    double voltage;  /* V */
    double bCurrent; /* mA */
} TrxStatus_t;

typedef struct initData_s
{
    bool   isInited;        /* initialized? */
    double optTrx_rxPwr;    /* dBm, optTrxRxPower */
} initData_t;

extern bool g_is_connected;

bool gpon_isDriverLoaded(void);
void gpon_telemetry_handler(BAS_MessageHandle req, BAS_MessageHandle resp);
int  gpon_get_transceiver_status(TrxStatus_t *trxStatus);
int  gpon_get_initData(initData_t *initData);
void appendInitData(BAS_ObjectHandle rawData);
void start_evtProc_gponStatus(BAS_EventLoop loop);
void stop_evtProc_gponStatus(BAS_EventLoop loop);
void update_evtProc_gponStatus(BAS_EventLoop loop);
void start_evtProc_trxStatus(BAS_EventLoop loop);
void stop_evtProc_trxStatus(BAS_EventLoop loop);
void update_evtProc_trxStatus(BAS_EventLoop loop);
void start_evtProc_gponUbm(BAS_EventLoop loop);
void stop_evtProc_gponUbm(BAS_EventLoop loop);
void update_evtProc_gponUbm(BAS_EventLoop loop);
void gpon_evtProc_start(BAS_EventLoop loop);
void gpon_evtProc_stop(BAS_EventLoop loop);
void gpon_evtProc_update(BAS_EventLoop loop);
void gpon_ubm_set(BAS_EventLoop loop);

double precisionLimit(double x, int8_t weightLen);

/* JSON doesn't support infinity. Use the value -1000 as the very low power */
#define NO_LASER_POWER_DBM   -1000.0
#define LASER_POWER_PROTECT(x) do{ \
                            if (x == -HUGE_VAL) \
                                x = NO_LASER_POWER_DBM; \
                            }while(0)                   

#endif // __BAS_GPON_H__
