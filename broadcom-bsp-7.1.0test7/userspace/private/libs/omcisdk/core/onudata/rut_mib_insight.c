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
*      OMCI Insight utility. It looks up the OMCI MIB and the internal meta
*      data, detects potential issues (such as misconfiguration), and
*      generates insights (issue, reason, recommendations, etc.).
*      Notes:
*      - An insight is to assist engineer's troubleshooting process,
*        an insight is not always a conclusion.
*      - Run "omci debug --info 1", "omci debug --mcast", and other applicable
*        debug commands to trigger the insight generation.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "log_colors.h"
#include "owsvc_api.h"
#include "me_handlers.h"
#include "omciinsight_defs.h"
#include "rut_mib_insight.h"
#include "rut_mib_mcast.h"


/* ---- Private Constants and Types --------------------------------------- */

#define OMCI_INSIGHT_BUF_MAXLEN         (4096)

/* OMCI issues. */
#define ISSUE_STR_UNLINKEDME \
  "[%s<%d>] is not linked with any [%s]."
#define ISSUE_STR_EMPTYMACL \
  "[%s<%d>] has an empty %s."
#define ISSUE_STR_XMVLAN \
  "[%s<%d>] %s has %u multicast VLANs."
#define ISSUE_STR_GEMINVALIDPQ \
  "Some GEM ports (total %u) do not have valid PQs. May impact QoS."
#define ISSUE_STR_NOFLOW \
  "No flow configuration between [%s<%d>] and [%s<%d>]."
#define ISSUE_STR_NOFLOWVLAN \
  "No flow configuration for VLAN %d from [%s<%d>] to [%s<%d>]."
#define ISSUE_STR_MFLOWVLANCFG \
  "Possible DS multicast flow VLAN configuration issue on UNI [%s<%d>]."

#define ISSUE_STR_MSCIMULTIMOP \
  "[%s<%d>] has MulticastServicePackageTable entries pointing to " \
  "different MOPs; Not supported."

#define INFO_STR_GEMUNENCRYPTED \
  "Some GEM ports (total %u) are not encrypted."

/* Reasons. */
#define REASON_STR_MISCONFIG \
  "Possible OMCI misconfiguration by the OLT."

/* Recommendations. */
#define REC_STR_XMVLAN \
  "Verify the DS multicast traffic VLAN matches with OMCI configuration."
#define REC_STR_GEMINVALIDPQ \
  "Verify the GEM PQ configuration is intentional."
#define REC_STR_GEMUNENCRYPTED \
  "Verify the unencrypted configuration is intentional."
#define REC_STR_NOFLOW \
  "Verify OMCI VLAN configuration on %s \n" \
  "    and %s (ANI) matches %s (UNI)."
#define REC_STR_NOFLOWVLAN \
  "Verify OMCI VLAN configuration on ANI and UNI accepts VLAN %d."
#define REC_STR_MFLOWVLANCFG \
  "Verify OMCI VLAN configuration related to the DS multicast flow.\n\n" \
  "    The OMCI data model and the corresponding Linux configuration\n" \
  "    should allow DS multicast flow passing through from ANI to UNI\n" \
  "    and the flow VLAN tag at UNI is expected. Pay attention to \n" \
  "    'dsIgmpTci' attribute value."

#define REC_STR_MSCIMULTIMOP \
  "Use a single MOP per MSCI when using MulticastServicePackageTable, " \
  "or use MulticastOperProfilePtr instead."


/* ---- Macro API definitions --------------------------------------------- */

#define writeInsightBufNameVal(_name, _vstr) \
{ \
  if (omciInsightBuf.baseP != NULL) \
  { \
    UINT16 _wrote; \
    _wrote = snprintf(&omciInsightBuf.baseP[omciInsightBuf.offset], \
      OMCI_INSIGHT_BUF_MAXLEN - omciInsightBuf.offset, "\"%s\":\"%s\",", \
      _name, _vstr); \
    if ((omciInsightBuf.offset + _wrote) < OMCI_INSIGHT_BUF_MAXLEN) \
    { \
      omciInsightBuf.offset += _wrote; \
    } \
    else \
    { \
      omciLog_error("Insight buffer overflow, offset=%u, wrote=%u, max=%u", \
        omciInsightBuf.offset, _wrote, OMCI_INSIGHT_BUF_MAXLEN); \
    } \
  } \
}

#define writeInsightBufStr(_str) \
{ \
  if (omciInsightBuf.baseP != NULL) \
  { \
    UINT16 _wrote; \
    _wrote = snprintf(&omciInsightBuf.baseP[omciInsightBuf.offset], \
      OMCI_INSIGHT_BUF_MAXLEN - omciInsightBuf.offset, "%s", \
      _str); \
    if ((omciInsightBuf.offset + _wrote) < OMCI_INSIGHT_BUF_MAXLEN) \
    { \
      omciInsightBuf.offset += _wrote; \
    } \
    else \
    { \
      omciLog_error("Insight buffer overflow, offset=%u, wrote=%u, max=%u", \
        omciInsightBuf.offset, _wrote, OMCI_INSIGHT_BUF_MAXLEN); \
    } \
  } \
}

#define getIssueMode(_i) (issueConfig[(_i)].adminMode)

#define InsightPrint(fmt, arg...) omciPrintf(CLRb "> > " fmt, ##arg)

#define InsightPrintStartPrio(_prioStr) \
{ \
  omciPrintf(CLRb \
  "\n> > > > > > > > > > > > > > > > > > > > > > > > > > > > >\n"); \
  InsightPrint("OMCI Insight <%s>:\n\n", (_prioStr)); \
  writeInsightBufStr("{"); \
  writeInsightBufNameVal("priority", _prioStr); \
}

#define InsightPrintEnd() \
{ \
  omciPrintf(CLRb \
  "\n> > > > > > > > > > > > > > > > > > > > > > > > > > > > >\n" CLRnl); \
  writeInsightBufStr("},"); \
}

#define InsightPrintIssue(fmt, arg...) \
{ \
  char cmd[BUFLEN_512] = {0}; \
  InsightPrint(fmt "\n", ##arg); \
  snprintf(cmd, sizeof(cmd), fmt, ##arg); \
  writeInsightBufNameVal("issue", cmd); \
}

#define InsightPrintReason(fmt, arg...) \
{ \
  char cmd[BUFLEN_512] = {0}; \
  InsightPrint(fmt "\n", ##arg); \
  snprintf(cmd, sizeof(cmd), fmt, ##arg); \
  writeInsightBufNameVal("reason", cmd); \
}

#define InsightPrintRec(fmt, arg...) \
{ \
  char cmd[BUFLEN_512] = {0}; \
  InsightPrint(fmt "\n", ##arg); \
  snprintf(cmd, sizeof(cmd), fmt, ##arg); \
  writeInsightBufNameVal("recommendation", cmd); \
}


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */

static IssueSetting issueConfig[OMCI_ISSUE_MAX] =
{
    {"Null", FALSE},
    {"Unlinked ME", TRUE},
    {"Empty ACL", TRUE},
    {"Multi McastVLAN", TRUE},
    {"Invalid Queue", TRUE},
    {"No Flow", TRUE},
    {"No Flow VLAN", TRUE},
    {"Mcast VLAN CFG", TRUE},
    {"GEM Unencrypted", FALSE},
    {"MSCI Multi MOP", TRUE},
};

static struct
{
    UINT32 offset;
    char *baseP;
} omciInsightBuf = {0, NULL};


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  unlinkedMeWatcher
*  PURPOSE:   OMCI issue watcher.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      issueType - issue type.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void unlinkedMeWatcher(OmciObjKey *rObjKeyP,
  eOmciIssueType issueType __attribute__((unused)),
  OmciIssueData *dataP __attribute__((unused)))
{
    /*
     * Check potential issue(s):
     * - A GEM port is not linked with a UNI.
     * - A UNI is linked with MSCI, but not with MOP.
     */
    if (((rObjKeyP->oid == MDMOID_GEM_INTERWORKING_TP) ||
      (rObjKeyP->oid == MDMOID_MULTICAST_GEM_INTERWORKING_TP)) ||
      ((isSupportedUniType(rObjKeyP->oid) == TRUE) &&
      (dataP->linkedMe.oid == MDMOID_MULTICAST_OPERATIONS_PROFILE)))
    {
        InsightPrintStartPrio("High");
        InsightPrintIssue(ISSUE_STR_UNLINKEDME,
          omciUtl_getObjName(rObjKeyP->oid), rObjKeyP->meId,
          omciUtl_getObjName(dataP->linkedMe.oid));
        InsightPrintReason(REASON_STR_MISCONFIG);
        InsightPrintEnd();
    }
}

/*****************************************************************************
*  FUNCTION:  emptyMaclWatcher
*  PURPOSE:   OMCI issue watcher.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      issueType - issue type.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void emptyMaclWatcher(OmciObjKey *rObjKeyP,
  eOmciIssueType issueType __attribute__((unused)),
  OmciIssueData *dataP __attribute__((unused)))
{
    /*
     * Check potential issue:
     * - MOP and MSCI MEs exist, but DACL table is empty.
     */
    InsightPrintStartPrio("High");
    InsightPrintIssue(ISSUE_STR_EMPTYMACL,
      omciUtl_getObjName(rObjKeyP->oid), rObjKeyP->meId,
      omciUtl_getObjName(MDMOID_DYNAMIC_ACCESS_CONTROL_LIST_TABLE));
    InsightPrintReason(REASON_STR_MISCONFIG);
    InsightPrintEnd();
}

/*****************************************************************************
*  FUNCTION:  xMVlanWatcher
*  PURPOSE:   OMCI issue watcher.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      issueType - issue type.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void xMVlanWatcher(OmciObjKey *rObjKeyP,
  eOmciIssueType issueType __attribute__((unused)),
  OmciIssueData *dataP __attribute__((unused)))
{
    /*
     * Check potential issue:
     * - Multiple Multicast VLANs in DACL table.
     */
    InsightPrintStartPrio("Low");
    InsightPrintIssue(ISSUE_STR_XMVLAN,
      omciUtl_getObjName(rObjKeyP->oid), rObjKeyP->meId,
      omciUtl_getObjName(MDMOID_DYNAMIC_ACCESS_CONTROL_LIST_TABLE),
      dataP->data32);
    InsightPrintRec(REC_STR_XMVLAN);
    InsightPrintEnd();
}

/*****************************************************************************
*  FUNCTION:  gemInvalidPQWatcher
*  PURPOSE:   OMCI issue watcher.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      issueType - issue type.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void gemInvalidPQWatcher(OmciObjKey *rObjKeyP __attribute__((unused)),
  eOmciIssueType issueType __attribute__((unused)),
  OmciIssueData *dataP __attribute__((unused)))
{
    /*
     * Check potential issue:
     * Some GEM ports do not have valid PQs.
     */
    if (omciCfg_getOmciTmOption() != OMCI_TRAFFIC_MANAGEMENT_RATE)
    {
        InsightPrintStartPrio("Low");
        InsightPrintIssue(ISSUE_STR_GEMINVALIDPQ, dataP->data32);
        InsightPrintRec(REC_STR_GEMINVALIDPQ);
        InsightPrintEnd();
    }
}

/*****************************************************************************
*  FUNCTION:  noFlowWatcher
*  PURPOSE:   OMCI issue watcher.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      issueType - issue type.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void noFlowWatcher(OmciObjKey *rObjKeyP,
  eOmciIssueType issueType __attribute__((unused)),
  OmciIssueData *dataP)
{
    /*
     * Check potential issue:
     * - No flow configuration between a GEM and a UNI.
     */
    InsightPrintStartPrio("High");
    InsightPrintIssue(ISSUE_STR_NOFLOW,
      omciUtl_getObjName(rObjKeyP->oid), rObjKeyP->meId,
      omciUtl_getObjName(dataP->linkedMe.oid), dataP->linkedMe.meId);
    InsightPrintReason(REASON_STR_MISCONFIG);
    InsightPrintRec(REC_STR_NOFLOW,
      omciUtl_getObjName(MDMOID_MAPPER_SERVICE_PROFILE),
      omciUtl_getObjName(MDMOID_VLAN_TAGGING_FILTER_DATA),
      omciUtl_getObjName(rObjKeyP->oid));
    InsightPrintEnd();
}

/*****************************************************************************
*  FUNCTION:  noFlowVlanWatcher
*  PURPOSE:   OMCI issue watcher.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      issueType - issue type.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void noFlowVlanWatcher(OmciObjKey *rObjKeyP,
  eOmciIssueType issueType __attribute__((unused)),
  OmciIssueData *dataP)
{
    /*
     * Check potential issue:
     * - No forwarding path for a specific VLAN.
     */
    InsightPrintStartPrio("High");
    InsightPrintIssue(ISSUE_STR_NOFLOWVLAN,
      dataP->data32,
      omciUtl_getObjName(rObjKeyP->oid), rObjKeyP->meId,
      omciUtl_getObjName(dataP->linkedMe.oid), dataP->linkedMe.meId);
    InsightPrintRec(REC_STR_NOFLOWVLAN, dataP->data32);
    InsightPrintEnd();
}

/*****************************************************************************
*  FUNCTION:  mflowVlanCfgWatcher
*  PURPOSE:   OMCI issue watcher.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      issueType - issue type.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mflowVlanCfgWatcher(OmciObjKey *rObjKeyP,
  eOmciIssueType issueType __attribute__((unused)),
  OmciIssueData *dataP __attribute__((unused)))
{
    /*
     * Check potential issue:
     * - Different VLANs on UNI for multicast flows.
     */
    InsightPrintStartPrio("High");
    InsightPrintIssue(ISSUE_STR_MFLOWVLANCFG,
      omciUtl_getObjName(rObjKeyP->oid), rObjKeyP->meId);
    InsightPrintRec(REC_STR_MFLOWVLANCFG);
    InsightPrintEnd();
}

/*****************************************************************************
*  FUNCTION:  mscimultiMopWatcher
*  PURPOSE:   OMCI issue watcher for MSCI with multiple MOPs.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer (MSCI ME).
*      issueType - issue type.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void mscimultiMopWatcher(OmciObjKey *rObjKeyP,
  eOmciIssueType issueType __attribute__((unused)),
  OmciIssueData *dataP __attribute__((unused)))
{
    InsightPrintStartPrio("High");
    InsightPrintIssue(ISSUE_STR_MSCIMULTIMOP,
      omciUtl_getObjName(rObjKeyP->oid), rObjKeyP->meId);
    InsightPrintReason(REASON_STR_MISCONFIG);
    InsightPrintRec(REC_STR_MSCIMULTIMOP);
    InsightPrintEnd();
}

/*****************************************************************************
*  FUNCTION:  checkGemUniPair
*  PURPOSE:   Callback function on a single GEM port.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on continue, FALSE on stop.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 checkGemUniPair(void *objP, void *ctxP __attribute__((unused)))
{
    GemPortNetworkCtpObject *gemObjP = (GemPortNetworkCtpObject*)objP;
    UINT32 count;

    count = omciDm_travCompActGemUniLListByGem(MEID(gemObjP), NULL, NULL, NULL);
    if (count == 0)
    {
        InsightPrintStartPrio("High");
        InsightPrintIssue(ISSUE_STR_UNLINKEDME,
          omciUtl_getObjName(OID(gemObjP)), MEID(gemObjP), "UNI-side ME");
        InsightPrintReason(REASON_STR_MISCONFIG);
        InsightPrintEnd();
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  checkGemEncryptState
*  PURPOSE:   Callback function on a single GEM port.
*  PARAMETERS:
*      objP - pointer to the object.
*      ctxP - pointer to the input data.
*  RETURNS:
*      TRUE on continue, FALSE on stop.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 checkGemEncryptState(void *objP, void *ctxP)
{
    GemPortNetworkCtpObject *gemObjP = (GemPortNetworkCtpObject*)objP;
    UINT32 *counterP = (UINT32*)ctxP;

    if (gemObjP->encryptionState != TRUE)
    {
        (*counterP)++;
    }

    return TRUE;
}

/*****************************************************************************
*  FUNCTION:  omciInsight_issueWatcher
*  PURPOSE:   Watch issues reported from probes.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      issueType - issue type.
*      dataP - pointer to the input data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciInsight_issueWatcher(OmciObjKey *rObjKeyP, eOmciIssueType issueType,
  OmciIssueData *dataP)
{
    switch (issueType)
    {
        case OMCI_ISSUE_UNLINKEDME:
        {
            if (getIssueMode(OMCI_ISSUE_UNLINKEDME) == TRUE)
            {
                unlinkedMeWatcher(rObjKeyP, issueType, dataP);
            }
            break;
        }
        case OMCI_ISSUE_EMPTYMACL:
        {
            if (getIssueMode(OMCI_ISSUE_EMPTYMACL) == TRUE)
            {
                emptyMaclWatcher(rObjKeyP, issueType, dataP);
            }
            break;
        }
        case OMCI_ISSUE_XMVLAN:
        {
            if (getIssueMode(OMCI_ISSUE_XMVLAN) == TRUE)
            {
                xMVlanWatcher(rObjKeyP, issueType, dataP);
            }
            break;
        }
        case OMCI_ISSUE_GEMINVALIDPQ:
        {
            if (getIssueMode(OMCI_ISSUE_GEMINVALIDPQ) == TRUE)
            {
                gemInvalidPQWatcher(rObjKeyP, issueType, dataP);
            }
            break;
        }
        case OMCI_ISSUE_NOFLOW:
        {
            if (getIssueMode(OMCI_ISSUE_NOFLOW) == TRUE)
            {
                noFlowWatcher(rObjKeyP, issueType, dataP);
            }
            break;
        }
        case OMCI_ISSUE_NOFLOWVLAN:
        {
            if (getIssueMode(OMCI_ISSUE_NOFLOWVLAN) == TRUE)
            {
                noFlowVlanWatcher(rObjKeyP, issueType, dataP);
            }
            break;
        }
        case OMCI_ISSUE_MFLOWVLANCFG:
        {
            if (getIssueMode(OMCI_ISSUE_MFLOWVLANCFG) == TRUE)
            {
                mflowVlanCfgWatcher(rObjKeyP, issueType, dataP);
            }
            break;
        }
        case OMCI_ISSUE_MSCIMULTIMOP:
        {
            if (getIssueMode(OMCI_ISSUE_MSCIMULTIMOP) == TRUE)
            {
                mscimultiMopWatcher(rObjKeyP, issueType, dataP);
            }
            break;
        }
        default:
        {
            omciLog_error("Unknown issueType=%d", issueType);
            break;
        }
    }
}

/*****************************************************************************
*  FUNCTION:  omciInsight_issueScanner
*  PURPOSE:   Scan the OMCI MIB to detect potential misconfiguration issues.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciInsight_issueScanner(void)
{
    UINT32 counter;

    /* Check potential issue: A GEM port does not have any UNI pair. */
    mibWrapper_traverseObj(MDMOID_GEM_PORT_NETWORK_CTP, NULL,
      checkGemUniPair, NULL);

    /* Information only: check GEM port is encrypted or not. */
    if (getIssueMode(OMCI_ISSUE_GEMUNENCRYPTED) == TRUE)
    {
        counter = 0;
        mibWrapper_traverseObj(MDMOID_GEM_PORT_NETWORK_CTP, NULL,
          checkGemEncryptState, &counter);
        if (counter != 0)
        {
            InsightPrintStartPrio("Info");
            InsightPrintIssue(INFO_STR_GEMUNENCRYPTED, counter);
            InsightPrintRec(REC_STR_GEMUNENCRYPTED);
            InsightPrintEnd();
        }
    }

    /* Check MSCI: multiple MSP table entries pointing to different MOPs. */
    rutMib_scanMcastMscimultiMopInsight();
}

/*****************************************************************************
*  FUNCTION:  omciInsight_init
*  PURPOSE:   Initialize the OMCI Insight component.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciInsight_init(void)
{
    omciMem_freeAndNullPtr(omciInsightBuf.baseP);

    omciInsightBuf.baseP = omciMem_alloc(OMCI_INSIGHT_BUF_MAXLEN);
    if (omciInsightBuf.baseP == NULL)
    {
        omciLog_error("omciMem_alloc() failed");
        return;
    }

    omciDm_registerInsightProbeCb(omciInsight_issueWatcher);
    rutMib_registerL2SvcInsightProbeCb(omciInsight_issueWatcher);
    rutMib_registerMcastInsightProbeCb(omciInsight_issueWatcher);
}

/*****************************************************************************
*  FUNCTION:  omciInsight_exit
*  PURPOSE:   Actions when the OMCI process exits.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciInsight_exit(void)
{
    omciMem_freeAndNullPtr(omciInsightBuf.baseP);
}

/*****************************************************************************
*  FUNCTION:  omciInsight_setIssueAdminMode
*  PURPOSE:   Set insight issue type admin mode.
*  PARAMETERS:
*      issueType - issue type.
*      adminMode - TRUE: enable, FALSE: disable.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet omciInsight_setIssueAdminMode(eOmciIssueType issueType, UBOOL8 adminMode)
{
    BcmRet ret = BCMRET_SUCCESS;

    if (issueType < OMCI_ISSUE_MAX)
    {
        issueConfig[issueType].adminMode = adminMode;
        ret = BCMRET_SUCCESS;
    }
    else
    {
        omciLog_error("Invalid issueType=%d, max=%d", issueType, OMCI_ISSUE_MAX);
        ret = BCMRET_INVALID_ARGUMENTS;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciInsight_getIssueSettings
*  PURPOSE:   Get insight configuration.
*  PARAMETERS:
*      entryNumP - pointer to the number of entries in the result table.
*      settingPP - pointer to the returned table.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      Caller must free the returned settingPP buffer.
*****************************************************************************/
BcmRet omciInsight_getIssueSettings(UINT32 *entryNumP, IssueSetting **settingPP)
{
    UINT8 *bufP = NULL;

    if ((entryNumP == NULL) || (settingPP == NULL))
    {
        omciLog_error("entryNumP=%p, settingPP=%p", entryNumP, settingPP);
        return BCMRET_INVALID_ARGUMENTS;
    }

    *entryNumP = OMCI_ISSUE_MAX;
    bufP = omciMem_alloc(sizeof(issueConfig));
    if (bufP == NULL)
    {
        omciLog_error("omciMem_alloc() failed");
        return BCMRET_RESOURCE_EXCEEDED;
    }

    memcpy(bufP, &issueConfig, sizeof(issueConfig));
    *settingPP = (IssueSetting*)bufP;

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  omciInsight_start
*  PURPOSE:   Reset the internal insight content, scan the issues, and
*             generate insights.
*  PARAMETERS:
*      None.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
void omciInsight_start(void)
{
    UINT32 mask = bcmuLog_getDestMask();

    /* Reset the internal insight content. */
    omciInsightBuf.offset = 0;

    /*
     * omciDebug_xyz functions trigger issue scanning, but also print on
     * the console (by default). Temporarily disable logging for better
     * performance.
     */
    bcmuLog_setDestMask(0);

    omciDm_dumpAll();
    omciDebug_dumpExtVlanInfoAll();
    omciDebug_dumpL2DataServiceInfo();
    omciDebug_dumpL2McastVlanInfo();
    omciDebug_dumpMcastInfoAll();

   omciInsight_issueScanner();

   /* Restore logging mask. */
   bcmuLog_setDestMask(mask);
}

/*****************************************************************************
*  FUNCTION:  omciInsight_getInsights
*  PURPOSE:   Get insight content.
*  PARAMETERS:
*      bufPP - pointer to the returned buffer.
*  RETURNS:
*      Insights size (the number of bytes).
*  NOTES:
*      Caller must free the returned buffPP buffer.
*****************************************************************************/
UINT32 omciInsight_getInsights(char **bufPP)
{
    char *bufP = NULL;

    if (bufPP == NULL)
    {
        omciLog_error("bufPP is NULL");
        return 0;
    }

    if ((omciInsightBuf.offset == 0) || (omciInsightBuf.baseP == NULL))
    {
        *bufPP = NULL;
        return 0;
    }

    bufP = omciMem_alloc(omciInsightBuf.offset + 1);
    if (bufP == NULL)
    {
        omciLog_error("omciMem_alloc() failed");
        *bufPP = NULL;
        return 0;
    }

    memcpy(bufP, omciInsightBuf.baseP, omciInsightBuf.offset);
    bufP[omciInsightBuf.offset] = 0x0;
    *bufPP = bufP;

    return omciInsightBuf.offset;
}

