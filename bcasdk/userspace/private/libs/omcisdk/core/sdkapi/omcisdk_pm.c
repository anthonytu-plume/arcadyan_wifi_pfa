/***********************************************************************
 *
 *  Copyright (c) 2018 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:omcid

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
*      OMCISDK API functions used by Performance Monitoring module only.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "me_handlers.h"
#include "omcisdk_api.h"
#include "omci_pm_api.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  osapi_getOnuInvData
*  PURPOSE:   Get ONU inventory data.
*  PARAMETERS:
*      onuInvDataP - pointer to ONU inventory data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void osapi_getOnuInvData(OnuInvData *onuInvDataP)
{
    omcimib_lock();
    omciInv_getOnuInvData(onuInvDataP);
    omcimib_unlock();
}

/*****************************************************************************
*  FUNCTION:  osapi_setArcByOidMeId
*  PURPOSE:   Set ARC mode by oid and meId pair.
*  PARAMETERS:
*      oid - object id.
*      meId - ME id.
*      arcMode - ARC mode.
*  RETURNS:
*      TRUE if the object exists and the set is OK, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 osapi_setArcByOidMeId(UINT16 oid, UINT16 meId, UBOOL8 arcMode)
{
    CmsRet ret = CMSRET_SUCCESS;

    omcimib_lock();
    ret = mibWrapper_setAttrValueInt(oid, meId, "arc", arcMode);
    omcimib_unlock();

    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("mibWrapper_setAttrValueInt(arc) failed, "
          "oidMeId(%u,%u), arcMode=%d, ret=%d", oid, meId, arcMode, ret);
    }

    return (ret == CMSRET_SUCCESS);
}

/*****************************************************************************
*  FUNCTION:  osapi_setGemEncryptionState
*  PURPOSE:   Set GEM port encryption state.
*  PARAMETERS:
*      portId - GEM port ID.
*      state - GEM port encryption state.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet osapi_setGemEncryptionState(UINT32 portId, UINT32 state)
{
    CmsRet ret = CMSRET_SUCCESS;

    omcimib_lock();
    ret = rutMib_setGemEncryptionState(portId, state);
    omcimib_unlock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  osapi_updateOmciObjStatus
*  PURPOSE:   Update OMCI object read-only status attributes. This function
*             is used by omcipmd, which periodically polls the state data,
*             and update the OMCI MIB accordingly.
*  PARAMETERS:
*      objP - Pointer to the object status.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet osapi_updateOmciObjStatus(void *objP)
{
    CmsRet ret = CMSRET_SUCCESS;

    retOnCondLogErrMsgRc((objP == NULL), "Invalid input",
      CMSRET_INVALID_ARGUMENTS);

    omcimib_lock();
    ret = rutMib_updateObjStatus(objP);
    omcimib_unlock();

    return ret;
}

/*****************************************************************************
*  FUNCTION:  osapi_getOmciObj
*  PURPOSE:   Get the given OMCI object.
*  PARAMETERS:
*      oid - object id.
*      meId - ME id.
*      objPP - pointer to the OMCI object if found.
*  RETURNS:
*      Found or not.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 osapi_getOmciObj(UINT16 oid, UINT16 meId, void **objPP)
{
    UBOOL8 found = FALSE;

    retOnCondLogErrMsgMeKeyRc((objPP == NULL), "Invalid input",
      oid, meId, FALSE);

    omcimib_lock();
    found = rutMib_getObjByOidMeId(oid, meId, objPP);
    omcimib_unlock();

    return found;
}

/*****************************************************************************
*  FUNCTION:  osapi_getPhyPortIndexFromMeId
*  PURPOSE:   Get physical port index from the given ME type and id.
*  PARAMETERS:
*      oid - object id.
*      meId - ME id.
*      portIdxP - pointer to physical port index.
*      tpTypeP - TP type if the ME instance is a MAC bridge port.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet osapi_getPhyPortIndexFromMeId(UINT16 oid, UINT16 meId,
  UINT32 *portIdxP, UINT8 *tpTypeP)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Note: tpTypeP can be NULL. */
    retOnCondLogErrMsgMeKeyRc((portIdxP == NULL), "Invalid input",
      oid, meId, CMSRET_INVALID_ARGUMENTS);

    omcimib_lock();

    if (oid == MDMOID_GEM_PORT_NETWORK_CTP)
    {
        ret = mibUtil_getGemIndexFromGemPort(meId, portIdxP);
    }
    else if ((oid == MDMOID_GEM_INTERWORKING_TP) ||
      (oid == MDMOID_MULTICAST_GEM_INTERWORKING_TP))
    {
        ret = mibUtil_getGemIndexFromGemIwtp(oid, meId, portIdxP);
    }
    else if (oid == MDMOID_MAPPER_SERVICE_PROFILE)
    {
        ret = mibUtil_getGemIndexFromMapper(meId, portIdxP);
    }
    else if (oid == MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA)
    {
        ret = mibUtil_getPhyPortIndexFromMacBpcd(meId, tpTypeP, NULL, portIdxP);
    }
    else
    {
        ret = CMSRET_INVALID_ARGUMENTS;
        omciLog_error("Invalid oid %d", oid);
    }

    omcimib_unlock();

    return ret;
}

