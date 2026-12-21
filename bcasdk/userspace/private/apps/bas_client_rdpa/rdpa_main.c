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

#include <unistd.h>
#include <signal.h>

#include "bas_rdpa.h"


static bool g_stop = false;
BAS_ClientHandle g_rdpaClient = NULL;
BAS_EventLoop g_loop = NULL;
BAS_ServiceHandle g_rdpaService = NULL;


void rdpa_disconnect(void* context, void* param)
{
    stopProcessingRdpaStatus(g_loop);
    BAS_LOG_MSG(("Client rdpa disconnect callback!\n"));
    return;
}

void rdpa_connect(void* context, void* param)
{
    startProcessingRdpaStatus(g_loop);
    BAS_LOG_MSG(("Client rdpa connect callback!\n"));
    return;
}

void rdpa_config(void* context, void* param)
{
    startProcessingRdpaStatus(g_loop);
    BAS_LOG_MSG(("Client rdpa config callback!\n"));
    return;
}

static void rdpa_sigHandler(int sig)
{
    BAS_LOG_ERROR(("bas_rdpa: Caught signal %d\n", sig));

    g_stop = true;
}

static void printUsage(void)
{
    printf(
    "usage: bas_rdpa [options]\n"
    "\n"
    "-h, --help\n"
    "-d, --debug\t Specifies the debug level (0 all - 6 crit)\n"
    "\n");
}

int main(int argc, char** argv)
{
    int curarg = 1;
    int debug = Bas_DebugError;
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

    // SigHandler Init
    sigIntHandler.sa_handler = rdpa_sigHandler;
    sigemptyset(&sigIntHandler.sa_mask);
    sigIntHandler.sa_flags = 0;

    sigaction(SIGINT, &sigIntHandler, NULL);
    sigaction(SIGQUIT, &sigIntHandler, NULL);
    sigaction(SIGTERM, &sigIntHandler, NULL);

    // BAS Init
    BAS_Client_GetDefaultOptions(&options);
    g_rdpaClient = BAS_Client_Create(&options);
    BAS_Client_AddConnectCallback(g_rdpaClient,rdpa_connect,NULL);
    BAS_Client_AddDisconnectCallback(g_rdpaClient,rdpa_disconnect,NULL);
    BAS_Client_AddConfigurationChangeCallback(g_rdpaClient,rdpa_config,NULL);

    // Register datasets rdpa client supports
    BAS_ServiceHandle dataService = BAS_TelemetryService_Create();
    BAS_TelemetryService_AddDataset(dataService, RDPA_TELEMETRY_NAME, rdpa_telemetry_handler);
    BAS_Client_AddService(g_rdpaClient, dataService);


    // Create rdpa custom service
    g_rdpaService = BAS_Service_Create(RDPA_CS_NAME);
    BAS_Service_AddMethod(g_rdpaService, "help", rdpa_csHandler_help, NULL);
    BAS_Service_AddMethod(g_rdpaService, "params", rdpa_csHandler_setParams, NULL);

    BAS_Client_AddService(g_rdpaClient, g_rdpaService);

    // Use a BAS eventloop to check for notifications
    // The first parameter tells eventloop to create its own thread and not use the caller's
    g_loop = BAS_EventLoop_Create(false, RDPA_EVENT_NOTIFICATION);
    BAS_EventLoop_Run(g_loop);

    // Start client after everything is done in above
    BAS_Client_Start(g_rdpaClient);

    // leave main thread alone
    while (!g_stop)
    {
        sleep(1);
    }

    stopProcessingRdpaStatus(g_loop);
    BAS_EventLoop_Stop(g_loop);
    BAS_Client_Stop(g_rdpaClient);
    BAS_Client_Destroy(g_rdpaClient);
}
