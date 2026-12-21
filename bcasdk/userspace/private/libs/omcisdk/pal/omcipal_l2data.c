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
*      The implementation of Platform Adaptation Layer (PAL) for L2 data
*      service related configurations. Reference: G.988, clause 9.3.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "ctlutils_api.h"
#include "omcicust_defs.h"
#include "omcipal_api.h"
#include "omcipal_util.h"
#include "bridgeutil.h"
#include "bcm_mcast.h"
#include "bcm_mcast_api.h"
#include "maclimit_api.h"
#include "rdpactl_api.h"


/* ---- Private Constants and Types --------------------------------------- */

#define GPON_WAN_LEARNING_MODE_UNKNOWN 0x2
#define FCACHE_PROC_DEVICE_NAME        "/proc/fcache"
#define BRIDGE_FDB_READ_BATCH_SIZE     64


/* ---- Macro API definitions --------------------------------------------- */

#define getSavedWanLearningMode() (gponWanLearningMode)
#define setSavedWanLearningMode(mode) (gponWanLearningMode = mode)
#define isFcExists() isFilePresent(FCACHE_PROC_DEVICE_NAME)

/* Trace. */
#define palL2Trace(fmt, arg...) \
  omciPalTrace(OMCI_DEBUG_MODULE_PAL, "pall2", __FUNCTION__, fmt, ##arg)


/* ---- Private Function Prototypes --------------------------------------- */

static UBOOL8 isFilePresent(const char *filename);
static void setFcMode(void);
static UBOOL8 applyMacLearningCfg(void);
static BcmRet setWanPortLearningMode(UBOOL8 mode);
#if defined(DMP_X_BROADCOM_COM_IGMPSNOOP_1)
static void setBridgeWanInfo(SINT32 *wanIfIndices, UINT16 mcastVid,
    t_BCM_MCAST_WAN_INFO_ARRAY *wanInfo);
#endif /* DMP_X_BROADCOM_COM_IGMPSNOOP_1 */
static BcmRet getBridgeTableEntries(OwPalBrgId brgId, OmciUniTp_t *uniPortP,
  UINT8 *bufP, UINT32 maxBufLen, UINT32 *bufLenP);


/* ---- Private Variables ------------------------------------------------- */

/* Access serialized by top-level OMCI MIB lock (see omcimib_wrap.h). */
static UINT32 gponWanLearningMode = GPON_WAN_LEARNING_MODE_UNKNOWN;
#ifndef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
/* Running L2 flow cache in SFU mode. */
static UBOOL8 sfuL2FcMode = FALSE;
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  owpal_l2_initModule
*  PURPOSE:   PAL L2 data module initialization.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owpal_l2data_initModule(void)
{
    palL2Trace("\n");

#ifndef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
    sfuL2FcMode = TRUE;
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
}

/*****************************************************************************
*  FUNCTION:  owpal_l2data_reset
*  PURPOSE:   Additional actions when OMCI is restored to default.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      In most cases, the underlying configurations are removed/restored
*      by the OMCI CRUD handlers. Only handle exceptions here.
*****************************************************************************/
void owpal_l2data_reset(void)
{
    palL2Trace("\n");
}

/*****************************************************************************
*  FUNCTION:  owpal_l2data_exit
*  PURPOSE:   Additional actions when the OMCI process exits.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      In most cases, the underlying configurations are removed/restored
*      by the OMCI CRUD handlers. Only handle exceptions here.
*****************************************************************************/
void owpal_l2data_exit(void)
{
    palL2Trace("\n");
}

/*****************************************************************************
*  FUNCTION:  isFilePresent
*  PURPOSE:   Check if a file exists.
*  PARAMETERS:
*      filename - pointer to file or directory name.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      None.
*****************************************************************************/
static UBOOL8 isFilePresent(const char *filename)
{
    struct stat statbuf = {0};
    int rc;

    rc = stat(filename, &statbuf);

    return (rc == 0) ? TRUE : FALSE;
}

/*****************************************************************************
*  FUNCTION:  setFcMode
*  PURPOSE:   Enable/disable flow cache.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void setFcMode(void)
{
    UBOOL8 enableFc = TRUE;

#if !defined(DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1)
    enableFc = (sfuL2FcMode == TRUE) ? TRUE : FALSE;
#endif

    /* Check if Flow cache exists. */
    if (isFcExists() == TRUE)
    {
        if (enableFc == TRUE)
        {
            palSystemAction("omci_pal", "fc enable");
        }
        else
        {
            palSystemAction("omci_pal", "fc disable");
        }
    }
}

/*****************************************************************************
*  FUNCTION:  owpal_l2data_reinit
*  PURPOSE:   PAL L2 data module re-initialization after the OMCI process
*             obtains settings.
*  PARAMETERS:
*      None.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owpal_l2data_reinit(void)
{
    palL2Trace("\n");

#if defined(GPON_HGU)
    /*
     * The system.car_mode setting has impact on the t-cont/egress_tm
     * configuration. Ideally, it should be configured by a system-wide
     * component, however such a component may not always exist in some
     * environments. It is OK to let more than one component (OMCI and others)
     * in the system to configure the system.car_mode, as long as the value
     * is consistent.
     * Also note when the CPE is OMCI-managed, literally all use cases
     * require TMCTL_OWNER_BH and system.car_mode = FALSE, that is the reason
     * qosTmOwner in OMCI is set to BH by default.
     */
    if (palGetQueueOwner() == TMCTL_OWNER_BH)
    {
        rdpactl_set_sys_car_mode(FALSE);
    }
    else
    {
        rdpactl_set_sys_car_mode(TRUE);
    }
#endif

    setFcMode();

#if defined(OMCI_MACLIMIT_ENABLED)
    {
        /* Enable global maclimit. */
        int rc;

        rc = mac_limit_enable(NULL);
        if (rc != 0)
        {
            omciLog_error("mac_limit_enable() failed, rc=%d", rc);
        }
    }
#endif /* OMCI_MACLIMIT_ENABLED */

#ifndef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
#if defined(SUPPORT_IPV6)
    /*
     * ONU/SFU has to make it become host to receive router
     * addresses from RA
     */
    palSystemAction("omci_pal",
      "echo 0 > /proc/sys/net/ipv6/conf/all/forwarding");
#endif /* SUPPORT_IPV6 */
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
}

/*****************************************************************************
*  FUNCTION:  applyMacLearningCfg
*  PURPOSE:   Check whether the MAC learning configuration should be applied.
*  PARAMETERS:
*      None.
*  RETURNS:
*      UBOOL8.
*  NOTES:
*      In the HGU or SFU L2FC mode, the learning at device level is always
*      enabled, regardless of the learning value in the OMCI data model.
*      In the pure L2 SFU mode, the learning at device level is updated
*      according to the value in the OMCI data model.
*****************************************************************************/
static UBOOL8 applyMacLearningCfg(void)
{
    UBOOL8 applyFlag = FALSE;

#if !defined(DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1)
    applyFlag = (sfuL2FcMode == TRUE) ? FALSE : TRUE;
#endif

    return applyFlag;
}

/*****************************************************************************
*  FUNCTION:  owpal_l2data_setBrgLearningMode
*  PURPOSE:   Configure MAC bridge learning mode and ageing time.
*  PARAMETERS:
*      brgId - MAC bridge id.
*      learningEnable - MAC bridge learning mode (enable/disable).
*      ageingTime - MAC bridge ageing time.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_l2data_setBrgLearning(OwPalBrgId brgId, UBOOL8 learningEnable,
  UINT32 ageingTime)
{
    BcmRet ret = BCMRET_SUCCESS;
    char cmd[BUFLEN_1024] = {0};
    char *rgBrgName = palGetLanBrgName();
    UBOOL8 devLearningEnable;

    devLearningEnable = (applyMacLearningCfg() == TRUE) ?
      learningEnable : TRUE;

    /* Sanity check: OMCI should not configure a bridge that is owned by RG. */
    if (strncmp(brgId.name, rgBrgName, strlen(rgBrgName)) == 0)
    {
        omciLog_error("Invalid bridge name %s", rgBrgName);
        ret = BCMRET_INVALID_ARGUMENTS;
    }
    else
    {
        snprintf(cmd, sizeof(cmd), "brctl setageing %s %d", brgId.name,
          devLearningEnable ? ageingTime : 0);

        palSystemAction("omci_pal", cmd);

        setWanPortLearningMode(devLearningEnable);
    }

    palL2Trace("brgId(id=%u, name=%s), learningEnable=%u, "
      "devLearningEnable=%u, ageingTime=%u, ret=%u\n",
      brgId.id, brgId.name, learningEnable, devLearningEnable,
      ageingTime, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_l2data_setBrgLearningDepth
*  PURPOSE:   Configure MAC bridge learning depth.
*  PARAMETERS:
*      brgId - MAC bridge id.
*      depth - MAC bridge learning depth. 0 means no limit.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      Reference CLI commands:
*      # maclimit enable
*      # maclimit enable --ifname bronu1
*      # maclimit set --ifname bronu1 --max 20
*****************************************************************************/
BcmRet owpal_l2data_setBrgLearningDepth(OwPalBrgId brgId, UINT32 depth)
{
#if defined(OMCI_MACLIMIT_ENABLED)
    UBOOL8 ifExist = FALSE;
    BcmRet ret = BCMRET_SUCCESS;
    int rc;

    ifExist = owpal_if_isInterfaceExisted(brgId.name);
    if (ifExist != TRUE)
    {
        /*
         * Skip silently if the virtual interface does not exist,
         * possibly not created yet.
         */
        omciLog_debug("Virtual interface for brgId(id=%u, name=%s) not exist",
          brgId.id, brgId.name);
        goto out1;
    }

    /* Always enable maclimit on the bridge. */
    rc = mac_limit_enable(brgId.name);
    if (rc != 0)
    {
        ret = BCMRET_INTERNAL_ERROR;
        omciLog_error("mac_limit_enable() failed, "
          "brgId(id=%u, name=%s), rc=%d",
          brgId.id, brgId.name, rc);
    }

    rc = mac_limit_set_max(brgId.name, depth, MAX_ZERO_UNLIMIT);
    if (rc != 0)
    {
        ret = BCMRET_INTERNAL_ERROR;
        omciLog_error("mac_limit_set_max() failed, "
          "brgId(id=%u, name=%s), maxLimit=%u, rc=%d",
          brgId.id, brgId.name, depth, rc);
    }

out1:
    palL2Trace("brgId(id=%u, name=%s), depth=%u, ifExist=%d, ret=%u\n",
      brgId.id, brgId.name, depth, ifExist, ret);

    return ret;

#else /* OMCI_MACLIMIT_ENABLED */

    palL2Trace("MAC limit not enabled, skip. brgId.name=%s, depth=%u\n",
      brgId.name, depth);

    return BCMRET_SUCCESS;

#endif /* OMCI_MACLIMIT_ENABLED */
}

/*****************************************************************************
*  FUNCTION:  owpal_l2data_setBrgUnknownMacDiscard
*  PURPOSE:   Configure MAC bridge unknown MAC discard mode.
*  PARAMETERS:
*      brgId - MAC bridge id.
*      discard - TRUE: discard unknown DA; FALSE: flood.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_l2data_setBrgUnknownMacDiscard(OwPalBrgId brgId, UBOOL8 discard)
{
    BcmRet ret = BCMRET_SUCCESS;

    palL2Trace("brgId(id=%u, name=%s), unknownMacDiscard=%u, ret=%u\n",
      brgId.id, brgId.name, discard, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  setWanPortLearningMode
*  PURPOSE:   Configure WAN MAC learning mode.
*  PARAMETERS:
*      mode - MAC learning mode.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet setWanPortLearningMode(UBOOL8 mode)
{
    BcmRet ret = BCMRET_SUCCESS;
    UBOOL8 applyFlag = applyMacLearningCfg();
    UBOOL8 wanLearningInd = mode;

#ifndef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
    wanLearningInd = sfuL2FcMode ? TRUE : mode;
#endif

    if (applyFlag == TRUE)
    {
        if (getSavedWanLearningMode() != (UINT32)wanLearningInd)
        {
            setSavedWanLearningMode(mode);
        }
    }

    palL2Trace("learning_ind=%u, mode=%u, applyFlag=%d, ret=%u\n",
      wanLearningInd, mode, applyFlag, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_l2data_setUniPortLearningDepth
*  PURPOSE:   Configure MAC learning limit on a UNI port.
*  PARAMETERS:
*      brgId - MAC bridge id.
*      uniPortP - pointer to the UNI port id.
*      depth - MAC port learning depth. 0 means no limit.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      Reference CLI commands:
*      # maclimit enable
*      # maclimit enable --ifname eth0.0
*      # maclimit set --ifname eth0.0 --max 10
*****************************************************************************/
BcmRet owpal_l2data_setUniPortLearningDepth(OwPalBrgId brgId,
  const OmciUniTp_t *uniPortP, UINT32 depth)
{
#if defined(OMCI_MACLIMIT_ENABLED)
    char *devIfName = NULL;
    char *virtIfName = NULL;
    UBOOL8 ifExist = FALSE;
    BcmRet ret = BCMRET_SUCCESS;
    int rc;

    retOnCondLogErrMsgRc((uniPortP == NULL), "uniPortP is NULL",
      BCMRET_INVALID_ARGUMENTS);

    /* Get the physical/virtual interface names associated with the ETH port. */
    ret = owpal_if_getInterfaceName(uniPortP->phyType, uniPortP->phyId,
      &devIfName);
    gotoOutOnCondLogErrNameVal((ret != BCMRET_SUCCESS),
      "getInterfaceName", "phyId", uniPortP->phyId, out1);

    ret = owpal_if_getVirtualInterfaceName(uniPortP->phyType,
      uniPortP->phyId, brgId.id, &virtIfName);
    gotoOutOnCondLogErrNameVal((ret != BCMRET_SUCCESS),
      "getVirtualInterfaceName", "phyId", uniPortP->phyId, out1);

    ifExist = owpal_if_isInterfaceExisted(virtIfName);
    if (ifExist != TRUE)
    {
        /*
         * Skip silently if the virtual interface does not exist,
         * possibly not created yet.
         */
        omciLog_debug("Interface %s not exist, uniPort(%d,%u)",
          CHECK_INTF_PTR(virtIfName), uniPortP->phyType, uniPortP->phyId);
        goto out1;
    }

    rc = mac_limit_enable(virtIfName);
    if (rc != 0)
    {
        ret = BCMRET_INTERNAL_ERROR;
        omciLog_error("mac_limit_enable() failed, "
          "uniPort(%d,%u), ifName=%s, rc=%d",
          uniPortP->phyType, uniPortP->phyId,
          CHECK_INTF_PTR(virtIfName), rc);
        goto out1;
    }

    rc = mac_limit_set_max(virtIfName, depth, MAX_ZERO_UNLIMIT);
    if (rc != 0)
    {
        ret = BCMRET_INTERNAL_ERROR;
        omciLog_error("mac_limit_set_max() failed, "
          "uniPort(%d,%u), ifName=%s, macLimit=%u, rc=%d",
          uniPortP->phyType, uniPortP->phyId,
          CHECK_INTF_PTR(virtIfName), depth, rc);
    }

out1:

    palL2Trace("uniPort(%d,%u), depth=%u, ifExist=%d, ret=%u\n",
      uniPortP->phyType, uniPortP->phyId, depth, ifExist, ret);

    omciMem_checkAndFree(devIfName);
    omciMem_checkAndFree(virtIfName);

    return ret;

#else /* OMCI_MACLIMIT_ENABLED */

    palL2Trace("MAC limit not enabled, skip. "
      "brgId.name=%s, uniPort(%d,%u), depth=%u\n",
      brgId.name, uniPortP->phyType, uniPortP->phyId, depth);

    return BCMRET_SUCCESS;
#endif /* OMCI_MACLIMIT_ENABLED */
}

/*****************************************************************************
*  FUNCTION:  owpal_l2data_setUniPortLearningMode
*  PURPOSE:   Configure ETH UNI port MAC learning mode.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port id.
*      mode - MAC learning mode.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_l2data_setUniPortLearningMode(const OmciUniTp_t *uniPortP,
  UBOOL8 mode)
{
    BcmRet ret = BCMRET_SUCCESS;
    UBOOL8 applyFlag = applyMacLearningCfg();

    retOnCondLogErrMsgRc((uniPortP == NULL), "uniPortP is NULL",
      BCMRET_INVALID_ARGUMENTS);

    palL2Trace("uniPort(%d,%u), mode=%u, applyFlag=%d, ret=%u\n",
      uniPortP->phyType, uniPortP->phyId, mode, applyFlag, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_l2data_setSfuL2FcMode
*  PURPOSE:   Sets the L2 flow cache in SFU mode indicator.
*  PARAMETERS:
*         sfuL2Fc
*              TRUE  - use FC
*              FALSE - flows are provisioned
*  RETURNS:
*        N/A
*  NOTES:
*      None.
*****************************************************************************/
#ifndef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
void owpal_l2data_setSfuL2FcMode(UBOOL8 sfuL2Fc)
#else
void owpal_l2data_setSfuL2FcMode(UBOOL8 sfuL2Fc __attribute__((unused)))
#endif
{
    palL2Trace("sfuL2Fc=%d\n", sfuL2Fc);

#ifndef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
    sfuL2FcMode = sfuL2Fc;
#endif
}

/*****************************************************************************
*  FUNCTION:  owpal_l2data_getSfuL2FcMode
*  PURPOSE:   Returns L2 flow cache in SFU mode indicator.
*  PARAMETERS:
*         N/A
*  RETURNS:
*      UBOOL8:
*              TRUE  - use FC
*              FALSE - flows are provisioned
*  NOTES:
*      None.
*****************************************************************************/
UBOOL8 owpal_l2data_getSfuL2FcMode(void)
{
#ifndef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
    palL2Trace("sfuL2FcMode=%d\n", sfuL2FcMode);
    return sfuL2FcMode;
#else
    palL2Trace("sfuL2FcMode=false\n");
    return FALSE;
#endif
}

/*****************************************************************************
*  FUNCTION:  flushFlowsByTcont
*  PURPOSE:   Flush flows associated with a T-CONT by flushing all GEM ports
*             mapped to the T-CONT.
*  PARAMETERS:
*      phyPortP - pointer to physical port info containing T-CONT index.
*      devIfName - device interface name (for logging).
*      ifi - interface index.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      This function uses gponCtl_getTcont2GemMap() to get GEM port indexes
*      and fcCtlFlushParams() to flush flows per GEM port (channel ID).
*****************************************************************************/
static BcmRet flushFlowsByTcont(const OmciPhyInfo_t *phyPortP,
  const char *devIfName, unsigned int ifi)
{
    BcmRet ret = BCMRET_SUCCESS;
    BCM_Ploam_Tcont2GemMap gemMap = {0};
    FcFlushParams_t fcFlushParams = {0};
    int drvRet = 0;
    UINT16 i;

    gemMap.tcont_idx = tcontIdx2Rdpa(phyPortP->phyId);

    drvRet = gponCtl_getTcont2GemMap(&gemMap);
    if (drvRet != 0)
    {
        omciLog_error("Failed to get T-CONT to GEM mapping, tcont_idx=%u, "
          "drvRet=%d", phyPortP->phyId, drvRet);
        return BCMRET_INTERNAL_ERROR;
    }

    if (gemMap.num_gems == 0)
    {
        palL2Trace("No GEM ports mapped to T-CONT %u, skip flushing\n",
          phyPortP->phyId);
        return BCMRET_SUCCESS;
    }

    palL2Trace("Flushing flows for T-CONT %u, num_gems=%u\n",
      phyPortP->phyId, gemMap.num_gems);

    /* Flush flows for each GEM port associated with this T-CONT. */
    for (i = 0; i < gemMap.num_gems; i++)
    {
        memset(&fcFlushParams, 0, sizeof(fcFlushParams));
        fcFlushParams.flags = FCACHE_FLUSH_DEV | FCACHE_FLUSH_CHAN;
        fcFlushParams.devid = ifi;
        fcFlushParams.chanid = gemMap.recs[i].gem_idx;

        palL2Trace("Flushing flows for GEM port idx=%u, port=%u\n",
          gemMap.recs[i].gem_idx, gemMap.recs[i].gem_port);

        if (fcCtlFlushParams(&fcFlushParams) != 0)
        {
            omciLog_error("Failed to flush flows for GEM port idx=%u, "
              "devIfName=%s, ifi=%u", gemMap.recs[i].gem_idx,
              CHECK_INTF_PTR(devIfName), ifi);
            ret = BCMRET_INTERNAL_ERROR;
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_l2data_flushFlows
*  PURPOSE:   Flush device layer flows. For UNI ports, flush all flows on
*             the interface. For T-CONT, flush only flows associated with
*             GEM ports mapped to that T-CONT.
*  PARAMETERS:
*      phyPortP - pointer to physical port info.
*      devIfName - device interface name.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      When phyType is not T-CONT, this function flushes all flows on
*      the interface.
*
*      For T-CONT, it flushes only flows associated with that T-CONT. This
*      minimizes the impact to other T-CONTs on the same PON interface.
*      If we flush all flows on the PON interface (as we do for UNI ports),
*      flows belonging to other T-CONTs would also be flushed unnecessarily,
*      causing packet loss on those T-CONTs during queue reconfiguration of
*      a single T-CONT.
*****************************************************************************/
BcmRet owpal_l2data_flushFlows(const OmciPhyInfo_t *phyPortP,
  const char *devIfName)
{
    UBOOL8 applyFlag = TRUE;
    unsigned int ifi = 0;
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc(((phyPortP == NULL) || (devIfName == NULL)),
      "Invalid input", BCMRET_INVALID_ARGUMENTS);

    ifi = if_nametoindex(devIfName);

    if (ifi == 0)
    {
        omciLog_error("Invalid interface name %s", CHECK_INTF_PTR(devIfName));
        ret = BCMRET_INVALID_ARGUMENTS;
    }
    else
    {
#if !defined(DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1)
        applyFlag = (sfuL2FcMode == TRUE) ? TRUE : FALSE;
#endif
#ifdef SUPPORT_FCCTL
        /* Check if Flow cache exists. */
        if ((applyFlag == TRUE) && (isFcExists() == TRUE))
        {
            /* For T-CONT, flush flows per T-CONT. For UNI, flush all. */
            if (phyPortP->phyType == OMCI_PHY_TCONT)
            {
                ret = flushFlowsByTcont(phyPortP, devIfName, ifi);
            }
            else
            {
                fcCtlFlushDev(ifi);
            }
        }
#endif
    }

    palL2Trace("devIfc=%s, ifi=%u, phyType=%d, applyFlag=%d, ret=%u\n",
      CHECK_INTF_PTR(devIfName), ifi,
      phyPortP->phyType, applyFlag, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_l2data_flushFlowsByUniPort
*  PURPOSE:   Flush device layer flows associated with the given UNI port.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port id.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_l2data_flushFlowsByUniPort(const OmciUniTp_t *uniPortP)
{
    char *devIfName = NULL;
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc((uniPortP == NULL), "uniPortP is NULL",
      BCMRET_INVALID_ARGUMENTS);

    /* IP host interface may not have a physical interfaces. Skip silently. */
    if (isPhyUniIpHost(uniPortP->phyType) == TRUE)
    {
        omciLog_debug("Skip uniPort(%d,%u)",
          uniPortP->phyType, uniPortP->phyId);
        goto out1;
    }

    /* Get the physical/virtual interface names associated with the UNI. */
    ret = owpal_if_getInterfaceName(uniPortP->phyType, uniPortP->phyId,
      &devIfName);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("uniPort(%d,%u), devIfc=%s",
          uniPortP->phyType, uniPortP->phyId, CHECK_INTF_PTR(devIfName));
        goto out1;
    }

    owpal_l2data_flushFlows((OmciPhyInfo_t*)uniPortP, devIfName);

out1:

    palL2Trace("uniPort(%d,%u), devIfc=%s, ret=%u\n",
      uniPortP->phyType, uniPortP->phyId, CHECK_INTF_PTR(devIfName), ret);

    omciMem_checkAndFree(devIfName);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_l2data_setMcastHostCtrlMode
*  PURPOSE:   Configure multicast host control mode.
*  PARAMETERS:
*      hostCtrlEnable - host control mode (enable/disable).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owpal_l2data_setMcastHostCtrlMode(UBOOL8 hostCtrlEnable)
{
#if defined(DMP_X_BROADCOM_COM_MCAST_1)
    int sock_nl;

    /* portid is set to "GPON". */
    if (bcm_mcast_api_socket_create(&sock_nl, 0x4750514E) < 0 )
    {
        omciLog_error("bcm_mcast_api_socket_create() failed");
        return;
    }

    if (hostCtrlEnable == TRUE)
    {
        bcm_mcast_api_register(sock_nl, 1);
    }
    else
    {
        /* No need to support run-time switching of host control mode. */
        /* bcm_mcast_api_unregister(sock_nl, 1); */
    }

    close(sock_nl);
#endif /* DMP_X_BROADCOM_COM_MCAST_1 */

    palL2Trace("hostCtrlEnable=%d\n", hostCtrlEnable);
}

/*****************************************************************************
*  FUNCTION:  owpal_l2data_setMcastSnoopingMode
*  PURPOSE:   Configure IGMP/MLD snooping mode on the given bridge.
*  PARAMETERS:
*      brNameP - bridge name.
*      isMld - TRUE: MLD snooping, FALSE: IGMP snooping.
*      snoopingEnable - snooping mode (enable/disable).
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owpal_l2data_setMcastSnoopingMode(const char *brNameP, UBOOL8 isMld,
  UBOOL8 snoopingEnable)
{
    if (brNameP == NULL)
    {
        omciLog_error("brNameP is NULL");
        return;
    }

#if defined(DMP_X_BROADCOM_COM_MCAST_1)
  {
    int ifi;
    int rc;
    int proto;
    int mode;

    ifi = palUtil_getInterfaceIndex(brNameP);
    if (ifi <= 0)
    {
        omciLog_error("palUtil_getInterfaceIndex() failed, brNameP=%s",
          brNameP);
        return;
    }
    proto = (isMld == FALSE)? BCM_MCAST_PROTO_IPV4 : BCM_MCAST_PROTO_IPV6;
    /* 2: BCM_MCAST_SNOOPING_BLOCKING_MODE. */
    mode = (snoopingEnable == TRUE) ? 2 : 0;

    rc = bcm_mcast_api_set_snooping_cfg(-1, ifi, proto, mode);
    if (rc < 0)
    {
        omciLog_error("bcm_mcast_api_set_snooping_cfg() failed on "
          "%s, ifi=%d, proto=%d, mode=%d, rc=%d",
          brNameP, ifi, proto, mode, rc);
    }
  }
#endif /* DMP_X_BROADCOM_COM_MCAST_1 */

    palL2Trace("brNameP=%s, isMld=%d, snoopingEnable=%d\n",
      brNameP, isMld, snoopingEnable);
}

#if defined(DMP_X_BROADCOM_COM_IGMPSNOOP_1)
/*****************************************************************************
*  FUNCTION:  setBridgeWanInfo
*  PURPOSE:   Set multicast WAN info array based on the given WAN interface
*             indexes and the multicast VLAN id.
*  PARAMETERS:
*      wanIfIndices - WAN interface table.
*      mcastVid -  multicast VLAN id.
*      wanInfo - WAN info array.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void setBridgeWanInfo(SINT32 *wanIfIndices, UINT16 mcastVid,
    t_BCM_MCAST_WAN_INFO_ARRAY *wanInfo)
{
    SINT32 i, j;
    t_BCM_MCAST_WAN_INFO *wanInfoP = (t_BCM_MCAST_WAN_INFO*)wanInfo;

    for (i = 0, j = 0; i < BCM_MCAST_MAX_SRC_IF; i++)
    {
        if (wanIfIndices[i])
        {
            wanInfoP->ifi = wanIfIndices[i];
            wanInfoP->if_ops = BCM_MCAST_IF_BRIDGED;
            wanInfoP->mcast_vlan = mcastVid;
            j++;
            wanInfoP++;
        }
    }
}
#endif /* DMP_X_BROADCOM_COM_IGMPSNOOP_1 */

/*****************************************************************************
*  FUNCTION:  owpal_l2data_setStaticMcastGrpEntry
*  PURPOSE:   Configure a static multicast group entry in the device.
*  PARAMETERS:
*      brgId - MAC bridge id.
*      uniPortP - pointer to the UNI port id.
*      grpEntryP - pointer to the multicast group entry.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      Check /proc/fcache/ and /proc/net/igmp_snooping to verify the
*      configuration result.
*****************************************************************************/
BcmRet owpal_l2data_setStaticMcastGrpEntry(OwPalBrgId brgId,
  const OmciUniTp_t *uniPortP, const OwPalMcastGrpEntryV4 *grpEntryP)
{
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc(((uniPortP == NULL) || (grpEntryP == NULL)),
      "Invalid input", BCMRET_INVALID_ARGUMENTS);

#if defined(DMP_X_BROADCOM_COM_IGMPSNOOP_1)
  {
    int brNo, brPortNo;
    int filterMode = (grpEntryP->action == OMCI_ENTRY_ACTION_REMOVE) ?
      BCM_MCAST_SNOOP_EX_CLEAR : BCM_MCAST_SNOOP_EX_ADD;
    UINT8 clientMac[MAC_ADDR_LEN] = {0};
    SINT32 wanIfIndices[BRIDGE_MAX_IFS] = {0};
    UINT32 wancnt = BRIDGE_MAX_IFS;
    t_BCM_MCAST_WAN_INFO_ARRAY wanInfo = {0};
    char *virtIfName = NULL;

    brNo = palUtil_getInterfaceIndex(brgId.name);
    if (brNo <= 0)
    {
        omciLog_error("palUtil_getInterfaceIndex() failed, "
          "brgId.name=%s", brgId.name);
        return BCMRET_INVALID_PARAM_VALUE;
    }

    /* Get UNI virtual interface name. */
    ret = owpal_if_getVirtualInterfaceName(uniPortP->phyType,
      uniPortP->phyId, brgId.id, &virtIfName);
    retOnCondLogErrMsgNameValRc((ret != BCMRET_SUCCESS),
      "getVirtualInterfaceName() failed",
      "phyId", uniPortP->phyId, ret);

    brPortNo = palUtil_getInterfaceIndex(virtIfName);
    if (brPortNo <= 0)
    {
        omciLog_error("palUtil_getInterfaceIndex() failed, "
          "virtIfName%s", CHECK_INTF_PTR(virtIfName));
        omciMem_checkAndFree(virtIfName);
        return BCMRET_INVALID_PARAM_VALUE;
    }
    omciMem_checkAndFree(virtIfName);

    if (br_util_get_bridge_wan_interfaces(brgId.name, wanIfIndices,
      &wancnt) != 0)
    {
        omciLog_error("br_util_get_bridge_wan_interfaces() failed, "
          "brgId.name=%s", brgId.name);
        return BCMRET_INVALID_PARAM_VALUE;
    }

    memset(&wanInfo, 0, sizeof(wanInfo));
    setBridgeWanInfo(wanIfIndices, grpEntryP->grpVid, &wanInfo);

    palL2Trace("filterMode=%d, brNo=%d, brPortNo=%d\n",
      filterMode, brNo, brPortNo);

    /*
     * Set to_acceldev_ifi to -1 so that the legacy netdev_path_get_root()
     * logic can be used to find the accel dev in multicast driver.
     */
    {
        struct in_addr grpIp = {0};
        struct in_addr srcIp = {0};
        struct in_addr clientIp = {0};

        grpIp.s_addr = htonl(grpEntryP->grpIp);
        srcIp.s_addr = htonl(grpEntryP->srcIp);
        clientIp.s_addr = htonl(grpEntryP->clientIp);

        if (bcm_mcast_api_update_igmp_snoop(-1, brNo, brPortNo, -1, 0, 0,
          &grpIp, &grpIp, &srcIp, &clientIp,
          clientMac, 0, filterMode, &wanInfo, -1, 0) != 0)
        {
            omciLog_error("bcm_mcast_api_update_igmp_snoop() failed");
            ret = BCMRET_INVALID_PARAM_VALUE;
        }
    }
  }
#endif /* DMP_X_BROADCOM_COM_IGMPSNOOP_1 */

    palL2Trace("brgId.name=%s, uniPort(%d,%u), "
      "grpEntry(action=%d, grpVid=%u, grpIp=0x%08x, srcIp=0x%08x), ret=%u\n",
      brgId.name, uniPortP->phyType, uniPortP->phyId, grpEntryP->action,
      grpEntryP->grpVid, grpEntryP->grpIp, grpEntryP->srcIp, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_l2data_setUniPortIgmpRateLimit
*  PURPOSE:   Configure IGMP rate limit on a UNI port.
*  PARAMETERS:
*      brgId - MAC bridge id.
*      uniPortP - pointer to the UNI port id.
*      rate - IGMP rate limit. 0 means no limit.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_l2data_setUniPortIgmpRateLimit(OwPalBrgId brgId,
  const OmciUniTp_t *uniPortP, UINT32 rate)
{
    char *applyBrgName = NULL;
    BcmRet ret = BCMRET_METHOD_NOT_SUPPORTED;

    retOnCondLogErrMsgRc((uniPortP == NULL), "uniPortP is NULL",
      BCMRET_INVALID_ARGUMENTS);

    applyBrgName = (uniPortP->phyType == OMCI_PHY_VEIP) ?
      palGetLanBrgName() : brgId.name;

#if defined(DMP_X_BROADCOM_COM_MCAST_1)
    {
        int ifi = palUtil_getInterfaceIndex(applyBrgName);

        if ((ifi > 0) && (bcm_mcast_api_set_proto_rate_limit(-1, ifi,
          BCM_MCAST_PROTO_IPV4, rate) >= 0))
        {
            ret = BCMRET_SUCCESS;
        }
    }
#endif /* DMP_X_BROADCOM_COM_MCAST_1 */

    palL2Trace("applyBrgName=%s, uniPort(%d,%u), rate=%u, ret=%u\n",
      applyBrgName, uniPortP->phyType, uniPortP->phyId, rate, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_l2data_setDot1XPortExtPkg
*  PURPOSE:   Apply Dot1X Port Extension Package writable attribute values
*             to the associated UNI port.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port id.
*      cfgP - pointer to the Dot1X Port Extension Package configuration.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_l2data_setDot1XPortExtPkg(const OmciUniTp_t *uniPortP,
  const OwPalDot1XPortExtPkgCfg *cfgP)
{
    BcmRet ret = BCMRET_METHOD_NOT_SUPPORTED;

    retOnCondLogErrMsgRc((uniPortP == NULL), "uniPortP is NULL",
      BCMRET_INVALID_ARGUMENTS);
    retOnCondLogErrMsgRc((cfgP == NULL), "cfgP is NULL",
      BCMRET_INVALID_ARGUMENTS);

    /*
     * Placeholder: implement platform-specific 802.1X configuration.
     * With this placeholder, return BCMRET_METHOD_NOT_SUPPORTED
     * rather than claiming enforcement.
     */

    palL2Trace("uniPort(%d,%u), dot1xEnable=%u, actionRegister=%d, "
      "adminControlledDirs=%d, quietPeriod=%u, serverTimeoutPeriod=%u, "
      "keyTransmissionEnabled=%u, ret=%u\n",
      uniPortP->phyType, uniPortP->phyId,
      cfgP->dot1xEnable, (int)cfgP->actionRegister,
      (int)cfgP->adminControlledDirs, cfgP->quietPeriod,
      cfgP->serverTimeoutPeriod, cfgP->keyTransmissionEnabled, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owpal_l2data_getDot1XPortExtPkg
*  PURPOSE:   Retrieve Dot1X Port Extension Package read-only status from
*             the associated UNI port.
*  PARAMETERS:
*      uniPortP - pointer to the UNI port id.
*      statusP - pointer to the Dot1X status output buffer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owpal_l2data_getDot1XPortExtPkg(const OmciUniTp_t *uniPortP,
  OwPalDot1XPortExtPkgStatus *statusP)
{
    BcmRet ret = BCMRET_SUCCESS;

    retOnCondLogErrMsgRc((uniPortP == NULL), "uniPortP is NULL",
      BCMRET_INVALID_ARGUMENTS);
    retOnCondLogErrMsgRc((statusP == NULL), "statusP is NULL",
      BCMRET_INVALID_ARGUMENTS);

    /* Placeholder: implement platform-specific 802.1X state query. */

    statusP->authenticatorPaeState = OMCI_DOT1X_PAE_STATE_AUTHENTICATED;
    statusP->backendAuthState = OMCI_DOT1X_BACKEND_STATE_SUCCESS;
    statusP->operationalControlledDirs = OMCI_DOT1X_CTRL_DIR_BOTH;
    statusP->authControlledPortStatus = OMCI_DOT1X_PORT_STATUS_AUTHORIZED;
    statusP->reauthenticationPeriod = 0;
    statusP->reauthenticationEnabled = FALSE;

    palL2Trace("uniPort(%d,%u), ret=%u\n",
      uniPortP->phyType, uniPortP->phyId, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  getBridgeTableEntries
*  PURPOSE:   Read bridge FDB entries for a specific interface.
*  PARAMETERS:
*      brgId - MAC bridge id.
*      uniPortP - pointer to the UNI port id.
*      bufP - pointer to output buffer.
*      maxBufLen - maximum buffer length.
*      bufLenP - pointer to output buffer length.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      This function reads the Linux bridge FDB and filters entries for
*      the specified interface.
*****************************************************************************/
static BcmRet getBridgeTableEntries(OwPalBrgId brgId __attribute__((unused)),
  OmciUniTp_t *uniPortP __attribute__((unused)),
  UINT8 *bufP __attribute__((unused)),
  UINT32 maxBufLen __attribute__((unused)),
  UINT32 *bufLenP __attribute__((unused)))
{
    OmciDmVlanIfNames uniVlanIfNames = {0};
    struct __fdb_entry fe[BRIDGE_FDB_READ_BATCH_SIZE];
    SINT32 portno = -1;
    UINT32 offset = 0;
    UINT32 bufferIndex = 0;
    SINT32 cnt = 0;
    SINT32 i = 0;

    if ((uniPortP == NULL) || (bufP == NULL) || (bufLenP == NULL))
    {
        omciLog_error("Invalid arguments");
        return BCMRET_INVALID_ARGUMENTS;
    }

    if (owpal_if_getUniVlanInterfaces(uniPortP, &brgId,
      &uniVlanIfNames) != BCMRET_SUCCESS)
    {
        omciLog_error("owpal_if_getUniVlanInterfaces() failed for "
          "uniPort(%d,%u)", uniPortP->phyType, uniPortP->phyId);
        return BCMRET_INTERNAL_ERROR;
    }

    *bufLenP = 0;

    /* Get port number for the interface. */
    portno = br_util_get_port_number(uniVlanIfNames.vlanInterface);
    if (portno < 0)
    {
        omciLog_error("br_util_get_port_number() failed for %s\n",
          uniVlanIfNames.vlanInterface);
        return BCMRET_INTERNAL_ERROR;
    }

    palL2Trace("Bridge: %s, ifName: %s, portNo: %d\n",
      brgId.name, uniVlanIfNames.vlanInterface, portno);

    /* Single-pass read and filter FDB entries. */
    do
    {
        cnt = br_util_read_fdb(brgId.name, fe, offset,
          BRIDGE_FDB_READ_BATCH_SIZE);

        for (i = 0; i < cnt; i++)
        {
            /*
             * Filter: only include entries for this port, exclude
             * local entries.
             */
            if (fe[i].port_no == portno && !fe[i].is_local)
            {
                UINT16 info = 0;
                UINT32 ageInSeconds = 0;

                /* Check if buffer has enough space. */
                if (bufferIndex + OMCI_ENTRY_SIZE_8 > maxBufLen)
                {
                    omciLog_notice("Bridge table buffer full, truncating");
                    goto out1;
                }

                /*
                 * Build information field per G.988 format:
                 * Bits 5-16: Age (12 bits)
                 * Bit 3: Dynamic/static (1=dynamic, 0=static)
                 * Bit 1: Filter/forward (0=forward, 1=filter)
                 */
                info = 0;

                /* ageing_timer_value 0 means static. */
                if (fe[i].ageing_timer_value > 0)
                {
                    info |= 0x0004;  /* Set bit 3 for dynamic entry. */
                }

                /* Bit 1 (filter/forward) = 0 for forward (default). */

                /* Convert ageing timer from 10ms to 1s unit for age field. */
                if (fe[i].ageing_timer_value > 0)
                {
                    ageInSeconds = (fe[i].ageing_timer_value / 100) + 1;
                    /* Max age per G.988 (12 bits). */
                    if (ageInSeconds > 4095)
                    {
                        ageInSeconds = 4095;
                    }
                }

                info |= (ageInSeconds << 4);  /* Age in bits 5-16. */

                /* Write entry to buffer: 2 bytes info + 6 bytes MAC. */
                OMCI_HTONS(&bufP[bufferIndex], info);
                (void)memcpy_s(&bufP[bufferIndex + 2], MAC_ADDR_LEN,
                  fe[i].mac_addr, MAC_ADDR_LEN);

                bufferIndex += OMCI_ENTRY_SIZE_8;
            }
        }

        offset += cnt;

    /* Continue if we read full batch. */
    } while (cnt == BRIDGE_FDB_READ_BATCH_SIZE);

out1:
    *bufLenP = bufferIndex;
    palL2Trace("brName=%s, ifName=%s, portno=%d, entries=%u\n",
      brgId.name, uniVlanIfNames.vlanInterface, portno,
      bufferIndex / OMCI_ENTRY_SIZE_8);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  _owpal_updateL2data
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
BcmRet _owpal_updateL2data(eOwPalUpdateL2dataType updateType,
  OwPalResourceId *rcIdP, OwPalUpdateL2dataParams *paramsP)
{
    BcmRet ret = BCMRET_SUCCESS;
    OMCIPAL_PERF_START();

    switch (updateType)
    {
        case OWPAL_UPDTL2_BRGLEARNMODE:
        {
            retOnInvalidArg(rcIdP);
            retOnInvalidArg(paramsP);
            ret = owpal_l2data_setBrgLearning(
              rcIdP->brgId, paramsP->brg.learningMode,
              paramsP->brg.ageingTime);
            break;
        }
        case OWPAL_UPDTL2_BRGLEARNDEPTH:
        {
            retOnInvalidArg(rcIdP);
            retOnInvalidArg(paramsP);
            ret = owpal_l2data_setBrgLearningDepth(
              rcIdP->brgId, paramsP->brg.depth);
            break;
        }
        case OWPAL_UPDTL2_BRGUNKNOWNMACMODE:
        {
            retOnInvalidArg(rcIdP);
            retOnInvalidArg(paramsP);
            ret = owpal_l2data_setBrgUnknownMacDiscard(
              rcIdP->brgId, paramsP->brg.unknownMacDiscardMode);
            break;
        }
        case OWPAL_UPDTL2_UNILEARNMODE:
        {
            retOnInvalidArg(rcIdP);
            retOnInvalidArg(paramsP);
            ret = owpal_l2data_setUniPortLearningMode(
              &(rcIdP->brgPort.phyPort),
              paramsP->brgPort.learningMode);
            break;
        }
        case OWPAL_UPDTL2_UNILEARNDEPTH:
        {
            retOnInvalidArg(rcIdP);
            retOnInvalidArg(paramsP);
            ret = owpal_l2data_setUniPortLearningDepth(
              rcIdP->brgId,
              &(rcIdP->brgPort.phyPort),
              paramsP->brgPort.depth);
            break;
        }
        case OWPAL_UPDTL2_FLUSHFLOWS:
        {
            retOnInvalidArg(rcIdP);
            ret = owpal_l2data_flushFlowsByUniPort(
              &(rcIdP->brgPort.phyPort));
            break;
        }
        case OWPAL_UPDTL2_MCASTHOSTCTRLMODE:
        {
            retOnInvalidArg(paramsP);
            owpal_l2data_setMcastHostCtrlMode(
              paramsP->hostCtrl);
            break;
        }
        case OWPAL_UPDTL2_MCASTSNOOPMODE:
        {
            retOnInvalidArg(rcIdP);
            retOnInvalidArg(paramsP);
            owpal_l2data_setMcastSnoopingMode(
              rcIdP->brgId.name, paramsP->mcastSnoop.isMld,
              paramsP->mcastSnoop.snoopingEnable);
            break;
        }
        case OWPAL_UPDTL2_MCASTSTATICENTRY:
        {
            retOnInvalidArg(rcIdP);
            retOnInvalidArg(paramsP);
            ret = owpal_l2data_setStaticMcastGrpEntry(
              rcIdP->brgPort.brgId, &(rcIdP->brgPort.phyPort),
              &(paramsP->grpEntry));
            break;
        }
        case OWPAL_UPDTL2_UNIIGMPRL:
        {
            retOnInvalidArg(rcIdP);
            retOnInvalidArg(paramsP);
            ret = owpal_l2data_setUniPortIgmpRateLimit(
              rcIdP->brgPort.brgId, &(rcIdP->brgPort.phyPort),
              paramsP->igmpRateLimit);
            break;
        }
        case OWPAL_UPDTL2_DOT1XPORTEXTPKG:
        {
            retOnInvalidArg(rcIdP);
            retOnInvalidArg(paramsP);
            ret = owpal_l2data_setDot1XPortExtPkg(
              &(rcIdP->phyPort),
              &(paramsP->dot1xPortExtPkg));
            break;
        }
        default:
        {
            omciLog_error("Unknown updateType=%d", updateType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
    }

    OMCIPAL_PERF_END(OMCIPAL_MOD_L2DATA);
    return ret;
}

/*****************************************************************************
*  FUNCTION:  _owpal_getL2data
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
BcmRet _owpal_getL2data(eOwPalGetL2dataType getType, OwPalResourceId *rcIdP,
  OwPalGetL2dataParams *paramsP)
{
    BcmRet ret = BCMRET_SUCCESS;
    OMCIPAL_PERF_START();

    switch (getType)
    {
        case OWPAL_GETL2_BRIDGETABLE:
        {
            retOnInvalidArg(rcIdP);
            retOnInvalidArg(paramsP);
            retOnInvalidArg(paramsP->bridgeTable.bufP);
            ret = getBridgeTableEntries(
              rcIdP->brgId,
              &(rcIdP->brgPort.phyPort),
              paramsP->bridgeTable.bufP,
              paramsP->bridgeTable.maxBufLen,
              &(paramsP->bridgeTable.bufLen));
            break;
        }
        case OWPAL_GETL2_DOT1XPORTEXTPKG:
        {
            retOnInvalidArg(rcIdP);
            retOnInvalidArg(paramsP);
            ret = owpal_l2data_getDot1XPortExtPkg(
              &(rcIdP->phyPort),
              &(paramsP->dot1xPortExtPkg));
            break;
        }
        default:
        {
            omciLog_error("Unknown getType=%d", getType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
    }

    OMCIPAL_PERF_END(OMCIPAL_MOD_L2DATA);
    return ret;
}
