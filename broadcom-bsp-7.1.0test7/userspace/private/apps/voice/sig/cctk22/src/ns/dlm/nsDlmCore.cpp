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
**      This file implements the core functionality of the DNS Lookup Manipulation
**      module.
**
***********************************************************************************/


/* ---- Include Files ----------------------------------------------------------- */
#include <cctkInc.h>
#include <nsDlm.h>
#include <nsBr.h>
#include <ceMain.h>

/* ---- Public Variables -------------------------------------------------------- */

/* ---- Private Constants and Types --------------------------------------------- */

/* ---- Private Variables ------------------------------------------------------- */
MXD_GNS::mxt_PFNServerLocationListModifier NsDlm::mpfnLocLstCb = NULL;
NsBr * NsDlm::mpNsBr = NULL;

/* ---- Private Maps------------------------------------------------------------- */

/* ---- Private Function Prototypes --------------------------------------------- */

/* ---- Functions --------------------------------------------------------------- */

/***********************************************************************************
**  FUNCTION:   NsDlm::NsDlm
**
**  PURPOSE:    Class constructor.
**
**  PARAMETERS:
**              pNsBr - pointer to the associated 'backup and recovery' module.
**
**
**  RETURNS:    Nothing
**
**  NOTES:
***********************************************************************************/
NsDlm::NsDlm( NsBr *pNsBr )
{
   mpNsBr = pNsBr;
}


/***********************************************************************************
**  FUNCTION:   NsDlm::~NsDlm
**
**  PURPOSE:    Class Destructor.
**
**  PARAMETERS:
**              None
**
**
**  RETURNS:    Nothing
**
**  NOTES:
***********************************************************************************/
NsDlm::~NsDlm()
{
}


/***********************************************************************************
**  FUNCTION:   NsDlm::nsDlmAttach
**
**  PURPOSE:    Attach the DNS Lookup Manipulation callback for this resource.
**
**  PARAMETERS:
**              uGuid - the GUID for this resource.
**              pContext - the SCE context associated with this resource, this
**                         is the context which is used to attach the service.
**
**
**  RETURNS:    BOS_TRUE if success, BOS_FALSE otherwise.
**
**  NOTES:
***********************************************************************************/
BOS_BOOL NsDlm::nsDlmAttach( BOS_UINT32 uGuid,
                             void *pContext )
{
   BOS_BOOL bRet = BOS_FALSE;

   if ( ( uGuid != guCeInvalidGuid ) &&
        ( pContext != NULL ) )
   {
      MXD_GNS::ISipContext* pSipContext =
         reinterpret_cast<MXD_GNS::ISipContext *> ( pContext );

      MXD_GNS::ISipServerLocationSvc* pServerLocation = NULL;

      pSipContext->QueryIf( MXD_GNS::IID_ISipServerLocationSvc,
                            reinterpret_cast<void**> ( &pServerLocation ) );

      if ( pServerLocation != NULL )
      {
         MXD_GNS::mxt_PFNServerLocationListModifier pfn = NULL;
         mxt_opaque opq;

         pServerLocation->SetServerLocationListModifier(
                                          NsDlm::nsDlmCb,
                                          reinterpret_cast<mxt_opaque> ( uGuid ),
                                          pfn,
                                          opq );

         /* If a callback was already set for this service, save it such that we
         ** can invoke it when appropriate.
         **
         ** Make sure it is not our own callback (do not invoke the same service
         ** twice).
         */
         if ( pfn != NsDlm::nsDlmCb )
         {
            /* There is currently one other service in the SCE core that would
            ** use this callback functionality, that is the black-list service.
            ** The callback would always be the same.
            */
            mpfnLocLstCb = pfn;

#if CCTKCFG_PROXY_FAILOVER
            /* Save the mapping of our 'opaque' to the other service opaque.
            */
            mpNsBr->nsBrSetOpq ( uGuid,
                                 opq );
#endif
         }

         pServerLocation->ReleaseIfRef();
         pServerLocation = NULL;

         /* Success
         */
         bRet = BOS_TRUE;
      }
   }

   CCTK_TRACED3( "NsDlm::nsDlmAttach - 0x%lX, %p - %s",
                 uGuid, pContext, bRet ? "Success" : "Fail" );

   return bRet;
}


/***********************************************************************************
**  FUNCTION:   NsDlm::nsDlmCb
**
**  PURPOSE:    Callback invoked from the SCE layer when the DNS Lookup
**              Manipulation service was installed for this resource (the
**              resource identifier is passed in as 'opaque' information).
**
**              The callback interacts with the Backup and REcovery module to
**              determine what sort of manipulation is necessary on the records
**              information.  Following such interaction, the records are updated
**              to reflect the intention.
**
**  PARAMETERS:
**              rFqdn - the FQDN that this callback is being invoked for.
**              rlstNaptrRecord - the set of resolved records which correspond to
**                                the DNS resolution of the 'rFqdn' information.
**              opq - the opaque information set when the callback is attached to
**                    the service.  In our implementation, this is the GUID of the
**                    resource for which this callback is invoked.
**
**
**  RETURNS:    Nothing - however the rlstNaptrRecord may be changed accordingly.
**
**  NOTES:      The execution of this callback must be within the callback context
**              there can be no context switch happening at this time.
***********************************************************************************/
void NsDlm::nsDlmCb( const MXD_GNS::CHostPort& rFqdn,
                     MXD_GNS::CList<MXD_GNS::SNaptrRecord> &rlstNaptrRecord,
                     mxt_opaque opq )
{
   BOS_UINT32 uResGuid = guCeInvalidGuid;
   BOS_UINT32 uNaptrCurIx;
   BOS_UINT32 uSrvCurIx;
   BOS_UINT32 uSocketCurIx;
   BOS_UINT8 uAddress[ CCTK_STR_LEN ];
   BOS_UINT32 uCapacity = CCTK_STR_LEN;
   BOS_BOOL bSkipCb = BOS_FALSE;   

#if !CCTKCFG_PROXY_FAILOVER
   MX_REMOVE_UNUSED_FUNCTION_PARAM_WARNING( rlstNaptrRecord );
   MX_REMOVE_UNUSED_FUNCTION_PARAM_WARNING( rFqdn );
#endif

   /* Properly associate the opaque with the proper user GUID for this
   ** resource.
   */
   uResGuid = ceGetUsrGuid( reinterpret_cast<BOS_UINTP> ( opq ) );

   /* Retrieve the backup and recovery block for the user and check
   ** if we should skip the callback modifier that was overriden
   */
   if ( uResGuid != guCeInvalidGuid )
   {
      BOS_UINT32 uTotalTargets = 0;

#if CCTKCFG_PROXY_FAILOVER
      NSBRBLK *pBrBlk = mpNsBr->nsBrGetBlk ( uResGuid );
      BOS_BOOL bPrefPrimFound = BOS_FALSE;
      CCTKTARGETINFO targetInfo = { 0 };
      CeResBase *pRes = NULL;
      BOS_UINT32 opqGuid = reinterpret_cast<BOS_UINTP>( opq );

      CeMain::locateRes( opqGuid, pRes );

      if ( pBrBlk == NULL )
      {
         CCTK_TRACEI1( "nsDlmCb - no backup-recovery info for 0x%X",
                       uResGuid);
         if ( !UTIL_BMP_IS_ENABLED_ALL( CFG_SYS->xtl.net.prot.gen.uInterop,
                                        CCTK_INTEROP_ALWYS_TRGT_UPDT_EVT )
            )
         {
            /* Only stop processing if flag is not set */
            return;
         }
      }
#endif
      
      CCTK_TRACED3( "nsDlmCb - %d NAPTR record(s) for '%s', user 0x%lX",
                    rlstNaptrRecord.GetSize(),
                    rFqdn.GetHost().CStr(),
                    uResGuid);
      for ( uNaptrCurIx = 0 ;
            uNaptrCurIx < rlstNaptrRecord.GetSize() ;
            uNaptrCurIx++ )
      {
         MXD_GNS::CList<MXD_GNS::SSrvRecord>& rlstSrv =
                        rlstNaptrRecord[ uNaptrCurIx ].lstSrvRecord;
         CCTK_TRACED3( "nsDlmCb - %d SRV record(s) for NAPTR-%d on 0x%lX",
                       rlstSrv.GetSize(),
                       uNaptrCurIx,
                       uResGuid );
         for ( uSrvCurIx = 0 ;
               uSrvCurIx < rlstSrv.GetSize() ;
               uSrvCurIx++ )
         {
            MXD_GNS::CList<MXD_GNS::CSocketAddr>& rlstAddress =
                                          rlstSrv[ uSrvCurIx ].lstSocketAddr;
            CCTK_TRACED4( "nsDlmCb - %d A record(s) for NAPTR-%d/SRV-%d on 0x%lX",
                          rlstAddress.GetSize(),
                          uNaptrCurIx,
                          uSrvCurIx,
                          uResGuid);
            for ( uSocketCurIx = 0 ;
                  uSocketCurIx < rlstAddress.GetSize() ;
                  uSocketCurIx++ )
            {
               MXD_GNS::CSocketAddr& rCurrentSocket =
                                          rlstAddress[ uSocketCurIx ];

               /* If we have more A-records than we can store, limit to NsBr size. */
               if ( uTotalTargets >= CCTKCFG_MAX_BACKUP_RECOVERY_ITEMS )
               {
                  CCTK_TRACED4( "nsDlmCb - uTotalTargets=%u >= CCTKCFG_MAX_BACKUP_RECOVERY_ITEMS=%u, erase (%u,%u)",
                                uTotalTargets,
                                CCTKCFG_MAX_BACKUP_RECOVERY_ITEMS,
                                uSocketCurIx,
                                rlstAddress.GetSize() - uSocketCurIx );
                  rlstAddress.Erase( uSocketCurIx, rlstAddress.GetSize() - uSocketCurIx );
                  break;
               }

               /* If a valid port is not set, set it now */
               if ( rCurrentSocket.GetPort() == 0 )
               {
                  rCurrentSocket.SetPort( rlstSrv[ uSrvCurIx ].uPort );
               }
               rCurrentSocket.GetAddress( static_cast<unsigned int> (uCapacity),
                                          reinterpret_cast<char *> (uAddress) );
               CCTK_TRACED3( "nsDlmCb - target %s:%d for 0x%lX",
                             reinterpret_cast<const char *> (uAddress),
                             static_cast<uint16_t> (rCurrentSocket.GetPort()),
                             uResGuid);
#if CCTKCFG_PROXY_FAILOVER
               if ( pBrBlk )
               {
                  /* If this is the very first address in the list, then it's the most preferred
                  ** target (taking into account priority and weight). Save this target info
                  ** as the new preferred primary for the user's backup and recovery block.
                  ** However, only save preferred primary if the resource type is USR (for
                  ** (registration), not anything else.  Otherwise, it was observed that for
                  ** outgoing calls and failover scenarios, the wrong preferred primary is set
                  ** in certain situations.  This caused incorrect behavior for "back to primary"
                  ** scenarios.
                  */
                  if ( !bPrefPrimFound
                       && ( uSocketCurIx == 0 )
                       && ( pRes && pRes->resourceGender() == CeResBase::eCERESTYPE_USR )
                     )
                  {
                     bPrefPrimFound = BOS_TRUE;
                     /* Clean up any prior preferred primary knowledge and copy over
                      ** the latest.
                      */
                     pBrBlk->prefPrimSockAddr.Reset();
                     pBrBlk->prefPrimSockAddr = rCurrentSocket;
                  }
               }
               else
               {
                  /* Can only get here if the CCTK_INTEROP_ALWYS_TRGT_UPDT_EVT flag is enabled
                   * and failover is not enabled.  Therefore, we need to build the targetInfo
                   * structure here. */
                  if ( targetInfo.uNumTargets < CCTKCFG_MAX_BACKUP_RECOVERY_ITEMS )
                  {
                     int idx = targetInfo.uNumTargets;
                     bosIpAddrCreateFromStr( reinterpret_cast< const char* >( uAddress ),
                                             &targetInfo.targetipAddr[idx] );
                     targetInfo.uTargetPort[idx] = rCurrentSocket.GetPort();
                     targetInfo.uNumTargets++;
                  }
               }
#endif
               uTotalTargets++;
            }
         }
      }
   
      
#if CCTKCFG_PROXY_FAILOVER
      if ( pBrBlk )
      {
         /* Don't run the resolved records through any of the M5T services
         ** if the backup and recovery block doesn't have any prior info
         ** for this user - no need to filter records for this user if
         ** this is the first attempt.
         */
         if (pBrBlk->uItemCnt == 0)
         {
            bSkipCb = BOS_TRUE;
            CCTK_TRACED1( "nsDlmCb - no items, skip callback for 0x%lX",
                          uResGuid);
         }
      }
      else
      {
         /* Can only get here if the CCTK_INTEROP_ALWYS_TRGT_UPDT_EVT flag is enabled
          * and failover is not enabled.  Therefore, we need to send the TARGET_UPDATE
          * event here. */
          tkmEvent( uResGuid,
                    guCeInvalidGuid,
                    eCCTKEVT_TARGETS_UPDATE,
                    reinterpret_cast<void *> ( &targetInfo ) );
      }
#else
      bSkipCb = BOS_TRUE;
#endif
   }
   
   /* First step is to apply the callback modifier that may have been
   ** installed by another service that this callback has overriden.
   */
   if ( !bSkipCb &&
           mpfnLocLstCb != NULL)
   {
#if CCTKCFG_PROXY_FAILOVER
      mxt_opaque cbOpq;

      if ( mpNsBr->nsBrGetOpq ( reinterpret_cast<unsigned long> ( opq ),
                                cbOpq ) )
      {
         mpfnLocLstCb ( rFqdn,
                        rlstNaptrRecord,
                        cbOpq );
      }
#endif
   }

   /* Second step is to check from the backup and recovery module which
   ** target should be enforced for this callback.
   **
   */
   if ( uResGuid != guCeInvalidGuid )
   {
#if CCTKCFG_PROXY_FAILOVER
      mpNsBr->nsBrSelectDest( uResGuid,
                              reinterpret_cast<unsigned long> ( opq ),
                              rFqdn,
                              rlstNaptrRecord );
#endif
   }
}
