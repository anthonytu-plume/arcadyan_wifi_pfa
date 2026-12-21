/***********************************************************************
 *
 *  Copyright (c) 2023 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:omcid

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
*      BBF TR-181 XPON data model implementation.
*
*****************************************************************************/

#if defined(DMP_XPON_BBF_DM_1)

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

/* CMS/BDK-specific header files. */
#include "mdm_validstrings.h"
#include "cms_core.h"


/* ---- Private Constants and Types --------------------------------------- */

/* GPON nominal line rate in kbps. */
#define LINE_RATE_1G    1244160
#define LINE_RATE_2G    2488320
#define LINE_RATE_10G   9953280
#define LINE_RATE_25G   24883200
#define LINE_RATE_50G   49766400

#define ETHUNI_TYPE_PPTP_STR    "PPTPEthernetUNI"
#define ETHUNI_TYPE_VEIP_STR    "VEIP"

#define PLOAM_PASSWORD_SIZE_BYTES 36

/*
 * In this BBF TR-181 XPON data model implementation, the number of the
 * following objects are fixed to be 1 (except swObj). It is sufficient
 * for most of the use cases (especially ONU/RG).
 */
typedef struct
{
    Dev2XponObject xponObj;
    Dev2XponOnuObject onuObj;
    Dev2XponOnuSoftwareObject swObj[OMCI_SW_IMAGE_NUM_MAX];
    Dev2XponOnuEthUniObject ethUniObj;
    Dev2XponOnuAniObject aniObj;
    UBOOL8 isTrxPresent;
    Dev2XponOnuAniTransceiverObject trxObj;
} XponDbInitData;

typedef struct
{
    InstanceIdStack onu;
    InstanceIdStack sw[OMCI_SW_IMAGE_NUM_MAX];
    InstanceIdStack uni;
    InstanceIdStack ani;
    UBOOL8 isTrxPresent;
    InstanceIdStack trx;
} XponDbIidStacks;

#define XPON_GEMPORT_TYPES \
{ \
    MDMVS_XPON_UNICAST, \
    MDMVS_XPON_MULTICAST, \
    MDMVS_XPON_BROADCAST \
}

#define XPON_GEMPORT_DIR \
{ \
    "N/A", \
    MDMVS_UNI_TO_ANI, \
    MDMVS_ANI_TO_UNI, \
    MDMVS_BIDIRECTIONAL \
}

/* ---- Macro API definitions --------------------------------------------- */

#define saveOnuIidStack(_onu) \
  memcpy(&(xponDbIidStacks.onu), &(_onu), sizeof(InstanceIdStack))
#define saveSwIidStack(_i, _sw) \
  memcpy(&(xponDbIidStacks.sw[(_i)]), &(_sw), sizeof(InstanceIdStack))
#define saveUniIidStack(_uni) \
  memcpy(&(xponDbIidStacks.uni), &(_uni), sizeof(InstanceIdStack))
#define saveAniIidStack(_ani) \
  memcpy(&(xponDbIidStacks.ani), &(_ani), sizeof(InstanceIdStack))
#define saveTrxIidStack(_trx) \
  memcpy(&(xponDbIidStacks.trx), &(_trx), sizeof(InstanceIdStack))

#define isTrxPresentInDb() (xponDbIidStacks.isTrxPresent)
#define setTrxPresentInDb(_f) (xponDbIidStacks.isTrxPresent = (_f))

#define getOnuIidStack(_onu) \
  memcpy(&(_onu), &(xponDbIidStacks.onu), sizeof(InstanceIdStack))
#define getUniIidStack(_uni) \
  memcpy(&(_uni), &(xponDbIidStacks.uni), sizeof(InstanceIdStack))
#define getAniIidStack(_ani) \
  memcpy(&(_ani), &(xponDbIidStacks.ani), sizeof(InstanceIdStack))
#define getTrxIidStack(_trx) \
  memcpy(&(_trx), &(xponDbIidStacks.trx), sizeof(InstanceIdStack))

#define getGemDirStr(_dir) (xponGemPortDir[(_dir)])
#define getGemPortTypeStr(_t) (xponGemPortTypes[(_t)])

#define getOnuTcStatusName(s)   (s == GPONIF_STATUS_UP)? MDMVS_UP : MDMVS_DOWN
#define getOnuOmciStatusName(s) ((s) == TRUE) ? MDMVS_UP : MDMVS_DOWN

#define freeTrxObjData(_trxP) \
{ \
  CMSMEM_FREE_BUF_AND_NULL_PTR((_trxP)->vendorName); \
  CMSMEM_FREE_BUF_AND_NULL_PTR((_trxP)->vendorPartNumber); \
  CMSMEM_FREE_BUF_AND_NULL_PTR((_trxP)->vendorRevision); \
  CMSMEM_FREE_BUF_AND_NULL_PTR((_trxP)->PONMode); \
  CMSMEM_FREE_BUF_AND_NULL_PTR((_trxP)->connector); \
}


/* ---- Private Function Prototypes --------------------------------------- */

static char* getGponIfTypeName(OmciCircuitPackType ifType);
static UINT32 getGponIfLineRate(UINT32 ifType, UBOOL8 isDs);
static CmsRet initXponDataModel(XponDbInitData *xponDbInitDataP);
static void initXponObj(void *objP, void *dataP);
static void initXponOnuObj(void *objP, void *dataP);
static void updateXponOnuObj(void *objP, void *dataP);
static void initXponSwObj(void *objP, void *dataP);
static UBOOL8 cmpXponSwObj(void *objP, void *dataP);
static void updateXponSwObj(void *objP, void *dataP);
static void initXponOnuAniObj(void *objP, void *dataP);
static void updateXponOnuAniObjStatus(void *objP, void *dataP);
#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
static void initXponOnuEthUniObj(void *objP, void *dataP);
static void updateXponOnuEthUniObj(void *objP, void *dataP);
static void updateXponOnuEthUniObjStatus(void *objP, void *dataP);
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
static void updateXponTrxObj(void *objP, void *dataP);
static void incXponGemNum(void *objP, void *dataP);
static void decXponGemNum(void *objP, void *dataP);
static void resetXponGemNum(void *objP, void *dataP);
static UBOOL8 cmpXponGemObj(void *objP, void *dataP);
static void updateXponGemObj(void *objP, void *dataP);
static void initXponTcActObj(void *objP, void *dataP);
static void updateXponTcActObj(void *objP, void *dataP);
static void updateXponPmThrObj(void *objP, void *dataP);
static void updateXponTcAlarmsObj(void *objP, void *dataP);
static OmciObjectAction getObjAction(UBOOL8 newState, UBOOL8 dmState);


/* ---- Private Variables ------------------------------------------------- */

static XponDbIidStacks xponDbIidStacks;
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
static char* getGponIfTypeName(OmciCircuitPackType ifType)
{
    switch (ifType)
    {
        case OMCI_CPTYPE_GPON_2488_1244:
            return MDMVS_G_PON;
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

    return MDMVS_G_PON;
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
*  FUNCTION:  initXponObj
*  PURPOSE:   Initialize static parameters in Dev2XponObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initXponObj(void *objP, void *dataP)
{
    Dev2XponObject *srcP = (Dev2XponObject*)dataP;
    Dev2XponObject *dstP = (Dev2XponObject*)objP;

    dstP->ONUNumberOfEntries = srcP->ONUNumberOfEntries;
}

/*****************************************************************************
*  FUNCTION:  initXponOnuObjDefault
*  PURPOSE:   Initialize default parameters in Dev2XponOnuObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      This function also initializes RW parameters.
*****************************************************************************/
static void initXponOnuObjDefault(void *objP, void *dataP)
{
    Dev2XponOnuObject *srcP = (Dev2XponOnuObject*)dataP;
    Dev2XponOnuObject *dstP = (Dev2XponOnuObject*)objP;

    dstP->enable = srcP->enable;
    dstP->softwareImageNumberOfEntries = srcP->softwareImageNumberOfEntries;
    dstP->ethernetUNINumberOfEntries = srcP->ethernetUNINumberOfEntries;
    dstP->ANINumberOfEntries = srcP->ANINumberOfEntries;

    CMSMEM_REPLACE_STRING(dstP->name, srcP->name);
}

/*****************************************************************************
*  FUNCTION:  initXponOnuObj
*  PURPOSE:   Initialize static parameters in Dev2XponOnuObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initXponOnuObj(void *objP, void *dataP)
{
    Dev2XponOnuObject *srcP = (Dev2XponOnuObject*)dataP;
    Dev2XponOnuObject *dstP = (Dev2XponOnuObject*)objP;

    dstP->softwareImageNumberOfEntries = srcP->softwareImageNumberOfEntries;
    dstP->ethernetUNINumberOfEntries = srcP->ethernetUNINumberOfEntries;
    dstP->ANINumberOfEntries = srcP->ANINumberOfEntries;

    CMSMEM_REPLACE_STRING(dstP->name, srcP->name);
}

/*****************************************************************************
*  FUNCTION:  updateXponOnuObj
*  PURPOSE:   Update parameters in Dev2XponOnuObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateXponOnuObj(void *objP, void *dataP)
{
    OmciDfltMibData *srcP = (OmciDfltMibData*)dataP;
    Dev2XponOnuObject *dstP = (Dev2XponOnuObject*)objP;
    UINT8 *versionP = NULL;
    UINT8 *equipmentIDP = NULL;
    UINT32 size = 0;

    /*
     * omciUtl_hexStringToBinaryBuf() returns a raw binary buffer of exactly
     * "size" bytes with no NUL terminator. omciMem_strrepFromBinBuf()
     * bounds the copy by "size" instead of trusting a terminator, and
     * clears dstP->version/equipmentID to NULL on decode failure (mirrors
     * CMSMEM_REPLACE_STRING()'s behavior on a NULL source).
     */
    (void)omciUtl_hexStringToBinaryBuf(srcP->onuVersion, &versionP, &size);
    omciMem_strrepFromBinBuf(dstP->version, versionP, size);

    (void)omciUtl_hexStringToBinaryBuf(srcP->onuEquipmentId, &equipmentIDP, &size);
    omciMem_strrepFromBinBuf(dstP->equipmentID, equipmentIDP, size);

    omciMem_freeAndNullPtr(versionP);
    omciMem_freeAndNullPtr(equipmentIDP);
}

/*****************************************************************************
*  FUNCTION:  initXponSwObj
*  PURPOSE:   Initialize static parameters in Dev2XponOnuSoftwareObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initXponSwObj(void *objP, void *dataP)
{
    Dev2XponOnuSoftwareObject *srcP = (Dev2XponOnuSoftwareObject*)dataP;
    Dev2XponOnuSoftwareObject *dstP = (Dev2XponOnuSoftwareObject*)objP;

    dstP->ID = srcP->ID;
}

/*****************************************************************************
*  FUNCTION:  cmpXponSwObj
*  PURPOSE:   Compare the Dev2XponOnuSoftwareObject, used by
*             the traversal function. ID is the key.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 cmpXponSwObj(void *objP, void *dataP)
{
    Dev2XponOnuSoftwareObject *srcP = (Dev2XponOnuSoftwareObject*)dataP;
    Dev2XponOnuSoftwareObject *dstP = (Dev2XponOnuSoftwareObject*)objP;
    UBOOL8 found = (srcP->ID == dstP->ID) ? TRUE : FALSE;

    return found;
}

/*****************************************************************************
*  FUNCTION:  updateXponSwObj
*  PURPOSE:   Update parameters in Dev2XponOnuSoftwareObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateXponSwObj(void *objP, void *dataP)
{
    Dev2XponOnuSoftwareObject *srcP = (Dev2XponOnuSoftwareObject*)dataP;
    Dev2XponOnuSoftwareObject *dstP = (Dev2XponOnuSoftwareObject*)objP;

    dstP->isCommitted = srcP->isCommitted;
    dstP->isActive = srcP->isActive;
    dstP->isValid = srcP->isValid;

    CMSMEM_REPLACE_STRING(dstP->version, srcP->version);
}

/*****************************************************************************
*  FUNCTION:  initXponOnuAniObjDefault
*  PURPOSE:   Initialize default parameters in Dev2XponOnuAniObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      This function also initializes RW parameters.
*****************************************************************************/
static void initXponOnuAniObjDefault(void *objP, void *dataP)
{
    Dev2XponOnuAniObject *srcP = (Dev2XponOnuAniObject*)dataP;
    Dev2XponOnuAniObject *dstP = (Dev2XponOnuAniObject*)objP;

    dstP->enable = srcP->enable;
    dstP->transceiverNumberOfEntries = srcP->transceiverNumberOfEntries;

    CMSMEM_REPLACE_STRING(dstP->name, srcP->name);
    CMSMEM_REPLACE_STRING(dstP->PONMode, srcP->PONMode);
}

/*****************************************************************************
*  FUNCTION:  initXponOnuAniObj
*  PURPOSE:   Initialize static parameters in Dev2XponOnuAniObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initXponOnuAniObj(void *objP, void *dataP)
{
    Dev2XponOnuAniObject *srcP = (Dev2XponOnuAniObject*)dataP;
    Dev2XponOnuAniObject *dstP = (Dev2XponOnuAniObject*)objP;

    dstP->transceiverNumberOfEntries = srcP->transceiverNumberOfEntries;

    CMSMEM_REPLACE_STRING(dstP->name, srcP->name);
    CMSMEM_REPLACE_STRING(dstP->PONMode, srcP->PONMode);
}

/*****************************************************************************
*  FUNCTION:  updateXponOnuAniObjStatus
*  PURPOSE:   Update runtime status in Dev2XponOnuAniObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateXponOnuAniObjStatus(void *objP, void *dataP)
{
    Dev2XponOnuAniObject *srcP = (Dev2XponOnuAniObject*)dataP;
    Dev2XponOnuAniObject *dstP = (Dev2XponOnuAniObject*)objP;

    if (cmsUtl_strcmp(dstP->status, srcP->status) != 0)
    {
        dstP->X_BROADCOM_COM_LastChange = cmsTms_getSeconds();
    }

    CMSMEM_REPLACE_STRING(dstP->status, srcP->status);
}

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1

/*****************************************************************************
*  FUNCTION:  initXponOnuEthUniObj
*  PURPOSE:   Initialize static parameters in Dev2XponOnuEthUniObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initXponOnuEthUniObj(void *objP, void *dataP)
{
    Dev2XponOnuEthUniObject *srcP = (Dev2XponOnuEthUniObject*)dataP;
    Dev2XponOnuEthUniObject *dstP = (Dev2XponOnuEthUniObject*)objP;

    CMSMEM_REPLACE_STRING(dstP->name, srcP->name);
    CMSMEM_REPLACE_STRING(dstP->interdomainID, srcP->interdomainID);
}

/*****************************************************************************
*  FUNCTION:  updateXponOnuEthUniObj
*  PURPOSE:   Update runtime parameters in Dev2XponOnuEthUniObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateXponOnuEthUniObj(void *objP, void *dataP)
{
    Dev2XponOnuEthUniObject *srcP = (Dev2XponOnuEthUniObject*)dataP;
    Dev2XponOnuEthUniObject *dstP = (Dev2XponOnuEthUniObject*)objP;

    dstP->enable = srcP->enable;

    CMSMEM_REPLACE_STRING(dstP->interdomainName, srcP->interdomainName);
}

/*****************************************************************************
*  FUNCTION:  updateXponOnuEthUniObjStatus
*  PURPOSE:   Update runtime status in Dev2XponOnuEthUniObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateXponOnuEthUniObjStatus(void *objP, void *dataP)
{
    Dev2XponOnuEthUniObject *srcP = (Dev2XponOnuEthUniObject*)dataP;
    Dev2XponOnuEthUniObject *dstP = (Dev2XponOnuEthUniObject*)objP;

    if (cmsUtl_strcmp(dstP->status, srcP->status) != 0)
    {
        dstP->X_BROADCOM_COM_LastChange = cmsTms_getSeconds();
    }

    CMSMEM_REPLACE_STRING(dstP->status, srcP->status);
}

#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

/*****************************************************************************
*  FUNCTION:  updateXponTrxObj
*  PURPOSE:   Update parameters in Dev2XponOnuAniTransceiverObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateXponTrxObj(void *objP, void *dataP)
{
    Dev2XponOnuAniTransceiverObject *srcP = (Dev2XponOnuAniTransceiverObject*)dataP;
    Dev2XponOnuAniTransceiverObject *dstP = (Dev2XponOnuAniTransceiverObject*)objP;

    CMSMEM_REPLACE_STRING(dstP->vendorName, srcP->vendorName);
    CMSMEM_REPLACE_STRING(dstP->vendorPartNumber, srcP->vendorPartNumber);
    CMSMEM_REPLACE_STRING(dstP->vendorRevision, srcP->vendorRevision);
    CMSMEM_REPLACE_STRING(dstP->PONMode, srcP->PONMode);
    CMSMEM_REPLACE_STRING(dstP->connector, srcP->connector);

    dstP->ID = srcP->ID;
    dstP->identifier = srcP->identifier;
    dstP->nominalBitRateDownstream = srcP->nominalBitRateDownstream;
    dstP->nominalBitRateUpstream = srcP->nominalBitRateUpstream;
    dstP->rxPower = srcP->rxPower;
    dstP->txPower = srcP->txPower;
    dstP->voltage = srcP->voltage;
    dstP->bias = srcP->bias;
    dstP->temperature = srcP->temperature;
}

/*****************************************************************************
*  FUNCTION:  getObjAction
*  PURPOSE:   Get action to be performed on an object.
*  PARAMETERS:
*      newState - new existence state to be set in the DM.
*      dmState - current existence state in the DM.
*  RETURNS:
*      OmciObjectAction.
*  NOTES:
*      None.
*****************************************************************************/
static OmciObjectAction getObjAction(UBOOL8 newState, UBOOL8 dmState)
{
    OmciObjectAction action = OMCI_ACTION_NONE;

    if ((newState == TRUE) && (dmState != TRUE))
    {
        action = OMCI_ACTION_CREATE;
    }
    else if ((newState == TRUE) && (dmState == TRUE))
    {
        action = OMCI_ACTION_EDIT;
    }
    else if ((newState != TRUE) && (dmState == TRUE))
    {
        action = OMCI_ACTION_DELETE;
    }

    return action;
}

/*****************************************************************************
*  FUNCTION:  getTrxStaticData
*  PURPOSE:   Get optical transceiver parameters that do not change at runtime.
*  PARAMETERS:
*      trxObjP - pointer to the transceiver object.
*  RETURNS:
*      TRUE if success, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 getTrxStaticData(Dev2XponOnuAniTransceiverObject *trxObjP)
{
    TRX_INFOMATION trxStaticInfo = {0};
    OmciCircuitPackType ponIfType;

    if (bcmOpTrx_getOpticalTrxStaticInfo(&trxStaticInfo) != BCMRET_SUCCESS)
    {
        omciLog_error("Get TrxStaticInfo failed");
        return FALSE;
    }
    else
    {
        trxObjP->ID = 0;
        trxObjP->identifier = trxStaticInfo.form_factor;

        /* Vendor name. */
        CMSMEM_REPLACE_STRING(trxObjP->vendorName,
          omciUtl_removeTrailingSpace((char*)trxStaticInfo.vendor_name));

        /* Vendor part number. */
        CMSMEM_REPLACE_STRING(trxObjP->vendorPartNumber,
          omciUtl_removeTrailingSpace((char*)trxStaticInfo.vendor_pn));

        /* Vendor revision number. */
        CMSMEM_REPLACE_STRING(trxObjP->vendorRevision,
          omciUtl_removeTrailingSpace((char*)trxStaticInfo.vendor_rev));

        CMSMEM_REPLACE_STRING(trxObjP->connector, MDMVS_SC);

        if (dmBCM_getPonIfTypeInDbLocked(&ponIfType) == CMSRET_SUCCESS)
        {
            CMSMEM_REPLACE_STRING(trxObjP->PONMode,
              getGponIfTypeName(ponIfType));
            trxObjP->nominalBitRateDownstream =
              getGponIfLineRate(ponIfType, TRUE);
            trxObjP->nominalBitRateUpstream =
              getGponIfLineRate(ponIfType, FALSE);
        }
        return TRUE;
    }
}

/*****************************************************************************
*  FUNCTION:  fillTrxRuntimeData
*  PURPOSE:   Fill the transceiver object parameters with the run-time
*             transceiver data.
*  PARAMETERS:
*      trxObjP - pointer to the transceiver object.
*      opticalTrxDataP - pointer to the transceiver data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void fillTrxRuntimeData(Dev2XponOnuAniTransceiverObject *trxObjP,
  GponOpticalTrxData *opticalTrxDataP)
{
    trxObjP->rxPower = opticalTrxDataP->rxPower;
    trxObjP->txPower = opticalTrxDataP->txPower;
    trxObjP->voltage = opticalTrxDataP->voltage;
    trxObjP->bias = opticalTrxDataP->biasCurrent;
    /* 0.1c -> c in BBF DM. */
    trxObjP->temperature = opticalTrxDataP->temperature / 10;
}

/*****************************************************************************
*  FUNCTION:  incXponGemNum
*  PURPOSE:   Increase number of GEM ports by one.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void incXponGemNum(void *objP, void *dataP __attribute__((unused)))
{
    Dev2XponOnuAniTcGemObject *dstP = (Dev2XponOnuAniTcGemObject*)objP;

    dstP->portNumberOfEntries++;
}

/*****************************************************************************
*  FUNCTION:  decXponGemNum
*  PURPOSE:   Decrease number of GEM ports by one.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void decXponGemNum(void *objP, void *dataP __attribute__((unused)))
{
    Dev2XponOnuAniTcGemObject *dstP = (Dev2XponOnuAniTcGemObject*)objP;

    if (dstP->portNumberOfEntries > 0)
    {
        dstP->portNumberOfEntries--;
    }
}

/*****************************************************************************
*  FUNCTION:  resetXponGemNum
*  PURPOSE:   Reset the GEM port count to zero.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      Used after a bulk deletion of all GEM port instances so that
*      portNumberOfEntries stays consistent with the actual instance count.
*****************************************************************************/
static void resetXponGemNum(void *objP, void *dataP __attribute__((unused)))
{
    Dev2XponOnuAniTcGemObject *dstP = (Dev2XponOnuAniTcGemObject*)objP;

    dstP->portNumberOfEntries = 0;
}

/*****************************************************************************
*  FUNCTION:  cmpXponGemObj
*  PURPOSE:   Compare the Dev2XponOnuAniTcGemPortObject, used by
*             the traversal function. GEM portID is the key.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 cmpXponGemObj(void *objP, void *dataP)
{
    Dev2XponOnuAniTcGemPortObject *srcP = (Dev2XponOnuAniTcGemPortObject*)dataP;
    Dev2XponOnuAniTcGemPortObject *dstP = (Dev2XponOnuAniTcGemPortObject*)objP;
    UBOOL8 found = (srcP->portID == dstP->portID) ? TRUE : FALSE;

    return found;
}

/*****************************************************************************
*  FUNCTION:  updateXponGemObj
*  PURPOSE:   Update the Dev2XponOnuAniTcGemPortObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateXponGemObj(void *objP, void *dataP)
{
    Dev2XponOnuAniTcGemPortObject *srcP = (Dev2XponOnuAniTcGemPortObject*)dataP;
    Dev2XponOnuAniTcGemPortObject *dstP = (Dev2XponOnuAniTcGemPortObject*)objP;

    dstP->portID = srcP->portID;
    CMSMEM_REPLACE_STRING(dstP->direction, srcP->direction);
    CMSMEM_REPLACE_STRING(dstP->portType, srcP->portType);
}

/*****************************************************************************
*  FUNCTION:  initXponTcActObj
*  PURPOSE:   Initialize static parameters in initXponTcActObj.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initXponTcActObj(void *objP, void *dataP)
{
    OmciDfltMibData *srcP = (OmciDfltMibData*)dataP;
    Dev2XponOnuAniTcActivationObject *dstP = (Dev2XponOnuAniTcActivationObject*)objP;
    UINT8 *onuSnP = NULL;
    char vendorId[BUFLEN_64] = {0};
    char serialNum[BUFLEN_64] = {0};
    UINT32 size = 0;

    if ((omciUtl_hexStringToBinaryBuf(srcP->onuSn, &onuSnP, &size)
      == CMSRET_SUCCESS) && (size == OMCI_SERIAL_NUM_LEN))
    {
        /* serialNum format example: BRCM01234567. */
        convertGponSerialNumInString(onuSnP, serialNum);
        /* VendorId is the first 4 bytes of serial number. */
        cmsUtl_strncpy(vendorId, serialNum, OMCI_VENDOR_ID_LEN + 1);

        CMSMEM_REPLACE_STRING(dstP->vendorID, vendorId);
        CMSMEM_REPLACE_STRING(dstP->serialNumber, serialNum);
    }

    omciMem_freeAndNullPtr(onuSnP);
}

/*****************************************************************************
*  FUNCTION:  updateXponTcActObj
*  PURPOSE:   Update the Dev2XponOnuAniTcActivationObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateXponTcActObj(void *objP, void *dataP)
{
    Dev2XponOnuAniTcActivationObject *srcP = (Dev2XponOnuAniTcActivationObject*)dataP;
    Dev2XponOnuAniTcActivationObject *dstP = (Dev2XponOnuAniTcActivationObject*)objP;

    dstP->ONUID = srcP->ONUID;

    CMSMEM_REPLACE_STRING(dstP->ONUState, srcP->ONUState);
}

/*****************************************************************************
*  FUNCTION:  updateXponPmThrObj
*  PURPOSE:   Update the Dev2XponOnuAniTcPerfThreshObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateXponPmThrObj(void *objP, void *dataP)
{
    Dev2XponOnuAniTcPerfThreshObject *srcP = (Dev2XponOnuAniTcPerfThreshObject*)dataP;
    Dev2XponOnuAniTcPerfThreshObject *dstP = (Dev2XponOnuAniTcPerfThreshObject*)objP;

    dstP->signalFail = srcP->signalFail;
    dstP->signalDegrade = srcP->signalDegrade;
}

/*****************************************************************************
*  FUNCTION:  updateXponTcAlarmsObj
*  PURPOSE:   Update the Dev2XponOnuAniTcAlarmsObject.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateXponTcAlarmsObj(void *objP, void *dataP)
{
    Dev2XponOnuAniTcAlarmsObject *srcP = (Dev2XponOnuAniTcAlarmsObject*)dataP;
    Dev2XponOnuAniTcAlarmsObject *dstP = (Dev2XponOnuAniTcAlarmsObject*)objP;

    dstP->LOS   = srcP->LOS;
    dstP->LOF   = srcP->LOF;
    dstP->SF    = srcP->SF;
    dstP->SD    = srcP->SD;
    dstP->LCDG  = srcP->LCDG;
    dstP->TF    = srcP->TF;
    dstP->SUF   = srcP->SUF;
    dstP->MEM   = srcP->MEM;
    dstP->DACT  = srcP->DACT;
    dstP->DIS   = srcP->DIS;
    dstP->MIS   = srcP->MIS;
    dstP->PEE   = srcP->PEE;
    dstP->RDI   = srcP->RDI;
    dstP->LODS  = srcP->LODS;
    dstP->ROGUE = srcP->ROGUE;
}

/*****************************************************************************
*  FUNCTION:  initXponDataModel
*  PURPOSE:   Initialize the XPON data model, which includes
*             GPON/OMCI status and statistics exposed to other software
*             components. Note XPON data model and OMCI MIB are different.
*  PARAMETERS:
*      xponDbInitDataP - pointer to XponDbInitData.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet initXponDataModel(XponDbInitData *xponDbInitDataP)
{
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;

    if (ldb_isCommonGponObjectCreated(MDMOID_DEV2_XPON_ONU,
      NULL, NULL, NULL) == TRUE)
    {
        /*
         * If the XPON data model already exists, get iidStack info,
         * and update the XPON data model.
         */
        omciLog_debug("XPON DM exists");

        INIT_INSTANCE_ID_STACK(&iidStack);
        if (ldb_isCommonGponObjectCreated(MDMOID_DEV2_XPON_ONU,
          NULL, NULL, &iidStack) == TRUE)
        {
            saveOnuIidStack(iidStack);
        }

        if (ldb_isCommonGponObjectCreated(MDMOID_DEV2_XPON_ONU_ANI,
          NULL, NULL, &iidStack) == TRUE)
        {
            saveAniIidStack(iidStack);
        }

        /* Update read-only parameters in the DM . */
        ldb_updateSingleGponObject(MDMOID_DEV2_XPON, NULL, NULL,
          initXponObj, &(xponDbInitDataP->xponObj));

        getOnuIidStack(iidStack);
        ldb_updateCommonGponObjectEx(MDMOID_DEV2_XPON_ONU, initXponOnuObj,
          &(xponDbInitDataP->onuObj), &iidStack);

        getAniIidStack(iidStack);
        ldb_updateCommonGponObjectEx(MDMOID_DEV2_XPON_ONU_ANI,
          initXponOnuAniObj, &(xponDbInitDataP->aniObj), &iidStack);
    }
    else
    {
        /* If the XPON data model does not exist, instantiate. */

        omciLog_debug("XPON DM does not exist, create default");

        /* Initialize Dev2XponObject and Dev2XponOnuObject parameters. */
        ldb_addCommonGponObjectEx(MDMOID_DEV2_XPON_ONU, initXponOnuObjDefault,
          &(xponDbInitDataP->onuObj), &iidStack);
        saveOnuIidStack(iidStack);

        ldb_updateSingleGponObject(MDMOID_DEV2_XPON, NULL, NULL,
          initXponObj, &(xponDbInitDataP->xponObj));

        /* Initialize Dev2XponOnuAniObject parameters. */
        getOnuIidStack(iidStack);

        ldb_addCommonGponObjectEx(MDMOID_DEV2_XPON_ONU_ANI,
          initXponOnuAniObjDefault, &(xponDbInitDataP->aniObj), &iidStack);
        saveAniIidStack(iidStack);
    }

    /* Initialize Dev2XponOnuSoftwareObject parameters. */
    {
        UINT16 idx;
        Dev2XponOnuSoftwareObject swObj;

        for (idx = 0; idx < OMCI_SW_IMAGE_NUM_MAX; idx++)
        {
            getOnuIidStack(iidStack);
            swObj.ID = idx;

            ldb_addCommonGponObjectEx(MDMOID_DEV2_XPON_ONU_SOFTWARE,
              initXponSwObj, &swObj, &iidStack);
            saveSwIidStack(idx, iidStack);
        }
    }

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
    if (ldb_isCommonGponObjectCreated(MDMOID_DEV2_XPON_ONU_ETH_UNI,
      NULL, NULL, &iidStack) == TRUE)
    {
        saveUniIidStack(iidStack);
        ldb_updateCommonGponObjectEx(MDMOID_DEV2_XPON_ONU_ETH_UNI,
          initXponOnuEthUniObj, &(xponDbInitDataP->ethUniObj), &iidStack);
    }
    else
    {
        /* Initialize Dev2XponOnuEthUniObject parameters. */
        getOnuIidStack(iidStack);
        ldb_addCommonGponObjectEx(MDMOID_DEV2_XPON_ONU_ETH_UNI,
          initXponOnuEthUniObj, &(xponDbInitDataP->ethUniObj), &iidStack);
        saveUniIidStack(iidStack);
    }
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

    /* Initialize Dev2XponOnuAniTransceiverObject parameters. */
    if (xponDbInitDataP->isTrxPresent == TRUE)
    {
        getAniIidStack(iidStack);

        ldb_addCommonGponObjectEx(MDMOID_DEV2_XPON_ONU_ANI_TRANSCEIVER,
          updateXponTrxObj, &(xponDbInitDataP->trxObj), &iidStack);
        saveTrxIidStack(iidStack);
        setTrxPresentInDb(TRUE);
    }
    else
    {
        setTrxPresentInDb(FALSE);
    }

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  dmBBF_updateOmciGemDataInDb
*  PURPOSE:   Update the GEM port info in the XPON DM.
*  PARAMETERS:
*      gemPortId - GEM port id value.
*      cfgP - pointer to GEM port info.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmBBF_updateOmciGemDataInDb(UINT16 gemPortId, OmciGemCfg *cfgP)
{
    Dev2XponOnuAniTcGemPortObject gemObj = {0};
    InstanceIdStack aniIidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    if ((cfgP->dir > OMCI_FLOW_BOTH) ||
      (cfgP->gemPortType > OMCI_SERVICE_BROADCAST))
    {
        omciLog_error("Invalid dir %u or gemPortType %u",
          cfgP->dir, cfgP->gemPortType);
        return CMSRET_INVALID_ARGUMENTS;
    }

    gemObj.portID = gemPortId;
    gemObj.direction = getGemDirStr(cfgP->dir);
    gemObj.portType = getGemPortTypeStr(cfgP->gemPortType);

    omciCmsAcquireLockRetOnErr();

    getAniIidStack(aniIidStack);

    if (cfgP->action == OMCI_ACTION_CREATE)
    {
        ret = ldb_addCmpCommonGponObjectEx(MDMOID_DEV2_XPON_ONU_ANI_TC_GEM_PORT,
          cmpXponGemObj, &gemObj, updateXponGemObj, &gemObj, &aniIidStack);
        if (ret == CMSRET_SUCCESS)
        {
            getAniIidStack(aniIidStack);
            ldb_updateCommonGponObjectEx(MDMOID_DEV2_XPON_ONU_ANI_TC_GEM,
              incXponGemNum, NULL, &aniIidStack);
        }
    }
    else if (cfgP->action == OMCI_ACTION_EDIT)
    {
        ret = ldb_updateCommonGponObject(MDMOID_DEV2_XPON_ONU_ANI_TC_GEM_PORT,
          cmpXponGemObj, &gemObj, updateXponGemObj, &gemObj);
    }
    else if (cfgP->action == OMCI_ACTION_DELETE)
    {
        ret = ldb_delCommonGponObject(MDMOID_DEV2_XPON_ONU_ANI_TC_GEM_PORT,
          cmpXponGemObj, &gemObj);
        if (ret == CMSRET_SUCCESS)
        {
            getAniIidStack(aniIidStack);
            ldb_updateCommonGponObjectEx(MDMOID_DEV2_XPON_ONU_ANI_TC_GEM,
              decXponGemNum, NULL, &aniIidStack);
        }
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
*  FUNCTION:  dmBBF_deleteAllGemDataInDb
*  PURPOSE:   Delete all GEM port objects from the XPON DM in a single pass.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Designed for the MIB reset path. Using ldb_delAllCommonGponObjects()
*      reduces the deletion cost from O(N^2) (N individual calls, each
*      scanning from the list head) to O(N). After the bulk deletion the
*      portNumberOfEntries counter on the parent TC GEM object is zeroed to
*      keep it consistent with the now-empty instance list.
*****************************************************************************/
CmsRet dmBBF_deleteAllGemDataInDb(void)
{
    InstanceIdStack aniIidStack = EMPTY_INSTANCE_ID_STACK;
    CmsRet ret = CMSRET_SUCCESS;

    omciCmsAcquireLockRetOnErr();

    ret = ldb_delAllCommonGponObjects(MDMOID_DEV2_XPON_ONU_ANI_TC_GEM_PORT);
    if (ret == CMSRET_SUCCESS)
    {
        getAniIidStack(aniIidStack);
        ldb_updateCommonGponObjectEx(MDMOID_DEV2_XPON_ONU_ANI_TC_GEM,
          resetXponGemNum, NULL, &aniIidStack);
    }

    omciCmsReleaseLock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  dmBBF_updateOmciSwImgInfoInDb
*  PURPOSE:   Update the software image info in the XPON DM.
*  PARAMETERS:
*      swId - software image instance id.
*      swInfoP - pointer to software image info.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmBBF_updateOmciSwImgInfoInDb(OmciSwImgId swId, OmciSwImgInfo *swInfoP)
{
    Dev2XponOnuSoftwareObject swObj = {0};
    CmsRet ret = CMSRET_SUCCESS;

    omciCmsAcquireLockRetOnErr();

    swObj.ID = swId.id;
    swObj.version = &(swInfoP->imgVersion[0]);
    swObj.isCommitted = swInfoP->isCommitted;
    swObj.isActive = swInfoP->isActive;
    swObj.isValid = swInfoP->isValid;

    ret = ldb_updateCommonGponObject(MDMOID_DEV2_XPON_ONU_SOFTWARE,
      cmpXponSwObj, &swObj, updateXponSwObj, &swObj);

    omciCmsReleaseLock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  dmBBF_updateOpticalTrxDataInDb
*  PURPOSE:   Update the transceiver info in the XPON DM.
*  PARAMETERS:
*      opticalTrxDataP - pointer to the transceiver data.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmBBF_updateOpticalTrxDataInDb(GponOpticalTrxData *opticalTrxDataP)
{
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    OmciObjectAction action;
    Dev2XponOnuAniTransceiverObject trxObj = {0};
    CmsRet ret = CMSRET_SUCCESS;

    action = getObjAction(opticalTrxDataP->isPresent, isTrxPresentInDb());

    omciCmsAcquireLockRetOnErr();

    if (action == OMCI_ACTION_CREATE)
    {
        /* Device.XPON.ONU.{i}.ANI.{i}.Transceiver.{i}. - TRX is under ANI. */
        getAniIidStack(iidStack);

        /*
         * Set the transceiver static + runtime parameters. Read the static
         * data every time, this step can be skipped if the system supports
         * SFP removal/plugging related events, and the implementation
         * becomes event driven.
         */
        memset(&trxObj, 0x0, sizeof(Dev2XponOnuAniTransceiverObject));
        getTrxStaticData(&trxObj);
        fillTrxRuntimeData(&trxObj, opticalTrxDataP);

        ret = ldb_addCommonGponObjectEx(MDMOID_DEV2_XPON_ONU_ANI_TRANSCEIVER,
          updateXponTrxObj, &trxObj, &iidStack);
        freeTrxObjData(&trxObj);
        if (ret == CMSRET_SUCCESS)
        {
            saveTrxIidStack(iidStack);
            setTrxPresentInDb(TRUE);
        }
    }
    else if (action == OMCI_ACTION_DELETE)
    {
        getTrxIidStack(iidStack);

        ret = ldb_delCommonGponObjectEx(MDMOID_DEV2_XPON_ONU_ANI_TRANSCEIVER,
          &iidStack);
        if (ret == CMSRET_SUCCESS)
        {
            setTrxPresentInDb(FALSE);
        }
    }
    else if (action == OMCI_ACTION_EDIT)
    {
        getTrxIidStack(iidStack);

        /*
         * Set the transceiver static + runtime parameters. Read the static
         * data every time, this step can be skipped if the system supports
         * SFP removal/plugging related events, and the implementation
         * becomes event driven.
         */
        memset(&trxObj, 0x0, sizeof(Dev2XponOnuAniTransceiverObject));
        getTrxStaticData(&trxObj);
        fillTrxRuntimeData(&trxObj, opticalTrxDataP);

        ret = ldb_updateCommonGponObjectEx(MDMOID_DEV2_XPON_ONU_ANI_TRANSCEIVER,
          updateXponTrxObj, &trxObj, &iidStack);
        freeTrxObjData(&trxObj);
    }

    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("oid=%u, action=%d, ret=%d",
          MDMOID_DEV2_XPON_ONU_ANI_TRANSCEIVER, action, ret);
    }

    omciCmsReleaseLock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  dmBBF_updateDfltMib
*  PURPOSE:   Update the static OMCI MIB data in the XPON DM.
*  PARAMETERS:
*      dlftMibDataP - pointer to the static OMCI MIB data.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmBBF_updateDfltMib(OmciDfltMibData *dlftMibDataP)
{
    CmsRet ret = CMSRET_SUCCESS;

    omciCmsAcquireLockRetOnErr();

    ret = ldb_updateCommonGponObject(MDMOID_DEV2_XPON_ONU,
      NULL, NULL, updateXponOnuObj, dlftMibDataP);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("updateCommonGponObject() failed, oid=%u, ret=%d",
          MDMOID_DEV2_XPON_ONU, ret);
    }

    ret = ldb_updateCommonGponObject(MDMOID_DEV2_XPON_ONU_ANI_TC_ACTIVATION,
      NULL, NULL, initXponTcActObj, dlftMibDataP);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("updateCommonGponObject() failed, oid=%u, ret=%d",
          MDMOID_DEV2_XPON_ONU_ANI_TC_ACTIVATION, ret);
    }

    omciCmsReleaseLock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  dmBBF_updateOmciAniCfgInDb
*  PURPOSE:   Update the OMCI ANI configuration in the XPON DM.
*  PARAMETERS:
*      aniCfgP - pointer to the OMCI ANI configuration.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmBBF_updateOmciAniCfgInDb(OmciAniCfg *aniCfgP)
{
    Dev2XponOnuAniTcPerfThreshObject thrObj = {0};
    CmsRet ret = CMSRET_SUCCESS;

    thrObj.signalFail = aniCfgP->sfThr;
    thrObj.signalDegrade = aniCfgP->sdThr;

    omciCmsAcquireLockRetOnErr();

    ret = ldb_updateCommonGponObject(MDMOID_DEV2_XPON_ONU_ANI_TC_PERF_THRESH,
      NULL, NULL, updateXponPmThrObj, &thrObj);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("updateCommonGponObject() failed, oid=%u, ret=%d",
          MDMOID_DEV2_XPON_ONU_ANI_TC_PERF_THRESH, ret);
    }

    omciCmsReleaseLock();

    return ret;
}

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1

/*****************************************************************************
*  FUNCTION:  dmBBF_updateOmciVeipCfgInDb
*  PURPOSE:   Update the OMCI VEIP configuration in the XPON DM.
*  PARAMETERS:
*      uniCfgP - pointer to the OMCI UNI configuration.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmBBF_updateOmciVeipCfgInDb(OmciUniCfg *uniCfgP)
{
    Dev2XponOnuEthUniObject ethUniObj = {0};
    CmsRet ret = CMSRET_SUCCESS;

    ethUniObj.enable = uniCfgP->enable;
    ethUniObj.interdomainName = uniCfgP->interdomainNameP;

    omciCmsAcquireLockRetOnErr();

    ret = ldb_updateCommonGponObject(MDMOID_DEV2_XPON_ONU_ETH_UNI,
      NULL, NULL, updateXponOnuEthUniObj, &ethUniObj);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("updateCommonGponObject() failed, oid=%u, ret=%d",
          MDMOID_DEV2_XPON_ONU_ETH_UNI, ret);
    }

    omciCmsReleaseLock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  dmBBF_updateVeipOperStatusInDb
*  PURPOSE:   Update VEIP operational status in the XPON DM.
*  PARAMETERS:
*      operStatus - TRUE: up, FALSE: down.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmBBF_updateVeipOperStatusInDb(UBOOL8 operStatus)
{
    Dev2XponOnuEthUniObject ethUniObj = {0};
    CmsRet ret = CMSRET_SUCCESS;

    ethUniObj.status = getOnuOmciStatusName(operStatus);

    omciCmsAcquireLockRetOnErr();

    ret = ldb_updateCommonGponObject(MDMOID_DEV2_XPON_ONU_ETH_UNI,
      NULL, NULL, updateXponOnuEthUniObjStatus, &ethUniObj);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("updateCommonGponObject() failed, oid=%u, ret=%d",
          MDMOID_DEV2_XPON_ONU_ETH_UNI, ret);
    }

    omciCmsReleaseLock();

    return ret;
}

#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

/*****************************************************************************
*  FUNCTION:  dmBBF_updateTcLayerStatusInDb
*  PURPOSE:   Update the TC layer status in the XPON DM.
*  PARAMETERS:
*      tcStatusP - pointer to the TC layer status.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmBBF_updateTcLayerStatusInDb(GponOnuTcLayerStatus *tcStatusP)
{
    Dev2XponOnuAniObject aniObj = {0};
    Dev2XponOnuAniTcActivationObject tcActObj = {0};
    char onuStateBuf[BUFLEN_16] = {0};
    CmsRet ret = CMSRET_SUCCESS;

    snprintf(onuStateBuf, sizeof(onuStateBuf), "O%d", tcStatusP->onuState);

    /* Update ONU ID, ONU state in Dev2XponOnuAniTcActivationObject. */
    tcActObj.ONUID = tcStatusP->onuId;
    tcActObj.ONUState = onuStateBuf;

    omciCmsAcquireLockRetOnErr();

    ret = ldb_updateCommonGponObject(MDMOID_DEV2_XPON_ONU_ANI_TC_ACTIVATION,
      NULL, NULL, updateXponTcActObj, &tcActObj);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("updateCommonGponObject() failed, oid=%u, ret=%d",
          MDMOID_DEV2_XPON_ONU_ANI_TC_ACTIVATION, ret);
    }

    /* Update status in Dev2XponOnuAniObject. */
    aniObj.status = getOnuTcStatusName(tcStatusP->ifStatus);

    ret = ldb_updateCommonGponObject(MDMOID_DEV2_XPON_ONU_ANI,
      NULL, NULL, updateXponOnuAniObjStatus, &aniObj);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("updateCommonGponObject() failed, oid=%u, ret=%d",
          MDMOID_DEV2_XPON_ONU_ANI, ret);
    }

    omciCmsReleaseLock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  dmBBF_updateTcLayerAlarmsInDb
*  PURPOSE:   Update the TC layer alarms in the XPON DM.
*  PARAMETERS:
*      alarmMapP - pointer to the TC layer alarm map.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmBBF_updateTcLayerAlarmsInDb(UINT32 *alarmMapP)
{
    Dev2XponOnuAniTcAlarmsObject alarmsObj = {0};
    UINT32 alarmMap = *alarmMapP;
    CmsRet ret = CMSRET_SUCCESS;

    omciCmsAcquireLockRetOnErr();

    alarmsObj.LOS = ((alarmMap & TC_ALARM_ID_LOS) != 0) ? TRUE : FALSE;
    alarmsObj.LOF = ((alarmMap & TC_ALARM_ID_LOF) != 0) ? TRUE : FALSE;
    alarmsObj.SF = ((alarmMap & TC_ALARM_ID_SF) != 0) ? TRUE : FALSE;
    alarmsObj.SD = ((alarmMap & TC_ALARM_ID_SD) != 0) ? TRUE : FALSE;
    alarmsObj.LCDG = ((alarmMap & TC_ALARM_ID_LCDG) != 0) ? TRUE : FALSE;
    alarmsObj.TF = ((alarmMap & TC_ALARM_ID_TF) != 0) ? TRUE : FALSE;
    alarmsObj.SUF = ((alarmMap & TC_ALARM_ID_SUF) != 0) ? TRUE : FALSE;
    alarmsObj.MEM = ((alarmMap & TC_ALARM_ID_MEM) != 0) ? TRUE : FALSE;
    alarmsObj.DACT = ((alarmMap & TC_ALARM_ID_DACT) != 0) ? TRUE : FALSE;
    alarmsObj.DIS = ((alarmMap & TC_ALARM_ID_DIS) != 0) ? TRUE : FALSE;
    alarmsObj.MIS = ((alarmMap & TC_ALARM_ID_MIS) != 0) ? TRUE : FALSE;
    alarmsObj.PEE = ((alarmMap & TC_ALARM_ID_PEE) != 0) ? TRUE : FALSE;
    alarmsObj.RDI = ((alarmMap & TC_ALARM_ID_RDI) != 0) ? TRUE : FALSE;
    alarmsObj.LODS = ((alarmMap & TC_ALARM_ID_LODS) != 0) ? TRUE : FALSE;
    alarmsObj.ROGUE = FALSE;

    ret = ldb_updateCommonGponObject(MDMOID_DEV2_XPON_ONU_ANI_TC_ALARMS,
      NULL, NULL, updateXponTcAlarmsObj, &alarmsObj);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("updateCommonGponObject() failed, oid=%u, ret=%d",
          MDMOID_DEV2_XPON_ONU_ANI_TC_ALARMS, ret);
    }

    omciCmsReleaseLock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  dmBBF_getCfgDataInDb
*  PURPOSE:   Get configurable (RW) parameters from the XPON DM.
*  PARAMETERS:
*      xponCfgP - pointer to the XPON data model configuration data.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmBBF_getCfgDataInDb(OmciXponCfgParams *xponCfgP)
{
    InstanceIdStack iidOnu = EMPTY_INSTANCE_ID_STACK;
    InstanceIdStack iidAni = EMPTY_INSTANCE_ID_STACK;
    InstanceIdStack iidTcAct = EMPTY_INSTANCE_ID_STACK;
    Dev2XponOnuObject *onuObjP = NULL;
    Dev2XponOnuAniObject *aniObjP = NULL;
    Dev2XponOnuAniTcAuthenticationObject *tcAuthObjP = NULL;
    UINT8 *pwdP = NULL;
    UINT32 size = 0;
    CmsRet ret = CMSRET_SUCCESS;

    omciCmsAcquireLockRetOnErr();

    if ((ret = cmsObj_getNextFlags(MDMOID_DEV2_XPON_ONU, &iidOnu,
      OGF_NO_VALUE_UPDATE, (void**)&onuObjP)) == CMSRET_SUCCESS)
    {
        xponCfgP->onuEnable = onuObjP->enable;
        cmsObj_free((void**)&onuObjP);
    }
    else
    {
        /* XPON DB does not exist, use default values. */
        omciLog_error("cmsObj_get(MDMOID_DEV2_XPON_ONU) failed, "
          "ret=%d", ret);
        initDefaultXponCfgParams(xponCfgP);
        goto out1;
    }

    if ((ret = cmsObj_getNextFlags(MDMOID_DEV2_XPON_ONU_ANI, &iidAni,
      OGF_NO_VALUE_UPDATE, (void**)&aniObjP)) == CMSRET_SUCCESS)
    {
        xponCfgP->aniEnable = aniObjP->enable;
        cmsObj_free((void**)&aniObjP);
    }
    else
    {
        omciLog_error("cmsObj_get(MDMOID_DEV2_XPON_ONU_ANI) failed, "
          "ret=%d", ret);
        xponCfgP->aniEnable = TRUE;
    }

    xponCfgP->ploamPwdLen = 0;
    memset(&(xponCfgP->ploamPwd), 0x0, sizeof(xponCfgP->ploamPwd));

    if (cmsObj_getNextInSubTreeFlags(
      MDMOID_DEV2_XPON_ONU_ANI_TC_AUTHENTICATION, &iidAni, &iidTcAct,
      OGF_NO_VALUE_UPDATE, (void**)&tcAuthObjP)
      == CMSRET_SUCCESS)
    {
        if ((tcAuthObjP->password != NULL) &&
          (strlen(tcAuthObjP->password) != 0))
        {
            if (tcAuthObjP->hexadecimalPassword == TRUE)
            {
                if ((cmsUtl_hexStringToBinaryBuf(tcAuthObjP->password,
                  &pwdP, &size) == CMSRET_SUCCESS))
                {
                    if (size <= PLOAM_PASSWORD_SIZE_BYTES)
                    {
                        xponCfgP->ploamPwdLen = size;
                        memcpy(&(xponCfgP->ploamPwd), pwdP, size);
                    }
                    else
                    {
                        cmsLog_error("Invalid hex password length %u, max=%u",
                          size, PLOAM_PASSWORD_SIZE_BYTES);
                    }
                }
                else
                {
                    cmsLog_error("cmsUtl_hexStringToBinaryBuf() failed, "
                      "password=%s", tcAuthObjP->password);
                }
                omciMem_freeAndNullPtr(pwdP);
            }
            else
            {
                if (strlen(tcAuthObjP->password) <= PLOAM_PASSWORD_SIZE_BYTES)
                {
                    xponCfgP->ploamPwdLen = strlen(tcAuthObjP->password);
                    memcpy(&(xponCfgP->ploamPwd), tcAuthObjP->password,
                      xponCfgP->ploamPwdLen);
                }
                else
                {
                    cmsLog_error("Invalid password length, password=%s, len=%u, "
                      "max=%u when hexadecimalPassword is FALSE",
                      tcAuthObjP->password, (UINT32)strlen(tcAuthObjP->password),
                      PLOAM_PASSWORD_SIZE_BYTES);
                    ret = CMSRET_INVALID_PARAM_VALUE;
                }
            }
        }
        cmsObj_free((void**)&tcAuthObjP);
    }
    else
    {
        cmsLog_error("cmsObj_getNextInSubTreeFlags("
          "MDMOID_DEV2_XPON_ONU_ANI_TC_AUTHENTICATION) "
          "failed, ret=%d", ret);
    }

out1:
    omciCmsReleaseLock();

    cmsLog_debug("onuEnable=%d, aniEnable=%d, ploamPwdLen=%u",
      xponCfgP->onuEnable, xponCfgP->aniEnable, xponCfgP->ploamPwdLen);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  dmBBF_initDataModel
*  PURPOSE:   Collect the data from OmciSysConf, transceiver, etc., then
*             initialize the XPON data model.
*  PARAMETERS:
*      omciCfgDataP - pointer to OmciSysConf.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmBBF_initDataModel(OmciSysConf *omciCfgDataP)
{
    XponDbInitData xponDbInitData = {0};
    char interdomainID[BUFLEN_256] = {0};

    xponDbInitData.xponObj.ONUNumberOfEntries = 1;

    /* Set default enable value to TRUE. */
    xponDbInitData.onuObj.enable = TRUE;
    xponDbInitData.onuObj.ANINumberOfEntries = 1;
    xponDbInitData.onuObj.softwareImageNumberOfEntries =
      OMCI_SW_IMAGE_NUM_MAX;

    /* No need to populate ethernetUNI ports in the L2 SFU case. */
#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
    xponDbInitData.onuObj.ethernetUNINumberOfEntries = 1;
#else /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
    xponDbInitData.onuObj.ethernetUNINumberOfEntries = 0;
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

    /*
     * Initialize Dev2XponOnuEthUniObject parameters.
     *
     * ethUniObj.ANIs is empty: "For an ONU with a single TC layer device,
     * the parameter value can be either empty for simplicity."
     */
    if (omciCfgDataP->eth.veipPptpUni0 == TRUE)
    {
        /* "PPTP_ETH_UNI as VEIP". */
        snprintf(interdomainID, sizeof(interdomainID), "(%s,%u)",
          ETHUNI_TYPE_PPTP_STR, omciCfgDataP->eth.veipMeId1);
    }
    else
    {
        snprintf(interdomainID, sizeof(interdomainID), "(%s,%u)",
          ETHUNI_TYPE_VEIP_STR, omciCfgDataP->eth.veipMeId1);
    }

    xponDbInitData.ethUniObj.interdomainID = interdomainID;
    xponDbInitData.ethUniObj.name = OMCI_VEIP_IF_NAME;

    /* Set default enable value to TRUE. */
    xponDbInitData.aniObj.enable = TRUE;
    xponDbInitData.aniObj.PONMode =
      getGponIfTypeName(omciCfgDataP->ani.ponIfType);
    xponDbInitData.aniObj.transceiverNumberOfEntries = 1;
    xponDbInitData.aniObj.name = GPON_DEF_IFNAME;

    /* Initialize Dev2XponOnuAniTransceiverObject parameters. */
    {
        TRX_INFOMATION trxStaticInfo = {0};

        if (bcmOpTrx_getOpticalTrxStaticInfo(&trxStaticInfo) != BCMRET_SUCCESS)
        {
            omciLog_notice("Get TrxStaticInfo failed");
            xponDbInitData.isTrxPresent = FALSE;
        }
        else
        {
            xponDbInitData.isTrxPresent = TRUE;
            xponDbInitData.trxObj.ID = 0;
            xponDbInitData.trxObj.identifier = trxStaticInfo.form_factor;

            /* Vendor name. */
            xponDbInitData.trxObj.vendorName =
              omciUtl_removeTrailingSpace((char*)trxStaticInfo.vendor_name);

            /* Vendor part number. */
            xponDbInitData.trxObj.vendorPartNumber =
              omciUtl_removeTrailingSpace((char*)trxStaticInfo.vendor_pn);

            /* Vendor revision number. */
            xponDbInitData.trxObj.vendorRevision =
              omciUtl_removeTrailingSpace((char*)trxStaticInfo.vendor_rev);

            xponDbInitData.trxObj.connector = MDMVS_SC;
            xponDbInitData.trxObj.PONMode =
              getGponIfTypeName(omciCfgDataP->ani.ponIfType);
            xponDbInitData.trxObj.nominalBitRateDownstream =
              getGponIfLineRate(omciCfgDataP->ani.ponIfType, TRUE);
            xponDbInitData.trxObj.nominalBitRateUpstream =
              getGponIfLineRate(omciCfgDataP->ani.ponIfType, FALSE);
        }
    }

    omciCmsAcquireLockRetOnErr();

    initXponDataModel(&xponDbInitData);

    omciCmsReleaseLock();

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  dmBBF_exitDataModel
*  PURPOSE:   Clean up the XPON data model.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmBBF_exitDataModel(void)
{
    if (ldb_isCommonGponObjectCreated(MDMOID_DEV2_XPON_ONU,
      NULL, NULL, NULL) == TRUE)
    {
        ldb_delCommonGponObject(MDMOID_DEV2_XPON_ONU, NULL, NULL);
    }

    return CMSRET_SUCCESS;
}

#endif /* DMP_XPON_BBF_DM_1 */
