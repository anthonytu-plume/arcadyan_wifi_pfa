/**********************************************************************************
** <:copyright-BRCM:2021:proprietary:sip
** 
**    Copyright (c) 2021 Broadcom 
**    All Rights Reserved
** 
**  This program is the proprietary software of Broadcom and/or its
**  licensors, and may only be used, duplicated, modified or distributed pursuant
**  to the terms and conditions of a separate, written license agreement executed
**  between you and Broadcom (an "Authorized License").  Except as set forth in
**  an Authorized License, Broadcom grants no license (express or implied), right
**  to use, or waiver of any kind with respect to the Software, and Broadcom
**  expressly reserves all rights in and to the Software and all intellectual
**  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
**  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
**  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
** 
**  Except as expressly set forth in the Authorized License,
** 
**  1. This program, including its structure, sequence and organization,
**     constitutes the valuable trade secrets of Broadcom, and you shall use
**     all reasonable efforts to protect the confidentiality thereof, and to
**     use this information only in connection with your use of Broadcom
**     integrated circuit products.
** 
**  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
**     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
**     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
**     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
**     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
**     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
**     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
**     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
**     PERFORMANCE OF THE SOFTWARE.
** 
**  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
**     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
**     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
**     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
**     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
**     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
**     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
**     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
**     LIMITED REMEDY.
** :>
***********************************************************************************/

/***********************************************************************************
**
**    Description:
**
**      This file implements the consolidated default CCTK and CMGR settings.
**
***********************************************************************************/

/* ---- Include Files ----------------------------------------------------------- */
#include <cmInc.h>
#include <cfgMain.h>
#include <stdio.h>      // otherwise NULL is undefined

/* ---- Public Variables -------------------------------------------------------- */
/* This handler is defined in implemented in the call client, this is where we
** receive and handle the logs coming from the CCTK and SIP stack modules.
*/
void cctkVoiceTraceHandler( BOS_UINT16 uLevel,
                            BOS_UINT16 uGroup,
                            const BOS_UINT8 *pcTraceStr );

////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////

#define CCTKUAH_DSL "Brcm-Cctk/v2.2.0 M5T SIP Stack/4.1.10.16"

CCTKDFTALLCFG gCfgBlkDefault =
{
   /////////////////////////////////////////////////////////////////////////////
   // CFGSYS
   .sys =
   {
      // CFGSYSXTL
      .xtl =
      {
         // CFGSENET
         .net =
         {
            // CFGSENETGEN
            .gen =
            {
               // main
               .host =
               {
                  // CCTKHOSTINFO
                  .uNum = 0,     // *** Overwritten by DevConcept
                  .addr =
                  {
                     // CCTKHOSTADDR
                     {
                        .ipAddr = { },    // *** Overwritten by DevConcept, IpAddress
                        .uScopeId = 0,    // *** Overwritten by DevConcept, uInterface
                        .pcFqdn = NULL,   // *** Overwritten by DevConcept, pcFQDN
                        .access =
                        {
                           // CCTKACCESSINFO
                           .uNum = 0,
                           .net =
                           {
                              {
                                 // CCTKACCESSNET
                                 .addr = { },
                                 .mask = { },
                              },
                           },
                        },
                     },
                  },
               },
               .dns =
               {
                  // CCTKHOSTINFO
                  .uNum = 0,     // *** Overwritten by DevConcept
                  .addr =
                  {
                     // CCTKHOSTADDR
                     {
                        .ipAddr = { },    // *** Overwritten by DevConcept, DnsIpAddressPri, DnsIpAddressSec
                        .uScopeId = 0,
                        .pcFqdn = NULL,
                        .access =
                        {
                           // CCTKACCESSINFO
                           .uNum = 0,
                           .net =
                           {
                              {
                                 // CCTKACCESSNET
                                 .addr = { },
                                 .mask = { },
                              },
                           },
                        },
                     },
                  },
               },
               .bSipStackDnsRes = BOS_TRUE,     // BOS_BOOL *** Overwritten by DevConcept, bUseSipStackDnsResolver
                                                //          *** Overwritten early in cmCctkStartupPreamble()
               // ext
               .port =
               {
                  // CCTKLOCPORT - eCCTKPARM_EC_LOCPORT
                  .uSipPort = 0,          // *** Overwritten by DevConcept, uSIPRecvPort
                  .uSipsPort = 0,
                  .bNoSymUdp = BOS_FALSE,
               },
               .transport =
               {
                  // CCTKSIGTRANS - eCCTKPARM_EC_TRANSPORT
                  .uSigTrans = CCTK_TRANSPORT_UDP,                         // *** Overwritten by PCSCFConcept, uSigTrans
                  .uTcpFallbackThresh = CCTK_TRANSPORT_TCP_FALLBACK_MTU,   // *** Overwritten by PCSCFConcept, bIgnoreTcpFallBack
                  .bKeepAlive = BOS_TRUE,                                  // *** Overwritten by PCSCFConcept, bDisableKeepAlive
               },
               .tls =
               {
                  // CCTKTLSCFG - eCCTKPARM_EC_TLSCFG
                  .ppcCertChain = NULL,      // *** Overwritten by SecConcept, ppcCertChain
                  .ppcTrustedCerts = NULL,   // *** Overwritten by SecConcept, ppcTrustedCerts
                  .pcPrivKey = NULL,         // *** Overwritten by SecConcept, pcPrivKey
                  .pcCipher = NULL,          // *** Overwritten by SecConcept, pcCipher
                  .bClientAuth = BOS_FALSE,  // *** Overwritten by SecConcept, bClientAuth
                  .bServerAuth = BOS_FALSE,  // *** Overwritten by SecConcept, bServerAuth
                  .preGenDhPrime =
                  {
                     // CCTKDHPRIME
                     .puPrime = NULL,        // *** Overwritten by SecConcept, preGenDhPrime.puPrime
                     .uLen = 0,              // *** Overwritten by SecConcept, preGenDhPrime.uLen
                  },
               },
               .cnx =
               {
                  // CCTKCNXCFG - eCCTKPARM_EC_CNXACTIVITY
                  .uMinCnx = 5,
                  .uMaxCnx = 10,
                  .uMaxIdleTime = 64,
               },
            },
            // CFGSENETPROT
            .prot =
            {
               // CFGSENETPROTGEN
               .gen =
               {
                  // main
                  .emgAddr =
                  {
                     // CCTKEMGADDR
                     .pcHouseNum = NULL,        // *** Overwritten by DevConcept, locInfo.civicInfo.HNO
                     .pcStreet = NULL,          // *** Overwritten by DevConcept, locInfo.civicInfo.A6
                     .pcCity = NULL,            // *** Overwritten by DevConcept, locInfo.civicInfo.A3
                     .pcSubDiv = NULL,          // *** Overwritten by DevConcept, locInfo.civicInfo.A1
                     .pcCountry = NULL,         // *** Overwritten by DevConcept, locInfo.civicInfo.country
                     .pcPostal = NULL,          // *** Overwritten by DevConcept, locInfo.civicInfo.PC
                     .pcLocInfo = NULL,         // *** Overwritten by DevConcept, locInfo.civicInfo.LOC
                     .pcTimeStamp = NULL,       // *** Overwritten by DevConcept, locInfo.civicInfo.civicTimeStamp
                     .pcPos = NULL,             // *** Overwritten by DevConcept, locInfo.geoInfo.pos
                     .pcSrsName = NULL,         // *** Overwritten by DevConcept, locInfo.geoInfo.srsName
                     .pcFLR = NULL,             // *** Overwritten by DevConcept, locInfo.geoInfo.FLR
                     .pcGeoTimeStamp = NULL,    // *** Overwritten by DevConcept, locInfo.geoInfo.geoTimeStamp
                     .bUseGeoLoc = BOS_FALSE,   // *** Overwritten by DevConcept
                  },
                  .uInterop = 0, // *** Overwritten by DevConcept, uCctkInterop
                  .sigBehave =
                  {
                     // CCTKSIGBEHAVE
                     .uTx = 0,   // *** Overwritten by DevConcept, uCctkSigBehaveTx
                     .uRx = 0,   // *** Overwritten by DevConcept, uCctkSigBehaveRx
                     .uDisableAllowEvts = 0, // *** Overwritten by DevConcept, uCctkDisableAllowEvts
                  },
                  // ext
                  .uaIdHdr =
                  {
                     // CCTKUAIDHDR - eCCTKPARM_EC_UAIDHDR
                     .pcUaHdr = (BOS_UINT8*)CCTKUAH_DSL,    // BOS_UINT8*
                     .eUaHdrFmt = eCCTKUAHDRFMT_APPONLY,    // CCTKUAHDRFMT
                     .pcSvrHdr = NULL,                      // BOS_UINT8*
                     .pcSipInstId = NULL,                   // BOS_UINT8* - *** Overwritten by DevConcept, pMAC
                  },
                  .routingHdr =
                  {
                     // CCTKROUTINGHDR - eCCTKPARM_EC_ROUTINGHDR
                     .uMaxFwds = 0,
                  },
                  .eDnsMode = eCCTKDNSMODE_ALL, // CCTKDNSMODE - eCCTKPARM_EC_DNSMODE
                  .imsCfg =
                  {
                     // CCTKIMSCFG - eCCTKPARM_EC_IMSCFG
                     .bImsMode = BOS_FALSE,           // *** Overwritten by DevConcept, bImsMode
                     .bNoAuthHdrReg = BOS_FALSE,
                     .bClidInfoFrom = BOS_FALSE,
                     .bClidInfoPaiSip = BOS_TRUE,     // set if SIP_CLID_FROM_PAI_SIP_URI
                     .bCnamePaiSip = BOS_FALSE,       // set if SIP_CNAME_FROM_PAI_TEL_URI
                     .bIgnoreInvalidPai = BOS_TRUE,
                     .bNoClidInfoPai = BOS_FALSE,
                  },
                  .gruu =
                  {
                     // CCTKGRUUCFG - eCCTKPARM_EC_GRUUCFG
                     .eMode = eCCTKGRUUMODE_DISABLED, // disabled by default. Set to eCCTKGRUUMODE_REG if enabled
                  },
                  .pau =
                  {
                     // CCTKPAUCFG - eCCTKPARM_EC_PAUCFG
                     .bNoPauUnreg = BOS_FALSE,        // set if SIP_CFG_NO_PAU_UNREGISTER
                     .bPauNoValid = BOS_TRUE,         // set if SIP_PAU_NO_VALIDATE
                     .bPauUpdCtc = BOS_FALSE,         // set if SIP_CFG_PAU_UPDATE_CONTACT
                     .bPauUsrSwap = BOS_FALSE,        // set if SIP_CFG_PAU_USER_SWAP
                  },
                  .pani =
                  {
                     // CCTKPANICFG - eCCTKPARM_EC_PANICFG
                     .bIncludeNetworkInfo = BOS_FALSE,   // *** Overwritten by DevConcept, bIncludeNetworkInfo
                     .pcNetworkInfo = NULL,              // *** Overwritten by DevConcept, pcNetworkInfo
                  },
                  .rel =
                  {
                     // CCTKREMOVEREL - eCCTKPARM_EC_REMOVEREL
                     .bRemove100rel = BOS_FALSE,   // *** Overwritten by DevConcept, bRemove100rel
                  },
               },
               // CFGSENETPROTTMR
               .tmr =
               {
                  // main
                  // ext
                  .trans =
                  {
                     // CCTKTRANSTMRCFG - eCCTKPARM_EC_TRANSTMR
                     .uT1 = 0,         // *** Overwritten by PCSCFConcept, uTimerT1
                     .uT2 = 0,         // *** Overwritten by PCSCFConcept, uTimerT2
                     .uTimeout = 0,
                     .uT4 = 0,         // *** Overwritten by PCSCFConcept, uTimerT4
                     .uB = 0,          // *** Overwritten by PCSCFConcept, uTimerTB
                     .uD = 0,          // *** Overwritten by PCSCFConcept, uTimerTD
                     .uF = 0,          // *** Overwritten by PCSCFConcept, uTimerTF
                     .uH = 0,          // *** Overwritten by PCSCFConcept, uTimerTH
                     .uJ = 0,          // *** Overwritten by PCSCFConcept, uTimerTJ
                  },
               },
            },
         },
         // CFGSELOC
         .loc =
         {
            // CFGSELOCGEN
            .gen =
            {
               // main
               .pcSeed = NULL,  // *** Overwritten by DevConcept, pMAC
               // ext
            },
            // CFGSELOCDEBUG
            .debug =
            {
               // main
               // ext
               .pktLog =
               {
                  // CCTKPKTLOG - eCCTKPARM_EC_PKTLOG
                  // Note: This is set in voiceCmSigLog.c, and
                  //       is updated run-time.
                  .ipPort =
                  {
                     // CCTKIPPORT
                     .addr =
                     {
                        // BOS_IP_ADDRESS
                        .ipType = BOS_IPADDRESS_TYPE_V6, // set at run-time
                     },
                     .uPort = 0, // set at run-time
                  },
                  .eMode = eCCTKPKTLOGMODE_SIP,          // CCTKPKTLOGMODE
               },
               .trace = 
               {
                  // CCTKTRACE - eCCTKPARM_EC_TRACE
                  // Note: .uLevel and .uGroup is set in voiceCmInterface(2).c, and
                  //       is updated run-time.
                  //       Also, this location is where the trace configs are stored
                  //       in voice app.  Not from CFM_CFG.pSys.  This is a special
                  //       case because trace config must be applied early in
                  //       the CCTK/M5T startup procedure.
                  .pHandler = &cctkVoiceTraceHandler,
                  .uLevel = CCTK_TRACELVL_ERROR,   // set at run-time
                  .uGroup = CCTK_TRACEGRP_ALL,     // set at run-time
               },
            },
         },
         // CFGSESEC
         .sec =
         {
            // CFGSESECNAT
            .nat =
            {
               .gen =
               {
                  // main
                  // ext
                  .cfg =
                  {
                     // CCTKNATGENCFG - eCCTKPARM_EC_NATGENCFG
                     .bNoRport = BOS_FALSE,
                  },
               },
               .rg =
               {
                  // main
                  // ext
                  .ctl =
                  {
                     // CCTKRGNATCTL - eCCTKPARM_EC_NATRGCTL
                     .pNatIsLanAddrFunc = NULL,
                     .pNatSesAddFunc = NULL,
                     .pNatSesDelFunc = NULL,
                  },
               },
            },
            // CFGSESECDOS
            .dos =
            {
               // main
               // ext
               .dummy = NULL, // if CCTKCFG_MEMORY_MONITORING is set, set .ePolicy = eCCTKMEMPROT_NOTIFY
            },
         },
      },
      // CFGSYSINT
      .in =
      {
         .bTlsEnabled = BOS_FALSE,  // BOS_BOOL
      },
   },

   /////////////////////////////////////////////////////////////////////////////
   // CFGUSR
   .usr =
   {
      // CFGUSR
      .xtl =
      {
         // CFGUSRXTL
         .usr =
         {
            // CFGUEUSR
            .net =
            {
               // CFGUEUSRNET
               // main
               .sipName =
               {
                  // CCTKSIPNAME - eCCTKPARM_MC_SIPNAME
                  .pcUsrName = NULL,   // *** Overwritten by UserConcept, pcUserId
                  .pcDisplay = NULL,   // *** Overwritten by UserConcept, pcDisplayInfo
                  .bUsrNameFromTempId = BOS_FALSE,
               },
               .bSecOnly = BOS_FALSE,           // *** Overwritten by UserConcept, bSigSecurity
               .bUseSipUriForTls = BOS_FALSE,   // *** Overwritten by UserConcept, bUseSipUriForTls
               .basicBrCfg =
               {
                  // CCTKBRCFG
                  .eMode = eCCTKBRSVCMODE_DISABLED,   // CCTKBRSVCMODE - *** Overwritten by PCSCFConcept, uBrSvcMode
                  .bFailover = BOS_FALSE,             // *** Overwritten by PCSCFConcept, bBackupRecovery
                  .eBackToPrimMode = eCCTKBRBACKTOPRIMMODE_DISABLED, // CCTKBRBACKTOPRIMMODE - *** Overwritten by PCSCFConcept, uBackToPrimMode
               },
               .obProxyLst =
               {
                  // CCTKROUTELST - eCCTKPARM_MC_OBPROXYLST
                  .eType = eCCTKROUTETYPE_PRELOADED,  // CCTKROUTETYPE
                  .route =
                  {
                     {
                        // CCTKROUTE
                        .addr =
                        {
                           // CCTKSIPHOST
                           .hostPort =
                           {
                              .pcAddr = NULL,   // *** Overwritten by PCSCFConcept, obProxyLst.obProxy[0].pcAddr
                              .uPort = 0,       // *** Overwritten by PCSCFConcept, obProxyLst.obProxy[0].uPort
                           },
                           .bSec = BOS_FALSE,   // *** Overwritten by UserConcept, bSigSecurity, bUseSipUriForTls
                        },
                        .bLr = BOS_FALSE,
                     },
                  },
               },
               .uDnsId = 0,   // *** Overwritten by UserConcept, pDomainList->uDomainID
               // ext
               .portCfg =
               {
                  // CCTKUSRPORTCFG - eCCTKPARM_EC_USRPORTCFG
                  .tosCfg =
                  {
                     // CCTKTOSCFG
                     .uDefault = 0, // *** Overwritten by BasicCallConcept, uNEMDSCPValueSig
                     .uEmgCall = 0, // *** Overwritten by EServicesConcept, uSigDSCPVal
                  },
               },
               .diagEvt =
               {
                  // CCTKDIAGEVTCFG - eCCTKPARM_EC_DIAGEVTCFG
                  .pcSubscriber = NULL,   // *** Overwritten by BLVConcept, pcOperId
                  .uSuberMax = 0,         // *** Overwritten by AutoRecallConcept, AutoCallbackConcept, uMaxSubSend
                  .uSubeeMax = 0,         // *** Overwritten by BLVConcept, AutoRecallConcept, AutoCallbackConcept, uMaxSubRec
               },
               .uapEvt =
               {
                  // CCTKUAPEVTCFG - eCCTKPARM_EC_UAPEVTCFG
                  .uSubExpTmr = 0,        // *** Overwritten by CallFwdConcept, uSubDuration
                  .bUnsolNtfy = BOS_TRUE, // *** Overwritten by UnsolicitedUAProfileConcept, bUnsolNtfy
                  .bSimServsXml = BOS_FALSE, // *** Overwritten by PCSCFConcept, bSimServsXml
                  .uNum = 0,              // *** Overwritten by DNDConcept, SCFConcept, CallFwdConcept, pcAUID
                  .bBasic = BOS_FALSE,    // *** Set to BOS_TRUE when CCTK_SIGBEHVTX_ADDNETWORKREDIRCTHDR is set (NONPKTCCFWD)
                  .bXmlTone = BOS_FALSE,
                  .pcProfile = { },       // *** Overwritten by DNDConcept, SCFConcept, CallFwdConcept, pcAUID
               },
               .cfrEvt =
               {
                  // CCTKCFREVTCFG - eCCTKPARM_EC_CFREVTCFG
                  .bCfrEvtSupport = BOS_FALSE,
                  .uSubExpTmr = 0,
               },
               .emgCfg =
               {
                  // CCTKUSREMGCFG - eCCTKPARM_EC_USREMGCFG
                  .bEndCallOnInc = BOS_FALSE,   // set if SIP_CFG_END_CALLS_ACPT_INC_EMERGENCY
               },
               .brCfg =
               {
                  // CCTKUSRBRCFG - eCCTKPARM_EC_USRBRCFG
                  .bSipOptions = BOS_FALSE,                    // *** Overwritten by PCSCFConcept, bSipOptions
                  .bEnableInbdReg = BOS_FALSE,                 // *** Overwritten by RFC3261/IMS concept, set to BOS_FALSE
                  .eBackoffMode = eCCTKBRBKOFFMODE_ALLFAILED,
                  .bOutboundBackoff = BOS_TRUE,                // CCTKBRBKOFFMODE
                  .uBackoffMinTmr = 30,                        // *** Overwritten by PCSCFConcept, uBaseTimeAllFailed
                  .uBackoffMaxTmr = 300,                       // *** Overwritten by PCSCFConcept, uMaxTime
                  .uBackToPrimMinTmr = 110,                    // *** Overwritten by PCSCFConcept, uPrimaryRecoveryTimerMin
                  .uBackToPrimMaxTmr = 110,                    // *** Overwritten by PCSCFConcept, uPrimaryRecoveryTimerMax
                  .bInitRegOn403 = BOS_FALSE,
                  .bFailoverOn503 = BOS_FALSE,
                  .extList =
                  {
                     // CCTKIPPORTLST
                     .uNum = 0,                                // *** Overwritten by PCSCFConcept, obProxyLst
                     .ipport =
                     {
                        {
                           .addr = { },                        // *** Overwritten by PCSCFConcept, obProxyLst
                           .uPort = 0,                         // *** Overwritten by PCSCFConcept, obProxyLst
                        },
                     },
                  },
                  .domainLst =
                  {
                     {
                        .pcAddr = NULL,                        // *** Overwritten by PCSCFConcept, domainLst
                        .uPort = 0,                            // *** Overwritten by PCSCFConcept, domainLst
                     },
                  },
                  .proxyLst =
                  {
                     {
                        .pcAddr = NULL,                        // *** Overwritten by PCSCFConcept, proxyLst
                        .uPort = 0,                            // *** Overwritten by PCSCFConcept, proxyLst
                     },
                  },
                  .registrarLst =
                  {
                     {
                        .pcAddr = NULL,                        // *** Overwritten by PCSCFConcept, registrarLst
                        .uPort = 0,                            // *** Overwritten by PCSCFConcept, registrarLst
                     },
                  },
               },
               .svcRoute =
               {
                  // CCTKSVCROUTE - eCCTKPARM_EC_SVCROUTE
                  .route =
                  {
                     {
                        // CCTKROUTE
                        .addr =
                        {
                           // CCTKSIPHOST
                           .hostPort =
                           {
                              .pcAddr = NULL,
                              .uPort = 0,
                           },
                           .bSec = BOS_FALSE,
                        },
                        .bLr = BOS_FALSE,
                     },
                  },
               },
               .contact =
               {
                  // CCTKCONTACT - eCCTKPARM_EC_USRCONTACT
                  .hdrOverride =
                  {
                     // CCTKADDRHDR
                     .pcAddr = NULL,      // *** Overwritten by ContactHdrConcept, pcAddr
                     .pcHdrParm = NULL,   // *** Overwritten by RFC3261/IMS profile, set to NULL
                  },
                  .pcUsrParm = NULL,      // *** Overwritten by ContactHdrConcept, pcUsrParm
               },
            },
            .loc =
            {
               // CFGUEUSRLOC
               // main
               // ext
               .uSubEvt = CCTK_SUBEVT_NONE, // BOS_UINT32 - eCCTKPARM_EC_SUBEVT
               .genHdr =
               {
                  // CCTKGENHDRCFG - eCCTKPARM_EC_GENHDRCFG
                  .uNum = 0,
                  .hdr =
                  {
                     {
                        // CCTKGENHDR
                        .hdr =
                        {
                           // CCTKHDR
                           .eType = eCCTKHDRTYPE_PRIVATE,   // CCTKHDRTYPE
                           .pcName = NULL,                  // BOS_UINT8*
                           .pcValue = NULL,                 // BOS_UINT8*
                        },
                        .uMethod = 0,
                        .eMap = eCCTKHDRMAP_ALL,            // CCTKHDRMAP
                        .eMode = eCCTKHDRMODE_APPEND,       // CCTKHDRMODE
                     },
                  },
               },
            },
            .sec =
            {
               // CFGUEUSRSEC
               .auth =
               {
                  // CFGUEUSECAUTH
                  // main
                  .client =
                  {
                     // CCTKAUTHCINFO
                     .pcAuthName = NULL,  // *** Overwritten by UserConcept, pcPrivId
                     .pcPwd = NULL,       // *** Overwritten by UserConcept, credentials.pCredVal
                     .rlmlst =
                     {
                        // CCTKRLMLST
                        .uNum = 0,
                        .rlm =
                        {
                           {
                              // CCTKRLM
                              .pcRlm = NULL,       // *** Overwritten by PCSCFConcept, pcRealm
                              .pcUsrName = NULL,   // *** Overwritten by usr.xtl.usr.sec.auth.client.pcAuthName
                              .pcPwd = NULL,       // *** Overwritten by usr.xtl.usr.sec.auth.client.pcPwd
                           },
                        },
                     },
                  },
                  // ext
                  .cfg =
                  {
                     // CCTKAUTHCFG - eCCTKPARM_EC_AUTHCFG
                     .uloopMax = 10,
                  },
               },
               .dos =
               {
                  // CFGUEUSECDOS
                  // main
                  // ext
                  .whtLst =
                  {
                     // CCTKWHTLSTCFG - eCCTKPARM_EC_WHTLST
                     .lst =
                     {
                        // CCTKIPADDRLST
                        .uNum = 0,
                        .addr =
                        {
                           { },  // BOS_IP_ADDRESS
                        },
                     },
                     .bOnlyFromLst = BOS_FALSE,
                  },
                  .blkLst =
                  {
                     // CCTKIPADDRLST - eCCTKPARM_EC_BLKLST
                     .uNum = 0,
                     .addr =
                     {
                        { },  // BOS_IP_ADDRESS
                     },
                  },
               },
               .nat =
               {
                  // CFGUEUSECNAT
                  // main
                  .kaCfg =
                  {
                     // CCTKNATKACFG
                     .server =
                     {
                        // CCTKSIPHOST
                        .hostPort =
                        {
                           .pcAddr = NULL,   // *** Overwritten by usr.xtl.reg.gen.registrar.hostPort.pcAddr
                           .uPort = 0,       // *** Overwritten by usr.xtl.reg.gen.registrar.hostPort.uPort
                        },
                        .bSec = BOS_FALSE,   // *** Overwritten by usr.xtl.reg.gen.registrar.bSec
                     },
                     .uSrcPort = CM_CFG__KEEP_ALIVE_DEFAULT_PORT, // *** Overwritten by DevConcept, uSIPRecvPort
                     .uTmr = 0,     // *** Overwritten by PCSCFConcept, if !bDisableKeepAlive
                     .uFailureThreshold = 0,
                     .bUsePersistCnx = BOS_FALSE,
                  },
                  // ext
               },
            },
         },
         .reg =
         {
            // CFGUEREG
            .gen =
            {
               // CFGUEREGGEN
               // main
               .registrar =
               {
                  // CCTKSIPHOST - eCCTKPARM_MC_REGISTRAR
                  .hostPort =
                  {
                     // CCTKHOSTPORT
                     .pcAddr = NULL,   // *** Overwritten by PCSCFConcept, pcPCSCFDomain, PCSCFAddr
                     .uPort = 0,       // *** Overwritten by PCSCFConcept, uSIPPort
                  },
                  .bSec = BOS_FALSE,   // *** Overwritten by UserConcept, bSigSecurity, bUseSipUriForTls
               },
               .aor =
               {
                  // CCTKHOSTPORT - eCCTKPARM_MC_AOR
                  .pcAddr = NULL,      // *** Overwritten by UserConcept, pcUserId or DevConcept, IpAddress
                  .uPort = 0,
               },
               // ext
               .tmr =
               {
                  // CCTKREGTMR - eCCTKPARM_EC_REGTMR
                  .uRegExpTmr = 3600,     // *** Overwritten by StatusChangeConcept, uChgRegExp
                  .uSubExpTmr = 3600,     // *** Overwritten by PCSCFConcept, uSubExpTmr
                  .uThreshold = 600,
                  .uRegRetryTmr = 10,     // *** Overwritten by PCSCFConcept, uRegRetryTmr
                  .uSubRetryTmr = 600,    // *** Overwritten by PCSCFConcept, uSubscribeRetry
                  .uFlowMaxTmr = 0,
                  .uFlowBaseNokTmr = 0,
                  .uFlowBaseOkTmr = 0,
                  .uRegRetryTmrOn403 = 0, // *** Overwritten by PCSCFConcept, uRegRetryTimerOn403
               },
               .regEvt =
               {
                  // CCTKREGEVTCFG - eCCTKPARM_EC_REGEVTCFG
                  .bRegEvtSupport = BOS_TRUE,      // *** Overwritten by BasicCallConcept, bDisableRegEvtSub
                                                   // reg-event subscription is by default on unless configured
                                                   // otherwise using the BasicCallConcept
                  .bMapRejToDeact = BOS_FALSE,     // *** Overwritten by BasicCallConcept, bMapRegEvtRej2Deact
                  .bAllowUnsolRegEvt = BOS_FALSE,  // *** Overwritten by BasicCallConcept, bAllowUnsolRegEvt
               },
            },
         },
         .mwi =
         {
            // CFGUEMWI
            .gen =
            {
               // CFGUEMWIGEN
               // main
               .server =
               {
                  // CCTKSIPUSRHOST - eCCTKPARM_MC_MWISVRADDR
                  .sipHost =
                  {
                     // CCTKSIPHOST
                     .hostPort =
                     {
                        // CCTKHOSTPORT
                        .pcAddr = NULL,   // *** Overwritten by MWIConcept, pcMwiSrvDomain or mwiSrvAddr
                        .uPort = 0,       // *** Overwritten by MWIConcept, uSIPPort
                     },
                     .bSec = BOS_FALSE,   // *** Overwritten by UserConcept, bSigSecurity, bUseSipUriForTls
                  },
                  .pcUsrName = NULL,
               },
               .bUnsolNtfy = BOS_FALSE,   // *** Overwritten by UnsolicitedMWIConcept, Act.bCfgStatus
               //ext
               .cfg =
               {
                  // CCTKMWICFG - eCCTKPARM_EC_MWICFG
                  .mode =
                  {
                     // CCTKMWIMODE
                     // Default MWI event policy is to only notify the application
                     // if the message-summary has changed.
                     .eEvtPolicy = eCCTKMWIEVT_NOTIFY_UPDATE,
                  },
               },
               .tmr =
               {
                  // CCTKMWITMR - eCCTKPARM_EC_MWITMR
                  .uExpTmr = 0,     // *** Overwritten by MWIConcept, uSubDuration
                  .uRetryTmr = CM_CFG__SUB_RETRY_TIMER,  // *** Overwritten by MWIConcept, uMWISubRetryTimer
               },
            },
         },
         .dft =
         {
            // CFGUEDFT
            .call =
            {
               // CFGCALLXTL
               .usr =
               {
                  // CFGCEUSR
                  // main
                  .pObProxyLst = NULL, // CCTKROUTELST*
                  // ext
                  .pGenHdr = NULL,     // CCTKGENHDRCFG*
               },
               .basic =
               {
                  // CFGCEBAS
                  .gen =
                  {
                     // CFGCEBASGEN
                     // main
                     .uInviteExpires = 0,    // *** Overwritten by PCSCFConcept, uInviteExpires
                     // ext
                     .emgCallCfg =
                     {
                        // CCTKEMGCALLCFG - eCCTKPARM_EC_EMGCALLCFG
                        .bEmergency = BOS_FALSE,
                        .bAddLocInfo = BOS_FALSE,
                        .bOverrideCodec = BOS_FALSE,
                     },
                     .tel =
                     {
                        // CCTKTELCALL - eCCTKPARM_EC_TELCALL
                        .bNoEnum = BOS_TRUE,
                        .bDenyInCall = BOS_FALSE,
                     },
                  },
                  .adv =
                  {
                     // CFGCEBASADV
                     // main
                     // ext
                     .ePrack = eCCTKPRACK_SUPPORTED,  // CCTKPRACK - eCCTKPARM_EC_PRACK
                     .sesTmr =
                     {
                        // CCTKSESTMR - eCCTKPARM_EC_SESTMR
                        .uTmr = 1800,                          // *** Overwritten by DevConcept, uSessionExpiry
                        .uMinSe = 0,                           // *** Overwritten by DevConcept, uSessionMinimum
                        .eRefresh = eCCTKSESTMRMODE_UPDATE,    // CCTKSESTMRMODE
                     },
                     .priv =
                     {
                        // CCTKPRIVCFG - eCCTKPARM_EC_CALLPRIV
                        .eLevel = eCCTKPRIVLVL_NONE,  // CCTKPRIVLVL *** Overwritten by DevConcept, eSipPrivacy
                        .bCritical = BOS_FALSE,
                        .bRetry = BOS_FALSE,
                        .bRejectAnon = BOS_FALSE,     // *** Overwritten by DevConcept, bRejectAnonCalls
                     },
                     .nai =
                     {
                        // CCTKNAICFG - eCCTKPARM_EC_CALLNAI
                        .cli =
                        {
                           // CCTKNAICLT
                           .eMode = eCCTKNAICLTMODE_AOR, // CCTKNAICLTMODE
                           .bSec = BOS_FALSE,
                           .pPreferredId = NULL,         // CCTKSIPUSRHOST*
                        },
                        .svr =
                        {
                           // CCTKNAISVR
                           .eMode = eCCTKNAISVRMODE_ANY, // CCTKNAISVRMODE
                        },
                     },
                     .eConnectedId = eCCTKCONNECTEDID_DISABLED,  // CCTKCONNECTEDID - eCCTKPARM_EC_CONNECTEDID
                  },
               },
               .supp =
               {
                  // CFGCESUPP
                  // main
                  .mohServer =
                  {
                     // CCTKSIPHOST
                     .hostPort =
                     {
                        // CCTKHOSTPORT
                        .pcAddr = NULL,
                        .uPort = 0,
                     },
                     .bSec = BOS_FALSE,
                  },
                  // ext
                  .hold =
                  {
                     // CCTKHOLDCFG - eCCTKPARM_EC_CALLHOLD
                     .bNoQuadZeros = BOS_TRUE,     // set to BOS_FALSE if SIP_CFG_SDP_HOLD_LEGACY_ONLY
                     .bUseInactive = BOS_TRUE,     // set to BOS_FALSE if SIP_CFG_SDP_HOLD_LEGACY_ONLY
                     .bUseUpdate = BOS_FALSE,
                     .bLocalHold = BOS_FALSE,
                     .bBypassHoldRspChk = BOS_FALSE,
                  },
                  .xfer =
                  {
                     // CCTKXFERCFG - eCCTKPARM_EC_CALLXFER
                     .tfererCfg =
                     {
                        // CCTKXFERERCFG
                        .uNotifyWaitTime = 10000,     // *** Overwritten by CallXfrConcept, uNotifyTO
                        .bEndOnNotify = BOS_FALSE,    // *** Overwritten by CallXfrConcept, bEndOnNotify
                        .bUseOodRefer = BOS_FALSE,    // *** Overwritten by CallXfrConcept, bInDialogRefer
                        .bOodRefFallBack = BOS_FALSE, // *** Overwritten by RFC3261/IMS profile
                        .bCleanOnFail = BOS_TRUE,     // *** Overwritten by RFC3261/IMS profile
                     },
                     .eTferee = CCTKXFEREE_ACCEPT,    // CCTKXFEREE
                     .eTarget = CCTKXFERTGET_ACCEPT,  // CCTKXFERTGET
                  },
               },
               .media =
               {
                  // CFGCEMED
                  // main
                  .medCfg =
                  {
                     // CCTKMEDCFG - eCCTKPARM_MC_MEDIACFG
                     .ipaddr =
                     {
                        // BOS_IP_ADDRESS
                        //  *** Overwritten by DevConcept, IpAddress
                     },
                     .pcSesName = NULL,   // BOS_UINT8*
                     .pAudio = NULL,      // CCTKMEDAUD*     *** Populated from CodecList, CodecConcept, DevConcept
                     .pFax = NULL,        // CCTKMEDFAX*     *** Populated from DevConcept
                     .pMediaLst = NULL,   // CCTKMEDLST* - eCCTKPARM_MC_MEDIALIST
                                          // *** Populated from CodecList, CodecConcept
                     .sNtpTimeAdj = 0,
                  },
                  // ext
                  .neg =
                  {
                     // CCTKMEDNEGCFG - eCCTKPARM_EC_MEDNEGCFG
                     .bUseUpdate = BOS_FALSE,
                     .bUseMptime = BOS_FALSE,
                     .bSymmetricPtime = BOS_TRUE,
                     .bUseBandwidth = BOS_FALSE,   // set to BOS_TRUE if SIP_CFG_SDP_RFC3556_BANDWIDTH_SUPPORT
                     .bDisableRTCP = BOS_FALSE,
                     .bSdpAnswerIn180 = BOS_FALSE,
                     .bFirstSdpIsFinal = BOS_FALSE,   // set to BOS_TRUE if SIP_CFG_SDP_FIRST_ANSWER_IS_FINAL
                     .bLbSupport = BOS_TRUE,
                     .uRtpCode =
                     {        /* uRtpCode (based on CCTKCODEC) */
                        0,    /* eCCTKCODEC_PCMU */
                        8,    /* eCCTKCODEC_PCMA */
                        4,    /* eCCTKCODEC_G7231 */
                        107,  /* eCCTKCODEC_G726_16 */
                        108,  /* eCCTKCODEC_G726_24 */
                        109,  /* eCCTKCODEC_G726_32 */
                        110,  /* eCCTKCODEC_G726_40 */
                        15,   /* eCCTKCODEC_G728 */
                        18,   /* eCCTKCODEC_G729 */
                        98,   /* eCCTKCODEC_G729E */
                        99,   /* eCCTKCODEC_ILBC */
                        118,  /* eCCTKCODEC_GSMAMR */                
                        116,  /* eCCTKCODEC_GSMEFR */ 
                        120,  /* eCCTKCODEC_LPCMNB */                
                        97,   /* eCCTKCODEC_BV32 */                  
                        9,    /* G.722 - 64 kbps (static payload type) */
                        113,  /* G.722 - 48 kbps */
                        114,  /* G.722 - 56 kbps */
                        115,  /* G.722 - 64 kbps */
                        111,  /* eCCTKCODEC_G7221 */
                        102,  /* Set if CCTKCFG_RED */
                        100,  /* eCCTKCODEC_AMRWB */
                        112,  /* eCCTKCODEC_LPCMWB */
                        125,  /* eCCTKCODEC_OPUS */
                        115,  /* eCCTKCODEC_ISAC */
                     },
                     .uTelEvtRtpCode = 101,     /* uTelEvtRtpCode - narrowband */
                     .uTelEvtWbRtpCode = 119,   /* uTelEvtWbRtpCode - wideband */
                     .uEncapRtpCode = 104,
                     .uRtpLbRtpCode = 103,
                     .uCnRtpCode = 13,          /* uCnRtpCode - narrowband */
                     .uCnWbRtpCode = 117,       /* uCnWbRtpCode - wideband */
                     .bSdpNoStaticRtpmap = BOS_FALSE,    // set if SIP_CFG_SDP_NO_RTMAP_ON_STATIC
                  },
               },
            },
            .evt =
            {
               // CFGEVTXTL
               .usr =
               {
                  // CFGEEUSR
                  // main
                  .pObProxyLst = NULL, // CCTKROUTELST*
                  // ext
                  .pGenHdr = NULL,     // CCTKGENHDRCFG*
               },
               .gen =
               {
                  // CFGEEGEN
                  // main
                  .dummy = NULL,  // void*
                  // ext
                  .tmr =
                  {
                     // CCTKEVTTMR - eCCTKPARM_EC_EVTTMR
                     .uRetryTmr = 600,
                     .bMap500To408 = BOS_FALSE,    // set if SIP_CFG_SUB_FAIL_500_APPLY_RETRY
                  },
               },
               .adv =
               {
                  // CFGEEADV
                  // main
                  // ext
                  .priv =
                  {
                     // CCTKPRIVCFG - eCCTKPARM_EC_EVTPRIV
                     .eLevel = eCCTKPRIVLVL_NONE,
                     .bCritical = BOS_FALSE,
                     .bRetry = BOS_FALSE,
                     .bRejectAnon = BOS_FALSE,
                  },
                  .nai =
                  {
                     // CCTKNAICFG - eCCTKPARM_EC_EVTNAI
                     .cli =
                     {
                        // CCTKNAICLT
                        .eMode = eCCTKNAICLTMODE_NET, // CCTKNAICLTMODE
                        .bSec = BOS_FALSE,
                        .pPreferredId = NULL,
                     },
                     .svr =
                     {
                        // CCTKNAISVR
                        .eMode = eCCTKNAISVRMODE_ANY, // CCTKNAISVRMODE
                     },
                  },
               },
            },
         },
      },
      .in =
      {
         // CFGUSRINT
         .pSceUsrCfg = NULL,           // MX_NS ISceUserConfig* - Updated internally, do not modify.
         .bDeferEvtAdd = BOS_FALSE,
         .bDeferEvtRemove = BOS_FALSE,
         .cachedAuth =
         {
            // CCTKHDR
            .eType = eCCTKHDRTYPE_PRIVATE,   // CCTKHDRTYPE
            .pcName = NULL,                  // BOS_UINT8*
            .pcValue = NULL,                 // BOS_UINT8*
         },
      },
   },

   /////////////////////////////////////////////////////////////////////////////
   // CFGCALL
   // Note that the CFGCALL is populated from CFGUSR.xtl.dft.call

   /////////////////////////////////////////////////////////////////////////////
   // CFGEVT
   // Note that the CFGEVT is populated from CFGUSR.xtl.dft.evt

};

////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////

#include <voiceLog.h>

void cctkVoiceTraceHandler( BOS_UINT16 uLevel,
                            BOS_UINT16 uGroup,
                            const BOS_UINT8 *pcTraceStr )
{
   if( gCfgBlkDefault.sys.xtl.loc.debug.trace.uGroup & uGroup )
   {
      if ( uLevel & gCfgBlkDefault.sys.xtl.loc.debug.trace.uLevel )
      {
         switch( uLevel )
         {
            case CCTK_TRACELVL_ERROR:
            {
               voiceLog( VOICE_MODULE_SIPCCTK, VOICE_LOGLEVEL_ERROR, NULL, "%s", pcTraceStr );
            }
            break;

            case CCTK_TRACELVL_INFO:
            {
               voiceLog( VOICE_MODULE_SIPCCTK, VOICE_LOGLEVEL_INFO, NULL, "%s", pcTraceStr );
            }
            break;

            case CCTK_TRACELVL_DEBUG:
            {
               voiceLog( VOICE_MODULE_SIPCCTK, VOICE_LOGLEVEL_DEBUG, NULL, "%s", pcTraceStr );
            }
            break;

            default:
            break;
         }
      }
   }
}
