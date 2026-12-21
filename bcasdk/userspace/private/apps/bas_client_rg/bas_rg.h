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
#include "bas.h"
#include "bas_client.h"
#include "bas_debug_log.h"
#include "bcm_retcodes.h"

#define BAS_RG_TELEMETRY_NAME            "devnetinfo"
#define BAS_RG_TELEMETRY_VERSION         1
#define BAS_RG_TELEMETRY_DESCRIPTION     "BAS RG telemetry"

#define BAS_RG_HELP_FILTER               "help"
#define BAS_RG_LAN_FILTER                "lan"
#define BAS_RG_WAN_FILTER                "wan"
#define BAS_RG_SYSTEM_FILTER             "system"

#define BAS_CLIENT_TELEMETRY_NAME            "basclientinfo"
#define BAS_CLIENT_TELEMETRY_VERSION         1

#define BAS_INFO_FILTER                      "bas"
#define BAS_CLIENT_INFO_FILTER               "client"
#define BAS_CLIENT_HISTORY_FILTER            "anomalyHistory"

/* status/restarting, lastChange, statusChangeReason */
#define BAS_RG_NUM_STATUS_STAT_PARMS      3

#define BAS_RG_EVENT_VERSION  1
#define BAS_RG_CLIENT_STOPPED_EVENT "basClientStopped"
#define BAS_RG_BASD_STOPPED_EVENT   "basdStopped"

void rg_telemetry_handler(BAS_MessageHandle req, BAS_MessageHandle resp);
void bas_client_telemetry_handler(BAS_MessageHandle req,
                                  BAS_MessageHandle resp);
BcmRet rg_sys_init(int argc, char **argv);
int rgMessageLoop(void);
void rg_client_stop(void);

void rg_client_sendBasdStoppedEvent(int sigNum, int exitCode);
void rg_client_sendClientStoppedEvent(const char *name, int sigNum,
                                      int exitCode);
