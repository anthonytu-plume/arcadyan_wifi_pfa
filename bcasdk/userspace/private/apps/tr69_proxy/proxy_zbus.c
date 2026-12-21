/***********************************************************************
 *
 *
<:copyright-BRCM:2020:proprietary:standard

   Copyright (c) 2020 Broadcom
   All Rights Reserved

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

#include <stdio.h>
#include <unistd.h>
#include <errno.h>

#include "bcm_retcodes.h"
#include "bcm_comp_md.h"
#include "bcm_zbus_intf.h"
#include "bcm_ulog.h"
#include "cms_mem.h"
#include "cms_msg_modsw.h"
#include "cms_linklist.h"
#include "openplat.h"
#include "cms_util.h"

#include "proxy_zbus.h"

typedef struct
{
   UINT16 reqId;               /**< track req number */
   CmsEntityId source_eid;     /**< DU request is sent from this EID  */
} ModswdDuReqInfo_t;

static LIST_TYPE du_req_list = {NULL, NULL};

extern void *msgHandle;


static void print_du_req_list(const char *title)
{
   pENTRY_TYPE ptr = du_req_list.head;

   bcmuLog_debug("\n%s\nThe List: du_req_list.head %p, du_req_list.tail %p\n",
                title, du_req_list.head, du_req_list.tail);

   while (ptr != NULL)
   {
      if (ptr->key != NULL) 
      {
         bcmuLog_debug("%s\n",(char*)ptr->key);
      }
      else
      {
         /* key is NULL, there is nothing to display, just exit */
         break;
      }
      ptr = ptr->next;
   } /* while */
}

static BcmRet add_du_request_info
   (const UINT16 reqId, const CmsEntityId eid)
{
   int size = sizeof(ModswdDuReqInfo_t);
   char logLine[BUFLEN_1024 + BUFLEN_264]={0};
   ENTRY_TYPE *list_entry = NULL;
   ModswdDuReqInfo_t *data = NULL;
   BcmRet ret = BCMRET_SUCCESS;

   /* add req to g_req_list for using later in send_change_du_state_resp() */

   list_entry = cmsMem_alloc(sizeof(ENTRY_TYPE), ALLOC_ZEROIZE);

   if (list_entry == NULL)
   {
      snprintf(logLine, sizeof(logLine),
               "Could not allocate ENTRY_TYPE!");
      bcmuLog_error(logLine);
      return BCMRET_RESOURCE_EXCEEDED;
   }

   data = cmsMem_alloc(size, ALLOC_ZEROIZE);

   if (data == NULL)
   {
      snprintf(logLine, sizeof(logLine),
               "Could not allocate CMS message!");
      bcmuLog_error(logLine);
      CMSMEM_FREE_BUF_AND_NULL_PTR(list_entry);
      return BCMRET_RESOURCE_EXCEEDED;
   }

   data->reqId = reqId;
   data->source_eid = eid;

   list_entry->keyType = KEY_STRING;

   list_entry->key = cmsMem_alloc(8, ALLOC_ZEROIZE);

   if (list_entry->key == NULL)
   {
      snprintf(logLine, sizeof(logLine),
               "Could not allocate ENTRY_TYPE KEY!");
      bcmuLog_error(logLine);
      CMSMEM_FREE_BUF_AND_NULL_PTR(list_entry->data);
      CMSMEM_FREE_BUF_AND_NULL_PTR(list_entry);
      return BCMRET_RESOURCE_EXCEEDED;
   }

   sprintf((char *)list_entry->key, "%d", reqId);

   list_entry->data = data;

   addEnd(list_entry, &du_req_list);

   print_du_req_list("add_du_request_info");

   return ret;
}

BcmRet get_du_request_source_eid
   (UINT16 req_id, CmsEntityId *eid)
{
   BcmRet ret = BCMRET_OBJECT_NOT_FOUND;
   char key[8];
   char logLine[BUFLEN_1024]={0};
   ENTRY_TYPE *list_entry = NULL;
   ENTRY_TYPE *prev_entry = NULL;
   ModswdDuReqInfo_t *info = NULL;

   print_du_req_list("get_du_request_info");

   *eid = EID_INVALID;

   sprintf(key, "%d", req_id);

   if (findEntry(&du_req_list,
                 (void *)key,
                 KEY_STRING,
                 &prev_entry,
                 &list_entry))
   {
      if (list_entry->data != NULL)
      {
         info = (ModswdDuReqInfo_t *)list_entry->data;
         *eid = info->source_eid;
         ret = BCMRET_SUCCESS;
      }
   }
   else
   {
      snprintf(logLine, sizeof(logLine),
               "Could not find DU request info: req_id=%d", req_id);
      bcmuLog_notice(logLine);
   }

   print_du_req_list("get_du_request_source_eid");

   return ret;
}

BcmRet remove_du_request_info(UINT16 req_id)
{
   char key[8];
   char logLine[BUFLEN_1024 + BUFLEN_264]={0};
   ENTRY_TYPE *list_entry = NULL;
   ENTRY_TYPE *prev_entry = NULL;
   BcmRet ret = BCMRET_OBJECT_NOT_FOUND;

   sprintf(key, "%d", req_id);

   if (findEntry(&du_req_list,
                 (void *)key,
                 KEY_STRING,
                 &prev_entry,
                 &list_entry))
   {
      if (prev_entry == list_entry)
      {
         /* entry is the first one in the list */
         du_req_list.head = list_entry->next;
      }
      else
      {
         /* entry is in the middle */
         prev_entry->next = list_entry->next;
      }

      if (du_req_list.tail == list_entry)
      {
         /* entry is the last one in the list */
         du_req_list.tail = prev_entry;
      }

      list_entry->next = NULL;
      CMSMEM_FREE_BUF_AND_NULL_PTR(list_entry->key);
      CMSMEM_FREE_BUF_AND_NULL_PTR(list_entry->data);
      CMSMEM_FREE_BUF_AND_NULL_PTR(list_entry);
      ret = BCMRET_SUCCESS;
   }
   else
   {
      snprintf(logLine, sizeof(logLine),
               "Could not find DU request info: req_id=%d", req_id);
      bcmuLog_error(logLine);
   }

   print_du_req_list("remove_du_request_info");

   return ret;
}

static BcmRet process_du_state_change(const CmsMsgHeader *msg)
{
   DUrequestStateChangedMsgBody *duChangeMsg = (DUrequestStateChangedMsgBody *) (msg+1);
   BcmRet ret = BCMRET_SUCCESS;

   bcmuLog_debug("operation<%s> UUID<%s> URL<%s>", duChangeMsg->operation,
                 duChangeMsg->UUID, duChangeMsg->URL);
   bcmuLog_debug("version<%s> username<%s> passwd<%s> eePath<%s>",
                 duChangeMsg->version, duChangeMsg->username,
                 duChangeMsg->password, duChangeMsg->execEnvFullPath);

   if (!cmsUtl_strcmp(duChangeMsg->operation, SW_MODULES_OPERATION_INSTALL) ||
       !cmsUtl_strcmp(duChangeMsg->operation, SW_MODULES_OPERATION_UNINSTALL) ||
       !cmsUtl_strcmp(duChangeMsg->operation, SW_MODULES_OPERATION_UPDATE))
   {
      ret = invoke_change_du_state(msg->src, duChangeMsg);
   }
   else
   {
      bcmuLog_error("operation<%s> not supported", duChangeMsg->operation);
      ret = BCMRET_METHOD_NOT_SUPPORTED;
   }

   return ret;
}

static int exit_handler(void)
{
   int ret=0;

   cmsMsg_cleanup(&msgHandle);
   cmsLog_cleanup();

   return ret;
}

int processCmsMsg(void *arg)
{
   CompMdProcessMsgConfig *config = (CompMdProcessMsgConfig *) arg;
   CmsEntityId myEid;
   CmsMsgHeader *msg=NULL;
   BcmRet ret = BCMRET_INTERNAL_ERROR;

   if (config == NULL)
   {
      bcmuLog_error("Cannot handle msg: no CompMdProcessMsgConfig set yet");
      return BCMRET_INVALID_ARGUMENTS;
   }
   else if (config->msgHandle == NULL)
   {
      bcmuLog_error("Cannot handle msg: no msgHandle");
      return BCMRET_INVALID_ARGUMENTS;
   }
   myEid = cmsMsg_getHandleEid(config->msgHandle);

   ret = (BcmRet) cmsMsg_receive(config->msgHandle, &msg);

   if (ret == BCMRET_TIMED_OUT)
   {
      bcmuLog_notice("msg receive timeout");
      return ret;
   }
   else if (ret == BCMRET_DISCONNECTED)
   {
      bcmuLog_notice("msgd is down! tr69_proxy is shutting down");
      exit_handler();
      exit(0);
   }
   else if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("msg receive failed, ret=%d", ret);
      return ret;
   }

   bcmuLog_notice("[eid=%d] got type=0x%x src=%d dst=%d wordData=%d",
                  myEid, msg->type, msg->src, msg->dst, msg->wordData);

   if (msg->dst == myEid)
   {
      switch(msg->type)
      {
         case CMS_MSG_SET_LOG_LEVEL:
            bcmuLog_setLevel(msg->wordData);
            compMd_sendReply(config->msgHandle, msg, (CmsRet) BCMRET_SUCCESS);
            break;

         case CMS_MSG_SET_LOG_LEVEL_EX:
         {
            BcmUlogExMsgBody *body = (BcmUlogExMsgBody *) (msg+1);
            bcmuLog_setLevelEx(msg->wordData, body->threadId, body->eid);
            compMd_sendReply(config->msgHandle, msg, (CmsRet) BCMRET_SUCCESS);
            break;
         }

         case CMS_MSG_SET_LOG_DESTINATION:
            bcmuLog_error("SET_LOG_DESTINATION not supported. Use SET_LOG_DESTINATION_MASK instead.");
            compMd_sendReply(config->msgHandle, msg, (CmsRet) BCMRET_INVALID_ARGUMENTS);
            break;

         case CMS_MSG_SET_LOG_DESTINATION_MASK:
            bcmuLog_setDestMask(msg->wordData);
            compMd_sendReply(config->msgHandle, msg, (CmsRet) BCMRET_SUCCESS);
            break;

         case CMS_MSG_SET_LOG_DESTINATION_MASK_EX:
         {
            BcmUlogExMsgBody *body = (BcmUlogExMsgBody *) (msg+1);
            bcmuLog_setDestMaskEx(msg->wordData, body->threadId, body->eid);
            compMd_sendReply(config->msgHandle, msg, (CmsRet) BCMRET_SUCCESS);
            break;
         }

         case CMS_MSG_TERMINATE:
            bcmuLog_notice("got terminate msg!");
            // System does not guarantee this message will be sent on every
            // shutdown, so it is not clear how useful this message is.
            // If an app has code to execute during a graceful shutdown, we
            // will need to add a function pointer here.  For now, must reply
            // to the msg.
            compMd_sendReply(config->msgHandle, msg, (CmsRet) BCMRET_SUCCESS);
            exit_handler();
            CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
            exit(0);
            break;

         case CMS_MSG_REQUEST_DU_STATE_CHANGE:
            bcmuLog_debug("got CMS_MSG_REQUEST_DU_STATE_CHANGE");
            process_du_state_change(msg);
            break;

         default:
            break;
      }
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
   return BCMRET_SUCCESS;
}

static BcmRet init_zbus(int msgFd, void *user_data)
{
   ZbusMethodContext *methodCtx=NULL;
   ZbusConfig busConfig;

   memset(&busConfig, 0, sizeof(busConfig));
   busConfig.msgFd = msgFd;
   busConfig.processBcmMsgFp = processCmsMsg;
   busConfig.msgData = user_data;
   busConfig.processNotifyEventFp = compMd_processNotifyEvent;
   snprintf(busConfig.busName, sizeof(busConfig.busName), "%s",
            TR69_PROXY_BUS_NAME);
   snprintf(busConfig.objPath, sizeof(busConfig.objPath), "%s",
            TR69_PROXY_PROXY_OBJECT_PATH);
   snprintf(busConfig.intfName, sizeof(busConfig.intfName), "%s",
            TR69_PROXY_PROXY_INTERFACE_NAME);
   

   // tr69_proxy does not use the standard set of inbound methods.
   // add custom inbound methods.
   zbusIntf_getMethodBuilder(&methodCtx);

   bus_addIntfMethods(methodCtx);

   zbusIntf_init(&busConfig, methodCtx);

   return BCMRET_SUCCESS;
}

int proxy_mainLoop(int msgFd, void *user_data)
{
   BcmRet ret = BCMRET_SUCCESS;
   int rv = 0;

   ret = init_zbus(msgFd, user_data);

   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("init_zbus failed");
      return BCMRET_INTERNAL_ERROR;
   }

   rv = zbusIntf_mainLoop();

   bus_freeOutboundHandle();

   return rv;
}

BcmRet invoke_change_du_state
       (const CmsEntityId eid, const DUrequestStateChangedMsgBody *body)
{
   BcmRet ret;

   ret = bus_invoke_change_du_state(body);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("failed to invoke ChangeDuState method");
   }

   add_du_request_info(body->reqId, eid);

   bcmuLog_debug("ret<%d>", ret);

   return ret;
}
