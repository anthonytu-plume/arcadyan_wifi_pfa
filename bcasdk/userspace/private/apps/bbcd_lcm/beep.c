/***********************************************************************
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
 *
 ************************************************************************/

#define _GNU_SOURCE
#include <unistd.h>

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>

#include "json.h"

#include "beep_common.h"
#include "beep_pkg.h"
#include "beep_core.h"
#include "beepkg.h"
#include "lcm.h"

#include "config.h"
#include "targets.h"
#include "protocol.h"
#include "log.h"
#include "client.h"
#include "notify.h"
#include "util.h"

extern void *msgHandleTask;  // defined in bbc_main.c

/*Command code. make sure to sync with target.js in bbc client*/
typedef enum _BeepCmd
{
   BEEP_CMD_MIN = 0,
   BEEP_CMD_EULIST = BEEP_CMD_MIN,
   BEEP_CMD_EUSTRT,
   BEEP_CMD_EUSTOP, 
   BEEP_CMD_DULIST,
   BEEP_CMD_DURMV,
   BEEP_CMD_DUINST,  /*5*/
   BEEP_CMD_DUAVL,
   BEEP_CMD_EELIST,
   BEEP_CMD_EEAVL,
   BEEP_CMD_EEENBL,
   BEEP_CMD_EEINST,  /*10*/
   BEEP_CMD_EEUPG,
   BEEP_CMD_EERMV,
   BEEP_CMD_INIT,
   BEEP_CMD_UNINIT,
   /*Add new if any*/
   BEEP_CMD_MAX = BEEP_CMD_UNINIT,  /*Change this after new command added*/
   BEEP_CMD_NBR
}BeepCmd;

static unsigned char cmd_prmFlag[BEEP_CMD_NBR] = {
   [BEEP_CMD_EULIST] = 1,
   [BEEP_CMD_EUSTRT]  = 1,
   [BEEP_CMD_EUSTOP] = 1,
   [BEEP_CMD_DULIST] = 1,
   [BEEP_CMD_DURMV] = 1,
   [BEEP_CMD_DUINST] = 1,
   [BEEP_CMD_DUAVL]  = 1,
   [BEEP_CMD_EEAVL]    = 1,
   [BEEP_CMD_EEENBL]  =  1,
   [BEEP_CMD_EEINST]   = 1,
   [BEEP_CMD_EEUPG]   = 1,
   [BEEP_CMD_EERMV]  = 1,
};

typedef char *(*BeepHandler)(int cmd,  \
         const char *payload,   \
         int *res);

extern int get_eeIdxByName(char *name);

static char * handle_eu_operation(int cmd, const char *payload, int *res);
static char * handle_eu_list(int cmd __attribute__((unused)), const char *payload, int *res);
static char * handle_du_list(int cmd __attribute__((unused)), const char *payload, int *res __attribute__((unused)));
static char * handle_du_avllist(int cmd __attribute__((unused)), const char *payload, int *res);
static char * handle_du_remove(int cmd __attribute__((unused)), const char *payload, int *res);
static char * handle_du_install(int cmd __attribute__((unused)), const char *payload, int *res);
static char * handle_ee_list(int cmd __attribute__((unused)), const char *payload __attribute__((unused)), int *res);
static char * handle_ee_avllist(int cmd __attribute__((unused)), const char *payload, int *res);
static char * handle_ee_enable(int cmd __attribute__((unused)), const char *payload, int *res);
static char * handle_ee_lifecycle(int cmd, const char *payload, int *res);
static char * handle_beep_init(int cmd __attribute__((unused)), const char *payload __attribute__((unused)), int *res);
static char * handle_beep_uninit(int cmd __attribute__((unused)), const char *payload __attribute__((unused)), int *res __attribute__((unused)));

BeepHandler  beepHandler[BEEP_CMD_NBR] = 
{
   handle_eu_list,
   handle_eu_operation,
   handle_eu_operation,
   handle_du_list,
   handle_du_remove,
   handle_du_install,
   handle_du_avllist,
   handle_ee_list,
   handle_ee_avllist,
   handle_ee_enable,
   handle_ee_lifecycle,
   handle_ee_lifecycle,
   handle_ee_lifecycle,
   handle_beep_init,
   handle_beep_uninit
};

#define REPO_PKG_INFO_MAGIC		"BRCMBEEP"

static int beep_NotifyHandle = ID_INVALID;
static void *reqCxt = NULL;

/*Get list of info of installed EE
* return JSON string: array of EE info
*  EE info: name, version, status, 
*/
static char * handle_ee_list
   (int cmd __attribute__((unused)),
    const char *payload __attribute__((unused)),
    int *res)
{
   unsigned int i = 0;
   char *jsEE = NULL;
   char path[16] = {0};
   json_object *jsonObj = NULL;
   json_object *jsonArray = NULL;
   json_object *eeEntry = NULL;
   json_object *tmp = NULL;
   CmsRet ret = CMSRET_SUCCESS;
   CmsMsgHeader *msg_send = NULL;
   CmsMsgHeader *msg_receive = NULL;
   lcm_ee_entry_t *entry = NULL;
   LcmGetTblFromDbResponse *msgBody = NULL;

   if(NULL == (jsonObj = json_object_new_object()))
   {
      *res = RESULT_EPKT;
      return NULL;
   }

   msg_send = build_msg_get_tbl(LCM_TBL_NAME_EE);
   if (msg_send == NULL)
   {
      *res = RESULT_EINTERNAL;
      jsEE = strdup("{\"eelist\":[]}");
      return jsEE;
   }

   ret = cmsMsg_sendAndGetReplyBufWithTimeout
      (msgHandleTask, msg_send, &msg_receive, TIMEOUT_MSG);

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg_send);

   if (ret != CMSRET_SUCCESS || msg_receive == NULL)
   {
      *res = RESULT_EINTERNAL;
      jsEE = strdup("{\"eelist\":[]}");
      bbcLog_error("Request message 0x%x was failed, ret=%d",
                   CMS_MSG_LCM_GET_TBL_FROM_DB_REQUEST, ret);
      return jsEE;
   }

   msgBody = (LcmGetTblFromDbResponse *) (msg_receive+1);

   if (msgBody->numberOfEEentries == 0)
   {
      jsEE = strdup("{\"eelist\":[]}");
      return jsEE;
   }

   entry = (lcm_ee_entry_t *)(msgBody+1);
   jsonArray  = json_object_new_array();

   for (; entry != NULL && i < msgBody->numberOfEEentries; i++, entry++)
   {
      eeEntry = json_object_new_object();
      if (eeEntry)
      {
         tmp = json_object_new_string(entry->name);
         if(tmp)
            json_object_object_add(eeEntry, "name", tmp);
            
         tmp = json_object_new_string(entry->version);
         if(tmp)
            json_object_object_add(eeEntry, "version", tmp);
            
         tmp = json_object_new_string(entry->status);
         if(tmp)
            json_object_object_add(eeEntry, "status", tmp);

         tmp = json_object_new_string(entry->vendor);
         if(tmp)
            json_object_object_add(eeEntry, "vendor", tmp);

         snprintf(path, sizeof(path), "%d", entry->rowIdx);
         tmp = json_object_new_string(path);
         if(tmp)
            json_object_object_add(eeEntry, "path", tmp);

         tmp = json_object_new_int(EE_SUPPORT_RMV | EE_SUPPORT_UGD | EE_SUPPORT_CONT);
         if(tmp)
            json_object_object_add(eeEntry, "capbility", tmp);
         
         json_object_array_add(jsonArray, eeEntry);
      }      
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg_receive);

   json_object_object_add(jsonObj, "eelist", jsonArray);

   jsEE = strdup(json_object_to_json_string(jsonObj));

   json_object_put(jsonObj);
   
   bbcLog_verbose("JSON string of EE list: %s\n", jsEE);

   return jsEE;
}

static char * handle_du_list
     (int cmd __attribute__((unused)), 
      const char *payload,
      int *res)
{
   unsigned int eeTableSize = 0;
   unsigned int i = 0;
   unsigned int eeIdx = 0;
   char *jsDU = NULL;
   char *table = NULL;
   json_object* jsonObj = NULL;
   json_object *jsonArray = NULL;
   json_object *duEntry = NULL;
   json_object *tmp = NULL;
   json_object *eeObj;
   CmsRet ret = CMSRET_SUCCESS;
   CmsMsgHeader *msg_send = NULL;
   CmsMsgHeader *msg_receive = NULL;
   lcm_du_entry_t *entry = NULL;
   LcmGetTblFromDbResponse *msgBody = NULL;

   jsonObj = json_tokener_parse(payload);
   if(!jsonObj)
   {
      *res = RESULT_EPKT;
      bbcLog_error("Failed to parse payload: %s\n", payload);
      return NULL;
   } 

   if(!json_object_object_get_ex(jsonObj, "beepEE", &eeObj))
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return strdup("Not specified EE\n");
   }

   eeIdx = json_object_get_int(eeObj);
   if(eeIdx > EE_MAX)
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return strdup("Invalid EE index\n");
   }

   bbcLog_debug("Get DU list installed on %s\n", eeName[eeIdx]);

   msg_send = build_msg_get_tbl(LCM_TBL_NAME_DU);
   if (msg_send == NULL)
   {
      *res = RESULT_EINTERNAL;
      jsDU = strdup("{\"BeepDUs\":[]}");
      return jsDU;
   }

   ret = cmsMsg_sendAndGetReplyBufWithTimeout
      (msgHandleTask, msg_send, &msg_receive, TIMEOUT_MSG);

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg_send);

   if (ret != CMSRET_SUCCESS || msg_receive == NULL)
   {
      *res = RESULT_EINTERNAL;
      jsDU = strdup("{\"BeepDUs\":[]}");
      bbcLog_error("Request message 0x%x was failed, ret=%d",
                   CMS_MSG_LCM_GET_TBL_FROM_DB_REQUEST, ret);

      return jsDU;
   }

   msgBody = (LcmGetTblFromDbResponse *) (msg_receive+1);

   if (msgBody->numberOfDUentries == 0)
   {
      jsDU = strdup("{\"BeepDUs\":[]}");
      return jsDU;
   }

   /* skip over the EE table to the DU table */
   eeTableSize = sizeof(lcm_ee_entry_t) * msgBody->numberOfEEentries;
   table = (char *)(msgBody+1);
   entry = (lcm_du_entry_t *) (table + eeTableSize);

   jsonArray  = json_object_new_array();

   for (; entry != NULL && i < msgBody->numberOfDUentries; i++, entry++)
   {
      duEntry = json_object_new_object();
      if (duEntry)
      {
         tmp = json_object_new_string(entry->name);
         if(tmp)
            json_object_object_add(duEntry, "name", tmp);

         tmp = json_object_new_string(entry->uuid);
         if(tmp)
            json_object_object_add(duEntry, "uuid", tmp);

         tmp = json_object_new_string(entry->duid);
         if(tmp)
            json_object_object_add(duEntry, "duid", tmp);
            
         tmp = json_object_new_string(entry->status);
         if(tmp)
            json_object_object_add(duEntry, "status", tmp);

         tmp = json_object_new_string(entry->version);
         if(tmp)
            json_object_object_add(duEntry, "version", tmp);

         tmp = json_object_new_string(entry->description);
         if(tmp)
            json_object_object_add(duEntry, "desc", tmp);

         tmp = json_object_new_string(entry->vendor);
         if(tmp)
            json_object_object_add(duEntry, "vendor", tmp);
         
         json_object_array_add(jsonArray, duEntry);
      }      
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg_receive);

   json_object_object_add(jsonObj, "BeepDUs", jsonArray);

   jsDU = strdup(json_object_to_json_string(jsonObj));

   json_object_put(jsonObj);
      
   bbcLog_verbose("JSON string of DU list: %s\n", jsDU);
   
   return jsDU;
}

static char * handle_eu_list
     (int cmd __attribute__((unused)), 
      const char *payload,
      int *res)
{
   unsigned int eeTableSize = 0;
   unsigned int duTableSize = 0;
   unsigned int i = 0;
   unsigned int eeIdx = 0;
   char *jsEU = NULL;
   char *table = NULL;
   json_object* jsonObj = NULL;
   json_object *jsonArray = NULL;
   json_object *euEntry = NULL;
   json_object *tmp = NULL;
   json_object *eeObj;
   CmsRet ret = CMSRET_SUCCESS;
   CmsMsgHeader *msg_send = NULL;
   CmsMsgHeader *msg_receive = NULL;
   lcm_eu_entry_t *entry = NULL;
   LcmGetTblFromDbResponse *msgBody = NULL;
   
   jsonObj = json_tokener_parse(payload);
   if(!jsonObj)
   {
      *res = RESULT_EPKT;
      bbcLog_error("  E: Failed to parse payload: %s\n", payload);
      return NULL;
   }

   if(!json_object_object_get_ex(jsonObj, "beepEE", &eeObj))
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return strdup("Not specified EE\n");
   }

   eeIdx = json_object_get_int(eeObj);
   if(eeIdx > EE_MAX)
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return strdup("Invalid EE index\n");
   }

   bbcLog_verbose(" Get EU list on %s\n", eeName[eeIdx]);   

   msg_send = build_msg_get_tbl(LCM_TBL_NAME_EU);
   if (msg_send == NULL)
   {
      *res = RESULT_EINTERNAL;
      jsEU = strdup("{\"BeepEUs\":[]}");
      return jsEU;
   }

   ret = cmsMsg_sendAndGetReplyBufWithTimeout
      (msgHandleTask, msg_send, &msg_receive, TIMEOUT_MSG);

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg_send);

   if (ret != CMSRET_SUCCESS || msg_receive == NULL)
   {
      *res = RESULT_EINTERNAL;
      jsEU = strdup("{\"BeepEUs\":[]}");
      bbcLog_error("Request message 0x%x was failed, ret=%d",
                   CMS_MSG_LCM_GET_TBL_FROM_DB_REQUEST, ret);

      return jsEU;
   }

   msgBody = (LcmGetTblFromDbResponse *) (msg_receive+1);

   if (msgBody->numberOfEUentries == 0)
   {
      jsEU = strdup("{\"BeepEUs\":[]}");
      return jsEU;
   }

   /* skip over the EE and DU tables to the EU table */
   eeTableSize = sizeof(lcm_ee_entry_t) * msgBody->numberOfEEentries;
   duTableSize = sizeof(lcm_du_entry_t) * msgBody->numberOfDUentries;
   table = (char *)(msgBody+1);
   entry = (lcm_eu_entry_t *)(table + eeTableSize + duTableSize);

   jsonArray  = json_object_new_array();

   for (; entry != NULL && i < msgBody->numberOfEUentries; i++, entry++)
   {
      euEntry = json_object_new_object();
      if (euEntry)
      {
         tmp = json_object_new_string(entry->name);
         if(tmp)
            json_object_object_add(euEntry, "name", tmp);

         tmp = json_object_new_string(entry->euid);
         if(tmp)
            json_object_object_add(euEntry, "euid", tmp);
            
         tmp = json_object_new_string(entry->status);
         if(tmp)
            json_object_object_add(euEntry, "status", tmp);

         tmp = json_object_new_string(entry->version);
         if(tmp)
            json_object_object_add(euEntry, "version", tmp);

         tmp = json_object_new_string(entry->description);
         if(tmp)
            json_object_object_add(euEntry, "desc", tmp);
         
         json_object_array_add(jsonArray, euEntry);
      }      
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg_receive);

   json_object_object_add(jsonObj, "BeepEUs", jsonArray);

   jsEU = strdup(json_object_to_json_string(jsonObj));

   json_object_put(jsonObj);
      
   bbcLog_verbose("JSON string of EU list: %s\n", jsEU);
   
   return jsEU;
}

unsigned int euStateChange
   (unsigned int eeIdx, const char *euID, const char *euName,
    const char *euVer,  int action)
{
   int len = 0;
   unsigned int ret = RESULT_OK;
   BcmRet bcmRet = BCMRET_SUCCESS;
   char log_line[BUFLEN_256] = {0};
   CmsMsgHeader *msg = NULL;
   //CmsMsgHeader *msg_receive = NULL;
   EUrequestStateChangedMsgBody *msgBody = NULL;

   if(eeIdx > EE_MAX)
   {
      snprintf(log_line, sizeof(log_line),
               "Invalid EE index %d\n", eeIdx);
      bbcLog_error(log_line);
      return RESULT_EPRAM;
   }

   if (action != START && action != STOP)
   {
      bbcLog_error("  Invalid action %d\n", action);
      return RESULT_EPRAM;
   }

   len = sizeof(CmsMsgHeader) + sizeof(EUrequestStateChangedMsgBody);
   msg = (CmsMsgHeader *)cmsMem_alloc(len, ALLOC_ZEROIZE);
   if (msg == NULL)
   {
      cmsLog_error("Failed to allocate %d bytes for msg 0x%x",
                   len, CMS_MSG_REQUEST_EU_STATE_CHANGE);
      return RESULT_EINTERNAL;
   }

   msg->type = CMS_MSG_REQUEST_EU_STATE_CHANGE;
   msg->src = MAKE_SPECIFIC_EID(gettid(), EID_BBCD);
   msg->dst = EID_OPENPLAT_MD;
   msg->flags_request = 1;
   msg->dataLength = sizeof(EUrequestStateChangedMsgBody);
   msgBody = (EUrequestStateChangedMsgBody *)(msg + 1);

   if (action == START)
      strncpy(msgBody->operation, SW_MODULES_OPERATION_START, BUFLEN_32);
   else if (action == STOP)
      strncpy(msgBody->operation, SW_MODULES_OPERATION_STOP, BUFLEN_32);
   strncpy(msgBody->name, euName, BUFLEN_32);
   strncpy(msgBody->euid, euID, BUFLEN_64);
   strncpy(msgBody->version, euVer, BUFLEN_64);

   bcmRet = (BcmRet) cmsMsg_send(msgHandleTask, msg);

   //bcmRet = cmsMsg_sendAndGetReplyBufWithTimeout
   //   (msgHandleTask, msg, &msg_receive, TIMEOUT_MSG);

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
   //CMSMEM_FREE_BUF_AND_NULL_PTR(msg_receive);

   if (bcmRet != BCMRET_SUCCESS)
   {
      if (action == START)
         bbcLog_error("  Failed to start %s's EU: name=%s. version=%s. euID=%s, ret=%d\n",
                         eeName[eeIdx], euName, euVer, euID, bcmRet);
      else
         bbcLog_error("  Failed to stop %s's EU: name=%s. version=%s. euID=%s, ret=%d\n",
                         eeName[eeIdx], euName, euVer, euID, bcmRet);

      ret = RESULT_EINTERNAL;
   }

   return ret;
}

/*Notify BBC client to trigger refresh*/
static void event_handler (Event evt, Object obj,
         void *data __attribute__((unused)), 
         unsigned int ret)
{
   char *info = NULL;
   if((evt > EVTMAX) || (obj > OBJMAX))
   {
      notifDisable();
      return;
   }
   
   if(ID_INVALID != beep_NotifyHandle)
   {
      json_object *jsonObj = json_object_new_object(), *tmp;
      if(jsonObj)
      {
         tmp = json_object_new_string(objName[obj]);
         if(tmp)
            json_object_object_add(jsonObj, "object", tmp);
            
         tmp = json_object_new_string(eventName[evt]);
         if(tmp)
            json_object_object_add(jsonObj, "event", tmp);
            
         tmp = json_object_new_string((ret == 0)? "OK" : "time out");
         if(tmp)
            json_object_object_add(jsonObj, "result", tmp);
            
         info = strdup(json_object_to_json_string(jsonObj));
         json_object_put(jsonObj);
      }
      
      if(info)
      {
         if(0 != notify_set(beep_NotifyHandle, (unsigned char *)info, strlen(info),PAYLOAD_TEXT))
            bbcLog_debug("  E: Failed to send notificatioin to BBC client\n");
      }
   }
   else
   {
      bbcLog_verbose(" No notifier registered\n");
   }

   notifDisable();
}

/*Check EE status: installed or not; if installed, check if active or not
*  return: error message; if not null, DU or EU operation is prohibited
*/
static char *check_ee_state(unsigned int eeIdx)
{
   unsigned int status = 0;
   char errMsg[BUFLEN_256] = {0};

   if((RESULT_OK == isEEInstalled(eeIdx, &status)) &&(DU_INSTALLED != status))
   {
      snprintf(errMsg, BUFLEN_256 -1,  "%s %s", eeName[eeIdx], ERRMSG_EE_UNINSTALLED);
      return strdup(errMsg);
   }

   if((RESULT_OK == isEEActive(eeIdx, &status)) &&(EE_ACTIVE != status))
   {
      snprintf(errMsg, BUFLEN_256 -1,  "%s %s", eeName[eeIdx], ERRMSG_EE_INACTIVE);
      return strdup(errMsg);
   }

   return NULL;
}

static unsigned int operate_eu(int cmd, unsigned int eeIdx, EU *pEU)
{
   unsigned int ret = RESULT_OK;
   Event evt = (BEEP_CMD_EUSTRT == cmd)? START : STOP;

   ret = euStateChange(eeIdx, pEU->euid, pEU->name, pEU->version, evt);
   notifEnable(OBJEU, evt, (void *)pEU, sizeof(EU), event_handler);

   return ret;
}

static char * handle_eu_operation(int cmd, const char *payload, int *res)
{
   json_object* jsonObj = NULL;
   json_object * idObj = NULL;
   json_object * nameObj = NULL;
   json_object * verObj = NULL;
   json_object *eeObj = NULL;

   EU eu, *pEU = &eu;
   unsigned int eeIdx = EE_BEE;

   jsonObj = json_tokener_parse(payload);
   if(NULL == jsonObj)
   {
      bbcLog_error("  E: Invalid content of JSON command\n");
      *res = RESULT_EPKT;
      return NULL;
   }

   memset(pEU, 0, sizeof(EU));

   if(!json_object_object_get_ex(jsonObj, "id", &idObj)
      || !json_object_object_get_ex(jsonObj, "name", &nameObj)
      || !json_object_object_get_ex(jsonObj, "version", &verObj)
      || !json_object_object_get_ex(jsonObj, "beepEE", &eeObj))
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      bbcLog_error("  E: Missing parameter(s). EUID, name, version and EE should be carried as parameters\n");
      return NULL;
   }

   eeIdx = json_object_get_int(eeObj);
   if(eeIdx > EE_MAX)
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return strdup("Invalid EE index\n");
   }

   char *errMsg = check_ee_state(eeIdx);
   if(errMsg)
   {
      *res = RESULT_EINTERNAL;
      json_object_put(jsonObj);
      return errMsg;
   }    

   strncpy(pEU->euid, json_object_get_string(idObj), BUFLEN_64 - 1);
   strncpy(pEU->name, json_object_get_string(nameObj), BUFLEN_32 -1);
   strncpy(pEU->version, json_object_get_string(verObj), BUFLEN_32 -1);
   pEU->eeIdx = eeIdx;

   bbcLog_debug(" EU opereration: id=%s, name=%s, ver=%s on %s\n", pEU->euid, pEU->name, pEU->version, eeName[eeIdx]);
   
   json_object_put(jsonObj);
   *res = operate_eu(cmd, eeIdx, pEU);
   
   return NULL;
}

#if 0   // TODO
/*Get list of EUs installed in EE specified by eeIdx
*  In simulation, we only return sambaservice, cwmp in BEE
*/
static GPtrArray * get_eu_list(unsigned int eeIdx, char *euName)
{
   return (GPtrArray *)euInfoGet(eeIdx, euName);  
}

static GPtrArray * get_du_list(unsigned int eeIdx, char * name)
{
   return (GPtrArray *)duInfoGet(eeIdx, name);
}

/*Get installed EEs*/
static GPtrArray * get_ee_list(void)
{
   return (GPtrArray *)eeInfoGet(NULL);
}
#endif   // TODO

#if 0   // NO NEED
static char *beep_lifeCycle[3] = {"install", "update", "uninstall"};

/*Notify BBC client to trigger refresh*/
static void event_handler (Event evt, Object obj,
         void *data __attribute__((unused)), 
         unsigned int ret)
{
   char *info = NULL;
   if((evt > EVTMAX) || (obj > OBJMAX))
   {
      notifDisable();
      return;
   }
   
   if(ID_INVALID != beep_NotifyHandle)
   {
      json_object *jsonObj = json_object_new_object(), *tmp;
      if(jsonObj)
      {
         tmp = json_object_new_string(objName[obj]);
         if(tmp)
            json_object_object_add(jsonObj, "object", tmp);
            
         tmp = json_object_new_string(eventName[evt]);
         if(tmp)
            json_object_object_add(jsonObj, "event", tmp);
            
         tmp = json_object_new_string((ret == 0)? "OK" : "time out");
         if(tmp)
            json_object_object_add(jsonObj, "result", tmp);
            
         info = strdup(json_object_to_json_string(jsonObj));
         json_object_put(jsonObj);
      }
      
      if(info)
      {
         if(0 != notify_set(beep_NotifyHandle, (unsigned char *)info, strlen(info),PAYLOAD_TEXT))
            bbcLog_debug("  E: Failed to send notificatioin to BBC client\n");
      }
   }
   else
      bbcLog_verbose(" No notifier registered\n");

   notifDisable();
}

static unsigned int operate_eu(int cmd, unsigned int eeIdx, EU *pEU)
{
   unsigned int ret = RESULT_OK;
   Event evt = (BEEP_CMD_EUSTRT == cmd)? START : STOP;

   ret = euStateChange(eeIdx, pEU->euid, pEU->name, pEU->version, evt);
   notifEnable(OBJEU, evt, (void *)pEU, sizeof(EU), event_handler);

   return ret;
}

static unsigned int enable_ee(EE *pE, int action)
{
   unsigned int ret = RESULT_OK;

   ret = eeEnable(pE, action);
   notifEnable(OBJEE, action, (void *)pE, sizeof(EE), event_handler);

   return ret;
}

static unsigned int operate_ee(EE *pE, const char *userName, const char *password, int action)
{
   unsigned int ret = RESULT_OK;

   ret = eeStateChange(pE, userName, password, action);
   notifEnable(OBJEE, action, (void *)pE, sizeof(EE), event_handler);

   return ret;
}

static unsigned int remove_du(unsigned int eeIdx, DU *pDU)
{ 
   unsigned int ret = RESULT_OK;

   ret = duUninstall(eeIdx, pDU->uuid, pDU->version);
   notifEnable(OBJDU, UNINSTALL, (void *)pDU, sizeof(DU), event_handler);

   return ret;
}

static void update_du_status(GPtrArray * avl_dus, GPtrArray * instd_dus)
{
   unsigned int i, j;
   if(!avl_dus ||!instd_dus)
      return;

   for(i=0; i<avl_dus->len; i++)
   {
      DU *avl_du = g_ptr_array_index(avl_dus, i);
      for(j=0; j<instd_dus->len; j++)
      {
         /*This works for EE due to same field name and size of 
       *structure DU and EE
       */
         DU *instd_du = g_ptr_array_index(instd_dus, j);
         /*Using name and version as keys. BEEP has no special naming scheme for DU
      * there is possibility that name confliction happens
     */
         if(g_strcmp0(instd_du->name, avl_du->name) == 0)
         {
            if(util_vercmp(instd_du->version, avl_du->version) < 0)
               snprintf(avl_du->status, BUFLEN_32 -1, "update");
            else
               snprintf(avl_du->status, BUFLEN_32 -1, "installed");

            if(PKGTYPE_EE == avl_du->pkgType)
               avl_du->path = strdup(instd_du->path);
            break;
         }
      }
   }
}

/*There is a tool named "reposcan" to scan the repository and generate a file named Packages
*  this function reads this file and generates a list of available packages
*/
static GPtrArray * get_avldu_list(const char *server, char *name, char *pw, int mode)
{
   return NULL;
   DU *du = NULL;
   FILE *fp;
   char * line = NULL;
   size_t len = 0;
   ssize_t read;
   char repoPkgInfoFile[BUFLEN_128];
   
   GPtrArray * du_array = g_ptr_array_new_full(1, duInfoDestroy);
   if(!du_array)
      return NULL;

      char file[BUFLEN_1024] = {0};
      char bbcdWorkDir[BUFLEN_128];
      const char *dataDirName;

      snprintf(file, BUFLEN_1024 - 1, "%s/%s", server, "Packages");
      bbcLog_verbose("  Package file URL=%s\n", file);

      beepParam_getPersistentDirName(&dataDirName);
      sprintf(bbcdWorkDir, "%s%s/", dataDirName, BBCD_DIR);
      sprintf(repoPkgInfoFile, "%s%s/Packages", dataDirName, BBCD_DIR);

      //downlod the file from server
      if(mode == 1)
      {
         if(beepPkg_startDownload(file,
                                  name,
                                  pw,
                                  bbcdWorkDir) != SPDRET_SUCCESS)
         {
            bbcLog_error("  E: Failed to download package info file\n");
            return du_array;
         }
      }
   
   fp = fopen(repoPkgInfoFile, "r");
   if(!fp)
   {
      bbcLog_error("  E: No package info file found\n");
      return du_array;
   }
   
   read = getline(&line, &len, fp);
   if (!line) 
      goto exit;

   if(strncmp(line, REPO_PKG_INFO_MAGIC, strlen(REPO_PKG_INFO_MAGIC)) != 0)
   {
      bbcLog_error("  E: Invalid package info file\n");
      goto exit;
   }   
   while((read = getline(&line, &len, fp)) != -1)
   {   
      if((line[0] == 0x0A) ||(line[0] == 0x0D))
      {   
         if(du)
         {      
            if(du->name[0] != '\0')
               g_ptr_array_add(du_array, (gpointer)du);
            else
               free(du);
               
             du = NULL;
         }

         if(!du)
         {
            du = g_malloc0(sizeof(DU));
         }
      }  
      else
      {      
         line[strlen(line)-1] = '\0';
         char **entry = g_strsplit(line, ":", -1);
         char *val = entry[1];
         val = g_strchug(val);
         char *key = entry[0];
         char eeName[BUFLEN_32] = {0};

         if(du){
            if(g_strcmp0(key, "eeName") == 0)
            {
               strncpy(eeName, val, BUFLEN_32 -1);
               strncpy(du->eeName, val, BUFLEN_32 -1);
            }
            else if(g_strcmp0(key, "pkgName") == 0)
               strncpy(du->name, val, BUFLEN_32 -1);
            else if(g_strcmp0(key, "version") == 0)
               strncpy(du->version, val, BUFLEN_32 -1); 
            else if(g_strcmp0(key, "vendor") == 0)
               strncpy(du->vendor, val,BUFLEN_32 -1);            
            else if(g_strcmp0(key, "description") == 0)
               strncpy(du->description, val, BUFLEN_256 -1);
            else if(g_strcmp0(key, "file") == 0)
               du->file = strdup(val);        
            else if((g_strcmp0(key, "EEPkg") == 0) && (g_strcmp0(val, "yes") == 0))
               du->pkgType= PKGTYPE_EE;
               
            if(PKGTYPE_EE == du->pkgType)  /*EE package. overwrite package name with ee name*/
               strncpy(du->name, eeName, BUFLEN_32 -1);  
         }            
         g_strfreev(entry);
      }

   }   

   if(du)
   {      
      if(du->name[0] != '\0')
         g_ptr_array_add(du_array, (gpointer)du);
      else
         free(du);

      du = NULL;
   }

exit:
   if(line) 
      free(line);

   fclose(fp);

   return du_array;
}
#endif   // NO NEED

#if 0   // NO NEED
static char * handle_eu_operation(int cmd, const char *payload, int *res)
{
   json_object* jsonObj = NULL;
   json_object * idObj = NULL;
   json_object * nameObj = NULL;
   json_object * verObj = NULL;
   json_object *eeObj = NULL;

   EU eu, *pEU = &eu;
   unsigned int eeIdx = EE_BEE;

   jsonObj = json_tokener_parse(payload);
   if(NULL == jsonObj)
   {
      bbcLog_error("  E: Invalid content of JSON command\n");
      *res = RESULT_EPKT;
      return NULL;
   }

   memset(pEU, 0, sizeof(EU));

   if(!json_object_object_get_ex(jsonObj, "id", &idObj)
      || !json_object_object_get_ex(jsonObj, "name", &nameObj)
      || !json_object_object_get_ex(jsonObj, "version", &verObj)
      || !json_object_object_get_ex(jsonObj, "beepEE", &eeObj))
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      bbcLog_error("  E: Missing parameter(s). EUID, name, version and EE should be carried as parameters\n");
      return NULL;
   }

   eeIdx = json_object_get_int(eeObj);
   if(eeIdx > EE_MAX)
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return strdup("Invalid EE index\n");
   }

   char *errMsg = check_ee_state(eeIdx);
   if(errMsg)
   {
      *res = RESULT_EINTERNAL;
      json_object_put(jsonObj);
      return errMsg;
   }    

   strncpy(pEU->euid, json_object_get_string(idObj), BUFLEN_64 - 1);
   strncpy(pEU->name, json_object_get_string(nameObj), BUFLEN_32 -1);
   strncpy(pEU->version, json_object_get_string(verObj), BUFLEN_32 -1);
   pEU->eeIdx = eeIdx;

   bbcLog_debug(" EU opereration: id=%s, name=%s, ver=%s on %s\n", pEU->euid, pEU->name, pEU->version, eeName[eeIdx]);
   
   json_object_put(jsonObj);
   *res = operate_eu(cmd, eeIdx, pEU);
   
   return NULL;
}
#endif   // NO NEED

/*Get DU list in BEEP package repository
*  payload(INPUT): parameter as JSON string which carries server IP, user
*     name and password of user account
*  res(OUTPUT): result code
*  return: JSON string of DU list
*/
static char * handle_du_avllist(int cmd __attribute__((unused)), const char *payload, int *res)
{
   char *json = NULL;
#if 0   // NO NEED
   guint i;
   json_object* jsonObj = NULL;
   json_object * serverURL = NULL;
   json_object * modeObj = NULL;
   json_object * eeObj = NULL;
   json_object * nameObj = NULL;
   json_object * pwObj = NULL;
   json_object * dulObj, *jsonArray;
   char fileUrl[BUFLEN_1024];
   char name[BUFLEN_64] = {0};
   char passwd[BUFLEN_64] = {0};
   int mode = 0;
   unsigned int eeIdx;  /*1: force mode*/
   GPtrArray * instd_du_array = NULL;
   GPtrArray * du_array = NULL;

   jsonObj = json_tokener_parse(payload);
   if(!jsonObj)
   {
      *res = RESULT_EPKT;
      bbcLog_error("  Invalid packet: %s\n", payload);
      return NULL;
   }
   
   if(!json_object_object_get_ex(jsonObj, "server", &serverURL)
      || !json_object_object_get_ex(jsonObj, "mode", &modeObj)
      ||!json_object_object_get_ex(jsonObj, "beepEE", &eeObj))
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return NULL;
   }

   strncpy(fileUrl, json_object_get_string(serverURL), BUFLEN_1024 - 1);
   mode = json_object_get_int(modeObj);
   eeIdx = json_object_get_int(eeObj);
   if(eeIdx > EE_MAX)
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return strdup("Invalid EE index\n");
   }

   if(json_object_object_get_ex(jsonObj, "name", &nameObj))
   {
      const char * n = json_object_get_string(nameObj);
      strncpy(name, n, BUFLEN_64 - 1);
   }

   if(json_object_object_get_ex(jsonObj, "passwd", &pwObj))
   {
      const char * pw = json_object_get_string(pwObj);
      strncpy(passwd, pw, BUFLEN_64 - 1);
   }

   bbcLog_verbose("Get list available packages for %s on server=%s. name=%s. passwd=%s. mode=%d\n", eeName[eeIdx], fileUrl, name, passwd, mode);
   
   instd_du_array = get_du_list(eeIdx, NULL);
   du_array = get_avldu_list(fileUrl, name, passwd, mode);
   update_du_status(du_array, instd_du_array);

   if((dulObj = json_object_new_object()))
   {
      if((jsonArray = json_object_new_array()))
      {
         if(du_array &&(du_array->len > 0))
         {
            for(i=0; i<du_array->len; i++)
            {
               DU *du = g_ptr_array_index(du_array, i);
               json_object *duEntry;

               if(PKGTYPE_EE == du->pkgType)
                  continue;
               if(g_strcmp0(eeName[eeIdx], du->eeName) != 0)
                  continue;

               duEntry = json_object_new_object();
               if(duEntry)
               {
                  json_object *tmp;
                  int state = 0;
                  
                  if((tmp = json_object_new_string(du->name)))
                     json_object_object_add(duEntry, "name", tmp);
                     
                  if((tmp = json_object_new_string(du->version)))
                     json_object_object_add(duEntry, "version", tmp);
                     
                  /*0: uninstalled. next to install this DU
            * 1: already uninstalled. install button is greyed out
            * 2: installed. higher version of DU available. "update" this DU
            */
                  if(du->status[0] != '\0')
                     state = (g_strcmp0(du->status, "installed") == 0)?  1: 2;             
                  if((tmp = json_object_new_int(state)))
                     json_object_object_add(duEntry, "state", tmp);
                     
                  if((tmp = json_object_new_string(du->description)))
                     json_object_object_add(duEntry, "desc", tmp);

                  if((du->file) && (tmp = json_object_new_string(du->file)))
                        json_object_object_add(duEntry, "file", tmp);    

                  if((tmp = json_object_new_string(du->vendor)))
                        json_object_object_add(duEntry, "vendor", tmp);

                  json_object_array_add(jsonArray, duEntry);
               }
            }
         }

         json_object_object_add(dulObj, "BeepAvlDUs", jsonArray);
      }
      json = strdup(json_object_to_json_string(dulObj));
      json_object_put(dulObj);
   }

   if(du_array)
      g_ptr_array_free (du_array, TRUE);
   if(instd_du_array)
      g_ptr_array_free(instd_du_array, TRUE); 

   json_object_put(jsonObj);   
   bbcLog_verbose("JSON string of available DUs list: %s\n", json);
   
#endif   // NO NEED
   return json;   
}

static char * handle_du_remove(int cmd __attribute__((unused)), const char *payload, int *res)
{
#if 0   // NO NEED
   json_object* jsonObj = NULL;
   json_object * uuidObj = NULL;
   json_object * duidObj = NULL;
   json_object * verObj = NULL;
   json_object * nameObj = NULL;
   json_object *eeObj = NULL;
   DU du ;

   char *errMsg;
   unsigned int eeIdx = EE_BEE;

   memset(&du, 0, sizeof(DU));

   jsonObj = json_tokener_parse(payload);
   if(NULL == jsonObj)
   {
      bbcLog_error("  E: Invalid content of JSON command: %s\n", payload);
      *res = RESULT_EPKT;
      return NULL;
   }

   if(!json_object_object_get_ex(jsonObj, "duid", &duidObj)
         || !json_object_object_get_ex(jsonObj, "uuid", &uuidObj)
         || !json_object_object_get_ex(jsonObj, "version", &verObj)
         || !json_object_object_get_ex(jsonObj, "beepEE", &eeObj)
         || !json_object_object_get_ex(jsonObj, "name", &nameObj))
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      bbcLog_error("  E: Missing parameters\n");
      return NULL;
   }
   
   strncpy(du.duid, json_object_get_string(duidObj), BUFLEN_64 -1);
   strncpy(du.uuid, json_object_get_string(uuidObj), BUFLEN_64 -1);
   strncpy(du.version, json_object_get_string(verObj), BUFLEN_32 -1);
   strncpy(du.name, json_object_get_string(nameObj), BUFLEN_32 -1);
   du.eeIdx = eeIdx = json_object_get_int(eeObj);

   if(eeIdx > EE_MAX)
   {
      bbcLog_error("  E: Invalid EE index\n");
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return NULL;
   }

   errMsg = check_ee_state(eeIdx);
   if(errMsg)
   {
      *res = RESULT_EINTERNAL;
      json_object_put(jsonObj);
      return errMsg;
   }
   
   bbcLog_verbose(" Remove DU in EE %s: uuid=%s, duID=%s, ver=%s.\n", eeName[eeIdx],  du.uuid, du.duid, du.version);     
      
   json_object_put(jsonObj);   
   *res = remove_du(eeIdx, &du);

#endif   // NO NEED
   return NULL;
}

/*Install a new package or update an existing package
*  payload(INPUT): carries parameter in JSON string. 
*     to install, parameter includes file url, name and password of user account
*     to update, parameter includes file url, package name and version(not used) of existing package, user name and pw
*     mode: 1=install; 2=update
*     EEpkg: flag to show to install BEE or normal package
*  return: file url if successful
*/
static char * handle_du_install(int cmd __attribute__((unused)), const char *payload, int *res)
{
#if 0   // NO NEED
   json_object* jsonObj = NULL;
   json_object * urlObj = NULL;
   json_object * eeObj = NULL;
   json_object * nameObj = NULL;
   json_object * pwObj = NULL;
   json_object * modeObj = NULL;
   char name[BUFLEN_64] = {0};
   char passwd[BUFLEN_64] = {0};
   json_object * pkgNameObj = NULL;
   json_object * verObj = NULL;
   DU du, *pDU = &du;
   int mode = 0, evt;
   unsigned int eeIdx = EE_BEE;

   jsonObj = json_tokener_parse(payload);
   if(!jsonObj)
   {
      *res = RESULT_EPKT;
      bbcLog_error("  E:invalid content of json command: %s\n", payload);
      return NULL;
   }

   if(!json_object_object_get_ex(jsonObj, "url", &urlObj)
      ||!json_object_object_get_ex(jsonObj, "mode", &modeObj)
      || !json_object_object_get_ex(jsonObj, "pkgname", &pkgNameObj)
      || !json_object_object_get_ex(jsonObj, "version", &verObj)
      || !json_object_object_get_ex(jsonObj, "beepEE", &eeObj))
   {
      *res = RESULT_EPKT;
      bbcLog_error("  E: missing parameter(s)\n");
      json_object_put(jsonObj);
      return NULL;
   }

   memset(pDU, 0, sizeof(DU));

   eeIdx =  json_object_get_int(eeObj);
   if(eeIdx > EE_MAX)
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return NULL;
   }

   mode = json_object_get_int(modeObj);
   evt = (1 == mode)? INSTALL : UPDATE;
   strncpy(pDU->name, json_object_get_string(pkgNameObj), BUFLEN_32 -1);
   strncpy(pDU->version, json_object_get_string(verObj), BUFLEN_32 -1);
   pDU->file = strdup(json_object_get_string(urlObj));
   pDU->eeIdx = eeIdx;

   if(json_object_object_get_ex(jsonObj, "user", &nameObj))
   {
      const char * n = json_object_get_string(nameObj);
      strncpy(name, n, BUFLEN_64 - 1);
   }

   if(json_object_object_get_ex(jsonObj, "passwd", &pwObj))
   {
      const char * pw = json_object_get_string(pwObj);
      strncpy(passwd, pw, BUFLEN_64 - 1);
   }

   bbcLog_verbose("  %s %s(ver: %s) on %s\n", (INSTALL== evt)? "Install":"Update", pDU->name, pDU->version, eeName[eeIdx]);
   bbcLog_verbose("  user=%s. password=%s.\n", name, passwd);    

   char *errMsg = check_ee_state(eeIdx);
   if(errMsg)
   {
      json_object_put(jsonObj);
      *res = RESULT_EINTERNAL;
      return errMsg;
   }
   if(INSTALL== evt)
      *res = duInstall(eeIdx, pDU->file, name, passwd);
   else if(UPDATE== evt)
      *res = duUpdate(eeIdx, pDU->file, name, passwd, pDU->name); 

   json_object_put(jsonObj);
   if(pDU->file)
      free(pDU->file);
      
   notifEnable(OBJDU, evt, pDU, sizeof(DU), event_handler);
#endif   // NO NEED
   return NULL;
}

/*Get available EE packages in repository
* take EE package as DU package
*/
static char * handle_ee_avllist(int cmd __attribute__((unused)), const char *payload, int *res)
{
   char *avlEEList = NULL;  
#if 0   // NO NEED
   json_object* jsonObj = NULL;
   json_object * serverURL = NULL;   
   json_object * nameObj = NULL;
   json_object * pwObj = NULL;
   json_object * modeObj = NULL;
   json_object * jsonArray, *entry, *tmp;
   
   char server[BUFLEN_128];
   char name[BUFLEN_64] = {0};
   char passwd[BUFLEN_64] = {0};
   int mode = 0;  /*1: force mode*/
   GPtrArray * instdEE_array = NULL;
   GPtrArray * avlDU_array = NULL;
   DU *duInfo;
   guint i, state;

   jsonObj = json_tokener_parse(payload);
   if(!jsonObj)
   {
      *res = RESULT_EPKT;
      return NULL;
   }
   if(!json_object_object_get_ex(jsonObj, "server", &serverURL))
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return NULL;
   }
   else
   {
      const char * url = json_object_get_string(serverURL);
      strncpy(server, url, BUFLEN_128 - 1);
   }

   if(json_object_object_get_ex(jsonObj, "name", &nameObj))
   {
      const char * n = json_object_get_string(nameObj);
      strncpy(name, n, BUFLEN_64 - 1);
   }

   if(json_object_object_get_ex(jsonObj, "passwd", &pwObj))
   {
      const char * pw = json_object_get_string(pwObj);
      strncpy(passwd, pw, BUFLEN_64 - 1);
   }

   if(!json_object_object_get_ex(jsonObj, "mode", &modeObj))
   {
      *res = RESULT_EPKT;
      json_object_put(jsonObj);
      return NULL;
   }
   else
   {
      mode = json_object_get_int(modeObj);
   }
   json_object_put(jsonObj);

   bbcLog_verbose("server=%s. name=%s. passwd=%s. mode=%d\n", server, name, passwd, mode);
   
   jsonObj = json_object_new_object();
   jsonArray  = json_object_new_array();
   if((NULL == jsonObj) || (NULL == jsonArray))
   {
      *res =  RESULT_EINTERNAL;
      if(jsonObj) json_object_put(jsonObj);
      if(jsonArray) json_object_put(jsonArray);
      return NULL;
   }

   avlDU_array = get_avldu_list(server, name, passwd, mode);
   if (!avlDU_array)
      return NULL;
   
   instdEE_array = get_ee_list();
   update_du_status(avlDU_array, instdEE_array); 

   for(i=0; i<avlDU_array->len; i++)
   {
      duInfo = g_ptr_array_index(avlDU_array, i);
      if(PKGTYPE_EE != duInfo->pkgType)
         continue;
         
      entry = json_object_new_object();
      if(entry)
      {
         tmp = json_object_new_string(duInfo->name);
         if(tmp) json_object_object_add(entry, "name", tmp);

         tmp = json_object_new_string(duInfo->version);
         if(tmp) json_object_object_add(entry, "version", tmp);

         tmp = json_object_new_string(duInfo->description);
         if(tmp) json_object_object_add(entry, "desc", tmp);
         
         if(duInfo->file)
         {
            tmp = json_object_new_string(duInfo->file);
            if(tmp) json_object_object_add(entry, "file", tmp);
         }

         tmp = json_object_new_string(duInfo->vendor);
         if(tmp) json_object_object_add(entry, "vendor", tmp);

         if(duInfo->status[0] != '\0')
            state = (g_strcmp0(duInfo->status, "installed") == 0)? 1 : 2;
         else
            state = 0;
            
         tmp = json_object_new_int(state);
         if(tmp) json_object_object_add(entry, "state", tmp);

         if(duInfo->path)
         {
            tmp = json_object_new_string(duInfo->path);
            if(tmp) json_object_object_add(entry, "path", tmp);
         }
         
         json_object_array_add(jsonArray, entry);
      }
   }
   json_object_object_add(jsonObj, "BeepAvlEEs", jsonArray);

   if(avlDU_array)
      g_ptr_array_free (avlDU_array, TRUE);
   if(instdEE_array)
      g_ptr_array_free(instdEE_array, TRUE); 

   avlEEList = strdup(json_object_to_json_string(jsonObj));
   json_object_put(jsonObj);
      
   bbcLog_verbose("JSON string of Avl DUs list: %s\n", avlEEList);
   
#endif   // NO NEED
   return avlEEList;
}

/*start/stop EE. this is time consuming opertion. the final result is notified by BBC notification mechanism
* return: result code
* after lower handler execution, notification will be registered if result is OK
*/
static char * handle_ee_enable(int cmd __attribute__((unused)), const char *payload, int *res)
{
#if 0   // NO NEED
   json_object *jsonObj;
   json_object *nameObj, *pathObj, *enableObj, *verObj, *venObj;
   EE eeInfo, *pE = &eeInfo;
   int action;

   jsonObj = json_tokener_parse(payload);
   if(!jsonObj)
   {
      *res = RESULT_EPKT;
      return NULL;
   }

   memset(pE, 0, sizeof(EE));

    if(!json_object_object_get_ex(jsonObj, "name", &nameObj)
         || !json_object_object_get_ex(jsonObj, "path", &pathObj)
         || !json_object_object_get_ex(jsonObj, "enable", &enableObj)
         || !json_object_object_get_ex(jsonObj, "version", &verObj)
         || !json_object_object_get_ex(jsonObj, "vendor", &venObj))
    {
      *res = RESULT_EPKT;
      bbcLog_error("  E: missing parameter(s)\n");
      json_object_put(jsonObj);
      return NULL;
    }
   
   strncpy(pE->name, json_object_get_string(nameObj), BUFLEN_32 - 1);
   pE->path = strdup(json_object_get_string(pathObj));
   action = json_object_get_int(enableObj);
   strncpy(pE->version, json_object_get_string(verObj), BUFLEN_32 - 1);
   strncpy(pE->vendor, json_object_get_string(venObj), BUFLEN_32 - 1);
   if(0 == action)
      action = STOP;
   else
      action = START;

   bbcLog_debug("Enable EE: name=%s; version=%s; vendor=%s; path=%s; action=%d\n", pE->name,
         pE->version, pE->vendor, pE->path, action);

   *res = enable_ee(pE, action);

   free(pE->path);
   json_object_put(jsonObj);
   
#endif   // NO NEED
   return NULL;
}

/*Lifecycle management for EE: Install(1), update(2) or uninstall(3) EE
* JSON keys: 
*  install: file, [user, passwd]
*  update: path, file, name, vendor, version, [user, passwd]
*  uninstall: name, version, vendor, path
* Note:
*  path: full path in MDM when uninstall; package file when install
*  action: define OPMODE_INSTALL OPMODE_UPDATE  OPMODE_REMOVE
*/
static char * handle_ee_lifecycle(int cmd, const char *payload, int *res)
{
#if 0   // NO NEED
   json_object* jsonObj = NULL;
   json_object * nameObj, *verObj, *vendorObj;
   json_object *pathObj, *fileObj;
   json_object *userObj, *pwObj;
   EE ee, *pEE = &ee;
   char user[BUFLEN_64] = {0};
   char pw[BUFLEN_64]= {0};
   int action = INSTALL;

   jsonObj = json_tokener_parse(payload);
   if(!jsonObj)
   {
      *res = RESULT_EPKT;
      bbcLog_error("  E: Failed to parse payload: %s\n", payload);
      return NULL;
   }   

   if((cmd > BEEP_CMD_EERMV) || (cmd < BEEP_CMD_EEINST))
   {
      *res = RESULT_EPKT;
      bbcLog_error("  E: Not supported action=%d\n", cmd);
      json_object_put(jsonObj);
      return NULL;
   }

   memset(pEE, 0, sizeof(EE));

   if((BEEP_CMD_EERMV == cmd) || (BEEP_CMD_EEUPG == cmd))
   {

      if(!json_object_object_get_ex(jsonObj, "name", &nameObj)
         || !json_object_object_get_ex(jsonObj, "version", &verObj)
         || !json_object_object_get_ex(jsonObj, "vendor", &vendorObj)
         || !json_object_object_get_ex(jsonObj, "path", &pathObj))
      {
         *res = RESULT_EPKT;
         bbcLog_error("  Missing parameter\n");
         goto EE_LC_EXIT;
      }

      strncpy(pEE->name, json_object_get_string(nameObj), BUFLEN_32 - 1);
      strncpy(pEE->version, json_object_get_string(verObj), BUFLEN_32 - 1);
      strncpy(pEE->vendor, json_object_get_string(vendorObj), BUFLEN_32 - 1);
      pEE->path = strdup(json_object_get_string(pathObj));
   }

   if((BEEP_CMD_EEINST == cmd) || (BEEP_CMD_EEUPG == cmd))
   {
      if(!json_object_object_get_ex(jsonObj, "file", &fileObj))
      {
         *res = RESULT_EPKT;
         bbcLog_error("  Missing file of package\n");
         goto EE_LC_EXIT;
      }
      else
         pEE->file =  strdup(json_object_get_string(fileObj));
   }

   if(BEEP_CMD_EEINST== cmd)
   {
      if(!json_object_object_get_ex(jsonObj, "name", &nameObj))
      {
         *res = RESULT_EPKT;
         goto EE_LC_EXIT;
      }
      else
         strncpy(pEE->name, json_object_get_string(nameObj), BUFLEN_32 - 1);
   }
   
   if(json_object_object_get_ex(jsonObj, "user", &userObj))
      strncpy(user, json_object_get_string(userObj), BUFLEN_64 - 1);   

   if(json_object_object_get_ex(jsonObj, "passwd", &pwObj))
      strncpy(pw, json_object_get_string(pwObj), BUFLEN_64 - 1);

   if(BEEP_CMD_EEUPG == cmd)
      action = UPDATE;
   else if(BEEP_CMD_EERMV == cmd)
      action = UNINSTALL;
      
   bbcLog_verbose("%s name=%s: \n  version=%s; vendor=%s; path=%s.\n   file=%s; user=%s; password=%s.\n", 
         beep_lifeCycle[action], pEE->name, pEE->version, pEE->vendor, pEE->path, pEE->file, user, pw);

   *res = operate_ee(pEE, user, pw, action);

EE_LC_EXIT:
   json_object_put(jsonObj);
   if(pEE->path)
      free(pEE->path);
   if(pEE->file)
      free(pEE->file);

#endif   // NO NEED
   return NULL;
}


static char * handle_beep_init(int cmd __attribute__((unused)), const char *payload __attribute__((unused)), int *res)
{
   bbcLog_verbose("BEEP Init\n");
   if(0 != notify_valid_check(beep_NotifyHandle, reqCxt))
   {
      beep_NotifyHandle = notify_register(reqCxt);
      if(ID_INVALID == beep_NotifyHandle)
      {
         *res = RESULT_EINTERNAL;
         return strdup("Failed to register notifier");
      }
   }
   else
      bbcLog_verbose("Notifier: no action. It has been registered already\n");
      
   return NULL;
}

static char * handle_beep_uninit(int cmd __attribute__((unused)), const char *payload __attribute__((unused)), int *res __attribute__((unused)))
{
   bbcLog_verbose("BEEP Uninit\n");
   if(ID_INVALID != beep_NotifyHandle)
   {
      notify_unregister(beep_NotifyHandle);
      beep_NotifyHandle =  ID_INVALID;
   }
   return NULL;
}


/*
* Handle beep command: COMMAND_BEEP_EU_LIST 
*  - COMMAND_BEEP_EU_LIST: list installed EU
*/
static int beep_request_handler(int command, unsigned char *payload, void *request)
{
   int res = RESULT_OK;
   char *euBuf = NULL;
   BeepHandler handler;

   reqCxt = request;
   if((handler = beepHandler[command]) != NULL)
      euBuf = handler(command, (char *)payload, &res);

   if((BEEP_CMD_INIT != command) && (BEEP_CMD_UNINIT != command))
      protocol_reply_set(request, res, (unsigned char *)euBuf, euBuf? strlen(euBuf): 0, PAYLOAD_TEXT);

   if(euBuf != NULL)
      free(euBuf);
   
   return 0;
}

static int beep_request_checker(int command,  unsigned char *payload)
{
   if((command < BEEP_CMD_MIN) || (command > BEEP_CMD_MAX))
   {
      bbcLog_error("  BEEP: Not supported command=0x%4x\n", command);
      return RESULT_ECMD;
   }

   if((cmd_prmFlag[command]) && (!payload))
   {
      bbcLog_error("  BEEP: Missing parameter\n");
      return RESULT_EPKT;
   }

   return RESULT_OK;
}

void beep_init(void)
{
   protocol_target_register(PACKET_TARGET_BEEP, "beep", 
         beep_request_handler, 
         beep_request_checker);
}

