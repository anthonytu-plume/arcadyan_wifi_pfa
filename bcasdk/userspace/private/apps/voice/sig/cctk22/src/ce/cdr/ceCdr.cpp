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
**      This file implements the Call Data Record resource.
**
***********************************************************************************/


/* ---- Include Files ----------------------------------------------------------- */
#include <cctkInc.h>
#include <ceCdr.h>

/* ---- Public Variables -------------------------------------------------------- */

/* ---- Private Constants and Types --------------------------------------------- */

/* ---- Private Variables ------------------------------------------------------- */

/* ---- Private Maps------------------------------------------------------------- */

/* ---- Private Function Prototypes --------------------------------------------- */

/* ---- Functions --------------------------------------------------------------- */

/***********************************************************************************
**  FUNCTION:   CeCdr::CeCdr
**
**  PURPOSE:    Class constructor.
**
**  PARAMETERS:
**              None
**
**
**  RETURNS:    Nothing
**
**  NOTES:
***********************************************************************************/
CeCdr::CeCdr( void )
{
   meCdrType = CeCdr::eCECDRTYPE_MAX;
   muCdrOwner = guCeInvalidGuid;

   muCdrPrevRes = guCeInvalidGuid;
   muCdrRes = guCeInvalidGuid;
   mCdrStartMs = 0;
   mCdrEndMs = 0;
   mbTgtDlg = BOS_FALSE;

   memset( reinterpret_cast<void *> (&mCdr),
           0,
           sizeof( mCdr ) );

   memset( reinterpret_cast<void *> (muLocal),
           0,
           sizeof( muLocal ) );

   memset( reinterpret_cast<void *> (muRemote),
           0,
           sizeof( muRemote ) );

   memset( reinterpret_cast<void *> (muFromTag),
           0,
           sizeof( muFromTag ) );

   memset( reinterpret_cast<void *> (muToTag),
           0,
           sizeof( muToTag ) );

   memset( reinterpret_cast<void *> (&meCdrTermType),
           0,
           sizeof( meCdrTermType ) );

   mbMetricsReceived = BOS_FALSE;
   mbEndReceived = BOS_FALSE;

   memset( reinterpret_cast<void *> (&mCdrInfo),
           0,
           sizeof( mCdrInfo ) );
   mbSentCdrInfo = BOS_FALSE;

   mCdrInfo.cnx.uPrsrCodeLcl = CE_CDR__UNKNOWN_CODEC_TYPE;
   mCdrInfo.cnx.uPrsrCodeRem = CE_CDR__UNKNOWN_CODEC_TYPE;
}


/***********************************************************************************
**  FUNCTION:   CeCdr::cdrStart
**
**  PURPOSE:    Called when the CDR is actually started.
**
**  PARAMETERS:
**              None
**
**
**  RETURNS:    Nothing
**
**  NOTES:
***********************************************************************************/
void CeCdr::cdrStart( void )
{
   mCdr.timeStart = time( NULL );
   mCdr.timeAnswer = 0;
   mCdr.timeStop = 0;

   bosTimeGetMs( &mCdrStartMs );
   mCdrEndMs = 0;

   mCdr.bAnonymous = BOS_FALSE;
   mCdr.bEmergency = BOS_FALSE;
   mCdr.bAccepted = BOS_FALSE;
   mCdr.bLocalDisconnect = BOS_FALSE;
   
   mbTgtDlg = BOS_FALSE;

   meCdrTermType.termSuccess = CeCdr::eCECDRTERM_FAILED;

   memset( reinterpret_cast<void *> (mCdr.uCallId),
           0,
           sizeof( mCdr.uCallId ) );

   memset( reinterpret_cast<void *> (mCdr.uPeer),
           0,
           sizeof( mCdr.uPeer ) );

   memset( reinterpret_cast<void *> (&mCdr.clid),
           0,
           sizeof( mCdr.clid ) );

   memset( reinterpret_cast<void *> (muLocal),
           0,
           sizeof( muLocal ) );

   memset( reinterpret_cast<void *> (muRemote),
           0,
           sizeof( muRemote ) );

   memset( reinterpret_cast<void *> (muFromTag),
           0,
           sizeof( muFromTag ) );

   memset( reinterpret_cast<void *> (muToTag),
           0,
           sizeof( muToTag ) );

   mbMetricsReceived = BOS_FALSE;
   mbEndReceived = BOS_FALSE;

   memset( reinterpret_cast<void *> (&mCdrInfo),
           0,
           sizeof( mCdrInfo ) );
   mbSentCdrInfo = BOS_FALSE;

   mCdrInfo.cnx.uPrsrCodeLcl = CE_CDR__UNKNOWN_CODEC_TYPE;
   mCdrInfo.cnx.uPrsrCodeRem = CE_CDR__UNKNOWN_CODEC_TYPE;
}


/***********************************************************************************
**  FUNCTION:   CeCdr::cdrCid
**
**  PURPOSE:    Used to setup the call identification for this CDR.
**
**  PARAMETERS:
**              puCid - the call identification to copy over.
**
**
**  RETURNS:    Nothing
**
**  NOTES:
***********************************************************************************/
void CeCdr::cdrCid( const BOS_UINT8 *puCid )
{
   BOS_UINT32 strLen;

   if ( ( puCid != NULL ) && 
        !strlen( reinterpret_cast<const char *> (mCdr.uCallId) ) )
   {
      strLen = strlen( reinterpret_cast<const char *> (puCid) );
      strncpy( reinterpret_cast<char *> ( mCdr.uCallId ),
               reinterpret_cast<const char *> (puCid),
               (( strLen > CCTK_STR_LEN ) ? CCTK_STR_LEN : strLen) );
   }
}


/***********************************************************************************
**  FUNCTION:   CeCdr::cdrFromTag
**
**  PURPOSE:    Used to setup the from tag identification for this CDR.
**
**  PARAMETERS:
**              puFromTag - the from tag identification to copy over.
**
**
**  RETURNS:    Nothing
**
**  NOTES:
***********************************************************************************/
void CeCdr::cdrFromTag( const BOS_UINT8 *puFromTag )
{
   BOS_UINT32 strLen;

   if ( ( puFromTag != NULL ) &&
        !strlen( reinterpret_cast<const char *> (muFromTag) ) )
   {
      strLen = strlen( reinterpret_cast<const char *> (puFromTag) );
      strncpy( reinterpret_cast<char *> ( muFromTag ),
               reinterpret_cast<const char *> (puFromTag),
               (( strLen > CCTK_CLID_LEN ) ? CCTK_CLID_LEN : strLen) );
   }
}


/***********************************************************************************
**  FUNCTION:   CeCdr::cdrToTag
**
**  PURPOSE:    Used to setup the to tag identification for this CDR.
**
**  PARAMETERS:
**              puToTag - the to tag identification to copy over.
**
**
**  RETURNS:    Nothing
**
**  NOTES:
***********************************************************************************/
void CeCdr::cdrToTag( const BOS_UINT8 *puToTag )
{
   BOS_UINT32 strLen;

   if ( ( puToTag != NULL ) &&
        !strlen( reinterpret_cast<const char *> (muToTag) ) )
   {
      strLen = strlen( reinterpret_cast<const char *> (puToTag) );
      strncpy( reinterpret_cast<char *> ( muToTag ),
               reinterpret_cast<const char *> (puToTag),
               (( strLen > CCTK_CLID_LEN ) ? CCTK_CLID_LEN : strLen) );
   }
}


/***********************************************************************************
**  FUNCTION:   CeCdr::cdrPeer
**
**  PURPOSE:    Used to setup the peer information for this CDR.
**
**  PARAMETERS:
**              puPeer - the peer information to copy over.
**              uSize  - the size of the information to set.
**
**
**  RETURNS:    Nothing
**
**  NOTES:
***********************************************************************************/
void CeCdr::cdrPeer( const BOS_UINT8 *puPeer, const BOS_UINT32 uSize )
{
   if ( puPeer != NULL )
   {
      strncpy( reinterpret_cast<char *> ( mCdr.uPeer ),
               reinterpret_cast<const char *> (puPeer),
               (( uSize > CCTK_STR_LEN ) ? CCTK_STR_LEN : uSize) );
   }
}


/***********************************************************************************
**  FUNCTION:   CeCdr::cdrLocal
**
**  PURPOSE:    Used to setup the local information for this CDR.
**
**  PARAMETERS:
**              puLocal - the local information to copy over.
**              uSize  - the size of the information to set.
**
**
**  RETURNS:    Nothing
**
**  NOTES:      If originating a call, the puLocal will contain the SIP:From
**              header information.
**              If terminating a call, the puLocal will contain the SIP:To
**              header information.
***********************************************************************************/
void CeCdr::cdrLocal( const BOS_UINT8 *puLocal, const BOS_UINT32 uSize )
{
   if ( puLocal != NULL )
   {
      strncpy( reinterpret_cast<char *> ( muLocal ),
               reinterpret_cast<const char *> (puLocal),
               (( uSize > CCTK_STR_LEN ) ? CCTK_STR_LEN : uSize) );
   }
}


/***********************************************************************************
**  FUNCTION:   CeCdr::cdrRemote
**
**  PURPOSE:    Used to setup the remote information for this CDR.
**
**  PARAMETERS:
**              puRemote - the remote information to copy over.
**              uSize  - the size of the information to set.
**
**
**  RETURNS:    Nothing
**
**  NOTES:      If originating a call, the puRemote will contain the SIP:To
**              header information.
**              If terminating a call, the puRemote will contain the SIP:From
**              header information.
***********************************************************************************/
void CeCdr::cdrRemote( const BOS_UINT8 *puRemote, const BOS_UINT32 uSize )
{
   if ( puRemote != NULL )
   {
      strncpy( reinterpret_cast<char *> ( muRemote ),
               reinterpret_cast<const char *> (puRemote),
               (( uSize > CCTK_STR_LEN ) ? CCTK_STR_LEN : uSize) );
   }
}


/***********************************************************************************
**  FUNCTION:   CeCdr::cdrEnd
**
**  PURPOSE:    Called when the CDR is actually terminated.
**
**  PARAMETERS:
**              None
**
**
**  RETURNS:    Nothing
**
**  NOTES:
***********************************************************************************/
void CeCdr::cdrEnd( void )
{
   BOS_BOOL incomingCall = BOS_FALSE;

   if ( mCdrEndMs > 0 )
   {
     /* the CDR has already been marked as terminated */
      return;
   }

   mCdr.timeStop = time( NULL );

   /* If the call wasn't answered, then set the answer time to the stop time.
   ** This is for call logging the "Call Start" time in case of a call CANCEL.
   */
   if ( 0 == mCdr.timeAnswer )
   {
      mCdr.timeAnswer = mCdr.timeStop;
   }

   /* Terminate the association between a CDR and the resource, but not between
   ** the CDR and the owner.  Since the owner of the CDR may want to look back
   ** into the data record later on even when the resource was terminated.
   */
   muCdrRes = guCeInvalidGuid;

   bosTimeGetMs( &mCdrEndMs );

   /* calculate the call duration time (from 200 OK INVITE response, to BYE) */
   if ( mCdrInfo.cnx.tConnTime > 0 )
   {
      bosTimeCalcDeltaMs(
         reinterpret_cast<const BOS_TIME_MS *> (&mCdrInfo.cnx.tConnTime),
         reinterpret_cast<const BOS_TIME_MS *> (&mCdrEndMs),
         &mCdrInfo.cnx.tCallDuration);
   }

   /* Publish an event to the upper layer application about the call data record
   ** that got terminated.
   */
   memcpy ( static_cast<void *> (&mCdrInfo.cdr),
            static_cast<const void *> (&mCdr),
            sizeof ( CCTKCDR ) );
   mCdrInfo.bIncoming =
      static_cast<BOS_BOOL> ( (meCdrType == CeCdr::eCECDRTYPE_IN) );

   mCdrInfo.cdr.bLocalDisconnect = mCdr.bLocalDisconnect;

   if ( mCdrInfo.bIncoming )
   {
      mCdrInfo.cctkStats.incomingCalls++;
      switch( meCdrTermType.termSuccess )
      {
         case eCECDRTERM_CONNECTED:
            mCdrInfo.cctkStats.incomingConnectedCalls++;
            break;
         case eCECDRTERM_FAILED:
            mCdrInfo.cctkStats.incomingFailedCalls++;
            break;
         default:
            break;
      }
      if ( meCdrTermType.answered )
      {
         mCdrInfo.cctkStats.incomingAnsweredCalls++;
      }

      /* Round up the call duration to nearest second */
      if ( mCdrInfo.cnx.tCallDuration > 0 )
      {
         mCdrInfo.cctkStats.incomingCallDuration += ( 1 + (mCdrInfo.cnx.tCallDuration / 1000) );
      }

      if ( mCdr.bNetworkTerm )
      {
         mCdrInfo.cctkStats.incomingDroppedCalls++;
      }
   }
   else
   {
      mCdrInfo.cctkStats.outgoingCalls++;
      switch( meCdrTermType.termSuccess ) 
      {
         case eCECDRTERM_CONNECTED:
            mCdrInfo.cctkStats.outgoingConnectedCalls++;
            break;
         case eCECDRTERM_FAILED:
            mCdrInfo.cctkStats.outgoingFailedCalls++;
            break;

      }
      if ( meCdrTermType.answered )
      {
         mCdrInfo.cctkStats.outgoingAnsweredCalls++;
      }

      /* Round up the call duration to nearest second */
      if ( mCdrInfo.cnx.tCallDuration > 0 )
      {
         mCdrInfo.cctkStats.outgoingCallDuration += ( 1 + (mCdrInfo.cnx.tCallDuration / 1000) );
      }

      if ( mCdr.bNetworkTerm )
      {
         mCdrInfo.cctkStats.outgoingDroppedCalls++;
      }
   }

   /* Copy the local and remote SIP URI's to the CDR info struct */
   snprintf( reinterpret_cast<char *> ( mCdrInfo.localSip ),
             sizeof( mCdrInfo.localSip ),
             "%s",
             reinterpret_cast<const char *> ( muLocal ) );

   if( strlen((char *)muRemote))
   {
      snprintf( reinterpret_cast<char *> ( mCdrInfo.remoteSip ),
                sizeof( mCdrInfo.remoteSip ),
                "%s",
                reinterpret_cast<const char *> ( muRemote ) );
   }
   else
   {
      /* If the remote field is empty, try the peer address instead
      ** this takes care of outgoing calls which dont get answered
      */
      if( strlen( (char*)mCdrInfo.cdr.uPeer ) )
      {
         snprintf( reinterpret_cast<char *> ( mCdrInfo.remoteSip ),
                   sizeof( mCdrInfo.remoteSip ),
                   "%s",
                   reinterpret_cast<const char *> ( mCdrInfo.cdr.uPeer ) );
      }
   }

   /* If the CCTKCALLMETRICS have been copied into this cdr instance, then
    * ok to send CDR INFO event.
    * Or, if the call was aborted or rejected, we can send the CDR INFO
    * event and not have to wait for the ext stats because no session has
    * been established.
    */
   if ( mbMetricsReceived || eCECDRTERM_FAILED == meCdrTermType.termSuccess )
   {
      if ( !mbSentCdrInfo )
      {
         mbSentCdrInfo = BOS_TRUE;
         tkmEvent( muCdrOwner,
                   guCeInvalidGuid,
                   eCCTKEVT_CDR_INFO,
                   static_cast<void *> (&mCdrInfo) );
      }
   }
   else
   {
      mbEndReceived = BOS_TRUE;
   }
}


/***********************************************************************************
**  FUNCTION:   CeCdr::cdrLocal
**
**  PURPOSE:    Used to setup the local connection information for this CDR.
**
**  PARAMETERS:
**              pAddr     - the local connection address information.
**              pCodec    - the local codec information
**              uPrsrCode - the local connection sip parser codec information.
**
**
**  RETURNS:    Nothing
**
**  NOTES:
***********************************************************************************/
void CeCdr::cdrLocal( BOS_IP_ADDRESS *pAddr, CCTKCODECINFO *pCodec, 
                      BOS_UINT8 uPrsrCode )
{
   if ( pAddr != NULL )
   {
      bosIpAddrCreateCopy( pAddr, &mCdrInfo.cnx.ipLcl );
      mCdrInfo.cnx.uPortLcl = pCodec->uRtpPort;
   }
   mCdrInfo.cnx.uPtimeLcl = pCodec->uPtime;
   mCdrInfo.cnx.uRtpCodeLcl = pCodec->uRtpCode;
   mCdrInfo.cnx.uPrsrCodeLcl = uPrsrCode;
}


/***********************************************************************************
**  FUNCTION:   CeCdr::cdrRemote
**
**  PURPOSE:    Used to setup the remote connection information for this CDR.
**
**  PARAMETERS:
**              pAddr     - the remote connection address information.
**              pCodec    - the remote codec information
**              uPrsrCode - the remote connection sip parser codec information.
**
**
**  RETURNS:    Nothing
**
**  NOTES:
***********************************************************************************/
void CeCdr::cdrRemote( BOS_IP_ADDRESS *pAddr, CCTKCODECINFO *pCodec, 
                       BOS_UINT8 uPrsrCode )
{
   if ( pAddr != NULL )
   {
      bosIpAddrCreateCopy( pAddr, &mCdrInfo.cnx.ipRem );
      mCdrInfo.cnx.uPortRem = pCodec->uRtpPort;
   }
   mCdrInfo.cnx.uPtimeRem = pCodec->uPtime;
   mCdrInfo.cnx.uRtpCodeRem = pCodec->uRtpCode;
   mCdrInfo.cnx.uPrsrCodeRem = uPrsrCode;
}

/***********************************************************************************
**  FUNCTION:   CeCdr::cdrCallRespTime
**
**  PURPOSE:    Called when receiving 180/183/200 from outgoing calls, or
**              sending 180 to incoming calls.  This function will update the
**              call setup time, and the call connected time.
**
**  PARAMETERS:
**              bConnected - TRUE if this is called due to receiving 200 OK
**
**
**  RETURNS:    Nothing
**
**  NOTES:
***********************************************************************************/
void CeCdr::cdrCallRespTime( BOS_BOOL bConnected )
{
   BOS_TIME_MS curTime;
   bosTimeGetMs( &curTime );

   /* if the call setup time has not been calculated, calculate it now */
   if (mCdrInfo.cnx.tSetupDuration == 0)
   {
      bosTimeCalcDeltaMs(
         reinterpret_cast<const BOS_TIME_MS *> (&mCdrStartMs),
         reinterpret_cast<const BOS_TIME_MS *> (&curTime),
         &mCdrInfo.cnx.tSetupDuration);
   }
   
   /* if 200 OK is received, store the connection time so it can be used 
   ** to calculate the call duration
   */
   if ( bConnected )
   {
      mCdrInfo.cnx.tConnTime = curTime;
      mCdr.timeAnswer = time( NULL );
   }
}

/***********************************************************************************
**  FUNCTION:   CeCdr::cdrSetTerm
**
**  PURPOSE:    Used to set the termination type for this CDR.
**
**  PARAMETERS:
**              termType - the termination type of the call.
**
**
**  RETURNS:    Nothing
**
**  NOTES:      An answered call is not mutually exclusive to a failed or
**              connected call. Wheterh a call has failed or connected is
**              mutually exclusive.
***********************************************************************************/
void CeCdr::cdrSetTerm( CECDRTERMSUCCESS termType )
{
   if ( termType == CeCdr::eCECDRTERM_ANSWERED )
   {
      meCdrTermType.answered = BOS_TRUE;
   }
   else if ( termType == CeCdr::eCECDRTERM_CONNECTED ||
             termType == CeCdr::eCECDRTERM_FAILED )
   {
      meCdrTermType.termSuccess = termType;
   }
}  

