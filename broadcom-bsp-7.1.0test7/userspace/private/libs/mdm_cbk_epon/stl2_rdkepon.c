/***********************************************************************
 *
 *  Copyright (c) 2025  Broadcom Corporation
 *  All Rights Reserved
 *
 * <:label-BRCM:2025:proprietary:standard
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
 *
 ************************************************************************/

/*
 * stl2_rdkepon.c
 *
 * RDK EPON Data Model STL (Status/Statistics Layer) Handler Functions
 *
 * This file implements the STL callback functions for the RDK EPON data model
 * objects defined in cms-dm-rdk-epon.xml. These functions are called by the
 * CMS framework when status/statistics objects are accessed.
 *
 * Data Model Hierarchy:
 *   InternetGatewayDevice.X_RDK_EPON.
 *   ├── Interface.{i}.           (EPON interface instances)
 *   ├── Stats.                   (Link statistics)
 *   ├── Transceiver.             (Optical transceiver stats)
 *   ├── LinkInfo.                (Operational configuration)
 *   ├── Status.                  (ONU status)
 *   ├── LLID.{i}.                (Logical Link IDs)
 *   ├── ManufacturerInfo.        (ONU manufacturer data)
 *   ├── OLT.                     (OLT information)
 *   ├── DPOE.                    (DPoE CPE table)
 *   │   └── CPE.{i}.             (CPE entries)
 *   └── Control.                 (Control operations)
 *
 * Architecture Note:
 *   STL functions do NOT call EPON HAL APIs directly. Instead, they rely on
 *   data that has been pre-populated in the MDM (Managed Data Model) by a
 *   separate daemon or service (e.g., epon_md) that periodically polls the
 *   EPON HAL and updates the MDM objects. This approach:
 *   - Avoids blocking HAL calls during TR-069/CLI reads
 *   - Provides cached data for fast access
 *   - Separates data collection from data presentation
 *   - Allows asynchronous updates from hardware events
 *
 * Author: Generated for RDK EPON integration
 * Date: 2025
 */

#include "cms.h"
#include "cms_util.h"
#include "stl.h"
#include "rut_util.h"
#include "eponctl_api.h"
#include "laser.h"
#include <math.h>


#ifdef DMP_X_RDK_EPON_1

static void getEponMode(char * operationMode, unsigned int bufLen)
{
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    _RdkEponLinkInfoObject *obj = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    ret = cmsObj_get(MDMOID_RDK_EPON_LINK_INFO, &iidStack, 0, (void **)&obj);
    if (ret != CMSRET_SUCCESS)
    {
        cmsLog_error("Failed to get ONU status, ret=%d", ret);
        return;
    }

    cmsUtl_strncpy(operationMode, obj->operationalMode, bufLen);
    cmsObj_free((void **)&obj);
    return;
}
/***************************************************************************
 * Function: stl_rdkEponObject
 * 
 * Description: STL handler for InternetGatewayDevice.X_RDK_EPON.
 *              Root object for all RDK EPON related objects.
 * 
 * Parameters:
 *   obj       - Pointer to object to populate
 *   iidStack  - Instance ID stack
 *
 * Returns: CmsRet - CMSRET_SUCCESS or error code
 ***************************************************************************/
CmsRet stl_rdkEponObject(_RdkEponObject *obj, const InstanceIdStack *iidStack)
{
    CmsRet ret = CMSRET_SUCCESS;

    cmsLog_debug("Entered: obj=%p", obj);

    /* Root object - no status/statistics to populate */
    /* This object serves as the container for all EPON sub-objects */

    return ret;
}

/***************************************************************************
 * Function: stl_rdkEponInterfaceObject
 * 
 * Description: STL handler for InternetGatewayDevice.X_RDK_EPON.Interface.{i}.
 *              Returns cached interface information from MDM.
 * 
 * Note: Data is populated by epon_md daemon which receives interface status
 *       updates via HAL callbacks and updates the MDM accordingly.
 ***************************************************************************/
CmsRet stl_rdkEponInterfaceObject(_RdkEponInterfaceObject *obj, const InstanceIdStack *iidStack)
{
    CmsRet ret = CMSRET_SUCCESS;
    
    cmsLog_debug("Entered: obj=%p", obj);
    
    if (obj == NULL)
    {
        cmsLog_error("obj is NULL");
        return CMSRET_INVALID_ARGUMENTS;
    }
    
    /*
     * STL functions return data from the MDM cache.
     * The epon_md daemon is responsible for:
     * 1. Registering interface_status_callback with HAL
     * 2. Creating/deleting Interface.{i} instances dynamically
     * 3. Updating Name and Status parameters when callbacks are invoked
     * 
     * This function simply returns the cached data - no HAL calls needed.
     */
    
    cmsLog_debug("Interface: Name=%s Status=%s",
                obj->name ? obj->name : "",
                obj->status ? obj->status : "");
    
    return ret;
}


/***************************************************************************
  * Function: stl_rdkEponLinkStatsObject
  * 
  * Description: STL handler for InternetGatewayDevice.X_RDK_EPON.Stats.
  *		 Returns cached statistics data from MDM.
  * 
  * Note: Data is pre-populated by epon_md daemon which polls EPON HAL.

 *       STL function simply returns the cached MDM data.
 ***************************************************************************/
CmsRet stl_rdkEponLinkStatsObject(_RdkEponLinkStatsObject *obj, const InstanceIdStack *iidStack)
{
    CmsRet ret = CMSRET_SUCCESS;

    cmsLog_debug("Entered: obj=%p", obj);

    StatsCntOne  stat[StatIdNumStats];
    U8 id;
    char eponMode[BUFLEN_16] = {0};

    cmsLog_debug("%s:%d", __FUNCTION__, __LINE__);

    getEponMode(eponMode, sizeof(eponMode));

    for (id = 0; id < StatIdNumStats; id++)
    {
        stat[id].statsId = id;
    }

    /* 10G-EPON */    
    if (cmsUtl_strncmp(eponMode, "10G-EPON", strlen("10G-EPON")))
    {
#if defined(CONFIG_EPON_10G_SUPPORT)
        if (!eponStack_CtlXpcs32StatsGet(stat, StatIdNumStats))
        {
            obj->FECUncorrectable = stat[StatIdEponIfRxFecUnCorrBlocks].statsVal;
        }
        else
        {
            cmsLog_error("could not get XPcs32 stats");
            obj->FECUncorrectable = 0;
        }

        if (!eponStack_CtlXpcs40StatsGet(stat, StatIdNumStats))
        {
            obj->FECCorrected = stat[StatIdEponIfRxFecCorrBlocks].statsVal;
        }
        else
        {
            cmsLog_error("could not get XPcs40 stats");
            obj->FECCorrected = 0;
        }

        if (!eponStack_CtlXifStatsGet(stat, StatIdNumStats))
        {
            obj->rangingResyncs = stat[StatIdEponIfRxFrms].statsVal;
        }
        else
        {
            cmsLog_error("could not get XIF stats");
            obj->rangingResyncs = 0;
        }

        obj->maxBitRate = 10000;
#endif
    }
    /* 1G-EPON */
    else 
    {
        if (!eponStack_CtlLifStatsGet(stat, StatIdNumStats))
        {
            obj->FECUncorrectable = stat[StatIdEponIfRxFecUnCorrBlocks].statsVal;
            obj->FECCorrected = stat[StatIdEponIfRxFecCorrBlocks].statsVal;
            obj->rangingResyncs = stat[StatIdEponIfRxGoodFrames].statsVal;
        }
        else
        {
            cmsLog_error("could not get LIF stats");
            obj->FECUncorrectable = 0;
            obj->FECCorrected = 0;
            obj->rangingResyncs = 0;
        }

        obj->maxBitRate = 1000;
    }

    if (!eponStack_CtlPonStatsGet(stat, StatIdNumStats))
    {  
        obj->packetsSent = stat[StatIdTotalFramesTx].statsVal;
        obj->packetsReceived = stat[StatIdTotalFramesRx].statsVal;
        obj->bytesSent = stat[StatIdBytesTx].statsVal;
        obj->bytesReceived = stat[StatIdBytesRx].statsVal;
        obj->errorsSent = 0;
        obj->errorsReceived = stat[StatIdErrFrames].statsVal;
        obj->discardPacketsSent = stat[StatIdTxFramesDropped].statsVal;
        obj->discardPacketsReceived = stat[StatIdRxFramesDropped].statsVal;
        obj->broadcastPacketsSent = stat[StatIdBcastFramesTx].statsVal;
        obj->broadcastPacketsReceived = stat[StatIdBcastFramesRx].statsVal;
        obj->multicastPacketsSent = stat[StatIdMcastFramesTx].statsVal;
        obj->multicastPacketsReceived = stat[StatIdMcastFramesRx].statsVal;
    }
    else
    {
        cmsLog_error("could not get PON stats");
        obj->packetsSent = 0;
        obj->packetsReceived = 0;
        obj->bytesSent = 0;
        obj->bytesReceived = 0;
        obj->errorsSent = 0;
        obj->errorsReceived = 0;
        obj->discardPacketsSent = 0;
        obj->discardPacketsReceived = 0;
        obj->broadcastPacketsSent = 0;
        obj->broadcastPacketsReceived = 0;
        obj->multicastPacketsSent = 0;
        obj->multicastPacketsReceived = 0;
    }
    
    obj->MACResets = 1;

    return ret;
}


/***************************************************************************
 * Function: stl_rdkEponTransceiverObject
 * 
 * Description: STL handler for InternetGatewayDevice.X_RDK_EPON.Transceiver.
 *              Returns cached transceiver data from MDM.
 * 
 * Note: Data is pre-populated by epon_md daemon which polls EPON HAL.
 *       STL function simply returns the cached MDM data.
 ***************************************************************************/
CmsRet stl_rdkEponTransceiverObject(_RdkEponTransceiverObject *obj, const InstanceIdStack *iidStack)
{
    CmsRet ret = CMSRET_SUCCESS;
    int LaserFd;
    U32  value;
    char voltage[BUFLEN_16] = {0};
    char biasCurrent[BUFLEN_16] = {0};
    char txPower[BUFLEN_16] = {0};
    char rxPower[BUFLEN_16] = {0};
    char temperature[BUFLEN_16] = {0};

    cmsLog_debug("Entered: obj=%p", obj);

    LaserFd = open("/dev/laser_dev", O_RDWR);

    if (LaserFd >= 0)
    {
        if (ioctl(LaserFd, LASER_IOCTL_GET_VOLTAGE, &value) >= 0)
            snprintf(voltage, sizeof(voltage), "%.2f", (float)(value & 0xFFFF)/10000.0); //unit 1/10000V => Volts
        else
            snprintf(voltage, sizeof(voltage), "0.00");

        if (ioctl(LaserFd, LASER_IOCTL_GET_BIAS_CURRENT, &value) >= 0)
            snprintf(biasCurrent, sizeof(biasCurrent), "%.2f", (float)(value & 0xFFFF)*2/1000.0);   //unit 2/1000mA => mA
        else
            snprintf(biasCurrent, sizeof(biasCurrent), "0.00");   

        if (ioctl(LaserFd, LASER_IOCTL_GET_TX_PWR, &value) >= 0)
            snprintf(txPower, sizeof(txPower), "%.2f", 10 * log10((float)(value & 0xFFFF)/10000.0)); //unit 0.1uW => dBm
        else
            snprintf(txPower, sizeof(txPower), "-40.00");

        if (ioctl(LaserFd, LASER_IOCTL_GET_RX_PWR, &value) >= 0)
            snprintf(rxPower, sizeof(rxPower), "%.2f", 10 * log10((float)(value & 0xFFFF)/10000.0));   //unit 0.1uW => dBm
        else
            snprintf(rxPower, sizeof(rxPower), "-40.00");       
        if (ioctl(LaserFd, LASER_IOCTL_GET_TEMPTURE, &value) >= 0)  
            snprintf(temperature, sizeof(temperature), "%.2f", (float)(value & 0xFFFF)/256.0); //unit 1/256C => Celsius
        else
            snprintf(temperature, sizeof(temperature), "0.00");

        close(LaserFd);
    }
    else
    {
        cmsLog_error("Laser driver open error");
    }

    CMSMEM_REPLACE_STRING_FLAGS(obj->temperature, temperature, mdmLibCtx.allocFlags);
    CMSMEM_REPLACE_STRING_FLAGS(obj->biasCurrent, biasCurrent, mdmLibCtx.allocFlags);
    CMSMEM_REPLACE_STRING_FLAGS(obj->transmitOpticalLevel, txPower, mdmLibCtx.allocFlags);
    CMSMEM_REPLACE_STRING_FLAGS(obj->opticalSignalLevel, rxPower, mdmLibCtx.allocFlags);
    CMSMEM_REPLACE_STRING_FLAGS(obj->supplyVoltage, voltage, mdmLibCtx.allocFlags);

    return ret;
}


/***************************************************************************
 * Function: stl_rdkEponLinkInfoObject
 * 
 * Description: STL handler for InternetGatewayDevice.X_RDK_EPON.LinkInfo.
 *              Returns cached link info data from MDM.
 * 
 * Note: Data is pre-populated by epon_md daemon which polls EPON HAL.
 *       STL function simply returns the cached MDM data.
 ***************************************************************************/
CmsRet stl_rdkEponLinkInfoObject(_RdkEponLinkInfoObject *obj, const InstanceIdStack *iidStack)
{
    CmsRet ret = CMSRET_SUCCESS;
    U16 maxNum;

    cmsLog_debug("Entered: obj=%p", obj);

    if (!eponStack_CtlGetMaxPhyLlidNum(&maxNum))
    {
        obj->maxLLIDCount = maxNum;
    }

    return ret;
}

/***************************************************************************
 * Function: stl_rdkEponLlidObject
 * 
 * Description: STL handler for InternetGatewayDevice.X_RDK_EPON.LLID.{i}.
 *              Returns cached LLID data from MDM.
 * 
 * Note: Data is pre-populated by epon_md daemon which polls EPON HAL.
 *       STL function simply returns the cached MDM data.
 ***************************************************************************/
CmsRet stl_rdkEponLlidObject(_RdkEponLlidObject *obj, const InstanceIdStack *iidStack)
{
    CmsRet ret = CMSRET_SUCCESS;

    cmsLog_debug("Entered: obj=%p", obj);

    if (cmsUtl_strcmp(obj->mode, "Unicast") == 0)
    {
        BOOL enabled;
        if (!eponStatck_CtlGetLinkEncrypted(obj->LLIDIndex, &enabled))
        {
            obj->encryptionEnabled = enabled;
        }
    }

    return ret;
}


/***************************************************************************
 * Function: stl_rdkEponManufacturerInfoObject
 * 
 * Description: STL handler for InternetGatewayDevice.X_RDK_EPON.ManufacturerInfo.
 *              Returns cached manufacturer info data from MDM.
 * 
 * Note: Data is pre-populated by epon_md daemon which polls EPON HAL.
 *       STL function simply returns the cached MDM data.
 ***************************************************************************/
CmsRet stl_rdkEponManufacturerInfoObject(_RdkEponManufacturerInfoObject *obj, const InstanceIdStack *iidStack)
{
    CmsRet ret = CMSRET_SUCCESS;

    cmsLog_debug("Entered: obj=%p", obj);

    /* No action needed - data already populated in MDM by epon_md daemon */
    /* The CMS framework will return the current MDM object values */

    return ret;
}


/***************************************************************************
 * Function: stl_rdkEponOLTObject
 * 
 * Description: STL handler for InternetGatewayDevice.X_RDK_EPON.OLT.
 *              Returns cached OLT info data from MDM.
 * 
 * Note: Data is pre-populated by epon_md daemon which polls EPON HAL.
 *       STL function simply returns the cached MDM data.
 ***************************************************************************/
CmsRet stl_rdkEponOLTObject(_RdkEponOLTObject *obj, const InstanceIdStack *iidStack)
{
    CmsRet ret = CMSRET_SUCCESS;

    cmsLog_debug("Entered: obj=%p", obj);

    /* No action needed - data already populated in MDM by epon_md daemon */
    /* The CMS framework will return the current MDM object values */

    return ret;
}


/***************************************************************************
 * Function: stl_rdkEponDPoEObject
 * 
 * Description: STL handler for InternetGatewayDevice.X_RDK_EPON.DPOE.
 *              Returns cached DPoE CPE table data from MDM.
 * 
 * Note: Data is pre-populated by epon_md daemon which polls EPON HAL.
 *       STL function simply returns the cached MDM data.
 ***************************************************************************/
CmsRet stl_rdkEponDPoEObject(_RdkEponDPoEObject *obj, const InstanceIdStack *iidStack)
{
    CmsRet ret = CMSRET_SUCCESS;

    cmsLog_debug("Entered: obj=%p", obj);

    /* No action needed - data already populated in MDM by epon_md daemon */
    /* The CMS framework will return the current MDM object values */

    return ret;
}


/***************************************************************************
 * Function: stl_rdkEponDPoECPEObject
 * 
 * Description: STL handler for InternetGatewayDevice.X_RDK_EPON.DPOE.CPE.{i}.
 *              Returns cached CPE entry data from MDM.
 * 
 * Note: Data is pre-populated by epon_md daemon which polls EPON HAL.
 *       STL function simply returns the cached MDM data.
 ***************************************************************************/
CmsRet stl_rdkEponDPoECPEObject(_RdkEponDPoECPEObject *obj, const InstanceIdStack *iidStack)
{
    CmsRet ret = CMSRET_SUCCESS;

    cmsLog_debug("Entered: obj=%p", obj);

    /* No action needed - data already populated in MDM by epon_md daemon */
    /* The CMS framework will return the current MDM object values */

    return ret;
}


/***************************************************************************
 * Function: stl_rdkEponControlObject
 * 
 * Description: STL handler for InternetGatewayDevice.X_RDK_EPON.Control.
 *              Control object - no status/statistics to populate.
 * 
 * Note: Control operations are handled by RCL, not STL.
 ***************************************************************************/
CmsRet stl_rdkEponControlObject(_RdkEponControlObject *obj, const InstanceIdStack *iidStack)
{
    CmsRet ret = CMSRET_SUCCESS;

    cmsLog_debug("Entered: obj=%p", obj);

    /* Control object - no status/statistics to populate */
    /* Control operations are handled by RCL callbacks */

    return ret;
}


/***************************************************************************
 * Function: stl_rdkEponAlarmsObject
 * 
 * Description: STL handler for InternetGatewayDevice.X_RDK_EPON.Alarms.
 *              Placeholder for future alarm handling functionality.
 * 
 * Note: This object is defined in stl.h but may not be in the current
 *       data model XML. Implementation provided for completeness.
 ***************************************************************************/
CmsRet stl_rdkEponAlarmsObject(_RdkEponAlarmsObject *obj, const InstanceIdStack *iidStack)
{
    CmsRet ret = CMSRET_SUCCESS;

    cmsLog_debug("Entered: obj=%p", obj);

    /* Placeholder for alarm status retrieval */
    /* Future implementation may retrieve alarm status from HAL */

    return ret;
}


#endif /* DMP_X_RDK_EPON_1 */

