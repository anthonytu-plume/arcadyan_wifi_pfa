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

#include "bas_gpon.h"
#include "gpon_ubm.h"
#if defined(BUILD_BCMIPC) && defined(BRCM_OMCI)
#include "bas_omci.h"
#include "omci_ipc.h"
#endif /* BUILD_BCMIPC && BRCM_OMCI */


#define LOAD_DIRVER_TIMEOUT 600 /* sec */

static bool g_stop = false;
bool g_is_connected = false;
BAS_ClientHandle g_client = NULL;
BAS_EventLoop g_loop = NULL;
BAS_ServiceHandle g_gponService = NULL;

extern gponCsMethodTable_t g_gponCsMethod[];

void gpon_disconnect(void* context, void* param)
{
    BAS_LOG_MSG(("Client gpon disconnect callback!\n"));
    atomic_set(&g_is_connected, false);
    gpon_evtProc_stop(g_loop);
    return;
}

void gpon_connect(void* context, void* param)
{
    BAS_LOG_MSG(("Client gpon connect callback!\n"));
    atomic_set(&g_is_connected, true);
    gpon_ubm_set(g_loop);
    gpon_evtProc_start(g_loop);
    return;
}

void gpon_config(void* context, void* param)
{
    BAS_LOG_MSG(("Client gpon config callback!\n"));
    gpon_ubm_set(g_loop);
    gpon_evtProc_update(g_loop);
    return;
}

static void gpon_sigHandler(int sig)
{
    BAS_LOG_ERROR(("bas_gpon: Caught signal %d\n", sig));

    g_stop = true;
    atomic_set(&g_is_connected, false);
}

static void printUsage(void)
{
    printf(
    "usage: bas_gpon [options]\n"
    "\n"
    "-h, --help\n"
    "-d, --debug\t Specifies the debug level (0 all - 6 crit)\n"
    "\n");
}

int main(int argc, char** argv)
{
    int curarg = 1;
    int debug = Bas_DebugMessage;
    BAS_ClientOptions options = {0};
    struct sigaction sigIntHandler = {0};
    gponCsMethodTable_t *csmTbl = NULL;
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

    // Test and wait until GPON driver is loaded
    for (i = 0; i < LOAD_DIRVER_TIMEOUT; i++)
    {
        if (gpon_isDriverLoaded())
        {
            BAS_LOG_MSG(("BAS: GPON driver is loaded!\n"));
            sleep(2);
            break;
        }
        else
        {
            sleep(1);
        }
    }
    if (i == LOAD_DIRVER_TIMEOUT)
    {
        BAS_LOG_ERROR(("Wait GPON driver loading timeout!\n"));
        return -1;
    }

    // SigHandler Init
    sigIntHandler.sa_handler = gpon_sigHandler;
    sigemptyset(&sigIntHandler.sa_mask);
    sigIntHandler.sa_flags = 0;

    sigaction(SIGINT, &sigIntHandler, NULL);
    sigaction(SIGQUIT, &sigIntHandler, NULL);
    sigaction(SIGTERM, &sigIntHandler, NULL);

    // GPON pre-Init
    gpon_ubmInit();

    // BAS Init
    BAS_Client_GetDefaultOptions(&options);
    g_client = BAS_Client_Create(&options);
    BAS_Client_AddConnectCallback(g_client,gpon_connect,NULL);
    BAS_Client_AddDisconnectCallback(g_client,gpon_disconnect,NULL);
    BAS_Client_AddConfigurationChangeCallback(g_client,gpon_config,NULL);

    // Register datasets gpon client supports
    BAS_ServiceHandle dataService = BAS_TelemetryService_Create();
    BAS_TelemetryService_AddDataset(dataService, GPON_TELEMETRY_NAME, gpon_telemetry_handler);
    BAS_TelemetryService_AddDataset(dataService, OMCI_TELEMETRY_NAME, omci_telemetry_handler);
    BAS_Client_AddService(g_client, dataService);

    // Create gpon custom service
    g_gponService = BAS_Service_Create(GPON_CS_NAME);
    for (i = CS_METHOD_MIN; i < CS_METHOD_MAX; i++)
    {
        csmTbl = &g_gponCsMethod[i];
        BAS_Service_AddMethod(g_gponService, csmTbl->method, csmTbl->callback, NULL);
    }
    BAS_Client_AddService(g_client, g_gponService);

    // Use a BAS eventloop to check for events
    // The first parameter tells eventloop to create its own thread and not use the caller's
    g_loop = BAS_EventLoop_Create(false, GPON_EVENT_NAME);
    BAS_EventLoop_Run(g_loop);

#if defined(BUILD_BCMIPC) && defined(BRCM_OMCI)
    omciIpc_clientInit(BASGPON_CLIENT);
#endif /* BUILD_BCMIPC && BRCM_OMCI */

    // Start client after everything is done in above
    BAS_Client_Start(g_client);

    while (!g_stop)
    {
        sleep(1);
    }

    gpon_evtProc_stop(g_loop);
    BAS_EventLoop_Stop(g_loop);

#if defined(BUILD_BCMIPC) && defined(BRCM_OMCI)
    omciIpc_clientShutdown();
#endif /* BUILD_BCMIPC && BRCM_OMCI */

    gpon_ubmUnInit();

    BAS_Client_Stop(g_client);
    BAS_Client_Destroy(g_client);
}
