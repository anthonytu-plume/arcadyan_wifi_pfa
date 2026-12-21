/***********************************************************************
 *
 *  Copyright (c) 2024 Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2024:proprietary:omcid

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
*      template (placeholder).
*
*****************************************************************************/

/* ---- Include Files ----------------------------------------------------- */

#include "owrut_defs.h"
#include "omcipm_drv_api.h"
#include "bcm_ulog.h"


/* ---- Private Constants and Types --------------------------------------- */


/* ---- Macro API definitions --------------------------------------------- */


/* ---- Private Function Prototypes --------------------------------------- */


/* ---- Private Variables ------------------------------------------------- */


/* ---- Functions --------------------------------------------------------- */

#if !defined(OMCISAL_GEN_1)

CmsRet owapi_rut_initAppCfgData(
  OmciSysConf *omciCfgDataP __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_tmctl_getQueueScheme(
  UINT32 *owner __attribute__((unused)),
  UINT32 *scheme __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

void owapi_rut_doSystemAction(
  const char *task __attribute__((unused)),
  char *cmd __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
}

CmsRet owapi_rut_doSystemActionWithTimeout(
  const char *task __attribute__((unused)),
  char *cmd __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

void owapi_rut_reboot(
  OmciRebootInfo *rebootInfoP __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
}

CmsRet owapi_rut_announceMibreset(void)
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

void owapi_rut_terminateProcess(
  SINT32 pid __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
}

BCM_OMCI_PM_STATUS owapi_rut_getDnsStats(
  void *dnsStats __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return OMCI_PM_STATUS_SUCCESS;
}

#endif /* OMCISAL_GEN_1 */

#if !defined(OMCISAL_SWDL_1)

CmsRet owapi_rut_getSwImgInfo(
  OmciSwImgId swId __attribute__((unused)),
  OmciSwImgInfo *swInfoP __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

UBOOL8 owapi_rut_isFlashImageInProgress(
  OmciSwImgId swId __attribute__((unused)),
  CmsRet *resultP __attribute__((unused)))
{
    return FALSE;
}

CmsRet owapi_rut_startSwdl(
  OmciSwImgId swId __attribute__((unused)),
  UINT32 imgSize __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_dlSection(
  OmciSwImgId swId __attribute__((unused)),
  UINT8 *bufP __attribute__((unused)),
  UINT32 bufLen __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_endSwdl(
  OmciSwImgId swId __attribute__((unused)),
  UINT32 imgCrc __attribute__((unused)),
  UINT32 imgSize __attribute__((unused)),
  OmciEndswdlCallback cbFunc __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_activateSwImg(
  OmciSwImgId swId __attribute__((unused)),
  OmciSwImgInfo *swInfoP __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_invalidateConfigFlash(void)
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_commitSwImg(
  OmciSwImgId swId __attribute__((unused)),
  OmciSwImgInfo *swInfoP __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_setSwImageValidFlag(
  OmciSwImgId swId __attribute__((unused)),
  UBOOL8 isValid __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

#endif /* OMCISAL_SWDL_1 */

#if !defined(OMCISAL_GPONDM_1)

void owapi_rut_cxtInit(omciRutCxt *rutCxtP __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
}

CmsRet owapi_rut_exit(void)
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_sendServiceInfoMsg(
  const OmciServiceMsgBody *pService __attribute__((unused)),
  UINT8 sendFlags __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_getBrgFwdMask(
  UINT32 *brgFwdMask __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_getXponCfgData(
  OmciXponCfgParams *xponCfgP __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

void owapi_rut_updateDfltMibData(
  OmciDfltMibData *dlftMibData __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
}

void owapi_rut_updateOmciCfg(
  OwSalResourceId *rcIdP __attribute__((unused)),
  OwSalUpdateParams *salParamsP __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
}

void owapi_rut_updateOpticalTrxData(
  GponOpticalTrxData *opticalTrxDataP __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
}

void owapi_rut_updateTcLayerStatus(
  GponOnuTcLayerStatus *tcStatusP __attribute__((unused)),
  UINT32 *alarmMapP __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
}

void owapi_rut_updateOmciEthFlows(
  OmciEthFlows *ethFlowsP __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
}

void owapi_rut_updateOmciOperStatus(
  UBOOL8 operStatus __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
}

void owapi_rut_updateUniPortOmciControl(
  OmciPhyInfo_t *uniPortP __attribute__((unused)),
  UBOOL8 taken __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
}

CmsRet owapi_rut_addAutoObject(
  UINT32 omciOid __attribute__((unused)),
  UINT32 meId __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_setAutoObject(
  UINT32 omciOid __attribute__((unused)),
  UINT32 meId __attribute__((unused)),
  void *objP __attribute__((unused)),
  void *bcmPrivDataP __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_delAutoObject(
  UINT32 omciOid __attribute__((unused)),
  UINT32 meId __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

#endif /* OMCISAL_GPONDM_1 */

/* Multicast related handlers. */

#if !defined(OMCISAL_MCAST_1) && !defined(OMCISAL_MCAST_2)

CmsRet owapi_rut_getOmciMcastCfgInfo(
  omciMcastCfgInfo *mcastCfgInfo __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_reloadMcastCtrl(void)
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_updateIgmpMldSnoopingIntfList(
  char *mcastBrgIfName __attribute__((unused)),
  UBOOL8 isAdd __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_updateMcastCtrlIfNames(
  char *mcastIfNames __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_setOmciMcastCfgInfo(
  omciMcastCfgInfo *mcastCfgInfo __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

#endif /* OMCISAL_MCAST_1 || OMCISAL_MCAST_2 */

/* IPHOST related handlers. */

#if !defined(OMCISAL_IPHOST_1)

UINT32 owapi_rut_startPing(
  char *cmd __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return 0;
}

UINT32 owapi_rut_startTraceroute(
  char *cmd __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return 0;
}

CmsRet owapi_rut_startStopIpv4DhcpClient(
  omciIpv4DhcpCfg *dhcpv4CfgP __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

void owapi_rut_configTcpUdpTosRules(
  omciTcpUdpCfg *tcpUdpCfgP __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
}

CmsRet owapi_rut_configIpv4Host(
  omciIpv4HostCfg *ipv4CfgP __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_configIpv6Host(
  omciIpv6HostCfg *ipv6CfgP __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_startStopIpv6DhcpClient(
  omciIpv6DhcpCfg *dhcpv6CfgP __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_updateIpv6Addr(
  OmciEntryAction action __attribute__((unused)),
  OmciIpv6Addr *ipAddrP __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_updateIpv6DefaultRouter(
  OmciEntryAction action __attribute__((unused)),
  OmciIpv6Addr *ipAddrP __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

#endif /* OMCISAL_IPHOST_1 */

/* Voice related handlers. */

#if !defined(OMCISAL_VOICE_1)

UBOOL8 owapi_rut_IsVoiceOmciManaged(void)
{
    bcmuLog_notice("Placeholder");
    return FALSE;
}

void owapi_rut_disablePptpPotsUni(
  UINT32 lineIdx __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
}

void owapi_rut_enablePptpPotsUni(
  UINT32 lineIdx __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
}

void owapi_rut_disableAllPptpPotsUni(void)
{
    bcmuLog_notice("Placeholder");
}

void owapi_rut_enableAllPptpPotsUni(void)
{
    bcmuLog_notice("Placeholder");
}

CmsRet owapi_rut_configSipDns(
  const char *dns1 __attribute__((unused)),
  const char *dns2 __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_setVoipBoundIfNameAddress(
  UINT32 ipHostMeId __attribute__((unused)),
  char *ipAddr __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

void owapi_rut_MapVoIpMediaProfile(
  int lineIdx __attribute__((unused)),
  VoIpMediaProfileObject *omciVoIpMediaProfPtr __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
}

void owapi_rut_MapVoiceServiceProfile(
  int lineIdx __attribute__((unused)),
  VoiceServiceProfileObject *omciVoiceServicePtr __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
}

void owapi_rut_MapRtpProfileData(
  RtpProfileDataObject *omciRtpProfilePtr __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
}

void owapi_rut_MapPptpPotsUni(
  int lineIdx __attribute__((unused)),
  PptpPotsUniObject *omciPptpPotsUniObjectPtr __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
}

void owapi_rut_MapVoIpApplServiceProfile(
  int lineIdx __attribute__((unused)),
  VoIpAppServiceProfileObject *omciVoIpAppSvcProfPtr __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
}

void owapi_rut_MapVoIpConfigData(
  VoIpConfigDataObject *voipConfigDataPtr __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
}

void owapi_rut_MapSipAgentHostPartUri(
  int lineIdx __attribute__((unused)),
  char *hostPartUrl __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
}

void owapi_rut_MapNetworkDialPlan(
  UINT8 digitMap[] __attribute__((unused)),
  UINT32 critDigitTimer __attribute__((unused)),
  UINT32 partDigitTimer __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
}

CmsRet owapi_rut_setSipReregHeadStartTime(
  UINT32 lineIdx __attribute__((unused)),
  UINT32 reregVal __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_setSipRegisterExpirationTime(
  UINT32 lineIdx __attribute__((unused)),
  UINT32 expireVal __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_setSipOutboundProxyAddress(
  UINT32 lineIdx __attribute__((unused)),
  const char *address __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_setSipAuthUsername(
  UINT32 lineIdx __attribute__((unused)),
  const char *user __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_setSipAuthPassword(
  UINT32 lineIdx __attribute__((unused)),
  const char *password __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_setSipUserPartAor(
  UINT32 lineIdx __attribute__((unused)),
  const char *userPartAor __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_setSipProxyServerAddress(
  UINT32 lineIdx __attribute__((unused)),
  const char *address __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_setSipRegistrarAddress(
  UINT32 lineIdx __attribute__((unused)),
  const char *address __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_SendUploadComplete(void)
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

CmsRet owapi_rut_GetRtpStats(
  int physPortId __attribute__((unused)),
  BCM_OMCI_PM_RTP_COUNTER *rtpStatsP __attribute__((unused)))
{
    bcmuLog_notice("Placeholder");
    return CMSRET_SUCCESS;
}

#endif /* OMCISAL_VOICE_1 */
