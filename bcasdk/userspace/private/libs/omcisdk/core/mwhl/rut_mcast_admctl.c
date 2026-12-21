/***********************************************************************
 *
 *  Copyright (c) 2019 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2019:proprietary:omcid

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
*      OMCI RUT utility for IGMP admission control.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "me_handlers.h"
#include "omci_pm_api.h"
#include "rut_mib_mcast.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define isMaxGrpLimitReached(max, cur) ((max != 0) && (cur >= max))
#define isMaxBwLimitReached(max, cur, imputed) \
  ((max != 0) && ((cur + imputed) > max))

#define igmpHandlerDebugPrint(name, ret) \
  omciDebugPrint(OMCI_DEBUG_MODULE_MCAST, \
  "===> %s, ret=%d\n", name, ret);

#define incCounter(_counter) ((_counter)++)
#define decCounter(_counter) \
do { \
  if ((_counter) > 0) \
  { \
    ((_counter)--); \
  } \
  else \
  { \
    omciLog_error("%s is already 0", #_counter); \
  } \
} while (0)

#define incCurMcastBw(_curMcastBw, _imputedBw) ((_curMcastBw) += (_imputedBw))
#define decCurMcastBw(_curMcastBw, _imputedBw) \
do { \
  if ((_curMcastBw) >= (_imputedBw)) \
  { \
    (_curMcastBw) -= (_imputedBw); \
  } \
  else \
  { \
    omciLog_error("%s %u is less than %s %u", \
      #_curMcastBw, _curMcastBw, #_imputedBw, _imputedBw); \
  } \
} while (0)


/* ---- Private Function Prototypes --------------------------------------- */

static void formatWanTciStr(const UINT16 *wanTci, char *buf, UINT32 bufLen);
static void dumpOmciMcastAdmCtl(const char *name,
  const OmciIgmpMldData *idp,
  const OmciMcastAdmCtl *a,
  CmsRet ret);
static CmsRet handleJoinMessage(OmciIgmpMldData *igmpDataP,
  OmciMcastAdmCtl *acP);
static CmsRet handleRejoinMessage(OmciIgmpMldData *igmpDataP,
  OmciMcastAdmCtl *acP);
static CmsRet handleLeaveMessage(OmciIgmpMldData *igmpDataP,
  OmciMcastAdmCtl *acP);
static CmsRet handleIgmpMessage(const UINT16 uniOid,
  const UINT16 uniMeId,
  OmciIgmpMldData *igmpDataP,
  OmciMcastAclIpv4EntryInfo *aclResultP);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  formatWanTciStr
*  PURPOSE:   Format wanTci array into string for debug output.
*  PARAMETERS:
*      wanTci - pointer to wanTci array.
*      buf - output buffer.
*      bufLen - length of output buffer.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void formatWanTciStr(const UINT16 *wanTci, char *buf, UINT32 bufLen)
{
    UINT32 i;
    int pos = 0;

    if ((wanTci == NULL) || (buf == NULL) || (bufLen == 0))
    {
        return;
    }

    buf[0] = '\0';
    for (i = 0; (i < BCM_MCAST_MAX_SRC_IF) && (pos < (int)bufLen); i++)
    {
        UINT16 vid = (wanTci[i] == OMCI_MCAST_UNIVID_UNTAGGED) ?
          OMCI_MCAST_UNIVID_UNTAGGED : getVidFromTci(wanTci[i]);
        int n = snprintf(buf + pos, bufLen - pos,
          "[%u]=0x%04x(vid=%u) ", i, wanTci[i], vid);
        if ((n < 0) || (n >= (int)(bufLen - pos)))
        {
            break;
        }
        pos += n;
    }
}

/*****************************************************************************
*  FUNCTION:  dumpOmciMcastAdmCtl
*  PURPOSE:   Dump OMCI multicast admission control debug information.
*  PARAMETERS:
*      name - function/caller name.
*      idp - pointer to IGMP/MLD data.
*      a - pointer to multicast admission control data.
*      ret - return code.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void dumpOmciMcastAdmCtl(const char *name,
  const OmciIgmpMldData *idp,
  const OmciMcastAdmCtl *a,
  CmsRet ret)
{
    char wanTciStr[256] = {0};

    if ((idp == NULL) || (a == NULL))
    {
        return;
    }

    formatWanTciStr(idp->wanTci, wanTciStr, sizeof(wanTciStr));

    omciDebugPrint(OMCI_DEBUG_MODULE_MCAST,
      "===> %s, uniOid=%d, uniMeId=%d, sbrExist=%d, daclMatch=%d,\n"
      "me(mop=%p, msci=%p, msm=%p), \n"
      "igmp(lanTci=0x%04x(vid=%u), wanTci: %s, msgType=%d, "
      "src=0x%08x, grp=0x%08x, clnt=0x%08x, ver=0x%x),\n"
      "msp(num=%u, match=%d, vidUni=%u, maxGrp=%u, maxBw=%u),\n"
      "acl(index=%d, vlan=0x%04x, src=0x%08x, start=0x%08x, "
      "end=0x%08x, bw=%d),\n"
      "subs(curMcastBw=%u, joinMessagesCnt=%u, bwExceededCnt=%u, "
      "numOfSbrs=%u),\n"
      "ret=%d\n",
      name, a->uniOid, a->uniMeId, a->sbrExist, a->daclMatch,
      a->mopObjP, a->msciObjP, a->msmObjP,
      idp->lanTci,
      (idp->lanTci == OMCI_MCAST_UNIVID_UNTAGGED) ?
        OMCI_MCAST_UNIVID_UNTAGGED : getVidFromTci(idp->lanTci),
      wanTciStr,
      idp->msgType, idp->sourceIpAddress, idp->groupIpAddress,
      idp->clientIpAddress, idp->igmpVersion,
      a->spInfo.entryNum, a->spInfo.match, a->spInfo.vidUni, a->spInfo.maxGrp,
      a->spInfo.maxBw,
      a->aclInfo.index, a->aclInfo.vlanId, a->aclInfo.srcIp,
      a->aclInfo.dstIpStart, a->aclInfo.dstIpEnd, a->aclInfo.imputedBw,
      a->subsInfo.curMcastBw, a->subsInfo.joinMessagesCnt,
      a->subsInfo.bwExceededCnt, a->subsInfo.numOfSbrs,
      ret);
}

/*****************************************************************************
*  FUNCTION:  handleJoinMessage
*  PURPOSE:   Perform IGMP message admission control, and update counters.
*  PARAMETERS:
*      igmpDataP - pointer to IGMP data.
*      acP - pointer to IGMP admission control related MIB data.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet handleJoinMessage(OmciIgmpMldData *igmpDataP,
  OmciMcastAdmCtl *acP)
{
    OmciMcastSbrIpv4Entry subsEntry = {0};
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    /* If no MSCI then no admission control, return success. */
    if (acP->msciObjP == NULL)
    {
        ret = CMSRET_SUCCESS;
        goto out;
    }

    /* Check whether the maximum simultaneous groups limit is reached. */
    if (isMaxGrpLimitReached(acP->msciObjP->maxSimultaneousGroups,
      acP->subsInfo.numOfSbrs) == TRUE)
    {
        omciLog_error("Max group limit reached, max=%d, sbr=%d\n",
          acP->msciObjP->maxSimultaneousGroups,
          acP->subsInfo.numOfSbrs);
        ret = CMSRET_RESOURCE_EXCEEDED;
        goto out;
    }

    if (acP->daclMatch == TRUE)
    {
        /* Check whether the maximum multicast bandwidth limit is reached. */
        if (isMaxBwLimitReached(acP->msciObjP->maxMulticastBw,
          acP->subsInfo.curMcastBw,
          acP->aclInfo.imputedBw) == TRUE)
        {
            incCounter(acP->subsInfo.bwExceededCnt);
            acP->syncNeeded = TRUE;
            if (acP->msciObjP->bwEnforcement == TRUE)
            {
                omciLog_error("Max bw limit reached, max=%d, cur=%d, req=%d\n",
                  acP->msciObjP->maxMulticastBw,
                  acP->subsInfo.curMcastBw,
                  acP->aclInfo.imputedBw);
                ret = CMSRET_RESOURCE_EXCEEDED;
                goto out;
            }
        }

        ret = CMSRET_SUCCESS;

        incCounter(acP->subsInfo.joinMessagesCnt);
        incCounter(acP->subsInfo.numOfSbrs);
        incCurMcastBw(acP->subsInfo.curMcastBw, acP->aclInfo.imputedBw);
        acP->syncNeeded = TRUE;

        setMcastIpv4SbrEntry(subsEntry, acP,
          igmpDataP->sourceIpAddress, igmpDataP->groupIpAddress,
          igmpDataP->clientIpAddress);
        omciDm_addMcastSbrIpv4Entry(acP->uniOid, acP->uniMeId, &subsEntry);
    }

out:
    igmpHandlerDebugPrint("handleJoinMessage", ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  handleRejoinMessage
*  PURPOSE:   Perform IGMP message admission control, and update counters.
*  PARAMETERS:
*      igmpDataP - pointer to IGMP data.
*      acP - pointer to IGMP admission control related MIB data.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet handleRejoinMessage(OmciIgmpMldData *igmpDataP,
  OmciMcastAdmCtl *acP)
{
    OmciMcastSbrIpv4Entry subsEntry = {0};
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;
    UBOOL8 found = FALSE;

    incCounter(acP->subsInfo.joinMessagesCnt);
    acP->syncNeeded = TRUE;

    setMcastIpv4SbrEntry(subsEntry, acP,
      igmpDataP->sourceIpAddress, igmpDataP->groupIpAddress,
      igmpDataP->clientIpAddress);
    found = omciDm_updateMcastSbrIpv4Entry(acP->uniOid, acP->uniMeId,
      &subsEntry);

    omciDebugPrint(OMCI_DEBUG_MODULE_MCAST,
      "===> omciDm_refreshMcastSbrIpv4Entry, uniOid=%d, uniMeId=%d, "
      "grpAddr=0x%08x, clntAddr=0x%08x, found=%d\n",
      acP->uniOid, acP->uniMeId, igmpDataP->groupIpAddress,
      igmpDataP->clientIpAddress,
      found);

    ret = (found == TRUE)? CMSRET_SUCCESS : CMSRET_OBJECT_NOT_FOUND;

    igmpHandlerDebugPrint("handleRejoinMessage", ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  handleLeaveMessage
*  PURPOSE:   Perform IGMP message admission control, and update counters.
*  PARAMETERS:
*      igmpDataP - pointer to IGMP data.
*      acP - pointer to IGMP admission control related MIB data.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet handleLeaveMessage(OmciIgmpMldData *igmpDataP,
  OmciMcastAdmCtl *acP)
{
    OmciMcastSbrIpv4Entry subsEntry = {0};
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    /* If no MSCI then no admission control, return success. */
    if (acP->msciObjP == NULL)
    {
        ret = CMSRET_SUCCESS;
        goto out;
    }

    if (acP->daclMatch == TRUE)
    {
        ret = CMSRET_SUCCESS;
        decCounter(acP->subsInfo.numOfSbrs);
        decCurMcastBw(acP->subsInfo.curMcastBw, acP->aclInfo.imputedBw);
        acP->syncNeeded = TRUE;

        setMcastIpv4SbrEntry(subsEntry, acP,
          igmpDataP->sourceIpAddress, igmpDataP->groupIpAddress,
          igmpDataP->clientIpAddress);
        omciDm_removeMcastSbrIpv4Entry(acP->uniOid, acP->uniMeId, &subsEntry);
    }

out:
    igmpHandlerDebugPrint("handleLeaveMessage", ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  handleIgmpMessage
*  PURPOSE:   Perform IGMP message admission control, and update counters.
*  PARAMETERS:
*      igmpDataP - pointer to IGMP data.
*      aclEntryP - pointer to the acl entry hit (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet handleIgmpMessage(const UINT16 uniOid, const UINT16 uniMeId,
  OmciIgmpMldData *igmpDataP, OmciMcastAclIpv4EntryInfo *aclEntryP)
{
    OmciMcastAdmCtl acData = {0};
    CmsTimestamp tms;
    CmsRet ret = CMSRET_SUCCESS;

    acData.uniOid = uniOid;
    acData.uniMeId = uniMeId;
    acData.aclInfo.vlanId = OMCI_INVALID_VLAN;
    rutMib_getMcastAdmCtlData(igmpDataP, &acData);

    omciTms_get(&tms);
    acData.joinedSec = tms.sec;

    switch (igmpDataP->msgType)
    {
        case OMCI_IGMP_MSG_JOIN:
            /* If subscriber is NOT existed then handle join msg. */
            if (acData.sbrExist != TRUE)
            {
                ret = handleJoinMessage(igmpDataP, &acData);
            }
            /* If subscriber is already existed then do nothing. */
            break;
        case OMCI_IGMP_MSG_RE_JOIN:
            /* If subscriber is existed then handle re-join msg. */
            if (acData.sbrExist == TRUE)
            {
                ret = handleRejoinMessage(igmpDataP, &acData);
            }
            /* If subscriber is NOT existed then treat it as join message. */
            else
            {
                OmciIgmpMldData body = {0};
                memcpy(&body, igmpDataP, sizeof(OmciIgmpMldData));
                body.msgType = OMCI_IGMP_MSG_JOIN;
                ret = handleJoinMessage(&body, &acData);
            }
            break;
        case OMCI_IGMP_MSG_LEAVE:
            /* If subscriber is existed then handle leave msg. */
            if (acData.sbrExist == TRUE)
            {
                ret = handleLeaveMessage(igmpDataP, &acData);
            }
            /* If subscriber is NOT existed then return error. */
            else
            {
                ret = CMSRET_OBJECT_NOT_FOUND;
            }
            break;
        default:
            omciLog_error("Unknown IGMP message type %d", igmpDataP->msgType);
            break;
    }

    /* Sync multicast admission control state. */
    rutMib_syncMcastAdmCtlState(&acData);

    memcpy(aclEntryP, &(acData.aclInfo), sizeof(OmciMcastAclIpv4EntryInfo));

    dumpOmciMcastAdmCtl("handleIgmpMessage", igmpDataP, &acData, ret);

    rutMib_clearMcastAdmCtlData(&acData);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_requestIgmpMessage
*  PURPOSE:   Perform IGMP message admission control, and update counters.
*  PARAMETERS:
*      igmpDataP - pointer to IGMP data.
*      aclResultP - pointer to Mcast acl result.
*  RETURNS:
*      CMSRET_INVALID_ARGUMENTS if no matching phy port.
*      CMSRET_OBJECT_NOT_FOUND if group address is not allowed.
*      CMSRET_RESOURCE_EXCEEDED
*        if bandwidth usage is over maxMulticastBw.
*        or number of subscribers is over maxSimultaneousGroups.
*      otherwise return CMSRET_SUCCESS.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutGpon_requestIgmpMessage(OmciIgmpMldData *igmpDataP,
  OmciMcastAclIpv4EntryInfo *aclResultP)
{
    CmsRet ret = CMSRET_INVALID_ARGUMENTS;
    UINT16 uniOid = 0, uniMeId = 0;
    UINT16 meId = 0;
    UBOOL8 found = FALSE;
    OmciInvEthPortInfo portInfo = {0};
    char wanTciStr[256] = {0};

    if (igmpDataP->phyType == OMCI_IGMP_PHY_ETHERNET)
    {
        UINT32 oamIdx = igmpDataP->phyPort;

        /*
         * Prefer resolving the port from the sender's ifName: the numeric
         * suffix of a Linux ifname (carried in phyPort for backward
         * compatibility) does not reliably match the hardware OAM index
         * across builds/board configs. Senders that don't populate ifName
         * fall back to the legacy phyPort value.
         */
        if ((igmpDataP->ifName[0] != '\0') &&
          (omciInv_getEthPortOamIdxFromIfName(igmpDataP->ifName, &oamIdx)
          != TRUE))
        {
            omciLog_error("No matching OMCI UNI port for ifName=%s",
              igmpDataP->ifName);
            goto out;
        }

        if ((found = omciInv_getEthPortInfo(oamIdx, &portInfo)) != TRUE)
        {
            omciLog_notice("No matching OMCI UNI port for port=%u, ret=%d",
              oamIdx, ret);
            goto out;
        }
        uniOid = portInfo.oid;
        uniMeId = portInfo.meId;
        ret = handleIgmpMessage(uniOid, uniMeId, igmpDataP, aclResultP);
    }
    else if (igmpDataP->phyType == OMCI_IGMP_PHY_MOCA)
    {
        if (omciInv_getFirstUniMeId(OMCI_PHY_MOCA, &meId) != TRUE)
        {
            goto out;
        }
        uniOid = MDMOID_PPTP_MOCA_UNI;
        uniMeId = meId + igmpDataP->phyPort;
        ret = handleIgmpMessage(uniOid, uniMeId, igmpDataP, aclResultP);
    }

out:
    formatWanTciStr(igmpDataP->wanTci, wanTciStr, sizeof(wanTciStr));

    omciDebugPrint(OMCI_DEBUG_MODULE_MCAST,
      "===> %s, phyType=%d, phyPort=%d, ifName=%s, uniOid=%d, uniMeId=%d, \n"
      "lanTci=0x%04x(vid=%u), wanTci: %s, msgType=%d, "
      "src=0x%08x, grp=0x%08x, clnt=0x%08x, ver=0x%x, "
      "mcastVlan=%u, ret=%d\n",
      __FUNCTION__, igmpDataP->phyType, igmpDataP->phyPort,
      (igmpDataP->ifName[0] != '\0') ? igmpDataP->ifName : "(none)",
      uniOid, uniMeId,
      igmpDataP->lanTci,
      (igmpDataP->lanTci == OMCI_MCAST_UNIVID_UNTAGGED) ?
        OMCI_MCAST_UNIVID_UNTAGGED : getVidFromTci(igmpDataP->lanTci),
      wanTciStr,
      igmpDataP->msgType, igmpDataP->sourceIpAddress,
      igmpDataP->groupIpAddress, igmpDataP->clientIpAddress,
      igmpDataP->igmpVersion, aclResultP->vlanId, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_mcastDebugIgmp
*  PURPOSE:   Multicast debug function.
*  PARAMETERS:
*      msgType - IGMP message type.
*      igmpVersion - IGMP version.
*      uniOid - UNI oid.
*      uniMeId - UNI ME id.
*      tci - IGMP LAN TCI value.
*      srcIpAddr - multicast source address.
*      grpIpAddr - multicast group address.
*      clientIpAddr - client address.
*      wanTci0..wanTci4 - optional WAN TCIs for VEIP/HGU mode testing.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutGpon_mcastDebugIgmp(int msgType, UINT32 igmpVersion, UINT16 uniOid,
  UINT16 uniMeId, UINT16 tci, UINT32 srcIpAddr, UINT32 grpIpAddr,
  UINT32 clientIpAddr, UINT16 wanTci0, UINT16 wanTci1, UINT16 wanTci2,
  UINT16 wanTci3, UINT16 wanTci4)
{
    OmciObjKey rObjKey = {0};
    OmciGenGetContext ctx = {0};
    OmciIgmpMldData igmpData = {0};
    CmsRet ret = CMSRET_SUCCESS;
    UINT32 phyPort = 0;
    OmciMcastAclIpv4EntryInfo aclResult = {0};
    int wi = 0;
    UINT16 wanTciArgs[5] = {wanTci0, wanTci1, wanTci2, wanTci3, wanTci4};

    if (uniOid == MDMOID_PPTP_ETHERNET_UNI)
    {
        phyPort = omciInv_getEthPortOamIdxFromOmciMeId(uniMeId);
    }

    omciPrintf("-----------------------------------------------------\n");
    omciPrintf("Multicast debug: uniOid=%d, uniMeId=%d:\n\n",
      uniOid, uniMeId);
    setOidMeIdKey(rObjKey, uniOid, uniMeId);
    if (mwLL_getUniCurMcastBw(&rObjKey, &ctx) == BCMRET_SUCCESS)
    {
        omciPrintf("CurrentMcastBandwidth:    %u\n", ctx.counter32);
    }

    igmpData.msgType = msgType;
    igmpData.igmpVersion = igmpVersion;
    igmpData.lanTci = tci;
    igmpData.sourceIpAddress = srcIpAddr;
    igmpData.groupIpAddress = grpIpAddr;
    igmpData.clientIpAddress = clientIpAddr;
    igmpData.phyType = OMCI_IGMP_PHY_ETHERNET;
    igmpData.phyPort = phyPort;

    /*
     * Populate wanTci array for VEIP/HGU admission control testing.
     * Initialize all slots to OMCI_MCAST_UNIVID_UNSPEC (0xFFFF).
     */
    for (wi = 0; wi < BCM_MCAST_MAX_SRC_IF; wi++)
    {
        igmpData.wanTci[wi] = OMCI_MCAST_UNIVID_UNSPEC;
    }

    if (wanTci0 != 0)
    {
        for (wi = 0; wi < 5; wi++)
        {
            if (wanTciArgs[wi] != 0)
            {
                igmpData.wanTci[wi] = wanTciArgs[wi];
            }
        }
    }
    else
    {
        igmpData.wanTci[0] = tci;
    }

    ret = rutGpon_requestIgmpMessage(&igmpData, &aclResult);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("rutGpon_requestIgmpMessage() failed, ret=%d", ret);
    }
    else
    {
        omciPrintf("acl(index=%d, vlan=0x%04x, src=0x%08x, "
          "start=0x%08x, end=0x%08x, bw=%d)\n",
           aclResult.index, aclResult.vlanId, aclResult.srcIp,
           aclResult.dstIpStart, aclResult.dstIpEnd,
           aclResult.imputedBw);
    }
}
