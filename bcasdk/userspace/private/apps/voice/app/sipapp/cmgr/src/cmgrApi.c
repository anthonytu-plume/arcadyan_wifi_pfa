/**********************************************************************************
** <:copyright-BRCM:2013:proprietary:sip
** 
**    Copyright (c) 2013 Broadcom 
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
**      This file implements the Call Manager API.
**
***********************************************************************************/


/* ---- Include Files ----------------------------------------------------------- */
#include <cmInc.h>


/* ---- Public Variables -------------------------------------------------------- */

/* ---- Private Constants and Types --------------------------------------------- */

/* ---- Private Variables ------------------------------------------------------- */
BOS_BOOL gbShutDown = BOS_TRUE;


/* ---- Private Function Prototypes --------------------------------------------- */

/* ---- Functions --------------------------------------------------------------- */

/***********************************************************************************
** FUNCTION:   cmgrInit
**
** PURPOSE:    Init the Call Manager stack.
**
** PARAMETERS: statusCb - the status callback function to be registered, this
**                        callback cannot be NULL or Call Manager will
**                        not proceed initialization.  This callback will be
**                        invoked with the resulting information..
**
** RETURNS:    None.
**
** NOTE:       This starts up the Call Manager processing task and event queue.
**             Result of this action will be invoked on the status callback
**             registered interface.
**
***********************************************************************************/
void cmgrInit( CMGRSTATUSCB statusCb )
{
   CMGRLOG_INFO (( "Entry" ));

   /* Internal validity test - Begin */

   /* Ensure CMFSMSTATE and cmMapCmState are complete. */
   BOS_SINT32 sFsmStateSize =
      ( eCMST_MAX - eCMST_BEGIN );
   assert( sFsmStateSize == cmMapCmState_size - 1 );

   /* Ensure CMFSMEVT and cmMapCmEvent are complete. */
   BOS_SINT32 sEvtSize =
      1 + /* for eCMEVT_INVALID */
      ( eCMEVT_CCTK_END - eCMEVT_CCTK_START - 1 ) +
#if CMGRCFG_MULTILINE
      ( eCMEVT_CCTK_ACCNT_END - eCMEVT_CCTK_ACCNT_START - 1 ) +
#endif
      ( eCMEVT_CCTK_PROC_END - eCMEVT_CCTK_PROC_START - 1 ) +
      ( eCMEVT_PHY_END - eCMEVT_PHY_START - 1 ) +
      ( eCMEVT_TMR_END - eCMEVT_TMR_START - 1 );
   assert( sEvtSize == cmMapCmEvent_size - 1 );

   /* Ensure CMGRCMD and cmMapCmCmd are complete. */
   BOS_SINT32 sCmdSize =
      ( eCMCMD_MAX - eCMCMD_BEGIN );
   assert( sCmdSize == cmMapCmCmd_size - 1 );

   /* Internal validity test - End */

   /* Validate that all the mandatory callbacks are properly set.
   */
   BOS_ASSERT ( statusCb != NULL );
   gCmStatusCb = statusCb;

   gbShutDown = BOS_FALSE;

   /* Launch the Call Manager.
   */
   cmMainInit();
}

/***********************************************************************************
** FUNCTION:   cmgrDeinit
**
** PURPOSE:    Shuts down the Call Manager stack.
**
** PARAMETERS: maxTimeout - Max time to wait before forcing deinit (msec)
**
** RETURNS:    None.
**
** NOTE:       This closes the Call Manager processing task and event queue.
**             Result of this action will be invoked on the status callback
**             registered interface.
**
***********************************************************************************/
void cmgrDeinit( BOS_UINT32 maxTimeout )
{
   CMGRLOG_INFO (( "gbShutDown(%d)", gbShutDown ));

   /* if no shutdown has been queued, queue one now. At this point we don't
    * know if the cmgr init and startup was completed so we need to clean up
    * and shutdown completely.
    * */
   if ( !gbShutDown )
   {
      CMEVT       evt;
      BOS_TIME_MS timeout = 0;      

      gbShutDown = BOS_TRUE;

      /* Post the shutdown event.
      */
      memset ( &evt, 0, sizeof(CMEVT) );
      evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCMCMD_SHUTDOWN);

      cmPostShutdownEvt( &evt );

      /* wait for the CM state to change, then deinit */
      /* CMGR MUST notify me with statusCB */
      while ( ! ( ( cmGetState( CMGR_INVALID_HANDLE ) == eCMGRSTATUS_SHUTDOWN_COMPLETE  ) &&
                  ( cmGetState( CMGR_INVALID_HANDLE ) == eCMGRSTATUS_SHUTDOWN_FAILURE ) ) )
      {
         bosSleep(20);  
         timeout += 20;
         if ( timeout > maxTimeout )
         {
            CMGRLOG_ERROR (( "shutdown did not complete after "
                             "%d ms, deiniting anyways.", maxTimeout ));
            cmMainDeinit();
            break;
         }
         else
         {
            if ( ( cmGetState( CMGR_INVALID_HANDLE ) == eCMGRSTATUS_SHUTDOWN_COMPLETE ) ||
                 ( cmGetState( CMGR_INVALID_HANDLE ) == eCMGRSTATUS_SHUTDOWN_FAILURE ) )
            {
               cmMainDeinit();
               break;
            }
         }
      }
   }
   else
   {
      cmMainDeinit();
   }
}

/***********************************************************************************
** FUNCTION:   cmgrStartup
**
** PURPOSE:    Startups the Call Manager processing.
**
** PARAMETERS: statusCb - the status callback function to be registered, this
**                        callback cannot be NULL or Call Manager will
**                        not proceed to startup.  This callback will be
**                        invoked with the resulting information.
**             pCfg     - pointer to the configuration block containing in
**                        particular the necessary external callbacks that
**                        the Call Manager will use during its process.
**
** RETURNS:    None.
**
** NOTE:       Invoking this function will do the following:
**
**                 [I]  - Register all the necessary callbacks.
**                [II]  - Setup the Call Manager with all third
**                        party modules and setup those modules as
**                        necessary.
**               [III]  - Create and launch the Call Manager
**                        execution thread.
**                [IV]  - Signal to the application the readiness
**                        of the Call Manager to accept further
**                        commands and actions.
**
***********************************************************************************/
void cmgrStartup ( CMGRSTATUSCB statusCb, CMGRCFGBLK *pCfg )
{
   CMEVT evt;

   CMGRLOG_INFO (( "Entry" ));

   /* Validate that all the mandatory callbacks are properly set.
   */
   BOS_ASSERT ( statusCb != NULL );
   BOS_ASSERT ( pCfg != NULL );
   BOS_ASSERT ( pCfg->cmgrEptCtlCb != NULL );
   BOS_ASSERT ( pCfg->cmgrProvCb != NULL );
   BOS_ASSERT ( pCfg->cmgrSesCtlCb != NULL );

   gCmStatusCb = statusCb;
   memcpy ( &gCmCfgCb, pCfg, sizeof(CMGRCFGBLK) );

   /* Post the initial startup event.
   */
   memset ( &evt, 0, sizeof(CMEVT) );
   evt.uEvt = (BOS_UINT32) ( CMGR_EVT_CLASS__USR_CMD | eCMCMD_STARTUP );

   if ( cmPostEvt ( &evt ) == BOS_STATUS_OK )
   {
      cmSignalEvt ();
   }
}


/***********************************************************************************
** FUNCTION:   cmgrShutdown
**
** PURPOSE:    Shuts down the Call Manager processing.
**
** PARAMETERS: None.
**
** RETURNS:    None.
**
** NOTE:       Result of this action will be invoked on the status callback
**             registered interface.
**
***********************************************************************************/
void cmgrShutdown ( void )
{
   CMGRLOG_INFO (( "Entry" ));

   if ( !gbShutDown )
   {
      CMEVT evt;

      gbShutDown = BOS_TRUE;

      /* Post the shutdown event.
      */
      memset ( &evt, 0, sizeof(CMEVT) );
      evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCMCMD_SHUTDOWN);
      evt.uDat1 = eCCTKRSTMODE_GRACEFULNONBLOCKING;

      cmPostShutdownEvt( &evt );
   }
   else
   {
      /* If we already ended the main loop, shutdown took place already, this
      ** could be some rogue application call or could be for a valid reason,
      ** either ways we should let the application know that the shutdown is a
      ** success as it may be waiting on this to proceed further.
      */
      if ( cmPhyIsStarted () )
      {
         cmPhyShutdown ();
      }

      if ( gCmStatusCb )
      {
         cmUpdateState ( CMGR_INVALID_HANDLE,
                         eCMGRSTATUS_SHUTDOWN_COMPLETE );
      }
   }
}


/*****************************************************************************
** FUNCTION:    cmgrCmd
**
** PURPOSE:     Send a command to the call manager for execution of some
**              associated functionality.
**
** PARAMETERS:  eCmd     - the command to be executed.
**              pCmdInfo - the command related parameters (when necessary).
**
** RETURNS:     None.
**
** NOTE:        Unless explicitely stated, commands are to be executed in
**              an asynchronous fashion as they are queued up to the
**              Call Manager thread for execution.  The command response
**              (when such is required) is passed back through the status
**              callback registered during initialization.
******************************************************************************/
void cmgrCmd ( CMGRCMD eCmd, void *pCmdInfo )
{
   CMEVT evt;

   memset ( &evt, 0, sizeof(CMEVT) );

   CMGRLOG_INFO (( "0x%X (0x%X)", eCmd, pCmdInfo ));

   /* Return immediately if SIP stack is already shuts down or never initialized
   */
   if ( gbShutDown )
   {
      CMGRLOG_INFO (( "0x%X (0x%X) returning immediately, CMGR is "
                      "shutdown or not yet initialized.", eCmd, pCmdInfo ));
      return;  
   }
   
   switch ( eCmd )
   {
      /* Command information should be the global user identifier.
      */
      case eCMCMD_REGISTER:
      case eCMCMD_DEREGISTER:
      {
         evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
         evt.uDat1 = *( (BOS_UINT32 *) pCmdInfo );
      }
      break;

      /* Command information should be the connection information status
      ** block.
      */
      case eCMCMD_CNXSTATUS:
      {
         CMGRCNX *pCnx = (CMGRCNX *) malloc ( sizeof ( CMGRCNX ) );
         CMSES *pSes = NULL;

         if ( ( pSes = cmSesFindPhyHdl ( ((CMGRCNX *) pCmdInfo)->uCnx ) ) != NULL )
         {
            if ( pCnx )
            {
               memcpy ( (void *) pCnx, pCmdInfo, sizeof ( CMGRCNX ) );
            }

            evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__PHY_IF | eCMEVT_SES_STATUS);
            evt.uDat1 = (BOS_UINT32) pSes->uUsr;
            evt.uDat2 = (BOS_UINT32) pSes->uHdl;
            evt.pDat3 = (void *) pCnx;
         }
         else
         {
            free ( pCnx );
         }
      }
      break;

      /* Command information should be the connection statistics block.
      */
      case eCMCMD_CNXSTATS:
      {
         evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__PHY_IF | eCmd);

         /* Process is TBD... */
      }
      break;

#if CMGRCFG_ANNOUNCEMENT
      /* Command information should be the announcement information status
      ** block.
      */
      case eCMCMD_ANNSTATUS:
      {
         CMGRANNSTA *pAnn = (CMGRCNX *) pCmdInfo;
      }
      break
#endif

      case eCMCMD_MEMSTATS:
      {
         CMGRMEMSTATS *pMemStat = (CMGRMEMSTATS *) pCmdInfo;

         evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
         evt.uDat1 = (BOS_UINT32) pMemStat->bCctkOnly;
         evt.uDat2 = (BOS_UINT32) pMemStat->bTraceTable;
      }
      break;

      case eCMCMD_NEWCONFIG:
      {
         CMGRRECONFIG *pReConfig = (CMGRRECONFIG *) pCmdInfo;
         BOS_UINT8 *pUid = (BOS_UINT8 *) malloc ( sizeof ( pReConfig->uUid ) );

         if ( pUid )
         {
            memcpy ( (void *) pUid,
                     (void *) pReConfig->uUid,
                     sizeof ( pReConfig->uUid ) ); 
         }

         evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
         evt.uDat1 = (BOS_UINT32) pReConfig->eCfgAction;
         evt.uDat2 = (BOS_UINT32) pReConfig->uLevel;
         evt.pDat3 = (void *) pUid;
         evt.uDat4 = (BOS_UINT32) pReConfig->uGroup;
      }
      break;

      case eCMCMD_SVCSTART:
      case eCMCMD_SVCEND:
      {
         CMGRSVCACT *pSvcAct = (CMGRSVCACT *) pCmdInfo;
         BOS_UINT8 *pUid = (BOS_UINT8 *) malloc ( sizeof ( pSvcAct->uUid ) );

         if ( pUid )
         {
            memcpy ( (void *) pUid,
                     (void *) pSvcAct->uUid,
                     sizeof ( pSvcAct->uUid ) );
         }

         evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
         evt.uDat1 = (BOS_UINT32) pSvcAct->service;
         evt.pDat3 = (void *) pUid;
      }
      break;

      case eCMCMD_PLACECALL:
      {
         CMGRPLACECALL *pCallInfo = (CMGRPLACECALL *) pCmdInfo;
         CMGRPLACECALL *pCallOut = 
           (CMGRPLACECALL *) malloc ( sizeof( CMGRPLACECALL ) );

         if ( pCallOut )
         {
            memcpy ( (void *) pCallOut->uDest,
                     (void *) pCallInfo->uDest,
                     sizeof ( pCallInfo->uDest ) );

            memcpy ( (void *) pCallOut->uUid,
                     (void *) pCallInfo->uUid,
                     sizeof ( pCallInfo->uUid ) );
         }

         evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
         evt.uDat1 = (BOS_UINT32) pCallInfo->uAppIx;
         evt.pDat3 = (void *) pCallOut;
      }
      break;

      case eCMCMD_ENDCALL:
      case eCMCMD_ANSCALL:
      {
         evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
         evt.uDat1 = *( (BOS_UINT32 *) pCmdInfo );
      }
      break;

      case eCMCMD_HOLDSVC:
      {
         CMGRHOLDSVC *pHoldSvc = (CMGRHOLDSVC *) pCmdInfo;
         CMGRHOLDSVC *pHold = (CMGRHOLDSVC *) malloc ( sizeof ( CMGRHOLDSVC ) );

         evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
         pHold->uAppIx = pHoldSvc->uAppIx;
         pHold->bHold = pHoldSvc->bHold;

         /* Copy over supplementary information incase app index is unknown */
         pHold->uCid = pHoldSvc->uCid;
         memcpy ( (void *) pHold->uUid,
                  (void *) pHoldSvc->uUid,
                  ( CMGR_USER_IDENTIFIER_LEN + 1 ) * sizeof ( BOS_UINT8 ) );

         evt.pDat3 = (void *)pHold;
      }
      break;

      case eCMCMD_CONFSVC:
      {
         /* The CMGRAPPCALLHDL structure is used to carry the information
         ** about the two sessions (belonging to the same user) that are to
         ** be placed into conference.
         */
         CMGRAPPCALLHDL *pConfSvc = (CMGRAPPCALLHDL *) pCmdInfo;
         CMGRCONFSVC *pConf =
            (CMGRCONFSVC *) malloc ( sizeof ( CMGRCONFSVC ) );

         pConf->uAppIx = pConfSvc->uAppIx;
         pConf->uSesHdl = pConfSvc->uSesHdl;
         pConf->bLocalConf = BOS_TRUE;

         evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
         evt.pDat3 = (void *) pConf;
      }
      break;

      case eCMCMD_CXFERSVC:
      {
         /* The CMGRAPPCALLHDL structure is used to carry the information
         ** about the two sessions (belonging to the same user) that are to
         ** be applied the transfer on.
         */
         CMGRAPPCALLHDL *pXferSvc = (CMGRAPPCALLHDL *) pCmdInfo;
         CMGRAPPCALLHDL *pXfer =
            (CMGRAPPCALLHDL *) malloc ( sizeof ( CMGRAPPCALLHDL ) );

         pXfer->uAppIx = pXferSvc->uAppIx;
         pXfer->uSesHdl = pXferSvc->uSesHdl;

         evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
         evt.pDat3 = (void *) pXfer;
      }
      break;

      case eCMCMD_BXFERSVC:
      {
         CMGRPLACECALL *pXferInfo = (CMGRPLACECALL *) pCmdInfo;
         CMGRPLACECALL *pXferOut = 
           (CMGRPLACECALL *) malloc ( sizeof( CMGRPLACECALL ) );

         if ( pXferOut )
         {
            memcpy ( (void *) pXferOut->uDest,
                     (void *) pXferInfo->uDest,
                     sizeof ( pXferInfo->uDest ) );

            memcpy ( (void *) pXferOut->uUid,
                     (void *) pXferInfo->uUid,
                     sizeof ( pXferInfo->uUid ) );
         }

         evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
         evt.uDat1 = (BOS_UINT32) pXferInfo->uAppIx;
         evt.pDat3 = (void *) pXferOut;
      }
      break;

      case eCMCMD_APPCALLHDL:
      {
         CMGRAPPCALLHDL *pCallHdl = (CMGRAPPCALLHDL *) pCmdInfo;

         evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
         evt.uDat1 = pCallHdl->uSesHdl;
         evt.uDat2 = pCallHdl->uAppIx;
      }
      break;

      case eCMCMD_DTMFPT:
      {
         /* The CMGRAPPCALLHDL structure is used to carry the information
         ** about DTMF pass through to be sent via signaling for the user.
         */
         CMGRAPPCALLHDL *pDtmfPt = (CMGRAPPCALLHDL *) pCmdInfo;
         CMGRAPPCALLHDL *pDtmf =
            (CMGRAPPCALLHDL *) malloc ( sizeof ( CMGRAPPCALLHDL ) );

         pDtmf->uAppIx = pDtmfPt->uAppIx;
         pDtmf->uSesHdl = pDtmfPt->uSesHdl;

         evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
         evt.pDat3 = (void *) pDtmf;
      }
      break;

      case eCMCMD_CLEARMWI:
      case eCMCMD_SETMWI:      
      {
         BOS_UINT8 *pUsr = 
           (BOS_UINT8 *) malloc ( CMGR_USER_IDENTIFIER_LEN * sizeof( BOS_UINT8 ) );

         if ( pUsr )
         {
            memset ( (void *) pUsr,
                     0,
                     CMGR_USER_IDENTIFIER_LEN * sizeof( BOS_UINT8 ) );

            strPrintf ( (char *) pUsr,
                        CMGR_USER_IDENTIFIER_LEN,
                        "%s", (char *) pCmdInfo );
         }

         evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
         evt.pDat3 = (void *) pUsr;
      }
      break;

      case eCMCMD_STATUS:
      {
         CMGRSHOWSTATUS *pStatus = (CMGRSHOWSTATUS *) pCmdInfo;

         evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
         evt.uDat1 = (BOS_UINT32) pStatus->bShowCmgr;
         evt.uDat2 = (BOS_UINT32) pStatus->bShowCctk;
         evt.uDat4 = pStatus->uLogSeverity;
      }
      break;

      case eCMCMD_SHUTDOWN:
      {
         gbShutDown = BOS_TRUE;

         evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
         evt.uDat1 =
            (BOS_UINT32) ((pCmdInfo != NULL) ?
                  *((CCTKRSTMODE *) pCmdInfo) : eCCTKRSTMODE_GRACEFULNONBLOCKING);

         /* Post the event now and return */
         cmPostShutdownEvt( &evt );
         return;
      }
      break;

      case eCMCMD_DATALNK:
      {
         BOS_BOOL *pStatus = (BOS_BOOL *) pCmdInfo;

         evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
         evt.uDat1 = (BOS_UINT32) (*pStatus);
      }
      break;

#if CMGRCFG_PASS_THRU_MSG
      case eCMCMD_MESSAGE:
      {
         CMGRPASSTHRUMSG *pMsg = (CMGRPASSTHRUMSG *) pCmdInfo;
         CMGRPASSTHRUMSG *pMsgOut = 
           (CMGRPASSTHRUMSG *) malloc ( sizeof( CMGRPASSTHRUMSG ) );

         if ( pMsgOut )
         {
            BOS_UINT8 *puData =
               (BOS_UINT8 *) malloc ( sizeof( BOS_UINT8 ) * pMsg->uSize );

            memset ( (void *) pMsgOut,
                     0,
                     sizeof ( CMGRPASSTHRUMSG ) );
            memcpy ( (void *) pMsgOut->toDest.uDest,
                     (void *) pMsg->toDest.uDest,
                     sizeof ( pMsg->toDest.uDest ) );

            memcpy ( (void *) pMsgOut->toDest.uUid,
                     (void *) pMsg->toDest.uUid,
                     sizeof ( pMsg->toDest.uUid ) );

            if ( puData )
            {
               pMsgOut->uSize = pMsg->uSize;
               pMsgOut->puMsg = puData;

               memcpy ( (void *) pMsgOut->puMsg,
                        (void *) pMsg->puMsg,
                        pMsg->uSize * sizeof( BOS_UINT8 ) );
            }
         }

         evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
         evt.uDat1 = (BOS_UINT32) pMsg->toDest.uAppIx;
         evt.pDat3 = (void *) pMsgOut;
      }
      break;

      case eCMCMD_MSG_RESP:
      {
         /* Note the expected usage of the CMGRAPPCALLHDL structure to carry
         ** the information since we only need to know the GUID of the resource
         ** to send the response for (which GUID would have been given to the
         ** application when receiving the message) and the response code.
         */
         CMGRAPPCALLHDL *pData = (CMGRAPPCALLHDL *) pCmdInfo;

         evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
         evt.uDat1 = pData->uSesHdl;
         evt.uDat2 = pData->uAppIx;
      }
      break;
#endif

      case eCMCMD_RESTART:
      {
         evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);

         if( pCmdInfo != NULL )
         {
            /* Pass user specified restart mode */
            evt.uDat1 = *( (BOS_UINT32 *) pCmdInfo );
         }
         else
         {
            /* Default restart mode */
            evt.uDat1 = (BOS_UINT32) eCCTKRSTMODE_IMMEDIATE;
         }
      }
      break;

#if CMGRCFG_DECT
      case eCMCMD_START_DIGCOLL:
      {
         if (pCmdInfo)
         {
            CMGRSTRTDIGCOLL* pCall = (CMGRSTRTDIGCOLL*) pCmdInfo;
            CMGRSTRTDIGCOLL* pStartDigColl = (CMGRSTRTDIGCOLL *) malloc ( sizeof ( CMGRSTRTDIGCOLL ) );

            if( pStartDigColl != NULL )
            {
               evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
               pStartDigColl->uPhy = (BOS_UINT32)pCall->uPhy;
               evt.pDat3 = (void *)pStartDigColl;
            }
         }
      }
      break;

      case eCMCMD_TERMINATE_CALL:
      {
         if (pCmdInfo)
         {
            CMGRTERMCALL* pCall = (CMGRTERMCALL*) pCmdInfo;
            CMGRTERMCALL* pTermCall = (CMGRTERMCALL *) malloc ( sizeof ( CMGRTERMCALL ) );

            if ( pTermCall != NULL )
            {
               evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
               pTermCall->uCid = (BOS_UINT32)pCall->uCid;
               evt.pDat3 = (void *)pTermCall;
            }
         }
      }
      break;

      case eCMCMD_REJECT_CALL:
      {
         if (pCmdInfo)
         {
            CMGRREJCALL* pCall = (CMGRREJCALL*) pCmdInfo;
            CMGRREJCALL* pRejCall = (CMGRREJCALL *) malloc ( sizeof ( CMGRREJCALL ) );

            if( pRejCall != NULL )
            {
               evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
               pRejCall->uCid = (BOS_UINT32)pCall->uCid;
               pRejCall->uPhy = (BOS_UINT32)pCall->uPhy;
               evt.pDat3 = (void *)pRejCall;
            }
         }
      }
      break;

      case eCMCMD_SET_PREF_LINE:
      {
         if (pCmdInfo)
         {
            CMGRSETPREFLINE* pSetPrefLine = (CMGRSETPREFLINE*) pCmdInfo;
            CMGRSETPREFLINE* pPrefLine = (CMGRSETPREFLINE *) malloc ( sizeof ( CMGRSETPREFLINE ) );

            if( pPrefLine != NULL )
            {
               evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
               pPrefLine->uLine = (BOS_UINT32) pSetPrefLine->uLine;
               pPrefLine->uPhy = (BOS_UINT32)pSetPrefLine->uPhy;
               evt.pDat3 = (void *)pPrefLine;
            }
         }
      }
      break;

      case eCMCMD_TOGGLE_CALL:
      {
         if (pCmdInfo)
         {
            CMGRTOGGLECALL* pToggle = (CMGRTOGGLECALL *) pCmdInfo;
            CMGRTOGGLECALL* pToggleCall = (CMGRTOGGLECALL *) malloc ( sizeof( CMGRTOGGLECALL ) );

            if( pToggleCall != NULL )
            {
               evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
               pToggleCall->uCid = (BOS_UINT32) pToggle->uCid;
               pToggleCall->uPhy = (BOS_UINT32) pToggle->uPhy;
               evt.pDat3 = (void *)pToggleCall;
            }
         }
      }
      break;

      case eCMCMD_CONFERENCE_CALL:
      {
         if (pCmdInfo)
         {
            CMGRCONFCALL* pConf = (CMGRCONFCALL *) pCmdInfo;
            CMGRCONFCALL* pConfCall = (CMGRCONFCALL *) malloc( sizeof( CMGRCONFCALL ) );

            if( pConfCall != NULL )
            {
               evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
               pConfCall->uCid1 = pConf->uCid1;
               pConfCall->uCid2 = pConf->uCid2;
               pConfCall->uPhy = pConf->uPhy;
               evt.pDat3 = (void *) pConfCall;
            }
         }
      }
      break;

      case eCMCMD_XFER_CALL:
      {
         if (pCmdInfo)
         {
            CMGRXFERCALL* pXfer = (CMGRXFERCALL *) pCmdInfo;
            CMGRXFERCALL* pXferCall = (CMGRXFERCALL *) malloc( sizeof( CMGRXFERCALL ) );

            if( pXferCall != NULL )
            {
               evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
               pXferCall->uCid1 = pXfer->uCid1;
               pXferCall->uCid2 = pXfer->uCid2;
               pXferCall->uPhy = pXfer->uPhy;
               evt.pDat3 = (void *) pXferCall;
            }
         }
      }
      break;

      case eCMCMD_HOLD_CALL:
      {
         if (pCmdInfo)
         {
            CMGRHOLDCALL *pHold = (CMGRHOLDCALL *) pCmdInfo;
            CMGRHOLDCALL *pHoldCall = (CMGRHOLDCALL *) malloc ( sizeof ( CMGRHOLDCALL ) );

            if( pHoldCall != NULL )
            {
               evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
               pHoldCall->bHold = pHold->bHold;
               pHoldCall->uCid = pHold->uCid;
               pHoldCall->uPhy = pHold->uPhy;
               evt.pDat3 = (void *)pHoldCall;
            }
         }
      }
      break;

      case eCMCMD_INTERCEPT_CALL:
      {
         if (pCmdInfo)
         {
            CMGRINTERCEPTCALL* pIntercept = (CMGRINTERCEPTCALL *) pCmdInfo;
            CMGRINTERCEPTCALL* pInterceptCall = (CMGRINTERCEPTCALL *) malloc( sizeof( CMGRINTERCEPTCALL ) );

            if( pInterceptCall != NULL )
            {
               evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
               pInterceptCall->uCid = pIntercept->uCid;
               pInterceptCall->uPhy = pIntercept->uPhy;
               pInterceptCall->uPhyOther = pIntercept->uPhyOther;
               evt.pDat3 = (void *) pInterceptCall;
            }
         }
      }
      break;

      case eCMCMD_INTERNAL_CALL:
      {
         if (pCmdInfo)
         {
            CMGRINTERNALCALL* pInternal = (CMGRINTERNALCALL *) pCmdInfo;
            CMGRINTERNALCALL* pInternalCall = (CMGRINTERNALCALL *) malloc( sizeof( CMGRINTERNALCALL ) );

            if( pInternalCall != NULL )
            {
               evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
               pInternalCall->uPhy = pInternal->uPhy;
               pInternalCall->uPhyRemote = pInternal->uPhyRemote;
               evt.pDat3 = (void *) pInternalCall;
            }
         }
      }
      break;

      case eCMCMD_RELEASE_USR:
      {
         CMGRRELUSR *pRel = (CMGRRELUSR *)pCmdInfo;
         CMGRRELUSR *pRelCmd = (CMGRRELUSR *) malloc( sizeof( CMGRRELUSR ) );;

         if( pRelCmd && pRel )
         {
            pRelCmd->uPhy = pRel->uPhy;
            evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
            evt.pDat3 = (void *) pRelCmd;
         }
         else
         {
            free( pRelCmd );
         }
      }
      break;

      case eCMCMD_REPLACE_CALL:
      {
         if (pCmdInfo)
         {
            CMGRREPLACECALL* pReplace = (CMGRREPLACECALL*) pCmdInfo;
            CMGRREPLACECALL* pReplaceCall = (CMGRREPLACECALL*) malloc( sizeof( CMGRREPLACECALL ) );

            if( pReplaceCall != NULL )
            {
               memcpy( pReplaceCall, pReplace, sizeof( CMGRREPLACECALL ) );

               evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
               evt.pDat3 = (void *) pReplaceCall;
            }
         }
         else
         {
            CMGRLOG_ERROR (( "eCMCMD_REPLACE_CALL with NULL parameter." ));
            break;
         }
      }
      break;

#endif /* CMGRCFG_DECT */

      /* Any other cases, we do not need further information but the
      ** command itself.
      */
      default:
      {
         evt.uEvt = (BOS_UINT32) (CMGR_EVT_CLASS__USR_CMD | eCmd);
      }
      break;
   }

   if ( cmPostEvt ( &evt ) == BOS_STATUS_OK )
   {
      cmSignalEvt ();
   }
   else 
   {
      CMGRLOG_ERROR (( "failed to post 0x%X!", eCmd ));

      if ( evt.pDat3 != NULL )
      {
         free ( evt.pDat3 );
         evt.pDat3 = NULL;
      }
   }
}

