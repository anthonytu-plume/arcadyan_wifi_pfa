/***********************************************************************
 *
 *  Copyright (c) 2017 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2017:proprietary:omcid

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
*      OMCI MiddleWare utility: interface related.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omcimwll_util.h"
#include "omci_dm_util.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define updatePalIfBrgIf(_ifName, _toCreate, _ret) \
{ \
  OwPalResourceId _rcId = {0}; \
  OwPalUpdateIfParams _puiParams = {0}; \
 \
  _rcId.ifNameP = (char*)(_ifName); \
  _puiParams.action = ((_toCreate) == TRUE) ? \
    OMCI_ACTION_CREATE: OMCI_ACTION_DELETE; \
  (_ret) = (CmsRet)_owpal_updateIf(OWPAL_UPDTIF_BRGIF, &_rcId, &_puiParams); \
}

#define updatePalL2McastSnoopMode(_ifName) \
{ \
  OwPalResourceId _rcId = {0}; \
  OwPalUpdateL2dataParams _pulParams = {0}; \
 \
  snprintf(_rcId.brgId.name, sizeof(_rcId.brgId.name), "%s", (_ifName)); \
  _pulParams.mcastSnoop.isMld = FALSE; \
  _pulParams.mcastSnoop.snoopingEnable = TRUE;\
  (void)_owpal_updateL2data(OWPAL_UPDTL2_MCASTSNOOPMODE, \
    &_rcId, &_pulParams); \
}

#define updateSalMcastSnoopingIntf(_ifName, _isAdd) \
{ \
  OwSalUpdateMcastParams _salParams = {0}; \
 \
  _salParams.snoopingIntf.mcastBrgIfName = (char*)(_ifName); \
  _salParams.snoopingIntf.isAdd = (_isAdd); \
  (void)_owsal_updateMcast(OWSAL_UPDTMCAST_SNOOPINGINTF, NULL, &_salParams); \
}


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  mwLL_addBridgeInterface
*  PURPOSE:   Add interface for the given bridge.
*  PARAMETERS:
*      ifcName - bridge interface name.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mwLL_addBridgeInterface(const char *ifcName)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Do nothing if bridge interface is already existed. */
    if (mwLL_isInterfaceExisted(ifcName) == TRUE)
    {
        omciLog_debug("ifcName=%s already exists", ifcName);
        return ret;
    }

    updatePalIfBrgIf(ifcName, TRUE, ret);
    if (ret == CMSRET_SUCCESS)
    {
        updatePalL2McastSnoopMode(ifcName);
        mwLL_setIfUp(ifcName);
        updateSalMcastSnoopingIntf(ifcName, TRUE);

        /*
         * Set the flag to indicate there is new configuration info for
         * the external multicast component.
         */
        omciDm_setMcastCtrlUpdateFlag(TRUE);
    }
    else
    {
        omciLog_error("addBridgeInterface() failed, ifcName=%s, ret=%u",
          ifcName, ret);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_deleteBridgeInterface
*  PURPOSE:   Delete the given bridge interface.
*  PARAMETERS:
*      ifcName - bridge interface name.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mwLL_deleteBridgeInterface(const char *ifcName)
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Do nothing if bridge interface does not exist yet. */
    if (mwLL_isInterfaceExisted(ifcName) == FALSE)
    {
        omciLog_debug("ifcName=%s does not exist", ifcName);
        return ret;
    }

    updatePalIfBrgIf(ifcName, FALSE, ret);
    if (ret == CMSRET_SUCCESS)
    {
        updateSalMcastSnoopingIntf(ifcName, FALSE);

        /*
         * Set the flag to indicate there is new configuration info for
         * the external multicast component.
         */
        omciDm_setMcastCtrlUpdateFlag(TRUE);
    }
    else
    {
        omciLog_error("deleteBridgeInterface() failed, ifcName=%s, ret=%u",
          ifcName, ret);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_isInterfaceExisted
*  PURPOSE:   Check whether the given interface exists.
*  PARAMETERS:
*      ifcName - interface name.
*  RETURNS:
*      TRUE - exist, FALSE - otherwise.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 mwLL_isInterfaceExisted(const char *ifcName)
{
    OwPalResourceId rcId = {0};
    OwPalGetIfParams pgiParams = {.isExisted = FALSE};
    CmsRet ret = CMSRET_SUCCESS;

    rcId.ifNameP = (char*)ifcName;
    ret = (CmsRet)_owpal_getIf(OWPAL_GETIF_STATUS, &rcId, &pgiParams);

    return ((ret == CMSRET_SUCCESS)? pgiParams.isExisted : FALSE);
}

/*****************************************************************************
*  FUNCTION:  mwLL_addGemToDefaultGponIf
*  PURPOSE:   Add a GEM port to the GPONDEF interface.
*  PARAMETERS:
*      gemIndex - GEM port index.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mwLL_addGemToDefaultGponIf(UINT16 gemIndex __attribute__((unused)))
{
    mwLL_setIfUp(GPON_DEF_IFNAME);
}

/*****************************************************************************
*  FUNCTION:  mwLL_removeGemFromDefaultGponIf
*  PURPOSE:   Remove a GEM port from the GPONDEF interface.
*  PARAMETERS:
*      gemIndex - GEM port index.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mwLL_removeGemFromDefaultGponIf(UINT16 gemIndex __attribute__((unused)))
{
    UINT32 refCnt = omciDm_getGemRefCnt();

    if (refCnt <= 1)
    {
        /* In the process of removing the last GEM. */
        mwLL_setIfDown(GPON_DEF_IFNAME);
    }
    else
    {
        omciLog_debug("gemIndex=%u, refCnt=%u", gemIndex, refCnt);
    }
}
