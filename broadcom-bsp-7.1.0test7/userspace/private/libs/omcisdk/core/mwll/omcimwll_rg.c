/***********************************************************************
 *
 *  Copyright (c) 2010 Broadcom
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
*      OMCI RUT utility for ONU/RG mode.
*
*****************************************************************************/

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1

/* ---- Include Files ----------------------------------------------------- */

#include "omcimwll_util.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

static void getVeipVlanName(char *ifName);
static void virtualIfStatusCallback(OmciInterfaceStatus *ifStatusP);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  virtualIfStatusCallback
*  PURPOSE:   Virtual interface status update callback function.
*  PARAMETERS:
*      ifStatusP - pointer to the virtual interface status.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void virtualIfStatusCallback(OmciInterfaceStatus *ifStatusP)
{
    char ifName[OMCI_IFNAME_LEN] = {0};
    UINT16 oid;
    UINT16 meId;

    getVeipVlanName(ifName);

    /* Update the PM module about the VEIP interface status. */
    if ((strcmp(ifStatusP->ifName, ifName) == 0) &&
      (mibUtil_getVirtIntfMeId(&oid, &meId) == CMSRET_SUCCESS))
    {
        pmapi_intf_setVeipCreatedFlag(oid, meId, ifStatusP->isCreated);
    }
}

/*****************************************************************************
*  FUNCTION:  sendServiceInfoMsg
*  PURPOSE:   Notify external Gateway module about the GPON WAN service update.
*  PARAMETERS:
*      serviceP - pointer to OmciServiceMsgBody.
*      sendFlags - WAN service update flags.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet sendServiceInfoMsg(const OmciServiceMsgBody *serviceP, UINT8 sendFlags)
{
    OwSalEventParams eventParams;
    CmsRet ret = CMSRET_SUCCESS;

    memcpy(&(eventParams.l2SvcParams.serviceInfo), serviceP,
      sizeof(OmciServiceMsgBody));
    eventParams.l2SvcParams.sendFlags = sendFlags;

    ret = (CmsRet)_owsal_event(OWSAL_EVENT_L2SVCSTATUS, &eventParams);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  getVeipVlanName
*  PURPOSE:   Get VEIP VLAN interface name.
*  PARAMETERS:
*      ifName - interface name.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void getVeipVlanName(char *ifName)
{
    if (ifName == NULL)
    {
        omciLog_error("Invalid input");
        return;
    }

    omciUtl_strncpy(ifName, OMCI_VEIP_IF_NAME, OMCI_IFNAME_LEN);
}

/*****************************************************************************
*  FUNCTION:  mwLL_configVeipRgService
*  PURPOSE:   Update service entries, and notify the Gateway application.
*             The configuration is applicable only to a VEIP or "PPTP
*             Ethernet UNI as VEIP" interface.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_configVeipRgService(OmciObjKey *rObjKeyP,
  OmciVeipRgUpdateContext *ctxP)
{
    BcmRet ret = BCMRET_SUCCESS;
    UINT32 curSvcFlowNum = 0;
    UINT32 newSvcFlowNum = 0;
    UINT32 i = 0;
    UINT32 adminState;
    OmciGemServicesInfo_t *servicesInfoP = NULL;

    omciMwRetOnInvalidArg(ctxP);
    omciMwRetOnInvalidArg(ctxP->servicesInfoP);

    if ((rObjKeyP->oid != MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT) &&
      (omciCfg_isVeipPptpUni(rObjKeyP->oid, rObjKeyP->meId) != TRUE))
    {
        omciLog_error("Unexpected oidMeId(%u,%u)",
          rObjKeyP->oid, rObjKeyP->meId);
        return BCMRET_INVALID_ARGUMENTS;
    }

    adminState = ctxP->relatedAdminState;
    servicesInfoP = ctxP->servicesInfoP;
    curSvcFlowNum = omci_service_num_get();

    for (i = 0; i < servicesInfoP->numberOfEntries; i++)
    {
        getVeipVlanName(servicesInfoP->services[i].l2Ifname);

        if ((ctxP->action == OMCI_ACTION_CREATE) &&
          (adminState == ME_ADMIN_STATE_UNLOCKED))
        {
             servicesInfoP->services[i].serviceParams.serviceStatus = TRUE;
             omci_service_create(&(servicesInfoP->services[i]));
             omciMwLLTrace("i=%d, numberOfEntries=%d, "
               "gemPortIndex=%d, pbits=%d, vlanId=%d, "
               "ifName=%s, serviceType=%d, OMCI_SERVICE_UP\n",
               i, servicesInfoP->numberOfEntries,
               servicesInfoP->services[i].linkParams.gemPortIndex,
               servicesInfoP->services[i].serviceParams.pbits,
               servicesInfoP->services[i].serviceParams.vlanId,
               servicesInfoP->services[i].l2Ifname,
               servicesInfoP->services[i].linkParams.serviceType);
        }
        else
        {
             servicesInfoP->services[i].serviceParams.serviceStatus = FALSE;
             omci_service_delete(servicesInfoP->services[i].serviceParams.pbits,
               servicesInfoP->services[i].serviceParams.vlanId,
               servicesInfoP->services[i].l2Ifname);
             omciMwLLTrace("i=%d, numberOfEntries=%d, "
               "gemPortIndex=%d, pbits=%d, vlanId=%d, "
               "ifName=%s, serviceType=%d, OMCI_SERVICE_DOWN\n",
               i, servicesInfoP->numberOfEntries,
               servicesInfoP->services[i].linkParams.gemPortIndex,
               servicesInfoP->services[i].serviceParams.pbits,
               servicesInfoP->services[i].serviceParams.vlanId,
               servicesInfoP->services[i].l2Ifname,
               servicesInfoP->services[i].linkParams.serviceType);
        }

        /* Notify the Gateway application. */
        sendServiceInfoMsg(&(servicesInfoP->services[i]), 0);
    }

    newSvcFlowNum = omci_service_num_get();
    omciMwLLTrace("Service flow number: before=%u, after=%u\n",
      curSvcFlowNum, newSvcFlowNum);

    /* Update the OMCI operational status. */
    if ((newSvcFlowNum != curSvcFlowNum) &&
      ((curSvcFlowNum == 0) || (newSvcFlowNum == 0)))
    {
        omciDm_setVeipOperStatus((newSvcFlowNum > 0) ? TRUE : FALSE);
    }

    ctxP->newSvcFlowNum = newSvcFlowNum;

    omciMwLLTrace("ctx={newSvcFlowNum=%u}, ret=%d\n",
      ctxP->newSvcFlowNum, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_deleteVeipRgSvcByGemObj
*  PURPOSE:   Delete all services associated with the given GEM port.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context (RG service request message) pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_deleteVeipRgSvcByGemObj(OmciObjKey *rObjKeyP __attribute__((unused)),
  OmciVeipRgUpdateContext *ctxP)
{
    omciMwRetOnInvalidArg(ctxP);
    omciMwRetOnInvalidArg(ctxP->gemCtpObjP);

    omci_service_delete_by_gemPort(ctxP->gemCtpObjP->portIdValue,
      sendServiceInfoMsg);

    omciMwLLTrace("ctx={portIdValue=%u}\n", ctxP->gemCtpObjP->portIdValue);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  mwLL_handleVeipWanServiceStatusUpdate
*  PURPOSE:   Handles the RG service request message.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context (RG service request message) pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_handleVeipWanServiceStatusUpdate(
  OmciObjKey *rObjKeyP __attribute__((unused)),
  OmciServiceMsgBody *ctxP)
{
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);

    omciMwLLTrace("serviceStatus[%d], ifName[%s]\n",
      ctxP->serviceParams.serviceStatus, ctxP->l2Ifname);

    if (ctxP->serviceParams.serviceStatus == FALSE)
    {
        return ret;
    }

#ifdef OMCI_PER_WAN_SERVICE_NOTIFY_ENABLED
    {
        POMCI_SERVICE_ENTRY pOmciServiceEntry = NULL;

        pOmciServiceEntry = omci_service_get(ctxP->serviceParams.pbits,
          ctxP->serviceParams.vlanId, ctxP->l2Ifname);

        while (pOmciServiceEntry != NULL)
        {
            sendServiceInfoMsg(&(pOmciServiceEntry->service), 0);
            pOmciServiceEntry = omci_service_getNext(ctxP->serviceParams.pbits,
              ctxP->serviceParams.vlanId, ctxP->l2Ifname,
              pOmciServiceEntry);
        }
    }
#else
    {
        sendServiceInfoMsg(ctxP, OMCI_RG_NOTIFY_FLAG_WANIF_FORCE);
    }
#endif /* OMCI_PER_WAN_SERVICE_NOTIFY_ENABLED */

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_handleVeipAniGLinkStatusUpdate
*  PURPOSE:   Update service entry status when the GPON link status is changed.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      This function does not delete any service entry, it just updates the
*      service status of all entries.
*      rObjKeyP is unused, this is OK for an HGU with single VEIP.
*****************************************************************************/
BcmRet mwLL_handleVeipAniGLinkStatusUpdate(
  OmciObjKey *rObjKeyP __attribute__((unused)),
  OmciAniGLinkStatusContext *ctxP)
{
    char ifName[OMCI_IFNAME_LEN] = {0};
    POMCI_SERVICE_ENTRY pOmciServiceEntry = NULL;
    BcmRet ret = BCMRET_SUCCESS;

    omciMwRetOnInvalidArg(ctxP);

    getVeipVlanName(ifName);

    pOmciServiceEntry = omci_service_get(OMCI_FILTER_DONT_CARE,
      OMCI_FILTER_DONT_CARE, ifName);

    while (pOmciServiceEntry != NULL)
    {
        if (pOmciServiceEntry->service.serviceParams.serviceStatus !=
          ctxP->newPonLinkUp)
        {
            pOmciServiceEntry->service.serviceParams.serviceStatus =
              ctxP->newPonLinkUp;

            sendServiceInfoMsg(&(pOmciServiceEntry->service), 0);
            omciMwLLTrace("handleVeipAniGLinkStatusUpdate(updt): "
              "pbits[%d], vlanId[%d], l2Ifname[%s]\n",
            pOmciServiceEntry->service.serviceParams.pbits,
            pOmciServiceEntry->service.serviceParams.vlanId,
            pOmciServiceEntry->service.l2Ifname);
        }
        else
        {
            omciMwLLTrace("handleVeipAniGLinkStatusUpdate(noupdt): "
              "pbits[%d], vlanId[%d], l2Ifname[%s], S%d\n",
              pOmciServiceEntry->service.serviceParams.pbits,
              pOmciServiceEntry->service.serviceParams.vlanId,
              pOmciServiceEntry->service.l2Ifname,
              ctxP->newPonLinkUp);
        }

        pOmciServiceEntry = omci_service_getNext(OMCI_FILTER_DONT_CARE,
          OMCI_FILTER_DONT_CARE, ifName, pOmciServiceEntry);
    }

    omciMwLLTrace("linkStatus[%d], ifName[%s]\n",
      ctxP->newPonLinkUp, ifName);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_initRg
*  PURPOSE:   RG module initialization.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mwLL_initRg(void)
{
    mwLL_registerVifStatusCallback(virtualIfStatusCallback);

    omciMwLLTrace("\n");
}

#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
