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
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>

#include "bas_rg.h"
#include "database.h"
#include "cms_util.h"
#include "bcm_ulog.h"

typedef struct
{
   int disconnect;
   int sigNum;
   int exitCode;
} BasdStoppedEventParam_t;

/* bas_rg maintains the current status of basd and all the static clients in memory.
 * Add new app into this array to keep the status 
 */
char *rg_monitored_app_names[] = {
    RG_TBL_NAME_BASD,
    RG_NAME_BAS_CLIENT_RGCLIENT,
    RG_NAME_BAS_CLIENT_RG,
    RG_NAME_BAS_CLIENT_RDS,
    RG_NAME_BAS_CLIENT_OPENPLAT,
    RG_NAME_BAS_CLIENT_TR471,
    NULL
};
/* current status of all the monitored app */
rg_app_status_entry_t *rgMonitoredAppsStatus = NULL;

BAS_ClientHandle client = NULL;
static BAS_ServiceHandle queryService = NULL;
static int is_clientStopped_event_enabled = 0;
static int is_basdStopped_event_enabled = 0;
static BasdStoppedEventParam_t basd_event_param;

extern rg_app_anomaly_tbl_name_t anomaly_tables[];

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

static void rg_signal_handler(int sig)
{
    BAS_LOG_ERROR(("bas_rg client: Caught signal %d\n", sig));

    rg_client_stop();

    exit(128+sig);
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

BcmRet rgUpdateMonitorAppStatus(char *name, rg_app_status_entry_t *pAppStatusEntry)
{
   int index = 0;
   rg_app_status_entry_t *pEntry = (rg_app_status_entry_t *)rgMonitoredAppsStatus;

   if (pEntry == NULL)
   {
      return BCMRET_INTERNAL_ERROR;
   }
   while (rg_monitored_app_names[index] != NULL)
   {
      if (cmsUtl_strcmp(name,pEntry->name) == 0)
      {
         cmsUtl_strcpy(pEntry->status, pAppStatusEntry->status);
         cmsUtl_strcpy(pEntry->lastChange, pAppStatusEntry->lastChange);
         cmsUtl_strcpy(pEntry->statusChangeReason, pAppStatusEntry->statusChangeReason);
         break;
      }
      index++;
      pEntry++;
   }
   return (BCMRET_SUCCESS);
}

void rgCleanMonitoredAppsStatus(void)
{
   if (rgMonitoredAppsStatus)
   {
      free(rgMonitoredAppsStatus);
   }
}

BcmRet rgInitMonitoredAppsStatus(void)
{
   int index=0;
   rg_app_status_entry_t *pAppEntry;
   int numOfMonitoredApps = 0;
   char currTime[64] = {0};

   /* the last entry is NULL, not an app to monitor */
   numOfMonitoredApps = (sizeof(rg_monitored_app_names)/sizeof(char*)) - 1;

   rgMonitoredAppsStatus = (rg_app_status_entry_t *)calloc(numOfMonitoredApps, sizeof(rg_app_status_entry_t));
   if (rgMonitoredAppsStatus == NULL)
   {
      return BCMRET_SW_MODULE_SYSTEM_RESOURCE_EXCEEDED;
   }
   /* all content are the same except for the name.  In Baseshell,
    * all clients/basd are started with the scripts so they are all active
    */
   index = 0;
   pAppEntry = rgMonitoredAppsStatus;
   cmsTms_getXSIDateTime(0, currTime, sizeof(currTime));
   while (rg_monitored_app_names[index] != NULL)
   {
      cmsUtl_strcpy(pAppEntry->name,rg_monitored_app_names[index]);
      cmsUtl_strcpy(pAppEntry->status,"Active");
      cmsUtl_strcpy(pAppEntry->lastChange,currTime);
      cmsUtl_strcpy(pAppEntry->statusChangeReason, "Adminstratively started");
      index++;
      pAppEntry++;
   }
   return BCMRET_SUCCESS;
}

/* this is called when app_launch (isUp) and app_terminated messaged is received */
BcmRet rg_client_status_handler(const char *name, UINT32 exitNum, UBOOL8 isUp)
{
   BcmRet ret = BCMRET_SUCCESS;
   char currTime[64] = {0};
   rg_app_status_entry_t entry;
   
   cmsTms_getXSIDateTime(0, currTime, sizeof(currTime));

   /* name is the app name */
   memset(&entry, 0, sizeof(rg_app_status_entry_t));
   cmsUtl_strncpy(entry.lastChange, currTime, sizeof(entry.lastChange));
   cmsUtl_strncpy(entry.name, name, sizeof(entry.name));
   if (isUp)
   {  
      cmsUtl_strcpy(entry.status, "Active");
      
      /* At bootup time, statusChangeReason default value is
       * "Administratively started". Check this value to identify
       * bootup case
       */
      if (cmsUtl_strcmp(entry.statusChangeReason,
                        "Adminstratively started"))
      {
         cmsUtl_strcpy(entry.statusChangeReason,
                       "Possibly auto-relaunched");
      }
   }
   else
   {
      int index = 0;
      rg_app_status_entry_t anomaly;
      int rowIdx = 0;

      cmsUtl_strcpy(entry.status, "Idle");
      
      if (exitNum > 0)
      {
         snprintf(entry.statusChangeReason, 64,
                  "Signal %d received, exitCode %d", exitNum-128, exitNum);
      }
      else
      {
         snprintf(entry.statusChangeReason, 64,
                  "Signal %d received, exitCode %d", -1, exitNum);
      }

      /* when down, also update the anomaly history */
      memset(&anomaly, 0 , sizeof(rg_app_status_entry_t));
      while (strlen(anomaly_tables[index].appName) > 0)
      {
         if (strcmp(anomaly_tables[index].appName,name) == 0)
         {
            cmsUtl_strncpy(anomaly.name, anomaly_tables[index].anomalyTblName, sizeof(anomaly.name));
            break;
         }
         index++;
      }
      cmsUtl_strncpy(anomaly.status, "Idle", sizeof(anomaly.status));
      cmsUtl_strncpy(anomaly.lastChange, currTime,
                     sizeof(anomaly.lastChange));
      if (exitNum > 0)
      {
         snprintf(anomaly.statusChangeReason, 64,
                  "Signal %d received, exitCode %d", exitNum-128, exitNum);
      }
      else
      {
         snprintf(anomaly.statusChangeReason, 64,
                  "Signal %d received, exitCode %d", -1, exitNum);
      }
      rgDb_addAnomalyEntry(&anomaly, &rowIdx);
   } /* down */

   /* now update the live status */
   ret = rgUpdateMonitorAppStatus(entry.name,&entry);
   return ret;
}

void rg_client_stop(void)
{
   BAS_Client_Stop(client);
}

void rg_client_sendBasdStoppedEvent(int sigNum, int exitCode)
{
   if (!is_basdStopped_event_enabled)
   {
      return;
   }

   basd_event_param.sigNum = sigNum;
   basd_event_param.exitCode = exitCode;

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
   sigaction(SIGILL, &sigIntHandler, NULL);
   sigaction(SIGABRT, &sigIntHandler, NULL);
   sigaction(SIGFPE, &sigIntHandler, NULL);
   sigaction(SIGSEGV, &sigIntHandler, NULL);
   sigaction(SIGPIPE, &sigIntHandler, NULL);        
   sigaction(SIGBUS, &sigIntHandler, NULL);
   sigaction(SIGXCPU, &sigIntHandler, NULL);
   sigaction(SIGXFSZ, &sigIntHandler, NULL);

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
   BAS_Client_AddConfigurationChangeCallback(client, rg_config, NULL);

   queryService = BAS_TelemetryService_Create();
   BAS_TelemetryService_AddDataset(queryService, BAS_CLIENT_TELEMETRY_NAME,
                                   bas_client_telemetry_handler);
   BAS_Client_AddService(client, queryService);

   BAS_Client_Start(client);

   /* init the communication channel, bus */
   if (rg_sys_init() == BCMRET_SUCCESS)
   {
      /* maintain life status of basd and app, they are all started by default by the scripts */
      if (rgInitMonitoredAppsStatus() == BCMRET_SUCCESS)
      {
         /* create the anomaly history tables if it does not exist */
         if (rgDb_init() != BCMRET_SUCCESS)
         {
            printf("fail to init rgDb\n");
         }
      }
      else
      {
         printf("unable to alloc app status array\n");
      }
      rg_sys_main();
      rgDb_clean();
      rgCleanMonitoredAppsStatus();
   }

   rg_client_stop();
}
