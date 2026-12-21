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

#include <fcntl.h>
#include <sys/ioctl.h>
#include "number_defs.h"
#include "mdm_validstrings.h"
#include "cms_util.h"
#include "stl.h"
#include "eponctl_api.h"
#include "laser.h"

CmsRet stl_dPoEObject(_DPoEObject *obj, const InstanceIdStack *iidStack)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);

    return CMSRET_SUCCESS;
}

CmsRet stl_dPoEOnuRebootReadyObject(_DPoEOnuRebootReadyObject *obj,
                            const InstanceIdStack *iidStack)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);

    return CMSRET_SUCCESS;
}

CmsRet stl_dPoEEponModeObject(_DPoEEponModeObject *obj,
                                    const InstanceIdStack *iidStack)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);

    return CMSRET_SUCCESS;
}

CmsRet stl_dPoEDynamicMacSettingObject(_DPoEDynamicMacSettingObject *obj,
                                                const InstanceIdStack *iidStack)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);

    return CMSRET_SUCCESS;
}


CmsRet stl_dPoEDynamicMacTableObject(_DPoEDynamicMacTableObject *obj,
                                            const InstanceIdStack *iidStack)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);

    return CMSRET_SUCCESS;
}

CmsRet stl_dPoEStaticMacTableObject(_DPoEStaticMacTableObject *obj,
                                            const InstanceIdStack *iidStack)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);

    return CMSRET_SUCCESS;
}

CmsRet stl_dPoEFirmwareInfoObject(_DPoEFirmwareInfoObject *obj,
                                         const InstanceIdStack *iidStack)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);

    return CMSRET_SUCCESS;
}

CmsRet stl_dPoEChipInfoObject(_DPoEChipInfoObject *obj,
                const InstanceIdStack *iidStack)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);

    return CMSRET_SUCCESS;
}

CmsRet stl_dPoEOnuLinkStatisticsObject(_DPoEOnuLinkStatisticsObject *obj,
                const InstanceIdStack *iidStack)
{
    StatsCntOne  stat[StatIdNumStats];
    U32 value;
    U8 id;
    int ret;
    int LaserFd;

    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);

    for (id = 0; id < StatIdNumStats; id++)
    {
        stat[id].statsId = id;
    }

    ret = eponStack_CtlLinkStatsGet(obj->link, stat, StatIdNumStats);
    if (!ret)
    {
        obj->rxUnicastFrames    = stat[StatIdUnicastFramesRx].statsVal;
        obj->txUnicastFrames    = stat[StatIdUnicastFramesTx].statsVal;
        obj->rxFrameTooShort    = stat[StatIdFrameTooShort].statsVal;
        obj->rxFrame64          = stat[StatIdRx64Bytes].statsVal;
        obj->rxFrame65_127      = stat[StatIdRx65_127Bytes].statsVal;
        obj->rxFrame128_255     = stat[StatIdRx128_255Bytes].statsVal;
        obj->rxFrame256_511     = stat[StatIdRx256_511Bytes].statsVal;
        obj->rxFrame512_1023    = stat[StatIdRx512_1023Bytes].statsVal;
        obj->rxFrame1024_1518   = stat[StatIdRx1024_1518Bytes].statsVal;
        obj->rxFrame1519_Plus   = stat[StatIdRx1519PlusBytes].statsVal;
        obj->txFrame64          = stat[StatIdTx64Bytes].statsVal;
        obj->txFrame65_127      = stat[StatIdTx65_127Bytes].statsVal;
        obj->txFrame128_255     = stat[StatIdTx128_255Bytes].statsVal;
        obj->txFrame256_511     = stat[StatIdTx256_511Bytes].statsVal;
        obj->txFrame512_1023    = stat[StatIdTx512_1023Bytes].statsVal;
        obj->txFrame_1024_1518  = stat[StatIdTx1024_1518Bytes].statsVal;
        obj->txFrame_1519_Plus  = stat[StatIdTx1519PlusBytes].statsVal;
        obj->framesDropped      = stat[StatIdTxFramesDropped].statsVal;
        obj->bytesDropped       = stat[StatIdTxBytesDropped].statsVal;
    }
    else
    {
        cmsLog_error("could not get onu link stats, ret=%d", ret);
        obj->rxUnicastFrames    = 0;
        obj->txUnicastFrames    = 0;
        obj->rxFrameTooShort    = 0;
        obj->rxFrame64          = 0;
        obj->rxFrame65_127      = 0;
        obj->rxFrame128_255     = 0;
        obj->rxFrame256_511     = 0;
        obj->rxFrame512_1023    = 0;
        obj->rxFrame1024_1518   = 0;
        obj->rxFrame1519_Plus   = 0;
        obj->txFrame64          = 0;
        obj->txFrame65_127      = 0;
        obj->txFrame128_255     = 0;
        obj->txFrame256_511     = 0;
        obj->txFrame512_1023    = 0;
        obj->txFrame_1024_1518  = 0;
        obj->txFrame_1519_Plus  = 0;
        obj->framesDropped      = 0;
        obj->bytesDropped       = 0;
    }

    LaserFd = open("/dev/laser_dev", O_RDWR);

    if (LaserFd >= 0)
    {
        if (ioctl(LaserFd, LASER_IOCTL_GET_VOLTAGE, &value) >= 0)
            obj->opticalMonVcc = value & 0xFFFF;
        else
            obj->opticalMonVcc = 0;

        if (ioctl(LaserFd, LASER_IOCTL_GET_BIAS_CURRENT, &value) >= 0)
            obj->opticalMonTxBiasCurrent = value & 0xFFFF;
        else
            obj->opticalMonTxBiasCurrent = 0;

        if (ioctl(LaserFd, LASER_IOCTL_GET_TX_PWR, &value) >= 0)
            obj->opticalMonTxPower = value & 0xFFFF;
        else
            obj->opticalMonTxPower = 0;

        if (ioctl(LaserFd, LASER_IOCTL_GET_RX_PWR, &value) >= 0)
            obj->opticalMonRxPower = value & 0xFFFF;
        else
            obj->opticalMonRxPower = 0;

        close(LaserFd);
    }
    else
    {
        cmsLog_error("Laser driver open error");
    }

    return CMSRET_SUCCESS;
}

  
CmsRet stl_dPoEClearOnuLinkStatisticsObject(_DPoEClearOnuLinkStatisticsObject *obj,
                                    const InstanceIdStack *iidStack)
{
    U16 link = 0;

    if (eponStack_CtlPonStatsClear()<0)
    {
        cmsLog_error("clear epon stats fail\n");
    }

    for (link = 0; link < TkOnuMaxBiDirLlids; link++)
    {
        if(eponStack_CtlLinkStatsClear(link) < 0)
        {
            cmsLog_error("clear link %d statistic fail\n", link);
        }
    }
    
    return CMSRET_SUCCESS;
}

CmsRet stl_dPoEReinitMacObject(_DPoEReinitMacObject *obj, 
                                    const InstanceIdStack *iidStack)

{
    if (eponStack_CtlEponReInitLink(0) < 0) //reinit base link
    {
        cmsLog_error("Epon ReInit fail\n");
    }   

    return CMSRET_SUCCESS;
}

CmsRet stl_dPoELogicLinkObject(_DPoELogicLinkObject *obj, 
                const InstanceIdStack *iidStack)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
    
    return CMSRET_SUCCESS;
}

CmsRet stl_dPoEResetCountObject(_DPoEResetCountObject *obj,
                const InstanceIdStack *iidStack)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);
    
    return CMSRET_SUCCESS;
}

CmsRet stl_dPoEOnuIdObject(_DPoEOnuIdObject *obj, 
        const InstanceIdStack *iidStack)
{
    MacAddr addr;
    int ret = 0;

    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);

    ret = eponStack_CtlGetLinkMacAddr(0, &addr);
    if (ret)
    {
        return CMSRET_INVALID_PARAM_VALUE;
    }
    cmsUtl_macNumToStr((U8*)&addr, (char*)obj->macAddress);

    return CMSRET_SUCCESS;
}

CmsRet stl_dPoEManufacturerInfoObject(_DPoEManufacturerInfoObject *obj, 
        const InstanceIdStack *iidStack)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);

    return CMSRET_SUCCESS;
}

CmsRet stl_dPoEMaxLogicalLinksObject(_DPoEMaxLogicalLinksObject *obj, 
        const InstanceIdStack *iidStack)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);

    return CMSRET_SUCCESS;
}

CmsRet stl_dPoENetworkPortsObject(_DPoENetworkPortsObject *obj, 
        const InstanceIdStack *iidStack)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);

    return CMSRET_SUCCESS;
}

CmsRet stl_dPoES1InterfacesObject(_DPoES1InterfacesObject *obj, 
        const InstanceIdStack *iidStack)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);

    return CMSRET_SUCCESS;
}

CmsRet stl_dPoEOnuPacketBufferCapsObject(_DPoEOnuPacketBufferCapsObject *obj, 
        const InstanceIdStack *iidStack)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);

    return CMSRET_SUCCESS;
}

CmsRet stl_dPoELlidForwardingStateObject(_DPoELlidForwardingStateObject *obj, 
        const InstanceIdStack *iidStack)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);

    return CMSRET_SUCCESS;
}

CmsRet stl_dPoEOamFrameRateObject(_DPoEOamFrameRateObject *obj, 
        const InstanceIdStack *iidStack)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);

    return CMSRET_SUCCESS;
}

CmsRet stl_dPoEDeviceSysDescrInfoObject(_DPoEDeviceSysDescrInfoObject *obj, 
        const InstanceIdStack *iidStack)
{
    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);

    return CMSRET_SUCCESS;
}
#endif  /* DMP_X_BROADCOM_COM_DPOE_1 */
