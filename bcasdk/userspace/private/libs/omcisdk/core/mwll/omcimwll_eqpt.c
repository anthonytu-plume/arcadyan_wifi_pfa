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
*      OMCI MiddleWare implementation.
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "omcimwll_util.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

/*****************************************************************************
*  FUNCTION:  omciConfUpdateCb
*  PURPOSE:   Callback function for OmciSysConf initialization.
*  PARAMETERS:
*      omciCfgDataP - pointer to OmciSysConf.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
static BcmRet omciConfUpdateCb(OmciSysConf *omciConfP)
{
    OwSalGetParams salParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    salParams.initCfg.omciConfP = omciConfP;
    ret = _owsal_get(OWSAL_GET_INITCFG, NULL, &salParams);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("_owsal_get(INITCFG) failed ret: %d", ret);
    }

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_getOnuRunTimeSysCfg
*  PURPOSE:   Retrieve the system configuration data, which will be used
*             for initializing OMCISDK and creating the default OMCI MIB.
*  PARAMETERS:
*      sysCfgP - reference OMCI object key pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_getOnuRunTimeSysCfg(OmciInitSysCfg *sysCfgP)
{
    UINT32 idx;
    OwSalResourceId rcId = {0};
    OwSalGetParams salParams = {0};
    BcmRet ret = BCMRET_SUCCESS;

    for (idx = 0; idx < OMCI_SW_IMAGE_NUM_MAX; idx++)
    {
        rcId.swId.slotNo = 0;
        rcId.swId.id = idx;
        memset(&salParams.imgInfo, 0x0, sizeof(OmciSwImgInfo));

        ret = _owsal_get(OWSAL_GET_SWIMGINFO, &rcId, &salParams);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("_owsal_get(SWIMGINFO) failed. "
              "Use default values.");
        }

        memset(&(sysCfgP->swInfo[idx]), 0x0, sizeof(OmciSwImgInfo));

        sysCfgP->swInfo[idx].isValid = salParams.imgInfo.isValid;
        sysCfgP->swInfo[idx].isActive = salParams.imgInfo.isActive;
        sysCfgP->swInfo[idx].isCommitted = salParams.imgInfo.isCommitted;
        omciUtl_strncpy(sysCfgP->swInfo[idx].imgVersion,
          salParams.imgInfo.imgVersion,
          sizeof(sysCfgP->swInfo[idx].imgVersion));
    }

    return BCMRET_SUCCESS;
}

/*****************************************************************************
*  FUNCTION:  mwLL_getOnuInitSysCfg
*  PURPOSE:   Retrieve the system configuration data, which will be used
*             for initializing OMCISDK and creating the default OMCI MIB.
*  PARAMETERS:
*      rObjKeyP - reference OMCI object key pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      It is not a fatal error if some system configuration data is not
*      available. Just log an error, use the default values to proceed.
*****************************************************************************/
BcmRet mwLL_getOnuInitSysCfg(OmciObjKey *rObjKeyP,
  OmciOnuInitSysCfgContext *ctxP)
{
    BcmRet ret = BCMRET_SUCCESS;
    BcmRet rc = BCMRET_SUCCESS;

    /*
     * Run OWSAL_GET_TMCFG first, where retry may be needed
     * and most time consuming.
     */
    {
        OwSalGetParams salParams = {0};

        rc = _owsal_get(OWSAL_GET_TMCFG, NULL, &salParams);
        if (rc == BCMRET_SUCCESS)
        {
            ctxP->miscSysCfg.qosTmOwner =
              (salParams.tmSchemeCfg.owner == TMCTL_OWNER_FE) ?
              TMCTL_OWNER_FE : TMCTL_OWNER_BH;
            ctxP->miscSysCfg.qidPrioMapScheme =
              (salParams.tmSchemeCfg.scheme == QID_PRIO_MAP_Q0P7) ?
              QID_PRIO_MAP_Q0P7 : QID_PRIO_MAP_Q7P7;
        }
        else
        {
            omciLog_error("_owsal_get(TMCFG) failed. "
              "Mark as default, will try from other configuration later.");
            ctxP->miscSysCfg.qosTmOwner = TMCTL_OWNER_DFLT;
            ctxP->miscSysCfg.qidPrioMapScheme = QID_PRIO_MAP_DFLT;
        }
    }
    {
        OwPalGetSysParams pgsParams = {0};

        pgsParams.initSysconf.omciConfPP = ctxP->omciConfPP;
        pgsParams.initSysconf.cbFuncP = omciConfUpdateCb;
        ret = _owpal_getSys(OWPAL_GETSYS_INITCONF, NULL, &pgsParams);
        if (ret != BCMRET_SUCCESS)
        {
            omciLog_error("_owsal_get(INITCFG) failed ret: %d", ret);
            goto out1;
        }

        /* Now OK to use omciCfg_get(). Update miscSysCfg. */
        if (ctxP->miscSysCfg.qosTmOwner == TMCTL_OWNER_DFLT)
        {
            eTmctlOwner owner = omciCfg_get(misc, qosOwner);
            eTmctlQidPrioMapScheme scheme = omciCfg_get(misc, qosQidPrioMap);
            /* BH is the default owner in omcid */
            ctxP->miscSysCfg.qosTmOwner = (owner == TMCTL_OWNER_FE) ?
              TMCTL_OWNER_FE : TMCTL_OWNER_BH;
            ctxP->miscSysCfg.qidPrioMapScheme =
              (scheme != QID_PRIO_MAP_Q7P7 && scheme != QID_PRIO_MAP_Q0P7) ?
              OMCI_QID_PRIO_MAP_DFLT : scheme;
        }

        ctxP->miscSysCfg.ethUniNumHw = omciCfg_get(eth, numOfEthPorts) +
         omciCfg_get(eth, numOfXtmUniPorts);
        if (ctxP->miscSysCfg.ethUniNumHw > OMCI_PHY_ETH_PORT_MAX)
        {
            omciLog_error("ethUniNumHw (%u) exceeds "
              "OMCI_PHY_ETH_PORT_MAX (%u), truncating",
              ctxP->miscSysCfg.ethUniNumHw, OMCI_PHY_ETH_PORT_MAX);
            ctxP->miscSysCfg.ethUniNumHw = OMCI_PHY_ETH_PORT_MAX;
        }
        ctxP->miscSysCfg.brgFwdMask = omciCfg_get(misc, brgGrpFwdMask);

        /* Apply the OMCI debug configuration. */
        if (omciCfg_get(omci, debugFlags) != 0)
        {
            omciCfg_setOmciDebugInfoLocal(omciCfg_get(omci, debugFlags));
        }
    }
    /*
     * Call OWSAL_GET_XPONCFG after OWPAL_GETSYS_INITCONF,
     * where XPON DM may get created if it does not exist.
     */
    {
        OwSalGetParams salParams = {0};

        initDefaultXponCfgParams(&(salParams.xponCfg));
        rc = _owsal_get(OWSAL_GET_XPONCFG, NULL, &salParams);
        if (rc == BCMRET_SUCCESS)
        {
            memcpy(&(ctxP->miscSysCfg.xponCfg), &(salParams.xponCfg),
              sizeof(salParams.xponCfg));
        }
        else
        {
            omciLog_error("_owsal_get(XPONCFG) failed. "
              "Use default values.");
            initDefaultXponCfgParams(&(ctxP->miscSysCfg.xponCfg));
        }
    }
    {
        OwPalGetSysParams pgsParams = {0};

        rc = _owpal_getSys(OWPAL_GETSYS_BASEMAC, NULL, &pgsParams);
        if (rc == BCMRET_SUCCESS)
        {
            memcpy(&(ctxP->miscSysCfg.macAddr), &(pgsParams.macAddr),
              MAC_ADDR_LEN);
        }
        else
        {
            omciLog_error("_owpal_getSys(BASEMAC) failed. "
              "Use default values.");
            memset(&(ctxP->miscSysCfg.macAddr), 0x0, MAC_ADDR_LEN);
        }

        rc = _owpal_getSys(OWPAL_GETSYS_REBOOTREASON, NULL, &pgsParams);
        if (rc == BCMRET_SUCCESS)
        {
            ctxP->miscSysCfg.rebootReason = pgsParams.rebootReason;
        }
        else
        {
            omciLog_error("_owpal_getSys(REBOOTREASON) failed. "
              "Use default values.");
            ctxP->miscSysCfg.rebootReason = OMCI_RESTART_REASON_OTHER;
        }

        rc = _owpal_getSys(OWPAL_GETSYS_MFGDATA, NULL, &pgsParams);
        if (rc == BCMRET_SUCCESS)
        {
            memcpy(&(ctxP->miscSysCfg.mfgData), &(pgsParams.mfgData),
              sizeof(OmciMfgData));
        }
        else
        {
            omciLog_error("_owpal_getSys(MFGDATA) failed. "
              "Use default values.");
            memset(&(ctxP->miscSysCfg.mfgData), 0x0, sizeof(OmciMfgData));
        }
    }
    {
        OwPalGetGponParams pggParams = {0};

        rc = _owpal_getGpon(OWPAL_GETGPON_SN, NULL, &pggParams);
        if (rc == BCMRET_SUCCESS)
        {
            memcpy(&(ctxP->miscSysCfg.onuSn), &(pggParams.onuSn),
              sizeof(OmciOnuSerialNum));
        }
        else
        {
            omciLog_error("_owpal_getGpon(SN) failed. "
              "Use default values.");
            memset(&(ctxP->miscSysCfg.onuSn), 0x0,
              sizeof(OmciOnuSerialNum));
        }

        if (omciCfg_get(ani, ponAppType) == OMCI_PON_APP_TYPE_984)
        {
            ctxP->miscSysCfg.srInd = (_owpal_getGpon(OWPAL_GETGPON_SRIND,
              NULL, &pggParams) == BCMRET_SUCCESS) ?
              pggParams.srInd : FALSE;
        }
        else
        {
            ctxP->miscSysCfg.srInd = TRUE;
        }
    }
    {
        OwPalGetGponParams pggParams = {0};

        rc = _owpal_getGpon(OWPAL_GETGPON_POWERMGMT, NULL, &pggParams);
        if (rc == BCMRET_SUCCESS)
        {
            memcpy(&(ctxP->miscSysCfg.powerMgmt), &(pggParams.powerMgmt),
              sizeof(OmciPowerMgmt));
        }
        else
        {
            omciLog_error("_owpal_getGpon(POWERMGMT) failed. "
              "Use default values.");
            memset(&(ctxP->miscSysCfg.powerMgmt), 0x0,
              sizeof(OmciPowerMgmt));
        }
    }
    {
        OwPalGetEthParams pgeParams = {0};

        rc = _owpal_getEth(OWPAL_GETETH_UNIQMAP, NULL, &pgeParams);
        if (rc == BCMRET_SUCCESS)
        {
            ctxP->miscSysCfg.altQueueMap = pgeParams.altQueueMap;
        }
        else
        {
            omciLog_error("_owpal_getEth(UNIQMAP) failed. "
              "Use default values.");
            ctxP->miscSysCfg.altQueueMap = 0;
        }
    }
    {
        UINT32 idx;
        OwPalResourceId rcId = {0};
        OwPalGetEthParams pgeParams = {0};

        for (idx = 0; idx < ctxP->miscSysCfg.ethUniNumHw; idx++)
        {
            setEthRcId(rcId, idx);

            pgeParams.vifName.ifNameP =
              ctxP->miscSysCfg.ethPortInfo[idx].ifName;
            pgeParams.vifName.ifNameLen =
              sizeof(ctxP->miscSysCfg.ethPortInfo[idx].ifName);
            if (_owpal_getEth(OWPAL_GETETH_IFNAME, &rcId, &pgeParams)
              != BCMRET_SUCCESS)
            {
                omciLog_error("_owpal_getEth(IFNAME) failed, port=%d", idx);
                continue;
            }

            memset(&pgeParams, 0x0, sizeof(pgeParams));
            if (_owpal_getEth(OWPAL_GETETH_STATUS, &rcId, &pgeParams)
              == BCMRET_SUCCESS)
            {
                ctxP->miscSysCfg.ethPortInfo[idx].unitType =
                  pgeParams.uniStatus.omci.unitType;
            }
            else
            {
                ctxP->miscSysCfg.ethPortInfo[idx].unitType = OMCI_CPTYPE_UNKNOWN;
                omciLog_error("_owpal_getEth(STATUS) failed, port=%d", idx);
            }
        }
    }

    (void)mwLL_getOnuRunTimeSysCfg(&(ctxP->miscSysCfg));

#ifdef DMP_X_ITU_ORG_VOICE_1
    {
        OwSalGetVoiceParams salParams = {0};

        rc = _owsal_getVoice(OWSAL_GETVOICE_OWNER, NULL, &salParams);
        if (rc == BCMRET_SUCCESS)
        {
            ctxP->miscSysCfg.isvoiceOmciManaged = salParams.owner.isOmci;
        }
        else
        {
            omciLog_error("_owsal_getVoice(OWNER) failed. "
              "Use default values.");
            ctxP->miscSysCfg.isvoiceOmciManaged = FALSE;
        }
    }
#endif /* DMP_X_ITU_ORG_VOICE_1 */

out1:
    omciMwLLTrace("rObjKeyP=%p, ctxP=%p, ret=%d\n",
      rObjKeyP, ctxP, ret);

    return ret;
}

/*****************************************************************************
*  FUNCTION:  mwLL_dynamicPowerMgmtObj_set
*  PURPOSE:   MWLL service function.
*  PARAMETERS:
*      iObjInfoP - OMCI object pointer.
*      ctxP - configuration context pointer.
*  RETURNS:
*      BcmRet.
*  NOTES:
*      None.
*****************************************************************************/
BcmRet mwLL_dynamicPowerMgmtObj_set(OmciMwObjInfo *iObjInfoP,
  OmciGenUpdateContext *ctxP __attribute__((unused)))
{
    DynamicPowerMgmtObject *objP =
      (DynamicPowerMgmtObject*)iObjInfoP->objP;
    DynamicPowerMgmtObjectAttr *failFlagsP =
      (DynamicPowerMgmtObjectAttr*)(iObjInfoP->attrFailFlagsP);
    OwPalUpdateGponParams pugParams = {0};
    OwPalGponPowerMgmtParams *infoP = &(pugParams.powerMgmt);
    BcmRet ret = BCMRET_SUCCESS;

    infoP->powerReductionMgmtCapability = objP->powerReductionMgmtCapability;
    infoP->powerReductionMgmtMode       = objP->powerReductionMgmtMode;
    infoP->maxSleepInterval             = objP->maxSleepInterval;
    infoP->itransinit                   = objP->itransinit;
    infoP->itxinit                      = objP->itxinit;
    infoP->maxReceiverOffInterval       = objP->maxReceiverOffInterval;
    infoP->minAwareInterval             = objP->minAwareInterval;
    infoP->minActiveHeldInterval        = objP->minActiveHeldInterval;

    if (objP->maxiSleepIntervalExtension)
    {
        infoP->maxiSleepIntervalDoze =
          (UINT32)(objP->maxiSleepIntervalExtension >> 32);
        infoP->maxiSleepIntervalCyclicSleep =
          (UINT32)(objP->maxiSleepIntervalExtension & 0xffffffff);
    }
    else
    {
        infoP->maxiSleepIntervalDoze = objP->maxSleepInterval;
        infoP->maxiSleepIntervalCyclicSleep = objP->maxSleepInterval;
    }

    ret = _owpal_updateGpon(OWPAL_UPDTGPON_POWERMGMT, NULL,
      &pugParams);
    if (ret != BCMRET_SUCCESS)
    {
        omciLog_error("_owpal_updateGpon(POWERMGMT) failed, ret=%d",
          ret);
        /* For simplification, use the first (R,W) attribute. */
        setAttrFailFlagOnErrMsg(failFlagsP, powerReductionMgmtMode, ret,
          MEID(objP), "_owpal_updateGpon(POWERMGMT) failed");
    }

    omciMwLLTrace("oidMeId(%u,%u), ret=%d\n", OID(objP), MEID(objP), ret);

    return ret;
}

