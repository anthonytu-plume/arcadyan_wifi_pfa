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

#include "bas_rg.h"

typedef struct
{
   int disconnect;
   int sigNum;
   int exitCode;
} BasdStoppedEventParam_t;

BAS_ClientHandle client = NULL;
static BAS_ServiceHandle queryService = NULL;

static int is_clientStopped_event_enabled = 0;
static int is_basdStopped_event_enabled = 0;
static BasdStoppedEventParam_t basd_event_param;

static void sendBasdStoppedEvent(int sigNum, int exitCode)
{
   if (!is_basdStopped_event_enabled)
   {
      return;
   }

   BAS_ObjectHandle obj = BAS_Object_Create();
   BAS_MessageHandle message = BAS_Message_Create();

   BAS_Object_AddInt32(obj, "sigNum", sigNum);
   BAS_Object_AddInt32(obj, "exitCode", exitCode);

   BAS_Message_SetVersion(message, BAS_RG_EVENT_VERSION);
   BAS_Message_SetName(message, BAS_RG_BASD_STOPPED_EVENT);
   BAS_Message_SetData(message, obj);
   BAS_Client_SendEvent(client, message);

   return;
}

extern void exit_handler(void);
static void rg_signal_handler(int sig)
{
    BAS_LOG_ERROR(("bas_rg client: Caught signal %d\n", sig));

    exit_handler();
    exit(0);
}

static void rg_disconnect(void* context, void* param)
{
   BAS_LOG_MSG(("Client rg disconnect callback!\n"));
   basd_event_param.disconnect = 1;
}

static void rg_connect(void* context, void* param)
{
   BAS_LOG_MSG(("Client rg connect callback!\n"));
   is_basdStopped_event_enabled = BAS_Events_GetEnabled(client,
                                                     BAS_RG_BASD_STOPPED_EVENT);
   is_clientStopped_event_enabled = BAS_Events_GetEnabled(client,
                                                   BAS_RG_CLIENT_STOPPED_EVENT);
   if (basd_event_param.disconnect == 1 && basd_event_param.sigNum != 0)
   {
      sendBasdStoppedEvent(basd_event_param.sigNum, basd_event_param.exitCode);
   }

   memset(&basd_event_param, 0, sizeof(BasdStoppedEventParam_t));
}

static void rg_config(void* context, void* param)
{
   BAS_LOG_MSG(("Client rg config callback.\n"));
   is_basdStopped_event_enabled = BAS_Events_GetEnabled(client,
                                                     BAS_RG_BASD_STOPPED_EVENT);
   is_clientStopped_event_enabled = BAS_Events_GetEnabled(client,
                                                   BAS_RG_CLIENT_STOPPED_EVENT);
}

void rg_client_stop(void)
{
   BAS_Client_Stop(client);
   BAS_Client_Destroy(client);
}

void rg_client_sendBasdStoppedEvent(int sigNum, int exitCode)
{
   if (!is_basdStopped_event_enabled)
   {
      return;
   }
   basd_event_param.sigNum = sigNum;
   basd_event_param.exitCode = exitCode;

   /* the event is sent whenever basd is connected */
   return;
}

void rg_client_sendClientStoppedEvent(const char *name, int sigNum,
                                      int exitCode)
{
   if (!is_clientStopped_event_enabled)
   {
      return;
   }

   BAS_ObjectHandle obj = BAS_Object_Create();
   BAS_MessageHandle message = BAS_Message_Create();

   BAS_Object_AddString(obj, "name", name);
   BAS_Object_AddInt32(obj, "sigNum", sigNum);
   BAS_Object_AddInt32(obj, "exitCode", exitCode);

   BAS_Message_SetVersion(message, BAS_RG_EVENT_VERSION);
   BAS_Message_SetName(message, BAS_RG_CLIENT_STOPPED_EVENT);
   BAS_Message_SetData(message, obj);
   BAS_Client_SendEvent(client, message);

   return;
}

int main(int argc, char** argv)
{
   int debug = Bas_DebugError;
   struct sigaction sigIntHandler;
   BAS_ClientOptions options;

   // SigHandler Init
   sigIntHandler.sa_handler = rg_signal_handler;
   sigemptyset(&sigIntHandler.sa_mask);
   sigIntHandler.sa_flags = 0;

   sigaction(SIGINT, &sigIntHandler, NULL);
   sigaction(SIGQUIT, &sigIntHandler, NULL);
   sigaction(SIGTERM, &sigIntHandler, NULL);

   if (argv[1] &&
       ((strcmp(argv[1], "--debug") == 0) || (strcmp(argv[1], "-d") == 0)))
   {
      debug = atoi(argv[2]);
      BAS_LOG_MSG(("rg client: debug level is set to %d\n", debug));      
   }

   memset(&basd_event_param, 0, sizeof(BasdStoppedEventParam_t));

   BAS_Log_SetLevel(debug);
   BAS_Client_GetDefaultOptions(&options);
   client = BAS_Client_Create(&options);
   BAS_Client_AddConnectCallback(client, rg_connect, NULL);
   BAS_Client_AddDisconnectCallback(client, rg_disconnect, NULL);
   /* bas-p can disable basd and client event notification from bas_client_rg */
   BAS_Client_AddConfigurationChangeCallback(client, rg_config, NULL);

   queryService = BAS_TelemetryService_Create();
   BAS_TelemetryService_AddDataset(queryService, BAS_RG_TELEMETRY_NAME,
                                   rg_telemetry_handler);
   BAS_TelemetryService_AddDataset(queryService, BAS_CLIENT_TELEMETRY_NAME,
                                   bas_client_telemetry_handler);

   BAS_Client_AddService(client, queryService);

   BAS_Client_Start(client);

   if (rg_sys_init(argc, argv) == BCMRET_SUCCESS)
   {
     /* listen to CMS message for app termination event */
     rgMessageLoop();
   }

   rg_client_stop();
}
