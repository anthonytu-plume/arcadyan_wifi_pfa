/*****************************************************************************
 *
 *  Copyright (c) 2023  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:standard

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

#ifndef BAS_RG_PLUGIN_OPENPLAT_H_
#define BAS_RG_PLUGIN_OPENPLAT_H_

#include "bas_client.h"
#include "bcm_retcodes.h"

#define OPENPLAT_TELEMETRY_VERSION      2
#define OPENPLAT_TELEMETRY_NAME         "openplat"
#define OPENPLAT_TELEMETRY_DESCRIPTION  "Openplat plugin returns information on EE, DU and EU installed in the open platform system"

#define OPENPLAT_HELP_FILTER            "help"
#define OPENPLAT_EE_KEY_FILTER          "ee"
#define OPENPLAT_DU_KEY_FILTER          "du"
#define OPENPLAT_EU_KEY_FILTER          "eu"
#define OPENPLAT_REPO_KEY_FILTER        "repo"

#define OPENPLAT_SERVICE_LCM                        "lcm"
#define OPENPLAT_SERVICE_LCM_INSTALL                "InstallDU"
#define OPENPLAT_SERVICE_LCM_UNINSTALL              "Uninstall"
#define OPENPLAT_SERVICE_LCM_UPDATE                 "Update"
#define OPENPLAT_SERVICE_LCM_SET_REQUESTED_STATE    "SetRequestedState"
#define OPENPLAT_SERVICE_LCM_RESTOREDEFAULT         "RestoreDefault"

#define OPENPLAT_SERVICE_STATS          "openplatStats"
#define OPENPLAT_SERVICE_STATS_REPO     "GetStatsRepo"
#define OPENPLAT_SERVICE_STATS_DEVICE   "GetStatsDevice"
#define OPENPLAT_SERVICE_STATS_GET_LOG  "GetOperationLogFromDevice"

// Events
#define OPENPLAT_EVENT_VERSION  1
#define OPENPLAT_DUEXCEED_EVENT   "openplatDUExceed"
#define OPENPLAT_EU_CRASH_EVENT   "openplatEUCrash"
#define OPENPLAT_EU_STOPPED_EVENT "openplatEUStopped"

// Notification table entry
typedef void (* startProcessingFunc)(BAS_EventLoop, BAS_ClientHandle);
typedef void (* stopProcessingFunc)(BAS_EventLoop);

typedef struct openplat_events_table_entry_t
{
    const char *name;
    startProcessingFunc startFunc;
    stopProcessingFunc stopFunc;
} openplat_events_table_entry_t;

void startProcessingDuStateChange(BAS_EventLoop loop, BAS_ClientHandle client);
void stopProcessingDuStateChange(BAS_EventLoop loop);
void startProcessingEvents(BAS_EventLoop loop, BAS_ClientHandle client);
void stopProcessingEvents(BAS_EventLoop loop);

void openplat_handler(BAS_MessageHandle req, BAS_MessageHandle resp);
BcmRet opsClient_sys_init(int argc, char **argv);
int opsClient_sys_main(void);
void opsClient_stop(void);

void opsClient_sendEUStateChangeEvent(const char *name, const char *reason,
                                      const char *time);
void opsClient_sendDUExceedEvent(int duNum);

BcmRet lcmGetDbFromLcmMd(void);

#endif // BAS_RG_PLUGIN_OPENPLAT_H_
