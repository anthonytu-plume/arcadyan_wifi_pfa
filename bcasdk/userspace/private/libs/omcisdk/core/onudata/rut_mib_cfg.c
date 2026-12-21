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
*      OMCI MIB configuration related functions.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "me_handlers.h"


/* ---- Private Constants and Types --------------------------------------- */

typedef void (*GetObjStatusUpdateFunc)(OmciGenObject *genObjP, void *statusP);

#define EXTVLAN_DFLTRULE_MAX       3
/* Note: update to reduce the number of default rules. */
#define EXTVLAN_DFLTRULE_NUM       EXTVLAN_DFLTRULE_MAX


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

static void updateSinglePptpEthUniObjStatus(OmciGenObject *genObjP,
  void *statusP);
static void updateSingleAniGObjStatus(OmciGenObject *genObjP, void *statusP);
static GetObjStatusUpdateFunc getObjStatusUpdateFunc(UINT16 oid);
static UBOOL8 updateMacBridgeConfigDataObj(void *objP, void *dataP);


/* ---- Private Variables ------------------------------------------------- */

/*
 * Default tagRules defined in clause 9.3.13 Extended VLAN
 * tagging operation configuration data of ITU-T G.988.
 */
static UINT8 extVlanDefaultTagRules[EXTVLAN_DFLTRULE_MAX][OMCI_EXTVLAN_TAGRULE_LEN] =
{
  /* no-tag. */
  {
    0xF8, 0x00, 0x00, 0x00, 0xF8, 0x00, 0x00, 0x00,
    0x00, 0x0F, 0x00, 0x00, 0x00, 0x0F, 0x00, 0x00
  },
  /* 1-tag. */
  {
    0xF8, 0x00, 0x00, 0x00, 0xE8, 0x00, 0x00, 0x00,
    0x00, 0x0F, 0x00, 0x00, 0x00, 0x0F, 0x00, 0x00
  },
  /* 2-tag. */
  {
    0xE8, 0x00, 0x00, 0x00, 0xE8, 0x00, 0x00, 0x00,
    0x00, 0x0F, 0x00, 0x00, 0x00, 0x0F, 0x00, 0x00
  }
};


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  updateMacBridgeConfigDataObj
*  PURPOSE:   Update the specified object.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      TRUE - the object attributes are updated.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 updateMacBridgeConfigDataObj(void *objP, void *dataP)
{
    ((MacBridgeConfigDataObject*)objP)->priority =
      ((MacBridgeConfigDataObject*)dataP)->priority;
    ((MacBridgeConfigDataObject*)objP)->helloTime =
      ((MacBridgeConfigDataObject*)dataP)->helloTime;
    ((MacBridgeConfigDataObject*)objP)->forwardDelay =
      ((MacBridgeConfigDataObject*)dataP)->forwardDelay;

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  rutMib_addAutoMacBridgeConfigDataObject
*  PURPOSE:   Create MacBridgeConfigData object with information given by
*             MacBridgeServiceProfile object. This object is automatically
*             created while creating MacBridgeServiceProfile object.
*  PARAMETERS:
*      mbspObjP - pointer to MacBridgeServiceProfile object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutMib_addAutoMacBridgeConfigDataObject
  (MacBridgeServiceProfileObject *mbspObjP)
{
    MacBridgeConfigDataObject *objP = NULL;
    UINT16 oid = MDMOID_MAC_BRIDGE_CONFIG_DATA;
    CmsRet ret = CMSRET_SUCCESS;

    ret = (CmsRet)omciObj_initObj(oid, (void**)&objP);
    retOnErrMeKey("MacBridgeConfigDataObj", oid, MEID(mbspObjP), ret);

    /* Set MEID and attribute values. */

    setObjMeId(objP, MEID(mbspObjP));

    objP->priority = mbspObjP->priority;
    objP->helloTime = mbspObjP->helloTime;
    objP->forwardDelay = mbspObjP->forwardDelay;

    /* Add object to the OMCI MIB. */
    ret = mibWrapper_addObjCb(oid, (void*)objP);
    mibWrapper_checkAndFreeObj(objP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_setAutoMacBridgeConfigDataObject
*  PURPOSE:   Set MacBridgeConfigData object with information given by
*             MacBridgeServiceProfile object. This object is automatically
*             changed while MacBridgeServiceProfile object is changed.
*  PARAMETERS:
*      mbspObjP - pointer to MacBridgeServiceProfile object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutMib_setAutoMacBridgeConfigDataObject(MacBridgeServiceProfileObject
  *mbspObjP)
{
    MacBridgeConfigDataObject obj = {0};
    CmsRet ret = CMSRET_SUCCESS;

    obj.priority = mbspObjP->priority;
    obj.helloTime = mbspObjP->helloTime;
    obj.forwardDelay = mbspObjP->forwardDelay;

    ret = mibWrapper_setObjDataByOidMeId(MDMOID_MAC_BRIDGE_CONFIG_DATA,
      MEID(mbspObjP), 0, updateMacBridgeConfigDataObj, &obj);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_addExtVlanMeRfvtoTableDefaultEntries
*  PURPOSE:   Add default Extended VLAN tagging rules to
*             ReceivedFrameVlanTaggingOperationTable. This function is called
*             while creating the EXT VLAN object.
*  PARAMETERS:
*      meId - OMCI ME instance.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutMib_addExtVlanMeRfvtoTableDefaultEntries(UINT16 meId)
{
    UINT32 hexStrLen;
    UINT8 i = 0;
    char *str = NULL;
    CmsRet ret = CMSRET_SUCCESS;
    CmsRet finalRet = CMSRET_SUCCESS;

    /* Clean up table entries. */
    mibWrapper_clearAllTableAttrEntriesByOidMeId(
      MDMOID_EXTENDED_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA, meId,
      MDMOID_RX_FRAME_VLAN_TAG_OPER_TABLE);

    hexStrLen = OMCI_EXTVLAN_TAGRULE_LEN * 2;

    for (i = 0; i < EXTVLAN_DFLTRULE_NUM; i++)
    {
        if ((ret = omciUtl_binaryBufToHexString(extVlanDefaultTagRules[i],
          OMCI_EXTVLAN_TAGRULE_LEN, &str)) == CMSRET_SUCCESS)
        {
            /*
             * keyStrOffset=0, keyStrLen=16: the key is the first 16 hex
             * chars (= 8 binary bytes: the outer+inner VLAN filter words).
             * All callers of setSingleTableEntryByOidMeId for this TA must
             * pass the same keyStrOffset/keyStrLen.
             */
            mibWrapper_setSingleTableEntryByOidMeId(
              MDMOID_EXTENDED_VLAN_TAGGING_OPERATION_CONFIGURATION_DATA, meId,
              MDMOID_RX_FRAME_VLAN_TAG_OPER_TABLE,
              OMCI_ENTRY_ACTION_ADD, str, hexStrLen, 0, 16);
            omciMem_freeAndNullPtr(str);
        }
        else
        {
            /*
             * Latch the first failure instead of letting a later
             * successful iteration overwrite ret back to CMSRET_SUCCESS.
             */
            omciLog_error("omciUtl_binaryBufToHexString() failed for "
              "default ExtVlan rule %u, meId=%u, ret=%d", i, meId, ret);
            if (finalRet == CMSRET_SUCCESS)
            {
                finalRet = ret;
            }
        }
    }

    return finalRet;
}

/*****************************************************************************
*  FUNCTION:  cmpGemPortId
*  PURPOSE:   Compare whether the GEM portId value matches with input.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 cmpGemPortId(void *objP, void *ctxP)
{
    UBOOL8 match = (((GemPortNetworkCtpObject*)objP)->portIdValue ==
      ((GemPortNetworkCtpObject*)ctxP)->portIdValue);

    return match;
}

/*****************************************************************************
*  FUNCTION:  rutMib_setGemEncryptionState
*  PURPOSE:   set encryptionState attribute in GEM Port Network CTP ME.
*  PARAMETERS:
*      portId - GEM Port ID
*      encryptionState - encryption state (1-encrypted, 0-not encrypted).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutMib_setGemEncryptionState(UINT32 portId, UINT32 encryptionState)
{
    GemPortNetworkCtpObject gemData = {0};
    GemPortNetworkCtpObject *objP = NULL;
    InstanceInfo iiMe;
    UBOOL8 found = FALSE;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    gemData.portIdValue = portId;
    found = mibWrapper_getObjByTravComp(MDMOID_GEM_PORT_NETWORK_CTP,
      cmpGemPortId, (void*)&gemData, (void**)&objP, &iiMe);
    if (found == TRUE)
    {
       objP->encryptionState = encryptionState;
       mibWrapper_setObjNoRclCb(&iiMe, objP);
       mibWrapper_checkAndFreeObj(objP);
       ret = CMSRET_SUCCESS;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  updatePptpEthUniObjStatus
*  PURPOSE:   Update read-only status attributes for the given OMCI object.
*  PARAMETERS:
*      genObjP - pointer to the OMCI object in MIB.
*      statusP - pointer to the status.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static void updateSinglePptpEthUniObjStatus(OmciGenObject *genObjP,
  void *statusP)
{
    PptpEthernetUniObject *mibObjP = (PptpEthernetUniObject*)genObjP;
    PptpEthernetUniObject *statusObjP = (PptpEthernetUniObject*)statusP;

    mibObjP->operState = statusObjP->operState;
    mibObjP->configInd = statusObjP->configInd;
}

/*****************************************************************************
*  FUNCTION:  updateSingleAniGObjStatus
*  PURPOSE:   Update read-only status attributes for the given OMCI object.
*  PARAMETERS:
*      genObjP - pointer to the OMCI object in MIB.
*      statusP - pointer to the status.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static void updateSingleAniGObjStatus(OmciGenObject *genObjP, void *statusP)
{
    AniGObject *mibObjP = (AniGObject*)genObjP;
    AniGObject *statusObjP = (AniGObject*)statusP;

    mibObjP->opticalSignalLevel = statusObjP->opticalSignalLevel;
    mibObjP->txOpticalLevel = statusObjP->txOpticalLevel;
}

/*****************************************************************************
*  FUNCTION:  getObjStatusUpdateFunc
*  PURPOSE:   Get status update function for the given OMCI object.
*  PARAMETERS:
*      oid - object id.
*  RETURNS:
*      Pointer to the update function.
*  NOTES:
*      None.
*****************************************************************************/
static GetObjStatusUpdateFunc getObjStatusUpdateFunc(UINT16 oid)
{
    GetObjStatusUpdateFunc funcP = NULL;

    switch (oid)
    {
        case MDMOID_PPTP_ETHERNET_UNI:
            funcP = updateSinglePptpEthUniObjStatus;
            break;
        case MDMOID_ANI_G:
            funcP = updateSingleAniGObjStatus;
            break;
        default:
            omciLog_error("Invalid oid=%u", oid);
            break;
    }

    return funcP;
}

/*****************************************************************************
*  FUNCTION:  rutMib_updateObjStatus
*  PURPOSE:   Update read-only status attributes for the given OMCI object.
*  PARAMETERS:
*      objP - pointer to OMCI object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutMib_updateObjStatus(void *statusP)
{
    OmciGenObject *genObjP = NULL;
    OmciGenObject *statusObjP = (OmciGenObject*)statusP;
    InstanceInfo ii;
    GetObjStatusUpdateFunc funcP = NULL;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    if (mibWrapper_getObjByOidMeId(statusObjP->_oid,
      MEID(statusObjP), (void**)&genObjP, &ii) == TRUE)
    {
        funcP = getObjStatusUpdateFunc(statusObjP->_oid);
        if (funcP != NULL)
        {
            funcP(genObjP, statusP);

            /* No need to invoke the callback function. */
            mibWrapper_setObjNoRclCb(&ii, genObjP);
        }

        mibWrapper_checkAndFreeObj(genObjP);
        ret = CMSRET_SUCCESS;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_setOmciMe
*  PURPOSE:   Set an OMCI ME instance.
*  PARAMETERS:
*      oid - object id.
*      meId - ME id.
*      objP - pointer to the OMCI ME instance.
*  RETURNS:
*      TRUE if the object exists and the set is OK, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 rutMib_setOmciMe(UINT16 oid, UINT16 meId, void *objP)
{
    OmciGenObject *genObjP = NULL;
    InstanceInfo ii;
    UBOOL8 result = FALSE;

    if (mibWrapper_getObjByOidMeId(oid, meId, (void**)&genObjP, &ii) == TRUE)
    {
        mibWrapper_setObj(&ii, objP);
        mibWrapper_checkAndFreeObj(genObjP);
        result = TRUE;
    }

    return result;
}
