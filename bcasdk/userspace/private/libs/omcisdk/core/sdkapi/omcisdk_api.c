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
*      OMCISDK API functions.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "me_handlers.h"
#include "omciutl_cmn.h"
#include "omcisdk_api.h"
#include "omci_pm_api.h"
#include "rut_mib_insight.h"
#include "omcipal_sys.h"
#include "omcipal_perf.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  osapi_initSdk
*  PURPOSE:   Initialize OMCI SDK.
*  PARAMETERS:
*      omciHandlerCfgP - OMCI protocol handler configuration (output).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet osapi_initSdk(ProtoHandlerCfg *omciHandlerCfgP)
{
    CmsRet ret = CMSRET_SUCCESS;

    retOnCondLogErrMsgRc((omciHandlerCfgP == NULL), "Invalid input",
      CMSRET_INVALID_ARGUMENTS);

    /* Step 1: Actions before getting the OMCI configuration data. */
    if ((ret = rutGpon_initSdk(OMCI_INIT_STAGE_1)) != CMSRET_SUCCESS)
    {
        omciLog_error("rutGpon_initSdk(1) failed, ret=%d", ret);
        goto out0;
    }

    /*
     * Note: omcimib_initLock() is called in mibWrapper_initMib(),
     * part of OMCI_INIT_STAGE_1.
     */
    omcimib_lock();

    /* Step 2: retrieve and initialize the OMCI configuration data. */
    if ((ret = rutGpon_initSdk(OMCI_INIT_STAGE_2)) != CMSRET_SUCCESS)
    {
        omciLog_error("rutGpon_initSdk(2) failed, ret=%d", ret);
        goto out1;
    }

    /* Step 3: Initialize omciHandlerCfgP. */
    omciHandlerCfgP->promiscMode = omciCfg_getOmciPromiscMode();
    omciHandlerCfgP->debugFlags = omciCfg_getOmciDebugInfo();
    omciHandlerCfgP->omccVersion = rutMib_getAttrValueInt(MDMOID_ONU2_G,
      0, "omccVersion");
    omciHandlerCfgP->mibDataSync = rutMib_getAttrValueInt(MDMOID_ONU_DATA,
      0, "mibDataSync");

out1:
    omcimib_unlock();

out0:
    omciHandlerTrace("sdkapi", "ret=%d\n", ret);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  osapi_terminateSdk
*  PURPOSE:   Terminate OMCI SDK. Release allocated resources.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet osapi_terminateSdk(void)
{
    CmsRet ret = CMSRET_SUCCESS;

    ret = rutGpon_terminateSdk();

    omciHandlerTrace("sdkapi", "ret=%d\n", ret);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  osapi_start
*  PURPOSE:   Actions to start OMCISDK.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet osapi_start(void)
{
    CmsRet ret = CMSRET_SUCCESS;

    ret = (CmsRet)mwLL_start();

    omciHandlerTrace("sdkapi", "ret=%d\n", ret);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  osapi_mibreset
*  PURPOSE:   OMCI MIB reset actions.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet osapi_mibreset(void)
{
    CmsRet ret = CMSRET_SUCCESS;

    omcimib_lock();
    ret = rutGpon_mibreset();
    omcimib_unlock();

    omciHandlerTrace("sdkapi", "ret=%d\n", ret);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  osapi_handleModelPath
*  PURPOSE:   Model path handler.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void osapi_handleModelPath(void)
{
    omcimib_lock();
    rutGpon_handleModelPath();
    omcimib_unlock();

    omciHandlerTrace("sdkapi", "\n");
}

/*****************************************************************************
*  FUNCTION:  osapi_handleIgmpReq
*  PURPOSE:   Perform IGMP message admission control.
*  PARAMETERS:
*      msgP - pointer to IGMP message.
*      mcastVlanP - pointer to mcast vlan.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet osapi_handleIgmpReq(OmciIgmpMsgBody *msgP,
    UINT32 *mcastVlanP)
{
    CmsRet ret = CMSRET_SUCCESS;
    OmciMcastAclIpv4EntryInfo aclResult = {0};

    retOnCondLogErrMsgRc((msgP == NULL), "Invalid input",
      CMSRET_INVALID_ARGUMENTS);

    omcimib_lock();
    ret = rutGpon_requestIgmpMessage(msgP, &aclResult);
    omcimib_unlock();
    *mcastVlanP = aclResult.vlanId;

    omciHandlerTrace("sdkapi", "ret=%d\n", ret);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  osapi_registerOmciMeCallbacks
*  PURPOSE:   Register OMCI ME related callback functions.
*  PARAMETERS:
*      cbFuncsP - pointer to callback functions.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void osapi_registerOmciMeCallbacks(OmciMeCbFuncs *cbFuncsP)
{
    if (cbFuncsP == NULL)
    {
        omciLog_error("cbFuncsP is NULL");
        return;
    }

    omcimib_lock();
    rutMib_registerSendAvcCb(cbFuncsP->sendAvcFunc);
    rutMib_registerOmciCryptoHashAlgoCbFunc(cbFuncsP->hashFunc);
    omcimib_unlock();

    omciHandlerTrace("sdkapi", "\n");
}

/*****************************************************************************
*  FUNCTION:  osapi_handlePonLinkStatusUpdate
*  PURPOSE:   Handler when the GPON link status is changed.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet osapi_handlePonLinkStatusUpdate(UBOOL8 curPonLinkUp,
  UBOOL8 *newPonLinkUpP)
{
    CmsRet ret = CMSRET_SUCCESS;

    retOnCondLogErrMsgRc((newPonLinkUpP == NULL), "Invalid input",
      CMSRET_INVALID_ARGUMENTS);

    omcimib_lock();
    ret = rutGpon_handlePonLinkStatusUpdate(curPonLinkUp, newPonLinkUpP);
    omcimib_unlock();

    omciHandlerTrace("sdkapi", "curPonLinkUp=%d, newPonLinkUp=%d, ret=%d\n",
      curPonLinkUp, *newPonLinkUpP, ret);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  osapi_setOmciDebugInfo
*  PURPOSE:   Set the OMCI debug configuration.
*  PARAMETERS:
*      info - debug information.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void osapi_setOmciDebugInfo(UINT32 info)
{
    omcimib_lock();
    omciCfg_setOmciDebugInfo(info);
    omcimib_unlock();

    omciHandlerTrace("sdkapi", "info=0x%x\n", info);
}

/*****************************************************************************
*  FUNCTION:  osapi_getInsights
*  PURPOSE:   Get insight content.
*  PARAMETERS:
*      bufPP - pointer to the returned buffer.
*      lenP - Insights size (number of bytes).
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Caller must free the returned buffPP buffer.
*****************************************************************************/
CmsRet osapi_getInsights(char **bufPP, UINT32 *lenP)
{
    retOnCondLogErrMsgRc(((bufPP == NULL) | (lenP == NULL)), "Invalid input",
      CMSRET_INVALID_ARGUMENTS);

    omcimib_lock();
    omciInsight_start();
    *lenP = omciInsight_getInsights(bufPP);
    omcimib_unlock();

    omciHandlerTrace("sdkapi", "len=%u, buf=%s\n", *lenP,
      (*bufPP != NULL) ? *bufPP : "");

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  osapi_freeInsights
*  PURPOSE:   Free buffer allocated by osapi_getInsights.
*  PARAMETERS:
*      bufP - pointer to the insights buffer to free.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void osapi_freeInsights(char *bufP)
{
    if (bufP != NULL)
    {
        omciMem_free(bufP);
    }
}

/*****************************************************************************
*  FUNCTION:  osapi_freeMeTableAttr
*  PURPOSE:   Free table attribute buffer allocated by
*             osapi_getMeTableAttrWholeLocked.
*  PARAMETERS:
*      tableP - pointer to the table buffer to free.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void osapi_freeMeTableAttr(void *tableP)
{
    if (tableP != NULL)
    {
        omciMem_free(tableP);
    }
}

#ifdef DMP_X_BROADCOM_COM_GPON_ETHFLOW_1
/*****************************************************************************
*  FUNCTION:  osapi_getOmciL2EthFlows
*  PURPOSE:   Get OMCI L2 data service model info.
*  PARAMETERS:
*      ethFlowsP - pointer to the input ethFlows.
*  RETURNS:
*      Number of matched ANI-side GEM ports.
*  NOTES:
*      None.
*****************************************************************************/
UINT32 osapi_getOmciL2EthFlows(OmciEthFlows *ethFlowsP)
{
    UINT32 count = 0;

    retOnCondLogErrMsgRc((ethFlowsP == NULL), "Invalid input", 0);

    omcimib_lock();
    count = rutMib_getOmciL2EthFlows(ethFlowsP);
    omcimib_unlock();

    omciHandlerTrace("sdkapi", "count=%u\n", count);
    return count;
}
#endif /* DMP_X_BROADCOM_COM_GPON_ETHFLOW_1 */

#if DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
/*****************************************************************************
*  FUNCTION:  osapi_handleWanServiceStatusUpdate
*  PURPOSE:   Handles the RG service request message (used in DM_LEGACY98 or
*             DM_HYBRID, not used in DM_PURE181).
*  PARAMETERS:
*      pService - pointer to the RG service message.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet osapi_handleWanServiceStatusUpdate(OmciServiceMsgBody *pService)
{
    CmsRet ret = CMSRET_SUCCESS;

    retOnCondLogErrMsgRc((pService == NULL), "Invalid input",
      CMSRET_INVALID_ARGUMENTS);

    omcimib_lock();
    ret = (CmsRet)mwLL_handleVeipWanServiceStatusUpdate(NULL, pService);
    omcimib_unlock();

    omciHandlerTrace("sdkapi", "ret=%d\n", ret);
    return ret;
}
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

/*****************************************************************************
*  FUNCTION:  osapi_perfReset
*  PURPOSE:   Reset the per-message PAL performance accumulators.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      Call at the start of each OMCI message processing cycle.
*****************************************************************************/
void osapi_perfReset(void)
{
#ifdef ENABLE_OMCIPAL_PROFILING
    omcipal_perf_reset();
#endif
}

/*****************************************************************************
*  FUNCTION:  osapi_perfLog
*  PURPOSE:   Log the PAL per-module performance breakdown at notice level.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      Call when a slow-response event is detected.
*****************************************************************************/
void osapi_perfLog(void)
{
#ifdef ENABLE_OMCIPAL_PROFILING
    omcipal_perf_log();
#endif
}
