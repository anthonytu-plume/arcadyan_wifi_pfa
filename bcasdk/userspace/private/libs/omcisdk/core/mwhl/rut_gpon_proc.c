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
*      OMCISDK MiddleWare utility functions.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "owrut_api.h"
#include "me_handlers.h"
#include "rut_mib_insight.h"
#include "omcimwll_util.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  populateDfltMibData
*  PURPOSE:   Populate default OMCI MIB data to OMCI SAL.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void populateDfltMibData(void)
{
    OnuInvData onuInvData = {0};
    OnuGObject *onuGObjP = NULL;
    Onu2GObject *onu2GObjP = NULL;
    AniGObject *aniGObjP = NULL;
    void *ethUniObjP = NULL;
    SoftwareImageObject *swImgObjP[OMCI_SW_IMAGE_NUM_MAX] = {0};
    OmciDfltMibDataContext ctx = {0};
    UINT32 idx;

    omciInv_getOnuInvData(&onuInvData);

    if (mibWrapper_getObjByOidMeId(MDMOID_ONU_G, 0, (void**)&onuGObjP,
      NULL) == TRUE)
    {
        ctx.onuGObjP = onuGObjP;
    }
    else
    {
        omciLog_error("oidMeId(%u,%u) not found", MDMOID_ONU_G, 0);
    }

    if (mibWrapper_getObjByOidMeId(MDMOID_ONU2_G, 0, (void**)&onu2GObjP,
      NULL) == TRUE)
    {
        ctx.onu2GObjP = onu2GObjP;
    }
    else
    {
        omciLog_error("oidMeId(%u,%u) not found", MDMOID_ONU2_G, 0);
    }

    if (mibWrapper_getObjByOidMeId(MDMOID_ANI_G, onuInvData.aniPortInfo[0].meId,
      (void**)&aniGObjP, NULL) == TRUE)
    {
        ctx.aniGObjP = aniGObjP;
    }
    else
    {
        omciLog_error("oidMeId(%u,%u) not found",
          MDMOID_ANI_G, onuInvData.aniPortInfo[0].meId);
    }

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
    {
        UINT16 uniOid, uniMeId;

        if ((mibUtil_getVirtIntfMeId(&uniOid, &uniMeId) == CMSRET_SUCCESS) &&
          (mibWrapper_getObjByOidMeId(uniOid, uniMeId, (void**)&ethUniObjP,
          NULL) == TRUE))
        {
            ctx.ethUniObjP = ethUniObjP;
        }
        else
        {
            omciLog_error("ethUni not found");
        }
    }
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

    for (idx = 0; idx < OMCI_SW_IMAGE_NUM_MAX; idx++)
    {
        if (mibWrapper_getObjByOidMeId(MDMOID_SOFTWARE_IMAGE, idx,
          (void**)&swImgObjP[idx], NULL) == TRUE)
        {
            ctx.swImgObjP[idx] = swImgObjP[idx];
        }
        else
        {
            omciLog_error("oidMeId(%u,%u) not found",
              MDMOID_SOFTWARE_IMAGE, idx);
        }
    }

    mwLL_populateDfltMibData(&ctx);

    /* Publish the VEIP operational status. */
    mwLL_publishVeipOperStatus(FALSE);

    mibWrapper_checkAndFreeObj(onuGObjP);
    mibWrapper_checkAndFreeObj(onu2GObjP);
    mibWrapper_checkAndFreeObj(aniGObjP);
#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
    mibWrapper_checkAndFreeObj(ethUniObjP);
#else
    (void)ethUniObjP;
#endif
    for (idx = 0; idx < OMCI_SW_IMAGE_NUM_MAX; idx++)
    {
        mibWrapper_checkAndFreeObj(swImgObjP[idx]);
    }
}

/*****************************************************************************
*  FUNCTION:  rutGpon_initSdk
*  PURPOSE:   Initialize OMCI SDK.
*  PARAMETERS:
*      stage - initialization stage.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutGpon_initSdk(OmciInitStage stage)
{
    CmsRet ret = CMSRET_SUCCESS;

    if (stage == OMCI_INIT_STAGE_1)
    {
        OmicMwInitCfg initCfg = {0};

        initCfg.deleteOmciMib = mibInit_deleteMib;
        initCfg.extractPathFlows = rutMib_extractPathFlows;
        ret = (CmsRet)mwLL_preinit(&initCfg);
    }
    else
    {
        ret = (CmsRet)mwLL_init(MW_INIT_PHASE_1);

        /* Initialize default OMCI MIB with data content. */
        ret = (ret != CMSRET_SUCCESS) ? ret : mibInit_createDefaultMib();

        ret = (ret != CMSRET_SUCCESS) ? ret :
          (CmsRet)mwLL_init(MW_INIT_PHASE_2);

        rutGpon_initBridgeTableCb();

        /* OMCI Insight. */
        omciInsight_init();
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_terminateSdk
*  PURPOSE:   Terminate OMCI SDK. Release allocated resources.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      TODO: clean up configurations by mwLL_initRg().
*****************************************************************************/
CmsRet rutGpon_terminateSdk(void)
{
    /* OMCI Insight. */
    omciInsight_exit();

    return (CmsRet)mwLL_exit();
}

/*****************************************************************************
*  FUNCTION:  rutGpon_mibreset
*  PURPOSE:   OMCI MIB reset actions.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutGpon_mibreset(void)
{
    CmsRet ret = CMSRET_SUCCESS;

    mwLL_mibreset();

    /* Clean up DM data. */
    mibUtil_clearConfigState();
    mibUtil_reset();

    /* Re-create the default OMCI MIB. */
    ret = mibInit_createDefaultMib();
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("mibInit_createDefaultMib() failed, ret=%d", ret);
        goto out;
    }

    mibInit_postInit();

#if (defined(DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1) && \
  defined(GPONRG_OMCI_STATICIF_ENABLED))
    /* Update the PM module flag after the default OMCI MIB is created. */
    mwLL_setPmVeipCreatedFlag();
#endif

    populateDfltMibData();

    /* Sync up the admin state with the PM module. */
    rutGpon_syncPmAdminStateAll(TRUE);

out:
    return ret;
}

/*****************************************************************************
*  FUNCTION:  rutGpon_handlePonLinkStatusUpdate
*  PURPOSE:   Handler when the GPON link status is changed.
*  PARAMETERS:
*      curPonLinkUp - current PON link status.
*      newPonLinkUpP - new PON link status after this function is executed.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet rutGpon_handlePonLinkStatusUpdate(UBOOL8 curPonLinkUp,
  UBOOL8 *newPonLinkUpP)
{
    OmciAniGLinkStatusContext ctx = {0};
    CmsRet ret = CMSRET_SUCCESS;

    /* Init with current PON link status. */
    ctx.curPonLinkUp = ctx.newPonLinkUp = curPonLinkUp;

    ret = (CmsRet)mwLL_handleAniGLinkStatusUpdate(NULL, &ctx);
    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("mwLL_handleAniGLinkStatusUpdate() failed, "
          "ret=%d", ret);
        return ret;
    }

    if (ctx.newPonLinkUp != TRUE)
    {
        /*
         * ONU transits from O5.
         *
         * G.988 9.13.11 master session key name: "Upon the invalidation of
         * a master session key (e.g., due to an ONU reset or deactivation
         * ...), the ONU sets the master session key name to all zeros."
         * Zero the in-memory MSK and the OMCI MIB masterSessionKeyName
         * attribute. No AVC is sent here because the OMCI channel is down.
         */
        rutMib_invalidateESCMeOnuAuthStatus();
        rutMib_clearMasterSessionKey();
    }

    if (ctx.curPonLinkUp != ctx.newPonLinkUp)
    {
#if DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
        /* Updated OMCI service entries status. */
        if (mwLL_handleVeipAniGLinkStatusUpdate(NULL, &ctx)
          != BCMRET_SUCCESS)
        {
            omciLog_error("handleVeipAniGLinkStatusUpdate() failed, "
              "ret=%d", ret);
        }
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
    }

    *newPonLinkUpP = ctx.newPonLinkUp;

    return ret;
}

