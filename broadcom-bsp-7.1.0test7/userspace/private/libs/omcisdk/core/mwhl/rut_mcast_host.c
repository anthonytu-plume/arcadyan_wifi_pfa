/***********************************************************************
 *
 *  Copyright (c) 2008 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2012:proprietary:omcid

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
*      OMCI RUT utility for multicast. Functions in this file are related to
*      the "host controlled multicast" feature, which is similar to the static
*      ACL but uses the dynamic ACL table. This feature is irrelevant to the
*      normal dynamic ACL usage as defined in G.988.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "me_handlers.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  msciMopCmpFunc
*  PURPOSE:   Check whether the MSCI object match with the given MOP ME.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 msciMopCmpFunc(void *objP, void *ctxP)
{
    MulticastSubscriberConfigInfoObject *entryP =
      (MulticastSubscriberConfigInfoObject*)objP;
    OmciGenObject *dataP = (OmciGenObject*)ctxP;
    UBOOL8 found = FALSE;

    found = (entryP->multicastOperProfilePtr == MEID(dataP));

    return found;
}

/*****************************************************************************
*  FUNCTION:  msciMopCmpFunc
*  PURPOSE:   Check whether the MSCI object match with the given MOP ME.
*  PARAMETERS:
*      mopMeId - MOP ME id.
*      msciMeIdP - returned MSCI ME id.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      In theory, it is possible to have multiple associated MSCI ME instances
*      for a given MOP ME instance. This function, as well as the "host
*      controlled multicast" feature implemented in this file, assumes 1:1
*      mapping based on multicastOperProfilePtr (multicastServicePackageTable
*      not used).
******************************************************************************/
static CmsRet getMsciMeIdByMopMeId(UINT32 mopMeId, UINT32 *msciMeIdP)
{
    OmciGenObject genData = {0};
    MulticastSubscriberConfigInfoObject *msciObjP = NULL;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    genData._oid = MDMOID_MULTICAST_OPERATIONS_PROFILE;
    genData.managedEntityId = mopMeId;

    if (mibWrapper_getObjByTravComp(MDMOID_MULTICAST_SUBSCRIBER_CONFIG_INFO,
      msciMopCmpFunc, (void*)&genData, (void**)&msciObjP, NULL) == TRUE)
    {
        *msciMeIdP = MEID(msciObjP);
        mibWrapper_checkAndFreeObj(msciObjP);
        ret = CMSRET_SUCCESS;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_buildMcastAclEntryUpdateContext
*  PURPOSE:   Get bridge and UNI port related to the given MSCI ME id.
*  PARAMETERS:
*      msciMeId - MSCI ME id.
*      brgIdP - MAC bridge id.
*      uniPortP - pointer to the UNI port id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutGpon_buildMcastAclEntryUpdateContext(UINT16 mopMeId,
  OmciObjKey *rObjKeyP, OmciMcastAclEntryUpdateContext *ctxP)
{
    UINT32 msciMeId = 0;
    OmciObjKey linkerObjKey = {0};
    OmciObjKey bridgeObjKey = {0};
    MacBridgePortConfigDataObject *mbpcdObjP = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    ret = getMsciMeIdByMopMeId(mopMeId, &msciMeId);
    if (ret != CMSRET_SUCCESS)
    {
        /* If the context is not complete, just return silently. */
        omciLog_debug("msciObj for mopMeId=%u not exist, ret=%d",
          mopMeId, ret);
        return ret;
    }

    linkerObjKey.oid = MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA;
    linkerObjKey.meId = msciMeId;
    bridgeObjKey.oid = MDMOID_MAC_BRIDGE_SERVICE_PROFILE;
    ret = mibUtil_findLinkedMe(&linkerObjKey, &bridgeObjKey);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_debug("getBridgeObjKeyFromLinkerObjKey() failed, "
          "linker oidMeId(%u,%u), ret=%d",
          linkerObjKey.oid, linkerObjKey.meId, ret);
        return ret;
    }

    ret = mibUtil_getBridgeNameFromBrgMapperMeId(
      MDMOID_MAC_BRIDGE_SERVICE_PROFILE, bridgeObjKey.meId,
      ctxP->brgId.name, NULL);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_debug("getBridgeNameFromBrgMapperMeId(%u) failed, ret=%d",
          bridgeObjKey.meId, ret);
        return ret;
    }

    /*
     * Get UNI information from MBPCD ME object. This does not consider
     * the model where a MSCI is linked with a 802.1p mapper (not seen in
     * known deployments).
     */
    if ((rutMib_getObjByOidMeId(MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA,
      msciMeId, (void**)&mbpcdObjP) == TRUE) &&
      (isUniMacBpcd(mbpcdObjP->tpType)))
    {
        UINT16 tpOid = rutMib_getMacBpTpOid(mbpcdObjP->tpType);

        setOidMeIdKey(*rObjKeyP, tpOid, mbpcdObjP->tpPointer);
        ctxP->mopMeId = mopMeId;
        ctxP->brgId.id = bridgeObjKey.meId;
    }
    else
    {
        omciLog_debug("Get UNI from MBPCD(meId=%u) failed", msciMeId);
        ret = CMSRET_OBJECT_NOT_FOUND;
    }

    mibWrapper_checkAndFreeObj(mbpcdObjP);
    return ret;
}
