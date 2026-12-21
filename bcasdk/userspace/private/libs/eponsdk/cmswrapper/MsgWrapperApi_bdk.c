/*
* <:copyright-BRCM:2019:proprietary:epon
* 
*    Copyright (c) 2019 Broadcom 
*    All Rights Reserved
* 
*  This program is the proprietary software of Broadcom and/or its
*  licensors, and may only be used, duplicated, modified or distributed pursuant
*  to the terms and conditions of a separate, written license agreement executed
*  between you and Broadcom (an "Authorized License").  Except as set forth in
*  an Authorized License, Broadcom grants no license (express or implied), right
*  to use, or waiver of any kind with respect to the Software, and Broadcom
*  expressly reserves all rights in and to the Software and all intellectual
*  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
* 
*  Except as expressly set forth in the Authorized License,
* 
*  1. This program, including its structure, sequence and organization,
*     constitutes the valuable trade secrets of Broadcom, and you shall use
*     all reasonable efforts to protect the confidentiality thereof, and to
*     use this information only in connection with your use of Broadcom
*     integrated circuit products.
* 
*  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*     PERFORMANCE OF THE SOFTWARE.
* 
*  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*     LIMITED REMEDY.
* :> 
*/

#include "CmsWrapper.h"
#include "cms_msg_pubsub.h"
#include "Mcast.h"
#include "OnuOs.h"
#include "OamProcessInit.h"
#include "TkPlatform.h"

extern OamHandlerCB *oamVenderHandlerHead;
extern void *msgHandle;

int msgWrapperSendBootCompleteMsg(void)
{
    CmsRet ret = CMSRET_SUCCESS;
    CmsMsgHeader msgHdr = EMPTY_MSG_HEADER;

    msgHdr.dst = EID_EPON_HAL_THREAD;
    msgHdr.src = EID_EPON_APP;
    msgHdr.type = CMS_MSG_EPONMAC_BOOT_COMPLETE;
    msgHdr.flags_event = 1;

    // Attempt to send CMS response message & test result.
    ret = cmsMsg_send(msgHandle, &msgHdr);
    if (ret != CMSRET_SUCCESS)
    {
        // Log error.
        EponSdkError("Send message failure, cmsResult: %d", ret);
    }
    else
    {
        EponSdkDebug("Sent EPON MAC BOOT Indication to SSK");
    }
    return ret;
}

int msgWrapperSetLoopDetect(int msgType, U32 port, U32 body)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponSdkDebug("Entered===>\n\r");
    return ret;
}

int msgWrapperSendLinkStatusEvent(LinkIndex link,
                                  UBOOL8 inService,
                                  const char *addtionalData,
                                  U32 addtionalDataLen)
{
    char msgBuf[sizeof(CmsMsgHeader) + sizeof(PubSubInterfaceMsgBody) +
                EPON_LINK_MAX_ADD_DATA_LEN] = {0};
    CmsMsgHeader *msgHdrP = (CmsMsgHeader *)msgBuf;
    PubSubInterfaceMsgBody *msgBodyP = (PubSubInterfaceMsgBody *)&(msgBuf[sizeof(CmsMsgHeader)]);
    CmsRet ret = CMSRET_SUCCESS;
    U32 dataLen = Min(EPON_LINK_MAX_ADD_DATA_LEN - 1, addtionalDataLen);

    EponSdkDebug("Entered===>\n\r");

    /* Fill in commomn parts of the message. */
    msgHdrP->type = CMS_MSG_PUBLISH_EVENT;
    msgHdrP->src = EID_EPON_APP;
    msgHdrP->dst = EID_EPON_HAL_THREAD;
    msgHdrP->flags_request = 0;
    msgHdrP->flags_response = 0;
    msgHdrP->flags_event = 1;
    msgHdrP->wordData = PUBSUB_EVENT_INTERFACE;
    msgHdrP->dataLength = sizeof(PubSubInterfaceMsgBody);

    msgBodyP->isLayer2 = TRUE;
    msgBodyP->isUpstream = TRUE;
    msgBodyP->isLinkUp = inService;
    msgBodyP->additionalDataLen = 0;

    /* The total length includes the NULL terminator */
    if (dataLen)
    {
        msgHdrP->dataLength += dataLen + 1;
        msgBodyP->additionalDataLen = dataLen + 1;
        cmsUtl_strlcpy((char *)(msgBodyP + 1), addtionalData, EPON_LINK_MAX_ADD_DATA_LEN);
    }

    snprintf(msgBodyP->intfName, sizeof(msgBodyP->intfName), "%s", EPON_WAN_IF_NAME);
    snprintf(msgBodyP->pubCompName, sizeof(msgBodyP->pubCompName), "%s", BDK_COMP_EPON);

    EponSdkDebug("CMS_MSG_PUBLISH_EVENT, intfName=%s, isLinkUp=%d, addtionalData(%d)=%s\n",
                 msgBodyP->intfName, msgBodyP->isLinkUp, msgBodyP->additionalDataLen,
                 addtionalData ? (char *)(msgBodyP + 1) : "NULL");

    if ((ret = cmsMsg_send(msgHandle, msgHdrP)) != CMSRET_SUCCESS)
    {
        EponSdkError("Failed to send L2 interface event msg, ret=%d", ret);
    }

    return ret;
}

int msgWrapperStartLoopDetect(void)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponSdkDebug("Entered===>\n\r");
    return ret;
}

static void handleCmsMsg(CmsMsgHeader *pMsg)
{
    CmsRet ret = CMSRET_SUCCESS;

    EponSdkDebug("get msg type=0x%x src=%" PRIx64 " dst=%" PRIx64 " (myEid=%d)", pMsg->type,
                 pMsg->src, pMsg->dst, EID_EPON_APP);
    switch (pMsg->type)
    {
        case CMS_MSG_SET_LOG_LEVEL:
            cmsLog_setLevel(pMsg->wordData);
            if ((ret = cmsMsg_sendReply(msgHandle, pMsg, CMSRET_SUCCESS)) != CMSRET_SUCCESS)
            {
                EponSdkError("send response for msg 0x%x failed, ret=%d", pMsg->type, ret);
            }
            break;
        case CMS_MSG_SET_LOG_DESTINATION:
            cmsLog_setDestination(pMsg->wordData);
            EponSdkPrintDestSet(pMsg->wordData);
            if ((ret = cmsMsg_sendReply(msgHandle, pMsg, CMSRET_SUCCESS)) != CMSRET_SUCCESS)
            {
                EponSdkError("send response for msg 0x%x failed, ret=%d", pMsg->type, ret);
            }
            break;
        case CMS_MSG_TERMINATE:
            if ((GENERIC_EID(pMsg->src) != EID_SMD) &&
                (GENERIC_EID(pMsg->src) != EID_SSK) &&
                (GENERIC_EID(pMsg->src) != EID_EPON_MD) &&
                (GENERIC_EID(pMsg->src) != EID_EPON_HAL_THREAD))
            {
                EponSdkError("CMS_MSG_TERMINATE from unauthorized src 0x%" PRIx64 " (generic %u)",
                             pMsg->src, (unsigned int)GENERIC_EID(pMsg->src));
                ret = cmsMsg_sendReply(msgHandle, pMsg, CMSRET_REQUEST_DENIED);
            }
            else
            {
                epon_rx_quit = 1;
                ret = cmsMsg_sendReply(msgHandle, pMsg, CMSRET_SUCCESS);
            }

            if (ret != CMSRET_SUCCESS)
            {
                EponSdkError("Send response message failure, cmsReturn: %d", ret);
            }
            break;
        default:
            break;
    }
    return;
}

int msgWrapperReceiveAndProcessCmsMsgs(void)
{
    CmsRet ret = CMSRET_SUCCESS;
    CmsMsgHeader *pMsg = NULL;

    EponSdkDebug("Entered===>\n\r");

    ret = cmsMsg_receiveWithTimeout(msgHandle, &pMsg, 100);
    if (ret == CMSRET_SUCCESS)
    {
        handleCmsMsg(pMsg);
        CMSMEM_FREE_BUF_AND_NULL_PTR(pMsg);
    }
    else if (ret == CMSRET_DISCONNECTED)
    {
        if (!cmsFil_isFilePresent(SMD_SHUTDOWN_IN_PROGRESS))
        {
            EponSdkError("lost connection to smd, exiting now.");
        }

        epon_rx_quit = 1;
    }
    else
    {
        EponSdkError("msg receive failed");
        return ret;
    }

    return ret;
}
