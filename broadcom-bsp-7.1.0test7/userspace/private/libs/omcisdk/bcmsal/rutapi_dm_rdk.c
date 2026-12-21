/***********************************************************************
 *
 *  Copyright (c) 2020 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2020:proprietary:omcid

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
*      GPON data model implementation.
*
*****************************************************************************/

#if defined(DMP_XPON_RDK_DM_1)

/* ---- Include Files ----------------------------------------------------- */

#include "omcicfg_defs.h"
#include "owsvc_api.h"
#include "owrut_defs.h"
#include "owrut_ldb.h"
#include "owrut_util.h"
#include "owrut_bcmapi.h"
#include "bcm_retcodes.h"
#include "opticaldet_ioctl.h"
#include "bcm_optrx.h"
#include "gponctl_api.h"

/* CMS/BDK-specific header files. */
#include "mdm_validstrings.h"
#include "cms_core.h"


/* ---- Private Constants and Types --------------------------------------- */

/* GPON nominal line rate. */
#define LINE_RATE_1G    1244160
#define LINE_RATE_2G    2488320
#define LINE_RATE_10G   9953280
#define LINE_RATE_25G   24883200
#define LINE_RATE_50G   49766400

#define ALARM_ACTIVE    "Active"
#define ALARM_INACTIVE  "Inactive"

#define GEM_UNIDIRECTIONAL "Unidirectional"
#define GEM_BIDIRECTIONAL  "Bidirectional"

typedef struct
{
    GponPhysicalMediaObject phyMediaObj;
    GponPloamObject ploamObj;
    GponPloamRegistrationTimersObject ploamRegTimersObj;
    GponTcLayerStatusObject tcLayerStatusObj;
} GponDbInitData;

#define XPON_GEMPORT_TYPES \
{ \
    MDMVS_UNICAST, \
    MDMVS_MULTICAST, \
    MDMVS_BROADCAST \
}

#define XPON_GEMPORT_DIR \
{ \
    "N/A", \
    GEM_UNIDIRECTIONAL, \
    GEM_UNIDIRECTIONAL, \
    GEM_BIDIRECTIONAL \
}


/* ---- Macro API definitions --------------------------------------------- */

#define matchValue(_buf, _value) \
  !cmsUtl_strncasecmp((const char*)_buf, _value, strlen(_value))

#define getGponWanIfName()      OMCI_VEIP_IF_NAME
#define getOnuTcStatusName(s)   (s == GPONIF_STATUS_UP)? MDMVS_UP : MDMVS_DOWN
#define getOnuOmciStatusName(s) (s == TRUE) ? MDMVS_UP : MDMVS_DOWN
#define getUsDirName()          MDMVS_UPSTREAM
#define getDsDirName()          MDMVS_DOWNSTREAM

#define updateEthFlowObj(_oid, _iidStackP, _ethFlowObj) \
{ \
    GponGemEthFlowIngressObject *_ethFlowObjP = NULL; \
    CmsRet _ret = CMSRET_SUCCESS; \
 \
    _ret = cmsObj_get(_oid, _iidStackP, OGF_NO_VALUE_UPDATE, (void**)&_ethFlowObjP); \
    if (_ret != CMSRET_SUCCESS) \
    { \
        omciLog_error("Get oid %u failed, ret=%d", _oid, _ret); \
    } \
    else \
    { \
        CMSMEM_REPLACE_STRING(_ethFlowObjP->tagged, _ethFlowObj.tagged); \
        if ((_ret = cmsObj_set(_ethFlowObjP, _iidStackP)) != CMSRET_SUCCESS) \
        { \
            omciLog_error("cmsObj_set() failed, oid=%u, ret=%d", _oid, _ret); \
        } \
        cmsObj_free((void**)&_ethFlowObjP); \
    } \
}

#define updateVlanObj(_oid, _iidStackP, _vlanData) \
{ \
    GponGemEthFlowEgressCVlanObject *_vlanObjP = NULL; \
    CmsRet _ret = CMSRET_SUCCESS; \
 \
    _ret = cmsObj_get(_oid, _iidStackP, OGF_NO_VALUE_UPDATE, (void**)&_vlanObjP); \
    if (_ret != CMSRET_SUCCESS) \
    { \
        omciLog_error("Get oid %u failed, ret=%d", _oid, _ret); \
    } \
    else \
    { \
        _vlanObjP->vid = _vlanData.vid; \
        _vlanObjP->pcp = _vlanData.pcp; \
        _vlanObjP->dei = _vlanData.dei; \
        if ((_ret = cmsObj_set(_vlanObjP, _iidStackP)) != CMSRET_SUCCESS) \
        { \
            omciLog_error("cmsObj_set() failed, oid=%u, ret=%d", _oid, _ret); \
        } \
        cmsObj_free((void**)&_vlanObjP); \
    } \
}

#define getGemDirStr(_dir) (xponGemPortDir[(_dir)])
#define getGemPortTypeStr(_t) (xponGemPortTypes[(_t)])


/* ---- Private Function Prototypes --------------------------------------- */

/* Functions related to the GPON data model exposed to the system. */
static char* getGponIfTypeName(UINT32 ifType);
static UINT32 getGponIfLineRate(UINT32 ifType, UBOOL8 isDs);
static void initPhysicalMediaObj(void *objP, void *dataP);
static void updateRxTxPowerObj(void *objP, void *dataP);
static void updateVoltageObj(void *objP, void *dataP);
static void updateBiasObj(void *objP, void *dataP);
static void updateTempObj(void *objP, void *dataP);
static void updatePmThrObj(void *objP, void *dataP);
static void initPloamObj(void *objP, void *dataP);
static void initPloamRegTimersObj(void *objP, void *dataP);
static void updatePloamObj(void *objP, void *dataP);
static void initTcLayerStatusObj(void *objP, void *dataP);
static void updateTcLayerStatusObj(void *objP, void *dataP);
static void initWanLinkStatusObj(void *objP, void *dataP);
static void updateWanLinkObjTcStatus(void *objP, void *dataP);
static void updateWanLinkObjOmciStatus(void *objP, void *dataP);
static UBOOL8 cmpGponGemStatObj(void *objP, void *dataP);
static void updateGponGemStatObj(void *objP, void *dataP);
#if defined(DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1)
static UBOOL8 cmpVeipStatObj(void *objP, void *dataP);
static void updateVeipStatObj(void *objP, void *dataP);
static void initVeipObj(void *objP, void *dataP);
static void updateVeipObj(void *objP, void *dataP);
static void updateVeipObjOperStatus(void *objP, void *dataP);
static void initTr069MgmtServerObj(void *objP, void *dataP);
static UBOOL8 cmpTr069MgmtServerObj(void *objP, void *dataP);
static void updateTr069MgmtServerObj(void *objP, void *dataP);
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
static void updateTcLayerAlarmsObj(void *objP, void *dataP);


/* ---- Private Variables ------------------------------------------------- */

static char *xponGemPortTypes[] = XPON_GEMPORT_TYPES;
static char *xponGemPortDir[] = XPON_GEMPORT_DIR;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  getGponIfTypeName
*  PURPOSE:   Get GPON interface type name.
*  PARAMETERS:
*      ifTypeP - GPON interface type.
*  RETURNS:
*      Name.
*  NOTES:
*      None.
*****************************************************************************/
static char* getGponIfTypeName(UINT32 ifType)
{
    switch (ifType)
    {
        case OMCI_CPTYPE_GPON_2488_1244:
            return MDMVS_GPON;
            break;
        case OMCI_CPTYPE_XGPON_10G2488:
            return MDMVS_XG_PON;
            break;
        case OMCI_CPTYPE_XGPON_10G10:
            return MDMVS_XGS_PON;
            break;
        case OMCI_CPTYPE_MSA25G25:
            return MDMVS_25GS_PON;
            break;
        case OMCI_CPTYPE_HSP50G50:
        case OMCI_CPTYPE_HSP50G25:
            return MDMVS_HS_PON;
            break;
        case OMCI_CPTYPE_TWDMPON_10G2:
        case OMCI_CPTYPE_TWDMPON_10G10:
        case OMCI_CPTYPE_TWDMPON_2G2:
            return MDMVS_NG_PON2;
            break;
        default:
            break;
    }

    return MDMVS_GPON;
}

/*****************************************************************************
*  FUNCTION:  getGponIfLineRate
*  PURPOSE:   Get GPON interface nominal line rate.
*  PARAMETERS:
*      ifTypeP - GPON interface type.
*      isDs - whether it is downstream direction.
*  RETURNS:
*      Line rate.
*  NOTES:
*      None.
*****************************************************************************/
static UINT32 getGponIfLineRate(UINT32 ifType, UBOOL8 isDs)
{
    switch (ifType)
    {
        case OMCI_CPTYPE_GPON_2488_1244:
            return (isDs == TRUE) ? LINE_RATE_2G : LINE_RATE_1G;
            break;
        case OMCI_CPTYPE_XGPON_10G2488:
            return (isDs == TRUE) ? LINE_RATE_10G : LINE_RATE_2G;
            break;
        case OMCI_CPTYPE_XGPON_10G10:
            return LINE_RATE_10G;
            break;
        case OMCI_CPTYPE_MSA25G25:
            return LINE_RATE_25G;
            break;
        case OMCI_CPTYPE_HSP50G50:
            return LINE_RATE_50G;
            break;
        case OMCI_CPTYPE_HSP50G25:
            return (isDs == TRUE) ? LINE_RATE_50G : LINE_RATE_25G;
            break;
        case OMCI_CPTYPE_TWDMPON_10G2:
            return (isDs == TRUE) ? LINE_RATE_10G : LINE_RATE_2G;
            break;
        case OMCI_CPTYPE_TWDMPON_10G10:
            return LINE_RATE_10G;
            break;
        case OMCI_CPTYPE_TWDMPON_2G2:
            return LINE_RATE_2G;
            break;
        default:
            break;
    }

    return LINE_RATE_10G;
}

/*****************************************************************************
*  FUNCTION:  initPhysicalMediaObj
*  PURPOSE:   Initialize the GponPhysicalMediaObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initPhysicalMediaObj(void *objP, void *dataP)
{
    GponPhysicalMediaObject *srcP = (GponPhysicalMediaObject*)dataP;
    GponPhysicalMediaObject *dstP = (GponPhysicalMediaObject*)objP;

    CMSMEM_REPLACE_STRING(dstP->status, srcP->status);
    CMSMEM_REPLACE_STRING(dstP->cage, srcP->cage);
    CMSMEM_REPLACE_STRING(dstP->moduleVendor, srcP->moduleVendor);
    CMSMEM_REPLACE_STRING(dstP->moduleName, srcP->moduleName);
    CMSMEM_REPLACE_STRING(dstP->moduleVersion, srcP->moduleVersion);
    CMSMEM_REPLACE_STRING(dstP->moduleFirmwareVersion, srcP->moduleFirmwareVersion);
    CMSMEM_REPLACE_STRING(dstP->ponMode, srcP->ponMode);
    CMSMEM_REPLACE_STRING(dstP->connector, srcP->connector);
    dstP->nominalBitRateDownstream = srcP->nominalBitRateDownstream;
    dstP->nominalBitRateUpstream = srcP->nominalBitRateUpstream;
    dstP->enable = srcP->enable;
    dstP->upstream = srcP->upstream;

    /*
     * The assumptions here are:
     * - For an optical module replacement, omcid restart is required.
     * - Once an opitcal module is installed, the status does not change.
     */
    dstP->X_BROADCOM_COM_LastChange = cmsTms_getSeconds();
}

/*****************************************************************************
*  FUNCTION:  initPloamObj
*  PURPOSE:   Initialize the GponPloamObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      In the GponPloamObject, onuId and registrationState values may change
*      at run-time, they are updated by owapi_rut_updateTcLayerStatus().
*      The following parameters vary per-ONU, but never change once created:
*      - vendorId, serialNumber.
*****************************************************************************/
static void initPloamObj(void *objP, void *dataP)
{
    GponPloamObject *srcP = (GponPloamObject*)dataP;
    GponPloamObject *dstP = (GponPloamObject*)objP;

    CMSMEM_REPLACE_STRING(dstP->vendorId, srcP->vendorId);
    CMSMEM_REPLACE_STRING(dstP->serialNumber, srcP->serialNumber);
}

/*****************************************************************************
*  FUNCTION:  initPloamRegTimersObj
*  PURPOSE:   Initialize the GponPloamRegistrationTimersObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      In the GponPloamRegistrationTimersObject, the TO1 and TO2 parameters
*      vary per-ONU, but never change once created.
*****************************************************************************/
static void initPloamRegTimersObj(void *objP, void *dataP)
{
    GponPloamRegistrationTimersObject *srcP = (GponPloamRegistrationTimersObject*)dataP;
    GponPloamRegistrationTimersObject *dstP = (GponPloamRegistrationTimersObject*)objP;

    dstP->TO1 = srcP->TO1;
    dstP->TO2 = srcP->TO2;
}

/*****************************************************************************
*  FUNCTION:  updatePloamObj
*  PURPOSE:   Update the GponPloamObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updatePloamObj(void *objP, void *dataP)
{
    GponPloamObject *srcP = (GponPloamObject*)dataP;
    GponPloamObject *dstP = (GponPloamObject*)objP;

    dstP->onuId = srcP->onuId;
    CMSMEM_REPLACE_STRING(dstP->registrationState, srcP->registrationState);
}

/*****************************************************************************
*  FUNCTION:  initTcLayerStatusObj
*  PURPOSE:   Initialize the GponTcLayerStatusObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initTcLayerStatusObj(void *objP, void *dataP)
{
    GponTcLayerStatusObject *srcP = (GponTcLayerStatusObject*)dataP;
    GponTcLayerStatusObject *dstP = (GponTcLayerStatusObject*)objP;

    /*
     * The following parameters vary per-ONU, but never change once created:
     * ifType, serialNumber.
     */
    CMSMEM_REPLACE_STRING(dstP->ifType, srcP->ifType);
    CMSMEM_REPLACE_STRING(dstP->serialNumber, srcP->serialNumber);
}

/*****************************************************************************
*  FUNCTION:  updateTcLayerStatusObj
*  PURPOSE:   Update the GponTcLayerStatusObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateTcLayerStatusObj(void *objP, void *dataP)
{
    GponTcLayerStatusObject *srcP = (GponTcLayerStatusObject*)dataP;
    GponTcLayerStatusObject *dstP = (GponTcLayerStatusObject*)objP;

    dstP->onuState = srcP->onuState;
    dstP->onuId = srcP->onuId;
}

/*****************************************************************************
*  FUNCTION:  initWanLinkStatusObj
*  PURPOSE:   Initialize the GponWanLinkStatusObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initWanLinkStatusObj(void *objP, void *dataP)
{
    GponWanLinkStatusObject *srcP = (GponWanLinkStatusObject*)dataP;
    GponWanLinkStatusObject *dstP = (GponWanLinkStatusObject*)objP;

    CMSMEM_REPLACE_STRING(dstP->ifName, srcP->ifName);
    CMSMEM_REPLACE_STRING(dstP->tcStatus, srcP->tcStatus);
    CMSMEM_REPLACE_STRING(dstP->omciStatus, srcP->omciStatus);
}

/*****************************************************************************
*  FUNCTION:  updateWanLinkObjTcStatus
*  PURPOSE:   Update the TC layer status in GponWanLinkStatusObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateWanLinkObjTcStatus(void *objP, void *dataP)
{
    GponWanLinkStatusObject *srcP = (GponWanLinkStatusObject*)dataP;
    GponWanLinkStatusObject *dstP = (GponWanLinkStatusObject*)objP;

    CMSMEM_REPLACE_STRING(dstP->tcStatus, srcP->tcStatus);
}

/*****************************************************************************
*  FUNCTION:  updateWanLinkObjOmciStatus
*  PURPOSE:   Update the OMCI layer status in GponWanLinkStatusObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateWanLinkObjOmciStatus(void *objP, void *dataP)
{
    GponWanLinkStatusObject *srcP = (GponWanLinkStatusObject*)dataP;
    GponWanLinkStatusObject *dstP = (GponWanLinkStatusObject*)objP;

    CMSMEM_REPLACE_STRING(dstP->omciStatus, srcP->omciStatus);
}

/*****************************************************************************
*  FUNCTION:  cmpGponGemStatObj
*  PURPOSE:   Compare the GponGemStatObject, used by the traversal function.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data (GEM port).
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 cmpGponGemStatObj(void *objP, void *dataP)
{
    GponGemStatObject *srcP = (GponGemStatObject*)dataP;
    GponGemStatObject *dstP = (GponGemStatObject*)objP;
    UBOOL8 found = (srcP->portId == dstP->portId) ? TRUE : FALSE;

    return found;
}

/*****************************************************************************
*  FUNCTION:  updateGponGemStatObj
*  PURPOSE:   Update the GponGemStatObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data (GEM port).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateGponGemStatObj(void *objP, void *dataP)
{
    GponGemStatObject *srcP = (GponGemStatObject*)dataP;
    GponGemStatObject *dstP = (GponGemStatObject*)objP;

    dstP->portId = srcP->portId;

    CMSMEM_REPLACE_STRING(dstP->trafficType, srcP->trafficType);
    CMSMEM_REPLACE_STRING(dstP->type, srcP->type);
}

#if defined(DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1)

/*****************************************************************************
*  FUNCTION:  cmpVeipStatObj
*  PURPOSE:   Compare the GponVeipStatObject, used by the traversal function.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data (ifName and direction).
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 cmpVeipStatObj(void *objP, void *dataP)
{
    UBOOL8 found = matchValue(((GponVeipStatObject*)objP)->ifName,
      ((GponVeipStatObject*)dataP)->ifName) &&
      matchValue(((GponVeipStatObject*)objP)->direction,
      ((GponVeipStatObject*)dataP)->direction);

    return found;
}

/*****************************************************************************
*  FUNCTION:  updateVeipStatObj
*  PURPOSE:   Update the GponVeipStatObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data (ifName and direction).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateVeipStatObj(void *objP, void *dataP)
{
    CMSMEM_REPLACE_STRING(((GponVeipStatObject*)objP)->ifName,
      (((GponVeipStatObject*)dataP)->ifName));
    CMSMEM_REPLACE_STRING(((GponVeipStatObject*)objP)->direction,
      (((GponVeipStatObject*)dataP)->direction));
}

/*****************************************************************************
*  FUNCTION:  initVeipObj
*  PURPOSE:   Initialize the GponVeipObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initVeipObj(void *objP, void *dataP)
{
    ((GponVeipObject*)objP)->meId =
      ((GponVeipObject*)dataP)->meId;
}

/*****************************************************************************
*  FUNCTION:  updateVeipObj
*  PURPOSE:   Update the GponVeipObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateVeipObj(void *objP, void *dataP)
{
    GponVeipObject *srcP = (GponVeipObject*)dataP;
    GponVeipObject *dstP = (GponVeipObject*)objP;

    CMSMEM_REPLACE_STRING(dstP->administrativeState, srcP->administrativeState);
    CMSMEM_REPLACE_STRING(dstP->interDomainName, srcP->interDomainName);
}

/*****************************************************************************
*  FUNCTION:  updateVeipObjOperStatus
*  PURPOSE:   Update the operational state in GponVeipObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateVeipObjOperStatus(void *objP, void *dataP)
{
    GponVeipObject *srcP = (GponVeipObject*)dataP;
    GponVeipObject *dstP = (GponVeipObject*)objP;

    CMSMEM_REPLACE_STRING(dstP->operationalState, srcP->operationalState);
}

/*****************************************************************************
*  FUNCTION:  initTr069MgmtServerObj
*  PURPOSE:   Initialize GponTr069MgmtServerObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initTr069MgmtServerObj(void *objP, void *dataP)
{
    GponTr069MgmtServerObject *srcP = (GponTr069MgmtServerObject*)dataP;
    GponTr069MgmtServerObject *dstP = (GponTr069MgmtServerObject*)objP;

    dstP->managedEntityId = srcP->managedEntityId;
    dstP->administrativeState = srcP->administrativeState;
    dstP->associatedTag = srcP->associatedTag;
}

/*****************************************************************************
*  FUNCTION:  cmpTr069MgmtServerObj
*  PURPOSE:   Compare the GponTr069MgmtServerObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      TRUE found match, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 cmpTr069MgmtServerObj(void *objP, void *dataP)
{
    GponTr069MgmtServerObject *srcP = (GponTr069MgmtServerObject*)dataP;
    GponTr069MgmtServerObject *dstP = (GponTr069MgmtServerObject*)objP;

    return (srcP->managedEntityId == dstP->managedEntityId);
}

/*****************************************************************************
*  FUNCTION:  updateTr069MgmtServerObj
*  PURPOSE:   Update the GponTr069MgmtServerObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateTr069MgmtServerObj(void *objP, void *dataP)
{
    GponTr069MgmtServerObject *srcP = (GponTr069MgmtServerObject*)dataP;
    GponTr069MgmtServerObject *dstP = (GponTr069MgmtServerObject*)objP;

    dstP->administrativeState = srcP->administrativeState;
    dstP->associatedTag = srcP->associatedTag;

    CMSMEM_REPLACE_STRING(dstP->acsNetworkAddress, srcP->acsNetworkAddress);
}


#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

/*****************************************************************************
*  FUNCTION:  updateRxTxPowerObj
*  PURPOSE:   Update the GponPhysicalMediaRxPowerObject or
*             GponPhysicalMediaTxPowerObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      GponPhysicalMediaRxPowerObject and GponPhysicalMediaTxPowerObject
*      share the same data structure.
*****************************************************************************/
static void updateRxTxPowerObj(void *objP, void *dataP)
{
    GponPhysicalMediaRxPowerObject *srcP = (GponPhysicalMediaRxPowerObject*)dataP;
    GponPhysicalMediaRxPowerObject *dstP = (GponPhysicalMediaRxPowerObject*)objP;

    dstP->signalLevel = srcP->signalLevel;
}

/*****************************************************************************
*  FUNCTION:  updateVoltageObj
*  PURPOSE:   Update the GponPhysicalMediaVoltageObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateVoltageObj(void *objP, void *dataP)
{
    GponPhysicalMediaVoltageObject *srcP = (GponPhysicalMediaVoltageObject*)dataP;
    GponPhysicalMediaVoltageObject *dstP = (GponPhysicalMediaVoltageObject*)objP;

    dstP->voltageLevel = srcP->voltageLevel;
}

/*****************************************************************************
*  FUNCTION:  updateBiasObj
*  PURPOSE:   Update the GponPhysicalMediaBiasObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateBiasObj(void *objP, void *dataP)
{
    GponPhysicalMediaBiasObject *srcP = (GponPhysicalMediaBiasObject*)dataP;
    GponPhysicalMediaBiasObject *dstP = (GponPhysicalMediaBiasObject*)objP;

    dstP->currentBias = srcP->currentBias;
}

/*****************************************************************************
*  FUNCTION:  updateTempObj
*  PURPOSE:   Update the GponPhysicalMediaTempObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateTempObj(void *objP, void *dataP)
{
    GponPhysicalMediaTempObject *srcP = (GponPhysicalMediaTempObject*)dataP;
    GponPhysicalMediaTempObject *dstP = (GponPhysicalMediaTempObject*)objP;

    dstP->currentTemp = srcP->currentTemp;
}

/*****************************************************************************
*  FUNCTION:  updatePmThrObj
*  PURPOSE:   Update the GponPhysicalMediaPmThrObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updatePmThrObj(void *objP, void *dataP)
{
    GponPhysicalMediaPmThrObject *srcP = (GponPhysicalMediaPmThrObject*)dataP;
    GponPhysicalMediaPmThrObject *dstP = (GponPhysicalMediaPmThrObject*)objP;

    dstP->signalFail = srcP->signalFail;
    dstP->signalDegrade = srcP->signalDegrade;
}

/*****************************************************************************
*  FUNCTION:  updateTcLayerAlarmsObj
*  PURPOSE:   Update the GponPhysicalMediaAlarmsObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateTcLayerAlarmsObj(void *objP, void *dataP)
{
    GponPhysicalMediaAlarmsObject *srcP = (GponPhysicalMediaAlarmsObject*)dataP;
    GponPhysicalMediaAlarmsObject *dstP = (GponPhysicalMediaAlarmsObject*)objP;

    CMSMEM_REPLACE_STRING(dstP->LOS, srcP->LOS);
    CMSMEM_REPLACE_STRING(dstP->LOF, srcP->LOF);
    CMSMEM_REPLACE_STRING(dstP->SF, srcP->SF);
    CMSMEM_REPLACE_STRING(dstP->SD, srcP->SD);
    CMSMEM_REPLACE_STRING(dstP->LCDG, srcP->LCDG);
    CMSMEM_REPLACE_STRING(dstP->TF, srcP->TF);
    CMSMEM_REPLACE_STRING(dstP->SUF, srcP->SUF);
    CMSMEM_REPLACE_STRING(dstP->MEM, srcP->MEM);
    CMSMEM_REPLACE_STRING(dstP->DACT, srcP->DACT);
    CMSMEM_REPLACE_STRING(dstP->DIS, srcP->DIS);
    CMSMEM_REPLACE_STRING(dstP->MIS, srcP->MIS);
    CMSMEM_REPLACE_STRING(dstP->PEE, srcP->PEE);
    CMSMEM_REPLACE_STRING(dstP->RDI, srcP->RDI);
    CMSMEM_REPLACE_STRING(dstP->LODS, srcP->LODS);
}

/*****************************************************************************
*  FUNCTION:  dmRDK_addAutoObjectByKey
*  PURPOSE:   Add a GPON object instance.
*  PARAMETERS:
*      oid - object ID (not OMCI ME class ID).
*      keyP - pointer to the key that uniquely identifies the instance.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmRDK_updateOmciGemDataInDb(UINT16 gemPortId, OmciGemCfg *cfgP)
{
    GponGemStatObject gemObj;
    CmsRet ret = CMSRET_SUCCESS;

    if ((cfgP->dir > OMCI_FLOW_BOTH) ||
      (cfgP->gemPortType > OMCI_SERVICE_BROADCAST))
    {
        omciLog_error("Invalid dir %u or gemPortType %u",
          cfgP->dir, cfgP->gemPortType);
        return CMSRET_INVALID_ARGUMENTS;
    }

    gemObj.portId = gemPortId;
    gemObj.trafficType = getGemDirStr(cfgP->dir);
    gemObj.type = getGemPortTypeStr(cfgP->gemPortType);

    omciCmsAcquireLockRetOnErr();

    if (cfgP->action == OMCI_ACTION_CREATE)
    {
        ret = ldb_addCommonGponObject(MDMOID_GPON_GEM_STAT,
          cmpGponGemStatObj, &gemObj, updateGponGemStatObj, &gemObj);
    }
    else if (cfgP->action == OMCI_ACTION_EDIT)
    {
        ret = ldb_updateCommonGponObject(MDMOID_GPON_GEM_STAT,
          cmpGponGemStatObj, &gemObj, updateGponGemStatObj, &gemObj);
    }
    else if (cfgP->action == OMCI_ACTION_DELETE)
    {
        ret = ldb_delCommonGponObject(MDMOID_GPON_GEM_STAT,
          cmpGponGemStatObj, &gemObj);
    }
    else
    {
        ret = CMSRET_INVALID_ARGUMENTS;
        omciLog_error("Invalid action %u", cfgP->action);
    }

    omciCmsReleaseLock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  dmRDK_deleteAllGemDataInDb
*  PURPOSE:   Delete all GEM stat objects from the GPON DM in a single pass.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Designed for the MIB reset path. Eliminates the O(N^2) cost of
*      N individual ldb_delCommonGponObject() calls by sweeping through
*      all MDMOID_GPON_GEM_STAT instances in one O(N) traversal.
*****************************************************************************/
CmsRet dmRDK_deleteAllGemDataInDb(void)
{
    CmsRet ret = CMSRET_SUCCESS;

    omciCmsAcquireLockRetOnErr();

    ret = ldb_delAllCommonGponObjects(MDMOID_GPON_GEM_STAT);

    omciCmsReleaseLock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  initGponDataModel
*  PURPOSE:   Initialize the GPON data model, which includes
*             GPON/OMCI status and statistics exposed to other software
*             components. Note GPON data model and OMCI MIB are different.
*  PARAMETERS:
*      gponDbInitDataP - pointer to GponDbInitData.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet initGponDataModel(GponDbInitData *gponDbInitDataP)
{
    /* Initialize the GponPhysicalMediaObject parameters. */
    ldb_addCommonGponObject(MDMOID_GPON_PHYSICAL_MEDIA, NULL, NULL,
      initPhysicalMediaObj, &gponDbInitDataP->phyMediaObj);

    /* Initialize the GponPloamObject parameters. */
    ldb_updateSingleGponObject(MDMOID_GPON_PLOAM, NULL, NULL,
      initPloamObj, &gponDbInitDataP->ploamObj);

    /* Initialize the GponPloamRegistrationTimersObject parameters. */
    ldb_updateSingleGponObject(MDMOID_GPON_PLOAM_REGISTRATION_TIMERS, NULL, NULL,
      initPloamRegTimersObj, &gponDbInitDataP->ploamRegTimersObj);

    /* Initialize the GponTcLayerStatusObject parameters. */
    ldb_addCommonGponObject(MDMOID_GPON_TC_LAYER_STATUS, NULL, NULL,
      initTcLayerStatusObj, &gponDbInitDataP->tcLayerStatusObj);

    /* Initialize the GponWanLinkStatusObject parameters. */
    {
        GponWanLinkStatusObject obj;

        obj.ifName = getGponWanIfName();
        obj.tcStatus = getOnuTcStatusName(GPONIF_STATUS_DOWN);
        obj.omciStatus = getOnuOmciStatusName(FALSE);
        ldb_addCommonGponObject(MDMOID_GPON_WAN_LINK_STATUS,
          NULL, NULL, initWanLinkStatusObj, &obj);
    }

#if defined(DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1)
    /* Initialize the GponVeipObject parameters. */
    {
        GponVeipObject obj;

        obj.meId = OMCI_FIRST_VEIP_MEID;

        ldb_addCommonGponObject(MDMOID_GPON_VEIP,
          NULL, NULL, initVeipObj, &obj);
    }

    /* Initialize the GponVeipStatObject parameters. */
    {
        GponVeipStatObject obj;

        obj.ifName = getGponWanIfName();
        obj.direction = getUsDirName();

        /* Upstream instance. */
        ldb_addCommonGponObject(MDMOID_GPON_VEIP_STAT,
          NULL, NULL, updateVeipStatObj, &obj);

        /* Downstream instance. */
        obj.direction = getDsDirName();
        ldb_addCommonGponObject(MDMOID_GPON_VEIP_STAT,
          cmpVeipStatObj, &obj, updateVeipStatObj, &obj);
    }
#endif

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  dmRDK_updateOpticalTrxDataInDb
*  PURPOSE:   Update the optical transceiver data in the GPON DB.
*  PARAMETERS:
*      opticalTrxDataP - pointer to the optical transceiver data.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmRDK_updateOpticalTrxDataInDb(GponOpticalTrxData *opticalTrxDataP)
{
    GponPhysicalMediaRxPowerObject rxPowerObj = {0};
    GponPhysicalMediaTxPowerObject txPowerObj = {0};
    GponPhysicalMediaVoltageObject voltageObj = {0};
    GponPhysicalMediaBiasObject biasObj = {0};
    GponPhysicalMediaTempObject tempObj = {0};
    CmsRet ret = CMSRET_SUCCESS;

    omciCmsAcquireLockRetOnErr();

    rxPowerObj.signalLevel = opticalTrxDataP->rxPower;
    ret = ldb_updateCommonGponObject(MDMOID_GPON_PHYSICAL_MEDIA_RX_POWER,
      NULL, NULL, updateRxTxPowerObj, &rxPowerObj);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("updateCommonGponObject() failed, oid=%u, ret=%d",
          MDMOID_GPON_PHYSICAL_MEDIA_RX_POWER, ret);
    }

    txPowerObj.signalLevel = opticalTrxDataP->txPower;
    ret = ldb_updateCommonGponObject(MDMOID_GPON_PHYSICAL_MEDIA_TX_POWER,
      NULL, NULL, updateRxTxPowerObj, &txPowerObj);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("updateCommonGponObject() failed, oid=%u, ret=%d",
          MDMOID_GPON_PHYSICAL_MEDIA_TX_POWER, ret);
    }

    voltageObj.voltageLevel = opticalTrxDataP->voltage;
    ret = ldb_updateCommonGponObject(MDMOID_GPON_PHYSICAL_MEDIA_VOLTAGE,
      NULL, NULL, updateVoltageObj, &voltageObj);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("updateCommonGponObject() failed, oid=%u, ret=%d",
          MDMOID_GPON_PHYSICAL_MEDIA_VOLTAGE, ret);
    }

    biasObj.currentBias = opticalTrxDataP->biasCurrent;
    ret = ldb_updateCommonGponObject(MDMOID_GPON_PHYSICAL_MEDIA_BIAS,
      NULL, NULL, updateBiasObj, &biasObj);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("updateCommonGponObject() failed, oid=%u, ret=%d",
          MDMOID_GPON_PHYSICAL_MEDIA_BIAS, ret);
    }

    tempObj.currentTemp = opticalTrxDataP->temperature;
    ret = ldb_updateCommonGponObject(MDMOID_GPON_PHYSICAL_MEDIA_TEMP,
      NULL, NULL, updateTempObj, &tempObj);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("updateCommonGponObject() failed, oid=%u, ret=%d",
          MDMOID_GPON_PHYSICAL_MEDIA_TEMP, ret);
    }

    omciCmsReleaseLock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  dmRDK_updateOmciAniCfgInDb
*  PURPOSE:   Update the OMCI ANI configuration in the GPON DB.
*  PARAMETERS:
*      aniCfgP - pointer to the OMCI ANI configuration.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmRDK_updateOmciAniCfgInDb(OmciAniCfg *aniCfgP)
{
    GponPhysicalMediaPmThrObject thrObj = {0};
    CmsRet ret = CMSRET_SUCCESS;

    omciCmsAcquireLockRetOnErr();

    thrObj.signalFail = aniCfgP->sfThr;
    thrObj.signalDegrade = aniCfgP->sdThr;
    ret = ldb_updateCommonGponObject(MDMOID_GPON_PHYSICAL_MEDIA_PM_THR,
      NULL, NULL, updatePmThrObj, &thrObj);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("updateCommonGponObject() failed, oid=%u, ret=%d",
          MDMOID_GPON_PHYSICAL_MEDIA_PM_THR, ret);
    }

    omciCmsReleaseLock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  updateGemEthFlowVlanObj
*  PURPOSE:   Update the GponGemEthFlowVlanObjet. The same function is used
*             for ingress/egress, c-Vlan/s-vlan.
*  PARAMETERS:
*      objP - pointer to GponGemStatObject.
*      iidStackP - pointer to instance stack.
*      dataP - pointer to the input data (ethFlow).
*  RETURNS:
*      None.
*  NOTES:
*      GponGemEthFlowEgressCVlanObject and GponGemEthFlowEgressSVlanObject,
*      have the same structure. Same for GponGemEthFlowIngressObject and
*      GponGemEthFlowEgressObject.
*****************************************************************************/
static void updateGemEthFlowVlanObj(void *objP __attribute__((unused)),
  InstanceIdStack *iidStackP, void *dataP)
{
    GponGemEthFlowEgressCVlanObject vlanObj = {0};
    GponGemEthFlowEgressObject ethFlowObj = {0};
    OmciEthFlow *ethFlowP = (OmciEthFlow*)dataP;
    UINT32 oid;

    if (ethFlowP->nbrOfTags == 1)
    {
        /* Update tagged number. */
        oid = (ethFlowP->dir == OMCI_ETHFLOW_EGRESS) ?
          MDMOID_GPON_GEM_ETH_FLOW_EGRESS :
          MDMOID_GPON_GEM_ETH_FLOW_INGRESS;
        ethFlowObj.tagged = MDMVS_SINGLE;
        updateEthFlowObj(oid, iidStackP, ethFlowObj);

        /* GPON HAL convention: update C-VLAN in case of single tag. */
        oid = (ethFlowP->dir == OMCI_ETHFLOW_EGRESS) ?
          MDMOID_GPON_GEM_ETH_FLOW_EGRESS_C_VLAN :
          MDMOID_GPON_GEM_ETH_FLOW_INGRESS_C_VLAN;
        vlanObj.vid = ethFlowP->vlanTags[0].vlanId;
        vlanObj.pcp = ethFlowP->vlanTags[0].pbits;
        vlanObj.dei = ethFlowP->vlanTags[0].dei;
        updateVlanObj(oid, iidStackP, vlanObj);
    }
    else if (ethFlowP->nbrOfTags == 2)
    {
        /* Update tagged number. */
        oid = (ethFlowP->dir == OMCI_ETHFLOW_EGRESS) ?
          MDMOID_GPON_GEM_ETH_FLOW_EGRESS :
          MDMOID_GPON_GEM_ETH_FLOW_INGRESS;
        ethFlowObj.tagged = MDMVS_DOUBLE;
        updateEthFlowObj(oid, iidStackP, ethFlowObj);

        /* Outer VLAN. */
        oid = (ethFlowP->dir == OMCI_ETHFLOW_EGRESS) ?
          MDMOID_GPON_GEM_ETH_FLOW_EGRESS_S_VLAN :
          MDMOID_GPON_GEM_ETH_FLOW_INGRESS_S_VLAN;
        vlanObj.vid = ethFlowP->vlanTags[0].vlanId;
        vlanObj.pcp = ethFlowP->vlanTags[0].pbits;
        vlanObj.dei = ethFlowP->vlanTags[0].dei;
        updateVlanObj(oid, iidStackP, vlanObj);

        /* Inner VLAN. */
        oid = (ethFlowP->dir == OMCI_ETHFLOW_EGRESS) ?
          MDMOID_GPON_GEM_ETH_FLOW_EGRESS_C_VLAN :
          MDMOID_GPON_GEM_ETH_FLOW_INGRESS_C_VLAN;
        vlanObj.vid = ethFlowP->vlanTags[1].vlanId;
        vlanObj.pcp = ethFlowP->vlanTags[1].pbits;
        vlanObj.dei = ethFlowP->vlanTags[1].dei;
        updateVlanObj(oid, iidStackP, vlanObj);
    }
    else
    {
        /* Silently skip. */
        omciLog_notice("Skip nbrOfTags=%d", ethFlowP->nbrOfTags);
    }
}

/*****************************************************************************
*  FUNCTION:  dmRDK_updateOmciEthFlowsInDb
*  PURPOSE:   Update the OMCI ethFlow data in the GPON DB.
*  PARAMETERS:
*      ethFlowsP - pointer to the OMCI ethFlow data.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmRDK_updateOmciEthFlowsInDb(OmciEthFlows *ethFlowsP)
{
    OmciEthFlow *ethFlowP = NULL;
    GponObjKey gemKey = {0};
    UINT32 idx;
    CmsRet ret = CMSRET_SUCCESS;

    omciCmsAcquireLockRetOnErr();

    for (idx = 0; idx < ethFlowsP->matchedAniFlowNum; idx++)
    {
        gemKey.gemPortId = ethFlowsP->gemPorts[idx];
        ethFlowP = &ethFlowsP->aniFlows[idx];
        ret = ldb_updateGponObjectByInstanceId(MDMOID_GPON_GEM_STAT,
          cmpGponGemStatObj, &gemKey, updateGemEthFlowVlanObj, ethFlowP);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("updateCommonGponObject() failed, oid=%u, ret=%d",
              MDMOID_GPON_GEM_STAT, ret);
        }
    }

    omciCmsReleaseLock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  dmRDK_updateTcLayerStatusInDb
*  PURPOSE:   Update the TC layer status in the GPON DB.
*  PARAMETERS:
*      tcStatusP - pointer to the TC layer status.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmRDK_updateTcLayerStatusInDb(GponOnuTcLayerStatus *tcStatusP)
{
    GponTcLayerStatusObject tcStatusObj = {0};
    GponWanLinkStatusObject wanStatusObj = {0};
    GponPloamObject ploamObj = {0};
    char onuStateBuf[BUFLEN_16] = {0};
    CmsRet ret = CMSRET_SUCCESS;

    omciCmsAcquireLockRetOnErr();

    /* Update ONU ID, ONU state. */
    tcStatusObj.onuId = tcStatusP->onuId;
    tcStatusObj.onuState = tcStatusP->onuState;
    ret = ldb_updateCommonGponObject(MDMOID_GPON_TC_LAYER_STATUS,
      NULL, NULL, updateTcLayerStatusObj, &tcStatusObj);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("updateCommonGponObject() failed, oid=%u, ret=%d",
          MDMOID_GPON_TC_LAYER_STATUS, ret);
    }

    snprintf(onuStateBuf, sizeof(onuStateBuf), "O%d", tcStatusP->onuState);
    ploamObj.onuId = tcStatusP->onuId;
    ploamObj.registrationState = onuStateBuf;

    ret = ldb_updateSingleGponObject(MDMOID_GPON_PLOAM,
      NULL, NULL, updatePloamObj, &ploamObj);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("ldb_updateSingleGponObject() failed, oid=%u, ret=%d",
          MDMOID_GPON_PLOAM, ret);
    }

    /* Update TC layer operational status. */
    wanStatusObj.tcStatus = getOnuTcStatusName(tcStatusP->ifStatus);

    ret = ldb_updateCommonGponObject(MDMOID_GPON_WAN_LINK_STATUS,
      NULL, NULL, updateWanLinkObjTcStatus, &wanStatusObj);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("updateCommonGponObject() failed, oid=%u, ret=%d",
          MDMOID_GPON_WAN_LINK_STATUS, ret);
    }

    omciCmsReleaseLock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  dmRDK_updateTcLayerAlarmsInDb
*  PURPOSE:   Update the TC layer alarms in the GPON DB.
*  PARAMETERS:
*      alarmMapP - pointer to the TC layer alarm map.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmRDK_updateTcLayerAlarmsInDb(UINT32 *alarmMapP)
{
    GponPhysicalMediaAlarmsObject alarmsObj = {0};
    UINT32 alarmMap = *alarmMapP;
    CmsRet ret = CMSRET_SUCCESS;

    omciCmsAcquireLockRetOnErr();

    alarmsObj.LOS = ((alarmMap & TC_ALARM_ID_LOS) != 0) ? ALARM_ACTIVE : ALARM_INACTIVE;
    alarmsObj.LOF = ((alarmMap & TC_ALARM_ID_LOF) != 0) ? ALARM_ACTIVE : ALARM_INACTIVE;
    alarmsObj.SF = ((alarmMap & TC_ALARM_ID_SF) != 0) ? ALARM_ACTIVE : ALARM_INACTIVE;
    alarmsObj.SD = ((alarmMap & TC_ALARM_ID_SD) != 0) ? ALARM_ACTIVE : ALARM_INACTIVE;
    alarmsObj.LCDG = ((alarmMap & TC_ALARM_ID_LCDG) != 0) ? ALARM_ACTIVE : ALARM_INACTIVE;
    alarmsObj.TF = ((alarmMap & TC_ALARM_ID_TF) != 0) ? ALARM_ACTIVE : ALARM_INACTIVE;
    alarmsObj.SUF = ((alarmMap & TC_ALARM_ID_SUF) != 0) ? ALARM_ACTIVE : ALARM_INACTIVE;
    alarmsObj.MEM = ((alarmMap & TC_ALARM_ID_MEM) != 0) ? ALARM_ACTIVE : ALARM_INACTIVE;
    alarmsObj.DACT = ((alarmMap & TC_ALARM_ID_DACT) != 0) ? ALARM_ACTIVE : ALARM_INACTIVE;
    alarmsObj.DIS = ((alarmMap & TC_ALARM_ID_DIS) != 0) ? ALARM_ACTIVE : ALARM_INACTIVE;
    alarmsObj.MIS = ((alarmMap & TC_ALARM_ID_MIS) != 0) ? ALARM_ACTIVE : ALARM_INACTIVE;
    alarmsObj.PEE = ((alarmMap & TC_ALARM_ID_PEE) != 0) ? ALARM_ACTIVE : ALARM_INACTIVE;
    alarmsObj.RDI = ((alarmMap & TC_ALARM_ID_RDI) != 0) ? ALARM_ACTIVE : ALARM_INACTIVE;
    alarmsObj.LODS = ((alarmMap & TC_ALARM_ID_LODS) != 0) ? ALARM_ACTIVE : ALARM_INACTIVE;

    ret = ldb_updateCommonGponObject(MDMOID_GPON_PHYSICAL_MEDIA_ALARMS,
      NULL, NULL, updateTcLayerAlarmsObj, &alarmsObj);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("updateCommonGponObject() failed, oid=%u, ret=%d",
          MDMOID_GPON_PHYSICAL_MEDIA_ALARMS, ret);
    }

    omciCmsReleaseLock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  dmRDK_updateOmciOperStatusInDb
*  PURPOSE:   Update OMCI stack operational status in the GPON DB.
*  PARAMETERS:
*      operStatus - TRUE: up, FALSE: down.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmRDK_updateOmciOperStatusInDb(UBOOL8 operStatus)
{
    GponWanLinkStatusObject wanStatusObj = {0};
    CmsRet ret = CMSRET_SUCCESS;

    wanStatusObj.omciStatus = getOnuOmciStatusName(operStatus);

    omciCmsAcquireLockRetOnErr();

    ret = ldb_updateCommonGponObject(MDMOID_GPON_WAN_LINK_STATUS,
      NULL, NULL, updateWanLinkObjOmciStatus, &wanStatusObj);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("updateCommonGponObject() failed, oid=%u, ret=%d",
          MDMOID_GPON_WAN_LINK_STATUS, ret);
    }

    omciCmsReleaseLock();

    return ret;
}

#if defined(DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1)

/*****************************************************************************
*  FUNCTION:  dmRDK_updateOmciVeipCfgInDb
*  PURPOSE:   Update the OMCI VEIP configuration in the GPON DB.
*  PARAMETERS:
*      uniCfgP - pointer to the OMCI UNI configuration.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmRDK_updateOmciVeipCfgInDb(OmciUniCfg *uniCfgP)
{
    GponVeipObject veipObj = {0};
    CmsRet ret = CMSRET_SUCCESS;

    veipObj.administrativeState = (uniCfgP->enable == TRUE) ?
      "Unlock" : "Lock";
    veipObj.interDomainName = uniCfgP->interdomainNameP;

    omciCmsAcquireLockRetOnErr();

    ret = ldb_updateCommonGponObject(MDMOID_GPON_VEIP,
      NULL, NULL, updateVeipObj, &veipObj);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("updateCommonGponObject() failed, oid=%u, ret=%d",
          MDMOID_GPON_VEIP, ret);
    }

    omciCmsReleaseLock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  dmRDK_updateVeipOperStatusInDb
*  PURPOSE:   Update VEIP operational status in the GPON DB.
*  PARAMETERS:
*      operStatus - TRUE: up, FALSE: down.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmRDK_updateVeipOperStatusInDb(UBOOL8 operStatus)
{
    GponVeipObject veipObj = {0};
    CmsRet ret = CMSRET_SUCCESS;

    veipObj.operationalState = getOnuOmciStatusName(operStatus);

    omciCmsAcquireLockRetOnErr();

    ret = ldb_updateCommonGponObject(MDMOID_GPON_VEIP,
      NULL, NULL, updateVeipObjOperStatus, &veipObj);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("updateCommonGponObject() failed, oid=%u, ret=%d",
          MDMOID_GPON_VEIP, ret);
    }

    omciCmsReleaseLock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  dmRDK_updateTr069MgmtServerInDb
*  PURPOSE:   Update the GponTr069MgmtServerObject in the GPON DB.
*  PARAMETERS:
*      rcId - resource id, same as OMCI ME id in this function.
*      acsCfgP - pointer to the OMCI Tr069MgmtServer configuration.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmRDK_updateTr069MgmtServerInDb(UINT16 rcId, OmciAcsCfg *acsCfgP)
{
    GponTr069MgmtServerObject tr069MgmtServerObj = {0};
    CmsRet ret = CMSRET_SUCCESS;

    omciCmsAcquireLockRetOnErr();

    /* managedEntityId is the key. */
    tr069MgmtServerObj.managedEntityId = rcId;
    tr069MgmtServerObj.administrativeState = (acsCfgP->enable == TRUE) ?
      ME_ADMIN_STATE_UNLOCKED : ME_ADMIN_STATE_LOCKED;
    tr069MgmtServerObj.associatedTag = acsCfgP->associatedTag;

    if (acsCfgP->action == OMCI_ACTION_CREATE)
    {
        ret = ldb_addCommonGponObject(MDMOID_GPON_TR069_MGMT_SERVER,
          NULL, NULL, initTr069MgmtServerObj, &tr069MgmtServerObj);
    }
    else if (acsCfgP->action == OMCI_ACTION_EDIT)
    {
        /* Update acsNetworkAddress. */
        tr069MgmtServerObj.acsNetworkAddress = acsCfgP->acsP;
        ret = ldb_updateCommonGponObject(MDMOID_GPON_TR069_MGMT_SERVER,
          cmpTr069MgmtServerObj, &tr069MgmtServerObj,
          updateTr069MgmtServerObj, &tr069MgmtServerObj);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("updateCommonGponObject() failed, oid=%u, ret=%d",
              MDMOID_GPON_TR069_MGMT_SERVER, ret);
        }
    }
    else if (acsCfgP->action == OMCI_ACTION_DELETE)
    {
        ret = ldb_delCommonGponObject(MDMOID_GPON_TR069_MGMT_SERVER,
          cmpTr069MgmtServerObj, &tr069MgmtServerObj);
    }
    else
    {
        ret = CMSRET_INVALID_ARGUMENTS;
        omciLog_error("Invalid action %u", acsCfgP->action);
    }

    omciCmsReleaseLock();

    return ret;
}

#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

/*****************************************************************************
*  FUNCTION:  dmRDK_initDataModel
*  PURPOSE:   Collect the data from drivers and initialize the GPON data model.
*  PARAMETERS:
*      omciCfgDataP - pointer to OmciSysConf.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmRDK_initDataModel(OmciSysConf *omciCfgDataP)
{
    GponDbInitData gponDbInitData = {0};
    BCM_Ploam_SerialPasswdInfo snInfo = {0};
    char buf[BUFLEN_64] = {0};
    BCM_Ploam_TO1TO2Info info = {0};
    TRX_INFOMATION trxStaticInfo = {0};
    char vendorId[BUFLEN_64] = {0};
    char cage[BUFLEN_64] = {0};
    char serialNum[BUFLEN_64] = {0};
    int rv;

    if ((rv = gponCtl_getSerialPasswd(&snInfo)) != 0)
    {
        omciLog_error("gponCtl_getSerialPasswd() failed, rv=%d", rv);
    }

    if (bcmOpTrx_getOpticalTrxStaticInfo(&trxStaticInfo) != BCMRET_SUCCESS)
    {
        omciLog_error("Get TrxStaticInfo failed");
    }

    /* Initialize the GponPhysicalMediaObject parameters. */
    gponDbInitData.phyMediaObj.status = MDMVS_UP;

    /* Cage */
    cmsUtl_strncpy(cage, "SFP", sizeof(cage));
    gponDbInitData.phyMediaObj.cage = cage;

    /* Vendor name. */
    gponDbInitData.phyMediaObj.moduleVendor =
      omciUtl_removeTrailingSpace((char*)trxStaticInfo.vendor_name);

    /* Vendor part number. */
    gponDbInitData.phyMediaObj.moduleName =
      omciUtl_removeTrailingSpace((char*)trxStaticInfo.vendor_pn);

    /* Vendor revision number. */
    gponDbInitData.phyMediaObj.moduleVersion =
      omciUtl_removeTrailingSpace((char*)trxStaticInfo.vendor_rev);

    gponDbInitData.phyMediaObj.enable = TRUE;
    gponDbInitData.phyMediaObj.upstream = TRUE;

    gponDbInitData.phyMediaObj.connector = MDMVS_SC;
    gponDbInitData.phyMediaObj.ponMode =
      getGponIfTypeName(omciCfgDataP->ani.ponIfType);
    gponDbInitData.phyMediaObj.nominalBitRateDownstream =
      getGponIfLineRate(omciCfgDataP->ani.ponIfType, TRUE);
    gponDbInitData.phyMediaObj.nominalBitRateUpstream =
      getGponIfLineRate(omciCfgDataP->ani.ponIfType, FALSE);

    /* Initialize the GponPloamObject parameters. */
    rv = gponCtl_getTO1TO2(&info);
    if (rv == 0)
    {
        gponDbInitData.ploamRegTimersObj.TO1 = info.to1; /* in ms. */
        gponDbInitData.ploamRegTimersObj.TO2 = info.to2; /* in ms. */
    }
    else
    {
        omciLog_error("gponCtl_getTO1TO2() failed, rv=%d", rv);
    }

    convertGponSerialNumInString(snInfo.serialNumber, serialNum);
    /* VendorId is the first 4 bytes of serial number. */
    cmsUtl_strncpy(vendorId, serialNum, OMCI_VENDOR_ID_LEN + 1);
    gponDbInitData.ploamObj.vendorId = vendorId;
    gponDbInitData.ploamObj.serialNumber = serialNum;

    /* Initialize the GponTcLayerStatusObject parameters. */
    convertGponSerialNumInHexBinary(snInfo.serialNumber, buf);

    gponDbInitData.tcLayerStatusObj.ifType =
      getGponIfTypeName(omciCfgDataP->ani.ponIfType);
    gponDbInitData.tcLayerStatusObj.serialNumber = buf;

    omciCmsAcquireLockRetOnErr();
    initGponDataModel(&gponDbInitData);
    omciCmsReleaseLock();

    return CMSRET_SUCCESS;
}

#endif /* DMP_XPON_RDK_DM_1 */
