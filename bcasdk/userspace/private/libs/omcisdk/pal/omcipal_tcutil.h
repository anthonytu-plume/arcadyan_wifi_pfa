/***********************************************************************
 *
 *  Copyright (c) 2021 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2021:proprietary:omcid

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
*      OMCI/Linux tc integration related definitions.
*
*****************************************************************************/

#ifndef _OMCIPAL_TCUTIL_H
#define _OMCIPAL_TCUTIL_H

/* ---- Include Files ----------------------------------------------------- */

#include "omcicmn_defs.h"
#include "omciflow_defs.h"
#include "omci_dm_defs.h"
#include "owsvc_api.h"
#include "omcipal_tcdefs.h"
#include "omcipal_flowutil.h"
#include "bcm_tc.h"
#include <linux/bcm_skb_defines.h>


/* ---- Constants and Types ----------------------------------------------- */

/* skbedit: gem index, queue id, and drop precedence. */
#define TC_GEM_MASK_OFFSET      SKBMARK_PORT_S
#define TC_GEM_MASK             SKBMARK_PORT_M
#define TC_QID_MASK_OFFSET      SKBMARK_Q_S
#define TC_QID_MASK             SKBMARK_Q_M
#define TC_DP_MASK_OFFSET       SKBMARK_DROP_ELIGIBILITY_S
#define TC_DP_MASK              SKBMARK_DROP_ELIGIBILITY_M

/* Maximum number of rules with different preference values. */
#define TC_RULENUM_ANIUS_MAX    190
#define TC_RULENUM_GPONDS_MAX   190
#define TC_RULENUM_GEMDS_MAX    90

#define TC_CHAINID_DEFAULT      BCM_TC_CHAIN_ID_DEFAULT
/* Base chain id on a UNI to avoid the default chain #0. */
#define TC_CHAINID_UNIBASE      BCM_TC_CHAIN_ID_OMCI_BASE

/*
 * DSCP2PBIT chain id on upstream UNI. Value: ((0x1 << 7)).
 */
#define TC_CHAINID_UNIUSDSCP2PBIT (0x80)

/*
 * Post-VLAN action DP chain id on downstream UNI.
 * Refer to TC_CHAINID_UNIDSPM, getTcChainId() and others, make sure
 * the value is unique and does not clash with other chain ids within
 * the same network device.
 * Value: (TC_CHAINID_UNIBASE + (0x1 << 12) + (0x1 << 6))
 * In this implementation, the DP chain is before the PM chain, however
 * the order is interchangeable.
 */
#define TC_CHAINID_UNIDSDP      (0x1041)

/*
 * Drop Precedence chain id on upstream ANI. Value: ((0x1 << 15)).
 * Refer to TC_CHAINID_ANIUSPM, getTcChainId() and others, make sure
 * the value is unique and does not clash with other chain ids within
 * the same network device.
 * In this implementation, the DP chain is before the PM chain, however
 * the order is interchangeable.
 */
#define TC_CHAINID_ANIUSDP      (0x8000)

/* A preference value must be smaller than TC_PREF_MAX. */

/* Preference definitions: upstream direction. */

/*
 * Preferences starting from TC_PREF_UNIUS_VLAN are for rules derived
 * from Extended VLAN or Simple VLAN MEs. Preferences between
 * TC_PREF_UNIUS_BASE and TC_PREF_UNIUS_VLAN are for IGMP/MLD packets.
 */
#define TC_PREF_UNIUS_BASE      1100
#define TC_PREF_UNIUS_CUSTOM    1105
#define TC_PREF_UNIUS_VLAN      1110
#define TC_PREF_UNIUS_DEFAULT   1290
#define TC_PREF_UNIUS_UNMATCH   1295

#define TC_PREF_ANIUS_BASE      1300
#define TC_PREF_ANIUS_DEFAULT   (TC_PREF_ANIUS_BASE + TC_RULENUM_ANIUS_MAX)

/* Preference definitions: downstream direction. */

#define TC_PREF_GPONDS_BASE     100
#define TC_PREF_GPONDS_DEFAULT  (TC_PREF_GPONDS_BASE + TC_RULENUM_GPONDS_MAX)
#define TC_PREF_GEMDS_DEFAULT   60000

/*
 * Preferences starting from TC_PREF_UNIDS_VLAN are for rules derived
 * from Extended VLAN or Simple VLAN MEs.
 * Preferences between TC_PREF_UNIDS_BASE and TC_PREF_UNIDS_IGMPMLD
 * are for multicast frames that need GEM-based filter.
 * Preferences between TC_PREF_UNIDS_IGMPMLD and TC_PREF_UNIDS_VLAN
 * are for IGMP/MLD packets.
 */
#define TC_PREF_UNIDS_BASE      400
#define TC_PREF_UNIDS_IGMPMLD   500
#define TC_PREF_UNIDS_CUSTOM    605
#define TC_PREF_UNIDS_VLAN      610
#define TC_PREF_UNIDS_DEFAULT   790

/*
 * Maximum number of rules with different preference values within each
 * of the UNI-side preference sections above. getTcUniPreference() must
 * reject a ruleIdx at or beyond these limits, otherwise the computed
 * preference would silently spill into the next section.
 */
#define TC_RULENUM_UNIUS_MCAST_MAX   (TC_PREF_UNIUS_CUSTOM - TC_PREF_UNIUS_BASE)
#define TC_RULENUM_UNIUS_CUSTOM_MAX  (TC_PREF_UNIUS_VLAN - TC_PREF_UNIUS_CUSTOM)
#define TC_RULENUM_UNIUS_VLAN_MAX    (TC_PREF_UNIUS_DEFAULT - TC_PREF_UNIUS_VLAN)

#define TC_RULENUM_UNIDS_MCAST_MAX   (TC_PREF_UNIDS_IGMPMLD - TC_PREF_UNIDS_BASE)
#define TC_RULENUM_UNIDS_IGMPMLD_MAX (TC_PREF_UNIDS_CUSTOM - TC_PREF_UNIDS_IGMPMLD)
#define TC_RULENUM_UNIDS_CUSTOM_MAX  (TC_PREF_UNIDS_VLAN - TC_PREF_UNIDS_CUSTOM)
#define TC_RULENUM_UNIDS_VLAN_MAX    (TC_PREF_UNIDS_DEFAULT - TC_PREF_UNIDS_VLAN)

/* Preference definition for matching ingress device. */
#define TC_PREF_UNIDS_INDEV_DEFAULT   1000
#define TC_PREF_ANIUS_INDEV_DEFAULT   1000

/* Preference definitions: bridge. */
#define TC_PREF_BRG_DEFAULT     500

/* Maximum number of Linux tc VLAN actions on an Ethernet flow. */
#define TC_VLAN_ACTION_NUM_MAX  2

#define OMCI_TC_CMD_BATCH_MAX   64

#define OMCI_TC_CMD_FILE        "/var/tmp/omci_tc_cmds"

#define OMCI_IP_CMD_BATCH_MAX   128
#define OMCI_IP_CMD_FILE        "/var/tmp/omci_ip_cmds"

#define TC_CMD_LEN_MAX          BUFLEN_512

/*
 * For simplicity, the OMCI/Linux tc integration implementation does not
 * track the tc commands that have been executed. Therefore, in some cases,
 * the integration code may run the same Linux tc command (such as
 * deleting a chain) more than once, and it is harmless.
 * When tc commands are executed individually, TC_SILENT_OUTPUT can be
 * defined as "2>/dev/null" to suppress the output if the command result
 * can be ignored.
 * When tc commands are executed in batch mode, a Linux tc batch file only
 * accepts plain tc commands, it does not accept chars such as ";" or
 * "2>/dev/null".
 */
#define TC_SILENT_OUTPUT        " "

typedef enum
{
    OMCIPAL_RULETYPE_NORMAL = 0,
    OMCIPAL_RULETYPE_IGMPMLD,
    OMCIPAL_RULETYPE_MCAST,
    OMCIPAL_RULETYPE_CUSTOM,
    OMCIPAL_RULETYPE_MAX
} OmciPalVlanRuleType;

typedef enum
{
    OWPAL_FLOW_ACTION_ACCEPT = 0,
    OWPAL_FLOW_ACTION_DROP,
    OWPAL_FLOW_ACTION_MAX
} OwPalFlowDefaultAction;

typedef enum
{
    TC_PREF_TYPE_BASE = 0,
    TC_PREF_TYPE_DEFAULT
} TcPrefType;


/* ---- Macro API definitions --------------------------------------------- */

/*
 * OMCI_PHY_ETHERNET : PM chain and DP chain.
 * OMCI_PHY_VEIP     : DP chain.
 * OMCI_PHY_IPHOST   : no PM chain, no DP chain.
 */
#define isPhyUniPmChainAllowed(_pt) \
  ((_pt) == OMCI_PHY_ETHERNET)
#define isPhyUniDpChainAllowed(_pt) \
  (((_pt) == OMCI_PHY_ETHERNET) || ((_pt) == OMCI_PHY_VEIP))
#define isPhyPortDpChainAllowed(_pt) \
  (((_pt) == OMCI_PHY_ETHERNET) || ((_pt) == OMCI_PHY_VEIP) || \
   ((_pt) == OMCI_PHY_TCONT) || ((_pt) == OMCI_PHY_GPON))

/* UNI related definitions. */

/*
 * Notes on Virtual forwarder driver and virtual interface (NOTES_ON_VIF):
 *
 * There are several types of UNI interfaces in the OMCI data model, such as
 * Ethernet, VEIP, and IP host. In the OMCI/Linux tc integration, the VEIP
 * case, the IP host case, and the Ethernet UNI cases are different:
 *
 * - VEIP:
 *   * There is no Linux bridge between GPON_DEV_IFNAME and VEIP.
 *   * The VEIP interface is a virtual interface created on top of
 *     GPON_DEV_IFNAME, using the Broadcom virtual forwarder driver.
 *   * Linux tc rules are configured on VEIP, which is a virtual interface.
 *   * VEIP may have rules configured by both OMCI and Gateway. On a VEIP
 *     interface, OMCI owns all chains/rules in the egress direction (for
 *     VLAN actions), Gateway owns all chains/rules in the ingress
 *     direction (for redirecting traffic from veip0 to veip0.x).
 *     Mixed OMCI/Gateway ownership in the same direction on the same
 *     interface should be avoided.
 *
 * - IP host:
 *   * There is a Linux bridge between GPON_DEV_IFNAME and the IP host.
 *   * A virtual interface for an IP host is created on top of a Linux
 *     bridge, using the Broadcom virtual forwarder driver.
 *   * Linux tc rules are configured on IP host, which is a virtual interface.
 *
 * - Ethernet UNIs:
 *   * There is a Linux bridge between GPON_DEV_IFNAME and the UNI.
 *   * A virtual interface is created on top of the network interface
 *     that represents the physical UNI, using the Broadcom virtual forwarder
 *     driver. The virtual interface is connected to a Linux bridge.
 *   * Linux tc rules are configured on the physical UNI, not the virtual
 *     interface associated with the UNI.
 *
 * Unlike a "normal" network device that supports both ingress/egress
 * directions in the Linux tc configuration, the virtual forwarder driver
 * does not support the ingress direction. What this means is upstream
 * rules and downstream rules will have to be distinguished by some criteria
 * other than ingress/egress (consider cases upstream and downstream flows
 * have the same VLAN but need different actions). The issue is unique for
 * the VEIP interface. The approach used in this implementation is -
 * - For downstream rules, match "indev" and goto a distinct DS chain Y
 *   separated from the default chain #0. Inside DS chain Y, go to base
 *   chain Z for the normal traffic, and a multicast GEM chain to control
 *   the downstream tagging of multicast frames from the multicast GEM port.
 * - For upstream rules, assign with lower priorities, so that downstream
 *   rules (with indev information) are always matched before upstream
 *   rules.
 */

#define getTcUniFlowDir(_phyType, _flowDir) \
  ((isPhyUniVeip(_phyType) || isPhyUniIpHost(_phyType)) ? \
   ((_flowDir == OMCI_FLOW_UPSTREAM) ? TC_EGRESS_NAME : TC_EGRESS_NAME) : \
   ((_flowDir == OMCI_FLOW_UPSTREAM) ? TC_INGRESS_NAME : TC_EGRESS_NAME))

#define getVfrwdFlowDir() TC_EGRESS_NAME

#define getTcUniDevName(_phyType, _devIfNameP, _virtIfNameP) \
  ((isPhyUniIpHost((_phyType)) == TRUE) ? (_virtIfNameP) : (_devIfNameP))

#define sendLinuxTcCmd(_t, _c)    tcUtl_saveTcCmdInBatchFile(_t, _c)
#define flushTcCmds()             tcUtl_flushTcCmdsInBatchFile()

/*
 * sendLinuxIpDelCmd — batch an 'ip link del' during MIB reset.
 * DELETION ONLY: creation must remain synchronous so the interface exists
 * before any TC rules referencing it are flushed.
 */
#define sendLinuxIpDelCmd(_t, _c) tcUtl_saveIpCmdInBatchFile(_t, _c)
#define flushIpCmds()             tcUtl_flushIpCmdsInBatchFile()

#define setOffloadTrigger() \
{ \
    if (owpal_l2data_getL2ProvMode() == TRUE) \
    { \
        tcUtl_setOffloadTrigger(); \
    } \
}

#define printLinuxTcCmd(_d, _s) tcUtl_printLinuxTcCmd(_d, _s)


/* ---- Function Prototypes ----------------------------------------------- */

void tcUtl_setQdiscModeOnDev(char *devIfNameP, UBOOL8 enableMode);

void tcUtl_deleteChain(char *devIfNameP, char *dir, UINT16 chainId);
void tcUtl_addGotoChainOnDev(char *devIfNameP, char *tcDirNameP,
  char *inDevIfNameP, UINT16 fromChainId, UINT16 toChainId, UINT32 pref);

void tcUtl_clearOmciManagedChainsOnUni(OmciUniTp_t *uniPortP, char *devIfNameP);
void tcUtl_clearOmciManagedChainsOnGponDev(void);

void tcUtl_dumpAllRules(void);

void tcUtl_setDefaultEthUniCfgOnLanBrg(OmciUniTp_t *uniPortP, char *devIfNameP);
void tcUtl_setDefaultUsRedirRuleOnUni(OmciUniTp_t *uniPortP,
  char *devIfNameP, char *virtIfNameP);
void tcUtl_setDefaultDsPmRuleOnUni(OmciUniTp_t *uniPortP, char *devIfNameP);
void tcUtl_setDefaultDsDpRuleOnUni(OmciUniTp_t *uniPortP, char *devIfNameP);
void tcUtl_setDefaultUsDpPmRulesOnGponDev(void);

void tcUtl_configBrgVirtualInterface(char *devIfNameP, char *virtIfNameP,
  UBOOL8 createFlag);

/* ANI related functions. */

void tcUtl_addUsBrgChainOnGponDev(OmciPhyInfo_t *aniPortP,
  OmciAniInfo_t *aniInfoP, OmciUniTp_t *uniPortP, OmciUniInfo_t *uniInfoP);
void tcUtl_addDsGemRuleOnGponDev(OmciPhyInfo_t *aniPortP);
void tcUtl_delDsGemRuleOnGponDev(OmciPhyInfo_t *aniPortP);
void tcUtl_delDsAniTagRulesByGemBrg(OmciPhyInfo_t *aniPortP,
  OmciAniInfo_t *aniInfoP, OmciPhyInfo_t *brgInfoP);
void tcUtl_resetDsGemRulesOnGponDev(OmciPhyInfo_t *aniPortP,
  OmciAniInfo_t *aniInfoP, OmciUniTp_t *uniPortP, OmciUniInfo_t *uniInfoP);

void tcUtl_addSinglRuleOnAni(OmciPhyInfo_t *aniPortP, OmciFLowDirection flowDir,
  OmciAniInfo_t *aniInfoP, UINT16 ruleIdx, OmciPathFlow_t *pathFlowP,
  OmciUniTp_t *uniPortP, OmciUniInfo_t *uniInfoP, UBOOL8 isDefaultRule);
void tcUtl_addDefaultUsDropRuleOnAni(OmciPhyInfo_t *aniPortP,
  OmciAniInfo_t *aniInfoP, UINT16 ruleIdx, OmciUniTp_t *uniPortP,
  OmciUniInfo_t *uniInfoP);
void tcUtl_delAniTagRulesByGem(OmciPhyInfo_t *aniPortP);

/* UNI related functions. */

void tcUtl_configVeipInterface(UBOOL8 createFlag);

void tcUtl_addBaseChainsOnRealUni(OmciPhyInfo_t *uniPortP, char *uniIfNameP);
void tcUtl_addBaseChainsOnOtherUni(OmciPhyInfo_t *uniPortP, char *uniIfNameP,
  char *inDevIfNameP);

void tcUtl_addDsMcastGemRulesOnUni(OmciPhyInfo_t *uniPortP, char *uniIfNameP,
  OmciPhyInfo_t *aniPortP);
void tcUtl_delDsMcastGemRulesOnUni(OmciPhyInfo_t *uniPortP, char *uniIfNameP,
  OmciPhyInfo_t *aniPortP);

void tcUtl_setBaseChainDefaultRuleOnUni(OmciPhyInfo_t *uniPortP, char *devIfNameP,
  char *virtIfNameP, OmciFLowDirection flowDir, OwPalFlowDefaultAction action,
  UINT32 pref);
void tcUtl_addSingleRuleOnUni(OmciPhyInfo_t *uniPortP, char *devIfNameP,
  char *virtIfNameP, OmciFLowDirection flowDir, OmciPalVlanRuleType ruleType,
  UINT16 ruleIdx, OmciPathFlow_t *pathFlowP);
void tcUtl_delBaseChainRulesOnUni(OmciPhyInfo_t *uniPortP, char *uniIfNameP);

void tcUtl_setUsDscp2PbitRulesOnUni(OmciPhyInfo_t *uniPortP,
  OmciUniInfo_t *uniInfoP);
void tcUtl_clearUsDscp2PbitRulesOnUni(OmciPhyInfo_t *uniPortP,
  OmciUniInfo_t *uniInfoP);
UBOOL8 tcUtl_isDscp2PbitActionSupported(OmciPathFlow_t *pathFlowP);

/* Misc. */

void tcUtl_setRedirRulesOnBrgIf(char *devIfNameP, char *redirDevNameP,
  char *tcDirNameP, OmciFLowDirection flowDir, UINT32 pref);
char *tcUtl_getTcUniRedirDevName(OmciPhyInfo_t *phyInfoP, char *devIfNameP,
  char *virtIfNameP);

void tcUtl_saveTcCmdInBatchFile(char *task, char *cmdP);
void tcUtl_flushTcCmdsInBatchFile(void);
void tcUtl_saveIpCmdInBatchFile(char *task, char *cmdP);
void tcUtl_flushIpCmdsInBatchFile(void);
void tcUtl_setCmdPrintMode(UBOOL8 enableMode);
void tcUtl_printLinuxTcCmd(char *dirP, char *cmdP);
void tcUtl_setOffloadTrigger(void);


#endif /* _OMCIPAL_TCUTIL_H */
