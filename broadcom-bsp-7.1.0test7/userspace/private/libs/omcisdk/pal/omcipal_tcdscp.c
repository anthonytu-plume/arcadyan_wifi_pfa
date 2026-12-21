/***********************************************************************
 *
 *  Copyright (c) 2024 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2024:proprietary:omcid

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
*      OMCI helper functions related to DSCP2PBIT mapping configuration.
*      Reference: "DSCP to P-bit mapping" attribute in 9.3.13 (ExtVlan ME).
*
*      Implementation notes: upstream/ingress frames on a UNI can be
*      0/1/2-tagged, they first pass through the VLAN action chain, then
*      the optional DSCP2PBIT chain (if DSCP2PBIT mapping is required).
*      Frames after the VLAN action chain are expected to be 1/2-tagged when
*      performing DSCP2PBIT mapping. This two-step approach avoids the rule
*      explosion issue caused by multiplication of 64 dscp values with other
*      classification criteria (such as VID/pbits), but has some limitations
*      or complexity, when the DSCP2PBIT mapping need to be performed on the
*      inner VLAN of a 2-tagged frame as the result of the VLAN action.
*
*      The following are some examples of supported/not-supported scenarios
*      for an upstream frame received on UNI:
*
*      Supported (DSCP2PBIT on outer tag):
*      1) 0-tagged frame
*         - Insert 1 tag:            F -> X-F.   DSCP2PBIT in X.
*      2) 1-tagged frame:
*         - Modify tag:            C-F -> X-F.   DSCP2PBIT in X.
*         - Insert 1 tag:          C-F -> X-C-F. DSCP2PBIT in X.
*      3) 2-tagged frame:
*         - Modify outer tag:    S-C-F -> X-C-F. DSCP2PBIT in X.
*
*      Not-supported (DSCP2PBIT on inner tag):
*      1) 0-tagged frame:
*         - Insert 2 tags:           F -> Y-X-F. DSCP2PBIT in X.
*      2) 1-tagged frame:
*         - Modify & insert tag:   C-F -> Y-X-F. DSCP2PBIT in X.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omcipal_api.h"
#include "omcipal_util.h"
#include "omcipal_tcutil.h"


/* ---- Private Constants and Types --------------------------------------- */

#define TC_VLAN_SET_PBITS_NAME     " priority %u"
#define TC_VLAN_MODIFY_NAME        "modify"


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

static void configSingleDscp2PbitRule(char *devIfNameP, char *dir,
  UINT16 pref, UINT16 chainId, UINT8 numOfTags, UINT8 dscp,
  UBOOL8 isIpv6, UINT8 pbits, char *redirDevNameP);
static void configDscp2PbitRules(char *devIfNameP, char *dir, UINT16 pref,
  UINT16 chainId, char *redirDevNameP, UINT8 *dscpToPbit);
static void configDefaultDscp2PbitRule(char *devIfNameP, char *dir,
  UINT16 pref, UINT16 chainId, UINT8 pbits, char *redirDevNameP);


/* ---- Private Variables ------------------------------------------------- */

static char *tcFilterEthTypeNames[] = TC_FILTER_ETHTYPE_NAMES;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  configSingleDscp2PbitRule
*  PURPOSE:   Configure one DSCP2PBIT mapping rule.
*  PARAMETERS:
*      devIfNameP - network device interface name.
*      dir - ingress or egress.
*      pref - rule preference.
*      chainId - Linux TC chain ID.
*      numOfTags - number of VLAN tags.
*      dscp - DSCP value.
*      isIpv6 - TRUE: ipv6, FALSE: ipv4.
*      pbits - pbit value.
*      redirDevNameP - The redirect device name.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void configSingleDscp2PbitRule(char *devIfNameP, char *dir,
  UINT16 pref, UINT16 chainId, UINT8 numOfTags, UINT8 dscp,
  UBOOL8 isIpv6, UINT8 pbits, char *redirDevNameP)
{
    char cmd[TC_CMD_LEN_MAX] = {0};
    UINT16 offset = 0, wrote = 0, max = TC_CMD_LEN_MAX;

    /* Construct TC command. */

    wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_MATCH_VLAN_HDR,
      devIfNameP, dir, pref, chainId);
    offset += wrote;

    wrote = snprintf(&cmd[offset], max - offset,
      TC_FILTER_MATCH_NUM_OF_VLANS, numOfTags);
    offset += wrote;

    if (isIpv6 != TRUE)
    {
        wrote = snprintf(&cmd[offset], max - offset, " %s 0x%x",
          tcFilterEthTypeNames[numOfTags],
          OMCI_FILTER_ETHER_0800);
        offset += wrote;
    }
    else
    {
        wrote = snprintf(&cmd[offset], max - offset, " %s 0x%x",
          tcFilterEthTypeNames[numOfTags],
          OMCI_FILTER_ETHER_86DD);
        offset += wrote;
    }

    wrote = snprintf(&cmd[offset], max - offset,
      " ip_tos 0x%x/0xfc", (dscp<<2));
    offset += wrote;

    wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_VLAN,
      TC_VLAN_MODIFY_NAME);
    offset += wrote;

    wrote = snprintf(&cmd[offset], max - offset,
      TC_VLAN_SET_PBITS_NAME, pbits);
    offset += wrote;

    /* Redirect, or forward when redirDevNameP is NULL. */
    if (redirDevNameP != NULL)
    {
        wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_REDIRECT,
          getVfrwdFlowDir(), redirDevNameP);
        offset += wrote;
    }

    wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);
    offset += wrote;

    /* Execute TC command. */
    printLinuxTcCmd(getFlowUsDirName(), cmd);
    sendLinuxTcCmd("omci_pal", cmd);
}

/*****************************************************************************
*  FUNCTION:  configDscp2PbitRules
*  PURPOSE:   Configure US DSCP2PBIT mapping rules on the device.
*  PARAMETERS:
*      devIfNameP - network device interface name.
*      dir - ingress or egress.
*      pref - rule preference.
*      chainId - Linux TC chain ID.
*      redirDevNameP - The redirect device name.
*      dscpToPbit - pointer to DSCP-pbit mapping array.
*  RETURNS:
*      None.
*  NOTES:
*      Rules on the DSCP2PBIT chain are configured for 1/2-tagged frames.
*      The following are the TC command syntax/examples as reference.
*
*      1) Common header.
*          tc filter add dev <dev> ingress pref <pref>...
*      2a) 0-tagged IPv4/IPv6 (not used)
*          prot 0x8000 flower ip_tos <dscp>...
*          prot 0x86DD flower ip_tos <dscp<<2>/0xfc...
*      2b) 1-tagged IPv4/IPv6
*          flower num_of_vlans 1 vlan_ethtype 0x0800 ip_tos <dscp>...
*          flower num_of_vlans 1 vlan_ethtype 0x86DD ip_tos <dscp<<2>/0xfc...
*      2c) 2-tagged IPv4/IPv6
*          flower num_of_vlans 2 cvlan_ethtype 0x0800 ip_tos <dscp>...
*          flower num_of_vlans 2 cvlan_ethtype 0x86DD ip_tos <dscp<<2>/0xfc...
*      3) Action
*          action vlan modify priority <pbit>
*
*      - Need to configure all DSCP2PBIT values (i.e., can not skip pbits 0),
*        as DSCP2PBIT may be used to overwrite frame's existing pbits.
*      - To avoid showing and searching 64 * 4 rules, use different pref
*        values for 1/2-tagged and IPv4/IPv6 configuration, and include pref
*        in the TC show commands.
*****************************************************************************/
static void configDscp2PbitRules(char *devIfNameP, char *dir, UINT16 pref,
  UINT16 chainId, char *redirDevNameP, UINT8 *dscpToPbit)
{
    UINT8 dscp = 8;

    /* 1-tag, IPv4. */
    for (dscp = 0; dscp < OMCI_DSCP_NUM_MAX; dscp++)
    {
        if (dscpToPbit[dscp] != 0)
        {
            configSingleDscp2PbitRule(devIfNameP, dir, pref, chainId,
              1, dscp, FALSE, dscpToPbit[dscp], redirDevNameP);
        }
    }

    /* 1-tag, IPv6. */
    pref++;
    for (dscp = 0; dscp < OMCI_DSCP_NUM_MAX; dscp++)
    {
        if (dscpToPbit[dscp] != 0)
        {
            configSingleDscp2PbitRule(devIfNameP, dir, pref, chainId,
              1, dscp, TRUE, dscpToPbit[dscp], redirDevNameP);
        }
    }

    /* 2-tag, IPv4. */
    pref++;
    for (dscp = 0; dscp < OMCI_DSCP_NUM_MAX; dscp++)
    {
        if (dscpToPbit[dscp] != 0)
        {
            configSingleDscp2PbitRule(devIfNameP, dir, pref, chainId,
              2, dscp, FALSE, dscpToPbit[dscp], redirDevNameP);
        }
    }

    /* 2-tag, IPv6. */
    pref++;
    for (dscp = 0; dscp < OMCI_DSCP_NUM_MAX; dscp++)
    {
        if (dscpToPbit[dscp] != 0)
        {
            configSingleDscp2PbitRule(devIfNameP, dir, pref, chainId,
              2, dscp, TRUE, dscpToPbit[dscp], redirDevNameP);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  configDefaultDscp2PbitRule
*  PURPOSE:   Configure a default rule on the DSCP2PBIT chain, set pbit value.
*  PARAMETERS:
*      devIfNameP - network device interface name.
*      dir - ingress or egress.
*      pref - rule preference.
*      chainId - Linux TC chain ID.
*      pbits - pbit value.
*      redirDevNameP - The redirect device name.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void configDefaultDscp2PbitRule(char *devIfNameP, char *dir,
  UINT16 pref, UINT16 chainId, UINT8 pbits, char *redirDevNameP)
{
    char cmd[TC_CMD_LEN_MAX] = {0};
    UINT16 offset = 0, wrote = 0, max = TC_CMD_LEN_MAX;

    /* Construct TC command. */

    wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_MATCH_ALL,
      devIfNameP, dir, pref, chainId);
    offset += wrote;

    if (!OMCI_IS_DONT_CARE(pbits))
    {
        wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_VLAN,
          TC_VLAN_MODIFY_NAME);
        offset += wrote;

        wrote = snprintf(&cmd[offset], max - offset,
          TC_VLAN_SET_PBITS_NAME, pbits);
        offset += wrote;
    }

    /* Redirect, or forward when redirDevNameP is NULL. */
    if (redirDevNameP != NULL)
    {
        wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_REDIRECT,
          getVfrwdFlowDir(), redirDevNameP);
        offset += wrote;
    }
    else
    {
        wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_FORWARD);
        offset += wrote;
    }

    wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);
    offset += wrote;

    /* Execute TC command. */
    printLinuxTcCmd(getFlowUsDirName(), cmd);
    sendLinuxTcCmd("omci_pal", cmd);
}

/*****************************************************************************
*  FUNCTION:  tcUtl_setUsDscp2PbitRulesOnUni
*  PURPOSE:   Configure US DSCP2PBIT mapping rules from Extended VLAN ME.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port.
*      uniInfoP - pointer to the UNI-side data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_setUsDscp2PbitRulesOnUni(OmciPhyInfo_t *uniPortP,
  OmciUniInfo_t *uniInfoP)
{
    char *devIfNameP = uniInfoP->devInterface;
    char *virtIfNameP = uniInfoP->vlanInterface;
    char *uniIfNameP = getTcUniDevName(uniPortP->phyType,
      devIfNameP, virtIfNameP);
    char *redirDevNameP = tcUtl_getTcUniRedirDevName(uniPortP,
      devIfNameP, virtIfNameP);
    char *dir = getTcUniFlowDir(uniPortP->phyType, OMCI_FLOW_UPSTREAM);

    /* First, delete the DSCP2PBIT chain to start clean. */
    tcUtl_deleteChain(uniIfNameP, getTcUniFlowDir(uniPortP->phyType,
      OMCI_FLOW_UPSTREAM), TC_CHAINID_UNIUSDSCP2PBIT);

    configDscp2PbitRules(uniIfNameP, dir, TC_PREF_UNIUS_BASE,
      TC_CHAINID_UNIUSDSCP2PBIT, redirDevNameP,
      getUniDscpToPbitCfg(uniInfoP));

    /* Add a default rule to pass, set pbits to 0. */
    configDefaultDscp2PbitRule(uniIfNameP, dir, TC_PREF_UNIUS_DEFAULT,
      TC_CHAINID_UNIUSDSCP2PBIT, 0, redirDevNameP);

    palRuleTrace("uniPort(%d,%u), uniIfc=%s\n",
      uniPortP->phyType, uniPortP->phyId, uniIfNameP);
}

/*****************************************************************************
*  FUNCTION:  tcUtl_clearUsDscp2PbitRulesOnUni
*  PURPOSE:   Clear US DSCP2PBIT mapping rules from Extended VLAN ME.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port.
*      uniInfoP - pointer to the UNI-side data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void tcUtl_clearUsDscp2PbitRulesOnUni(OmciPhyInfo_t *uniPortP,
  OmciUniInfo_t *uniInfoP)
{
    char *uniIfNameP = getTcUniDevName(uniPortP->phyType,
      uniInfoP->devInterface, uniInfoP->vlanInterface);
    char *redirDevNameP = tcUtl_getTcUniRedirDevName(uniPortP,
      uniInfoP->devInterface, uniInfoP->vlanInterface);
    char *dir = getTcUniFlowDir(uniPortP->phyType, OMCI_FLOW_UPSTREAM);

    /* Delete the DSCP2PBIT chain. */
    tcUtl_deleteChain(uniIfNameP, getTcUniFlowDir(uniPortP->phyType,
      OMCI_FLOW_UPSTREAM), TC_CHAINID_UNIUSDSCP2PBIT);

    /* Add a default rule to pass. */
    configDefaultDscp2PbitRule(uniIfNameP, dir, TC_PREF_UNIUS_DEFAULT,
      TC_CHAINID_UNIUSDSCP2PBIT, (UINT8)OMCI_DONT_CARE, redirDevNameP);

    palRuleTrace("uniPort(%d,%u), uniIfc=%s\n",
      uniPortP->phyType, uniPortP->phyId, uniIfNameP);
}

/*****************************************************************************
*  FUNCTION:  tcUtl_isDscp2PbitActionSupported
*  PURPOSE:   Verify whether DSCP2PBIT action in an OMCI pathflow can be
*             supported in the PAL integration. Also refer to "Description"
*             comments in this file.
*  PARAMETERS:
*      pathFlowP - pointer to the path flow.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 tcUtl_isDscp2PbitActionSupported(OmciPathFlow_t *pathFlowP)
{
    OmciVlanAction_t *vlanActionP = NULL;
    int i;

    for (i = 0; i < pathFlowP->action.vlanActionIx; ++i)
    {
        vlanActionP = &pathFlowP->action.vlanAction[i];

        /* DSCP2PBIT action is supported on the outermost tag only. */
        if ((vlanActionP->type == e_VLAN_ACTION_XLATE_PBITS_FROM_DSCP) &&
          (vlanActionP->toTag > e_VLAN_TAG0))
        {
            omciLog_error("DSCP2PBIT on toTag=%u not supported",
              vlanActionP->toTag);
            return FALSE;
        }
    }

    return TRUE;
}
