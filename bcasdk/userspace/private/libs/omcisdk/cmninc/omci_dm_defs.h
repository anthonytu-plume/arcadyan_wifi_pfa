/***********************************************************************
 *
 *  Copyright (c) 2016 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2016:proprietary:omcid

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
*      OMCI data model definition header file.
*
*      There are three sets of data in the BCM OMCI solution:
*        a) The G.988-based OMCI MIB.
*        b) The internal meta data, mainly associated with or derived
*           from a).
*        c) The TR-181-based GPON data model, implemented in OMCI SAL.
*
*      The term "OMCI MIB" refers to a); the term "OMCI data model" usually
*      refers to a) and b); and the term "GPON data model" refers to c).
*
*****************************************************************************/

#ifndef _OMCI_DM_DEFS_H
#define _OMCI_DM_DEFS_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcicmn_defs.h"
#include "omcicust_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

#define OMCI_VLAN_TAGS_MAX      2
#define OMCI_ETHFLOW_ANI_MAX    3

typedef enum
{
    OMCI_ETHFLOW_INGRESS = 0,
    OMCI_ETHFLOW_EGRESS
} OmciEthFlowDir;

typedef struct
{
    UINT8 pbits;
    UINT8 dei;
    UINT16 vlanId;
} OmciVlanTag;

/*
 * Classification criteria that identify an Ethernet flow at one
 * specific point in the network (UNI or ANI side) -- direction, tag count,
 * per-tag VID/pbits/dei, etherType, dscp. Unlike OmciPathFlow_t
 * (omciflow_defs.h), an ethFlow is not a rule derived from OMCI
 * configuration; it is either:
 *   - A caller-supplied query ("here is what a frame looks like"), e.g.
 *     via the EtherFlow API (osapi_getOmciL2EthFlows()) or multicast's
 *     internal IGMP-derived tag lookup (printMcastUniVlanInfo()); or
 *   - A derived result ("here is what the frame looks like on the other
 *     side of the UNI/ANI boundary"), computed by rutMib_isPathFlowMatched()
 *     + setEthFlowData() from a matched path flow.
 */
typedef struct
{
    OmciEthFlowDir dir;
    UINT8 nbrOfTags;
    UINT8 dscp;
    UINT16 etherType;
    OmciVlanTag vlanTags[OMCI_VLAN_TAGS_MAX];
} OmciEthFlow;

/*
 * The OmciEthFlows struct defines an ethFlow on the UNI, and one or more
 * associated ethFlows on the ANI. For a given UNI ethFlow, in the upstream
 * direction, only one ANI ethFlow exists; in the downstream direction, it
 * is possible to have more than one ANI ethFlows that are from unicast GEM,
 * multicast GEM, and incidental broadcast GEM, respectively. That is the
 * reason OMCI_ETHFLOW_ANI_MAX is defined as 3.
 * Note even though it is theoretically possible in G.988 to carry a
 * downstream flow over more than one unicast GEM ports, such case is not
 * practical therefore not considered.
 *
 * This is the EtherFlow feature's data structure: a caller populates
 * uniFlow (the query -- an arbitrary, caller-chosen UNI-side ethFlow) and
 * calls osapi_getOmciL2EthFlows()/rutMib_getOmciL2EthFlows(); the OMCI
 * stack walks every GEM/UNI pair, matches uniFlow against each GEM port's
 * upstream path flow filter, and fills in gemPorts[]/aniFlows[] with every
 * ANI-side match, without the caller needing to know any OMCI MIB detail.
 */
typedef struct
{
    OmciObjKey uniPort;
    OmciEthFlow uniFlow;
    UINT32 matchedAniFlowNum;
    UINT32 gemPorts[OMCI_ETHFLOW_ANI_MAX];
    OmciEthFlow aniFlows[OMCI_ETHFLOW_ANI_MAX];
} OmciEthFlows;

/*
 * The OmciUniEthFlow struct defines GEM, UNI, an ethFlow on the ANI (input),
 * and an ethFlow on the UNI (result). Mainly for troubleshooting purpose.
 *
 * This is the mirror image of OmciEthFlows: the known side is the ANI
 * (aniFlow, input) and the derived side is the UNI (uniFlow, result) --
 * used internally by multicast (printMcastUniVlanInfo()) to work out
 * what a given IGMP/MLD-derived ANI-side tag looks like once
 * delivered to the UNI. That caller always sets aniFlow.nbrOfTags to 1
 * ("multicast is mostly 1-tagged in deployment"), which is why the
 * double-tagged case has historically never been exercised through this
 * struct.
 */
typedef struct
{
    UINT32 gemPort;
    OmciEthFlow aniFlow;
    OmciObjKey uniPort;
    UBOOL8 isFlowMatched;
    OmciEthFlow uniFlow;
} OmciUniEthFlow;

typedef enum
{
    OMCI_MF_MODEL_NONE = 0,
    OMCI_MF_MODEL_1_MAP,
    OMCI_MF_MODEL_1_FILTER,
    OMCI_MF_MODEL_1_MAP_FILTER,
    OMCI_MF_MODEL_N_MAP,
    OMCI_MF_MODEL_N_FILTER,
    OMCI_MF_MODEL_N_MAP_FILTER
} OmciMapFilterModelType;

#define OmciMapFilterModelName {"none", "1:M", "1:P", "1:MP", "N:M", "N:P", "N:MP"}

/* ME instances associated with a UNI. */
typedef struct
{
    UINT16 mapperMeId;          /* MapperServiceProfile. */
    UINT16 bpcdMeId;            /* MacBridgePortConfigData. */
    UINT16 mbspMeId;            /* MacBridgeServiceProfile. */
    UINT16 extVlanMeId;         /* ExtendedVlan. */
    UINT16 vlanMeId;            /* VlanTaggingOperationConfigurationData. */
} OmciUniRelatedMeIdList_t;

/* ME instances associated with a GEM. */
typedef struct
{
    UINT16 iwtpMeId;            /* GemInterworkingTp. */
    UINT16 miwtpMeId;           /* MulticastGemInterworkingTp. */
    UINT16 mapperMeId;          /* MapperServiceProfile. */
    UINT16 bpcdMeId;            /* MacBridgePortConfigData. */
    UINT16 mbspMeId;            /* MacBridgeServiceProfile. */
    UINT16 vtfMeId;             /* VlanTaggingFilterData. */
} OmciGemRelatedMeIdList_t;

typedef struct
{
    UINT8 usTagType;
    UINT16 usIgmpTci;
} OmciUsMcastTciInfo_t;

typedef struct
{
    UINT8 dsTagType;
    UINT16 dsMcastTci;
    UINT32 vidListNum;
    UINT16 vidList[MCAST_VID_LIST_MAX];
} OmciDsMcastTciInfo_t;

/* OMCI UNI-side configuration associated with a UNI port. */
typedef struct
{
    /* OMCI config. */

    UBOOL8 isUniVeipUni;
    /* DSCP2PBIT mapping from ExtVlan ME. */
    UBOOL8 hasDscpToPbit;
    OmciDscpPbitMappingInfo_t dscpToPbitCfg;
    UBOOL8 hasSimpleVlan;
    OmciVlanTagOperInfo_t simpleVlanCfg;
    UBOOL8 hasExtVlan;
    OmciExtVlanTagOperInfo_t extVlanCfg;
    UBOOL8 hasUsMcastTci;
    OmciUsMcastTciInfo_t usMcastTciCfg;
    UBOOL8 hasDsMcastTci;
    OmciDsMcastTciInfo_t dsMcastTciCfg;
    UBOOL8 hasIgmpRateLimit;
    UINT32 igmpRate;
    UBOOL8 hasMacLearningDepth;
    UINT32 macLearningDepth;

    /* ONU local settings. */
    UINT8 extVlanDefaultRuleMode;
    UINT8 extVlanLocalDsMode;
} OmciL2DataCfgUni_t;

/*
 * UNI-side termination point id at PAL level. phyType is the physical port
 * type, which can be a physical UNI, VEIP, IP host, etc. phyId is the UNI
 * port OAM index. A UNI-side port is identified by oidMeId at OMCI level,
 * and OmciUniTp_t at PAL level.
 *
 * To clarify a few possible cases:
 * - A physical UNI, represented as PPTP ETH UNI in the OMCI MIB.
 *   -> phyType = OMCI_PHY_ETHERNET.
 * - A physical UNI, represented as VEIP in the OMCI MIB,
 *   such interface can be a SID (FTTdp) or ETH UNI.
 *   -> phyType = OMCI_PHY_ETHERNET.
 * - A Virtual UNI, represented as VEIP in the OMCI MIB.
 *   -> phyType = OMCI_PHY_VEIP.
 * - A Virtual UNI, represented as PPTP ETH UNI in the OMCI MIB.
 *   -> phyType = OMCI_PHY_VEIP.
 *
 * The number of UNI ports and the phyId value range:
 * - OMCI_PHY_ETHERNET: multiple ports, [0, number of Ethernet ports).
 * - OMCI_PHY_VEIP: single port, VEIP_DEV_ID.
 * - OMCI_PHY_IPHOSTV4/OMCI_PHY_IPHOSTV6: single port, derived from ME ID.
 *
 */
typedef OmciPhyInfo_t OmciUniTp_t;

typedef struct
{
    /* OMCI info. */
    UINT16 uniOid;
    UINT32 uniMeId;
    UINT16 bridgeOid;           /* Mapper or MAC bridge related to the UNI. */
    UINT32 bridgeMeId;
    UINT32 bpcdMeId;            /* MAC bridge port related to the UNI. */
    char brgName[OMCI_BRNAME_LEN];
    int brgIdx;                 /* 0-based internally-assigned index. */
    OmciL2DataCfgUni_t omciUniCfg;

    /*
     * TRUE if this is the first GEM loop for uniPortP when
     * it is link with multiple GEM ports. FALSE otherwise.
     */
    UBOOL8 firstAniLoop;

    /* PAL info. */
    char devInterface[OMCI_IFNAME_LEN];
    char vlanInterface[OMCI_IFNAME_LEN];

    /* Results from PAL. */
    UBOOL8 isVlanIfExistCurr;
    UBOOL8 isVlanIfUpCurr;
    UBOOL8 isVlanIfExistNew;
    UBOOL8 isVlanIfUpNew;
} OmciUniInfo_t;

/*
 * OMCI configuration for a GEM related to the Ethernet service (therefore
 * T-CONT and traffic descriptor are not included here. Note it does not
 * include any oidMeId information, as PAL (agnostic to the OMCI MIB) also
 * uses the definition.
 */
typedef struct
{
    UINT16 gemMeId;             /* OMCI GEM ME id. */
    UINT16 portId;              /* GEM port ID. */
    OmciFLowDirection dir;      /* GEM port direction. */
    GemPortType_t portType;     /* GEM port type. */
    UINT16 drvIdx;              /* PAL layer index for the GEM port. */
    UINT16 usPQId;              /* PAL layer queue id. */
    UINT16 dsPQId;              /* PAL layer queue id. */

    /* ONU local settings. */
    UINT32 setDsQOption;
} OmciL2DataCfgGem_t;

/*
 * OMCI ANI-side configuration associated with a GEM.
 * It does not include any oidMeId information, as PAL (agnostic to the OMCI
 * MIB) also uses the definition.
 */
typedef struct
{
    UBOOL8 hasDscpToPbit;
    /* DSCP2PBIT mapping from Mapper ME. */
    OmciDscpPbitMappingInfo_t dscpToPbitCfg;
    UBOOL8 hasPbits;
    UINT8 pbits[OMCI_FILTER_PRIO_NONE];
    UBOOL8 hasTciFilter;
    OmciVlanTciFilterInfo_t vlanTciFilterInfo;

    /* ONU local settings. */
    UINT32 tmOption;
    UBOOL8 mapperDsMode;
} OmciL2DataCfgAni_t;

/* GEM PAL information. */
typedef struct
{
    /* Results from PAL. */
    UBOOL8 isDsGemRuleCreated;
} OmciL2DataGemPalInfo_t;

typedef struct
{
    /*
     * Number of created/current ANI-side downstream rules related to
     * a GEM port. Can be used by PAL for the cleanup purpose before
     * configuring new rules. Note one rule index may represent
     * a group of device-level rules that can be identified by the
     * rule index, and can be created/deleted in a batch.
     */
    UINT16 numOfDsRules;
    UINT16 numOfDefDsRules;
} OmciAniUniPalInfo;

/*
 * ANI-side PAL information. Note the ANI-side interface is 1:1 mapped to
 * an OMCI MAC bridge or Mapper. In other words, an ANI-side interface is
 * shared by multiple GEM ports on the same bridge, and a multicast or
 * a broadcast GEM port may be associated with multiple ANI-interfaces.
 */
typedef struct
{
    /* Input to PAL. */
    char devInterface[OMCI_IFNAME_LEN];
    char vlanInterface[OMCI_IFNAME_LEN];
    UBOOL8 defaultAniRulesCreated;

    /* Results from PAL. */
    UBOOL8 isdefaultAniRulesNewlyCreated;
    UBOOL8 isVlanIfExistCurr;
    UBOOL8 isVlanIfUpCurr;
    UBOOL8 isVlanIfExistNew;
    UBOOL8 isVlanIfUpNew;
    OmciAniUniPalInfo currInfo;
    OmciAniUniPalInfo newInfo;
} OmciL2DataAniPalInfo_t;

/* OMCI info shared by an ANI and UNI pair. */
typedef struct
{
    OmciMapFilterModelType modelType;
    OmciObjKey brgMapper;           /* Mapper or MAC bridge related to a GEM. */
} OmciL2DataCfgAniUni_t;

/*
 * OMCI ANI metadata. The structure can be used along with gemMeId or
 * OmciPhyInfo_t for GEM. Note a multicast/broadcast GEM port may be linked
 * with multiple OMCI bridges.
 */
typedef struct
{
    OmciL2DataCfgGem_t omciGemCfg;          /* OMCI config for the GEM. */
    OmciL2DataGemPalInfo_t palGemInfo;      /* PAL data for the GEM. */
    OmciL2DataCfgAni_t omciAniCfg;          /* OMCI config for related ANI. */
    OmciL2DataCfgAniUni_t omciAniUniCfg;    /* OMCI config for ANI/UNI. */
    OmciL2DataAniPalInfo_t palAniInfo;      /* PAL data for ANI. */
} OmciAniInfo_t;

/* Physical/virtual network interface names associated with an ANI or UNI. */
typedef struct
{
    char devInterface[OMCI_IFNAME_LEN];
    char vlanInterface[OMCI_IFNAME_LEN];
} OmciDmVlanIfNames;

typedef struct
{
    char rxIf[OMCI_IFNAME_LEN];
    char txIf[OMCI_IFNAME_LEN];
} OmciAniUniIfPair;

/*
 * Multicast subscriber info associated with an interface.
 * Reference: G.988 Clause 9.3.29.
 */
typedef struct
{
    UINT32 curMcastBw;
    UINT32 joinMessagesCnt;
    UINT32 bwExceededCnt;
    UINT32 numOfSbrs;
} OmciMcastSbrInfo;

/*
 * Multicast IPv4 subscriber entry.
 * Reference: G.988 Clause 9.3.29.
 */
typedef struct
{
    UINT32 tci;
    UINT32 srcIpAddr;
    UINT32 grpIpAddr;
    UINT32 clientIpAddr;
    UINT32 imputedBw;
    UINT32 joinedTime;
} OmciMcastSbrIpv4Entry;


/* ---- Macro API definitions --------------------------------------------- */

#define isMfModel1ToX(_mf) \
  (((_mf) == OMCI_MF_MODEL_1_MAP) || ((_mf) == OMCI_MF_MODEL_1_FILTER) || \
  ((_mf) == OMCI_MF_MODEL_1_MAP_FILTER))

/* 0xFF is used for OMCI_DONT_CARE. */
#define initEthFlowData(_ethFlow) \
  memset(&(_ethFlow), 0xFF, sizeof(OmciEthFlow))
#define initMcastVidList(_vidList) \
  memset(&(_vidList), 0xFF, sizeof((_vidList)))

/* Operations related to UNI/ANI port/info. */

#define isUniUsMcastTciExist(_uniInfoP) \
  ((_uniInfoP)->omciUniCfg.hasUsMcastTci)
#define isUniDsMcastTciExist(_uniInfoP) \
  ((_uniInfoP)->omciUniCfg.hasDsMcastTci)
#define getUniUsMcastType(_uniInfoP) \
  ((_uniInfoP)->omciUniCfg.usMcastTciCfg.usTagType)
#define getUniUsMcastTci(_uniInfoP) \
  ((_uniInfoP)->omciUniCfg.usMcastTciCfg.usIgmpTci)
#define getUniUsMcastTciCfg(_uniInfoP) \
  (&((_uniInfoP)->omciUniCfg.usMcastTciCfg))
#define getUniDsMcastTciCfg(_uniInfoP) \
  &((_uniInfoP)->omciUniCfg.dsMcastTciCfg)
#define getUniExtVlanDefaultRuleModeCfg(_uniInfoP) \
  ((_uniInfoP)->omciUniCfg.extVlanDefaultRuleMode)
#define getUniExtVlanLocalDsModeCfg(_uniInfoP) \
  ((_uniInfoP)->omciUniCfg.extVlanLocalDsMode)
#define isUniExtVlanExist(_uniInfoP) \
  ((_uniInfoP)->omciUniCfg.hasExtVlan)
#define isUniSimpleVlanExist(_uniInfoP) \
  ((_uniInfoP)->omciUniCfg.hasSimpleVlan)
#define isUniMacLimitExist(_uniInfoP) \
  ((_uniInfoP)->omciUniCfg.hasMacLearningDepth)
#define getUniMacLimitCfg(_uniInfoP) \
  ((_uniInfoP)->omciUniCfg.macLearningDepth)
#define isUniIgmpRateLimitExist(_uniInfoP) \
  ((_uniInfoP)->omciUniCfg.hasIgmpRateLimit)
#define getUniIgmpRateLimitCfg(_uniInfoP) \
  ((_uniInfoP)->omciUniCfg.igmpRate)
#define isUniVeipUni(_uniInfoP) \
  ((_uniInfoP)->omciUniCfg.isUniVeipUni)
#define isUniDscpToPbitExist(_uniInfoP) \
  ((_uniInfoP)->omciUniCfg.hasDscpToPbit)
#define getUniDscpToPbitCfg(_uniInfoP) \
  ((_uniInfoP)->omciUniCfg.dscpToPbitCfg.dscpToPbit)

#define getUniDevInterface(_uniInfoP) \
  ((strlen((_uniInfoP)->devInterface) == 0) ? \
  NULL : ((_uniInfoP)->devInterface))
#define getUniVlanInterface(_uniInfoP) \
  ((strlen((_uniInfoP)->vlanInterface) == 0) ? \
  NULL : ((_uniInfoP)->vlanInterface))
#define getUniVlanExistCurr(_uniInfoP) \
  ((_uniInfoP)->isVlanIfExistCurr)
#define getUniVlanExistNew(_uniInfoP) \
  ((_uniInfoP)->isVlanIfExistNew)
#define getUniVlanStateCurr(_uniInfoP) \
  ((_uniInfoP)->isVlanIfUpCurr)
#define getUniVlanStateNew(_uniInfoP) \
  ((_uniInfoP)->isVlanIfUpNew)
#define getUniBrgMapperIdx(_uniInfoP) \
  ((_uniInfoP)->brgIdx)

#define isGemUcast(_phyInfoP) \
  (((_phyInfoP)->gemPortType == OMCI_SERVICE_UNICAST) ? TRUE : FALSE)
#define isGemMcast(_phyInfoP) \
  (((_phyInfoP)->gemPortType == OMCI_SERVICE_MULTICAST) ? TRUE : FALSE)
#define isGemBcast(_phyInfoP) \
  (((_phyInfoP)->gemPortType == OMCI_SERVICE_BROADCAST) ? TRUE : FALSE)

#define getGemCfg(_aniInfoP) \
  (&((_aniInfoP)->omciGemCfg))
#define getGemMeId(_aniInfoP) \
  ((_aniInfoP)->omciGemCfg.gemMeId)
#define getGemPortId(_aniInfoP) \
  ((_aniInfoP)->omciGemCfg.portId)

#define isDsGemRuleCreated(_aniInfoP) \
  ((_aniInfoP)->palGemInfo.isDsGemRuleCreated)
#define setDsGemRuleCreatedFlag(_aniInfoP, _flag) \
  ((_aniInfoP)->palGemInfo.isDsGemRuleCreated = (_flag))

#define getAniCfg(_aniInfoP) \
  (&((_aniInfoP)->omciAniCfg))
#define getGemDscpToPbit(_aniInfoP, _defaultP) \
  (((_aniInfoP)->omciAniCfg.hasDscpToPbit) ? \
  &((_aniInfoP)->omciAniCfg.dscpToPbitCfg) : _defaultP)
#define getGemPbits(_aniInfoP) \
  (((_aniInfoP)->omciAniCfg.hasPbits) ? \
  ((_aniInfoP)->omciAniCfg.pbits) : NULL)
#define getGemTciFilter(_aniInfoP) \
  (((_aniInfoP)->omciAniCfg.hasTciFilter) ? \
  &((_aniInfoP)->omciAniCfg.vlanTciFilterInfo) : NULL)

#define getOnuTmOption(_aniInfoP) \
  ((_aniInfoP)->omciAniCfg.tmOption)
#define getOnuMapperDsMode(_aniInfoP) \
  ((_aniInfoP)->omciAniCfg.mapperDsMode)
#define getGemBrgMapperId(_aniInfoP) \
  ((_aniInfoP)->omciAniUniCfg.brgMapper.meId)
#define getGemModelType(_aniInfoP) \
  ((_aniInfoP)->omciAniUniCfg.modelType)

#define getAniDevInterface(_aniInfoP) \
  ((strlen((_aniInfoP)->palAniInfo.devInterface) == 0) ? \
  NULL : ((_aniInfoP)->palAniInfo.devInterface))
#define getAniVlanInterface(_aniInfoP) \
  ((strlen((_aniInfoP)->palAniInfo.vlanInterface) == 0) ? \
  NULL : ((_aniInfoP)->palAniInfo.vlanInterface))
#define isDefaultAniRulesCreated(_aniInfoP) \
  ((_aniInfoP)->palAniInfo.defaultAniRulesCreated)
#define isDefaultAniRulesNewlyCreated(_aniInfoP) \
  ((_aniInfoP)->palAniInfo.isdefaultAniRulesNewlyCreated)
#define setDefaultAniRulesNewlyCreated(_aniInfoP) \
  ((_aniInfoP)->palAniInfo.isdefaultAniRulesNewlyCreated = TRUE)

#define getAniVlanExistCurr(_aniInfoP) \
  ((_aniInfoP)->palAniInfo.isVlanIfExistCurr)
#define setAniVlanExistCurr(_aniInfoP, _val) \
  ((_aniInfoP)->palAniInfo.isVlanIfExistCurr = _val)

#define getAniVlanExistNew(_aniInfoP) \
  ((_aniInfoP)->palAniInfo.isVlanIfExistNew)
#define setAniVlanExistNew(_aniInfoP, _val) \
  ((_aniInfoP)->palAniInfo.isVlanIfExistNew = _val)

#define getAniVlanStateCurr(_aniInfoP) \
  ((_aniInfoP)->palAniInfo.isVlanIfUpCurr)
#define setAniVlanStateCurr(_aniInfoP, _val) \
  ((_aniInfoP)->palAniInfo.isVlanIfUpCurr = _val)

#define getAniVlanStateNew(_aniInfoP) \
  ((_aniInfoP)->palAniInfo.isVlanIfUpNew)
#define setAniVlanStateNew(_aniInfoP, _val) \
  ((_aniInfoP)->palAniInfo.isVlanIfUpNew = _val)

#define getAniUniNumOfDsRulesCurr(_aniInfoP) \
  ((_aniInfoP)->palAniInfo.currInfo.numOfDsRules)
#define setAniUniNumOfDsRulesCurr(_aniInfoP, _val) \
  ((_aniInfoP)->palAniInfo.currInfo.numOfDsRules = _val)
#define getAniUniNumOfDefDsRulesCurr(_aniInfoP) \
  ((_aniInfoP)->palAniInfo.currInfo.numOfDefDsRules)
#define setAniUniNumOfDefDsRulesCurr(_aniInfoP, _val) \
  ((_aniInfoP)->palAniInfo.currInfo.numOfDefDsRules = _val)

#define getAniUniNumOfDsRulesNew(_aniInfoP) \
  ((_aniInfoP)->palAniInfo.newInfo.numOfDsRules)
#define setAniUniNumOfDsRulesNew(_aniInfoP, _val) \
  ((_aniInfoP)->palAniInfo.newInfo.numOfDsRules = _val)
#define getAniUniNumOfDefDsRulesNew(_aniInfoP) \
  ((_aniInfoP)->palAniInfo.newInfo.numOfDefDsRules)
#define setAniUniNumOfDefDsRulesNew(_aniInfoP, _val) \
  ((_aniInfoP)->palAniInfo.newInfo.numOfDefDsRules = _val)

#define isIfNameValid(_name) ((_name) && strlen((_name)))

#define getFlowUsDirName() "us"
#define getFlowDsDirName() "ds"
#define getFlowDirName(_dir) \
  (((_dir) == OMCI_FLOW_UPSTREAM) ? "us" : \
  (((_dir) == OMCI_FLOW_DOWNSTREAM) ? "ds" : \
  (((_dir) == OMCI_FLOW_BOTH) ? "both" : "none")))


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */


#endif /* _OMCI_DM_DEFS_H */
