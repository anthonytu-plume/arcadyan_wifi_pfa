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
#include "xdsl.h"
#include "bas_client_xdsl_notif.h"
#include "bas_client_xdsl_service.h"
#include "bcm_bootstate.h"
#include "bas_debug_log.h"
#include "bas_defines.h"
#include <unistd.h>
#include <signal.h>

static BAS_ClientHandle gClient = NULL;
static BAS_ServiceHandle gXdslTelemetry = NULL;
static BAS_ServiceHandle gXdslService = NULL;
static BAS_EventLoop xdslLoop;
static bool xdslExit = false;

static volatile xdsl_delayed_func_t gDelayedCb[DELAYED_SERV_MAX] = {0};
static volatile unsigned int gDelayedCbCnt = 0;

void xdslSigHandler(int sig)
{
    BAS_LOG_TRACE(("xdslClient: Caught signal %d\n", sig));
    xdslExit = true;
}

void xdsl_register_delayed_func(unsigned int id, xdsl_delayed_func_t* o)
{
    if (gDelayedCb[id].cbFreeData)
    {
        gDelayedCb[id].cbFreeData(gDelayedCb[id].data);
        gDelayedCb[id].cbFreeData = NULL;
        gDelayedCb[id].data = NULL;
    }
    
    if (o)
    {
        gDelayedCb[id] = *o;
        gDelayedCbCnt += (gDelayedCbCnt<DELAYED_SERV_MAX)?1:0;
    }
    else
    {
        gDelayedCbCnt -= (gDelayedCbCnt>0)?1:0;
    }
}

void xdsl_disconnect(void* context, void* param)
{
    BAS_LOG_MSG(("Client xdsl disconnect callback!\n"));
    xdsl_notification_change_connection(false);
    return;
}

void xdsl_connect(void* context, void* param)
{
    BAS_LOG_MSG(("Client xdsl connect callback!\n"));
    xdsl_notification_change_connection(true);
    return;
}

void xdsl_config(void* context, void* param)
{
    BAS_LOG_MSG(("Client xdsl config callback!\n"));
    xdsl_notification_change_config();
    return;
}

int main(int argc, char** argv)
{
    int debug=Bas_DebugError;
    BAS_ClientOptions options;
    BAS_Client_GetDefaultOptions(&options);
    struct sigaction sigIntHandler;
    int rc=0;
    BAS_Timer timer = NULL;
    
    if (argv[1] &&
        ((strcmp(argv[1], "--debug") == 0) || (strcmp(argv[1], "-d") == 0)))
    {
       debug = atoi(argv[2]);
    }
    BAS_Log_SetLevel(debug);

    /* setup signal handler for quit */
    memset(&sigIntHandler, 0, sizeof(sigIntHandler));    
    sigIntHandler.sa_handler = xdslSigHandler;
    sigemptyset(&sigIntHandler.sa_mask);
    sigIntHandler.sa_flags = 0;
    sigaction(SIGINT, &sigIntHandler, NULL);
    sigaction(SIGQUIT, &sigIntHandler, NULL);
    sigaction(SIGTERM, &sigIntHandler, NULL);
    
    gClient = BAS_Client_Create(&options);
    BAS_Client_AddConnectCallback(gClient,xdsl_connect,NULL);
    BAS_CHECK_PTR_ERROR_GOTO("Error creating BAS client", gClient, rc, -1, error);
    BAS_Client_AddDisconnectCallback(gClient,xdsl_disconnect,NULL);
    BAS_Client_AddConfigurationChangeCallback(gClient,xdsl_config,NULL);

    // Register datasets xdsl client supports
    gXdslTelemetry = BAS_TelemetryService_Create();
    BAS_CHECK_PTR_ERROR_GOTO("Error creatings BAS telemetry service", gXdslTelemetry, rc, -1, error);
    BAS_TelemetryService_AddDataset(gXdslTelemetry, XDSL_TELEMETRY_NAME, xdsl_telemetry_handler);

    // Create custom service called gXdslService with one method greeting
    gXdslService = xdsl_create_service();
    BAS_CHECK_PTR_ERROR_GOTO("Error creatings BAS command service", gXdslService, rc, -1, error);
    BAS_Client_AddService(gClient, gXdslTelemetry);
    BAS_Client_AddService(gClient, gXdslService);
    
    // Use a BAS eventloop to check for notifications
    // The first parameter tells eventloop to create its own thread and not use the caller's
    xdsl_notification_init();
    
    xdslLoop = BAS_EventLoop_Create(false, XDSL_NOTIF_NAME);
    BAS_CHECK_PTR_ERROR_GOTO("Failure creating event loop", xdslLoop, rc, -1, error);    
    timer = BAS_EventLoop_StartTimer(xdslLoop, xdsl_notification_handler, XDSL_NOTIF_TIMER_MS, XDSL_NOTIF_TIMER_MS, gClient);
    BAS_EventLoop_Run(xdslLoop);

    BAS_Client_Start(gClient);
    
    while (!xdslExit)
    {
        if (gDelayedCbCnt) {
            unsigned int cbIdx;
            for (cbIdx =0;cbIdx<DELAYED_SERV_MAX;cbIdx++)
            {
                if (gDelayedCb[cbIdx].delaySec>0)
                {
                    //printf("%s: delayed cb (id:%u) in %d sec\n",__FUNCTION__, cbIdx, gDelayedCb[cbIdx].delaySec);
                    gDelayedCb[cbIdx].delaySec--; // decrement should only occur while it's >0
                    if (!gDelayedCb[cbIdx].delaySec && gDelayedCb[cbIdx].cb)
                    {
                        xdsl_delayed_func_t o = gDelayedCb[cbIdx]; // struct is flat so this is ok
                        gDelayedCb[cbIdx].cb(&o);
                        // the cb can request re-run by setting delaySec
                        gDelayedCb[cbIdx].delaySec = o.delaySec;
                        if (!gDelayedCb[cbIdx].delaySec)
                            gDelayedCbCnt -= (gDelayedCbCnt>0)?1:0;
                    }
                }
            }
        }
        
        sleep(1);
    }
 error:
    BAS_LOG_MSG(("Stopping BAS client application: xdslClient, rc %d\n",rc));

    if (xdslLoop)
    {
        BAS_EventLoop_StopTimer(xdslLoop, timer);
        BAS_EventLoop_Stop(xdslLoop);        
    }
    if (gClient)
    {
        BAS_Client_Stop(gClient);
        BAS_Client_Destroy(gClient);
    }
    xdsl_notification_cleanup();
}
