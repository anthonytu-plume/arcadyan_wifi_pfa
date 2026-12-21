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
#include <sys/stat.h>
#include <signal.h>
#include "bas_rg.h"
#include "bas_debug_log.h"
#include "bcm_ulog.h"
#include "beep_common.h"
#include "beep_pkg.h"
#include "cms_msg.h"
#include "cms_msg_modsw.h"
#include "cms_util.h"
#include "database.h"
#include "mdm_validstrings.h"

extern rg_app_anomaly_tbl_name_t anomaly_tables[];
extern rg_app_status_entry_t *rgMonitoredAppsStatus;

static BcmRet get_client_info(BAS_ObjectHandle root)
{
   BcmRet ret = BCMRET_SUCCESS;
   int i = 0;
   rg_app_status_entry_t entry;
   rg_app_status_entry_t *pEntry;
   rg_app_status_entry_t *tblAnomaly=NULL;   
   int numEntries = 0;
   BAS_ObjectHandle obj = NULL;
   BAS_ArrayHandle historyArray = NULL;
   BAS_ArrayHandle clientArray = NULL;
   rg_app_status_entry_t *pAppEntry = NULL;
   
   /* The client info contains status info for basd, all bas clients and their anomaly history tables, 
    * the anomaly_tables keeps track of all the appName and their anomaly tables.
    * For each app (basd or client), there follows an anomaly history table
    */
   int index = 0;
   pAppEntry = rgMonitoredAppsStatus;
   while (strlen(anomaly_tables[index].appName) > 0)
   {
      if (pAppEntry == NULL)
      {
         /* shouldn't be happening */
         goto out;
      }
      /* In the schema, "bas" is followed by an array of "client" */
      if (strcmp(pAppEntry->name,RG_TBL_NAME_BASD) == 0)
      {
         obj = BAS_Object_AddObject(root, BAS_INFO_FILTER);
         if (obj == NULL)
         {
            cmsLog_error("Cannot add bas to array");
            ret = BCMRET_INTERNAL_ERROR;
            goto out;
         }
      }
      else
      {
         if (clientArray == NULL)
         {
            /* the client array: only add once for all clients */
            clientArray = BAS_Object_AddArray(root, BAS_CLIENT_INFO_FILTER);
            if (clientArray == NULL)
            {
               cmsLog_error("BAS_Object_AddArray for clients failed");
               ret = BCMRET_INTERNAL_ERROR;
               goto out;
            }
         }
         obj = BAS_Array_AddObject(clientArray);
         if (obj == NULL)
         {
            ret = BCMRET_INTERNAL_ERROR;
            goto out;
         }
         /* only client has the name info, basd doesn't  */
         BAS_Object_AddString(obj, "name", pAppEntry->name);      
      }
      BAS_Object_AddString(obj, "status", pAppEntry->status);
      BAS_Object_AddString(obj, "lastChange", pAppEntry->lastChange);
      BAS_Object_AddString(obj, "statusChangeReason",
                           pAppEntry->statusChangeReason);
      
      /* now the anomaly history table */
      historyArray = BAS_Object_AddArray(obj, BAS_CLIENT_HISTORY_FILTER);
      if (historyArray == NULL)
      {
         cmsLog_error("BAS_Object_AddArray for %s history fails", entry.name);
         ret = BCMRET_INTERNAL_ERROR;
         goto out;
      }
      ret = rgDb_getAnomalyTable((const char*)anomaly_tables[index].anomalyTblName,
                                 &tblAnomaly, &numEntries);
      if (ret != BCMRET_SUCCESS)
      {
         ret = BCMRET_INTERNAL_ERROR;
         goto out;
      }
         
      for (i = 0, pEntry = tblAnomaly; i < numEntries && pEntry != NULL;
           i++, pEntry++)
      {
         obj = BAS_Array_AddObject(historyArray);
         if (obj == NULL)
         {
            cmsLog_error("Cannot add anomaly history obj to array");
            ret = BCMRET_INTERNAL_ERROR;
            goto out;
         }
         BAS_Object_AddString(obj, "status", pEntry->status);
         BAS_Object_AddString(obj, "lastChange", pEntry->lastChange);
         BAS_Object_AddString(obj, "statusChangeReason",
                              pEntry->statusChangeReason);
      } /* anomaly table */
      /* free the app's anomaly, reset numEntries */
      free((void *) tblAnomaly);
      tblAnomaly = NULL;
      numEntries = 0;

      /* advance to the next app */
      index++;
      pAppEntry++;
   } /* loop through all the tables */
   return ret;
   
out:
   if (tblAnomaly != NULL)
   {
      free((void *) tblAnomaly);
   }
   return ret;
}

void bas_client_telemetry_handler(BAS_MessageHandle req, BAS_MessageHandle resp)
{
   BAS_ObjectHandle root = BAS_TelemetryObject_Create(req);
   char* filter = BAS_Message_GetFilter(req);

   if (filter == NULL || filter[0] == '\0')
   {
      get_client_info(root);
   }
   else if (strstr(filter, BAS_RG_HELP_FILTER) != NULL)
   {
      char * helpStr = "\n\
BAS client information query:\n\
  request telemetry getData name=basclientinfo for all information,\n";

      BAS_Object_AddString( root, "help", helpStr );
   }

   BAS_Message_SetVersion(resp, BAS_CLIENT_TELEMETRY_VERSION);
   BAS_Message_SetData(resp, root);
}
