/****************************************************************************
*
* <:copyright-BRCM:2014:proprietary:voice
* 
*    Copyright (c) 2014 Broadcom 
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
*    Description:
*
*      Sound playing/recording task.   
*    
****************************************************************************/
/* ---- Include Files ---------------------------------------- */
#include <sndapi.h>

#include <sys/time.h>
#include <unistd.h>
#include <string.h>

#include <bosTask.h>
#include <bosMutex.h>
#include <xchgAssert.h>
#include <endpoint_api.h>
#include <codec.h>
#include <voiceCfg.h>
#include <voiceLog.h> /* include file for voice logging. */

/* ---- Private Constants and Types -------------------------- */
#define SOUND_TASK_NAME          "SNDT"

#define SOUND_TASK_STACKSIZE     ( 4 * 1024 )

#define SOUND_TASK_PRIORITY  MTA_TASK_DATA    

#define MAX_BUFFER_LENGTH 640

#define MSEC_CONVERSION 1000
/* Timer interval Thread sleeps between packet burst in msec */
#define SLEEP_INTERVAL  60

#define SND_SHUTDOWN_PEND 1
#define SND_SHUTDOWN_ACK  2

typedef struct
{
   UINT8 bytesPerFrame;       /* Size of a base frame */
   UINT8 msecPerFrame;        /* Rate of a base frame */
   UINT8 samplesPerMsec;      /* 8 for narrow band codec, and 16 for wide band codec */
} SOUNDFORMAT;

typedef struct
{
   BOOL outputEnabled;
   BOOL inputEnabled;
   BOOL deleteConnection;
   UINT16 seq;
   UINT32 ts;
   UINT32 ssrc;
   UINT8  pt;
   UINT32 tsInterval;       /* Samples of a super packet, i.e, increment of time stamp between 2 RTP packets */
   UINT32 pktSize;          /* Super packet size in bytes, i.e, payload size of each RTP packet */
   UINT8  pktPeriod;        /* Super packet size in ms */
   UINT32 lastPacketTime;   /* Time when last packet was sent */ 
   const  UINT8* buffer;
   UINT32 bufferLen;
   UINT32 currentPos;
   UINT32 repCount;
   UINT32 repTime;
   ENDPT_STATE* endptObjStatep;
   SNDCB sndCBp;
} SNDPROP;

typedef struct
{
  RTPPACKET RTPheader;
  UINT8 RTPdata[MAX_BUFFER_LENGTH];
} RTPDATA;

typedef struct
{
   SOUNDFORMAT soundFormat;
   UINT8 rtpPayloadType;
   CODEC_TYPE eptCodec;
} CODEC_ATTRIBUTE;

/* ---- Private Variables ------------------------------------ */

/* This table is used to define format attributes of a supported codec */
static const CODEC_ATTRIBUTE codecAttributeTable[] =
{
   { {20, 30, 8}, 4,   CODEC_G7231_53 },
   { {24, 30, 8}, 4,   CODEC_G7231_63 },
   { {10, 5,  8}, 97,  CODEC_G726_16  },
   { {15, 5,  8}, 98,  CODEC_G726_24  },
   { {20, 5,  8}, 2,   CODEC_G726_32  },
   { {25, 5,  8}, 99,  CODEC_G726_40  },
   { {10, 10, 8}, 18,  CODEC_G729     },
   { {40, 5,  8}, 0,   CODEC_PCMU     },
   { {40, 5,  8}, 8,   CODEC_PCMA     },
  /* { {80, 5,  8}, 100, CODEC_LINPCM128}, */
   { {0,  0,  0}, 0,   CODEC_NULL     }    /* This line is required to indicate the end of the list */
};

static BOS_TASK_ID gSndTaskId;
static SNDPROP sndProp[VOICE_MAX_CNX];

/* sndPropMutux to protect sndProp array */
static BOS_MUTEX sndPropMutex;

/* ---- Private Function Prototypes -------------------------- */
static SNDSTATUS sndOutOpen( int streamId, SNDOPENDESC *sndOpenDescp );
static SNDSTATUS sndOutWrite( int streamId, const UINT8* buffer, unsigned int length );
static SNDSTATUS sndOutReset( int streamId );
static SNDSTATUS sndOutClose( int streamId );

static void sndTimerTaskMain( BOS_TASK_ARG taskArg );

/* ---- Public Variables ------------------------------------ */

/* ---- Functions -------------------------------------------- */

/*****************************************************************************
*
*  FUNCTION:   sndInit
*
*  PURPOSE:    Initialize the SND module
*
*  PARAMETERS:
*    None
*
*  RETURNS:    SND_STATUS_SUCCESS or error code
*
*  NOTES:
*
*****************************************************************************/
SNDSTATUS sndInit( )
{
   BOS_STATUS status;
   int streamId;

   VOICE_LOGDEBUG(( "sndInit()" ));

   for( streamId=0; streamId < VOICE_MAX_CNX; streamId++ )
   {
      memset( &sndProp[streamId], 0, sizeof(SNDPROP) );
   }

   status = bosMutexCreate("sndPropMutux", &sndPropMutex );
   if ( status != BOS_STATUS_OK )
   {
      VOICE_LOG(( "sndPropMutex: Error creating mutex" ));
      return SND_STATUS_FAIL;
   }

   gSndTaskId = 0;
   status = bosTaskCreateEx( SOUND_TASK_NAME,
                             SOUND_TASK_STACKSIZE,
                             SOUND_TASK_PRIORITY,
                             0,
                             sndTimerTaskMain,
                             0,
                             0,
                             &gSndTaskId );

   if ( status != BOS_STATUS_OK )
   {
      VOICE_LOG(( "sndInit: Error creating task" ));
      return SND_STATUS_FAIL;
   }
   return SND_STATUS_SUCCESS;
}

/*****************************************************************************
*
*  FUNCTION:   sndOutPlay
*
*  PURPOSE:    Plays the given buffer on the named endpoint using the given
*              streamId as the cnxId. The endpoint connection is created and
*              the RTP stream is started with the given parameters.
*
*  PARAMETERS:
*     endptState   - [IN] pointer to the endpoint state structure
*     streamId     - [IN] stream identifier (also used as cnxId during
*                         endpoint connection creation)
*     buffer       - [IN] pointer to play data buffer
*     length       - [IN] length of the play data buffer
*     sndOpenDescp - [IN] pointer to open description structure
*     eptCodec     - [IN] play data encoding type codec type
*     pktPeriod    - [IN] packetization period to use for stream
*     rtpCode      - [IN] RTP payload type to use for stream
*     sndCallBack  - [IN] callback function for SND events
*
*  RETURNS:    SND_STATUS_SUCCESS or error code
*
*  NOTES:
*
*****************************************************************************/
SNDSTATUS sndOutPlay( ENDPT_STATE *endptState,
                      int streamId,
                      const UINT8 *buffer,
                      unsigned int length,
                      CODEC_TYPE   eptCodec,
                      UINT8        pktPeriod,
                      UINT8        rtpCode,
                      SNDCB        sndCallBack )
{
   SNDOPENDESC   sndOpen;
   EPSTATUS      epStatus;
   EPZCNXPARAM   cnxParam;

   /* Sanity check. */
   XCHG_ASSERT(endptState != NULL);
   XCHG_ASSERT(streamId < VOICE_MAX_CNX);
   XCHG_ASSERT(streamId >= 0);
   XCHG_ASSERT(buffer != NULL);
   XCHG_ASSERT(length > 0);
   XCHG_ASSERT(eptCodec != CODEC_NULL);

   /* Create endpoint connection. */
   memset( &cnxParam, 0, sizeof(cnxParam) );
   cnxParam.mode = EPCNXMODE_RCVO;
   cnxParam.cnxParmList.send.numCodecs = 1;
   cnxParam.cnxParmList.send.numPeriods = 1;
   cnxParam.cnxParmList.send.codecs[0].type = eptCodec;
   cnxParam.cnxParmList.send.codecs[0].rtpPayloadType = rtpCode;
   cnxParam.cnxParmList.send.period[0] = pktPeriod;
   cnxParam.cnxParmList.recv.numCodecs = 1;
   cnxParam.cnxParmList.recv.numPeriods = 1;
   cnxParam.cnxParmList.recv.codecs[0].type = eptCodec;
   cnxParam.cnxParmList.recv.codecs[0].rtpPayloadType = rtpCode;
   cnxParam.cnxParmList.recv.period[0] = pktPeriod;
   cnxParam.namedPhoneEvts = 0;
   cnxParam.echocancel = TRUE;
   cnxParam.silence = FALSE;
   cnxParam.dataMode = 0;

   epStatus = vrgEndptCreateConnection( endptState, streamId, &cnxParam );
   
   if ( epStatus != EPSTATUS_SUCCESS )
   {
      VOICE_LOG(( "SND: Failed to create connection %d, err %d", streamId,
            epStatus ));
      return SND_STATUS_FAIL;
   }

   /* Configure SND properties and setup the RTP stream. */
   sndOpen.eptCodec = eptCodec;
   sndOpen.pktPeriod = pktPeriod;
   sndOpen.rtpCode = rtpCode;
   sndOpen.endptObjStatep = endptState;
   sndOpen.sndCallBack = sndCallBack;

   if ( sndOutOpen( streamId, &sndOpen ) != SND_STATUS_SUCCESS )
   {
      VOICE_LOG(( "SND: Failed to initialize SND properties %d", streamId ));
      vrgEndptDeleteConnection( endptState, streamId );
      return SND_STATUS_FAIL;
   }

   bosMutexAcquire( &sndPropMutex );
   sndProp[streamId].deleteConnection = TRUE;
   bosMutexRelease( &sndPropMutex );

   /* Start playing the stream. */
   if ( sndOutWrite( streamId, buffer, length ) != SND_STATUS_SUCCESS )
   {
      VOICE_LOG(( "SND: Failed to play annoucement"));
      vrgEndptDeleteConnection( endptState, streamId );
      return SND_STATUS_FAIL;
   }

   return SND_STATUS_SUCCESS;
}

/*****************************************************************************
*
*  FUNCTION:   sndOutStop
*
*  PURPOSE:    Stops the currently playing announcement on the given endpoint
*              and with given streamId.
*
*  PARAMETERS:
*     streamId     - [IN] stream identifier (also used as cnxId during
*                         endpoint connection deletion)
*
*  RETURNS:    SND_STATUS_SUCCESS or error code
*
*  NOTES:
*
*****************************************************************************/
SNDSTATUS sndOutStop( int streamId )
{
   SNDSTATUS sndStatus = SND_STATUS_SUCCESS;

   VOICE_LOGDEBUG(( "sndOutStop()" ));

   /* Sanity check. */
   XCHG_ASSERT( (streamId < VOICE_MAX_CNX) &&
                (streamId >= 0));

   /* Stop playback. */
   if( sndOutReset(streamId) != SND_STATUS_SUCCESS )
   {
      VOICE_LOG(( "SND: Failed to stop stream %d", streamId ));
      sndStatus = SND_STATUS_FAIL;
   }

   bosMutexAcquire( &sndPropMutex );
   if( sndProp[streamId].deleteConnection == TRUE )
   {
      /* Here we are explicitly saving the pointer (ENDPT_STATE*) so the
       * mutex can be freed before calling the endpoint API.
       */
      ENDPT_STATE* endptObjStatep = sndProp[streamId].endptObjStatep;
      bosMutexRelease( &sndPropMutex );
      /* Delete the connection. */
      if( vrgEndptDeleteConnection(endptObjStatep, streamId)
         != EPSTATUS_SUCCESS )
      { 
         VOICE_LOG(( "SND: Failed to delete stream %d", streamId ));
         sndStatus = SND_STATUS_FAIL;
      }
   }
   else
   {
      bosMutexRelease( &sndPropMutex );
   }
   
   /* Close stream. */
   if( sndOutClose(streamId) != SND_STATUS_SUCCESS )
   {
      VOICE_LOG(( "SND: Failed to close stream %d", streamId ));
      sndStatus = SND_STATUS_FAIL;
   }

   return sndStatus;
}

/*****************************************************************************
*
*  FUNCTION:   sndOutOpen
*
*  PURPOSE:    Opens a stream for playback
*
*  PARAMETERS:
*     streamId     - [IN] stream identifier
*     sndOpenDescp - [IN] pointer to open description structure
*
*  RETURNS:    SND_STATUS_SUCCESS or error code
*
*  NOTES:
*
*****************************************************************************/
static SNDSTATUS sndOutOpen( int streamId, SNDOPENDESC *sndOpenDescp )
{
   int i = 0;
   UINT16 n = 0;
   BOOL formatMatch = FALSE;
   CODEC_TYPE eptCodec = CODEC_NULL;
   UINT8 rtpCode;
   struct timeval tv;
   VOICE_LOGDEBUG(( "sndOutOpen()" ));

   XCHG_ASSERT(streamId < VOICE_MAX_CNX && streamId >= 0);

   bosMutexAcquire( &sndPropMutex );
   if ( (sndProp[streamId].outputEnabled || sndProp[streamId].inputEnabled) || (sndProp[streamId].buffer != NULL) )
   {
        VOICE_LOGINFO(( "sndOutOpen: Playing/recording in progress for stream %d", streamId ));
        VOICE_LOGINFO(( "outputEnabled = %d, inputEnabled= %d, buff =%p\n",  \
                 sndProp[streamId].outputEnabled, \
                 sndProp[streamId].inputEnabled, \
                 sndProp[streamId].buffer ));
        bosMutexRelease( &sndPropMutex );
        return SND_STATUS_INPROGRESS;
   }
   bosMutexRelease( &sndPropMutex );
   
   eptCodec = sndOpenDescp->eptCodec;
   rtpCode = sndOpenDescp->rtpCode;

   if ( eptCodec == CODEC_NULL )
   {
      VOICE_LOG(( "sndOutOpen: NULL codec" ));
      return SND_STATUS_UNSUPPORTED_FORMAT;
   }

   /* Search the codecFormatTable to find eptCodec and get its attributes */
   while ( codecAttributeTable[i].eptCodec != CODEC_NULL )
   {
      if ( codecAttributeTable[i].eptCodec == eptCodec && codecAttributeTable[i].rtpPayloadType == rtpCode )
      {
         bosMutexAcquire( &sndPropMutex );
         sndProp[streamId].pt = codecAttributeTable[i].rtpPayloadType;
         /* We assume the pktPeriod from the caller must be x times of 10 msec */
         n = sndOpenDescp->pktPeriod / codecAttributeTable[i].soundFormat.msecPerFrame;
         n = (n == 0) ? 1 : n;
         sndProp[streamId].pktPeriod = n * codecAttributeTable[i].soundFormat.msecPerFrame; 
         sndProp[streamId].pktSize = n * codecAttributeTable[i].soundFormat.bytesPerFrame;
         sndProp[streamId].tsInterval = sndProp[streamId].pktPeriod * codecAttributeTable[i].soundFormat.samplesPerMsec;
         formatMatch = TRUE;
         bosMutexRelease( &sndPropMutex );
         break;
      }
      i++;
   }
   
   if ( !formatMatch )
   {   
      VOICE_LOG(( "sndOutOpen: Codec %d not supported", eptCodec ));
      return SND_STATUS_UNSUPPORTED_FORMAT;
   }
               
   bosMutexAcquire( &sndPropMutex );
   sndProp[streamId].sndCBp = sndOpenDescp->sndCallBack;
   sndProp[streamId].endptObjStatep = sndOpenDescp->endptObjStatep;
   sndProp[streamId].seq = 0;
   sndProp[streamId].ts = 0;
   sndProp[streamId].ssrc = rand();
   sndProp[streamId].deleteConnection = FALSE;

   memset(&tv, 0, sizeof(struct timeval));
   gettimeofday(&tv,NULL);
   /* convert the time to  msec and subtract 60ms interval for initial burst */   
   sndProp[streamId].lastPacketTime = (((tv.tv_sec * MSEC_CONVERSION) + (tv.tv_usec/MSEC_CONVERSION)) - SLEEP_INTERVAL);

   bosMutexRelease( &sndPropMutex );

   return SND_STATUS_SUCCESS;
}

/*****************************************************************************
*
*  FUNCTION:   sndOutWrite
*
*  PURPOSE:    Sends a data block to the specified stream for playback
*
*  PARAMETERS:
*     streamId     - [IN] stream identifier
*     buffer       - [IN] pointer to play data buffer
*     length       - [IN] length of the play data buffer
*
*  RETURNS:    SND_STATUS_SUCCESS or error code
*
*  NOTES:
*
*****************************************************************************/
static SNDSTATUS sndOutWrite( int streamId, const UINT8* buffer, unsigned int length )
{
   UINT8  *buf = NULL;
   VOICE_LOGDEBUG(( "SND: sndOutWrite"));

   XCHG_ASSERT(streamId < VOICE_MAX_CNX && streamId >= 0);

   bosMutexAcquire( &sndPropMutex );
   if ( sndProp[streamId].buffer )
   {
      /* Todo: The sound module can potentialy store many buffers
       * However the current implementation prevents multiple buffer
       * To prevent memory leaks don't overwrite the previous pointer and
       * simply return FAIL */
      VOICE_LOG(( "sndOutWrite: Already contains buffer %p", sndProp[streamId].buffer ));
      bosMutexRelease( &sndPropMutex );
      return SND_STATUS_FAIL;
   }
   
   /* allocate memory */
   buf = (UINT8 *)malloc(length);
   if (buf == NULL)
   {
      VOICE_LOGERROR(("failed to allocate memory"));
      bosMutexRelease(&sndPropMutex);
      return SND_STATUS_FAIL;
   }
   
   /* copy the buffer */
   memcpy (buf, buffer, length);

   sndProp[streamId].outputEnabled = TRUE;
   sndProp[streamId].buffer = buf;
   sndProp[streamId].bufferLen = length;
   sndProp[streamId].currentPos = 0;
   bosMutexRelease( &sndPropMutex );

   return SND_STATUS_SUCCESS;
}

/*****************************************************************************
*
*  FUNCTION:   sndOutPause
*
*  PURPOSE:   Pause playback of the output
*
*  PARAMETERS:
*     streamId     - [IN] stream identifier
*
*  RETURNS:    SND_STATUS_SUCCESS or error code
*
*  NOTES:
*
*****************************************************************************/
SNDSTATUS sndOutPause( int streamId )
{
   VOICE_LOGDEBUG(( "SND: sndOutPause"));

   XCHG_ASSERT(streamId < VOICE_MAX_CNX && streamId >= 0);

   bosMutexAcquire( &sndPropMutex );
   sndProp[streamId].outputEnabled = FALSE;
   bosMutexRelease( &sndPropMutex );


   return SND_STATUS_SUCCESS;
}

/*****************************************************************************
*
*  FUNCTION:   sndOutRestart
*
*  PURPOSE:    Resumes playback of a stream that had been paused
*
*  PARAMETERS:
*     streamId     - [IN] stream identifier
*
*  RETURNS:    SND_STATUS_SUCCESS or error code
*
*  NOTES:
*
*****************************************************************************/
SNDSTATUS sndOutRestart( int streamId )
{
   struct timeval tv;
   VOICE_LOGDEBUG(( "SND: sndOutRestart"));

   XCHG_ASSERT(streamId < VOICE_MAX_CNX && streamId >= 0);

   memset(&tv, 0, sizeof(struct timeval));
   gettimeofday(&tv,NULL);
   bosMutexAcquire( &sndPropMutex );
   /* convert the time to msec and subtract 60ms interval for initial burst */   
   sndProp[streamId].lastPacketTime = (((tv.tv_sec * MSEC_CONVERSION) + (tv.tv_usec/MSEC_CONVERSION)) - SLEEP_INTERVAL);
   sndProp[streamId].outputEnabled = TRUE;
   bosMutexRelease( &sndPropMutex );

   return SND_STATUS_SUCCESS;
}

/*****************************************************************************
*
*  FUNCTION:   sndOutReset
*
*  PURPOSE:    Stops playback and instructs the driver to return all data buffers
*
*  PARAMETERS:
*     streamId     - [IN] stream identifier
*
*  RETURNS:    SND_STATUS_SUCCESS or error code
*
*  NOTES:
*
*****************************************************************************/
static SNDSTATUS sndOutReset( int streamId )
{
   VOICE_LOGDEBUG(( "SND: sndOutReset"));

   XCHG_ASSERT(streamId < VOICE_MAX_CNX && streamId >= 0);

   bosMutexAcquire( &sndPropMutex );
   sndProp[streamId].repCount = 0;
   sndProp[streamId].repTime = 0;
   sndProp[streamId].outputEnabled = FALSE;

   /* free memory */
   if( sndProp[streamId].buffer != NULL )
   {
      free( (UINT8 *)sndProp[streamId].buffer );
   }
   sndProp[streamId].buffer = NULL;
   bosMutexRelease( &sndPropMutex );

   return SND_STATUS_SUCCESS;
}

/*****************************************************************************
*
*  FUNCTION:   sndOutRepeat
*
*  PURPOSE:    Repeat the playback of a stream 
*
*  PARAMETERS:
*     streamId     - [IN] stream identifier
*     cnt          - [IN] repetition count
*     rTime        - [IN] repetition time in msec
*
*  RETURNS:    SND_STATUS_SUCCESS or error code
*
*  NOTES:
*
*****************************************************************************/
SNDSTATUS sndOutRepeat( int streamId, int cnt, int rTime )
{
   VOICE_LOGDEBUG(( "SND: sndOutRepeat"));

   XCHG_ASSERT(streamId < VOICE_MAX_CNX && streamId >= 0);

   bosMutexAcquire( &sndPropMutex );
   sndProp[streamId].repCount = cnt;
   sndProp[streamId].repTime = rTime;
   bosMutexRelease( &sndPropMutex );

   return SND_STATUS_SUCCESS;
}
/*****************************************************************************
*
*  FUNCTION:   sndOutClose
*
*  PURPOSE:    Closes a stream for playback
*
*  PARAMETERS:
*     streamId     - [IN] stream identifier
*
*  RETURNS:    SND_STATUS_SUCCESS or error code
*
*  NOTES:
*
*****************************************************************************/
static SNDSTATUS sndOutClose( int streamId )
{
   VOICE_LOGDEBUG(( "SND: sndOutClose"));

   XCHG_ASSERT(streamId < VOICE_MAX_CNX && streamId >= 0);

   bosMutexAcquire( &sndPropMutex );
   if ( sndProp[streamId].buffer )
   {
      bosMutexRelease( &sndPropMutex );
      return SND_STATUS_INPROGRESS;
   }
   
   sndProp[streamId].outputEnabled = FALSE;
   bosMutexRelease( &sndPropMutex );

   return SND_STATUS_SUCCESS;
}


/*****************************************************************************
*
*  FUNCTION:   makeRtpPacket
*
*  PURPOSE:    Prepare the RTP packet
*              
*  PARAMETERS:
*     rtpPacket    - [IN] pointer to RTPDATA
*     streamId     - [IN] stream identifier
*     len          - [IN] length of rtpPacket data
*  RETURNS:
*     None
*
*  NOTES:
*
*****************************************************************************/
void makeRtpPacket( RTPDATA* rtpPacket, int streamId, unsigned int len)
{
   bosMutexAcquire( &sndPropMutex );

   rtpPacket->RTPheader.version = 2;
   rtpPacket->RTPheader.p = 0;
   rtpPacket->RTPheader.x = 0;
   rtpPacket->RTPheader.cc = 0;
   rtpPacket->RTPheader.m = 0;
   rtpPacket->RTPheader.pt = sndProp[streamId].pt;
   
   RTPPACKET_SET_SEQNUM( &(rtpPacket->RTPheader), sndProp[streamId].seq );
   RTPPACKET_SET_TIMESTAMP( &(rtpPacket->RTPheader), sndProp[streamId].ts );
   RTPPACKET_SET_SSRC( &(rtpPacket->RTPheader), sndProp[streamId].ssrc );
   
   /* Increment ts by the number of samples per sndProp[streamId].pktPeriod ms */
   sndProp[streamId].ts += sndProp[streamId].tsInterval;

   /* Increment seq */
   sndProp[streamId].seq++;
   
   memcpy( rtpPacket->RTPdata, &sndProp[streamId].buffer[sndProp[streamId].currentPos], len );
   
   bosMutexRelease( &sndPropMutex );

}

/*****************************************************************************
*
*  FUNCTION:   sndTimerTaskMain
*
*  PURPOSE:    The 10ms timer task that generates the RTP packets
*              and sends them to the endpoint module
*
*  PARAMETERS:
*     None
*
*  RETURNS:
*     None
*
*  NOTES:
*
*****************************************************************************/
static void sndTimerTaskMain( BOS_TASK_ARG taskArg )
{
   VOICE_LOGDEBUG(( "SND: sndTimerTaskMain\n" ));
   
   while( 1 )
   {
      int streamId;
      unsigned int curTimeInMSec = 0;
      struct timeval tv;

      memset(&tv, 0, sizeof(struct timeval));
      gettimeofday(&tv, NULL);
      /* current time in msec */
      curTimeInMSec = ((tv.tv_sec * MSEC_CONVERSION) + (tv.tv_usec/MSEC_CONVERSION));
      
      for ( streamId = 0; streamId < VOICE_MAX_CNX; streamId++ )
      {
         bosMutexAcquire( &sndPropMutex );
         if ( sndProp[streamId].outputEnabled &&
             sndProp[streamId].currentPos < sndProp[streamId].bufferLen &&
             sndProp[streamId].buffer )
         {
            while ( sndProp[streamId].lastPacketTime < curTimeInMSec )
            {
               RTPDATA rtpPacket;
               EPPACKET epPacket;
               ENDPT_STATE* endptObjStatep;
               unsigned int len;
               
               /* The stream is enabled and there is still some data available
                * in the buffer. Get number of bytes of a RTP packet */
               if ( (sndProp[streamId].bufferLen - sndProp[streamId].currentPos)
                     < sndProp[streamId].pktSize )
               {
                  len = sndProp[streamId].bufferLen - sndProp[streamId].currentPos;
               }
               else
               {
                  len = sndProp[streamId].pktSize;
               }

               if ( len ==  0 )
               {
                  /* There is no data to be sent  */
                  sndProp[streamId].currentPos = sndProp[streamId].bufferLen;
                  break;
               }
               
               /* There is still data available for a RTP packet */
               bosMutexRelease( &sndPropMutex );
               /* Make the RTP packet */
               makeRtpPacket( &rtpPacket, streamId, len);
               bosMutexAcquire( &sndPropMutex );
               epPacket.mediaType = EPMEDIATYPE_RTP;
               epPacket.packetp = &rtpPacket;
               endptObjStatep = sndProp[streamId].endptObjStatep;
               bosMutexRelease( &sndPropMutex );
               
               /* send RTP packet to the endpoint module */
               vrgEndptPacket( endptObjStatep, streamId, (EPPACKET *)&epPacket, len + sizeof(RTPPACKET), 0);
               bosMutexAcquire( &sndPropMutex );

               /* Increment the current buffer read position */
               sndProp[streamId].currentPos += len;
               sndProp[streamId].lastPacketTime += sndProp[streamId].pktPeriod;
            }

            /* If the current read position meets or exeeds the buffer cleanup. */
            if ( sndProp[streamId].currentPos >= sndProp[streamId].bufferLen )
            {
               if( sndProp[streamId].repCount > 0)  
               {
                  sndProp[streamId].repCount -= 1;
                  sndProp[streamId].currentPos = 0;
                  sndProp[streamId].lastPacketTime =(((tv.tv_sec * MSEC_CONVERSION) + (tv.tv_usec/MSEC_CONVERSION)) + (sndProp[streamId].repTime) );
                  bosMutexRelease( &sndPropMutex );
                  usleep(SLEEP_INTERVAL * MSEC_CONVERSION); 
                  bosMutexAcquire( &sndPropMutex );
               }
               else
               {
                  /* free memory */
                  if ( sndProp[streamId].buffer != NULL )
                  {
                     free( (UINT8 *)sndProp[streamId].buffer );
                     sndProp[streamId].buffer = NULL;
                  }

                  if( sndProp[streamId].deleteConnection )
                  {
                     ENDPT_STATE* endptObjStatep;
                     endptObjStatep = sndProp[streamId].endptObjStatep;
                     bosMutexRelease( &sndPropMutex );


                     if( vrgEndptDeleteConnection( endptObjStatep, streamId) != EPSTATUS_SUCCESS )
                     {
                        VOICE_LOG(( "SND: Failed to delete stream %d", streamId ));
                     }
                     bosMutexAcquire( &sndPropMutex );
                     sndProp[streamId].deleteConnection = FALSE; 
                     sndProp[streamId].outputEnabled = FALSE;
                  }
               }
            }
         }
         bosMutexRelease( &sndPropMutex );
         
      }

      usleep(SLEEP_INTERVAL * MSEC_CONVERSION); /* 60 millisecond */
   }/* while (1) */
}


/*
*****************************************************************************
** FUNCTION:   sndDeinit
**
** PURPOSE:    SND module deinit - call once during system shutdown.
**
** PARAMETERS: None.
**
** RETURNS:    Nothing.
**
** NOTE:       It is assumed that this function is only called after the
**             task has been notified of a pending application reset, and it
**             has acknowledged the notification. This implies that the
**             task is currently blocked, waiting to be resumed so that they may
**             complete the shutdown procedure.
**
**             It is also assumed that no task is currently blocked on any OS
**             resource that was created in the module initialization functions.
**
*****************************************************************************
*/
void sndDeinit( void )
{
   VOICE_LOGDEBUG(( "sndDeinit()" ));

   if ( BOS_STATUS_OK != bosMutexDestroy( &sndPropMutex ))
   {
      VOICE_LOG(( "sndPropMutex failed to destroy" ));
   }

   /* Shutdown task */
   if ( gSndTaskId != 0 )
   {
      /* the task should be blocked in the reset-acknowledgement state.
       * Advance the task to the reset-active state. This will cause the task to
       * resume operation. In this state, the task should perform any operations
       * required for proper shutdown before exiting from its main task function. */
      bosTaskProceedToShutdown( &gSndTaskId );

      /* Wait for the task to complete de-initialization */
      VOICE_LOGDEBUG(( "sndDeinit() - Waiting for snd task to de-init..." ));
      bosTaskWaitForDone( &gSndTaskId );
      VOICE_LOGDEBUG(( "sndDeinit() - snd task de-initialized" ));

      /* Cleanup task */
      bosTaskDestroy( &gSndTaskId );

      gSndTaskId = 0;
   }
}
