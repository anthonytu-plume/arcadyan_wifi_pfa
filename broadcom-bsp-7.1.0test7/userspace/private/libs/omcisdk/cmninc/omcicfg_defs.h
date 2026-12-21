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
*      Constants and Macros related to BCM OMCI initial configuration.
*
*****************************************************************************/

#ifndef _OMCICFG_DEFS_H_
#define _OMCICFG_DEFS_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "omci_msg.h"
#include "omcicmn_defs.h"


/* ---- Constants and Types ----------------------------------------------- */

/* Bitfields of OmciSystem.TcontPolicies array element. */

/* Scheduling policy: 0 - SP, 1 - WRR, 2 - WFQ */
#define OMCI_TCONT_POL_POLICY_MASK   0x3000
#define OMCI_TCONT_POL_POLICY_DISP   12

#define OMCI_TCONT_POL_POLICY_SP     0
#define OMCI_TCONT_POL_POLICY_WRR    1
#define OMCI_TCONT_POL_POLICY_WFQ    2

/* Number of PQs assigned to T-CONT - mask */
#define OMCI_TCONT_POL_PQN_MASK      0x003F
/* Number of PQs assigned to T-CONT - displacement */
#define OMCI_TCONT_POL_PQN_DISP      0

/* Number of SP queues assigned to T-CONT - mask */
#define OMCI_TCONT_POL_SPQN_MASK     0x0FC0
/* Number of SP queues assigned to T-CONT - displacement */
#define OMCI_TCONT_POL_SPQN_DISP     6

/*
 * Traffic Scheduler to T-CONT association Mode
 */
typedef enum
{
    /* All PQs are connected to T-CONT directly. */
    OMCI_ONE_T_SCHED_PQ_DIRECT = 0,
    /* All PQs are connected to one scheduler, then to the T-CONT. */
    OMCI_ONE_T_SCHED,
    /* One WRR scheduler with T-CONT policy set to SP. */
    OMCI_ONE_T_SCHED_WRR_TCONT_SP,
    /* One SP scheduler with T-CONT policy set to WRR. */
    OMCI_ONE_T_SCHED_SP_TCONT_WRR,
    /* Two schedulers with T-CONT, one SP, one WRR. */
    OMCI_TWO_T_SCHED
} OmciTrafficSched2TcontMode;

// 0: Skip setting SKB mark queue.
// 1. Set queue ID = packet pbit value. The queue setting is done in the VLAN
// driver when the packet traverses the Linux kernel. This option is
// obsolete.
// 2. Set queue ID = packet pbit value. The queue setting is done in OMCISDK
// by multiplying classification rules (Linux tc) with filter-pbits fields.
// This approach is suitable for both SFU and ONU/RG. However, note the
// number of rules may be multiplied by 8 (possible pbits values) in some
// cases, and may not be the most optimized solution.

typedef enum
{
    OMCI_DS_INVALID_QUEUE_ACTION_NONE = 0,
    OMCI_DS_INVALID_QUEUE_ACTION_PBIT,
    OMCI_DS_INVALID_QUEUE_ACTION_PBIT_EXT
} OmciDsInvalidQAction;

// Reference: [ITU-T G.988] 6.4 Voice over IP management.
typedef enum
{
    OMCI_VOIP_PATH_OMCI = 0,
    OMCI_VOIP_PATH_IP
} OmciVoipPathType;

// Reference: [ITU-T G.988]. Certain ME and attribute definitions,
// such as the un-assigned alloc-id value, are different between G.984
// (0xff or 0xffff) and G.987 systems (0xffff).
typedef enum
{
    OMCI_PON_APP_TYPE_984 = 0,
    OMCI_PON_APP_TYPE_987
} OmciPonAppType;

// Upstream PQ init mode.
// GEM: create T-CONT PQs when the PQ is used by at least one GEM port,
// and T-CONT is assigned with a valid alloc-id. Unused PQs are not created.
// TCONT: create T-CONT PQs when the T-CONT is assigned with a valid alloc-id.
typedef enum
{
    OMCI_USPQ_INIT_GEM = 0,
    OMCI_USPQ_INIT_TCONT
} OmciUsPQInitMode;

/*
 * Extended VLAN RxFrameVlanTagOperTable sorting mode
 *   0 - follow the OLT configuration sequence (write order).
 *   1 - sort on the first 8 bytes (filters) of RxFrameVlanTagOperTable
 *       entries.
 * In the many-to-one rule mapping situation, the sorting mode may change
 * the ONU forwarding behavior. Select the mode according to the expected
 * traffic flow behavior and the OLT implementation. Also refer to
 * swapTagRules() for more details.
 */
typedef enum
{
    OMCI_RFVTO_SORT_NONE = 0,
    OMCI_RFVTO_SORT_FILTER
} OmciRfvtoSortMode;

#define OMCICONF_HELP_STR_ANI \
  "ANI -----------------------------------------------------------------\n" \
  "tcontMeId          : First T-CONT ME ID.                             \n" \
  "numOfTconts        : # of T-CONTs in the OMCI MIB.                   \n" \
  "queueInit          : T-CONT PQ creation options:                     \n" \
  "                     0 - when a PQ is used by at least one GEM port. \n" \
  "                         Unused PQs are not created.                 \n" \
  "                     1 - when T-CONT is assigned with valid Alloc-ID.\n" \
  "numOfTs            : # of traffic schedulers between T-CONT and PQ.  \n" \
  "tcontPolicies      : Bitfields of scheduling policy, # of PQs,       \n" \
  "                     # of SP queues of all T-CONTs.                  \n" \
  "ponAppType         : 0 - G.984, 1 - others.                          \n" \
  "ponIfType          : Ref: 9.1.5 Cardholder.                          \n" \
  "allocIdInitValue   : Ref: 9.2.2 T-CONT, 0xff or 0xffff.              \n" \
  "tmOption           : Ref: 9.1.1 ONU-G.                               \n\n"

/* ANI-side settings for BCM OMCI. */
typedef struct
{
    UINT16 tcontMeId;
    UINT8 numOfTconts;
    OmciUsPQInitMode queueInit;
    UINT8 numOfTs;
    HEXBINARY tcontPolicies;
    OmciPonAppType ponAppType;
    OmciCircuitPackType ponIfType;
    OmciInitAllocIdVal allocIdInitValue;
    OmciTmOption tmOption;
} OmciConfAni;

#define OMCICONF_HELP_STR_ETH \
  "ETH UNI -------------------------------------------------------------\n" \
  "numOfEthPorts      : # of ETH ports in the ONU.                      \n" \
  "numOfVeipPorts     : # of true VEIP ports in the ONU.                \n" \
  "numOfVeipDummyPorts: # of dummy VEIP ports in the ONU.               \n" \
  "numOfXtmUniPorts   : # of XTM UNI ports (represented as PPTP_ETH_UNI \n" \
  "                     or VEIP) in the OMCI MIB. Deprecated.           \n" \
  "ethTypes:          : Bitfields of ETH port type (ONT/RG/RG_ONT).     \n" \
  "veipPptpUni0:      : true - PPTP_ETH_UNI as VEIP enabled.            \n" \
  "veipMeId1          : First true VEIP ME ID.                          \n" \
  "veipMeIdDummy1     : First dummy VEIP ME ID.                         \n" \
  "ethMeId(n)         : Nth ETH UNI ME ID, when ethUniFlexIdMode=true.  \n" \
  "flexIdMode         : true - use ethMeId(n).                          \n" \
  "feSlotId           : Slot ID for FE ETH UNI ports.                   \n" \
  "gbeSlotId          : Slot ID for GE ETH UNI ports.                   \n" \
  "xgeSlotId          : Slot ID for 10G ETH UNI ports.                  \n\n"

/* ETH UNI settings for BCM OMCI. */
typedef struct
{
    UINT8 numOfEthPorts;	
    UINT8 numOfVeipPorts;	
    UINT8 numOfVeipDummyPorts;	
    UINT8 numOfXtmUniPorts;	
    UINT32 ethTypes;	
    UBOOL8 veipPptpUni0;	
    UINT16 veipMeId1;	
    UINT16 veipMeIdDummy1;
    UINT16 ethMeId1;	
    UINT16 ethMeId2;	
    UINT16 ethMeId3;	
    UINT16 ethMeId4;	
    UINT16 ethMeId5;	
    UINT16 ethMeId6;	
    UINT16 ethMeId7;	
    UINT16 ethMeId8;	
    UBOOL8 flexIdMode;	
    UINT32 feSlotId;	
    UINT32 gbeSlotId;	
    UINT32 xgeSlotId;	
} OmciConfEth;

#define OMCICONF_HELP_STR_MOCA \
  "MoCA ----------------------------------------------------------------\n" \
  "numOfMocaPorts     : # of MoCA ports in the OMCI MIB.                \n" \
  "mocaMeId(n)        : Nth MoCA UNI ME ID.                             \n\n"

/* MOCA UNI settings for BCM OMCI. */
typedef struct
{
    UINT8 numOfMocaPorts;	
    UINT16 mocaMeId1;	
    UINT16 mocaMeId2;	
} OmciConfMoca;

#define OMCICONF_HELP_STR_VOICE \
  "Voice ---------------------------------------------------------------\n" \
  "numOfPotsPorts     : # of POTS ports in the OMCI MIB.                \n" \
  "potsMeId(n)        : Nth POTS UNI ME ID.                             \n" \
  "voiceModelOption   : OMCI (0) or IP (1) path.                        \n\n"

/* Voice settings for BCM OMCI. */
typedef struct
{
    UINT8 numOfPotsPorts;	
    UINT16 potsMeId1;	
    UINT16 potsMeId2;	
    OmciVoipPathType voiceModelOption;	
} OmciConfVoice;

#define OMCICONF_HELP_STR_OMCI \
  "OMCI ----------------------------------------------------------------\n" \
  "omccVersion        : Ref: 9.1.2 ONU2-G. 0 - internal version.        \n" \
  "promiscMode        : true - promiscMode on.                          \n" \
  "extMsgSetEnable    : true - extended message set enabled.            \n" \
  "debugFlags         : Trace flags for OMCISDK modules.                \n\n"

/* OMCI protocol settings for BCM OMCI. */
typedef struct
{
    UINT8 omccVersion;	
    UBOOL8 promiscMode;	
    UBOOL8 extMsgSetEnable;	
    UINT32 debugFlags;	
} OmciConfOmci;

#define OMCICONF_HELP_STR_DATAPATH \
  "Datapath ------------------------------------------------------------\n" \
  "mapperDsMode       : true - use 9.3.10 mapper info in DS flow filter.\n" \
  "localXvlanDsMode   : Local extVlan DS mode.                          \n" \
  "                     255 - follow the OLT configuration.             \n" \
  "                     0-8 - apply the local setting.                  \n" \
  "xvlanSortMode      : <0(disable)|1(sort on filter)>                  \n" \
  "xvlanDfltRuleMode  : <0(disable)|1(us)|2(ds)|3(both)>.               \n" \
  "uniDataPathMode    : true - check whether MEs on the ANI-UNI path for\n" \
  "                     the given UNI are updated.                      \n" \
  "                     false - check entire MIB.                       \n" \
  "numOfDSQsPerUni    : # of DS queues per UNI in the OMCI MIB.         \n" \
  "dsInvalidQAction   : <0(skip)|2(extended pbit).                      \n\n"

/* Datapath settings for BCM OMCI. */
typedef struct
{
    UBOOL8 mapperDsMode;	
    UINT8 localXvlanDsMode;	
    OmciRfvtoSortMode xvlanSortMode;	
    OmciFLowDirection xvlanDfltRuleMode;	
    UBOOL8 uniDataPathMode;	
    UINT8 numOfDSQsPerUni;	
    OmciDsInvalidQAction dsInvalidQAction;	
} OmciConfDatapath;

#define OMCICONF_HELP_STR_EQPT \
  "Equipment -----------------------------------------------------------\n" \
  "logicalOnuId       : Ref: 9.1.1 ONU-G.                               \n" \
  "logicalPassword    : Ref: 9.1.1 ONU-G.                               \n" \
  "psk                : Ref: 9.13.11 Enhanced security control.         \n\n"

/* Equipment settings for BCM OMCI. */
typedef struct
{
    HEXBINARY logicalOnuId;	
    HEXBINARY logicalPassword;	
    HEXBINARY psk;	
} OmciConfEqpt;

#define OMCICONF_HELP_STR_MCAST \
  "Multicast -----------------------------------------------------------\n" \
  "hostCtrlMode       : true - Dynamic ACL to lower layer mcast entries,\n" \
  "                     without IGMP/MLD join.                          \n" \
  "joinForceForward   : true - force forwarding,                        \n" \
  "                     false - 'unauthorized join request behaviour'   \n" \
  "                     in 9.3.27.                                      \n\n"

/* Multicast settings for BCM OMCI. */
typedef struct
{
    UBOOL8 hostCtrlMode;	
    UBOOL8 joinForceForward;	
} OmciConfMcast;

#define OMCICONF_HELP_STR_MISC \
  "Misc. ---------------------------------------------------------------\n" \
  "dfltLanBrgName     : RG domain LAN-side bridge name.                 \n" \
  "brgGrpFwdMask      : '/sys/class/net/brx/bridge/group_fwd_mask'.     \n\n"

/* Misc. settings for BCM OMCI. */
typedef struct
{
    char *dfltLanBrgName;
    UINT32 brgGrpFwdMask;
    UINT32 qosOwner;
    UINT32 qosQidPrioMap;
} OmciConfMisc;

#define OMCICONF_HELP_STR_SUMMARY \
  "OMCI configuration file (JSON-format) setting help:\n\n"

/* Settings for BCM OMCI. */
typedef struct
{
    OmciConfAni ani;
    OmciConfEth eth;
    OmciConfMoca moca;
    OmciConfVoice voice;
    OmciConfOmci omci;
    OmciConfDatapath datapath;
    OmciConfEqpt eqpt;
    OmciConfMcast mcast;
    OmciConfMisc misc;
} OmciSysConf;

typedef BcmRet (*OMCICONF_UPDT_CALLBACK)(OmciSysConf *confP);


/* ---- Macro API definitions --------------------------------------------- */

#define omciGetTcontPolicy(tcontPoliciesBufP, tcontIdx) \
  ((((UINT16*)tcontPoliciesBufP)[tcontIdx] & OMCI_TCONT_POL_POLICY_MASK) >> \
  OMCI_TCONT_POL_POLICY_DISP)

#define omciSetTcontPolicy(tcontPoliciesBufP, tcontIdx, policy)                \
  ((UINT16*)tcontPoliciesBufP)[tcontIdx] &= ~OMCI_TCONT_POL_POLICY_MASK; \
  ((UINT16*)tcontPoliciesBufP)[tcontIdx] |=  \
  ((policy << OMCI_TCONT_POL_POLICY_DISP) & OMCI_TCONT_POL_POLICY_MASK);

#define omciGetTcontPrioQueuesNum(tcontPoliciesBufP, tcontIdx) \
  ((((UINT16*)tcontPoliciesBufP)[tcontIdx] & OMCI_TCONT_POL_PQN_MASK) >> \
  OMCI_TCONT_POL_PQN_DISP)

#define omciSetTcontPrioQueuesNum(tcontPoliciesBufP, tcontIdx, numPQ) \
  ((UINT16*)tcontPoliciesBufP)[tcontIdx] &= ~OMCI_TCONT_POL_PQN_MASK; \
  ((UINT16*)tcontPoliciesBufP)[tcontIdx] |=  \
  ((numPQ << OMCI_TCONT_POL_PQN_DISP) & OMCI_TCONT_POL_PQN_MASK);

#define omciGetTcontSpQueuesNum(tcontPoliciesBufP, tcontIdx) \
  ((((UINT16*)tcontPoliciesBufP)[tcontIdx] & OMCI_TCONT_POL_SPQN_MASK) >> \
  OMCI_TCONT_POL_SPQN_DISP)

#define omciSetTcontSpQueuesNum(tcontPoliciesBufP, tcontIdx, numPQ) \
  ((UINT16*)tcontPoliciesBufP)[tcontIdx] &= ~OMCI_TCONT_POL_SPQN_MASK; \
  ((UINT16*)tcontPoliciesBufP)[tcontIdx] |=  \
  ((numPQ << OMCI_TCONT_POL_SPQN_DISP) & OMCI_TCONT_POL_SPQN_MASK);

#define omciSetTcontPoliciesBuf(bufP, bufSize, tcontMax, policy, pqNumPerTcont) \
{ \
  UINT32 idx; \
  memset(tcontPoliciesBufP, 0, bufSize); \
  for (idx = 0; idx < tcontMax; idx++) \
  { \
      omciSetTcontPolicy(bufP, idx, policy); \
      omciSetTcontPrioQueuesNum(bufP, idx, pqNumPerTcont); \
  } \
}


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */


#endif /* _OMCICFG_DEFS_H_ */
