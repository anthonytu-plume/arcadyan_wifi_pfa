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
*      OMCI Wrapper (OW) System Configuration/Adaptation Layer (SAL)
*      implementation.
*
*      Notes:
*       - A function in rutapi_bcm_.c is either common to CMS/BDK, or is
*         a wrapper to the CMS/BDK-specific implementation.
*       - A function in rutapi_cms_.c is CMS-specific.
*
*****************************************************************************/

#if defined(OMCISAL_GPONDM_1)

/* ---- Include Files ----------------------------------------------------- */

#include <pthread.h>
#include <fcntl.h>
#include "owsvc_api.h"
#include "owrut_proc.h"
#include "omcicfg_defs.h"
#include "owrut_cmsdefs.h"
#include "omci_objectid.h"
#include "owrut_bcmapi.h"
#include "owrut_cmsapi.h"
#include "owrut_bdkapi.h"
#include "owrut_util.h"
#include "owrut_dm_wrap.h"
#include "owrut_ldb.h"
#include "owrut_l3.h"

/* CMS/BDK-specific header files. */
#include "cms_core.h"
#include "rut_util.h"
#include "rut_iptables.h"   /* Header file for both iptables and nftables. */


/* ---- Private Constants and Types --------------------------------------- */

#ifdef OMCI_PROFILING_ENABLE
typedef struct
{
    CmsTimestamp lockTms;
    CmsTimestamp unlockTms;
} rutCmsMutexInfo_t;
#endif /* OMCI_PROFILING_ENABLE */


/* ---- Macro API definitions --------------------------------------------- */

#define getTcOperStatus()       (tcOperStatusUp)
#define getOmciOperStatus()     (omciOperStatusUp)
#define setTcOperStatus(s)      {tcOperStatusUp = s;}
#define setOmciOperStatus(s)    {omciOperStatusUp = s;}

#define getTcOperStatusFromIfStatus(s)  (s == GPONIF_STATUS_UP)? TRUE : FALSE

/*
 * Combined GPON service operational status, the single source of truth
 * used by both owapi_rut_updateTcLayerStatus() and
 * owapi_rut_updateOmciOperStatus() to decide what gets written to the VEIP
 * oper-status DB attribute and notified to BDK/ssk (gated via
 * lastNotifiedGponSvcStatus below). Normally requires both the TC layer
 * and the OMCI layer to be up.
 *
 * Define OMCI_IGNORE_TCLAYER_STATUS for standalone/lab builds with no real
 * PON link (and therefore no TC-layer status updates ever arrive): the
 * combined status then tracks the OMCI layer alone, so OMCI-driven WAN
 * service exercising still works without a live fiber/OLT.
 */
#if defined(OMCI_IGNORE_TCLAYER_STATUS)
#define getCombinedGponSvcStatus() (getOmciOperStatus())
#else
#define getCombinedGponSvcStatus() (getTcOperStatus() && getOmciOperStatus())
#endif /* OMCI_IGNORE_TCLAYER_STATUS */


/* ---- Private Function Prototypes --------------------------------------- */

static void initLoggingFromConfig(UBOOL8 useConfiguredLogLevel);


/* ---- Private Variables ------------------------------------------------- */

rutCmsCxt_t RutCmsCxt;

/*
 * The CMS message handle used here can be shared among OMCI threads, the
 * one in OMCID is used by the main thread only.
 */
static void *rutCmsMsgHandle = NULL;

/*
 * The lock prevents multiple threads from accessing CMS or using the
 * same rutCmsMsgHandle in the same time.
 */
static pthread_mutex_t omciCmsMutex = PTHREAD_MUTEX_INITIALIZER;
#ifdef OMCI_PROFILING_ENABLE
static rutCmsMutexInfo_t rutCmsMutexInfo;
#endif /* OMCI_PROFILING_ENABLE */

/*
 * Locally maintained TC and OMCI operational status (no need to look up
 * the GPON DB).
 */
static UBOOL8 tcOperStatusUp = FALSE;
static UBOOL8 omciOperStatusUp = FALSE;

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
/*
 * Combined (tcOperStatus && omciOperStatus) value last sent.
 * Used to suppress redundant/contradictory WAN service notifications
 * when TC-layer and OMCI-layer status updates do not actually change
 * the combined operational status.
 */
static UBOOL8 lastNotifiedGponSvcStatus = FALSE;
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  omciCmsAcquireLock
*  PURPOSE:   Acquire the OMCI CMS lock.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet omciCmsAcquireLock(void)
{
    CmsRet ret = CMSRET_SUCCESS;

    pthread_mutex_lock(&omciCmsMutex);

    if ((ret = cmsLck_acquireLockWithTimeout(OMCIAPP_LOCK_TIMEOUT))
      != CMSRET_SUCCESS)
    {
        cmsLck_dumpInfo();
        omciLog_error("Problem obtaining lock: ret=%d", ret);
        pthread_mutex_unlock(&omciCmsMutex);
    }

#ifdef OMCI_PROFILING_ENABLE
    cmsTms_get(&rutCmsMutexInfo.lockTms);
#endif /* OMCI_PROFILING_ENABLE */

    /* coverity[missing_unlock] */
    return ret;
}

/*****************************************************************************
*  FUNCTION:  omciCmsReleaseLock
*  PURPOSE:   Release the OMCI CMS lock.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
#ifdef OMCI_PROFILING_ENABLE
CmsRet omciCmsReleaseLock_trace(const char *funcName)
#else /* OMCI_PROFILING_ENABLE */
CmsRet omciCmsReleaseLock(void)
#endif /* OMCI_PROFILING_ENABLE */
{
#ifdef OMCI_PROFILING_ENABLE
    UINT32 deltaMs = 0;

    /* coverity[missing_lock] */
    cmsTms_get(&rutCmsMutexInfo.unlockTms);
    deltaMs = cmsTms_deltaInMilliSeconds(&rutCmsMutexInfo.unlockTms,
      &rutCmsMutexInfo.lockTms);
    if (deltaMs >= RUTCMS_MUTEX_TIMER_MAX)
    {
        omciPrintf("[OMCIPROF] %s: long rutcms lock time %d ms\n",
          funcName, deltaMs);
    }
#endif /* OMCI_PROFILING_ENABLE */

    cmsLck_releaseLock();

    pthread_mutex_unlock(&omciCmsMutex);

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_cxtInit
*  PURPOSE:   Initialize the OMCI context to be used by the RUT.
*  PARAMETERS:
*      rutCxtP - pointer to the OMCI context.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owapi_rut_cxtInit(omciRutCxt *rutCxtP)
{
    const char *busName = GPON_MSG_BUS;
    CmsRet ret = CMSRET_SUCCESS;
    CmsMsgHeader *buf = NULL;
    MdmInitConfig mdmConfig = {0};

    if (rutCxtP->cms.isDistributedMdm == FALSE)
    {
        ret = cmsMsg_init(EID_OMCIPMD, &rutCmsMsgHandle);
    }
    else
    {
        ret = cmsMsg_initOnBus(EID_OMCIPMD, 0, busName, &rutCmsMsgHandle);
    }

    if (ret != CMSRET_SUCCESS)
    {
        omciLog_error("msg initialization failed, ret=%d", ret);
        return;
    }

    ret = cmsMsg_receiveWithTimeout(rutCmsMsgHandle, &buf, 100);
    if (ret == CMSRET_SUCCESS)
    {
        /*
         * Don't normally expect to get any messages here, but if we do,
         * just throw it away.
         */
        omciLog_debug("Get msgType %x during cmsMsg_init", buf->type);
        cmsMem_free(buf);
    }

    RutCmsCxt.eid = EID_OMCIPMD;
    RutCmsCxt.msgHandle = rutCmsMsgHandle;

    if (rutCxtP->cms.isDistributedMdm == FALSE)
    {
        ret = cmsMdm_init(RutCmsCxt.eid, RutCmsCxt.msgHandle,
          &rutCxtP->cms.shmId);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("cmsMdm_init failed, ret=%d", ret);
        }
    }
    else
    {
        mdmConfig.shmAttachAddr = (void*)MDM_SHM_ATTACH_ADDR_GPON;
        mdmConfig.lockKeyOffset = GPON_KEY_OFFSET;
        mdmConfig.eid = EID_OMCIPMD;
        mdmConfig.mgmtEid = EID_GPON_HAL_THREAD;
        ret = cmsMdm_initWithConfig(&mdmConfig, RutCmsCxt.msgHandle,
          &rutCxtP->cms.shmId);
        if (ret != CMSRET_SUCCESS)
        {
            omciLog_error("cmsMdm_initWithConfig() failed, ret=%d", ret);
        }
    }

    initLoggingFromConfig(rutCxtP->useConfiguredLogLevel);
}

/*****************************************************************************
*  FUNCTION:  initLoggingFromConfig
*  PURPOSE:   Initialize logging level.
*  PARAMETERS:
*      useConfiguredLogLevel - true: use MDMOID_OMCID_CFG defined log level.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
static void initLoggingFromConfig(UBOOL8 useConfiguredLogLevel)
{
    OmcidCfgObject *obj = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    CmsLogLevel logLevel;
    CmsLogDestination cmsLogDest;
    CmsRet ret = CMSRET_SUCCESS;

    if ((ret = omciCmsAcquireLock()) != CMSRET_SUCCESS)
    {
        omciLog_error("failed to get lock, ret=%d", ret);
        return;
    }

    if ((ret = cmsObj_get(MDMOID_OMCID_CFG, &iidStack, 0, (void**)&obj))
      != CMSRET_SUCCESS)
    {
        omciLog_error("get OMCID_CFG object failed, ret=%d", ret);
    }
    else
    {
        if (useConfiguredLogLevel)
        {
            logLevel = cmsUtl_logLevelStringToEnum(obj->loggingLevel);
            cmsLog_setLevel(logLevel);
            bcmuLog_setLevel((UINT32)logLevel);
        }

        cmsLogDest = cmsUtl_logDestinationStringToEnum(obj->loggingDestination);
        cmsLog_setDestination(cmsLogDest);
        bcmuLog_setDestMask(cmsLog_dest_to_mask(cmsLogDest));

        cmsObj_free((void**)&obj);
    }

    omciCmsReleaseLock();
}

/*****************************************************************************
*  FUNCTION:  dmBCM_init
*  PURPOSE:   Update OmciSysConf parameters. Also initialize the data model.
*  PARAMETERS:
*      omciCfgDataP - pointer to OmciSysConf.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet dmBCM_init(OmciSysConf *omciCfgDataP)
{
    dmBCM_updateOmciSysCfg(omciCfgDataP);

    (void)dmPON_initDataModel(omciCfgDataP);

    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_exit
*  PURPOSE:   Announce OMCID process exit to external modules.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet owapi_rut_exit(void)
{
    /* Add necessary logic here when omcid exits. */
    return CMSRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_deleteAllGemData
*  PURPOSE:   Bulk-delete all GEM port objects from the GPON DB.
*  PARAMETERS:
*      None.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      Called during MIB reset to clear the GEM DB in O(N) instead of
*      issuing N individual ldb_delCommonGponObject() calls (O(N^2)).
*****************************************************************************/
CmsRet owapi_rut_deleteAllGemData(void)
{
    return dmPON_deleteAllGemDataInDb();
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_updateOpticalTrxData
*  PURPOSE:   Update the optical transceiver data.
*  PARAMETERS:
*      opticalTrxDataP - pointer to the optical transceiver data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owapi_rut_updateOpticalTrxData(GponOpticalTrxData *opticalTrxDataP)
{
    dmPON_updateOpticalTrxDataInDb(opticalTrxDataP);
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_updateDfltMibData
*  PURPOSE:   Update the static OMCI MIB data in the GPON DB.
*  PARAMETERS:
*      dlftMibDataP - pointer to the static OMCI MIB data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owapi_rut_updateDfltMibData(OmciDfltMibData *dlftMibDataP)
{
    dmPON_updateDfltMibInDb(dlftMibDataP);
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_updateOmciEthFlows
*  PURPOSE:   Update OMCI ethFlow data.
*  PARAMETERS:
*      ethFlowsP - pointer to the OMCI ethFlow data.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owapi_rut_updateOmciEthFlows(OmciEthFlows *ethFlowsP)
{
    dmPON_updateOmciEthFlowsInDb(ethFlowsP);
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_getXponCfgData
*  PURPOSE:   Get configurable (RW) parameters from the XPON DM.
*  PARAMETERS:
*      xponCfgP - pointer to the XPON data model configuration data.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet owapi_rut_getXponCfgData(OmciXponCfgParams *xponCfgP)
{
    CmsRet ret = CMSRET_SUCCESS;

    ret = dmPON_getCfgDataInDb(xponCfgP);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  sendGponOmciOperStatusMsg
*  PURPOSE:   Notify external Gateway module about the GPON/OMCI operational
*             status.
*  PARAMETERS:
*      operStatus - TRUE: up, FALSE: down.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
void sendGponOmciOperStatusMsg(UBOOL8 operStatus __attribute__((unused)))
{
#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)

    OmciServiceMsgBody svcMsg = {0};

    /* Notify external Gateway module. */

    svcMsg.serviceParams.serviceStatus = operStatus;

    /* Use fixed values for the rest. */
    cmsUtl_strncpy(svcMsg.l2Ifname, OMCI_VEIP_IF_NAME, CMS_IFNAME_LENGTH);
    svcMsg.serviceParams.pbits = -1;
    svcMsg.serviceParams.vlanId = -1,
    svcMsg.linkParams.gemPortIndex = (UINT32)OMCI_DONT_CARE;
    svcMsg.linkParams.portID = (UINT16)OMCI_DONT_CARE;
    svcMsg.linkParams.flowDirection = OMCI_FLOW_BOTH;
    svcMsg.linkParams.serviceType = OMCI_SERVICE_UNICAST;

#ifdef BRCM_CMS_BUILD
    cms_sendOmciServiceInfoMsg(&svcMsg);
#else /* BRCM_CMS_BUILD */
    bdk_sendOmciServiceInfoMsg(&svcMsg);
#endif /* BRCM_CMS_BUILD */

#endif /* BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */

    salTrace("sendOmciServiceInfoMsg, operStatus=%d\n", operStatus);
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_updateTcLayerStatus
*  PURPOSE:   Update the TC layer status.
*  PARAMETERS:
*      tcStatusP - pointer to the TC layer status.
*      alarmMapP - pointer to the TC layer alarm map.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owapi_rut_updateTcLayerStatus(GponOnuTcLayerStatus *tcStatusP,
  UINT32 *alarmMapP)
{
    UBOOL8 tcOperStatus = FALSE;

    if (tcStatusP != NULL)
    {
        tcOperStatus = getTcOperStatusFromIfStatus(tcStatusP->ifStatus);
        setTcOperStatus(tcOperStatus);
        dmPON_updateTcLayerStatusInDb(tcStatusP);

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
        {
            /* Use the combined (TC layer && OMCI layer) status. */
            UBOOL8 combinedOperStatus = getCombinedGponSvcStatus();

            dmPON_updateVeipOperStatusInDb(combinedOperStatus);

#if defined(SUPPORT_DM_PURE181) || !defined(OMCI_PER_WAN_SERVICE_NOTIFY_ENABLED)
            /*
             * Gate on the shared lastNotifiedGponSvcStatus latch,
             * call sendGponOmciOperStatusMsg() only when the
             * combined status flips.
             */
            omciLog_notice("combinedOperStatus=%d, lastNotifiedGponSvcStatus=%d\n",
              combinedOperStatus, lastNotifiedGponSvcStatus);

            if (combinedOperStatus != lastNotifiedGponSvcStatus)
            {
                sendGponOmciOperStatusMsg(combinedOperStatus);
                lastNotifiedGponSvcStatus = combinedOperStatus;
            }
#endif
        }
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
    }

    if (alarmMapP != NULL)
    {
        dmPON_updateTcLayerAlarmsInDb(alarmMapP);
    }
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_updateOmciOperStatus
*  PURPOSE:   Update OMCI stack operational status.
*  PARAMETERS:
*      operStatus - TRUE: up, the ONU has been provisioned at OMCI level, and
*        there is at least one valid GEM/UNI path in the OMCI data model;
*        FALSE: down.
*  RETURNS:
*      None.
*  NOTES:
*      The handling of the service info message (OMCI -> SSK) has two different
*      implementations.
*      - TR-98 (and when OMCI_PER_WAN_SERVICE_NOTIFY_ENABLED is defined):
*        SSK compares the VID/pbit in the service info message
*        with the WAN interface VID/pbit. One particular OMCI configuration
*        may bring up interface WAN1, WAN2, but not interface WAN3.
*      - TR-98 (and when OMCI_PER_WAN_SERVICE_NOTIFY_ENABLED is undefined) or
*        TR-181:
*        SSK does not compare the VID/pbit, it just updates the
*        optical interface status to up/down. One particular OMCI
*        configuration will bring up or down all WAN interfaces.
*****************************************************************************/
void owapi_rut_updateOmciOperStatus(UBOOL8 operStatus)
{
    setOmciOperStatus(operStatus);

    dmPON_updateOmciOperStatusInDb(operStatus);
#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
    {
        /* Use the combined (TC layer && OMCI layer) status. */
        UBOOL8 combinedOperStatus = getCombinedGponSvcStatus();

        dmPON_updateVeipOperStatusInDb(combinedOperStatus);

#if defined(SUPPORT_DM_PURE181) || !defined(OMCI_PER_WAN_SERVICE_NOTIFY_ENABLED)
        /*
         * Gate on the shared lastNotifiedGponSvcStatus latch,
         * call sendGponOmciOperStatusMsg() only when the
         * combined status flips.
         */
        omciLog_notice("combinedOperStatus=%d, lastNotifiedGponSvcStatus=%d\n",
          combinedOperStatus, lastNotifiedGponSvcStatus);

        if (combinedOperStatus != lastNotifiedGponSvcStatus)
        {
            sendGponOmciOperStatusMsg(combinedOperStatus);
            lastNotifiedGponSvcStatus = combinedOperStatus;
        }
#endif
    }
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_updateOmciCfg
*  PURPOSE:   Handle the OMCI MIB update.
*  PARAMETERS:
*      rcIdP - pointer to resource id.
*      salParamsP - pointer to update parameters.
*  RETURNS:
*      None.
*  NOTES:
*      None.
*****************************************************************************/
void owapi_rut_updateOmciCfg(OwSalResourceId *rcIdP,
  OwSalUpdateParams *salParamsP)
{
    CmsRet ret = CMSRET_SUCCESS;

    switch (rcIdP->oidMeId.oid)
    {
        case MDMOID_ANI_G:
        {
            ret = dmPON_updateOmciAniCfgInDb(&(salParamsP->aniCfg));
            salCtlTrace("updateOmciAniCfg, ret=%d\n", ret);
            break;
        }
        case MDMOID_SOFTWARE_IMAGE:
        {
            OmciSwImgId swId;

            swId.slotNo = 0;
            swId.id = rcIdP->oidMeId.meId;

            ret = dmPON_updateOmciSwImgInfoInDb(swId, &(salParamsP->swImgInfo));
            salCtlTrace("updateOmciSwImgInfo, ret=%d\n", ret);
            break;
        }
        case MDMOID_VIRTUAL_ETHERNET_INTERFACE_POINT:
        case MDMOID_PPTP_ETHERNET_UNI:
        {
            ret = dmPON_updateOmciVeipCfgInDb(&(salParamsP->uniCfg));
            salCtlTrace("updateOmciVeipCfg, ret=%d\n", ret);
            break;
        }
        case MDMOID_GEM_PORT_NETWORK_CTP:
        {
            ret = dmPON_updateOmciGemDataInDb(rcIdP->gemKey.gemPortId,
              &(salParamsP->gemCfg));
            salCtlTrace("updateGemData, gemPortId=%u, ret=%d\n",
              rcIdP->gemKey.gemPortId, ret);
            break;
        }
#ifdef OMCI_TR69_DUAL_STACK
        case MDMOID_TR069_MANAGEMENT_SERVER:
        {
            OmciAcsCfg *acsCfgP = &(salParamsP->acsCfg);

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
            ret = dmPON_updateTr069MgmtServerInDb(rcIdP->oidMeId.meId,
              acsCfgP);
#else /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */
#if defined(BRCM_CMS_BUILD)
            if ((acsCfgP->action == OMCI_ACTION_EDIT) &&
              ((acsCfgP->linkedMe.oid == MDMOID_IP_HOST_CONFIG_DATA) ||
              (acsCfgP->linkedMe.oid == MDMOID_IPV6_HOST_CONFIG_DATA)))
            {
                ret = cms_updateAcsCfg(acsCfgP->linkedMe.oid,
                  acsCfgP->linkedMe.meId, acsCfgP->acsP,
                  acsCfgP->usernameP, acsCfgP->passwordP);
            }
#endif /* BRCM_CMS_BUILD */
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

            salCtlTrace("updateAcsCfg, linkedMe(%d,%u), action=%d,\n"
              "enable=%d, tag=%u, acsP=%s, ret=%d\n",
              acsCfgP->linkedMe.oid, acsCfgP->linkedMe.meId,
              acsCfgP->action, acsCfgP->enable, acsCfgP->associatedTag,
              acsCfgP->acsP, ret);
            break;
        }
#endif /* OMCI_TR69_DUAL_STACK */
        default:
        {
            omciLog_error("Unknown oid=%d", rcIdP->oidMeId.oid);
            break;
        }
    }
}

/*****************************************************************************
*  FUNCTION:  owapi_rut_sendServiceInfoMsg
*  PURPOSE:   Notify external Gateway module about the GPON WAN service update.
*  PARAMETERS:
*      pService - pointer to OmciServiceMsgBody.
*      sendFlags - WAN service update flags.
*  RETURNS:
*      CmsRet.
*  NOTES:
*      None.
*****************************************************************************/
CmsRet owapi_rut_sendServiceInfoMsg(const OmciServiceMsgBody *pService
  __attribute__((unused)), UINT8 sendFlags __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1

    if (sendFlags == OMCI_RG_NOTIFY_FLAG_WANIF_FORCE)
    {
        sendGponOmciOperStatusMsg(getOmciOperStatus());
        return CMSRET_SUCCESS;
    }

#if defined(BRCM_CMS_BUILD)
#if defined(SUPPORT_DM_LEGACY98) || defined(SUPPORT_DM_HYBRID)
#if defined(OMCI_PER_WAN_SERVICE_NOTIFY_ENABLED)
    cms_sendOmciServiceInfoMsg(pService);
#endif /* OMCI_PER_WAN_SERVICE_NOTIFY_ENABLED */
#endif /* SUPPORT_DM_LEGACY98 || SUPPORT_DM_HYBRID */
#endif /* BRCM_CMS_BUILD */

#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

    return ret;
}

#endif /* OMCISAL_GPONDM_1 */
