/***************************************************************************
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
*****************************************************************************
*    Description:
*
*    Voice Announcement API
*
****************************************************************************/
#include <vasapi.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netinet/in.h>
#include <stddef.h>
#include <sys/stat.h>

#include <sndapi.h>
#include <vrgEndpt.h>
#include <voiceLog.h>

/* codec types in wave file */
typedef enum
{
   /* WAV_LINPCM = 1, */
   WAV_PCMA   = 6,
   WAV_PCMU   = 7,
   WAV_LAST

} WAVCODEC_TYPE;

/* codec map for wave codec and Broadcom's codec type*/
typedef struct WAVEPT_CODEC_MAP
{
   WAVCODEC_TYPE wavCodec;
   CODEC_TYPE    eptCodec;
   UINT8         rtpPayloadType;

} WAVEPT_CODEC_MAP;

/* codec types and codec types in RTP header */
static WAVEPT_CODEC_MAP wavEptCodecMap[] =
{
   /* { WAV_LINPCM, CODEC_LINPCM128, RTP_PAYLOAD_LINPCM128 }, */
   { WAV_PCMA,   CODEC_PCMA,      RTP_PAYLOAD_PCMA      },
   { WAV_PCMU,   CODEC_PCMU,      RTP_PAYLOAD_PCMU      },
   { WAV_LAST,   0,               0                     }
};

/* vas properties struct */
static VASPROP vasProp;


/*****************************************************************************
*
*  FUNCTION:   isLineIdinUse
*
*  PURPOSE:    Check lineId is in use.
*
*  PARAMETERS: SINT32 lineId
*    
*
*  RETURNS:    found = index of vasProp if success
*              or found = -1 if failure
*
*  NOTES:      Caller must hold vasPropMutex.
*
*****************************************************************************/
static SINT32 isLineIdinUse( SINT32 lineId )
{
   UINT32 i;
   SINT32 found = -1;

   for(i=0; i<DESC_COUNT; i++)
   {
      /* check lineId is in use */
      if( ( lineId == vasProp.vasFileProp[i].lineId ) && ( vasProp.vasFileProp[i].inUse == TRUE ) )
      {
         found = i;
         break;
      } 
   }
   
   return found;
}

/*****************************************************************************
*
*  FUNCTION:   getFileSize
*
*  PURPOSE:    Returns the file size
*
*  PARAMETERS: filename - name of file to get the size
*
*  RETURNS:    -1 if error, otherwise the size of the file
*
*  NOTES:
*
*****************************************************************************/
static int getFileSize(const char *filename)
{
   struct stat statbuf = {0};
   int rc;

   rc = stat(filename, &statbuf);

   if (rc == 0)
   {
      return ((int) statbuf.st_size);
   }
   else
   {
      return -1;
   }
}

/*****************************************************************************
*
*  FUNCTION:   isCnxIdinUse
*
*  PURPOSE:    Check cnxId is in use.
*
*  PARAMETERS: SINT32 cnxId
*    
*
*  RETURNS:    found = index of vasProp if success
*              or found = -1 if failure
*
*  NOTES:      Caller must hold vasPropMutex.
*
*****************************************************************************/
SINT32 isCnxIdinUse( SINT32 cnxId )
{
   UINT32 i;
   SINT32 found = -1;

   for(i=0; i<DESC_COUNT; i++)
   {
      /* check cnxId is in use */
      if( ( cnxId == vasProp.vasFileProp[i].cnxId ) && ( vasProp.vasFileProp[i].inUse == TRUE ) )
      {
         found = i;
         break;
      } 
   }
  
   return found;
}

/*****************************************************************************
*
*  FUNCTION:   isThisWaveFile
*
*  PURPOSE:    Check File header for RIFF/WAV format.
*
*  PARAMETERS: pFile - File descriptor
*
*  RETURNS:    VAS_STATUS_SUCCESS or VAS_STATUS_FAIL
*
*  NOTES:
*
*****************************************************************************/
UINT32 isThisWaveFile( FILE *pFile )
{
   RIFFCHUNK riffChunk; 
   UINT8 riff[4] = { 'R', 'I', 'F', 'F' };
   UINT8 wav[4]  = { 'W', 'A', 'V', 'E' };

   /* set memory zero */
   memset((void *)&riffChunk, 0, sizeof(RIFFCHUNK));

   /* read the wav header */
   if( fread((void *)&riffChunk, sizeof(RIFFCHUNK), 1, pFile) == 0 )
   {
      VOICE_LOGERROR(("fread error"));
      return VAS_STATUS_FAIL;
   }

   /* Check for "RIFF" and "WAVE" in the first header */
   if( memcmp( riffChunk.riff, riff, sizeof(riffChunk.riff) ) ||
       memcmp( riffChunk.wav, wav, sizeof(riffChunk.wav) ) )
   {
      VOICE_LOGERROR(("File is not RIFF/WAVE format"));
      return VAS_STATUS_FAIL;
   }

   return VAS_STATUS_SUCCESS;
}

/*****************************************************************************
*
*  FUNCTION:   findSubChunk
*
*  PURPOSE:    Find the subchunk in the wave file based upon sub chunk id.
*
*  PARAMETERS: File descriptor 
*              subchunkId string
*    
*
*  RETURNS:    Length of subchunkId if found
*              0 if subchunkId is not found
*  NOTES:
*
*****************************************************************************/
UINT32 findSubChunk ( FILE *pFile, UINT8 subChunkId[] )
{
   UINT32 len = 0;
   UINT32 hopSize = 0;
   SUBCHUNK subChunk = {0};

   /* read subchunk in wav file */
   while( fread( (void *)&subChunk, sizeof(SUBCHUNK), 1, pFile ))
   {
      if ( memcmp( subChunk.subChunkId, subChunkId, sizeof(subChunk.subChunkId) ) == 0 )
      {
         len = ( ( subChunk.subChunkLen[3] << 24 ) |
                 ( subChunk.subChunkLen[2] << 16 ) |
                 ( subChunk.subChunkLen[1] << 8 ) |
                 ( subChunk.subChunkLen[0] ) );
         VOICE_LOGDEBUG(( "subChunk found: %d", len ));
         break;
      }

      /* skip the subchunk which is not required */
      hopSize = ( ( subChunk.subChunkLen[3] << 24 ) |
                  ( subChunk.subChunkLen[2] << 16 ) |
                  ( subChunk.subChunkLen[1] << 8) |
                  ( subChunk.subChunkLen[0] ) );
      VOICE_LOGDEBUG(( "hop over subchunk len %d", hopSize ));
      if ( fseek( pFile, hopSize, SEEK_CUR ) < 0 )
      {
         VOICE_LOGERROR(( "cannot fseek over hopSize=%u, errno=%d", hopSize, errno ));
         return 0;
      }
   }
   return len;
}


/*****************************************************************************
*
*  FUNCTION:   vasResume
*
*  PURPOSE:    Resume the announcement.
*
*  PARAMETERS: SINT32 cnxId
*    
*
*  RETURNS:    VAS_STATUS_SUCCESS or
*              VAS_STATUS_FAIL
*  NOTES:
*
*****************************************************************************/
VASSTATUS vasResume(SINT32 cnxId)
{
   SINT32 index = 0;

   VOICE_LOGDEBUG(("enter"));
   bosMutexAcquire( &(vasProp.vasFilePropMutex) );
   
   index = isCnxIdinUse (cnxId);
   bosMutexRelease( &(vasProp.vasFilePropMutex) );
   if (index == -1 )
   {
      VOICE_LOGERROR(("cnxId not found"));
      return VAS_STATUS_FAIL;
   }

   /* Call snd API - sndOutRestart */
   if( sndOutRestart( cnxId ) != 0)
   {
      VOICE_LOGERROR(("failed"));
      return VAS_STATUS_FAIL;
   }

   return VAS_STATUS_SUCCESS;
}


/*****************************************************************************
*
*  FUNCTION:   vasPause
*
*  PURPOSE:    Pause the announcement.
*
*  PARAMETERS: SINT32 cnxId
*    
*
*  RETURNS:    VAS_STATUS_SUCCESS or
*              VAS_STATUS_FAIL
*  NOTES:
*
*****************************************************************************/
VASSTATUS vasPause(SINT32 cnxId)
{
   SINT32 index = 0;

   VOICE_LOGDEBUG(("enter"));
   bosMutexAcquire( &(vasProp.vasFilePropMutex) );
   
   index = isCnxIdinUse (cnxId);
   bosMutexRelease( &(vasProp.vasFilePropMutex) );
   if (index == -1 )
   {
      VOICE_LOGERROR(("cnxId not found"));
      return VAS_STATUS_FAIL;
   }
   
   /* Call snd API - sndOutPause */
   if( sndOutPause( cnxId ) != 0)
   {
      VOICE_LOGERROR(("pause failed"));
      return VAS_STATUS_FAIL;
   }

   return VAS_STATUS_SUCCESS;
}


/*****************************************************************************
*
*  FUNCTION:   vasStop
*
*  PURPOSE:    Stop the announcement.
*
*  PARAMETERS: SINT32 cnxId
*    
*
*  RETURNS:    VAS_STATUS_SUCCESS or
*              VAS_STATUS_FAIL
*  NOTES:
*
*****************************************************************************/
VASSTATUS vasStop( SINT32 cnxId )
{
   SINT32 index = 0;

   VOICE_LOGDEBUG(("enter"));
   bosMutexAcquire( &(vasProp.vasFilePropMutex) );
   index = isCnxIdinUse (cnxId);
   bosMutexRelease( &(vasProp.vasFilePropMutex) );
   if (index == -1 )
   {
      VOICE_LOGDEBUG(("cnxId not found"));
      return VAS_STATUS_FAIL;
   }

   /* Call snd API - sndOutStop */
   if( sndOutStop( cnxId ) != 0)
   {
      VOICE_LOGERROR(("stop failed"));
      return VAS_STATUS_FAIL;
   }

   return VAS_STATUS_SUCCESS;
}


/*****************************************************************************
*
*  FUNCTION:   vasPlay
*
*  PURPOSE:    Play the announcement.
*
*  PARAMETERS: ENDPT_STATE endptObjState[]
*              SINT32 cnxId
*    
*
*  RETURNS:    VAS_STATUS_SUCCESS or
*              VAS_STATUS_FAIL
*  NOTES:
*
*****************************************************************************/
VASSTATUS vasPlay(ENDPT_STATE endptObjState[], SINT32 cnxId)
{
   UINT32 i;
   SINT32 index = 0;
   UINT32 len = 0;
   UINT16 codecType = 0;
   UINT32 lineId = 0;
   UINT8  *data = NULL;

   bosMutexAcquire( &(vasProp.vasFilePropMutex) );
   
   /* check cnxId is in use */
   index = isCnxIdinUse (cnxId);  
   if (index == -1 )
   {
      VOICE_LOGERROR(("cnxId not found"));
      bosMutexRelease( &(vasProp.vasFilePropMutex) );
      return VAS_STATUS_FAIL;
   }
   
  
   if( vasProp.vasFileProp[index].pBuf == NULL )
   {
      VOICE_LOGERROR(("nothing to play... "));
      bosMutexRelease( &(vasProp.vasFilePropMutex) );
      return VAS_STATUS_FAIL;
   }
   
   lineId = vasProp.vasFileProp[index].lineId;
   endptObjState[lineId].lineId = lineId;
   len = vasProp.vasFileProp[index].bufLen;
   data = vasProp.vasFileProp[index].pBuf;
   codecType = ((vasProp.vasFileProp[index].fmtChunk.audioFormat[1]) << 8 ) | (vasProp.vasFileProp[index].fmtChunk.audioFormat[0]); 
   bosMutexRelease( &(vasProp.vasFilePropMutex) );
   VOICE_LOGDEBUG(( "Codec Type %d, cnxId=%d", codecType, cnxId ));

   /* find the Broadcom's codec type and RTP payload type *
    * based upon wav codec type                           *
    */
   for ( i=0; wavEptCodecMap[i].wavCodec != WAV_LAST ; i++ )
   {
      if ( codecType == wavEptCodecMap[i].wavCodec )
      {
         VOICE_LOGDEBUG(( "Codec Type found %d", wavEptCodecMap[i].eptCodec ));
         break;
      }
   }

   if ( WAV_LAST == wavEptCodecMap[i].wavCodec )
   {
      VOICE_LOGERROR(( "Codec Type is not supported"));
      return VAS_STATUS_FAIL;
   }

   /* Call snd API - sndOutPlay */
   sndOutPlay( (ENDPT_STATE*)&endptObjState[lineId], 
                cnxId, 
                data, 
                len, 
                wavEptCodecMap[i].eptCodec,
                20,                                  /* codec packet time */
                wavEptCodecMap[i].rtpPayloadType,
                NULL  );

   return VAS_STATUS_SUCCESS; 
}


/*****************************************************************************
*
*  FUNCTION:   vasRepeat
*
*  PURPOSE:    Repeat the playout.
*
*  PARAMETERS: SINT32 cnx Id
*              SINT32 count
*              SINT32 msec
*    
*
*  RETURNS:    VAS_STATUS_SUCCESS or
*              VAS_STATUS_FAIL
*  NOTES:
*
*****************************************************************************/
VASSTATUS vasRepeat(SINT32 cnxId, SINT32 count, SINT32 msec)
{
   SINT32 index = 0;

   VOICE_LOGDEBUG(("enter"));
   bosMutexAcquire( &(vasProp.vasFilePropMutex) );
   
   index = isCnxIdinUse (cnxId);
   bosMutexRelease( &(vasProp.vasFilePropMutex) );
   if (index == -1 )
   {
      VOICE_LOGERROR(("cnxId not found"));
      return VAS_STATUS_FAIL;
   }
   
   if (count < 1 )
   {
      VOICE_LOGERROR(("count should be +ve number"));
      return VAS_STATUS_FAIL;
   }
   
   /* Call snd API - sndOutRepeat */
   if( sndOutRepeat( cnxId, count, msec ) != 0)
   {
      VOICE_LOGERROR(("repeat failed"));
      return VAS_STATUS_FAIL;
   }

   return VAS_STATUS_SUCCESS;
}


/*****************************************************************************
*
*  FUNCTION:   vasClose
*
*  PURPOSE:    Close the file.
*
*  PARAMETERS: SINT32 cnxId
*              
*              
*
*  RETURNS:    VAS_STATUS_SUCCESS or
*              VAS_STATUS_FAIL
*  NOTES:
*
*****************************************************************************/
VASSTATUS vasClose(SINT32 cnxId)
{
   SINT32 index = 0;

   bosMutexAcquire( &(vasProp.vasFilePropMutex) );
   
   index = isCnxIdinUse (cnxId);  
   if (index == -1 )
   {
      VOICE_LOGDEBUG(("cnxId not found"));
      bosMutexRelease( &(vasProp.vasFilePropMutex) );
      return VAS_STATUS_FAIL;
   }
         
   if(vasProp.vasFileProp[index].pBuf != NULL)
   {
      /* free memory */
      free(vasProp.vasFileProp[index].pBuf);
      vasProp.vasFileProp[index].pBuf = NULL;
      VOICE_LOGINFO(("memory freed successfully, cnxId=%d", cnxId));
   }
   
   /* unintialized the vas file prop struct */
   vasProp.vasFileProp[index].cnxId  = 0;
   vasProp.vasFileProp[index].lineId = 0;
   vasProp.vasFileProp[index].bufLen = 0;
   memset( &(vasProp.vasFileProp[index].fmtChunk), 0, sizeof(FMTCHUNK) );
   vasProp.vasFileProp[index].inUse = FALSE;

   bosMutexRelease( &(vasProp.vasFilePropMutex) );

   return VAS_STATUS_SUCCESS; 
}

/*****************************************************************************
*
*  FUNCTION:   vasOpen
*
*  PURPOSE:    Open the file.
*
*  PARAMETERS: File name string
*              UINT32 line Id
*              SINT32 cnx Id
*    
*
*  RETURNS:    VAS_STATUS_SUCCESS or
*              VAS_STATUS_FAIL
*  NOTES:
*
*****************************************************************************/
VASSTATUS vasOpen(const char *fname, UINT32 lineId, SINT32 cnxId)
{
   UINT32 i = 0; 
   UINT32 len = 0;
   FILE *fd = NULL;
   UINT8 *data = NULL;
   char announceFile[NAME_LEN] = {0};
   int wavFileSize = 0;
   UINT8 fmt[4] = {'f', 'm', 't', ' '};
   UINT8 dat[4] = {'d', 'a', 't', 'a'};

   bosMutexAcquire( &(vasProp.vasFilePropMutex) );

   /* cnxId is in use or lineId is in use */
   if ( isCnxIdinUse( cnxId ) != -1 || isLineIdinUse( lineId ) != -1 )
   {
      VOICE_LOGERROR(( "cnxId or lineId is in use: %d, %d", cnxId, lineId ));
      bosMutexRelease( &(vasProp.vasFilePropMutex) );
      return VAS_STATUS_FAIL;
   }

   /* find first available entry in the vas prop struct */
   for( i = 0; i < DESC_COUNT; i++ )
   {
      if( !(vasProp.vasFileProp[i].inUse) )
      {
         break;
      }
   }
   bosMutexRelease( &(vasProp.vasFilePropMutex) );

   /* vas prop struct count should be smaller than DESC_COUNT i.e., 6 */
   if( i >= DESC_COUNT )
   {
      VOICE_LOGERROR(( "no space left in vas properties table" ));
      return VAS_STATUS_FAIL;
   }

   /* open a file */
   strncpy( announceFile, VAS_DIR_PATH, sizeof(announceFile) );
   strncat( announceFile, fname, sizeof(announceFile) - strlen(announceFile) - 1 );
   VOICE_LOGINFO(( "dir/file path %s", announceFile ));
   fd = fopen( announceFile, "r" );
   if( fd == NULL )
   {
      VOICE_LOGERROR(( "file is not found: %s", fname ));
      return VAS_STATUS_FAIL;
   }
   VOICE_LOGINFO(( "file is opened successfully: %s, lineId=%u, cnxId=%d", fname, lineId, cnxId ));

   /* get WAV file size */
   wavFileSize = getFileSize( announceFile );
   if ( wavFileSize <= 0 )
   {
      VOICE_LOGERROR(( "cannot get length of %s", announceFile ));
      fclose(fd);
      return VAS_STATUS_FAIL;
   }
   VOICE_LOGDEBUG(( "file size is %d", wavFileSize ));

   /* use the file decriptor of newly open file for reading */
   bosMutexAcquire( &(vasProp.vasFilePropMutex) );
   vasProp.vasFileProp[i].cnxId = cnxId;
   vasProp.vasFileProp[i].lineId = lineId;
   vasProp.vasFileProp[i].inUse = TRUE;

   /* check is this a wave file */
   if ( isThisWaveFile( fd ) == 0 )
   {
      VOICE_LOGERROR(( "%s not a wav file", fname ));
      fclose(fd);
      vasProp.vasFileProp[i].cnxId = 0;
      vasProp.vasFileProp[i].lineId = 0;
      vasProp.vasFileProp[i].inUse = FALSE;
      bosMutexRelease( &(vasProp.vasFilePropMutex) );
      return VAS_STATUS_FAIL;
   }

   /* find fmt chunk */
   len = findSubChunk( fd, fmt ); 
   if (len == 0)
   {
      VOICE_LOGERROR(( "fmt chunk not found"));
      fclose(fd);
      vasProp.vasFileProp[i].cnxId = 0;
      vasProp.vasFileProp[i].lineId = 0;
      vasProp.vasFileProp[i].inUse = FALSE;
      bosMutexRelease( &(vasProp.vasFilePropMutex) );
      return VAS_STATUS_FAIL;
   }

   if ( fread( &(vasProp.vasFileProp[i].fmtChunk), sizeof(FMTCHUNK), 1, fd ) == 0 )
   {
      VOICE_LOGERROR(( "cannot read FMTCHUNK" ));
      fclose(fd);
      memset( &(vasProp.vasFileProp[i].fmtChunk), 0, sizeof(FMTCHUNK) );
      vasProp.vasFileProp[i].cnxId = 0;
      vasProp.vasFileProp[i].lineId = 0;
      vasProp.vasFileProp[i].inUse = FALSE;
      bosMutexRelease( &(vasProp.vasFilePropMutex) );
      return VAS_STATUS_FAIL;
   }

   if ( fseek( fd, WAV_HEAD_SIZE, SEEK_SET ) < 0 )
   {
      VOICE_LOGERROR(( "cannot fseek WAV_HEAD_SIZE, errno=%d", errno ));
      fclose(fd);
      memset( &(vasProp.vasFileProp[i].fmtChunk), 0, sizeof(FMTCHUNK) );
      vasProp.vasFileProp[i].cnxId = 0;
      vasProp.vasFileProp[i].lineId = 0;
      vasProp.vasFileProp[i].inUse = FALSE;
      bosMutexRelease( &(vasProp.vasFilePropMutex) );
      return VAS_STATUS_FAIL;
   }

   /* find data chunk */
   len = findSubChunk( fd, dat );
   if ( len == 0 )
   {
      VOICE_LOGERROR(( "data chunk not found" ));
      fclose(fd);
      memset( &(vasProp.vasFileProp[i].fmtChunk), 0, sizeof(FMTCHUNK) );
      vasProp.vasFileProp[i].cnxId = 0;
      vasProp.vasFileProp[i].lineId = 0;
      vasProp.vasFileProp[i].inUse = FALSE;
      bosMutexRelease( &(vasProp.vasFilePropMutex) );
      return VAS_STATUS_FAIL;
   }

   /* Check the bounds of len */
   if ( len >= wavFileSize )
   {
      VOICE_LOGERROR(( "len of data chunk for 'data'=%d is > filesize=%d",
         len, wavFileSize ));
      fclose(fd);
      memset( &(vasProp.vasFileProp[i].fmtChunk), 0, sizeof(FMTCHUNK) );
      vasProp.vasFileProp[i].cnxId = 0;
      vasProp.vasFileProp[i].lineId = 0;
      vasProp.vasFileProp[i].inUse = FALSE;
      bosMutexRelease( &(vasProp.vasFilePropMutex) );
      return VAS_STATUS_FAIL;
   }

   VOICE_LOGDEBUG(( "len of data %d", len ));
   /* allocate memory for data buffer */
   data = (UINT8 *)malloc( len );
   if( data == NULL )
   {
      VOICE_LOGERROR(( "failed to malloc memory, len=%u", len ));
      fclose(fd);
      memset( &(vasProp.vasFileProp[i].fmtChunk), 0, sizeof(FMTCHUNK) );
      vasProp.vasFileProp[i].cnxId = 0;
      vasProp.vasFileProp[i].lineId = 0;
      vasProp.vasFileProp[i].inUse = FALSE;
      bosMutexRelease( &(vasProp.vasFilePropMutex) );
      return VAS_STATUS_FAIL;
   }

   /* load the data buffer from the wave file */
   if ( fread( data, len, 1, fd ) == 0 )
   {
      VOICE_LOGERROR(( "failed to read data, len=%u", len ));
      fclose(fd);
      memset( &(vasProp.vasFileProp[i].fmtChunk), 0, sizeof(FMTCHUNK) );
      vasProp.vasFileProp[i].cnxId = 0;
      vasProp.vasFileProp[i].lineId = 0;
      vasProp.vasFileProp[i].inUse = FALSE;
      free(data);
      bosMutexRelease( &(vasProp.vasFilePropMutex) );
      return VAS_STATUS_FAIL;
   }

   vasProp.vasFileProp[i].pBuf = data;
   vasProp.vasFileProp[i].bufLen = len;
   fclose(fd);

   bosMutexRelease( &(vasProp.vasFilePropMutex) );

   return VAS_STATUS_SUCCESS; 
}


/*****************************************************************************
*
*  FUNCTION:   vasInit
*
*  PURPOSE:    Initialize the VAS Task
*
*  PARAMETERS:
*    None
*
*  RETURNS:    SND_STATUS_SUCCESS or error code
*
*  NOTES:
*
*****************************************************************************/
VASSTATUS vasInit( )
{
   int i;
   BOS_STATUS status;

   /* create mutex to protect vas prop struct */
   status = bosMutexCreate( "vasPropMutex", &vasProp.vasFilePropMutex );
   if ( status != BOS_STATUS_OK )
   {
      VOICE_LOGERROR(( "vasPropMutex: Error creating mutex" ));
      return VAS_STATUS_FAIL;
   }

   bosMutexAcquire( &(vasProp.vasFilePropMutex) );

   /* initialize the vas prop struct */
   for( i=0; i < DESC_COUNT; i++ )
   {
      memset( &(vasProp.vasFileProp[i]), 0, sizeof(VASFILEPROP) );
      vasProp.vasFileProp[i].pBuf = NULL;
      vasProp.vasFileProp[i].bufLen = 0;
      vasProp.vasFileProp[i].inUse = FALSE;
   }

   bosMutexRelease( &(vasProp.vasFilePropMutex) );

   /* initialize the snd task */
   VOICE_LOGNOTICE(("Snd Module initialization ...."));
   if (sndInit() != 0 )
   {
      VOICE_LOGERROR(("Snd Module initialization failed"));
      return VAS_STATUS_FAIL;
   }
   VOICE_LOGNOTICE(("Snd Module initialization completed"));

   return VAS_STATUS_SUCCESS;
}

/******************************************************************************
** FUNCTION:   vasDeinit
**
** PURPOSE:    VAS module deinit - call once during system shutdown.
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
******************************************************************************/
void vasDeinit( void )
{
   int i;

   /* deInitialize the snd task */
   sndDeinit();
   
   bosMutexAcquire( &(vasProp.vasFilePropMutex) );
   /* deInitialize the vas prop struct */
   for( i=0; i < DESC_COUNT; i++ )
   {
      if ( vasProp.vasFileProp[i].inUse == TRUE)
      {
         if ( vasProp.vasFileProp[i].pBuf != NULL)
         {
            free(vasProp.vasFileProp[i].pBuf);
         }
         vasProp.vasFileProp[i].pBuf = NULL;
      }
   }

   bosMutexRelease( &(vasProp.vasFilePropMutex) );
   /* destroy the mutex */
   if ( BOS_STATUS_OK != bosMutexDestroy(  &(vasProp.vasFilePropMutex) ))
   {
      VOICE_LOGERROR(( "vasFilePropMutex failed to be destroyed"));
   }
}
