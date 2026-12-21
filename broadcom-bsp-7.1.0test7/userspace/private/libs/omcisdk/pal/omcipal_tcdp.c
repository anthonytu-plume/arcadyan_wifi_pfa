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
*      OMCI helper functions related to the Drop precedence configuration.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omcipal_api.h"
#include "omcipal_util.h"
#include "omcipal_tcutil.h"


/* ---- Private Constants and Types --------------------------------------- */

/* OMCI drop precedence filter. */
typedef enum
{
    OMCI_DPFILTER_DEI = 0,
    OMCI_DPFILTER_PBIT,
    OMCI_DPFILTER_MAX
} OmciDpFilterType;

typedef struct
{
    OmciDpFilterType type;
    UINT8 val;
    /* FALSE/0: high priority, TRUE/1: low priority/drop eligible. */
    UBOOL8 dropEligible;
} OmciDpFilterCtrl;


/* ---- Macro API definitions --------------------------------------------- */

/* Map OMCI drop eligibility to the value used in tc. */
#define getTcDeVal(_val)        (((DROP_ELIGIBILITY_TYPE)(_val)) << TC_DP_MASK_OFFSET)

/* DEI value range: 2[0..1], PBIT value range: 8[0..7]. */
#define getDpCodeRange(dpcmKey)  ((dpcmKey == OMCI_COLOUR_MARK_DEI) ? 2 : 8)
#define getDpFilterType(dpcmKey) ((dpcmKey == OMCI_COLOUR_MARK_DEI) ? \
  OMCI_DPFILTER_DEI : OMCI_DPFILTER_PBIT)

#define setFilterInfo(_fc, _key, _idx) \
{ \
  (_fc).type = getDpFilterType((_key)); \
  (_fc).val = (_idx); \
  (_fc).dropEligible = isCodePointDropEligible((_key), (_idx)); \
}


/* ---- Private Function Prototypes --------------------------------------- */

static UBOOL8 isCodePointDropEligible(OmciColourMarkType dpcmKey,
  UINT8 codePoint);
static void getDpCfgTcParams(OwPalTmEndPtInfo *endPtInfoP,
  char **ifNamePP, UINT16 *chainIdP, UINT16 *nextChainIdP, UINT16 *prefP);
static void configDropPrecedenceRule(char *devIfNameP, UINT16 pref,
  UINT16 chainId, UINT16 nextChainId, UINT8 numOfTags,
  OmciDpFilterCtrl *fctlP);
static void deleteDropPrecedenceRules(char *devIfNameP, UINT16 pref,
  UINT16 chainId);


/* ---- Private Variables ------------------------------------------------- */

static char *tcFilterPbitNames[] = TC_FILTER_PBIT_NAMES;
static char *tcFilterDeiNames[] = TC_FILTER_DEI_NAMES;


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  isCodePointDropEligible
*  PURPOSE:   Check whether the input codepoint is drop eligible.
*  PARAMETERS:
*      dpcmKey - drop precedence colour marking key.
*      codePoint - DEI value [0..1] or PBIT value [0..7].
*  RETURNS:
*      TRUE if drop eligible, FALSE otherwise.
*  NOTES:
*      Reference: [IEEE Std 802.1Q-2018].
*****************************************************************************/
static UBOOL8 isCodePointDropEligible(OmciColourMarkType dpcmKey,
  UINT8 codePoint)
{
    UBOOL8 dropEligible = FALSE;

    if (((dpcmKey == OMCI_COLOUR_MARK_DEI) && (codePoint == 1)) ||
      ((dpcmKey == OMCI_COLOUR_MARK_PCP7P1D) && (codePoint == 4)) ||
      ((dpcmKey == OMCI_COLOUR_MARK_PCP6P2D) &&
        ((codePoint == 2) || (codePoint == 4))) ||
      ((dpcmKey == OMCI_COLOUR_MARK_PCP5P3D) &&
        ((codePoint == 0) || (codePoint == 2) || (codePoint == 4))))
    {
        dropEligible = TRUE;
    }

    return dropEligible;
}

/*****************************************************************************
*  FUNCTION:  getDpCfgTcParams
*  PURPOSE:   Get TC parameters related to the Drop precedence configuration.
*  PARAMETERS:
*      endPtInfoP - pointer to the TM endpoint.
*      ifNamePP - network device interface name.
*      chainIdP - Linux TC chain ID.
*      nextChainIdP - Linux TC chain ID.
*      prefP - rule preference.
*  RETURNS:
*      None.
*  NOTES:
*      Caller should free ifNamePP when it is not used anymore.
*****************************************************************************/
static void getDpCfgTcParams(OwPalTmEndPtInfo *endPtInfoP, char **ifNamePP,
  UINT16 *chainIdP, UINT16 *nextChainIdP, UINT16 *prefP)
{
    char *devIfNameP = NULL;

    if (endPtInfoP->endPtType == OWPAL_TM_ENDPT_TYPE_TCONT)
    {
        *ifNamePP = omciMem_strdup(GPON_DEV_IFNAME);
        *chainIdP = TC_CHAINID_ANIUSDP;
        *nextChainIdP = TC_CHAINID_ANIUSPM;
        *prefP = TC_PREF_ANIUS_BASE;
    }
    else
    {
        if (owpal_if_getInterfaceName(endPtInfoP->phyPort.phyType,
          endPtInfoP->phyPort.phyId, &devIfNameP) == BCMRET_SUCCESS)
        {
            *ifNamePP = devIfNameP;
            *chainIdP = TC_CHAINID_UNIDSDP;
            *nextChainIdP = TC_CHAINID_UNIDSPM;
            *prefP = TC_PREF_UNIDS_BASE;
        }
        else
        {
            omciLog_error("uniPort(%d,%u) getInterfaceName failed",
              endPtInfoP->phyPort.phyType, endPtInfoP->phyPort.phyId);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  configDropPrecedenceRule
*  PURPOSE:   Insert a drop precedence rule.
*  PARAMETERS:
*      devIfNameP - network device interface name.
*      pref - rule preference.
*      chainId - Linux TC chain ID.
*      nextChainId - Linux TC chain ID.
*      numOfTags - number of VLAN tags.
*      fctlP - pointer to the drop precedence filter.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void configDropPrecedenceRule(char *devIfNameP, UINT16 pref,
  UINT16 chainId, UINT16 nextChainId, UINT8 numOfTags,
  OmciDpFilterCtrl *fctlP)
{
    char cmd[TC_CMD_LEN_MAX] = {0};
    UINT16 offset = 0, wrote = 0, max = TC_CMD_LEN_MAX;

    if (fctlP->type >= OMCI_DPFILTER_MAX)
    {
        omciLog_error("Invalid DP filter type %u", fctlP->type);
        return;
    }

    /* Construct TC filter command. */

    wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_MATCH_VLAN_HDR,
      devIfNameP, TC_EGRESS_NAME, pref, chainId);
    offset += wrote;

    wrote = snprintf(&cmd[offset], max - offset,
      TC_FILTER_MATCH_NUM_OF_VLANS, numOfTags);
    offset += wrote;

    /* Drop precedence only checks outer DEI/PBIT. */
    if (fctlP->type == OMCI_DPFILTER_DEI)
    {
        wrote = snprintf(&cmd[offset], max - offset, " %s %u",
          tcFilterDeiNames[0], fctlP->val);
        offset += wrote;
    }
    else
    {
        wrote = snprintf(&cmd[offset], max - offset, " %s %u",
          tcFilterPbitNames[0], fctlP->val);
        offset += wrote;
    }

    wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_SKBEDIT_BCMMARK,
      getTcDeVal(fctlP->dropEligible), TC_DP_MASK);
    offset += wrote;

    wrote = snprintf(&cmd[offset], max - offset, TC_ACTION_GOTO_CHAIN,
      nextChainId);
    offset += wrote;

    /* Execute TC filter command. */
    printLinuxTcCmd(getFlowDsDirName(), cmd);
    sendLinuxTcCmd("omci_pal", cmd);
}

/*****************************************************************************
*  FUNCTION:  deleteDropPrecedenceRules
*  PURPOSE:   Delete drop precedence rules.
*  PARAMETERS:
*      devIfNameP - network device interface name.
*      pref - rule preference.
*      chainId - Linux TC chain ID.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void deleteDropPrecedenceRules(char *devIfNameP, UINT16 pref,
  UINT16 chainId)
{
    char cmd[TC_CMD_LEN_MAX] = {0};
    UINT16 offset = 0, wrote = 0, max = TC_CMD_LEN_MAX;

    /* A delete rule does not need DEI/PBIT filter details. */
    wrote = snprintf(&cmd[offset], max - offset, TC_FILTER_CHAIN_DEL_PREF,
      devIfNameP, TC_EGRESS_NAME, pref, chainId);
    offset += wrote;

    /*
     * In the OMCI MIB reset case, it is possible that OMCISDK has deleted
     * the TCDP chain. Suppress the output.
     */
    wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);
    offset += wrote;

    /* Execute TC filter command. */
    printLinuxTcCmd(getFlowDsDirName(), cmd);
    sendLinuxTcCmd("omci_pal", cmd);
}

/*****************************************************************************
*  FUNCTION:  owpal_tcrule_setDropPrecedence
*  PURPOSE:   Configure drop precedence.
*  PARAMETERS:
*      endPtInfoP - pointer to the TM endpoint.
*      qid - queue id, -1 means all queues related to the TM endpoint.
*      dpcmKey - drop precedence colour marking key.
*  RETURNS:
*      None.
*  NOTES:
*      For now, the qid parameter is not used. The configuration granularity
*      is at the network device level (referred to by ifNameP below), it is
*      sufficient for BBF.247.
*****************************************************************************/
void owpal_tcrule_setDropPrecedence(OwPalTmEndPtInfo *endPtInfoP,
  int qid __attribute__((unused)), OmciColourMarkType dpcmKey)
{
    char *ifNameP = NULL;
    UINT16 chainId, nextChainId;
    UINT16 pref;
    UINT8 idx;
    OmciDpFilterCtrl fctl = {0};
    UBOOL8 isCreate = (dpcmKey != OMCI_COLOUR_MARK_NONE) ? TRUE : FALSE;
    UINT8 codeRange = getDpCodeRange(dpcmKey);

    if (!isPhyPortDpChainAllowed(endPtInfoP->phyPort.phyType))
    {
        omciLog_notice("phyPort(%d,%u) not applicable, skip",
          endPtInfoP->phyPort.phyType, endPtInfoP->phyPort.phyId);
        return;
    }

    getDpCfgTcParams(endPtInfoP, &ifNameP, &chainId, &nextChainId, &pref);
    if (ifNameP == NULL)
    {
        omciLog_error("phyPort(%d,%u) ifNameP is NULL",
          endPtInfoP->phyPort.phyType,
          endPtInfoP->phyPort.phyId);
        goto out1;
    }

    /* Delete old rules (even if isCreate = TRUE). */
    deleteDropPrecedenceRules(ifNameP, pref, chainId);

    /*
     * For rule creation, configure rules for 1/2 tagged frames,
     * respectively. For rule deletion, multiple rules with same
     * preference will be deleted.
     */
    if (isCreate == TRUE)
    {
        for (idx = 0; idx < codeRange; idx++)
        {
            setFilterInfo(fctl, dpcmKey, idx);

            if (fctl.dropEligible == TRUE)
            {
                configDropPrecedenceRule(ifNameP, pref, chainId,
                  nextChainId, 1, &fctl);
                configDropPrecedenceRule(ifNameP, pref, chainId,
                  nextChainId, 2, &fctl);
            }
        }
    }

    flushTcCmds();

    omciMem_freeAndNullPtr(ifNameP);

out1:
    palRuleTrace("endPt(type=%d, idx=%d), qid=%d, dpcmKey=%u\n",
      endPtInfoP->endPtType, endPtInfoP->phyPort.phyId,
      qid, dpcmKey);
}

