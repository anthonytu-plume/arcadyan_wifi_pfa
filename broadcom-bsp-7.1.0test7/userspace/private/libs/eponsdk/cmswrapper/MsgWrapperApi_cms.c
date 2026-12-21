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
#include "Mcast.h"
#include "OnuOs.h"
#include "OamProcessInit.h"
#ifdef CTC_OAM_BUILD
#include "CtcOnuOam.h"
#include "CtcEncryption.h"
#endif
#include "Alarms.h"

extern OamHandlerCB *oamVenderHandlerHead;
extern void *msgHandle;

int msgWrapperSendBootCompleteMsg(void)
{
    CmsRet ret = CMSRET_SUCCESS;
    CmsMsgHeader msgHdr = EMPTY_MSG_HEADER;

    msgHdr.dst = EID_SSK;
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

    char msg[sizeof(CmsMsgHeader) + sizeof(U32)] = {0};
    CmsMsgHeader *hdr = (CmsMsgHeader *)msg;
    char *msgBody = &msg[sizeof(CmsMsgHeader)];

    hdr->type = msgType;
    hdr->src = EID_EPON_APP;
    hdr->dst = EID_EPON_OAM_PORT_LOOP_DETECT;
    hdr->flags_request = 1;
    hdr->wordData = port;
    hdr->dataLength = sizeof(U32);
    *(U32 *)msgBody = body;

    ret = cmsMsg_send(msgHandle, hdr);
    if (ret != CMSRET_SUCCESS)
    {
        EponSdkError("Send message to SSK fail");
    }
    return ret;
}

int msgWrapperSendLinkStatusEvent(LinkIndex link, UBOOL8 inService, const char *addtionalData,
                                  U32 addtionalDataLen)
{
    char buf[sizeof(CmsMsgHeader) + sizeof(EponLinkStatusMsgBody) + EPON_LINK_MAX_ADD_DATA_LEN] = {
        0};
    CmsRet cmsReturn;
    CmsMsgHeader *msgHdr = (CmsMsgHeader *)buf;
    EponLinkStatusMsgBody *msgBody = (EponLinkStatusMsgBody *)(msgHdr + 1);
    U32 dataLen = Min(EPON_LINK_MAX_ADD_DATA_LEN - 1, addtionalDataLen);
    msgHdr->dst = EID_SSK;
    msgHdr->src = EID_EPON_APP;
    msgHdr->type = CMS_MSG_EPON_LINK_STATUS_CHANGED;
    msgHdr->flags_event = 0;
    msgHdr->flags_request = 1;
    msgHdr->dataLength = sizeof(EponLinkStatusMsgBody);

    strlcpy(msgBody->l2Ifname, EPON_WAN_IF_NAME, IFNAMESIZ);

    msgBody->linkStatus = inService ? EPON_LINK_STATUS_UP : EPON_LINK_STATUS_DOWN;
    msgBody->link = link;
    msgBody->vlanId = -1;
    msgBody->pbits = -1;
    msgBody->additionalDataLen = 0;

    /* The total length includes the NULL terminator */
    if (dataLen)
    {
        msgHdr->dataLength += dataLen + 1;
        msgBody->additionalDataLen = dataLen + 1;
        cmsUtl_strlcpy((char *)(msgBody + 1), addtionalData, EPON_LINK_MAX_ADD_DATA_LEN);
    }

    EponSdkDebug("l2Ifname=%s, linkStatus=%d, addtionalData=%s", msgBody->l2Ifname,
                 msgBody->linkStatus, addtionalData ? addtionalData : "NULL");

    cmsReturn = cmsMsg_sendAndGetReplyWithTimeout(msgHandle, msgHdr, CMSLCK_MAX_HOLDTIME);

    if (cmsReturn != CMSRET_SUCCESS)
    {
        if (cmsReturn == CMSRET_TIMED_OUT)
        {
            EponSdkNotice("Send cms link status %d timeout: linkId=%d", msgBody->linkStatus, link);
        }
        else
        {
            EponSdkError("Send cms link status %d fail: %d", msgBody->linkStatus, cmsReturn);
        }
    }
    else
    {
        EponSdkNotice("send cms link status %d successful", msgBody->linkStatus);
    }

    return cmsReturn;
}

int msgWrapperStartLoopDetect(void)
{
    CmsMsgHeader msg = EMPTY_MSG_HEADER;
    int pid;

    msg.src = EID_EPON_APP;
    msg.dst = EID_SMD;
    msg.flags_event = FALSE;
    msg.flags_request = TRUE;
    msg.type = CMS_MSG_START_APP;
    msg.wordData = EID_EPON_OAM_PORT_LOOP_DETECT;
    msg.dataLength = 0;

    pid = (int)cmsMsg_sendAndGetReply(msgHandle, &msg);
    if (pid == CMS_INVALID_PID)
    {
        EponSdkError("Failed to start app\n");
        return CMSRET_INTERNAL_ERROR;
    }

    return CMSRET_SUCCESS;
}

static void handleCmsMsg(CmsMsgHeader *pMsg)
{
    CmsRet ret;

    switch (pMsg->type)
    {
        case CMS_MSG_SET_LOG_LEVEL:
            EponSdkDebug("got set log level to %d", pMsg->wordData);
            cmsLog_setLevel(pMsg->wordData);
            if ((ret = cmsMsg_sendReply(msgHandle, pMsg, CMSRET_SUCCESS)) != CMSRET_SUCCESS)
            {
                EponSdkError("send response for msg 0x%x failed, ret=%d", pMsg->type, ret);
            }
            break;

        case CMS_MSG_SET_LOG_DESTINATION:
            EponSdkDebug("got set log destination to %d", pMsg->wordData);
            cmsLog_setDestination(pMsg->wordData);
            EponSdkPrintDestSet(pMsg->wordData);
            if ((ret = cmsMsg_sendReply(msgHandle, pMsg, CMSRET_SUCCESS)) != CMSRET_SUCCESS)
            {
                EponSdkError("send response for msg 0x%x failed, ret=%d", pMsg->type, ret);
            }
            break;

#ifdef CTC_OAM_BUILD
        case CMS_MSG_EPON_GET_LINK_STATUS:
        {
            CmsMsgHeader replyMsgPtr = EMPTY_MSG_HEADER;
            Bool los;
            U8 linkStatus = LinkStatusLinkInitializing;

            los = OnuOsAssertGet(OsAstAlmEponLos, 0);

            if (los)
            {
                linkStatus = LinkStatusLinkNoSignal;
            }
            else
            {
                if (CtcLinkStateGet(0) == OamCtcDiscSuccess)
                {
                    linkStatus = LinkStatusLinkUp;
                }
                else if (AlarmLinkFaultPresent(0))
                {
                    linkStatus = LinkStatusLinkError;
                }
                else
                {
                    linkStatus = LinkStatusLinkEstablishingLink;
                }
            }

            replyMsgPtr.type = pMsg->type;
            replyMsgPtr.dst = pMsg->src;
            replyMsgPtr.src = EID_EPON_APP;
            replyMsgPtr.flags_response = 1;
            replyMsgPtr.wordData = linkStatus;
            replyMsgPtr.dataLength = 0;

            ret = cmsMsg_send(msgHandle, (CmsMsgHeader *)&replyMsgPtr);
            if (ret != CMSRET_SUCCESS)
            {
                EponSdkError("Send response message failure, cmsReturn: %d", ret);
            }
            else
            {
                EponSdkDebug("eponsdk: Sent CMS_MSG_EPON_GET_STATUS response:cmsRet = 0x%x, status = %d\n",
                              ret, linkStatus);
            }

            break;
        }

        case CMS_MSG_EPON_GET_TRIPLECHURNING_STATE:
        {
            U8 tripleChurningState = -1;
            tripleChurningState = OamCtcGetEncryptionState(0);

            CmsMsgHeader replyMsgPtr = EMPTY_MSG_HEADER;

            replyMsgPtr.type = pMsg->type;
            replyMsgPtr.dst = pMsg->src;
            replyMsgPtr.src = EID_EPON_APP;
            replyMsgPtr.flags_response = 1;
            replyMsgPtr.wordData = tripleChurningState;
            replyMsgPtr.dataLength = 0;

            ret = cmsMsg_send(msgHandle, (CmsMsgHeader *)&replyMsgPtr);

            if (ret != CMSRET_SUCCESS)
            {
                EponSdkError("Send response message failure, cmsReturn: %d", ret);
            }
            else
            {
                EponSdkDebug("eponsdk: Sent CMS_MSG_EPON_GET_TRIPLECHURNING_STATE response:cmsRet "
                             "= 0x%x, tripleChurningState = %d\n",
                             ret, tripleChurningState);
            }

            break;
        }
#endif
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
            EponSdkDebug("ingore msg 0x%x", pMsg->type);
            break;
    }
}

int msgWrapperReceiveAndProcessCmsMsgs(void)
{
    CmsRet ret = CMSRET_SUCCESS;
    CmsMsgHeader *pMsg;
    if ((ret = cmsMsg_receiveWithTimeout(msgHandle, &pMsg, 100)) == CMSRET_SUCCESS)
    {
        handleCmsMsg(pMsg);
        CMSMEM_FREE_BUF_AND_NULL_PTR(pMsg);
    }
    return ret;
}
