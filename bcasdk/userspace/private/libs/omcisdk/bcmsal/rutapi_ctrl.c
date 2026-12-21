/***********************************************************************
 *
 *  Copyright (c) 2022 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:omcid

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
*      implementation that invokes handler functions for each SAL API.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owsvc_api.h"
#include "omci_objectid.h"
#include "owrut_api.h"
#include "owrut_util.h"
#include "owrut_proc.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */

#define retOnInvalidArg(_arg) \
  if ((_arg) == NULL) \
  { \
        omciLog_error("Invalid input, %s is NULL", (#_arg)); \
        return BCMRET_INVALID_ARGUMENTS; \
  }


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  owsal_init
*  PURPOSE:   Initialize the OMCI context to be used by the SAL.
*  PARAMETERS:
*      rutCxtP - pointer to the OMCI context.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owsal_init(omciRutCxt *rutCxtP)
{
    owapi_rut_cxtInit(rutCxtP);

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  owsal_exit
*  PURPOSE:   Announce OMCID process exit to external modules.
*  PARAMETERS:
*      None.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owsal_exit(void)
{
    return (BcmRet)owapi_rut_exit();
}

/*****************************************************************************
*  FUNCTION:  owsal_action
*  PURPOSE:   Perform actions requested by OMCID.
*  PARAMETERS:
*      actionType - action type.
*      actionParamsP - pointer to action parameters.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owsal_action(eOwSalActionType actionType, OwSalActionParams *actionParamsP)
{
    BcmRet ret = BCMRET_SUCCESS;

    switch (actionType)
    {
        case OWSAL_ACTION_KILLPROC:
        {
            OmciProcessParams *processParamsP = NULL;

            retOnInvalidArg(actionParamsP);
            processParamsP = &(actionParamsP->processParams);
            owapi_rut_terminateProcess(processParamsP->pid);
            salCtlTrace("actionType=KILLPROC, pid=%d\n", processParamsP->pid);
            break;
        }
        case OWSAL_ACTION_REBOOT:
        {
            OmciRebootInfo *rebootParamsP = NULL;

            retOnInvalidArg(actionParamsP);
            rebootParamsP = &(actionParamsP->rebootParams);
            owapi_rut_reboot(rebootParamsP);
            salCtlTrace("actionType=REBOOT\n");
            break;
        }
        case OWSAL_ACTION_RESETCONFIG:
        {
            ret = (BcmRet)owapi_rut_invalidateConfigFlash();
            salCtlTrace("actionType=RESETCONFIG, ret=%d\n", ret);
            break;
        }
        case OWSAL_ACTION_RESTARTMCAST:
        {
            ret = (BcmRet)owapi_rut_reloadMcastCtrl();
            salCtlTrace("actionType=RESTARTMCAST, ret=%d\n", ret);
            break;
        }
        case OWSAL_ACTION_STARTPING:
        {
            OmciL3TestParams *l3TestParamsP = NULL;

            retOnInvalidArg(actionParamsP);
            l3TestParamsP = &(actionParamsP->l3TestParams);
            l3TestParamsP->pid = owapi_rut_startPing(l3TestParamsP->cmdP);
            salCtlTrace("actionType=PING, cmdP=%s, pid=%d\n",
              l3TestParamsP->cmdP, l3TestParamsP->pid);
            break;
        }
        case OWSAL_ACTION_STARTTRACEROUTE:
        {
            OmciL3TestParams *l3TestParamsP = NULL;

            retOnInvalidArg(actionParamsP);
            l3TestParamsP = &(actionParamsP->l3TestParams);
            l3TestParamsP->pid = owapi_rut_startTraceroute(l3TestParamsP->cmdP);
            salCtlTrace("actionType=TRACEROUTE, cmdP=%s, pid=%d\n",
              l3TestParamsP->cmdP, l3TestParamsP->pid);
            break;
        }
        case OWSAL_ACTION_SYSTEMACTION:
        {
            OmciSysActionParams *sysActionParamsP = NULL;

            retOnInvalidArg(actionParamsP);
            sysActionParamsP = &(actionParamsP->sysActionParams);
            if (sysActionParamsP->timeoutFlag == TRUE)
            {
                ret = (BcmRet)owapi_rut_doSystemActionWithTimeout(
                  sysActionParamsP->taskP, sysActionParamsP->cmdP);
            }
            else
            {
                owapi_rut_doSystemAction(sysActionParamsP->taskP,
                  sysActionParamsP->cmdP);
            }
            salCtlTrace("actionType=SYSTEMACTION, taskP=%s, cmdP=%s, ret=%d\n",
              sysActionParamsP->taskP, sysActionParamsP->cmdP, ret);
            break;
        }
        default:
        {
            omciLog_error("Unknown actionType=%d", actionType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owsal_event
*  PURPOSE:   Publish events from OMCID.
*  PARAMETERS:
*      eventType - event type.
*      eventParamsP - pointer to event parameters.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owsal_event(eOwSalEventType eventType, OwSalEventParams *eventParamsP)
{
    BcmRet ret = BCMRET_SUCCESS;

    switch (eventType)
    {
        case OWSAL_EVENT_MIBRESET:
        {
            ret = (BcmRet)owapi_rut_announceMibreset();
            salCtlTrace("eventType=MIBRESET, ret=%d\n", ret);
            break;
        }
        case OWSAL_EVENT_L2SVCSTATUS:
        {
            OmciL2ServiceParams *l2SvcParamsP = NULL;

            retOnInvalidArg(eventParamsP);
            l2SvcParamsP = &(eventParamsP->l2SvcParams);
            ret = (BcmRet)owapi_rut_sendServiceInfoMsg(
              &(l2SvcParamsP->serviceInfo),
              l2SvcParamsP->sendFlags);
            salCtlTrace("eventType=L2SVCSTATUS, sendFlags=%d, ret=%d\n",
              l2SvcParamsP->sendFlags, ret);
            break;
        }
        default:
        {
            omciLog_error("Unknown eventType=%d", eventType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owsal_actionSwdl
*  PURPOSE:   Perform software download actions requested by OMCID.
*  PARAMETERS:
*      actionType - action type.
*      swId - software image instance id.
*      actionParamsP - pointer to action parameters.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owsal_actionSwdl(eOwSalActionSwdlType actionType, OmciSwImgId swId,
  OwSalActionSwdlParams *actionParamsP)
{
    BcmRet ret = BCMRET_SUCCESS;

    retOnInvalidArg(actionParamsP);

    switch (actionType)
    {
        case OWSAL_ACTSWDL_START:
        {
            OmciStartSwdlParams *startSwdlParamsP =
              &(actionParamsP->startSwdlParams);

            ret = (BcmRet)owapi_rut_startSwdl(swId, startSwdlParamsP->imgSize);
            salCtlTrace("actionType=SWDL_START, swId(%u:%u), "
              "imgSize=%u, ret=%d\n",
              swId.slotNo, swId.id,
              startSwdlParamsP->imgSize, ret);
            break;
        }
        case OWSAL_ACTSWDL_DLSECTION:
        {
            OmciDlSectionParams *dlSectionParamsP =
              &(actionParamsP->dlSectionParams);

            ret = (BcmRet)owapi_rut_dlSection(swId, dlSectionParamsP->bufP,
               dlSectionParamsP->bufLen);
            salCtlTrace("actionType=SWDL_DLSECTION, swId(%u:%u), "
              "bufP=%p, bufLen=%u, ret=%d\n",
              swId.slotNo, swId.id,
              dlSectionParamsP->bufP, dlSectionParamsP->bufLen, ret);
            break;
        }
        case OWSAL_ACTSWDL_END:
        {
            OmciEndSwdlParams *endSwdlParamsP =
              &(actionParamsP->endSwdlParams);

            ret = (BcmRet)owapi_rut_endSwdl(swId, endSwdlParamsP->imgCrc,
              endSwdlParamsP->imgSize, endSwdlParamsP->cbFunc);
            salCtlTrace("actionType=SWDL_END, swId(%u:%u), "
              "imgCrc=0x%08x, imgSize=%u, cbFunc=%p, ret=%d)\n",
              swId.slotNo, swId.id,
              endSwdlParamsP->imgCrc, endSwdlParamsP->imgSize,
              endSwdlParamsP->cbFunc, ret);
            break;
        }
        case OWSAL_ACTSWDL_ACTIVATE:
        {
            OmciSwImgInfo *imgInfoParamsP = &(actionParamsP->imgInfoParams);

            ret = (BcmRet)owapi_rut_activateSwImg(swId, imgInfoParamsP);
            salCtlTrace("actionType=SWDL_ACTIVATE, swId(%u:%u), "
              "swInfoP=%p, ret=%d\n",
              swId.slotNo, swId.id,
              imgInfoParamsP, ret);
            break;
        }
        case OWSAL_ACTSWDL_COMMIT:
        {
            OmciSwImgInfo *imgInfoParamsP = &(actionParamsP->imgInfoParams);

            ret = (BcmRet)owapi_rut_commitSwImg(swId, imgInfoParamsP);
            salCtlTrace("actionType=SWDL_COMMMIT, swId(%u:%u), "
              "swInfoP=%p, ret=%d\n",
              swId.slotNo, swId.id,
              imgInfoParamsP, ret);
            break;
        }
        case OWSAL_ACTSWDL_SETVALID:
        {
            OmciSwImgInfo *imgInfoParamsP = &(actionParamsP->imgInfoParams);

            ret = (BcmRet)owapi_rut_setSwImageValidFlag(swId,
              imgInfoParamsP->isValid);
            salCtlTrace("actionType=SWDL_SETVALID, swId(%u:%u), "
              "isValid=%d, ret=%d\n",
              swId.slotNo, swId.id,
              imgInfoParamsP->isValid, ret);
            break;
        }
        default:
        {
            omciLog_error("Unknown actionType=%d", actionType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owsal_get
*  PURPOSE:   Perform Get operations from OMCID.
*  PARAMETERS:
*      getType - get type.
*      rcIdP - pointer to resource id.
*      getParamsP - pointer to get parameters.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owsal_get(eOwSalGetType getType, OwSalResourceId *rcIdP,
  OwSalGetParams *getParamsP)
{
    BcmRet ret = BCMRET_SUCCESS;

    retOnInvalidArg(getParamsP);

    switch (getType)
    {
        case OWSAL_GET_INITCFG:
        {
            OmciSysConf *omciConfP = getParamsP->initCfg.omciConfP;

            ret = (BcmRet)owapi_rut_initAppCfgData(omciConfP);
            salCtlTrace("getType=INITCFG, ret=%d\n", ret);
            break;
        }
        case OWSAL_GET_BRGFWDCFG:
        {
            UINT32 *brgFwdMaskP = &(getParamsP->brgFwdCfg.brgFwdMask);

            ret = (BcmRet)owapi_rut_getBrgFwdMask(brgFwdMaskP);
            salCtlTrace("getType=BRGFWDCFG, brgFwdMask=0x%x, ret=%d\n",
              getParamsP->brgFwdCfg.brgFwdMask, ret);
            break;
        }
        case OWSAL_GET_MCASTCFG:
        {
            omciMcastCfgInfo *mcastCfgP = &(getParamsP->mcastCfg);

            ret = (BcmRet)owapi_rut_getOmciMcastCfgInfo(mcastCfgP);
            salCtlTrace("getType=MCASTCFG, ret=%d\n", ret);
            break;
        }
        case OWSAL_GET_TMCFG:
        {
            OmciTmSchemeParams *tmSchemeP = &(getParamsP->tmSchemeCfg);

            ret = (BcmRet)owapi_rut_tmctl_getQueueScheme(&(tmSchemeP->owner),
              &(tmSchemeP->scheme));
            salCtlTrace("getType=TMCFG, owner=%u, scheme=%u, ret=%d\n",
              tmSchemeP->owner, tmSchemeP->scheme, ret);
            break;
        }
        case OWSAL_GET_XPONCFG:
        {
            OmciXponCfgParams *xponCfgP = &(getParamsP->xponCfg);

            ret = (BcmRet)owapi_rut_getXponCfgData(xponCfgP);
            salCtlTrace("getType=XPONCFG, onuEnable=%u, aniEnable=%u, "
              "ploamPwdLen=%u, ret=%d\n",
              xponCfgP->onuEnable, xponCfgP->aniEnable,
              xponCfgP->ploamPwdLen, ret);
            break;
        }
        case OWSAL_GET_SWDLSTATUS:
        {
            OmciSwdlStatus *swdlStatusP = &(getParamsP->swdlStatus);
            OmciSwImgId swId = {0};

            retOnInvalidArg(rcIdP);
            swId = rcIdP->swId;
            swdlStatusP->isFlashingInProgress =
              owapi_rut_isFlashImageInProgress(swId,
              (CmsRet*)&(swdlStatusP->flashingResult));
            salCtlTrace("getType=SWDLSTATUS, swId(%u:%u), "
              "isFlashingInProgress=%d, ret=%d\n",
              swId.slotNo, swId.id,
              swdlStatusP->isFlashingInProgress,
              ret);
            break;
        }
        case OWSAL_GET_SWIMGINFO:
        {
            OmciSwImgInfo *imgInfoP = &(getParamsP->imgInfo);
            OmciSwImgId swId = {0};

            retOnInvalidArg(rcIdP);
            swId = rcIdP->swId;
            ret = (BcmRet)owapi_rut_getSwImgInfo(swId, imgInfoP);
            salCtlTrace("getType=SWIMGINFO, swId(%u:%u), ret=%d\n",
              swId.slotNo, swId.id,
              ret);
            break;
        }
        case OWSAL_GET_DNSSTAS:
        {
            OmciDnsStats *dnsStatsP = &(getParamsP->dnsStats);

            dnsStatsP->pmStatus = (UINT32)owapi_rut_getDnsStats(
              dnsStatsP->dnsPmP);
            salCtlTrace("getType=DNSSTAS, pmStatus=%d\n", dnsStatsP->pmStatus);
            break;
        }
        default:
        {
            omciLog_error("Unknown getType=%d", getType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owsal_updateMcast
*  PURPOSE:   Perform Update operations from OMCID.
*  PARAMETERS:
*      updateType - update type.
*      rcIdP - pointer to resource id.
*      salParamsP - pointer to update parameters.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owsal_updateMcast(eOwSalUpdateMcastType updateType,
  OwSalResourceId *rcIdP __attribute__((unused)),
  OwSalUpdateMcastParams *salParamsP)
{
    BcmRet ret = BCMRET_SUCCESS;

    retOnInvalidArg(salParamsP);

    switch (updateType)
    {
        case OWSAL_UPDTMCAST_SNOOPINGINTF:
        {
            OmciSnoopingIntfParams *paramsP = &(salParamsP->snoopingIntf);

            ret = (BcmRet)owapi_rut_updateIgmpMldSnoopingIntfList(
              paramsP->mcastBrgIfName, paramsP->isAdd);
            salCtlTrace("updateType=SNOOPINGINTF, "
              "mcastBrgIfName=%s, isAdd=%d, ret=%d\n",
              paramsP->mcastBrgIfName, paramsP->isAdd, ret);
            break;
        }
        case OWSAL_UPDTMCAST_MCASTINTF:
        {
            ret = (BcmRet)owapi_rut_updateMcastCtrlIfNames(
              salParamsP->mcastIfNamesP);
            salCtlTrace("updateType=MCASTINTF, "
              "mcastIfNamesP=%s, ret=%d\n",
              salParamsP->mcastIfNamesP, ret);
            break;
        }
        case OWSAL_UPDTMCAST_CFG:
        {
            ret = (BcmRet)owapi_rut_setOmciMcastCfgInfo(
              &(salParamsP->mcastCfg));
            salCtlTrace("updateType=MCASTCFG, "
              "igmpAdmission=%d, joinForceForward=%d, "
              "usIgmpRate=%u, ret=%d\n",
              salParamsP->mcastCfg.igmpAdmission,
              salParamsP->mcastCfg.joinForceForward,
              salParamsP->mcastCfg.usIgmpRate, ret);
            break;
        }
        default:
        {
            omciLog_error("Unknown updateType=%d", updateType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owsal_updateGen
*  PURPOSE:   Perform Update operations from OMCID.
*  PARAMETERS:
*      updateType - update type.
*      rcIdP - pointer to resource id.
*      salParamsP - pointer to update parameters.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owsal_updateGen(eOwSalUpdateType updateType, OwSalResourceId *rcIdP,
  OwSalUpdateParams *salParamsP)
{
    BcmRet ret = BCMRET_SUCCESS;

    switch (updateType)
    {
        case OWSAL_UPDT_TRXDATA:
        {
            retOnInvalidArg(salParamsP);
            owapi_rut_updateOpticalTrxData(&(salParamsP->trxData));
            salCtlTrace("updateType=TRXDATA, ret=%d\n", ret);
            break;
        }
        case OWSAL_UPDT_TCSTATUS:
        {
            retOnInvalidArg(salParamsP);
            owapi_rut_updateTcLayerStatus(
              &(salParamsP->tcLayerStatus.status), NULL);
            salCtlTrace("updateType=TCSTATUS, "
            "onuId=%u, onuState=%u, ifStatus=%u, ret=%d\n",
            salParamsP->tcLayerStatus.status.onuId,
            salParamsP->tcLayerStatus.status.onuState,
            salParamsP->tcLayerStatus.status.ifStatus, ret);
            break;
        }
        case OWSAL_UPDT_TCALARMS:
        {
            retOnInvalidArg(salParamsP);
            owapi_rut_updateTcLayerStatus(
              NULL, &(salParamsP->tcLayerStatus.alarmMap));
            salCtlTrace("updateType=TCALARMS, "
              "alarmMap=0x%08x, ret=%d\n",
              salParamsP->tcLayerStatus.alarmMap, ret);
            break;
        }
        case OWSAL_UPDT_OMCICFG:
        {
            retOnInvalidArg(rcIdP);
            retOnInvalidArg(salParamsP);
            owapi_rut_updateOmciCfg(rcIdP, salParamsP);
            salCtlTrace("updateType=OMCICFG, "
              "oidMeId(%d,%u), ret=%d\n",
              rcIdP->oidMeId.oid, rcIdP->oidMeId.meId, ret);
            break;
        }
        case OWSAL_UPDT_ETHFLOWS:
        {
            retOnInvalidArg(salParamsP);
            owapi_rut_updateOmciEthFlows(&(salParamsP->ethFlows));
            salCtlTrace("updateType=ETHFLOWS, ret=%d\n", ret);
            break;
        }
        case OWSAL_UPDT_OMCIPROV:
        {
            retOnInvalidArg(salParamsP);
            owapi_rut_updateOmciOperStatus(
              salParamsP->omciProv.operStatus);
            salCtlTrace("updateType=OMCIPROV, "
              "operStatus=%d, ret=%d\n",
              salParamsP->omciProv.operStatus, ret);
            break;
        }
        case OWSAL_UPDT_UNIOMCICTL:
        {
            retOnInvalidArg(rcIdP);
            retOnInvalidArg(salParamsP);
            owapi_rut_updateUniPortOmciControl(&(rcIdP->uniPort),
              salParamsP->rcOwner.omciTaken);
            salCtlTrace("updateType=UNIOMCICTL, "
              "uniPort(%d,%u), taken=%d, ret=%d\n",
              rcIdP->uniPort.phyType, rcIdP->uniPort.phyId,
              salParamsP->rcOwner.omciTaken, ret);
            break;
        }
        case OWSAL_UPDT_ADDOBJ:
        {
            retOnInvalidArg(rcIdP);
            ret = (BcmRet)owapi_rut_addAutoObject(rcIdP->oidMeId.oid,
              rcIdP->oidMeId.meId);
            salCtlTrace("updateType=ADDOBJ, "
              "oidMeId(%d,%u), ret=%d\n",
              rcIdP->oidMeId.oid, rcIdP->oidMeId.meId, ret);
            break;
        }
        case OWSAL_UPDT_SETOBJ:
        {
            retOnInvalidArg(rcIdP);
            retOnInvalidArg(salParamsP);
            ret = (BcmRet)owapi_rut_setAutoObject(rcIdP->oidMeId.oid,
              rcIdP->oidMeId.meId, salParamsP->autoObj.omciObjP,
              salParamsP->autoObj.bcmPrivDataP);
            salCtlTrace("updateType=SETOBJ, "
              "oidMeId(%d,%u), omciObjP=%p, ret=%d\n",
              rcIdP->oidMeId.oid, rcIdP->oidMeId.meId,
              salParamsP->autoObj.omciObjP, ret);
            break;
        }
        case OWSAL_UPDT_DELOBJ:
        {
            retOnInvalidArg(rcIdP);
            ret = (BcmRet)owapi_rut_delAutoObject(rcIdP->oidMeId.oid,
              rcIdP->oidMeId.meId);
            salCtlTrace("updateType=DELOBJ, "
              "oidMeId(%d,%u), ret=%d\n",
              rcIdP->oidMeId.oid, rcIdP->oidMeId.meId, ret);
            break;
        }
        case OWSAL_UPDT_DFLTMIB:
        {
            retOnInvalidArg(salParamsP);
            owapi_rut_updateDfltMibData(&(salParamsP->dfltMib));
            salCtlTrace("updateType=DFLTMIB, ret=%d\n", ret);
            break;
        }
        default:
        {
            omciLog_error("Unknown updateType=%d", updateType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owsal_updateIpHost
*  PURPOSE:   Perform Update operations from OMCID.
*  PARAMETERS:
*      updateType - update type.
*      rcIdP - pointer to resource id.
*      salParamsP - pointer to update parameters.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owsal_updateIpHost(eOwSalUpdateIpHostType updateType,
  OwSalResourceId *rcIdP __attribute__((unused)),
  OwSalUpdateIpHostParams *salParamsP)
{
    BcmRet ret = BCMRET_SUCCESS;

    retOnInvalidArg(salParamsP);

    switch (updateType)
    {
        case OWSAL_UPDTIPHOST_TCPUDPTOSRULES:
        {
            owapi_rut_configTcpUdpTosRules(
              &(salParamsP->tcpUdpCfg));
            salCtlTrace("updateType=TCPUDPTOSRULES, "
              "addFlag=%d, ifNameP=%s, "
              "cfgData(protocol=%u, portId=%u, tos=%u), ret=%d\n",
              salParamsP->tcpUdpCfg.addFlag,
              salParamsP->tcpUdpCfg.ifNameP,
              salParamsP->tcpUdpCfg.cfgData.protocol,
              salParamsP->tcpUdpCfg.cfgData.portId,
              salParamsP->tcpUdpCfg.cfgData.tos, ret);
            break;
        }
        case OWSAL_UPDTIPHOST_DHCPV4:
        {
            ret = (BcmRet)owapi_rut_startStopIpv4DhcpClient(
              &(salParamsP->dhcpv4Cfg));
            salCtlTrace("updateType=DHCPV4, "
              "stopFlag=%d, oldPid=%u, "
              "ifNameP=%s, ret=%d\n",
              salParamsP->dhcpv4Cfg.stopFlag,
              salParamsP->dhcpv4Cfg.oldPid,
              salParamsP->dhcpv4Cfg.ifNameP, ret);
            break;
        }
        case OWSAL_UPDTIPHOST_DHCPV6:
        {
            ret = (BcmRet)owapi_rut_startStopIpv6DhcpClient(
              &(salParamsP->dhcpv6Cfg));
            salCtlTrace("updateType=DHCPV6, "
              "stopFlag=%d, oldPid=%u, ipOptions=0x%x, "
              "ifNameP=%s, ret=%d\n",
              salParamsP->dhcpv6Cfg.stopFlag,
              salParamsP->dhcpv6Cfg.oldPid,
              salParamsP->dhcpv6Cfg.ipOptions,
              salParamsP->dhcpv6Cfg.ifNameP, ret);
            break;
        }
        case OWSAL_UPDTIPHOST_HOSTV4:
        {
            ret = (BcmRet)owapi_rut_configIpv4Host(
              &(salParamsP->hostv4Cfg));
            salCtlTrace("updateType=HOSTV4, "
              "delFlag=%d, ifNameP=%s, cfgData(ipAddress=0x%08x, "
              "mask=0x%08x, gateway=0x%08x), ret=%d\n",
              salParamsP->hostv4Cfg.delFlag,
              salParamsP->hostv4Cfg.ifNameP,
              salParamsP->hostv4Cfg.cfgData.ipAddress,
              salParamsP->hostv4Cfg.cfgData.mask,
              salParamsP->hostv4Cfg.cfgData.gateway, ret);
            break;
        }
        case OWSAL_UPDTIPHOST_HOSTV6:
        {
            ret = (BcmRet)owapi_rut_configIpv6Host(
              &(salParamsP->hostv6Cfg));
            salCtlTrace("updateType=HOSTV6, "
              "delFlag=%d, ipOptions=0x%x, ifNameP=%s, ret=%d\n",
              salParamsP->hostv6Cfg.delFlag,
              salParamsP->hostv6Cfg.ipOptions,
              salParamsP->hostv6Cfg.ifNameP,
              ret);
            break;
        }
        default:
        {
            omciLog_error("Unknown updateType=%d", updateType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
    }

    return ret;
}


/*****************************************************************************
*  FUNCTION:  owsal_getVoice
*  PURPOSE:   Perform Get operations from OMCID.
*  PARAMETERS:
*      getType - get type.
*      rcIdP - pointer to resource id.
*      getParamsP - pointer to get parameters.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owsal_getVoice(eOwSalGetVoiceType getType,
  OwSalResourceId *rcIdP __attribute__((unused)),
  OwSalGetVoiceParams *getParamsP)
{
    BcmRet ret = BCMRET_SUCCESS;

    retOnInvalidArg(getParamsP);

    switch (getType)
    {
#ifdef DMP_X_ITU_ORG_VOICE_1
        case OWSAL_GETVOICE_OWNER:
        {
            getParamsP->owner.isOmci = owapi_rut_IsVoiceOmciManaged();
            salCtlTrace("getType=OWNER, isOmci=%d, ret=%d\n",
              getParamsP->owner.isOmci, ret);
            break;
        }
        case OWSAL_GETVOICE_RTPSTATS:
        {
            retOnInvalidArg(rcIdP);
            ret = (BcmRet)owapi_rut_GetRtpStats(rcIdP->uniPort.phyId,
              (BCM_OMCI_PM_RTP_COUNTER*)&(getParamsP->rtpStats));
            salCtlTrace("getType=RTPSTATS, ret=%d\n", ret);
            break;
        }
#endif /* DMP_X_ITU_ORG_VOICE_1 */
        default:
        {
            omciLog_error("Unknown getType=%d", getType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  owsal_updateVoice
*  PURPOSE:   Perform Update operations from OMCID.
*  PARAMETERS:
*      updateType - update type.
*      rcIdP - pointer to resource id.
*      salParamsP - pointer to update parameters.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet owsal_updateVoice(eOwSalUpdateVoiceType updateType,
  OwSalResourceId *rcIdP __attribute__((unused)),
  OwSalUpdateVoiceParams *salParamsP)
{
    BcmRet ret = BCMRET_SUCCESS;

    if (updateType != OWSAL_UPDTVOICE_COMPLETE)
    {
        retOnInvalidArg(salParamsP);
    }

    switch (updateType)
    {
#ifdef DMP_X_ITU_ORG_VOICE_1
        case OWSAL_UPDTVOICE_POTSUNI_ADMINMODE:
        {
            retOnInvalidArg(rcIdP);
            if (salParamsP->adminMode.enable == TRUE)
            {
                owapi_rut_enablePptpPotsUni(rcIdP->uniPort.phyId);
            }
            else
            {
                owapi_rut_disablePptpPotsUni(rcIdP->uniPort.phyId);
            }
            salCtlTrace("updateType=POTSUNI_ADMINMODE, "
              "val=%d, ret=%d\n",
              salParamsP->adminMode.enable, ret);
            break;
        }
        case OWSAL_UPDTVOICE_ALLPOTSUNI_ADMINMODE:
        {
            if (owapi_rut_IsVoiceOmciManaged() == TRUE)
            {
                if (salParamsP->adminMode.enable == TRUE)
                {
                    owapi_rut_enableAllPptpPotsUni();
                }
                else
                {
                    owapi_rut_disableAllPptpPotsUni();
                }
            }
            salCtlTrace("updateType=ALLPOTSUNI_ADMINMODE, "
              "val=%d, ret=%d\n",
              salParamsP->adminMode.enable, ret);
            break;
        }
        case OWSAL_UPDTVOICE_SIPDNS:
        {
            ret = (BcmRet)owapi_rut_configSipDns(
              salParamsP->sipDns.dns1,
              salParamsP->sipDns.dns2);
            salCtlTrace("updateType=SIPDNS, "
              "dns1=%s, dns2=%s, ret=%d\n",
              salParamsP->sipDns.dns1,
              salParamsP->sipDns.dns2, ret);
            break;
        }
        case OWSAL_UPDTVOICE_BOUNDIFADDR:
        {
            ret = (BcmRet)owapi_rut_setVoipBoundIfNameAddress(
              salParamsP->boundIfAddr.ipHostMeId,
              salParamsP->boundIfAddr.ipAddr);
            salCtlTrace("updateType=BOUNDIFADDR, "
              "ipHostMeId=%u, ipAddr=%s, ret=%d\n",
              salParamsP->boundIfAddr.ipHostMeId,
              salParamsP->boundIfAddr.ipAddr, ret);
            break;
        }
        case OWSAL_UPDTVOICE_MEDIAPROF:
        {
            retOnInvalidArg(rcIdP);
            owapi_rut_MapVoIpMediaProfile(rcIdP->uniPort.phyId,
              (VoIpMediaProfileObject*)salParamsP->omciObj.omciObjP);
            salCtlTrace("updateType=MEDIAPROF, "
              "lineIdx=%u, ret=%d\n",
              rcIdP->uniPort.phyId, ret);
            break;
        }
        case OWSAL_UPDTVOICE_VOIPSVCPROF:
        {
            retOnInvalidArg(rcIdP);
            owapi_rut_MapVoiceServiceProfile(rcIdP->uniPort.phyId,
              (VoiceServiceProfileObject*)salParamsP->omciObj.omciObjP);
            salCtlTrace("updateType=VOIPSVCPROF, "
              "lineIdx=%u, ret=%d\n",
              rcIdP->uniPort.phyId, ret);
            break;
        }
        case OWSAL_UPDTVOICE_RTPPROF:
        {
            owapi_rut_MapRtpProfileData(
              (RtpProfileDataObject*)salParamsP->omciObj.omciObjP);
            salCtlTrace("updateType=RTPPROF, ret=%d\n", ret);
            break;
        }
        case OWSAL_UPDTVOICE_POTSUNI:
        {
            retOnInvalidArg(rcIdP);
            owapi_rut_MapPptpPotsUni(rcIdP->uniPort.phyId,
              (PptpPotsUniObject*)salParamsP->omciObj.omciObjP);
            salCtlTrace("updateType=POTSUNI, "
              "lineIdx=%u, ret=%d\n",
              rcIdP->uniPort.phyId, ret);
            break;
        }
        case OWSAL_UPDTVOICE_VOIPCFGDATA:
        {
            owapi_rut_MapVoIpConfigData(
              (VoIpConfigDataObject*)salParamsP->omciObj.omciObjP);
            salCtlTrace("updateType=VOIPCFGDATA, ret=%d\n", ret);
            break;
        }
        case OWSAL_UPDTVOICE_NETWORK_DIALPLAN:
        {
            owapi_rut_MapNetworkDialPlan(salParamsP->dialPlan.digitMap,
              salParamsP->dialPlan.critDigitTimer,
              salParamsP->dialPlan.partDigitTimer);
            salCtlTrace("updateType=NETWORK_DIALPLAN, "
              "critDigitTimer=%u, partDigitTimer=%u, ret=%d\n",
              salParamsP->dialPlan.critDigitTimer,
              salParamsP->dialPlan.partDigitTimer, ret);
            break;
        }
        case OWSAL_UPDTVOICE_COMPLETE:
        {
            ret = (BcmRet)owapi_rut_SendUploadComplete();
            salCtlTrace("updateType=COMPLETE, ret=%d\n", ret);
            break;
        }
#ifdef DMP_X_ITU_ORG_VOICE_SIP_1
        case OWSAL_UPDTVOICE_APPSVCPROF:
        {
            retOnInvalidArg(rcIdP);
            owapi_rut_MapVoIpApplServiceProfile(rcIdP->uniPort.phyId,
              (VoIpAppServiceProfileObject*)salParamsP->omciObj.omciObjP);
            salCtlTrace("updateType=APPSVCPROF, "
              "lineIdx=%u, ret=%d\n",
              rcIdP->uniPort.phyId, ret);
            break;
        }
        case OWSAL_UPDTVOICE_SIP_AGT_CFGDATA:
        {
            retOnInvalidArg(rcIdP);
            owapi_rut_MapSipAgentHostPartUri(rcIdP->uniPort.phyId,
              salParamsP->sipAgent.strP);
            salCtlTrace("updateType=SIP_AGT_CFGDATA, "
              "lineIdx=%u, hostPartUri=%s, ret=%d\n",
              rcIdP->uniPort.phyId, salParamsP->sipAgent.strP, ret);
            break;
        }
        case OWSAL_UPDTVOICE_SIP_REG_HSTIME:
        {
            retOnInvalidArg(rcIdP);
            ret = (BcmRet)owapi_rut_setSipReregHeadStartTime(
              rcIdP->uniPort.phyId, salParamsP->genIntVal);
            salCtlTrace("updateType=SIP_REG_HSTIME, "
              "lineIdx=%u, regHsTime=%u, ret=%d\n",
              rcIdP->uniPort.phyId, salParamsP->genIntVal, ret);
            break;
        }
        case OWSAL_UPDTVOICE_SIP_REG_EXPTIME:
        {
            retOnInvalidArg(rcIdP);
            ret = (BcmRet)owapi_rut_setSipRegisterExpirationTime(
              rcIdP->uniPort.phyId, salParamsP->genIntVal);
            salCtlTrace("updateType=SIP_REG_EXPTIME, "
              "lineIdx=%u, regExpTime=%u, ret=%d\n",
              rcIdP->uniPort.phyId, salParamsP->genIntVal, ret);
            break;
        }
        case OWSAL_UPDTVOICE_SIP_OBPROXY_ADDR:
        {
            retOnInvalidArg(rcIdP);
            ret = (BcmRet)owapi_rut_setSipOutboundProxyAddress(
              rcIdP->uniPort.phyId, salParamsP->genStrP);
            salCtlTrace("updateType=SIP_OBPROXY_ADDR, "
              "lineIdx=%u, addr=%s, ret=%d\n",
              rcIdP->uniPort.phyId, salParamsP->genStrP, ret);
            break;
        }
        case OWSAL_UPDTVOICE_SIP_AUTH_USERNAME:
        {
            retOnInvalidArg(rcIdP);
            ret = (BcmRet)owapi_rut_setSipAuthUsername(
              rcIdP->uniPort.phyId, salParamsP->genStrP);
            salCtlTrace("updateType=SIP_AUTH_USERNAME, "
              "lineIdx=%u, username=%s, ret=%d\n",
              rcIdP->uniPort.phyId, salParamsP->genStrP, ret);
            break;
        }
        case OWSAL_UPDTVOICE_SIP_AUTH_PASSWORD:
        {
            retOnInvalidArg(rcIdP);
            ret = (BcmRet)owapi_rut_setSipAuthPassword(
              rcIdP->uniPort.phyId, salParamsP->genStrP);
            salCtlTrace("updateType=SIP_AUTH_PASSWORD, "
              "lineIdx=%u, password=%s, ret=%d\n",
              rcIdP->uniPort.phyId, salParamsP->genStrP, ret);
            break;
        }
        case OWSAL_UPDTVOICE_SIP_USERPARTAOR:
        {
            retOnInvalidArg(rcIdP);
            ret = (BcmRet)owapi_rut_setSipUserPartAor(
              rcIdP->uniPort.phyId, salParamsP->genStrP);
            salCtlTrace("updateType=SIP_USERPARTAOR, "
              "lineIdx=%u, str=%s, ret=%d\n",
              rcIdP->uniPort.phyId, salParamsP->genStrP, ret);
            break;
        }
        case OWSAL_UPDTVOICE_SIP_PROXYSERVER_ADDR:
        {
            retOnInvalidArg(rcIdP);
            ret = (BcmRet)owapi_rut_setSipProxyServerAddress(
              rcIdP->uniPort.phyId, salParamsP->genStrP);
            salCtlTrace("updateType=SIP_PROXYSERVER_ADDR, "
              "lineIdx=%u, addr=%s, ret=%d\n",
              rcIdP->uniPort.phyId, salParamsP->genStrP, ret);
            break;
        }
        case OWSAL_UPDTVOICE_SIP_REGISTRAR_ADDR:
        {
            retOnInvalidArg(rcIdP);
            ret = (BcmRet)owapi_rut_setSipRegistrarAddress(
              rcIdP->uniPort.phyId, salParamsP->genStrP);
            salCtlTrace("updateType=SIP_REGISTRAR_ADDR, "
              "lineIdx=%u, addr=%s, ret=%d\n",
              rcIdP->uniPort.phyId, salParamsP->genStrP, ret);
            break;
        }
#endif /* DMP_X_ITU_ORG_VOICE_SIP_1 */
#endif /* DMP_X_ITU_ORG_VOICE_1 */
        default:
        {
            omciLog_error("Unknown updateType=%d", updateType);
            ret = BCMRET_INVALID_ARGUMENTS;
            break;
        }
    }

    return ret;
}
