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
*      OMCI RUT utility for multicast related OMCI MEs.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "me_handlers.h"
#include "sysutil_net.h"


/* ---- Private Constants and Types --------------------------------------- */

/* Context for collecting distinct MOP ME IDs from MSP. */
typedef struct
{
    UINT16 mopMeIds[MSCI_MOP_ID_LIST_MAX];
    UINT16 count;
} OmciMscimultiMopCtx;

/* Scratch pad for traverse and callback functions. */
typedef struct
{
    UBOOL8 daclMatch;
    UINT32 bridgeId;
    OmciIgmpMldData igmpData;
    UBOOL8 isUniVidUnspec;
    MulticastOperationsProfileObject *mopObjP;
    OmciMcastSpEntryInfo spInfo;
    OmciMcastAclIpv4EntryInfo aclInfo;
    UINT16 uniOid;
    UINT16 uniMeId;
} OmciMcastScratchPad;


/* ---- Macro API definitions --------------------------------------------- */

#define isValidVid(_vid) ((UINT32)(_vid) < OMCI_MCAST_UNIVID_UNTAGGED)

/*
 * Decoded size (bytes) of the MulticastOperationsProfile dsIgmpTci
 * attribute: 1 tag control type byte + 2 TCI bytes.
 */
#define OMCI_MCAST_DS_IGMP_TCI_SIZE 3


/* ---- Private Function Prototypes --------------------------------------- */

static UBOOL8 uniMacBpTpCmpFunc(void *objP, void *ctxP);
static UBOOL8 uniMapperTpCmpFunc(void *objP, void *ctxP);
static UBOOL8 msciMacBpTpCmpFunc(void *objP, void *ctxP);
static UBOOL8 msciMapperCmpFunc(void *objP, void *ctxP);
static UBOOL8 daclEntryCmpFunc(void *objP, void *ctxP);
static UBOOL8 collectDaclVidListFunc(void *objP, void *ctxP);
static UBOOL8 getMatchedSpMopDaclFunc(void *objP, void *ctxP);
static UBOOL8 getMopFromMsciObj(MulticastSubscriberConfigInfoObject
  *msciObjP, UINT16 uniVid, MulticastOperationsProfileObject **mopObjPP);
static CmsRet getMatchedDaclEntry(UINT8 *aclP, OmciIgmpMldData *idP,
  OmciMcastAclIpv4EntryInfo *infoP);
static CmsRet findMopAndMatchedDaclEntry(UINT32 mopMeId,
  OmciMcastScratchPad *padP);
static void buildActiveGroupListFunc(OmciMcastSbrIpv4Entry *dataP,
  void *ctxP);
static UBOOL8 macBpBrgIdMopCmpFunc(void *objP, void *ctxP);
static CmsRet getMopFromBridgeId(UINT32 bridgeId,
  MulticastOperationsProfileObject **mopObjPP);
static CmsRet getMopFromUniMeId(UINT16 uniOid, UINT32 uniMeId,
  UINT16 uniVid, MulticastOperationsProfileObject **mopObjPP);
static CmsRet getMsciFromUniMeId(UINT16 uniOid, UINT32 uniMeId,
  MulticastSubscriberConfigInfoObject **msciPP);
static void mcastDebugDumpMcastAcl(UINT16 uniOid, UINT32 uniMeId,
  UINT16 uniVid);
static UBOOL8 collectMopMeIdsFromSpFunc(void *objP, void *ctxP);
static UBOOL8 checkMsciMultiMopFunc(void *objP, void *ctxP);


/* ---- Private Variables ------------------------------------------------- */

static OMCI_INSIGHT_PROBE_CALLBACK omciInsightProbeCbFunc = NULL;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  uniMacBpTpCmpFunc
*  PURPOSE:   Check whether the MAC bridge port object match with the given
              UNI port oid and ME id.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 uniMacBpTpCmpFunc(void *objP, void *ctxP)
{
    MacBridgePortConfigDataObject *bpcdObjP =
      (MacBridgePortConfigDataObject*)objP;
    OmciGenObject *dataP = (OmciGenObject*)ctxP;
    OmciBridgePortTpType expectedTpType = 0;
    UBOOL8 found = FALSE;

    switch (dataP->_oid)
    {
        case MDMOID_PPTP_ETHERNET_UNI:
            expectedTpType = OMCI_BP_TP_PPTP_ETH;
            break;
        case MDMOID_PPTP_MOCA_UNI:
            expectedTpType = OMCI_BP_TP_PPTP_MOCA;
            break;
        case MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT:
            expectedTpType = OMCI_BP_TP_VEIP;
            break;
        default:
            break;
    }

    found = (bpcdObjP->tpType == expectedTpType) &&
      (bpcdObjP->tpPointer == MEID(dataP));

    return found;
}

/*****************************************************************************
*  FUNCTION:  uniMapperTpCmpFunc
*  PURPOSE:   Check whether the mapper object match with the given
              UNI port oid and ME id.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 uniMapperTpCmpFunc(void *objP, void *ctxP)
{
    MapperServiceProfileObject *entryP = (MapperServiceProfileObject*)objP;
    OmciGenObject *dataP = (OmciGenObject*)ctxP;
    OmciMapperSeriveTpType expectedTpType = 0;
    UBOOL8 found = FALSE;

    switch (dataP->_oid)
    {
        case MDMOID_PPTP_ETHERNET_UNI:
            expectedTpType = OMCI_MS_TP_PPTP_ETH;
            break;
        case MDMOID_PPTP_MOCA_UNI:
            expectedTpType = OMCI_MS_TP_PPTP_MOCA;
            break;
        case MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT:
            expectedTpType = OMCI_MS_TP_VEIP;
            break;
        default:
            break;
    }

    found = (entryP->tpType == expectedTpType) &&
      (entryP->tpPointer == MEID(dataP));

    return found;
}

/*****************************************************************************
*  FUNCTION:  msciMacBpTpCmpFunc
*  PURPOSE:   Check whether the MSCI object match with the given MAC bridge
*             port.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 msciMacBpTpCmpFunc(void *objP, void *ctxP)
{
    MulticastSubscriberConfigInfoObject *entryP =
      (MulticastSubscriberConfigInfoObject*)objP;
    OmciGenObject *dataP = (OmciGenObject*)ctxP;
    UBOOL8 found = FALSE;

    found = (MEID(entryP) == MEID(dataP)) &&
      (entryP->meType == OMCI_MCAST_METYPE_MAC_BPCD);

    return found;
}

/*****************************************************************************
*  FUNCTION:  msciMapperCmpFunc
*  PURPOSE:   Check whether the MSCI object match with the given mapper.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 msciMapperCmpFunc(void *objP, void *ctxP)
{
    MulticastSubscriberConfigInfoObject *entryP =
      (MulticastSubscriberConfigInfoObject*)objP;
    OmciGenObject *dataP = (OmciGenObject*)ctxP;
    UBOOL8 found = FALSE;

    found = (MEID(entryP) == MEID(dataP)) &&
      (entryP->meType == OMCI_MCAST_METYPE_MAPPER_SVC);

    return found;
}

/*****************************************************************************
*  FUNCTION:  daclEntryCmpFunc
*  PURPOSE:   Check whether the dynamic ACL object match with the input IGMP
*             data.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 daclEntryCmpFunc(void *objP, void *ctxP)
{
    DynamicAccessControlListTableObject *dacEntryP =
      (DynamicAccessControlListTableObject*)objP;
    OmciMcastScratchPad *padP = (OmciMcastScratchPad*)ctxP;
    OmciIgmpMldData *idP = &(padP->igmpData);
    UINT8 *buf = NULL;
    UINT32 bufSize = 0;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;
    UBOOL8 found = FALSE;

    ret = omciUtl_hexStringToBinaryBuf(
      (char*)dacEntryP->dynamicAccessControlEntry, &buf, &bufSize);
    if (ret == CMSRET_SUCCESS)
    {
        if (bufSize == OMCI_MCAST_AC_SIZE)
        {
            ret = getMatchedDaclEntry(buf, idP, &(padP->aclInfo));
            if (ret == CMSRET_SUCCESS)
            {
                found = TRUE;
            }
        }
        omciMem_freeAndNullPtr(buf);
    }

    return found;
}

/*****************************************************************************
*  FUNCTION:  isMcastVidMatch
*  PURPOSE:   Check whether the VID in the Multicast Service Package (vidUni)
*             matches the packet VLAN ID (vidPkt).
*  PARAMETERS:
*      vidUni - UNI VLAN ID in Multicast Service Package.
*      vidPkt - Packet VLAN ID.
*  RETURNS:
*      UBOOL8 - TRUE if matched, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 isMcastVidMatch(UINT16 vidUni, UINT16 vidPkt)
{
    return (((isValidVid(vidUni) == TRUE) && (vidUni == vidPkt)) ||
      ((vidUni == OMCI_MCAST_UNIVID_UNTAGGED) &&
       (vidPkt == OMCI_MCAST_UNIVID_UNTAGGED)) ||
      ((vidUni == OMCI_MCAST_UNIVID_ANYTAGGED) && (vidPkt > 0) &&
       (vidPkt != OMCI_MCAST_UNIVID_UNTAGGED)) ||
      (vidUni == OMCI_MCAST_UNIVID_UNSPEC));
}

/*****************************************************************************
*  FUNCTION:  getPktVidForAdmissionControl
*  PURPOSE:   Extract active VLAN ID (LAN vs. WAN) for admission control
*             matching based on UNI type (SFU vs. HGU/VEIP).
*  PARAMETERS:
*      padP - pointer to scratchpad containing UNI information.
*      idP - pointer to IGMP/MLD message data.
*      wanIdx - index into wanTci array.
*  RETURNS:
*      UINT16 - extracted packet VLAN ID.
*  NOTES:
*      None.
*****************************************************************************/
static UINT16 getPktVidForAdmissionControl(const OmciMcastScratchPad *padP,
  const OmciIgmpMldData *idP,
  int wanIdx)
{
    if (isUniVeip(padP->uniOid, padP->uniMeId) == TRUE)
    {
        if ((wanIdx < 0) || (wanIdx >= BCM_MCAST_MAX_SRC_IF))
        {
            return OMCI_MCAST_UNIVID_UNSPEC;
        }

        if (idP->wanTci[wanIdx] == OMCI_MCAST_UNIVID_UNTAGGED)
        {
            return OMCI_MCAST_UNIVID_UNTAGGED;
        }

        if (idP->wanTci[wanIdx] != OMCI_MCAST_UNIVID_UNSPEC)
        {
            return getVidFromTci(idP->wanTci[wanIdx]);
        }
        else
        {
            return OMCI_MCAST_UNIVID_UNSPEC;
        }
    }
    else
    {
        if (idP->lanTci == OMCI_MCAST_UNIVID_UNTAGGED)
        {
            return OMCI_MCAST_UNIVID_UNTAGGED;
        }

        return getVidFromTci(idP->lanTci);
    }
}

/*****************************************************************************
*  FUNCTION:  isSpMopVidMatch
*  PURPOSE:   Check whether packet VLAN matches MSP entry's UNI VID (vidUni).
*  PARAMETERS:
*      padP - pointer to scratchpad containing UNI information.
*      idP - pointer to IGMP/MLD message data.
*      vidUni - UNI VLAN ID in MSP entry.
*  RETURNS:
*      UBOOL8 - TRUE if matched, FALSE otherwise.
*  NOTES:
*      In HGU/VEIP mode, iterates active entries in wanTci array.
*      If no WAN VLAN is known (anyWanVlanKnown == FALSE), falls back
*      to TRUE for global LEAVE/purge requests.
*****************************************************************************/
static UBOOL8 isSpMopVidMatch(const OmciMcastScratchPad *padP,
  const OmciIgmpMldData *idP,
  UINT16 vidUni)
{
    UINT16 vidPkt;
    int wanIdx;
    UBOOL8 anyWanVlanKnown = FALSE;

    /* If MSP VID is 0xFFFF (Unspecified), it matches. */
    if (padP->isUniVidUnspec == TRUE)
    {
        return TRUE;
    }

    if (isUniVeip(padP->uniOid, padP->uniMeId) == TRUE)
    {
        /* Search every populated WAN-VLAN slot for an exact match. */
        for (wanIdx = 0; wanIdx < BCM_MCAST_MAX_SRC_IF; wanIdx++)
        {
            if (idP->wanTci[wanIdx] == OMCI_MCAST_UNIVID_UNSPEC)
            {
                continue; /* Unpopulated array slot, not real WAN info. */
            }

            anyWanVlanKnown = TRUE;
            vidPkt = getPktVidForAdmissionControl(padP, idP, wanIdx);
            if (isMcastVidMatch(vidUni, vidPkt) == TRUE)
            {
                return TRUE;
            }
        }

        /*
         * Only fall back to "match anything" when mcpd could not supply
         * ANY WAN VLAN for this interface (wan_vlans == NULL, e.g. the
         * LEAVE/purge path in mcpd_nl.c). A merely-unused array slot
         * among fewer than BCM_MCAST_MAX_SRC_IF active WAN interfaces
         * must NOT be a wildcard match, or admission control is
         * defeated for every deployment with < 10 WAN VLANs.
         */
        if (anyWanVlanKnown == FALSE)
        {
            return TRUE;
        }
    }
    else
    {
        /* SFU / Physical UNI Mode: Single LAN VLAN check. */
        vidPkt = getPktVidForAdmissionControl(padP, idP, 0);
        return isMcastVidMatch(vidUni, vidPkt);
    }

    return FALSE;
}

/*****************************************************************************
*  FUNCTION:  getMatchedSpMopDaclFunc
*  PURPOSE:   Check whether MSP, MOP, and dynamic ACL match with the input
*             IGMP data.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE to continue, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 getMatchedSpMopDaclFunc(void *objP, void *ctxP)
{
    MulticastServicePackageTableObject *spEntryP =
      (MulticastServicePackageTableObject*)objP;
    OmciMcastScratchPad *padP = (OmciMcastScratchPad*)ctxP;
    OmciIgmpMldData *idP = &(padP->igmpData);
    UINT8 *buf = NULL;
    UINT32 bufSize = 0;
    UBOOL8 foundMop = FALSE;
    UBOOL8 foundDac = FALSE;
    UINT32 maxGrp, maxBw, mopMeId;
    UINT16 vidUni;
    MulticastOperationsProfileObject *mopObjP = NULL;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    ret = omciUtl_hexStringToBinaryBuf
      ((char*)spEntryP->multicastServicePackageEntry, &buf, &bufSize);
    if ((ret == CMSRET_SUCCESS) && (bufSize == OMCI_MCAST_SP_SIZE))
    {
        vidUni = (UINT16)getMcastSvcPkgField(buf, OMCI_MCAST_SP_VIDUNI);
        maxGrp = getMcastSvcPkgField(buf, OMCI_MCAST_SP_MAXGRP);
        maxBw = getMcastSvcPkgField(buf, OMCI_MCAST_SP_MAXBW);
        mopMeId = getMcastSvcPkgField(buf, OMCI_MCAST_SP_MOP);

        if (isSpMopVidMatch(padP, idP, vidUni) == TRUE)
        {
            /* Match. */
            if (mibWrapper_getObjByOidMeId(
              MDMOID_MULTICAST_OPERATIONS_PROFILE,
              mopMeId, (void**)&mopObjP, NULL) == TRUE)
            {
                foundMop = TRUE;
                padP->spInfo.match = TRUE;
                padP->spInfo.vidUni = vidUni;
                padP->spInfo.maxGrp = maxGrp;
                padP->spInfo.maxBw = maxBw;
                padP->mopObjP = mopObjP;

                foundDac = mibWrapper_getTableAttrEntryByOidMeIdTravComp(
                  OID(mopObjP), MEID(mopObjP),
                  MDMOID_DYNAMIC_ACCESS_CONTROL_LIST_TABLE,
                  daclEntryCmpFunc, padP, NULL, NULL);
                if (foundDac == TRUE)
                {
                    padP->daclMatch = TRUE;
                }
            }
        }
    }

    omciMem_freeAndNullPtr(buf);

    /* Stop traversing if MOP is found. */
    return ((foundMop == TRUE) ? FALSE: TRUE);
}

/*****************************************************************************
*  FUNCTION:  collectDaclVidListFunc
*  PURPOSE:   Find the multicast VID from the DACL entry.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on continue, FALSE on stop.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 collectDaclVidListFunc(void *objP, void *ctxP)
{
    DynamicAccessControlListTableObject *dacEntryP =
      (DynamicAccessControlListTableObject*)objP;
    OmciDaclVidList *listP = (OmciDaclVidList*)ctxP;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;
    UINT8 *buf = NULL;
    UINT32 bufSize = 0;
    UINT32 idx = 0, vid = 0;
    UBOOL8 continueB = TRUE;

    ret = omciUtl_hexStringToBinaryBuf
      ((char*)dacEntryP->dynamicAccessControlEntry, &buf, &bufSize);
    if ((ret == CMSRET_SUCCESS) && (bufSize == OMCI_MCAST_AC_SIZE))
    {
        vid = getAccessControlField(buf, OMCI_MCAST_AC_VLAN_ID);
        if (isValidVid(vid) == TRUE)
        {
            /* Check if vid already existed in vidList. */
            for (idx = 0; idx < listP->vidListMax; idx++)
            {
                if (vid == listP->vidList[idx])
                  break;
            }
            if ((idx == listP->vidListMax) && (idx < MCAST_VID_LIST_MAX))
            {
                /* Add vid to vidList. */
                listP->vidList[listP->vidListMax++] = vid;
                omciDebugPrint(OMCI_DEBUG_MODULE_MCAST,
                  "===> collectDaclVidListFunc, vid=%d, vidListNum=%d\n",
                  vid, listP->vidListMax);
            }

            continueB = (listP->vidListMax < MCAST_VID_LIST_MAX) ?
              listP->findAllB : FALSE;
        }
    }
    omciMem_freeAndNullPtr(buf);
    return continueB;
}

/*****************************************************************************
*  FUNCTION:  getAccessControlField
*  PURPOSE:   Get the value of given access control field.
*  PARAMETERS:
*      aclP - array of UINT8 that has OMCI_MCAST_AC_SIZE.
*      field - access control list field.
*  RETURNS:
*      Value of field in access control list.
*  NOTES:
*      The hexstring in OMCI MIB is stored in network order. The byte order
*      conversion may be needed after omciUtl_hexStringToBinaryBuf(), it is
*      case-by-case based.
*****************************************************************************/
UINT32 getAccessControlField(UINT8 *aclP, OmciMcastAccessControlField field)
{
    UINT32 val = 0x00000000;

    switch (field)
    {
        case OMCI_MCAST_AC_INDEX:
            val = (aclP[OMCI_MCAST_AC_INDEX_START] << 8) +
              aclP[OMCI_MCAST_AC_INDEX_START + 1];
            break;
        case OMCI_MCAST_AC_GEM_PORT_ID:
            val = (aclP[OMCI_MCAST_AC_GEM_PORT_ID_START] << 8) +
              aclP[OMCI_MCAST_AC_GEM_PORT_ID_START + 1];
            break;
        case OMCI_MCAST_AC_VLAN_ID:
            val = (aclP[OMCI_MCAST_AC_VLAN_START] << 8) +
              aclP[OMCI_MCAST_AC_VLAN_START + 1];
            break;
        case OMCI_MCAST_AC_SRC_ADDR:
            val = OMCI_NTOHL(&aclP[OMCI_MCAST_AC_SRC_ADDR_START]);
            break;
        case OMCI_MCAST_AC_DST_START_ADDR:
            val = OMCI_NTOHL(&aclP[OMCI_MCAST_AC_DST_START_ADDR_START]);
            break;
        case OMCI_MCAST_AC_DST_END_ADDR:
            val = OMCI_NTOHL(&aclP[OMCI_MCAST_AC_DST_END_ADDR_START]);
            break;
        case OMCI_MCAST_AC_BANDWIDTH:
            val = OMCI_NTOHL(&aclP[OMCI_MCAST_AC_BANDWIDTH_START]);
            break;
        default:
            break;
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_MCAST,
      "===> getAccessControlField, field=%d, val=0x%x\n",
      field, val);

    return val;
}

/*****************************************************************************
*  FUNCTION:  getMcastSvcPkgField
*  PURPOSE:   Get the value of given multicast service package field.
*  PARAMETERS:
*      spP - array of UINT8 that has OMCI_MCAST_SP_SIZE.
*      field - service package field.
*  RETURNS:
*      Value of field in multicast service package.
*  NOTES:
*      The hexstring in OMCI MIB is stored in network order. The byte order
*      conversion may be needed after omciUtl_hexStringToBinaryBuf(), it is
*      case-by-case based.
*****************************************************************************/
UINT32 getMcastSvcPkgField(UINT8 *spP, OmciMcastServicePackageField field)
{
    UINT32 val = 0x00000000;

    switch (field)
    {
        case OMCI_MCAST_SP_INDEX:
            val = (spP[OMCI_MCAST_SP_INDEX_START] << 8) +
              spP[OMCI_MCAST_SP_INDEX_START + 1];
            break;
        case OMCI_MCAST_SP_VIDUNI:
            val = (spP[OMCI_MCAST_SP_VIDUNI_START] << 8) +
              spP[OMCI_MCAST_SP_VIDUNI_START + 1];
            break;
        case OMCI_MCAST_SP_MAXGRP:
            val = (spP[OMCI_MCAST_SP_MAXGRP_START] << 8) +
              spP[OMCI_MCAST_SP_MAXGRP_START + 1];
            break;
        case OMCI_MCAST_SP_MAXBW:
            val = OMCI_NTOHL(&spP[OMCI_MCAST_SP_MAXBW_START]);
            break;
        case OMCI_MCAST_SP_MOP:
            val = (spP[OMCI_MCAST_SP_MOP_START] << 8) +
              spP[OMCI_MCAST_SP_MOP_START + 1];
            break;
        default:
            break;
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_MCAST,
      "===> getMcastSvcPkgField, field=%d, val=0x%x\n",
      field, val);

    return val;
}

/*****************************************************************************
*  FUNCTION:  getMatchedDaclEntry
*  PURPOSE:   Get matched entry info from dynamic ACL.
*  PARAMETERS:
*      aclP - array of UINT8 that has OMCI_MCAST_AC_SIZE.
*      idP - pointer to IGMP/MLD data.
*      infoP - obtained ACL info.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet getMatchedDaclEntry(UINT8 *aclP, OmciIgmpMldData *idP,
  OmciMcastAclIpv4EntryInfo *infoP)
{
    UINT32 startAddr = 0, endAddr = 0, sourceIp = 0, vid = 0;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    vid = getAccessControlField(aclP, OMCI_MCAST_AC_VLAN_ID);
    startAddr = getAccessControlField(aclP, OMCI_MCAST_AC_DST_START_ADDR);
    endAddr = getAccessControlField(aclP, OMCI_MCAST_AC_DST_END_ADDR);
    sourceIp = getAccessControlField(aclP, OMCI_MCAST_AC_SRC_ADDR);

    /* Do not care about GEM port. */
    infoP->vlanId = (UINT16)vid;
    infoP->srcIp = sourceIp;
    infoP->dstIpStart = startAddr;
    infoP->dstIpEnd = endAddr;

    /* Matched entry. */
    if ((idP->groupIpAddress == UNSPECIFIED_GRP_IP) ||
      ((idP->groupIpAddress >= startAddr) && (idP->groupIpAddress <= endAddr)))
    {
        infoP->imputedBw = getAccessControlField(aclP, OMCI_MCAST_AC_BANDWIDTH);
        ret = CMSRET_SUCCESS;
    }
    else
    {
        infoP->imputedBw = 0;
    }

    if ((idP->igmpVersion == IGMP_VERSION_3) &&
      (sourceIp != UNSPECIFIED_SOURCE_IP) &&
      (idP->sourceIpAddress != sourceIp))
    {
        infoP->imputedBw = 0;
        ret = CMSRET_OBJECT_NOT_FOUND;
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_MCAST,
      "===> getMatchedDaclEntry, "
      "input(grp=0x%08x, src=0x%08x, ver=0x%x), "
      "acl(start=0x%08x, end=0x%08x, src=0x%08x, vlanId=%u, bw=%d), ret=%d\n",
      idP->groupIpAddress, idP->sourceIpAddress, idP->igmpVersion,
      startAddr, endAddr, sourceIp, infoP->vlanId, infoP->imputedBw, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  getMsciFromUniMeId
*  PURPOSE:   Get the associated MulticastSubscriberConfigInfo object on
*             the given UNI.
*  PARAMETERS:
*      uniOid - UNI oid.
*      uniMeId - UNI ME id.
*      msciPP - pointer to the MulticastSubscriberConfigInfo object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet getMsciFromUniMeId(UINT16 uniOid, UINT32 uniMeId,
  MulticastSubscriberConfigInfoObject **msciPP)
{
    UBOOL8 foundType = FALSE, foundMsci = FALSE;
    OmciGenObject genData = {0};
    MacBridgePortConfigDataObject *bpcdObjP = NULL;
    MapperServiceProfileObject *mapperP = NULL;
    MulticastSubscriberConfigInfoObject *msciObjP = NULL;

    *msciPP = NULL;
    genData._oid = uniOid;
    genData.managedEntityId = uniMeId;

    /* Search MAC bridge port. */
    foundType = mibWrapper_getObjByTravComp(MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA,
      uniMacBpTpCmpFunc, (void*)&genData, (void**)&bpcdObjP, NULL);
    if (foundType == TRUE)
    {
        genData._oid = MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA;
        genData.managedEntityId = MEID(bpcdObjP);

        foundMsci = mibWrapper_getObjByTravComp(
          MDMOID_MULTICAST_SUBSCRIBER_CONFIG_INFO, msciMacBpTpCmpFunc,
          (void*)&genData, (void**)&msciObjP, NULL);
        if (foundMsci == TRUE)
        {
            *msciPP = msciObjP;
        }
        mibWrapper_checkAndFreeObj(bpcdObjP);
        goto out1;
    }

    /* Search Mapper. */
    foundType = mibWrapper_getObjByTravComp(MDMOID_MAPPER_SERVICE_PROFILE,
      uniMapperTpCmpFunc, (void*)&genData, (void**)&mapperP, NULL);
    if (foundType == TRUE)
    {
        genData._oid = MDMOID_MAPPER_SERVICE_PROFILE;
        genData.managedEntityId = MEID(mapperP);

        foundMsci = mibWrapper_getObjByTravComp(
          MDMOID_MULTICAST_SUBSCRIBER_CONFIG_INFO, msciMapperCmpFunc,
          (void*)&genData, (void**)&msciObjP, NULL);
        if (foundMsci == TRUE)
        {
            *msciPP = msciObjP;
        }
        mibWrapper_checkAndFreeObj(mapperP);
    }

out1:
    omciDebugPrint(OMCI_DEBUG_MODULE_MCAST,
      "===> getMsciFromUniMeId, "
      "uniOid=%d, uniMeId=%d, foundMsci=%d\n",
      uniOid, uniMeId, foundMsci);

    return (foundMsci == TRUE) ? CMSRET_SUCCESS : CMSRET_OBJECT_NOT_FOUND;
}

/*****************************************************************************
*  FUNCTION:  findMopAndMatchedDaclEntry
*  PURPOSE:   Get matched ACL info based on given MOP meId and IGMP/MLD data.
*  PARAMETERS:
*      mopMeId - MulticastOperationsProfile ME id.
*      padP - pointer to scratch pad.
*  RETURNS:
*      CMSRET_SUCCESS if MOP is found (DACL may not match).
*      CMSRET_OBJECT_NOT_FOUND otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet findMopAndMatchedDaclEntry(UINT32 mopMeId,
  OmciMcastScratchPad *padP)
{
    UBOOL8 foundMop = FALSE;
    UBOOL8 foundDac = FALSE;
    MulticastOperationsProfileObject *mopObjP = NULL;

    foundMop = rutMib_getObjByOidMeId(MDMOID_MULTICAST_OPERATIONS_PROFILE,
      mopMeId, (void**)&mopObjP);
    if (foundMop == TRUE)
    {
        padP->mopObjP = mopObjP;
        foundDac = mibWrapper_getTableAttrEntryByOidMeIdTravComp(
          OID(mopObjP), MEID(mopObjP),
          MDMOID_DYNAMIC_ACCESS_CONTROL_LIST_TABLE,
          daclEntryCmpFunc, padP, NULL, NULL);
        if (foundDac == TRUE)
        {
            padP->daclMatch = TRUE;
        }
    }

    return (foundMop == TRUE)? CMSRET_SUCCESS : CMSRET_OBJECT_NOT_FOUND;
}

/*****************************************************************************
*  FUNCTION:  rutMib_updateMsmActiveGroupList
*  PURPOSE:   Rebuild active group list in MulticastSubscriberMonitorObject.
*             The active group list has a unique time parameter that needs
*             to be updated when receiving an OMCI Get command. It is easier
*             to rebuild the list instead of updating the time parameter only.
*  PARAMETERS:
*      msmMeId - MulticastSubscriberMonitorObject ME id.
*      uniOid - UNI oid.
*      uniMeId - UNI ME id.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutMib_updateMsmActiveGroupList(UINT32 msmMeId, UINT16 uniOid,
  UINT32 uniMeId)
{
    MulticastSubscriberMonitorObject *msmObjP = NULL;
    OmciObjKey msmObjKey = {0};

    if (mibWrapper_getObjByOidMeId(MDMOID_MULTICAST_SUBSCRIBER_MONITOR,
      msmMeId, (void**)&msmObjP, NULL) != TRUE)
    {
        omciLog_error("MSM oidMeId(%u,%u) not exist",
          MDMOID_MULTICAST_SUBSCRIBER_MONITOR, msmMeId);
        goto out1;
    }

    /* Remove all old entries before creating the new one. */
    mibWrapper_clearAllTableAttrEntriesByOidMeId(OID(msmObjP), MEID(msmObjP),
      MDMOID_ACTIVE_GROUPS_LIST_TABLE);

    /* Create active group list in msmObjP. */
    setOidMeIdKey(msmObjKey, OID(msmObjP), MEID(msmObjP));
    omciDm_traverseMcastSbrIpv4List(uniOid, uniMeId,
     buildActiveGroupListFunc, &msmObjKey);

out1:
    mibWrapper_checkAndFreeObj(msmObjP);

    omciDebugPrint(OMCI_DEBUG_MODULE_MCAST,
      "===> updateMsmActiveGroupList, msmMeId=%u, UNI oidMeId(%u,%u)\n",
      msmMeId, uniOid, uniMeId);
}

/*****************************************************************************
*  FUNCTION:  buildActiveGroupListFunc
*  PURPOSE:   Build an active group list entry.
*  PARAMETERS:
*      dataP - pointer to the input data.
*      ctxP - pointer to the input context.
*  RETURNS:
*      None.
*  NOTES:
*      The hexstring in OMCI MIB is stored in network order.
*****************************************************************************/
static void buildActiveGroupListFunc(OmciMcastSbrIpv4Entry *dataP, void *ctxP)
{
    OmciMcastSbrIpv4Entry *subsP = (OmciMcastSbrIpv4Entry*)dataP;
    OmciObjKey *msmObjKeyP = (OmciObjKey*)ctxP;
    UINT8 bufHex[OMCI_MCAST_AC_SIZE] = {0};
    UINT16 vlanId = 0;
    UINT32 bandwidth = 0, joinedTime = 0;
    CmsTimestamp tms;
    char *bufString = NULL;

    // bufHex has length is 24 with the following format
    // vlanId: 2 bytes, source: 4 bytes, group: 4 bytes
    // bandwidth: 4 bytes, client: 4 bytes, time: 4 bytes
    // reserved: 2 bytes
    // The hexstring in OMCI MIB is stored in network order.
    // The byte order conversion is needed here.
    vlanId = (((UINT16)subsP->tci) & 0x0FFF);
    OMCI_HTONS(&bufHex[0], vlanId);
    OMCI_HTONL(&bufHex[2], subsP->srcIpAddr);
    OMCI_HTONL(&bufHex[6], subsP->grpIpAddr);
    bandwidth = subsP->imputedBw;
    OMCI_HTONL(&bufHex[10], bandwidth);
    OMCI_HTONL(&bufHex[14], subsP->clientIpAddr);

    omciTms_get(&tms);
    joinedTime = tms.sec - subsP->joinedTime;
    OMCI_HTONL(&bufHex[18], joinedTime);

    if (omciUtl_binaryBufToHexString(bufHex, OMCI_MCAST_AC_SIZE,
      &bufString) != CMSRET_SUCCESS)
    {
        omciLog_error("omciUtl_binaryBufToHexString() failed");
    }
    else
    {
        mibWrapper_setSingleTableEntryByOidMeId(msmObjKeyP->oid,
          msmObjKeyP->meId, MDMOID_ACTIVE_GROUPS_LIST_TABLE,
           OMCI_ENTRY_ACTION_ADD, bufString,
           OMCI_MCAST_AC_SIZE * 2, 0, OMCI_MCAST_AC_SIZE * 2);
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_MCAST,
      "===> buildActiveGroupListFunc, "
      "tci=0x%x, src=0x%08x, grp=0x%08x, clnt=0x%08x, "
      "bw=%u, joinedTime=%u\n",
      subsP->tci, subsP->srcIpAddr, subsP->grpIpAddr,
      subsP->clientIpAddr, subsP->imputedBw, joinedTime);

    omciMem_free(bufString);
}

/*****************************************************************************
*  FUNCTION:  rutMib_syncMcastAdmCtlState
*  PURPOSE:   Sync multicast admission control state when needed.
*  PARAMETERS:
*      acP - pointer to multicast admission control related MIB data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutMib_syncMcastAdmCtlState(OmciMcastAdmCtl *acP)
{
    if (acP == NULL)
    {
        omciLog_error("acP is NULL");
        return;
    }

    if (acP->syncNeeded != TRUE)
    {
        omciLog_notice("No need to sync subsInfo on UNI oidMeId(%u,%u)",
          acP->uniOid, acP->uniMeId);
        return;
    }

    /* Save subscriber info for future admission control. */
    if (omciDm_setMcastSbrInfo(acP->uniOid, acP->uniMeId,
      &(acP->subsInfo)) != TRUE)
    {
        omciLog_error("omciDm_setMcastSbrInfo() failed, UNI oidMeId(%u,%u)",
          acP->uniOid, acP->uniMeId);
    }

    /* Update MSM ME object counters if present. */
    if (acP->msmObjP != NULL)
    {
        acP->msmObjP->joinMessagesCounter = acP->subsInfo.joinMessagesCnt;
        acP->msmObjP->bwExceededCounter = acP->subsInfo.bwExceededCnt;
        mibWrapper_setObjNoRclCbByOidMeId(OID(acP->msmObjP),
          MEID(acP->msmObjP), acP->msmObjP);

        omciDebugPrint(OMCI_DEBUG_MODULE_MCAST,
          "===> syncMcastAdmCtlState, UNI oidMeId(%u,%u), "
          "joinMessagesCounter=%u, bwExceededCounter=%u\n",
          acP->uniOid, acP->uniMeId,
          acP->msmObjP->joinMessagesCounter,
          acP->msmObjP->bwExceededCounter);
    }
    else
    {
        omciLog_notice("msmObjP is NULL, UNI oidMeId(%u,%u)",
          acP->uniOid, acP->uniMeId);
    }

    acP->syncNeeded = FALSE;

    omciDebugPrint(OMCI_DEBUG_MODULE_MCAST,
      "===> syncMcastAdmCtlState, UNI oidMeId(%u,%u)\n",
      acP->uniOid, acP->uniMeId);
}

/*****************************************************************************
*  FUNCTION:  macBpBrgIdMopCmpFunc
*  PURPOSE:   Check whether the MAC bridge port for a given bridge Id is
*             linked with a MOP ME.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on match, FALSE otherwise.
*  NOTES:
*      This function assumes a single MOP instance for the given MSCI.
*****************************************************************************/
static UBOOL8 macBpBrgIdMopCmpFunc(void *objP, void *ctxP)
{
    MacBridgePortConfigDataObject *bpcdObjP =
      (MacBridgePortConfigDataObject*)objP;
    OmciMcastScratchPad *padP = (OmciMcastScratchPad*)ctxP;
    MulticastSubscriberConfigInfoObject *msciObjP = NULL;
    MulticastOperationsProfileObject *mopObjP = NULL;
    UBOOL8 foundPort = FALSE;
    UBOOL8 foundMsci = FALSE;
    UBOOL8 foundMop = FALSE;

    foundPort = (isMcastSupportedOnMacBpType(bpcdObjP->tpType)) &&
      (bpcdObjP->bridgeId == padP->bridgeId);
    if (foundPort == FALSE)
    {
        return FALSE;
    }

    foundMsci = rutMib_getObjByOidMeId(MDMOID_MULTICAST_SUBSCRIBER_CONFIG_INFO,
      MEID(bpcdObjP), (void**)&msciObjP);
    if (foundMsci == TRUE)
    {
        foundMop = getMopFromMsciObj(msciObjP, OMCI_MCAST_UNIVID_UNSPEC,
          &mopObjP);
        if (foundMop == TRUE)
        {
            padP->mopObjP = mopObjP;
        }

        mibWrapper_checkAndFreeObj(msciObjP);
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_MCAST,
      "===> macBpBrgIdMopCmpFunc, bridgeId=%d, foundMsci=%d, foundMop=%d\n",
      padP->bridgeId, foundMsci, foundMop);

    return foundMop;
}

/*****************************************************************************
*  FUNCTION:  getMopFromBridgeId
*  PURPOSE:   Get the MulticastOperationsProfile object for the given
*             MAC bridge id. Note this function assumes a single MOP instance
*             for the given MSCI, applicable in two scenarios:
*             - multicastServicePackageTable (MSP) is unused, an MSCI
*               instance explicitly points to a MOP instance.
*             - MSPs for a given MSCI instance point to the same MOP.
*  PARAMETERS:
*      bridgeId - MAC bridge id.
*      mopObjPP - pointer to MulticastOperationsProfile object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Caller should free returned MulticastOperationsProfile object.
*****************************************************************************/
static CmsRet getMopFromBridgeId(UINT32 bridgeId,
  MulticastOperationsProfileObject **mopObjPP)
{
    UBOOL8 found = FALSE;
    OmciMcastScratchPad pad = {0};
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    pad.bridgeId = bridgeId;
    found = mibWrapper_getObjByTravComp(MDMOID_MAC_BRIDGE_PORT_CONFIG_DATA,
      macBpBrgIdMopCmpFunc, (void*)&pad, NULL, NULL);
    if (found == TRUE)
    {
        *mopObjPP = pad.mopObjP;
    }

    ret = (found == TRUE)? CMSRET_SUCCESS : CMSRET_OBJECT_NOT_FOUND;
    omciDebugPrint(OMCI_DEBUG_MODULE_MCAST,
      "===> getMopFromBridgeId, bridgeId=%d, ret=%d\n",
      bridgeId, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  getMopFromMsciObj
*  PURPOSE:   Get MOP object from the given MSCI and UNI VID.
*  PARAMETERS:
*      msciObjP - pointer to the MSCI object.
*      uniVid - VID of upstream IGMP/MLD message from the given UNI,
*        OMCI_MCAST_UNIVID_UNSPEC means do not care.
*      mopObjPP - pointer to the resulting MOP object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Caller should free returned MulticastOperationsProfile object.
*****************************************************************************/
static UBOOL8 getMopFromMsciObj(MulticastSubscriberConfigInfoObject *msciObjP,
  UINT16 uniVid, MulticastOperationsProfileObject **mopObjPP)
{
    MulticastOperationsProfileObject *mopObjP = NULL;
    UINT16 spEntryNum = 0;
    OmciMcastScratchPad pad = {0};
    UBOOL8 found = FALSE;
    UINT32 uniOid = 0, uniMeId = 0;

    spEntryNum = mibWrapper_getTableEntryNumByOidMeId(
      OID(msciObjP), MEID(msciObjP),
      MDMOID_MULTICAST_SERVICE_PACKAGE_TABLE);

    /*
     * MulticastOperProfilePtr is ignored if a non-empty multicast
     * service package table attribute is present.
     */
    if (spEntryNum == 0)
    {
        found = rutMib_getObjByOidMeId(MDMOID_MULTICAST_OPERATIONS_PROFILE,
          msciObjP->multicastOperProfilePtr, (void**)&mopObjP);
        if (found == TRUE)
        {
            *mopObjPP = mopObjP;
        }
    }
    else
    {
        memset(&pad, 0x0, sizeof(OmciMcastScratchPad));
        if (rutMib_getUniMeIdFromMsciMeId(MEID(msciObjP), msciObjP->meType,
          &uniOid, &uniMeId) == CMSRET_SUCCESS)
        {
            pad.uniOid = (UINT16)uniOid;
            pad.uniMeId = (UINT16)uniMeId;
        }

        if (uniVid == OMCI_MCAST_UNIVID_UNSPEC)
        {
            pad.isUniVidUnspec = TRUE;
        }
        else
        {
            pad.isUniVidUnspec = FALSE;
            /*
             * isSpMopVidMatch() ignores lanTci for VEIP/HGU UNIs and matches
             * against wanTci[] instead; mirror uniVid there too so this
             * function's uniVid parameter still works if isUniVeip() is
             * ever TRUE for the resolved uniOid/uniMeId.
             */
            pad.igmpData.lanTci = uniVid;
        }

        /*
         * The goal is to find the matching MOP, do not care
         * about DACL. Set the igmpData to match any DACL.
         */
        pad.igmpData.sourceIpAddress = UNSPECIFIED_SOURCE_IP;
        pad.igmpData.groupIpAddress = UNSPECIFIED_GRP_IP;
        pad.igmpData.igmpVersion = IGMP_VERSION_2;

        mibWrapper_traverseTableAttrEntryByOidMeId(
          OID(msciObjP), MEID(msciObjP),
          MDMOID_MULTICAST_SERVICE_PACKAGE_TABLE,
          NULL, getMatchedSpMopDaclFunc, &pad);

        /* SUCCESS if MOP is found. */
        if (pad.mopObjP != NULL)
        {
            found = TRUE;
            *mopObjPP = pad.mopObjP;
        }
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_MCAST,
      "===> getMopFromMsciObj, msciMeId=%u, uniVid=%u, found=%u\n",
      MEID(msciObjP), uniVid, found);

    return found;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getMopFromMsciMeId
*  PURPOSE:   Get the MulticastOperationsProfile object on the given UNI,
*             using MulticastOperProfilePtr or MulticastServicePackageTable.
*  PARAMETERS:
*      msciMeId - MSCI ME id.
*      uniVid - VID of upstream IGMP/MLD message from the given UNI,
*        OMCI_MCAST_UNIVID_UNSPEC means do not care.
*      mopObjPP - pointer to MOP object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Caller should free returned MulticastOperationsProfile object.
*****************************************************************************/
CmsRet rutMib_getMopFromMsciMeId(UINT16 msciMeId, UINT16 uniVid,
  MulticastOperationsProfileObject **mopObjPP)
{
    MulticastSubscriberConfigInfoObject *msciObjP = NULL;
    MulticastOperationsProfileObject *mopObjP = NULL;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    if (mopObjPP == NULL)
    {
        omciLog_error("mopObjPP is NULL");
        return CMSRET_INVALID_ARGUMENTS;
    }

    if (mibWrapper_getObjByOidMeId(MDMOID_MULTICAST_SUBSCRIBER_CONFIG_INFO,
      msciMeId, (void**)&msciObjP, NULL) != TRUE)
    {
        omciLog_error("MSCI oidMeId(%u,%u) not exist",
          MDMOID_MULTICAST_SUBSCRIBER_CONFIG_INFO, msciMeId);
        goto out1;
    }

    if (getMopFromMsciObj(msciObjP, uniVid, &mopObjP) == TRUE)
    {
        *mopObjPP = mopObjP;
        ret = CMSRET_SUCCESS;
    }
    else
    {
        ret = CMSRET_OBJECT_NOT_FOUND;
    }

out1:
    mibWrapper_checkAndFreeObj(msciObjP);

    omciDebugPrint(OMCI_DEBUG_MODULE_MCAST,
      "===> getMopFromMsciMeId, msciMeId=%u, ret=%d\n",
      msciMeId, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  getMopFromUniMeId
*  PURPOSE:   Get the MulticastOperationsProfile object on the given UNI,
*             using MulticastOperProfilePtr or MulticastServicePackageTable.
*  PARAMETERS:
*      uniOid - UNI oid.
*      uniMeId - UNI ME id.
*      uniVid - VID of upstream IGMP/MLD message from the given UNI,
*        OMCI_MCAST_UNIVID_UNSPEC means do not care.
*      mopObjPP - pointer to MulticastOperationsProfile object.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Caller should free returned MulticastOperationsProfile object.
*****************************************************************************/
static CmsRet getMopFromUniMeId(UINT16 uniOid, UINT32 uniMeId,
  UINT16 uniVid, MulticastOperationsProfileObject **mopObjPP)
{
    MulticastSubscriberConfigInfoObject *msciObjP = NULL;
    MulticastOperationsProfileObject *mopObjP = NULL;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    ret = getMsciFromUniMeId(uniOid, uniMeId, &msciObjP);
    if (ret != CMSRET_SUCCESS)
    {
        goto out;
    }

    if (getMopFromMsciObj(msciObjP, uniVid, &mopObjP) == TRUE)
    {
        *mopObjPP = mopObjP;
        ret = CMSRET_SUCCESS;
    }
    else
    {
        ret = CMSRET_OBJECT_NOT_FOUND;
    }

out:
    mibWrapper_checkAndFreeObj(msciObjP);

    omciDebugPrint(OMCI_DEBUG_MODULE_MCAST,
      "===> getMopFromUniMeId, uniOid=%u, uniMeId=%u, uniVid=%u, ret=%d\n",
      uniOid, uniMeId, uniVid, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getIgmpRateLimitFromUniMeId
*  PURPOSE:   Get IGMP rate limit for the given UNI.
*  PARAMETERS:
*      uniOid - UNI oid.
*      uniMeId - UNI ME id.
*      uniVid - VID of upstream IGMP/MLD message from the given UNI,
*        OMCI_MCAST_UNIVID_UNSPEC means do not care.
*      rateP - IGMP rate limit.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutMib_getIgmpRateLimitFromUniMeId(UINT16 uniOid, UINT32 uniMeId,
  UINT16 uniVid, UINT32 *rateP)
{
    MulticastOperationsProfileObject *mopObjP = NULL;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    if (rateP == NULL)
    {
        omciLog_error("rateP is NULL");
        return CMSRET_INVALID_ARGUMENTS;
    }

    ret = getMopFromUniMeId((UINT32)uniOid, uniMeId, uniVid, &mopObjP);
    if (ret == CMSRET_SUCCESS)
    {
        *rateP = mopObjP->usIgmpRate;
        mibWrapper_checkAndFreeObj(mopObjP);
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_MCAST,
      "===> rutMib_getIgmpRateLimitFromUniMeId, UNI oidMeId(%u,%u), "
      "uniVid=%u, rate=%d, ret=%d\n",
      uniOid, uniMeId, uniVid, *rateP, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getUsMcastTciFromUniMeId
*  PURPOSE:   Get upstream IGMP TCI for the given UNI.
*  PARAMETERS:
*      uniOid - UNI oid.
*      uniMeId - UNI ME id.
*      uniVid - VID of upstream IGMP/MLD message from the given UNI,
*        OMCI_MCAST_UNIVID_UNSPEC means do not care.
*      typeP - upstream IGMP tag control type.
*      tciP - upstream IGMP TCI.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutMib_getUsMcastTciFromUniMeId(UINT16 uniOid, UINT32 uniMeId,
  UINT16 uniVid, UINT8 *typeP, UINT16 *tciP)
{
    MulticastOperationsProfileObject *mopObjP = NULL;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    ret = getMopFromUniMeId(uniOid, uniMeId, uniVid, &mopObjP);
    if (ret == CMSRET_SUCCESS)
    {
        *typeP = mopObjP->usIgmpTagControl;
        *tciP = mopObjP->usIgmpTci;
        mibWrapper_checkAndFreeObj(mopObjP);
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_MCAST,
      "===> rutMib_getUsMcastTciFromUniMeId, uniOid=%d, uniMeId=%d, "
      "uniVid=%u, type=%d, tci=%d, ret=%d\n",
      uniOid, uniMeId, uniVid, *typeP, *tciP, ret);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getDsMcastTciFromUniMeId
*  PURPOSE:   Get downstream IGMP TCI for the given UNI.
*  PARAMETERS:
*      uniOid - UNI oid.
*      uniMeId - UNI ME id.
*      uniVid - VID of upstream IGMP/MLD message from the given UNI,
*        OMCI_MCAST_UNIVID_UNSPEC means do not care.
*      typeP - downstream IGMP tag control type.
*      tciP - downstream IGMP TCI.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutMib_getDsMcastTciFromUniMeId(UINT16 uniOid, UINT32 uniMeId,
  UINT16 uniVid, UINT8 *typeP, UINT16 *tciP)
{
    MulticastOperationsProfileObject *mopObjP = NULL;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    ret = getMopFromUniMeId(uniOid, uniMeId, uniVid, &mopObjP);
    if (ret == CMSRET_SUCCESS)
    {
        UINT8 *buf = NULL;
        UINT32 bufSize = 0;

        ret = omciUtl_hexStringToBinaryBuf
          ((char*)mopObjP->dsIgmpTci, &buf, &bufSize);
        if ((ret == CMSRET_SUCCESS) && (bufSize == OMCI_MCAST_DS_IGMP_TCI_SIZE))
        {
            *typeP = buf[0];
            *tciP = OMCI_NTOHS(&buf[1]);
        }
        else if (ret == CMSRET_SUCCESS)
        {
            /* Decoded buffer is too small to index buf[0..2] safely. */
            ret = CMSRET_INTERNAL_ERROR;
            omciLog_error("Invalid dsIgmpTci size=%u, expecting %u",
              bufSize, OMCI_MCAST_DS_IGMP_TCI_SIZE);
        }
        omciMem_freeAndNullPtr(buf);
        mibWrapper_checkAndFreeObj(mopObjP);
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_MCAST,
      "===> rutMib_getDsMcastTciFromUniMeId, uniOid=%d, uniMeId=%d, "
      "uniVid=%u, type=%d, tci=%d, ret=%d\n",
      uniOid, uniMeId, uniVid, *typeP, *tciP, ret);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getDsMcastTciFromBridgeMeId
*  PURPOSE:   Get downstream IGMP and multicast TCI for the given MAC
*             bridge.
*  PARAMETERS:
*      bridgeMeId - MAC bridge ME id.
*      typeP - downstream IGMP tag control type.
*      tciP - downstream IGMP TCI.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      The hexstring in OMCI MIB is stored in network order. The byte order
*      conversion may be needed after omciUtl_hexStringToBinaryBuf(), it is
*      case-by-case based.
*****************************************************************************/
CmsRet rutMib_getDsMcastTciFromBridgeMeId(UINT32 bridgeMeId, UINT8 *typeP,
  UINT16 *tciP)
{
    MulticastOperationsProfileObject *mopObjP = NULL;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    *typeP = OMCI_MCAST_DS_TAG_NONE;
    *tciP = 0;

    ret = getMopFromBridgeId(bridgeMeId, &mopObjP);
    if (ret == CMSRET_SUCCESS)
    {
        UINT8 *buf = NULL;
        UINT32 bufSize = 0;
        ret = omciUtl_hexStringToBinaryBuf
          ((char*)mopObjP->dsIgmpTci, &buf, &bufSize);
        if ((ret == CMSRET_SUCCESS) && (bufSize == OMCI_MCAST_DS_IGMP_TCI_SIZE))
        {
            *typeP = buf[0];
            *tciP = OMCI_NTOHS(&buf[1]);
        }
        else if (ret == CMSRET_SUCCESS)
        {
            /* Decoded buffer is too small to index buf[0..2] safely. */
            ret = CMSRET_INTERNAL_ERROR;
            omciLog_error("Invalid dsIgmpTci size=%u, expecting %u",
              bufSize, OMCI_MCAST_DS_IGMP_TCI_SIZE);
        }
        omciMem_freeAndNullPtr(buf);
        mibWrapper_checkAndFreeObj(mopObjP);
    }

    omciDebugPrint(OMCI_DEBUG_MODULE_MCAST,
      "===> rutMib_getDsMcastTciFromBridgeMeId, bridgeMeId=%d, "
      "type=%d, tci=%d, ret=%d\n",
      bridgeMeId, *typeP, *tciP, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getMcastAclAniVidListFromUniMeId
*  PURPOSE:   Look up the dynamic ACL list to find the list of ANI (multicast)
*             VLAN ID(s).
*  PARAMETERS:
*      uniOid - UNI OID.
*      uniMeId - UNI ME id.
*      uniVid - VID of upstream IGMP/MLD message from the given UNI,
*        OMCI_MCAST_UNIVID_UNSPEC means do not care.
*      findAllB - whether to find all VLAN IDs or just the first one.
*      vidListNum - pointer to the number of VLAN IDs found.
*      vidListP - pointer to the list of VLAN IDs found.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutMib_getMcastAclAniVidListFromUniMeId(UINT16 uniOid, UINT32 uniMeId,
  UINT16 uniVid, UBOOL8 findAllB, UINT32 *vidListNum, UINT16 *vidListP)
{
    MulticastOperationsProfileObject *mopObjP = NULL;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;
    OmciDaclVidList daclVidList = {0};

    ret = getMopFromUniMeId(uniOid, uniMeId, uniVid, &mopObjP);
    if (ret != CMSRET_SUCCESS)
    {
        *vidListNum = 0;
        return CMSRET_OBJECT_NOT_FOUND;
    }

    daclVidList.findAllB = findAllB;
    mibWrapper_traverseTableAttrEntryByOidMeId(OID(mopObjP), MEID(mopObjP),
      MDMOID_DYNAMIC_ACCESS_CONTROL_LIST_TABLE,
      NULL, collectDaclVidListFunc, &daclVidList);

    mibWrapper_checkAndFreeObj(mopObjP);

    *vidListNum = daclVidList.vidListMax;
    memcpy(vidListP, &daclVidList.vidList, sizeof(daclVidList.vidList));
    ret = (*vidListNum == 0) ? CMSRET_OBJECT_NOT_FOUND : CMSRET_SUCCESS;

    omciDebugPrint(OMCI_DEBUG_MODULE_MCAST,
      "===> rutMib_getMcastAclAniVidListFromUniMeId, "
      "vidListNum=%d, ret=%d\n",
      *vidListNum, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_getMcastAdmCtlData
*  PURPOSE:   Get OMCI ME information related to the multicast admission control.
*  PARAMETERS:
*      idP - pointer to IGMP/MLD data.
*      acP - pointer to multicast admission control related MIB data.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Caller should free returned objects in acP.
*****************************************************************************/
CmsRet rutMib_getMcastAdmCtlData(OmciIgmpMldData *idP, OmciMcastAdmCtl *acP)
{
    MulticastSubscriberConfigInfoObject *msciObjP = NULL;
    MulticastSubscriberMonitorObject *msmObjP = NULL;
    OmciMcastSbrIpv4Entry subsEntry = {0};
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;
    OmciMcastScratchPad pad = {0};

    ret = getMsciFromUniMeId(acP->uniOid, acP->uniMeId, &msciObjP);
    if (ret != CMSRET_SUCCESS)
    {
        goto out;
    }

    acP->msciObjP = msciObjP;
    acP->spInfo.entryNum = mibWrapper_getTableEntryNumByOidMeId(
      OID(msciObjP), MEID(msciObjP), MDMOID_MULTICAST_SERVICE_PACKAGE_TABLE);

    /* MSM meId = MSCI meId. */
    if (mibWrapper_getObjByOidMeId(MDMOID_MULTICAST_SUBSCRIBER_MONITOR,
      MEID(msciObjP), (void**)&msmObjP, NULL) == TRUE)
    {
        acP->msmObjP = msmObjP;
    }
    else
    {
        omciLog_notice("MSM oidMeId(%u,%u) not exist",
          MDMOID_MULTICAST_SUBSCRIBER_MONITOR, MEID(msciObjP));
    }

    if (omciDm_getMcastSbrInfo(acP->uniOid, acP->uniMeId,
      &(acP->subsInfo)) != TRUE)
    {
        omciLog_notice("omciDm_getMcastSbrInfo() failed, UNI oidMeId(%u,%u); "
          "proceeding with acP->subsInfo as passed in",
          acP->uniOid, acP->uniMeId);
    }

    memset(&pad, 0x0, sizeof(OmciMcastScratchPad));
    pad.uniOid = acP->uniOid;
    pad.uniMeId = acP->uniMeId;
    memcpy(&pad.igmpData, idP, sizeof(OmciIgmpMldData));

    /*
     * MulticastOperProfilePtr is ignored if a non-empty multicast
     * service package table attribute is present.
     */
    if (acP->spInfo.entryNum == 0)
    {
        ret = findMopAndMatchedDaclEntry(msciObjP->multicastOperProfilePtr,
          &pad);
    }
    else
    {
        mibWrapper_traverseTableAttrEntryByOidMeId(
          OID(msciObjP), MEID(msciObjP),
          MDMOID_MULTICAST_SERVICE_PACKAGE_TABLE,
          NULL, getMatchedSpMopDaclFunc, &pad);

        /* SUCCESS if MOP is found (DACL may not match). */
        ret = (pad.mopObjP != NULL) ?
          CMSRET_SUCCESS : CMSRET_OBJECT_NOT_FOUND;
    }

    if (ret == CMSRET_SUCCESS)
    {
        acP->mopObjP = pad.mopObjP;
        acP->daclMatch = pad.daclMatch;
        if (acP->daclMatch == TRUE)
        {
            memcpy(&acP->aclInfo, &pad.aclInfo,
              sizeof(OmciMcastAclIpv4EntryInfo));
        }

        setMcastIpv4SbrEntry(subsEntry, acP,
          idP->sourceIpAddress, idP->groupIpAddress,
          idP->clientIpAddress);

        acP->sbrExist = omciDm_isMcastSbrIpv4EntryExisted(acP->uniOid,
          acP->uniMeId, &subsEntry);
    }

out:
    /* SUCCESS if mopObjP & msciObjP exist. */
    ret = ((acP->mopObjP != NULL) && (acP->msciObjP != NULL)) ?
      CMSRET_SUCCESS : CMSRET_OBJECT_NOT_FOUND;

    omciDebugPrint(OMCI_DEBUG_MODULE_MCAST,
      "===> getMcastAdmCtlData, uniOid=%d, uniMeId=%d, grpAddr=0x%08x, "
      "clntAddr=0x%08x, isUniVidUnspec=%d, daclMatch=%d, sbrExist=%d, "
      "ret=%d\n",
      acP->uniOid, acP->uniMeId, idP->groupIpAddress,
      idP->clientIpAddress, pad.isUniVidUnspec, acP->daclMatch, acP->sbrExist,
      ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutMib_registerMcastInsightProbeCb
*  PURPOSE:   Register the OMCI Insight callback function.
*  PARAMETERS:
*      cbFuncP - pointer to the callback function.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void rutMib_registerMcastInsightProbeCb(OMCI_INSIGHT_PROBE_CALLBACK cbFuncP)
{
    omciInsightProbeCbFunc = cbFuncP;
}

/*****************************************************************************
*  FUNCTION:  rutMib_scanMcastMscimultiMopInsight
*  PURPOSE:   Scan all MSCI MEs for the case an MSCI with multiple
*             MulticastServicePackageTable entries pointing to different MOP
*             MEs. Not supported (ANI VLAN info not available). Generates
*             insight per misconfigured MSCI when probe callback is registered.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      Called from OMCI Insight scanner.
*****************************************************************************/
void rutMib_scanMcastMscimultiMopInsight(void)
{
    if (omciInsightProbeCbFunc == NULL)
    {
        return;
    }

    mibWrapper_traverseObj(MDMOID_MULTICAST_SUBSCRIBER_CONFIG_INFO, NULL,
      checkMsciMultiMopFunc, NULL);
}

/*****************************************************************************
*  FUNCTION:  dumpDynamicAcl
*  PURPOSE:   Dump the Dynamic ACL entry.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on continue, FALSE on stop.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 dumpDynamicAcl(void *objP, void *ctxP)
{
    DynamicAccessControlListTableObject *dacEntryP =
      (DynamicAccessControlListTableObject*)objP;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;
    UINT8 *buf = NULL;
    UINT32 bufSize = 0;
    UINT32 gemPortId, vid, srcIp, startAddr, endAddr, imputedBw;
    char srcIpStr[SYSUTL_IPV4_ADDR_LEN] = {0};
    char startAddrStr[SYSUTL_IPV4_ADDR_LEN] = {0};
    char endAddrStr[SYSUTL_IPV4_ADDR_LEN] = {0};
    UINT16 *countP = (UINT16*)ctxP;

    ret = omciUtl_hexStringToBinaryBuf
      ((char*)dacEntryP->dynamicAccessControlEntry, &buf, &bufSize);
    if ((ret == CMSRET_SUCCESS) && (bufSize == OMCI_MCAST_AC_SIZE))
    {
        gemPortId = getAccessControlField(buf, OMCI_MCAST_AC_GEM_PORT_ID);
        vid = getAccessControlField(buf, OMCI_MCAST_AC_VLAN_ID);
        srcIp = getAccessControlField(buf, OMCI_MCAST_AC_SRC_ADDR);
        startAddr = getAccessControlField(buf, OMCI_MCAST_AC_DST_START_ADDR);
        endAddr = getAccessControlField(buf, OMCI_MCAST_AC_DST_END_ADDR);
        imputedBw = getAccessControlField(buf, OMCI_MCAST_AC_BANDWIDTH);
        (*countP)++;

        /* Convert IPv4 address to dotted decimal notation. */
        omciIpv4NtoA(srcIp, srcIpStr, sizeof(srcIpStr));
        omciIpv4NtoA(startAddr, startAddrStr, sizeof(startAddrStr));
        omciIpv4NtoA(endAddr, endAddrStr, sizeof(endAddrStr));

        omciPrintf("G:%5u V:%4u S:%-15s G (S:%-15s E:%-15s) BW:%u\n",
          gemPortId, vid, srcIpStr, startAddrStr, endAddrStr, imputedBw);
    }
    omciMem_freeAndNullPtr(buf);
    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  dumpSpMopsDacl
*  PURPOSE:   Dump the multicast service package entry and associated
*             MOP(s) Dynamic ACL entries.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on continue, FALSE on stop.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 dumpSpMopsDacl(void *objP, void *ctxP)
{
    MulticastServicePackageTableObject *spEntryP =
      (MulticastServicePackageTableObject*)objP;
    UINT8 *buf = NULL;
    UINT32 bufSize = 0;
    UINT32 vidUni, maxGrp, maxBw, mopMeId;
    MulticastOperationsProfileObject *mopObjP = NULL;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    ret = omciUtl_hexStringToBinaryBuf
      ((char*)spEntryP->multicastServicePackageEntry, &buf, &bufSize);
    if ((ret == CMSRET_SUCCESS) && (bufSize == OMCI_MCAST_SP_SIZE))
    {
        vidUni = getMcastSvcPkgField(buf, OMCI_MCAST_SP_VIDUNI);
        maxGrp = getMcastSvcPkgField(buf, OMCI_MCAST_SP_MAXGRP);
        maxBw = getMcastSvcPkgField(buf, OMCI_MCAST_SP_MAXBW);
        mopMeId = getMcastSvcPkgField(buf, OMCI_MCAST_SP_MOP);

        omciPrintf("\nVIDUNI:%4u MAX-GRP:%5u MAX-BW:%10u MOP-MEID:%u\n",
          vidUni, maxGrp, maxBw, mopMeId);

        if (mibWrapper_getObjByOidMeId(MDMOID_MULTICAST_OPERATIONS_PROFILE,
          mopMeId, (void**)&mopObjP, NULL) == TRUE)
        {
            omciPrintf("MOP meId(%u) Dynamic ACL:\n", MEID(mopObjP));

            mibWrapper_traverseTableAttrEntryByOidMeId(OID(mopObjP),
              MEID(mopObjP), MDMOID_DYNAMIC_ACCESS_CONTROL_LIST_TABLE,
              NULL, dumpDynamicAcl, ctxP);

            mibWrapper_checkAndFreeObj(mopObjP);
        }
    }

    omciMem_freeAndNullPtr(buf);
    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  collectMopMeIdsFromSpFunc
*  PURPOSE:   Collect distinct MOP ME IDs from a MulticastServicePackageTable
*             entry (for insight: MSCI with multiple table entries pointing
*             to different MOPs).
*  PARAMETERS:
*      objP - pointer to MulticastServicePackageTableObject entry.
*      ctxP - pointer to OmciMscimultiMopCtx.
*  RETURNS:
*      TRUE to continue traversal.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 collectMopMeIdsFromSpFunc(void *objP, void *ctxP)
{
    MulticastServicePackageTableObject *spEntryP =
      (MulticastServicePackageTableObject*)objP;
    OmciMscimultiMopCtx *ctx = (OmciMscimultiMopCtx*)ctxP;
    UINT8 *buf = NULL;
    UINT32 bufSize = 0;
    UINT32 mopMeId;
    UINT16 i;
    CmsRet ret = CMSRET_SUCCESS;

    if (ctx->count >= MSCI_MOP_ID_LIST_MAX)
    {
        return TRUE;
    }

    ret = omciUtl_hexStringToBinaryBuf(
      (char*)spEntryP->multicastServicePackageEntry, &buf, &bufSize);
    if ((ret != CMSRET_SUCCESS) || (bufSize != OMCI_MCAST_SP_SIZE))
    {
        omciMem_freeAndNullPtr(buf);
        return TRUE;
    }

    mopMeId = getMcastSvcPkgField(buf, OMCI_MCAST_SP_MOP);
    omciMem_freeAndNullPtr(buf);

    for (i = 0; i < ctx->count; i++)
    {
        if (ctx->mopMeIds[i] == (UINT16)mopMeId)
        {
            return TRUE; /* Already present. */
        }
    }

    ctx->mopMeIds[ctx->count++] = (UINT16)mopMeId;
    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  rutMib_isMsciMultiMop
*  PURPOSE:   Check if an MSCI ME has multiple MulticastServicePackage table
*             entries pointing to different MOP MEs (unsupported).
*  PARAMETERS:
*      msciMeId - MSCI ME id.
*      firstMopP - optional pointer to store the first MOP ME id found.
*      secondMopP - optional pointer to store the second MOP ME id found.
*  RETURNS:
*      UBOOL8 - TRUE if multiple distinct MOP MEs found, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 rutMib_isMsciMultiMop(UINT16 msciMeId, UINT16 *firstMopP,
  UINT16 *secondMopP)
{
    OmciMscimultiMopCtx ctx = {0};
    UINT16 spEntryNum;

    spEntryNum = mibWrapper_getTableEntryNumByOidMeId(
      MDMOID_MULTICAST_SUBSCRIBER_CONFIG_INFO, msciMeId,
      MDMOID_MULTICAST_SERVICE_PACKAGE_TABLE);

    if (spEntryNum <= 1)
    {
        return FALSE;
    }

    mibWrapper_traverseTableAttrEntryByOidMeId(
      MDMOID_MULTICAST_SUBSCRIBER_CONFIG_INFO, msciMeId,
      MDMOID_MULTICAST_SERVICE_PACKAGE_TABLE,
      NULL, collectMopMeIdsFromSpFunc, &ctx);

    if (ctx.count > 1)
    {
        if (firstMopP != NULL)
        {
            *firstMopP = ctx.mopMeIds[0];
        }
        if (secondMopP != NULL)
        {
            *secondMopP = ctx.mopMeIds[1];
        }
        return TRUE;
    }

    return FALSE;
}

/*****************************************************************************
*  FUNCTION:  checkMsciMultiMopFunc
*  PURPOSE:   Check one MSCI ME for the case multiple MulticastServicePackage
*             table entries pointing to different MOP MEs (unsupported, as
*             ANI VLAN information not available).
*  PARAMETERS:
*      objP - pointer to MulticastSubscriberConfigInfoObject.
*      ctxP - unused.
*  RETURNS:
*      TRUE to continue traversal.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 checkMsciMultiMopFunc(void *objP, void *ctxP __attribute__((unused)))
{
    MulticastSubscriberConfigInfoObject *msciObjP =
      (MulticastSubscriberConfigInfoObject*)objP;

    if (omciInsightProbeCbFunc == NULL)
    {
        return TRUE;
    }

    if (rutMib_isMsciMultiMop(MEID(msciObjP), NULL, NULL) == TRUE)
    {
        OmciObjKey rObjKey = {0};

        setOidMeIdKey(rObjKey, OID(msciObjP), MEID(msciObjP));
        omciInsightProbeCbFunc(&rObjKey, OMCI_ISSUE_MSCIMULTIMOP, NULL);
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  mcastDebugDumpMcastAcl
*  PURPOSE:   Dump dynamic ACL in user-friendly format.
*  PARAMETERS:
*      uniOid - UNI OID.
*      uniMeId - UNI ME id.
*      uniVid - VID of upstream IGMP/MLD message from the given UNI,
*        OMCI_MCAST_UNIVID_UNSPEC means do not care.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void mcastDebugDumpMcastAcl(UINT16 uniOid, UINT32 uniMeId, UINT16 uniVid)
{
    MulticastOperationsProfileObject *mopObjP = NULL;
    MulticastSubscriberConfigInfoObject *msciObjP = NULL;
    UBOOL8 mopFound = FALSE;
    UBOOL8 msciFound = FALSE;
    UINT16 aclNumMop = 0;
    UINT16 aclNumMsp = 0;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    /*
     * First check MSCI ME configurations that use MulticastOperProfilePtr
     * instead of MulticastServicePackageTable.
     */
    ret = getMopFromUniMeId(uniOid, uniMeId, uniVid, &mopObjP);
    if (ret == CMSRET_SUCCESS)
    {
        mopFound = TRUE;

        omciPrintf("\nMOP meId(%u) Dynamic ACL:\n", MEID(mopObjP));

        mibWrapper_traverseTableAttrEntryByOidMeId(
          OID(mopObjP), MEID(mopObjP),
          MDMOID_DYNAMIC_ACCESS_CONTROL_LIST_TABLE,
          NULL, dumpDynamicAcl, &aclNumMop);

        mibWrapper_checkAndFreeObj(mopObjP);
    }

    /*
     * Next check MSCI ME configurations that use
     * MulticastServicePackageTable.
     */
    ret = getMsciFromUniMeId(uniOid, uniMeId, &msciObjP);
    if (ret == CMSRET_SUCCESS)
    {
        msciFound = TRUE;

        omciPrintf("\nMSCI meId(%u):\n", MEID(msciObjP));

        mibWrapper_traverseTableAttrEntryByOidMeId(
          OID(msciObjP), MEID(msciObjP),
          MDMOID_MULTICAST_SERVICE_PACKAGE_TABLE,
          NULL, dumpSpMopsDacl, &aclNumMsp);

        mibWrapper_checkAndFreeObj(msciObjP);
    }

    /*
     * OMCI Insight:
     * A UNI is linked with MSCI, but not with MOP.
     */
    if ((omciInsightProbeCbFunc != NULL) && (msciFound == TRUE) &&
      (mopFound == FALSE))
    {
        OmciObjKey rObjKey = {0};
        OmciIssueData issueData = {0};

        setOidMeIdKey(rObjKey, uniOid, uniMeId);
        setOidMeIdKey(issueData.linkedMe, MDMOID_MULTICAST_OPERATIONS_PROFILE,
          (UINT16)OMCI_DONT_CARE);
        omciInsightProbeCbFunc(&rObjKey, OMCI_ISSUE_UNLINKEDME, &issueData);
    }

    /*
     * OMCI Insight:
     * A UNI is linked with MSCI and MOP, but DACL table is empty.
     */
    if ((omciInsightProbeCbFunc != NULL) && (mopFound == TRUE) &&
      (msciFound == TRUE) && (aclNumMop == 0) && (aclNumMsp == 0))
    {
        OmciObjKey rObjKey = {0};

        setOidMeIdKey(rObjKey, uniOid, uniMeId);
        omciInsightProbeCbFunc(&rObjKey, OMCI_ISSUE_EMPTYMACL, NULL);
    }
}

/*****************************************************************************
*  FUNCTION:  omciDebug_dumpMcastInfo
*  PURPOSE:   Multicast debug function.
*  PARAMETERS:
*      uniOid - UNI oid.
*      uniMeId - UNI ME id.
*      bridgeId - MAC bridge id.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciDebug_dumpMcastInfo(UINT16 uniOid, UINT16 uniMeId, UINT32 bridgeId)
{
    UINT32 rate = 0;
    UINT8 type = 0;
    UINT16 tci = 0;
    UINT16 vidList[MCAST_VID_LIST_MAX] = {0};
    UINT32 vidListNum = 0;
    char *igmpUsTagTypeName[] = OmciIgmpUsTagCtlName;
    char *mcastDsTagTypeName[] = OmciMcastDsTagCtlName;
    UINT32 igmpUsTagTypeNameSz =
      sizeof(igmpUsTagTypeName) / sizeof(igmpUsTagTypeName[0]);
    UINT32 mcastDsTagTypeNameSz =
      sizeof(mcastDsTagTypeName) / sizeof(mcastDsTagTypeName[0]);

    CmsRet ret = CMSRET_SUCCESS;

    omciPrintf("-----------------------------------------------------\n");
    omciPrintf("Multicast debug info: \n");
    omciPrintf("<uniOid=%d, uniMeId=%d, bridgeId=%d>\n\n",
      uniOid, uniMeId, bridgeId);

    ret = rutMib_getUsMcastTciFromUniMeId(uniOid, uniMeId,
      OMCI_MCAST_UNIVID_UNSPEC, &type, &tci);
    if (ret == CMSRET_SUCCESS)
    {
        omciPrintf("UsIgmpTci:                type=%d(%s), tci=0x%x\n",
          type, (type < igmpUsTagTypeNameSz) ?
          igmpUsTagTypeName[type] : "?", tci);
    }
    else
    {
        omciPrintf("UsIgmpTci:                n/a\n");
    }

    ret = rutMib_getDsMcastTciFromBridgeMeId(bridgeId, &type, &tci);
    if (ret == CMSRET_SUCCESS)
    {
        omciPrintf("DsIgmpMcastTci:           type=%d(%s), tci=0x%x\n",
          type, (type < mcastDsTagTypeNameSz) ?
          mcastDsTagTypeName[type] : "?", tci);
    }
    else
    {
        omciPrintf("DsMcastTci:               n/a\n");
    }

    ret = rutMib_getIgmpRateLimitFromUniMeId(uniOid, uniMeId,
      OMCI_MCAST_UNIVID_UNSPEC, &rate);
    if (ret == CMSRET_SUCCESS)
    {
        omciPrintf("IgmpRateLimit:            %d\n", rate);
    }
    else
    {
        omciPrintf("IgmpRateLimit:            n/a\n");
    }

    ret = rutMib_getMcastAclAniVidListFromUniMeId(uniOid, uniMeId,
      OMCI_MCAST_UNIVID_UNSPEC, TRUE, &vidListNum, &vidList[0]);
    if (ret == CMSRET_SUCCESS)
    {
        omciPrintf("McastAclAniVidList:       num=%d, %d, %d, ...\n",
          vidListNum, vidList[0], vidList[1]);
    }
    else
    {
        omciPrintf("McastAclAniVidList:       n/a\n");
    }
    omciPrintf("-----------------------------------------------------\n");
}

/*****************************************************************************
*  FUNCTION:  printSingleMcastSbrIpv4Entry
*  PURPOSE:   Print a single multicast subscriber IPv4 active group entry.
*  PARAMETERS:
*      entryP - pointer to the entry.
*      ctxP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void printSingleMcastSbrIpv4Entry(OmciMcastSbrIpv4Entry *entryP,
  void *ctxP __attribute__((unused)))
{
    char srcIpStr[SYSUTL_IPV4_ADDR_LEN] = {0};
    char grpIpStr[SYSUTL_IPV4_ADDR_LEN] = {0};
    char clientIpStr[SYSUTL_IPV4_ADDR_LEN] = {0};

    /* Convert IPv4 address to dotted decimal notation. */
    omciIpv4NtoA(entryP->srcIpAddr, srcIpStr, sizeof(srcIpStr));
    omciIpv4NtoA(entryP->grpIpAddr, grpIpStr, sizeof(grpIpStr));
    omciIpv4NtoA(entryP->clientIpAddr, clientIpStr, sizeof(clientIpStr));

    omciPrintf("        V:%-4u S:%-15s G:%-15s C:%-15s BW:%-8u JoinedTime:%-8u\n",
      entryP->tci, srcIpStr, grpIpStr, clientIpStr,
      entryP->imputedBw, entryP->joinedTime);
}

/*****************************************************************************
*  FUNCTION:  dumpSingleUniMcastInfo
*  PURPOSE:   Dump the multicast configuration on a single UNI port.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE to continue.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 dumpSingleUniMcastInfo(void *objP, void *ctxP __attribute__((unused)))
{
    OmciGenObject *genObjP = (OmciGenObject*)objP;
    UINT16 uniOid = genObjP->_oid;
    UINT32 uniMeId = MEID(genObjP);
    UINT32 bridgeId = 0;
    CmsRet ret = CMSRET_OBJECT_NOT_FOUND;

    ret = mibUtil_getBridgeOidMeIdFromUniMeId(uniOid, uniMeId, NULL, &bridgeId);
    if (ret != CMSRET_SUCCESS)
    {
        /* Not an error as the UNI may not have been provisioned. */
        omciLog_debug("getBridgeOidMeIdFromUniMeId() failed, "
          "UNI oidMeId(%u,%u)", uniOid, uniMeId);
    }
    else
    {
        omciDebug_dumpMcastInfo(uniOid, uniMeId, bridgeId);
        mcastDebugDumpMcastAcl(uniOid, uniMeId, OMCI_MCAST_UNIVID_UNSPEC);

        omciPrintf("-----------------------------------------------------\n");
        omciPrintf("Multicast subscriber entries\n");
        omciDm_traverseMcastSbrIpv4List(uniOid, uniMeId,
          printSingleMcastSbrIpv4Entry, NULL);
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  omciDebug_dumpMcastInfoAll
*  PURPOSE:   Dump multicast configuration.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciDebug_dumpMcastInfoAll(void)
{
    omciPrintf("\n=========================================================\n");
    omciPrintf("Multicast configuration:\n\n");

    mibWrapper_traverseObj(MDMOID_PPTP_ETHERNET_UNI, NULL,
      dumpSingleUniMcastInfo, NULL);
    mibWrapper_traverseObj(MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT, NULL,
      dumpSingleUniMcastInfo, NULL);

    omciPrintf("=========================================================\n\n");

    omciDm_dumpUniMcastList();

    omciPrintf("=========================================================\n\n");
}
