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
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include "bas_tr143.h"
#include "bas_defines.h"

BAS_ClientHandle client = NULL;
static BAS_ServiceHandle queryService = NULL;
static BAS_ServiceHandle cmdService = NULL;
static BAS_EventLoop tr143Loop;
static bool tr143Exit = false;

void tr143SigHandler(int sig)
{
    BAS_LOG_TRACE(("tr143client: Caught signal %d\n", sig));
    tr143Exit = true;
}

void tr143_disconnect(void* context, void* param)
{
   BAS_LOG_MSG(("Client tr143 disconnect callback!\n"));
   return;
}

void tr143_connect(void* context, void* param)
{
   BAS_LOG_MSG(("Client tr143 connect callback!\n"));
   return;
}

void tr143_client_stop(void)
{
   BAS_Client_Stop(client);
   BAS_Client_Destroy(client);
}

int main(int argc, char** argv)
{
   int debug = Bas_DebugError;
   BAS_ClientOptions options;
   struct sigaction sigIntHandler;
   int rc=0;
    
   if (argv[1] &&
       ((strcmp(argv[1], "--debug") == 0) || (strcmp(argv[1], "-d") == 0)))
   {
      debug = atoi(argv[2]);
   }

   /* setup signal handler for quit */
   memset(&sigIntHandler, 0, sizeof(sigIntHandler));    
   sigIntHandler.sa_handler = tr143SigHandler;
   sigemptyset(&sigIntHandler.sa_mask);
   sigIntHandler.sa_flags = 0;
   sigaction(SIGINT, &sigIntHandler, NULL);
   sigaction(SIGQUIT, &sigIntHandler, NULL);
   sigaction(SIGTERM, &sigIntHandler, NULL);

   BAS_Log_SetLevel(debug);
   BAS_Client_GetDefaultOptions(&options);
   client = BAS_Client_Create(&options);
   BAS_CHECK_PTR_ERROR_GOTO("Error creating BAS client", client, rc, -1, error);
   BAS_Client_AddConnectCallback(client, tr143_connect, NULL);
   BAS_Client_AddDisconnectCallback(client, tr143_disconnect, NULL);
   
   queryService = BAS_TelemetryService_Create();
   BAS_CHECK_PTR_ERROR_GOTO("Error creatings BAS telemetry service", queryService, rc, -1, error);
   BAS_TelemetryService_AddDataset(queryService, BAS_TR143_TELEMETRY_NAME,
                                   tr143_telemetry_handler);

   cmdService = BAS_Service_Create(BAS_TR143_CMD_SERVICE_NAME);
   BAS_CHECK_PTR_ERROR_GOTO("Error creatings BAS command service", cmdService, rc, -1, error);
   BAS_Service_AddMethod(cmdService, BAS_TR143_SERVICE_DOWNLOAD,
                         tr143_service_download, NULL);
   BAS_Service_AddMethod(cmdService, BAS_TR143_SERVICE_UPLOAD,
                         tr143_service_upload, NULL);
   BAS_Service_AddMethod(cmdService, BAS_TR143_SERVICE_CLEARHISTORY,
                         tr143_service_clearHistory, NULL);
   BAS_Service_AddMethod(cmdService, BAS_TR143_SERVICE_UDPECHO,
                         tr143_service_udpEcho, NULL);
   BAS_Service_AddMethod(cmdService, BAS_TR143_SERVICE_STOP,
                         tr143_service_stop, NULL);
   BAS_Client_AddService(client, queryService);
   BAS_Client_AddService(client, cmdService);

   tr143Loop = BAS_EventLoop_Create(false, "BAS_Events");
   BAS_CHECK_PTR_ERROR_GOTO("Failure creating event loop", tr143Loop, rc, -1, error);
   BAS_EventLoop_Run(tr143Loop);
    
   BAS_Client_Start(client);

   /* need access the TR143 MDM */
   if (tr143_sys_init(argc, argv) == BCMRET_SUCCESS)
   {
       while(!tr143Exit)
       {
           sleep(1);
       }
   }

 error:
   BAS_LOG_MSG(("Stopping BAS client application: tr143client, rc %d\n",rc));

    if (tr143Loop)
    {
       BAS_EventLoop_Stop(tr143Loop);
       BAS_EventLoop_Destroy(tr143Loop);       
    }
    if (client)
    {
        tr143_client_stop();
    }   
}
