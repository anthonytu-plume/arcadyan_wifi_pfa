/***********************************************************************
 *
 *  Copyright (c) 2019 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2019:proprietary:omcid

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
*      The implementation of Platform Adaptation Layer (PAL) for GPON
*      configurations. Reference: G.988, clause 9.2.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "ctlutils_api.h"
#include "omcipal_gpon.h"
#include "omcipal_perf.h"
#include "omcipal_util.h"
#ifdef ENABLE_OMCI_MIB_PERSIST
#include "omcipal_gemidx.h"
#endif /* ENABLE_OMCI_MIB_PERSIST */
#include "user_api.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define initGemInfo(pgi, i, p) \
{ \
    memset(&(pgi), 0x0, sizeof(OwPalGemPortInfo)); \
    (pgi).index = (i); \
    (pgi).portId = (p); \
}

#define palGponTrace(fmt, arg...) \
  omciPalTrace(OMCI_DEBUG_MODULE_PAL, "palgpon", __FUNCTION__, fmt, ##arg)


/* ---- Private Function Prototypes --------------------------------------- */

static BcmRet gponcDrvErrcodeConvert(int drvRet);
static BcmRet gpon_getGemIdInfo(OwPalGemPortInfo *palGemInfoP);
static BcmRet gpon_cfgGemMode(UINT32 index, UINT32 portId, UBOOL8 enable);
static BcmRet gpon_cfgGem(OwPalGemPortCfg *palGemCfgP, UINT16 *gemPortIndexP);
static BcmRet gpon_decfgGem(UINT32 index, UINT32 portId);
static int gpon_setTcontState(UINT16 tcontIdx, UBOOL8 state);


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  gponcDrvErrcodeConvert
*  PURPOSE:   Convert GPONCtl error code to BcmRet.
*  PARAMETERS:
*      drvRet - GPONCtl error code.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet gponcDrvErrcodeConvert(int drvRet)
{
    BcmRet ret = BCMRET_SUCCESS;

    switch (drvRet)
    {
        case 0:
            ret = BCMRET_SUCCESS;
            break;
        case EINVAL_PLOAM_GEM_PORT:
            omciLog_error("GEM Port ID not configured");
            ret = BCMRET_OBJECT_NOT_FOUND;
            break;
        case EINVAL_PLOAM_DUPLICATE:
            ret = BCMRET_OBJECT_ALREADY_EXISTS;
            break;
        case EINVAL_PLOAM_ARG:
        default:
            omciLog_error("The input parameter is out of range, ret=%u",
              drvRet);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  gpon_getGemIdInfo
*  PURPOSE:   Get GEM port index and other information from driver.
*  PARAMETERS:
*      palGemInfoP - GEM port info from driver.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet gpon_getGemIdInfo(OwPalGemPortInfo *palGemInfoP)
{
    BCM_Ploam_GemPortInfo info = {0};
    BcmRet ret = BCMRET_SUCCESS;
    int drvRet = 0;

    info.gemPortIndex = palGemInfoP->index;
    info.gemPortID = palGemInfoP->portId;
    drvRet = gponCtl_getGemPort(&info);
    if (drvRet != 0)
    {
        ret = gponcDrvErrcodeConvert(drvRet);
    }
    else
    {
        palGemInfoP->index = info.gemPortIndex;
        palGemInfoP->portId = info.gemPortID;
        palGemInfoP->allocId = info.allocID;
        palGemInfoP->isMcast = info.isMcast;
        palGemInfoP->encryptionState = info.encryptionState;
    }

    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("gponCtl_getGemPort() for GEM idx %u port %u "
          "failed, ret=%u",
          palGemInfoP->index, palGemInfoP->portId, ret);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  gpon_cfgGemMode
*  PURPOSE:   Block/un-block given GEM port traffic.
*  PARAMETERS:
*      index - GEM port index in driver.
*      portId - GEM port id value.
*      mode - TRUE: enable, FALSE: disable.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet gpon_cfgGemMode(UINT32 index, UINT32 portId, UBOOL8 enable)
{
    BCM_Ploam_enableGemPortInfo info = {0};
    BcmRet ret = BCMRET_SUCCESS;
    int drvRet = 0;

    info.gemPortIndex = index;
    info.gemPortID = portId;
    info.enable = enable;
    drvRet = gponCtl_enableGemPort(&info);
    if (drvRet != 0)
    {
        ret = gponcDrvErrcodeConvert(drvRet);
    }

    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("gponCtl_enableGemPort() failed, "
          "GEM index=%u, portId=%u, enable=%u, ret=%u",
          index, portId, enable, ret);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  gpon_cfgGem
*  PURPOSE:   Configure given GEM port.
*  PARAMETERS:
*      palGemCfgP - pointer to GEM port config data.
*      gemPortIndexP - pointer to return the allocated GEM port index.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
#ifndef ENABLE_OMCI_MIB_PERSIST

static BcmRet gpon_cfgGem(OwPalGemPortCfg *palGemCfgP,
  UINT16 *gemPortIndexP __attribute__((unused)))
{
    BCM_Ploam_CfgGemPortInfo gemCfg = {0};
    BcmRet ret = BCMRET_SUCCESS;
    int drvRet = 0;

    gemCfg.gemPortIndex = BCM_PLOAM_GEM_PORT_IDX_UNASSIGNED;
    gemCfg.gemPortID = palGemCfgP->portId;
    gemCfg.encRing = palGemCfgP->encRing;
    gemCfg.isMcast = palGemCfgP->isMcast;
    if (palGemCfgP->dir != OMCI_FLOW_DOWNSTREAM)
    {
        gemCfg.allocID = palGemCfgP->allocId;
        gemCfg.isDsOnly = FALSE;
    }
    else
    {
        gemCfg.allocID = BCM_PLOAM_ALLOC_ID_UNASSIGNED;
        gemCfg.isDsOnly = TRUE;
    }

    drvRet = gponCtl_configGemPort(&gemCfg);
    if (drvRet != 0)
    {
        ret = gponcDrvErrcodeConvert(drvRet);
    }

    if ((ret != BCMRET_SUCCESS) && (ret != BCMRET_OBJECT_ALREADY_EXISTS))
    {
        omciLog_error("gponCtl_configGemPort() failed, GEM portId=%u.",
          palGemCfgP->portId);
    }

    return ret;
}

#else /* ENABLE_OMCI_MIB_PERSIST */

static BcmRet gpon_cfgGem(OwPalGemPortCfg *palGemCfgP, UINT16 *gemPortIndexP)
{
    BCM_Ploam_CfgGemPortInfo gemCfg = {0};
    BcmRet ret = BCMRET_SUCCESS;
    int drvRet = 0;

    /* Explicit index allocation managed by OMCISDK. */
    UINT16 allocatedIdx = 0;

    ret = owpal_gemIdx_allocIndex(&allocatedIdx);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("Failed to allocate GEM index, ret=%u", ret);
        return ret;
    }

    gemCfg.gemPortIndex = allocatedIdx;
    gemCfg.gemPortID = palGemCfgP->portId;
    gemCfg.encRing = palGemCfgP->encRing;
    gemCfg.isMcast = palGemCfgP->isMcast;
    if (palGemCfgP->dir != OMCI_FLOW_DOWNSTREAM)
    {
        gemCfg.allocID = palGemCfgP->allocId;
        gemCfg.isDsOnly = FALSE;
    }
    else
    {
        gemCfg.allocID = BCM_PLOAM_ALLOC_ID_UNASSIGNED;
        gemCfg.isDsOnly = TRUE;
    }

    drvRet = gponCtl_configGemPort(&gemCfg);
    if (drvRet != 0)
    {
        ret = gponcDrvErrcodeConvert(drvRet);
        /* Free the allocated index on failure. */
        owpal_gemIdx_freeIndex(allocatedIdx);
    }
    else
    {
        /* Return the allocated index to caller. */
        *gemPortIndexP = allocatedIdx;
    }

    if ((ret != BCMRET_SUCCESS) && (ret != BCMRET_OBJECT_ALREADY_EXISTS))
    {
        omciLog_error("gponCtl_configGemPort() failed, GEM portId=%u.",
          palGemCfgP->portId);
    }

    return ret;
}

#endif /* ENABLE_OMCI_MIB_PERSIST */

/*****************************************************************************
*  FUNCTION:  gpon_decfgGem
*  PURPOSE:   De-configure given GEM port.
*  PARAMETERS:
*      index - GEM port index in driver.
*      portId - GEM port id value.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet gpon_decfgGem(UINT32 index, UINT32 portId)
{
    BCM_Ploam_DecfgGemPortInfo info = {0};
    BcmRet ret = BCMRET_SUCCESS;
    int drvRet = 0;

    info.gemPortIndex = index;
    info.gemPortID = portId;
    drvRet = gponCtl_deconfigGemPort(&info);
    if (drvRet != 0)
    {
        ret = gponcDrvErrcodeConvert(drvRet);
    }

    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("gponCtl_deconfigGemPort() failed, "
          "GEM index=%u, portId=%u, ret=%u",
          index, portId, ret);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  getPonMacInitState
*  PURPOSE:   Get PON MAC driver init state from scratch pad.
*  PARAMETERS:
*      None.
*  RETURNS:
*      Initial (O1) or Emergency stop (O7).
*  NOTES:
*      None.
*****************************************************************************/
static UINT32 getPonMacInitState(void)
{
    SINT32 rv = 0;
    char buf[SP_LINK_STATE_BUFFER_SIZE + 1] = {0};
    UINT32 initMacState;

    /* Read initial state from Scratch-Pad. */
    rv = cmsPsp_get("linkState", buf, SP_LINK_STATE_BUFFER_SIZE);

    /* The kernel will either return the number of bytes read,
     * or if a user provided buffer was not big enough,
     * a negative number indicating the number of bytes needed.
     */
    if (rv < 0)
    {
        omciLog_error("Load initial state from SP failed."
          "Provided buffer was not big enough, number of bytes needed: %d).",
          rv);
    }
    else
    {
        omciLog_debug("Load initial state from SP succeed, number of bytes "
          "read: %d).", rv);
    }

    /* In case this is the first board initialisation - previous link state
     * is empty.
     */
    if (buf[0] == '\0')
    {
        (void)memcpy_s(&buf, sizeof(buf), "standby", strlen("standby"));
        (void)cmsPsp_set("linkState", &buf, SP_LINK_STATE_BUFFER_SIZE);
    }

    initMacState = memcmp(&buf, "stop   ", SP_LINK_STATE_BUFFER_SIZE) == 0 ?
      BCM_PLOAM_OSTATE_EMERGENCY_STOP_O7 : BCM_PLOAM_OSTATE_INITIAL_O1;
    return initMacState;
}

/*****************************************************************************
*  FUNCTION:  gpon_setTcontState
*  PURPOSE:   Set T-CONT state.
*  PARAMETERS:
*      tcontIdx - RDPA T-CONT index.
*      state - enable/disable.
*  RETURNS:
*      0 if success, non-zero otherwise.
*  NOTES:
*      None.
*****************************************************************************/
static int gpon_setTcontState(UINT16 tcontIdx, UBOOL8 state)
{
    bdmf_object_handle tcontObj = 0;
    int rc = 0;

    rc = rdpa_tcont_get((bdmf_number)tcontIdx, &tcontObj);
    rc = (rc != 0) ? rc : rdpa_tcont_enable_set(tcontObj,
      (bdmf_boolean)state);

    if (tcontObj)
    {
        bdmf_put(tcontObj);
    }

    return rc;
}

/*****************************************************************************
*  FUNCTION:  owpal_gpon_initModule
*  PURPOSE:   PAL GPON module initialization.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owpal_gpon_initModule(void)
{
    palGponTrace("\n");
#ifdef ENABLE_OMCI_MIB_PERSIST
    owpal_gemIdx_initPool();
#endif /* ENABLE_OMCI_MIB_PERSIST */
}

/*****************************************************************************
*  FUNCTION:  owpal_gpon_reset
*  PURPOSE:   Additional actions when OMCI is restored to default.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      In most cases, the underlying configurations are removed/restored
*      by the OMCI CRUD handlers. Only handle exceptions here.
*****************************************************************************/
void owpal_gpon_reset(void)
{
    palGponTrace("\n");
#ifdef ENABLE_OMCI_MIB_PERSIST
    owpal_gemIdx_initPool();
#endif /* ENABLE_OMCI_MIB_PERSIST */
}

/*****************************************************************************
*  FUNCTION:  owpal_gpon_exit
*  PURPOSE:   Additional actions when the OMCI process exits.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      In most cases, the underlying configurations are removed/restored
*      by the OMCI CRUD handlers. Only handle exceptions here.
*****************************************************************************/
void owpal_gpon_exit(void)
{
    palGponTrace("\n");
}

/*****************************************************************************
*  FUNCTION:  owpal_gpon_configTcont
*  PURPOSE:   Configure T-CONT at TC layer.
*  PARAMETERS:
*      tcontIdx - T-CONT index.
*      allocId - T-CONT alloc-id.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_gpon_configTcont(UINT16 tcontIdx, UINT16 allocId)
{
    BCM_Ploam_TcontAllocIdInfo tcontInfo = {0};
    BcmRet ret = BCMRET_SUCCESS;
    int drvRet = 0;

    tcontInfo.tcontIdx = tcontIdx;
    /* Clear the earlier configured Alloc-ID on this index. */
    tcontInfo.allocID = BCM_PLOAM_ALLOC_ID_UNASSIGNED;
    gponCtl_configTcontAllocId(&tcontInfo);

    /* Now set the new Alloc-ID. */
    tcontInfo.allocID = allocId;
    drvRet = gponCtl_configTcontAllocId(&tcontInfo);
    if (drvRet != 0)
    {
        ret = gponcDrvErrcodeConvert(drvRet);
    }

    palGponTrace("index=%u, allocId=%u, ret=%u\n",
      tcontIdx, allocId, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_gpon_deconfigTcont
*  PURPOSE:   De-configure T-CONT at TC layer.
*  PARAMETERS:
*      tcontIdx - T-CONT index.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      Deleting T-CONT also deletes its PQs in HW.
*****************************************************************************/
BcmRet owpal_gpon_deconfigTcont(UINT16 tcontIdx)
{
    BCM_Ploam_TcontAllocIdInfo tcontInfo = {0};
    BcmRet ret = BCMRET_SUCCESS;
    int drvRet = 0;

    tcontInfo.tcontIdx = tcontIdx;
    drvRet = gponCtl_deconfigTcontAllocId(&tcontInfo);
    if (drvRet != 0)
    {
        ret = gponcDrvErrcodeConvert(drvRet);
    }

    palGponTrace("index=%u, ret=%u\n", tcontIdx, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_gpon_deleteTcont
*  PURPOSE:   Delete T-CONT object at TC layer.
*  PARAMETERS:
*      tcontIdx - T-CONT index.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_gpon_deleteTcont(UINT16 tcontIdx)
{
    BCM_Ploam_TcontAllocIdInfo tcontInfo = {0};
    BcmRet ret = BCMRET_SUCCESS;
    int drvRet = 0;

    tcontInfo.tcontIdx = tcontIdx;
    drvRet = gponCtl_deleteTcont(&tcontInfo);
    if (drvRet != 0)
    {
        ret = gponcDrvErrcodeConvert(drvRet);
    }

    palGponTrace("index=%u, ret=%u\n", tcontIdx, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_gpon_deleteTcontConf
*  PURPOSE:   Delete T-CONT configuration at TC layer.
*  PARAMETERS:
*      tcontIdx - T-CONT index.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_gpon_deleteTcontConf(UINT16 tcontIdx)
{
    BCM_Ploam_TcontAllocIdInfo tcontInfo = {0};
    BcmRet ret = BCMRET_SUCCESS;
    int drvRet = 0;

    tcontInfo.tcontIdx = tcontIdx;
    drvRet = gponCtl_deleteTcontConf(&tcontInfo);
    if (drvRet != 0)
    {
        ret = gponcDrvErrcodeConvert(drvRet);
    }

    palGponTrace("index=%u, ret=%u\n", tcontIdx, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_gpon_decfgGemPort
*  PURPOSE:   De-config GEM port at TC layer.
*  PARAMETERS:
*      portId - GEM port id value.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_gpon_decfgGemPort(UINT32 portId)
{
    OwPalGemPortInfo palGemInfo = {0};
    BcmRet ret = BCMRET_SUCCESS;

    /* Find whether the GEM port has been configured in driver. */
    initGemInfo(palGemInfo, BCM_PLOAM_GEM_PORT_IDX_UNASSIGNED, portId);
    ret = gpon_getGemIdInfo(&palGemInfo);

    /* Disable GEM port. */
    ret = (ret != BCMRET_SUCCESS) ? ret :
      gpon_cfgGemMode(palGemInfo.index, palGemInfo.portId, FALSE);

    /* De-configure GEM port. */
    ret = (ret != BCMRET_SUCCESS) ? ret :
      gpon_decfgGem(palGemInfo.index, palGemInfo.portId);

#ifdef ENABLE_OMCI_MIB_PERSIST
    /* Free the GEM port index if it was retrieved. */
    if (palGemInfo.index != BCM_PLOAM_GEM_PORT_IDX_UNASSIGNED)
    {
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("Deconfiguring GEM portId=%u failed (ret=%u), "
              "freeing PAL GEM index %u from pool anyway",
              portId, ret, palGemInfo.index);
        }
        owpal_gemIdx_freeIndex(palGemInfo.index);
    }
#endif /* ENABLE_OMCI_MIB_PERSIST */

    palGponTrace("portId=%u, index=%u, ret=%u\n",
      portId, palGemInfo.index, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_gpon_configGemPort
*  PURPOSE:   GEM port configuration handler.
*  PARAMETERS:
*      palGemCfgP - pointer to GEM port config data.
*      palGemInfoP - pointer to GEM port info for hardware configuration.
*      dupFlagP - whether the GEM port has been already configured at HW.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      The GEM port is disabled after the call, it is enabled later by user.
*****************************************************************************/
BcmRet owpal_gpon_configGemPort(OwPalGemPortCfg *palGemCfgP,
  OwPalGemPortInfo *palGemInfoP, UBOOL8 *dupFlagP)
{
    OwPalGemPortInfo palGemInfo = {0};
    BcmRet ret = BCMRET_SUCCESS;
    BcmRet retGet = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc(((palGemCfgP == NULL) || (palGemInfoP == NULL) ||
      (dupFlagP == NULL)), "Invalid input", BCMRET_INVALID_ARGUMENTS);

    *dupFlagP = FALSE;

    initGemInfo(palGemInfo, BCM_PLOAM_GEM_PORT_IDX_UNASSIGNED,
      palGemCfgP->portId);

    ret = gpon_cfgGem(palGemCfgP, &(palGemInfo.index));
    if ((ret == BCMRET_SUCCESS) || (ret == BCMRET_OBJECT_ALREADY_EXISTS))
    {
        /*
         * Read back GEM configuration from the driver to get updated
         * encryptionState.
         */
        retGet = gpon_getGemIdInfo(&palGemInfo);
        if (retGet == BCMRET_SUCCESS)
        {
            memcpy(palGemInfoP, &palGemInfo, sizeof(palGemInfo));
        }
        else
        {
            omciLog_error("gponCtl_getGemPort() failed, portId=%u, ret=%u",
              palGemCfgP->portId, retGet);
        }
    }

    if (ret == BCMRET_OBJECT_ALREADY_EXISTS)
    {
        /* Disable GEM port. */
        ret = gpon_cfgGemMode(palGemInfo.index, palGemCfgP->portId, FALSE);
        if (ret == BCMRET_SUCCESS)
        {
            *dupFlagP = TRUE;
        }
    }

    palGponTrace("cfg(portId=%u, allocId=%u, dir=%d, isMcast=%d, encRing=%d),"
      " result(idx=%u, dupFlag=%d), ret=%u\n",
      palGemCfgP->portId, palGemCfgP->allocId, palGemCfgP->dir,
      palGemCfgP->isMcast, palGemCfgP->encRing,
      palGemInfo.index, *dupFlagP, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_gpon_setSfSdThr
*  PURPOSE:   Set sf/sd thresholds.
*  PARAMETERS:
*      sfsdThrP - pointer to sf/sd thresholds.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_gpon_setSfSdThr(OwPalSfSdCfg *sfsdThrP)
{
    BCM_Ploam_SFSDthresholdInfo sfSdInfo = {0};
    BcmRet ret = BCMRET_SUCCESS;
    int drvRet = 0;

    retOnCondLogErrMsgRc((sfsdThrP == NULL), "sfsdThrP is NULL",
      BCMRET_INVALID_ARGUMENTS);

    sfSdInfo.sf_exp = sfsdThrP->sfThr;
    sfSdInfo.sd_exp = sfsdThrP->sdThr;
    if ((drvRet = gponCtl_setSFSDThreshold(&sfSdInfo)) != 0)
    {
        omciLog_error("Set SF/SD failed params. drvRet=%d",
          drvRet);
        ret = gponcDrvErrcodeConvert(drvRet);
    }

    palGponTrace("sf=%d, sf=%d, ret=%u\n",
      sfsdThrP->sfThr, sfsdThrP->sdThr, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_gpon_getDbaSrInd
*  PURPOSE:   Get SR indication.
*  PARAMETERS:
*      srIndP - pointer to SR indication.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_gpon_getDbaSrInd(UBOOL8 *srIndP)
{
    BCM_Ploam_SRIndInfo srInd = {0};
    BcmRet ret = BCMRET_SUCCESS;
    int drvRet = 0;

    retOnCondLogErrMsgRc((srIndP == NULL), "srIndP is NULL",
      BCMRET_INVALID_ARGUMENTS);

    drvRet = gponCtl_getSRIndication(&srInd);
    if (!drvRet)
    {
        *srIndP = srInd.srIndication;
    }
    else
    {
        ret = gponcDrvErrcodeConvert(drvRet);
    }

    palGponTrace("srInd=%d, ret=%u\n",
      *srIndP, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_gpon_setTcontAdminState
*  PURPOSE:   Un-block/block given T-CONT traffic.
*  PARAMETERS:
*      tcontIdx - 0-based T-CONT index.
*      enable - TRUE: unblock, FALSE: block.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_gpon_setTcontAdminState(UINT16 tcontIdx, UBOOL8 enable)
{
    BcmRet ret = BCMRET_SUCCESS;

    if (gpon_setTcontState(tcontIdx2Rdpa(tcontIdx), enable) != 0)
    {
        omciLog_error("setTcontState() failed, tcontIdx=%u, enable=%d",
          tcontIdx, enable);
        ret = BCMRET_INTERNAL_ERROR;
    }

    palGponTrace("tcontIdx=%u, enable=%d, ret=%u\n", tcontIdx, enable, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_gpon_setGemPortAdminState
*  PURPOSE:   Un-block/block given GEM port traffic.
*  PARAMETERS:
*      portId - GEM port id value.
*      enable - TRUE: unblock GEM port traffic; FALSE: block GEM port traffic.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_gpon_setGemPortAdminState(UINT32 portId, UBOOL8 enable)
{
    BcmRet ret = BCMRET_SUCCESS;

    ret = gpon_cfgGemMode(BCM_PLOAM_GEM_PORT_IDX_UNASSIGNED, portId, enable);

    palGponTrace("portId=%u, enable=%d, ret=%u\n", portId, enable, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_gpon_getGemPortInfo
*  PURPOSE:   Get GEM port index and other information from driver.
*  PARAMETERS:
*      palGemInfoP - GEM port info from driver.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_gpon_getGemPortInfo(OwPalGemPortInfo *palGemInfoP)
{
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc((palGemInfoP == NULL), "palGemInfoP is NULL",
      BCMRET_INVALID_ARGUMENTS);

    ret = gpon_getGemIdInfo(palGemInfoP);

    palGponTrace("portId=%u, ret=%u\n", palGemInfoP->portId, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_gpon_reconfigMcastGemPort
*  PURPOSE:   Reconfigure the multicast GEM port.
*  PARAMETERS:
*      portId - GEM port id value.
*      encryptionKeyRing - GEM port encryption key ring.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      There are three types of GEM ports: bi-directional unicast GEM,
*      downstream only multicast GEM, and downstream only incidental broadcast
*      GEM.
*      The difference between the latter two is that the multicast GEM is link
*      with a multicast GEM IWTP ME instance. The linkage information is not
*      available when the GEM port network CTP ME instance is created.
*      In order to pass the isMcast flag to the GPON driver, needs to
*      reconfigure the multicast GEM when a multicast GEM IWTP ME instance is
*      created.
*****************************************************************************/
#ifndef ENABLE_OMCI_MIB_PERSIST

BcmRet owpal_gpon_reconfigMcastGemPort(UINT32 portId, UINT8 encryptionKeyRing)
{
    OwPalGemPortCfg palGemCfg = {0};
    OwPalGemPortInfo palGemInfo = {0};
    OwPalGemPortInfo newGemInfo = {0};
    BcmRet ret = BCMRET_SUCCESS;

    /* Find whether the GEM port has been configured in driver. */
    initGemInfo(palGemInfo, BCM_PLOAM_GEM_PORT_IDX_UNASSIGNED, portId);
    ret = gpon_getGemIdInfo(&palGemInfo);
    if ((ret == BCMRET_SUCCESS) && (portId != palGemInfo.portId))
    {
        omciLog_error("Unmatched GEM port ID, user %u, driver %u.",
          portId, palGemInfo.portId);
        ret = BCMRET_INTERNAL_ERROR;
    }

    /* Disable GEM port. */
    ret = (ret != BCMRET_SUCCESS) ? ret :
      gpon_cfgGemMode(palGemInfo.index, palGemInfo.portId, FALSE);

    /* De-configure GEM port. */
    ret = (ret != BCMRET_SUCCESS) ? ret :
      gpon_decfgGem(palGemInfo.index, palGemInfo.portId);

    /* Re-configure gemPort. */
    palGemCfg.portId = portId;
    palGemCfg.allocId = BCM_PLOAM_ALLOC_ID_UNASSIGNED;
    palGemCfg.dir = OMCI_FLOW_DOWNSTREAM;
    palGemCfg.isMcast = TRUE;
    palGemCfg.encRing = encryptionKeyRing;

    ret = (ret != BCMRET_SUCCESS) ? ret :
      gpon_cfgGem(&palGemCfg, &(newGemInfo.index));

    /* Enable GEM port. */
    ret = (ret != BCMRET_SUCCESS) ? ret :
      gpon_cfgGemMode(palGemInfo.index, palGemInfo.portId, TRUE);
    if (ret == BCMRET_SUCCESS)
    {
        initGemInfo(newGemInfo, BCM_PLOAM_GEM_PORT_IDX_UNASSIGNED, portId);

        /* Get gemPort info from driver again. */
        ret = gpon_getGemIdInfo(&newGemInfo);
        if ((ret == BCMRET_SUCCESS) && (newGemInfo.portId != palGemInfo.portId))
        {
            omciLog_error("Unmatched GEM port ID, user %d, driver %d.",
              palGemInfo.portId, newGemInfo.portId);
            ret = BCMRET_INTERNAL_ERROR;
        }

        /* Set multicast GEM port index on gpondef interface. */
        ethswctl_gpon_mcast_gem_set(newGemInfo.index);
    }

    palGponTrace("portId=%u, encryptionKeyRing=%u, ret=%u\n",
      portId, encryptionKeyRing, ret);

    return ret;
}

#else /* ENABLE_OMCI_MIB_PERSIST */

BcmRet owpal_gpon_reconfigMcastGemPort(UINT32 portId, UINT8 encryptionKeyRing)
{
    OwPalGemPortCfg palGemCfg = {0};
    OwPalGemPortInfo palGemInfo = {0};
    UINT16 savedGemIdx = 0;
    BcmRet ret = BCMRET_SUCCESS;

    /* Find whether the GEM port has been configured in driver. */
    initGemInfo(palGemInfo, BCM_PLOAM_GEM_PORT_IDX_UNASSIGNED, portId);
    ret = gpon_getGemIdInfo(&palGemInfo);
    if ((ret == BCMRET_SUCCESS) && (portId != palGemInfo.portId))
    {
        omciLog_error("Unmatched GEM port ID, user %u, driver %u.",
          portId, palGemInfo.portId);
        ret = BCMRET_INTERNAL_ERROR;
    }

    /* Save the current GEM index - will reuse it for reconfiguration. */
    savedGemIdx = palGemInfo.index;

    /* Disable GEM port. */
    ret = (ret != BCMRET_SUCCESS) ? ret :
      gpon_cfgGemMode(palGemInfo.index, palGemInfo.portId, FALSE);

    /* De-configure GEM port. */
    ret = (ret != BCMRET_SUCCESS) ? ret :
      gpon_decfgGem(palGemInfo.index, palGemInfo.portId);

    /*
     * NOTE: We do NOT free the GEM port index here. This is a reconfiguration
     * of an existing GEM port, not a new allocation. We will reuse the same
     * index to avoid unnecessary pool operations and potential allocation
     * failures if the pool is near exhaustion.
     */

    /* Re-configure gemPort with new settings using the SAME index. */
    palGemCfg.portId = portId;
    palGemCfg.allocId = BCM_PLOAM_ALLOC_ID_UNASSIGNED;
    palGemCfg.dir = OMCI_FLOW_DOWNSTREAM;
    palGemCfg.isMcast = TRUE;
    palGemCfg.encRing = encryptionKeyRing;

    /*
     * Directly configure with saved index instead of calling gpon_cfgGem()
     * which would allocate a new index.
     */
    if (ret == BCMRET_SUCCESS)
    {
        BCM_Ploam_CfgGemPortInfo gemCfg = {0};
        int drvRet = 0;

        /* Reuse saved index (pool-managed). */
        gemCfg.gemPortIndex = savedGemIdx;
        gemCfg.gemPortID = palGemCfg.portId;
        gemCfg.encRing = palGemCfg.encRing;
        gemCfg.isMcast = palGemCfg.isMcast;
        gemCfg.allocID = BCM_PLOAM_ALLOC_ID_UNASSIGNED;
        gemCfg.isDsOnly = TRUE;

        drvRet = gponCtl_configGemPort(&gemCfg);
        if (drvRet != 0)
        {
            ret = gponcDrvErrcodeConvert(drvRet);
            omciLog_error("gponCtl_configGemPort() failed during reconfig, "
              "GEM portId=%u, reuseIdx=%u", palGemCfg.portId, savedGemIdx);
            owpal_gemIdx_freeIndex(savedGemIdx);
        }
    }

    /* Enable GEM port with the reused index. */
    ret = (ret != BCMRET_SUCCESS) ? ret :
      gpon_cfgGemMode(savedGemIdx, portId, TRUE);
    if (ret == BCMRET_SUCCESS)
    {
        initGemInfo(palGemInfo, savedGemIdx, portId);

        /* Get gemPort info from driver again. */
        ret = gpon_getGemIdInfo(&palGemInfo);
        if ((ret == BCMRET_SUCCESS) && (palGemInfo.portId != portId))
        {
            omciLog_error("Unmatched GEM port ID, user %u, driver %u.",
              portId, palGemInfo.portId);
            ret = BCMRET_INTERNAL_ERROR;
        }

        /* Set multicast GEM port index on gpondef interface. */
        ethswctl_gpon_mcast_gem_set(palGemInfo.index);
    }

    palGponTrace("portId=%u, encryptionKeyRing=%u, reuseIdx=%u, ret=%u\n",
      portId, encryptionKeyRing, savedGemIdx, ret);

    return ret;
}

#endif /* ENABLE_OMCI_MIB_PERSIST */

/*****************************************************************************
*  FUNCTION:  owpal_gpon_getOnuId
*  PURPOSE:   Get the GPON ONU ID.
*  PARAMETERS:
*      onuIdP - pointer to the ONU ID.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_gpon_getOnuId(UINT16 *onuIdP)
{
    BCM_Ploam_GetOnuIdInfo onuIdInfo = {0};
    int drvRet = 0;
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc((onuIdP == NULL), "Invalid input",
      BCMRET_INVALID_ARGUMENTS);

    if ((drvRet = gponCtl_getOnuId(&onuIdInfo)) != 0)
    {
        omciLog_error("gponCtl_getOnuId() failed, drvRet=%d", drvRet);
        ret = gponcDrvErrcodeConvert(drvRet);
    }
    else
    {
        *onuIdP = onuIdInfo.onuId;
    }

    palGponTrace("onuId=%u, ret=%u\n", *onuIdP, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_gpon_getOnuOperState
*  PURPOSE:   Get the ONU activation cycle state.
*  PARAMETERS:
*      stateP - pointer to the ONU state.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_gpon_getOnuOperState(UINT8 *stateP)
{
    BCM_Ploam_StateInfo stateInfo = {0};
    int drvRet = 0;
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc((stateP == NULL), "Invalid input",
      BCMRET_INVALID_ARGUMENTS);

    if ((drvRet = gponCtl_getControlStates(&stateInfo)) != 0)
    {
        omciLog_error("gponCtl_getControlStates() failed, drvRet=%d", drvRet);
        ret = gponcDrvErrcodeConvert(drvRet);
    }
    else
    {
        *stateP = stateInfo.operState;
    }

    palGponTrace("onuState=%u, ret=%u\n", *stateP, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_gpon_getSerialNum
*  PURPOSE:   Get the ONU serial number.
*  PARAMETERS:
*      serialNumP - pointer to the ONU serial number.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_gpon_getSerialNum(OmciOnuSerialNum *serialNumP)
{
    BCM_Ploam_SerialPasswdInfo info = {0};
    int drvRet = 0;
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc((serialNumP == NULL), "Invalid input",
      BCMRET_INVALID_ARGUMENTS);

    if ((drvRet = gponCtl_getSerialPasswd(&info)) != 0)
    {
        omciLog_error("gponCtl_getSerialPasswd() failed, drvRet=%d", drvRet);
        ret = gponcDrvErrcodeConvert(drvRet);
    }
    else
    {
        memcpy(&(serialNumP->serialNum), &(info.serialNumber),
          OMCI_SERIAL_NUM_LEN);
    }

    palGponTrace("ret=%u\n", ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_gpon_setMcastEncryptionKeys
*  PURPOSE:   Set the multicast encryption keys.
*  PARAMETERS:
*      keyDataP - pointer to the encryption key data.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_gpon_setMcastEncryptionKeys(OwPalMcastEncryptKeys *keyDataP)
{
    BCM_Ploam_McastEncryptionKeysInfo info = {0};
    int drvRet = 0;
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc((keyDataP == NULL), "Invalid input",
      BCMRET_INVALID_ARGUMENTS);

    memcpy(&(info.key), &(keyDataP->key), OWPAL_GPON_ENCRYPTION_KEY_SIZE);
    info.key_idx = keyDataP->keyIdx;
    info.is_encrypted = keyDataP->isEncrypted;
    if ((drvRet = gponCtl_setMcastEncryptionKeys(&info)) != 0)
    {
        omciLog_error("gponCtl_setMcastEncryptionKeys() failed, drvRet=%d",
          drvRet);
        ret = gponcDrvErrcodeConvert(drvRet);
    }

    palGponTrace("keyIdx=%u, isEncrypted=%d, ret=%u\n",
      keyDataP->keyIdx, keyDataP->isEncrypted, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_gpon_setMasterSessionKey
*  PURPOSE:   Set MSK.
*  PARAMETERS:
*      keyDataP - pointer to the MSK data.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_gpon_setMasterSessionKey(OwPalGponOmciCtrlMsk *keyDataP)
{
    BCM_PLoam_OmciCtrlMsk ctrlMsk = {0};
    int drvRet = 0;
    BcmRet ret = BCMRET_SUCCESS;

    ctrlMsk.isValid = keyDataP->isValid;
    memcpy(ctrlMsk.msk, keyDataP->msk, OWPAL_GPON_ENCRYPTION_KEY_SIZE);

    if ((drvRet = gponCtl_setOmciCtrlMasterSessionKey(&ctrlMsk)) != 0)
    {
        omciLog_error("gponCtl_setOmciCtrlMasterSessionKey() failed, "
          "drvRet=%u", drvRet);
        ret = gponcDrvErrcodeConvert(drvRet);
    }

    palGponTrace("ret=%u\n", ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_gpon_getPowerMgmtParams
*  PURPOSE:   Get the ONU power management parameters.
*  PARAMETERS:
*      paramP - pointer to the power management parameters.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_gpon_getPowerMgmtParams(OwPalGponPowerMgmtParams *paramP)
{
    BCM_Ploam_PowerManagementParams info = {0};
    int drvRet = 0;
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc((paramP == NULL), "Invalid input",
      BCMRET_INVALID_ARGUMENTS);

    if ((drvRet = gponCtl_getPowerManagementParams(&info)) != 0)
    {
        omciLog_error("gponCtl_getPowerManagementParams() failed, "
          "drvRet=%u", drvRet);
        ret = gponcDrvErrcodeConvert(drvRet);
    }
    else
    {
        paramP->powerReductionMgmtCapability = info.mode_cap;
        paramP->powerReductionMgmtMode = info.mode_conf;
        paramP->itransinit = info.itransinit;
        paramP->itxinit = info.itxinit;
        paramP->maxSleepInterval = info.ilowpower;
        paramP->maxReceiverOffInterval = info.irxoff;
        paramP->minAwareInterval = info.iaware;
        paramP->minActiveHeldInterval = info.ihold;
        paramP->maxiSleepIntervalDoze = info.ilowpower_doze;
        paramP->maxiSleepIntervalCyclicSleep = info.ilowpower_wsleep;
    }

    palGponTrace("ret=%u\n", ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_gpon_setPowerMgmtParams
*  PURPOSE:   Set the ONU power management parameters.
*  PARAMETERS:
*      paramP - pointer to the power management parameters.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_gpon_setPowerMgmtParams(OwPalGponPowerMgmtParams *paramP)
{
    BCM_Ploam_PowerManagementParams info = {0};
    int drvRet = 0;
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc((paramP == NULL), "Invalid input",
      BCMRET_INVALID_ARGUMENTS);

    info.mode_cap         = paramP->powerReductionMgmtCapability;
    info.mode_conf        = paramP->powerReductionMgmtMode;
    info.ilowpower        = paramP->maxSleepInterval;
    info.itransinit       = paramP->itransinit;
    info.itxinit          = paramP->itxinit;
    info.irxoff           = paramP->maxReceiverOffInterval;
    info.iaware           = paramP->minAwareInterval;
    info.ihold            = paramP->minActiveHeldInterval;
    info.ilowpower_doze   = paramP->maxiSleepIntervalDoze;
    info.ilowpower_wsleep = paramP->maxiSleepIntervalCyclicSleep;

    if ((drvRet = gponCtl_setPowerManagementParams(&info)) != 0)
    {
        omciLog_error("gponCtl_setPowerManagementParams() failed, "
          "drvRet=%u", drvRet);
        ret = gponcDrvErrcodeConvert(drvRet);
    }

    palGponTrace("ret=%u\n", ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_gpon_setTodInfo
*  PURPOSE:   Set the ONU time of day parameters.
*  PARAMETERS:
*      paramP - pointer to the time of day parameters.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_gpon_setTodInfo(OmciGponTimeOfDay *paramP)
{
    BCM_Ploam_TimeOfDayInfo info = {0};
    int drvRet = 0;
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc((paramP == NULL), "Invalid input",
      BCMRET_INVALID_ARGUMENTS);

    info.superframe = paramP->superframe;
    info.tStampN.secondsMSB = paramP->tStampN.secondsMSB;
    info.tStampN.secondsLSB = paramP->tStampN.secondsLSB;
    info.tStampN.nanoSeconds = paramP->tStampN.nanoSeconds;
    info.pulseWidth = 10;
    info.enable = TRUE;
    info.enableUsrEvent = TRUE;

    if ((drvRet = gponCtl_setTodInfo(&info)) != 0)
    {
        omciLog_error("gponCtl_setTodInfo() failed, drvRet=%u", drvRet);
        ret = gponcDrvErrcodeConvert(drvRet);
    }

    palGponTrace("ret=%u\n", ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_gpon_start
*  PURPOSE:   Actions to start the GPON driver.
*  PARAMETERS:
*      paramP - pointer to the XPON configuration parameters.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
void owpal_gpon_start(OmciXponCfgParams *paramP)
{
    BCM_Ploam_SerialPasswdInfo passwordInfo = {0};
    int drvRet = 0;

    if (paramP == NULL)
    {
        omciLog_error("Invalid input, paramP is NULL");
        return;
    }

    omciLog_debug("onuEnable=%d, aniEnable=%d, ploamPwdLen=%u",
      paramP->onuEnable, paramP->aniEnable, paramP->ploamPwdLen);

    /* Set PLOAM password if it is available. */

    if (paramP->ploamPwdLen != 0)
    {
        /* Read and keep the serial number. */
        drvRet = gponCtl_getSerialPasswd(&passwordInfo);
        if (drvRet == 0)
        {
            /* Clear the password field before copy. */
            memset(&(passwordInfo.password), 0, sizeof(passwordInfo.password));
            (void)memcpy_s(&(passwordInfo.password),
              sizeof(passwordInfo.password),
              paramP->ploamPwd, paramP->ploamPwdLen);
        }

        drvRet = (drvRet != 0) ? drvRet :
          gponCtl_setSerialPasswd(&passwordInfo);
        if (drvRet != 0)
        {
            omciLog_error("gponCtl_setSerialPasswd failed, "
              "drvRet=%d", drvRet);
        }
    }

    if ((paramP->onuEnable == TRUE) && (paramP->aniEnable == TRUE))
    {
        BCM_Ploam_StartInfo startInfo = {0};

        /* Start xPON driver. */
        startInfo.initOperState = getPonMacInitState();
        drvRet = gponCtl_startAdminState(&startInfo);
        if (drvRet != 0)
        {
            omciLog_error("gponCtl_startAdminState() failed, "
              "drvRet=%d", drvRet);
        }
    }
    else
    {
        BCM_Ploam_StopInfo stopInfo = {0};

        /* Stop xPON driver. */
        stopInfo.sendDyingGasp = 0;
        drvRet = gponCtl_stopAdminState(&stopInfo);
        if (drvRet != 0)
        {
            omciLog_error("gponCtl_stopAdminState() failed, "
              "drvRet=%d", drvRet);
        }
    }
}

/*****************************************************************************
*  FUNCTION:  _owpal_updateGpon
*  PURPOSE:   OMCI PAL update operations.
*  PARAMETERS:
*      updateType - update type.
*      rcIdP - pointer to resource id.
*      paramsP - pointer to update parameters.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet _owpal_updateGpon(eOwPalUpdateGponType updateType,
  OwPalResourceId *rcIdP, OwPalUpdateGponParams *paramsP)
{
    BcmRet ret = BCMRET_SUCCESS;
    OMCIPAL_PERF_START();

    switch (updateType)
    {
        case OWPAL_UPDTGPON_SFSDTHR:
        {
            retOnInvalidArg(paramsP);
            ret = owpal_gpon_setSfSdThr(&(paramsP->sfsdCfg));
            break;
        }
        case OWPAL_UPDTGPON_TCONTCFG:
        {
            retOnInvalidArg(rcIdP);
            retOnInvalidArg(paramsP);
            ret = owpal_gpon_configTcont(rcIdP->ani.rcId,
              paramsP->tcontCfg.allocId);
            break;
        }
        case OWPAL_UPDTGPON_TCONTDECFG:
        {
            retOnInvalidArg(rcIdP);
            ret = owpal_gpon_deconfigTcont(rcIdP->ani.rcId);
            break;
        }
        case OWPAL_UPDTGPON_TCONTDELETE:
        {
            retOnInvalidArg(rcIdP);
            ret = owpal_gpon_deleteTcont(rcIdP->ani.rcId);
            break;
        }
        case OWPAL_UPDTGPON_TCONTDELETECONF:
        {
            retOnInvalidArg(rcIdP);
            ret = owpal_gpon_deleteTcontConf(rcIdP->ani.rcId);
            break;
        }
        case OWPAL_UPDTGPON_TCONTADMINMODE:
        {
            retOnInvalidArg(rcIdP);
            retOnInvalidArg(paramsP);
            ret = owpal_gpon_setTcontAdminState(rcIdP->ani.rcId,
              paramsP->adminMode);
            break;
        }
        case OWPAL_UPDTGPON_GEMADMINMODE:
        {
            retOnInvalidArg(rcIdP);
            retOnInvalidArg(paramsP);
            ret = owpal_gpon_setGemPortAdminState(rcIdP->ani.rcId,
              paramsP->adminMode);
            break;
        }
        case OWPAL_UPDTGPON_GEMCFG:
        {
            retOnInvalidArg(rcIdP);
            retOnInvalidArg(paramsP);
            ret = owpal_gpon_configGemPort(
              &(paramsP->gemCfg.cfg),
              &(paramsP->gemCfg.info),
              &(paramsP->gemCfg.dupFlag));
            break;
        }
        case OWPAL_UPDTGPON_GEMDECFG:
        {
            retOnInvalidArg(rcIdP);
            ret = owpal_gpon_decfgGemPort(rcIdP->ani.rcId);
            break;
        }
        case OWPAL_UPDTGPON_MCASTGEMRECFG:
        {
            retOnInvalidArg(rcIdP);
            retOnInvalidArg(paramsP);
            ret = owpal_gpon_reconfigMcastGemPort(rcIdP->ani.rcId,
              paramsP->encryptionKeyRing);
            break;
        }
        case OWPAL_UPDTGPON_MCASTENCRYPTKEY:
        {
            retOnInvalidArg(paramsP);
            ret = owpal_gpon_setMcastEncryptionKeys(
              &(paramsP->mcastKey));
            break;
        }
        case OWPAL_UPDTGPON_MSK:
        {
            retOnInvalidArg(paramsP);
            ret = owpal_gpon_setMasterSessionKey(&(paramsP->msk));
            break;
        }
        case OWPAL_UPDTGPON_POWERMGMT:
        {
            retOnInvalidArg(paramsP);
            ret = owpal_gpon_setPowerMgmtParams(&(paramsP->powerMgmt));
            break;
        }
        case OWPAL_UPDTGPON_TOD:
        {
            retOnInvalidArg(paramsP);
            ret = owpal_gpon_setTodInfo(&(paramsP->tod));
            break;
        }
        default:
        {
            omciLog_error("Unknown updateType=%d", updateType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
    }

    OMCIPAL_PERF_END(OMCIPAL_MOD_GPON);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  _owpal_getGpon
*  PURPOSE:   OMCI PAL get operations.
*  PARAMETERS:
*      getType - get type.
*      rcIdP - pointer to resource id.
*      paramsP - pointer to get parameters.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet _owpal_getGpon(eOwPalGetGponType getType,
  OwPalResourceId *rcIdP __attribute__((unused)),
  OwPalGetGponParams *paramsP)
{
    BcmRet ret = BCMRET_SUCCESS;
    OMCIPAL_PERF_START();

    retOnInvalidArg(paramsP);

    switch (getType)
    {
        case OWPAL_GETGPON_ONUID:
        {
            ret = owpal_gpon_getOnuId(&(paramsP->onuId));
            break;
        }
        case OWPAL_GETGPON_OPERSTATE:
        {
            ret = owpal_gpon_getOnuOperState(&(paramsP->opState));
            break;
        }
        case OWPAL_GETGPON_SN:
        {
            ret = owpal_gpon_getSerialNum(&(paramsP->onuSn));
            break;
        }
        case OWPAL_GETGPON_SRIND:
        {
            ret = owpal_gpon_getDbaSrInd(&(paramsP->srInd));
            break;
        }
        case OWPAL_GETGPON_GEMINFO:
        {
            retOnInvalidArg(rcIdP);
            paramsP->gemPortInfo.index = OWPAL_INIT_GEMDRV_IDX;
            paramsP->gemPortInfo.portId = rcIdP->ani.rcId;
            ret = owpal_gpon_getGemPortInfo(&(paramsP->gemPortInfo));
            break;
        }
        case OWPAL_GETGPON_POWERMGMT:
        {
            ret = owpal_gpon_getPowerMgmtParams(&(paramsP->powerMgmt));
            break;
        }
        default:
        {
            omciLog_error("Unknown getType=%d", getType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
    }

    OMCIPAL_PERF_END(OMCIPAL_MOD_GPON);
    return ret;
}

