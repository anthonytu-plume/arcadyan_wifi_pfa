/**********************************************************************************
** <:copyright-BRCM:2012:proprietary:sip
** 
**    Copyright (c) 2012 Broadcom 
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
**      This file contains the Configuration Framework API.
**
***********************************************************************************/

#ifndef __CFG_API__H__INCLUDED__
#define __CFG_API__H__INCLUDED__

/* ---- Include Files ----------------------------------------------------------- */
#include <cctkInc.h>
#include <cfgTypes.h>

/* ---- Function Prototypes ----------------------------------------------------- */
/* Configuration Framework (de)initialization routines */
CFGSTATUS      cfgInit( void );
CFGSTATUS      cfgDeInit( void );
BOS_BOOL       cfgIsAllCfgRel( void );
BOS_BOOL       cfgIsFuncAllowed( TKM_MSGID eFuncId );

/* Configuration duplication routines */
CCTKCFG        *cfgDupSystem( const CCTKCFG *pSrc );
void           cfgDelSystem( CCTKCFG *&rpCfg );
CCTKUSRCFG     *cfgDupUsrCfg( const CCTKUSRCFG *pSrc );
void           cfgDelUsrCfg( CCTKUSRCFG *&rpCfg );
void           *cfgDupXtlCfg( CCTKPARM eParm, const void *pSrc );
void           cfgDelXtlCfg( CCTKPARM eParm, void *&rpCfg );

/* Configuration operation routines */
CFGSTATUS      cfgStartUp( MX_NS CEventDriven *pMainFramework );
CFGSTATUS      cfgShutDown( void );
CFGSTATUS      cfgReset( void );
CFGSTATUS      cfgSetupSystem( CCTKCFG *&rpSysCfg );
CFGSTATUS      cfgAddUsr( BOS_UINT32 uGuid, CCTKUSRCFG *&rpUsrCfg );
CFGSTATUS      cfgDupUsr( BOS_UINT32 uGuid, BOS_UINT32 uGuidSrc, BOS_BOOL bNewUser = BOS_TRUE );
CFGSTATUS      cfgRemoveUsr( BOS_UINT32 uGuid );
CFGSTATUS      cfgAddCall( BOS_UINT32 uGuid, BOS_UINT32 uGuidSrc );
CFGSTATUS      cfgRemoveCall( BOS_UINT32 uGuid );
CFGSTATUS      cfgUpdCallUsr( BOS_UINT32 uGuid, BOS_UINT32 uGuidCurrUser, 
                              BOS_UINT32 uGuidNewUser);
CFGSTATUS      cfgAddEvt( BOS_UINT32 uGuid, BOS_UINT32 uGuidSrc );
CFGSTATUS      cfgRemoveEvt( BOS_UINT32 uGuid );
CFGSTATUS      cfgSetXtlCfg( BOS_UINT32 uGuid, CCTKPARM eParm, void *&rpCfg );
CFGSTATUS      cfgAddRealm( BOS_UINT32 uGuidUsr, const BOS_UINT8 *pcRealm );

/* Configuration retrieving routines */
const void     *cfgGet( CFGTYPE eType, BOS_UINT32 uGuid );
CFGTYPE        cfgGetType( BOS_UINT32 uGuid );
BOS_UINT32     cfgGetUsrId( BOS_UINT32 uGuid );

/* Other utility routines */
BOS_BOOL       cfgIsAddrValid( const BOS_UINT8 *pcAddr );
BOS_BOOL       cfgIsHdrValid( const CCTKHDR &rHdr );
BOS_BOOL       cfgIsHostPortEnabled( const CCTKHOSTPORT &rHostPort );
BOS_BOOL       cfgIsHostPortIpv6( const CCTKHOSTPORT &rHostPort );
BOS_BOOL       cfgIsNaiEnabled( const CCTKNAICFG &rNaiCfg );
BOS_BOOL       cfgIsSipHostEnabled( const CCTKSIPHOST &rSipHost );
BOS_BOOL       cfgIsSipHostIpv6( const CCTKSIPHOST &rSipHost );

/* Configuration conversion routines */
MX_NS IUri     *cfgCvtAddrToMx( const BOS_UINT8 *pcCctk );
int            cfgCvtDnsModeToMx( CCTKDNSMODE eCctk );
MX_NS CSipHeader
               *cfgCvtHdrToMx( const CCTKHDR &rCctk );
MX_NS CString  *cfgCvtHdrNameToMx( const CCTKHDR &rCctk );
CFGSTATUS      cfgCvtHostPortToMx( const CCTKHOSTPORT &rCctk, 
                                   MX_NS CHostPort &rMx );
CFGSTATUS      cfgCvtIpAddrToMx( const BOS_IP_ADDRESS &rCctk, 
                                 MX_NS CSocketAddr &rMx );
CFGSTATUS      cfgCvtIpPortToMx( const CCTKIPPORT &rCctk, MX_NS CSocketAddr &rMx );
uint16_t       cfgCvtLocPortToMx( const CCTKLOCPORT &rCctk, BOS_BOOL bSec );
BOS_UINT32     cfgCvtMethodFromMx( MX_NS ESipMethod eMx );
MX_NS ISceUserIdentityConfig::ENetworkAssertedIdMode
               cfgCvtNaiModeToMx( const CCTKNAICFG &rCctk );
MX_NS CNameAddr
               *cfgCvtNameAddrToMx( const CCTKSIPHOST &rCctkSipHost,
                                    const CCTKSIPNAME &rCctkSipName );
MX_NS CNameAddr
               *cfgCvtNameAddrToMx( const CCTKHOSTPORT &rCctkHostPort,
                                    BOS_BOOL bCctkSec,
                                    const CCTKSIPNAME &rCctkSipName );
MX_NS CNameAddr
               *cfgCvtIpAddrToMx( const CCTKIPPORT &rCctkIpPort,
                                  BOS_BOOL bCctkSec = BOS_FALSE );
MX_NS CNameAddr
               *cfgCvtIpAddrToMxWithName( const CCTKIPPORT &rCctkIpPort,
                                          const CCTKSIPNAME &rCctkSipName,
                                          BOS_BOOL bCctkSec = BOS_FALSE );
MX_NS IUaSspCallConfig::ERel1xxConfig
               cfgCvtPrackCfgToMx( CCTKPRACK eCctk );
MX_NS IUaSspCallConfig::EConnectedIdConfig
               cfgCvtConnectedIdCfgToMx( CCTKCONNECTEDID eCctk );
MX_NS ISceUserIdentityConfig::EPrivacyMode
               cfgCvtPrivLvlToMx( CCTKPRIVLVL eCctk, BOS_BOOL bCritical, BOS_BOOL bIdRequired );
CFGSTATUS      cfgCvtRealmToMx( const CCTKRLM &rCctk,
                                MX_NS CString &rMxRealm,
                                MX_NS CString &rMxUser,
                                MX_NS CString &rMxPwd );
CFGSTATUS      cfgCvtRealmToMx( const BOS_UINT8 *pcCctkRealm,
                                const BOS_UINT8 *pcCctkUser,
                                const BOS_UINT8 *pcCctkPwd,
                                MX_NS CString &rMxRealm,
                                MX_NS CString &rMxUser,
                                MX_NS CString &rMxPwd );
MX_NS CSipHeader
               *cfgCvtRouteToMx( const CCTKROUTE cctk[] );
MX_NS CSipHeader 
               *cfgCvtRouteLstToMx( const CCTKROUTELST &rCctk );
MX_NS IUaSspCallConfig::ESessionRefreshConfig
               cfgCvtSesRefreshCfgToMx( CCTKSESTMRMODE eCctk );
MX_NS CSipUri  *cfgCvtSipUriToMx( const CCTKHOSTPORT &rCctkHostPort,
                                  BOS_BOOL bCctkSec,
                                  const BOS_UINT8 *pcCctkUsrName );
CFGSTATUS      cfgCvtSockAddrFromMx( const MX_NS CSocketAddr &rMxSockAddr,
                                     CCTKIPPORT &rCctkIpPort );
MX_NS CSipHeader
               *cfgCvtSvcRouteToMx( const CCTKSVCROUTE &rCctk );
#if CCTKCFG_TLS
CFGSTATUS      cfgCvtTlsCfgToMx( const CCTKTLSCFG &rCctk, 
                                 MX_NS CTlsContext &rMxClient,
                                 MX_NS CTlsContext &rMxServer );
#endif
#if ( CCTKCFG_TRACE_MODE == CCTKCFG_TRACE_ALL )
BOS_UINT16     cfgCvtTraceGrpFromMx( uint32_t uMx );
BOS_UINT16     cfgCvtTraceLvlFromMx( EMxTraceLevel eMx );
EMxTraceLevel  cfgCvtTraceLvlToMx( BOS_UINT16 uCctk );
#endif
int            cfgCvtTransportToMx( BOS_UINT32 uCctk );
CFGSTATUS      cfgCopyUserParms( BOS_UINT32 uGuidDst, BOS_UINT32 uGuidSrc );

#endif /* __CFG_API__H__INCLUDED__ */
