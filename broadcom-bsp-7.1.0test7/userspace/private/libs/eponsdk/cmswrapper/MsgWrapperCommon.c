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

extern void *msgHandle;

/* Waiting till interface is avaiable and up */
static BOOL isInterfaceUp(const char *ifname)
{
#define TIME_OUT_SEC 3 /* s */
#define POLLING_INTERVAL_US 20000 /* us  */
    U32 cnt = 0, max_cnt = (TIME_OUT_SEC * 1000 * 1000) / POLLING_INTERVAL_US;
    BOOL isUp = FALSE;

    while (cnt < max_cnt)
    {
        if (cmsNet_isInterfaceUp(ifname))
        {
            isUp = TRUE;
            break;
        }
        usleep(POLLING_INTERVAL_US);
        cnt++;
    }

    EponSdkDebug("If(%s) isUp=%d", ifname, isUp);
    return isUp;
}

Bool msgWrapperIsInterfaceUp(Bool bridge, Bool emta, Bool epta)
{
#define SUB_IF_MAX_NUM 3
    char *subIf[SUB_IF_MAX_NUM] = {NULL, NULL, NULL};
    int i;

    if (bridge)
    {
        subIf[0] = eponVlanIfname;
    }

    if (emta)
    {
        subIf[1] = eponSfuEmtaIfname;
    }

    if (epta)
    {
        subIf[2] = eponSfuEptaIfname;
    }

    for (i = 0; i < SUB_IF_MAX_NUM; i++)
    {
        if ((subIf[i] != NULL) && (!isInterfaceUp(subIf[i])))
        {
            EponSdkError("Interface %s NOT UP!", subIf[i]);
            return FALSE;
        }
    }

    return TRUE;
}

int msgWrapperGetEventHandle(void *eventHandle)
{
    CmsRet ret = CMSRET_METHOD_NOT_SUPPORTED;
    if (eventHandle)
        ret = cmsMsg_getEventHandle(msgHandle, eventHandle);
    return ret;
}

#if defined(DPOE_OAM_BUILD)
int msgWrapperSetEponAcsConfig(const char *acsURL, const char *provisioningCode,
                               U32 minWaitInterval, U32 intervalMultiplier)
{
    CmsRet ret = CMSRET_SUCCESS;
    char msgBuf[sizeof(CmsMsgHeader) + sizeof(EponSetAcsMsgBody)] = {0};
    CmsMsgHeader *msgHdr = (CmsMsgHeader *)msgBuf;
    EponSetAcsMsgBody *msgBody = (EponSetAcsMsgBody *)(msgHdr + 1);

    EponSdkDebug(
        "Entered===>, acsURL:%s, provisioningCode:%s, minWaitInterval:%d, intervalMultiplier:%d ",
        acsURL, provisioningCode, minWaitInterval, intervalMultiplier);

    if (strlen(acsURL) < CMS_MAX_ACS_URL_LENGTH &&
        strlen(provisioningCode) < CMS_MAX_ACS_PROVISIONING_CODE_LENGTH)
    {
#if defined(BRCM_BDK_BUILD)
        msgHdr->dst = EID_EPON_HAL_THREAD;
#else
        msgHdr->dst = EID_SSK;
#endif
        msgHdr->src = EID_EPON_APP;
        msgHdr->type = CMS_MSG_EPON_SET_ACS;
        msgHdr->flags_request = 1;
        msgHdr->dataLength = sizeof(EponSetAcsMsgBody);

        memcpy((U8 *)msgBody->acsURL, (U8 *)acsURL, strlen(acsURL));
        memcpy((U8 *)msgBody->acsProvisioningCode, (U8 *)provisioningCode,
               strlen(provisioningCode));
        msgBody->cwmpRetryMinimumWaitInterval = minWaitInterval;
        msgBody->cwmpRetryIntervalMultiplier = intervalMultiplier;

        //set timeout to 500ms to avoid oam reply timeout.
        ret = cmsMsg_sendAndGetReplyWithTimeout(msgHandle, msgHdr, OAM_CFG_WAIT_TIME);
        if (ret != CMSRET_SUCCESS)
        {
            EponSdkError("Failed to send set EPON ACS msg, ret=%d", ret);
        }
    }
    else
    {
        ret = CMSRET_INVALID_PARAM_VALUE;
    }
    return ret;
}
#endif //DPOE_OAM_BUILD

int msgWrapperGetWanIntfConfig(char *ifName, UBOOL8 *isBridge,
                               UBOOL8 *isIPv4EnabledCur,
                               UBOOL8 *isIPv6EnabledCur)
{
    CmsRet ret = CMSRET_SUCCESS;

    char msgBuf[sizeof(CmsMsgHeader) + sizeof(EponWanIntfCfgMsgBody)] = {0};
    CmsMsgHeader *msgHdr = (CmsMsgHeader *)msgBuf;
    EponWanIntfCfgMsgBody *msgBody = (EponWanIntfCfgMsgBody *)(msgHdr + 1);

    CmsMsgHeader *reply = NULL;
    EponWanIntfCfgMsgBody *replyBody = NULL;

    EponSdkDebug("Entered===>");

#if defined(BRCM_BDK_BUILD)
    msgHdr->dst = EID_EPON_HAL_THREAD;
#else
    msgHdr->dst = EID_SSK;
#endif
    msgHdr->src = EID_EPON_APP;
    msgHdr->type = CMS_MSG_EPON_GET_WAN_CONFIG;
    msgHdr->flags_request = 1;
    msgHdr->dataLength = sizeof(EponWanIntfCfgMsgBody);
    cmsUtl_strlcpy(msgBody->ifName, ifName, sizeof(msgBody->ifName));

    // Attempt to send CMS response message & test result.
    ret = cmsMsg_sendAndGetReplyBufWithTimeout(msgHandle, msgHdr, &reply, OAM_CFG_WAIT_TIME);
    if (ret == CMSRET_SUCCESS)
    {
        if (reply->dataLength < sizeof(EponWanIntfCfgMsgBody))
        {
            EponSdkError("reply dataLength %u too small", reply->dataLength);
            ret = CMSRET_INTERNAL_ERROR;
        }
        else
        {
            replyBody = (EponWanIntfCfgMsgBody *)(reply + 1);
            if (isBridge)
                *isBridge = (UBOOL8)replyBody->isBridge;
            if (isIPv4EnabledCur)
                *isIPv4EnabledCur = (UBOOL8)replyBody->IPv4Enable;
            if (isIPv6EnabledCur)
                *isIPv6EnabledCur = (UBOOL8)replyBody->IPv6Enable;
        }
        CMSMEM_FREE_BUF_AND_NULL_PTR(reply);
    }
    else
    {
        EponSdkError("Failed to send get wan intf config msg, ret=%d", ret);
    }
    return ret;
}

int msgWrapperSetWanIntfConfig(char *ifName, char *alias, UBOOL8 *isBridge, UBOOL8 *isIPv4Enabled,
                               UBOOL8 *isIPv6Enabled)
{
    CmsRet ret = CMSRET_SUCCESS;
    char msgBuf[sizeof(CmsMsgHeader) + sizeof(EponWanIntfCfgMsgBody)] = {0};
    CmsMsgHeader *msgHdr = (CmsMsgHeader *)msgBuf;
    EponWanIntfCfgMsgBody *msgBody = (EponWanIntfCfgMsgBody *)(msgHdr + 1);

    EponSdkDebug(
        "Entered===>, ifName:%s, alias:%s, isBridge:%d, isIPv4Enabled:%d, isIPv6Enabled:%d ",
        ifName, alias ? alias : "Null", isBridge ? *isBridge : -1,
        isIPv4Enabled ? *isIPv4Enabled : -1, isIPv6Enabled ? *isIPv6Enabled : -1);

#if defined(BRCM_BDK_BUILD)
    msgHdr->dst = EID_EPON_HAL_THREAD;
#else
    msgHdr->dst = EID_SSK;
#endif
    msgHdr->src = EID_EPON_APP;
    msgHdr->type = CMS_MSG_EPON_SET_WAN_CONFIG;
    msgHdr->flags_request = 1;
    msgHdr->dataLength = sizeof(EponWanIntfCfgMsgBody);

    cmsUtl_strlcpy(msgBody->ifName, ifName, sizeof(msgBody->ifName));
    if (!IS_EMPTY_STRING(alias))
    {
        cmsUtl_strlcpy(msgBody->alias, alias, sizeof(msgBody->alias));
    }
    else
    {
        msgBody->alias[0] = '\0';
    }

    msgBody->isBridge = isBridge ? (int)*isBridge : -1;
    msgBody->IPv4Enable = isIPv4Enabled ? (int)*isIPv4Enabled : -1;
    msgBody->IPv6Enable = isIPv6Enabled ? (int)*isIPv6Enabled : -1;

    // Attempt to send CMS response message & test result.
    // The SetWanIntfConfig may be very time-consuming in Link Reset path, so set a bit big timeout time.
    ret = cmsMsg_sendAndGetReplyWithTimeout(msgHandle, msgHdr, 6 * OAM_CFG_WAIT_TIME);
    if (ret != CMSRET_SUCCESS)
    {
        EponSdkError("Failed to send set wan intf config msg, ret=%d", ret);
    }
    return ret;
}
