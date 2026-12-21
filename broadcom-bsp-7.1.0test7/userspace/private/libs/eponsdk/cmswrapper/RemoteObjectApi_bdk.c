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
#include "bcm_boardutils.h"
#include "bcm_boarddriverctl.h"
#include "user_api.h"
#include "rut_util.h"
#include "bcm_tc.h"

int dmWrapperInitLoggingFromConfig(UBOOL8 useConfiguredLogLevel)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponappCfgObject *obj = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;

    if ((ret = cmsLck_acquireLockWithTimeout(EPONAPP_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
    {
        EponSdkError("could not get lock, ret=%d", ret);
        cmsLck_dumpInfo();
        return ret;
    }

    memset(&iidStack, 0, sizeof(iidStack));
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
    CmsRet ret = CMSRET_SUCCESS;
    char buff[128] = {0};

    EponSdkDebug("Entered===>\n\r");

    memset(buff, 0, sizeof(buff));
    if (bcmUtl_getManufacturer(buff, sizeof(buff)) == BCMRET_SUCCESS)
    {
        cmsUtl_strlcpy((char *)devInfo->vendorName, buff, sizeof(devInfo->vendorName));
    }
    else
    {
        EponSdkError("bcmUtl_GetManufacturer failed!\n\r");
    }

    memset(buff, 0, sizeof(buff));
    ret = devCtl_boardIoctl(BOARD_IOCTL_GET_ID, 0, buff, sizeof(buff), 0, NULL);
    if (ret == CMSRET_SUCCESS)
    {
        cmsUtl_strlcpy((char *)devInfo->modelName, buff, sizeof(devInfo->modelName));
    }
    else
    {
        EponSdkError("GetModelName/boardId failed! ret=%d\n\r", ret);
    }

    memset(buff, 0, sizeof(buff));
    if (bcmUtl_getSerialNumber(buff, sizeof(buff)) == BCMRET_SUCCESS)
    {
        cmsUtl_strlcpy((char *)devInfo->dpoeVendor, buff, sizeof(devInfo->dpoeVendor));
    }
    else
    {
        EponSdkError("bcmUtl_getSerialNumber failed!\n\r");
    }

    memset(buff, 0, sizeof(buff));
    if (bcmUtl_getHardwareVersion(buff, sizeof(buff)) == BCMRET_SUCCESS)
    {
        cmsUtl_strlcpy((char *)devInfo->devHwVer, buff, sizeof(devInfo->devHwVer));
    }
    else
    {
        EponSdkError("bcmUtl_getHardwareVersion failed!\n\r");
    }

    memset(buff, 0, sizeof(buff));
    if (bcmUtl_getSoftwareVersion(buff, sizeof(buff)) == BCMRET_SUCCESS)
    {
        cmsUtl_strlcpy((char *)devInfo->devSwVer, buff, sizeof(devInfo->devSwVer));
    }
    else
    {
        EponSdkError("bcmUtl_getSoftwareVersion failed!\n\r");
    }

    return ret;
}

int dmWrapperWanFilterEntryConfig(UINT32 val)
{
    CmsRet ret = CMSRET_SUCCESS;
    int rc= 0;
    bdmf_object_handle port_obj = 0;
    rdpa_filter_ctrl_t filter_ctrl;
    bdmf_object_handle system_obj = 0;
    rdpa_cpu_tc udef_tc_val = 0;

    rc = rdpa_port_get(EponGetEponRealIfName(), &port_obj);
    if (rc)
    {
        EponSdkError("%s %s Failed to get RDPA Port object rc(%d)\n",
            __FILE__, __FUNCTION__, rc);
        goto Exit;
    }

    memset(&filter_ctrl, 0, sizeof(rdpa_filter_ctrl_t));
    filter_ctrl.enabled = 1;
    filter_ctrl.action = rdpa_forward_action_host;

    rc = rdpa_port_ingress_filter_set(port_obj, RDPA_FILTER_ETYPE_802_1X, &filter_ctrl);
    if (rc)
    {
        EponSdkError("Failed to set ingress filter on port %s rc(%d)\n",
            EponGetEponRealIfName(), rc);
        goto Exit;
    }

    rc = rdpa_system_get(&system_obj);
    if (rc)
    {
        EponSdkError("%s %s Failed to get RDPA System object rc(%d)\n",
            __FILE__, __FUNCTION__, rc);
        goto Exit;
    }

    /* to match high priority tc for cpu/index=host object TC=4 */
    rc = rdpa_system_high_prio_tc_threshold_get(system_obj, &udef_tc_val);
    if (rc)
    {
        EponSdkError("Failed to get RDPA System trap reason\n");
        goto Exit;
    }
    udef_tc_val += 1;
    rc = rdpa_system_cpu_reason_to_tc_set(system_obj, rdpa_cpu_rx_reason_etype_802_1x,
        udef_tc_val);
    if (rc)
    {
        EponSdkError("Failed to set RDPA System trap reason\n");
        goto Exit;
    }

Exit:
    if (port_obj)
        bdmf_put(port_obj);

    if (system_obj)
        bdmf_put(system_obj);

    ret = rc?CMSRET_INTERNAL_ERROR:CMSRET_SUCCESS;

    return ret;
}

int dmWrapperGetQueueScheme(UINT32 *pOwner, UINT32 *pMap)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponSdkDebug("Entered===>\n\r");

    *pOwner = TMCTL_OWNER_BH;
#if defined(CONFIG_BCM963158)
    /* 63158 support Q7P7 only */
    *pMap = QID_PRIO_MAP_Q7P7;
#else
    *pMap = QID_PRIO_MAP_Q0P7;
#endif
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
int dmWrapperSetSnoopingMcastInterfaces(const char *snoopingIfs, const char *srcIfs)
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
