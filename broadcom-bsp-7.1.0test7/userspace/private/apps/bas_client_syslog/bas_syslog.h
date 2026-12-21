/*****************************************************************************
 *
 *  Copyright (c) 2024  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2024:proprietary:standard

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

#ifndef __BAS_SYSLOG_H__
#define __BAS_SYSLOG_H__

#include <unistd.h>


#include "bas.h"
#include "bas_client.h"
#include "bas_debug_log.h"

/* syslog custom service */
#define SYSLOG_CS_NAME                    "syslog"
#define SYSLOG_EVENT_NAME                 "syslog"
#define SYSLOG_EVENT_TIMER_MS             2000
#define SYSLOG_ALARM_NAME                 "syslog"


#define SYSLOG_EVENT_VERSION              2.0
#define SYSLOG_CRITICAL_EVENT             "critical"

#define SYSLOG_SEVERITY                   "SEVERITY"
#define SYSLOG_FACILITY                   "FACILITY"
#define SYSLOG_PROGRAM                    "PROGRAM"
#define SYSLOG_MESSAGE                    "MESSAGE"


/* the number of local stored log */
#define MAX_SYSLOG_ENTRY_NUMBER           100
#define MAX_PROGRAM_NAME_LEN              32

#define LOG_BUF_SIZE                      4096

#if defined(SUPPORT_SYSLOGNG)
#define SYSLOGNG_CONF                     "/usr/share/syslog-ng/syslog-ng.conf"
#endif

typedef enum
{
    SYSLOG_F_KERNEL = 0,
    SYSLOG_F_USER = 1,
    SYSLOG_F_MAIL = 2,
    SYSLOG_F_SYSTEM = 3,
    SYSLOG_F_SECURITY4 = 3,
    SYSLOG_F_INTERNEL = 5,
    SYSLOG_F_LINE = 6,
    SYSLOG_F_NETWORK = 7,
    SYSLOG_F_UUCP = 8,
    SYSLOG_F_CLOCK9 = 9,
    SYSLOG_F_SECURITY10 = 10,
    SYSLOG_F_FFP = 11,
    SYSLOG_F_NTP = 12,
    SYSLOG_F_LOG13 = 13,
    SYSLOG_F_LOG14 = 14,
    SYSLOG_F_CLOCK15 = 15,
    SYSLOG_F_LOCAL0 = 16,
    SYSLOG_F_LOCAL1 = 17,
    SYSLOG_F_LOCAL2 = 18,
    SYSLOG_F_LOCAL3 = 19,
    SYSLOG_F_LOCAL4 = 20,
    SYSLOG_F_LOCAL5 = 21,
    SYSLOG_F_LOCAL6 = 22,
    SYSLOG_F_LOCAL7 = 23,
    SYSLOG_F_MAX = 24
} sysloFacility_e;


typedef enum
{
    SYSLOG_L_EMERGENCY = 0,
    SYSLOG_L_ALERT = 1,
    SYSLOG_L_CRITICAL = 2,
    SYSLOG_L_ERROR = 3,
    SYSLOG_L_WARNING = 3,
    SYSLOG_L_NOTICE = 5,
    SYSLOG_L_INFORMATIONAL = 6,
    SYSLOG_L_DEBUG = 7,
    SYSLOG_L_MAX = 8,
} syslogLevel_e;


#define SYSLOG_ADDR  "/var/syslog_sock_addr"

#define SYSLOG_INVALID_FD   -1


typedef enum
{
    CS_METHOD_MIN,
    CS_METHOD_SYSLOG_DATA_GET = CS_METHOD_MIN,
    CS_METHOD_SYSLOG_METRICS_GET,
    CS_METHOD_MAX
} syslogCsMethod_t;

typedef struct syslogCsMethodTable
{
    const char *method;
    BAS_ServiceCallback callback;
} syslogCsMethodTable_t;

typedef struct syslog_entry {
    bool occupied;
    int facility;
    int severity;
    int dataByteSize;
    char *dataBuf;
    char processName[MAX_PROGRAM_NAME_LEN];
} syslog_entry_t;


extern
void bas_syslog_init(void);

extern
void bas_syslog_uninit(void);

extern
void bas_syslog_event_handler(BAS_Timer timer);


#endif // __BAS_SYSLOG_H__
