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

/*
 *  Created on: May, 2025
 *  Author    : Fuguo Xu <fuguo.xu@broadcom.com>
 */


#include <unistd.h>
#include <signal.h>

#include "bas_power.h"
#include "power_event.h"
#include "power_telemetry.h"


static bool g_stop = false;
BAS_ClientHandle g_client = NULL;
BAS_EventLoop g_loop = NULL;
BAS_ServiceHandle g_service = NULL;


void power_disconnect(void* context, void* param)
{
    BAS_LOG_MSG(("Client power disconnect callback!\n"));
    pwr_evtProc_stop(g_loop);
    pwr_hist_sched_stop();
    pwr_mon_stop(g_loop);
    return;
}

void power_connect(void* context, void* param)
{
    BAS_LOG_MSG(("Client power connect callback!\n"));
    pwr_mon_start(g_loop);
    pwr_hist_sched_start();
    pwr_evtProc_start(g_loop);
    return;
}

void power_config(void* context, void* param)
{
    BAS_LOG_MSG(("Client power config callback!\n"));
    pwr_mon_update(g_loop);
    pwr_hist_sched_update();
    pwr_evtProc_update(g_loop);
    return;
}

static void power_sigHandler(int sig)
{
    BAS_LOG_ERROR(("bas_power: Caught signal %d\n", sig));
    g_stop = true;
}

static void printUsage(void)
{
    printf(
    "usage: bas_power [options]\n"
    "\n"
    "-h, --help\n"
    "-d, --debug\t Specifies the debug level (0 all - 6 crit)\n"
    "\n");
}

int main(int argc, char** argv)
{
    int curarg = 1;
    int debug = Bas_DebugMessage;
    BAS_ClientOptions options;
    struct sigaction sigIntHandler;

    // Args Parse
    while (argc > curarg)
    {
        if (!strcmp(argv[curarg], "--help") || !strcmp(argv[curarg], "-h"))
        {
            printUsage();
            return 0;
        }
        else if ((!strcmp(argv[curarg], "--debug") || !strcmp(argv[curarg], "-d"))
                && argc > curarg+1)
        {
            debug = atoi(argv[++curarg]);
        }
        curarg++;
    }
    BAS_Log_SetLevel(debug);

    // Test if power meter is present
    if (!isPowerMeterPresent())
    {
        BAS_LOG_WARNING(("bas_power: power meter is not present! exit\n"));
        exit(0);
    }

    // SigHandler Init
    sigIntHandler.sa_handler = power_sigHandler;
    sigemptyset(&sigIntHandler.sa_mask);
    sigIntHandler.sa_flags = 0;

    sigaction(SIGINT, &sigIntHandler, NULL);
    sigaction(SIGQUIT, &sigIntHandler, NULL);
    sigaction(SIGTERM, &sigIntHandler, NULL);

    // BAS power init
    bas_pwr_init();

    // BAS Init
    BAS_Client_GetDefaultOptions(&options);
    g_client = BAS_Client_Create(&options);
    BAS_Client_AddConnectCallback(g_client,power_connect,NULL);
    BAS_Client_AddDisconnectCallback(g_client,power_disconnect,NULL);
    BAS_Client_AddConfigurationChangeCallback(g_client,power_config,NULL);

    // Register datasets power client supports
    BAS_ServiceHandle dataService = BAS_TelemetryService_Create();
    BAS_TelemetryService_AddDataset(dataService, PWR_TEL_STATUS_NAME, pwr_tel_status_handler);
    BAS_TelemetryService_AddDataset(dataService, PWR_TEL_HIST_NAME, pwr_tel_hist_handler);
    BAS_Client_AddService(g_client, dataService);

    // Create power custom service
    g_service = BAS_Service_Create(PWR_SERVICE_NAME);
    BAS_Client_AddService(g_client, g_service);

    // Use a BAS eventloop to check for events
    // The first parameter tells eventloop to create its own thread and not use the caller's
    g_loop = BAS_EventLoop_Create(false, PWR_EVENT_LOOP_NAME);
    BAS_EventLoop_Run(g_loop);

    // Start client after everything is done in above
    BAS_Client_Start(g_client);

    // Leave main thread alone
    while (!g_stop)
    {
        sleep(1);
    }

    // BAS power exit
    BAS_EventLoop_Stop(g_loop);

    pwr_evtProc_stop(g_loop);
    pwr_hist_sched_stop();
    pwr_mon_stop(g_loop);
    bas_pwr_unInit();

    BAS_Client_Stop(g_client);
    BAS_Client_Destroy(g_client);
    return 0;
}

