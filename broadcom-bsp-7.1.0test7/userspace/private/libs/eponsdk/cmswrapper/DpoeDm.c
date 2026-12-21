/***********************************************************************
 *
 *  Copyright (c) 2020 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2020:proprietary:epon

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

/*****************************************************************************
*    Description:
*
*      DPOE data model implementation.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "DpoeDm.h"
#if defined(DMP_X_BROADCOM_COM_DPOE_1)
#include "mdm.h"
#include "mdm_validstrings.h"
#include "cms_core.h"
#include "cms_mem.h"
#include "TkOs.h"
#include "Laser.h"
#include "EponDevInfo.h"
#include "bcm_retcodes.h"

/* ---- Private Constants and Types --------------------------------------- */

typedef struct
{
    DPoEFirmwareInfoObject dpoeFirmwareInfoObj;
    DPoEChipInfoObject dpoeChipInfoObj;
    DPoEEponModeObject dpoeEponModeObj;
    DPoEManufacturerInfoObject dpoeManufacturerInfoObj;
    DPoEDeviceSysDescrInfoObject dpoeDeviceSysDescrInfoObj;
    DPoES1InterfacesObject dpoeS1InterfacesObj;
} DpoeDbInitData;

typedef UBOOL8 (*CmpDpoeObjFunc)(void *objP, void *dataP);
typedef void (*UpdateDpoeObjFunc)(void *objP, void *dataP);

/* ---- Macro API definitions --------------------------------------------- */

#define matchValue(_buf, _value) \
  !cmsUtl_strncasecmp((const char*)_buf, _value, strlen(_value))

/* ---- Private Function Prototypes --------------------------------------- */

/* Functions related to the DPoE data model exposed to the system. */
static void initFirmwareInfoObj(void *objP, void *dataP);

/* ---- Private Variables ------------------------------------------------- */

/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  initFirmwareInfoObj
*  PURPOSE:   Initialize the DPoEFirmwareInfoObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initFirmwareInfoObj(void *objP, void *dataP)
{
    DPoEFirmwareInfoObject *srcP = (DPoEFirmwareInfoObject *)dataP;
    DPoEFirmwareInfoObject *dstP = (DPoEFirmwareInfoObject *)objP;

    CMSMEM_REPLACE_STRING(dstP->bootVersion, srcP->bootVersion);
    CMSMEM_REPLACE_STRING(dstP->bootCrc32, srcP->bootCrc32);
    CMSMEM_REPLACE_STRING(dstP->appVersion, srcP->appVersion);
    CMSMEM_REPLACE_STRING(dstP->appCrc32, srcP->appCrc32);
}

/*****************************************************************************
*  FUNCTION:  initChipInfoObj
*  PURPOSE:   Initialize the DPoEChipInfoObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initChipInfoObj(void *objP, void *dataP)
{
    DPoEChipInfoObject *srcP = (DPoEChipInfoObject *)dataP;
    DPoEChipInfoObject *dstP = (DPoEChipInfoObject *)objP;

    dstP->jedecId = srcP->jedecId;
    dstP->chipModel = srcP->chipModel;
    dstP->chipVersion = srcP->chipVersion;
}

/*****************************************************************************
*  FUNCTION:  initManufacturerInfoObj
*  PURPOSE:   Initialize the DPoEManufacturerInfoObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initManufacturerInfoObj(void *objP, void *dataP)
{
    DPoEManufacturerInfoObject *srcP = (DPoEManufacturerInfoObject *)dataP;
    DPoEManufacturerInfoObject *dstP = (DPoEManufacturerInfoObject *)objP;

    CMSMEM_REPLACE_STRING(dstP->info, srcP->info);
    CMSMEM_REPLACE_STRING(dstP->organizationName, srcP->organizationName);

    dstP->year = srcP->year;
    dstP->month = srcP->month;
    dstP->day = srcP->day;
}

/*****************************************************************************
*  FUNCTION:  initDPoEDeviceSysDescrInfoObj
*  PURPOSE:   Initialize the initDPoEDeviceSysDescrInfoObj.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initDPoEDeviceSysDescrInfoObj(void *objP, void *dataP)
{
    DPoEDeviceSysDescrInfoObject *srcP = (DPoEDeviceSysDescrInfoObject *)dataP;
    DPoEDeviceSysDescrInfoObject *dstP = (DPoEDeviceSysDescrInfoObject *)objP;

    CMSMEM_REPLACE_STRING(dstP->vendorName, srcP->vendorName);
    CMSMEM_REPLACE_STRING(dstP->modelNumber, srcP->modelNumber);
    CMSMEM_REPLACE_STRING(dstP->hardwareVersion, srcP->hardwareVersion);
}

/*****************************************************************************
*  FUNCTION:  initDPoES1InterfacesObject
*  PURPOSE:   Initialize the DPoES1InterfacesObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initDPoES1InterfacesObject(void *objP, void *dataP)
{
    DPoES1InterfacesObject *srcP = (DPoES1InterfacesObject *)dataP;
    DPoES1InterfacesObject *dstP = (DPoES1InterfacesObject *)objP;

    dstP->total = srcP->total;
}

/*****************************************************************************
*  FUNCTION:  initDPoEOamFrameRateObject
*  PURPOSE:   Initialize the DPoEMaxLogicalLinksObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initDPoEOamFrameRateObject(void *objP, void *dataP)
{
    DPoEOamFrameRateObject *srcP = (DPoEOamFrameRateObject *)dataP;
    DPoEOamFrameRateObject *dstP = (DPoEOamFrameRateObject *)objP;

    dstP->maxRate = srcP->maxRate;
    dstP->minRate = srcP->minRate;
}

/*****************************************************************************
*  FUNCTION:  InitDPoEMaxLogicalLinksObject
*  PURPOSE:   Initialize the DPoEMaxLogicalLinksObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void InitDPoEMaxLogicalLinksObject(void *objP, void *dataP)
{
    DPoEMaxLogicalLinksObject *srcP = (DPoEMaxLogicalLinksObject *)dataP;
    DPoEMaxLogicalLinksObject *dstP = (DPoEMaxLogicalLinksObject *)objP;

    dstP->bidirectional = srcP->bidirectional;
    dstP->downstreamonly = srcP->downstreamonly;
}

/*****************************************************************************
*  FUNCTION:  DPoEOnuPacketBufferCapsObject
*  PURPOSE:   Initialize the DPoEOnuPacketBufferCapsObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initDPoEOnuPacketBufferCapsObject(void *objP, void *dataP)
{
    DPoEOnuPacketBufferCapsObject *srcP = (DPoEOnuPacketBufferCapsObject *)dataP;
    DPoEOnuPacketBufferCapsObject *dstP = (DPoEOnuPacketBufferCapsObject *)objP;

    dstP->upstreamQueues        = srcP->upstreamQueues;
    dstP->upQueuesMaxPerLink    = srcP->upQueuesMaxPerLink;
    dstP->upQueueIncrement      = srcP->upQueueIncrement;
    dstP->downstreamQueues      = srcP->downstreamQueues;
    dstP->dnQueuesMaxPerPort    = srcP->dnQueuesMaxPerPort;
    dstP->dnQueueIncrement      = srcP->dnQueueIncrement;
    dstP->totalPacketBuffer     = srcP->totalPacketBuffer;
    dstP->upPacketBuffer        = srcP->upPacketBuffer;
    dstP->dnPacketBuffer        = srcP->dnPacketBuffer;
}

/*****************************************************************************
*  FUNCTION:  ldb_updateMultiDpoeObject
*  PURPOSE:   Update multi object instances in the DPOE DB.
*  PARAMETERS:
*      oid - DPOE DB object id.
*      cmpObjFunc - user supplied compare function.
*      cmpDataP - pointer to the user supplied data.
*      updateObjFunc - user supplied update function.
*      updateDataP - pointer to the user supplied data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet ldb_updateMultiDpoeObject(UINT32 oid, CmpDpoeObjFunc cmpObjFunc, void *cmpDataP,
                                 UpdateDpoeObjFunc updateObjFunc, void *updateDataP)
{
    UBOOL8 found = FALSE;
    void *objP = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    while (cmsObj_getNextFlags(oid, &iidStack, OGF_NO_VALUE_UPDATE, (void **)&objP) ==
           CMSRET_SUCCESS)
    {
        found = (cmpObjFunc != NULL) ? cmpObjFunc(objP, cmpDataP) : TRUE;

        if ((found == TRUE) && (updateObjFunc != NULL))
        {
            updateObjFunc(objP, updateDataP);
            if ((ret = cmsObj_set(objP, &iidStack)) != CMSRET_SUCCESS)
            {
                EponSdkError("cmsObj_set() failed, ret=%d", ret);
            }
        }

        if (objP != NULL)
        {
            cmsObj_free((void **)&objP);
        }
    }

    return ret;
}

static void initEponModeObj(void *objP, void *dataP)
{
    DPoEEponModeObject *srcP = (DPoEEponModeObject *)dataP;
    DPoEEponModeObject *dstP = (DPoEEponModeObject *)objP;

    dstP->eponMode = srcP->eponMode;
}

/*****************************************************************************
*  FUNCTION:  ldb_updateSingleDpoeObject
*  PURPOSE:   Update a single instance object instance in the DPOE DB.
*  PARAMETERS:
*      oid - DPOE DB object id.
*      cmpObjFunc - user supplied compare function.
*      cmpDataP - pointer to the user supplied data.
*      updateObjFunc - user supplied update function.
*      updateDataP - pointer to the user supplied data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet ldb_updateSingleDpoeObject(UINT32 oid, CmpDpoeObjFunc cmpObjFunc, void *cmpDataP,
                                  UpdateDpoeObjFunc updateObjFunc, void *updateDataP)
{
    UBOOL8 found = FALSE;
    void *objP = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    while ((!found) &&
           (cmsObj_get(oid, &iidStack, OGF_NO_VALUE_UPDATE, (void **)&objP) == CMSRET_SUCCESS))
    {
        found = (cmpObjFunc != NULL) ? cmpObjFunc(objP, cmpDataP) : TRUE;

        if ((found == TRUE) && (updateObjFunc != NULL))
        {
            updateObjFunc(objP, updateDataP);
            if ((ret = cmsObj_set(objP, &iidStack)) != CMSRET_SUCCESS)
            {
                EponSdkError("cmsObj_set() failed, ret=%d", ret);
            }
        }

        if (objP != NULL)
        {
            cmsObj_free((void **)&objP);
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  initDpoeDataModel
*  PURPOSE:   Initialize the DPoE data model, which includes
*             EPON/DPoE status and statistics exposed to other software
*             components. 
*  PARAMETERS:
*      eponDbInitDataP - pointer to DpoeDbInitData.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet initDpoeDataModel(DpoeDbInitData *dpoeDbInitDataP)
{
    /* Initialize the DPoEFirmwareInfoObject parameters. */
    ldb_updateSingleDpoeObject(MDMOID_D_PO_E_FIRMWARE_INFO, NULL, NULL, initFirmwareInfoObj,
                               &dpoeDbInitDataP->dpoeFirmwareInfoObj);

    ldb_updateSingleDpoeObject(MDMOID_D_PO_E_CHIP_INFO, NULL, NULL, initChipInfoObj,
                               &dpoeDbInitDataP->dpoeChipInfoObj);

    ldb_updateSingleDpoeObject(MDMOID_D_PO_E_MANUFACTURER_INFO, NULL, NULL, initManufacturerInfoObj,
                               &dpoeDbInitDataP->dpoeManufacturerInfoObj);

    ldb_updateSingleDpoeObject(MDMOID_D_PO_E_DEVICE_SYS_DESCR_INFO, NULL, NULL,
                               initDPoEDeviceSysDescrInfoObj,
                               &dpoeDbInitDataP->dpoeDeviceSysDescrInfoObj);

    ldb_updateSingleDpoeObject(MDMOID_D_PO_E_S1_INTERFACES, NULL, NULL, initDPoES1InterfacesObject,
                               &dpoeDbInitDataP->dpoeS1InterfacesObj);

    ldb_updateSingleDpoeObject(MDMOID_D_PO_E_EPON_MODE, NULL, NULL, initEponModeObj,
                               &dpoeDbInitDataP->dpoeEponModeObj);

    return CMSRET_SUCCESS;
}

static U32 dmDpoe_GetEponMode(EponDevInfo *devInfo)
{
    U32 EponModeBitmap = 0;

    switch (devInfo->dnPonRate)
    {
        case LaserRate1G:
            EponModeBitmap |= (1U << 1);
            break;
        case LaserRate2G:
            EponModeBitmap |= (1U << 2);
            break;
        case LaserRate10G:
            EponModeBitmap |= (1U << 3);
            break;
        default:
            break;
    }

    switch (devInfo->upPonRate)
    {
        case LaserRate1G:
            EponModeBitmap |= (1U << 8);
            break;
        case LaserRate10G:
            EponModeBitmap |= (1U << 10);
            break;
        default:
            break;
    }

    return EponModeBitmap;
}

/*****************************************************************************
*  FUNCTION:  dmAddon_initDataModel
*  PURPOSE:   Collect the data from drivers and initialize the DPOE data model.
*  PARAMETERS:
*      devInfo - pointer to EponDevInfo.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmDpoe_initDataModel(EponDevInfo *devInfo)
{
    DpoeDbInitData dpoeDbInitData;

    memset(&dpoeDbInitData, 0x0, sizeof(dpoeDbInitData));

    /*
     * Hardcode for now. 
     */

    dpoeDbInitData.dpoeFirmwareInfoObj.bootVersion = "BootVersion";
    dpoeDbInitData.dpoeFirmwareInfoObj.bootCrc32 = "BootCRC";
    dpoeDbInitData.dpoeFirmwareInfoObj.appVersion = "AppVersion";
    dpoeDbInitData.dpoeFirmwareInfoObj.appCrc32 = "AppCRC";

    dpoeDbInitData.dpoeChipInfoObj.jedecId = devInfo->chipId.vendorId;
    dpoeDbInitData.dpoeChipInfoObj.chipModel = devInfo->chipId.chipModel;
    dpoeDbInitData.dpoeChipInfoObj.chipVersion = devInfo->chipId.revision;

    /* customer needs to update manufaturer info */
    dpoeDbInitData.dpoeManufacturerInfoObj.info = "Info";
    dpoeDbInitData.dpoeManufacturerInfoObj.organizationName = "OrganizationName";
    dpoeDbInitData.dpoeManufacturerInfoObj.year = 0;
    dpoeDbInitData.dpoeManufacturerInfoObj.month = 0;
    dpoeDbInitData.dpoeManufacturerInfoObj.day = 0;

    dpoeDbInitData.dpoeDeviceSysDescrInfoObj.vendorName = "vendorName";
    dpoeDbInitData.dpoeDeviceSysDescrInfoObj.modelNumber = "modelNumber";
    dpoeDbInitData.dpoeDeviceSysDescrInfoObj.hardwareVersion = "hardwareVersion";

    dpoeDbInitData.dpoeS1InterfacesObj.total = devInfo->dpoePortNum;
    dpoeDbInitData.dpoeEponModeObj.eponMode = dmDpoe_GetEponMode(devInfo);

    initDpoeDataModel(&dpoeDbInitData);

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  dmDpoe_AddLinkStatsEntry
*  PURPOSE:   Add dynamic data model entry base on the link number.
*  PARAMETERS:
*      linkNum - link number.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet dmDpoe_AddLinkStatsEntry(UINT8 link)
{
    _DPoEOnuLinkStatisticsObject *statsObj = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    while (cmsObj_getNextFlags(MDMOID_D_PO_E_ONU_LINK_STATISTICS, &iidStack,
            OGF_NO_VALUE_UPDATE, (void**)&statsObj) == CMSRET_SUCCESS)
    {
        /* instance already exist, exit. */
        if (statsObj->link == link)
        {
            cmsObj_free((void **)&statsObj);
            return CMSRET_SUCCESS;
        }
        cmsObj_free((void **)&statsObj);
    }

    /* Add new instance. */
    if ((ret = cmsObj_addInstance(MDMOID_D_PO_E_ONU_LINK_STATISTICS, &iidStack)) != CMSRET_SUCCESS)
    {
        EponSdkError("Could not create onu link stats intf, ret=%d", ret);
        return ret;
    }

    if ((ret = cmsObj_get(MDMOID_D_PO_E_ONU_LINK_STATISTICS, &iidStack,
          OGF_NO_VALUE_UPDATE, (void **) &statsObj)) != CMSRET_SUCCESS)
    {
        EponSdkError("could not get onu link stats intf object, ret=%d", ret);
        cmsObj_deleteInstance(MDMOID_D_PO_E_ONU_LINK_STATISTICS, &iidStack);
        return ret;
    }

    statsObj->link = link;
    if ((ret = cmsObj_set(statsObj, &iidStack)) != CMSRET_SUCCESS)
    {
        EponSdkError("could not set onu link stats intf object, ret=%d", ret);
        cmsObj_deleteInstance(MDMOID_D_PO_E_ONU_LINK_STATISTICS, &iidStack);
    }

    cmsObj_free((void **)&statsObj);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  dmDpoe_DeleteExtraLinkStatsEntry
*  PURPOSE:   delete extra dynamic data model entry base on the link number.
*  PARAMETERS:
*      linkNum - link number.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet dmDpoe_DeleteExtraLinkStatsEntry(UINT8 linkNum)
{
    DPoEOnuLinkStatisticsObject *statsObj = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    InstanceIdStack savedIidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    while (cmsObj_getNextFlags(MDMOID_D_PO_E_ONU_LINK_STATISTICS, &iidStack,
            OGF_NO_VALUE_UPDATE, (void**)&statsObj) == CMSRET_SUCCESS)
    {
        if (statsObj->link >= linkNum)
        {
            if ((ret = cmsObj_deleteInstance(MDMOID_D_PO_E_ONU_LINK_STATISTICS, &iidStack)) != CMSRET_SUCCESS)
            {
                 EponSdkError("could not delete link:%d stats intf object, ret=%d", statsObj->link, ret);
            }
            else
            {
                iidStack = savedIidStack;
            }
        }

        cmsObj_free((void **)&statsObj);
        savedIidStack = iidStack;
    }
    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  dmDpoe_UpdateLogicLinkNum
*  PURPOSE:   Update the LogicLink Number.
*  PARAMETERS:
*      number - link number.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet dmDpoe_UpdateLogicLinkNum(UINT8 number)
{
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;
    DPoELogicLinkObject *dpoeLogicLinkObj = NULL;

    if ((ret = cmsObj_get(MDMOID_D_PO_E_LOGIC_LINK, &iidStack, 0, (void **) &dpoeLogicLinkObj)) != CMSRET_SUCCESS)
    {
        EponSdkError("Failed to get dpoeLogicLinkObj, ret=%d", ret);
        return ret;
    }

    dpoeLogicLinkObj->cfgLinkNum = number;

    EponSdkDebug("dpoeLogicLinkObj cfgLinkNum = %d", dpoeLogicLinkObj->cfgLinkNum);
    ret = cmsObj_set(dpoeLogicLinkObj, &iidStack);
    cmsObj_free((void **)&dpoeLogicLinkObj);

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  dmDpoe_AddObjEntry
*  PURPOSE:   Add dynamic data model entry base on link id.
*  PARAMETERS:
*      link     - link id.
*      oid      - object id.
*      paramNbr - parameter number.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet dmDpoe_AddObjEntry(UINT32 link, MdmObjectId oid, UINT8 paramNbr)
{
    MdmObjParamInfo paramInfo;
    void *Obj;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    while (cmsObj_getNextFlags(oid, &iidStack, OGF_NO_VALUE_UPDATE, (void **)&Obj) ==
           CMSRET_SUCCESS)
    {
        ret = cmsObj_getNthParam(Obj, paramNbr, &paramInfo);
        /* instance already exist, exit. */
        if (!ret && ((*(UINT32 *)(paramInfo.val)) == link))
        {
            cmsObj_free((void **)&Obj);
            return CMSRET_SUCCESS;
        }
        cmsObj_free((void **)&Obj);
    }

    /* Add new instance. */
    if ((ret = cmsObj_addInstance(oid, &iidStack)) != CMSRET_SUCCESS)
    {
        EponSdkError("Could not create onu link stats intf, ret=%d", ret);
        return ret;
    }

    if ((ret = cmsObj_get(oid, &iidStack, OGF_NO_VALUE_UPDATE, (void **)&Obj)) != CMSRET_SUCCESS)
    {
        EponSdkError("could not get onu link stats intf object, ret=%d", ret);
        cmsObj_deleteInstance(oid, &iidStack);
        return ret;
    }

    cmsObj_setNthParam(Obj, paramNbr, &link);
    if ((ret = cmsObj_set(Obj, &iidStack)) != CMSRET_SUCCESS)
    {
        EponSdkError("could not set onu link stats intf object, ret=%d", ret);
        cmsObj_deleteInstance(oid, &iidStack);
    }

    cmsObj_free((void **)&Obj);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  dmDpoe_DeleteExtraObjEntry
*  PURPOSE:   Delete extra dynamic data model entry base on the link number.
*  PARAMETERS:
*      link     - link number.
*      oid      - object id.
*      paramNbr - parameter number.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet dmDpoe_DeleteExtraObjEntry(UINT32 linkNum, MdmObjectId oid, UINT8 paramNbr)
{
    MdmObjParamInfo paramInfo;
    void *Obj;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    InstanceIdStack savedIidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    while (cmsObj_getNextFlags(oid, &iidStack, OGF_NO_VALUE_UPDATE, (void **)&Obj) ==
           CMSRET_SUCCESS)
    {
        ret = cmsObj_getNthParam(Obj, paramNbr, &paramInfo);
        if (!ret && (*(UINT32 *)(paramInfo.val)) >= linkNum)
        {
            if ((ret = cmsObj_deleteInstance(oid, &iidStack)) != CMSRET_SUCCESS)
            {
                EponSdkError("could not delete link:%d stats intf object, ret=%d",
                             (*(UINT32 *)(paramInfo.val)), ret);
            }
            else
            {
                iidStack = savedIidStack;
            }
        }

        cmsObj_free((void **)&Obj);
        savedIidStack = iidStack;
    }
    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  dmDpoe_LinkDbUpdate
*  PURPOSE:   Update dynamic data model entry.
*  PARAMETERS:
*      linkNum - link number.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmDpoe_LinkDbUpdate(UINT8 linkNum)
{
    UINT8 link;

    dmDpoe_DeleteExtraLinkStatsEntry(linkNum);
    dmDpoe_DeleteExtraObjEntry(linkNum, MDMOID_D_PO_E_OAM_FRAME_RATE, 0);
    dmDpoe_DeleteExtraObjEntry(linkNum, MDMOID_D_PO_E_LLID_FORWARDING_STATE, 0);

    for (link = 0; link < linkNum; link++)
    {
        dmDpoe_AddLinkStatsEntry(link);
        dmDpoe_AddObjEntry(link, MDMOID_D_PO_E_OAM_FRAME_RATE, 0);
        dmDpoe_AddObjEntry(link, MDMOID_D_PO_E_LLID_FORWARDING_STATE, 0);
    }

    dmDpoe_UpdateLogicLinkNum(linkNum);
    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  dmDpoe_OamResetCountUpdate
*  PURPOSE:   Update Reset Count, each call add 1.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmDpoe_OamResetCountUpdate(void)
{
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;
    DPoEResetCountObject *dpoeResetCountObj = NULL;

    if ((ret = cmsObj_get(MDMOID_D_PO_E_RESET_COUNT, &iidStack, 0, (void **)&dpoeResetCountObj)) !=
        CMSRET_SUCCESS)
    {
        EponSdkError("Failed to get dpoeResetCountObj, ret=%d", ret);
        return ret;
    }

    dpoeResetCountObj->oamResetCount++;

    EponSdkDebug("dpoeResetCountObj oamResetCount = %llu", dpoeResetCountObj->oamResetCount);
    if ((ret = cmsObj_set(dpoeResetCountObj, &iidStack)) != CMSRET_SUCCESS)
    {
        cmsObj_free((void **)&dpoeResetCountObj);
        return ret;
    }
    cmsMgm_saveConfigToFlash();
    cmsObj_free((void **)&dpoeResetCountObj);

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  dmDpoe_DynLearnTableSizeUpdate
*  PURPOSE:   Update dynamic mac learning Max Table Size.
*  PARAMETERS:
*      tableSize - table size.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmDpoe_DynLearnMaxTableSizeUpdate(U16 tableMaxSize)
{
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;
    DPoEDynamicMacSettingObject *dpoeDynamicMacObject = NULL;

    if ((ret = cmsObj_get(MDMOID_D_PO_E_DYNAMIC_MAC_SETTING, &iidStack, 0,
                          (void **)&dpoeDynamicMacObject)) != CMSRET_SUCCESS)
    {
        EponSdkError("Failed to get dpoeDynamicMacObject, ret=%d", ret);
        return ret;
    }

    dpoeDynamicMacObject->dynamicMacLearningTableMaxSize = tableMaxSize;

    EponSdkDebug("dpoeDynamicMacObject tableSize = %d", dpoeDynamicMacObject->dynamicMacLearningTableMaxSize);
    ret = cmsObj_set(dpoeDynamicMacObject, &iidStack);
    cmsObj_free((void **)&dpoeDynamicMacObject);

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  dmDpoe_DynLearnAggregateLimitUpdate
*  PURPOSE:   Update dynamic mac learning Table Aggregate Limit.
*  PARAMETERS:
*      aggregateLimit - max aggregate num.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmDpoe_DynLearnAggregateLimitUpdate(U16 aggregateLimit)
{
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;
    DPoEDynamicMacSettingObject *dpoeDynamicMacObject = NULL;

    if ((ret = cmsObj_get(MDMOID_D_PO_E_DYNAMIC_MAC_SETTING, &iidStack, 0,
                          (void **)&dpoeDynamicMacObject)) != CMSRET_SUCCESS)
    {
        EponSdkError("Failed to get dpoeDynamicMacObject, ret=%d", ret);
        return ret;
    }

    dpoeDynamicMacObject->dynamicMacLearningAggregateLimit = aggregateLimit;

    EponSdkDebug("dpoeDynamicMacObject dynamicMacLearningAggregateLimit = %d",
                 dpoeDynamicMacObject->dynamicMacLearningAggregateLimit);
    ret = cmsObj_set(dpoeDynamicMacObject, &iidStack);
    cmsObj_free((void **)&dpoeDynamicMacObject);

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  dmDpoe_OnuRebootReadyUpdate
*  PURPOSE:   Update Onu Reboot Ready Status .
*  PARAMETERS:
*      isReady - is Ready or not.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmDpoe_OnuRebootReadyUpdate(UBOOL8 isReady)
{
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;
    DPoEOnuRebootReadyObject *onuRebootReadyObject = NULL;

    if ((ret = cmsObj_get(MDMOID_D_PO_E_ONU_REBOOT_READY, &iidStack, 0,
                          (void **)&onuRebootReadyObject)) != CMSRET_SUCCESS)
    {
        EponSdkError("Failed to get dpoeDynamicMacObject, ret=%d", ret);
        return ret;
    }

    if (isReady)
    {
        onuRebootReadyObject->status = 1; // Values of 1 for Ready, 2 for Not Ready

        EponSdkDebug("OnuRebootReadyObject status = %llu", onuRebootReadyObject->status);
        ret = cmsObj_set(onuRebootReadyObject, &iidStack);
    }

    cmsObj_free((void **)&onuRebootReadyObject);

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  dmDpoe_OnuS1InterfaceNameUpdate
*  PURPOSE:   Update S1 Interface Name
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmDpoe_OnuS1InterfaceNameUpdate(void)
{
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;
    DPoES1InterfacesObject *s1InterfacesObject = NULL;
    int i = 0;
    char nameList[1024] = {0};

    if ((ret = cmsObj_get(MDMOID_D_PO_E_S1_INTERFACES, &iidStack, 0,
                          (void **)&s1InterfacesObject)) != CMSRET_SUCCESS)
    {
        EponSdkError("Failed to get dpoeDynamicMacObject, ret=%d", ret);
        return ret;
    }

    for (i = 1; i <= s1InterfacesObject->total; i++)
    {
        strcat(nameList, EponDevGetIfName(i));
        strcat(nameList, "-");
    }

    CMSMEM_REPLACE_STRING(s1InterfacesObject->nameList, nameList);

    ret = cmsObj_set(s1InterfacesObject, &iidStack);
    cmsObj_free((void **)&s1InterfacesObject);

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  dmDpoe_UpdateOamRate
*  PURPOSE:   Update OAM rate objects.
*  PARAMETERS:
*      maxRate - Maximum OAM Frame Rate.
*      minRate - Minimum OAM Frame Rate.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmDpoe_UpdateOamRate(UINT8 maxRate, UINT8 minRate)
{
    DPoEOamFrameRateObject dpoeOamFrameRateObject;
    dpoeOamFrameRateObject.maxRate = maxRate;
    dpoeOamFrameRateObject.minRate = minRate;

    ldb_updateMultiDpoeObject(MDMOID_D_PO_E_OAM_FRAME_RATE, NULL, NULL, initDPoEOamFrameRateObject,
                              &dpoeOamFrameRateObject);

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  dmDpoe_UpdateLlidForwardingState
*  PURPOSE:   Update llid forwarding state objects.
*  PARAMETERS:
*      link   - Link ID
*      enable - Enable or Disable
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmDpoe_UpdateLlidForwardingState(UINT8 linkId, UINT8 enable)
{
    _DPoELlidForwardingStateObject *Obj = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    UBOOL8 found = FALSE;
    CmsRet ret = CMSRET_SUCCESS;

    while (cmsObj_getNextFlags(MDMOID_D_PO_E_LLID_FORWARDING_STATE, &iidStack, OGF_NO_VALUE_UPDATE,
                               (void **)&Obj) == CMSRET_SUCCESS)
    {
        if (Obj->linkId != linkId)
        {
            cmsObj_free((void **)&Obj);
        }
        else
        {
            found = TRUE;
            break;
        }
    }

    if (found)
    {
        Obj->forwardingState = enable;
        if ((ret = cmsObj_set(Obj, &iidStack)) != CMSRET_SUCCESS)
        {
            EponSdkError("could not set forwarding sate object, ret=%d", ret);
            cmsObj_deleteInstance(MDMOID_D_PO_E_ONU_LINK_STATISTICS, &iidStack);
        }
        cmsObj_free((void **)&Obj);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  dmDpoe_UpdateDpoePacketBufferCaps
*  PURPOSE:   Update packet buffer caps object.
*  PARAMETERS:
*      link   - Link ID
*      enable - Enable or Disable
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmDpoe_UpdateDpoePacketBufferCaps(OamDpoePacketBuffer *buf)
{
    DPoEOnuPacketBufferCapsObject dpoeOnuPacketBufferCapsObject;

    dpoeOnuPacketBufferCapsObject.upstreamQueues        = buf->up.queueCount;
    dpoeOnuPacketBufferCapsObject.upQueuesMaxPerLink    = buf->up.maxPerInst;
    dpoeOnuPacketBufferCapsObject.upQueueIncrement      = buf->up.inc;
    dpoeOnuPacketBufferCapsObject.downstreamQueues      = buf->dn.queueCount;
    dpoeOnuPacketBufferCapsObject.dnQueuesMaxPerPort    = buf->dn.maxPerInst;
    dpoeOnuPacketBufferCapsObject.dnQueueIncrement      = buf->dn.inc;
    dpoeOnuPacketBufferCapsObject.totalPacketBuffer     = buf->totalBuf;
    dpoeOnuPacketBufferCapsObject.upPacketBuffer        = buf->upBuf;
    dpoeOnuPacketBufferCapsObject.dnPacketBuffer        = buf->dnBuf;

    ldb_updateSingleDpoeObject(MDMOID_D_PO_E_ONU_PACKET_BUFFER_CAPS, NULL, NULL,
                               initDPoEOnuPacketBufferCapsObject, &dpoeOnuPacketBufferCapsObject);

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  dmDpoe_UpdateMaxLogicalLinks
*  PURPOSE:   Update max logic links object.
*  PARAMETERS:
*      biDir  - Bidirection Link Nums
*      dnOnly - Downstream Link Nums
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmDpoe_UpdateMaxLogicalLinks(UINT8 biDir, UINT8 dnOnly)
{
    DPoEMaxLogicalLinksObject dpoeMaxLogicalLinksObject;
    dpoeMaxLogicalLinksObject.bidirectional = biDir;
    dpoeMaxLogicalLinksObject.downstreamonly = dnOnly;

    ldb_updateSingleDpoeObject(MDMOID_D_PO_E_MAX_LOGICAL_LINKS, NULL, NULL,
                               InitDPoEMaxLogicalLinksObject, &dpoeMaxLogicalLinksObject);

    return CMSRET_SUCCESS;
}
#else
CmsRet dmDpoe_initDataModel(EponDevInfo *devInfo)
{
    return CMSRET_SUCCESS;
}

CmsRet dmDpoe_LinkDbUpdate(UINT8 linkNum)
{
    return CMSRET_SUCCESS;
}

CmsRet dmDpoe_OamResetCountUpdate(void)
{
    return CMSRET_SUCCESS;
}

CmsRet dmDpoe_DynLearnMaxTableSizeUpdate(U16 tableSize)
{
    return CMSRET_SUCCESS;
}

CmsRet dmDpoe_DynLearnAggregateLimitUpdate(U16 aggregateLimit)
{
    return CMSRET_SUCCESS;
}

CmsRet dmDpoe_OnuRebootReadyUpdate(UBOOL8 isReady)
{
    return CMSRET_SUCCESS;
}

CmsRet dmDpoe_OnuS1InterfaceNameUpdate(void)
{
    return CMSRET_SUCCESS;
}

CmsRet dmDpoe_UpdateOamRate(UINT8 maxRate, UINT8 minRate)
{
    return CMSRET_SUCCESS;
}

CmsRet dmDpoe_UpdateDpoePacketBufferCaps(OamDpoePacketBuffer *buf)
{
    return CMSRET_SUCCESS;
}

CmsRet dmDpoe_UpdateMaxLogicalLinks(UINT8 biDir, UINT8 dnOnly)
{
    return CMSRET_SUCCESS;
}

CmsRet dmDpoe_UpdateLlidForwardingState(UINT8 linkId, UINT8 enable)
{
    return CMSRET_SUCCESS;
}

#endif
