/***********************************************************************
 *
 *  Copyright (c) 2022 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:omcid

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
*      OMCI MiddleWare implementation.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omcimwll_util.h"
#include "rut_mib_mcast.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define salUpdateTr069MgmtServer(_action, _objP) \
do { \
    OwSalResourceId _rcId = {0}; \
    OwSalUpdateParams _salParams = {0}; \
 \
    setOidMeIdKey(_rcId.oidMeId, OID((_objP)), MEID((_objP))); \
    _salParams.acsCfg.action = (_action); \
    _salParams.acsCfg.enable = ((_objP)->adminState == \
      ME_ADMIN_STATE_UNLOCKED) ? TRUE : FALSE; \
    _salParams.acsCfg.associatedTag = (_objP)->associatedTag; \
 \
    (void)_owsal_updateGen(OWSAL_UPDT_OMCICFG, &_rcId, &_salParams); \
} while (0)


/* ---- Private Function Prototypes --------------------------------------- */

static BcmRet updateUniMcastAaclEntry(OmciObjKey *rObjKeyP,
  OmciMcastAclEntryUpdateContext *ctxP, OmciEntryAction action);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  mwLL_oltGObj_set
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_oltGObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    OltGObject *objP =
      (OltGObject*)iObjInfoP->objP;
    OltGObjectAttr *execFlagsP =
      (OltGObjectAttr*)(iObjInfoP->attrExecFlagsP);
    OltGObjectAttr *failFlagsP =
      (OltGObjectAttr*)(iObjInfoP->attrFailFlagsP);
    BcmRet ret = BCMRET_SUCCESS;

    /* Step: Actions. */
    if (execFlagsP->timeInfo != 0)
    {
        OwPalUpdateGponParams pugParams = {0};
        OmciGponTimeOfDay *todP = &(pugParams.tod);
        UINT8 *bin = NULL;
        UINT32 binSize = 0;

        /*
         * "Time of day information" attribute definition:
         * - 1st 4 bytes is the sequence number of the specified GEM superframe
         * - last 10 bytes is TstampN:
         *  * 1st 6 bytes is seconds
         *  * last 4 bytes is nano seconds
         */

        ret = (BcmRet)omciUtl_hexStringToBinaryBuf(objP->timeInfo, &bin, &binSize);

        if ((ret == BCMRET_SUCCESS) && (bin != NULL) &&
          (binSize == OMCI_OLTG_TODINFO_LEN))
        {
            todP->superframe = OMCI_NTOHL_UNALIGNED(&bin[0]);
            todP->tStampN.secondsMSB = OMCI_NTOHS_UNALIGNED(&bin[4]);
            todP->tStampN.secondsLSB = OMCI_NTOHL_UNALIGNED(&bin[6]);
            todP->tStampN.nanoSeconds = OMCI_NTOHL_UNALIGNED(&bin[10]);

            ret = _owpal_updateGpon(OWPAL_UPDTGPON_TOD, NULL, &pugParams);
            if (ret != BCMRET_SUCCESS)
            {
                setAttrFailFlagOnErrMsg(failFlagsP, timeInfo, ret,
                  MEID(objP), "_owpal_updateGpon(TOD) failed");
            }
        }
        else
        {
            ret = BCMRET_INVALID_ARGUMENTS;
            setAttrFailFlagOnErrMsg(failFlagsP, timeInfo, ret,
              MEID(objP), "Invalid ToD binary data");
            omciLog_error("Invalid binSize=%u, expecting %u",
              binSize, OMCI_OLTG_TODINFO_LEN);
        }

        omciMem_freeAndNullPtr(bin);
    }

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_tr069ManagementServerObj_create
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_tr069MgmtServerObj_create(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    Tr069ManagementServerObject *objP =
      (Tr069ManagementServerObject*)iObjInfoP->objP;
    BcmRet ret = BCMRET_SUCCESS;

    /* Create corresponding GPON DB object. */
    salUpdateTr069MgmtServer(OMCI_ACTION_CREATE, objP);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_tr069MgmtServerObj_set
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_tr069MgmtServerObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    Tr069ManagementServerObject *objP =
      (Tr069ManagementServerObject*)iObjInfoP->objP;
    BcmRet ret = BCMRET_SUCCESS;

    /* Update is also done in mwLL_configTr069MgmtServerAcsNetAddr(). */
    salUpdateTr069MgmtServer(OMCI_ACTION_EDIT, objP);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_tr069MgmtServerObj_delete
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_tr069MgmtServerObj_delete(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    Tr069ManagementServerObject *objP =
      (Tr069ManagementServerObject*)iObjInfoP->objP;
    BcmRet ret = BCMRET_SUCCESS;

    /* Delete corresponding GPON DB object. */
    salUpdateTr069MgmtServer(OMCI_ACTION_DELETE, objP);

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_configUniMcastCfg
*  PURPOSE:   MWLL utility function.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer. Currently unused, other
*        than just in omciMwLLTrace(). Will be used when owsal_updateMcast()
*        becomes per-port based,
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_configUniMcastCfg(OmciObjKey *rObjKeyP __attribute__((unused)),
  OmciMcastCfgUpdateContext *ctxP)
{
    OwSalUpdateMcastParams salParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(rObjKeyP);
    omciMwRetOnInvalidArg(ctxP);

    if ((ctxP->mopObjP != NULL) && (ctxP->reset != TRUE))
    {
        salParams.mcastCfg.usIgmpRate = ctxP->mopObjP->usIgmpRate;
        salParams.mcastCfg.igmpAdmission = TRUE;
        salParams.mcastCfg.joinForceForward =
          ctxP->mopObjP->unauthorizedJoinRequestBehaviour;
        salParams.mcastCfg.immediateLeave = ctxP->mopObjP->immediateLeave;
        salParams.mcastCfg.igmpVersion = ctxP->mopObjP->igmpVersion;
        salParams.mcastCfg.igmpFunction = ctxP->mopObjP->igmpFunction;
    }
    else
    {
        /* Empty salParams means to reset the configuration. */
    }

    ret = _owsal_updateMcast(OWSAL_UPDTMCAST_CFG, NULL, &salParams);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("owsal_updateMcast() failed, "
          "igmpRate=%u, joinForceForward=%d, ret=%d",
          salParams.mcastCfg.usIgmpRate,
          salParams.mcastCfg.joinForceForward, ret);
    }

    omciMwLLTrace("UNI oidMeId(%u,%u), reset=%d, ret=%d\n",
      rObjKeyP->oid, rObjKeyP->meId, ctxP->reset, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_getUniCurMcastBw
*  PURPOSE:   MWLL utility function.
*             Get current best effort multicast bandwidth estimate on the
*             given UNI.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_getUniCurMcastBw(OmciObjKey *rObjKeyP,
  OmciGenGetContext *ctxP)
{
    UINT32 counter = 0, portNum = 0;
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(rObjKeyP);
    omciMwRetOnInvalidArg(ctxP);

    if (rObjKeyP->oid == MDMOID_PPTP_ETHERNET_UNI)
    {
        if (!omciCfg_isVeipPptpUni(rObjKeyP->oid, rObjKeyP->meId))
        {
            portNum = omciInv_getEthPortOamIdxFromOmciMeId(rObjKeyP->meId);
            pmapi_mcast_get(MULTICAST_ENET_ID, portNum, &counter);
        }
        else
        {
            pmapi_mcast_get(MULTICAST_VEIP_ID, 0, &counter);
        }
    }
    else if (rObjKeyP->oid == MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT)
    {
        pmapi_mcast_get(MULTICAST_VEIP_ID, 0, &counter);
    }
    else if (rObjKeyP->oid == MDMOID_PPTP_MOCA_UNI)
    {
        // only support 1 moca port that has its value is 0
        // moca class = 1, moca port = 0
        pmapi_mcast_get(MULTICAST_MOCA_ID, 0, &counter);
    }

    /* Bandwidth (bytes/second) from PM module. */
    ctxP->counter32 = counter;

    omciMwLLTrace("oidMeId(%u,%u), counter=%u, ret=%d\n",
      rObjKeyP->oid, rObjKeyP->meId, counter, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  updateUniMcastAaclEntry
*  PURPOSE:   MWLL utility function.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*      action - add/remove entry.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      Host controlled multicast feature.
*****************************************************************************/
static BcmRet updateUniMcastAaclEntry(OmciObjKey *rObjKeyP,
  OmciMcastAclEntryUpdateContext *ctxP, OmciEntryAction action)
{
    OwPalResourceId rcId = {0};
    OwPalUpdateL2dataParams pulParams = {0};
    UINT32 dacSize = 0;
    UINT8 *dac = NULL;
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);
    omciMwRetOnInvalidArg(ctxP->aclEntryP);

    omciUtl_hexStringToBinaryBuf(ctxP->aclEntryP->entry,
      &dac, &dacSize);
    if (dacSize != OMCI_MCAST_AC_SIZE)
    {
        ret = BCMRET_INTERNAL_ERROR;
        omciLog_error("Invalid data %s, UNI oidMeId(%u,%u), ret=%d",
          ctxP->aclEntryP->entry,
          rObjKeyP->oid, rObjKeyP->meId, ret);
        goto out1;
    }

    ret = (BcmRet)mibUtil_getUniPhyInfo(rObjKeyP->oid,
      rObjKeyP->meId, &(rcId.brgPort.phyPort));
    gotoOutOnErrMeKey("getUniPhyInfo() failed",
      rObjKeyP->oid, rObjKeyP->meId,
      ret, out1);

    if (rcId.brgPort.phyPort.phyType != OMCI_PHY_ETHERNET)
    {
        ret = BCMRET_METHOD_NOT_SUPPORTED;
        omciLog_error("Host controlled multicast on oidMeId(%u,%u) "
          "(phyType %d) not supported",
          rObjKeyP->oid, rObjKeyP->meId,
          rcId.brgPort.phyPort.phyType);
        goto out1;
    }

    rcId.brgPort.brgId.id = ctxP->brgId.id;
    snprintf(rcId.brgPort.brgId.name, sizeof(rcId.brgPort.brgId.name), "%s",
      ctxP->brgId.name);

    pulParams.grpEntry.action = action;
    pulParams.grpEntry.grpVid =
      getAccessControlField(dac, OMCI_MCAST_AC_VLAN_ID);
    pulParams.grpEntry.grpIp =
      getAccessControlField(dac, OMCI_MCAST_AC_DST_START_ADDR);
    pulParams.grpEntry.srcIp =
      getAccessControlField(dac, OMCI_MCAST_AC_SRC_ADDR);
    pulParams.grpEntry.clientIp = 0;

    ret = _owpal_updateL2data(OWPAL_UPDTL2_MCASTSTATICENTRY,
      &rcId, &pulParams);

out1:
    omciMem_free(dac);

    omciMwLLTrace("UNI oidMeId(%u,%u), ctx={mopMeId=%u, brgId(%u,%s)}, "
      "action=%d, ret=%d\n",
      rObjKeyP->oid, rObjKeyP->meId, ctxP->mopMeId,
      ctxP->brgId.id, ctxP->brgId.name, action, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_addUniMcastAclEntry
*  PURPOSE:   MWLL utility function.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      Host controlled multicast feature.
*****************************************************************************/
BcmRet mwLL_addUniMcastAclEntry(OmciObjKey *rObjKeyP,
  OmciMcastAclEntryUpdateContext *ctxP)
{
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(rObjKeyP);
    omciMwRetOnInvalidArg(ctxP);

    ret = updateUniMcastAaclEntry(rObjKeyP, ctxP, OMCI_ENTRY_ACTION_ADD);

    omciMwLLTrace("oidMeId(%u,%u), ctx={mopMeId=%u, brgId(%u,%s)}, ret=%d\n",
      rObjKeyP->oid, rObjKeyP->meId, ctxP->mopMeId,
      ctxP->brgId.id, ctxP->brgId.name, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_deleteUniMcastAclEntry
*  PURPOSE:   MWLL utility function.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      Host controlled multicast feature.
*****************************************************************************/
BcmRet mwLL_deleteUniMcastAclEntry(OmciObjKey *rObjKeyP,
  OmciMcastAclEntryUpdateContext *ctxP)
{
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(rObjKeyP);
    omciMwRetOnInvalidArg(ctxP);

    ret = updateUniMcastAaclEntry(rObjKeyP, ctxP, OMCI_ENTRY_ACTION_REMOVE);

    omciMwLLTrace("oidMeId(%u,%u), ctx={mopMeId=%u, brgId(%u,%s)}, ret=%d\n",
      rObjKeyP->oid, rObjKeyP->meId, ctxP->mopMeId,
      ctxP->brgId.id, ctxP->brgId.name, ret);

    return ret;
}

