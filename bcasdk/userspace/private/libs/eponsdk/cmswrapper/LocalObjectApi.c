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

static void read_mdm_hexstr_2_hex(char *hexStr, U8 *dst, U8 maxLen)
{
    char *binBufPtr = NULL;
    UINT32 binBufLen;
    CmsRet cmsResult = CMSRET_SUCCESS;

    if (hexStr == NULL)
    {
        EponSdkPrint("NULL str\n");
        return;
    }

    cmsResult = cmsUtl_hexStringToBinaryBuf(hexStr, (UINT8 **)&binBufPtr, &binBufLen);
    if (cmsResult != CMSRET_SUCCESS)
    {
        EponSdkError("Could not convert HEXBINARY data from string, cmsResult = %d", cmsResult);
    }
    else
    {
        // Test for NULL entry.
        EponSdkPrint("get len %d\n", binBufLen);
        if (binBufLen != 0)
        {
            memcpy(dst, binBufPtr, (binBufLen > maxLen) ? maxLen : binBufLen);
        }

        if (binBufPtr)
        {
            CMSMEM_FREE_BUF_AND_NULL_PTR(binBufPtr);
        }
    }
}

static void write_mdm_hex_2_hexstr(char **hexStr, U8 *src, U8 maxLen)
{
    char *str = NULL;
    CmsRet cmsResult = CMSRET_SUCCESS;

    if (*hexStr != NULL)
    {
        cmsMem_free(*hexStr);
    }

    *hexStr = cmsMem_alloc((maxLen * 2) + 1, ALLOC_SHARED_MEM | ALLOC_ZEROIZE);
    if (*hexStr == NULL)
    {
        EponSdkError("cmsMem_alloc failed\n");
        return;
    }
    cmsResult = cmsUtl_binaryBufToHexString(src, maxLen, &str);
    if (cmsResult != CMSRET_SUCCESS)
    {
        EponSdkError("Could not convert HEXBINARY data to string, cmsResult = %d", cmsResult);
    }
    else
    {
        memcpy(*hexStr, str, maxLen * 2);
        CMSMEM_FREE_BUF_AND_NULL_PTR(str);
    }
}

int dmWrapperFillDevInfoFromLocalObj(EponDevInfo *devInfo)
{
    EponObject *obj = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;
    UBOOL8 gotLock = FALSE;

    /*
     * Very bad if we fill error devInfo.  Keep looping until
     * we get the lock.
     */
    while (!gotLock)
    {
        ret = cmsLck_acquireZoneLockWithTimeout(EPON_LOCK_ZONE_ID, EPONAPP_LOCK_TIMEOUT);
        if (ret != CMSRET_SUCCESS)
        {
            EponSdkError("Could not get lock(%d), sleep 1 and try again...", ret);
            sleep(1);
        }
        else
        {
            gotLock = TRUE;
        }
    }

    /* Get from EPON */
    memset(&iidStack, 0, sizeof(iidStack));
    if ((ret = cmsObj_get(MDMOID_EPON, &iidStack, 0, (void **)&obj)) != CMSRET_SUCCESS)
    {
        EponSdkError("get of MDMOID_EPON object failed, ret=%d", ret);
        cmsLck_releaseZoneLock(EPON_LOCK_ZONE_ID);
        return ret;
    }

    if (obj->authenticationId != NULL)
    {
        strlcpy((char *)devInfo->ctcAuthId, obj->authenticationId, sizeof(devInfo->ctcAuthId));
    }

    if (obj->authenticationPassword != NULL)
    {
        strlcpy((char *)devInfo->ctcAuthPass, obj->authenticationPassword, sizeof(devInfo->ctcAuthPass));
    }

    if (obj->dpoeFileName != NULL)
    {
        strlcpy((char *)devInfo->dpoeFileName, obj->dpoeFileName, sizeof(devInfo->dpoeFileName));
    }

    devInfo->numLinks = obj->maxLinkNum;
    if (obj->oamSelection != 0)
    {
        devInfo->oamsel = obj->oamSelection;
    }
    else
    { // default oam mode is based on profile
#ifdef DPOE_OAM_BUILD
        devInfo->oamsel = OAM_DPOE_SUPPORT;
#else
        devInfo->oamsel = OAM_CTC_SUPPORT;
#endif
    }
    devInfo->schMode = obj->eponSchMode;
    devInfo->idleTimeOffset = obj->eponIdleTimeOffset;
    devInfo->imageCrc = obj->imageCrc;
    devInfo->imageCrcBeforeCommit = obj->imageCrcBeforeCommit;
    devInfo->txLaserPowerOff = obj->eponTxLaserPowerOff;

    devInfo->txPowerTimeValidAfterReboot = obj->eponTxPowerTimeValidAfterReboot;
    if (obj->eponTxPowerTimeValidAfterReboot)
    {
        devInfo->txPowerDisableTime = obj->eponTxPowerDisableTime;
    }
    else
    {
        devInfo->txPowerDisableTime = 0;
    }
    devInfo->failSafe = obj->failSafe;

    read_mdm_hexstr_2_hex(obj->date, devInfo->date, DateInfoLen);
    read_mdm_hexstr_2_hex(obj->dpoeMfgTime, devInfo->dpoeMfgTime, DpoeTimeVaryCtrlLen);

    if (obj->extendedId != NULL)
    {
        strlcpy((char *)devInfo->extendedId, obj->extendedId, sizeof(devInfo->extendedId));
    }

    cmsObj_free((void **)&obj);
    cmsLck_releaseZoneLock(EPON_LOCK_ZONE_ID);
    return ret;
}

int dmWrapperGetCucOnuCfgCnt(UINT32 *cucCfgCnt)
{
    EponObject *obj = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret;

    ret = cmsLck_acquireZoneLockWithTimeout(EPON_LOCK_ZONE_ID, EPONAPP_LOCK_TIMEOUT);
    if (ret != CMSRET_SUCCESS)
    {
        EponSdkError("Could not get EPON lock(%d)", ret);
        return ret;
    }

    if ((ret = cmsObj_get(MDMOID_EPON, &iidStack, 0, (void **)&obj)) != CMSRET_SUCCESS)
    {
        EponSdkError("get of MDMOID_EPON object failed, ret=%d", ret);
        cmsLck_releaseZoneLock(EPON_LOCK_ZONE_ID);
        return ret;
    }

    *cucCfgCnt = obj->cucCfgCnt;

    cmsObj_free((void **)&obj);
    cmsLck_releaseZoneLock(EPON_LOCK_ZONE_ID);
    return ret;
}

int dmWrapperSetCucOnuCfgCnt(UINT32 cucCfgCnt)
{
    EponObject *obj = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret;

    ret = cmsLck_acquireZoneLockWithTimeout(EPON_LOCK_ZONE_ID, EPONAPP_LOCK_TIMEOUT);
    if (ret != CMSRET_SUCCESS)
    {
        EponSdkError("Could not get EPON lock(%d)", ret);
        return ret;
    }

    if ((ret = cmsObj_get(MDMOID_EPON, &iidStack, 0, (void **)&obj)) != CMSRET_SUCCESS)
    {
        EponSdkError("get of MDMOID_IGD_DEVICE_INFO object failed, ret=%d", ret);
        cmsLck_releaseZoneLock(EPON_LOCK_ZONE_ID);
        return ret;
    }

    obj->cucCfgCnt = cucCfgCnt;

    ret = cmsObj_set(obj, &iidStack);
    if (ret != CMSRET_SUCCESS)
    {
        EponSdkError("set cms error (%d)\n", ret);
    }

    ret = cmsMgm_saveConfigToFlash();
    if (ret != CMSRET_SUCCESS)
    {
        EponSdkError("Could not save config to flash, ret=%d\n", ret);
    }

    cmsObj_free((void **)&obj);
    cmsLck_releaseZoneLock(EPON_LOCK_ZONE_ID);
    return ret;
}

int dmWrapperGetCtcAuthInfo(OamCtcAuthLoid *loid, OamCtcAuthPwd *password)
{
    EponObject *obj = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    ret = cmsLck_acquireZoneLockWithTimeout(EPON_LOCK_ZONE_ID, EPONAPP_LOCK_TIMEOUT);
    if (ret != CMSRET_SUCCESS)
    {
        EponSdkError("Could not get EPON lock(%d)", ret);
        return ret;
    }

    if ((ret = cmsObj_get(MDMOID_EPON, &iidStack, 0, (void **)&obj)) != CMSRET_SUCCESS)
    {
        EponSdkError("get of MDMOID_EPON object failed, ret=%d", ret);
        cmsLck_releaseZoneLock(EPON_LOCK_ZONE_ID);
        return ret;
    }

    memset(loid->loid, 0x00, MaxLoidLen);
    if (obj->authenticationId != NULL)
    {
        size_t srcLen = strlen(obj->authenticationId);
        if (srcLen > MaxLoidLen)
        {
            srcLen = MaxLoidLen;
        }
        memcpy(loid->loid, (U8 *)obj->authenticationId, srcLen);
    }

    memset(password->pwd, 0x00, MaxAuthPassLen);
    if (obj->authenticationPassword != NULL)
    {
        size_t srcLen = strlen(obj->authenticationPassword);
        if (srcLen > MaxAuthPassLen)
        {
            srcLen = MaxAuthPassLen;
        }
        memcpy(password->pwd, (U8 *)obj->authenticationPassword, srcLen);
    }

    cmsObj_free((void **)&obj);
    cmsLck_releaseZoneLock(EPON_LOCK_ZONE_ID);
    return ret;
}

int dmWrapperSaveImageCrcToMdm(U32 imageCrc)
{
    EponObject *obj = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    ret = cmsLck_acquireZoneLockWithTimeout(EPON_LOCK_ZONE_ID, EPONAPP_LOCK_TIMEOUT);
    if (ret != CMSRET_SUCCESS)
    {
        EponSdkError("Could not get EPON lock(%d)", ret);
        return ret;
    }

    if ((ret = cmsObj_get(MDMOID_EPON, &iidStack, 0, (void **)&obj)) != CMSRET_SUCCESS)
    {
        EponSdkError("get of MDMOID_EPON object failed, ret=%d", ret);
        cmsLck_releaseZoneLock(EPON_LOCK_ZONE_ID);
        return ret;
    }

    obj->imageCrc = imageCrc;

    ret = cmsObj_set(obj, &iidStack);
    if (ret != CMSRET_SUCCESS)
        EponSdkPrint("set cms error (%d)\n", ret);

    ret = cmsMgm_saveConfigToFlash();
    if (ret != CMSRET_SUCCESS)
    {
        EponSdkPrint("Could not save config to flash, ret=%d\n", ret);
    }

    cmsObj_free((void **)&obj);
    cmsLck_releaseZoneLock(EPON_LOCK_ZONE_ID);
    return ret;
}

int dmWrapperSaveImageCrcBeforeCommitToMdm(U32 imageCrcBeforeCommit)
{
    EponObject *obj = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    ret = cmsLck_acquireZoneLockWithTimeout(EPON_LOCK_ZONE_ID, EPONAPP_LOCK_TIMEOUT);
    if (ret != CMSRET_SUCCESS)
    {
        EponSdkError("Could not get EPON lock(%d)", ret);
        return ret;
    }

    if ((ret = cmsObj_get(MDMOID_EPON, &iidStack, 0, (void **)&obj)) != CMSRET_SUCCESS)
    {
        EponSdkError("get of MDMOID_EPON object failed, ret=%d", ret);
        cmsLck_releaseZoneLock(EPON_LOCK_ZONE_ID);
        return ret;
    }

    obj->imageCrcBeforeCommit = imageCrcBeforeCommit;

    ret = cmsObj_set(obj, &iidStack);
    if (ret != CMSRET_SUCCESS)
        EponSdkPrint("set cms error (%d)\n", ret);

    ret = cmsMgm_saveConfigToFlash();
    if (ret != CMSRET_SUCCESS)
    {
        EponSdkPrint("Could not save config to flash, ret=%d\n", ret);
    }

    cmsObj_free((void **)&obj);
    cmsLck_releaseZoneLock(EPON_LOCK_ZONE_ID);
    return ret;
}

int dmWrapperSaveDevInfoToMdm(EponDevInfo *pEponDevInfo)
{
    EponObject *obj = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    ret = cmsLck_acquireZoneLockWithTimeout(EPON_LOCK_ZONE_ID, EPONAPP_LOCK_TIMEOUT);
    if (ret != CMSRET_SUCCESS)
    {
        EponSdkError("Could not get EPON lock(%d)", ret);
        return ret;
    }

    if ((ret = cmsObj_get(MDMOID_EPON, &iidStack, 0, (void **)&obj)) != CMSRET_SUCCESS)
    {
        EponSdkError("get of MDMOID_EPON object failed, ret=%d", ret);
        cmsLck_releaseZoneLock(EPON_LOCK_ZONE_ID);
        return ret;
    }

    obj->maxLinkNum = pEponDevInfo->numLinks;
    obj->oamSelection = pEponDevInfo->oamsel;
    obj->eponSchMode = pEponDevInfo->schMode;
    obj->eponIdleTimeOffset = pEponDevInfo->idleTimeOffset;
    obj->eponTxLaserPowerOff = pEponDevInfo->txLaserPowerOff;
    obj->eponTxPowerTimeValidAfterReboot = pEponDevInfo->txPowerTimeValidAfterReboot;
    if (pEponDevInfo->txPowerTimeValidAfterReboot)
        obj->eponTxPowerDisableTime = pEponDevInfo->txPowerDisableTime;
    obj->failSafe = pEponDevInfo->failSafe;

    write_mdm_hex_2_hexstr(&obj->date, pEponDevInfo->date, DateInfoLen);
    write_mdm_hex_2_hexstr(&obj->dpoeMfgTime, pEponDevInfo->dpoeMfgTime, DpoeTimeVaryCtrlLen);

    if (strlen((char *)pEponDevInfo->dpoeFileName) != 0)
    {
        if (obj->dpoeFileName != NULL)
        {
            CMSMEM_FREE_BUF_AND_NULL_PTR(obj->dpoeFileName);
        }
        obj->dpoeFileName = cmsMem_alloc(DpoeFileNameLen, ALLOC_ZEROIZE);
        memcpy(obj->dpoeFileName, pEponDevInfo->dpoeFileName, DpoeFileNameLen);
    }

    if (strlen((char *)pEponDevInfo->ctcAuthId) != 0)
    {
        if (obj->authenticationId != NULL)
        {
            CMSMEM_FREE_BUF_AND_NULL_PTR(obj->authenticationId);
        }
        obj->authenticationId = cmsMem_alloc(EponDevCtcAuthIdLen, ALLOC_ZEROIZE);
        memcpy(obj->authenticationId, pEponDevInfo->ctcAuthId, EponDevCtcAuthIdLen);
    }

    if (strlen((char *)pEponDevInfo->ctcAuthPass) != 0)
    {
        if (obj->authenticationPassword != NULL)
        {
            CMSMEM_FREE_BUF_AND_NULL_PTR(obj->authenticationPassword);
        }
        obj->authenticationPassword = cmsMem_alloc(EponDevCtcAuthPassLen, ALLOC_ZEROIZE);
        memcpy(obj->authenticationPassword, pEponDevInfo->ctcAuthPass, EponDevCtcAuthPassLen);
    }

    if (strlen((char *)pEponDevInfo->extendedId) != 0)
    {
        if (obj->extendedId != NULL)
        {
            CMSMEM_FREE_BUF_AND_NULL_PTR(obj->extendedId);
        }
        obj->extendedId = cmsMem_alloc(EponDevExtendedIdLen, ALLOC_ZEROIZE);
        memcpy(obj->extendedId, pEponDevInfo->extendedId, EponDevExtendedIdLen);
    }

    ret = cmsObj_set(obj, &iidStack);
    if (ret != CMSRET_SUCCESS)
        EponSdkPrint("set cms error (%d)\n", ret);

    ret = cmsMgm_saveConfigToFlash();
    if (ret != CMSRET_SUCCESS)
    {
        EponSdkPrint("Could not save config to flash, ret=%d\n", ret);
    }

    cmsObj_free((void **)&obj);
    cmsLck_releaseZoneLock(EPON_LOCK_ZONE_ID);
    return ret;
}
