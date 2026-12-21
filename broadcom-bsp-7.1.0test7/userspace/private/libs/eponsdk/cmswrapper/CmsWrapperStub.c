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

int dmWrapperFillDevInfoFromLocalObj(EponDevInfo *devInfo)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponSdkError("%s:%d: Entered===>\n\r", __FUNCTION__, __LINE__);
    return ret;
}

int dmWrapperGetCucOnuCfgCnt(UINT32 *cucCfgCnt)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponSdkError("%s:%d: Entered===>\n\r", __FUNCTION__, __LINE__);
    return ret;
}

int dmWrapperSetCucOnuCfgCnt(UINT32 cucCfgCnt)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponSdkError("%s:%d: Entered===>\n\r", __FUNCTION__, __LINE__);
    return ret;
}

int dmWrapperGetCtcAuthInfo(OamCtcAuthLoid *loid, OamCtcAuthPwd *password)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponSdkError("%s:%d: Entered===>\n\r", __FUNCTION__, __LINE__);
    return ret;
}

int dmWrapperSaveImageCrcToMdm(U32 imageCrc)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponSdkError("%s:%d: Entered===>\n\r", __FUNCTION__, __LINE__);
    return ret;
}

int dmWrapperSaveImageCrcBeforeCommitToMdm(U32 imageCrcBeforeCommit)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponSdkError("%s:%d: Entered===>\n\r", __FUNCTION__, __LINE__);
    return ret;
}

int dmWrapperSaveDevInfoToMdm(EponDevInfo *pEponDevInfo)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponSdkError("%s:%d: Entered===>\n\r", __FUNCTION__, __LINE__);
    return ret;
}

//Remote Objects
int dmWrapperInitLoggingFromConfig(UBOOL8 useConfiguredLogLevel)
{
    CmsRet ret = CMSRET_SUCCESS;
    cmsLog_setLevel(LOG_LEVEL_DEBUG);
    cmsLog_setDestination(LOG_DEST_STDERR);
    return ret;
}
int dmWrapperFillDevInfoFromRemoteObj(EponDevInfo *devInfo)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponSdkError("%s:%d: Entered===>\n\r", __FUNCTION__, __LINE__);
    return ret;
}
int dmWrapperWanFilterEntryConfig(UINT32 val)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponSdkError("%s:%d: Entered===>\n\r", __FUNCTION__, __LINE__);
    return ret;
}

#ifdef DMP_TAENDPOINT_1
int dmWrapperGetVoiceCapMaxLineCount(UINT32 *maxLineCount)
{
    CmsRet ret = CMSRET_SUCCESS;
    *maxLineCount = 0;
    return ret;
}
int dmWrapperGetVoipPortAdminStatus(TkOnuEthPort port, UBOOL8 *isEnabled)
{
    CmsRet ret = CMSRET_SUCCESS;
    *isEnabled = FALSE;
    return ret;
}
int dmWrapperSetVoipPortAdminStatus(TkOnuEthPort port, UBOOL8 isEnable)
{
    CmsRet ret = CMSRET_SUCCESS;
    return ret;
}
#endif

int dmWrapperSetMcastFastLeaveAdminStatus(UBOOL8 igmpFastLeaveEnable)
{
    CmsRet ret = CMSRET_SUCCESS;
    return ret;
}
int dmWrapperSetMcastMaxGroups(UINT32 igmpMaxGroups)
{
    CmsRet ret = CMSRET_SUCCESS;
    return ret;
}

int dmWrapperSetMcastMaxGroupsPortList(char *tmpStr)
{
    CmsRet ret = CMSRET_SUCCESS;
    return ret;
}

int dmWrapperSetTrafficManagement(int owner)
{
    CmsRet ret = CMSRET_SUCCESS;
    return ret;
}

int msgWrapperGetWanIntfConfig(char *ifName, UBOOL8 *isBridge,
                               UBOOL8 *isIPv4EnabledCur,
                               UBOOL8 *isIPv6EnabledCur)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponSdkError("%s:%d: Entered===>\n\r", __FUNCTION__, __LINE__);
    return ret;
}

int msgWrapperSetWanIntfConfig(char *ifName, char *alias, UBOOL8 *isBridge,
                               UBOOL8 *isIPv4Enabled,
                               UBOOL8 *isIPv6Enabled)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponSdkError("%s:%d: Entered===>\n\r", __FUNCTION__, __LINE__);
    return ret;
}

int msgWrapperSendBootCompleteMsg(void)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponSdkError("%s:%d: Entered===>\n\r", __FUNCTION__, __LINE__);
    return ret;
}

int msgWrapperSetLoopDetect(int msgType, U32 port, U32 body)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponSdkError("%s:%d: Entered===>\n\r", __FUNCTION__, __LINE__);
    return ret;
}

int msgWrapperSendLinkStatusEvent(LinkIndex link, UBOOL8 inService,
                                  const char *addtionalData,
                                  U32 addtionalDataLen)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponSdkError("%s:%d: Entered===>\n\r", __FUNCTION__, __LINE__);
    return ret;
}
int msgWrapperStartLoopDetect(void)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponSdkError("%s:%d: Entered===>\n\r", __FUNCTION__, __LINE__);
    return ret;
}

int msgWrapperReceiveAndProcessCmsMsgs(void)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponSdkError("%s:%d: Entered===>\n\r", __FUNCTION__, __LINE__);
    return ret;
}

#if defined(DPOE_OAM_BUILD)
int msgWrapperSetEponAcsConfig(const char *acsURL, const char *provisioningCode,
                               U32 minWaitInterval, U32 intervalMultiplier)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponSdkError("%s:%d: Entered===>\n\r", __FUNCTION__, __LINE__);
    return ret;
}

#endif // DPOE_OAM_BUILD

#if defined(DPOE_OAM_BUILD)
CmsRet dmDpoe_initDataModel(EponDevInfo *devInfo)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponSdkDebug("%s:%d: Entered===>\n\r", __FUNCTION__, __LINE__);
    return ret;
}

CmsRet dmDpoe_LinkDbUpdate(UINT8 linkNum)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponSdkDebug("%s:%d: Entered===>\n\r", __FUNCTION__, __LINE__);
    return ret;
}

#endif
