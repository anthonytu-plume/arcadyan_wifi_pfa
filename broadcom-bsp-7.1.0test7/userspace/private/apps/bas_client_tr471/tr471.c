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
#include "bas.h"
#include "bas_client.h"
#include "bas_debug_log.h"
#include "bas_tr471.h"
#include "bcm_bootstate.h"
#include "bas_defines.h"

static bool tr471Exit = false;
static BAS_EventLoop tr471Loop;

void tr471SigHandler(int sig)
{
    BAS_LOG_TRACE(("tr471client: Caught signal %d\n", sig));
    tr471Exit = true;
}

void tr471_disconnect(void* context, void* param)
{
   BAS_LOG_MSG(("Client tr471 disconnect callback!\n"));
   return;
}

void tr471_connect(void* context, void* param)
{
   BAS_LOG_MSG(("Client tr471 connect callback!\n"));  
   return;
}

void tr471_config(void* context, void* param)
{
   BAS_LOG_MSG(("Client tr471 config callback.\n"));
   return;
}

 
int main(int argc, char** argv)
{
   int debug = Bas_DebugError;
   struct sigaction sigIntHandler;
   int rc=0;
   BAS_ClientOptions options;


   /* setup signal handler for quit */
   memset(&sigIntHandler, 0, sizeof(sigIntHandler));    
   sigIntHandler.sa_handler = tr471SigHandler;
   sigemptyset(&sigIntHandler.sa_mask);
   sigIntHandler.sa_flags = 0;
   sigaction(SIGINT, &sigIntHandler, NULL);
   sigaction(SIGQUIT, &sigIntHandler, NULL);
   sigaction(SIGTERM, &sigIntHandler, NULL);
   
   BAS_Client_GetDefaultOptions(&options);

   if (argv[1] &&
       ((strcmp(argv[1], "--debug") == 0) || (strcmp(argv[1], "-d") == 0)))
   {
      debug = atoi(argv[2]);
   }

   BAS_Log_SetLevel(debug);

   BAS_ClientHandle client = BAS_Client_Create(&options);
   BAS_CHECK_PTR_ERROR_GOTO("Error creating BAS client", client, rc, -1, error);
   BAS_Client_AddConnectCallback(client,tr471_connect,NULL);
   BAS_Client_AddDisconnectCallback(client,tr471_disconnect,NULL);
   BAS_Client_AddConfigurationChangeCallback(client,tr471_config,NULL); 

   // Register datasets tr471 client supports
   BAS_ServiceHandle dataService = BAS_TelemetryService_Create();
   BAS_CHECK_PTR_ERROR_GOTO("Error creatings BAS telemetry service", dataService, rc, -1, error);
   BAS_TelemetryService_AddDataset(dataService, TR471_NAME, tr471_telemetry_handler);
   BAS_Client_AddService(client, dataService);

   // Create tr471 service
   BAS_ServiceHandle service = BAS_Service_Create(TR471_NAME);
   BAS_CHECK_PTR_ERROR_GOTO("Error creatings BAS command service", service, rc, -1, error);   
   BAS_Service_AddMethod(service, "service", tr471_service_handler, NULL);
   BAS_Client_AddService(client, service);

   tr471Loop = BAS_EventLoop_Create(false, "BAS_Events");
   BAS_CHECK_PTR_ERROR_GOTO("Failure creating event loop", tr471Loop, rc, -1, error);
   BAS_EventLoop_Run(tr471Loop);
   
   BAS_Client_Start(client);

   while(!tr471Exit)
   {
       sleep(1);
   }   

 error:
   BAS_LOG_MSG(("Stopping BAS client application: tr471client, rc %d\n",rc));

   if (tr471Loop)
   {
       BAS_EventLoop_Stop(tr471Loop);
       BAS_EventLoop_Destroy(tr471Loop);       
   }
   if (client)
   {   
       BAS_Client_Stop(client);
       BAS_Client_Destroy(client);
   }
}
