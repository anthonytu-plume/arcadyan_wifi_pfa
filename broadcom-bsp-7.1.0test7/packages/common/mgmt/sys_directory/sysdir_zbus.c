/***********************************************************************
 *
 *  Copyright (c) 2016  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2014:proprietary:standard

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

#include <arpa/inet.h>

#include "cms_util.h"
#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "cms_msg_pubsub.h"
#include "sys_directory.h"
#include "bcm_zbus_intf.h"
#include "sysdir_zbus.h"


/*!\file sysdir_zbus.c
 * \brief sys_directory specific Z-Bus methods.  These are implemented inside
 *        sys_directory because only sys_directory needs them. 
 *
 */

// in sys_directory.c
extern void *msgHandle;


#define MAX_DEFERRED_MSGS   100
static CmsMsgHeader *deferredSysmgmtMsgs=NULL;
static CmsMsgHeader *deferredTr69Msgs=NULL;
static CmsMsgHeader *deferredUspMsgs=NULL;

static void deferNotifyMsg(CmsMsgHeader **msgQ, const CmsMsgHeader *orig)
{
   UINT32 count=0;
   UINT32 totalLen;
   CmsMsgHeader *msg;

   cmsLog_notice("deferring msg 0x%x dataLength=%d",
                 orig->type, orig->dataLength);

   // Make a copy of the caller's msg
   totalLen = sizeof(CmsMsgHeader) + orig->dataLength;
   msg = (CmsMsgHeader *) cmsMem_alloc(totalLen, ALLOC_ZEROIZE);
   if (msg == NULL)
   {
      cmsLog_error("failed to allocate %d bytes", totalLen);
      return;
   }
   memcpy(msg, orig, totalLen);
   msg->next = 0L;  // make sure this is marked as end of list.

   // Link the msg onto our list
   if ((*msgQ) == NULL)
   {
      (*msgQ) = msg;
   }
   else
   {
      // Append new message at the end of the singly linked list.
      CmsMsgHeader *tmp = *msgQ;
      while (tmp->next)
      {
         tmp = (CmsMsgHeader *)(unsigned long) tmp->next;
         if (count++ > MAX_DEFERRED_MSGS)
         {
            // If we store over MAX_DEFERRED_MSGS, something is probably wrong.
            cmsLog_error("deferred msg list is over %d, do not add any more!",
                         MAX_DEFERRED_MSGS);
            CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
            return;
         }
      }
      // tmp->next is NULL, so now add msg to the end.
      tmp->next = (uint64_t)msg;
   }

   return;
}

static void sendDeferredNotifyMsgs(CmsMsgHeader **msgQ)
{
   CmsMsgHeader *msg = *msgQ;
   CmsMsgHeader *tmp;
   CmsRet ret;
   int count=0;

   while (msg)
   {
      count++;
      cmsLog_debug("sending deferred msg 0x%x (wordData=%d) to 0x%" PRIx64 " dataLength=%d count=%d",
                   msg->type, msg->wordData, msg->dst, msg->dataLength, count);
      ret = cmsMsg_send(msgHandle, msg);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("failed to send msg 0x%x, ret=%d", msg->type, ret);
      }

      // Save the next pointer, free the current buffer, and restore to next.
      tmp = (CmsMsgHeader *) msg->next;
      cmsMem_free(msg);
      msg = tmp;
   }

   *msgQ = NULL;
   cmsLog_notice("Sent all deferred msgs (count=%d)", count);
   return;
}

void notifyAllSubscribers(const DlistNode *head, UINT32 eventType,
                          const char *strDataOut)
{
   const DlistNode *curr=NULL;
   CmsMsgHeader *msg=NULL;
   SysDirSubscriber *sub=NULL;
   UINT32 dataLen=0;
   UINT32 totalLen=0;

   if (head == NULL)
   {
      bcmuLog_error("NULL DlistHead!  Should not happen.  Ignored.");
      return;
   }
   if (strDataOut == NULL)
   {
      bcmuLog_error("NULL strDataOut!  ignored.");
      return;
   }

   bcmuLog_notice("Entered: eventType=%d strDataOut=%s", eventType, strDataOut);

   curr = head->next;
   if (curr == head)
   {
      bcmuLog_notice("No subscribers for %s", strDataOut);
      return;
   }

   // Allocate and fill in the common parts of the msg, it can be used for all
   // subscribers.
   dataLen = sizeof(SysDirSubscriber) + strlen(strDataOut)+1;
   totalLen = sizeof(CmsMsgHeader) + dataLen;
   msg = (CmsMsgHeader *) cmsMem_alloc(totalLen, ALLOC_ZEROIZE);
   if (msg == NULL)
   {
      bcmuLog_error("Alloc of %d failed", totalLen);
      return;
   }
   msg->src = EID_SYS_DIRECTORY;
   msg->dst = EID_SYSDIR_NOTIFIER;
   msg->type = CMS_MSG_NOTIFY_EVENT;
   msg->wordData = eventType;
   msg->flags_event = 1;
   msg->dataLength = dataLen;
   sub = (SysDirSubscriber *) (msg+1);  // this part is unique to each msg
   strcpy((char *)(sub+1), strDataOut); // data is the same for all msgs

   while (curr != head)
   {
      UBOOL8 doSend=FALSE;
      BcmRet ret=BCMRET_SUCCESS;
      SysDirSubscriber *currSub = (SysDirSubscriber *) curr;
      snprintf(sub->compName, sizeof(sub->compName), "%s", currSub->compName);
      sub->eid = currSub->eid;

      // sys_directory might have auto-subscribed sysmgmt to an event before
      // sysmgmt is up.  So verify that it is up before sending a notification
      // to it.  Similar idea applies to tr69 and USP, but for USP, it may
      // not be present at all.
      if (!cmsUtl_strcmp(currSub->compName, BDK_COMP_SYSMGMT))
      {
         if (sysdir_doesMdmOwnerExist(currSub->compName))
         {
            doSend = TRUE;
         }
         else
         {
            // Save the message and send it out after sysmgmt is up.
            deferNotifyMsg(&deferredSysmgmtMsgs, msg);
            doSend = FALSE;
         }
      }
      else if (!cmsUtl_strcmp(currSub->compName, BDK_COMP_TR69))
      {
         if (sysdir_doesMdmOwnerExist(currSub->compName))
         {
            doSend = TRUE;
         }
         else
         {
            // Save the message and send it out after tr69 is up.
            deferNotifyMsg(&deferredTr69Msgs, msg);
            doSend = FALSE;
         }
      }
      else if (!cmsUtl_strcmp(currSub->compName, BDK_COMP_USP))
      {
         if (sysdir_doesMdmOwnerExist(currSub->compName))
         {
            doSend = TRUE;
         }
         else
         {
            // Save the message and send it out after usp is up.
            deferNotifyMsg(&deferredUspMsgs, msg);
            doSend = FALSE;
         }
      }
      else
      {
         // For all other components and apps, just send the notification.
         doSend = TRUE;
      }

      if (doSend)
      {
         bcmuLog_notice("sending msg to notifier %s/%d %s",
                        sub->compName, sub->eid, strDataOut);
         ret = (BcmRet) cmsMsg_send(msgHandle, msg);
         if (ret != BCMRET_SUCCESS)
         {
            bcmuLog_error("Send to notifier %s/%d failed, ret=%d",
                          sub->compName, sub->eid, ret);
         }
      }

      curr = curr->next;
   }

   cmsMem_free(msg);

   bcmuLog_notice("Exit");
   return;
}


BcmRet zbus_in_publishEvent(UINT32 eventType,
                            const char *compName, CmsEntityId eid, UINT32 flags,
                            const char *strDataIn)
{
   DlistNode *subDlist=NULL;
   char keyBuf[PUBSUB_KEY_MAX_LEN+1]={0};
   char namespaceBuf[PUBSUB_NAMESPACE_MAX_LEN+1]={0};
   char *strDataNotify=NULL;
   BcmRet ret=BCMRET_INVALID_ARGUMENTS;

   bcmuLog_notice("[%s:%d] eventType=%d flags=0x%x strDataIn=%s",
                 compName, (unsigned long long)eid, eventType, flags, strDataIn);

   if (eventType == PUBSUB_EVENT_KEY_VALUE)
   {
      char *valuePtr=NULL;

      ret = zbusUtil_parseKeyValueString(strDataIn,
                                         keyBuf, sizeof(keyBuf), &valuePtr);
      if (ret == BCMRET_SUCCESS)
      {
         if ((flags & ZBUS_FLAG_UNPUBLISH) == 0)
         {
            // push key value into the sys_directory lib.
            ret = sysdir_publishKeyValue(compName, eid, keyBuf, valuePtr,
                                         &subDlist);
            strDataNotify = cmsMem_strdup((char *) strDataIn);
         }
         else
         {
            ret = sysdir_unpublishKeyValue(compName, keyBuf, &subDlist);
            // when key is unpublished, just send out key with no value.
            strDataNotify = cmsMem_strdup(keyBuf);
         }
      }
   }
   else if (eventType == PUBSUB_EVENT_NAMESPACE)
   {
      ret = zbusUtil_parseKeyValueString(strDataIn,
                                   namespaceBuf, sizeof(namespaceBuf), NULL);
      if (ret == BCMRET_SUCCESS)
      {
         if ((flags & ZBUS_FLAG_UNPUBLISH) == 0)
         {
            // push namespace into the sys_directory lib.
            ret = sysdir_publishNamespace(compName, eid, namespaceBuf,
                                          &subDlist);
            strDataNotify = cmsMem_strdup((char *) strDataIn);
         }
         else
         {
            ret = sysdir_unpublishNamespace(compName, eid, namespaceBuf,
                                            &subDlist);
            // when namespace is unpublished, just send out namespace without
            // component owner.
            strDataNotify = cmsMem_strdup(namespaceBuf);
         }
      }
   }
   else if (eventType == PUBSUB_EVENT_INTERFACE)
   {
      PubSubInterfaceMsgBody *msgBodyReq=NULL;

      // Convert strDataIn to PubSubInterfaceMsgBody struct.
      msgBodyReq = zbusUtil_decodeJsonToPubSubInterfaceMsgBody(strDataIn);
      if (msgBodyReq == NULL)
      {
         bcmuLog_error("JSON decode of %s", strDataIn);
         return BCMRET_INVALID_ARGUMENTS;
      }
      bcmuLog_debug("intfName=%s", msgBodyReq->intfName);

      snprintf(msgBodyReq->pubCompName, sizeof(msgBodyReq->pubCompName), "%s", compName);

      if ((flags & ZBUS_FLAG_UNPUBLISH) == 0)
      {
         // Push the interface data into the sys_directory lib.
         ret = sysdir_publishInterface(compName, eid, msgBodyReq, &subDlist);
         if (ret == BCMRET_SUCCESS)
         {
             const PubSubInterfaceMsgBody *updatedMsgBody;
             updatedMsgBody = sysdir_getInterface(msgBodyReq->intfName);
             if (updatedMsgBody != NULL)
             {
                 strDataNotify = zbusUtil_encodePubSubInterfaceMsgBodyToJson(updatedMsgBody);
             }
             else
             {
                 bcmuLog_error("Unexpected error! Couldn't find interface info for %s", msgBodyReq->intfName);
                 ret = BCMRET_INTERNAL_ERROR;
             }
         }
      }
      else
      {
         ret = sysdir_unpublishInterface(compName, eid, msgBodyReq, &subDlist);
         // Ideally, we should create our own PubSubInterfaceMsgBody with just
         // the intfName filled in, and then JSON encode it.  But too much work.
         // Just rely on the caller doing this correctly and send the 
         // original out.
         strDataNotify = cmsMem_strdup((char *) strDataIn);
      }
      CMSMEM_FREE_BUF_AND_NULL_PTR(msgBodyReq);
   }
   else
   {
      bcmuLog_error("Unsupported eventType %d", eventType);
      ret = BCMRET_INVALID_ARGUMENTS;
   }

   if ((ret == BCMRET_SUCCESS) && (subDlist != NULL))
   {
       notifyAllSubscribers(subDlist, eventType, strDataNotify);
   }
   CMSMEM_FREE_BUF_AND_NULL_PTR(strDataNotify);

   // If this is sysmgmt registering its "Device." namespace, send it 
   // any auto-subscribed notifications that was deferred due to startup order.
   // sysmgmt starts last, so it will miss any interfaces and key-values
   // published by other components during startup.
   // Apply same (hack) for tr69 and USP.
   if (((flags & ZBUS_FLAG_UNPUBLISH) == 0) &&
       (eventType == PUBSUB_EVENT_NAMESPACE))
   {
      if (!cmsUtl_strcmp(compName, BDK_COMP_SYSMGMT) &&
          !cmsUtl_strcmp(namespaceBuf, "Device."))
      {
         bcmuLog_notice("Send deferred msg to sysmgmt");
         sendDeferredNotifyMsgs(&deferredSysmgmtMsgs);
      }
      if (!cmsUtl_strcmp(compName, BDK_COMP_TR69) &&
          !cmsUtl_strcmp(namespaceBuf, "Device.ManagementServer."))
      {
         bcmuLog_notice("Send deferred msg to tr69");
         sendDeferredNotifyMsgs(&deferredTr69Msgs);
      }
      if (!cmsUtl_strcmp(compName, BDK_COMP_USP) &&
          !cmsUtl_strcmp(namespaceBuf, "Device.LocalAgent."))
      {
         bcmuLog_notice("Send deferred msg to usp");
         sendDeferredNotifyMsgs(&deferredUspMsgs);
      }
   }

   bcmuLog_notice("Exit");
   return ret;
}


BcmRet zbus_in_subscribeEvent(UINT32 eventType,
                              const char *compName,
                              CmsEntityId eid,
                              UINT32 flags,
                              const char *strDataIn,
                              char **strDataOut)
{
   BcmRet ret=BCMRET_INVALID_ARGUMENTS;

   if (compName == NULL || strDataIn == NULL || strDataOut == NULL)
   {
      bcmuLog_error("Null input args!");
      return BCMRET_INVALID_ARGUMENTS;
   }

   bcmuLog_notice("Entered: eventType=%d compName=%s eid=0x%" PRIx64 " flags=0x%x",
                  eventType, compName, eid, flags);

   if (eventType == PUBSUB_EVENT_KEY_VALUE)
   {
      char keyBuf[PUBSUB_KEY_MAX_LEN+1]={0};

      ret = zbusUtil_parseKeyValueString(strDataIn,
                                         keyBuf, sizeof(keyBuf), NULL);
      if (ret == BCMRET_SUCCESS)
      {
         if ((flags & ZBUS_FLAG_UNSUBSCRIBE) == 0)
         {
            UINT32 len=0;
            const char *v=NULL;
            v = sysdir_subscribeKeyValue(compName, eid, keyBuf);
            // When we subscribe to a key, we get the current value, which
            // could be an empty string if no value.
            len = strlen(keyBuf) + strlen(v) + 2; // for = and null term char
            *strDataOut = cmsMem_alloc(len, ALLOC_ZEROIZE);
            if (*strDataOut == NULL)
            {
               bcmuLog_error("Failed to allocate %d bytes", len);
               return BCMRET_RESOURCE_EXCEEDED;
            }
            sprintf(*strDataOut, "%s=%s", keyBuf, v);
         }
         else
         {
            sysdir_unsubscribeKeyValue(compName, eid, keyBuf);
            *strDataOut = NULL;  // no data returned for unsubscribe
         }
      }
   }
   else if (eventType == PUBSUB_EVENT_NAMESPACE)
   {
      if ((flags & ZBUS_FLAG_UNSUBSCRIBE) == 0)
      {
         // Cannot subscribe to individual namespace, but rather subscribe to
         // any and all changes to the Namespace RBTree.
         // caller will free strDataOut.
         *strDataOut = sysdir_subscribeNamespace(compName, eid);
         ret = (*strDataOut == NULL) ? BCMRET_INTERNAL_ERROR : BCMRET_SUCCESS;
      }
      else
      {
         sysdir_unsubscribeNamespace(compName, eid);
         *strDataOut = NULL;
         ret = BCMRET_SUCCESS;
      }
   }
   else if (eventType == PUBSUB_EVENT_INTERFACE)
   {
      PubSubInterfaceMsgBody *msgBodyReq=NULL;

      // Convert strDataIn to PubSubInterfaceMsgBody struct.
      msgBodyReq = zbusUtil_decodeJsonToPubSubInterfaceMsgBody(strDataIn);
      if (msgBodyReq == NULL)
      {
         bcmuLog_error("JSON decode of %s", strDataIn);
         return BCMRET_INVALID_ARGUMENTS;
      }
      bcmuLog_debug("intfName=%s", msgBodyReq->intfName);

      if ((flags & ZBUS_FLAG_UNSUBSCRIBE) == 0)
      {
         const PubSubInterfaceMsgBody *msgBodyResp=NULL;
         // Push the subscription into the sys_directory lib.
         // The returned msgBodyResp is a pointer to internal data structure,
         // do not free!
         msgBodyResp = sysdir_subscribeInterface(compName, eid, msgBodyReq->intfName);
         CMSMEM_FREE_BUF_AND_NULL_PTR(msgBodyReq);
         if (msgBodyResp == NULL)
            return BCMRET_INVALID_ARGUMENTS;

         // Encode the current IntfMsgBody to JSON.
         *strDataOut = zbusUtil_encodePubSubInterfaceMsgBodyToJson(msgBodyResp);
         if (*strDataOut == NULL)
         {
            bcmuLog_error("JSON encode failed");
            return BCMRET_INTERNAL_ERROR;
         }
      }
      else
      {
         sysdir_unsubscribeInterface(compName, eid, msgBodyReq->intfName);
         CMSMEM_FREE_BUF_AND_NULL_PTR(msgBodyReq);
         *strDataOut = NULL;
      }
      ret = BCMRET_SUCCESS;
   }
   else
   {
      bcmuLog_error("Unsupported eventType %d", eventType);
      ret = BCMRET_INVALID_ARGUMENTS;
   }

   bcmuLog_notice("Exit: ret=%d strDataOut=%p", ret, *strDataOut);
   return ret;
}


BcmRet zbus_in_getEventStatus(UINT32 eventType,
                              UINT32 flags,
                              const char *strDataIn,
                              char **strDataOut)
{
   BcmRet ret=BCMRET_INVALID_ARGUMENTS;

   if (strDataIn == NULL || strDataOut == NULL)
   {
      bcmuLog_error("Null input args!");
      return BCMRET_INVALID_ARGUMENTS;
   }

   bcmuLog_notice("Entered: eventType=%d flags=0x%x", eventType, flags);

   if (eventType == PUBSUB_EVENT_KEY_VALUE)
   {
      char keyBuf[PUBSUB_KEY_MAX_LEN+1]={0};

      ret = zbusUtil_parseKeyValueString(strDataIn,
                                         keyBuf, sizeof(keyBuf), NULL);
      if (ret == BCMRET_SUCCESS)
      {
         UINT32 len=0;
         const char *v=NULL;

         v = sysdir_getKeyValue(keyBuf);
         len = strlen(keyBuf) + strlen(v) + 2; // for = and null term char
         *strDataOut = cmsMem_alloc(len, ALLOC_ZEROIZE);
         if (*strDataOut == NULL)
            return BCMRET_RESOURCE_EXCEEDED;

         sprintf(*strDataOut, "%s=%s", keyBuf, v);
      }
   }
   else if (eventType == PUBSUB_EVENT_NAMESPACE)
   {
      // A "get" will get the entire namespace list.
      // Maybe in future we will support passing in a fullpath and returning
      // the owner.
      *strDataOut = sysdir_getNamespace("");
      ret = (*strDataOut == NULL) ? BCMRET_INTERNAL_ERROR : BCMRET_SUCCESS;
   }
   else if (eventType == PUBSUB_EVENT_INTERFACE)
   {
      PubSubInterfaceMsgBody *msgBodyReq=NULL;
      const PubSubInterfaceMsgBody *msgBodyResp=NULL;

      // Convert strDataIn to PubSubInterfaceMsgBody struct.
      msgBodyReq = zbusUtil_decodeJsonToPubSubInterfaceMsgBody(strDataIn);
      if (msgBodyReq == NULL)
      {
         bcmuLog_error("ERROR: JSON code of %s", strDataIn);
         return BCMRET_INVALID_ARGUMENTS;
      }
      bcmuLog_debug("intfName=%s", msgBodyReq->intfName);

      // Get data for the interface from the sys_directory lib.
      msgBodyResp = sysdir_getInterface(msgBodyReq->intfName);
      CMSMEM_FREE_BUF_AND_NULL_PTR(msgBodyReq);
      if (msgBodyResp == NULL)
         return BCMRET_INVALID_ARGUMENTS;

      // Encode the PubSubInterfaceMsgBody to JSON.
      *strDataOut = zbusUtil_encodePubSubInterfaceMsgBodyToJson(msgBodyResp);
      if (*strDataOut == NULL)
      {
         bcmuLog_error("JSON encode failed");
         return BCMRET_INTERNAL_ERROR;
      }
      ret = BCMRET_SUCCESS;
   }
   else
   {
      bcmuLog_error("Unsupported eventType %d", eventType);
      ret = BCMRET_INVALID_ARGUMENTS;
   }

   bcmuLog_notice("Exit: ret=%d", ret);

   return ret;
}


BcmRet zbus_in_queryEventStatus(UINT32 eventType,
                                UINT32 flags,
                                const char *strDataIn,
                                char **strDataOut)
{
   BcmRet ret=BCMRET_INVALID_ARGUMENTS;

   if (strDataIn == NULL || strDataOut == NULL)
   {
      bcmuLog_error("Null input args!");
      return BCMRET_INVALID_ARGUMENTS;
   }

   bcmuLog_notice("Entered: eventType=%d flags=0x%x", eventType, flags);

   if (eventType == PUBSUB_EVENT_KEY_VALUE)
   {
      bcmuLog_error("Query key values not supported yet");
      // TODO: support query of keys using regex
      return BCMRET_INVALID_ARGUMENTS;
   }
   else if (eventType == PUBSUB_EVENT_NAMESPACE)
   {
      bcmuLog_error("Query namespace not supported yet");
      // TODO: for namespaces, a query and get means about the same thing.
      // implement in both places?
      return BCMRET_INVALID_ARGUMENTS;
   }
   else if (eventType == PUBSUB_EVENT_INTERFACE)
   {
      // Send the entire query string down to queryInterface.  Let it do 
      // parsing and validation.
      *strDataOut = sysdir_queryInterface(strDataIn);
      if (*strDataOut == NULL)
      {
         bcmuLog_error("query failed");
         return BCMRET_INTERNAL_ERROR;
      }
      ret = BCMRET_SUCCESS;
   }
   else
   {
      bcmuLog_error("Unsupported eventType %d", eventType);
      ret = BCMRET_INVALID_ARGUMENTS;
   }

   bcmuLog_notice("Exit, ret=%d", ret);
   return ret;
}


