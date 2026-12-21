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
#include "tmctl_defs.h"
#include "Mcast.h"
#include "rut_tmctl_wrap.h"
#include "mdm.h"

int dmWrapperInitLoggingFromConfig(UBOOL8 useConfiguredLogLevel)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponappCfgObject *obj;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;

    if ((ret = cmsLck_acquireLockWithTimeout(EPONAPP_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
    {
        EponSdkError("failed to get lock, ret=%d", ret);
        return ret;
    }

    if ((ret = cmsObj_get(MDMOID_EPONAPP_CFG, &iidStack, 0, (void **)&obj)) != CMSRET_SUCCESS)
    {
        EponSdkError("get of EPONAPP_CFG object failed, ret=%d", ret);
    }
    else
    {
        if (useConfiguredLogLevel)
        {
            cmsLog_setLevel(cmsUtl_logLevelStringToEnum(obj->loggingLevel));
        }
        cmsLog_setDestination(cmsUtl_logDestinationStringToEnum(obj->loggingDestination));
        cmsObj_free((void **)&obj);
    }

    cmsLck_releaseLock();
    return ret;
}

int dmWrapperFillDevInfoFromRemoteObj(EponDevInfo *devInfo)
{
#ifdef DMP_BASELINE_1
    IGDDeviceInfoObject *infoObj = NULL;
#endif

#ifdef DMP_DEVICE2_BASELINE_2
    Dev2DeviceInfoObject *infoObj = NULL;
#endif

    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    MdmObjectId deviceInfoOid = 0;
    CmsRet ret = CMSRET_SUCCESS;

    if ((ret = cmsLck_acquireLock()) != CMSRET_SUCCESS)
    {
        EponSdkError("failed to get lock, ret=%d", ret);
        return ret;
    }
#ifdef DMP_BASELINE_1
    deviceInfoOid = MDMOID_IGD_DEVICE_INFO;
#endif

#ifdef DMP_DEVICE2_BASELINE_2
    deviceInfoOid = MDMOID_DEV2_DEVICE_INFO;
#endif

    /* Get from DEVICE INFO */
    if ((ret = cmsObj_get(deviceInfoOid, &iidStack, 0, (void **)&infoObj)) != CMSRET_SUCCESS)
    {
        EponSdkError("get of MDMOID_XXX_DEVICE_INFO object failed, ret=%d", ret);
        cmsLck_releaseLock();
        return ret;
    }

    if (infoObj->manufacturer != NULL)
    {
        cmsUtl_strlcpy((char *)devInfo->vendorName, infoObj->manufacturer, sizeof(devInfo->vendorName));
    }

    if (infoObj->modelName != NULL)
    {
        cmsUtl_strlcpy((char *)devInfo->modelName, infoObj->modelName, sizeof(devInfo->modelName));
    }

    if (infoObj->serialNumber != NULL)
    {
        cmsUtl_strlcpy((char *)devInfo->dpoeVendor, infoObj->serialNumber, sizeof(devInfo->dpoeVendor));
    }

    if (infoObj->hardwareVersion != NULL)
    {
        cmsUtl_strlcpy((char *)devInfo->devHwVer, infoObj->hardwareVersion, sizeof(devInfo->devHwVer));
    }

    if (infoObj->softwareVersion != NULL)
    {
        cmsUtl_strlcpy((char *)devInfo->devSwVer, infoObj->softwareVersion, sizeof(devInfo->devSwVer));
    }

    cmsObj_free((void **)&infoObj);
    cmsLck_releaseLock();

    return ret;
}

int dmWrapperWanFilterEntryConfig(UINT32 val)
{
    /* TR-181 no longer supported in CMS build */
    return CMSRET_SUCCESS;
}

int dmWrapperGetQueueScheme(UINT32 *pOwner, UINT32 *pMap)
{
    CmsRet ret = CMSRET_SUCCESS;

    ret = rut_tmctl_getQueueScheme(pOwner, pMap);
    if (ret != CMSRET_SUCCESS)
    {
        *pOwner = TMCTL_OWNER_FE;
        *pMap = QID_PRIO_MAP_Q7P7;
    }
    return ret;
}

#ifdef DMP_TAENDPOINT_1
int dmWrapperGetVoiceCapMaxLineCount(UINT32 *maxLineCount)
{
    CmsRet ret = CMSRET_SUCCESS;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    VoiceCapObject *voiceCapObj;

    if ((ret = cmsLck_acquireLockWithTimeout(50000)) != CMSRET_SUCCESS)
    {
        EponSdkError("could not acquire lock, ret=%d", ret);
        return ret;
    }

    if ((ret = cmsObj_getNext(MDMOID_VOICE_CAP, &iidStack, (void **)&voiceCapObj)) !=
        CMSRET_SUCCESS)
    {
        EponSdkError("could not get  MDMOID_VOICE_CAP, ret=%d", ret);
        cmsLck_releaseLock();
        return ret;
    }

    *maxLineCount = voiceCapObj->maxLineCount;
    EponSdkDebug("maxLineCount: %d\n", *maxLineCount);

    cmsObj_free((void **)&voiceCapObj);
    cmsLck_releaseLock();
    return ret;
}

int dmWrapperGetVoipPortAdminStatus(TkOnuEthPort port, UBOOL8 *isEnabled)
{
    CmsRet ret = CMSRET_SUCCESS;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
#ifdef DMP_VOICE_SERVICE_1
    VoiceLineObject *voiceLineObj;

    EponSdkDebug("port:%d", port);

    PUSH_INSTANCE_ID(&iidStack, 1);
    PUSH_INSTANCE_ID(&iidStack, 1);
    PUSH_INSTANCE_ID(&iidStack, port);
    if ((ret = cmsObj_get(MDMOID_VOICE_LINE, &iidStack, 0, (void **)&voiceLineObj)) !=
        CMSRET_SUCCESS)
    {
        EponSdkError("could not get  MDMOID_VOICE_LINE, ret=%d", ret);
        return ret;
    }

    EponSdkDebug("enable:%s", voiceLineObj->enable);

    *isEnabled = strcmp(voiceLineObj->enable, MDMVS_ENABLED) ? (UBOOL8)0 : (UBOOL8)1;

    cmsObj_free((void **)&voiceLineObj);
#else
    InstanceIdStack searchIidStack = EMPTY_INSTANCE_ID_STACK;
    void *obj;

    EponSdkDebug("port:%d", port);

    if ((ret = cmsObj_getNext(MDMOID_VOICE, &iidStack, (void **)&obj)) != CMSRET_SUCCESS)
    {
        EponSdkError("could not get MDMOID_VOICE, ret=%d", ret);
        return ret;
    }
    cmsObj_free(&obj);

    for (int i = port; i >= 0; i--)
    {
        ret = cmsObj_getNextInSubTreeFlags(MDMOID_SIP_CLIENT, &iidStack, &searchIidStack,
                                           OGF_NO_VALUE_UPDATE, (void **)&obj);
        if (ret == CMSRET_SUCCESS)
        {
            cmsObj_free((void **)&obj);
        }
        else
        {
            break;
        }
    }

    if (ret != CMSRET_SUCCESS)
    {
        EponSdkError("could not get MDMOID_SIP_CLIENT, ret=%d", ret);
        return ret;
    }

    cmsObj_get(MDMOID_SIP_CLIENT, &searchIidStack, OGF_NO_VALUE_UPDATE, (void **)&obj);

    EponSdkDebug("enable:%s", ((SipClientObject *)obj)->enable ? "enabled" : "disabled");

    *isEnabled = ((SipClientObject *)obj)->enable ? (UBOOL8)0 : (UBOOL8)1;

    cmsObj_free((void **)&obj);
#endif /* DMP_VOICE_SERVICE_1 */
    return ret;
}

int dmWrapperSetVoipPortAdminStatus(TkOnuEthPort port, UBOOL8 isEnable)
{
    CmsRet ret = CMSRET_SUCCESS;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
#ifdef DMP_VOICE_SERVICE_1
    VoiceLineObject *voiceLineObj;

    PUSH_INSTANCE_ID(&iidStack, 1);
    PUSH_INSTANCE_ID(&iidStack, 1);
    PUSH_INSTANCE_ID(&iidStack, port);
    if ((ret = cmsObj_get(MDMOID_VOICE_LINE, &iidStack, 0, (void **)&voiceLineObj)) !=
        CMSRET_SUCCESS)
    {
        EponSdkError("could not get  MDMOID_VOICE_LINE, ret=%d", ret);
        return ret;
    }

    CMSMEM_REPLACE_STRING(voiceLineObj->enable, isEnable ? MDMVS_ENABLED : MDMVS_DISABLED);
    cmsObj_set(voiceLineObj, &iidStack);
    cmsObj_free((void **)&voiceLineObj);
#else
    InstanceIdStack searchIidStack = EMPTY_INSTANCE_ID_STACK;
    void *obj;

    if ((ret = cmsObj_getNext(MDMOID_VOICE, &iidStack, (void **)&obj)) != CMSRET_SUCCESS)
    {
        EponSdkError("could not get MDMOID_VOICE, ret=%d", ret);
        return ret;
    }
    cmsObj_free(&obj);

    for (int i = port; i >= 0; i--)
    {
        ret = cmsObj_getNextInSubTreeFlags(MDMOID_SIP_CLIENT, &iidStack, &searchIidStack,
                                           OGF_NO_VALUE_UPDATE, (void **)&obj);
        if (ret == CMSRET_SUCCESS)
        {
            cmsObj_free((void **)&obj);
        }
        else
        {
            break;
        }
    }

    if (ret != CMSRET_SUCCESS)
    {
        EponSdkError("could not get MDMOID_SIP_CLIENT, ret=%d", ret);
        return ret;
    }

    cmsObj_get(MDMOID_SIP_CLIENT, &searchIidStack, OGF_NO_VALUE_UPDATE, (void **)&obj);

    EponSdkDebug("enable:%s", ((SipClientObject *)obj)->enable ? "enabled" : "disabled");

    ((SipClientObject *)obj)->enable = isEnable;
    cmsObj_set(obj, &searchIidStack);

    cmsObj_free((void **)&obj);
#endif // DMP_VOICE_SERVICE_1
    return ret;
}
#endif

int dmWrapperSetMcastFastLeaveAdminStatus(UBOOL8 igmpFastLeaveEnable)
{
#if defined(DMP_X_BROADCOM_COM_IGMP_1) || defined(DMP_X_BROADCOM_COM_MLD_1)
    CmsRet ret = CMSRET_SUCCESS;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
#endif
#ifdef DMP_X_BROADCOM_COM_MLD_1
    MldCfgObject *mldObj = NULL;
#endif
#ifdef DMP_X_BROADCOM_COM_IGMP_1
    IgmpCfgObject *igmpObj = NULL;

    if ((ret = cmsLck_acquireLockWithTimeout(5000)) != CMSRET_SUCCESS)
    {
        EponSdkError("could not acquire lock oam , ret=%d", ret);
        return ret;
    }

    if ((ret = cmsObj_get(MDMOID_IGMP_CFG, &iidStack, 0, (void **)&igmpObj)) != CMSRET_SUCCESS)
    {
        EponSdkError("Failed to get igmpObj, ret=%d", ret);
        cmsLck_releaseLock();
        return ret;
    }

    igmpObj->igmpFastLeaveEnable = igmpFastLeaveEnable;
    cmsObj_set(igmpObj, &iidStack);

    cmsObj_free((void **)&igmpObj);
    cmsLck_releaseLock();
#endif

#ifdef DMP_X_BROADCOM_COM_MLD_1
    if ((ret = cmsLck_acquireLockWithTimeout(5000)) != CMSRET_SUCCESS)
    {
        EponSdkError("could not acquire lock oam , ret=%d", ret);
        return ret;
    }

    if ((ret = cmsObj_get(MDMOID_MLD_CFG, &iidStack, 0, (void **)&mldObj)) != CMSRET_SUCCESS)
    {
        EponSdkError("Failed to get mldObj, ret=%d", ret);
        cmsLck_releaseLock();
        return ret;
    }

    mldObj->mldFastLeaveEnable = igmpFastLeaveEnable;
    cmsObj_set(mldObj, &iidStack);

    cmsObj_free((void **)&mldObj);
    cmsLck_releaseLock();
#endif
    EponSdkNotice("fast leave state %d \n", igmpFastLeaveEnable);

    return CMSRET_SUCCESS;
}

int dmWrapperSetMcastMaxGroups(UINT32 igmpMaxGroups)
{
#if (defined(DMP_X_BROADCOM_COM_IGMP_1) || defined(DMP_X_BROADCOM_COM_MLD_1))
    CmsRet ret = CMSRET_SUCCESS;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
#endif

#ifdef DMP_X_BROADCOM_COM_MLD_1
    MldCfgObject *mldObj = NULL;
#endif

#ifdef DMP_X_BROADCOM_COM_IGMP_1
    IgmpCfgObject *igmpObj = NULL;

    if ((ret = cmsLck_acquireLockWithTimeout(5000)) != CMSRET_SUCCESS)
    {
        EponSdkError("could not acquire lock oam , ret=%d", ret);
        return ret;
    }

    if ((ret = cmsObj_get(MDMOID_IGMP_CFG, &iidStack, 0, (void **)&igmpObj)) != CMSRET_SUCCESS)
    {
        EponSdkError("Failed to get igmpObj, ret=%d", ret);
        cmsLck_releaseLock();
        return ret;
    }

    igmpObj->igmpMaxGroups = igmpMaxGroups;
    cmsObj_set(igmpObj, &iidStack);
    cmsObj_free((void **)&igmpObj);
    cmsLck_releaseLock();
#endif

#ifdef DMP_X_BROADCOM_COM_MLD_1
    if ((ret = cmsLck_acquireLockWithTimeout(5000)) != CMSRET_SUCCESS)
    {
        EponSdkError("could not acquire lock oam , ret=%d", ret);
        return ret;
    }

    if ((ret = cmsObj_get(MDMOID_MLD_CFG, &iidStack, 0, (void **)&mldObj)) != CMSRET_SUCCESS)
    {
        EponSdkError("Failed to get mldObj, ret=%d", ret);
        cmsLck_releaseLock();
        return ret;
    }

    mldObj->mldMaxGroups = igmpMaxGroups;
    cmsObj_set(mldObj, &iidStack);
    cmsObj_free((void **)&mldObj);
    cmsLck_releaseLock();

#endif
    return 0;
}

int dmWrapperSetSnoopingMcastInterfaces(const char *snoopingIfs, const char *srcIfs)
{
#if (defined(DMP_X_BROADCOM_COM_IGMP_1) || defined(DMP_X_BROADCOM_COM_MLD_1))
    CmsRet ret = CMSRET_SUCCESS;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
#endif

#ifdef DMP_X_BROADCOM_COM_MLD_1
    MldCfgObject *mldObj = NULL;
#endif

#ifdef DMP_X_BROADCOM_COM_IGMP_1
    IgmpCfgObject *igmpObj = NULL;

    if ((ret = cmsLck_acquireLockWithTimeout(5000)) != CMSRET_SUCCESS)
    {
        EponSdkError("could not acquire lock oam , ret=%d", ret);
        return ret;
    }

    if ((ret = cmsObj_get(MDMOID_IGMP_CFG, &iidStack, 0, (void **)&igmpObj)) != CMSRET_SUCCESS)
    {
        EponSdkError("Failed to get igmpObj, ret=%d", ret);
        cmsLck_releaseLock();
        return ret;
    }

    CMSMEM_REPLACE_STRING_FLAGS(igmpObj->igmpBridgeIfNames, snoopingIfs, mdmLibCtx.allocFlags);
    CMSMEM_REPLACE_STRING_FLAGS(igmpObj->igmpMcastIfNames, srcIfs, mdmLibCtx.allocFlags);
    cmsObj_set(igmpObj, &iidStack);
    cmsObj_free((void **)&igmpObj);
    cmsLck_releaseLock();
#endif

#ifdef DMP_X_BROADCOM_COM_MLD_1
    if ((ret = cmsLck_acquireLockWithTimeout(5000)) != CMSRET_SUCCESS)
    {
        EponSdkError("could not acquire lock oam , ret=%d", ret);
        return ret;
    }

    if ((ret = cmsObj_get(MDMOID_MLD_CFG, &iidStack, 0, (void **)&mldObj)) != CMSRET_SUCCESS)
    {
        EponSdkError("Failed to get mldObj, ret=%d", ret);
        cmsLck_releaseLock();
        return ret;
    }
    CMSMEM_REPLACE_STRING_FLAGS(mldObj->mldBridgeIfNames, snoopingIfs, mdmLibCtx.allocFlags);
    CMSMEM_REPLACE_STRING_FLAGS(mldObj->mldMcastIfNames, srcIfs, mdmLibCtx.allocFlags);
    cmsObj_set(mldObj, &iidStack);
    cmsObj_free((void **)&mldObj);
    cmsLck_releaseLock();
#endif
    return 0;
}

int dmWrapperSetMcastMaxGroupsPortList(char *tmpStr)
{
    CmsRet ret = CMSRET_SUCCESS;
    McastCfgObject *mcastObj = NULL;

#if defined(DMP_X_BROADCOM_COM_MCAST_1) && (defined(DMP_X_BROADCOM_COM_IGMP_1) || defined(DMP_X_BROADCOM_COM_MLD_1))
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;

    if ((ret = cmsLck_acquireLockWithTimeout(5000)) != CMSRET_SUCCESS)
    {
        EponSdkError("could not acquire lock oam , ret=%d", ret);
        return ret;
    }

    ret = cmsObj_get(MDMOID_MCAST_CFG, &iidStack, 0, (void **)&mcastObj);
    if (ret != CMSRET_SUCCESS)
    {
        EponSdkError("could not get mcastCfgObject, ret=%d", ret);
        goto exit;
    }

    CMSMEM_FREE_BUF_AND_NULL_PTR(mcastObj->mcastMaxGroupsPortList);

    mcastObj->mcastMaxGroupsPortList = cmsMem_alloc(MAX_MC_GROUP_PORT_LIST_STR_LEN, ALLOC_ZEROIZE);
    if (strlen(tmpStr) != 0)
    {   /* Copy all string except last ',' */
        int len;

        cmsUtl_strlcpy(mcastObj->mcastMaxGroupsPortList, tmpStr, MAX_MC_GROUP_PORT_LIST_STR_LEN);
        len = strlen(mcastObj->mcastMaxGroupsPortList);
        if (mcastObj->mcastMaxGroupsPortList[len - 1] == ',')
        {
            mcastObj->mcastMaxGroupsPortList[len - 1] = '\0';
        }
    }
    else
    {
        sprintf(mcastObj->mcastMaxGroupsPortList, " ");
    }

    ret = cmsObj_set(mcastObj, &iidStack);
    if (ret)
    {
        EponSdkError("could not get mcastCfgObject, ret=%d", ret);
    }

exit:
#endif

    if (mcastObj)
        cmsObj_free((void **)&mcastObj);
    cmsLck_releaseLock();
    return ret;
}

int dmWrapperSetTrafficManagement(int owner)
{
    BCMTrafficManagementObject *tmObj = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    if ((ret = cmsLck_acquireLockWithTimeout(5 * MSECS_IN_SEC)) == CMSRET_SUCCESS)
    {
        INIT_INSTANCE_ID_STACK(&iidStack);
        if ((ret = cmsObj_get(MDMOID_BCM_TRAFFIC_MANAGEMENT, &iidStack, 0, (void *)&tmObj)) ==
            CMSRET_SUCCESS)
        {
            tmObj->owner = owner;
            cmsObj_set(tmObj, &iidStack);
            cmsObj_free((void **)&tmObj);
        }

        cmsLck_releaseLock();
    }
    else
    {
        EponSdkNotice("cmsLck_acquireLockWithTimeout failed ret: %d", ret);
    }

    return ret;
}
