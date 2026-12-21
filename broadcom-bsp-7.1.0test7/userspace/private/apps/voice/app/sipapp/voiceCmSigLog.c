/***************************************************************************
 *
 * <:copyright-BRCM:2018:proprietary:sip
 *
 *    Copyright (c) 2018 Broadcom
 *    All Rights Reserved
 *
 *  This program is the proprietary software of Broadcom and/or its
 *  licensors, and may only be used, duplicated, modified or distributed pursuant
 *  to the terms and conditions of a separate, written license agreement executed
 *  between you and Broadcom (an "Authorized License").  Except as set forth in
 *  an Authorized License, Broadcom grants no license (express or implied), right
 *  to use, or waiver of any kind with respect to the Software, and Broadcom
 *  expressly reserves all rights in and to the Software and all intellectual
 *  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 *  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 *  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 *  Except as expressly set forth in the Authorized License,
 *
 *  1. This program, including its structure, sequence and organization,
 *     constitutes the valuable trade secrets of Broadcom, and you shall use
 *     all reasonable efforts to protect the confidentiality thereof, and to
 *     use this information only in connection with your use of Broadcom
 *     integrated circuit products.
 *
 *  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *     PERFORMANCE OF THE SOFTWARE.
 *
 *  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *     LIMITED REMEDY.
 * :>
 *
 ****************************************************************************
 *
 *    Filename: voiceCmSigLog.c
 *
 ****************************************************************************
 *    Description:
 *
 *      SIP Signaling Logging functions
 *
 ****************************************************************************/

/* ---- Include Files ---------------------------------------- */
#include <string.h>
#include <time.h>
#include <stdlib.h>

#include <cctkApi.h>

#include <cms.h>
#include <cms_util.h>
#include <dal_voice.h>

#include <bosTask.h>
#include <bosSocket.h>

#include <voice.h>
#include <voiceCmInterface.h>
#include <voiceUtil.h>
#include <voiceDispatch.h>

#ifdef BRCM_PKTCBL_SUPPORT
#include <voicePktcbl.h>
#endif /* BRCM_PKTCBL_SUPPORT */

#include <voiceCmSigLog.h>

extern CCTKDFTALLCFG gCfgBlkDefault;

/* ---- Private Constants -------------------------- */
/* Variable used for the SIP packet logger.
*/
#define CCTK_SIP_LOG_PORT     55555       /* Local port where SIP packet logs
                                          ** are sent for display in the
                                          ** application.
                                          */

/* ---- Private Macros ----------------------------- */


/* ---- Private Variables ------------------------------------ */

static BOS_SOCKET        sigLogSocket;                  /* SIP Signaling log socket */
static BOS_TASK_ID       sigLogTaskId;                  /* SIP Signaling log TaskId */

/* ---- Callback Declarations  ------------------------------------ */
/* ---- Private Function Declarations  ------------------------------------ */

static void sigLogFunc( BOS_TASK_ARG taskArg );
static BOS_STATUS sigLogUdpSocketOpen
(
   BOS_IP_ADDRESS  *pAddr,
   BOS_UINT16      localPort,
   BOS_SOCKET      *sd
);
static BOS_STATUS sigLogUdpSocketRecv
(
   BOS_SOCKET      *udpSock,
   char            *buf,
   int             length,
   BOS_IP_ADDRESS  *raddr,
   BOS_UINT16      *rport,
   int             *nRxBytes
);
static BOS_STATUS sigLogUdpSocketClose( BOS_SOCKET *sockDesc );

/*
*****************************************************************************
** FUNCTION:      voiceCmSigLogCreateTask
**
** PURPOSE:       Create the task that sets up receiving SIP Signaling logs.
**
** PARAMETERS:
**
** RETURNS:       Nothing
**
** NOTE:          The task is created upon eCMGRSTATUS_STARTUP_SUCCESS
**                event.
*****************************************************************************
*/
void voiceCmSigLogCreateTask( void )
{
   if ( !sigLogTaskId )
   {
      /* Spawn a low priority task to receive information on the signaling
      ** logger (where signaling packets are being forwarded for logging
      ** purpose).
      */
      if ( bosTaskCreateEx ( "SIG-LOG",
                             10 * 1024,
                             MTA_TASK_DEFAULT,
                             NULL,
                             sigLogFunc,
                             NULL,
                             0,
                             &sigLogTaskId ) != BOS_STATUS_OK )
      {
         voiceLogErr( "SIG LOG failed to create thread!" );
      }
   }
}

/*
*****************************************************************************
** FUNCTION:      sigLogFunc
**
** PURPOSE:       Receives signaling logs to be displayed to the user.
**
** PARAMETERS:    taskArg - task creation arguments
**
** RETURNS:       Nothing
**
** NOTE:          The signaling logs are already formatted in a user
**                friendly fashion, this task just requires to display
**                them.
*****************************************************************************
*/
static void sigLogFunc( BOS_TASK_ARG taskArg )
{
   (void) taskArg;

   /* Adjust receiving buffer size to ensure we can get the full log information.
   */
   int rxBufSize = MAX_SIP_LOG_SIZE;
   char rxBuf[MAX_SIP_LOG_SIZE];
   BOS_IP_ADDRESS remAddr;
   BOS_UINT16 remPort;
   int rxCnt;
   BOS_BOOL bInfiniteLoop = BOS_TRUE;

   if (  bosSocketSetOption( &sigLogSocket,
                             BOS_SOCKET_SOL_SOCKET,
                             BOS_SOCKET_SO_RCVBUF,
                             (char *)&rxBufSize,
                             sizeof( rxBufSize ) ) != BOS_STATUS_OK )
   {
      voiceLogErr( "receiving buffer set failed" );
   }

#ifdef BRCM_PKTCBL_SUPPORT
   int spInst = 0;
   char tmpStr[MAX_STR];
   DAL_VOICE_PARMS parmsList = {0};
   BOS_BOOL bLoggingEnabled = BOS_FALSE;

   voiceCmsAcquireLock();
   dalVoice_mapSpNumToSvcInst( 0, &spInst );
   parmsList.op[0] = spInst;

   dalVoice_GetSigLogEnable( &parmsList, (char*)tmpStr, MAX_STR);
   voiceCmsReleaseLock();

   bLoggingEnabled = ( atoi( tmpStr ) ) ? BOS_TRUE : BOS_FALSE;
#endif /* BRCM_PKTCBL_SUPPORT */

   /* Wait for events to be logged.
   */
   while ( bInfiniteLoop )
   {
      /* Check for application reset - to avoid warning from udpSocketRecv()
      */
      if ( bosTaskIsResetPending() )
      {
         break;
      }

      /* RxBuf is going to be filled by recvfrom() in udpSocketRecv.
         Recvfrom() does not null terminate the string */
      memset ( rxBuf,
               0,
               sizeof ( rxBuf ) );

      if ( sigLogUdpSocketRecv( &sigLogSocket,
                                  rxBuf,
                                  rxBufSize-1,
                                  &remAddr,    /* This is our local address. */
                                  &remPort,    /* This is our local port. */
                                  &rxCnt ) == BOS_STATUS_OK )
      {
         /* rxBuf will hold the RAW SIP message */
         /*
         ==><SIP Client Address in 'XX.XX.XX.XX'>: <Sending packet to|Received packet from> : <SIP Proxy Address in 'XX.XX.XX.XX'>:<SIP Proxy Address Port in 'XX'>
         <SIP Message>

         or example
         ==>10.1.101.216: Received packet from: 10.1.0.120:5060
         SIP/2.0 489 Bad Event
         Via: SIP/2.0/UDP 10.1.101.216;branch=z9hG4bKa973498cba6993aec;rport=1057
         From: <sip:1216@10.1.0.120>;tag=0294e39cfb
         To: <sip:10.1.0.120>;tag=60e4c4ece87aec33f4ee317a8ecf2f76.a7a9
         Call-ID: 2e783f9445ec1397@10.1.101.216
         CSeq: 1540158358 SUBSCRIBE
         Allow-Events: dialog;sla, presence.winfo, presence
         Server: OpenSER (1.3.2-notls (i386/linux))
         Content-Length: 0
         */

          /* Log the entire SIP packet at general INFO-level. */
         voiceLogInfo( "%s", rxBuf );

#ifdef BRCM_PKTCBL_SUPPORT
         /* Call SIP log handler */
         if (bLoggingEnabled)
         {
            voicePktcblHandleSiplog( rxBuf, rxCnt );
         }

         /* Save the call trace if there's a call-id */
         voicePktcblUpdateCallTrace( rxBuf );
#endif /* BRCM_PKTCBL_SUPPORT */
      }
      else
      {
         /* this is a reset */
         break;
      }
   }

   /* close the socket */
   sigLogUdpSocketClose( &sigLogSocket );
}

/*
*****************************************************************************
** FUNCTION:      voiceCmSigLogSetup
**
** PURPOSE:       Setups the signaling logger.
**
** PARAMETERS:
**
** RETURNS:       TRUE if setup was successful, otherwise FALSE.
**
** NOTE:          This MUST be done prior to attempting to launch the
**                Call Manager as the information is required on boot up.
*****************************************************************************
*/
BOS_BOOL voiceCmSigLogSetup( void )
{
   BOS_BOOL result = BOS_TRUE;
   char ipFamily[MAX_STR] = {0};

   /* Determine IP family */
   voiceCmsAcquireLock();
   dalVoice_GetIpFamily( NULL, (char*)ipFamily, MAX_STR);
   voiceCmsReleaseLock();

   /* Set the IP address */
#if VOICE_IPV6_SUPPORT
   if ( !strcmp(ipFamily, MDMVS_IPV6) )
   {
      if ( BOS_STATUS_OK != bosIpAddrCreateFromStr( "::1",
                              &gCfgBlkDefault.sys.xtl.loc.debug.pktLog.ipPort.addr ) )
      {
         voiceLogErr( "Error creating IPv6 loopback BOS_IP_ADDRESS" );
         result = BOS_FALSE;
      }
   }
   else
#endif
   {
      if ( BOS_STATUS_OK != bosIpAddrCreateFromStr( "127.0.0.1",
                              &gCfgBlkDefault.sys.xtl.loc.debug.pktLog.ipPort.addr ) )
      {
         voiceLogErr( "Error creating IPv4 loopback BOS_IP_ADDRESS" );
         result = BOS_FALSE;
      }
   }

   if ( result )
   {
      char szIp[MAX_STR] = {0};
      bosIpAddrGetStr( &gCfgBlkDefault.sys.xtl.loc.debug.pktLog.ipPort.addr,
                       szIp,
                       sizeof(szIp) );

      /* Set the port */
      gCfgBlkDefault.sys.xtl.loc.debug.pktLog.ipPort.uPort = CCTK_SIP_LOG_PORT;

      /* Open the socket */
      if ( sigLogUdpSocketOpen( &gCfgBlkDefault.sys.xtl.loc.debug.pktLog.ipPort.addr,
                                gCfgBlkDefault.sys.xtl.loc.debug.pktLog.ipPort.uPort,
                                &sigLogSocket )  != BOS_STATUS_OK )
      {
         voiceLogErr( "failed opening UDP socket at [%s:%u]",
                         szIp,
                         gCfgBlkDefault.sys.xtl.loc.debug.pktLog.ipPort.uPort );
      }
      else
      {
         voiceLogInfo( "SIP Logging listening at [%s:%u]",
                        szIp,
                        gCfgBlkDefault.sys.xtl.loc.debug.pktLog.ipPort.uPort );
      }
   }

   return result;
}

/*
*****************************************************************************
** FUNCTION:      voiceCmSigLogDeinit
**
** PURPOSE:       De-initializes the signaling logger.
**
** PARAMETERS:
**
** RETURNS:       Nothing.
**
** NOTE:
**
*****************************************************************************
*/
void voiceCmSigLogDeinit( void )
{
   memset( &gCfgBlkDefault.sys.xtl.loc.debug.pktLog.ipPort,
           0,
           sizeof( CCTKIPPORT ) );
   sigLogUdpSocketClose( &sigLogSocket );

   /* stop the SIP Log task now */
   if ( sigLogTaskId )
   {
      bosTaskProceedToShutdown( &sigLogTaskId );
      bosTaskWaitForDone( &sigLogTaskId );
      bosTaskDestroy( &sigLogTaskId );

      sigLogTaskId = 0;
   }
}

/*
*****************************************************************************
** FUNCTION:   sigLogUdpSocketOpen
**
** PURPOSE:    Open UDP socket.
**
** PARAMETERS: pAddr       (in)  Local address to open
**             localPort   (in)  Local port of socket.
**             sd          (out) Socket descriptor.
**
** RETURNS:    BOS_STATUS_OK or error code
**
*****************************************************************************
*/
static BOS_STATUS sigLogUdpSocketOpen
(
   BOS_IP_ADDRESS  *pAddr,
   BOS_UINT16      localPort,
   BOS_SOCKET      *sd
)
{
   int                  optval;
   BOS_STATUS           status;
   BOS_IP_ADDRESS_TYPE  ipAddrType;
   int                  bosSocketType;

   if ( !pAddr || localPort == 0 )
   {
      voiceLogErr( "Invalid params, localPort=%u", localPort );
      return BOS_STATUS_ERR;
   }

   ipAddrType = bosIpAddrGetType( pAddr );
   switch ( ipAddrType )
   {
#if VOICE_IPV6_SUPPORT
      case BOS_IPADDRESS_TYPE_V6:
         voiceLogDebug( "Opening V6 socket." );
         bosSocketType = BOS_SOCKET_AF_INET6;
         break;
#endif
      case BOS_IPADDRESS_TYPE_V4:
         voiceLogDebug( "Opening V4 socket." );
         bosSocketType = BOS_SOCKET_AF_INET;
         break;
      default:
         voiceLogErr( "bad type Opening socket." );
         return BOS_STATUS_ERR;
   }

   /*
   ** Create the socket
   */
   if ( BOS_STATUS_OK != bosSocketCreate( bosSocketType , BOS_SOCKET_DGRAM, 0, sd ))
   {
      voiceLogErr( "Failed to create socket." );
      return BOS_STATUS_ERR;
   }

   /*
   ** Set socket options so that its address can be re-used
   */
   optval = 1;
   if ( BOS_STATUS_OK != bosSocketSetOption( sd,
                                             BOS_SOCKET_SOL_SOCKET,
                                             BOS_SOCKET_SO_REUSEADDR,
                                             (char *)&optval,
                                             sizeof( optval )))
   {
      voiceLogErr( "Failed to set BOS_SOCKET_SO_REUSEADDR option." );
   }

   /*
   ** Set socket options so that its port can be re-used
   */
   optval = 1;
   if ( BOS_STATUS_OK != bosSocketSetOption( sd,
                                             BOS_SOCKET_SOL_SOCKET,
                                             BOS_SOCKET_SO_REUSEPORT,
                                             (char *)&optval,
                                             sizeof( optval )))
   {
      voiceLogErr( "Failed to set BOS_SOCKET_SO_REUSEPORT option." );
   }


   /* bind socket */
   status = bosSocketBindIp( sd, 0, pAddr, localPort );
   if ( status != BOS_STATUS_OK )
   {
      voiceLogErr( "Failed to bind the socket." );
      bosSocketClose( sd );
      return BOS_STATUS_ERR;
   }
   else
   {
      char    ipstr[64];

      bosIpAddrGetStr(pAddr, ipstr, sizeof(ipstr));
      voiceLogDebug( "Bind to ip = %s, port %d", ipstr, localPort );
   }

   return ( BOS_STATUS_OK );
}


/*
*****************************************************************************
** FUNCTION:   sigLogUdpSocketRecv
**
** PURPOSE:    Receive UDP socket
**
** PARAMETERS: udpSock  - udp socket port
**             buf      - pointer to receive buffer
**             length   - length of receive buffer
**             rAddr    - pointer to remote udp socket address (in host-byte order)
**             rPort    - pointer to remote udp socket port (in host-byte order)
**             nRxBytes - number of received bytes
**
** RETURNS:    BOS_STATUS_OK or error code
**
*****************************************************************************
*/
static BOS_STATUS sigLogUdpSocketRecv
(
   BOS_SOCKET      *udpSock,
   char            *buf,
   int             length,
   BOS_IP_ADDRESS  *raddr,
   BOS_UINT16      *rport,
   int             *nRxBytes
)
{
   int               flags    = 0;
   BOS_STATUS        status;

   /* Receive the packet */
   *nRxBytes = 0;
   status = bosSocketRecvFromIp( udpSock,
                                 buf,
                                 length,
                                 flags,
                                 raddr,
                                 rport,
                                 (size_t *)nRxBytes );

   if ( status != BOS_STATUS_OK )
   {
      voiceLogErr( "error returned by bosSocketReceiveFrom." );
      return ( BOS_STATUS_ERR );
   }

   return ( BOS_STATUS_OK );
}


/*
*****************************************************************************
** FUNCTION:   sigLogUdpSocketClose
**
** PURPOSE:    Close UDP socket
**
** PARAMETERS: sockDesc - udp socket description
**
** RETURNS:    BOS_STATUS_OK or error code
**
*****************************************************************************
*/
static BOS_STATUS sigLogUdpSocketClose( BOS_SOCKET *sockDesc )
{
   BOS_STATUS status;

   status = bosSocketClose( sockDesc );
   if (status != BOS_STATUS_OK)
   {
      voiceLogErr( "error returned by bosSocketClose." );
      return ( BOS_STATUS_ERR );
   }

   return ( BOS_STATUS_OK );
}
