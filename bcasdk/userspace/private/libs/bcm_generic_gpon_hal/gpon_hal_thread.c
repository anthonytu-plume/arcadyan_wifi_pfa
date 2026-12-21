/***********************************************************************
 *
 *
<:copyright-BRCM:2020:proprietary:gpon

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

/*!\file gpon_hal_thread.c
 * \brief The GPON HAL thread.
 *        It handles all the messages and events coming from the lower layers
 *        of the GPON stack (including omcisdk and bcm_msgd) and performs
 *        callbacks to the user of the HAL (for example, BDK: gpon_md,
 *        RDK: ccsp_gpon_agent).
 */

#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

#include "bcm_ulog.h"
#include "sysutil.h"
#include "cms_tms.h"
#include "cms_msg.h"
#include "cms_msg_pubsub.h"
#include "bcm_comp_md.h"
#include "bcm_generic_gpon_hal.h"


extern void  *_bcmGponHalMsgHandle;
extern SINT32 _bcmGponHalShmId;
extern SINT32 _bcmGponHalInitialized;
extern BcmGponHalConfig _bcmGponHalConfig;


/* forward declaration */
int gpon_hal_processSpecificMsg(CmsMsgHeader *msg);

/** main function of the GPON HAL thread. */
void *bcm_gpon_hal_thread_main(void *context __attribute__((unused)))
{
   CompMdProcessMsgConfig msgConfig;
   SINT32 threadId = sysUtl_getThreadId();
   CmsEntityId eid = EID_GPON_HAL_THREAD;
   BcmRet ret;

   // Set my thread name and create a EID to threadId mapping.
   bcmuLog_setNameEx("gpon_hal", threadId, (UINT32) eid);

   bcmuLog_notice("Entered: eid=%d threadId=%d", eid, threadId);

   //initGponSouth will basically start the entire GPON stack, including the
   // bcm_msgd and omcid.
   ret = compMd_initGponSouth(&_bcmGponHalMsgHandle, &_bcmGponHalShmId);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("compMd_initGponSouth() failed ret=%d", ret);
      return NULL;
   }

   // Let the main thread know that init is done.
   _bcmGponHalInitialized = 1;

   // Configure the bcm_comp_md message processing loop.
   memset(&msgConfig, 0, sizeof(msgConfig));
   msgConfig.msgHandle = _bcmGponHalMsgHandle;
   msgConfig.shmIdPtr = &_bcmGponHalShmId;
   msgConfig.mdmInitializedPtr = &mdmInitialized;  // mdmInitialized is declared in bcm_comp_md.c
   msgConfig.processSpecificCmsMessageFp = gpon_hal_processSpecificMsg;
   // Do not set the zbusConfig.  GPON HAL thread does not talk to ZBus.

   while (1)
   {
      // GPON HAL thread only interacts with the rest of the GPON stack via
      // CMS msg.  So it can just dive into this and wait forever.  Other
      // HAL threads might have different requirements.
      compMd_processMsg(&msgConfig);
   }

   return NULL;
}

static void mapPubSubMsgToHalStatus(PubSubInterfaceMsgBody *msgP,
  BcmGponHalInterfaceStatus *statusP)
{
    memset(statusP, 0, sizeof(BcmGponHalInterfaceStatus));
    statusP->isLayer3 = msgP->isLayer3;
    statusP->isLayer2 = msgP->isLayer2;
    statusP->isIpv4Up = msgP->isIpv4Up;
    statusP->isIpv6Up = msgP->isIpv6Up;
    statusP->isLinkUp = msgP->isLinkUp;
    snprintf(statusP->intfName, sizeof(statusP->intfName), "%s", msgP->intfName);
    snprintf(statusP->ipv4Addr, sizeof(statusP->ipv4Addr), "%s", msgP->ipv4Addr);
    snprintf(statusP->ipv4Netmask, sizeof(statusP->ipv4Netmask), "%s", msgP->ipv4Netmask);
    snprintf(statusP->ipv4Gateway, sizeof(statusP->ipv4Gateway), "%s", msgP->ipv4Gateway);
    snprintf(statusP->ipv6GlobalAddr, sizeof(statusP->ipv6GlobalAddr), "%s", msgP->ipv6GlobalAddr);
    snprintf(statusP->ipv6NextHop, sizeof(statusP->ipv6NextHop), "%s", msgP->ipv6NextHop);
    snprintf(statusP->dnsServers, sizeof(statusP->dnsServers), "%s", msgP->dnsServers);
    snprintf(statusP->fullpath, sizeof(statusP->fullpath), "%s", msgP->fullpath);
}

/** message proccessing for the GPON HAL thread. Calls the callbacks.  */
int gpon_hal_processSpecificMsg(CmsMsgHeader *msg)
{
   int msgProcessed = 0;

   bcmuLog_notice("got msg type=0x%x src=%d (0x%x) dst=%d (0x%x) wordData=%d dataLength=%d",
                  msg->type, msg->src, msg->src, msg->dst, msg->dst,
                  msg->wordData, msg->dataLength);

   switch(msg->type)
   {
      case CMS_MSG_PUBLISH_EVENT:
         if (msg->wordData == PUBSUB_EVENT_INTERFACE)
         {
            if (msg->dataLength < sizeof(PubSubInterfaceMsgBody))
            {
               bcmuLog_error("PUBLISH_EVENT interface dataLength %u too small (expected %zu)",
                             msg->dataLength, sizeof(PubSubInterfaceMsgBody));
               msgProcessed = 1;
               break;
            }
            PubSubInterfaceMsgBody *body = (PubSubInterfaceMsgBody *)(msg+1);
            bcmuLog_notice("got PUBLISH_EVENT on %s (isLinkUp=%d fullpath=%s)",
                           body->intfName, body->isLinkUp, body->fullpath);
            // Fill in GPON HAL callback struct and do callback.
            if (_bcmGponHalConfig.publishInterfaceStatusFp)
            {
               BcmGponHalInterfaceStatus status;
               int pub=1;  // publish this interface
               mapPubSubMsgToHalStatus(body, &status);
               (*_bcmGponHalConfig.publishInterfaceStatusFp)(pub, &status);
            }
            else
            {
               // This callback is optional, so don't complain loudly
               bcmuLog_notice("publishInterfaceStatusFp callback is NULL");
            }
         }
         else if (msg->wordData == PUBSUB_EVENT_KEY_VALUE)
         {
            if (msg->dataLength <= sizeof(PubSubKeyValueMsgBody))
            {
               bcmuLog_error("PUBLISH_EVENT kv dataLength %u too small (expected > %zu)",
                             msg->dataLength, sizeof(PubSubKeyValueMsgBody));
               msgProcessed = 1;
               break;
            }
            PubSubKeyValueMsgBody *body = (PubSubKeyValueMsgBody *)(msg+1);
            char *value = (char *)(body+1);
            // Force NULL termination within the allocated buffer before
            // treating them as C strings (dataLength only guarantees the
            // bytes are present, not that they are terminated).
            body->key[sizeof(body->key)-1] = '\0';
            value[msg->dataLength - sizeof(PubSubKeyValueMsgBody) - 1] = '\0';
            bcmuLog_notice("got PUBLISH_EVENT kv %s=%s", body->key, value);
            if (_bcmGponHalConfig.publishKeyValueFp)
            {
               int pub=1;  // publish this interface
               (*_bcmGponHalConfig.publishKeyValueFp)(pub, body->key, value);
            }
            else
            {
               // This callback is optional, so don't complain loudly
               bcmuLog_debug("publishKeyValueFp callback is NULL");
            }
         }
         else
         {
            bcmuLog_error("Unsupported PUBLISH_EVENT type=%d", msg->wordData);
         }

         msgProcessed = 1;

         // sender of PUBLISH_EVENT does not expect a reply.  So nothing more
         // needs to be done here.
         break;

      case CMS_MSG_SUBSCRIBE_EVENT:
      {
         // It only makes sense for hal thread to receive a SUBSCRIBE
         // as a request.
         // TODO: gpon_md needs to subscribe to X_BROADCOM_COM_TM at startup,
         // see bdk_getQueueScheme.  We could probably let the common message
         // processor handle it.  Do not need the ability to intercept and
         // send to RDK.
         if (msg->flags_request)
         {
            PubSubKeyValueMsgBody *body = (PubSubKeyValueMsgBody *)(msg+1);
            char valueBuf[256]={0};
            int valueLen=sizeof(valueBuf)-1;
            BcmRet ret=BCMRET_SUCCESS;

            if (msg->dataLength < sizeof(PubSubKeyValueMsgBody))
            {
               bcmuLog_error("SUBSCRIBE_EVENT dataLength %u too small (expected %zu)",
                             msg->dataLength, sizeof(PubSubKeyValueMsgBody));
               ret = BCMRET_INVALID_ARGUMENTS;
            }
            else if (msg->wordData == PUBSUB_EVENT_KEY_VALUE)
            {
               body->key[sizeof(body->key)-1] = '\0';
               bcmuLog_notice("got SUBSCRIBE_EVENT on %s (subscribeKeyFp=%p)",
                             body->key, _bcmGponHalConfig.subscribeKeyFp);
               if (_bcmGponHalConfig.subscribeKeyFp)
               {
                  int sub=1;  // subscribe to this key
                  int rc;
                  // coverity[overrun-buffer-val] Coverity mistakenly thinks zbus_out_publishEvent is called but gpon_hal_subscribeKeyCallback is actually called
                  rc = (*_bcmGponHalConfig.subscribeKeyFp)(sub, body->key, valueBuf, &valueLen);
                  ret = (rc == RETURN_OK) ? BCMRET_SUCCESS : BCMRET_UNKNOWN_ERROR;
               }
               else
               {
                  // This callback is optional.
                  bcmuLog_debug("subscribeKeyFp callback is NULL");
                  ret = BCMRET_METHOD_NOT_SUPPORTED;
               }
            }
            else
            {
               bcmuLog_error("Unsupported SUBSCRIBE_EVENT type=%d",
                              msg->wordData);
               ret = BCMRET_INVALID_ARGUMENTS;
            }

            // Sender of SUBSCRIBE_EVENT expects a reply msg.
            {
               char replyBuf[sizeof(CmsMsgHeader)+sizeof(PubSubKeyValueMsgBody)+sizeof(valueBuf)]={0};
               CmsMsgHeader *replyHdr = (CmsMsgHeader *) replyBuf;
               PubSubKeyValueMsgBody *replyBody = (PubSubKeyValueMsgBody *)(replyHdr+1);

               // Fill in common parts of the header
               replyHdr->type = msg->type;
               replyHdr->src = msg->dst;
               replyHdr->dst = msg->src;
               replyHdr->flags_response = 1;

               if (ret == BCMRET_SUCCESS)
               {
                  replyHdr->wordData = msg->wordData;
                  replyHdr->dataLength = sizeof(PubSubKeyValueMsgBody)+strlen(valueBuf)+1;
                  snprintf(replyBody->key, sizeof(replyBody->key), "%s", body->key);
                  replyBody->valueLen = strlen(valueBuf)+1;
                  // valueBuf is guaranteed to be null terminated and fits in buf.
                  strcpy((char *)(replyBody+1), valueBuf);
               }
               else
               {
                  // By convention, we set the error code in wordData, which
                  // unfortunately overwrites the PUBSUB type.
                  bcmuLog_error("received error from callback func, ret=%d", ret);
                  replyHdr->wordData = ret;
                  replyHdr->dataLength = 0;
               }

               bcmuLog_debug("sending reply to (eid=%d) ret=%d",
                             replyHdr->dst, ret);
               ret = (BcmRet) cmsMsg_send(_bcmGponHalMsgHandle, replyHdr);
               if (ret != BCMRET_SUCCESS)
               {
                  bcmuLog_error("Could not send reply to subscribe %s msg, ret=%d",
                                body->key, ret);
               }
               else
               {
                  bcmuLog_debug("replied to %d wordData=%d subscribe %s",
                                replyHdr->dst, replyHdr->wordData, body->key);
               }
            }  // end of send reply block
         }  // end of if (msg->flags_request)
         else
         {
            bcmuLog_error("Unexpected msg from %d req=%d resp=%d event=%d",
                          msg->src, msg->flags_request, msg->flags_response,
                          msg->flags_event);
         }
         msgProcessed = 1;
         break;
      }

      case CMS_MSG_TR69_ACTIVE_NOTIFICATION:
      case CMS_MSG_ALT_NOTIFICATION:
      {
         char keyBuf[PUBSUB_KEY_MAX_LEN+1] = {0};
         char valueBuf[BUFLEN_128] = {0};

         // Seems unlikely that TR69 would set active notification on anything
         // in the GPON MDM, but this code is relatively simple and copied
         // from dsl_hal_thread.c
          bcmuLog_notice("Got %s from %d (0x%x)",
                         (msg->type == CMS_MSG_TR69_ACTIVE_NOTIFICATION)?
                         "TR69_ACTIVE_NOTIFICATION" : "ALT_NOTIFICATION",
                         msg->src, msg->src);

         cmsTms_getXSIDateTime(0, valueBuf, sizeof(valueBuf));
         snprintf(keyBuf, sizeof(keyBuf), "%s:%s",
                  (msg->type == CMS_MSG_TR69_ACTIVE_NOTIFICATION)?
                  PUBSUB_KEY_MDM_NOTIFICATION_PREFIX : PUBSUB_KEY_MDM_ALT_NOTIFICATION_PREFIX,
                  BDK_COMP_GPON);

         if (_bcmGponHalConfig.publishKeyValueFp)
         {
            int pub=1;  // publish this key value
            (*_bcmGponHalConfig.publishKeyValueFp)(pub, keyBuf, valueBuf);
         }
         else
         {
            // This callback is optional, so don't complain loudly
            bcmuLog_debug("publishKeyValueFp callback is NULL");
         }
         msgProcessed = 1;
         break;
      }

      case CMS_MSG_APP_LAUNCHED:
         bcmuLog_notice("Got APP_LAUNCHED from %d (0x%d)",
                           msg->src, msg->src);
         msgProcessed = 1;
         break;

      case CMS_MSG_APP_TERMINATED:
         bcmuLog_notice("Got APP_TERMINATED from %d (0x%d)",
                        msg->src, msg->src);
         msgProcessed = 1;
         break;

      case CMS_MSG_CONFIG_WRITTEN:
         // Only voice component cares about this, others will ignore.
         bcmuLog_notice("Got CONFIG_WRITTEN from %d (0x%x)",
                        msg->src, msg->src);
         msgProcessed = 1;
         break;

      case CMS_MSG_MCPD_RELOAD:
         // this message is handled in the gpon_md main thread.  Should not
         // have been sent here.
         bcmuLog_error("Got CMS_MSG_MCPD_RELOAD from %d (0x%x)",
                        msg->src, msg->src);
         msgProcessed = 1;
         break;

      case CMS_MSG_TERMINATE:
      {
         bcmuLog_notice("got CMS_MSG_TERMINATE from %d (0x%x) dst=%d (0x%x)",
                        msg->src, msg->src, msg->dst, msg->dst);
         compMd_cleanupGpon(_bcmGponHalMsgHandle);

         // Even though we handled the message here, leave msgProcessed = 0
         // so that the common handler for CMS_MSG_TERMINATE in bcm_comp_md.c
         // will get executed.
         msgProcessed = 0;
         break;
      }

      default:
         // Leave msgProcessed at 0 so the common message processing function
         // will try to process this message.
         break;
   }

   // compMd_processMsg will free the msg buf, so don't do it here.
   return msgProcessed;
}

