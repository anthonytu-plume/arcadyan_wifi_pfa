/**********************************************************************************
** <:copyright-BRCM:2022:proprietary:sip
** 
**    Copyright (c) 2022 Broadcom 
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
**      This module implements the configuration interface and all configuration
**      related processings for the RFC 3261 and IMS profile.
**
***********************************************************************************/

/* ---- Include Files ----------------------------------------------------------- */
#include <cmInc.h>

/* ---- Public Variables -------------------------------------------------------- */

/* ---- Private Constants and Types --------------------------------------------- */
#define CMGR_AOR_DELIMITER                      '@'
#define CMGR_SIP_URI                            "sip:"
#define CMGR_TEL_URI                            "tel:"
#define CMGR_T38_MAX_DATAGRAM_DEFAULT           160
#define CMGR_MAXPTIME_DEFAULT                   20

/* ---- Private Variables ------------------------------------------------------- */

/* ---- Private Function Prototypes --------------------------------------------- */
/* General profile configs */
static void cmProfCfgSipNameDomain( CFGSIPUSERCFG *pUsr,
                                    CFGPROVDEVICECFG *pDevCfg,
                                    BOS_BOOL bImsMode,
                                    CCTKUSRCFG *pCctkUsr );
static void cmProfCfgRegistrar( CFGSIPUSERCFG *pUsr,
                                CFGSIPPCSCF *pPcscfUsr,
                                BOS_BOOL bImsMode,
                                CCTKUSRCFG *pCctkUsr );
static void cmProfCfgObProxy( CFGSIPUSERCFG *pUsr,
                              CFGSIPPCSCF *pPcscfUsr,
                              CCTKUSRCFG *pCctkUsr );
static void cmProfCfgSecurity( CMCCTKACCNT *pCctkAccnt,
                               CFGSIPUSERCFG *pUsr,
                               CFGSIPPCSCF *pPcscfUsr,
                               CCTKUSRCFG *pCctkUsr );
static void cmProfCfgCctkTmr( CFGSIPPCSCF *pPcscfUsr );
static void cmProfCfgMwiCfg( CMCCTKACCNT *pCctkAccnt,
                      CFGSIPUSERCFG *pUsr,
                      BOS_BOOL bNoSubscribe,
                      BOS_BOOL bImsMode,
                      CCTKUSRCFG *pCctkUsr );
static void cmProfCfgMedAudFax( CMCCTKACCNT *pCctkAccnt,
                                CFGSIPUSERCFG *pUsr,
                                CFGPROVDEVICECFG *pDevCfg,
                                CCTKUSRCFG *pCctkUsr );
static void cmProfCfgKeepAlive( CFGPROVDEVICECFG *pDevCfg,
                                BOS_BOOL bImsMode,
                                CCTKUSRCFG *pCctkUsr );

/* User-specific profile configs */
static void cmProfUserCfgRegTmr( CMCCTKACCNT *pCctkAccnt, CFGSIPPCSCF *pPcscfUsr, BOS_BOOL bKeepAlive );
static void cmProfUserCfgRegEvt( CMCCTKACCNT *pCctkAccnt );
static void cmProfUserCfgEvtTmr( CMCCTKACCNT *pCctkAccnt, CFGSIPPCSCF *pPcscfUsr );
static void cmProfUserCfgPortCfg( CMCCTKACCNT *pCctkAccnt );
static void cmProfUserCfgMwiTmr( CMCCTKACCNT *pCctkAccnt );
static void cmProfUserCfgCallXfer( CMCCTKACCNT *pCctkAccnt );
static void cmProfUserCfgDlgEvt( CMCCTKACCNT *pCctkAccnt );
static void cmProfUserCfgUap( CMCCTKACCNT *pCctkAccnt,
                              CFGPROVDEVICECFG *pDevCfg,
                              CFGSIPPCSCF *pPcscfUsr,
                              BOS_BOOL bNoSubscribe );
static void cmProfUserCfgUsrBrCfg( CMCCTKACCNT *pCctkAccnt,
                                   CFGSIPUSERCFG *pUsr,
                                   CFGPROVDEVICECFG *pDevCfg,
                                   CFGSIPPCSCF *pPcscfUsr );
static void cmProfUserCfgSesTmr( CMCCTKACCNT *pCctkAccnt, CFGPROVDEVICECFG *pDevCfg );
static void cmProfUserCfgContactHdr( CMCCTKACCNT *pCctkAccnt );
static void cmProfUserCfgDmCfg( CMCCTKACCNT *pCctkAccnt );

/* ---- Functions --------------------------------------------------------------- */

/***********************************************************************************
** FUNCTION:   cmProfUserAdd
**
** PURPOSE:    Configure a specific user for a RFC 3261 or IMS application.
**
** PARAMETERS: pRes - the user resource to configure.
**
** RETURNS:    Nothing.
**
** NOTE:       It is assumed that the user has been allocated its user
**             identification already, which is necessary to configure a user
**             completely.
***********************************************************************************/
void cmProfUserAdd ( void *pRes )
{
   CMUSR *pCmUsr = (CMUSR *) pRes;
   PROV_CFG_IDX cfgIdx;
   CFGEPTLINECFG *pEptLineCfg = NULL;

   if ( !pCmUsr )
   {
      CMGRLOG_ERROR (( "pRes is NULL!" ));
      return;
   }

   memset ( &cfgIdx, 0, sizeof ( PROV_CFG_IDX ) );
   cfgIdx.uIndex = pCmUsr->uPhys;
   if ( gCmCfgCb.cmgrProvCb ( CFGITEM( EPT, LineConcept ),
                              &cfgIdx,
                              (void *) &pEptLineCfg,
                              CFG_ITEM_GET ) == BOS_STATUS_OK )
   {
      pCmUsr->eType = ( (pEptLineCfg->eTermType == CFG_SIP_USER_LINE) ?
                         eCMUSRTYPE_PSTN : eCMUSRTYPE_LINE );
      pCmUsr->eAlarmCfgState = pEptLineCfg->sAnalogAlarmCfgState;
      pCmUsr->bOverrideCodec = pEptLineCfg->bOverrideCodec;

      gCmCfgCb.cmgrProvCb ( CFGITEM( EPT, LineConcept ),
                            NULL,
                            (void *) pEptLineCfg,
                            CFG_ITEM_DEL );
      pEptLineCfg = NULL;
   }
   else
   {
      /* if LineConcept failed to be retrived, provide default for eAlarmCfgState */
      pCmUsr->eAlarmCfgState = CMALGALRMCFGSTATE_NONE;
      pCmUsr->bOverrideCodec = BOS_FALSE;
   }

   /* Mark the line as in service for now */
   pCmUsr->bInSrv = BOS_TRUE;

   /* TODO - need to add digitmap support for the cmgr user */
}

/***********************************************************************************
** FUNCTION:   cmProfctkAccntAdd
**
** PURPOSE:    Configure a specific CCTK account for RFC3261 and IMS
**             application.
**
** PARAMETERS: pRes - the user account to configure.
**
** RETURNS:    Nothing.
**
** NOTE:       It is assumed that the account has been allocated its user
**             identification already, which is necessary to configure the account
**             completely.
***********************************************************************************/
BOS_BOOL cmProfCctkAccntAdd ( void *pRes )
{
   CFGSIPUSERCFG *pUsr = NULL;
   CFGPROVDEVICECFG *pDevCfg = NULL;
   CFGSIPPCSCF *pPcscfUsr = NULL;
   CCTKUSRCFG cctkUsr = { 0 };
   PROV_CFG_IDX cfgIdx = { 0 };
   CMCCTKACCNT *pCctkAccnt = (CMCCTKACCNT *) pRes;

   if ( !pCctkAccnt )
   {
      return BOS_FALSE;
   }

   CMGRLOG_INFO(( "Add cctk account %s",
                  ( cfgIdx.pcCharIdx ? (char*)cfgIdx.pcCharIdx : "NULL" ) ));

   /* Get common concepts.
   */
   cfgIdx.pcCharIdx = pCctkAccnt->uUid;
   if ( gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, UserConcept ),
                              &cfgIdx,
                              (void *) &pUsr,
                              CFG_ITEM_GET ) == BOS_STATUS_OK )
   {
      if ( pUsr )
      {
         /* Default device configuration for this user.
         */
         if ( gCmCfgCb.cmgrProvCb ( CFGITEM( PRV, DevConcept ),
                                    NULL,
                                    (void *) &pDevCfg,
                                    CFG_ITEM_GET ) == BOS_STATUS_OK )
         {
            if ( pDevCfg )
            {
               /* Get PCSCF concept for this user.
               */
               if ( gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, PCSCFConcept ),
                           &cfgIdx,
                           (void *) &pPcscfUsr,
                           CFG_ITEM_GET ) == BOS_STATUS_OK )
               {
                  if ( pPcscfUsr )
                  {
                     BOS_BOOL bKeepAlive = (pDevCfg->bDisableKeepAlive == BOS_TRUE) ? BOS_FALSE : BOS_TRUE;
                     BOS_BOOL bNoSubscribe = pDevCfg->bDisableSubscribe;
                     BOS_BOOL bImsMode = pDevCfg->bImsMode;

                     /* Configure sipName and Domain.
                     */
                     cmProfCfgSipNameDomain( pUsr, pDevCfg, bImsMode, &cctkUsr );

                     /* Configure registrar.
                     */
                     cmProfCfgRegistrar( pUsr, pPcscfUsr, bImsMode, &cctkUsr );

                     /* Setup Outbound Proxy.
                     */
                     cmProfCfgObProxy( pUsr, pPcscfUsr, &cctkUsr );

                     /* Enable security as required.
                     */
                     cmProfCfgSecurity( pCctkAccnt, pUsr, pPcscfUsr, &cctkUsr );

                     /* Configure SIP transaction timers.  Note that those can be associated
                     ** per domain (so per user potentially) but we can only support on set of
                     ** timer value, so we in fact take the set for the first user/domain
                     ** configured on the application.
                     */
                     cmProfCfgCctkTmr( pPcscfUsr );

                     /* configure MWI subscription and unsolicited MWI notification configs.
                      * NOTE: cctkUsr.mwi.gen.server.sipHost.hostPort.pcAddr will need to be
                      *       freed later.
                      */
                     cmProfCfgMwiCfg( pCctkAccnt, pUsr, bNoSubscribe, bImsMode, &cctkUsr );

                     /* Configure codecs/fax info by default using the endpoint id.
                      * NOTE: CCTKMEDAUD, CCTKMEDLST, CCTKMEDFAX will need to be freed later.
                      */
                     cmProfCfgMedAudFax( pCctkAccnt, pUsr, pDevCfg, &cctkUsr );

                     /* Get the INVITE expires timer.
                     */
                     if ( pPcscfUsr )
                     {
                        cctkUsr.dft.call.basic.gen.uInviteExpires = pPcscfUsr->uInviteExpires;
                     }

                     if ( pPcscfUsr && pPcscfUsr->bBackupRecovery )
                     {
                        /* Using backup and recovery feature.  This is an internal feature of
                        ** the CCTK layer which will take care of selecting the target (or an
                        ** alternate) for a given request based on internal knowledge.  It also
                        ** offers recovery process which allows to return to a previously known
                        ** 'good' target following a loss of connectivity to that target.
                        */
                        CMGRLOG_DEBUG ((
                                    "%s - usr 0x%X, uses backup-recovery, mode %d, backToPrimary %d",
                                    pCctkAccnt->uUid,
                                    pCctkAccnt->uHdl,
                                    pPcscfUsr->uBrSvcMode,
                                    pPcscfUsr->uBackToPrimMode ));
                        cctkUsr.usr.net.basicBrCfg.bFailover = pPcscfUsr->bBackupRecovery;
                        cctkUsr.usr.net.basicBrCfg.eMode = pPcscfUsr->uBrSvcMode;
                        cctkUsr.usr.net.basicBrCfg.eBackToPrimMode = pPcscfUsr->uBackToPrimMode;
                     }

                     /* Set up keep alive confgurations if necessary.
                     */
                     if ( bKeepAlive )
                     {
                        cmProfCfgKeepAlive( pDevCfg, bImsMode, &cctkUsr );
                     }

                     /* Create the CCTK user.
                     */
                     if ( cctkUserAdd ( &pCctkAccnt->uNet, &cctkUsr ) == eCCTKSTATUS_SUCCESS )
                     {
                        /* Clean up reg.gen.registrar.hostPort.pcAddr from heap.
                        */
                        free( cctkUsr.reg.gen.registrar.hostPort.pcAddr );
                        cctkUsr.reg.gen.registrar.hostPort.pcAddr = NULL;

                        /* Clean up reg.gen.aor.pcAddr from heap.
                        */
                        free( cctkUsr.reg.gen.aor.pcAddr );
                        cctkUsr.reg.gen.aor.pcAddr = NULL;

                        /* Clean up usr.net.sipName.pcUsrName from heap.
                        */
                        free( cctkUsr.usr.net.sipName.pcUsrName );
                        cctkUsr.usr.net.sipName.pcUsrName = NULL;

                        /* Clean up usr.net.obProxyLst.route[0].addr.hostPort.pcAddr from heap.
                        */
                        free( cctkUsr.usr.net.obProxyLst.route[0].addr.hostPort.pcAddr );
                        cctkUsr.usr.net.obProxyLst.route[0].addr.hostPort.pcAddr = NULL;

                        /* Clean up mwi.gen.server.sipHost.hostPort.pcAddr from heap.
                        */
                        free( cctkUsr.mwi.gen.server.sipHost.hostPort.pcAddr );
                        cctkUsr.mwi.gen.server.sipHost.hostPort.pcAddr = NULL;

                        /* Clean up CCTKMEDAUD, CCTKMEDLST, CCTKMEDFAX from heap.
                        */
                        free( cctkUsr.dft.call.media.pAudio );
                        cctkUsr.dft.call.media.pAudio = NULL;
                        free( cctkUsr.dft.call.media.pFax );
                        cctkUsr.dft.call.media.pFax = NULL;
                        free( cctkUsr.dft.call.media.pMediaLst );
                        cctkUsr.dft.call.media.pMediaLst = NULL;

                        /* Setup registration timeout configuration for that user.
                        */
                        cmProfUserCfgRegTmr( pCctkAccnt, pPcscfUsr, bKeepAlive );

                        /* Setup registration event package configuration.
                        */
                        cmProfUserCfgRegEvt( pCctkAccnt );

                        /* Setup subscription configuration for other events
                        */
                        cmProfUserCfgEvtTmr( pCctkAccnt, pPcscfUsr );

                        /* Get remainder of TOS configuration for that user.
                        */
                        cmProfUserCfgPortCfg( pCctkAccnt );

                        /* Setup MWI timer configuration.
                        */
                        if ( !bNoSubscribe )
                        {
                           cmProfUserCfgMwiTmr( pCctkAccnt );
                        }

                        /* Setup transfer configuration.
                        */
                        cmProfUserCfgCallXfer( pCctkAccnt );

                        /* Setup dialog event configuration.
                        */
                        cmProfUserCfgDlgEvt( pCctkAccnt );

                        /* Configure UA-Profile
                        */
                        cmProfUserCfgUap( pCctkAccnt, pDevCfg, pPcscfUsr, bNoSubscribe );

                        /* Setup backup and recovery configuration.
                        */
                        cmProfUserCfgUsrBrCfg( pCctkAccnt, pUsr, pDevCfg, pPcscfUsr );

                        /* Setup session timer configuration.
                        */
                        cmProfUserCfgSesTmr( pCctkAccnt, pDevCfg );

                        /* Setup Override Contact header */
                        if ( !bImsMode )
                        {
                           /* RFC3261 profile */
                           cmProfUserCfgContactHdr( pCctkAccnt );
                        }
                     }

                     /* Continue to setup the user with the local information used only
                     ** by Call Manager processing such as: digit collection and manipulation,
                     ** feature setup, etc...
                     */
                     cmProfUserCfgDmCfg( pCctkAccnt );

                     gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, PCSCFConcept ),
                                           NULL,
                                           (void *) pPcscfUsr,
                                           CFG_ITEM_DEL );
                     pPcscfUsr = NULL;
                  }
               }

               gCmCfgCb.cmgrProvCb ( CFGITEM( PRV, DevConcept ),
                                     NULL,
                                     (void *) pDevCfg,
                                     CFG_ITEM_DEL );
               pDevCfg = NULL;
            }
         }

         gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, UserConcept ),
                               NULL,
                               (void *) pUsr,
                               CFG_ITEM_DEL );
         pUsr = NULL;
      }
   }

   return BOS_TRUE;
}

/***********************************************************************************
** FUNCTION:   cmProfCfgSipNameDomain
**
** PURPOSE:    Helper function to configure the sipName and domain via
**             UserConcept, DevConcept.
**
** PARAMETERS: pUsr      - [IN] UserConcept to read data from
**             pDevCfg   - [IN] DevConcept data
**             bImsMode  - [IN] Flag indicating IMS mode
**             pCctkUsr  - [IN/OUT] CCTKUSRCFG to populate with data
**
** RETURNS:    Nothing.
**
** NOTE:       pCctkUsr->usr.net.sipName.pcUsrName,
**             pCctkUsr->reg.gen.aor.pcAddr is allocated on the
**             heap, so it is up to the caller to free() this
**             memory after the call to cctkUserAdd().
***********************************************************************************/
static void cmProfCfgSipNameDomain( CFGSIPUSERCFG *pUsr,
                                    CFGPROVDEVICECFG *pDevCfg,
                                    BOS_BOOL bImsMode,
                                    CCTKUSRCFG *pCctkUsr )
{
   if ( !pUsr || !pDevCfg || !pCctkUsr )
   {
      return;
   }

   /* Create the CCTK configuration for this user.
   */
   if ( !bImsMode )
   {
      /* RFC3261 profile */
      char *pcUsrName = strdup( (char*)pUsr->pcUserId );
      if ( pcUsrName )
      {
         char *pcUsrDomain = NULL;
         if( strchr( pcUsrName, CMGR_AOR_DELIMITER ) != NULL )
         {
            pcUsrDomain = strchr( pcUsrName, CMGR_AOR_DELIMITER );
            *pcUsrDomain = '\0';
            pcUsrDomain++; /* pcUsrDomain now points to the domain portion */
         }

         /* Set username */
         pCctkUsr->usr.net.sipName.pcUsrName = (BOS_UINT8*) strdup( (char*)pcUsrName );

         /* Set AOR: The domain part of the pcUserId is our address-of-record. If empty then use local IP */
         if( pcUsrDomain )
         {
            pCctkUsr->reg.gen.aor.pcAddr = (BOS_UINT8*) strdup( (char*)pcUsrDomain );
         }
         else
         {
            char localIp[ CMGR_IP_ADDRESS_STRING_LEN + 1] = { 0 };

            bosIpAddrGetStr( &pDevCfg->IpAddress,
                             localIp,
                             CMGR_IP_ADDRESS_STRING_LEN );
            pCctkUsr->reg.gen.aor.pcAddr = (BOS_UINT8*) strdup( (char*)localIp );
         }

         free( pcUsrName );
         pcUsrName = NULL;
      }
   }
   else
   {
      /* IMS profile */
      switch ( pUsr->sUserType )
      {
         case CFG_SIP_USER_TYPE_PUBLICIDENTITY:
         {
            BOS_UINT32 uLen = strlen ( (const char *)pUsr->pcUserId ) + 1;
            char *pcUsrName = (char *) malloc ( sizeof ( char ) * uLen );
            if ( pcUsrName )
            {
               memset ( pcUsrName,
                        0,
                        sizeof ( char ) * uLen );

               if ( !strCmpNoCaseSize( (const char *)pUsr->pcUserId,
                                       CMGR_SIP_URI,
                                       strlen( CMGR_SIP_URI ) ) )
               {
                  char *pcUsrDomain = NULL;

                  memcpy ( pcUsrName,
                           pUsr->pcUserId + strlen( CMGR_SIP_URI ),
                           sizeof ( char ) * uLen );

                  if ( ( pcUsrDomain =
                           strchr ( pcUsrName,
                                    CMGR_AOR_DELIMITER ) ) != NULL )
                  {
                     *pcUsrDomain = '\0';
                     pcUsrDomain++;       /* pcUsrDomain now points to domain portion */
                     pCctkUsr->reg.gen.aor.pcAddr = (BOS_UINT8*) strdup( (char*)pcUsrDomain );
                     pCctkUsr->reg.gen.aor.uPort = 0;
                  }
               }
               else if ( !strCmpNoCaseSize( pcUsrName,
                                            CMGR_TEL_URI,
                                            strlen( CMGR_TEL_URI ) ) )
               {
                  memcpy ( pcUsrName,
                           pUsr->pcUserId + strlen( CMGR_TEL_URI ),
                           sizeof ( char ) * uLen );
               }
               else
               {
                  /* This is an invalid type format for the configured type
                  ** in such case, we just copy over the user data as is and
                  ** see what will happen.
                  */
                  memcpy ( pcUsrName,
                           pUsr->pcUserId,
                           sizeof ( char ) * uLen );
               }

               pCctkUsr->usr.net.sipName.pcUsrName = (BOS_UINT8*) strdup( (char*)pcUsrName );

               free( pcUsrName );
               pcUsrName = NULL;
            }
         }
         break;

         case CFG_SIP_USER_TYPE_USERNAME:
         {
            BOS_UINT32 uLen = strlen ( (const char *)pUsr->pcUserId ) + 1;
            char *pcUsrName = (char *) malloc ( sizeof ( char ) * uLen );
            if ( pcUsrName )
            {
               char *pcUsrDomain = NULL;

               memset ( pcUsrName,
                        0,
                        sizeof ( char ) * uLen );
               memcpy ( pcUsrName,
                        pUsr->pcUserId,
                        sizeof ( char ) * uLen );

               if ( ( pcUsrDomain = strchr ( pcUsrName,
                                             CMGR_AOR_DELIMITER ) ) != NULL )
               {
                  *pcUsrDomain = '\0';
                  pcUsrDomain++;       /* pcUsrDomain now points to domain portion */
                  pCctkUsr->reg.gen.aor.pcAddr = (BOS_UINT8*) strdup( (char*)pcUsrDomain );
                  pCctkUsr->reg.gen.aor.uPort = 0;
               }

               pCctkUsr->usr.net.sipName.pcUsrName = (BOS_UINT8*) strdup( (char*)pcUsrName );

               free( pcUsrName );
               pcUsrName = NULL;
            }
         }
         break;

         default:
         {
            pCctkUsr->usr.net.sipName.pcUsrName = (BOS_UINT8*) strdup( (char*)pUsr->pcUserId );
         }
         break;
      }
   }

   pCctkUsr->usr.net.sipName.pcDisplay = pUsr->pcDisplayInfo;
   pCctkUsr->usr.net.sipName.bUsrNameFromTempId = pUsr->bUserIdFromTempInfo;

   /* Select the domain to use for this user.
   */
   if ( pUsr->pDomainList )
   {
      pCctkUsr->usr.net.uDnsId = pUsr->pDomainList->uDomainID;
   }
}

/***********************************************************************************
** FUNCTION:   cmProfCfgRegistrar
**
** PURPOSE:    Helper function to configure the registrar via
**             UserConcept, PCSCFConcept.
**
** PARAMETERS: pUsr      - [IN] UserConcept to read data from
**             pPcscfUsr - [IN] PCSCFConcept data
**             bImsMode  - [IN] Flag indicating IMS mode
**             pCctkUsr  - [IN/OUT] CCTKUSRCFG to populate with data
**
** RETURNS:    Nothing.
**
** NOTE:       pCctkUsr->reg.gen.registrar.hostPort.pcAddr is allocated on the
**             heap, so it is up to the caller to free() this
**             memory after the call to cctkUserAdd().
***********************************************************************************/
static void cmProfCfgRegistrar( CFGSIPUSERCFG *pUsr,
                                CFGSIPPCSCF *pPcscfUsr,
                                BOS_BOOL bImsMode,
                                CCTKUSRCFG *pCctkUsr )
{
   if ( !pUsr || !pPcscfUsr || !pCctkUsr )
   {
      return;
   }

   if ( !bImsMode )
   {
      /* RFC3261 profile */
      /* (step 1) Set registrar: Registrar address is either the pcscfDomain or pcscfAddr */
      if ( pPcscfUsr->pcPCSCFDomain && pPcscfUsr->pcPCSCFDomain[0] != '\0' )
      {
         pCctkUsr->reg.gen.registrar.hostPort.pcAddr =
                     (BOS_UINT8*) strdup( (char*) pPcscfUsr->pcPCSCFDomain );
      }
      else
      {
         if( bosIpAddrIsZero( &pPcscfUsr->PCSCFAddr ) )
         {
            pCctkUsr->reg.gen.registrar.hostPort.pcAddr = NULL;
         }
         else
         {
            char pcscfIpAddr[ CMGR_IP_ADDRESS_STRING_LEN + 1 ] = { 0 };

            bosIpAddrGetStr ( &pPcscfUsr->PCSCFAddr,
                              pcscfIpAddr,
                              CMGR_IP_ADDRESS_STRING_LEN );

            pCctkUsr->reg.gen.registrar.hostPort.pcAddr =
                        (BOS_UINT8*) strdup( pcscfIpAddr );
         }
      }

      pCctkUsr->reg.gen.registrar.hostPort.uPort =
                                 (BOS_UINT16) pPcscfUsr->uSIPPort;
   }
   else
   {
      /* IMS profile */
      /* Set up registrar */
      if ( pUsr->pDomainList->pcDomain )
      {
         pCctkUsr->reg.gen.registrar.hostPort.pcAddr =
                     (BOS_UINT8*) strdup( (char*) pUsr->pDomainList->pcDomain );
      }
      else
      {
         pCctkUsr->reg.gen.registrar.hostPort.pcAddr = NULL;
      }
      pCctkUsr->reg.gen.registrar.hostPort.uPort = 0;
   }

   if ( pUsr->bSigSecurity && pUsr->bUseSipUriForTls )
   {
      pCctkUsr->reg.gen.registrar.bSec = BOS_FALSE;
   }
   else if ( pUsr->bSigSecurity && !pUsr->bUseSipUriForTls )
   {
      pCctkUsr->reg.gen.registrar.bSec = BOS_TRUE;
   }
}

/***********************************************************************************
** FUNCTION:   cmProfCfgObProxy
**
** PURPOSE:    Helper function to configure outbound proxy via
**             PCSCFConcept.
**
** PARAMETERS: pUsr      - [IN] UserConcept to read data from
**             pPcscfUsr - [IN] PCSCFConcept data
**             pCctkUsr  - [IN/OUT] CCTKUSRCFG to populate with data
**
** RETURNS:    Nothing.
**
** NOTE:       pCctkUsr->usr.net.obProxyLst.route[0].addr.hostPort.pcAddr is
**             allocated on the heap, so it is up to the caller to free() this
**             memory after the call to cctkUserAdd().
***********************************************************************************/
static void cmProfCfgObProxy( CFGSIPUSERCFG *pUsr,
                              CFGSIPPCSCF *pPcscfUsr,
                              CCTKUSRCFG *pCctkUsr )
{
   if ( !pUsr || !pPcscfUsr || !pCctkUsr )
   {
      return;
   }

   pCctkUsr->usr.net.obProxyLst.eType = eCCTKROUTETYPE_PRELOADED;

   pCctkUsr->usr.net.obProxyLst.route[0].bLr = BOS_TRUE;
   /* route[0].addr.hostPort.uPort is zero to avoid A-type resolution of the incoming FQDN */

   pCctkUsr->usr.net.obProxyLst.route[0].addr.hostPort.uPort =
            (BOS_UINT16) pPcscfUsr->obProxyLst.obProxy[0].uPort;
   if ( pPcscfUsr->pcPCSCFDomain )
   {
      pCctkUsr->usr.net.obProxyLst.route[0].addr.hostPort.pcAddr =
               (BOS_UINT8*) strdup( (char*) pPcscfUsr->pcPCSCFDomain );
   }
   else if ( pPcscfUsr->obProxyLst.obProxy[0].pcAddr &&
        pPcscfUsr->obProxyLst.obProxy[0].pcAddr[0] != '\0' )
   {
      pCctkUsr->usr.net.obProxyLst.route[0].addr.hostPort.pcAddr =
               (BOS_UINT8*) strdup( (char*) pPcscfUsr->obProxyLst.obProxy[0].pcAddr );
   }
   else
   {
      char pcscfIpAddr[ CMGR_IP_ADDRESS_STRING_LEN + 1 ] = { 0 };

      bosIpAddrGetStr ( &pPcscfUsr->PCSCFAddr,
                        pcscfIpAddr,
                        CMGR_IP_ADDRESS_STRING_LEN );

      pCctkUsr->usr.net.obProxyLst.route[0].addr.hostPort.pcAddr =
               (BOS_UINT8*) strdup( pcscfIpAddr );
   }

   if ( pUsr->bSigSecurity && pUsr->bUseSipUriForTls )
   {
      pCctkUsr->usr.net.obProxyLst.route[0].addr.bSec = BOS_FALSE;
   }
   else if ( pUsr->bSigSecurity && !pUsr->bUseSipUriForTls )
   {
      pCctkUsr->usr.net.obProxyLst.route[0].addr.bSec = BOS_TRUE;
   }
}

/***********************************************************************************
** FUNCTION:   cmProfCfgSecurity
**
** PURPOSE:    Helper function to configure security configs via
**             UserConcept, PCSCFConcept.
**
** PARAMETERS: pCctkAccnt - [IN] CCTK account to get data from
**             pUsr       - [IN] UserConcept to read data from
**             pPcscfUsr  - [IN] PCSCFConcept data to read data from
**             pCctkUsr   - [IN/OUT] CCTKUSRCFG to populate with data
**
** RETURNS:    Nothing.
**
** NOTE:       None.
***********************************************************************************/
static void cmProfCfgSecurity( CMCCTKACCNT *pCctkAccnt,
                               CFGSIPUSERCFG *pUsr,
                               CFGSIPPCSCF *pPcscfUsr,
                               CCTKUSRCFG *pCctkUsr )
{
   if ( !pCctkAccnt || !pUsr || !pPcscfUsr || !pCctkUsr )
   {
      return;
   }

   pCctkUsr->usr.sec.auth.client.pcAuthName = pUsr->pcPrivId;
   pCctkUsr->usr.sec.auth.client.pcPwd = pUsr->credentials.pCredVal;

   if ( pUsr->bSigSecurity )
   {
      if ( pUsr->bUseSipUriForTls )
      {
         pCctkUsr->usr.net.bSecOnly = BOS_FALSE;
         pCctkUsr->usr.net.bUseSipUriForTls = BOS_TRUE;
      }
      else
      {
         pCctkUsr->usr.net.bSecOnly = BOS_TRUE;
         pCctkUsr->usr.net.bUseSipUriForTls = BOS_FALSE;
      }

#if !CMGRCFG_TLS
      if ( gCmCfgCb.cmgrEvtCb )
      {
         ( gCmCfgCb.cmgrEvtCb ) ( eCMGREVT_NO_SEC,
                                  pCctkAccnt->uHdl,
#if CMGRCFG_MULTILINE
                                  CMGR_INVALID_HANDLE,
                                  pCctkAccnt->uHdl,
#endif /* CMGRCFG_MULTILINE */
                                  (void *) pCctkAccnt->uUid );
      }
#endif
   }

   /* Configure SIP network realm.
   ** An empty realm will use the realm returned in the 401/407 response.
   */
   if ( pPcscfUsr->pcRealm &&
        pPcscfUsr->pcRealm[0] != '\0' &&
        pCctkUsr->usr.sec.auth.client.pcAuthName &&
        pCctkUsr->usr.sec.auth.client.pcAuthName[0] != '\0' &&
        pCctkUsr->usr.sec.auth.client.pcPwd &&
        pCctkUsr->usr.sec.auth.client.pcPwd[0] != '\0' )
   {
      BOS_UINT32 idx = pCctkUsr->usr.sec.auth.client.rlmlst.uNum;
      if ( idx < CCTKCFG_MAX_REALM )
      {
         pCctkUsr->usr.sec.auth.client.rlmlst.rlm[idx].pcRlm = pPcscfUsr->pcRealm;
         pCctkUsr->usr.sec.auth.client.rlmlst.rlm[idx].pcUsrName =
            pCctkUsr->usr.sec.auth.client.pcAuthName;
         pCctkUsr->usr.sec.auth.client.rlmlst.rlm[idx].pcPwd =
            pCctkUsr->usr.sec.auth.client.pcPwd;
         pCctkUsr->usr.sec.auth.client.rlmlst.uNum++;
      }
   }
}

/***********************************************************************************
** FUNCTION:   cmProfCfgCctkTmr
**
** PURPOSE:    Helper function to configure CCTK timers via
**             cctkSetParm() and eCCTKPARM_EC_TRANSTMR.
**
** PARAMETERS: pPcscfUsr - [IN] PCSCFConcept data
**
** RETURNS:    Nothing.
**
** NOTE:       None.
***********************************************************************************/
static void cmProfCfgCctkTmr( CFGSIPPCSCF *pPcscfUsr )
{
   CCTKTRANSTMRCFG cctkTmrCfg = { 0 };

   if ( !pPcscfUsr )
   {
      return;
   }

   cctkTmrCfg.uT1 = pPcscfUsr->uTimerT1;
   cctkTmrCfg.uT2 = pPcscfUsr->uTimerT2;
   cctkTmrCfg.uT4 = pPcscfUsr->uTimerT4;
   cctkTmrCfg.uB  = pPcscfUsr->uTimerB;
   cctkTmrCfg.uD  = pPcscfUsr->uTimerD;
   cctkTmrCfg.uF  = pPcscfUsr->uTimerF;
   cctkTmrCfg.uH  = pPcscfUsr->uTimerH;
   cctkTmrCfg.uJ  = pPcscfUsr->uTimerJ;

   cctkSetParm ( CMGR_INVALID_HANDLE,
                 eCCTKPARM_EC_TRANSTMR,
                 (void *) &cctkTmrCfg );
}

/***********************************************************************************
** FUNCTION:   cmProfCfgMwiCfg
**
** PURPOSE:    Helper function to configure MWI (solicited and unsolicited) configs
**             and populate pCctkUsr via MWIConcept, UnsolicitedMWIConcept.
**
** PARAMETERS: pCctkAccnt   - [IN] CMCCTKACCNT to perform operations on
**             pUsr         - [IN] CFGSIPUSERCFG to get data from
**             bNoSubscribe - [IN] Flag for enabling subscriptions
**             bImsMode     - [IN] Flag for IMS mode
**             pCctkUsr     - [IN/OUT] User config to populate
**
** RETURNS:    Nothing.
**
** NOTE:       pCctkUsr->mwi.gen.server.sipHost.hostPort.pcAddr is allocated
**             on the heap, so it is up to the caller to free() this memory
**             after the call to cctkUserAdd().
***********************************************************************************/
static void cmProfCfgMwiCfg( CMCCTKACCNT *pCctkAccnt,
                             CFGSIPUSERCFG *pUsr,
                             BOS_BOOL bNoSubscribe,
                             BOS_BOOL bImsMode,
                             CCTKUSRCFG *pCctkUsr )
{
   CFGSIPMWI *pUsrMwi = NULL;
   CFGSIPUNSOLICITEDNOTIFY *pUsrUnSolNtfy = NULL;
   PROV_CFG_IDX cfgIdx = { 0 };

   if ( !pCctkAccnt || !pUsr || !pCctkUsr )
   {
      return;
   }

   cfgIdx.pcCharIdx = pCctkAccnt->uUid;

   if ( !bNoSubscribe )
   {
      /* Setup Message Waiting Indication configuration if enabled.
      */

      if ( gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, MWIConcept ),
                                 &cfgIdx,
                                 (void *) &pUsrMwi,
                                 CFG_ITEM_GET ) == BOS_STATUS_OK )
      {
         if ( pUsrMwi && pUsrMwi->Act.bCfgStatus )
         {
            if ( pUsrMwi->bMwiSrvSet )
            {
               if ( pUsrMwi->pcMwiSrvDomain && pUsrMwi->pcMwiSrvDomain[0] != '\0' )
               {
                  pCctkUsr->mwi.gen.server.sipHost.hostPort.pcAddr =
                                 (BOS_UINT8*) strdup( (char*) pUsrMwi->pcMwiSrvDomain );
               }
               else
               {
                  char szMwiIpAddr[ CMGR_IP_ADDRESS_STRING_LEN + 1 ] = { 0 };
                  bosIpAddrGetStr ( &pUsrMwi->mwiSrvAddr,
                                    szMwiIpAddr,
                                    CMGR_IP_ADDRESS_STRING_LEN );
                  pCctkUsr->mwi.gen.server.sipHost.hostPort.pcAddr =
                                 (BOS_UINT8*) strdup( szMwiIpAddr );
               }

               pCctkUsr->mwi.gen.server.sipHost.hostPort.uPort =
                                             (BOS_UINT16) pUsrMwi->uSIPPort;
            }
            else
            {
               if ( NULL != pCctkUsr->reg.gen.registrar.hostPort.pcAddr )
               {
                  pCctkUsr->mwi.gen.server.sipHost.hostPort.pcAddr =
                     (BOS_UINT8*) strdup( (char*) pCctkUsr->reg.gen.registrar.hostPort.pcAddr );
               }
               else
               {
                  pCctkUsr->mwi.gen.server.sipHost.hostPort.pcAddr = NULL;
               }
               pCctkUsr->mwi.gen.server.sipHost.hostPort.uPort = 0;
            }

            if ( pUsr->bSigSecurity && !pUsr->bUseSipUriForTls )
            {
               pCctkUsr->mwi.gen.server.sipHost.bSec = BOS_TRUE;
            }
            else
            {
               pCctkUsr->mwi.gen.server.sipHost.bSec = BOS_FALSE;
            }
         }

         gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, MWIConcept ),
                               NULL,
                               (void *) pUsrMwi,
                               CFG_ITEM_DEL );
         pUsrMwi = NULL;
      }
   } /* end of !bNoSubscribe */

   /* Setup unsolicited MWI notify configuration.
   */
   if ( gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, UnsolicitedMWIConcept ),
                              &cfgIdx,
                              (void *) &pUsrUnSolNtfy,
                              CFG_ITEM_GET ) == BOS_STATUS_OK )
   {
      /* Enable support for blind message waiting.
      */
      if ( pUsrUnSolNtfy && pUsrUnSolNtfy->Act.bCfgStatus )
      {
         pCctkUsr->mwi.gen.bUnsolNtfy = BOS_TRUE;
      }
      /* Disable support for blind message waiting.
      */
      else
      {
         pCctkUsr->mwi.gen.bUnsolNtfy = BOS_FALSE;
      }

      gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, UnsolicitedMWIConcept ),
                            NULL,
                            (void *) pUsrUnSolNtfy,
                            CFG_ITEM_DEL );
      pUsrUnSolNtfy = NULL;
   }
   else
   {
      if ( !bImsMode )
      {
         /* RFC3261 profile */
         /* Default is to not accept unsolicited MWI notification (as per RFC 3265).
         */
         pCctkUsr->mwi.gen.bUnsolNtfy = BOS_FALSE;
      }
      else
      {
         /* IMS profile */
         /* Default is to accept unsolicited MWI notifications.
         */
         pCctkUsr->mwi.gen.bUnsolNtfy = BOS_TRUE;
      }
   }
}

/***********************************************************************************
** FUNCTION:   cmProfCfgMedAudFax
**
** PURPOSE:    Helper function to configure media and fax configs
**             and populate pCctkUsr via DevConcept, CodecList, CodecConcept.
**
** PARAMETERS: pCctkAccnt   - [IN] CMCCTKACCNT to perform operations on
**             pUsr         - [IN] CFGSIPUSERCFG to get data from
**             pDevCfg      - [IN] DevConcept to get data from
**             pCctkUsr     - [IN/OUT] User config to populate
**
** RETURNS:    Nothing.
**
** NOTE:       pCctkUsr->dft.call.media.pAudio, pCctkUsr->dft.call.media.pFax,
**             pCctkUsr->dft.call.media.pMediaLst is allocated
**             on the heap, so it is up to the caller to free() this memory
**             after the call to cctkUserAdd().
***********************************************************************************/
static void cmProfCfgMedAudFax( CMCCTKACCNT *pCctkAccnt,
                                CFGSIPUSERCFG *pUsr,
                                CFGPROVDEVICECFG *pDevCfg,
                                CCTKUSRCFG *pCctkUsr )
{
   CFGEPTCODECLIST *pCodecLstCfg = NULL;
   CFGEPTCODECCFG *pCodecCfg = NULL;
   PROV_CFG_IDX cfgIdx = { 0 };

   if ( !pCctkAccnt || !pUsr || !pDevCfg || !pCctkUsr )
   {
      return;
   }

   /* Allocate CCTKMEDAUD, CCTKMEDLST, CCTKMEDFAX on heap */
   CCTKMEDAUD *pCctkMedAud = ( CCTKMEDAUD* ) malloc( sizeof( CCTKMEDAUD ) );
   if ( !pCctkMedAud )
   {
      return;
   }
   memset( pCctkMedAud, 0, sizeof( CCTKMEDAUD ) );

   CCTKMEDLST *pCctkMedLst = ( CCTKMEDLST* ) malloc( sizeof( CCTKMEDLST ) );
   if ( !pCctkMedLst )
   {
      free( pCctkMedAud );
      return;
   }
   memset( pCctkMedLst, 0, sizeof( CCTKMEDLST ) );

   CCTKMEDFAX *pCctkMedFax = NULL;  /* Allocated below if needed */

   cfgIdx.pcCharIdx = pCctkAccnt->uUid;

   pCctkMedAud->qos.bRtcpXrSupport = BOS_TRUE;

   pCctkMedAud->gen.bTelEvt = BOS_TRUE;
   pCctkMedAud->gen.uTelEvtTypes = CCTKNTE_DTMF;
   pCctkMedAud->gen.bCn = BOS_TRUE;

   pCctkMedAud->gen.rtpPort.uMinPort =
      (BOS_UINT16) ( CMGR_RTP_AUD__PORT_OFFSET_START +
            pCctkAccnt->uHdl * ( 2 * CMGRCFG_MEDSES_MAX ) +
            pCctkAccnt->uHdl );
   pCctkMedAud->gen.rtpPort.uMaxPort =
      (BOS_UINT16) ( CMGR_RTP_AUD__PORT_OFFSET_START +
            ( pCctkAccnt->uHdl + 1 ) * ( 2 * CMGRCFG_MEDSES_MAX ) +
            pCctkAccnt->uHdl );
   pCctkMedAud->gen.rtcpPort.uMinPort =
      (BOS_UINT16) ( CMGR_RTCP_AUD__PORT_OFFSET_START  +
            pCctkAccnt->uHdl * ( 2 * CMGRCFG_MEDSES_MAX ) +
            pCctkAccnt->uHdl );
   pCctkMedAud->gen.rtcpPort.uMaxPort =
      (BOS_UINT16) ( CMGR_RTCP_AUD__PORT_OFFSET_START +
            ( pCctkAccnt->uHdl + 1 ) * ( 2 * CMGRCFG_MEDSES_MAX ) +
            pCctkAccnt->uHdl );

   switch( pUsr->eSilSupp )
   {
      case CFG_SILENCE_SUPP_ON:
      {
         pCctkMedAud->gen.eSilSupp = eCCTKSILSUPP_ON;
         pCctkMedAud->gen.bCn = BOS_TRUE;
      }
      break;
      case CFG_SILENCE_SUPP_OFF:
      {
         pCctkMedAud->gen.eSilSupp = eCCTKSILSUPP_OFF;
         pCctkMedAud->gen.bCn = BOS_FALSE;
      }
      break;
      case CFG_SILENCE_SUPP_NO_SDP:
      {
         pCctkMedAud->gen.eSilSupp = eCCTKSILSUPP_NOTUSED;
         pCctkMedAud->gen.bCn = BOS_FALSE;
      }
      break;
      case CFG_SILENCE_SUPP_ON_NO_RTP_MAP:
      {
         pCctkMedAud->gen.eSilSupp = eCCTKSILSUPP_ON;
         pCctkMedAud->gen.bCn = BOS_FALSE;
      }
      break;
      default:
      break;
   }

   switch( pUsr->eSrtpPref )
   {
#if CMGRCFG_SRTP
      case CFG_SIP_SRTP_OPTIONAL:
      {
         pCctkMedAud->sec.eSrtpPref = eCCTKSRTPPREF_PREFERRED;
         pCctkMedAud->sec.cryptoLst.uNumCrypto = 1;
         pCctkMedAud->sec.cryptoLst.crypto[0].eCryptoSuite = eCCTKCSUITE_AES_CM_128_HMAC_SHA1_80;
         pCctkMedAud->sec.cryptoLst.crypto[0].uLifeTime = 0; /* will use default */
      }
      break;
      case CFG_SIP_SRTP_MANDATORY:
      {
         pCctkMedAud->sec.eSrtpPref = eCCTKSRTPPREF_MANDATORY;
         pCctkMedAud->sec.cryptoLst.uNumCrypto = 1;
         pCctkMedAud->sec.cryptoLst.crypto[0].eCryptoSuite = eCCTKCSUITE_AES_CM_128_HMAC_SHA1_80;
         pCctkMedAud->sec.cryptoLst.crypto[0].uLifeTime = 0; /* will use default */
      }
      break;
#endif
      case CFG_SIP_SRTP_DISABLED:
      default:
      {
         pCctkMedAud->sec.eSrtpPref = eCCTKSRTPPREF_DISABLED;
         pCctkMedAud->sec.cryptoLst.uNumCrypto = 0;
      }
      break;
   }

   if( pDevCfg->uRtpMinPort && pDevCfg->uRtpMaxPort &&
         pDevCfg->uRtcpMinPort && pDevCfg->uRtcpMaxPort )
   {
      pCctkMedAud->gen.rtpPort.uMinPort = pDevCfg->uRtpMinPort;
      pCctkMedAud->gen.rtpPort.uMaxPort = pDevCfg->uRtpMaxPort;
      pCctkMedAud->gen.rtcpPort.uMinPort = pDevCfg->uRtcpMinPort;
      pCctkMedAud->gen.rtcpPort.uMaxPort = pDevCfg->uRtcpMaxPort;
   }

   /* Setup the supported codec.
   */
   pCctkMedAud->gen.uNumCodec = 0;

   if ( gCmCfgCb.cmgrProvCb ( CFGITEM( EPT, CodecList ),
                              &cfgIdx,
                              (void *) &pCodecLstCfg,
                              CFG_ITEM_GET ) == BOS_STATUS_OK )
   {
      if ( pCodecLstCfg )
      {
         /* Declare temp pointer so CodecList concept can avoid memory leak. */
         CFGEPTCODECLIST *pCodecLstCfgTmp = pCodecLstCfg;

         /* Loop through the codec and allocate those we
         ** can negotiate (i.e. know about and understand).
         */
         do
         {
            pCctkMedAud->gen.codec[ pCctkMedAud->gen.uNumCodec ].eType =
               cmMapGetId ( cmMapCfgCodec2CctkCodec,
                     pCodecLstCfgTmp->codecType );

            /* If the codec retrieved is valid, increment, otherwise
            ** ignore it.
            */
            if ( pCctkMedAud->gen.codec[ pCctkMedAud->gen.uNumCodec ].eType !=
                  eCCTKCODEC_MAX )
            {
               /* Check whether there are per-codec specific data to be
               ** set.
               */
               switch ( pCctkMedAud->gen.codec[ pCctkMedAud->gen.uNumCodec ].eType )
               {
                  case eCCTKCODEC_G729E:
                  {
                     /* For the time being always set non annex-b usage, this will
                     ** be negotiated.
                     */
                     pCctkMedAud->gen.codec[
                        pCctkMedAud->gen.uNumCodec ].parm.eG729Vad =
                                                         eCCTKG729VAD_YES;
                  }
                  break;

                  case eCCTKCODEC_G7231:
                  {
                     /* For the time being always set annex-a usage, this will
                     ** be negotiated.
                     */
                     pCctkMedAud->gen.codec[
                        pCctkMedAud->gen.uNumCodec ].parm.eG7231Vad =
                        eCCTKG7231VAD_YES;
                  }
                  break;

                  case eCCTKCODEC_AMRWB:
                  {
                     /* If AMR-WB is part of the capabilities, ensure we set
                     ** the 'maxptime' attribute because it is necessary for
                     ** AMR-WB support.
                     */
                     pCctkMedAud->gen.uMaxPtime = CMGR_MAXPTIME_DEFAULT;
                  }
                  break;

                  case eCCTKCODEC_OPUS:
                  {
                     /* Depending on the requested codec, tell the remote
                     ** party whether we are supported narrow or wideband
                     ** encoding.
                     */
#if 0 /* JIRA 11015 will fix this enum mismatch for OPUS codec */
                     if(pCodecLstCfgTmp->codecType >= CODEC_OPUS_NB_5 &&
                           pCodecLstCfgTmp->codecType <= CODEC_OPUS_NB_60)
#else
                     if( pCodecLstCfgTmp->codecType == eCFG_CODECTYPE_OPUS )
#endif /* JIRA 11015 will fix this enum mismatch for OPUS codec */
                     {
                        pCctkMedAud->gen.codec[
                           pCctkMedAud->gen.uNumCodec ].parm.opusCfg.uRate = 8000;
                     }
                     else
                     {
                        pCctkMedAud->gen.codec[
                           pCctkMedAud->gen.uNumCodec ].parm.opusCfg.uRate = 16000;
                     }
                  }
                  break;

                  default:
                  break;
               }

               ++pCctkMedAud->gen.uNumCodec;
            }

            pCodecLstCfgTmp = pCodecLstCfgTmp->pNext;
         }
         while ( pCodecLstCfgTmp != NULL );
      }

      gCmCfgCb.cmgrProvCb ( CFGITEM( EPT, CodecList ),
                            NULL,
                            (void *) pCodecLstCfg,
                            CFG_ITEM_DEL );
      pCodecLstCfg = NULL;
   }
   /* If for some reason we were not able to get the codec supported
   ** information or we have found no valid entries in our codec list that
   ** are acceptable to use, we are still forcing usage of PCMU/PCMA since
   ** those are the minimum mandatory set that we know we can support.
   */
   if ( !pCctkMedAud->gen.uNumCodec )
   {
      pCctkMedAud->gen.uNumCodec = 2;
      pCctkMedAud->gen.codec[ 0 ].eType = eCCTKCODEC_PCMU;
      pCctkMedAud->gen.codec[ 1 ].eType = eCCTKCODEC_PCMA;
   }

   if ( gCmCfgCb.cmgrProvCb ( CFGITEM( EPT, CodecConcept ),
                              &cfgIdx,
                              (void *) &pCodecCfg,
                              CFG_ITEM_GET ) == BOS_STATUS_OK )
   {
      if ( pCodecCfg )
      {
#if CCTKCFG_RED
         /* If pCodecCfg has redundancy enabled, set the first codec of
          * the codec list as eCCTKCODEC_RED. */
         if( pCodecCfg->bREDEnable )
         {
            memmove( &pCctkMedAud->gen.codec[1], &pCctkMedAud->gen.codec[0], sizeof(pCctkMedAud->gen.codec) - sizeof(pCctkMedAud->gen.codec[0]) );

            pCctkMedAud->gen.codec[0].eType = eCCTKCODEC_RED;
            if( pCctkMedAud->gen.uNumCodec < CCTKCFG_MAX_AUDIO_CODEC )
            {
               pCctkMedAud->gen.uNumCodec++;
            }

            /* TODO: Support recieving any configuration of RED. */
            pCctkMedAud->gen.codec[0].parm.redCfg.uNumCodec = 1;
            pCctkMedAud->gen.codec[0].parm.redCfg.eCodec[0] = pCctkMedAud->gen.codec[1].eType;
         }
#endif

         /* For now, use the default value for all configured codec.
         */
         for ( BOS_UINT32 uIx = 0 ; uIx < pCctkMedAud->gen.uNumCodec ; uIx++ )
         {
            pCctkMedAud->gen.codec[ uIx ].uPtime =
               (BOS_UINT32) pCodecCfg->sG711PktPeriod;
         }

         /* Possible over-write of default value.
         */
         pCctkMedAud->gen.bTelEvt = pCodecCfg->bDtmfRelayEnabled;
         pCctkMedAud->qos.bRtcpXrSupport = pCodecCfg->bRTCPXRepEnable;

         /* Reset the RTCP port setting if we want to use RTP port + 1 for
         ** RTCP.
         */
         if ( pCodecCfg->bRTCPUseNextPort )
         {
            pCctkMedAud->gen.rtcpPort.uMinPort = 0;
            pCctkMedAud->gen.rtcpPort.uMaxPort = 0;
         }

         /* Override the device level silence suppression setting if perUsr setting is differnt */
         if ( pCodecCfg->bSilenceDisable )
         {
            pCctkMedAud->gen.eSilSupp = eCCTKSILSUPP_OFF;
         }
      }

      gCmCfgCb.cmgrProvCb ( CFGITEM( EPT, CodecConcept ),
                            NULL,
                            (void *) pCodecCfg,
                            CFG_ITEM_DEL );
      pCodecCfg = NULL;
   }

   /* Fax configurations */
   if ( gCmCfgCb.cmgrProvCb ( CFGITEM( EPT, CodecConcept ),
                              &cfgIdx,
                              (void *) &pCodecCfg,
                              CFG_ITEM_GET ) == BOS_STATUS_OK )
   {
      if ( pCodecCfg )
      {
         if ( pCodecCfg->bT38Enable )
         {
            pCctkMedFax = ( CCTKMEDFAX* ) malloc( sizeof( CCTKMEDFAX ) );
            if ( pCctkMedFax )
            {
               memset( pCctkMedFax, 0, sizeof( CCTKMEDFAX ) );

               /* Always set the max datagram size to be default, eventually when
               ** the physical interface will support higher fax rate (SG3 @ 33.3 kbps
               ** for example) we would adjust this accordingly.
               */
               pCctkMedFax->uMaxDatagram = CMGR_T38_MAX_DATAGRAM_DEFAULT;

               pCctkMedFax->t38Port.uMinPort =
                   (BOS_UINT16) ( CMGR_RTP_AUD__PORT_OFFSET_START +
                                  pCctkAccnt->uHdl * ( 2 * CMGRCFG_MEDSES_MAX ) );
               pCctkMedFax->t38Port.uMaxPort =
                   (BOS_UINT16) ( CMGR_RTP_AUD__PORT_OFFSET_START +
                          ( pCctkAccnt->uHdl + 1 ) * ( 2 * CMGRCFG_MEDSES_MAX ) );

               /* If max and min ports are specificed in device
               ** configuration (ie, if CCTKCFG_RANDOM_PORTS is specified),
               ** we should override the T.38 ports with these.
               */
               if ( pDevCfg->uRtpMinPort && pDevCfg->uRtpMaxPort &&
                    pDevCfg->uRtcpMinPort && pDevCfg->uRtcpMaxPort )
               {
                  pCctkMedFax->t38Port.uMinPort = pDevCfg->uT38MinPort;
                  pCctkMedFax->t38Port.uMaxPort = pDevCfg->uT38MaxPort;
               }
            }
         }
      }

      gCmCfgCb.cmgrProvCb ( CFGITEM( EPT, CodecConcept ),
                            NULL,
                            (void *) pCodecCfg,
                            CFG_ITEM_DEL );
      pCodecCfg = NULL;
   }

   /* Setup ourselves to always use the audio media only (or with
   ** video media if supported) at first.  If a fax media (image)
   ** is needed, it would happen through a reconfiguration.
   */
   pCctkMedLst->mMediaTypes = CCTK_MEDIA_AUDIO_MASK;
   pCctkMedLst->uNumAudCodec = pCctkMedAud->gen.uNumCodec;
   for ( BOS_UINT32 uIx = 0 ; uIx < pCctkMedLst->uNumAudCodec ; uIx++ )
   {
      pCctkMedLst->audCodeLst[ uIx ] = pCctkMedAud->gen.codec[ uIx ].eType;
   }

   /* Associate the media configuration with this user.
   */
   pCctkUsr->dft.call.media.pAudio = pCctkMedAud;
   pCctkUsr->dft.call.media.pFax = pCctkMedFax;
   pCctkUsr->dft.call.media.pMediaLst = pCctkMedLst;

   /* Default media configuration for this user.
   */
   memcpy ( &pCctkUsr->dft.call.media.ipaddr,
            &pDevCfg->IpAddress,
            sizeof ( BOS_IP_ADDRESS ) );
}

/***********************************************************************************
** FUNCTION:   cmProfCfgKeepAlive
**
** PURPOSE:    Helper function to configure keep alive configs for a user
**             using DevConcept.
**
** PARAMETERS: pDevCfg   - [IN] DevConcept to read data from
**             bImsMode  - [IN] Flag indicating IMS mode
**             pCctkUsr  - [IN/OUT] CCTKUSRCFG to populate with data
**
** RETURNS:    Nothing.
**
** NOTE:       None.
***********************************************************************************/
static void cmProfCfgKeepAlive( CFGPROVDEVICECFG *pDevCfg,
                                BOS_BOOL bImsMode,
                                CCTKUSRCFG *pCctkUsr )
{
   /* Setup outbound keep alive configuration.  The outbound keep alive
   ** configuration ensures that we are always accessing the same target
   ** as long as it is alive, this is a requirement of IMS.  Note that it
   ** does not necessarely mean that we are running keep alive signaling
   ** on the link.
   */
   /* If the selected keep alive interval was set to an unreasonably
   ** low value,  we will ignore this value and revert to using the
   ** default */

   if ( !pDevCfg || !pCctkUsr )
   {
      return;
   }

   BOS_UINT32 uKeepAliveMaxInterval = pDevCfg->uKeepAliveMaxInterval;
   BOS_UINT32 uKeepAliveFailureThreshold = pDevCfg->uKeepAliveFailureThreshold;
   BOS_UINT16 uKaLocalPort = (BOS_UINT16) pDevCfg->uSIPRecvPort;

   if ( uKeepAliveMaxInterval < CM_CFG__KEEP_ALIVE_TIMER__VARMOD )
   {
      pCctkUsr->usr.sec.nat.kaCfg.uTmr = CM_CFG__KEEP_ALIVE_TIMER__FIXED +
                  1000 * (rand() % CM_CFG__KEEP_ALIVE_TIMER__VARMOD);
   }
   else
   {
      pCctkUsr->usr.sec.nat.kaCfg.uTmr = uKeepAliveMaxInterval -
                  1000 * (rand() % CM_CFG__KEEP_ALIVE_TIMER__VARMOD);
   }

   /* Set the maximum number of transmissions before keep alive
   ** is considered failed */
   pCctkUsr->usr.sec.nat.kaCfg.uFailureThreshold =
               uKeepAliveFailureThreshold;

   if ( !bImsMode )
   {
      /* RFC3261 profile */
      pCctkUsr->usr.sec.nat.kaCfg.server.hostPort.pcAddr =
                           pCctkUsr->reg.gen.registrar.hostPort.pcAddr;
      pCctkUsr->usr.sec.nat.kaCfg.server.hostPort.uPort =
                           pCctkUsr->reg.gen.registrar.hostPort.uPort;
   }
   else
   {
      /* IMS profile */
      pCctkUsr->usr.sec.nat.kaCfg.server.hostPort.pcAddr =
                  pCctkUsr->usr.net.obProxyLst.route[0].addr.hostPort.pcAddr;
      pCctkUsr->usr.sec.nat.kaCfg.server.hostPort.uPort =
                  pCctkUsr->usr.net.obProxyLst.route[0].addr.hostPort.uPort;
   }

   pCctkUsr->usr.sec.nat.kaCfg.server.bSec = pCctkUsr->reg.gen.registrar.bSec;
   pCctkUsr->usr.sec.nat.kaCfg.uSrcPort = uKaLocalPort;
   pCctkUsr->usr.sec.nat.kaCfg.bUsePersistCnx = BOS_FALSE;
}

/***********************************************************************************
** FUNCTION:   cmProfUserCfgRegTmr
**
** PURPOSE:    Helper function to configure reg timer configs for a user
**             using cctkSetParm() with eCCTKPARM_EC_REGTMR
**
** PARAMETERS: pCctkAccnt   - [IN] CMCCTKACCNT to perform operations on
**             pPcscfUsr    - [IN] PCSCFConcept data
**             bKeepAlive   - [IN] Flag indicating if keep alive is enabled
**
** RETURNS:    Nothing.
**
** NOTE:       None.
***********************************************************************************/
static void cmProfUserCfgRegTmr( CMCCTKACCNT *pCctkAccnt,
                                 CFGSIPPCSCF *pPcscfUsr,
                                 BOS_BOOL bKeepAlive )
{
   CCTKREGTMR regTmrCfg = { 0 };
   CFGSIPACTSTAT *pActSta = NULL;
   PROV_CFG_IDX cfgIdx = { 0 };

   if ( !pCctkAccnt )
   {
      return;
   }

   cfgIdx.pcCharIdx = pCctkAccnt->uUid;

   if ( cctkGetParm ( pCctkAccnt->uNet,
                      eCCTKPARM_EC_REGTMR,
                      (void *) &regTmrCfg ) == eCCTKSTATUS_SUCCESS )
   {
      if ( gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, StatusChangeConcept ),
                                 &cfgIdx,
                                 (void *) &pActSta,
                                 CFG_ITEM_GET ) == BOS_STATUS_OK )
      {
         if ( pActSta && pActSta->Act.bCfgStatus )
         {
            regTmrCfg.uRegExpTmr =
                  (BOS_UINT32) pActSta->uChgRegExp / CMGR_MSEC_2_SEC_DIVIDER;
         }

         gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, StatusChangeConcept ),
                               NULL,
                               (void *) pActSta,
                               CFG_ITEM_DEL );
         pActSta = NULL;
      }

      /* Setup subscription and registration recovery timeouts
      **/
      if ( pPcscfUsr )
      {
         regTmrCfg.uRegRetryTmr =
                  pPcscfUsr->uRegRetryTmr / CMGR_MSEC_2_SEC_DIVIDER;
         regTmrCfg.uSubRetryTmr =
                  pPcscfUsr->uSubscribeRetry / CMGR_MSEC_2_SEC_DIVIDER;
         regTmrCfg.uSubExpTmr =
                  pPcscfUsr->uSubExpTmr / CMGR_MSEC_2_SEC_DIVIDER;

         if ( bKeepAlive )
         {
            regTmrCfg.uFlowMaxTmr =
                     pPcscfUsr->uMaxTime / CMGR_MSEC_2_SEC_DIVIDER;
            regTmrCfg.uFlowBaseOkTmr =
                     pPcscfUsr->uBaseTimeAllNotFailed / CMGR_MSEC_2_SEC_DIVIDER;
            regTmrCfg.uFlowBaseNokTmr =
                     pPcscfUsr->uBaseTimeAllFailed / CMGR_MSEC_2_SEC_DIVIDER;
         }

         regTmrCfg.uRegRetryTmrOn403 = pPcscfUsr->uRegRetryTimerOn403;
      }

      cctkSetParm ( pCctkAccnt->uNet,
                    eCCTKPARM_EC_REGTMR,
                    (const void *) &regTmrCfg );
   }
}

/***********************************************************************************
** FUNCTION:   cmProfUserCfgRegEvt
**
** PURPOSE:    Helper function to configure reg event configs for a user
**             using cctkSetParm() with eCCTKPARM_EC_REGEVTCFG
**
** PARAMETERS: pCctkAccnt   - [IN] CMCCTKACCNT to perform operations on
**
** RETURNS:    Nothing.
**
** NOTE:       None.
***********************************************************************************/
static void cmProfUserCfgRegEvt( CMCCTKACCNT *pCctkAccnt )
{
   CCTKREGEVTCFG regCfg = { 0 };
   CFGSIPBASICCALL *pBasicCall = NULL;
   PROV_CFG_IDX cfgIdx = { 0 };

   if ( !pCctkAccnt )
   {
      return;
   }

   cfgIdx.pcCharIdx = pCctkAccnt->uUid;

   if ( gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, BasicCallConcept ),
                              &cfgIdx,
                              (void *) &pBasicCall,
                              CFG_ITEM_GET ) == BOS_STATUS_OK )
   {
      if ( pBasicCall && pBasicCall->Act.bCfgStatus )
      {
         regCfg.bMapRejToDeact = pBasicCall->bMapRegEvtRej2Deact;
         regCfg.bRegEvtSupport = !pBasicCall->bDisableRegEvtSub;
         regCfg.bAllowUnsolRegEvt = pBasicCall->bAllowUnsolRegEvt;
      }

      gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, BasicCallConcept ),
                            NULL,
                            (void *) pBasicCall,
                            CFG_ITEM_DEL );
      pBasicCall = NULL;
   }

   cctkSetParm ( pCctkAccnt->uNet,
                 eCCTKPARM_EC_REGEVTCFG,
                 (const void *) &regCfg );
}

/***********************************************************************************
** FUNCTION:   cmProfUserCfgEvtTmr
**
** PURPOSE:    Helper function to configure event timer configs for a user
**             using cctkSetParm() with eCCTKPARM_EC_EVTTMR
**
** PARAMETERS: pCctkAccnt   - [IN] CMCCTKACCNT to perform operations on
**             pPcscfUsr    - [IN] PCSCFConcept data
**
** RETURNS:    Nothing.
**
** NOTE:       None.
***********************************************************************************/
static void cmProfUserCfgEvtTmr( CMCCTKACCNT *pCctkAccnt, CFGSIPPCSCF *pPcscfUsr )
{
   CCTKEVTTMR evtTmrCfg = { 0 };

   if ( !pCctkAccnt )
   {
      return;
   }

   if ( cctkGetParm ( pCctkAccnt->uNet,
                      eCCTKPARM_EC_EVTTMR,
                      (void *) &evtTmrCfg ) == eCCTKSTATUS_SUCCESS )
   {
      if ( pPcscfUsr )
      {
         evtTmrCfg.uRetryTmr = pPcscfUsr->uSubscribeRetry / CMGR_MSEC_2_SEC_DIVIDER;
      }

      cctkSetParm ( pCctkAccnt->uNet,
                    eCCTKPARM_EC_EVTTMR,
                    (const void *) &evtTmrCfg );
   }
}

/***********************************************************************************
** FUNCTION:   cmProfUserCfgPortCfg
**
** PURPOSE:    Helper function to configure user port configs for a user
**             using cctkSetParm() with eCCTKPARM_EC_USRPORTCFG
**
** PARAMETERS: pCctkAccnt   - [IN] CMCCTKACCNT to perform operations on
**
** RETURNS:    Nothing.
**
** NOTE:       None.
***********************************************************************************/
static void cmProfUserCfgPortCfg( CMCCTKACCNT *pCctkAccnt )
{
   CCTKUSRPORTCFG portCfg = { 0 };
   CFGSIPEMERGE *pEmergSvc = NULL;
   CFGSIPBASICCALL *pBasicCall = NULL;
   PROV_CFG_IDX cfgIdx = { 0 };

   if ( !pCctkAccnt )
   {
      return;
   }

   cfgIdx.pcCharIdx = pCctkAccnt->uUid;

   if ( gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, EServicesConcept ),
                              &cfgIdx,
                              (void *) &pEmergSvc,
                              CFG_ITEM_GET ) == BOS_STATUS_OK )
   {
      if ( pEmergSvc && pEmergSvc->Act.bCfgStatus )
      {
         portCfg.tosCfg.uEmgCall =
                           (BOS_UINT8) pEmergSvc->uSigDSCPVal;
      }

      gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, EServicesConcept ),
                            NULL,
                            (void *) pEmergSvc,
                            CFG_ITEM_DEL );
      pEmergSvc = NULL;
   }

   /* Setup TOS configuration for that user
   */
   if ( gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, BasicCallConcept ),
                  &cfgIdx,
                  (void *) &pBasicCall,
                  CFG_ITEM_GET ) == BOS_STATUS_OK )
   {
      portCfg.tosCfg.uDefault =
            (BOS_UINT8) pBasicCall->uNEMDSCPValueSig;

      gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, BasicCallConcept ),
                            NULL,
                            (void *) pBasicCall,
                            CFG_ITEM_DEL );
      pBasicCall = NULL;
   }

   cctkSetParm ( pCctkAccnt->uNet,
                 eCCTKPARM_EC_USRPORTCFG,
                 (const void *) &portCfg );
}

/***********************************************************************************
** FUNCTION:   cmProfUserCfgMwiTmr
**
** PURPOSE:    Helper function to configure MWI timer configs for a user
**             using cctkSetParm() with eCCTKPARM_EC_MWITMR
**
** PARAMETERS: pCctkAccnt   - [IN] CMCCTKACCNT to perform operations on
**
** RETURNS:    Nothing.
**
** NOTE:       None.
***********************************************************************************/
static void cmProfUserCfgMwiTmr( CMCCTKACCNT *pCctkAccnt )
{
   CCTKMWITMR mwiTmr = { 0 };
   CFGSIPMWI *pUsrMwi = NULL;
   PROV_CFG_IDX cfgIdx = { 0 };

   if ( !pCctkAccnt )
   {
      return;
   }

   cfgIdx.pcCharIdx = pCctkAccnt->uUid;

   if ( gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, MWIConcept ),
                              &cfgIdx,
                              (void *) &pUsrMwi,
                              CFG_ITEM_GET ) == BOS_STATUS_OK )
   {
      if ( pUsrMwi && pUsrMwi->Act.bCfgStatus )
      {
         mwiTmr.uExpTmr = pUsrMwi->uSubDuration;
         mwiTmr.uRetryTmr = pUsrMwi->uMWISubRetryTimer;

         cctkSetParm ( pCctkAccnt->uNet,
                       eCCTKPARM_EC_MWITMR,
                       (const void *) &mwiTmr );
      }

      gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, MWIConcept ),
                            NULL,
                            (void *) pUsrMwi,
                            CFG_ITEM_DEL );
      pUsrMwi = NULL;
   }
}

/***********************************************************************************
** FUNCTION:   cmProfUserCfgCallXfer
**
** PURPOSE:    Helper function to configure call transfer configs for a user
**             using cctkSetParm() with eCCTKPARM_EC_CALLXFER
**
** PARAMETERS: pCctkAccnt   - [IN] CMCCTKACCNT to perform operations on
**
** RETURNS:    Nothing.
**
** NOTE:       None.
***********************************************************************************/
static void cmProfUserCfgCallXfer( CMCCTKACCNT *pCctkAccnt )
{
   CCTKXFERCFG xferCfg = { 0 };
   CFGSIPCALLXFER *pUsrXfer = NULL;
   PROV_CFG_IDX cfgIdx = { 0 };

   if ( !pCctkAccnt )
   {
      return;
   }

   cfgIdx.pcCharIdx = pCctkAccnt->uUid;

   cctkGetParm ( pCctkAccnt->uNet,
                 eCCTKPARM_EC_CALLXFER,
                 (void *) &xferCfg );

   if ( gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, CallXfrConcept ),
                              &cfgIdx,
                              (void *) &pUsrXfer,
                              CFG_ITEM_GET ) == BOS_STATUS_OK )
   {
      if ( pUsrXfer && pUsrXfer->Act.bCfgStatus )
      {
         xferCfg.tfererCfg.uNotifyWaitTime = pUsrXfer->uNotifyTO;
         xferCfg.tfererCfg.bEndOnNotify = pUsrXfer->bEndOnNotify;
         xferCfg.tfererCfg.bUseOodRefer = (pUsrXfer->bInDialogRefer == BOS_TRUE) ? BOS_FALSE : BOS_TRUE;
      }

      gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, CallXfrConcept ),
                            NULL,
                            (void *) pUsrXfer,
                            CFG_ITEM_DEL );
      pUsrXfer = NULL;
   }

   cctkSetParm ( pCctkAccnt->uNet,
                 eCCTKPARM_EC_CALLXFER,
                 (const void *) &xferCfg );
}

/***********************************************************************************
** FUNCTION:   cmProfUserCfgDlgEvt
**
** PURPOSE:    Helper function to configure dialog event configs for a user
**             using cctkSetParm() with eCCTKPARM_EC_DIAGEVTCFG
**
** PARAMETERS: pCctkAccnt   - [IN] CMCCTKACCNT to perform operations on
**
** RETURNS:    Nothing.
**
** NOTE:       None.
***********************************************************************************/
static void cmProfUserCfgDlgEvt( CMCCTKACCNT *pCctkAccnt )
{
   CCTKDIAGEVTCFG dlgCfg = { 0 };
   CFGSIPBLV *pUsrBlv = NULL;
   CFGSIPAUTOCALL *pUsrACall = NULL;
   PROV_CFG_IDX cfgIdx = { 0 };

   if ( !pCctkAccnt )
   {
      return;
   }

   cfgIdx.pcCharIdx = pCctkAccnt->uUid;

   if ( gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, BLVConcept ),
                              &cfgIdx,
                              (void *) &pUsrBlv,
                              CFG_ITEM_GET ) == BOS_STATUS_OK )
   {
      if ( pUsrBlv &&
           pUsrBlv->Act.bCfgStatus &&
           pUsrBlv->pcOperId )
      {
         dlgCfg.pcSubscriber = pUsrBlv->pcOperId;
         /* Allow at least one subscriber to the dialog event
         ** package, this is for the operator.
         */
         dlgCfg.uSubeeMax = 1;
      }

      gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, BLVConcept ),
                            NULL,
                            (void *) pUsrBlv,
                            CFG_ITEM_DEL );
      pUsrBlv = NULL;
   }

   if ( gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, AutoRecallConcept ),
                              &cfgIdx,
                              (void *) &pUsrACall,
                              CFG_ITEM_GET ) == BOS_STATUS_OK )
   {
      if ( pUsrACall && pUsrACall->Act.bCfgStatus )
      {
         dlgCfg.uSuberMax += pUsrACall->uMaxSubSend;
         dlgCfg.uSubeeMax += pUsrACall->uMaxSubRec;
      }

      gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, AutoRecallConcept ),
                            NULL,
                            (void *) pUsrACall,
                            CFG_ITEM_DEL );
      pUsrACall = NULL;
   }

   if ( gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, AutoCallbackConcept ),
                              &cfgIdx,
                              (void *) &pUsrACall,
                              CFG_ITEM_GET ) == BOS_STATUS_OK )
   {
      if ( pUsrACall && pUsrACall->Act.bCfgStatus )
      {
         dlgCfg.uSuberMax += pUsrACall->uMaxSubSend;
         dlgCfg.uSubeeMax += pUsrACall->uMaxSubRec;
      }

      gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, AutoCallbackConcept ),
                            NULL,
                            (void *) pUsrACall,
                            CFG_ITEM_DEL );
      pUsrACall = NULL;
   }

   cctkSetParm ( pCctkAccnt->uNet,
                 eCCTKPARM_EC_DIAGEVTCFG,
                 (const void *) &dlgCfg );
}

/***********************************************************************************
** FUNCTION:   cmProfUserCfgUap
**
** PURPOSE:    Helper function to configure User-Agent Profile event configs for a user
**             using cctkSetParm() with eCCTKPARM_EC_UAPEVTCFG
**
** PARAMETERS: pCctkAccnt   - [IN] CMCCTKACCNT to perform operations on
**             pDevCfg      - [IN] DevConcept data
**             pPcscfUsr    - [IN] PcscfConcept data
**             bNoSubscribe - [IN] Flag indicating enable subscriptions
**
** RETURNS:    Nothing.
**
** NOTE:       None.
***********************************************************************************/
static void cmProfUserCfgUap( CMCCTKACCNT *pCctkAccnt,
                              CFGPROVDEVICECFG *pDevCfg,
                              CFGSIPPCSCF *pPcscfUsr,
                              BOS_BOOL bNoSubscribe )
{
   /* Setup User-Agent Profile event configuration.
   **
   ** Note on this configuration.  We need to get the information from
   ** the user-agent profile for those features which status is kept
   ** outside of our internal knowledge and for which we need to act
   ** upon accordingly.  There are three features that are in this
   ** category: do-not-disturb, selective-call-forwarding and
   ** call-forwarding-variable.
   **
   ** Each of these features may be managed by a different application
   ** server, which means we may have to be ready to subscribe to up to
   ** three different servers to get the full picture of the feature
   ** status.  To how many application server(s) we will subscribe in the
   ** end will be determined by the configuration, which we are now
   ** analyzing.
   */
   CCTKUAPEVTCFG uapCfg = { 0 };
   CCTKCFREVTCFG cfrCfg = { 0 };
   CFGSIPSCF *pUsrScf = NULL;
   CFGSIPDND *pUsrDnd = NULL;
   CFGSIPCALLFWD *pUsrCfv = NULL;
   CFGSIPUNSOLICITEDNOTIFY *pUsrUnSolNtfy = NULL;
   BOS_BOOL bAUIDExist = BOS_FALSE;
   BOS_BOOL bUapCfvOnly = BOS_FALSE;
   PROV_CFG_IDX cfgIdx = { 0 };

   if ( !pCctkAccnt || !pDevCfg || !pPcscfUsr )
   {
      return;
   }

   cfgIdx.pcCharIdx = pCctkAccnt->uUid;

   /* Check for non-packetcable call forward. */
   if ( pDevCfg->uCctkSigBehaveTx & CCTK_SIGBEHVTX_ADDNETWORKREDIRCTHDR )
   {
      bUapCfvOnly = BOS_TRUE;
   }

   /* Get the default configuration and update as appropriate */
   if ( cctkGetParm ( pCctkAccnt->uNet,
                      eCCTKPARM_EC_UAPEVTCFG,
                      (void *) &uapCfg ) == eCCTKSTATUS_SUCCESS )
   {
      /* configure ua-profile subscription only if bNoSubscribe is not set */
      if ( !bNoSubscribe )
      {
         if ( bUapCfvOnly )
         {
            CMGRLOG_INFO (( "pCctkAccnt->uNet(%X), %s uses non-pktc ua-profile",
                            pCctkAccnt->uNet, (char *)pCctkAccnt->uUid ));
         }
         else
         {
            if ( gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, DNDConcept ),
                                       &cfgIdx,
                                       (void *) &pUsrDnd,
                                       CFG_ITEM_GET ) == BOS_STATUS_OK )
            {
               if ( pUsrDnd &&
                    pUsrDnd->Act.bCfgStatus &&
                    pUsrDnd->pcAUID &&
                    strlen( (const char *)pUsrDnd->pcAUID ) )
               {
                  uapCfg.pcProfile[ uapCfg.uNum ] = pUsrDnd->pcAUID;
                  uapCfg.uNum++;
               }
            }

            if ( gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, SCFConcept ),
                                       &cfgIdx,
                                       (void *) &pUsrScf,
                                       CFG_ITEM_GET ) == BOS_STATUS_OK )
            {
               if ( pUsrScf &&
                    pUsrScf->Act.bCfgStatus &&
                    pUsrScf->pcAUID &&
                    strlen( (const char *)pUsrScf->pcAUID ) )
               {
                  /* Only add this configuration if we have not set any yet or
                  ** if it is different value than the one we may have already
                  ** setup.
                  */
                  bAUIDExist = BOS_FALSE;
                  for ( BOS_UINT32 uIx = 0 ; uIx < uapCfg.uNum ; uIx++ )
                  {
                     if ( uapCfg.pcProfile[ uIx ] &&
                          !strCmpNoCase( (const char *)uapCfg.pcProfile[ uIx ],
                                         (const char *)pUsrScf->pcAUID ) )
                     {
                        bAUIDExist = BOS_TRUE;
                     }
                  }

                  if ( !uapCfg.uNum || !bAUIDExist )
                  {
                     uapCfg.pcProfile[ uapCfg.uNum ] = pUsrScf->pcAUID;
                     uapCfg.uNum++;
                  }
               }
            }
         } /* end of bUapCfvOnly */

         if ( gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, CallFwdConcept ),
                                    &cfgIdx,
                                    (void *) &pUsrCfv,
                                    CFG_ITEM_GET ) == BOS_STATUS_OK )
         {
            if ( pUsrCfv &&
                 pUsrCfv->Act.bCfgStatus )
            {
               if ( bUapCfvOnly )
               {
                  uapCfg.uNum++;
                  uapCfg.bBasic = BOS_TRUE;

                  /* update the CFR configuration as appropriate */
                  cfrCfg.bCfrEvtSupport = BOS_TRUE;
                  cctkSetParm ( pCctkAccnt->uNet,
                                eCCTKPARM_EC_CFREVTCFG,
                                (const void *) &cfrCfg );
               }
               else if ( pUsrCfv->pcAUID &&
                         strlen( (const char *)pUsrCfv->pcAUID ) )
               {
                  /* Only add this configuration if we have not set any yet or
                  ** if it is different value than the one we may have already
                  ** setup.
                  */
                  bAUIDExist = BOS_FALSE;
                  for ( BOS_UINT32 uIx = 0 ; uIx < uapCfg.uNum ; uIx++ )
                  {
                     if ( uapCfg.pcProfile[ uIx ] &&
                          !strCmpNoCase( (const char *)uapCfg.pcProfile[ uIx ],
                                         (const char *)pUsrCfv->pcAUID ) )
                     {
                        bAUIDExist = BOS_TRUE;
                     }
                  }

                  if ( !uapCfg.uNum || !bAUIDExist )
                  {
                     uapCfg.pcProfile[ uapCfg.uNum ] = pUsrCfv->pcAUID;
                     uapCfg.uNum++;
                  }
               } /* end of bUapCfvOnly */

               /* Set the subscription expiry timer */
               uapCfg.uSubExpTmr = pUsrCfv->uSubDuration;
            }
         }
      }  /* end of !bNoSubscribe */

      /* Set up unsolicited UA-Profile Notify configuration */
      if ( gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, UnsolicitedUAProfileConcept ),
                                 &cfgIdx,
                                 (void *) &pUsrUnSolNtfy,
                                 CFG_ITEM_GET ) == BOS_STATUS_OK )
      {
         /* Enable support for unsolicited ua-profile notifications.
         */
         if ( pUsrUnSolNtfy && pUsrUnSolNtfy->Act.bCfgStatus )
         {
            uapCfg.bUnsolNtfy = BOS_TRUE;
         }
         /* Disable support for unsolicited ua-profile notifications.
         */
         else
         {
            uapCfg.bUnsolNtfy = BOS_FALSE;
         }

         gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, UnsolicitedUAProfileConcept ),
                               NULL,
                               (void *) pUsrUnSolNtfy,
                               CFG_ITEM_DEL );
         pUsrUnSolNtfy = NULL;
      }

      /* Get 'application/simservs+xml' content-type support */
      if ( pPcscfUsr->bSimServsXml )
      {
         uapCfg.bSimServsXml = BOS_TRUE;
      }
      else
      {
         uapCfg.bSimServsXml = BOS_FALSE;
      }

      CMGRLOG_DEBUG (( "eCCTKPARM_EC_UAPEVTCFG(%X): uapCfg.uNum(%u)",
                       pCctkAccnt->uNet, uapCfg.uNum ));

      cctkSetParm ( pCctkAccnt->uNet,
                    eCCTKPARM_EC_UAPEVTCFG,
                    (const void *) &uapCfg );

      /* Clean up configuration.
      */
      if ( pUsrDnd )
      {
         gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, DNDConcept ),
                               NULL,
                               (void *) pUsrDnd,
                               CFG_ITEM_DEL );
         pUsrDnd = NULL;
      }

      if ( pUsrScf )
      {
         gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, SCFConcept ),
                               NULL,
                               (void *) pUsrScf,
                               CFG_ITEM_DEL );
         pUsrScf = NULL;
      }

      if ( pUsrCfv )
      {
         gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, CallFwdConcept ),
                               NULL,
                               (void *) pUsrCfv,
                               CFG_ITEM_DEL );
         pUsrCfv = NULL;
      }
   }
}

/***********************************************************************************
** FUNCTION:   cmProfUserCfgUsrBrCfg
**
** PURPOSE:    Helper function to configure backup-recovery configs for a user
**             using cctkSetParm() with eCCTKPARM_EC_USRBRCFG
**
** PARAMETERS: pCctkAccnt   - [IN] CMCCTKACCNT to perform operations on
**             pUsr         - [IN] CFGSIPUSERCFG to get data from
**             pDevCfg      - [IN] DevConcept to get data from
**             pPcscfUsr    - [IN] PCSCFConcept data
**
** RETURNS:    Nothing.
**
** NOTE:       None.
***********************************************************************************/
static void cmProfUserCfgUsrBrCfg( CMCCTKACCNT *pCctkAccnt,
                                   CFGSIPUSERCFG *pUsr,
                                   CFGPROVDEVICECFG *pDevCfg,
                                   CFGSIPPCSCF *pPcscfUsr )
{
   CCTKUSRBRCFG usrBrCfg = { 0 };

   if ( !pCctkAccnt )
   {
      return;
   }

   if ( cctkGetParm ( pCctkAccnt->uNet,
                      eCCTKPARM_EC_USRBRCFG,
                      (void *) &usrBrCfg ) == eCCTKSTATUS_SUCCESS )
   {
      /* Update backup and recovery timer value as apporpriate.
      */
      if ( pUsr )
      {
         usrBrCfg.uBackoffMinTmr = pUsr->uRegRetryTimerMin / CMGR_MSEC_2_SEC_DIVIDER;
         usrBrCfg.uBackoffMaxTmr = pUsr->uRegRetryTimerMax / CMGR_MSEC_2_SEC_DIVIDER;
      }

      /* Update 403 and 503 handling flags. */
      if ( pDevCfg )
      {
         usrBrCfg.bInitRegOn403 = pDevCfg->bInitRegOn403;
         usrBrCfg.bFailoverOn503 = pDevCfg->bFailoverOn503;
      }

      /* Update BrCfg flags as appropriate.
      ** bFailover is used to control the failover feature in cctk.
      */
      if ( pPcscfUsr )
      {
         usrBrCfg.uBackToPrimMinTmr = pPcscfUsr->uPrimaryRecoveryTimerMin;
         usrBrCfg.uBackToPrimMaxTmr = pPcscfUsr->uPrimaryRecoveryTimerMax;
         usrBrCfg.bSipOptions = pPcscfUsr->bSipOptions;

         if ( !pPcscfUsr->bBackupRecovery )
         {
            usrBrCfg.bEnableInbdReg = BOS_FALSE;
         }
         /* If failover is enabled and is in external IP-list mode
         ** build the target list from the outbound proxy list.
         */
         else if ( pPcscfUsr->uBrSvcMode == eCCTKBRSVCMODE_EXTLIST )
         {
            BOS_IP_ADDRESS obIpAddr;

            memset( &usrBrCfg.extList, 0, sizeof( CCTKIPPORTLST ) );

            for ( BOS_UINT32 uIx = 0; uIx < pPcscfUsr->obProxyLst.uNum; uIx++ )
            {
               /* If there is a outbound proxy ip-address configured
               ** then it can be added to the external list.
               */
               if ( ( pPcscfUsr->obProxyLst.obProxy[uIx].pcAddr &&
                        strlen( (char*)pPcscfUsr->obProxyLst.obProxy[uIx].pcAddr ) ) &&
                    ( bosIpAddrCreateFromStr(
                        (char*)pPcscfUsr->obProxyLst.obProxy[uIx].pcAddr, &obIpAddr ) == BOS_STATUS_OK ) &&
                    ( !bosIpAddrIsZero(&obIpAddr) ) )
               {
                  usrBrCfg.extList.ipport[usrBrCfg.extList.uNum].addr = obIpAddr;
                  usrBrCfg.extList.ipport[usrBrCfg.extList.uNum].uPort =
                                          pPcscfUsr->obProxyLst.obProxy[uIx].uPort;
                  usrBrCfg.extList.uNum++;
               }
               else
               {
                  CMGRLOG_ERROR (( "Failed to configure recovery ip list!" ));
               }

               if ( usrBrCfg.extList.uNum == CCTKCFG_MAX_ADDRLST )
               {
                  /* Backup and recovery external list is full.
                  */
                  break;
               }
            }
         }

         /* Add primary and secondary configs.
         ** In IMS mode, SIP Domain is SIP Proxy and SIP Registrar.
         */
         for ( BOS_UINT32 i = 0; i < CCTKCFG_MAX_ADDRLST; i++ )
         {
            if ( pPcscfUsr->domainLst.sipDomain[i].pcAddr &&
                 strlen( (char*)pPcscfUsr->domainLst.sipDomain[i].pcAddr ) )
            {
               usrBrCfg.domainLst[i].pcAddr =
                     pPcscfUsr->domainLst.sipDomain[i].pcAddr;
            }
            if ( pPcscfUsr->proxyLst.sipProxy[i].pcAddr &&
                 strlen( (char*)pPcscfUsr->proxyLst.sipProxy[i].pcAddr ) )
            {
               usrBrCfg.proxyLst[i].pcAddr =
                     pPcscfUsr->proxyLst.sipProxy[i].pcAddr;
               usrBrCfg.proxyLst[i].uPort =
                     (BOS_UINT16) pPcscfUsr->proxyLst.sipProxy[i].uPort;
            }
            if ( pPcscfUsr->registrarLst.sipRegistrar[i].pcAddr &&
                 strlen( (char*)pPcscfUsr->registrarLst.sipRegistrar[i].pcAddr ) )
            {
               usrBrCfg.registrarLst[i].pcAddr =
                     pPcscfUsr->registrarLst.sipRegistrar[i].pcAddr;
               usrBrCfg.registrarLst[i].uPort =
                     (BOS_UINT16) pPcscfUsr->registrarLst.sipRegistrar[i].uPort;
            }
         }
      }

      cctkSetParm ( pCctkAccnt->uNet,
                    eCCTKPARM_EC_USRBRCFG,
                    (const void *) &usrBrCfg );
   }
}

/***********************************************************************************
** FUNCTION:   cmProfUserCfgSesTmr
**
** PURPOSE:    Helper function to configure session timer configs for a user
**             using cctkSetParm() with eCCTKPARM_EC_SESTMR
**
** PARAMETERS: pCctkAccnt   - [IN] CMCCTKACCNT to perform operations on
**             pDevCfg      - [IN] DevConcept to get data from
** RETURNS:    Nothing.
**
** NOTE:       None.
***********************************************************************************/
static void cmProfUserCfgSesTmr( CMCCTKACCNT *pCctkAccnt, CFGPROVDEVICECFG *pDevCfg )
{
   CCTKSESTMR usrSesTmrCfg = { 0 };

   if ( !pCctkAccnt || !pDevCfg )
   {
      return;
   }

   if ( cctkGetParm ( pCctkAccnt->uNet,
                      eCCTKPARM_EC_SESTMR,
                     (void *) &usrSesTmrCfg ) == eCCTKSTATUS_SUCCESS )
   {
      usrSesTmrCfg.uTmr = pDevCfg->uSessionExpiry;
      usrSesTmrCfg.uMinSe = pDevCfg->uSessionMinimum;

      cctkSetParm ( pCctkAccnt->uNet,
                    eCCTKPARM_EC_SESTMR,
                    (const void *) &usrSesTmrCfg );
   }
}

/***********************************************************************************
** FUNCTION:   cmProfUserCfgContactHdr
**
** PURPOSE:    Helper function to configure custom contact header configs for a user
**             using cctkSetParm() with eCCTKPARM_EC_USRCONTACT
**
** PARAMETERS: pCctkAccnt   - [IN] CMCCTKACCNT to perform operations on
**
** RETURNS:    Nothing.
**
** NOTE:       None.
***********************************************************************************/
static void cmProfUserCfgContactHdr( CMCCTKACCNT *pCctkAccnt )
{
   CCTKCONTACT contactCfg = { 0 };
   CFGSIPCONTACT *pUsrContactHdr = NULL;
   PROV_CFG_IDX cfgIdx = { 0 };

   if ( !pCctkAccnt )
   {
      return;
   }

   cfgIdx.pcCharIdx = pCctkAccnt->uUid;

   if( gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, ContactHdrConcept ),
                            &cfgIdx,
                            (void *) &pUsrContactHdr,
                            CFG_ITEM_GET ) == BOS_STATUS_OK )
   {
      /* Only override contact header if valid data is read. */
      if ( pUsrContactHdr->pcAddr &&
           strlen( (char*)pUsrContactHdr->pcAddr ) > 0 )
      {
         contactCfg.hdrOverride.pcAddr = pUsrContactHdr->pcAddr;
      }
      // contactCfg.hdrOverride.pcHdrParm is not used
      if ( pUsrContactHdr->pcUsrParm &&
           strlen( (char*)pUsrContactHdr->pcUsrParm ) > 0 )
      {
         contactCfg.pcUsrParm = pUsrContactHdr->pcUsrParm;
      }

      cctkSetParm ( pCctkAccnt->uNet,
                    eCCTKPARM_EC_USRCONTACT,
                    (const void *) &contactCfg );

      gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, ContactHdrConcept ),
                            NULL,
                            (void *) pUsrContactHdr,
                            CFG_ITEM_DEL );
      pUsrContactHdr = NULL;
   }
}

/***********************************************************************************
** FUNCTION:   cmProfUserCfgDmCfg
**
** PURPOSE:    Helper function to compile a digit map for a user
**             using cmDmCompile API with data from DigitMapConcept
**
** PARAMETERS: pCctkAccnt   - [IN] CMCCTKACCNT to perform operations on
**
** RETURNS:    Nothing.
**
** NOTE:       None.
***********************************************************************************/
static void cmProfUserCfgDmCfg( CMCCTKACCNT *pCctkAccnt )
{
   CFGSIPDIGITMAP *pUsrDigMap = NULL;
   CMDMSTATUS dmStatus = eCMDM_ERROR;
   PROV_CFG_IDX cfgIdx = { 0 };

   if ( !pCctkAccnt )
   {
      return;
   }

   cfgIdx.pcCharIdx = pCctkAccnt->uUid;

   if ( gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, DigitMapConcept ),
                              &cfgIdx,
                              (void *) &pUsrDigMap,
                              CFG_ITEM_GET ) == BOS_STATUS_OK )
   {
      dmStatus = cmDmCompile ( pCctkAccnt->uNet,
                               pUsrDigMap->pABNF,
                               (CMDMDIGITMAP *) pCctkAccnt->pDmDigMap,
                               CMDM_MAP_BUFFER_SIZE );
      if ( dmStatus != eCMDM_SUCCESS )
      {
         CMGRLOG_ERROR (( "uUid %s - digit map compile error, dmStatus = %d",
                          pCctkAccnt->uUid,
                          dmStatus ));
      }

      gCmCfgCb.cmgrProvCb ( CFGITEM( SIP, DigitMapConcept ),
                            NULL,
                            (void *) pUsrDigMap,
                            CFG_ITEM_DEL );
      pUsrDigMap = NULL;
   }
   else
   {
      CMGRLOG_ERROR (( "uUid %s - failed to get digit map!",
                       pCctkAccnt->uUid ));
   }

   CMGRLOG_INFO ((
        "uUid %s - cctkUsrHdl 0x%X, net 0x%X, dm %d",
        pCctkAccnt->uUid,
        pCctkAccnt->uHdl,
        pCctkAccnt->uNet,
        dmStatus ));
}
