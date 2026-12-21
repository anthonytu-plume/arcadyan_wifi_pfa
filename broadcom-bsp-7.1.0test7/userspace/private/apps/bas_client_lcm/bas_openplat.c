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
#include "bas_openplat.h"

#include "bcm_ulog.h"
#include "lcm.h"
#include "cms_msg_modsw.h"
#include "cms_tms.h"
#include "cms_mem.h"

extern void *openplatClientMsgHandle;
extern void *gLbMsg;
int gReqSequenceNumber =1;

static void store_exec_env_info(BAS_ObjectHandle root, lcm_ee_entry_t *eeTable, int numberOfEntries)
{
   int i = 0;
   BAS_ObjectHandle obj = NULL;
   lcm_ee_entry_t *pEeTable= eeTable;
   
   if ((numberOfEntries <= 0) || (eeTable == NULL) || (root == NULL))
   {
      return;
   }

   /* This API creates the array EE and add it to the root object handle. */
   BAS_ArrayHandle arrayEE = BAS_Object_AddArray(root, OPENPLAT_EE_KEY_FILTER);
   if (arrayEE == NULL)
   {
      bcmuLog_error("BAS_Object_AddArray for EE fails");
   }
   else
   {
      char identifier[32] = {0};

      for (i = 0; i < numberOfEntries; i++, pEeTable++)
      {
         /* Add obj to arrayEE */
         obj = BAS_Array_AddObject(arrayEE);
         if (obj == NULL)
         {
            bcmuLog_error("Cannot add obj to arrayEE");
            break;  
         }
         snprintf(identifier, sizeof(identifier), "%d", pEeTable->rowIdx);
         BAS_Object_AddString(obj, "identifier", identifier);
         BAS_Object_AddBool(obj, "enable", (bool)pEeTable->enable);
         BAS_Object_AddString(obj, "status", pEeTable->status);
         BAS_Object_AddBool(obj, "reset", (bool)pEeTable->reset);
         BAS_Object_AddString(obj, "alias", pEeTable->alias);
         BAS_Object_AddString(obj, "name", pEeTable->name);
         BAS_Object_AddString(obj, "description", pEeTable->type);
         BAS_Object_AddInt32(obj, "initialRunLevel", pEeTable->initialRunLevel);
         BAS_Object_AddInt32(obj, "requestedRunLevel", pEeTable->requestedRunLevel);
         BAS_Object_AddInt32(obj, "currentRunLevel", pEeTable->currentRunLevel);
         BAS_Object_AddInt32(obj, "initialExecutionUnitRunLevel", pEeTable->initialExecutionUnitRunLevel);
         BAS_Object_AddString(obj, "vendor", pEeTable->vendor);
         BAS_Object_AddString(obj, "version", pEeTable->version);
         /* empty string is for hostEE's parent EE */
         BAS_Object_AddString(obj, "parentExecEnv", "");
         BAS_Object_AddInt32(obj, "allocatedDiskSpace", pEeTable->allocatedDiskSpace);
         BAS_Object_AddInt32(obj, "availableDiskSpace", pEeTable->availableDiskSpace);
         BAS_Object_AddInt32(obj, "allocatedMemory", pEeTable->allocatedMemory);
         BAS_Object_AddInt32(obj, "availableMemory", pEeTable->availableMemory);
         BAS_Object_AddString(obj, "containerName", pEeTable->containerName);
         BAS_Object_AddString(obj, "managementAppName", pEeTable->appName);
         BAS_Object_AddBool(obj, "preinstall", (bool)pEeTable->isPreinstall);
         BAS_Object_AddString(obj, "username", pEeTable->username);
         BAS_Object_AddString(obj, "ipv4Addresses", pEeTable->iPv4Addresses);
         BAS_Object_AddString(obj, "ipv6Addresses", pEeTable->iPv6Addresses);
      } /* loop through all the table's entries */
   }
}

static void store_deployment_unit_info(BAS_ObjectHandle root, lcm_du_entry_t *duTable, int numberOfEntries)
{
   int i = 0;
   BAS_ObjectHandle obj = NULL;
   lcm_du_entry_t *pDuTable= duTable;
   
   if ((numberOfEntries <= 0) || (duTable == NULL) || (root == NULL))
   {
      return;
   }
   BAS_ArrayHandle arrayDU = BAS_Object_AddArray(root, OPENPLAT_DU_KEY_FILTER);
   if (arrayDU == NULL)
   {
      bcmuLog_error("BAS_Object_AddArray for DU fails");
   }
   else
   {
      char indexStr[64] = {0};
      char identifier[32] = {0};
      for (i = 0; i < numberOfEntries; i++, pDuTable++)
      {
         /* Add obj to arrayDU */
         obj = BAS_Array_AddObject(arrayDU);
         if (obj == NULL)
         {
            bcmuLog_error("Cannot add obj to arrayDU");
            break; 
         }
         snprintf(identifier, sizeof(identifier), "%d", pDuTable->rowIdx);
         BAS_Object_AddString(obj, "identifier", identifier);
         BAS_Object_AddString(obj, "uuid", pDuTable->uuid);
         BAS_Object_AddString(obj, "duid", pDuTable->duid);
         BAS_Object_AddString(obj, "alias", pDuTable->alias);
         BAS_Object_AddString(obj, "name",  pDuTable->name); 
         BAS_Object_AddString(obj, "status", pDuTable->status); 
         BAS_Object_AddBool(obj, "resolved", (bool) pDuTable->resolved); 
         BAS_Object_AddString(obj, "url", pDuTable->url); 
         BAS_Object_AddString(obj, "username", "");
         BAS_Object_AddString(obj, "password", "");
         BAS_Object_AddString(obj, "description", pDuTable->description);
         BAS_Object_AddString(obj, "vendor", pDuTable->vendor);
         BAS_Object_AddString(obj, "version", pDuTable->version);
         /* TO DO: this should be a list of full path, but db has a list of index */
         BAS_Object_AddString(obj, "executionUnitList", pDuTable->euList);
         snprintf(indexStr,sizeof(indexStr),"%d",pDuTable->execEnvRef);
         BAS_Object_AddString(obj, "executionEnvRef", indexStr);
         BAS_Object_AddString(obj, "executionEnvList", pDuTable->eeList);
         BAS_Object_AddString(obj, "startTime", pDuTable->startTime);
         BAS_Object_AddString(obj, "completeTime", pDuTable->completeTime);
         BAS_Object_AddBool(obj, "preinstall", (bool)pDuTable->isPreinstall);
      } /* loop through all the entries */
   }
}


static void store_exec_unit_info(BAS_ObjectHandle root, lcm_eu_entry_t *euTable, int numberOfEntries)
{
   int i;
   BAS_ObjectHandle obj = NULL;
   lcm_eu_entry_t *pEuTable = euTable;
   
   if ((root == NULL) || (numberOfEntries == 0))
   {
      return;
   }

   BAS_ArrayHandle arrayEU = BAS_Object_AddArray(root, OPENPLAT_EU_KEY_FILTER);
   if (arrayEU == NULL)
   {
      bcmuLog_error("BAS_Object_AddArray for EU fails");
   }
   else
   {
      char indexStr[64] = {0};
      char identifier[32] = {0};
      
      for (i = 0; i < numberOfEntries; i++, pEuTable++)
      {
         /* Add obj to arrayEU */
         obj = BAS_Array_AddObject(arrayEU);
         if (obj == NULL)
         {
            bcmuLog_error("Cannot add obj to arrayEU");
            break; 
         }
         snprintf(identifier, sizeof(identifier), "%d", pEuTable->rowIdx);
         BAS_Object_AddString(obj, "identifier", identifier);
         BAS_Object_AddString(obj, "euid", pEuTable->euid);
         BAS_Object_AddString(obj, "alias", pEuTable->alias);
         BAS_Object_AddString(obj, "name", pEuTable->name);
         BAS_Object_AddString(obj, "execEnvLabel", pEuTable->execEnvLabel);
         BAS_Object_AddString(obj, "status", pEuTable->status);
         BAS_Object_AddString(obj, "faultCode", pEuTable->executionFaultCode);
         BAS_Object_AddString(obj, "faultMessage", pEuTable->executionFaultMessage);
         BAS_Object_AddBool(obj, "autoStart", (bool)pEuTable->autoStart);
         BAS_Object_AddInt32(obj, "runLevel", pEuTable->runLevel); 
         BAS_Object_AddString(obj, "vendor", pEuTable->vendor);
         BAS_Object_AddString(obj, "version", pEuTable->version);
         BAS_Object_AddString(obj, "description", pEuTable->description);
         BAS_Object_AddInt32(obj, "diskSpaceInUse", pEuTable->diskSpaceInUse);
         BAS_Object_AddInt32(obj, "memoryInUse", pEuTable->memoryInUse);
         snprintf(indexStr,sizeof(indexStr),"%d",pEuTable->execEnvRef);
         BAS_Object_AddString(obj, "executionEnvRef", indexStr);
         BAS_Object_AddString(obj, "mediaType", pEuTable->mediaType);
         BAS_Object_AddString(obj, "username", pEuTable->username);
         BAS_Object_AddString(obj, "managementAppName", pEuTable->mngrAppName);
         BAS_Object_AddString(obj, "ipv4Addresses", pEuTable->iPv4Addresses);
         BAS_Object_AddString(obj, "ipv6Addresses", pEuTable->iPv6Addresses);
      }
   }
}

/* the tableName (actually now, all tables are returned) table will be requested */
BcmRet lcmdbSendRequest(char *tableName)
{
   BcmRet ret = BCMRET_SUCCESS;
   CmsMsgHeader *reqMsg = NULL;
   LcmGetTblFromDbRequest *msgPayload = NULL;

   reqMsg = cmsMem_alloc(sizeof(CmsMsgHeader) + sizeof(LcmGetTblFromDbRequest),
                         ALLOC_ZEROIZE);
   if(reqMsg == NULL)
   {
      return CMSRET_RESOURCE_EXCEEDED;
   }
   /* initialize header fields */
   reqMsg->type = CMS_MSG_LCM_GET_TBL_FROM_DB_REQUEST;
   reqMsg->src = cmsMsg_getHandleEid(openplatClientMsgHandle);
   reqMsg->dst = EID_OPENPLAT_MD;
   reqMsg->flags_request = 1;
   if (gReqSequenceNumber++ > 100)
   {
      gReqSequenceNumber = 1;
   }
   reqMsg->sequenceNumber = gReqSequenceNumber;
   reqMsg->dataLength = sizeof(LcmGetTblFromDbRequest);

   /* copy file into the payload and send message */
   msgPayload = (LcmGetTblFromDbRequest*)(reqMsg + 1);

   strncpy(msgPayload->tableName,tableName,sizeof(msgPayload->tableName));
   ret = cmsMsg_send(openplatClientMsgHandle, reqMsg);
                                        
   CMSMEM_FREE_BUF_AND_NULL_PTR(reqMsg);

   return ret;
}
static BcmRet get_ee_info(BAS_ObjectHandle root, CmsMsgHeader *respMsg)
{
   BcmRet ret = BCMRET_SUCCESS;
   LcmGetTblFromDbResponse *msgBody;
   lcm_ee_entry_t *eeTable = NULL;
   UINT32 numberOfEntries = 0;
      
   msgBody = (LcmGetTblFromDbResponse *) (respMsg+1);
   numberOfEntries = msgBody->numberOfEEentries;      

   if (numberOfEntries > 0)
   {
      eeTable = (lcm_ee_entry_t*) (msgBody+1);
         
      /* takes the content returned from CMS msg and put it in json format to return to BAS */   
      store_exec_env_info(root,eeTable,numberOfEntries);
   }
   return ret;
}

/* respMsg contains the entire lcmdb, this routine just extract du info and sends back to bas-p */
static BcmRet get_du_info(BAS_ObjectHandle root, CmsMsgHeader *respMsg)
{
   BcmRet ret = BCMRET_SUCCESS;
   LcmGetTblFromDbResponse *msgBody;
   UINT32 numberOfEEentries = 0;
   UINT32 numberOfDUentries = 0;
   UINT32 eeTableSize = 0;
   lcm_du_entry_t *duTable = NULL;
   char *table = NULL;
   
   msgBody = (LcmGetTblFromDbResponse *) (respMsg+1);
   numberOfEEentries = msgBody->numberOfEEentries; 
   numberOfDUentries = msgBody->numberOfDUentries;
   
   if (numberOfDUentries > 0)
   {
      /* skip over the EE table to the DU table */
      table = (char*) (msgBody+1);
      eeTableSize = sizeof(lcm_ee_entry_t) * numberOfEEentries;
      duTable = (lcm_du_entry_t *) (table + eeTableSize);
         
      /* takes the content returned from CMS msg and put it in json format to return to BAS */   
      store_deployment_unit_info(root,duTable,numberOfDUentries);
   }
   return ret;
}

static BcmRet get_eu_info(BAS_ObjectHandle root, CmsMsgHeader *respMsg)
{
   BcmRet ret = BCMRET_SUCCESS;
   LcmGetTblFromDbResponse *msgBody;
   UINT32 numberOfEEentries = 0;
   UINT32 numberOfDUentries = 0;
   UINT32 numberOfEUentries = 0;
   
   msgBody = (LcmGetTblFromDbResponse *) (respMsg+1);
   numberOfEEentries = msgBody->numberOfEEentries; 
   numberOfDUentries = msgBody->numberOfDUentries;
   numberOfEUentries = msgBody->numberOfEUentries;
   
   if (numberOfEUentries > 0)
   {
      UINT32 eeTableSize = 0;
      UINT32 duTableSize = 0;
      lcm_eu_entry_t *euTable = NULL;
      char *table = NULL;

      /* skip over the EE table and DU tables to the EU table */
      table = (char*) (msgBody+1);
      eeTableSize = sizeof(lcm_ee_entry_t) * numberOfEEentries;
      duTableSize = sizeof(lcm_du_entry_t) * numberOfDUentries;
      euTable = (lcm_eu_entry_t*) (table + eeTableSize + duTableSize);
         
      /* takes the content returned from CMS msg and put it in json format to return to BAS */
      store_exec_unit_info(root,euTable,numberOfEUentries);
   }
   return ret;   
}

/* openplat handler gets the data from lcm_md */
void openplat_handler(BAS_MessageHandle req, BAS_MessageHandle resp)
{
   CmsMsgHeader *respMsg;
   BcmRet ret = BCMRET_SUCCESS;
   BAS_ObjectHandle root = BAS_TelemetryObject_Create(req);
   char* filter = BAS_Message_GetFilter(req);

   /* get the full database from openplat_md once and decide what to send later */
   ret = lcmGetDbFromLcmMd();
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Error getting lcbdb request for ALL tables, ret %d",ret);
      goto sendBasResponse;
   }

   respMsg = (CmsMsgHeader *)gLbMsg;
   if (respMsg == NULL)
   {
      goto sendBasResponse;
   }

   if (filter == NULL || filter[0] == '\0')
   {
      get_ee_info(root,respMsg);
      get_du_info(root,respMsg);
      get_eu_info(root,respMsg);
   }
   else if (strstr(filter, OPENPLAT_HELP_FILTER) != NULL)
   {
      char * helpStr = "\n\
Open Platform data model query:\n\
  request telemetry getData name=openplat for all information,\n\
  request telemetry getData name=openplat include=help for commands usage,\n\
  request telemetry getData name=openplat include=ee for Execution Environments,\n\
  request telemetry getData name=openplat include=du for Deployment Units, and\n\
  request telemetry getData name=openplat include=eu for Execution Units\n\
Open Platform service commands:\n\
  request lcm InstallDU url=url user=username passwd=password ee=name of ee\n\
    where url is mandatory, user, passwd, and ee are optional\n\
    ex: request lcm InstallDU url=http://192.168.1.102/pkg_OPS_HOSTEE_1.0_spTestSuite_2.3.tar.gz\n\
  request lcm Uninstall uuid=uuid version=version ee=name of ee\n\
    where uuid is mandatory, version, and ee are optional\n\
    ex: request lcm Uninstall uuid=0a6d4df9-da79-393d-a07e-9f3c7623485c version=1.0 ee=ExampleEE3\n\
  request lcm Update uuid=uuid version=version url=url user=username passwd=password ee=name of ee\n\
    where uuid and url are mandatory, version, user, passwd, and ee are optional\n\
    ex: request lcm Update uuid=055a88d3-3287-3559-92ca-c8229200c43a url=http://192.168.1.102/pkg_ops_ExampleEE3_1.0.tar.gz\n\
  request lcm SetRequestedState euid=euid (or name=name of ee) state=[Idle|Active]\n\
    where state is mandatory, euid is mandatory for eu configuration, name is mandatory for ee configuration\n\
    ex: request lcm SetRequestedState euid=OPS_HOSTEE_spMaster_2.2 state=Active\n\
        request lcm SetRequestedState euid=OPS_HOSTEE_spMaster_2.2 state=Idle\n\
        request lcm SetRequestedState name=ExampleEE3 state=Active\n\
        request lcm SetRequestedState name=ExampleEE3 state=Idle\n\
  request openplatStats GetAllStatsFromRepoDevice url=url user=username passwd=password\n\
    where url is mandatory, user, and passwd are optional\n\
    ex: request openplatStats GetAllStatsFromRepoDevice url=http://192.168.1.102\n\
  request openplatStats GetOperationLogFromDevice type=ee|du|eu\n\
    where type is optional\n\
    ex: request openplatStats GetOperationLogFromDevice type=eu\n";

      BAS_Object_AddString( root, "help", helpStr );
   }
   else if (strstr(filter, OPENPLAT_EE_KEY_FILTER) != NULL)
   {
      get_ee_info(root,respMsg);
   }
   else if (strstr(filter, OPENPLAT_DU_KEY_FILTER) != NULL)
   {
      get_du_info(root,respMsg);
   }
   else if (strstr(filter, OPENPLAT_EU_KEY_FILTER) != NULL)
   {
      get_eu_info(root,respMsg);
   }
 sendBasResponse:   
   BAS_Message_SetVersion(resp, OPENPLAT_TELEMETRY_VERSION);
   BAS_Message_SetData(resp, root);
}
