/***********************************************************************
 *
 *  Copyright (c) 2015  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2015:proprietary:standard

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
*      TMCtl API wrapper utility.
*
*****************************************************************************/

#if defined(SUPPORT_TMCTL)

/* ---- Include Files ----------------------------------------------------- */

#include "cms_util.h"
#include "rut_util.h"
#include "rut_wan.h"
#ifdef DMP_X_BROADCOM_COM_GPONWAN_1
#include "rut_gponwan.h"
#endif /* DMP_X_BROADCOM_COM_GPONWAN_1 */
#ifdef DMP_X_BROADCOM_COM_EPONWAN_1
#include "rut_epon_oam.h"
#include "rut_eponwan.h"
#endif /* DMP_X_BROADCOM_COM_EPONWAN_1 */

#include "tmctl_api.h"
#include "rut_tmctl_wrap.h"
#include "bcm_net.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */

static BOOL applyTmctlCfg(tmctl_devType_e devType, tmctl_if_t *if_p);

#ifdef DMP_X_BROADCOM_COM_GPONWAN_1
BOOL getGponLinkEnableFlag(void);
#ifdef INIT_WAN_QUEUE_ON_LINKUP
static BOOL getGponLinkStatusFlag(void);
#endif /* INIT_WAN_QUEUE_ON_LINKUP */
#endif /* DMP_X_BROADCOM_COM_GPONWAN_1 */
#ifdef DMP_X_BROADCOM_COM_EPONWAN_1
#ifdef INIT_WAN_QUEUE_ON_LINKUP
static BOOL getEponLinkStatusFlag(void);
#endif /* INIT_WAN_QUEUE_ON_LINKUP */
#endif /* DMP_X_BROADCOM_COM_EPONWAN_1 */
#if defined(DMP_X_BROADCOM_COM_GPONWAN_1) || defined(DMP_X_BROADCOM_COM_EPONWAN_1)
#ifdef INIT_WAN_QUEUE_ON_LINKUP
static BOOL getPonLinkStatusFlag(void);
#endif /* INIT_WAN_QUEUE_ON_LINKUP */
#endif /* DMP_X_BROADCOM_COM_GPONWAN_1 || DMP_X_BROADCOM_COM_EPONWAN_1 */


/* ---- Public Variables -------------------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

UINT32 rut_tmctl_getQueueOwner(void)
{
    CmsRet ret = CMSRET_SUCCESS;
    UINT32 owner;
    UINT32 scheme;

    ret = rut_tmctl_getQueueScheme(&owner, &scheme);
    if (ret != CMSRET_SUCCESS)
    {
        owner = TMCTL_OWNER_FE;
    }
    return owner;
}

UINT32 rut_tmctl_getQueueMap(void)
{
    CmsRet ret = CMSRET_SUCCESS;
    UINT32 owner;
    UINT32 scheme;

    ret = rut_tmctl_getQueueScheme(&owner, &scheme);
    if (ret != CMSRET_SUCCESS)
    {
        scheme = QID_PRIO_MAP_Q7P7;
    }
    return scheme;
}

CmsRet rut_tmctl_getQueueScheme(UINT32 *owner, UINT32 *scheme)
{
    CmsRet ret = CMSRET_SUCCESS;
#ifdef DMP_X_BROADCOM_COM_TM_1
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    _BCMTrafficManagementObject *tmObj = NULL;

    // Nested locks are allowed, but there must be an equal number of unlocks.
    ret = cmsLck_acquireLockWithTimeout(6 * MSECS_IN_SEC);
    if (ret != CMSRET_SUCCESS)
        return ret;

    if ((ret = cmsObj_get(MDMOID_BCM_TRAFFIC_MANAGEMENT, &iidStack, 0,
                          (void**)&tmObj)) == CMSRET_SUCCESS)
    {
        *scheme = tmObj->qidPrioMap;
        *owner = tmObj->owner;
        cmsObj_free((void**)&tmObj);
    }
    else
    {
        cmsLog_error("cmsObj_get(TM) failed, rc=%d", ret);
    }

    cmsLck_releaseLock();
#else
    *owner = TMCTL_OWNER_FE;
    *scheme = QID_PRIO_MAP_Q7P7;
#endif /* DMP_X_BROADCOM_COM_TM_1 */

    return ret;
}

/*
 * The BCM solution supports two models of the upstream PON interface
 * TM configuration in a dual-managed CPE (HGU) device. Those two models
 * are defined in Device.X_BROADCOM_COM_TM.Owner.
 * - FrontEnd mode, or "CAR mode".
 * - (default) Backhaul mode, or "BBF TR-142 mode".
 * The PON interface TM is managed by CWMP/USP in the FrontEnd mode,
 * by OMCI/OAM in the Backhaul mode.
 *
 * The configuration to the TR-181 DM queue objects is applied to the
 * underlying driver, except the following scenarios. In these exceptions,
 * the TR-181 QoS objects exist in the DM only as reference.
 *  - WAN/LAN queues in the SFU mode.
 *  - WAN queues related to the PON interface in the HGU Backhaul mode.
 */
BOOL isRgTMCtlOwner(tmctl_devType_e devType __attribute__((unused)),
  tmctl_if_t *if_p __attribute__((unused)))
{
    BOOL isOwner = TRUE;

#if (defined (EPON_SFU) || defined (GPON_SFU))
    {
       char type[24] = {0};
       if ((bcmNet_getWanTypeStr(type, sizeof(type)) == 0) 
           && (strcmp(type, "epon") == 0)
           && (devType == TMCTL_DEV_ETH)
           && strstr(if_p->ethIf.ifname, ETH_IFC_STR))
          isOwner = TRUE;
       else
          isOwner = FALSE;
    }
#elif ((defined (EPON_HGU) || defined (GPON_HGU)) && \
  (defined(DMP_X_BROADCOM_COM_GPONWAN_1) || defined(DMP_X_BROADCOM_COM_EPONWAN_1)))
    if ((devType == TMCTL_DEV_ETH) &&
      ((strstr(if_p->ethIf.ifname, GPON_IFC_STR)) ||
      (strstr(if_p->ethIf.ifname, EPON_IFC_STR))))
    {
        if (rut_tmctl_getQueueOwner() == TMCTL_OWNER_BH)
        {
            isOwner = FALSE;
        }
    }
#endif

    return isOwner;
}

static BOOL applyTmctlCfg(tmctl_devType_e devType __attribute__((unused)),
  tmctl_if_t *if_p __attribute__((unused)))
{
    BOOL applyFlag = FALSE;

    if (isRgTMCtlOwner(devType, if_p) == TRUE)
    {
        applyFlag = TRUE;

#ifdef INIT_WAN_QUEUE_ON_LINKUP
#if defined(DMP_X_BROADCOM_COM_GPONWAN_1) || defined(DMP_X_BROADCOM_COM_EPONWAN_1)
        /* Skip WAN queue configuration if L2 link status is down. */
        if ((devType == TMCTL_DEV_ETH) &&
         ((strstr(if_p->ethIf.ifname, GPON_IFC_STR)) ||
         (strstr(if_p->ethIf.ifname, EPON_IFC_STR))))
        {
            BOOL tmConfigured;
            tmctl_getPortTmState(devType, if_p, &tmConfigured);

#ifdef REMOVE_WAN_QUEUE_ON_LINKDOWN
            if (getPonLinkStatusFlag() == FALSE)
#else
            if ((tmConfigured == FALSE) && (getPonLinkStatusFlag() == FALSE))
#endif /* REMOVE_WAN_QUEUE_ON_LINKDOWN */
            {
                applyFlag = FALSE;
            }
        }
#endif /* DMP_X_BROADCOM_COM_GPONWAN_1 || DMP_X_BROADCOM_COM_EPONWAN_1 */
#endif /* INIT_WAN_QUEUE_ON_LINKUP */
    }

    cmsLog_debug("devType=%d, applyFlag=%d", devType, applyFlag);

    return applyFlag;
}

#if defined(DMP_X_BROADCOM_COM_GPONWAN_1) || defined(DMP_X_BROADCOM_COM_EPONWAN_1)
#ifdef INIT_WAN_QUEUE_ON_LINKUP
static BOOL getPonLinkStatusFlag(void)
{
    UBOOL8 upFlag = FALSE;

    if (rut_isWanTypeEpon() == TRUE)
    {
#ifdef DMP_X_BROADCOM_COM_EPONWAN_1
        upFlag = getEponLinkStatusFlag();
#endif /* DMP_X_BROADCOM_COM_EPONWAN_1 */
    }
    else
    {
#ifdef DMP_X_BROADCOM_COM_GPONWAN_1
        upFlag = getGponLinkStatusFlag();
#endif /* DMP_X_BROADCOM_COM_GPONWAN_1 */
    }

    return upFlag;
}
#endif /* INIT_WAN_QUEUE_ON_LINKUP */
#endif /* DMP_X_BROADCOM_COM_GPONWAN_1 || DMP_X_BROADCOM_COM_EPONWAN_1 */

#ifdef DMP_X_BROADCOM_COM_GPONWAN_1
BOOL getGponLinkEnableFlag(void)
{
#if defined(SUPPORT_DM_PURE181)
    InstanceIdStack optIntfIid = EMPTY_INSTANCE_ID_STACK;
    OpticalInterfaceObject *optIntfObj = NULL;
    UBOOL8 enableFlag = FALSE;

    if (rutOptical_getIntfByIfName(GPON_WAN_IF_NAME, &optIntfIid, &optIntfObj) == FALSE)
    {
        cmsLog_error("rutOptical_getIntfByIfName() did not find GPON interface");
        return enableFlag;
    }

    cmsLog_debug("GPON link enable=%d", optIntfObj->enable);
    enableFlag = optIntfObj->enable;
    cmsObj_free((void **) &optIntfObj);
    return enableFlag;
#else
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    WanGponLinkCfgObject *gponLinkCfgP = NULL;
    UBOOL8 enableFlag = FALSE;

    if (rutGpon_getGponLinkByIfName((char*)GPON_WAN_IF_NAME, &iidStack,
      &gponLinkCfgP) != TRUE)
    {
        cmsLog_error("rutGpon_getGponLinkByIfName() failed");
        return enableFlag;
    }

    cmsLog_debug("GPON link enable=%d", gponLinkCfgP->enable);
    enableFlag = gponLinkCfgP->enable;
    cmsObj_free((void**)&gponLinkCfgP);
    return enableFlag;
#endif
}

#ifdef INIT_WAN_QUEUE_ON_LINKUP
static BOOL getGponLinkStatusFlag(void)
{
#if defined(SUPPORT_DM_PURE181)
    InstanceIdStack optIntfIid = EMPTY_INSTANCE_ID_STACK;
    OpticalInterfaceObject *optIntfObj = NULL;
    UBOOL8 upFlag = FALSE;

    if (rutOptical_getIntfByIfName(GPON_WAN_IF_NAME, &optIntfIid, &optIntfObj) == FALSE)
    {
        cmsLog_error("rutOptical_getIntfByIfName() did not find GPON interface");
        return upFlag;
    }

    if (!(cmsUtl_strcmp(optIntfObj->status, MDMVS_UP)) &&
        (optIntfObj->enable == TRUE))
    {
        upFlag = TRUE;
    }

    cmsObj_free((void **) &optIntfObj);
    return upFlag;
#else
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    WanGponLinkCfgObject *gponLinkCfgP = NULL;
    UBOOL8 upFlag = FALSE;

    if (rutGpon_getGponLinkByIfName((char*)GPON_WAN_IF_NAME, &iidStack,
      &gponLinkCfgP) != TRUE)
    {
        cmsLog_error("rutGpon_getGponLinkByIfName() failed");
        return upFlag;
    }

    if ((!cmsUtl_strcmp(gponLinkCfgP->linkStatus, MDMVS_UP)) &&
      (gponLinkCfgP->enable == TRUE))
    {
        upFlag = TRUE;
    }

    cmsObj_free((void**)&gponLinkCfgP);
    return upFlag;
#endif
}
#endif /* INIT_WAN_QUEUE_ON_LINKUP */
#endif /* DMP_X_BROADCOM_COM_GPONWAN_1 */

#ifdef DMP_X_BROADCOM_COM_EPONWAN_1
#ifdef INIT_WAN_QUEUE_ON_LINKUP
static BOOL getEponLinkStatusFlag(void)
{
#if defined(SUPPORT_DM_PURE181)
    InstanceIdStack optIntfIid = EMPTY_INSTANCE_ID_STACK;
    OpticalInterfaceObject *optIntfObj = NULL;
    UBOOL8 upFlag = FALSE;

    if (rutOptical_getIntfByIfName(EPON_WAN_IF_NAME, &optIntfIid, &optIntfObj) == FALSE)
    {
        cmsLog_error("rutOptical_getIntfByIfName() did not find EPON interface");
        return upFlag;
    }

    if (!(cmsUtl_strcmp(optIntfObj->status, MDMVS_UP)) &&
        (optIntfObj->enable == TRUE))
    {
        upFlag = TRUE;
    }

    cmsObj_free((void **) &optIntfObj);
    return upFlag;
#else
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    WanEponLinkCfgObject *eponLinkCfgP = NULL;
    UBOOL8 upFlag = FALSE;

    if (rutEpon_getEponLinkByIfName((char*)EPON_WAN_IF_NAME, &iidStack,
      &eponLinkCfgP) != TRUE)
    {
        cmsLog_error("rutEpon_getEponLinkByIfName() failed");
        return upFlag;
    }

    if ((!cmsUtl_strcmp(eponLinkCfgP->linkStatus, MDMVS_UP)) &&
      (eponLinkCfgP->enable == TRUE))
    {
        upFlag = TRUE;
    }

    cmsObj_free((void**)&eponLinkCfgP);
    return upFlag;
#endif
}
#endif /* INIT_WAN_QUEUE_ON_LINKUP */
#endif /* DMP_X_BROADCOM_COM_EPONWAN_1 */

tmctl_ret_e rutwrap_tmctl_portTmInit(tmctl_devType_e devType,
  tmctl_if_t *if_p, uint32_t cfgFlags)
{
    if (applyTmctlCfg(devType, if_p) == FALSE)
    {
        cmsLog_debug("Skip TMCtl configuration, devType=%d", devType);
        return TMCTL_SUCCESS;
    }
    else
    {
        /* -1 will set num_queues to default */
        return tmctl_portTmInit(devType, if_p, cfgFlags, -1);
    }
}

tmctl_ret_e rutwrap_tmctl_portTmInitExt(tmctl_devType_e devType,
  tmctl_if_t *if_p, uint32_t cfgFlags, int numQueues)
{
    if (applyTmctlCfg(devType, if_p) == FALSE)
    {
        cmsLog_debug("Skip TMCtl configuration, devType=%d", devType);
        return TMCTL_SUCCESS;
    }
    else
    {
        return tmctl_portTmInit(devType, if_p, cfgFlags, numQueues);
    }
}

tmctl_ret_e rutwrap_tmctl_portTmUninit(tmctl_devType_e devType,
  tmctl_if_t *if_p)
{
    if (isRgTMCtlOwner(devType, if_p) == FALSE)
    {
        cmsLog_debug("Skip TMCtl configuration, devType=%d", devType);
        return TMCTL_SUCCESS;
    }
    else
    {
        return tmctl_portTmUninit(devType, if_p);
    }
}

tmctl_ret_e rutwrap_tmctl_getQueueCfg(tmctl_devType_e devType,
  tmctl_if_t *if_p, int queueId, tmctl_queueCfg_t *qcfg_p)
{
    if (applyTmctlCfg(devType, if_p) == FALSE)
    {
        cmsLog_debug("Skip TMCtl configuration, devType=%d", devType);
        return TMCTL_SUCCESS;
    }
    else
    {
        return tmctl_getQueueCfg(devType, if_p, queueId, qcfg_p);
    }
}

tmctl_ret_e rutwrap_tmctl_delQueueCfg(tmctl_devType_e devType,
  tmctl_if_t *if_p, int queueId)
{
    if (applyTmctlCfg(devType, if_p) == FALSE)
    {
        cmsLog_debug("Skip TMCtl configuration, devType=%d", devType);
        return TMCTL_SUCCESS;
    }
    else
    {
        return tmctl_delQueueCfg(devType, if_p, queueId);
    }
}

tmctl_ret_e rutwrap_tmctl_getPortShaper(tmctl_devType_e devType,
  tmctl_if_t *if_p, tmctl_shaper_t *shaper_p)
{
    if (applyTmctlCfg(devType, if_p) == FALSE)
    {
        cmsLog_debug("Skip TMCtl configuration, devType=%d", devType);
        return TMCTL_SUCCESS;
    }
    else
    {
        return tmctl_getPortShaper(devType, if_p, shaper_p);
    }
}

tmctl_ret_e rutwrap_tmctl_setPortShaper(tmctl_devType_e devType,
  tmctl_if_t *if_p, tmctl_shaper_t *shaper_p)
{
    if (applyTmctlCfg(devType, if_p) == FALSE)
    {
        cmsLog_debug("Skip TMCtl configuration, devType=%d", devType);
        return TMCTL_SUCCESS;
    }
    else
    {
        shaper_p->overhead = TMCTL_SHAPER_OH_UNKNOWN;
        return tmctl_setPortShaper(devType, if_p, shaper_p);
    }
}

tmctl_ret_e rutwrap_tmctl_getQueueDropAlg(tmctl_devType_e devType,
  tmctl_if_t *if_p, int queueId, tmctl_queueDropAlg_t *dropAlg_p)
{
    if (applyTmctlCfg(devType, if_p) == FALSE)
    {
        cmsLog_debug("Skip TMCtl configuration, devType=%d", devType);
        return TMCTL_SUCCESS;
    }
    else
    {
        return tmctl_getQueueDropAlg(devType, if_p, queueId, dropAlg_p);
    }
}

tmctl_ret_e rutwrap_tmctl_setQueueDropAlg(tmctl_devType_e devType,
  tmctl_if_t *if_p, int queueId, tmctl_queueDropAlg_t *dropAlg_p)
{
    if (applyTmctlCfg(devType, if_p) == FALSE)
    {
        cmsLog_debug("Skip TMCtl configuration, devType=%d", devType);
        return TMCTL_SUCCESS;
    }
    else
    {
        return tmctl_setQueueDropAlg(devType, if_p, queueId, dropAlg_p);
    }
}

tmctl_ret_e rutwrap_tmctl_getQueueStats(tmctl_devType_e devType,
  tmctl_if_t *if_p, int queueId, tmctl_queueStats_t *stats_p)
{
    if (applyTmctlCfg(devType, if_p) == FALSE)
    {
        cmsLog_debug("Skip TMCtl configuration, devType=%d", devType);
        return TMCTL_SUCCESS;
    }
    else
    {
        return tmctl_getQueueStats(devType, if_p, queueId, stats_p);
    }
}

tmctl_ret_e rutwrap_tmctl_getPortTmParms(tmctl_devType_e devType,
  tmctl_if_t *if_p, tmctl_portTmParms_t *tmParms_p)
{
    if (applyTmctlCfg(devType, if_p) == FALSE)
    {
        cmsLog_debug("Skip TMCtl configuration, devType=%d", devType);
        return TMCTL_SUCCESS;
    }
    else
    {
        return tmctl_getPortTmParms(devType, if_p, tmParms_p);
    }
}

tmctl_ret_e rutwrap_tmctl_setQueueCfg(tmctl_devType_e devType,
  tmctl_if_t *if_p, tmctl_queueCfg_t *qcfg_p)
{
    if (applyTmctlCfg(devType, if_p) == FALSE)
    {
        cmsLog_debug("Skip TMCtl configuration, devType=%d", devType);
        return TMCTL_SUCCESS;
    }
    else
    {
        tmctl_adapt_prio(devType, if_p, &qcfg_p->priority);
        return tmctl_setQueueCfg(devType, if_p, qcfg_p);
    }
}

tmctl_ret_e rutwrap_tmctl_setQueueDropAlgExt(tmctl_devType_e devType,
  tmctl_if_t *if_p, int queueId, tmctl_queueDropAlg_t *dropAlg_p)
{
    if (applyTmctlCfg(devType, if_p) == FALSE)
    {
        cmsLog_debug("Skip TMCtl configuration, devType=%d", devType);
        return TMCTL_SUCCESS;
    }
    else
    {
        return tmctl_setQueueDropAlgExt(devType, if_p, queueId, dropAlg_p);
    }
}

tmctl_ret_e rutwrap_tmctl_setQueueSize(tmctl_devType_e devType,
  tmctl_if_t *if_p, int queueId, int size)
{
    if (applyTmctlCfg(devType, if_p) == FALSE)
    {
        cmsLog_debug("Skip TMCtl configuration, devType=%d", devType);
        return TMCTL_SUCCESS;
    }
    else
    {
        return tmctl_setQueueSize(devType, if_p, queueId, size);
    }
}

tmctl_ret_e rutwrap_tmctl_setPortState(tmctl_devType_e devType,
  tmctl_if_t *if_p, BOOL state)
{
    if (applyTmctlCfg(devType, if_p) == FALSE)
    {
        cmsLog_debug("Skip TMCtl configuration, devType=%d", devType);
        return TMCTL_SUCCESS;
    }
    else
    {
        return tmctl_setPortState(devType, if_p, state);
    }
}

tmctl_ret_e rutwrap_tmctl_createPolicer(tmctl_policer_t *policer_p)
{
   return tmctl_createPolicer(policer_p);
}

tmctl_ret_e rutwrap_tmctl_modifyPolicer(tmctl_policer_t *policer_p)
{
	return tmctl_modifyPolicer(policer_p);
}

tmctl_ret_e rutwrap_tmctl_deletePolicer(int policerId)
{
	return tmctl_deletePolicer(policerId);
}

tmctl_ret_e rutwrap_tmctl_addMirror(tmctl_devType_e devType,
  tmctl_if_t* if_p, tmctl_mirror_op_e op, tmctl_ethIf_t destIf)
{
    return tmctl_addMirror(devType, if_p, op, destIf, 0);
}

tmctl_ret_e rutwrap_tmctl_delMirror(tmctl_devType_e devType,
  tmctl_mirror_op_e op, tmctl_if_t* if_p)
{
    return tmctl_delMirror(devType, op, if_p);
}

CmsRet rutwrap_tmctl_GetDevInfoByIfName(const char *l2ifname,
  tmctl_devType_e *devType_p, tmctl_if_t *if_p)
{
   if (cmsUtl_strstr(l2ifname, ETH_IFC_STR))
   {
      *devType_p = TMCTL_DEV_ETH;
      if_p->ethIf.ifname = l2ifname;
   }
   else if (cmsUtl_strstr(l2ifname, GPON_IFC_STR))
   {
      /* in HGU mode, we configur GPON interface by using a ETH type */
      *devType_p = TMCTL_DEV_ETH;
      if_p->ethIf.ifname = l2ifname;
   }
   else if (cmsUtl_strstr(l2ifname, EPON_IFC_STR))
   {
      /* TODO: filled interface infomation depends on device type */
      *devType_p = TMCTL_DEV_EPON;
      if_p->ethIf.ifname = l2ifname;
   }
   else if (cmsUtl_strstr(l2ifname, ATM_IFC_STR) || cmsUtl_strstr(l2ifname, PTM_IFC_STR) || cmsUtl_strstr(l2ifname, IPOA_IFC_STR))
   {
      *devType_p = TMCTL_DEV_XTM;
      if_p->xtmIf.ifname = l2ifname;
   }
   else
      return CMSRET_INVALID_ARGUMENTS;

   return CMSRET_SUCCESS;
}

#endif /* SUPPORT_TMCTL */
