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
*      OMCI helper functions related to Linux tc utility.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include <fcntl.h>
#include <unistd.h>
#include "owsvc_api.h"
#include "ctlutils_api.h"
#include "omcipal_tcutil.h"
#include "omcipal_util.h"
#include "omcipal_sys.h"
#include "omcipm_drv_api.h" /* For bcm_omcipm_rebaseCounters(). */


/* ---- Private Constants and Types --------------------------------------- */

#define TC_CMD_LEN_MAX BUFLEN_512

/*
 * OmciVlanActionType mapping to tc command names. NULL means not supported
 * or not needed. TC_TODO: update when the action is supported by Linux tc.
 */
#define TC_VLAN_ACTION_NAMES \
{ \
    " protocol 0x%x",   /* SET_TPID */          \
    " priority %u",     /* SET_PBITS */         \
    NULL,               /* SET_DEI */           \
    " id %u",           /* SET_VID */           \
    NULL,               /* COPY_TPID */         \
    " priority copy",   /* COPY_PBITS */        \
    NULL,               /* COPY_VID */          \
    NULL,               /* COPY_DEI */          \
    NULL,               /* DSCP2PBITS */        \
}

/* OmciEthActionType_t mapping to tc command names. */
#define TC_VLAN_OP_NAMES \
{ \
    NULL,               /* NONE */              \
    "push",             /* PUSH_TAG */          \
    "pop",              /* POP_TAG */           \
    "modify",           /* MODIFY_TAG */        \
}

/*
 * Command to create/delete virtual interface. Parameters to fill:
 *   <add|del>, <virtif>, <devif>.
 */

#define VIF_CFG_CMD "ip link %s %s link %s type vfrwd"

#define MASKED_MAC_STR_LEN      (MAC_STR_LEN * 2 + 1)
#define MASKED_MCAST_MAC_STR    "ff:ff:ff:ff:ff:ff/01:00:00:00:00:00"

typedef struct
{
    UINT32 cmdNum;
    FILE *fileP;
} OmciTcBatchCtl;


/* ---- Macro API definitions --------------------------------------------- */

#define getTcForwardActionName(_a) ((_a == OWPAL_FLOW_ACTION_ACCEPT) ? \
  TC_ACTION_FORWARD : TC_ACTION_DROP)

/*
 * Note on e_VLAN_ACTION_COPY_PBITS_FROM_TAG: G.988 defines both "copy inner
 * priority" and "copy outer priority". Linux tc supports the copy priority
 * action from the outmost tag, however, it does not support "copy inner
 * priority" for a double-tagged incoming frame.
 */
#define isOmciVlanActionSupportedInTcAction(_type) \
  ((_type == e_VLAN_ACTION_SET_VID) || (_type == e_VLAN_ACTION_SET_PBITS) || \
   (_type == e_VLAN_ACTION_SET_TPID) || \
   (_type == e_VLAN_ACTION_COPY_PBITS_FROM_TAG))

/*
 * OMCI VLAN action type(s) with no corresponding TC action, but implemented
 * differently.
 */
#define isOmciVlanActionSupportedAlt(_type) \
   ((_type) == e_VLAN_ACTION_XLATE_PBITS_FROM_DSCP)

#define getTcDefaultTpid()          0x8100
/*
 * TCDRV_DEPENDENCY: the TPID support in Linux tc is limited to the following.
 */
#define isTpidSupportedInTc(_tpid)  ((_tpid == 0x8100) || (_tpid == 0x88a8))

/* ANI related definitions. */

#define getTcAniDevName(_ifName) (_ifName)

#define getTcAniFlowDir(_flowDir) \
  ((_flowDir == OMCI_FLOW_UPSTREAM) ? TC_EGRESS_NAME : TC_INGRESS_NAME)

#define getTcAniUsPreference(_ruleIdx) \
  ((_ruleIdx >= TC_RULENUM_ANIUS_MAX) ? TC_PREF_INVALID : \
  (TC_PREF_ANIUS_BASE + _ruleIdx))

/* The preference of the default ANI-side rules. */

#define getTcAniUsDefaultPreference(_ruleIdx) \
  (TC_PREF_ANIUS_DEFAULT + _ruleIdx)

/*
 * Preference of a GEM port on GPON_DEV_IFNAME. Applicable in
 * downstream only.
 */
#define getTcAniDsGemPref(_gemIdx) (TC_PREF_GPONDS_BASE + _gemIdx)

/* Map OMCI GEM port index to the value used in tc. */
#define getTcGemVal(_val)       ((PORT_TYPE)(_val << TC_GEM_MASK_OFFSET))

/* Map OMCI qid to the value used in tc. */
#define getTcQidVal(_val)       (_val)

/*
 * From OMCI perspective, TPID is part of the VLAN filter, and treated in
 * the same way as VID and pbits. But in a Linux tc command, the outer TPID
 * needs to be specified before the "flower" keyword. This is the reason
 * that TPID is handled outside of buildFilterVlanCmd().
 */
#define buildFilterVlanCmd(_filterP, _tagIdx, _cmd, _offset, _max, _wrote) \
{ \
    if (!OMCI_IS_DONT_CARE((_filterP)->vid)) \
    { \
        (_wrote) = snprintf(&(_cmd)[(_offset)], (_max) - (_offset), " %s %u", \
          tcFilterVidNames[(_tagIdx)], (_filterP)->vid); \
        (_offset) += (_wrote); \
    } \
 \
    if (!OMCI_IS_DONT_CARE((_filterP)->pbits)) \
    { \
        (_wrote) = snprintf(&(_cmd)[(_offset)], (_max) - (_offset), " %s %u", \
          tcFilterPbitNames[(_tagIdx)], (_filterP)->pbits); \
        (_offset) += (_wrote); \
    } \
 \
    if (!OMCI_IS_DONT_CARE((_filterP)->dei)) \
    { \
        (_wrote) = snprintf(&(_cmd)[(_offset)], (_max) - (_offset), " %s %u", \
          tcFilterDeiNames[(_tagIdx)], (_filterP)->dei); \
        (_offset) += (_wrote); \
    } \
}

#define addMatchMacCmd(_actionStr, _inDevNameP, _redirDevNameP, _tcDirNameP, \
  _flowDir, _pref, _macStr) \
{ \
    char cmd[TC_CMD_LEN_MAX] = {0}; \
    UINT16 offset = 0, wrote = 0, max = TC_CMD_LEN_MAX; \
 \
    wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_MATCH_HDR, \
      (_inDevNameP), TC_INGRESS_NAME, (_pref)); \
    offset += wrote; \
    wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_MATCH_DSTMAC, \
      (_macStr)); \
    offset += wrote; \
    wrote = snprintf(&cmd[offset], max - offset, (_actionStr), \
      (_tcDirNameP), (_redirDevNameP)); \
    offset += wrote; \
    wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT); \
    offset += wrote; \
 \
    printLinuxTcCmd(getFlowDirName((_flowDir)), cmd); \
    sendLinuxTcCmd("omci_pal", cmd); \
 \
    palRuleTrace("brgIfNameP=%s, redirDevNameP=%s, tcDir=%s, flowDir=%s, " \
      "pref=%u, tc_cmd=%s\n", \
      CHECK_INTF_PTR((_inDevNameP)), CHECK_INTF_PTR((_redirDevNameP)), \
      (_tcDirNameP), getFlowDirName((_flowDir)), (_pref), cmd); \
}

/* Debugging. */

#define printPathFlowShort(_flow) \
{ \
    UINT32 ix = 0; \
 \
    if (OMCI_IS_DONT_CARE((_flow)->filter.vlan.nbrOfTags)) \
    { \
        omciPrintf("VLAN Tag filters:    <X>\n"); \
    } \
    else \
    { \
        omciPrintf("VLAN Tag filters:    <%d>\n", \
          (_flow)->filter.vlan.nbrOfTags); \
    } \
 \
    for (ix = 0; ix < (_flow)->action.ethActionIx; ++ix) \
    { \
        omciPrintf("ETH action[%d]:       <%s>\n", \
          ix, tcVlanOpNames[(_flow)->action.ethAction[ix]]); \
    } \
}

/* Show rules on a network device.
 * Let the calling process to read and print the "tc" command output.
 * This ensures orderly display of data when the output results from
 * both the calling process and the child process ("tc") are redirected.
 */
#define showDevRules(_name, _dir) \
{ \
    char cmd[TC_CMD_LEN_MAX] = {0}; \
    char buf[BUFLEN_512] = {0}; \
    FILE *fp = NULL; \
 \
    omciPrintf("\n-----------------------------------------------------"); \
 \
    snprintf(&cmd[0], sizeof(cmd), TC_FILTER_SHOW, _name, _dir); \
    omciPrintf("\n  tc_cmd=\"%s\"\n", cmd); \
    omciPrintf("\n"); \
    if ((fp = popen(cmd, "r")) != NULL) \
    { \
        while (fgets(buf, sizeof(buf), fp) != NULL) \
        { \
            omciPrintf("%s", buf); \
        } \
        (void)pclose(fp); \
    } \
}

/*
 * The Linux tc process is slow to start. Therefore, running many tc commands
 * can introduce major delays. In addition, the system() command, or other
 * approaches that will create a new child process, such as fork() or
 * posix_spawn(), is expensive. When Linux tc is invoked repetitively for
 * many commands, it may have an impact on the application performance.
 * To put it in the perspective, on a particular CPU, running one system()
 * command may cost ~ 0.1-0.3 ms, while running one tc shell command may cost
 * ~ 1-3 ms.
 * For the sake of better performance, instead of using system() to run Linux
 * tc commands one at a time, the approach here is to create a batch file
 * that may have up to OMCI_TC_CMD_BATCH_MAX tc commands, and then invoke
 * the Linux tc process with the batch file as input argument. As such,
 * a single invocation of the tc process may execute many commands.
 */

#define tcBatchCmdCtrlReset() \
{ \
    tcBatchCmdCtl.cmdNum = 0; \
    tcBatchCmdCtl.fileP = NULL; \
}

#define runTcBatchCmds() \
{ \
    char cmd[TC_CMD_LEN_MAX] = {0}; \
    UINT16 offset = 0, wrote = 0, max = TC_CMD_LEN_MAX; \
    int __unused_ret __attribute__((unused)); \
 \
    wrote = snprintf(&cmd[offset], max - offset, TC_RUN_FORCE_BATCH, \
      OMCI_TC_CMD_FILE); \
    offset += wrote; \
    wrote = snprintf(&cmd[offset], max - offset, " 2>/dev/null"); \
 \
    __unused_ret = system(cmd); \
}


/* ---- Private Function Prototypes --------------------------------------- */

static UINT16 getTcFilterTpid(UINT16 inputTpid);
static UINT16 getTcUniPreference(OmciPalVlanRuleType ruleType,
  OmciFLowDirection flowDir, UINT16 ruleIdx);
static UINT16 getTcChainId(OmciPhyInfo_t *phyInfoP, OmciFLowDirection flowDir);
static UINT16 getDsMcastChainId(OmciPhyInfo_t *phyInfoP);
static UINT16 getDsInDevChainId(OmciPhyInfo_t *phyInfoP);

static void getTcAniDsRedirectDev(OmciAniInfo_t *aniInfoP, OmciUniTp_t *uniPortP,
  OmciUniInfo_t *uniInfoP, char **devIfNamePP, char **dirNamePP);
static UINT32 getNumberOfEthActionType(OmciPathFlow_t *pathFlowP,
  OmciEthActionType_t ethActionType);
static BcmRet validatePathFlow(OmciFLowDirection flowDir,
  OmciPathFlow_t *pathFlowP);
static UINT16 buildSingleEthActionCmd(OmciPathFlow_t *pathFlowP, char *cmd,
  UINT16 cmdLen);
static UINT16 buildVlanActionCmd(OmciPathFlow_t *pathFlowP, char *cmd,
  UINT16 cmdLen);


/* ---- Private Variables ------------------------------------------------- */

/* Linux tc keywords. */
static char *tcVlanActionNames[] = TC_VLAN_ACTION_NAMES;
static char *tcVlanOpNames[] = TC_VLAN_OP_NAMES;
static char *tcFilterEthTypeNames[] = TC_FILTER_ETHTYPE_NAMES;
static char *tcFilterVidNames[] = TC_FILTER_VID_NAMES;
static char *tcFilterPbitNames[] = TC_FILTER_PBIT_NAMES;
static char *tcFilterDeiNames[] = TC_FILTER_DEI_NAMES;
static char *omciVlanActionName[] = OMCI_VLAN_ACTION_NAME;

/* Note: Access serialized by top-level OMCI MIB lock (see omcimib_wrap.h). */
static UBOOL8 tcPrintMode = FALSE;
static OmciTcBatchCtl tcBatchCmdCtl = {0, NULL};
static OmciTcBatchCtl ipBatchCmdCtl = {0, NULL};


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  getTcFilterTpid
*  PURPOSE:   Check input TPID and derive the TPID used in Linux tc command.
*  PARAMETERS:
*      inputTpid - input TPID.
*  RETURNS:
*      TPID to be used in Linux tc command.
*  NOTES:
*      None.
*****************************************************************************/
static UINT16 getTcFilterTpid(UINT16 inputTpid)
{
    UINT16 tpid = getTcDefaultTpid();

    /*
     * Use the input TPID if it is supported by Linux tc, otherwise,
     * Use the default TPID.
     */
    if (!OMCI_IS_DONT_CARE(inputTpid))
    {
        if (isTpidSupportedInTc(inputTpid) == TRUE)
        {
            tpid = inputTpid;
        }
        else
        {
            /* TCDRV_DEPENDENCY. */
            omciLog_error("TC: Filtering on TPID 0x%04x not supported",
              inputTpid);
        }
    }

    return tpid;
}

/*****************************************************************************
*  FUNCTION:  getTcUniPreference
*  PURPOSE:   Get Linux tc preference for rules on a UNI port.
*  PARAMETERS:
*      ruleType - A "normal" or "multicast" rule.
*      flowDir - upstream or downstream.
*      ruleIdx - OMCI rule index.
*  RETURNS:
*      Linux tc preference.
*  NOTES:
*      None.
*****************************************************************************/
static UINT16 getTcUniPreference(OmciPalVlanRuleType ruleType,
  OmciFLowDirection flowDir, UINT16 ruleIdx)
{
    UINT16 tcPref;

    if (ruleType == OMCIPAL_RULETYPE_MCAST)
    {
        tcPref = ((flowDir == OMCI_FLOW_UPSTREAM) ?
          ((ruleIdx >= TC_RULENUM_UNIUS_MCAST_MAX) ? TC_PREF_INVALID :
          (TC_PREF_UNIUS_BASE + ruleIdx)) :
          ((ruleIdx >= TC_RULENUM_UNIDS_MCAST_MAX) ? TC_PREF_INVALID :
          (TC_PREF_UNIDS_BASE + ruleIdx)));
    }
    else if (ruleType == OMCIPAL_RULETYPE_IGMPMLD)
    {
        tcPref = ((flowDir == OMCI_FLOW_UPSTREAM) ?
          ((ruleIdx >= TC_RULENUM_UNIUS_MCAST_MAX) ? TC_PREF_INVALID :
          (TC_PREF_UNIUS_BASE + ruleIdx)) :
          ((ruleIdx >= TC_RULENUM_UNIDS_IGMPMLD_MAX) ? TC_PREF_INVALID :
          (TC_PREF_UNIDS_IGMPMLD + ruleIdx)));
    }
    else if (ruleType == OMCIPAL_RULETYPE_CUSTOM)
    {
        tcPref = ((flowDir == OMCI_FLOW_UPSTREAM) ?
          ((ruleIdx >= TC_RULENUM_UNIUS_CUSTOM_MAX) ? TC_PREF_INVALID :
          (TC_PREF_UNIUS_CUSTOM + ruleIdx)) :
          ((ruleIdx >= TC_RULENUM_UNIDS_CUSTOM_MAX) ? TC_PREF_INVALID :
          (TC_PREF_UNIDS_CUSTOM + ruleIdx)));
    }
    else
    {
        tcPref = ((flowDir == OMCI_FLOW_UPSTREAM) ?
          ((ruleIdx >= TC_RULENUM_UNIUS_VLAN_MAX) ? TC_PREF_INVALID :
          (TC_PREF_UNIUS_VLAN + ruleIdx)) :
          ((ruleIdx >= TC_RULENUM_UNIDS_VLAN_MAX) ? TC_PREF_INVALID :
          (TC_PREF_UNIDS_VLAN + ruleIdx)));
    }

    return tcPref;
}

/*****************************************************************************
*  FUNCTION:  getTcAniGemDsPreference
*  PURPOSE:   Get the preference for a rule on the downstream GEM chain.
*             The preference is constructed in such a way so that the old
*             rules can be flushed out based on brgIdx/ruleIdx, without
*             the need of storing the preference values of all rules.
*  PARAMETERS:
*      brgIdx - the outbound bridge id.
*      ruleIdx - 0-based OMCI rule index.
*      isDefaultRule - whether this is a default rule on the ANI side,
*  RETURNS:
*      Preference.
*  NOTES:
*      pref[12]: default flag.
*      pref[11:5]: rule id.
*      pref[4:0]: bridge id.
*
*      Preference value 0 seems to be invalid. While a Linux tc command
*      with preference value 0 is accepted, Linux tc internally replaces it
*      with a different preference value (with lowest priority).
*****************************************************************************/
static UINT16 getTcAniGemDsPreference(UINT8 brgIdx, UINT16 ruleIdx,
  UBOOL8 isDefaultRule)
{
    UINT16 tcPref = 0;

    if (((brgIdx & 0x1F) != brgIdx) || ((ruleIdx & 0x7F) != ruleIdx))
    {
        omciLog_error("brgIdx=%u or ruleIdx=%u larger than expected",
          brgIdx, ruleIdx);
        return TC_PREF_INVALID;
    }

    /* Increase ruleIdx by 1 to avoid generating invalid preference value 0. */
    tcPref = (((ruleIdx + 1) & 0x7F) << 5) + (brgIdx & 0x1F);

    if (isDefaultRule == TRUE)
    {
        tcPref += (1 << 12);
    }

    return tcPref;
}

/*****************************************************************************
*  FUNCTION:  tcUtl_getTcUniRedirDevName
*  PURPOSE:   Get Linux tc redirect device name related to a UNI port.
*  PARAMETERS:
*      phyInfoP - pointer to the physical device.
*      devIfNameP - device interface name.
*      virtIfNameP - virtual interface name related to devIfNameP.
*  RETURNS:
*      The redirect device name.
*  NOTES:
*      Refer to NOTES_ON_VIF.
*****************************************************************************/
char *tcUtl_getTcUniRedirDevName(OmciPhyInfo_t *phyInfoP, char *devIfNameP,
  char *virtIfNameP)
{
    char *redirDevNameP = NULL;

    if (isPhyUniVeip(phyInfoP->phyType) == TRUE)
    {
        /*
         * VEIP case: return redirDevNameP as NULL instead of GPON_DEV_IFNAME.
         * The reason is "action mirred egress redirect dev gpondef" will
         * cause the packets bypassing veip0 (therefore veip0 counters not
         * updated).
         * In the egress direction, when there is no explicit redirect
         * command, packets to veip0 will be forwarded to the lower device
         * (GPON_DEV_IFNAME in this case), and veip0 counters will be updated.
         */
    }
    else if (isPhyUniIpHost(phyInfoP->phyType) == TRUE)
    {
        /* IP host case: redirect to bridge. */
        redirDevNameP = devIfNameP;
    }
    else if (isPhyUniRealDev(phyInfoP->phyType) == TRUE)
    {
        /* Other UNI case: redirect to the UNI virtual interface. */
        redirDevNameP = virtIfNameP;
    }
    else
    {
        omciLog_error("Unknown phyType %u", phyInfoP->phyType);
    }

    return redirDevNameP;
}

/*****************************************************************************
*  FUNCTION:  tcUtl_setQdiscModeOnDev
*  PURPOSE:   Enable/disable qdisc on the specified device.
*  PARAMETERS:
*      devIfNameP - network device interface name.
*      enableMode - TRUE for enable, FALSE for disable.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_setQdiscModeOnDev(char *devIfNameP, UBOOL8 enableMode)
{
    char cmd[TC_CMD_LEN_MAX] = {0};
    UINT16 offset = 0, wrote = 0, max = TC_CMD_LEN_MAX;
    char *opStr = (enableMode == TRUE) ? "add" : "del";

    if (isIfNameValid(devIfNameP) != TRUE)
    {
        omciLog_error("Invalid devIfNameP");
        return;
    }

    wrote = snprintf(&cmd[offset], max - offset, TC_QDISC_CONFIG,
      opStr, devIfNameP);
    offset += wrote;
    wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);

    printLinuxTcCmd("", cmd);
    sendLinuxTcCmd("omci_pal", cmd);
}

/*****************************************************************************
*  FUNCTION:  tcUtl_deleteChain
*  PURPOSE:   Delete a chain on the specified device.
*  PARAMETERS:
*      devIfNameP - network device interface name.
*      dir - ingress or egress.
*      chainId - chain id to be deleted.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_deleteChain(char *devIfNameP, char *dir, UINT16 chainId)
{
    char cmd[TC_CMD_LEN_MAX] = {0};
    UINT16 offset = 0, wrote = 0, max = TC_CMD_LEN_MAX;

    wrote = snprintf(&cmd[offset], max - offset, TC_CHAIN_DELETE,
      devIfNameP, dir, chainId);
    offset += wrote;
    wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);

    printLinuxTcCmd(dir, cmd);
    sendLinuxTcCmd("omci_pal", cmd);
}

/*****************************************************************************
*  FUNCTION:  tcUtl_clearOmciManagedChainsOnUni
*  PURPOSE:   Delete all OMCI managed rules on the given UNI by deleting all
*             chains owned by OMCI.
*             This function is useful for the VEIP case where both OMCI and
*             Gateway may configure rules on the same interface.
*             When an interface is exclusively owned by OMCI, use
*             tcUtl_setQdiscModeOnDev() instead of this function.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port.
*      devIfNameP - UNI port interface name.
*  RETURNS:
*      None.
*  NOTES:
*      Do not delete chains that are statically created just once during the
*      OMCISDK initialization.
*****************************************************************************/
void tcUtl_clearOmciManagedChainsOnUni(OmciUniTp_t *uniPortP, char *devIfNameP)
{
    /* Delete existing non-mcast rules on the UNI. */
    tcUtl_delBaseChainRulesOnUni(uniPortP, devIfNameP);

    /* Delete indev chain. */
    tcUtl_deleteChain(devIfNameP,
      getTcUniFlowDir(uniPortP->phyType, OMCI_FLOW_DOWNSTREAM),
      getDsInDevChainId(uniPortP));

    /* Delete the multicast chain. */
    tcUtl_deleteChain(devIfNameP,
      getTcUniFlowDir(uniPortP->phyType, OMCI_FLOW_DOWNSTREAM),
      getDsMcastChainId(uniPortP));

    /* Delete the DSCP2PBIT chain. */
    tcUtl_deleteChain(devIfNameP,
      getTcUniFlowDir(uniPortP->phyType, OMCI_FLOW_UPSTREAM),
      TC_CHAINID_UNIUSDSCP2PBIT);

    /* Delete the Drop precedence chain. */
    if (isPhyUniDpChainAllowed(uniPortP->phyType))
    {
        tcUtl_deleteChain(devIfNameP,
          getTcUniFlowDir(uniPortP->phyType, OMCI_FLOW_DOWNSTREAM),
          TC_CHAINID_UNIDSDP);
    }

    /* Delete the PM chain. */
    if (isPhyUniPmChainAllowed(uniPortP->phyType))
    {
        tcUtl_deleteChain(devIfNameP,
          getTcUniFlowDir(uniPortP->phyType, OMCI_FLOW_DOWNSTREAM),
          TC_CHAINID_UNIDSPM);
    }

    /* Delete the default chain. */
    tcUtl_deleteChain(devIfNameP,
      getTcUniFlowDir(uniPortP->phyType, OMCI_FLOW_UPSTREAM),
      TC_CHAINID_DEFAULT);
    tcUtl_deleteChain(devIfNameP,
      getTcUniFlowDir(uniPortP->phyType, OMCI_FLOW_DOWNSTREAM),
      TC_CHAINID_DEFAULT);
}

/*****************************************************************************
*  FUNCTION:  tcUtl_clearOmciManagedChainsOnGponDev
*  PURPOSE:   Delete all OMCI-managed chains and rules on GPON_DEV_IFNAME
*             (gpondef) without touching reserved chains installed by other
*             applications/scripts. omcid owns chain 0 (GEM "goto" rules)
*             and per-GEM/bridge sub-chains.
*             A chain-0 flush ("tc filter del dev gpondef ingress/egress")
*             leaves reserved chains intact. Sub-chains are deleted by
*             iterating over all possible GEM and bridge phyId values;
*             errors are suppressed by the "-force" batch mode.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      Use this function instead of tcUtl_setQdiscModeOnDev() for gpondef
*      because a "tc qdisc add/del" atomically replaces the entire clsact
*      qdisc and wipes all chains, including reserved chains.
*****************************************************************************/
void tcUtl_clearOmciManagedChainsOnGponDev(void)
{
    char cmd[TC_CMD_LEN_MAX] = {0};
    UINT16 phyId;
    UINT16 chainId;

    /*
     * Flush all chain-0 ingress rules on gpondef. This removes every
     * omcid-installed "goto GEM chain" rule at pref TC_PREF_GPONDS_BASE..
     * TC_PREF_GPONDS_DEFAULT. Reserved chains are unaffected because a flush
     * without a "chain N" argument targets chain 0 only.
     */
    snprintf(cmd, sizeof(cmd), TC_FILTER_DEL_CHAIN0 TC_SILENT_OUTPUT,
      GPON_DEV_IFNAME, TC_INGRESS_NAME);
    printLinuxTcCmd(TC_INGRESS_NAME, cmd);
    sendLinuxTcCmd("omci_pal", cmd);

    /*
     * Flush all chain-0 egress rules on gpondef. This removes the INDEV
     * match rule (pref TC_PREF_ANIUS_INDEV_DEFAULT) and all per-bridge
     * upstream rules (pref TC_PREF_ANIUS_BASE .. TC_PREF_ANIUS_DEFAULT).
     */
    snprintf(cmd, sizeof(cmd), TC_FILTER_DEL_CHAIN0 TC_SILENT_OUTPUT,
      GPON_DEV_IFNAME, TC_EGRESS_NAME);
    printLinuxTcCmd(TC_EGRESS_NAME, cmd);
    sendLinuxTcCmd("omci_pal", cmd);

    /*
     * Delete per-GEM downstream sub-chains. Chain ID formula:
     *   (phyId & 0xff) | (OMCI_PHY_GPON << 8) | (1 << 12)
     * Errors for non-existent chains are suppressed by "-force" batch.
     */
    for (phyId = 0; phyId < TC_RULENUM_GPONDS_MAX; phyId++)
    {
        chainId = (phyId & 0xff) |
          ((UINT16)OMCI_PHY_GPON << 8) | (0x1 << 12);
        tcUtl_deleteChain(GPON_DEV_IFNAME, TC_INGRESS_NAME, chainId);
    }

    /* Delete the upstream Drop Precedence and PM chains. */
    tcUtl_deleteChain(GPON_DEV_IFNAME, TC_EGRESS_NAME, TC_CHAINID_ANIUSDP);
    tcUtl_deleteChain(GPON_DEV_IFNAME, TC_EGRESS_NAME, TC_CHAINID_ANIUSPM);

    /*
     * Delete per-bridge upstream sub-chains. Chain ID formula:
     *   (phyId & 0xff) | (OMCI_PHY_BRG << 8) | (1 << 13)
     */
    for (phyId = 0; phyId < TC_RULENUM_GPONDS_MAX; phyId++)
    {
        chainId = (phyId & 0xff) |
          ((UINT16)OMCI_PHY_BRG << 8) | (0x1 << 13);
        tcUtl_deleteChain(GPON_DEV_IFNAME, TC_EGRESS_NAME, chainId);
    }
}

/*****************************************************************************
*  FUNCTION:  tcUtl_setDefaultEthUniCfgOnLanBrg
*  PURPOSE:   Configure default behaviors for an Ethernet UNI that belongs
*             to a default LAN bridge (not managed by OMCI). Some notes are
*             listed below.
*
*             In the ONU/RG (HGU) mode, an Ethernet UNI port may be owned
*             either by the OMCI domain, or by the CWMP/USP domain. An Ethernet
*             UNI port set to RG or RG_ONT type is owned and therefore
*             configured by the CWMP/USP domain.
*
*             In the ONU/L2 (SFU) mode, an Ethernet UNI port is owned by the
*             OMCI domain. In theory, there is no need to include such a UNI
*             into the default LAN bridge. Doing so is just for development
*             convenience. The expected behavior is:
*             a) When the OMCI data model includes a UNI in an OMCI MAC bridge,
*                this UNI is moved out from the default LAN bridge to the OMCI
*                bridge.
*             b) When the OMCI data model does not include a UNI in an OMCI
*                MAC bridge, this UNI belongs to the default LAN bridge.
*                OMCISDK sets the default rules on this UNI. Note there is a
*                potential race condition if both the OMCI domain and the
*                the CWMP/USP domain set the default rules for the same UNI,
*                As this UNI is owned by OMCI, the CWMP/USP domain
*                configuration should be disabled.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port.
*      devIfNameP - pointer to the UNI port device interface name.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_setDefaultEthUniCfgOnLanBrg(OmciUniTp_t *uniPortP
  __attribute__((unused)), char *devIfNameP __attribute__((unused)))
{
   tcUtl_setDefaultDsDpRuleOnUni(uniPortP, devIfNameP);

   tcUtl_setDefaultDsPmRuleOnUni(uniPortP, devIfNameP);
}

/*****************************************************************************
*  FUNCTION:  tcUtl_configVeipInterface
*  PURPOSE:   Create/delete VEIP interface.
*  PARAMETERS:
*      createFlag - TRUE for create, FALSE for delete.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_configVeipInterface(UBOOL8 createFlag)
{
    char cmd[TC_CMD_LEN_MAX] = {0};
    char *opStr = (createFlag == TRUE) ? "add" : "del";
    char macStr[MAC_STR_LEN + 1] = {0};
    UINT8 macNum[MAC_ADDR_LEN] = {0};

    snprintf(cmd, sizeof(cmd), VIF_CFG_CMD, opStr,
      OMCI_VEIP_IF_NAME, GPON_DEV_IFNAME);

    printLinuxTcCmd("", cmd);
    palSystemAction("omci_pal", cmd);

    if (createFlag == TRUE)
    {
        /* Set MAC address. */
        devCtl_getBaseMacAddress(macNum);
        macNumToStr(macNum, macStr);
        snprintf(cmd, sizeof(cmd), "ifconfig %s hw ether %s",
          OMCI_VEIP_IF_NAME, macStr);
        palSystemAction("omci_pal", cmd);
    }
}

/*****************************************************************************
*  FUNCTION:  tcUtl_setDefaultUsRedirRuleOnUni
*  PURPOSE:   Set redirect rule from devIfNameP to virtIfNameP.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port.
*      devIfNameP - device interface name.
*      virtIfNameP - virtual interface name related to devIfNameP.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_setDefaultUsRedirRuleOnUni(OmciUniTp_t *uniPortP,
  char *devIfNameP, char *virtIfNameP)
{
    char cmd[TC_CMD_LEN_MAX] = {0};
    UINT16 offset = 0, wrote = 0, max = TC_CMD_LEN_MAX;

    if (!isPhyUniRealDev(uniPortP->phyType))
    {
        omciLog_notice("uniPort(%d,%u) not applicable, skip",
          uniPortP->phyType, uniPortP->phyId);
        return;
    }

    /* Redirect the packet in upstream direction. */
    wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_MATCH_ALL,
      devIfNameP, TC_INGRESS_NAME, TC_PREF_MAX, 0);
    offset += wrote;

    wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_REDIRECT,
      getVfrwdFlowDir(), virtIfNameP);
    offset += wrote;
    wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);
    offset += wrote;

    printLinuxTcCmd(getFlowUsDirName(), cmd);
    sendLinuxTcCmd("omci_pal", cmd);
    palRuleTrace("devIfc=%s, virtIfNameP=%s, pref=%u, tc_cmd=%s\n",
      CHECK_INTF_PTR(devIfNameP), CHECK_INTF_PTR(virtIfNameP),
      TC_PREF_MAX, cmd);
}

/*****************************************************************************
*  FUNCTION:  tcUtl_setDefaultDsDpRuleOnUni
*  PURPOSE:   Set default rule (forward or goto) on the DS DP chain on UNI.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port.
*      uniIfNameP - UNI port interface name.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_setDefaultDsDpRuleOnUni(OmciUniTp_t *uniPortP, char *uniIfNameP)
{
    char cmd[TC_CMD_LEN_MAX] = {0};
    UINT16 offset = 0, wrote = 0, max = TC_CMD_LEN_MAX;

    if (!isPhyUniDpChainAllowed(uniPortP->phyType))
    {
        omciLog_notice("uniPort(%d,%u) not applicable, skip",
          uniPortP->phyType, uniPortP->phyId);
        return;
    }

    wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_MATCH_ALL,
      uniIfNameP, TC_EGRESS_NAME, TC_PREF_MAX, TC_CHAINID_UNIDSDP);
    offset += wrote;

    if (isPhyUniPmChainAllowed(uniPortP->phyType))
    {
        wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_GOTO_CHAIN,
          TC_CHAINID_UNIDSPM);
        offset += wrote;
    }
    else
    {
        wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_FORWARD);
        offset += wrote;
    }

    wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);
    offset += wrote;

    printLinuxTcCmd(getFlowDsDirName(), cmd);
    sendLinuxTcCmd("omci_pal", cmd);
    palRuleTrace("devIfc=%s, pref=%u, tc_cmd=%s\n",
      CHECK_INTF_PTR(uniIfNameP), TC_PREF_MAX, cmd);
}

/*****************************************************************************
*  FUNCTION:  tcUtl_setDefaultDsPmRuleOnUni
*  PURPOSE:   Set default rule (forward) on the DS PM chain on UNI.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port.
*      devIfNameP - device interface name.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_setDefaultDsPmRuleOnUni(OmciUniTp_t *uniPortP, char *devIfNameP)
{
    char cmd[TC_CMD_LEN_MAX] = {0};
    UINT16 offset = 0, wrote = 0, max = TC_CMD_LEN_MAX;

    if (!isPhyUniPmChainAllowed(uniPortP->phyType))
    {
        omciLog_notice("uniPort(%d,%u) not applicable, skip",
          uniPortP->phyType, uniPortP->phyId);
        return;
    }

    wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_MATCH_ALL,
      devIfNameP, TC_EGRESS_NAME, TC_PREF_MAX, TC_CHAINID_UNIDSPM);
    offset += wrote;

    wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_FORWARD);
    offset += wrote;
    wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);
    offset += wrote;

    printLinuxTcCmd(getFlowDsDirName(), cmd);
    sendLinuxTcCmd("omci_pal", cmd);
    palRuleTrace("devIfc=%s, pref=%u, tc_cmd=%s\n",
      CHECK_INTF_PTR(devIfNameP), TC_PREF_MAX, cmd);
}

/*****************************************************************************
*  FUNCTION:  tcUtl_setDefaultUsDpPmRulesOnGponDev
*  PURPOSE:   Set default rules (forward) on the US DP->PM chains on ANI.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_setDefaultUsDpPmRulesOnGponDev(void)
{
    char cmd[TC_CMD_LEN_MAX] = {0};
    UINT16 offset = 0, wrote = 0, max = TC_CMD_LEN_MAX;

    /* Set default rule (go to DP chain) on the US PM chain on ANI. */

    wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_MATCH_ALL,
      getTcAniDevName(GPON_DEV_IFNAME), TC_EGRESS_NAME, TC_PREF_MAX,
      TC_CHAINID_ANIUSDP);
    offset += wrote;

    wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_GOTO_CHAIN,
      TC_CHAINID_ANIUSPM);
    offset += wrote;
    wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);
    offset += wrote;

    printLinuxTcCmd(getFlowUsDirName(), cmd);
    sendLinuxTcCmd("omci_pal", cmd);

    palRuleTrace("devIfc=%s, pref=%u, tc_cmd=%s\n",
      CHECK_INTF_PTR(getTcAniDevName(GPON_DEV_IFNAME)), TC_PREF_MAX, cmd);

    /* Set default rules (forward) on the US DP chain on ANI. */

    offset = 0;
    wrote = 0;

    wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_MATCH_ALL,
      getTcAniDevName(GPON_DEV_IFNAME), TC_EGRESS_NAME, TC_PREF_MAX,
      TC_CHAINID_ANIUSPM);
    offset += wrote;

    wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_FORWARD);
    offset += wrote;
    wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);
    offset += wrote;

    printLinuxTcCmd(getFlowUsDirName(), cmd);
    sendLinuxTcCmd("omci_pal", cmd);

    palRuleTrace("devIfc=%s, pref=%u, tc_cmd=%s\n",
      CHECK_INTF_PTR(getTcAniDevName(GPON_DEV_IFNAME)), TC_PREF_MAX, cmd);
}

/*****************************************************************************
*  FUNCTION:  tcUtl_configBrgVirtualInterface
*  PURPOSE:   Create/delete an ANI or UNI virtual interface related a bridge.
*  PARAMETERS:
*      devIfNameP - device interface name.
*      virtIfNameP - virtual interface name related to devIfNameP.
*      createFlag - TRUE for create, FALSE for delete.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_configBrgVirtualInterface(char *devIfNameP, char *virtIfNameP,
  UBOOL8 createFlag)
{
    char cmd[TC_CMD_LEN_MAX] = {0};
    char *opStr = (createFlag == TRUE) ? "add" : "del";
    char macStr[MAC_STR_LEN + 1] = {0};
    UINT8 macNum[MAC_ADDR_LEN] = {0};

    snprintf(cmd, sizeof(cmd), VIF_CFG_CMD, opStr,
      virtIfNameP, devIfNameP);

    printLinuxTcCmd("", cmd);

    /*
     * [MIB_RESET_PERF] During MIB reset, batch all 'ip link del'
     * deletions into a single ip -force -batch invocation.  Creation
     * is never batched: the virtual interface must exist synchronously
     * before TC rules referencing it are flushed. The deferred flush
     * is issued by owpal_tcrule_flushAllCmds() after the full
     * GEM/UNI traversal completes.
     */
    if ((isPalOmciMibResetInProgress() == TRUE) && (createFlag == FALSE))
    {
        sendLinuxIpDelCmd("omci_pal", cmd);
    }
    else
    {
        palSystemAction("omci_pal", cmd);
    }

    if (createFlag == TRUE)
    {
        /* Set MAC address. */
        devCtl_getBaseMacAddress(macNum);
        macNumToStr(macNum, macStr);
        snprintf(cmd, sizeof(cmd), "ifconfig %s hw ether %s",
          virtIfNameP, macStr);
        palSystemAction("omci_pal", cmd);
    }
}

/*****************************************************************************
*  FUNCTION:  getTcChainId
*  PURPOSE:   Derive the chain id for the given device and direction.
*  PARAMETERS:
*      phyInfoP - pointer to the physical device.
*      flowDir - upstream or downstream.
*  RETURNS:
*      Linux tc chain number.
*  NOTES:
*      Use the following convention to facilitate the OMCI integration.
*      Note chain number in the tc command needs to be decimal.
*
*      # Bit 13:     Stage (0 - stage 0, 1: stage 1).
*      # Bit 12:     direction (0 - upstream, 1: downstream).
*      # Bit 11..8:  OmciPhyType (GEM, Bridge, etc.).
*      # Bit 7..0:   GEM index, or OMCI Bridge or Mapper index (not ME ID).
*
*      Examples:
*      # Per-GEM based DS chain: 0x1801, 0x1802, ...
*      # Per-OMCI Bridge or Mapper based US chain: 0x2701 (BRG), ...
*
*      Note: be aware of chains with fixed id values (definitions started
*      with TC_CHAINID_ ).
*****************************************************************************/
static UINT16 getTcChainId(OmciPhyInfo_t *phyInfoP, OmciFLowDirection flowDir)
{
    UINT32 chainId = 0;

    if (isPhyUniType(phyInfoP->phyType) == TRUE)
    {
        chainId += TC_CHAINID_UNIBASE;

        if (flowDir == OMCI_FLOW_UPSTREAM)
        {
            /* Use the base chain id for UNI-side interfaces. */
            return chainId;
        }
        else if (flowDir == OMCI_FLOW_DOWNSTREAM)
        {
            /* Refer to NOTES_ON_VIF. */
            if (isOtherUni(phyInfoP->phyType) != TRUE)
            {
                return chainId;
            }
            else
            {
                /* UNI is the second stage in the downstream direction. */
                chainId |= (0x1 << 13);
            }
        }
    }
    else
    {
        chainId = ((phyInfoP->phyId) & 0xff) | ((phyInfoP->phyType) << 8);

        if (flowDir == OMCI_FLOW_DOWNSTREAM)
        {
            chainId |= (0x1 << 12);
        }

        if ((phyInfoP->phyType == OMCI_PHY_BRG) && (flowDir == OMCI_FLOW_UPSTREAM))
        {
            /* BRG is the second stage in the upstream direction. */
            chainId |= (0x1 << 13);
        }
    }

    return chainId;
}

/*****************************************************************************
*  FUNCTION:  getDsMcastChainId
*  PURPOSE:   Derive the downstream multicast chain id for the given device.
*  PARAMETERS:
*      phyInfoP - pointer to the physical device.
*  RETURNS:
*      Linux tc chain number.
*  NOTES:
*      None.
*****************************************************************************/
static UINT16 getDsMcastChainId(OmciPhyInfo_t *phyInfoP)
{
    UINT32 chainId = getTcChainId(phyInfoP, OMCI_FLOW_DOWNSTREAM);

    return (chainId |= (0x1 << 14));
}

/*****************************************************************************
*  FUNCTION:  getDsInDevChainId
*  PURPOSE:   Derive the downstream "indev" chain id for the given device.
*  PARAMETERS:
*      phyInfoP - pointer to the physical device.
*  RETURNS:
*      Linux tc chain number.
*  NOTES:
*      None.
*****************************************************************************/
static UINT16 getDsInDevChainId(OmciPhyInfo_t *phyInfoP)
{
    UINT32 chainId = getTcChainId(phyInfoP, OMCI_FLOW_DOWNSTREAM);

    return (chainId |= (0x1 << 15));
}

/*****************************************************************************
*  FUNCTION:  getTcAniDsRedirectDev
*  PURPOSE:   Get the next device name and related flow direction for packets
*             on a GEM chain. In ONU/RG (HGU) case, the next device name is
*             veip as there is no bridge between ANI and UNI. In ONU/L2 (SFU)
*             case, the next device name is an ANI-side virtual interface that
*             connects the GPON device and a Linux bridge.
*  PARAMETERS:
*      aniInfoP - pointer to the ANI-side(GEM) data.
*      uniPortP - pointer to the UNI port.
*      devIfNamePP - pointer to the device interface name (result).
*      dirNamePP - pointer to the direction related to the device (result).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void getTcAniDsRedirectDev(OmciAniInfo_t *aniInfoP, OmciUniTp_t *uniPortP,
  OmciUniInfo_t *uniInfoP, char **devIfNamePP, char **dirNamePP)
{
    *dirNamePP = TC_EGRESS_NAME;
    *devIfNamePP = (uniPortP->phyType != OMCI_PHY_VEIP) ?
      getAniDevInterface(aniInfoP) : uniInfoP->devInterface;
}

/*****************************************************************************
*  FUNCTION:  getNumberOfEthActionType
*  PURPOSE:   Find the number of given VLAN actions in a pathflow.
*  PARAMETERS:
*      pathFlowP - pointer to the path flow.
*      ethActionType - action type to find.
*  RETURNS:
*      Number of actions for the given type.
*  NOTES:
*      None.
*****************************************************************************/
static UINT32 getNumberOfEthActionType(OmciPathFlow_t *pathFlowP,
  OmciEthActionType_t ethActionType)
{
    UINT32 i = 0, num = 0;

    for (i = 0; i < pathFlowP->action.ethActionIx; i++)
    {
        if (pathFlowP->action.ethAction[i] == ethActionType)
        {
            num++;
        }
    }

    return num;
}

/*****************************************************************************
*  FUNCTION:  validatePathFlow
*  PURPOSE:   Verify whether an OMCI pathflow can be supported in the PAL
*             integration.
*  PARAMETERS:
*      flowDir - flow direction.
*      pathFlowP - pointer to the path flow.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet validatePathFlow(OmciFLowDirection flowDir,
  OmciPathFlow_t *pathFlowP)
{
    BcmRet ret = BCMRET_SUCCESS;
    UBOOL8 isEntryValid;

    /* Check the number of tags of an input pathflow. */
    if (((flowDir == OMCI_FLOW_UPSTREAM) &&
      (pathFlowP->filter.vlan.nbrOfTags > 2)) ||
      ((flowDir == OMCI_FLOW_DOWNSTREAM) &&
      (pathFlowP->filter.vlan.nbrOfTags > 3)))
    {
        omciLog_error("Invalid nbrOfTags=%d for flowDir %d",
          pathFlowP->filter.vlan.nbrOfTags, flowDir);
        return BCMRET_INVALID_PARAM_VALUE;
    }

    /* Check the number of ethActions. */
    if (pathFlowP->action.ethActionIx > TC_VLAN_ACTION_NUM_MAX)
    {
        omciLog_error("Multiple (%u) ethActions not supported",
          pathFlowP->action.ethActionIx);
        ret = BCMRET_INVALID_PARAM_VALUE;
    }
    else if (pathFlowP->action.ethActionIx == 2)
    {
        /*
         * ethActionIx = 2 is allowed for some limited cases. Note this is
         * not a limitation from OMCI or Linux tc, but just a practical
         * restriction in this integration. More cases can be supported if
         * they are required. For example, "modify outer/modify inner" on
         * 2-tagged frames can be implemented as "pop then modify then push"
         * in the Linux tc action pipeline.
         *
         * - 0-tagged frames:
         *     Insert two tags: F-> Y-X-F.
         * - 1-tagged frames:
         *     Modify and insert tag: C-F -> Y-X-F.
         * - 2-tagged frames:
         *     Remove both tags. Y-X-F -> F.
         *     Remove and modify tag: Y-X-F -> C-F.
         */
        isEntryValid = FALSE;

        if ((pathFlowP->filter.vlan.nbrOfTags == 2) ||
          (pathFlowP->filter.vlan.nbrOfTags == 3))
        {
            if ((getNumberOfEthActionType(pathFlowP,
              e_ETH_ACTION_POP_TAG) == 2) ||
              ((getNumberOfEthActionType(pathFlowP,
              e_ETH_ACTION_POP_TAG) == 1) &&
              (getNumberOfEthActionType(pathFlowP,
              e_ETH_ACTION_MODIFY_TAG) == 1)))
            {
                isEntryValid = TRUE;
            }
        }
        else if (pathFlowP->filter.vlan.nbrOfTags == 1)
        {
            if ((getNumberOfEthActionType(pathFlowP,
              e_ETH_ACTION_MODIFY_TAG) == 1) &&
              (getNumberOfEthActionType(pathFlowP,
              e_ETH_ACTION_PUSH_TAG) == 1))
            {
                isEntryValid = TRUE;
            }
        }
        else if (pathFlowP->filter.vlan.nbrOfTags == 0)
        {
            if (getNumberOfEthActionType(pathFlowP,
              e_ETH_ACTION_PUSH_TAG) == 2)
            {
                isEntryValid = TRUE;
            }
        }

        if (isEntryValid != TRUE)
        {
            printPathFlowShort(pathFlowP);
            omciLog_error("pathflow not supported");
        }

        ret = (isEntryValid == TRUE) ?
          BCMRET_SUCCESS : BCMRET_INVALID_PARAM_VALUE;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  buildSingleEthActionCmd
*  PURPOSE:   Write Linux tc action command for one ethAction.
*  PARAMETERS:
*      pathFlowP - pointer to the path flow.
*      cmd - pointer to command buffer.
*      cmdLen - command buffer len.
*  RETURNS:
*      Number of chars written into the command buffer.
*  NOTES:
*      None.
*****************************************************************************/
static UINT16 buildSingleEthActionCmd(OmciPathFlow_t *pathFlowP, char *cmd,
  UINT16 cmdLen)
{
    UINT16 offset = 0, wrote = 0;
    UINT16 i = 0;
    OmciVlanAction_t *vlanActionP = NULL;

    /* Build the VLAN action command: pop, push, modify, asis. */
    if (pathFlowP->action.ethAction[0] == e_ETH_ACTION_PUSH_TAG)
    {
        wrote = snprintf(&cmd[offset], cmdLen - offset, TC_ACTION_VLAN,
          tcVlanOpNames[e_ETH_ACTION_PUSH_TAG]);
        offset += wrote;

        for (i = 0; i < pathFlowP->action.vlanActionIx; ++i)
        {
            vlanActionP = &pathFlowP->action.vlanAction[i];

            if ((isOmciVlanActionSupportedInTcAction(vlanActionP->type) &&
              tcVlanActionNames[vlanActionP->type] != NULL))
            {
                wrote = snprintf(&cmd[offset], cmdLen - offset,
                  tcVlanActionNames[vlanActionP->type], vlanActionP->val);
                offset += wrote;
            }
            else if (isOmciVlanActionSupportedAlt(vlanActionP->type))
            {
                omciLog_debug("OMCI VLAN action type %s implemented differently",
                  omciVlanActionName[vlanActionP->type]);
            }
            else
            {
                omciLog_error("TC: OMCI VLAN action type %s not supported",
                  omciVlanActionName[vlanActionP->type]);
            }
        }
    }
    else if (pathFlowP->action.ethAction[0] == e_ETH_ACTION_POP_TAG)
    {
        wrote = snprintf(&cmd[offset], cmdLen - offset, TC_ACTION_VLAN,
          tcVlanOpNames[e_ETH_ACTION_POP_TAG]);
        offset += wrote;
    }
    else if (pathFlowP->action.ethAction[0] == e_ETH_ACTION_MODIFY_TAG)
    {
        wrote = snprintf(&cmd[offset], cmdLen - offset, TC_ACTION_VLAN,
          tcVlanOpNames[e_ETH_ACTION_MODIFY_TAG]);
        offset += wrote;

        for (i = 0; i < pathFlowP->action.vlanActionIx; ++i)
        {
            vlanActionP = &pathFlowP->action.vlanAction[i];

            if ((isOmciVlanActionSupportedInTcAction(vlanActionP->type) &&
              tcVlanActionNames[vlanActionP->type] != NULL))
            {
                wrote = snprintf(&cmd[offset], cmdLen - offset,
                  tcVlanActionNames[vlanActionP->type], vlanActionP->val);
                offset += wrote;
            }
            else if (isOmciVlanActionSupportedAlt(vlanActionP->type))
            {
                omciLog_debug("OMCI VLAN action type %s implemented differently",
                  omciVlanActionName[vlanActionP->type]);
            }
            else
            {
                omciLog_error("TC: OMCI VLAN action type %s not supported",
                  omciVlanActionName[vlanActionP->type]);
            }
        }
    }
    else
    {
        omciLog_debug("Do nothing for ethAction %d",
          (pathFlowP->action.ethAction[0]));
    }

    return offset;
}

/*****************************************************************************
*  FUNCTION:  buildVlanActionCmd
*  PURPOSE:   Write Linux tc action command for pathFlowP.
*  PARAMETERS:
*      pathFlowP - pointer to the path flow.
*      cmd - pointer to command buffer.
*      cmdLen - command buffer len.
*  RETURNS:
*      Number of chars written into the command buffer.
*  NOTES:
*      None.
*****************************************************************************/
static UINT16 buildVlanActionCmd(OmciPathFlow_t *pathFlowP, char *cmd,
  UINT16 cmdLen)
{
    OmciPathFlow_t newPathFlow = {0};
    UINT16 wrote = 0;
    char *startP = cmd;
    UINT16 len = cmdLen;

    if (pathFlowP->action.ethActionIx <= 1)
    {
        wrote = buildSingleEthActionCmd(pathFlowP, startP, len);
    }
    else if (pathFlowP->action.ethActionIx == 2)
    {
        /*
         * Special handling for some configurations with 2 ethActions,
         * where ethAction[1] is for innner VLAN, and ethAction[0] is for
         * outer VLAN.
         * push 0 + modify 1 in ethAction[] is implemented as "modify then
         * push" in the Linux tc action pipeline. This is done by creating
         * two new pathflows each with one single ethAction.
         */
        if ((pathFlowP->action.ethAction[0] == e_ETH_ACTION_PUSH_TAG) &&
            ((pathFlowP->action.ethAction[1] == e_ETH_ACTION_MODIFY_TAG) ||
             (pathFlowP->action.ethAction[1] == e_ETH_ACTION_PUSH_TAG)))
        {
            /* First inner VLAN action, then outer VLAN action. */
            splitPathFlowActions(pathFlowP, &newPathFlow, 1);
            wrote = buildSingleEthActionCmd(&newPathFlow, startP, len);
            startP += wrote;
            len -= wrote;

            splitPathFlowActions(pathFlowP, &newPathFlow, 0);
            wrote += buildSingleEthActionCmd(&newPathFlow, startP, len);
        }
        else
        {
            splitPathFlowActions(pathFlowP, &newPathFlow, 0);
            wrote = buildSingleEthActionCmd(&newPathFlow, startP, len);
            startP += wrote;
            len -= wrote;

            splitPathFlowActions(pathFlowP, &newPathFlow, 1);
            wrote += buildSingleEthActionCmd(&newPathFlow, startP, len);
        }
    }

    return wrote;
}

/*****************************************************************************
*  FUNCTION:  tcUtl_addDsGemRuleOnGponDev
*  PURPOSE:   Add a downstream rule for the given GEM on the GPON device, with
*             action goto the GEM chain. A downstream GEM chain serves for
*             ANI-side filtering related to VLAN Tagging Filter ME, as well
*             as the downstream queue mapping. It is 1:1 mapped to an OMCI
*             GEM port.
*             A GEM chain is used in the downstream direction only. The chain
*             is removed when qdisc is disabled on the GPON device.
*  PARAMETERS:
*      aniPortP - pointer to the ANI-side(GEM) port.
*  RETURNS:
*      None.
*  NOTES:
*      There are two types of rules related to a downstream GEM chain on
*      the GPON device:
*      - 1) Match GEM x, goto GEM chain x. Those rules do not have any UNI
*           information.
*      - 2) On GEM chain x, classify then redirect/mirror to a bridge or
*           an interface. As a GEM port (especially a broadcast or multicast
*           GEM port) may be linked with multiple bridges and UNI ports, those
*           rules have the (multi) UNI information.
*
*      Unlike a "flower" match, Linux tc does not reject the duplicated
*      "u32" match rules (a Linux tc bug?). The consequence is the number of
*      rules increases in case tcUtl_addDsGemRuleOnGponDev() for the same
*      GEM port is invoked more than once. To workaround this issue, call
*      tcUtl_delDsGemRuleOnGponDev() before tcUtl_addDsGemRuleOnGponDev().
*      Note tcUtl_delDsGemRuleOnGponDev() may attempt to delete rules that
*      do not exist, but it is harmless.
*      For reasons in 2), tcUtl_delAniTagRulesByGem() is not used for
*      this purpose.
*****************************************************************************/
void tcUtl_addDsGemRuleOnGponDev(OmciPhyInfo_t *aniPortP)
{
    char cmd[TC_CMD_LEN_MAX] = {0};
    UINT16 offset = 0, wrote = 0, max = TC_CMD_LEN_MAX;

    wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_MATCH_U32_HDR,
      getTcAniDevName(GPON_DEV_IFNAME),
      getTcAniFlowDir(OMCI_FLOW_DOWNSTREAM),
      getTcAniDsGemPref(aniPortP->phyId),
      getTcGemVal(aniPortP->phyId),
      TC_GEM_MASK);
    offset += wrote;

    wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_GOTO_CHAIN,
      getTcChainId(aniPortP, OMCI_FLOW_DOWNSTREAM));
    offset += wrote;

    wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);

    printLinuxTcCmd(getFlowDsDirName(), cmd);
    sendLinuxTcCmd("omci_pal", cmd);

    /*
     * For each downstream multicast/broadcast GEM chain,
     * "action mirred egress mirror" will be added
     * to make a skb_clone() of original skb, and send to the next
     * interface, like:
     * "action mirror egress mirror dev gpon1 " \
     * "action mirror egress mirror dev gpon2 " \
     * Here, a default discard rule with lowest priority is added
     * in advance to handle unmatched frames.
     */
    if (!isGemUcast(aniPortP))
    {
        offset = 0;
        wrote  = 0;

        wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_MATCH_ALL
          TC_ACTION_DROP,
          getTcAniDevName(GPON_DEV_IFNAME),
          getTcAniFlowDir(OMCI_FLOW_DOWNSTREAM),
          TC_PREF_GEMDS_DEFAULT,
          getTcChainId(aniPortP, OMCI_FLOW_DOWNSTREAM));
        offset += wrote;

        wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);

        printLinuxTcCmd(getFlowDsDirName(), cmd);
        sendLinuxTcCmd("omci_pal", cmd);
    }
}

/*****************************************************************************
*  FUNCTION:  tcUtl_delDsGemRuleOnGponDev
*  PURPOSE:   Delete the downstream rule for the given GEM on the GPON device.
*             This is the opposite action of tcUtl_addDsGemRuleOnGponDev().
*  PARAMETERS:
*      aniPortP - pointer to the ANI-side(GEM) port.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_delDsGemRuleOnGponDev(OmciPhyInfo_t *aniPortP)
{
    char cmd[TC_CMD_LEN_MAX] = {0};
    UINT16 offset = 0, wrote = 0, max = TC_CMD_LEN_MAX;

    /*
     * Delete per-GEM-based "goto chain <gem-x>" rule on GPON_DEV_IFNAME,
     * based on pref value.
     */
    wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_DEL_PREF,
      getTcAniDevName(GPON_DEV_IFNAME),
      getTcAniFlowDir(OMCI_FLOW_DOWNSTREAM),
      getTcAniDsGemPref(aniPortP->phyId));
    offset += wrote;
    wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);

    printLinuxTcCmd(getFlowDsDirName(), cmd);
    sendLinuxTcCmd("omci_pal", cmd);

    /*
     * For each downstream multicast/broadcast GEM chain, a default
     * discard rule with lowest priority was added in advance to
     * handle unmatched frames. Here, delete it as well.
     */
    if (!isGemUcast(aniPortP))
    {
        offset = 0;
        wrote  = 0;

        wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_CHAIN_DEL_PREF,
          getTcAniDevName(GPON_DEV_IFNAME),
          getTcAniFlowDir(OMCI_FLOW_DOWNSTREAM),
          TC_PREF_GEMDS_DEFAULT,
          getTcChainId(aniPortP, OMCI_FLOW_DOWNSTREAM));

        offset += wrote;
        wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);

        printLinuxTcCmd(getFlowDsDirName(), cmd);
        sendLinuxTcCmd("omci_pal", cmd);
    }
}

/*****************************************************************************
*  FUNCTION:  tcUtl_resetDsGemRulesOnGponDev
*  PURPOSE:   Delete old/current downstream rules related to a GEM port and
*             UNI from GPON_DEV_IFNAME. The "goto GEM chain x" and
*             "GEM chain x" remain.
*  PARAMETERS:
*      aniPortP - pointer to the ANI-side(GEM) port.
*      aniInfoP - pointer to the ANI-side(GEM) data.
*      uniPortP - pointer to the UNI port.
*      uniInfoP - pointer to the UNI-side data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_resetDsGemRulesOnGponDev(OmciPhyInfo_t *aniPortP,
  OmciAniInfo_t *aniInfoP, OmciUniTp_t *uniPortP __attribute__((unused)),
  OmciUniInfo_t *uniInfoP)
{
    OmciPhyInfo_t brgInfo = {0};

    /* First delete current rules for a GEM/BRG from the GEM chain. */
    brgInfo.phyType = OMCI_PHY_BRG;
    brgInfo.phyId = getUniBrgMapperIdx(uniInfoP);
    tcUtl_delDsAniTagRulesByGemBrg(aniPortP, aniInfoP, &brgInfo);

    /*
     * Reset the downstream GEM rule on GPON_DEV_IFNAME, only if they
     * are not created yet. Reason: consider the multi-UNI ONU case
     * where the example software datapath is (typically, GEM 1 is a
     * multicast GEM port.)
     *
     *   rules on gpondef -> rules on chain 101 for GEM 1 -> gpon1/brg1
     *   rules on gpondef -> rules on chain 101 for GEM 1 -> gpon2/brg2
     *
     * Deleting/recreating chain 101 and rules on gpondef related to GEM 1
     * (triggered by the ANI configuration gpon2/brg2) may cause transitory
     * packet loss for existing flows related to gpon1/brg1, therefore should
     * be avoided.
     * A better solution is that the OMCISDK Core will keep and compare
     * the current and new OMCI ANI configurations as defined in
     * OmciAniInfo_t, and instruct PAL whether or not to reset the rules.
     */
    if ((isDsGemRuleCreated(aniInfoP) != TRUE) || (isGemMcast(aniPortP) != TRUE))
    {
        /* Refer to notes in tcUtl_addDsGemRuleOnGponDev(). */
        tcUtl_delDsGemRuleOnGponDev(aniPortP);
        tcUtl_addDsGemRuleOnGponDev(aniPortP);

        setDsGemRuleCreatedFlag(aniInfoP, TRUE);
    }
}

/*****************************************************************************
*  FUNCTION:  tcUtl_addUsBrgChainOnGponDev
*  PURPOSE:   Set an upstream bridge chain on the GPON device. It serves for
*             ANI-side filtering related to VLAN Tagging Filter ME and
*             802.1p Mapper ME. A bridge chain is 1:1 mapped to an OMCI 802.1p
*             mapper (1:M model) or an OMCI bridge (other models).
*             A bridge chain is used in the upstream direction only. The chain
*             is removed when qdisc is disabled on the GPON device.
*  PARAMETERS:
*      aniPortP - pointer to the ANI-side(GEM) port.
*      aniInfoP - pointer to the ANI-side(GEM) data.
*      uniPortP - pointer to the UNI port.
*      uniInfoP - pointer to the UNI-side data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_addUsBrgChainOnGponDev(OmciPhyInfo_t *aniPortP
  __attribute__((unused)), OmciAniInfo_t *aniInfoP __attribute__((unused)),
  OmciUniTp_t *uniPortP __attribute__((unused)), OmciUniInfo_t *uniInfoP)
{
    OmciPhyInfo_t brgInfo = {0};
    char *aniVlanIfName = getAniDevInterface(aniInfoP);
    char *uniVlanIfName = getUniVlanInterface(uniInfoP);
    char cmd[TC_CMD_LEN_MAX] = {0};
    UINT16 offset = 0, wrote = 0, max = TC_CMD_LEN_MAX;

    if ((isIfNameValid(aniVlanIfName) != TRUE) ||
      (isIfNameValid(uniVlanIfName) != TRUE))
    {
        omciLog_error("aniPort(%d,%u), uniPort(%d,%u), "
          "invalid interface name",
          aniPortP->phyType, aniPortP->phyId,
          uniPortP->phyType, uniPortP->phyId);
        return;
    }

    brgInfo.phyType = OMCI_PHY_BRG;
    brgInfo.phyId = getUniBrgMapperIdx(uniInfoP);

    /* Delete an existing upstream bridge chain. */
    if (uniInfoP->firstAniLoop)
    {
        tcUtl_deleteChain(GPON_DEV_IFNAME, TC_EGRESS_NAME,
          getTcChainId(&brgInfo, OMCI_FLOW_UPSTREAM));
    }

    /* Add an upstream bridge chain. */
    wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_MATCH_HDR,
      GPON_DEV_IFNAME, TC_EGRESS_NAME, TC_PREF_ANIUS_INDEV_DEFAULT);
    offset += wrote;

    if (uniPortP->phyType != OMCI_PHY_VEIP)
    {
        /* Match indev ANI virtual interface. */
        wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_MATCH_INDEV,
          aniVlanIfName);
        offset += wrote;
    }
    else
    {
        /* Match on indev veip0. */
        wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_MATCH_INDEV,
          uniVlanIfName);
        offset += wrote;
    }

    wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_GOTO_CHAIN,
      getTcChainId(&brgInfo, OMCI_FLOW_UPSTREAM));
    offset += wrote;

    wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);

    printLinuxTcCmd(getFlowUsDirName(), cmd);
    sendLinuxTcCmd("omci_pal", cmd);
}

/*****************************************************************************
*  FUNCTION:  tcUtl_addGotoChainOnDev
*  PURPOSE:   Add a goto chain command to go from the default chain to the
*             specified chain.
*  PARAMETERS:
*      devIfNameP - device name.
*      tcDirNameP - Linux tc direction.
*      fromChainId - source chain id.
*      toChainId - destination chain id
*      pref - rule preference.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_addGotoChainOnDev(char *devIfNameP, char *tcDirNameP,
  char *inDevIfNameP, UINT16 fromChainId, UINT16 toChainId, UINT32 pref)
{
    char cmd[TC_CMD_LEN_MAX] = {0};
    UINT16 offset = 0, wrote = 0, max = TC_CMD_LEN_MAX;

    wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_MATCH_CHAIN_HDR,
      devIfNameP, tcDirNameP, pref, fromChainId);
    offset += wrote;

    /* Refer to NOTES_ON_VIF. */
    if (inDevIfNameP != NULL)
    {
        wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_MATCH_INDEV,
          inDevIfNameP);
        offset += wrote;
    }

    wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_GOTO_CHAIN,
      toChainId);
    offset += wrote;

    wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);
    offset += wrote;

    printLinuxTcCmd(tcDirNameP, cmd);
    sendLinuxTcCmd("omci_pal", cmd);

    palRuleTrace("devIfc=%s, tcFlowDir=%s, inDevIfNameP=%s, "
      "fromChainId=%u, toChainId=%u, pref=%u, tc_cmd=%s\n",
      CHECK_INTF_PTR(devIfNameP), tcDirNameP,
      ((inDevIfNameP == NULL) ? "null" : inDevIfNameP),
      fromChainId, toChainId, pref, cmd);
}

/*****************************************************************************
*  FUNCTION:  tcUtl_addBaseChainsOnRealUni
*  PURPOSE:   Add base chains on the given physical UNI.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port.
*      uniIfNameP - UNI port interface name.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_addBaseChainsOnRealUni(OmciPhyInfo_t *uniPortP,
  char *uniIfNameP)
{
    /* Upstream: goto chain X. */
    tcUtl_addGotoChainOnDev(uniIfNameP,
      getTcUniFlowDir(uniPortP->phyType, OMCI_FLOW_UPSTREAM), NULL,
      TC_CHAINID_DEFAULT,
      getTcChainId(uniPortP, OMCI_FLOW_UPSTREAM),
      TC_PREF_UNIUS_DEFAULT);

    /* Downstream: match chain 0, goto base chain Z (non-multicast). */
    tcUtl_addGotoChainOnDev(uniIfNameP,
      getTcUniFlowDir(uniPortP->phyType, OMCI_FLOW_DOWNSTREAM), NULL,
      TC_CHAINID_DEFAULT,
      getTcChainId(uniPortP, OMCI_FLOW_DOWNSTREAM),
      TC_PREF_UNIDS_DEFAULT);
}

/*****************************************************************************
*  FUNCTION:  tcUtl_addBaseChainsOnOtherUni
*  PURPOSE:   Set a downstream chain on the UNI device. It serves for
*             UNI-side VLAN operations related to Extended VLAN ME, it is
*             1:1 mapped to a UNI device.
*             The chain is removed when qdisc is disabled on the UNI device.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port.
*      uniIfNameP - UNI port interface name.
*      inDevIfNameP - Name of the ingress device related to the UNI port.
*  RETURNS:
*      None.
*  NOTES:
*      This function is for VEIP or IP host interface types. Refer to
*      NOTES_ON_VIF.
*****************************************************************************/
void tcUtl_addBaseChainsOnOtherUni(OmciPhyInfo_t *uniPortP,
  char *uniIfNameP, char *inDevIfNameP)
{
    if (isOtherUni(uniPortP->phyType) != TRUE)
    {
        omciLog_error("uniPort(%d,%u) is not applicable to this function",
          uniPortP->phyType, uniPortP->phyId);
        return;
    }

    /* Upstream: goto chain X. */
    tcUtl_addGotoChainOnDev(uniIfNameP,
      getTcUniFlowDir(uniPortP->phyType, OMCI_FLOW_UPSTREAM), NULL,
      TC_CHAINID_DEFAULT,
      getTcChainId(uniPortP, OMCI_FLOW_UPSTREAM),
      TC_PREF_UNIUS_DEFAULT);

    /* Downstream: match indev, goto chain Y. */
    tcUtl_addGotoChainOnDev(uniIfNameP,
      getTcUniFlowDir(uniPortP->phyType, OMCI_FLOW_DOWNSTREAM), inDevIfNameP,
      TC_CHAINID_DEFAULT,
      getDsInDevChainId(uniPortP),
      TC_PREF_UNIDS_INDEV_DEFAULT);

    /* Downstream: match chain Y, goto base chain Z (non-multicast). */
    tcUtl_addGotoChainOnDev(uniIfNameP,
      getTcUniFlowDir(uniPortP->phyType, OMCI_FLOW_DOWNSTREAM), NULL,
      getDsInDevChainId(uniPortP),
      getTcChainId(uniPortP, OMCI_FLOW_DOWNSTREAM),
      TC_PREF_UNIDS_INDEV_DEFAULT);
}

/*****************************************************************************
*  FUNCTION:  tcUtl_delBaseChainRulesOnUni
*  PURPOSE:   Delete base chain (non-multicast) rules on the given UNI by
*             deleting the base chains.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port.
*      uniIfNameP - UNI port interface name.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_delBaseChainRulesOnUni(OmciUniTp_t *uniPortP, char *uniIfNameP)
{
    if (isPhyUniVeip(uniPortP->phyType) == TRUE)
    {
        /* Support single VEIP. */
        (void)bcm_omcipm_rebaseCounters(PORT_VEIP);
    }

    tcUtl_deleteChain(uniIfNameP,
      getTcUniFlowDir(uniPortP->phyType, OMCI_FLOW_UPSTREAM),
      getTcChainId(uniPortP, OMCI_FLOW_UPSTREAM));

    tcUtl_deleteChain(uniIfNameP,
      getTcUniFlowDir(uniPortP->phyType, OMCI_FLOW_DOWNSTREAM),
      getTcChainId(uniPortP, OMCI_FLOW_DOWNSTREAM));
}

/*****************************************************************************
*  FUNCTION:  tcUtl_addDsMcastGemRulesOnUni
*  PURPOSE:   Add a downstream rule for the given multicast GEM on the UNI
*             device, with action goto the GEM chain on that UNI.
*             A downstream multicast GEM chain controls the downstream
*             tagging of multicast frames from the multicast GEM port.
*             A UNI device may have two separate chains, one base chain
*             (not the default chain 0, as deleting chain #0 will also delete
*             all other chains on the network device) and one multicast chain.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port.
*      uniIfNameP - UNI port interface name.
*      aniPortP - pointer to the ANI-side(GEM) port.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_addDsMcastGemRulesOnUni(OmciPhyInfo_t *uniPortP, char *uniIfNameP,
  OmciPhyInfo_t *aniPortP)
{
    char cmd[TC_CMD_LEN_MAX] = {0};
    UINT16 offset = 0, wrote = 0, max = TC_CMD_LEN_MAX;
    UINT16 fromChainId;
    UINT16 tcPref;

    if (aniPortP->gemPortType != OMCI_SERVICE_MULTICAST)
    {
        omciLog_error("aniPort(%d,%u) is not a multicast GEM",
          aniPortP->phyType, aniPortP->phyId);
        return;
    }

    tcPref = getTcUniPreference(OMCIPAL_RULETYPE_MCAST, OMCI_FLOW_DOWNSTREAM,
      aniPortP->phyId);
    if (tcPref >= TC_PREF_MAX)
    {
        omciLog_error("Invalid preference %u for aniPort(%d,%u)", tcPref,
          aniPortP->phyType, aniPortP->phyId);
        return;
    }

    fromChainId = (isOtherUni(uniPortP->phyType) == TRUE) ?
      getDsInDevChainId(uniPortP) : TC_CHAINID_DEFAULT;

    wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_CHAIN_MATCH_U32_HDR,
      uniIfNameP, getTcUniFlowDir(uniPortP->phyType, OMCI_FLOW_DOWNSTREAM),
      tcPref,
      fromChainId,
      getTcGemVal(aniPortP->phyId),
      TC_GEM_MASK);
    offset += wrote;

    wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_GOTO_CHAIN,
      getDsMcastChainId(uniPortP));
    offset += wrote;

    wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);

    printLinuxTcCmd(getFlowDsDirName(), cmd);
    sendLinuxTcCmd("omci_pal", cmd);
}

/*****************************************************************************
*  FUNCTION:  tcUtl_delDsMcastGemRulesOnUni
*  PURPOSE:   Delete downstream multicast rules on the given UNI by
*             deleting the downstream multicast chain.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port.
*      uniIfNameP - UNI port interface name.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_delDsMcastGemRulesOnUni(OmciUniTp_t *uniPortP, char *uniIfNameP,
  OmciPhyInfo_t *aniPortP)
{
    char cmd[TC_CMD_LEN_MAX] = {0};
    UINT16 offset = 0, wrote = 0, max = TC_CMD_LEN_MAX;
    UINT16 tcPref = getTcUniPreference(OMCIPAL_RULETYPE_MCAST,
      OMCI_FLOW_DOWNSTREAM, aniPortP->phyId);

    if (tcPref >= TC_PREF_MAX)
    {
        omciLog_error("Invalid preference %u for aniPort(%d,%u)", tcPref,
          aniPortP->phyType, aniPortP->phyId);
        return;
    }

    /* Delete the goto-chain action. */
    wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_DEL_PREF,
      uniIfNameP, getTcUniFlowDir(uniPortP->phyType, OMCI_FLOW_DOWNSTREAM),
      tcPref);
    offset += wrote;

    wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);

    printLinuxTcCmd(getFlowDsDirName(), cmd);
    sendLinuxTcCmd("omci_pal", cmd);

    /* Delete the multicast chain. */
    tcUtl_deleteChain(uniIfNameP,
      getTcUniFlowDir(uniPortP->phyType, OMCI_FLOW_DOWNSTREAM),
      getDsMcastChainId(uniPortP));
}

/*****************************************************************************
*  FUNCTION:  tcUtl_setBaseChainDefaultRuleOnUni
*  PURPOSE:   Insert default rule.
*  PARAMETERS:
*      phyInfo - pointer to the physical port information.
*      devIfNameP - "real" device interface name (uni-side).
*      virtIfNameP - virtual interface name related to devIfNameP.
*      flowDir - flow direction.
*      action - forward to drop.
*      pref - rule preference.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_setBaseChainDefaultRuleOnUni(OmciPhyInfo_t *phyInfo, char *devIfNameP,
  char *virtIfNameP, OmciFLowDirection flowDir, OwPalFlowDefaultAction action,
  UINT32 pref)
{
    char cmd[TC_CMD_LEN_MAX] = {0};
    UINT16 offset = 0, wrote = 0, max = TC_CMD_LEN_MAX;
    char *redirDevNameP = NULL;
    char *uniIfNameP = NULL;

    if ((flowDir != OMCI_FLOW_UPSTREAM) && (flowDir != OMCI_FLOW_DOWNSTREAM))
    {
        omciLog_error("Invalid flowDir=%d", flowDir);
        return;
    }

    uniIfNameP = getTcUniDevName(phyInfo->phyType, devIfNameP, virtIfNameP);
    redirDevNameP = tcUtl_getTcUniRedirDevName(phyInfo, devIfNameP, virtIfNameP);

    if (flowDir == OMCI_FLOW_UPSTREAM)
    {
        /* Redirect the packet in upstream direction. */
        wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_MATCH_ALL,
          uniIfNameP,
          getTcUniFlowDir(phyInfo->phyType, flowDir),
          pref, getTcChainId(phyInfo, flowDir));
        offset += wrote;

        if (action == OWPAL_FLOW_ACTION_ACCEPT)
        {
            if (redirDevNameP != NULL)
            {
                wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_REDIRECT,
                  getVfrwdFlowDir(), redirDevNameP);
                offset += wrote;
                wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);
                offset += wrote;
            }
        }
        else
        {
            wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_DROP);
            offset += wrote;

            wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);
            offset += wrote;
        }
    }
    else
    {
        /* flowDir == OMCI_FLOW_DOWNSTREAM */
        wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_MATCH_ALL,
          uniIfNameP, getTcUniFlowDir(phyInfo->phyType, flowDir),
          pref, getTcChainId(phyInfo, flowDir));
        offset += wrote;

        if ((action == OWPAL_FLOW_ACTION_ACCEPT) &&
          (isPhyUniDpChainAllowed(phyInfo->phyType) == TRUE))
        {
            /* Goto DS DP chain after VLAN action. */
            wrote = snprintf(&cmd[offset], max - offset,
              TC_ACTION_GOTO_CHAIN, TC_CHAINID_UNIDSDP);
            offset += wrote;
        }
        else
        {
            wrote = snprintf(&cmd[offset], max - offset,
              (action == OWPAL_FLOW_ACTION_ACCEPT) ?
              TC_ACTION_FORWARD : TC_ACTION_DROP);
            offset += wrote;
        }

        wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);
        offset += wrote;
    }

    printLinuxTcCmd(getFlowDirName(flowDir), cmd);
    sendLinuxTcCmd("omci_pal", cmd);

    palRuleTrace("uniPort(%d,%u), devIfc=%s, flowDir=%s, action=%d, "
      "pref=%u, tc_cmd=%s\n",
      phyInfo->phyType, phyInfo->phyId, CHECK_INTF_PTR(devIfNameP),
      getFlowDirName(flowDir), action, pref, cmd);
}

/*****************************************************************************
*  FUNCTION:  tcUtl_addSingleRuleOnUni
*  PURPOSE:   Insert a rule on a UNI. The rule can be based on EXT VLAN ME
*             or multicast related MEs.
*  PARAMETERS:
*      phyInfo - pointer to the physical port information.
*      devIfNameP - "real" device interface name (uni-side).
*      virtIfNameP - virtual interface name related to devIfNameP.
*      flowDir - flow direction.
*      ruleIdx - OMCI rule index.
*      pathFlowP - pointer to the path flow.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_addSingleRuleOnUni(OmciPhyInfo_t *phyInfo, char *devIfNameP,
  char *virtIfNameP, OmciFLowDirection flowDir, OmciPalVlanRuleType ruleType,
  UINT16 ruleIdx, OmciPathFlow_t *pathFlowP)
{
    char cmd[TC_CMD_LEN_MAX] = {0};
    UINT16 offset = 0, wrote = 0, max = TC_CMD_LEN_MAX;
    OmciFlowFilterVlanVal_t *vlanFilterP = NULL;
    OmciFlowFilterEthType_t *ethTypeP = NULL;
    OmciFlowFilterIPv4Type_t *ipv4FilterP = NULL;
    UBOOL8 isActionEmpty = TRUE;
    UINT16 tcPref = getTcUniPreference(ruleType, flowDir, ruleIdx);
    UINT16 tcChainId;
    char *redirDevNameP = NULL;
    char *uniIfNameP = NULL;

    if (tcPref >= TC_PREF_MAX)
    {
        omciLog_error("Invalid preference %u", tcPref);
        return;
    }

    uniIfNameP = getTcUniDevName(phyInfo->phyType, devIfNameP, virtIfNameP);
    redirDevNameP = tcUtl_getTcUniRedirDevName(phyInfo, devIfNameP, virtIfNameP);

    tcChainId = ((ruleType == OMCIPAL_RULETYPE_MCAST) &&
      (flowDir == OMCI_FLOW_DOWNSTREAM)) ?
      getDsMcastChainId(phyInfo) :
      getTcChainId(phyInfo, flowDir);

    /*
     * Special handling for the matchall case. This is the result of
     * "downstream mode" setting in the Extended VLAN ME.
     */
    if (isPathFlowMatchAll(pathFlowP) == TRUE)
    {
        tcUtl_setBaseChainDefaultRuleOnUni(phyInfo, devIfNameP, virtIfNameP,
          flowDir, ((pathFlowP->flowDenied) ?
          OWPAL_FLOW_ACTION_DROP : OWPAL_FLOW_ACTION_ACCEPT),
          tcPref);
        return;
    }

    if (validatePathFlow(flowDir, pathFlowP) != BCMRET_SUCCESS)
    {
        omciLog_error("validatePathFlow() failed");
        return;
    }

    ethTypeP = &(pathFlowP->filter.ethType);
    ipv4FilterP = &(pathFlowP->filter.ipv4);

    /* Build the classifier command. */
    if (pathFlowP->filter.vlan.nbrOfTags == 0)
    {
        if (!OMCI_IS_DONT_CARE(ipv4FilterP->val) &&
          (ipv4FilterP->type == e_IPV4_FILT_PROTO))
        {
            /* IGMP/MLD rule: first filter on ethType. */
            wrote = snprintf(&cmd[offset], max - offset,
              TC_FILTER_MATCH_ETHTYPE_HDR_0TAG,
              uniIfNameP,
              getTcUniFlowDir(phyInfo->phyType, flowDir),
              tcPref, OMCI_FILTER_ETHER_0800, tcChainId);
            offset += wrote;

            /* IGMP/MLD rule: then filter on ip_proto. */
            wrote = snprintf(&cmd[offset], max - offset,
              TC_FILTER_IPPROTO, ipv4FilterP->val);
            offset += wrote;
        }
        /*
         * Use else here, as IGMP/MLD rule and Extended VLAN rule
         * do not co-exist.
         */
        else if (!OMCI_IS_DONT_CARE(ethTypeP->val))
        {
            wrote = snprintf(&cmd[offset], max - offset,
              TC_FILTER_MATCH_ETHTYPE_HDR_0TAG,
              uniIfNameP,
              getTcUniFlowDir(phyInfo->phyType, flowDir),
              tcPref, ethTypeP->val, tcChainId);
            offset += wrote;
        }
        else
        {
            /* Default filter for 0-tagged frames. */

            wrote = snprintf(&cmd[offset], max - offset,
              TC_FILTER_MATCH_CHAIN_HDR,
              uniIfNameP,
              getTcUniFlowDir(phyInfo->phyType, flowDir),
              tcPref, tcChainId);
            offset += wrote;

            wrote = snprintf(&cmd[offset], max - offset,
              TC_FILTER_MATCH_NUM_OF_VLANS,
              pathFlowP->filter.vlan.nbrOfTags);
            offset += wrote;
        }
    }
    else if (isPathFlowFilterOnTagged(pathFlowP) == TRUE)
    {
        vlanFilterP = (pathFlowP->filter.vlan.nbrOfTags >= 2) ?
          &pathFlowP->filter.vlan.outer : &pathFlowP->filter.vlan.inner;

        /* Check TPID filter. */
        if (!OMCI_IS_DONT_CARE(vlanFilterP->tpid))
        {
            wrote = snprintf(&cmd[offset], max - offset,
              TC_FILTER_MATCH_VLAN_TPID_HDR,
              uniIfNameP,
              getTcUniFlowDir(phyInfo->phyType, flowDir),
              tcPref, getTcFilterTpid(vlanFilterP->tpid), tcChainId);
            offset += wrote;
        }
        else
        {
            wrote = snprintf(&cmd[offset], max - offset,
              TC_FILTER_MATCH_VLAN_HDR,
              uniIfNameP,
              getTcUniFlowDir(phyInfo->phyType, flowDir),
              tcPref, tcChainId);
            offset += wrote;
        }

        /* Add filter based on number of VLAN tags. */
        wrote = snprintf(&cmd[offset], max - offset,
          TC_FILTER_MATCH_NUM_OF_VLANS,
          pathFlowP->filter.vlan.nbrOfTags);
        offset += wrote;

        /* For tagged frames, first add outer tag filter. */
        buildFilterVlanCmd(vlanFilterP, 0, cmd, offset, max, wrote);

        /* For frames with 2 or more tags, also add inner tag filter. */
        if (pathFlowP->filter.vlan.nbrOfTags >= 2)
        {
            vlanFilterP = &pathFlowP->filter.vlan.inner;

            /* Check TPID filter. */
            if (!OMCI_IS_DONT_CARE(vlanFilterP->tpid))
            {
                wrote = snprintf(&cmd[offset], max - offset,
                  TC_FILTER_INNER_TPID,
                  getTcFilterTpid(vlanFilterP->tpid));
                offset += wrote;
            }

            buildFilterVlanCmd(vlanFilterP, 1, cmd, offset, max, wrote);
        }

        /*
         * In a Linux tc command, Ethtype or IP protocol filter must
         * occur after TPID filters.
         */
        if (!OMCI_IS_DONT_CARE(ipv4FilterP->val) &&
          (ipv4FilterP->type == e_IPV4_FILT_PROTO))
        {
            /*
             * Sanity check on configurations not used in practice,
             * but continue the handling.
             */
            if (pathFlowP->filter.vlan.nbrOfTags >= 2)
            {
                omciLog_error("Multicast service using %u-tagged IGMP "
                  "frames is not expected.",
                pathFlowP->filter.vlan.nbrOfTags);
            }

            /* IGMP/MLD rule: first filter on ethType. */
            wrote = snprintf(&cmd[offset], max - offset, " %s 0x%x",
              tcFilterEthTypeNames[pathFlowP->filter.vlan.nbrOfTags],
              OMCI_FILTER_ETHER_0800);
            offset += wrote;

            /* IGMP/MLD rule: then filter on ip_proto. */
            wrote = snprintf(&cmd[offset], max - offset,
              TC_FILTER_IPPROTO, ipv4FilterP->val);
            offset += wrote;
        }
        /*
         * Use else here, as IGMP/MLD rule and Extended VLAN rule
         * do not co-exist.
         */
        else if (!OMCI_IS_DONT_CARE(ethTypeP->val))
        {
            wrote = snprintf(&cmd[offset], max - offset, " %s 0x%x",
             tcFilterEthTypeNames[pathFlowP->filter.vlan.nbrOfTags],
             ethTypeP->val);
            offset += wrote;
        }
    }
    else
    {
        omciLog_error("Invalid nbrOfTags %u",
          pathFlowP->filter.vlan.nbrOfTags);
    }

    /* Build the VLAN action command. */
    wrote = buildVlanActionCmd(pathFlowP, cmd + offset, max - offset);
    isActionEmpty = (wrote > 0) ? FALSE : isActionEmpty;
    offset += wrote;

    if (flowDir == OMCI_FLOW_UPSTREAM)
    {
        /* If DSCP2PBIT is not needed or not supported - done. */
        if ((pathFlowP->filter.ipv4.type != e_IPV4_FILT_DSCP_1P) ||
          ((pathFlowP->filter.ipv4.type == e_IPV4_FILT_DSCP_1P) &&
          (tcUtl_isDscp2PbitActionSupported(pathFlowP) != TRUE)))
        {
            if (redirDevNameP != NULL)
            {
                wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_REDIRECT,
                  getVfrwdFlowDir(), redirDevNameP);
                offset += wrote;
                isActionEmpty = FALSE;
            }

            if (isActionEmpty == TRUE)
            {
                wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_FORWARD);
                offset += wrote;
            }
        }
        else
        {
            /* Otherwise, goto US DSCP2PBIT chain. */
            wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_GOTO_CHAIN,
              TC_CHAINID_UNIUSDSCP2PBIT);
        }
    }
    else
    {
        /* Downstream. */
        if (isPhyUniDpChainAllowed(phyInfo->phyType) == TRUE)
        {
            /* Goto DS DP chain after VLAN action. */
            wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_GOTO_CHAIN,
              TC_CHAINID_UNIDSDP);
            offset += wrote;
        }
    }

    printLinuxTcCmd(getFlowDirName(flowDir), cmd);
    sendLinuxTcCmd("omci_pal", cmd);

    palRuleTrace("uniPort(%d,%u), devIfc=%s, virtIfc=%s, flowDir=%s, "
      "ruleIdx=%u, tc_cmd=%s\n",
      phyInfo->phyType, phyInfo->phyId, CHECK_INTF_PTR(devIfNameP),
      CHECK_INTF_PTR(virtIfNameP),
      getFlowDirName(flowDir), ruleIdx, cmd);
}

/*****************************************************************************
*  FUNCTION:  tcUtl_setRedirRulesOnBrgIf
*  PURPOSE:   Insert rules on brgIfNameP to redirect (or copy) matched
*             frames to redirDevNameP. This function may be used to emulate
*             the Linux bridging function, for example, for a bridge
*             connected with an IP host.
*  PARAMETERS:
*      brgIfNameP - bridge interface name.
*      redirDevNameP - The redirect device name.
*      tcDirNameP - Linux tc direction on redirDevNameP.
*      flowDir - flow direction.
*      pref - rule preference.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_setRedirRulesOnBrgIf(char *brgIfNameP,
  char *redirDevNameP, char *tcDirNameP, OmciFLowDirection flowDir,
  UINT32 pref)
{
    char macStr[MAC_STR_LEN + 1] = {0};
    UINT8 macNum[MAC_ADDR_LEN] = {0};
    char macMaskStr[MASKED_MAC_STR_LEN + 1] = {0};

    /* Match CPE MAC address and redirect to redirDevNameP. */
    devCtl_getBaseMacAddress(macNum);
    macNumToStr(macNum, macStr);
    addMatchMacCmd(TC_ACTION_REDIRECT, brgIfNameP, redirDevNameP,
      tcDirNameP, flowDir, pref, macStr);

    /* Match bcast/mcast MAC address and mirror(copy) to redirDevNameP. */
    snprintf(macMaskStr, sizeof(macMaskStr), "%s", MASKED_MCAST_MAC_STR);
    addMatchMacCmd(TC_ACTION_MIRROR, brgIfNameP, redirDevNameP,
      tcDirNameP, flowDir, pref, macMaskStr);
}

/*****************************************************************************
*  FUNCTION:  tcUtl_addSinglRuleOnAni
*  PURPOSE:   Add one ANI-side rule.
*  PARAMETERS:
*      aniPortP - pointer to the ANI-side(GEM) port.
*      flowDir - upstream or downstream.
*      aniInfoP - pointer to the ANI-side(GEM) data.
*      ruleIdx - OMCI rule index.
*      pathFlowP - pointer to the path flow.
*      uniPortP - pointer to the UNI port.
*      uniInfoP - pointer to the UNI-side data.
*      isDefaultRule - whether this is a default rule on the ANI side,
*        derived from the "Forward operation" attribute.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_addSinglRuleOnAni(OmciPhyInfo_t *aniPortP, OmciFLowDirection flowDir,
  OmciAniInfo_t *aniInfoP, UINT16 ruleIdx, OmciPathFlow_t *pathFlowP,
  OmciUniTp_t *uniPortP, OmciUniInfo_t *uniInfoP, UBOOL8 isDefaultRule)
{
    char cmd[TC_CMD_LEN_MAX] = {0};
    UINT16 offset = 0, wrote = 0, max = TC_CMD_LEN_MAX;
    OmciFlowFilterVlanVal_t *vlanFilterP = NULL;
    OmciL2DataCfgGem_t *gemCfgP = getGemCfg(aniInfoP);
    UINT32 tmOption = getOnuTmOption(aniInfoP);
    OmciPhyInfo_t filterPhyInfo = {0};
    UINT16 brgIdx = 0;
    UINT16 preference = 0;
    char *dsDevNameP = NULL;
    char *dsDevDirNameP = NULL;

    /* Build the filter command. */

    if (flowDir == OMCI_FLOW_UPSTREAM)
    {
        filterPhyInfo.phyType = OMCI_PHY_BRG;
        filterPhyInfo.phyId = getUniBrgMapperIdx(uniInfoP);
    }
    else
    {
        filterPhyInfo.phyType = OMCI_PHY_GPON;
        filterPhyInfo.phyId = aniPortP->phyId;
    }

    /*
     * Use TC_FILTER_MATCH_VLAN_HDR here, as an ANi-side filter does not
     * have TPID information.
     */

    if (flowDir == OMCI_FLOW_UPSTREAM)
    {
        preference = (isDefaultRule == FALSE) ?
          getTcAniUsPreference(ruleIdx) :
          getTcAniUsDefaultPreference(ruleIdx);
        if (preference >= TC_PREF_MAX)
        {
            omciLog_error("Invalid preference %u", preference);
            return;
        }

        wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_MATCH_VLAN_HDR,
          getTcAniDevName(GPON_DEV_IFNAME), getTcAniFlowDir(flowDir),
          preference, getTcChainId(&filterPhyInfo, flowDir));
        offset += wrote;
    }
    else
    {
        brgIdx = getUniBrgMapperIdx(uniInfoP);

        preference = getTcAniGemDsPreference(brgIdx, ruleIdx, isDefaultRule);
        if (preference >= TC_PREF_MAX)
        {
            omciLog_error("Invalid preference %u", preference);
            return;
        }

        wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_MATCH_VLAN_HDR,
          getTcAniDevName(GPON_DEV_IFNAME), getTcAniFlowDir(flowDir),
          preference,
          getTcChainId(&filterPhyInfo, flowDir));
        offset += wrote;
    }

    if (isPathFlowFilterOnTagged(pathFlowP) == TRUE)
    {
        wrote = snprintf(&cmd[offset], max - offset,
          TC_FILTER_MATCH_NUM_OF_VLANS,
          pathFlowP->filter.vlan.nbrOfTags);
        offset += wrote;

        /* Always inner for an ANI-side filter. Refer to addAniRuleExt(). */
        vlanFilterP = &pathFlowP->filter.vlan.inner;

        if (!OMCI_IS_DONT_CARE(vlanFilterP->vid))
        {
            wrote = snprintf(&cmd[offset], max - offset, " %s %u",
              tcFilterVidNames[0], vlanFilterP->vid);
            offset += wrote;
        }

        if (!OMCI_IS_DONT_CARE(vlanFilterP->pbits))
        {
            wrote = snprintf(&cmd[offset], max - offset, " %s %u",
              tcFilterPbitNames[0], vlanFilterP->pbits);
            offset += wrote;
        }
    }
    else if (pathFlowP->filter.vlan.nbrOfTags == 0)
    {
        wrote = snprintf(&cmd[offset], max - offset,
          TC_FILTER_MATCH_NUM_OF_VLANS,
          pathFlowP->filter.vlan.nbrOfTags);
        offset += wrote;
    }

    if (pathFlowP->flowDenied == TRUE)
    {
        wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_DROP);
        offset += wrote;
        wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);
        offset += wrote;
    }
    else
    {
        /* Build the GEM and queue mapping command. */
        if (flowDir == OMCI_FLOW_UPSTREAM)
        {
#if defined(SKB_BCMMARK_SUPPORT)
            wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_SKBEDIT_BCMMARK,
              getTcGemVal(aniPortP->phyId), TC_GEM_MASK);
#else
            wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_SKBEDIT_MARK,
              getTcGemVal(aniPortP->phyId), TC_GEM_MASK);
#endif
            offset += wrote;

            /*
             * The upstream queue info is not available in GEM port ME when the
             * traffic management option is rate controlled.
             */
            if ((tmOption != OMCI_TRAFFIC_MANAGEMENT_RATE) &&
              (palIsOmciSetQueue() == TRUE) &&
              (isQidValid(gemCfgP->usPQId) == TRUE))
            {
                wrote = snprintf(&cmd[offset], max - offset,
                  TC_ACTION_SKBEDIT_MARK, getTcQidVal(gemCfgP->usPQId),
                  TC_QID_MASK);
                offset += wrote;
            }

            /* Goto US Drop Precedence chain after GEM mapping. */
            wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_GOTO_CHAIN,
              TC_CHAINID_ANIUSDP);
            offset += wrote;
        }
        else if (flowDir == OMCI_FLOW_DOWNSTREAM)
        {
            if ((palIsOmciSetQueue() == TRUE) &&
              (isQidValid(gemCfgP->dsPQId) == TRUE))
            {
                wrote = snprintf(&cmd[offset], max - offset,
                  TC_ACTION_SKBEDIT_MARK, getTcQidVal(gemCfgP->dsPQId),
                  TC_QID_MASK);
                offset += wrote;
            }

            getTcAniDsRedirectDev(aniInfoP, uniPortP, uniInfoP,
              &dsDevNameP, &dsDevDirNameP);

            if (isGemUcast(aniPortP) == TRUE)
            {
                /*
                 * A unicast GEM port is linked with one bridge in the OMCI
                 * data model. Use TC_ACTION_REDIRECT here.
                 */
                wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_REDIRECT,
                  dsDevDirNameP, dsDevNameP);
                offset += wrote;
            }
            else
            {
                /*
                 * A downstream multicast or broadcast GEM port can be linked
                 * with multiple bridges in the OMCI data model. The downstream
                 * traffic needs to be replicated to those bridges.
                 * Use TC_ACTION_CONTINUE here, as there can be multiple rules
                 * on a single GEM port, and all matched traffic should be
                 * replicated.
                 * Notes:
                 * - The OLT may incrementally add/delete services, in which
                 *   case the linux bridges may be incrementally created or
                 *   removed. For this reason, this implementation does not
                 *   include all downstream interfaces in a single command
                 *   as shown in the following example.
                 *     "action mirred egress mirror dev gpon1 " \
                 *     "action mirred egress mirror dev gpon2 " \
                 *     "action mirred egress redirect dev gpon3"
                 * - Because TC_ACTION_CONTINUE is used here, in case if
                 *   an OLT mis-configures the ONU, a packet from a GEM port and
                 *   destined to a bridge may match two rules, a specific rule
                 *   and a default rule, therefore, this packet may be replicated
                 *   twice for this bridge, this needs to be avoided. Check
                 *   whether the OLT uses a valid "Forward Operation" code point.
                 */
                wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_MIRROR,
                  dsDevDirNameP, dsDevNameP);
                offset += wrote;
                wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_CONTINUE);
                offset += wrote;
            }
        }
    }

    printLinuxTcCmd(getFlowDirName(flowDir), cmd);
    sendLinuxTcCmd("omci_pal", cmd);

    palRuleTrace("aniPort(%d,%u), flowDir=%s, ruleIdx=%u, tc_cmd=%s\n",
      aniPortP->phyType, aniPortP->phyId, getFlowDirName(flowDir),
      ruleIdx, cmd);
}

/*****************************************************************************
*  FUNCTION:  tcUtl_addDefaultUsDropRuleOnAni
*  PURPOSE:   Add an explicit lowest priority upstream rule to drop
*             unmatched frames.
*  PARAMETERS:
*      aniPortP - pointer to the ANI-side(GEM) port.
*      aniInfoP - pointer to the ANI-side(GEM) data.
*      ruleIdx  - OMCI rule index.
*      uniPortP - pointer to the UNI port.
*      uniInfoP - pointer to the UNI-side data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_addDefaultUsDropRuleOnAni(OmciPhyInfo_t *aniPortP,
  OmciAniInfo_t *aniInfoP __attribute__((unused)), UINT16 ruleIdx,
  OmciUniTp_t *uniPortP __attribute__((unused)), OmciUniInfo_t *uniInfoP)
{
    char cmd[TC_CMD_LEN_MAX] = {0};
    UINT16 offset = 0, wrote = 0, max = TC_CMD_LEN_MAX;
    OmciPhyInfo_t filterPhyInfo = {0};
    OmciFLowDirection flowDir = OMCI_FLOW_UPSTREAM;
    UINT16 preference = 0;

    /* Do nothing if GEM port is DS only. */
    if (aniPortP->gemPortType != OMCI_SERVICE_UNICAST)
    {
        return;
    }

    /* Build the filter command. */

    filterPhyInfo.phyType = OMCI_PHY_BRG;
    filterPhyInfo.phyId = getUniBrgMapperIdx(uniInfoP);

    preference = getTcAniUsDefaultPreference(ruleIdx);
    if (preference >= TC_PREF_MAX)
    {
        omciLog_error("Invalid preference %u", preference);
        return;
    }

    wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_MATCH_ALL,
      getTcAniDevName(GPON_DEV_IFNAME), getTcAniFlowDir(flowDir),
      preference, getTcChainId(&filterPhyInfo, flowDir));
    offset += wrote;

    wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_DROP);
    offset += wrote;

    wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);
    offset += wrote;

    printLinuxTcCmd(getFlowDirName(flowDir), cmd);
    sendLinuxTcCmd("omci_pal", cmd);

    palRuleTrace("aniPort(%d,%u), flowDir=%s, ruleIdx=%u, tc_cmd=%s\n",
      aniPortP->phyType, aniPortP->phyId, getFlowDirName(flowDir),
      ruleIdx, cmd);
}

/*****************************************************************************
*  FUNCTION:  tcUtl_delAniTagRulesByGem
*  PURPOSE:   Delete ANI-side rules (both GPON_DEV_IFNAME and other chains)
*             for the given GEM.
*  PARAMETERS:
*      aniPortP - pointer to the ANI-side(GEM) port.
*  RETURNS:
*      None.
*  NOTES:
*      A UNI port may have a chain and rules related to a multicast GEM port,
*      added by tcUtl_addDsMcastGemRulesOnUni(). When a GEM port is deleted,
*      the deletion triggers both owpal_rule_deleteUniTagRulesAndIf() and
*      owpal_rule_deleteAniTagRulesByGem(). owpal_rule_deleteUniTagRulesAndIf()
*      deletes all UNI-side rules, then later rutGpon_handleModelPath()
*      re-creates rules based on the updated OMCI MIB.
*      tcUtl_delAniTagRulesByGem() here does not need to handle UNI-side
*      rules if aniPortP is a multicast GEM port.
*****************************************************************************/
void tcUtl_delAniTagRulesByGem(OmciPhyInfo_t *aniPortP)
{
    /* Downstream: delete per-GEM-based "goto chain <gem-x>" rule. */
    tcUtl_delDsGemRuleOnGponDev(aniPortP);

    /* Downstream: delete <gem-x> chain to remove all rules on this chain. */
    tcUtl_deleteChain(getTcAniDevName(GPON_DEV_IFNAME), TC_INGRESS_NAME,
      getTcChainId(aniPortP, OMCI_FLOW_DOWNSTREAM));

    /* Upstream: do nothing. */

    palRuleTrace("aniPort(%d,%u), ret=%d\n",
      aniPortP->phyType, aniPortP->phyId, BCMRET_SUCCESS);
}

/*****************************************************************************
*  FUNCTION:  tcUtl_delDsAniTagRulesByGemBrg
*  PURPOSE:   Delete downstream GEM rules by GEM and bridge id.
*  PARAMETERS:
*      aniPortP - pointer to the ANI-side(GEM) port.
*      aniInfoP - pointer to the ANI-side(GEM) data.
*      brgInfoP - pointer to the bridge info.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_delDsAniTagRulesByGemBrg(OmciPhyInfo_t *aniPortP,
  OmciAniInfo_t *aniInfoP, OmciPhyInfo_t *brgInfoP)
{
    char cmd[TC_CMD_LEN_MAX] = {0};
    UINT16 offset = 0, wrote = 0, max = TC_CMD_LEN_MAX;
    UINT16 ruleIdx, ruleMax;

    /* Delete rules on the downstream GEM chain, based on pref value. */
    ruleMax = getAniUniNumOfDsRulesCurr(aniInfoP);
    for (ruleIdx = 0; ruleIdx <= ruleMax; ruleIdx++)
    {
        offset = wrote = 0;
        max = TC_CMD_LEN_MAX;

        wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_CHAIN_DEL_PREF,
          getTcAniDevName(GPON_DEV_IFNAME),
          getTcAniFlowDir(OMCI_FLOW_DOWNSTREAM),
          getTcAniGemDsPreference(brgInfoP->phyId, ruleIdx, FALSE),
          getTcChainId(aniPortP, OMCI_FLOW_DOWNSTREAM));
        offset += wrote;
        wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);

        printLinuxTcCmd(getFlowDsDirName(), cmd);
        sendLinuxTcCmd("omci_pal", cmd);
    }

    /* Delete default rules on the downstream GEM chain, based on pref value. */
    ruleMax = getAniUniNumOfDefDsRulesCurr(aniInfoP);
    for (ruleIdx = 0; ruleIdx <= ruleMax; ruleIdx++)
    {
        offset = wrote = 0;
        max = TC_CMD_LEN_MAX;

        wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_CHAIN_DEL_PREF,
          getTcAniDevName(GPON_DEV_IFNAME),
          getTcAniFlowDir(OMCI_FLOW_DOWNSTREAM),
          getTcAniGemDsPreference(brgInfoP->phyId, ruleIdx, TRUE),
          getTcChainId(aniPortP, OMCI_FLOW_DOWNSTREAM));
        offset += wrote;
        wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);

        printLinuxTcCmd(getFlowDsDirName(), cmd);
        sendLinuxTcCmd("omci_pal", cmd);
    }

    palRuleTrace("aniPort(%d,%u), aniDsRules(%u, %u), brgInfo(%u)\n",
      aniPortP->phyType, aniPortP->phyId,
      getAniUniNumOfDsRulesCurr(aniInfoP),
      getAniUniNumOfDefDsRulesCurr(aniInfoP), brgInfoP->phyId);
}

/*****************************************************************************
*  FUNCTION:  tcUtl_dumpAllRules
*  PURPOSE:   Show Linux tc rules on all devices managed by OMCI.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_dumpAllRules(void)
{
    UINT32 i;
    UINT32 devIfNum = palUtil_getOmciDomainDevNum();
    OmciIfOwnerInfo *devIfNames = palUtil_getOmciDomainDevNames();

    for (i = 0; i < devIfNum; i++)
    {
        showDevRules(devIfNames[i].ifNameP, TC_INGRESS_NAME);
        showDevRules(devIfNames[i].ifNameP, TC_EGRESS_NAME);
    }
}

/*****************************************************************************
*  FUNCTION:  tcUtl_saveTcCmdInBatchFile
*  PURPOSE:   Buffer the Linux tc commands in a batch file. Trigger
*             the execution when conditions are met.
*  PARAMETERS:
*      task - calling task name string.
*      cmdP - shell command string.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_saveTcCmdInBatchFile(char *task, char *cmdP)
{
    char *dataP = cmdP;

    palRuleTrace("%s -- %s\n", task, cmdP);

    /* The Linux tc batch file does not need the leading tc command. */
    while (*dataP != 0 && *(dataP++) != ' ') {}

    if (tcBatchCmdCtl.fileP == NULL)
    {
        int fd;

        (void)unlink(OMCI_TC_CMD_FILE);
        fd = open(OMCI_TC_CMD_FILE,
          O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
        tcBatchCmdCtl.fileP = (fd >= 0) ? fdopen(fd, "w") : NULL;
        if (tcBatchCmdCtl.fileP == NULL)
        {
            omciLog_error("Failed to open tc batch file %s",
              OMCI_TC_CMD_FILE);
            goto out1;
        }
    }

    fprintf(tcBatchCmdCtl.fileP, "%s\n", dataP);
    fflush(tcBatchCmdCtl.fileP);

    if (++tcBatchCmdCtl.cmdNum >= OMCI_TC_CMD_BATCH_MAX)
    {
        fclose(tcBatchCmdCtl.fileP);

        runTcBatchCmds();
        tcBatchCmdCtrlReset();
    }

out1:
    return;
}

/*****************************************************************************
*  FUNCTION:  tcUtl_flushTcCmdsInBatchFile
*  PURPOSE:   Execute the commands in the batch file.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_flushTcCmdsInBatchFile(void)
{
    if (tcBatchCmdCtl.fileP != NULL)
    {
        fflush(tcBatchCmdCtl.fileP);
        fclose(tcBatchCmdCtl.fileP);

        if (tcBatchCmdCtl.cmdNum > 0)
        {
            runTcBatchCmds();
        }
        tcBatchCmdCtrlReset();
    }
}

/*****************************************************************************
*  FUNCTION:  tcUtl_saveIpCmdInBatchFile
*  PURPOSE:   Buffer 'ip link del' commands during MIB reset in a batch file.
*             Triggers execution automatically when OMCI_IP_CMD_BATCH_MAX is
*             reached. Final flush is done by tcUtl_flushIpCmdsInBatchFile().
*  PARAMETERS:
*      task - calling task name string.
*      cmdP - full shell command string (e.g. "ip link del eth0.1 ...").
*  RETURNS:
*      None.
*  NOTES:
*      ip -batch expects bare sub-commands without the leading "ip" token.
*      This function strips the leading word before writing to the file.
*****************************************************************************/
void tcUtl_saveIpCmdInBatchFile(char *task, char *cmdP)
{
    char *dataP = cmdP;

    palRuleTrace("%s -- %s\n", task, cmdP);

    /* ip -batch does not accept the leading "ip" token — skip past it. */
    while (*dataP != 0 && *(dataP++) != ' ') {}

    if (ipBatchCmdCtl.fileP == NULL)
    {
        int fd;

        (void)unlink(OMCI_IP_CMD_FILE);
        fd = open(OMCI_IP_CMD_FILE,
          O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
        ipBatchCmdCtl.fileP = (fd >= 0) ? fdopen(fd, "w") : NULL;
        if (ipBatchCmdCtl.fileP == NULL)
        {
            omciLog_error("Failed to open ip batch file %s",
              OMCI_IP_CMD_FILE);
            return;
        }
    }

    fprintf(ipBatchCmdCtl.fileP, "%s\n", dataP);
    fflush(ipBatchCmdCtl.fileP);

    if (++ipBatchCmdCtl.cmdNum >= OMCI_IP_CMD_BATCH_MAX)
    {
        fclose(ipBatchCmdCtl.fileP);
        ipBatchCmdCtl.fileP = NULL;

        {
            char cmd[TC_CMD_LEN_MAX] = {0};
            int __unused_ret __attribute__((unused));

            snprintf(cmd, sizeof(cmd), "ip -force -batch %s 2>/dev/null",
              OMCI_IP_CMD_FILE);
            __unused_ret = system(cmd);
        }
        ipBatchCmdCtl.cmdNum = 0;
    }
}

/*****************************************************************************
*  FUNCTION:  tcUtl_flushIpCmdsInBatchFile
*  PURPOSE:   Execute any remaining 'ip link del' commands accumulated in the
*             batch file and reset the batch state.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_flushIpCmdsInBatchFile(void)
{
    if (ipBatchCmdCtl.fileP != NULL)
    {
        fflush(ipBatchCmdCtl.fileP);
        fclose(ipBatchCmdCtl.fileP);
        ipBatchCmdCtl.fileP = NULL;

        if (ipBatchCmdCtl.cmdNum > 0)
        {
            char cmd[TC_CMD_LEN_MAX] = {0};
            int __unused_ret __attribute__((unused));

            snprintf(cmd, sizeof(cmd), "ip -force -batch %s 2>/dev/null",
              OMCI_IP_CMD_FILE);
            __unused_ret = system(cmd);
        }
        ipBatchCmdCtl.cmdNum = 0;
    }
}

/*****************************************************************************
*  FUNCTION:  tcUtl_setCmdPrintMode
*  PURPOSE:   Set the Linux tc command print mode.
*  PARAMETERS:
*      enableMode - TRUE: enable print, FALSE: use omciLog_debug.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_setCmdPrintMode(UBOOL8 enableMode)
{
    tcPrintMode = enableMode;
}

/*****************************************************************************
*  FUNCTION:  tcUtl_printLinuxTcCmd
*  PURPOSE:   Print the Linux tc command.
*  PARAMETERS:
*      dirP - direction.
*      cmdP - Linux tc command.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_printLinuxTcCmd(char *dirP, char *cmdP)
{
    if (tcPrintMode == TRUE)
    {
        omciPrintf("\n  ---> %s tc_cmd=\"%s\"\n", dirP, cmdP);
    }
    else
    {
        omciLog_debug("  %s tc_cmd=\"%s\"\n", dirP, cmdP);
    }
}

/*****************************************************************************
*  FUNCTION:  tcUtl_setOffloadTrigger
*  PURPOSE:   Set the trigger for hardware offloading.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_setOffloadTrigger(void)
{
    static const char *trig = "tc_trigger";
    FILE *fp;

    fp = fopen("/proc/driver/enet/cmd", "w");
    if (!fp)
    {
        omciLog_error("Unable to open /proc/driver/enet/cmd for writing");
        return;
    }

    fwrite(trig, strlen(trig), 1, fp);
    fclose(fp);
}
