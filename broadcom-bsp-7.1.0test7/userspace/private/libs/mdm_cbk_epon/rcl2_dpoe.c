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

#ifdef DMP_X_BROADCOM_COM_DPOE_1
#include "sysutil.h"
#include "rcl.h"
#include "cms_log.h"

CmsRet rcl_dPoEObject( _DPoEObject *newObj,
                const _DPoEObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam,
                CmsRet *errorCode)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
	return CMSRET_SUCCESS;
}


CmsRet rcl_dPoEOnuRebootReadyObject( _DPoEOnuRebootReadyObject *newObj,
                const _DPoEOnuRebootReadyObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam,
                CmsRet *errorCode)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
    return CMSRET_SUCCESS;
}

CmsRet rcl_dPoEEponModeObject( _DPoEEponModeObject *newObj,
                const _DPoEEponModeObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam,
                CmsRet *errorCode)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
    return CMSRET_SUCCESS;
}                

CmsRet rcl_dPoEDynamicMacSettingObject( _DPoEDynamicMacSettingObject *newObj,
                const _DPoEDynamicMacSettingObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam,
                CmsRet *errorCode)

{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
    return CMSRET_SUCCESS;
}

CmsRet rcl_dPoEDynamicMacTableObject( _DPoEDynamicMacTableObject *newObj,
                const _DPoEDynamicMacTableObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam,
                CmsRet *errorCode)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
    return CMSRET_SUCCESS;
}                

CmsRet rcl_dPoEStaticMacTableObject( _DPoEStaticMacTableObject *newObj,
                const _DPoEStaticMacTableObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam,
                CmsRet *errorCode)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
    return CMSRET_SUCCESS;
}


CmsRet rcl_dPoEFirmwareInfoObject( _DPoEFirmwareInfoObject *newObj,
                const _DPoEFirmwareInfoObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam,
                CmsRet *errorCode)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
    return CMSRET_SUCCESS;
}

CmsRet rcl_dPoEChipInfoObject( _DPoEChipInfoObject *newObj,
                const _DPoEChipInfoObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam,
                CmsRet *errorCode)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
    return CMSRET_SUCCESS;
}

CmsRet rcl_dPoEOnuLinkStatisticsObject( _DPoEOnuLinkStatisticsObject *newObj,
                const _DPoEOnuLinkStatisticsObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam,
                CmsRet *errorCode)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
    return CMSRET_SUCCESS;	
}

CmsRet rcl_dPoEClearOnuLinkStatisticsObject( _DPoEClearOnuLinkStatisticsObject *newObj,
                const _DPoEClearOnuLinkStatisticsObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam,
                CmsRet *errorCode)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
    return CMSRET_SUCCESS;
}

CmsRet rcl_dPoEReinitMacObject( _DPoEReinitMacObject *newObj,
                const _DPoEReinitMacObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam,
                CmsRet *errorCode)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
    return CMSRET_SUCCESS;
}

CmsRet rcl_dPoELogicLinkObject( _DPoELogicLinkObject *newObj,
                const _DPoELogicLinkObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam,
                CmsRet *errorCode)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
    return CMSRET_SUCCESS; 
}

CmsRet rcl_dPoEResetCountObject( _DPoEResetCountObject *newObj,
                const _DPoEResetCountObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam,
                CmsRet *errorCode)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
    return CMSRET_SUCCESS; 
}

CmsRet rcl_dPoEOnuIdObject( _DPoEOnuIdObject *newObj,
                const _DPoEOnuIdObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam,
                CmsRet *errorCode)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
    return CMSRET_SUCCESS; 
}

CmsRet rcl_dPoEManufacturerInfoObject( _DPoEManufacturerInfoObject *newObj,
                const _DPoEManufacturerInfoObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam,
                CmsRet *errorCode)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
    return CMSRET_SUCCESS; 
}

CmsRet rcl_dPoEMaxLogicalLinksObject( _DPoEMaxLogicalLinksObject *newObj,
                const _DPoEMaxLogicalLinksObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam,
                CmsRet *errorCode)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
    return CMSRET_SUCCESS; 
}

CmsRet rcl_dPoENetworkPortsObject( _DPoENetworkPortsObject *newObj,
                const _DPoENetworkPortsObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam,
                CmsRet *errorCode)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
    return CMSRET_SUCCESS; 
}

CmsRet rcl_dPoES1InterfacesObject( _DPoES1InterfacesObject *newObj,
                const _DPoES1InterfacesObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam,
                CmsRet *errorCode)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
    return CMSRET_SUCCESS; 
}

CmsRet rcl_dPoEOnuPacketBufferCapsObject( _DPoEOnuPacketBufferCapsObject *newObj,
                const _DPoEOnuPacketBufferCapsObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam,
                CmsRet *errorCode)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
    return CMSRET_SUCCESS;
}

CmsRet rcl_dPoELlidForwardingStateObject( _DPoELlidForwardingStateObject *newObj,
                const _DPoELlidForwardingStateObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam,
                CmsRet *errorCode)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
    return CMSRET_SUCCESS;
}

CmsRet rcl_dPoEOamFrameRateObject( _DPoEOamFrameRateObject *newObj,
                const _DPoEOamFrameRateObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam,
                CmsRet *errorCode)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
    return CMSRET_SUCCESS; 
}

CmsRet rcl_dPoEDeviceSysDescrInfoObject( _DPoEDeviceSysDescrInfoObject *newObj,
                const _DPoEDeviceSysDescrInfoObject *currObj,
                const InstanceIdStack *iidStack,
                char **errorParam,
                CmsRet *errorCode)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
    return CMSRET_SUCCESS; 
}
#endif  /* DMP_X_BROADCOM_COM_DPOE_1 */
