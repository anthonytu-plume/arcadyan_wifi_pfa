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

/*!\file epon_hal_callbacks.c
 * \brief Callback functions called by the EPON HAL thread.
 *        Note that even though these functions are in the epon_md (outside of
 *        the HAL) they are called in the process context of the EPON HAL thread.
 *        These functions are customized for the BDK environment.  In other
 *        environments/agents (e.g. RDK json_hal_server_epon) this code will have to
 *        be customized for that environment.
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
#include "cms_util.h"
#include "cms_obj.h"
#include "bcm_generic_epon_hal.h"
#include "bcm_generic_hal_defs.h"
#include "bcm_generic_hal_utils.h"
#include "bcm_zbus_intf.h"
#include "bcm_comp_md.h"


// Since we are running in the context of the EPON HAL thread, use the EPON HAL
// thread's msgHandle.
extern void *_bcmEponHalMsgHandle;

int epon_hal_subscribeKeyCallback(int sub, const char *key,
                                 char *value, int *valueLen)
{
   char msgBuf[sizeof(CmsMsgHeader)+sizeof(PubSubKeyValueMsgBody)]={0};
   CmsMsgHeader *msgHdr = (CmsMsgHeader *) msgBuf;
   PubSubKeyValueMsgBody *msgBody = (PubSubKeyValueMsgBody *) (msgHdr+1);
   CmsMsgHeader *msgResp=NULL;
   UINT32 timeoutMs=5000;
   BcmRet ret;
   int rc=RETURN_OK;

   if (key == NULL)
   {
      bcmuLog_error("key is NULL!");
      return RETURN_ERR;
   }

   // TODO: support sub=0.  For now, only handle sub=1 (subscribe).
   bcmuLog_notice("Entered: sub=%d key=%s", sub, key);

   snprintf(msgBody->key, sizeof(msgBody->key), "%s", key);

   // fill in header info
   msgHdr->src = EID_EPON_HAL_THREAD;
   msgHdr->dst = EID_EPON_MD;
   msgHdr->type = CMS_MSG_SUBSCRIBE_EVENT;
   msgHdr->wordData = PUBSUB_EVENT_KEY_VALUE;
   msgHdr->flags_request = 1;
   msgHdr->dataLength = sizeof(PubSubKeyValueMsgBody);

   bcmuLog_debug("Sending req to epon_md (%d) and wait for reply (timeout=%d)",
                 msgHdr->dst, timeoutMs);
   ret = (BcmRet) cmsMsg_sendAndGetReplyBufWithTimeout(_bcmEponHalMsgHandle, msgHdr,
                                              &msgResp, timeoutMs);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("sendAndGetReplyBuf key=%s failed, ret=%d", key, ret);
      rc = RETURN_ERR;
   }
   else
   {
      if (sub == 1)
      {
         msgBody = (PubSubKeyValueMsgBody *) (msgResp+1);
         bcmuLog_notice("got subscribe response: wordData=%d dataLength=%d valueLen=%d",
                        msgResp->wordData, msgResp->dataLength, msgBody->valueLen);
         if (value != NULL && valueLen != NULL && *valueLen > 0)
         {
            // copy current value to caller
            int lesserLen = ((int)msgBody->valueLen < *valueLen) ? (int)msgBody->valueLen : *valueLen;
            bcmuLog_debug("copying %d bytes to value", lesserLen);
            memcpy(value, (char *)(msgBody+1), lesserLen);
            *valueLen = lesserLen;
         }
      }
      else
      {
         bcmuLog_error("sub=0 not supported yet!");
         rc = RETURN_ERR;
      }
      CMSMEM_FREE_BUF_AND_NULL_PTR(msgResp);
   }

   return rc;
}

int epon_hal_publishKeyValueCallback(int pub, const char *key, const char *value)
{
   char msgBuf[sizeof(CmsMsgHeader)+sizeof(PubSubKeyValueMsgBody)+512]={0};
   CmsMsgHeader *msgHdr = (CmsMsgHeader *) msgBuf;
   PubSubKeyValueMsgBody *msgBody = (PubSubKeyValueMsgBody *) (msgHdr+1);
   BcmRet ret;

   if (key == NULL || value == NULL)
   {
      bcmuLog_error("Null input args!");
      return RETURN_ERR;
   }

   // TODO: support pub=0.  For now, only handle pub=1 (publish).
   bcmuLog_notice("Entered: pub=%d key=%s value=%d",
                  pub, key, value);
   // Fill in msgBody
   snprintf(msgBody->key, sizeof(msgBody->key), "%s", key);
   msgBody->valueLen = strlen(value)+1;  // length includes null term
   // TODO: find more elegant way to do this.  For now, 511 bytes should be
   // more than enough for values.
   strncpy((char *)(msgBody+1), value, 511);

   // fill in header info
   msgHdr->src = EID_EPON_HAL_THREAD;
   msgHdr->dst = EID_EPON_MD;
   msgHdr->type = CMS_MSG_PUBLISH_EVENT;
   msgHdr->wordData = PUBSUB_EVENT_KEY_VALUE;
   msgHdr->flags_event = 1;
   msgHdr->dataLength = sizeof(PubSubKeyValueMsgBody) + msgBody->valueLen;

   // Send to epon_md (which is the user of the HAL) using the epon_hal_thread's
   // msgHandle.
   ret = (BcmRet) cmsMsg_send(_bcmEponHalMsgHandle, msgHdr);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Could not send publish kv %s=%s, ret=%d",
                    key, value, ret);
      return RETURN_ERR;
   }

   bcmuLog_debug("publish kv %s=%s sent!", key, value);
   return RETURN_OK;
}

static void mapHalStatusToPubSubMsg(BcmEponHalInterfaceStatus *statusP,
  PubSubInterfaceMsgBody *msgP)
{
    memset(msgP, 0, sizeof(PubSubInterfaceMsgBody));
    msgP->isUpstream = TRUE;
    msgP->isLayer3 = statusP->isLayer3;
    msgP->isLayer2 = statusP->isLayer2;
    msgP->isIpv4Up = statusP->isIpv4Up;
    msgP->isIpv6Up = statusP->isIpv6Up;
    msgP->isLinkUp = statusP->isLinkUp;
    snprintf(msgP->intfName, sizeof(msgP->intfName), "%s", statusP->intfName);
    snprintf(msgP->ipv4Addr, sizeof(msgP->ipv4Addr), "%s", statusP->ipv4Addr);
    snprintf(msgP->ipv4Netmask, sizeof(msgP->ipv4Netmask), "%s", statusP->ipv4Netmask);
    snprintf(msgP->ipv4Gateway, sizeof(msgP->ipv4Gateway), "%s", statusP->ipv4Gateway);
    snprintf(msgP->ipv6GlobalAddr, sizeof(msgP->ipv6GlobalAddr), "%s", statusP->ipv6GlobalAddr);
    snprintf(msgP->ipv6NextHop, sizeof(msgP->ipv6NextHop), "%s", statusP->ipv6NextHop);
    snprintf(msgP->dnsServers, sizeof(msgP->dnsServers), "%s", statusP->dnsServers);
    snprintf(msgP->fullpath, sizeof(msgP->fullpath), "%s", statusP->fullpath);

    if (statusP->additionalData[0] != '\0')
    {
        msgP->additionalDataLen = strlen(statusP->additionalData) + 1;
        strcpy((char *)(msgP + 1), statusP->additionalData);
    }
}

int epon_hal_publishInterfaceCallback(int pub, const BcmEponHalInterfaceStatus *status)
{
   char msgBuf[sizeof(CmsMsgHeader)+sizeof(PubSubInterfaceMsgBody) + EPON_LINK_MAX_ADD_DATA_LEN] = {0};
   CmsMsgHeader *msgHdr = (CmsMsgHeader *) msgBuf;
   PubSubInterfaceMsgBody *msgBody = (PubSubInterfaceMsgBody *) (msgHdr + 1);
   BcmRet ret;

   // Only handle pub=1 (publish).
   bcmuLog_notice("Entered: pub=%d intf=%s isUp=%d",
                  pub, status->intfName, status->isLinkUp);
   // Copy contents of the BcmEponHalInterfaceStatus struct into
   // the PubSubInterfaceMsgBody struct.
   mapHalStatusToPubSubMsg((BcmEponHalInterfaceStatus*)status, msgBody);
   snprintf(msgBody->pubCompName, sizeof(msgBody->pubCompName), "%s",
            BDK_COMP_EPON);

   // fill in header info
   msgHdr->src = EID_EPON_HAL_THREAD;
   msgHdr->dst = EID_EPON_MD;
   msgHdr->type = CMS_MSG_PUBLISH_EVENT;
   msgHdr->wordData = PUBSUB_EVENT_INTERFACE;
   msgHdr->flags_event = 1;
   msgHdr->dataLength = sizeof(PubSubInterfaceMsgBody) + msgBody->additionalDataLen;

   // Send to epon_md (which is the user of the HAL) using the epon_hal_thread's
   // msgHandle.
   ret = (BcmRet) cmsMsg_send(_bcmEponHalMsgHandle, msgHdr);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Could not send publish %s msg, ret=%d",
                    status->intfName, ret);
      return RETURN_ERR;
   }

   bcmuLog_debug("publish %s sent!", status->intfName);
   return RETURN_OK;
}

int epon_hal_configMessageCallback(void *cms_msg)
{
   char replyMsgBuf[sizeof(CmsMsgHeader)] = {0};
   CmsMsgHeader *replyMsgHdr = (CmsMsgHeader *)replyMsgBuf;
   CmsMsgHeader *msgHdr = (CmsMsgHeader *)cms_msg;
   BcmRet ret = BCMRET_SUCCESS;

   if (msgHdr->flags_request != 1)
   {
       bcmuLog_debug("This is not a request! type 0x%X, src %d, dst %d",
              msgHdr->type, msgHdr->src, msgHdr->dst);
       return RETURN_OK;
   }

   // Store the original messge header
   memcpy(replyMsgHdr, msgHdr, sizeof(CmsMsgHeader));

   // Forward the config messages to epon_md (which is the user of the HAL)
   // using the epon_hal_thread's msgHandle.
   msgHdr->src = EID_EPON_HAL_THREAD;
   msgHdr->dst = EID_EPON_MD;

   ret = (BcmRet) cmsMsg_sendAndGetReplyWithTimeout(_bcmEponHalMsgHandle, msgHdr, (6 * MSECS_IN_SEC));
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Config message send to epon_md failed with ret %d.", ret);
   }

   // Send the reply with the original message header 
   compMd_sendReply(_bcmEponHalMsgHandle, replyMsgHdr, (CmsRet) ret);

   return (ret == BCMRET_SUCCESS)?RETURN_OK:RETURN_ERR;
}


