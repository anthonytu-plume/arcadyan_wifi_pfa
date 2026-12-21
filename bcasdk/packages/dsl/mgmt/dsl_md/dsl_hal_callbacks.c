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

/*!\file dsl_hal_callbacks.c
 * \brief Callback functions called by the DSL HAL thread.
 *        Note that even though these functions are in the dsl_md (outside of
 *        the HAL) they are called in the process context of the DSL HAL thread.
 *        These functions are customized for the BDK environment.  In other
 *        environments/agents (e.g. RDK json_hal_server_dsl), another set of
 *        callback functions will be used to glue together the needs of the
 *        DSL HAL thread with what the system provides.
 */
 
#include <stdio.h>
#include <stddef.h>
#include <sys/types.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "cms_msg.h"
#include "cms_msg_pubsub.h"
#include "cms_mem.h"
#include "bcm_generic_dsl_hal.h"


// Since we are running in the context of the DSL HAL thread, use the DSL HAL
// thread's msgHandle.
extern void *_dslHalMsgHandle;


int dsl_hal_subscribeKeyCallback(int sub, const char *key,
                                 char *value, int *valueLen)
{
   char msgBuf[sizeof(CmsMsgHeader)+sizeof(PubSubKeyValueMsgBody)]={0};
   CmsMsgHeader *msgHdr = (CmsMsgHeader *) msgBuf;
   PubSubKeyValueMsgBody *msgBody = (PubSubKeyValueMsgBody *) (msgHdr+1);
   BcmRet ret;
   int rc=RETURN_OK;

   if (key == NULL)
   {
      bcmuLog_error("key is NULL!");
      return RETURN_ERR;
   }

   bcmuLog_notice("Entered: sub=%d key=%s", sub, key);

   snprintf(msgBody->key, sizeof(msgBody->key), "%s", key);

   // fill in header info
   msgHdr->src = EID_DSL_HAL_THREAD;
   msgHdr->dst = EID_DSL_MD;
   msgHdr->type = (sub ? CMS_MSG_SUBSCRIBE_EVENT : CMS_MSG_UNSUBSCRIBE_EVENT);
   msgHdr->wordData = PUBSUB_EVENT_KEY_VALUE;
   msgHdr->flags_request = (sub ? 1 : 0); // subscribe is request
   msgHdr->flags_event = (sub ? 0 : 1);   // unsubscribe is an event
   msgHdr->dataLength = sizeof(PubSubKeyValueMsgBody);

   if (sub)
   {
      CmsMsgHeader *msgResp=NULL;
      UINT32 timeoutMs=5000;

      bcmuLog_debug("Sending req to dsl_md (0x%" PRIx64 ") and wait for reply (timeout=%d)",
                    msgHdr->dst, timeoutMs);
      ret = (BcmRet) cmsMsg_sendAndGetReplyBufWithTimeout(_dslHalMsgHandle, msgHdr,
                                                 &msgResp, timeoutMs);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("sendAndGetReplyBuf key=%s failed, ret=%d", key, ret);
         rc = RETURN_ERR;
      }
      else if (msgResp->dataLength < sizeof(PubSubKeyValueMsgBody))
      {
         bcmuLog_error("subscribe reply dataLength=%d too small", msgResp->dataLength);
         CMSMEM_FREE_BUF_AND_NULL_PTR(msgResp);
         rc = RETURN_ERR;
      }
      else
      {
         UINT32 availLen = msgResp->dataLength - sizeof(PubSubKeyValueMsgBody);
         msgBody = (PubSubKeyValueMsgBody *) (msgResp+1);
         bcmuLog_notice("got subscribe response: wordData=%d dataLength=%d valueLen=%d",
                        msgResp->wordData, msgResp->dataLength, msgBody->valueLen);
         if (value != NULL && valueLen != NULL && *valueLen > 0)
         {
            // copy current value to caller
            UINT32 lesserLen = (msgBody->valueLen < (UINT32)*valueLen) ? msgBody->valueLen : (UINT32)*valueLen;
            if (lesserLen > availLen)
               lesserLen = availLen;
            bcmuLog_debug("copying %u bytes to value", lesserLen);
            memcpy(value, (char *)(msgBody+1), lesserLen);
            *valueLen = (int)lesserLen;
         }
         CMSMEM_FREE_BUF_AND_NULL_PTR(msgResp);
      }
   }
   else
   {
      // Unsubscribe: is an event, so just send msg, no response.
      bcmuLog_debug("Sending unsubscribe event to dsl_md (0x%" PRIx64 ")", msgHdr->dst);
      ret = (BcmRet) cmsMsg_send(_dslHalMsgHandle, msgHdr);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("send unsubscribe on key=%s failed, ret=%d", key, ret);
         rc = RETURN_ERR;
      }
   }

   return rc;
}

int dsl_hal_publishKeyValueCallback(int pub, const char *key, const char *value)
{
   CmsMsgHeader *msgHdr=NULL;
   PubSubKeyValueMsgBody *msgBody=NULL;
   const char *safeValue="";  // allows me to use value w/o worrying about null
   UINT32 len;
   BcmRet ret;

   if (key == NULL)
   {
      bcmuLog_error("key is NULL!");
      return RETURN_ERR;
   }

   if (value != NULL)
      safeValue = value;

   len = sizeof(CmsMsgHeader)+sizeof(PubSubKeyValueMsgBody)+strlen(safeValue)+1;
   msgHdr = (CmsMsgHeader *) cmsMem_alloc(len, ALLOC_ZEROIZE);
   if (msgHdr == NULL)
   {
      bcmuLog_error("Alloc of %d bytes failed", len);
      return RETURN_ERR;
   }
   msgBody = (PubSubKeyValueMsgBody *) (msgHdr+1);

   bcmuLog_notice("Entered: pub=%d key=%s value=%s",
                  pub, key, safeValue);
   // Fill in msgBody
   snprintf(msgBody->key, sizeof(msgBody->key), "%s", key);
   msgBody->valueLen = strlen(safeValue)+1;  // length includes null term
   strcpy((char *)(msgBody+1), safeValue);

   // fill in header info
   msgHdr->src = EID_DSL_HAL_THREAD;
   msgHdr->dst = EID_DSL_MD;
   msgHdr->type = (pub ? CMS_MSG_PUBLISH_EVENT : CMS_MSG_UNPUBLISH_EVENT);
   msgHdr->wordData = PUBSUB_EVENT_KEY_VALUE;
   msgHdr->flags_event = 1;  // publish and unpublish are both events
   msgHdr->dataLength = sizeof(PubSubKeyValueMsgBody) + msgBody->valueLen;
   
   // Send to dsl_md (which is the user of the HAL) using the dsl_hal_thread's
   // msgHandle.
   ret = (BcmRet) cmsMsg_send(_dslHalMsgHandle, msgHdr);
   cmsMem_free(msgHdr);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Could not send publish kv %s=%s, ret=%d",
                    key, safeValue, ret);
      return RETURN_ERR;
   }

   bcmuLog_debug("pub=%d kv %s=%s sent!", pub, key, safeValue);
   return RETURN_OK;
}

int dsl_hal_publishInterfaceCallback(int pub, const DslHalInterfaceStatus *status)
{
   char msgBuf[sizeof(CmsMsgHeader)+sizeof(PubSubInterfaceMsgBody)]={0};
   CmsMsgHeader *msgHdr = (CmsMsgHeader *) msgBuf;
   PubSubInterfaceMsgBody *msgBody = (PubSubInterfaceMsgBody *) (msgHdr+1);
   BcmRet ret;

   bcmuLog_notice("Entered: pub=%d intf=%s isUp=%d",
                  pub, status->intfName, status->isLinkUp);
   // Copy contents of the DslHalInterfaceStatus struct into the much larger
   // and more general PubSubInterfaceMsgBody struct.
   // intfName is required for publish and unpublish
   snprintf(msgBody->intfName, sizeof(msgBody->intfName), "%s",
            status->intfName);
   if (pub)
   {
      // This is only needed for publish
      snprintf(msgBody->fullpath, sizeof(msgBody->fullpath), "%s",
               status->fullpath);
      msgBody->isLinkUp = status->isLinkUp;
      msgBody->isLayer2 = 1;
      msgBody->isUpstream = 1;
      snprintf(msgBody->pubCompName, sizeof(msgBody->pubCompName), "%s",
               BDK_COMP_DSL);
      // TODO: does not handle additionalStrData
   }

   // fill in header info
   msgHdr->src = EID_DSL_HAL_THREAD;
   msgHdr->dst = EID_DSL_MD;
   msgHdr->type = (pub) ? CMS_MSG_PUBLISH_EVENT : CMS_MSG_UNPUBLISH_EVENT;
   msgHdr->wordData = PUBSUB_EVENT_INTERFACE;
   msgHdr->flags_event = 1;
   msgHdr->dataLength = sizeof(PubSubInterfaceMsgBody);

   // Send to dsl_md (which is the user of the HAL) using the dsl_hal_thread's
   // msgHandle.
   ret = (BcmRet) cmsMsg_send(_dslHalMsgHandle, msgHdr);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Could not send publish %s msg, ret=%d",
                    status->intfName, ret);
      return RETURN_ERR;
   }

   bcmuLog_notice("Exit: %s %s sent!",
                  ((pub) ? "PUBLISH" : "UNPUBLISH"),
                  status->intfName);
   return RETURN_OK;
}

int dsl_hal_queryInterfaceCallback(const char *queryStr, char *value, int *valueLen)
{
   CmsMsgHeader *msgHdr=NULL;
   CmsMsgHeader *respMsg=NULL;
   UINT32 len;
   UINT32 timeoutMs=5000;
   BcmRet ret;
   int rc = RETURN_ERR;

   if ((queryStr == NULL) || (queryStr[0] == '\0'))
   {
      bcmuLog_error("null or empty queryStr");
      return RETURN_ERR;
   }

   if (value == NULL)
   {
      bcmuLog_error("NULL value string ptr");
      return RETURN_ERR;
   }

   len = sizeof(CmsMsgHeader)+strlen(queryStr)+1;
   msgHdr = (CmsMsgHeader *) cmsMem_alloc(len, ALLOC_ZEROIZE);
   if (msgHdr == NULL)
   {
      bcmuLog_error("Alloc of %d bytes failed", len);
      return RETURN_ERR;
   }

   bcmuLog_notice("Entered: queryStr=%s", queryStr);
   // fill in header info
   msgHdr->src = EID_DSL_HAL_THREAD;
   msgHdr->dst = EID_DSL_MD;
   msgHdr->type = CMS_MSG_QUERY_EVENT_STATUS;
   msgHdr->wordData = PUBSUB_EVENT_INTERFACE;
   msgHdr->flags_request = 1;
   msgHdr->dataLength = len - sizeof(CmsMsgHeader);
   // queryStr follows the header
   strcpy((char *)(msgHdr+1), queryStr);

   // Send to dsl_md (which is the user of the HAL) using the dsl_hal_thread's
   // msgHandle.
   ret = (BcmRet) cmsMsg_sendAndGetReplyBufWithTimeout(_dslHalMsgHandle, msgHdr,
                                              &respMsg, timeoutMs);
   CMSMEM_FREE_BUF_AND_NULL_PTR(msgHdr);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("sendAndGetReplyBuf queryStr=%s failed, ret=%d", queryStr, ret);
      rc = RETURN_ERR;
   }
   else
   {
      if ((respMsg->wordData != PUBSUB_EVENT_INTERFACE) ||
          (respMsg->dataLength <=1))
      {
         // We received a response, but something is wrong.
         bcmuLog_debug("Got bad response: queryStr=%s wordData=%d dataLength=%d",
                      queryStr, respMsg->wordData, respMsg->dataLength);
         rc = RETURN_ERR;
      }
      else
      {
         // Got good response (valid data), copy to caller
         int lesserLen = ((int)respMsg->dataLength < *valueLen) ? (int)respMsg->dataLength : *valueLen;
         memcpy(value, (char *)(respMsg+1), lesserLen);
         *valueLen = lesserLen;
         bcmuLog_debug("queryStr=%s result %s => %s (%d bytes)",
                       queryStr, (char *)(respMsg+1), value, *valueLen);
         rc = RETURN_OK;
      }
      CMSMEM_FREE_BUF_AND_NULL_PTR(respMsg);
   }

   return rc;
}

