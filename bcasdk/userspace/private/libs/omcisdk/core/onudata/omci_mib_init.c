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
*      ONU hardware inventory and OMCI default MIB initialization.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omciobj_defs.h"
#include "owsvc_api.h"
#include "me_handlers.h"
#include "omci_mib_init.h"
#include "omci_dm_res.h"
#include "omcicfg_defs.h"


/* OMCI-managed voice configuration is currently not supported in BDK. */
#if defined(BRCM_BDK_BUILD)
#undef DMP_X_ITU_ORG_VOICE_1
#endif /* BRCM_BDK_BUILD */


/* ---- Private Constants and Types --------------------------------------- */

#define SWIMAGE_VER_HEX_LEN (OMCI_SWIMAGE_VER_LEN * 2)

/* Traffic scheduler config info. */
typedef struct
{
    UINT16 meId;
    UINT16 policy;
} UsTsInfo;

typedef struct
{
    /* Total number of slots for ETH ports. */
    UINT8 numOfEthUniSlots;
    /* Number of ETH ports. */
    UINT32 ethUniNumHw;
    /*
     * Array of actual physical ETH UNI ports, index is 0-based ETH port
     * OAM index. "PPTP_ETH_UNI as VEIP" not included.
     */
    OmciInvEthPortInfo ethPortInfo[OMCI_PHY_ETH_PORT_MAX];
} OmciEthUniInv;

typedef struct
{
    /* Number of POTS UNI ports. */
    UINT32 potsUniNumHw;
    /*
     * Array of actual physical POTS UNI ports, index is 0-based POTS port
     * OAM index.
     */
    OmciInvPotsPortInfo potsInfo[OMCI_PHY_POTS_PORT_MAX];
} OmciPotsUniInv;

typedef struct
{
    /* Number of PON ANI ports. */
    UINT32 ponAniNumHw;
    /* Array of actual physical PON ANI ports, index is 0-based. */
    OmciInvAniPortInfo aniInfo[OMCI_PHY_GPON_PORT_MAX];
} OmciPonAniInv;

#ifdef OMCIWA_REPORT_TOTAL_QUEUES_AND_SCHEDS_IN_ONU2G
typedef struct
{
    UINT32 totalPqNum;
    UINT32 totalTsNum;
} Onu2GCircuitPackCountCtx;
#endif /* OMCIWA_REPORT_TOTAL_QUEUES_AND_SCHEDS_IN_ONU2G */


/* ---- Macro API definitions --------------------------------------------- */

#define OMCI_FIRST_ETH_PQ_MEID (((omciCfg_get(eth, gbeSlotId) & 0xFF) << 8) + 1)
#define CARD_HOLDER_ME_ID(s) ((0x01 << 8) + s)

#define omciGetTcontIdxFromMeId omciInv_getTcontIdxFromMeId
#define addDefaultGenObject(_n, _o, _m, _f) \
  mibInit_addDefaultGenObject(_n, _o, _m, _f)

#define isUniQueueExisted(altUniQueueMap, prio) \
  (((altUniQueueMap == 0) || (altUniQueueMap & (1 << prio))) ? \
  TRUE : FALSE)

#define setDsQOmciDevOffset(o) {firstDsQOmciDevOffset = o;}
#define getDsQOmciDevOffset() firstDsQOmciDevOffset

#define ethPortIdx2Num(idx) (idx + 1)
#define potsPortNum2Idx(num) (num - 1)

#define getEthUniUnitTypeBySlotId(slotId) \
  ((slotId == omciCfg_get(eth, feSlotId)) ? OMCI_CPTYPE_10_100_BT : \
  ((slotId == omciCfg_get(eth, xgeSlotId)) ? OMCI_CPTYPE_10G_ETH : \
  OMCI_CPTYPE_10_100_1000_BT))

#define getEthUniSlotIdByPortIdx(portIdx) \
  ((ethUniInv.ethPortInfo[portIdx].exist == TRUE) ? \
   ethUniInv.ethPortInfo[portIdx].slotId : RESERVED_SLOTID)

#define setEthPortMeInfo(portIdx, o, m) \
{ \
    ethUniInv.ethPortInfo[portIdx].oid = o; \
    ethUniInv.ethPortInfo[portIdx].meId = m; \
}

#define setEthPortType(portIdx, slotIdx, unitTypeM, phyTypeM, portTypeM) \
{ \
    ethUniInv.ethPortInfo[portIdx].exist = TRUE; \
    ethUniInv.ethPortInfo[portIdx].slotId = slotIdx; \
    ethUniInv.ethPortInfo[portIdx].unitType = unitTypeM; \
    ethUniInv.ethPortInfo[portIdx].phyType = phyTypeM; \
    ethUniInv.ethPortInfo[portIdx].portType = portTypeM; \
}

#define setEthPortName(portIdx, name) \
{ \
    memset(ethUniInv.ethPortInfo[portIdx].ifName, 0, OMCI_IFNAME_LEN); \
    snprintf(ethUniInv.ethPortInfo[portIdx].ifName, OMCI_IFNAME_LEN, \
      "%s", name); \
}

#define omciInv_initPotsPortInfo() \
{ \
    memset(&potsUniInv, 0x0, sizeof(OmciPotsUniInv)); \
    potsUniInv.potsUniNumHw = omciCfg_get(voice, numOfPotsPorts); \
}

#define omciInv_initPonAniInfo() \
{ \
    memset(&ponAniInv, 0x0, sizeof(OmciPonAniInv)); \
    ponAniInv.ponAniNumHw = 1; \
}

#define setPotsPortMeInfo(portIdx, slotIdx, o, m) \
{ \
    potsUniInv.potsInfo[portIdx].exist = TRUE; \
    potsUniInv.potsInfo[portIdx].slotId = slotIdx; \
    potsUniInv.potsInfo[portIdx].oid = o; \
    potsUniInv.potsInfo[portIdx].meId = m; \
}

#define setPonPortMeInfo(portIdx, slotIdx, o, m) \
{ \
    ponAniInv.aniInfo[portIdx].exist = TRUE; \
    ponAniInv.aniInfo[portIdx].slotId = slotIdx; \
    ponAniInv.aniInfo[portIdx].oid = o; \
    ponAniInv.aniInfo[portIdx].meId = m; \
}

#define getEthUniPortType(portIdx) \
  ((ethUniInv.ethPortInfo[portIdx].exist == TRUE) ? \
  ethUniInv.ethPortInfo[portIdx].portType : OMCI_ETH_PORT_TYPE_NONE);

#define getQidPrioMapScheme() (miscSysCfg.qidPrioMapScheme)

/*
 * Do not report voice MEs when the voice function is not OMCI-managed,
 * some OLT implementations may provision the voice service if the ONU
 * reports voice related MEs in the default OMCI MIB.
 * A more complete approach is to also have the option of reporting voice
 * MEs when the voice function is not OMCI-managed, and let the OLT/ACS to
 * decide on the management protocol. This can be added when there is such
 * a use case.
 */
#define isVoiceOmciManaged() (miscSysCfg.isvoiceOmciManaged)
#define getSrInd() (miscSysCfg.srInd)
#define getLatestRestartReason() (miscSysCfg.rebootReason)
#define getTotalEthUniNum() \
  ((UINT32)omciCfg_get(eth, numOfEthPorts) + \
   (UINT32)omciCfg_get(eth, numOfXtmUniPorts))
#define getTotalVeipMeInstNum() \
  ((UINT32)getTrueVeipMeInstNum() + \
   (UINT32)omciCfg_get(eth, numOfVeipDummyPorts))

#define setFirstMeId(phy, meId) \
{ \
    if (firstUniMeId[phy] < 0) \
    { \
        firstUniMeId[phy] = meId; \
    } \
}

#define resetFirstMeId() memset(&firstUniMeId, -1, sizeof(firstUniMeId))

#define retOnErr(name, meInst, ret) \
  if (ret != CMSRET_SUCCESS) \
  { \
      omciLog_error("name=%s, meInst=%d, ret=%d", name, meInst, ret); \
      return ret; \
  }

#define gotoOutOnErr(name, meInst, ret) \
  if (ret != CMSRET_SUCCESS) \
  { \
      omciLog_error("name=%s, meInst=%d, ret=%d", name, meInst, ret); \
      goto out; \
  }

#define gotoOutOnErr0(ret) \
  if (ret != CMSRET_SUCCESS) \
  { \
      omciLog_error("ret=%d", ret); \
      goto out; \
  }


/* ---- Private Function Prototypes --------------------------------------- */

static UBOOL8 deleteMesByOid(UINT16 oid, void *ctxP);
static UBOOL8 toBypassDevInfo(UINT16 oid, char *paramNameP);

#if defined(ENABLE_ME_DYNA_POWER_MGMT)
static CmsRet addDefaultPowerMgmtObj(void);
#endif /* ENABLE_ME_DYNA_POWER_MGMT */

static UINT32 getTrafficSchedulerPolicy(UINT32 tcontIdx, UINT32 tsIdx,
  UINT32 tsMax);
static void clearEthPortInfo(void);
static void setEthRgPortMeInfo(UINT16 oid, UINT16 meId);
static UINT8 assignEthUniSlotId(OmciCircuitPackType unitType);
static UINT32 getEthUniPortNumBySlotId(UINT8 slotId);
static UINT32 assignPptpEthUniMeId(UINT32 portIdx);
static CmsRet addSingleIpHostObj(UINT32 meId);
#ifdef SUPPORT_IPV6
static CmsRet addSingleIpv6HostObj(UINT32 meId);
#endif /* SUPPORT_IPV6 */
static UBOOL8 updateSingleTcontObj(void *objP, void *dataP);
static UBOOL8 updateSingleEthUniObj(void *objP, void *dataP);
static UBOOL8 updateSingleUniGObj(void *objP, void *dataP);
static UBOOL8 updateSingleAniGObj(void *objP, void *dataP);
static UBOOL8 updateSingleOnuGObj(void *objP, void *dataP);
static UBOOL8 updateSingleCircuitPackObj(void *objP, void *dataP);
#ifdef OMCIWA_REPORT_TOTAL_QUEUES_AND_SCHEDS_IN_ONU2G
static UBOOL8 sumCircuitPackQueuesAndScheds(void *objP, void *ctxP);
#endif /* OMCIWA_REPORT_TOTAL_QUEUES_AND_SCHEDS_IN_ONU2G */
#ifdef ENABLE_ME_8021X_PORT_AUTH
static CmsRet addDefaultDot1XPortExtPkgObj(UINT32 meId);
static UBOOL8 updateSingleDot1XPortExtPkgObj(void *objP, void *dataP);
#endif /* ENABLE_ME_8021X_PORT_AUTH */


/* ---- Private Variables ------------------------------------------------- */

/* Input system config data for the default ONU OMCI MIB instantiation. */
static OmciInitSysCfg miscSysCfg;
/* T-CONT policy buffer converted from omciSys.tcontPolicies. */
static UINT8 *tcontPoliciesBufP = NULL;

/* ONU hardware inventory info. */
static OmciEthUniInv ethUniInv;
static OmciPotsUniInv potsUniInv;
static OmciPonAniInv ponAniInv;

static DefaultObjDef defaultObjs[] =
{
    {"OnuG", MDMOID_ONU_G, 1, 0},
    {"Onu2G", MDMOID_ONU2_G, 1, 0},
    {"Onu3G", MDMOID_ONU3_G, 1, 0},
    {"OnuData", MDMOID_ONU_DATA, 1, 0},
    {"OnuMfgData", MDMOID_ONU_MFG_DATA, 1, 0},
    {"OnuTimeConfiguration", MDMOID_ONU_TIME_CONFIGURATION, 1, 0},
    {"RemoteDebug", MDMOID_ONU_REMOTE_DEBUG, 1, 0},
#if defined(ENABLE_ME_POWER_SHEDDING)
    {"PowerShedding", MDMOID_POWER_SHEDDING, 1, 0},
#endif /* ENABLE_ME_POWER_SHEDDING */
    {"OltG", MDMOID_OLT_G, 1, 0},
    {"Omci", MDMOID_OMCI, 1, 0},
#if defined(ENABLE_ME_ESC)
    {"ESCObject", MDMOID_ESC, 1, 0}
#endif /* ENABLE_ME_ESC */
};

static UINT32 defaultObjsSize = sizeof(defaultObjs) / sizeof(DefaultObjDef);

static UINT16 usPQSizeDefault = 0;

static UINT32 gEthUniInst = 1;

static SINT32 firstUniMeId[OMCI_PHY_MAX];

/*
 * OMCISDK derives the downstream queue id on a UNI using the OMCI ME ID of
 * the first OMCI queue on that UNI as the base. In some cases, the first
 * OMCI queue may be mapped to device queue id x (non-zero) instead of 0.
 * Record the offset x here.
 */
static SINT32 firstDsQOmciDevOffset = -1;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  omciInv_getTcontIdxFromMeId
*  PURPOSE:   Get the T-CONT index based on the OMCI ME id.
*  PARAMETERS:
*      tcontMeId - T-CONT ME id.
*  RETURNS:
*      T-CONT index (0-based).
*  NOTES:
*      None.
*****************************************************************************/
UINT16 omciInv_getTcontIdxFromMeId(UINT16 tcontMeId)
{
    if (tcontMeId < (UINT16)omciCfg_get(ani, tcontMeId))
    {
        omciLog_error("Invalid tcontMeId %d, min %d",
          tcontMeId, omciCfg_get(ani, tcontMeId));
        return 0;
    }

    return (tcontMeId - (UINT16)omciCfg_get(ani, tcontMeId));
}

/*****************************************************************************
*  FUNCTION:  omciInv_initOnuInvData
*  PURPOSE:   Initialize ONU hardware inventory data.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciInv_initOnuInvData(void)
{
    omciInv_initEthPortInfo();
    omciInv_initPotsPortInfo();
    omciInv_initPonAniInfo();
}

/*****************************************************************************
*  FUNCTION:  clearEthPortInfo
*  PURPOSE:   Clear Ethernet port inventory information.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void clearEthPortInfo(void)
{
    UINT32 portIdx;

    ethUniInv.ethUniNumHw = 0;
    ethUniInv.numOfEthUniSlots = 0;

    for (portIdx = 0; portIdx < OMCI_PHY_ETH_PORT_MAX; portIdx++)
    {
        ethUniInv.ethPortInfo[portIdx].exist = FALSE;
        ethUniInv.ethPortInfo[portIdx].unitType = OMCI_CPTYPE_10_100_1000_BT;
        ethUniInv.ethPortInfo[portIdx].phyType = OMCI_PHY_UNI_ETH;
        ethUniInv.ethPortInfo[portIdx].portType = OMCI_ETH_PORT_TYPE_ONT;
        ethUniInv.ethPortInfo[portIdx].oid = 0;
        ethUniInv.ethPortInfo[portIdx].meId = 0;
    }
}

/*****************************************************************************
*  FUNCTION:  getEthUniMaxQSize
*  PURPOSE:   Get max queue size for a given PPTP ETH UNI ME instance.
*  PARAMETERS:
*      meId - OMCI ME id.
*  RETURNS:
*      Maximum queue size.
*  NOTES:
*      None.
*****************************************************************************/
static UINT32 getEthUniMaxQSize(UINT32 meId)
{
    UINT32 maxQSize = 0;
    UINT32 portIdx;
    OmciInvEthPortInfo portInfo = {0};

    portIdx = omciInv_getEthPortOamIdxFromEthVeipMeId(meId, FALSE);
    if (omciInv_getEthPortInfo(portIdx, &portInfo) == TRUE)
    {
        maxQSize = owpal_tm_getQueueDefaultSize(portInfo.unitType);
    }
    else
    {
        omciLog_notice("No matching OMCI UNI port for "
          "meId %u, portIdx %u", meId, portIdx);
        maxQSize = owpal_tm_getQueueDefaultSize(
          OMCI_CPTYPE_10_100_1000_BT);
    }

    return maxQSize;
}

/*****************************************************************************
*  FUNCTION:  getVeipMaxQSize
*  PURPOSE:   Get max queue size for a given VEIP ME instance.
*  PARAMETERS:
*      meId - OMCI ME id.
*  RETURNS:
*      Maximum queue size.
*  NOTES:
*      None.
*****************************************************************************/
static UINT32 getVeipMaxQSize(UINT32 meId)
{
    UINT32 maxQSize = 0;
    UINT32 portIdx;
    OmciInvEthPortInfo portInfo = {0};

    if (omciCfg_isDummyVeipMeInst(meId) != TRUE)
    {
        /* In case of VEIP, find the first associated ETH UNI. */
        portIdx = omciInv_getEthPortOamIdxFromEthVeipMeId(meId,
          FALSE);
        if (omciInv_getEthPortInfo(portIdx, &portInfo) == TRUE)
        {
            maxQSize = owpal_tm_getQueueDefaultSize(portInfo.unitType);
        }
        else
        {
            omciLog_notice("No matching OMCI UNI port for "
              "meId %u, portIdx %u", meId, portIdx);
            maxQSize = owpal_tm_getQueueDefaultSize(
              OMCI_CPTYPE_10_100_1000_BT);
        }
    }
    else
    {
        maxQSize = owpal_tm_getQueueDefaultSize(
          OMCI_CPTYPE_10_100_1000_BT);
    }

    return maxQSize;
}

/*****************************************************************************
*  FUNCTION:  setEthRgPortMeInfo
*  PURPOSE:   Set Ethernet RG port ME information.
*  PARAMETERS:
*      oid - object id.
*      meId - OMCI ME id.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void setEthRgPortMeInfo(UINT16 oid, UINT16 meId)
{
    UINT32 portIdx;

    for (portIdx = 0; portIdx < OMCI_PHY_ETH_PORT_MAX; portIdx++)
    {
        if (ethUniInv.ethPortInfo[portIdx].portType == OMCI_ETH_PORT_TYPE_RG)
        {
            ethUniInv.ethPortInfo[portIdx].oid = oid;
            ethUniInv.ethPortInfo[portIdx].meId = meId;
        }
    }
}

/*****************************************************************************
*  FUNCTION:  getTrueVeipMeInstNum
*  PURPOSE:   Get number of true VEIP ME instances to be instantiated
*             in the OMCI MIB.
*  PARAMETERS:
*      None.
*  RETURNS:
*      Number of VEIP ME instances.
*  NOTES:
*      None.
*****************************************************************************/
static UINT32 getTrueVeipMeInstNum(void)
{
    UINT32 numOfInstances = omciCfg_get(eth, numOfVeipPorts);

    /* Subtract by 1 if PPTP_ETH_UNI as VEIP. */
    if ((numOfInstances >= 1) && (omciCfg_get(eth, veipPptpUni0) > 0))
    {
        numOfInstances--;
    }

    return numOfInstances;
}

/*****************************************************************************
*  FUNCTION:  assignEthUniSlotId
*  PURPOSE:   Assign a slot id for the given ETH UNI interface type.
*  PARAMETERS:
*      unitType - interface type.
*  RETURNS:
*      Assigned slot id.
*  NOTES:
*      The FE circuit pack is defined just for the compatibility with some
*      legacy OLT implementations. A typical slot configuration for ETH ports
*      is either GE only, or GE + XGE.
*      2.5G ETH ports typically do not have a dedicated slot id. They share
*      the GE slot id when present, falling back to FE or XGE in that order.
*****************************************************************************/
static UINT8 assignEthUniSlotId(OmciCircuitPackType unitType)
{
    UINT32 slotId = RESERVED_SLOTID;

    if (isCircuitPackTypeEth(unitType) != TRUE)
    {
        omciLog_error("Invalid unittype %d", unitType);
        return slotId;
    }

    if (ethUniInv.numOfEthUniSlots == 1)
    {
        slotId = (omciCfg_get(eth, feSlotId) != RESERVED_SLOTID) ?
          omciCfg_get(eth, feSlotId) :
          ((omciCfg_get(eth, xgeSlotId) != RESERVED_SLOTID) ?
          omciCfg_get(eth, xgeSlotId) : omciCfg_get(eth, gbeSlotId));
    }
    else if (ethUniInv.numOfEthUniSlots == 2 || ethUniInv.numOfEthUniSlots == 3)
    {
        if (unitType == OMCI_CPTYPE_10_100_BT)
        {
            slotId = (omciCfg_get(eth, feSlotId) != RESERVED_SLOTID) ?
              omciCfg_get(eth, feSlotId) : omciCfg_get(eth, gbeSlotId);
        }
        else if (unitType == OMCI_CPTYPE_10_100_1000_BT)
        {
            slotId = omciCfg_get(eth, gbeSlotId);
        }
        else if (unitType == OMCI_CPTYPE_10G_ETH)
        {
            slotId = (omciCfg_get(eth, xgeSlotId) != RESERVED_SLOTID) ?
              omciCfg_get(eth, xgeSlotId) : omciCfg_get(eth, gbeSlotId);
        }
        else if (unitType == OMCI_CPTYPE_2P5G_ETH)
        {
            slotId = (omciCfg_get(eth, gbeSlotId) != RESERVED_SLOTID) ?
              omciCfg_get(eth, gbeSlotId) :
              ((omciCfg_get(eth, feSlotId) != RESERVED_SLOTID) ?
              omciCfg_get(eth, feSlotId) : omciCfg_get(eth, xgeSlotId));
        }
    }
    else
    {
        omciLog_error("Unexpected numOfEthUniSlots %d for type %d",
          ethUniInv.numOfEthUniSlots, unitType);
    }

    if (slotId == RESERVED_SLOTID)
    {
        omciLog_error("Invalid slotId %d for type %d", slotId, unitType);
    }

    return slotId;
}

/*****************************************************************************
*  FUNCTION:  getEthUniPortNumBySlotId
*  PURPOSE:   Get number of ETH ports on the given slot id. In HGU case,
*             include the PPTP_ETH_UNI as VEIP.
*  PARAMETERS:
*      slotId - slot id.
*  RETURNS:
*      Number of ETH ports.
*  NOTES:
*      None.
*****************************************************************************/
static UINT32 getEthUniPortNumBySlotId(UINT8 slotId)
{
    UINT32 numOfPorts = 0;
    UINT32 portIdx;
    UINT32 portType;

    for (portIdx = 0; portIdx < OMCI_PHY_ETH_PORT_MAX; portIdx++)
    {
        /* Do not include ETH port that is member of RG bridge. */
        portType = getEthUniPortType(portIdx);
        if ((portType != OMCI_ETH_PORT_TYPE_RG) &&
          (portType != OMCI_ETH_PORT_TYPE_NONE))
        {
            if (ethUniInv.ethPortInfo[portIdx].slotId == slotId)
            {
                numOfPorts++;
            }
        }
    }

    if (omciCfg_get(eth, veipPptpUni0) > 0)
    {
        if (GetUniMeSlotId(omciCfg_get(eth, veipMeId1)) == slotId)
        {
            numOfPorts++;
        }
    }

    return numOfPorts;
}

/*****************************************************************************
*  FUNCTION:  omciInv_initEthPortInfo
*  PURPOSE:   Initialize Ethernet port information based on hardware inventory.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciInv_initEthPortInfo(void)
{
    OmciEthPortType portType = OMCI_ETH_PORT_TYPE_ONT;
    UINT32 port;
    UINT32 typesAll;
    OmciCircuitPackType unitType = OMCI_CPTYPE_10_100_1000_BT;
    OmciEthUniPhyType phyType = OMCI_PHY_UNI_ETH;
    UINT8 slotId;

    clearEthPortInfo();

    ethUniInv.ethUniNumHw = getTotalEthUniNum();

    ethUniInv.numOfEthUniSlots = 0;
    if (omciCfg_get(eth, feSlotId) != RESERVED_SLOTID)
    {
        ethUniInv.numOfEthUniSlots++;
    }
    if (omciCfg_get(eth, gbeSlotId) != RESERVED_SLOTID)
    {
        ethUniInv.numOfEthUniSlots++;
    }
    if (omciCfg_get(eth, xgeSlotId) != RESERVED_SLOTID)
    {
        ethUniInv.numOfEthUniSlots++;
    }

    for (port = 0; port < ethUniInv.ethUniNumHw; port++)
    {
        setEthPortName(port, miscSysCfg.ethPortInfo[port].ifName);

        /* SFU. */
        if (omciCfg_get(eth, numOfVeipPorts) == 0)
        {
            portType = OMCI_ETH_PORT_TYPE_ONT;
        }
        else
        {
            typesAll = omciCfg_get(eth, ethTypes);
            portType = omciUtil_getPortType(port, typesAll);
        }

        slotId = assignEthUniSlotId(miscSysCfg.ethPortInfo[port].unitType);

        if (isCircuitPackTypeEth(miscSysCfg.ethPortInfo[port].unitType))
        {
            unitType = miscSysCfg.ethPortInfo[port].unitType;
        }

        setEthPortType(port, slotId, unitType, phyType, portType);
    }
}

/*****************************************************************************
*  FUNCTION:  omciInv_getEthPortInfo
*  PURPOSE:   Get Ethernet port inventory info (oid, ME id, port type, etc.).
*  PARAMETERS:
*      portIdx - 0-based ETH port oamIdx.
*      portInfoP - pointer to OmciInvEthPortInfo to fill with port info.
*  RETURNS:
*      TRUE if port exists and is configured, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 omciInv_getEthPortInfo(UINT32 portIdx, OmciInvEthPortInfo *portInfoP)
{
    if ((portInfoP == NULL) ||
      (portIdx >= OMCI_PHY_ETH_PORT_MAX) ||
      (portIdx >= ethUniInv.ethUniNumHw))
    {
        omciLog_error("Invalid argument, portIdx=%u, max=%u(%d), "
          "or portInfoP NULL",
          portIdx, ethUniInv.ethUniNumHw, OMCI_PHY_ETH_PORT_MAX);
        return FALSE;
    }

    if (ethUniInv.ethPortInfo[portIdx].portType == OMCI_ETH_PORT_TYPE_NONE)
    {
        omciLog_error("Unknown portIdx=%u", portIdx);
        return FALSE;
    }

    (void)memcpy_s(portInfoP, sizeof(OmciInvEthPortInfo),
      &ethUniInv.ethPortInfo[portIdx], sizeof(OmciInvEthPortInfo));

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  omciInv_getEthPortOamIdxFromIfName
*  PURPOSE:   Get the 0-based ETH port oamIdx for a given Linux interface
*             name.
*  PARAMETERS:
*      ifName - Linux interface name (e.g. "eth1").
*      portIdxP - pointer to UINT32 to receive the matching port oamIdx.
*  RETURNS:
*      TRUE if a matching port was found, FALSE otherwise.
*  NOTES:
*      The numeric suffix of a Linux interface name does not reliably
*      match the hardware port's OAM index (it depends on board config
*      and which ports are WAN-capable), so this walks the ifName that
*      was recorded per oamIdx at omciInv_initEthPortInfo() time instead
*      of trying to derive the index from the name.
*      ifName may be a virtual sub-interface (e.g. "eth1.1") when the
*      ingress traffic arrives on a UNI port, while the inventory table
*      only ever records the base physical interface name (e.g. "eth1"),
*      so the VLAN suffix is stripped before matching.
*****************************************************************************/
UBOOL8 omciInv_getEthPortOamIdxFromIfName(const char *ifName,
  UINT32 *portIdxP)
{
    UINT32 portIdx;
    char baseIfName[OMCI_IFNAME_LEN] = {0};
    const char *dotP = NULL;
    size_t baseLen;

    if ((ifName == NULL) || (portIdxP == NULL))
    {
        omciLog_error("Invalid argument");
        return FALSE;
    }

    dotP = strchr(ifName, '.');
    baseLen = dotP ? (size_t)(dotP - ifName) : strlen(ifName);
    snprintf(baseIfName, sizeof(baseIfName), "%.*s", (int)baseLen, ifName);

    for (portIdx = 0; portIdx < ethUniInv.ethUniNumHw; portIdx++)
    {
        if ((ethUniInv.ethPortInfo[portIdx].portType !=
          OMCI_ETH_PORT_TYPE_NONE) &&
          (strncmp(ethUniInv.ethPortInfo[portIdx].ifName, baseIfName,
          OMCI_IFNAME_LEN) == 0))
        {
            *portIdxP = portIdx;
            return TRUE;
        }
    }

    omciLog_error("No ETH port matches ifName=%s", ifName);
    return FALSE;
}

/*****************************************************************************
*  FUNCTION:  omciInv_getEthUniOidByMeIdOnly
*  PURPOSE:   Get PPTP_ETHERNET_UNI or VEIP oid based on the OMCI slot port id.
*  PARAMETERS:
*      omciEthMeId - OMCI ETH port ME id.
*      oidP - pointer to the resulting oid (PPTP_ETHERNET_UNI or VEIP).
*  RETURNS:
*      TRUE if found, FALSE otherwise.
*  NOTES:
*      In a downstream Priority queue (PQ) ME instance, the "related port"
*      attribute is the only indication that can be used to determine
*      the owner port for that PQ. The value is defined as 4-byte 0xSSPPpppp,
*      where SS is the slot number, PP is the port number, and pppp is the
*      priority. On the other hand, an ONU OMCI implementation using the
*      slot-port model uses 2-byte 0xSSPP as a UNI ME id. This mechanism
*      in G.988 implies that different UNI types associated with PQs
*      must be represented in the OMCI MIB with different 0xSSPP or meId
*      values. In other words, it will be invalid if the ONU OMCI MIB reports
*      a VEIP ME instance and a PPTP ETH UNI ME instance with a same meId
*      (they have different ME class values), as there is no way to uniquely
*      identify whether a PQ is associated with the VEIP or the PPTP ETH UNI
*      (unless G.988 expands the related port definition to include ME class).
*      This also implies that it is feasible to look up a UNI (meClass + meId)
*      only by the meId.
*      This function is defined based on this analysis, and is used for
*      the look up from PQ related port to UNI.
*****************************************************************************/
UBOOL8 omciInv_getEthUniOidByMeIdOnly(UINT16 omciEthMeId, UINT16 *oidP)
{
    UINT32 portIdx;
    UBOOL8 found = FALSE;

    if (oidP == NULL)
    {
        omciLog_error("oidP is NULL");
        return found;
    }

    for (portIdx = 0; portIdx < ethUniInv.ethUniNumHw; portIdx++)
    {
        if ((ethUniInv.ethPortInfo[portIdx].meId == omciEthMeId) &&
          (ethUniInv.ethPortInfo[portIdx].portType != OMCI_ETH_PORT_TYPE_NONE))
        {
            *oidP = ethUniInv.ethPortInfo[portIdx].oid;
            found = TRUE;
            break;
        }
    }

    if (found == FALSE)
    {
        omciLog_error("ETH UNI ME id %u does not exist", omciEthMeId);
    }

    return found;
}

/*****************************************************************************
*  FUNCTION:  omciInv_getEthPortOamIdxFromOmciMeId
*  PURPOSE:   Get the PPTP_ETHERNET_UNI type Ethernet port index based on
*             the OMCI slot port id.
*  PARAMETERS:
*      omciEthMeId - OMCI ETH port ME id.
*  RETURNS:
*      0-based ETH port oamIdx.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omciInv_getEthPortOamIdxFromOmciMeId(UINT16 omciEthMeId)
{
    return omciInv_getEthPortOamIdxFromEthVeipMeId(omciEthMeId, TRUE);
}

/*****************************************************************************
*  FUNCTION:  omciInv_getEthPortOamIdxFromEthVeipMeId
*  PURPOSE:   Get the Ethernet port index based on the OMCI slot port id.
*             The UNI type may be VEIP(RG), PPTP_ETHERNET_UNI(ONT), or
*              PPTP_ETHERNET_UNI(RG).
*  PARAMETERS:
*      omciEthMeId - OMCI ETH ME id or VEIP ME id.
*      pptpOnly - TRUE: look for PPTP_ETHERNET_UNI only. FALSE: include VEIP.
*  RETURNS:
*      0-based ETH port oamIdx.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omciInv_getEthPortOamIdxFromEthVeipMeId(UINT16 omciEthMeId,
  UBOOL8 pptpOnly)
{
    UINT32 portIdx;

    for (portIdx = 0; portIdx < ethUniInv.ethUniNumHw; portIdx++)
    {
        if ((ethUniInv.ethPortInfo[portIdx].meId == omciEthMeId) &&
          (ethUniInv.ethPortInfo[portIdx].portType != OMCI_ETH_PORT_TYPE_NONE))
        {
            if ((pptpOnly == TRUE) &&
              (ethUniInv.ethPortInfo[portIdx].oid == MDMOID_PPTP_ETHERNET_UNI))
            {
                return portIdx;
            }

            if (pptpOnly == FALSE)
            {
                return portIdx;
            }
        }
    }

    omciLog_error("ETH UNI ME id %d does not have matching port index, "
      "return %u", omciEthMeId, OMCI_PHY_ETH_PORT_MAX);

    return OMCI_PHY_ETH_PORT_MAX;
}

/*****************************************************************************
*  FUNCTION:  omciInv_traverseEthPorts
*  PURPOSE:   Generic function that traverses all ETH UNI ports.
*  PARAMETERS:
*      actionP - callback function.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciInv_traverseEthPorts(ETHUNI_CB actionP)
{
    UINT32 portIdx;

    for (portIdx = 0; portIdx < ethUniInv.ethUniNumHw; portIdx++)
    {
        if (ethUniInv.ethPortInfo[portIdx].portType != OMCI_ETH_PORT_TYPE_NONE)
        {
            if (actionP != NULL)
            {
                actionP(portIdx, &ethUniInv.ethPortInfo[portIdx]);
            }
        }
    }
}

/*****************************************************************************
*  FUNCTION:  omciInv_isEthUniAsVeip
*  PURPOSE:   Check if "PPTP_ETH_UNI as VEIP" is in use.
*  PARAMETERS:
*      omciEthMeIdP - pointer to returned ETH ME id.
*  RETURNS:
*      TRUE if "PPTP_ETH_UNI as VEIP" is in use, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 omciInv_isEthUniAsVeip(UINT16 *omciEthMeIdP)
{
    UBOOL8 isEthUniAsVeip = (omciCfg_get(eth, veipPptpUni0) > 0) ? TRUE : FALSE;

    if (isEthUniAsVeip == TRUE)
    {
        *omciEthMeIdP = omciCfg_get(eth, veipMeId1);
    }

    return isEthUniAsVeip;
}

/*****************************************************************************
*  FUNCTION:  omciInv_getFirstUniMeId
*  PURPOSE:   Get the ME id of the first instance for the given UNI.
*  PARAMETERS:
*      phyType - UNI type.
*      meIdP - pointer to returned UNI ME id.
*  RETURNS:
*      TRUE if such UNI ME id exists, FALSE otherwise.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 omciInv_getFirstUniMeId(UINT32 phyType, UINT16 *meIdP)
{
    UBOOL8 found = FALSE;

    if (firstUniMeId[phyType] >= 0)
    {
        found = TRUE;
        *meIdP = (UINT16)firstUniMeId[phyType];
    }

    return found;
}

/*****************************************************************************
*  FUNCTION:  omciInv_getDsQOmciDevOffset
*  PURPOSE:   Get the offset between OMCI queue id and device queue id.
*  PARAMETERS:
*      None.
*  RETURNS:
*      OMCI queue -> device queue offset.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omciInv_getDsQOmciDevOffset(void)
{
    return ((firstDsQOmciDevOffset < 0) ? 0 : (UINT32)firstDsQOmciDevOffset);
}

/*****************************************************************************
*  FUNCTION:  omciInv_getPotsPortOamIdxFromOmciMeId
*  PURPOSE:   Get the POTS port index based on the OMCI slot port id.
*  PARAMETERS:
*      omciPotsMeId - OMCI POTS port slot port id.
*  RETURNS:
*      0-based POTS port oamIdx.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omciInv_getPotsPortOamIdxFromOmciMeId(UINT16 omciPotsMeId)
{
    UINT32 portIdx;

    for (portIdx = 0; portIdx < potsUniInv.potsUniNumHw; portIdx++)
    {
        if ((potsUniInv.potsInfo[portIdx].meId == omciPotsMeId) &&
          (potsUniInv.potsInfo[portIdx].oid == MDMOID_PPTP_POTS_UNI))
        {
            return portIdx;
        }
    }

    omciLog_error("POTS UNI ME id %d does not have matching port index",
      omciPotsMeId);

    return OMCI_PHY_POTS_PORT_MAX;
}

/*****************************************************************************
*  FUNCTION:  omciInv_getOnuInvData
*  PURPOSE:   Get ONU inventory data.
*  PARAMETERS:
*      onuInvDataP - pointer to ONU inventory data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciInv_getOnuInvData(OnuInvData *onuInvDataP)
{
    onuInvDataP->ethUniNumHw = ethUniInv.ethUniNumHw;
    memcpy(onuInvDataP->ethPortInfo, &ethUniInv.ethPortInfo,
      OMCI_PHY_ETH_PORT_MAX * sizeof(OmciInvEthPortInfo));

    onuInvDataP->veipPptpUniMeId = (omciCfg_get(eth, veipPptpUni0) > 0) ?
      omciCfg_get(eth, veipMeId1) : INVALID_MEID;

    onuInvDataP->potsUniNumHw = potsUniInv.potsUniNumHw;
    memcpy(&onuInvDataP->potsPortInfo, &potsUniInv.potsInfo,
      OMCI_PHY_POTS_PORT_MAX * sizeof(OmciInvPotsPortInfo));

    onuInvDataP->ponAniNumHw = ponAniInv.ponAniNumHw;
    memcpy(&onuInvDataP->aniPortInfo, &ponAniInv.aniInfo,
      OMCI_PHY_GPON_PORT_MAX * sizeof(OmciInvAniPortInfo));
}

/*****************************************************************************
*  FUNCTION:  toBypassDevInfo
*  PURPOSE:   Check whether or not to bypass the information collected from
*             the device, i.e., do not use it for the OMCI MIB initialization.
*  PARAMETERS:
*      oid - OMCI object id.
*      paramNameP - pointer to the parameter name.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 toBypassDevInfo(UINT16 oid, char *paramNameP)
{
    OmciParamInfo_t attrInfo = {0};

    if ((omciUtl_getOmciSchemaAttrInfoByName(oid, paramNameP,
      &attrInfo) == BCMRET_SUCCESS) &&
      (attrInfo.bypassDevInfo == TRUE))
    {
        return TRUE;
    }

    return FALSE;
}

/*****************************************************************************
*  FUNCTION:  addDefaultUniGObj
*  PURPOSE:   Add a UNI-G ME instance to the OMCI MIB.
*  PARAMETERS:
*      meId - UNI-G ME id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addDefaultUniGObj(UINT32 meId)
{
    UniGObject *objP = NULL;
    UINT16 oid = MDMOID_UNI_G;
    CmsRet ret = CMSRET_SUCCESS;

    omciLog_notice("Adding UniG instance %d", meId);

    ret = (CmsRet)omciObj_initObj(oid, (void**)&objP);
    retOnErr("UniG", meId, ret);

    /* Set MEID and attribute values. */

    setObjMeId(objP, meId);

    /* Set nonOmciMgmtId if UNI-G is for VEIP. */
    if ((!omciCfg_get(eth, veipPptpUni0)) && meId >= omciCfg_get(eth, veipMeId1))
    {
        objP->nonOmciMgmtId = meId;
#ifdef OMCI_TR69_DUAL_STACK
        /* Both OMCI and non-OMCI. */
        objP->mgmtCapability = 2;
#endif
    }
    else
    {
        objP->nonOmciMgmtId = 0;
    }

    /* Add object to the OMCI MIB. */
    ret = mibWrapper_addObjNoCb(oid, (void*)objP);
    mibWrapper_checkAndFreeObj(objP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  addDefaultAniGObj
*  PURPOSE:   Add an ANI-G ME instance to the OMCI MIB.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      ANI-G meId: 0xSSPP (SS=slotId; PP portId).
*****************************************************************************/
static CmsRet addDefaultAniGObj(UINT32 meId)
{
    AniGObject *objP = NULL;
    UINT16 oid = MDMOID_ANI_G;
    CmsRet ret = CMSRET_SUCCESS;

    omciLog_notice("Adding AniG instance %d", meId);

    ret = (CmsRet)omciObj_initObj(oid, (void**)&objP);
    retOnErr("AniG", meId, ret);

    /* Set MEID and attribute values. */

    setObjMeId(objP, meId);

    objP->totalTcontNumber = omciCfg_get(ani, numOfTconts);
    objP->srIndication = getSrInd();

    /* Add object to the OMCI MIB. */
    ret = mibWrapper_addObjNoCb(oid, (void*)objP);
    mibWrapper_checkAndFreeObj(objP);
    retOnErr("AniG", meId, ret);

    /* Update inventory data. */
    setPonPortMeInfo(0, GetUniMeSlotId(meId), oid, meId);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  addSingleDsQueueObj
*  PURPOSE:   Add one priority queue ME instance to the OMCI MIB.
*  PARAMETERS:
*      meId - OMCI ME id for the PQ ME instance.
*      parentMeId - related PPTP UNI (or VEIP) ME id.
*      maxQSize - Maximum/default queue size for the PQ ME instance.
*      maxQNum - total number of queues in the parent PPTP (or VEIP) UNI.
*      prio - queue priority.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addSingleDsQueueObj(UINT32 meId, UINT32 parentMeId,
  UINT32 maxQSize, UINT32 maxQNum, UINT32 prio)
{
    PriorityQueueObject *objP = NULL;
    UINT16 oid = MDMOID_PRIORITY_QUEUE;
    CmsRet ret = CMSRET_SUCCESS;
    char buf[BUFLEN_32] = {0};

    omciLog_notice("Adding DS PriorityQueue instance %d", meId);

    ret = (CmsRet)omciObj_initObj(oid, (void**)&objP);
    retOnErr("PriorityQueue", meId, ret);

    /* Set MEID and attribute values. */

    setObjMeId(objP, meId);

    /* PptpEthernetUni meId : 0xSSPP (SS=slotId; PP portId: range 1..255) */
    /* PptpMocaUni meId     : 0xSSPP (SS=slotId; PP=portId: range 1..255) */
    /* relatedPort          : 0xSSPPpppp (SS=slotId; PP=portId;  */
    /*                        pppp=priority: range 0x0000..0x0FFF) */
    if (getQidPrioMapScheme() == QID_PRIO_MAP_Q7P7)
    {
        objP->relatedPort = (UINT32)(parentMeId << 16) + (maxQNum - 1 - prio);
    }
    else
    {
        objP->relatedPort = (UINT32)(parentMeId << 16) + prio;
    }

    /* By default, priority queue is pointed to T-CONT. */
    objP->trafficSchedulerPtr = 0;

    /* By default, weight is 1. */
    objP->weight = 1;

    objP->allocatedQueueSize = maxQSize;
    objP->maxQueueSize = maxQSize;
    snprintf(buf, sizeof(buf), "%04x%04x%04x%04x",
      objP->maxQueueSize, objP->maxQueueSize,
      objP->maxQueueSize, objP->maxQueueSize);
    omciMem_strrep(objP->packetDropQueueThr, buf);

    /* Add object to the OMCI MIB. */
    ret = mibWrapper_addObjNoCb(oid, (void*)objP);
    mibWrapper_checkAndFreeObj(objP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  addDefaultDsPriorityQueueObjs
*  PURPOSE:   Add downstream priority queue ME instances to the OMCI MIB.
*  PARAMETERS:
*      parentOid - parent UNI oid.
*      parentMeId - parent UNI ME id.
*      priQNum - number of priority queues.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addDefaultDsPriorityQueueObjs(UINT16 parentOid, UINT32 parentMeId,
  UINT32 *priQNum)
{
    UINT16 meId = OMCI_FIRST_DS_PQ_MEID;
    UINT32 prio;
    UINT32 maxQSize = 0;
    UINT32 maxQNum = 0;
    CmsRet ret = CMSRET_SUCCESS;

    *priQNum = 0;

    switch (parentOid)
    {
        case MDMOID_PPTP_ETHERNET_UNI:
            meId = OMCI_FIRST_ETH_PQ_MEID;
            meId += (gEthUniInst - 1) * OMCI_ETH_DS_PQ_MAX;
            gEthUniInst++;
            maxQSize = getEthUniMaxQSize(parentMeId);
            maxQNum = omciCfg_get(datapath, numOfDSQsPerUni);
            break;
        case MDMOID_PPTP_MOCA_UNI:
            meId = OMCI_FIRST_MOCA_MEID;
            meId += (parentMeId - OMCI_FIRST_MOCA_MEID) * OMCI_MOCA_DS_PQ_MAX;
            maxQSize = owpal_tm_getQueueDefaultSize(OMCI_CPTYPE_MOCA);
            maxQNum = OMCI_MOCA_DS_PQ_MAX;
            break;
        case MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT:
            meId = OMCI_FIRST_VEIP_MEID;
            meId += (parentMeId - OMCI_FIRST_VEIP_MEID) * OMCI_VEIP_DS_PQ_MAX;
            maxQSize = getVeipMaxQSize(parentMeId);
            maxQNum = OMCI_VEIP_DS_PQ_MAX;
            break;
        default:
            omciLog_error("Invalid parentOid %d ", parentOid);
            break;
    }

    for (prio = 0; prio < maxQNum; ++prio, ++meId)
    {
        if (isUniQueueExisted(miscSysCfg.altQueueMap, prio) != TRUE)
        {
            omciLog_notice("altQueueMap 0x%08x, skipping instance %d, prio %d",
              miscSysCfg.altQueueMap, meId, prio);
            continue;
        }

        if (getDsQOmciDevOffset() < 0)
        {
            setDsQOmciDevOffset((SINT32)prio);
        }

        ret = addSingleDsQueueObj(meId, parentMeId, maxQSize, maxQNum, prio);
        retOnErr("PriorityQueue", meId, ret);
    }

    *priQNum = maxQNum;

    return ret;
}

/*****************************************************************************
*  FUNCTION:  addSingleVeipObj
*  PURPOSE:   Add one VEIP ME instance to the OMCI MIB.
*  PARAMETERS:
*      meId - VEIP ME id.
*      priQNumP - number of priority queues.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addSingleVeipObj(UINT32 meId, UINT32 *priQNumP)
{
    UINT16 oid = MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT;
    CmsRet ret = CMSRET_SUCCESS;
    UINT32 priQNum = 0;

    ret = addDefaultGenObject("VirtualEthernetInterfacePoint", oid, meId, 0);
    retOnErr("VirtualEthernetInterfacePoint", meId, ret);

    /* Update OMCI meta data. */
    omciDm_addUniEntry(oid, meId);
    omciDm_addLinkerMeEntry(oid, meId, OMCI_LINKED_ME_NUM_4);

#ifdef VEIP_UNI_ENABLED
    /* Create associated UniG object. */
    ret = addDefaultUniGObj(meId);
    retOnErr("UniG", meId, ret);
#endif /* VEIP_UNI_ENABLED */

#if defined(ENABLE_ME_8021X_PORT_AUTH) && defined(DOT1X_PORT_EXT_PKG_VEIP_ENABLED)
    /* Create associated Dot1X Port Extension Package object. */
    ret = addDefaultDot1XPortExtPkgObj(meId);
    retOnErr("Dot1XPortExtensionPackage", meId, ret);
#endif /* ENABLE_ME_8021X_PORT_AUTH && DOT1X_PORT_EXT_PKG_VEIP_ENABLED */

    if (omciCfg_isDummyVeipMeInst(meId) != TRUE)
    {
        setFirstMeId(OMCI_PHY_VEIP, meId);
        setEthRgPortMeInfo(oid, meId);

        /*
         * NOTES_ON_OMCI_TR69_DUAL_STACK:
         * When OMCI_TR69_DUAL_STACK is defined, the Tr069MgmtServer obj
         * is linked with VEIP in the HGU mode, and linked with IP host
         * in the SFU mode.
         */
#ifdef OMCI_TR69_DUAL_STACK
        /* Create associated TR-069 object. */
        ret = addDefaultGenObject("Tr069MgmtServer",
          MDMOID_TR069_MANAGEMENT_SERVER, meId, 0);
        retOnErr("Tr069MgmtServer", meId, ret);
#endif

        /* Create associated priority queues. */
        ret = addDefaultDsPriorityQueueObjs(oid, meId, &priQNum);
        retOnErr("PriorityQueue", meId, ret);

        *priQNumP += priQNum;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  addDefaultVeipUniGObjs
*  PURPOSE:   Add VEIP ME instances to the OMCI MIB.
*  PARAMETERS:
*      priQNumP - number of priority queues.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Current implementation supports only one TRUE VEIP instance.
*****************************************************************************/
static CmsRet addDefaultVeipUniGObjs(UINT32 *priQNumP)
{
    CmsRet ret = CMSRET_SUCCESS;
    UINT32 portIdx = 0, portNum = 0, meId = 0;

    *priQNumP = 0;

    if (getTotalVeipMeInstNum() > OMCI_PHY_VEIP_PORT_MAX)
    {
        omciLog_error("Invalid total=%d, max=%d",
          getTotalVeipMeInstNum(), OMCI_PHY_VEIP_PORT_MAX);
        return CMSRET_INTERNAL_ERROR;
    }

    /* First add true VEIP interfaces. */

    meId = omciCfg_get(eth, veipMeId1);
    portNum = getTrueVeipMeInstNum();

    for (portIdx = 1; portIdx <= portNum; portIdx++, meId++)
    {
        ret = addSingleVeipObj(meId, priQNumP);
        retOnErr("VirtualEthernetInterfacePoint", meId, ret);
    }

    /* Then add dummy VEIP interfaces. */

    meId = omciCfg_get(eth, veipMeIdDummy1);
    portNum = omciCfg_get(eth, numOfVeipDummyPorts);
    for (portIdx = 1; portIdx <= portNum; portIdx++, meId++)
    {
        ret = addSingleVeipObj(meId, priQNumP);
        retOnErr("VirtualEthernetInterfacePoint", meId, ret);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  assignPptpEthUniMeId
*  PURPOSE:   Assign ME id for the given ETH UNI.
*  PARAMETERS:
*      portIdx - 0-based ETH port oamIdx.
*  RETURNS:
*      Assigned ME id.
*  NOTES:
*      Possible cases are:
*      - DPU or SFU when flex-id mode is disabled:
*        - When multi-cardholder mode is enabled: Use different slot id
*          for FE, GE, and XGE ports.
*        - When multi-cardholder mode is disabled: Use same slot id for
*          FE, GE and XGE ports.
*      - DPU or SFU when flex-id mode is enabled: assign based on
*        user-configured ME id.
*      - HGU: assign ME id based on veipPptpUni0 and ETH port oamIdx.
*        Generated PPTP ME IDs may not be continuous. For example, an ONU
*        device has 4 physical ETH ports -
*        If the setting is
*          {veipPptpUni0=0: ETH0=RG, ETH1=ONT, ETH2=RG, ETH3=ONT}
*        PPTP ETH UNI MEs will be
*          {258(ETH1), 260(ETH3)}
*        If the setting is
*          {veipPptpUni0=1: ETH0=ONT, ETH1=RG, ETH2=RG, ETH3=ONT}
*        PPTP ETH UNI MEs will be
*          {257 (for ETH1 & ETH2), 258(ETH0), 261(ETH3)}
*****************************************************************************/
static UINT32 assignPptpEthUniMeId(UINT32 portIdx)
{
    UINT32 portType;
    UINT32 slotId;
    UINT32 meId = 0;

    portType = getEthUniPortType(portIdx);
    if (portType == OMCI_ETH_PORT_TYPE_RG)
    {
        meId = omciCfg_get(eth, veipMeId1);
        return meId;
    }

    if (omciCfg_get(eth, flexIdMode) != TRUE)
    {
        slotId = getEthUniSlotIdByPortIdx(portIdx);

        meId = ((slotId & 0xFF) << 8) + ethPortIdx2Num(portIdx);
#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
        if (omciCfg_get(eth, veipPptpUni0) > 0)
        {
            /*
             * Either use veipManagedEntityId1 as base, or use
             * omciSys.ethUniSlotId as base (default).
             * meId = omciCfg_get(eth, veipMeId1) + ethPortIdx2Num(portIdx);
             */
            meId += omciCfg_get(eth, veipPptpUni0);
        }
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
    }
    else
    {
        switch (portIdx)
        {
            case 0:
                meId = omciCfg_get(eth, ethMeId1);
                break;
            case 1:
                meId = omciCfg_get(eth, ethMeId2);
                break;
            case 2:
                meId = omciCfg_get(eth, ethMeId3);
                break;
            case 3:
                meId = omciCfg_get(eth, ethMeId4);
                break;
            case 4:
                meId = omciCfg_get(eth, ethMeId5);
                break;
            case 5:
                meId = omciCfg_get(eth, ethMeId6);
                break;
            case 6:
                meId = omciCfg_get(eth, ethMeId7);
                break;
            case 7:
                meId = omciCfg_get(eth, ethMeId8);
                break;
            default:
                omciLog_error("Only allow up to 8 ports in flex-id mode, "
                  "portNum=%d", portIdx);
                break;
        }
    }

    return meId;
}

/*****************************************************************************
*  FUNCTION:  addSinglePptpEthernetUniObj
*  PURPOSE:   Add one PPTP ETH UNI instance to the OMCI MIB.
*  PARAMETERS:
*      meId - ME id.
*      veipPptpUni0 - whether it is a "PPTP_ETH_UNI as VEIP" virtual port.
*      portIdx - 0-based ETH port oamIdx.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addSinglePptpEthernetUniObj(UINT32 meId, UBOOL8 veipPptpUni0,
  UINT32 portIdx)
{
    PptpEthernetUniObject *objP = NULL;
    UINT16 oid = MDMOID_PPTP_ETHERNET_UNI;
    CmsRet ret = CMSRET_SUCCESS;

    omciLog_notice("Adding PptpEthernetUni instance %d for port %d",
      meId, portIdx);

    ret = (CmsRet)omciObj_initObj(oid, (void**)&objP);
    retOnErr("PptpEthernetUni", meId, ret);

    /* Set MEID and attribute values. */

    setObjMeId(objP, meId);
    objP->sensedType = getEthUniUnitTypeBySlotId(GetUniMeSlotId(meId));

    /* Add object to the OMCI MIB. */
    ret = mibWrapper_addObjNoCb(oid, (void*)objP);
    mibWrapper_checkAndFreeObj(objP);
    retOnErr("PptpEthernetUni", meId, ret);

    /* Update inventory data. */
    if (veipPptpUni0 == TRUE)
    {
        setEthRgPortMeInfo(oid, meId);
    }
    else
    {
        setEthPortMeInfo(portIdx, oid, meId);
    }

    /* Update OMCI meta data. */
    omciDm_addUniEntry(oid, meId);
    omciDm_addLinkerMeEntry(oid, meId, OMCI_LINKED_ME_NUM_4);

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  addPptpEthernetUniGObj
*  PURPOSE:   Add one PPTP ETH UNI instance and related ME instances to
*             the OMCI MIB.
*  PARAMETERS:
*      veipPptpUni0 - whether it is a "PPTP_ETH_UNI as VEIP" virtual port.
*      portIdx - 0-based ETH port oamIdx.
*      priQNumP - number of priority queues.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addPptpEthernetUniGObj(UBOOL8 veipPptpUni0, UINT32 portIdx,
  UINT32 *priQNumP)
{
    CmsRet ret = CMSRET_SUCCESS;
    UINT32 meId = 0;
    UINT32 priQNum = 0;

    /* Cardholder meId:      0x01SS (SS=slotId) */
    /* PptpEthernetUni meId: 0xSSPP (SS=slotId; PP portId, range 1..255) */
    meId = (veipPptpUni0 == TRUE) ? omciCfg_get(eth, veipMeId1) :
      assignPptpEthUniMeId(portIdx);

    ret = addSinglePptpEthernetUniObj(meId, veipPptpUni0, portIdx);
    retOnErr("PptpEthernetUni", meId, ret);

    setFirstMeId(OMCI_PHY_ETHERNET, meId);

    /* Create associated UniG object. */
    ret = addDefaultUniGObj(meId);
    retOnErr("UniG", meId, ret);

#ifdef ENABLE_ME_8021X_PORT_AUTH
    /* Create associated Dot1X Port Extension Package object. */
    ret = addDefaultDot1XPortExtPkgObj(meId);
    retOnErr("Dot1XPortExtensionPackage", meId, ret);
#endif /* ENABLE_ME_8021X_PORT_AUTH */

    /* Create associated priority queues. */
    ret = addDefaultDsPriorityQueueObjs(MDMOID_PPTP_ETHERNET_UNI,
      meId, &priQNum);
    retOnErr("PriorityQueue", meId, ret);

    *priQNumP += priQNum;

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  addDefaultPptpEthernetUniGObjs
*  PURPOSE:   Add PPTP ETH UNI instances and related ME instances to
*             the OMCI MIB.
*  PARAMETERS:
*      slotId - slot id.
*      priQNumP - number of priority queues.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addDefaultPptpEthernetUniGObjs(UINT8 slotId,
  UINT32 *priQNumP)
{
    UINT32 portIdx = 0;
    CmsRet ret = CMSRET_SUCCESS;

    *priQNumP = 0;

    if (omciCfg_get(eth, veipPptpUni0) > 0)
    {
        /* Use first PPTP ETH UNI ME as VEIP. */
        if (GetUniMeSlotId(omciCfg_get(eth, veipMeId1)) == slotId)
        {
            ret = addPptpEthernetUniGObj(TRUE, 0, priQNumP);
            retOnErr("PptpEthernetUni", 0, ret);
        }
    }

    for (;portIdx < getTotalEthUniNum(); portIdx++)
    {
        /* Stop if the port index is greater than system limitation. */
        if (portIdx >= OMCI_PHY_ETH_PORT_MAX)
        {
            omciLog_error("Invalid portIdx=%d, max=%d",
              portIdx, OMCI_PHY_ETH_PORT_MAX);
            break;
        }

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
        {
            OmciEthPortType portType = OMCI_ETH_PORT_TYPE_ONT;

            /* Do not add PPTP for Ethernet port that is member of RG bridge. */
            portType = getEthUniPortType(portIdx);
            if ((portType == OMCI_ETH_PORT_TYPE_RG) ||
              (portType == OMCI_ETH_PORT_TYPE_NONE))
            {
                continue;
            }
        }
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

        if (getEthUniSlotIdByPortIdx(portIdx) == slotId)
        {
            ret = addPptpEthernetUniGObj(FALSE, portIdx, priQNumP);
            retOnErr("PptpEthernetUni", portIdx, ret);
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  addSinglePptpMocaUniGObj
*  PURPOSE:   Add one PPTP MoCA UNI instance to the OMCI MIB.
*  PARAMETERS:
*      meId - ME id.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addSinglePptpMocaUniGObj(UINT32 meId)
{
    PptpMocaUniObject *objP = NULL;
    UINT16 oid = MDMOID_PPTP_MOCA_UNI;
    CmsRet ret = CMSRET_SUCCESS;

    omciLog_notice("Adding PptpMocaUni instance %d", meId);

    ret = (CmsRet)omciObj_initObj(oid, (void**)&objP);
    retOnErr("PptpMocaUni", meId, ret);

    /* Set MEID and attribute values. */

    setObjMeId(objP, meId);

    /* Add object to the OMCI MIB. */
    ret = mibWrapper_addObjNoCb(oid, (void*)objP);
    mibWrapper_checkAndFreeObj(objP);
    retOnErr("PptpMocaUni", meId, ret);

    /* Update inventory data. */
    setFirstMeId(OMCI_PHY_MOCA, meId);

    /* Update OMCI meta data. */
    omciDm_addUniEntry(oid, meId);
    omciDm_addLinkerMeEntry(oid, meId, OMCI_LINKED_ME_NUM_4);

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  addDefaultPptpMocaUniGObjs
*  PURPOSE:   Add MOCA UNI ME instances to the OMCI MIB.
*  PARAMETERS:
*      priQNumP - number of priority queues.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addDefaultPptpMocaUniGObjs(UINT32 *priQNumP)
{
    CmsRet ret = CMSRET_SUCCESS;
    UINT32 portNum = 0, meId = 0;
    UINT32 priQNum = 0;

    *priQNumP = 0;
    for (portNum = 1; portNum <= omciCfg_get(moca, numOfMocaPorts); portNum++)
    {
        /* Stop if the port index is greater than system limitation. */
        if (portNum > OMCI_PHY_MOCA_PORT_MAX)
        {
            omciLog_error("Invalid portNum=%d, max=%d",
              portNum, OMCI_PHY_MOCA_PORT_MAX);
            break;
        }

        /* Cardholder meId:  0x01SS (SS=slotId) */
        /* PptpMocaUni meId: 0xSSPP (SS=slotId; PP=portId: range 1..255) */
        if (portNum == 1)
        {
            meId = omciCfg_get(moca, mocaMeId1);
        }
        else if (portNum == 2)
        {
            meId = omciCfg_get(moca, mocaMeId2);
        }

        ret = addSinglePptpMocaUniGObj(meId);
        retOnErr("PptpMocaUni", meId, ret);

        /* Create associated UniG object. */
        ret = addDefaultUniGObj(meId);
        retOnErr("UniG", meId, ret);

        /* Create associated priority queues. */
        ret = addDefaultDsPriorityQueueObjs(MDMOID_PPTP_MOCA_UNI,
          meId, &priQNum);
        retOnErr("PriorityQueue", meId, ret);
        *priQNumP += priQNum;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  addSinglePptpPotsUniObj
*  PURPOSE:   Add one PPTP POTS UNI instance to the OMCI MIB.
*  PARAMETERS:
*      meId - ME id.
*      portNum - 1-based POTS port number.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addSinglePptpPotsUniObj(UINT32 meId, UINT32 portNum)
{
    PptpPotsUniObject *objP = NULL;
    UINT16 oid = MDMOID_PPTP_POTS_UNI;
    CmsRet ret = CMSRET_SUCCESS;

    omciLog_notice("Adding PptpPotsUni instance %d for port %d",
      meId, portNum);

    ret = (CmsRet)omciObj_initObj(oid, (void**)&objP);
    retOnErr("PptpPotsUni", meId, ret);

    /* Set MEID and attribute values. */

    setObjMeId(objP, meId);

    /* Add object to the OMCI MIB. */
    ret = mibWrapper_addObjNoCb(oid, (void*)objP);
    mibWrapper_checkAndFreeObj(objP);
    retOnErr("PptpPotsUni", meId, ret);

    /* Update inventory data. */
    setPotsPortMeInfo(potsPortNum2Idx(portNum), GetUniMeSlotId(meId),
      oid, meId);

    /* Update OMCI meta data. */
    omciDm_addLinkerMeEntry(oid, meId, OMCI_LINKED_ME_NUM_4);

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  addDefaultPptpPotsUniGObjs
*  PURPOSE:   Add PPTP POTS UNI ME instances to the OMCI MIB.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addDefaultPptpPotsUniGObjs(void)
{
    UINT32 portNum = 0, meId = 0;
    CmsRet ret = CMSRET_SUCCESS;

    for (portNum = 1; portNum <= omciCfg_get(voice, numOfPotsPorts); portNum++)
    {
        /* Stop if the port index is greater than system limitation. */
        if (portNum > OMCI_PHY_POTS_PORT_MAX)
        {
            omciLog_error("Invalid portNum=%d, max=%d",
              portNum, OMCI_PHY_POTS_PORT_MAX);
            break;
        }

        /* PptpPotsUni meId: 0xSSPP (SS=slotId; PP=portId: range 1..255) */
        if (portNum == 1)
        {
            meId = omciCfg_get(voice, potsMeId1);
        }
        else if (portNum == 2)
        {
            meId = omciCfg_get(voice, potsMeId2);
        }

        ret = addSinglePptpPotsUniObj(meId, portNum);
        retOnErr("PptpPotsUni", meId, ret);

        /* Create associated UniG object. */
        ret = addDefaultUniGObj(meId);
        retOnErr("UniG", meId, ret);

        /* Create associated VoIpLineStatus object. */
        ret = addDefaultGenObject("VoIpLineStatus", MDMOID_VO_IP_LINE_STATUS,
          meId, MIBACCESS_NOCALLBACK);
        retOnErr("VoIpLineStatus", meId, ret);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  setPriorityQueueSched
*  PURPOSE:   Point Priority Queue to Traffic Scheduler according to
*             configuration set in OmciSystem.tcontPolicies.
*  PARAMETERS:
*      tcontMeId - T-CONT ME id.
*      objP - pointer to Priority Queue object.
*      qid - queue id.
*      maxSpQnum - total number of SP Priority Queues allocated to T-CONT.
*      tsNum - number of traffic schedulers.
*      tsInfoP - pointer to traffic scheduler config info.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void setPriorityQueueSched(UINT32 tcontMeId,
  PriorityQueueObject *objP, UINT32 qid, UINT32 maxSpQnum,
  UINT32 tsNum, UsTsInfo *tsInfoP)
{
    OmciTrafficSched2TcontMode tsMode = OMCI_ONE_T_SCHED_PQ_DIRECT;
    UsTsInfo *tsP = tsInfoP;

    tsMode = omciCfg_getUsTrSchedMode(omciGetTcontIdxFromMeId(tcontMeId));
    if ((tsMode == OMCI_TWO_T_SCHED) && (tsNum < 2))
    {
        omciLog_error("Invalid traffic scheduling mode %d, tsNum=%d",
          tsMode, tsNum);
        return;
    }

    switch (tsMode)
    {
       case OMCI_ONE_T_SCHED_PQ_DIRECT:
            objP->trafficSchedulerPtr = 0;
            break;

       case OMCI_ONE_T_SCHED:
           objP->trafficSchedulerPtr = tsP->meId;
           break;

       case OMCI_ONE_T_SCHED_WRR_TCONT_SP:
           if (qid < maxSpQnum)
           {
               objP->trafficSchedulerPtr = 0;
           }
           else
           {
               objP->trafficSchedulerPtr = tsP->meId;
           }
           break;

       case OMCI_ONE_T_SCHED_SP_TCONT_WRR:
           if (qid < maxSpQnum)
           {
               objP->trafficSchedulerPtr = tsP->meId;
           }
           else
           {
               objP->trafficSchedulerPtr = 0;
           }
           break;

       case OMCI_TWO_T_SCHED:
           if (qid < maxSpQnum)
           {
               objP->trafficSchedulerPtr = tsP->meId;
           }
           else
           {
               /* Point to second TS. */
               tsP++;
               objP->trafficSchedulerPtr = tsP->meId;
           }
           break;

       default:
           omciLog_error("Invalid traffic scheduling mode %d ", tsMode);
           break;
    }

    omciLog_debug("tcontMeId=%d, qid=%d, maxSpQnum=%d, tsNum=%d, "
      "trafficSchedulerPtr=%d",
      tcontMeId, qid, maxSpQnum, tsNum, objP->trafficSchedulerPtr);
}

/*****************************************************************************
*  FUNCTION:  addSingleUsQueueObj
*  PURPOSE:   Add one priority queue ME instance to the OMCI MIB.
*  PARAMETERS:
*      meId - OMCI ME id.
*      tcontMeId - related T-CONT ME id.
*      maxQnum - total number of queues in the parent T-CONT.
*      qid - queue id.
*      maxSpQnum - total number of strict priority queues in the parent T-CONT.
*      tsNum - number of traffic schedulers in the parent T-CONT.
*      tsInfoP - pointer to traffic scheduler policy.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addSingleUsQueueObj(UINT32 meId, UINT32 tcontMeId,
  UINT32 maxQnum, UINT32 qid, UINT32 maxSpQnum, UINT32 tsNum, UsTsInfo *tsInfoP)
{
    PriorityQueueObject *objP = NULL;
    UINT16 oid = MDMOID_PRIORITY_QUEUE;
    CmsRet ret = CMSRET_SUCCESS;
    char buf[BUFLEN_32] = {0};

    omciLog_notice("Adding US PriorityQueue instance %d", meId);

    ret = (CmsRet)omciObj_initObj(oid, (void**)&objP);
    retOnErr("PriorityQueue", meId, ret);

    /* Set MEID and attribute values. */

    setObjMeId(objP, meId);

    /*
     * The first 2 bytes are the meId of the associated T-CONT
     * the last 2 bytes represent the priority of this queue (0 to 0x0FFF)
     * tcontMeId   : 0xSSPP (SS=slotId: 0x80; PP portId: range 0..255)
     * relatedPort : 0xSSPPpppp (SS=slotId; PP=portId;
     * pppp=priority: range 0x0000..0x0FFF)
     */
    if (getQidPrioMapScheme() == QID_PRIO_MAP_Q7P7)
    {
        objP->relatedPort = ((tcontMeId << 16) & 0xFFFF0000) +
          (maxQnum - 1 - qid);
    }
    else
    {
        objP->relatedPort = ((tcontMeId << 16) & 0xFFFF0000) + qid;
    }

    /* Point Priority Queue to Traffic Scheduler if required. */
    setPriorityQueueSched(tcontMeId, objP, qid, maxSpQnum, tsNum, tsInfoP);

    /* By default, weight is 1. */
    objP->weight = 1;
    objP->allocatedQueueSize = usPQSizeDefault;
    objP->maxQueueSize = usPQSizeDefault;
    snprintf(buf, sizeof(buf), "%04x%04x%04x%04x",
      objP->maxQueueSize, objP->maxQueueSize,
      objP->maxQueueSize, objP->maxQueueSize);
    omciMem_strrep(objP->packetDropQueueThr, buf);

    /* Add object to the OMCI MIB. */
    ret = mibWrapper_addObjNoCb(oid, (void*)objP);
    mibWrapper_checkAndFreeObj(objP);
    retOnErr("PriorityQueue", meId, ret);

    /* Update OMCI meta data. */
    omciDm_addLinkedMe(MDMOID_T_CONT, tcontMeId, oid, meId);
    omciDm_addLinkerMeEntry(oid, meId, GEM_PER_PQ_MAX);

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  addDefaultUsPriorityQueueObjs
*  PURPOSE:   Add upstream priority queue ME instances to the OMCI MIB.
*  PARAMETERS:
*      tcontMeId - TContObject ME id.
*      tsNum - number of traffic schedulers.
*      tsInfo - pointer to traffic scheduler info.
*      priQNumP - number of priority queues.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addDefaultUsPriorityQueueObjs(UINT32 tcontMeId,
  UINT32 tsNum, UsTsInfo *tsInfoP, UINT32 *priQNumP)
{
    CmsRet ret = CMSRET_SUCCESS;
    /* range of US queue ids is 0x8000 to 0xFFFF */
    UINT16 meId = OMCI_FIRST_USPQ_MEID;
    UINT32 qid = 0;
    UINT32 maxQnum = 0;
    UINT32 maxSpQnum = 0;

    *priQNumP = 0;

    maxQnum = omciGetTcontPrioQueuesNum(tcontPoliciesBufP,
      omciGetTcontIdxFromMeId(tcontMeId));
    maxSpQnum = omciGetTcontSpQueuesNum(tcontPoliciesBufP,
      omciGetTcontIdxFromMeId(tcontMeId));

    /*
     * Note: the PQ ME ids may not be continuous in case maxQnum per T-CONT
     * is less than OMCI_PHY_US_PQ_MAX. To create continuous ME ids, need to
     * accumulate number of PQs starting from the first T-CONT.
     */
    meId += omciGetTcontIdxFromMeId(tcontMeId) * OMCI_PHY_US_PQ_MAX;

    for (qid = 0; qid < maxQnum; ++qid, ++meId)
    {
        ret = addSingleUsQueueObj(meId, tcontMeId, maxQnum, qid,
          maxSpQnum, tsNum, tsInfoP);
        retOnErr("PriorityQueue", meId, ret);
    }

    *priQNumP = maxQnum;
    return ret;
}

/*****************************************************************************
*  FUNCTION:  addSingleTrafficSchedulerObj
*  PURPOSE:   Add one traffic scheduler ME instance to the OMCI MIB.
*  PARAMETERS:
*      meId - OMCI ME id.
*      tcontMeId - related T-CONT ME id.
*      tsPolicy - traffic scheduler policy.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addSingleTrafficSchedulerObj(UINT32 meId, UINT32 tcontMeId,
  UINT32 tsPolicy)
{
    TrafficSchedulerObject *objP = NULL;
    UINT16 oid = MDMOID_TRAFFIC_SCHEDULER;
    CmsRet ret = CMSRET_SUCCESS;

    omciLog_notice("Adding TrafficScheduler instance %d", meId);

    ret = (CmsRet)omciObj_initObj(oid, (void**)&objP);
    retOnErr("TrafficScheduler", meId, ret);

    /* Set MEID and attribute values. */

    setObjMeId(objP, meId);
    objP->TContPtr = tcontMeId;

    /* Do not use hierarchical scheduling. */
    objP->trafficSchedulerPtr = 0;

    objP->policy = tsPolicy;

    /* Set priority/weight to 0 (configurable later by OLT). */
    objP->priority = 0;

    /* Add object to the OMCI MIB. */
    ret = mibWrapper_addObjNoCb(oid, (void*)objP);
    mibWrapper_checkAndFreeObj(objP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  addDefaultUsTrafficSchedulerObjs
*  PURPOSE:   Add traffic scheduler ME instances to the OMCI MIB.
*  PARAMETERS:
*      tcontMeId - TContObject ME id.
*      tsNumP - number of traffic schedulers.
*      tsInfoP - pointer to traffic scheduler info (result).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addDefaultUsTrafficSchedulerObjs(UINT32 tcontMeId,
  UINT32 *tsNumP, UsTsInfo *tsInfoP)
{
    CmsRet ret = CMSRET_SUCCESS;
    UINT16 meId = OMCI_FIRST_US_TS_MEID;
    UINT32 i = 0;
    UINT32 tsMax = OMCI_PHY_US_TS_MAX;
    UINT32 tsPolicy;
    UsTsInfo *tsP = tsInfoP;

    *tsNumP = 0;

    /* There are OMCI_PHY_US_TS_MAX traffic schedulers per T-CONT. */
    meId += omciGetTcontIdxFromMeId(tcontMeId) * tsMax;

    for (i = 0; i < tsMax; ++i)
    {
        /* Get traffic scheduler scheduling policy. */
        tsPolicy = getTrafficSchedulerPolicy(
          omciGetTcontIdxFromMeId(tcontMeId), i, tsMax);
        ret = addSingleTrafficSchedulerObj(meId, tcontMeId, tsPolicy);
        retOnErr("TrafficScheduler", meId, ret);

        tsP->meId = meId;
        tsP->policy = tsPolicy;
        meId++;
        tsP++;
    }

    *tsNumP = tsMax;

    return ret;
}

/*****************************************************************************
*  FUNCTION:  getTrafficSchedulerPolicy
*  PURPOSE:   Get traffic scheduler policy according to the data model and
*             T-CONT policy.
*  PARAMETERS:
*      tcontIdx - T-CONT index.
*      tsIdx - traffic scheduler index.
*      tsMax - maximum number of traffic schedulers for the given T-CONT.
*  RETURNS:
*      UINT32.
*  NOTES:
*      None.
*****************************************************************************/
static UINT32 getTrafficSchedulerPolicy(UINT32 tcontIdx,
  UINT32 tsIdx, UINT32 tsMax)
{
    OmciTrafficSched2TcontMode tsMode = OMCI_ONE_T_SCHED_PQ_DIRECT;
    UINT32 policy = OMCI_SCHEDULE_POLICY_HOL;

    tsMode = omciCfg_getUsTrSchedMode(tcontIdx);

    switch (tsMode)
    {
        case OMCI_ONE_T_SCHED:
        case OMCI_ONE_T_SCHED_PQ_DIRECT:
        case OMCI_ONE_T_SCHED_SP_TCONT_WRR:
            policy = OMCI_SCHEDULE_POLICY_HOL;
            break;

        case OMCI_ONE_T_SCHED_WRR_TCONT_SP:
            policy = OMCI_SCHEDULE_POLICY_WRR;
            break;

        case OMCI_TWO_T_SCHED:
            /* Always set the first TS instance policy to SP. */
            policy = (tsIdx == 0) ? OMCI_SCHEDULE_POLICY_HOL: \
              OMCI_SCHEDULE_POLICY_WRR;
            break;
        default:
            omciLog_error("Invalid tsMode %d, tcontIdx=%d, tsIdx=%d, tsMax=%d",
              tsMode, tcontIdx, tsIdx, tsMax);
            break;
    }

    return policy;
}

/*****************************************************************************
*  FUNCTION:  addSingleTcontObj
*  PURPOSE:   Add one single T-CONT ME instance to the OMCI MIB.
*  PARAMETERS:
*      meId - OMCI ME id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addSingleTcontObj(UINT32 meId)
{
    TContObject *objP = NULL;
    UINT16 oid = MDMOID_T_CONT;
    CmsRet ret = CMSRET_SUCCESS;

    omciLog_notice("Adding TCont instance %d", meId);

    ret = (CmsRet)omciObj_initObj(oid, (void**)&objP);
    retOnErr("TCont", meId, ret);

    /* Set MEID and attribute values. */

    setObjMeId(objP, meId);
    objP->allocId = omciCfg_get(ani, allocIdInitValue);

    if (omciGetTcontPolicy(tcontPoliciesBufP, omciGetTcontIdxFromMeId(meId))
      == OMCI_TCONT_POL_POLICY_WRR)
    {
        objP->policy = OMCI_SCHEDULE_POLICY_WRR;
    }
    else
    {
        objP->policy = OMCI_SCHEDULE_POLICY_HOL;
    }

    /* Add object to the OMCI MIB. */
    ret = mibWrapper_addObjNoCb(oid, (void*)objP);
    mibWrapper_checkAndFreeObj(objP);
    retOnErr("TCont", meId, ret);

    /* Update OMCI meta data. */
    omciDm_addLinkerMeEntry(oid, meId, OMCI_PHY_US_PQ_MAX);

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  addDefaultTContObjs
*  PURPOSE:   Add T-CONT ME instances to the OMCI MIB.
*  PARAMETERS:
*      priQNumP - number of priority queues.
*      tsNumP - number of traffic schedulers.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addDefaultTContObjs(UINT32 *priQNumP, UINT32 *tsNumP)
{
    CmsRet ret = CMSRET_SUCCESS;
    UINT32 objInst;
    UINT32 meId;
    UINT32 priQNum = 0;
    UINT32 tsNum = 0;
    UsTsInfo tsInfo[OMCI_PHY_US_TS_MAX] = {0};

    *priQNumP = 0;
    *tsNumP = 0;

    for (objInst = 0; objInst < omciCfg_get(ani, numOfTconts); objInst++)
    {
        /* Stop if the port index is greater than system limitation. */
        if (objInst >= OMCI_TCONT_MAX)
        {
            omciLog_error("Invalid objInst=%d, max=%d",
              objInst, OMCI_TCONT_MAX);
            break;
        }

        meId = omciCfg_get(ani, tcontMeId) + objInst;

        ret = addSingleTcontObj(meId);
        retOnErr("TCont", meId, ret);

        /* Create associated traffic scheduler ME instances. */
        ret = addDefaultUsTrafficSchedulerObjs(meId, &tsNum, tsInfo);
        retOnErr("TrafficScheduler", meId, ret);

        /* Create associated priority queues. */
        ret = addDefaultUsPriorityQueueObjs(meId, tsNum, tsInfo, &priQNum);
        retOnErr("PriorityQueue", meId, ret);

        *priQNumP += priQNum;
        *tsNumP += tsNum;
    }

    /* Create AniG Object for the GPON interface. */
    ret = addDefaultAniGObj(OMCI_FIRST_ANIG_MEID);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  addSingleCircuitPackObj
*  PURPOSE:   Add one circuit pack ME instance to the OMCI MIB.
*  PARAMETERS:
*      meId - OMCI ME id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addSingleCircuitPackObj(UINT32 meId)
{
    CircuitPackObject *objP = NULL;
    UINT16 oid = MDMOID_CIRCUIT_PACK;
    UINT32 priQNum = 0;
    UINT32 tsNum = 0;
    CmsRet ret = CMSRET_SUCCESS;

    omciLog_notice("Adding CircuitPack instance %d", (meId & 0x00FF));

    switch (meId)
    {
        case OMCI_CARD_HOLDER_MOCA_MEID:
            /* Create PPTP objects for moca circuit pack type. */
            ret = addDefaultPptpMocaUniGObjs(&priQNum);
            break;
        case OMCI_CARD_HOLDER_POTS_MEID:
            /* Create PPTP objects for voice circuit pack type. */
            ret = addDefaultPptpPotsUniGObjs();
            break;
        case OMCI_CARD_HOLDER_VEIP_MEID:
            /* Create VEIP objects for VEIP circuit pack type. */
            ret = addDefaultVeipUniGObjs(&priQNum);
            break;
        case OMCI_CARD_HOLDER_GPON_MEID:
            /* Create TCONT objects for gpon circuit pack type. */
            ret = addDefaultTContObjs(&priQNum, &tsNum);
            break;
        default:
            if ((meId == CARD_HOLDER_ME_ID(omciCfg_get(eth, gbeSlotId))) ||
              (meId == CARD_HOLDER_ME_ID(omciCfg_get(eth, xgeSlotId))) ||
              (meId == CARD_HOLDER_ME_ID(omciCfg_get(eth, feSlotId))))
            {
                /* Create PPTP objects for Ethernet circuit pack type. */
                ret = addDefaultPptpEthernetUniGObjs(
                  GetCircuitPackSlotId(meId), &priQNum);
            }
            else
            {
                omciLog_error("Unknown cardholder ME id %d", meId);
            }
            break;
    }

    retOnErr("CircuitPack", meId, ret);

    ret = (CmsRet)omciObj_initObj(oid, (void**)&objP);
    retOnErr("CircuitPack", meId, ret);

    /* Set MEID and attribute values. */

    setObjMeId(objP, meId);
    objP->totalTcontBufferNumber = 0;
    objP->totalTrafficSchedulerNumber = 0;

    switch (meId)
    {
        case OMCI_CARD_HOLDER_MOCA_MEID:
            objP->type = OMCI_CPTYPE_MOCA;
            objP->numberOfPorts = omciCfg_get(moca, numOfMocaPorts);
            objP->totalPriorityQueueNumber = priQNum;
            break;
        case OMCI_CARD_HOLDER_POTS_MEID:
            objP->type = OMCI_CPTYPE_POTS;
            objP->numberOfPorts = omciCfg_get(voice, numOfPotsPorts);
            objP->totalPriorityQueueNumber = 0;
            break;
        case OMCI_CARD_HOLDER_VEIP_MEID:
            objP->type = OMCI_CPTYPE_VEIP;
            objP->numberOfPorts = getTotalVeipMeInstNum();
            objP->totalPriorityQueueNumber = priQNum;
            break;
        case OMCI_CARD_HOLDER_GPON_MEID:
            objP->type = omciCfg_get(ani, ponIfType);
            objP->numberOfPorts = OMCI_PHY_GPON_PORT_MAX;
            objP->totalTcontBufferNumber = omciCfg_get(ani, numOfTconts);
            objP->totalPriorityQueueNumber = priQNum;
            objP->totalTrafficSchedulerNumber = tsNum;
            break;
        default:
            if (meId == CARD_HOLDER_ME_ID(omciCfg_get(eth, gbeSlotId)))
            {
                objP->type = OMCI_CPTYPE_10_100_1000_BT;
                objP->numberOfPorts =
                  getEthUniPortNumBySlotId(omciCfg_get(eth, gbeSlotId));
                objP->totalPriorityQueueNumber = priQNum;
            }
            else if (meId == CARD_HOLDER_ME_ID(omciCfg_get(eth, xgeSlotId)))
            {
                objP->type = OMCI_CPTYPE_10G_ETH;
                objP->numberOfPorts =
                  getEthUniPortNumBySlotId(omciCfg_get(eth, xgeSlotId));
                objP->totalPriorityQueueNumber = priQNum;
            }
            else if (meId == CARD_HOLDER_ME_ID(omciCfg_get(eth, feSlotId)))
            {
                objP->type = OMCI_CPTYPE_10_100_BT;
                objP->numberOfPorts =
                  getEthUniPortNumBySlotId(omciCfg_get(eth, feSlotId));
                objP->totalPriorityQueueNumber = priQNum;
            }
            else
            {
                omciLog_error("Unknown cardholder ME id %d", meId);
            }
            break;
    }

    /* Get circuit pack serial number. */
    {
        char buf[BUFLEN_64] = {0};

        snprintf(buf, sizeof(buf), "%02x%02x%02x%02x%02x%02x%02x%02x",
          (UINT8)miscSysCfg.onuSn.serialNum[0],
          (UINT8)miscSysCfg.onuSn.serialNum[1],
          (UINT8)miscSysCfg.onuSn.serialNum[2],
          (UINT8)miscSysCfg.onuSn.serialNum[3],
          (UINT8)miscSysCfg.onuSn.serialNum[4],
          (UINT8)miscSysCfg.onuSn.serialNum[5],
          (UINT8)miscSysCfg.onuSn.serialNum[6],
          (UINT8)miscSysCfg.onuSn.serialNum[7]);

        omciMem_strrep(objP->serialNumber, buf);
    }

    ret = mibWrapper_addObjCb(oid, (void*)objP);
    mibWrapper_checkAndFreeObj(objP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  addSingleCardHolderObj
*  PURPOSE:   Add one card holder ME instance to the OMCI MIB.
*  PARAMETERS:
*      meId - OMCI ME id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addSingleCardHolderObj(UINT32 meId)
{
    CardholderObject *objP = NULL;
    UINT16 oid = MDMOID_CARDHOLDER;
    CmsRet ret = CMSRET_SUCCESS;

    omciLog_notice("Adding Cardholder instance %d", meId);

    ret = (CmsRet)omciObj_initObj(oid, (void**)&objP);
    retOnErr("Cardholder", meId, ret);

    /* Set MEID and attribute values. */

    setObjMeId(objP, meId);

    /* Set expectedPortCount to 0 as defined in G.988. */
    switch (meId)
    {
        case OMCI_CARD_HOLDER_MOCA_MEID:
            objP->actualPlugInUnitType = OMCI_CPTYPE_MOCA;
            objP->expectedPlugInUnitType = OMCI_CPTYPE_MOCA;
            objP->expectedPortCount = 0;
            break;
        case OMCI_CARD_HOLDER_POTS_MEID:
            objP->actualPlugInUnitType = OMCI_CPTYPE_POTS;
            objP->expectedPlugInUnitType = OMCI_CPTYPE_POTS;
            objP->expectedPortCount = 0;
            break;
        case OMCI_CARD_HOLDER_VEIP_MEID:
            objP->actualPlugInUnitType = OMCI_CPTYPE_VEIP;
            objP->expectedPlugInUnitType = OMCI_CPTYPE_VEIP;
            objP->expectedPortCount = 0;
            break;
        case OMCI_CARD_HOLDER_GPON_MEID:
            objP->actualPlugInUnitType = omciCfg_get(ani, ponIfType);
            objP->expectedPlugInUnitType = omciCfg_get(ani, ponIfType);
            objP->expectedPortCount = 0;
            break;
        default:
            if (meId == CARD_HOLDER_ME_ID(omciCfg_get(eth, gbeSlotId)))
            {
                objP->actualPlugInUnitType = OMCI_CPTYPE_10_100_1000_BT;
                objP->expectedPlugInUnitType = OMCI_CPTYPE_10_100_1000_BT;
                objP->expectedPortCount = 0;
            }
            else if (meId == CARD_HOLDER_ME_ID(omciCfg_get(eth, xgeSlotId)))
            {
                objP->actualPlugInUnitType = OMCI_CPTYPE_10G_ETH;
                objP->expectedPlugInUnitType = OMCI_CPTYPE_10G_ETH;
                objP->expectedPortCount = 0;
            }
            else if (meId == CARD_HOLDER_ME_ID(omciCfg_get(eth, feSlotId)))
            {
                objP->actualPlugInUnitType = OMCI_CPTYPE_10_100_BT;
                objP->expectedPlugInUnitType = OMCI_CPTYPE_10_100_BT;
                objP->expectedPortCount = 0;
            }
            else
            {
                omciLog_error("Unknown cardholder ME id %d",
                  MEID(objP));
            }
            break;
    }

    /* Add object to the OMCI MIB. */
    ret = mibWrapper_addObjNoCb(oid, (void*)objP);
    mibWrapper_checkAndFreeObj(objP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  addDefaultCardHolderObjs
*  PURPOSE:   Add card holder ME instances to the OMCI MIB.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addDefaultCardHolderObjs(void)
{
    CmsRet ret = CMSRET_SUCCESS;
    UINT32 objInst = 0;
    UINT32 lastInst = 0;
    UINT32 objInstNbr[OMCI_CARD_HOLDER_NUM_MAX] = {0, 0, 0, 0, 0, 0, 0};

    /* Check whether need to assign multiple slots for ETH UNI ports. */
    if (omciCfg_get(eth, gbeSlotId) != RESERVED_SLOTID)
    {
        objInstNbr[lastInst++] = CARD_HOLDER_ME_ID(omciCfg_get(eth, gbeSlotId));
    }
    if (omciCfg_get(eth, feSlotId) != RESERVED_SLOTID)
    {
        objInstNbr[lastInst++] = CARD_HOLDER_ME_ID(omciCfg_get(eth, feSlotId));
    }
    if (omciCfg_get(eth, xgeSlotId) != RESERVED_SLOTID)
    {
        objInstNbr[lastInst++] = CARD_HOLDER_ME_ID(omciCfg_get(eth, xgeSlotId));
    }
#if defined(SUPPORT_MOCA)
    objInstNbr[lastInst++] = OMCI_CARD_HOLDER_MOCA_MEID;
#endif /* SUPPORT_MOCA */
#if defined(DMP_X_ITU_ORG_VOICE_1)
    if (isVoiceOmciManaged() == TRUE)
    {
        objInstNbr[lastInst++] = OMCI_CARD_HOLDER_POTS_MEID;
    }
#endif /* DMP_X_ITU_ORG_VOICE_1 */
#if defined(DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1)
    objInstNbr[lastInst++] = OMCI_CARD_HOLDER_VEIP_MEID;
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
    objInstNbr[lastInst++] = OMCI_CARD_HOLDER_GPON_MEID;

    for (objInst = 0; objInst < lastInst; objInst++)
    {
#if defined(DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1)
        if ((objInstNbr[objInst] == OMCI_CARD_HOLDER_VEIP_MEID) &&
          (getTotalVeipMeInstNum() == 0))
        {
            continue;
        }
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
        ret = addSingleCardHolderObj(objInstNbr[objInst]);
        retOnErr("Cardholder", objInstNbr[objInst], ret);

        /* add default circuit pack corresponding with card holder */
        ret = addSingleCircuitPackObj(objInstNbr[objInst]);
        retOnErr("CircuitPack", objInstNbr[objInst], ret);
    }

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  addDefaultSoftwareImageObjs
*  PURPOSE:   Add software image ME instances to the OMCI MIB.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addDefaultSoftwareImageObjs(void)
{
    SoftwareImageObject *objP = NULL;
    UINT16 oid = MDMOID_SOFTWARE_IMAGE;
    UINT32 idx;
    char version[OMCI_SWIMAGE_VER_LEN * 2 + 1] = {0};
    int imgVerLen;
    int i;
    UINT16 offset = 0, wrote = 0, max = sizeof(version);
    CmsRet ret = CMSRET_SUCCESS;

    for (idx = 0; idx < OMCI_SW_IMAGE_NUM_MAX; idx++)
    {
        omciLog_notice("Adding SoftwareImage instance %d", idx);

        offset = 0;
        memset(&version, 0x0, sizeof(version));
        imgVerLen = strlen(miscSysCfg.swInfo[idx].imgVersion);
        for (i = 0; i < imgVerLen; i++)
        {
            wrote = snprintf(&version[offset], max - offset, "%.2X",
              miscSysCfg.swInfo[idx].imgVersion[i]);
            offset += wrote;
        }

        ret = (CmsRet)omciObj_initObj(oid, (void**)&objP);
        retOnErr("SoftwareImage", idx, ret);

        /* Set MEID and attribute values. */

        setObjMeId(objP, idx);

        objP->isValid = miscSysCfg.swInfo[idx].isValid;
        objP->isActive = miscSysCfg.swInfo[idx].isActive;
        objP->isCommitted = miscSysCfg.swInfo[idx].isCommitted;

        if (toBypassDevInfo(MDMOID_SOFTWARE_IMAGE, "Version") != TRUE)
        {
            omciMem_strrep(objP->version, version);
        }

        ret = mibWrapper_addObjNoCb(oid, (void*)objP);
        mibWrapper_checkAndFreeObj(objP);
        retOnErr("SoftwareImage", idx, ret);
    }

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  addDefaultHspTdmObjs
*  PURPOSE:   Add ME instances required by the HSP TDM mode to the OMCI MIB.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addDefaultHspTdmObjs(void)
{
    OmciCircuitPackType ponIfType = omciCfg_get(ani, ponIfType);
    Ani2GObject *ani2GObjP = NULL;
    TwdmTdmSystemProfileObject *systemProfileObjP = NULL;
    TwdmTdmChannelObject *channelObjP = NULL;
    UINT16 oid;
    UINT32 meId;
    CmsRet ret = CMSRET_SUCCESS;

    if (isCircuitPackTypeHsp(ponIfType) != TRUE)
    {
        omciLog_debug("ponIfType is %u, not applicable", ponIfType);
        return CMSRET_SUCCESS;
    }

    oid = MDMOID_ANI2_G;
    meId = OMCI_FIRST_ANIG_MEID;

    omciLog_notice("Adding Ani2G ME instance %d", meId);

    ret = (CmsRet)omciObj_initObj(oid, (void**)&ani2GObjP);
    retOnErr("Ani2G", meId, ret);

    /* Set MEID and attribute values. */
    setObjMeId(ani2GObjP, meId);

    ret = mibWrapper_addObjNoCb(oid, (void*)ani2GObjP);
    mibWrapper_checkAndFreeObj(ani2GObjP);
    retOnErr("ani2GObjP", meId, ret);

    oid = MDMOID_TWDM_TDM_SYSTEM_PROFILE;
    meId = ((OMCI_CARD_HOLDER_GPON_MEID & 0xFF) << 8);

    omciLog_notice("Adding TwdmTdmSystemProfile ME instance %d", meId);

    ret = (CmsRet)omciObj_initObj(oid, (void**)&systemProfileObjP);
    retOnErr("TwdmTdmSystemProfile", meId, ret);

    /* Set MEID and attribute values. */
    setObjMeId(systemProfileObjP, meId);

    ret = mibWrapper_addObjNoCb(oid, (void*)systemProfileObjP);
    mibWrapper_checkAndFreeObj(systemProfileObjP);
    retOnErr("TwdmTdmSystemProfile", meId, ret);

    oid = MDMOID_TWDM_TDM_CHANNEL;
    meId = ((OMCI_CARD_HOLDER_GPON_MEID & 0xFF) << 8);

    omciLog_notice("Adding TwdmTdmChannel ME instance %d", meId);

    ret = (CmsRet)omciObj_initObj(oid, (void**)&channelObjP);
    retOnErr("TwdmTdmChannel", meId, ret);

    /* Set MEID and attribute values. */
    setObjMeId(channelObjP, meId);

    /* For HSP TDM, set both actChannelInd and operChannelInd to TRUE. */
    channelObjP->actChannelInd = TRUE;
    channelObjP->operChannelInd = TRUE;

    ret = mibWrapper_addObjNoCb(oid, (void*)channelObjP);
    mibWrapper_checkAndFreeObj(channelObjP);
    retOnErr("TwdmTdmChannel", meId, ret);

    return CMSRET_SUCCESS;
}

#ifdef DMP_X_ITU_ORG_VOICE_1
/*****************************************************************************
*  FUNCTION:  addDefaultVoiceObjs
*  PURPOSE:   Add VoIP config data ME instance to the OMCI MIB.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addDefaultVoiceObjs(void)
{
    CmsRet ret = CMSRET_SUCCESS;

    omciLog_notice("Adding VoIpConfigData instance %d", 0);

    ret = addDefaultGenObject("VoIpConfigData", MDMOID_VO_IP_CONFIG_DATA,
      0, MIBACCESS_NOCALLBACK);
    retOnErr("VoIpConfigData", 0, ret);

    if (omciCfg_get(voice, voiceModelOption) == OMCI_VOIP_PATH_IP)
    {
#if defined DMP_X_ITU_ORG_VOICE_SIP_1
        omciLog_notice("Adding SipConfigPortal instance %d", 0);

        ret = addDefaultGenObject("SipConfigPortal", MDMOID_SIP_CONFIG_PORTAL,
          0, MIBACCESS_NOCALLBACK);
        retOnErr("SipConfigPortal", 0, ret);
#endif /* DMP_X_ITU_ORG_VOICE_SIP_1 */

#if defined (DMP_X_ITU_ORG_VOICE_MGC_1)
        omciLog_notice("Adding MgcConfigPortal instance %d", 0);

        ret = addDefaultGenObject("MgcConfigPortal", MDMOID_MGC_CONFIG_PORTAL,
          0, MIBACCESS_NOCALLBACK);
        retOnErr("MgcConfigPortal", 0, ret);
#endif /* DMP_X_ITU_ORG_VOICE_MGC_1 */
    }

    return CMSRET_SUCCESS;
}

#endif /* DMP_X_ITU_ORG_VOICE_1 */

/*****************************************************************************
*  FUNCTION:  addSingleIpHostObj
*  PURPOSE:   Add one single IP host ME instance to the OMCI MIB.
*  PARAMETERS:
*      meId - OMCI ME id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*    This function uses mibWrapper_addObjCb() to trigger
*    the ipHostConfigDataObject callback function.
*****************************************************************************/
static CmsRet addSingleIpHostObj(UINT32 meId)
{
    IpHostConfigDataObject *objP = NULL;
    UINT16 oid = MDMOID_IP_HOST_CONFIG_DATA;
    UINT8 hostName[25] = {0};
    char *macAddrHexStr = NULL;
    char *hostNameHexStr = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    omciLog_notice("Adding IpHostConfigData instance %d", meId);

    ret = omciUtl_binaryBufToHexString(miscSysCfg.macAddr,
      MAC_ADDR_LEN, &macAddrHexStr);
    gotoOutOnErr("IpHostConfigData", meId, ret);

    ret = omciUtl_binaryBufToHexString(hostName, sizeof(hostName),
      &hostNameHexStr);
    gotoOutOnErr("IpHostConfigData", meId, ret);

    ret = (CmsRet)omciObj_initObj(oid, (void**)&objP);
    retOnErr("IpHostConfigData", meId, ret);

    /* Set MEID and attribute values. */

    setObjMeId(objP, meId);

    omciMem_strrep(objP->macAddress, macAddrHexStr);
    omciMem_strrep(objP->hostName, hostNameHexStr);
    omciMem_strrep(objP->domainName, hostNameHexStr);

    /* Add object to the OMCI MIB. */
    ret = mibWrapper_addObjCb(oid, (void*)objP);
    gotoOutOnErr("IpHostConfigData", meId, ret);

    /* Update OMCI meta data. */
    omciDm_addUniEntry(oid, meId);
    omciDm_addLinkerMeEntry(oid, meId, OMCI_LINKED_ME_NUM_4);

out:
    mibWrapper_checkAndFreeObj(objP);
    omciMem_freeAndNullPtr(hostNameHexStr);
    omciMem_freeAndNullPtr(macAddrHexStr);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  addDefaultIpHostObjs
*  PURPOSE:   Add IP host ME instance to the OMCI MIB.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addDefaultIpHostObjs(void)
{
    CmsRet ret = CMSRET_SUCCESS;
    UINT32 meId = 0;

    for (meId = 1; meId <= OMCI_IP_HOST_MAX; meId++)
    {
        if (addSingleIpHostObj(meId) == CMSRET_SUCCESS)
        {
            /* Create IP host private data (no MIB). */
            ret = omciDm_createIpHostPrivateData((UINT16)meId);
            retOnErr("omciDm_createIpHostPrivateData", meId, ret);

#if (defined(OMCI_TR69_DUAL_STACK) && !defined(DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1))
            /* Refer to NOTES_ON_OMCI_TR69_DUAL_STACK. */
            /* Create TR-069 object that is associated with IpHost. */
            ret = addDefaultGenObject("Tr069MgmtServer",
              MDMOID_TR069_MANAGEMENT_SERVER, meId, 0);
            retOnErr("Tr069MgmtServer", meId, ret);
#endif
        }
    }

    return ret;
}

#ifdef SUPPORT_IPV6
/*****************************************************************************
*  FUNCTION:  addSingleIpv6HostObj
*  PURPOSE:   Add one single IPv6 host ME instance to the OMCI MIB.
*  PARAMETERS:
*      meId - OMCI ME id.
*  RETURNS:
*      CmsRet.
*  NOTES:
*    This function uses mibWrapper_addObjCb() to trigger
*    the ipv6HostConfigDataObject callback function.
*****************************************************************************/
static CmsRet addSingleIpv6HostObj(UINT32 meId)
{
    Ipv6HostConfigDataObject *objP = NULL;
    UINT16 oid = MDMOID_IPV6_HOST_CONFIG_DATA;
    char *macAddrHexStr = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    omciLog_notice("Adding Ipv6HostConfigData instance %d", meId);

    ret = (CmsRet)omciObj_initObj(oid, (void**)&objP);
    retOnErr("Ipv6HostConfigData", meId, ret);

    /* Set MEID and attribute values. */

    setObjMeId(objP, meId);

    ret = omciUtl_binaryBufToHexString(miscSysCfg.macAddr,
      MAC_ADDR_LEN, &macAddrHexStr);
    gotoOutOnErr("Ipv6HostConfigData", meId, ret);

    omciMem_strrep(objP->macAddress, macAddrHexStr);

    /* Add object to the OMCI MIB. */
    ret = mibWrapper_addObjCb(oid, (void*)objP);
    gotoOutOnErr("Ipv6HostConfigData", meId, ret);

    /* Update OMCI meta data. */
    omciDm_addUniEntry(oid, meId);
    omciDm_addLinkerMeEntry(oid, meId, OMCI_LINKED_ME_NUM_4);

out:
    mibWrapper_checkAndFreeObj(objP);
    omciMem_freeAndNullPtr(macAddrHexStr);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  addDefaultIpv6HostObjs
*  PURPOSE:   Add IPv6 host ME instance to the OMCI MIB.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addDefaultIpv6HostObjs(void)
{
    CmsRet ret = CMSRET_SUCCESS;
    UINT32 i = 0;
    UINT32 meId;

    for (i = 1; i <= OMCI_IPV6_HOST_MAX; i++)
    {
        meId = OMCI_IP_HOST_MAX + i;
        if (addSingleIpv6HostObj(meId) == CMSRET_SUCCESS)
        {
            /* Create IPv6 host private data (no MIB). */
            ret = omciDm_createIpv6HostPrivateData((UINT16)meId);
            retOnErr("omciDm_createIpv6HostPrivateData", meId, ret);

#if (defined(OMCI_TR69_DUAL_STACK) && !defined(DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1))
            /* Refer to NOTES_ON_OMCI_TR69_DUAL_STACK. */
            /* Create TR-069 object that is associated with Ipv6Host. */
            ret = addDefaultGenObject("Tr069MgmtServer",
              MDMOID_TR069_MANAGEMENT_SERVER, meId, 0);
            retOnErr("Tr069MgmtServer", meId, ret);
#endif
        }
    }

    return ret;
}

#endif // SUPPORT_IPV6

/*****************************************************************************
*  FUNCTION:  mfgStrToHex
*  PURPOSE:   Convert a null-terminated ASCII string to a zero-padded
*             HEXBINARY string of exactly fieldLen bytes (2 * fieldLen hex
*             characters) suitable for a HEXBINARY attribute.
*  PARAMETERS:
*      srcP - source ASCII string (null-terminated).
*      fieldLen - number of binary bytes in the OMCI attribute.
*      hexStrPP - output: newly allocated hex string (caller must free).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet mfgStrToHex(const char *srcP, UINT32 fieldLen, char **hexStrPP)
{
    UINT8 *bufP = NULL;
    size_t srcLen;
    CmsRet ret = CMSRET_SUCCESS;

    bufP = omciMem_alloc(fieldLen);
    if (bufP == NULL)
    {
        omciLog_error("alloc failed");
        return CMSRET_RESOURCE_EXCEEDED;
    }

    memset(bufP, 0, fieldLen);
    srcLen = strnlen(srcP, fieldLen);
    (void)memcpy_s(bufP, fieldLen, srcP, srcLen);

    ret = omciUtl_binaryBufToHexString(bufP, fieldLen, hexStrPP);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("omciUtl_binaryBufToHexString() failed");
    }

    omciMem_free(bufP);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  updateOnuMfgDataObj
*  PURPOSE:   Populate the OnuMfgData ME (class 456) with manufacturing data
*             stored in miscSysCfg.mfgData.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateOnuMfgDataObj(void)
{
    OnuMfgDataObject *objP = NULL;
    InstanceInfo ii;
    char *mfrHex = NULL;
    char *sn1Hex = NULL;
    char *sn2Hex = NULL;
    char *modHex = NULL;
    char *hwrHex = NULL;
    char *fwrHex = NULL;
    char *macHex = NULL;
    char *mfgDateHex = NULL;

    if (mibWrapper_getObjByOidMeId(MDMOID_ONU_MFG_DATA, 0,
      (void**)&objP, &ii) != TRUE)
    {
        omciLog_error("oidMeId(%u,0) not found", MDMOID_ONU_MFG_DATA);
        return;
    }

    if (mfgStrToHex(miscSysCfg.mfgData.manufacturerName, OMCI_MFG_STR_LEN,
      &mfrHex) != CMSRET_SUCCESS)
    {
        omciLog_error("mfgStrToHex(manufacturerName) failed");
        goto setobj;
    }
    if (mfgStrToHex(miscSysCfg.mfgData.serialNumPart1, OMCI_MFG_STR_LEN,
      &sn1Hex) != CMSRET_SUCCESS)
    {
        omciLog_error("mfgStrToHex(serialNumPart1) failed");
        goto setobj;
    }
    if (mfgStrToHex(miscSysCfg.mfgData.serialNumPart2, OMCI_MFG_STR_LEN,
      &sn2Hex) != CMSRET_SUCCESS)
    {
        omciLog_error("mfgStrToHex(serialNumPart2) failed");
        goto setobj;
    }
    if (mfgStrToHex(miscSysCfg.mfgData.modelName, OMCI_MFG_STR_LEN,
      &modHex) != CMSRET_SUCCESS)
    {
        omciLog_error("mfgStrToHex(modelName) failed");
        goto setobj;
    }
    if (mfgStrToHex(miscSysCfg.mfgData.mfgDate, OMCI_MFG_STR_LEN,
      &mfgDateHex) != CMSRET_SUCCESS)
    {
        omciLog_error("mfgStrToHex(mfgDate) failed");
        goto setobj;
    }
    if (mfgStrToHex(miscSysCfg.mfgData.hwRevision, OMCI_MFG_STR_LEN,
      &hwrHex) != CMSRET_SUCCESS)
    {
        omciLog_error("mfgStrToHex(hwRevision) failed");
        goto setobj;
    }
    if (mfgStrToHex(miscSysCfg.mfgData.fwRevision, OMCI_MFG_STR_LEN,
      &fwrHex) != CMSRET_SUCCESS)
    {
        omciLog_error("mfgStrToHex(fwRevision) failed");
        goto setobj;
    }
    if (omciUtl_binaryBufToHexString(miscSysCfg.mfgData.macAddr,
      OMCI_MACADDR_LEN, &macHex) != CMSRET_SUCCESS)
    {
        omciLog_error("omciUtl_binaryBufToHexString(MAC) failed");
        goto setobj;
    }

setobj:
    if (mfrHex)
    {
        omciMem_strrep(objP->manufacturerName,  mfrHex);
    }
    if (sn1Hex)
    {
        omciMem_strrep(objP->serialNumberPart1, sn1Hex);
    }
    if (sn2Hex)
    {
        omciMem_strrep(objP->serialNumberPart2, sn2Hex);
    }
    if (modHex)
    {
        omciMem_strrep(objP->modelName, modHex);
    }
    if (mfgDateHex)
    {
        omciMem_strrep(objP->manufacturingDate, mfgDateHex);
    }
    if (hwrHex)
    {
        omciMem_strrep(objP->hardwareRevision, hwrHex);
    }
    if (fwrHex)
    {
        omciMem_strrep(objP->firmwareRevision, fwrHex);
    }
    if (macHex)
    {
        omciMem_strrep(objP->macAddress, macHex);
    }

    mibWrapper_setObjNoRclCb(&ii, objP);
    mibWrapper_checkAndFreeObj(objP);

    omciMem_freeAndNullPtr(mfrHex);
    omciMem_freeAndNullPtr(sn1Hex);
    omciMem_freeAndNullPtr(sn2Hex);
    omciMem_freeAndNullPtr(modHex);
    omciMem_freeAndNullPtr(mfgDateHex);
    omciMem_freeAndNullPtr(hwrHex);
    omciMem_freeAndNullPtr(fwrHex);
    omciMem_freeAndNullPtr(macHex);
}

#ifdef OMCIWA_REPORT_TOTAL_QUEUES_AND_SCHEDS_IN_ONU2G

/*****************************************************************************
*  FUNCTION:  sumCircuitPackQueuesAndScheds
*  PURPOSE:   Sum priority queues and traffic schedulers across CircuitPack
*             instances.
*  PARAMETERS:
*      objP - pointer to the CircuitPack object.
*      ctxP - pointer to user context (Onu2GCircuitPackCountCtx).
*  RETURNS:
*      TRUE - continue traversing.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 sumCircuitPackQueuesAndScheds(void *objP, void *ctxP)
{
    CircuitPackObject *cpObjP = (CircuitPackObject*)objP;
    Onu2GCircuitPackCountCtx *cntCtxP = (Onu2GCircuitPackCountCtx*)ctxP;

    if ((cpObjP != NULL) && (cntCtxP != NULL))
    {
        cntCtxP->totalPqNum += cpObjP->totalPriorityQueueNumber;
        cntCtxP->totalTsNum += cpObjP->totalTrafficSchedulerNumber;
    }

    return TRUE;
}

#endif /* OMCIWA_REPORT_TOTAL_QUEUES_AND_SCHEDS_IN_ONU2G */

/*****************************************************************************
*  FUNCTION:  updateOmciObjs
*  PURPOSE:   Update ME instances in default OMCI MIB.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void updateOmciObjs(void)
{
    OnuGObject *onuObjP = NULL;
    Onu2GObject *onu2ObjP = NULL;
    Onu3GObject *onu3ObjP = NULL;
    InstanceInfo ii;

    if (mibWrapper_getObjByOidMeId(MDMOID_ONU_G, 0, (void**)&onuObjP,
      &ii) == TRUE)
    {
        if (toBypassDevInfo(MDMOID_ONU_G, "SerialNumber") != TRUE)
        {
            char buf[BUFLEN_64] = {0};

            snprintf(buf, sizeof(buf), "%02x%02x%02x%02x%02x%02x%02x%02x",
              (UINT8)miscSysCfg.onuSn.serialNum[0],
              (UINT8)miscSysCfg.onuSn.serialNum[1],
              (UINT8)miscSysCfg.onuSn.serialNum[2],
              (UINT8)miscSysCfg.onuSn.serialNum[3],
              (UINT8)miscSysCfg.onuSn.serialNum[4],
              (UINT8)miscSysCfg.onuSn.serialNum[5],
              (UINT8)miscSysCfg.onuSn.serialNum[6],
              (UINT8)miscSysCfg.onuSn.serialNum[7]);

            if (onuObjP->serialNumber)
            {
                omciMem_free(onuObjP->serialNumber);
            }

            onuObjP->serialNumber = omciMem_strdup(buf);
        }

        onuObjP->trafficMgmtOption = omciCfg_get(ani, tmOption);

        mibWrapper_setObjNoRclCb(&ii, onuObjP);
        mibWrapper_checkAndFreeObj(onuObjP);
    }
    else
    {
        omciLog_error("oidMeId(%u,%u) not found", MDMOID_ONU_G, 0);
    }

    if (mibWrapper_getObjByOidMeId(MDMOID_ONU2_G, 0, (void**)&onu2ObjP,
      &ii) == TRUE)
    {
        onu2ObjP->omccVersion = omciCfg_getOmccVersion();
        onu2ObjP->totalGemPortIdNumber = CONFIG_BCM_MAX_GEM_PORTS;
        onu2ObjP->qosConfigFlexibiltiy = OMCI_QOS_FLEXIBILITY;
        onu2ObjP->priorityQueueScaleFactor = OMCI_QUEUE_SCALE_FACTOR;

        /*
         * By default, ONU2_G ME TotalPriorityQueueNumber
         * and TotalTrafficSchedulerNumber report 0 (values are reported
         * per CircuitPack). OMCIWA_REPORT_TOTAL_QUEUES_AND_SCHEDS_IN_ONU2G
         * populates ONU2_G TotalPriorityQueueNumber and
         * TotalTrafficSchedulerNumber with the total count
         * across all CircuitPack ME instances (ANI & UNI).
         */

#ifdef OMCIWA_REPORT_TOTAL_QUEUES_AND_SCHEDS_IN_ONU2G
        {
            Onu2GCircuitPackCountCtx cntCtx = {0, 0};

            /*
             * Sum TotalPriorityQueueNumber and TotalTrafficSchedulerNumber
             * across CircuitPack instances (ANI & UNI).
             */
            mibWrapper_traverseObj(MDMOID_CIRCUIT_PACK, NULL,
              sumCircuitPackQueuesAndScheds, &cntCtx);

            onu2ObjP->totalPriorityQueueNumber = cntCtx.totalPqNum;
            onu2ObjP->totalTrafficSchedulerNumber = cntCtx.totalTsNum;
        }
#else
        onu2ObjP->totalPriorityQueueNumber = 0;
        onu2ObjP->totalTrafficSchedulerNumber = 0;
#endif /* OMCIWA_REPORT_TOTAL_QUEUES_AND_SCHEDS_IN_ONU2G */

        mibWrapper_setObjNoRclCb(&ii, onu2ObjP);
        mibWrapper_checkAndFreeObj(onu2ObjP);
    }
    else
    {
        omciLog_error("oidMeId(%u,%u) not found", MDMOID_ONU2_G, 0);
    }

    if (mibWrapper_getObjByOidMeId(MDMOID_ONU3_G, 0, (void**)&onu3ObjP,
      &ii) == TRUE)
    {
        onu3ObjP->latestRestartReason = getLatestRestartReason();

        mibWrapper_setObjNoRclCb(&ii, onu3ObjP);
        mibWrapper_checkAndFreeObj(onu3ObjP);
    }
    else
    {
        omciLog_error("oidMeId(%u,%u) not found", MDMOID_ONU3_G, 0);
    }

    updateOnuMfgDataObj();
}

/*****************************************************************************
*  FUNCTION:  mibInit_addDefaultGenObject
*  PURPOSE:   Add a ME instance with default values into the default OMCI MIB.
*  PARAMETERS:
*      objName - object name.
*      oid - object id.
*      meId - OMCI ME id.
*      setFlags - set flags.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet mibInit_addDefaultGenObject(char *objName, UINT16 oid, UINT32 meId,
  UINT32 setFlags)
{
    void *objP = NULL;
    CmsRet ret = CMSRET_SUCCESS;

    omciLog_notice("Adding %s instance %d", objName, meId);

    ret = (CmsRet)omciObj_initObj(oid, (void**)&objP);
    retOnErr(objName, meId, ret);

    setObjMeId(objP, meId);

    /* Add object to the OMCI MIB. */
    ret = mibWrapper_addObjEx(oid, (void*)objP, setFlags, NULL);
    mibWrapper_checkAndFreeObj(objP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibInit_initCfgData
*  PURPOSE:   Initialize configuration data used for default OMCI MIB.
*  PARAMETERS:
*      initDataP - pointer to init data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibInit_initCfgData(OmciInitSysCfg *initDataP)
{
    memcpy(&miscSysCfg, initDataP, sizeof(OmciInitSysCfg));

    usPQSizeDefault = owpal_tm_getQueueDefaultSize(omciCfg_get(ani, ponIfType));
}

/*****************************************************************************
*  FUNCTION:  mibInit_updateRunTimeCfgData
*  PURPOSE:   Update the configuration data that may get updated at run-time.
*  PARAMETERS:
*      sysCfgP - pointer to config data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mibInit_updateRunTimeCfgData(OmciInitSysCfg *sysCfgP)
{
    memcpy(&(miscSysCfg.swInfo), &(sysCfgP->swInfo),
      sizeof(miscSysCfg.swInfo));
}

/*****************************************************************************
*  FUNCTION:  mibInit_createDefaultMib
*  PURPOSE:   Build default OMCI MIB.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      When add codes to this function considering that it will be called
*      every time omcid receives MIB RESET message.
*****************************************************************************/
CmsRet mibInit_createDefaultMib(void)
{
    DefaultObjDef *objDefP = NULL;
    UINT32 tcontPoliciesBufLen;
    UINT32 idx;
    CmsRet ret = CMSRET_SUCCESS;

    /* Convert T-CONT policy buffer for later reference. */
    omciMem_freeAndNullPtr(tcontPoliciesBufP);
    ret = omciUtl_hexStringToBinaryBuf(omciCfg_get(ani, tcontPolicies),
       &tcontPoliciesBufP, &tcontPoliciesBufLen);
    if (ret != CMSRET_SUCCESS)
    {
        omciMem_freeAndNullPtr(tcontPoliciesBufP);
        omciLog_error("Could not convert HEXBINARY tcontPolicies, "
          "ret = %d", ret);
        return ret;
    }

    gEthUniInst = 1;

    /* Create single instance MEs defined in defaultObjs[]. */
    for (idx = 0; idx < defaultObjsSize; idx++)
    {
        objDefP = &defaultObjs[idx];
        ret = addDefaultGenObject(objDefP->objName, objDefP->oid,
          objDefP->meId, MIBACCESS_NOCALLBACK);
        gotoOutOnErr(objDefP->objName, objDefP->meId, ret);
    }

    ret = addDefaultSoftwareImageObjs();
    gotoOutOnErr0(ret);

#if defined(ENABLE_ME_DYNA_POWER_MGMT)
    ret = addDefaultPowerMgmtObj();
    gotoOutOnErr0(ret);
#endif /* ENABLE_ME_DYNA_POWER_MGMT */

    ret = addDefaultCardHolderObjs();
    gotoOutOnErr0(ret);

    /* Update the newly created MEs. */
    updateOmciObjs();

    ret = addDefaultHspTdmObjs();
    gotoOutOnErr0(ret);

#ifdef DMP_X_VDSP_OMCI_1
    ret = vdspApi_addDefaultMes(omciSysConfP);
    gotoOutOnErr0(ret);
#endif /* DMP_X_VDSP_OMCI_1 */

#ifdef DMP_X_ITU_ORG_VOICE_1
    if (isVoiceOmciManaged() == TRUE)
    {
        ret = addDefaultVoiceObjs();
        gotoOutOnErr0(ret);
    }
#endif /* DMP_X_ITU_ORG_VOICE_1 */

    ret = addDefaultIpHostObjs();
    gotoOutOnErr0(ret);

#ifdef SUPPORT_IPV6
    ret = addDefaultIpv6HostObjs();
    gotoOutOnErr0(ret);
#endif /* SUPPORT_IPV6 */

out:
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("Failed to add OMCI objects, ret = %d", ret);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mibInit_postInit
*  PURPOSE:   Additional MIB initialization after the MIB creation.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
void mibInit_postInit(void)
{
#if defined(ENABLE_ME_ESC)
    /* Initialize ESC ME table attributes. */
    rutMib_initEscObj();
#endif /* ENABLE_ME_ESC */
}

/*****************************************************************************
*  FUNCTION:  deleteMesByOid
*  PURPOSE:   Callback function on a single oid.
*  PARAMETERS:
*      oid - object id.
*      ctxP - pointer to the user supplied data.
*  RETURNS:
*      TRUE: continue the traversing.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 deleteMesByOid(UINT16 oid, void *ctxP __attribute__((unused)))
{
    OmciMdmOidClassId_t info = {0};
    UINT16 meClass = 0;

    info.mdmOid = oid;
    omciUtl_oidToClassId(&info);
    meClass = info.classId;

    /* A valid OMCI ME class. */
    if (meClass != 0)
    {
        mibWrapper_deleteInstancesByOid(oid);
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  updateSingleDynPwrMgmtObj
*  PURPOSE:   Update the specified object with the input data.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      TRUE - the object attributes are updated.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 updateSingleDynPwrMgmtObj(void *objP, void *dataP)
{
    UBOOL8 ret = (0 != memcmp(objP, dataP, sizeof(DynamicPowerMgmtObject)));

    if (ret)
    {
        OmciPowerMgmt *infoP = &miscSysCfg.powerMgmt;

        /* RW sttributes. */
        ((DynamicPowerMgmtObject*)objP)->maxSleepInterval =
          ((DynamicPowerMgmtObject*)dataP)->maxSleepInterval,
        ((DynamicPowerMgmtObject*)objP)->maxReceiverOffInterval =
          ((DynamicPowerMgmtObject*)dataP)->maxReceiverOffInterval,
        ((DynamicPowerMgmtObject*)objP)->minAwareInterval =
          ((DynamicPowerMgmtObject*)dataP)->minAwareInterval,
        ((DynamicPowerMgmtObject*)objP)->minActiveHeldInterval =
          ((DynamicPowerMgmtObject*)dataP)->minActiveHeldInterval;
        ((DynamicPowerMgmtObject*)objP)->maxiSleepIntervalExtension =
          ((DynamicPowerMgmtObject*)dataP)->maxiSleepIntervalExtension;

        /* RO attributes. */
        ((DynamicPowerMgmtObject*)objP)->powerReductionMgmtCapability =
          infoP->powerReductionMgmtCapability;
        ((DynamicPowerMgmtObject*)objP)->powerReductionMgmtMode =
          infoP->powerReductionMgmtMode;
        ((DynamicPowerMgmtObject*)objP)->itransinit =
          infoP->itransinit;
        ((DynamicPowerMgmtObject*)objP)->itxinit =
          infoP->itxinit;
    }
    return ret;
}

/*****************************************************************************
*  FUNCTION:  updateSingleTcontObj
*  PURPOSE:   Update the specified object with the input data.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      TRUE - the object attributes are updated.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 updateSingleTcontObj(void *objP, void *dataP)
{
    TContObject *tcontObjP = (TContObject*)objP;
    UBOOL8 updatedB = FALSE;

    if (tcontObjP->allocId != ((TContObject*)dataP)->allocId)
    {
        tcontObjP->allocId = ((TContObject*)dataP)->allocId;
        updatedB = TRUE;
    }

    return updatedB;
}

/*****************************************************************************
*  FUNCTION:  updateSingleEthUniObj
*  PURPOSE:   Update the specified object with the input data.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      TRUE - the object attributes are updated.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 updateSingleEthUniObj(void *objP, void *dataP)
{
    PptpEthernetUniObject *ethUniObjP = (PptpEthernetUniObject*)objP;
    UBOOL8 updatedB = FALSE;

    if (ethUniObjP->adminState != ((PptpEthernetUniObject*)dataP)->adminState)
    {
        ethUniObjP->adminState = ((PptpEthernetUniObject*)dataP)->adminState;
        updatedB = TRUE;
    }

    if (ethUniObjP->autoDetectConfig !=
      ((PptpEthernetUniObject*)dataP)->autoDetectConfig)
    {
        ethUniObjP->autoDetectConfig =
          ((PptpEthernetUniObject*)dataP)->autoDetectConfig;
        updatedB = TRUE;
    }

    if (ethUniObjP->loopbackConfig !=
      ((PptpEthernetUniObject*)dataP)->loopbackConfig)
    {
        ethUniObjP->loopbackConfig =
          ((PptpEthernetUniObject*)dataP)->loopbackConfig;
        updatedB = TRUE;
    }

    if (ethUniObjP->maxFrameSize !=
      ((PptpEthernetUniObject*)dataP)->maxFrameSize)
    {
        ethUniObjP->maxFrameSize =
          ((PptpEthernetUniObject*)dataP)->maxFrameSize;
        updatedB = TRUE;
    }

    return updatedB;
}

/*****************************************************************************
*  FUNCTION:  updateSingleUniGObj
*  PURPOSE:   Update the specified object with the input data.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      TRUE - the object attributes are updated.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 updateSingleUniGObj(void *objP, void *dataP)
{
    UniGObject *uniGObjP = (UniGObject*)objP;
    UBOOL8 updatedB = FALSE;

    if (uniGObjP->adminState != ((UniGObject*)dataP)->adminState)
    {
        uniGObjP->adminState = ((UniGObject*)dataP)->adminState;
        updatedB = TRUE;
    }

    return updatedB;
}

/*****************************************************************************
*  FUNCTION:  updateSingleAniGObj
*  PURPOSE:   Update the specified object with the input data.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      TRUE - the object attributes are updated.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 updateSingleAniGObj(void *objP, void *dataP)
{
    AniGObject *aniGObjP = (AniGObject*)objP;
    UBOOL8 updatedB = FALSE;

    if (aniGObjP->sfThr != ((AniGObject*)dataP)->sfThr)
    {
        aniGObjP->sfThr = ((AniGObject*)dataP)->sfThr;
        updatedB = TRUE;
    }

    if (aniGObjP->sdThr != ((AniGObject*)dataP)->sdThr)
    {
        aniGObjP->sdThr = ((AniGObject*)dataP)->sdThr;
        updatedB = TRUE;
    }

    return updatedB;
}

/*****************************************************************************
*  FUNCTION:  updateSingleOnuGObj
*  PURPOSE:   Update the specified object with the input data.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      TRUE - the object attributes are updated.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 updateSingleOnuGObj(void *objP, void *dataP)
{
    OnuGObject *onuGObjP = (OnuGObject*)objP;
    UBOOL8 updatedB = FALSE;

    if (onuGObjP->adminState != ((OnuGObject*)dataP)->adminState)
    {
        onuGObjP->adminState = ((OnuGObject*)dataP)->adminState;
        updatedB = TRUE;
    }

    return updatedB;
}

/*****************************************************************************
*  FUNCTION:  updateSingleCircuitPackObj
*  PURPOSE:   Update the specified object with the input data.
*  PARAMETERS:
*      objP - pointer to the object.
*      dataP - pointer to the input data.
*  RETURNS:
*      TRUE - the object attributes are updated.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 updateSingleCircuitPackObj(void *objP, void *dataP)
{
    CircuitPackObject *cpObjP = (CircuitPackObject*)objP;
    UBOOL8 updatedB = FALSE;

    if (cpObjP->adminState != ((CircuitPackObject*)dataP)->adminState)
    {
        cpObjP->adminState = ((CircuitPackObject*)dataP)->adminState;
        updatedB = TRUE;
    }

    return updatedB;
}

#ifdef ENABLE_ME_8021X_PORT_AUTH
/*****************************************************************************
*  FUNCTION:  addDefaultDot1XPortExtPkgObj
*  PURPOSE:   Add a Dot1X Port Extension Package ME instance to the OMCI MIB.
*  PARAMETERS:
*      meId - ME id (same as the associated PPTP ETH UNI or VEIP).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addDefaultDot1XPortExtPkgObj(UINT32 meId)
{
    Dot1XPortExtensionPackageObject *objP = NULL;
    UINT16 oid = MDMOID_DOT1_X_PORT_EXTENSION_PACKAGE;
    CmsRet ret = CMSRET_SUCCESS;

    omciLog_notice("Adding Dot1XPortExtensionPackage instance %d", meId);

    ret = (CmsRet)omciObj_initObj(oid, (void**)&objP);
    retOnErr("Dot1XPortExtensionPackage", meId, ret);

    setObjMeId(objP, meId);

    ret = mibWrapper_addObjNoCb(oid, (void*)objP);
    mibWrapper_checkAndFreeObj(objP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  updateSingleDot1XPortExtPkgObj
*  PURPOSE:   Update the specified object with the input data.
*  PARAMETERS:
*      objP  - pointer to the object.
*      dataP - pointer to the input data (default values).
*  RETURNS:
*      TRUE if any attribute was updated.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 updateSingleDot1XPortExtPkgObj(void *objP, void *dataP)
{
    Dot1XPortExtensionPackageObject *dot1xObjP =
      (Dot1XPortExtensionPackageObject*)objP;
    Dot1XPortExtensionPackageObject *defP =
      (Dot1XPortExtensionPackageObject*)dataP;
    UBOOL8 updatedB = FALSE;

    if (dot1xObjP->dot1xEnable != defP->dot1xEnable)
    {
        dot1xObjP->dot1xEnable = defP->dot1xEnable;
        updatedB = TRUE;
    }
    if (dot1xObjP->actionRegister != defP->actionRegister)
    {
        dot1xObjP->actionRegister = defP->actionRegister;
        updatedB = TRUE;
    }
    if (dot1xObjP->adminControlledDirections != defP->adminControlledDirections)
    {
        dot1xObjP->adminControlledDirections = defP->adminControlledDirections;
        updatedB = TRUE;
    }
    if (dot1xObjP->quietPeriod != defP->quietPeriod)
    {
        dot1xObjP->quietPeriod = defP->quietPeriod;
        updatedB = TRUE;
    }
    if (dot1xObjP->serverTimeoutPeriod != defP->serverTimeoutPeriod)
    {
        dot1xObjP->serverTimeoutPeriod = defP->serverTimeoutPeriod;
        updatedB = TRUE;
    }
    if (dot1xObjP->keyTransmissionEnabled != defP->keyTransmissionEnabled)
    {
        dot1xObjP->keyTransmissionEnabled = defP->keyTransmissionEnabled;
        updatedB = TRUE;
    }

    return updatedB;
}
#endif /* ENABLE_ME_8021X_PORT_AUTH */

/*****************************************************************************
*  FUNCTION:  mibInit_deleteMib
*  PURPOSE:   Delete the whole OMCI MIB.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
void mibInit_deleteMib(void)
{
    /* Actions before deleting the entire OMCI MIB. One action is to set
     * the default attribute values for the ONU-created ME instances, and
     * let the corresponding ME Set callback handler (instead of the Delete
     * callback handler) handle the device configuration. This is to align
     * the OMCI mwHL/mwLL APIs with the G.988 definition, where the
     * ONU-created ME instances are not created or deleted by the
     * OMCI operations.
     */
    {
        DynamicPowerMgmtObject *defObjP = NULL;

        if (omciObj_initObj(MDMOID_DYNAMIC_POWER_MGMT, (void**)&defObjP)
          == BCMRET_SUCCESS)
        {
            (void)mibWrapper_setObjDataByOidMeId(MDMOID_DYNAMIC_POWER_MGMT,
              OMCI_MEID_ALL, 0, updateSingleDynPwrMgmtObj, defObjP);
        }
        else
        {
            omciLog_error("omciObj_initObj(DynamicPowerMgmtObject) failed");
        }

        omciObj_freeObj((void**)&defObjP);
    }
    {
        TContObject *defObjP = NULL;

        if (omciObj_initObj(MDMOID_T_CONT, (void**)&defObjP)
          == BCMRET_SUCCESS)
        {
            defObjP->allocId = omciCfg_get(ani, allocIdInitValue);
            (void)mibWrapper_setObjDataByOidMeId(MDMOID_T_CONT,
              OMCI_MEID_ALL, 0, updateSingleTcontObj, defObjP);
        }
        else
        {
            omciLog_error("omciObj_initObj(MDMOID_T_CONT) failed");
        }

        omciObj_freeObj((void**)&defObjP);
    }

    {
        PptpEthernetUniObject *defObjP = NULL;

        if (omciObj_initObj(MDMOID_PPTP_ETHERNET_UNI, (void**)&defObjP)
          == BCMRET_SUCCESS)
        {
            (void)mibWrapper_setObjDataByOidMeId(MDMOID_PPTP_ETHERNET_UNI,
              OMCI_MEID_ALL, 0, updateSingleEthUniObj, defObjP);
        }
        else
        {
            omciLog_error("omciObj_initObj(MDMOID_PPTP_ETHERNET_UNI) failed");
        }

        omciObj_freeObj((void**)&defObjP);
    }

    {
        UniGObject *defObjP = NULL;

        if (omciObj_initObj(MDMOID_UNI_G, (void**)&defObjP)
          == BCMRET_SUCCESS)
        {
            (void)mibWrapper_setObjDataByOidMeId(MDMOID_UNI_G,
              OMCI_MEID_ALL, 0, updateSingleUniGObj, defObjP);
        }
        else
        {
            omciLog_error("omciObj_initObj(MDMOID_UNI_G) failed");
        }

        omciObj_freeObj((void**)&defObjP);
    }

#ifdef ENABLE_ME_8021X_PORT_AUTH
    {
        Dot1XPortExtensionPackageObject *defObjP = NULL;

        if (omciObj_initObj(MDMOID_DOT1_X_PORT_EXTENSION_PACKAGE,
          (void**)&defObjP) == BCMRET_SUCCESS)
        {
            (void)mibWrapper_setObjDataByOidMeId(
              MDMOID_DOT1_X_PORT_EXTENSION_PACKAGE,
              OMCI_MEID_ALL, 0, updateSingleDot1XPortExtPkgObj, defObjP);
        }
        else
        {
            omciLog_error(
              "omciObj_initObj(MDMOID_DOT1_X_PORT_EXTENSION_PACKAGE) failed");
        }

        omciObj_freeObj((void**)&defObjP);
    }
#endif /* ENABLE_ME_8021X_PORT_AUTH */

    {
        AniGObject *defObjP = NULL;

        if (omciObj_initObj(MDMOID_ANI_G, (void**)&defObjP)
          == BCMRET_SUCCESS)
        {
            (void)mibWrapper_setObjDataByOidMeId(MDMOID_ANI_G,
              OMCI_MEID_ALL, 0, updateSingleAniGObj, defObjP);
        }
        else
        {
            omciLog_error("omciObj_initObj(MDMOID_ANI_G) failed");
        }

        omciObj_freeObj((void**)&defObjP);
    }

    {
        OnuGObject *defObjP = NULL;

        if (omciObj_initObj(MDMOID_ONU_G, (void**)&defObjP)
          == BCMRET_SUCCESS)
        {
            (void)mibWrapper_setObjDataByOidMeId(MDMOID_ONU_G,
              OMCI_MEID_ALL, 0, updateSingleOnuGObj, defObjP);
        }
        else
        {
            omciLog_error("omciObj_initObj(MDMOID_ONU_G) failed");
        }

        omciObj_freeObj((void**)&defObjP);
    }

    {
        CircuitPackObject *defObjP = NULL;

        if (omciObj_initObj(MDMOID_CIRCUIT_PACK, (void**)&defObjP)
          == BCMRET_SUCCESS)
        {
            (void)mibWrapper_setObjDataByOidMeId(MDMOID_CIRCUIT_PACK,
              OMCI_MEID_ALL, 0, updateSingleCircuitPackObj, defObjP);
        }
        else
        {
            omciLog_error("omciObj_initObj(MDMOID_CIRCUIT_PACK) failed");
        }

        omciObj_freeObj((void**)&defObjP);
    }

    /* Delete ME instances (with valid ME class) in the OMCI MIB. */
    mibWrapper_traverseOids(deleteMesByOid, NULL);

    /* Delete IP host / IPv6 host private data (no MIB). */
    omciDm_deleteAllIpHostPrivateData();
    omciDm_deleteAllIpv6HostPrivateData();

    resetFirstMeId();
}

#if defined(ENABLE_ME_DYNA_POWER_MGMT)
/*****************************************************************************
*  FUNCTION:  addDefaultPowerMgmtObj
*  PURPOSE:   Add Power management ME instance to the OMCI MIB.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
static CmsRet addDefaultPowerMgmtObj(void)
{
    OmciPowerMgmt *infoP = &miscSysCfg.powerMgmt;
    DynamicPowerMgmtObject *objP = NULL;
    UINT16 oid = MDMOID_DYNAMIC_POWER_MGMT;
    CmsRet ret = CMSRET_SUCCESS;

    omciLog_notice("Adding DynaPowerMgmtCtrl instance %d", 0);

    ret = (CmsRet)omciObj_initObj(oid, (void**)&objP);
    retOnErr("DynaPowerMgmtCtrl", 0, ret);

    /* Set MEID and attribute values. */

    setObjMeId(objP, 0);

    objP->powerReductionMgmtCapability = infoP->powerReductionMgmtCapability;
    objP->powerReductionMgmtMode = infoP->powerReductionMgmtMode;
    objP->itransinit = infoP->itransinit;
    objP->itxinit = infoP->itxinit;
    objP->maxSleepInterval = infoP->maxSleepInterval;
    objP->maxReceiverOffInterval = infoP->maxReceiverOffInterval;
    objP->minAwareInterval = infoP->minAwareInterval;
    objP->minActiveHeldInterval = infoP->minActiveHeldInterval;
    objP->maxiSleepIntervalExtension = 0;
    objP->eponCapabilityExtension = 0;
    objP->eponSetupExtension = 0;
    objP->missingConsecutiveBurstsThr = 4;

    /* Add object to the OMCI MIB. */
    ret = mibWrapper_addObjNoCb(oid, (void*)objP);
    mibWrapper_checkAndFreeObj(objP);

    return ret;
}
#endif /* ENABLE_ME_DYNA_POWER_MGMT */
