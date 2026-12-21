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
*      Header file for the xPON data models (BBF and RDK).
*
*****************************************************************************/

#ifndef _OWRUT_DM_WRAP_H_
#define _OWRUT_DM_WRAP_H_

/* ---- Include Files ----------------------------------------------------- */

#include "omcisdk_dts.h"
#include "owrut_defs.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

/* BBF XPON DM. */

CmsRet dmBBF_initDataModel(OmciSysConf *omciCfgDataP);
CmsRet dmBBF_exitDataModel(void);
CmsRet dmBBF_updateDfltMib(OmciDfltMibData *dlftMibDataP);
CmsRet dmBBF_updateOpticalTrxDataInDb(GponOpticalTrxData *opticalTrxDataP);
CmsRet dmBBF_updateOmciAniCfgInDb(OmciAniCfg *aniCfgP);
CmsRet dmBBF_updateOmciVeipCfgInDb(OmciUniCfg *uniCfgP);
CmsRet dmBBF_updateOmciGemDataInDb(UINT16 gemPortId, OmciGemCfg *cfgP);
CmsRet dmBBF_deleteAllGemDataInDb(void);
CmsRet dmBBF_updateOmciSwImgInfoInDb(OmciSwImgId swId, OmciSwImgInfo *swInfoP);
CmsRet dmBBF_updateTcLayerStatusInDb(GponOnuTcLayerStatus *tcStatusP);
CmsRet dmBBF_updateTcLayerAlarmsInDb(UINT32 *alarmMapP);
CmsRet dmBBF_updateVeipOperStatusInDb(UBOOL8 operStatus);
CmsRet dmBBF_getCfgDataInDb(OmciXponCfgParams *xponCfgP);

/* RDK GPON DM. */

CmsRet dmRDK_initDataModel(OmciSysConf *omciCfgDataP);
CmsRet dmRDK_updateOpticalTrxDataInDb(GponOpticalTrxData *opticalTrxDataP);
CmsRet dmRDK_updateOmciAniCfgInDb(OmciAniCfg *aniCfgP);
CmsRet dmRDK_updateOmciVeipCfgInDb(OmciUniCfg *uniCfgP);
CmsRet dmRDK_updateOmciEthFlowsInDb(OmciEthFlows *ethFlowsP);
CmsRet dmRDK_updateOmciGemDataInDb(UINT16 gemPortId, OmciGemCfg *cfgP);
CmsRet dmRDK_deleteAllGemDataInDb(void);
CmsRet dmRDK_updateTcLayerStatusInDb(GponOnuTcLayerStatus *tcStatusP);
CmsRet dmRDK_updateTcLayerAlarmsInDb(UINT32 *alarmMapP);
CmsRet dmRDK_updateOmciOperStatusInDb(UBOOL8 operStatus);
CmsRet dmRDK_updateVeipOperStatusInDb(UBOOL8 operStatus);
CmsRet dmRDK_updateTr069MgmtServerInDb(UINT16 rcId, OmciAcsCfg *acsCfgP);

/* DM wrappers. */

/* Selectively call dmRDK_ or dmBBF_ based on compilation flags. */

static inline CmsRet dmPON_initDataModel(
  OmciSysConf *omciCfgDataP __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

#if defined(DMP_XPON_RDK_DM_1)
    ret = dmRDK_initDataModel(omciCfgDataP);
#elif defined(DMP_XPON_BBF_DM_1)
    ret = dmBBF_initDataModel(omciCfgDataP);
#endif /* DMP_XPON_RDK_DM_1 */

    return ret;
}

static inline CmsRet dmPON_exitDataModel(void)
{
    CmsRet ret = CMSRET_SUCCESS;

#if defined(DMP_XPON_BBF_DM_1)
    ret = dmBBF_exitDataModel();
    /* Keep the RDK implementation as is, no exitDataModel. */
#endif /* DMP_XPON_BBF_DM_1 */

    return ret;
}

static inline CmsRet dmPON_updateDfltMibInDb(
  OmciDfltMibData *dlftMibDataP __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

#if defined(DMP_XPON_BBF_DM_1)
    ret = dmBBF_updateDfltMib(dlftMibDataP);
#endif /* DMP_XPON_BBF_DM_1 */

    return ret;
}

static inline CmsRet dmPON_updateOpticalTrxDataInDb(
  GponOpticalTrxData *opticalTrxDataP __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

#if defined(DMP_XPON_RDK_DM_1)
    ret = dmRDK_updateOpticalTrxDataInDb(opticalTrxDataP);
#elif defined(DMP_XPON_BBF_DM_1)
    ret = dmBBF_updateOpticalTrxDataInDb(opticalTrxDataP);
#endif /* DMP_XPON_RDK_DM_1 */

    return ret;
}

static inline CmsRet dmPON_updateOmciAniCfgInDb(
  OmciAniCfg *aniCfgP __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

#if defined(DMP_XPON_RDK_DM_1)
    ret = dmRDK_updateOmciAniCfgInDb(aniCfgP);
#elif defined(DMP_XPON_BBF_DM_1)
    ret = dmBBF_updateOmciAniCfgInDb(aniCfgP);
#endif /* DMP_XPON_RDK_DM_1 */

    return ret;
}

static inline CmsRet dmPON_updateOmciVeipCfgInDb(
  OmciUniCfg *uniCfgP __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

#ifdef DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1
#if defined(DMP_XPON_RDK_DM_1)
    ret = dmRDK_updateOmciVeipCfgInDb(uniCfgP);
#elif defined(DMP_XPON_BBF_DM_1)
    ret = dmBBF_updateOmciVeipCfgInDb(uniCfgP);
#endif /* DMP_XPON_RDK_DM_1 */
#endif /* DMP_X_BROADCOM_COM_GPONRG_OMCI_FULL_1 */

    return ret;
}

static inline CmsRet dmPON_updateOmciEthFlowsInDb(
  OmciEthFlows *ethFlowsP __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

#if defined(DMP_XPON_RDK_DM_1)
    ret = dmRDK_updateOmciEthFlowsInDb(ethFlowsP);
#endif /* DMP_XPON_RDK_DM_1 */

    return ret;
}

static inline CmsRet dmPON_updateOmciGemDataInDb(
  UINT16 gemPortId __attribute__((unused)),
  OmciGemCfg *cfgP __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

#if defined(DMP_XPON_RDK_DM_1)
    ret = dmRDK_updateOmciGemDataInDb(gemPortId, cfgP);
#elif defined(DMP_XPON_BBF_DM_1)
    ret = dmBBF_updateOmciGemDataInDb(gemPortId, cfgP);
#endif /* DMP_XPON_RDK_DM_1 */

    return ret;
}

static inline CmsRet dmPON_deleteAllGemDataInDb(void)
{
    CmsRet ret = CMSRET_SUCCESS;

#if defined(DMP_XPON_RDK_DM_1)
    ret = dmRDK_deleteAllGemDataInDb();
#elif defined(DMP_XPON_BBF_DM_1)
    ret = dmBBF_deleteAllGemDataInDb();
#endif /* DMP_XPON_RDK_DM_1 */

    return ret;
}

static inline CmsRet dmPON_updateOmciSwImgInfoInDb(
  OmciSwImgId swId __attribute__((unused)),
  OmciSwImgInfo *swInfoP __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

#if defined(DMP_XPON_BBF_DM_1)
    /* No software image info in the RDK DM. */
    ret = dmBBF_updateOmciSwImgInfoInDb(swId, swInfoP);
#endif /* DMP_XPON_BBF_DM_1 */

    return ret;
}

static inline CmsRet dmPON_updateTcLayerStatusInDb(
  GponOnuTcLayerStatus *tcStatusP __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

#if defined(DMP_XPON_RDK_DM_1)
    ret = dmRDK_updateTcLayerStatusInDb(tcStatusP);
#elif defined(DMP_XPON_BBF_DM_1)
    ret = dmBBF_updateTcLayerStatusInDb(tcStatusP);
#endif /* DMP_XPON_RDK_DM_1 */

    return ret;
}

static inline CmsRet dmPON_updateTcLayerAlarmsInDb(
  UINT32 *alarmMapP __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

#if defined(DMP_XPON_RDK_DM_1)
    ret = dmRDK_updateTcLayerAlarmsInDb(alarmMapP);
#elif defined(DMP_XPON_BBF_DM_1)
    ret = dmBBF_updateTcLayerAlarmsInDb(alarmMapP);
#endif /* DMP_XPON_RDK_DM_1 */

    return ret;
}

static inline CmsRet dmPON_updateOmciOperStatusInDb(
  UBOOL8 operStatus __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

#if defined(DMP_XPON_RDK_DM_1)
    ret = dmRDK_updateOmciOperStatusInDb(operStatus);
#endif /* DMP_XPON_RDK_DM_1 */

    return ret;
}

static inline CmsRet dmPON_updateVeipOperStatusInDb(
  UBOOL8 operStatus __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

#if defined(DMP_XPON_RDK_DM_1)
    ret = dmRDK_updateVeipOperStatusInDb(operStatus);
#elif defined(DMP_XPON_BBF_DM_1)
    ret = dmBBF_updateVeipOperStatusInDb(operStatus);
#endif /* DMP_XPON_RDK_DM_1 */

    return ret;
}

static inline CmsRet dmPON_updateTr069MgmtServerInDb(
  UINT16 rcId __attribute__((unused)),
  OmciAcsCfg *acsCfgP __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

#if defined(DMP_XPON_RDK_DM_1)
    ret = dmRDK_updateTr069MgmtServerInDb(rcId, acsCfgP);
#endif /* DMP_XPON_RDK_DM_1 */

    return ret;
}

static inline CmsRet dmPON_getCfgDataInDb(
  OmciXponCfgParams *xponCfgP __attribute__((unused)))
{
    CmsRet ret = CMSRET_SUCCESS;

    /* Default values. */
    initDefaultXponCfgParams(xponCfgP);
#if defined(DMP_XPON_BBF_DM_1)
    ret = dmBBF_getCfgDataInDb(xponCfgP);
#endif /* DMP_XPON_RDK_DM_1 */

    return ret;
}


#endif /* _OWRUT_DM_WRAP_H_ */
