/***********************************************************************
 *
 *  Copyright (c) 2023 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:omcid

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
*      The integration between the OMCI PM counter API library (OMCI PM DRV)
*      and the fcCtl utility. It is used for the statistics collection on the
*      egress-side (UNI downstream, GEM upstream).
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#ifdef SUPPORT_FCCTL

#include "fcctl_api.h"
#include "omcipm_drv_api.h"
#include "omcipm_drv_util.h"
#include "omcicust_defs.h"
#include <linux/bcm_skb_defines.h>




/* ---- Private Constants and Types --------------------------------------- */

/*
 * (NOTES_ON_EXTPM)
 *
 * The implementation of VID/pbit-based EXT PM counter includes two parts:
 * VID/pbit filter configuration, and counter collection.
 *
 * The filter configuration implemented in this file is Linux TC based.
 *
 * The counter collection, along with queryId creation/deletion, are always
 * based on fcCtl APIs as integrated in this file.

 * It is possible to support GEM + VID/pbit filter in the upstream direction.
 * As TC has a known restriction that u32 (GEM port) match and flower
 * (VID/pbit) match do not coexist in a single command, a hierarchical set
 * of PM counter chains will be needed, first on GEM port match, then on
 * VID/pbit match.
 *
 * Linux TC-based filter configuration examples (append commands with
 * "continue" for multi-match):
 *   "tc filter add dev eth0 egress pref 1301 chain 4225 flower num_of_vlans 1
 *      vlan_id 1026 action skbedit fsmark_id 1"
 *   "tc filter add dev eth0 egress pref 1302 chain 4225 flower num_of_vlans 1
 *      vlan_prio 3 action skbedit fsmark_id 2"
 *   "tc filter add dev eth0 egress pref 1303 chain 4225 flower num_of_vlans 1
 *      vlan_id 1738 vlan_prio 6 action skbedit fsmark_id 3"
 */

#define TCPM_CMD_VLANHEAD   "tc filter %s dev %s %s pref %u chain %u flower num_of_vlans %u"
#define TCPM_CMD_VID        " vlan_id %u"
#define TCPM_CMD_PBIT       " vlan_prio %u"
#define TCPM_CMD_HEAD       "tc filter %s dev %s %s pref %u chain %u "
#if defined(SKB_BCMMARK_SUPPORT)
#define TCPM_CMD_U32        " u32 match bcmmark 0x%" PRIx64 " 0x%" PRIx64
#else
#define TCPM_CMD_U32        " u32 match mark 0x%x 0x%x"
#endif
#define TCPM_CMD_FSMARK     " action skbedit fsmark_id %u"
#define TC_SILENT_OUTPUT    " 2>/dev/null"
#define TCPM_PREF_BASE      100

#define TCPM_GEM_MASK_OFFSET      SKBMARK_PORT_S
#define TCPM_GEM_MASK             SKBMARK_PORT_M

/* ---- Macro API definitions --------------------------------------------- */

#define getTcPmGemVal(_val) ((PORT_TYPE)((_val) << TCPM_GEM_MASK_OFFSET))


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  configFilterRule
*  PURPOSE:   Construct and execute TC-based counter filter command.
*  PARAMETERS:
*      isCreate - create (true) or delete (false).
*      ifName - network device interface name.
*      isIngress - ingress or egress.
*      pref - rule preference.
*      chainId - Linux TC chain ID.
*      numOfTags - Number of VLAN tags.
*      queryId - fcCtl query ID.
*      filterP - Ethernet Frame Extended PM counter filters.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void configFilterRule(UBOOL8 isCreate, char *ifName, UBOOL8 isIngress,
  UINT16 pref, UINT16 chainId, UINT8 numOfTags, UINT32 queryId,
  BCM_OMCI_PM_COUNTER_FILTERS *filterP)
{
    char cmd[BUFLEN_512] = {0};
    UINT16 offset = 0, wrote = 0, max = BUFLEN_512;

    /* Construct TC filter command. */
    wrote = snprintf(&cmd[offset], max - offset, TCPM_CMD_VLANHEAD,
      (isCreate == TRUE) ? "add" : "delete", ifName,
      (isIngress == TRUE) ? "ingress" : "egress", pref, chainId, numOfTags);
    offset += wrote;

    /* A delete rule does not need VLAN details. */
    if ((isCreate == TRUE) & ((filterP->vid != (UINT16)OMCI_DONT_CARE) ||
      (filterP->pbit != (UINT8)OMCI_DONT_CARE)))
    {
        if (filterP->vid != (UINT16)OMCI_DONT_CARE)
        {
            wrote = snprintf(&cmd[offset], max - offset, TCPM_CMD_VID,
              filterP->vid);
            offset += wrote;
        }

        if (filterP->pbit != (UINT8)OMCI_DONT_CARE)
        {
            wrote = snprintf(&cmd[offset], max - offset, TCPM_CMD_PBIT,
              filterP->pbit);
            offset += wrote;
        }

        wrote = snprintf(&cmd[offset], max - offset, TCPM_CMD_FSMARK,
          queryId);
        offset += wrote;
    }
    else if (isCreate != TRUE)
    {
        /*
         * In the MIB reset case, it is possible that OMCISDK has
         * deleted the TCPM chain. Suppress the output.
         */
        wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);
        offset += wrote;
    }

    /* Execute TC filter command. */
    OMCIPM_LOG_DEBUG("TC filter cmd: %s\n", cmd);

    if (system(cmd) == -1)
    {
        OMCIPM_LOG_DEBUG("system(%s) failed", cmd);
    }
}

/*****************************************************************************
*  FUNCTION:  configFilterRuleUni
*  PURPOSE:   Configure classification rules on UNI.
*  PARAMETERS:
*      ctlP - OMCI EXTPM control block.
*      isCreate - create (true) or delete (false).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void configFilterRuleUni(BCM_OMCI_EXTPM_CTRL *ctlP, UBOOL8 isCreate)
{
    UINT32 queryId = getLower32(*(ctlP->handle));

    /*
     * The TCI value in extPm matches to the frame outer tag, untagged
     * frames are not counted. For rule creation, configure rules for
     * 1/2 tagged frames, respectively. For rule deletion, multiple
     * rules with same preference will be deleted.
     */
    if (isCreate == TRUE)
    {
        configFilterRule(isCreate, ctlP->ifName, FALSE,
          (TCPM_PREF_BASE + queryId), TC_CHAINID_UNIDSPM, 1, queryId,
          &(ctlP->filters));
        configFilterRule(isCreate, ctlP->ifName, FALSE,
          (TCPM_PREF_BASE + queryId), TC_CHAINID_UNIDSPM, 2, queryId,
          &(ctlP->filters));
    }
    else
    {
        configFilterRule(isCreate, ctlP->ifName, FALSE,
          (TCPM_PREF_BASE + queryId), TC_CHAINID_UNIDSPM, 1, queryId,
          &(ctlP->filters));
    }
}

/*****************************************************************************
*  FUNCTION:  configFilterRuleGem
*  PURPOSE:   Configure classification rules on GEM.
*  PARAMETERS:
*      ctlP - OMCI EXTPM control block.
*      isCreate - create (true) or delete (false).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void configFilterRuleGem(BCM_OMCI_EXTPM_CTRL *ctlP, UBOOL8 isCreate)
{
    char cmd[BUFLEN_512] = {0};
    UINT16 offset = 0, wrote = 0, max = BUFLEN_512;
    UINT32 queryId = getLower32(*(ctlP->handle));
    UINT16 pref = (UINT16)(TCPM_PREF_BASE + queryId);
    UBOOL8 isIngress = FALSE;

    /* Construct TC filter command. */
    wrote = snprintf(&cmd[offset], max - offset, TCPM_CMD_HEAD,
      (isCreate == TRUE) ? "add" : "delete", ctlP->ifName,
      (isIngress == TRUE) ? "ingress" : "egress", pref, TC_CHAINID_ANIUSPM);

    offset += wrote;

    if (isCreate == TRUE)
    {
        wrote = snprintf(&cmd[offset], max - offset, TCPM_CMD_U32,
          getTcPmGemVal(ctlP->physPortId), TCPM_GEM_MASK);
        offset += wrote;
        wrote = snprintf(&cmd[offset], max - offset, TCPM_CMD_FSMARK,
          queryId);
        offset += wrote;
    }
    else
    {
        /*
         * In the MIB reset case, it is possible that OMCISDK has
         * deleted the TCPM chain. Suppress the output.
         */
        wrote = snprintf(&cmd[offset], max - offset, TC_SILENT_OUTPUT);
        offset += wrote;
    }

    /* Execute TC filter command. */
    OMCIPM_LOG_DEBUG("TC filter cmd: %s\n", cmd);

    if (system(cmd) == -1)
    {
        OMCIPM_LOG_DEBUG("system(%s) failed", cmd);
    }
}

/*****************************************************************************
*  FUNCTION:  createEthFrameExtFilterFc
*  PURPOSE:   Create a query and classification rule.
*  PARAMETERS:
*      ctlP - OMCI EXTPM control block.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS createEthFrameExtFilterFc(BCM_OMCI_EXTPM_CTRL *ctlP)
{
    FlwStatsQueryInfo_t query = {0};
    BCM_OMCI_PM_STATUS sts = OMCI_PM_STATUS_SUCCESS;
    int rc = 0;

    /* Reserve a query ID (allocated by driver). */
    query.reserve.handle = MAX_NF_FSMARK_QUERIES;
    if ((rc = fcCtlReserveNfFlwStatsQuery(&query)) != 0)
    {
        OMCIPM_LOG_ERROR("fcCtlReserveNfFlwStatsQuery() failed, rc=%d\n", rc);
        sts = OMCI_PM_STATUS_ERROR;
        goto out1;
    }

    setLower32(*(ctlP->handle), query.reserve.handle);

    if (isExtPmPortTypeGem(ctlP->portType) == TRUE)
    {
        /* Configure filter rule. */
        configFilterRuleGem(ctlP, TRUE);
    }
    else
    {
        /* Configure filter rule. */
        configFilterRuleUni(ctlP, TRUE);
    }

    /* Clear counters. */
    memset(&query, 0x0, sizeof(query));
    query.clear.handle = getLower32(*(ctlP->handle));
    if ((rc = fcCtlClearNfFlwStatsQuery(&query)) != 0)
    {
        OMCIPM_LOG_ERROR("fcCtlClearNfFlwStatsQuery() failed, "
          "queryId=%d, rc=%d\n", query.clear.handle, rc);
    }

out1:
    return sts;
}

/*****************************************************************************
*  FUNCTION:  deleteEthFrameExtFilterFc
*  PURPOSE:   Delete a query and classification rule.
*  PARAMETERS:
*      ctlP - OMCI EXTPM control block.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS deleteEthFrameExtFilterFc(BCM_OMCI_EXTPM_CTRL *ctlP)
{
    FlwStatsQueryInfo_t query = {0};
    BCM_OMCI_PM_STATUS sts = OMCI_PM_STATUS_SUCCESS;
    int rc = 0;

    if (isExtPmPortTypeGem(ctlP->portType) == TRUE)
    {
        /* Configure filter rule. */
        configFilterRuleGem(ctlP, FALSE);
    }
    else
    {
        /* Configure filter rule. */
        configFilterRuleUni(ctlP, FALSE);
    }

    /* Delete the query ID. */
    query.delete.handle = getLower32(*(ctlP->handle));
    if ((rc = fcCtlDeleteNfFlwStatsQuery(&query)) != 0)
    {
        OMCIPM_LOG_ERROR("fcCtlDeleteNfFlwStatsQuery() failed, rc=%d\n", rc);
        sts = OMCI_PM_STATUS_ERROR;
    }

    return sts;
}

/*****************************************************************************
*  FUNCTION:  getEthFrameExtCountersFc
*  PURPOSE:   Retrieve statistics.
*  PARAMETERS:
*      ctlP - OMCI EXTPM control block.
*  RETURNS:
*      BCM_OMCI_PM_STATUS.
*  NOTES:
*      None.
*****************************************************************************/
BCM_OMCI_PM_STATUS getEthFrameExtCountersFc(BCM_OMCI_EXTPM_CTRL *ctlP)
{
    FlwStatsQueryInfo_t query = {0};
    PBCM_OMCI_PM_ETHERNET_UPDN_COUNTER64 pCounters =
      (PBCM_OMCI_PM_ETHERNET_UPDN_COUNTER64)ctlP->counters;
    BCM_OMCI_PM_STATUS sts = OMCI_PM_STATUS_SUCCESS;
    int rc = 0;

    OMCIPM_LOG_DEBUG("Enter, handle=%u, portType=%s, physPortId=%d, isDs=%d, "
      "filters(vid=%d, pbit=%d), counters=%p\n",
      getLower32(*(ctlP->handle)), getPortTypeName(ctlP->portType),
      ctlP->physPortId, ctlP->isDs, ctlP->filters.vid, ctlP->filters.pbit,
      ctlP->counters);

    /* Retrieve the counters. */

    query.get.handle = getLower32(*(ctlP->handle));

    /*
     * Set to NULL, as OMCI only needs aggregated counter with
     * slow path and fc.
     */
    query.get.priv = NULL;

    if ((rc = fcCtlGetNfFlwStatsQuery(&query)) == 0)
    {
        pCounters->packets = query.get.flwSt.rx_packets;
        pCounters->multicastPackets = query.get.flwSt.rx_mcast_packets;
    }
    else
    {
        OMCIPM_LOG_ERROR("fcCtlGetNfFlwStatsQuery() failed, rc=%d\n", rc);
        sts = OMCI_PM_STATUS_ERROR;
    }

    return sts;
}

/*****************************************************************************
*  FUNCTION:  bcm_omcipmdebug_dumpInfoFc
*  PURPOSE:   Dump fcctl & ebtables configuration.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      Let the calling process to read and print the command output.
*      This ensures orderly display of data when the output results from
*      both the calling process and the child process are redirected.
*****************************************************************************/
void bcm_omcipmdebug_dumpInfoFc(void)
{
    char cmd[BUFLEN_512] = {0};

    pmDrvPrint("\n-----------------------------------------------------\n");
    pmDrvPrint("PMDRV config: \n");

    snprintf(cmd, sizeof(cmd), "%s", "fc nf-flwstats p");
    pmDrvPrint("%s\n", cmd);

    pmDrvDumpCmdOutput(cmd);

#ifndef SUPPORT_NF_TABLES
    snprintf(cmd, sizeof(cmd), "%s", "ebtables -t nat -L");
    pmDrvPrint("%s\n", cmd);

    pmDrvDumpCmdOutput(cmd);

#endif /* SUPPORT_NF_TABLES */

    pmDrvPrint("-----------------------------------------------------\n");
}

#endif /* SUPPORT_FCCTL */
