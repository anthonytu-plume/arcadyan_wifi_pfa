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

#include <unistd.h>
#include <signal.h>

#include "bas_epon.h"


BAS_ClientHandle eponClient = NULL;
BAS_EventLoop eponLoop = NULL;
BAS_ServiceHandle eponService = NULL;

extern eponCsMethodTable_t g_eponCsMethod[];

static bool basEponStop = false;

void epon_disconnect(void* context, void* param)
{
    BAS_LOG_MSG(("Client epon disconnect callback!\n"));

    epon_schedule_stop();
    epon_evtProc_stop(eponLoop);

    return;
}


void epon_connect(void* context, void* param)
{
    epon_schedule_start();
    epon_evtProc_start(eponLoop);
    return;
}


void epon_config(void* context, void* param)
{
    BAS_LOG_MSG(("Client epon config callback!\n"));
    epon_schedule_update();
    epon_evtProc_update(eponLoop);
    return;
}


static void epon_sigHandler(int sig)
{
    BAS_LOG_ERROR(("bas_epon: Caught signal %d\n", sig));

    basEponStop = true;
}



static void printUsage(void)
{
    printf(
    "usage: bas_epon [options]\n"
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
    eponCsMethodTable_t *csmTbl;
    int i;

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

    // SigHandler Init
    sigIntHandler.sa_handler = epon_sigHandler;
    sigemptyset(&sigIntHandler.sa_mask);
    sigIntHandler.sa_flags = 0;

    sigaction(SIGINT, &sigIntHandler, NULL);
    sigaction(SIGQUIT, &sigIntHandler, NULL);
    sigaction(SIGTERM, &sigIntHandler, NULL);

    // BAS Init
    BAS_Client_GetDefaultOptions(&options);
    eponClient = BAS_Client_Create(&options);
    BAS_Client_AddConnectCallback(eponClient,epon_connect,NULL);
    BAS_Client_AddDisconnectCallback(eponClient,epon_disconnect,NULL);
    BAS_Client_AddConfigurationChangeCallback(eponClient,epon_config,NULL);

    // Register datasets epon client supports
    BAS_ServiceHandle dataService = BAS_TelemetryService_Create();

    BAS_TelemetryService_AddDataset(dataService, EPON_STATUS_NAME, epon_status_handler);
    BAS_TelemetryService_AddDataset(dataService, EPON_STATS_NAME, epon_stats_handler);

    BAS_Client_AddService(eponClient, dataService);

   // Create epon custom service
    eponService = BAS_Service_Create(EPON_CS_NAME);
    for (i = CS_METHOD_MIN; i < CS_METHOD_MAX; i++)
    {
        csmTbl = &g_eponCsMethod[i];
        BAS_Service_AddMethod(eponService, csmTbl->method, csmTbl->callback, NULL);
    }
    BAS_Client_AddService(eponClient, eponService);

    // Use a BAS eventloop to check for events
    // The first parameter tells eventloop to create its own thread and not use the caller's
    eponLoop = BAS_EventLoop_Create(false, EPON_EVENT_NAME);
    BAS_EventLoop_Run(eponLoop);

    BAS_Client_Start(eponClient);

    while (!basEponStop)
    {
        sleep(1);
    }

    epon_schedule_stop();
    epon_evtProc_stop(eponLoop);
    BAS_EventLoop_Stop(eponLoop);
    BAS_Client_Stop(eponClient);
    BAS_Client_Destroy(eponClient);
}
