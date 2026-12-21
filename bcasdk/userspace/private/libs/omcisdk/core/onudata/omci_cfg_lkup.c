/***********************************************************************
 *
 *  Copyright (c) 2017 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2017:proprietary:omcid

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
*      Functions that look up the BCM OMCI stack configuration setting.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omciobj_defs.h"
#include "omcicfg_defs.h"


/* ---- Private Constants and Types --------------------------------------- */

/* Settings for BCM OMCI. */
typedef struct
{
    OmciPmGetType pmMode;
} OmciSysScratchPad;


/* ---- Macro API definitions --------------------------------------------- */

#define getOmciCfg(_section, _field, _val) \
{ \
  if (omciSysConfP != NULL) \
  { \
      (_val) = omciSysConfP->_section._field; \
  } \
  else \
  { \
      omciLog_error("omciSysConfP is NULL"); \
  } \
}

#define setOmciCfgInt(_section, _field, _val) \
{ \
  if (omciSysConfP != NULL) \
  { \
      omciSysConfP->_section._field = (_val); \
  } \
  else \
  { \
      omciLog_error("omciSysConfP is NULL"); \
  } \
}

#define initTcontPolicies(initCfgP) \
{ \
    UINT8 *tcontPoliciesBufP = NULL; \
    UINT32 bufSize = sizeof(UINT16) * OMCI_TCONT_DFLT; \
    CmsRet ret = CMSRET_SUCCESS; \
    char *hexStr = NULL; \
 \
    tcontPoliciesBufP = omciMem_alloc(bufSize); \
    omciSetTcontPoliciesBuf(tcontPoliciesBufP, bufSize, OMCI_TCONT_DFLT, \
      OMCI_TCONT_POL_POLICY_SP, OMCI_DFLT_PQ_PER_TCONT); \
    if ((ret = omciUtl_binaryBufToHexString(tcontPoliciesBufP, bufSize,  \
      &hexStr)) == CMSRET_SUCCESS) \
    { \
        omciMem_strrep(initCfgP->tcontPolicies, hexStr); \
        omciMem_freeAndNullPtr(hexStr); \
        initCfgP->numberOfTConts = OMCI_TCONT_DFLT; \
    } \
\
    omciMem_freeAndNullPtr(tcontPoliciesBufP); \
}


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */

/* BCM OMCI configuration settings. */
OmciSysConf *omciSysConfP = NULL;
static omciDebug_t omciDebugSetting;

/* BCM OMCI scratchpad settings. */
static OmciSysScratchPad omciSysPad = {.pmMode = OMCI_PM_GET_15_MINUTES};


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  omciCfg_getOmciDebugModule
*  PURPOSE:   Get debug on/off flag for the specific OMCI module.
*  PARAMETERS:
*      module - debug module.
*  RETURNS:
*      Debug information of the given module ID.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omciCfg_getOmciDebugModule(OmciDebugModule module)
{
    UINT32 moduleResult = 0;
    omciDebug_t omciDebug = {0};

    omciDebug.flags.all = omciCfg_getOmciDebugInfo();

    switch (module)
    {
        case OMCI_DEBUG_MODULE_OMCI:
            moduleResult = omciDebug.flags.bits.omci;
            break;
        case OMCI_DEBUG_MODULE_MODEL:
            moduleResult = omciDebug.flags.bits.model;
            break;
        case OMCI_DEBUG_MODULE_VLAN:
            moduleResult = omciDebug.flags.bits.vlan;
            break;
        case OMCI_DEBUG_MODULE_MIB:
            moduleResult = omciDebug.flags.bits.mib;
            break;
        case OMCI_DEBUG_MODULE_FLOW:
            moduleResult = omciDebug.flags.bits.flow;
            break;
        case OMCI_DEBUG_MODULE_RULE:
            moduleResult = omciDebug.flags.bits.rule;
            break;
        case OMCI_DEBUG_MODULE_MCAST:
            moduleResult = omciDebug.flags.bits.mcast;
            break;
        case OMCI_DEBUG_MODULE_VOICE:
            moduleResult = omciDebug.flags.bits.voice;
            break;
        case OMCI_DEBUG_MODULE_FILE:
            moduleResult = omciDebug.flags.bits.file;
            break;
        case OMCI_DEBUG_MODULE_HANDLER:
            moduleResult = omciDebug.flags.bits.handler;
            break;
        case OMCI_DEBUG_MODULE_PM:
            moduleResult = omciDebug.flags.bits.pm;
            break;
        case OMCI_DEBUG_MODULE_PAL:
            moduleResult = omciDebug.flags.bits.pal;
            break;
        case OMCI_DEBUG_MODULE_EXT:
            moduleResult = omciDebug.flags.bits.ext;
            break;
        case OMCI_DEBUG_MODULE_UTIL:
            moduleResult = omciDebug.flags.bits.util;
            break;
        default:
            break;
    }

    // Return whether specified module has enabled debugging.
    return moduleResult;
}

/*****************************************************************************
*  FUNCTION:  omciCfg_getOmciDebugInfo
*  PURPOSE:   Get debug on/off for all OMCI modules.
*  PARAMETERS:
*      None.
*  RETURNS:
*      Debug information.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omciCfg_getOmciDebugInfo(void)
{
    UINT32 debugFlags = omciDebugSetting.flags.all;

    return debugFlags;
}

/*****************************************************************************
*  FUNCTION:  omciCfg_setOmciDebugInfoLocal
*  PURPOSE:   Set the OMCI debug information to a variable instead of
*             OMCI_SYSTEM.
*  PARAMETERS:
*      info - debug information.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciCfg_setOmciDebugInfoLocal(UINT32 info)
{
    omciDebugSetting.flags.all = info;
}

/*****************************************************************************
*  FUNCTION:  omciCfg_setOmciDebugInfo
*  PURPOSE:   Set debug on/off for each OMCI module.
*  PARAMETERS:
*      info - debug information.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void omciCfg_setOmciDebugInfo(UINT32 info)
{
    omciDebug_t curr = {.flags.all = 0};
    omciDebug_t new = {.flags.all = info};

    getOmciCfg(omci, debugFlags, curr.flags.all);
    setOmciCfgInt(omci, debugFlags, info);

    if ((curr.flags.bits.file == 0) && (new.flags.bits.file == 1))
    {
        omciUtl_openDebugFile();
    }
    else if ((curr.flags.bits.file == 1) && (new.flags.bits.file == 0))
    {
        omciUtl_closeDebugFile();
    }

    omciCfg_setOmciDebugInfoLocal(info);
}

/*****************************************************************************
*  FUNCTION:  omciCfg_getOmciPromiscMode
*  PURPOSE:   Get promisc on/off mode.
*  PARAMETERS:
*      None.
*  RETURNS:
*      OMCI promisc mode.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 omciCfg_getOmciPromiscMode(void)
{
    UBOOL8 val = 0;

    getOmciCfg(omci, promiscMode, val);

    return val;
}

/*****************************************************************************
*  FUNCTION:  omciCfg_getOnuOmciDsInvalidQueueAction
*  PURPOSE:   Get the configured option when the downstream queue in GEM port
*             is invalid.
*  PARAMETERS:
*      None.
*  RETURNS:
*      OmciDsInvalidQueueAction.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omciCfg_getOnuOmciDsInvalidQueueAction(void)
{
    UINT32 val = OMCI_DS_INVALID_QUEUE_ACTION_PBIT_EXT;

    getOmciCfg(datapath, dsInvalidQAction, val);

    return val;
}

/*****************************************************************************
*  FUNCTION:  omciCfg_getOmciAppType
*  PURPOSE:   Get the configured option of OMCI application type.
*  PARAMETERS:
*      None.
*  RETURNS:
*      OmciPonAppType.
*  NOTES:
*      None.
*****************************************************************************/
OmciPonAppType omciCfg_getOmciAppType(void)
{
    OmciPonAppType val = OMCI_PON_APP_TYPE_984;

    getOmciCfg(ani, ponAppType, val);

    return val;
}

/*****************************************************************************
*  FUNCTION:  omciCfg_getUniDataPathMode
*  PURPOSE:   Get the configured option of OMCI UNI data path mode. It defines
*             how the ONU looks up the OMCI MIB to find the valid ANI-UNI
*             paths.
*  PARAMETERS:
*      None.
*  RETURNS:
*      TRUE - check the UNI ports that MEs on their ANI-UNI path have been
*        updated.
*      FALSE - check the whole OMCI MIB.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 omciCfg_getUniDataPathMode(void)
{
    UBOOL8 val = FALSE;

    getOmciCfg(datapath, uniDataPathMode, val);

    return val;
}

/*****************************************************************************
*  FUNCTION:  omciCfg_getExtVlanDefaultRuleMode
*  PURPOSE:   Get the configured option of extended VLAN default rule mode.
*  PARAMETERS:
*      None.
*  RETURNS:
*      0 - skip.
*      1 - apply default upstream rules to hardware.
*      2 - apply default downstream rules to hardware.
*      3 - apply default upstream and downstream rules to hardware.
*  NOTES:
*      None.
*****************************************************************************/
UINT8 omciCfg_getExtVlanDefaultRuleMode(void)
{
    UINT8 val = OMCI_FLOW_UPSTREAM;

    getOmciCfg(datapath, xvlanDfltRuleMode, val);

    return val;
}

/*****************************************************************************
*  FUNCTION:  omciCfg_getExtVlanLocalDsMode
*  PURPOSE:   Get the local setting of extended VLAN downstream mode.
*  PARAMETERS:
*      None.
*  RETURNS:
*      255 - follow the OLT configuration.
*      0-8: - apply the local setting.
*  NOTES:
*      None.
*****************************************************************************/
UINT8 omciCfg_getExtVlanLocalDsMode(void)
{
    UINT8 val = 0;

    getOmciCfg(datapath, localXvlanDsMode, val);

    return val;
}

/*****************************************************************************
*  FUNCTION:  omciCfg_getExtVlanSortMode
*  PURPOSE:   Get the configured option of extended VLAN sorting mode.
*  PARAMETERS:
*      None.
*  RETURNS:
*      Sorting mode.
*  NOTES:
*      None.
*****************************************************************************/
UINT8 omciCfg_getExtVlanSortMode(void)
{
    UINT8 val = OMCI_RFVTO_SORT_NONE;

    getOmciCfg(datapath, xvlanSortMode, val);

    return val;
}

/*****************************************************************************
*  PURPOSE:   Get the number of Ethernet ports.
*  PARAMETERS:
*      None.
*  RETURNS:
*      Number of Ethernet ports.
*  NOTES:
*      None.
*****************************************************************************/
UINT8 omciCfg_getEthernetLanNum(void)
{
    UINT8 val = 0;

    getOmciCfg(eth, numOfEthPorts, val);

    return val;
}

/*****************************************************************************
*  FUNCTION:  omciCfg_isVeipPptpUni
*  PURPOSE:   check the given ME is Veip pptp UNI.
*  PARAMETERS:
*      oid - object id.
*      meId - OMCI ME id.
*  RETURNS:
*      TRUE or FALSE.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 omciCfg_isVeipPptpUni(UINT16 oid, UINT32 meId)
{
    UBOOL8 veipPptpUni0 = FALSE;
    UINT16 veipMeId1 = 0;
    UBOOL8 found = FALSE;

    if (oid != MDMOID_PPTP_ETHERNET_UNI)
    {
        return found;
    }

    getOmciCfg(eth, veipPptpUni0, veipPptpUni0);
    getOmciCfg(eth, veipMeId1, veipMeId1);

    if ((veipPptpUni0) && (veipMeId1 == meId))
    {
        found = TRUE;
    }

    return found;
}

/*****************************************************************************
*  FUNCTION:  omciCfg_isDummyVeipMeInst
*  PURPOSE:   Check whether the given VEIP ME instance is dummy, which is
*             presented in the OMCI MIB (for some IOP reasons), but should
*             be skipped for the data path integration and OMCI Set operations.
*  PARAMETERS:
*      meId - VEIP ME id.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 omciCfg_isDummyVeipMeInst(UINT32 meId)
{
    UINT32 numOfInstances = omciCfg_get(eth, numOfVeipDummyPorts);
    UBOOL8 isDummyVeip = FALSE;

    if ((numOfInstances > 0) &&
      (meId >= omciCfg_get(eth, veipMeIdDummy1)) &&
      (meId < (omciCfg_get(eth, veipMeIdDummy1) + numOfInstances)))
    {
        isDummyVeip = TRUE;
    }

    omciLog_debug("numOfVeipPorts=%u, isDummyVeip=%u, meId=%u",
      numOfInstances, isDummyVeip, meId);

    return isDummyVeip;
}

/*****************************************************************************
*  FUNCTION:  omciCfg_getPmMode
*  PURPOSE:   Get the OMCI PM GET flag.
*  PARAMETERS:
*      None.
*  RETURNS:
*      OMCI_PM_GET_15_MINUTES or OMCI_PM_GET_CURRENT.
*  NOTES:
*      Refer omciCfg_setPmMode().
*****************************************************************************/
OmciPmGetType omciCfg_getPmMode(void)
{
    return (omciSysPad.pmMode);
}

/*****************************************************************************
*  FUNCTION:  omciCfg_setPmMode
*  PURPOSE:   Set the OMCI PM GET flag.
*  PARAMETERS:
*      pmMode - OMCI_PM_GET_15_MINUTES or OMCI_PM_GET_CURRENT.
*  RETURNS:
*      None.
*  NOTES:
*      OMCI command GET and GET_CURRENT trigger the same CRUD Get handler. To
*      distinguish two cases, the OMCI process sets the PM GET flag based on
*      the OMCI message type, and the CRUD Get handler looks up the flag.
*****************************************************************************/
void omciCfg_setPmMode(OmciPmGetType pmMode)
{
    if ((pmMode != OMCI_PM_GET_CURRENT) && (pmMode != OMCI_PM_GET_15_MINUTES))
    {
        omciLog_error("Invalid PM mode %d", pmMode);
        return;
    }

    omciSysPad.pmMode = pmMode;
}

/*****************************************************************************
*  FUNCTION:  omciCfg_getPsk
*  PURPOSE:   Get the pre-shared secret.
*  PARAMETERS:
*      pskBufP - buffer to keep the PSK.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet omciCfg_getPsk(UINT8 *pskBufP)
{
    CmsRet ret = CMSRET_SUCCESS;
    char *hexStrP = NULL;
    UINT8 *buf = NULL;
    UINT32 bufSize = 0;

    if (pskBufP == NULL)
    {
        omciLog_error("Invalid pskBufP");
        return CMSRET_INVALID_ARGUMENTS;
    }

    getOmciCfg(eqpt, psk, hexStrP);

    ret = omciUtl_hexStringToBinaryBuf((char*)hexStrP, &buf, &bufSize);
    if (ret == CMSRET_SUCCESS)
    {
        if (bufSize == ONU_PSK_LEN)
        {
            memcpy(pskBufP, buf, ONU_PSK_LEN);
        }
        else
        {
            memset(pskBufP, 0x0, ONU_PSK_LEN);
            omciLog_error("PSK not configured, use all zero");
        }
    }

    omciMem_freeAndNullPtr(buf);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciCfg_getUsPQInitMode
*  PURPOSE:   Get the OMCI upstream PQ init mode.
*  PARAMETERS:
*      None.
*  RETURNS:
*      OMCI_USPQ_INIT_GEM or OMCI_USPQ_INIT_TCONT.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omciCfg_getUsPQInitMode(void)
{
    UINT32 val = OMCI_USPQ_INIT_TCONT;

    getOmciCfg(ani, queueInit, val);

    return val;
}

/*****************************************************************************
*  FUNCTION:  omciCfg_getOmciTmOption
*  PURPOSE:   Get the OMCI traffic management option.
*  PARAMETERS:
*      None.
*  RETURNS:
*      OMCI traffic management option.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omciCfg_getOmciTmOption(void)
{
    UINT32 val = OMCI_TRAFFIC_MANAGEMENT_PRIO;

    getOmciCfg(ani, tmOption, val);

    return val;
}

/*****************************************************************************
*  FUNCTION:  omciCfg_getUsTrSchedMode
*  PURPOSE:   Get the OMCI Traffic Schedulers configuration.
*  PARAMETERS:
*      tcontIndex - index of T-CONT ME.
*  RETURNS:
*      OMCI_ONE_T_SCHED_PQ_DIRECT    --
*        All PQs are connected to T-CONT directly.
*      OMCI_ONE_T_SCHED              --
*        All PQs are connected to one scheduler, then to the T-CONT.
*      OMCI_ONE_T_SCHED_WRR_TCONT_SP --
*        One WRR scheduler with T-CONT policy set to SP.
*      OMCI_ONE_T_SCHED_SP_TCONT_WRR --
*        One SP scheduler with T-CONT policy set to WRR
*      OMCI_TWO_T_SCHED              --
*        Two schedulers with T-CONT One SP, One WRR. T-CONT policy is
*        defined by parameter.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 omciCfg_getUsTrSchedMode(UINT32 tcontIndex)
{
    CmsRet ret = CMSRET_SUCCESS;
    OmciTrafficSched2TcontMode tsMode = OMCI_ONE_T_SCHED_PQ_DIRECT;
    char *hexStrP = NULL;
    UINT8 *tcontPoliciesBufP = NULL;
    UINT32 tcontPoliciesBufLen = 0;
    UINT32 maxQnum = 0;
    UINT32 maxSpQnum = 0;
    UINT32 tcontPolicy = 0;
    UINT32 tsNum = 0;

    getOmciCfg(ani, tcontPolicies, hexStrP);
    getOmciCfg(ani, numOfTs, tsNum);

    ret = omciUtl_hexStringToBinaryBuf(hexStrP, &tcontPoliciesBufP,
      &tcontPoliciesBufLen);
    if (ret == CMSRET_SUCCESS)
    {
        maxQnum = omciGetTcontPrioQueuesNum(tcontPoliciesBufP, tcontIndex);
        maxSpQnum = omciGetTcontSpQueuesNum(tcontPoliciesBufP, tcontIndex);
        tcontPolicy = omciGetTcontPolicy(tcontPoliciesBufP, tcontIndex);

        omciLog_debug("====>tcontIdx=%d maxQnum = %d maxSpQnum = %d "
          "tsNum = %d tcontPolicy = %d",
          tcontIndex, maxQnum, maxSpQnum,
          tsNum, tcontPolicy);

        if ((maxQnum != maxSpQnum) && (maxSpQnum != 0))
        {
            if (tsNum == 2)
            {
                tsMode = OMCI_TWO_T_SCHED;
            }
            else if (tsNum == 1)
            {
                tsMode = (tcontPolicy == OMCI_TCONT_POL_POLICY_SP) ?
                  OMCI_ONE_T_SCHED_WRR_TCONT_SP :
                  OMCI_ONE_T_SCHED_SP_TCONT_WRR;
            }
            else
            {
                omciLog_error("Cannot support "
                  "maxQnum != maxSpQnum without Traffic Schedulers,"
                  " maxQnum %d maxSpQnum %d tsNum %d",
                  maxQnum, maxSpQnum, tsNum);
                tsMode = OMCI_ONE_T_SCHED_PQ_DIRECT;
            }
        }
        else
        {
            if (tsNum == 0)
            {
                tsMode = OMCI_ONE_T_SCHED_PQ_DIRECT;
            }
            else
            {
                tsMode = (tcontPolicy == OMCI_TCONT_POL_POLICY_SP) ?
                  OMCI_ONE_T_SCHED_WRR_TCONT_SP :
                  OMCI_ONE_T_SCHED_SP_TCONT_WRR;
            }
        }
    }
    else
    {
        omciLog_error("Could not convert HEXBINARY omciSys.tcontPolicies, "
          "ret = %d", ret);
    }

    omciMem_freeAndNullPtr(tcontPoliciesBufP);

    omciLog_debug("Traffic Scheduler mode is %d for T-CONT %d",
      tsMode, tcontIndex);

    return tsMode;
}

/*****************************************************************************
*  FUNCTION:  omciCfg_getMapperDsMode
*  PURPOSE:   Get the configured option of OMCI 802.1p mapper DS mode. It
*             defines whether or not to use the 802.1p mapper in the
*             downstream VLAN filtering.
*  PARAMETERS:
*      None.
*  RETURNS:
*      TRUE - use the 802.1p mapper in the DS VLAN filtering.
*      FALSE - not to use.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 omciCfg_getMapperDsMode(void)
{
    UBOOL8 val = FALSE;

    getOmciCfg(datapath, mapperDsMode, val);

    return val;
}

/*****************************************************************************
*  FUNCTION:  omciCfg_getMcastHostCtrlMode
*  PURPOSE:   Get the multicast host control mode. It defines whether or not
*             to use OMCI-provisioned multicast group entries without the
*             need for an IGMP/MLD join.
*  PARAMETERS:
*      None.
*  RETURNS:
*      TRUE - use OMCI-provisioned multicast group entries without IGMP/MLD join.
*      FALSE - not to use.
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 omciCfg_getMcastHostCtrlMode(void)
{
    UBOOL8 val = FALSE;

    getOmciCfg(mcast, hostCtrlMode, val);

    return val;
}

/*****************************************************************************
*  FUNCTION:  omciCfg_getOmciDsQueueNumPerUni
*  PURPOSE:   Get the number of DS queues per UNI.
*  PARAMETERS:
*      None.
*  RETURNS:
*      Number of downstream queues per UNI.
*  NOTES:
*      None.
*****************************************************************************/
UINT8 omciCfg_getOmciDsQueueNumPerUni(void)
{
    UINT8 val = 0;

    getOmciCfg(datapath, numOfDSQsPerUni, val);

    return val;
}

/*****************************************************************************
*  FUNCTION:  omciCfg_getDefaultLanBrgName
*  PURPOSE:   Get the name of the default lan-side bridge owned by Gateway.
*  PARAMETERS:
*      None.
*  RETURNS:
*      Bridge name.
*  NOTES:
*      None.
*****************************************************************************/
char* omciCfg_getDefaultLanBrgName(void)
{
    /* OK to use static here as the value never changes. */
    static char lanBrgName[BUFLEN_128] = {0};
    char *hexStrP = NULL;

    /* Initialization. */
    if (strlen(lanBrgName) == 0)
    {
        getOmciCfg(misc, dfltLanBrgName, hexStrP);

        snprintf(lanBrgName, sizeof(lanBrgName), "%s",
          ((hexStrP != NULL) && (strlen(hexStrP) != 0)) ?
          hexStrP : DEFAULT_RG_BRIDGE_NAME);
    }

    return lanBrgName;
}

/*****************************************************************************
*  FUNCTION:  omciCfg_getOmccVersion
*  PURPOSE:   Get OMCC version.
*  PARAMETERS:
*      None.
*  RETURNS:
*      OMCC version.
*  NOTES:
*      None.
*****************************************************************************/
UINT8 omciCfg_getOmccVersion(void)
{
    UINT8 omccVersion = 0;
    UBOOL8 extMsgSetEnable = FALSE;

    getOmciCfg(omci, omccVersion, omccVersion);
    getOmciCfg(omci, extMsgSetEnable, extMsgSetEnable);

    /* 0: use internally defined value. */
    if (omccVersion == 0)
    {
        omccVersion = (extMsgSetEnable)?
          OMCC_VERSION_EXTENDED : OMCC_VERSION_BASELINE;
    }

    return omccVersion;
}
