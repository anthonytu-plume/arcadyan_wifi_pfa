/***********************************************************************
 *
 *
<:copyright-BRCM:2020:proprietary:epon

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

/*!\file epon_hal_thread.c
 * \brief The EPON HAL thread.
 *        It handles all the messages and events coming from the lower layers
 *        of the EPON stack (including eponapp and bcm_msgd) and performs
 *        callbacks to the user of the HAL (for example, BDK: epon_md,
 *        RDK: CcspEPONAgent).
 */

#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <pthread.h>

#include "bcm_ulog.h"
#include "sysutil.h"
#include "cms_tms.h"
#include "cms_msg.h"
#include "cms_msg_pubsub.h"
#include "bcm_comp_md.h"
#include "bcm_generic_epon_hal.h"


extern void  *_bcmEponHalMsgHandle;
extern SINT32 _bcmEponHalShmId;
extern SINT32 _bcmEponHalInitialized;
extern BcmEponHalConfig _bcmEponHalConfig;
extern SINT32 _bcmEponappBooted;


/* forward declaration */
int epon_hal_processSpecificMsg(CmsMsgHeader *msg);

/** main function of the EPON HAL thread. */
void *bcm_epon_hal_thread_main(void *context __attribute__((unused)))
{
   CompMdProcessMsgConfig msgConfig;
   SINT32 threadId = sysUtl_getThreadId();
   CmsEntityId eid = EID_EPON_HAL_THREAD;
   BcmRet ret;

   // Set my thread name and create a EID to threadId mapping.
   bcmuLog_setNameEx("epon_hal", threadId, (UINT32) eid);

   bcmuLog_notice("Entered: eid=%d threadId=%d", eid, threadId);

   //initEponSouth will basically start the entire EPON stack, including
   // bcm_msgd.
   ret = compMd_initEponSouth(&_bcmEponHalMsgHandle, &_bcmEponHalShmId);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("compMd_initEponSouth() failed ret=%d", ret);
      return NULL;
   }

   // Let the main thread know that init is done.
   _bcmEponHalInitialized = 1;

   // Configure the bcm_comp_md message processing loop.
   memset(&msgConfig, 0, sizeof(msgConfig));
   msgConfig.msgHandle = _bcmEponHalMsgHandle;
   msgConfig.shmIdPtr = &_bcmEponHalShmId;
   msgConfig.mdmInitializedPtr = &mdmInitialized;  // mdmInitialized is declared in bcm_comp_md.c
   msgConfig.processSpecificCmsMessageFp = epon_hal_processSpecificMsg;
   // Do not set the zbusConfig.  EPON HAL thread does not talk to ZBus.

   while (_bcmEponHalInitialized)
   {
      // EPON HAL thread only interacts with the rest of the EPON stack via
      // CMS msg.  So it can just dive into this and wait forever.  Other
      // HAL threads might have different requirements.
      // TODO: check for system shutdown indication?
      compMd_processMsg(&msgConfig);
   }

   return NULL;
}

static void mapPubSubMsgToHalStatus(PubSubInterfaceMsgBody *msgP,
  BcmEponHalInterfaceStatus *statusP)
{
    memset(statusP, 0, sizeof(BcmEponHalInterfaceStatus));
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

    if (msgP->additionalDataLen > 0)
    {
        if (msgP->additionalDataLen < sizeof(statusP->additionalData))
        {
            memcpy(statusP->additionalData, (char *)(msgP + 1),
                msgP->additionalDataLen);
            statusP->additionalData[msgP->additionalDataLen] = '\0';
        }
        else
        {
            bcmuLog_error("data too long, got %d max %d",
                       msgP->additionalDataLen,
                       sizeof(statusP->additionalData));
            // copy partial anyways
            memcpy(statusP->additionalData, (char *)(msgP + 1),
                sizeof(statusP->additionalData) - 1);
        }
    }
}

/** message proccessing for the EPON HAL thread. Calls the callbacks.  */
int epon_hal_processSpecificMsg(CmsMsgHeader *msg)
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
            bcmuLog_notice("got PUBLISH_EVENT on %s (isLinkUp=%d fullpath=%s) addDataLen=%d",
                           body->intfName, body->isLinkUp, body->fullpath, body->additionalDataLen);
            // Fill in EPON HAL callback struct and do callback.
            if (_bcmEponHalConfig.publishInterfaceStatusFp)
            {
               BcmEponHalInterfaceStatus status;
               int pub=1;  // publish this interface
               mapPubSubMsgToHalStatus(body, &status);
               (*_bcmEponHalConfig.publishInterfaceStatusFp)(pub, &status);
            }
            else
            {
               bcmuLog_debug("publishInterfaceStatusFp callback is NULL");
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
            if (_bcmEponHalConfig.publishKeyValueFp)
            {
               int pub=1;  // publish this interface
               (*_bcmEponHalConfig.publishKeyValueFp)(pub, body->key, value);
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
         // TODO: Does EPON ever subscribe to any events from the system?
         // Maybe we can delete this whole block? or this whole file (see
         // comments at top).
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
                             body->key, _bcmEponHalConfig.subscribeKeyFp);
               if (_bcmEponHalConfig.subscribeKeyFp)
               {
                  int sub=1;  // subscribe to this key
                  int rc;
                  // coverity[overrun-buffer-val] Coverity mistakenly thinks zbus_out_publishEvent is called but epon_hal_subscribeKeyCallback is actually called
                  rc = (*_bcmEponHalConfig.subscribeKeyFp)(sub, body->key, valueBuf, &valueLen);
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
               ret = (BcmRet) cmsMsg_send(_bcmEponHalMsgHandle, replyHdr);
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
#if defined(DPOE_OAM_BUILD)
      case CMS_MSG_EPON_SET_ACS:
#endif //DPOE_OAM_BUILD
      case CMS_MSG_EPON_GET_WAN_CONFIG:
      case CMS_MSG_EPON_SET_WAN_CONFIG:
         if (_bcmEponHalConfig.configMessageFp)
         {
            (*_bcmEponHalConfig.configMessageFp)(msg);
         }
         else
         {
            // This callback is optional.
            bcmuLog_debug("msg callback is NULL");
         }
         msgProcessed = 1;
         break;

      case CMS_MSG_TR69_ACTIVE_NOTIFICATION:
      case CMS_MSG_ALT_NOTIFICATION:
      {
         char keyBuf[PUBSUB_KEY_MAX_LEN+1] = {0};
         char valueBuf[BUFLEN_128] = {0};

         // Seems unlikely that TR69 would set active notification on anything
         // in the EPON MDM, but this code is relatively simple and copied
         // from dsl_hal_thread.c
         bcmuLog_notice("Got %s from %d (0x%x)",
                           (msg->type == CMS_MSG_TR69_ACTIVE_NOTIFICATION)?
                           "TR69_ACTIVE_NOTIFICATION" : "ALT_NOTIFICATION",
                           msg->src, msg->src);

         cmsTms_getXSIDateTime(0, valueBuf, sizeof(valueBuf));
         snprintf(keyBuf, sizeof(keyBuf), "%s:%s",
             (msg->type == CMS_MSG_TR69_ACTIVE_NOTIFICATION)?
             PUBSUB_KEY_MDM_NOTIFICATION_PREFIX : PUBSUB_KEY_MDM_ALT_NOTIFICATION_PREFIX,
             BDK_COMP_EPON);

         if (_bcmEponHalConfig.publishKeyValueFp)
         {
            int pub=1;  // publish this key value
            (*_bcmEponHalConfig.publishKeyValueFp)(pub, keyBuf, valueBuf);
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

      case CMS_MSG_MCPD_RELOAD:
         bcmuLog_notice("Got CMS_MSG_MCPD_RELOAD from %d (0x%x)",
                        msg->src, msg->src);
         msgProcessed = 1;
         break;

      case CMS_MSG_EPONMAC_BOOT_COMPLETE:
         // eponapp bootp finish
         bcmuLog_notice("Got CMS_MSG_EPONMAC_BOOT_COMPLETE from %d (0x%x)",
            msg->src, msg->src);
         _bcmEponappBooted = 1;
         msgProcessed = 1;
         break;

      case CMS_MSG_TERMINATE:
      {
         bcmuLog_debug("got CMS_MSG_TERMINATE from %d (0x%x) dst=%d (0x%x)",
                        msg->src, msg->src, msg->dst, msg->dst);
         compMd_cleanupEpon(_bcmEponHalMsgHandle);
         compMd_sendReply(_bcmEponHalMsgHandle, msg, (CmsRet) BCMRET_SUCCESS);
         compMd_stopMsgBus(_bcmEponHalMsgHandle);
         pthread_exit(NULL);
         /* We do not want the common message process handler's exit.
            So here we do cleanup and pthread_exit and set msgProcessed as 1. */
         msgProcessed = 1;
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

