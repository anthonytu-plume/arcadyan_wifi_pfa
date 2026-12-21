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
*      Header file for SAL API handlers.
*
*****************************************************************************/

#ifndef _OWRUT_PROC_H_
#define _OWRUT_PROC_H_

/* ---- Include Files ----------------------------------------------------- */

#include "owrut_defs.h"
#include "omcipm_drv_api.h"


/* ---- Constants and Types ----------------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Variable Externs -------------------------------------------------- */


/* ---- Function Prototypes ----------------------------------------------- */

/* General handlers. */

void owapi_rut_cxtInit(omciRutCxt *rutCxtP);
CmsRet owapi_rut_exit(void);

/* Action related handlers. */

void owapi_rut_doSystemAction(const char *task, char *cmd);
CmsRet owapi_rut_doSystemActionWithTimeout(const char *task, char *cmd);
void owapi_rut_reboot(OmciRebootInfo *rebootInfoP);
CmsRet owapi_rut_reloadMcastCtrl(void);
void owapi_rut_terminateProcess(SINT32 pid);
CmsRet owapi_rut_invalidateConfigFlash(void);
UINT32 owapi_rut_startPing(char *cmd);
UINT32 owapi_rut_startTraceroute(char *cmd);

/* Event related handlers. */

CmsRet owapi_rut_announceMibreset(void);
CmsRet owapi_rut_sendServiceInfoMsg(const OmciServiceMsgBody *pService,
  UINT8 sendFlags);

/* SWDL related handlers. */

CmsRet owapi_rut_startSwdl(OmciSwImgId swId, UINT32 imgSize);
CmsRet owapi_rut_dlSection(OmciSwImgId swId, UINT8 *bufP, UINT32 bufLen);
CmsRet owapi_rut_endSwdl(OmciSwImgId swId, UINT32 imgCrc, UINT32 imgSize,
  OmciEndswdlCallback cbFunc);
CmsRet owapi_rut_activateSwImg(OmciSwImgId swId, OmciSwImgInfo *swInfoP);
CmsRet owapi_rut_commitSwImg(OmciSwImgId swId, OmciSwImgInfo *swInfoP);
CmsRet owapi_rut_setSwImageValidFlag(OmciSwImgId swId, UBOOL8 isValid);

/* Get related handlers. */

CmsRet owapi_rut_initAppCfgData(OmciSysConf *omciCfgData);
CmsRet owapi_rut_getSwImgInfo(OmciSwImgId swId, OmciSwImgInfo *swInfoP);
UBOOL8 owapi_rut_isFlashImageInProgress(OmciSwImgId swId, CmsRet *resultP);
/* TODO: the API should be per UNI port based. */
CmsRet owapi_rut_getOmciMcastCfgInfo(omciMcastCfgInfo *mcastCfgInfo);
CmsRet owapi_rut_tmctl_getQueueScheme(UINT32 *owner, UINT32 *scheme);
CmsRet owapi_rut_getBrgFwdMask(UINT32 *brgFwdMask);
CmsRet owapi_rut_getXponCfgData(OmciXponCfgParams *xponCfgP);
BCM_OMCI_PM_STATUS owapi_rut_getDnsStats(void *dnsStats);

/* Update (Transceiver/GPON/OMCI) related handlers. */

void owapi_rut_updateDfltMibData(OmciDfltMibData *dlftMibData);
void owapi_rut_updateOmciCfg(OwSalResourceId *rcIdP,
  OwSalUpdateParams *salParamsP);
void owapi_rut_updateOpticalTrxData(GponOpticalTrxData *opticalTrxDataP);
void owapi_rut_updateTcLayerStatus(GponOnuTcLayerStatus *tcStatusP,
  UINT32 *alarmMapP);
void owapi_rut_updateOmciEthFlows(OmciEthFlows *ethFlowsP);
void owapi_rut_updateOmciOperStatus(UBOOL8 operStatus);
void owapi_rut_updateUniPortOmciControl(OmciPhyInfo_t *uniPortP,
  UBOOL8 taken);

/* Update (auto-object) related APIs. */

CmsRet owapi_rut_addAutoObject(UINT32 omciOid, UINT32 meId);
CmsRet owapi_rut_setAutoObject(UINT32 omciOid, UINT32 meId, void *objP,
  void *bcmPrivDataP);
CmsRet owapi_rut_delAutoObject(UINT32 omciOid, UINT32 meId);

/* Update (multicast) related handlers. */

CmsRet owapi_rut_updateIgmpMldSnoopingIntfList(char *mcastBrgIfName,
  UBOOL8 isAdd);
CmsRet owapi_rut_updateMcastCtrlIfNames(char *mcastIfName);
CmsRet owapi_rut_setOmciMcastCfgInfo(omciMcastCfgInfo *mcastCfgInfo);

/* Update (IPHOST) related handlers. */

CmsRet owapi_rut_startStopIpv4DhcpClient(omciIpv4DhcpCfg *dhcpv4CfgP);
void owapi_rut_configTcpUdpTosRules(omciTcpUdpCfg *tcpUdpCfgP);
CmsRet owapi_rut_configIpv4Host(omciIpv4HostCfg *ipv4CfgP);
CmsRet owapi_rut_configIpv6Host(omciIpv6HostCfg *ipv6CfgP);
CmsRet owapi_rut_startStopIpv6DhcpClient(omciIpv6DhcpCfg *dhcpv6CfgP);
CmsRet owapi_rut_updateIpv6Addr(OmciEntryAction action,
  OmciIpv6Addr *ipAddrP);
CmsRet owapi_rut_updateIpv6DefaultRouter(OmciEntryAction action,
  OmciIpv6Addr *ipAddrP);

/* Get (Voice) related handlers. */

UBOOL8 owapi_rut_IsVoiceOmciManaged(void);
CmsRet owapi_rut_GetRtpStats(int physPortId,
  BCM_OMCI_PM_RTP_COUNTER *rtpStatsP);

/* Update (Voice) related handlers. */

void owapi_rut_disablePptpPotsUni(UINT32 lineIdx);
void owapi_rut_enablePptpPotsUni(UINT32 lineIdx);
void owapi_rut_disableAllPptpPotsUni(void);
void owapi_rut_enableAllPptpPotsUni(void);
CmsRet owapi_rut_configSipDns(const char *dns1, const char *dns2);
CmsRet owapi_rut_setVoipBoundIfNameAddress(UINT32 ipHostMeId, char *ipAddr);

void owapi_rut_MapVoIpMediaProfile(int lineIdx,
  VoIpMediaProfileObject *omciVoIpMediaProfileObjectPtr);
void owapi_rut_MapVoiceServiceProfile(int lineIdx,
  VoiceServiceProfileObject *omciVoiceServiceObjectPtr);
void owapi_rut_MapRtpProfileData(RtpProfileDataObject *omciRtpProfilePtr);
void owapi_rut_MapPptpPotsUni(int lineIdx,
  PptpPotsUniObject *omciPptpPotsUniObjectPtr);
void owapi_rut_MapVoIpApplServiceProfile(int lineIdx,
  VoIpAppServiceProfileObject *omciVoIpAppServiceProfilePtr);
void owapi_rut_MapVoIpConfigData(VoIpConfigDataObject *voipConfigDataPtr);

void owapi_rut_MapSipAgentHostPartUri(int lineIdx, char *hostPartUrl);
void owapi_rut_MapNetworkDialPlan(UINT8 digitMap[], UINT32 critDigitTimer,
  UINT32 partDigitTimer);
CmsRet owapi_rut_setSipReregHeadStartTime(UINT32 lineIdx,
  UINT32 reregVal);
CmsRet owapi_rut_setSipRegisterExpirationTime(UINT32 lineIdx,
  UINT32 expireVal);
CmsRet owapi_rut_setSipOutboundProxyAddress(UINT32 lineIdx,
  const char *address);
CmsRet owapi_rut_setSipAuthUsername(UINT32 lineIdx, const char *user);
CmsRet owapi_rut_setSipAuthPassword(UINT32 lineIdx, const char *password);
CmsRet owapi_rut_setSipUserPartAor(UINT32 lineIdx,
  const char *userPartAor);
CmsRet owapi_rut_setSipProxyServerAddress(UINT32 lineIdx,
  const char *address);
CmsRet owapi_rut_setSipRegistrarAddress(UINT32 lineIdx,
  const char *address);
CmsRet owapi_rut_SendUploadComplete(void);


#endif /* _OWRUT_PROC_H_ */
