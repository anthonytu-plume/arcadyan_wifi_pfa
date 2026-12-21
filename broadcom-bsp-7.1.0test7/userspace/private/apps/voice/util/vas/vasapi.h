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
****************************************************************************
*
*
****************************************************************************
*
*    Description:
*
****************************************************************************/

#ifndef VAS_H
#define VAS_H

#ifdef __cplusplus
extern "C"
{
#endif

/* Include Files  */
#include <env.h>
#include <endpt.h>

#include <bosMutex.h>

/* Constants and Types */

#ifdef SIPLOAD
#define VAS_DIR_PATH "/data/"
#else
#define VAS_DIR_PATH "/usr/share/voip/announcements/"
#endif

#define TRUE 1
#define FALSE 0

#define DESC_COUNT         VOICE_MAX_CNX    /* This is equivalent to VOICE_MAX_CNX */
#define NAME_LEN           64   /* Length of announcement file name */
#define WAV_HEAD_SIZE      12

/* Vas Status */
typedef enum
{
   VAS_STATUS_FAIL = 0,
   VAS_STATUS_SUCCESS,
   VAS_STATUS_UNSUPPORTED_FORMAT,
   VAS_STATUS_INPROGRESS,
} VASSTATUS;

/* enum values for vas commands */
typedef enum
{
   VAS_NULL,  /* internal use: Null */
   VAS_OPEN,  /* open announcement file */
   VAS_PLAY,  /* play announcement */
   VAS_PAUSE, /* pause announcement file */
   VAS_RESUME,/* resume announcement file */
   VAS_STOP,  /* stop announcement file */
   VAS_CLOSE, /* close announcement file */
   VAS_REPEAT,/* repeat announcement file */
   VAS_LAST

} VAS_CMD;

/* riff/wave header struct */
typedef struct
{
   UINT8  riff[4];
   UINT8  size[4];
   UINT8  wav[4];

} RIFFCHUNK __attribute__ ((aligned (8)));

/* subchunk struct */
typedef struct
{
   UINT8  subChunkId[4];
   UINT8  subChunkLen[4];

} SUBCHUNK __attribute__ ((aligned (8)));

/* fmt chunk struct */
typedef struct
{
   UINT8  audioFormat[2];         /* audio format i.e., G711u, G711a */
   UINT8  channels[2];            /* number of channels */
   UINT8  samplesPerSec[4];       /* samples per second */
   UINT8  avgBytesPerSec[4];      /* bytes per second */
   UINT8  blockAlign[2];          /* block alignment */
   UINT8  bitsPerSample[2];       /* bits per sample */

} FMTCHUNK __attribute__ ((aligned (8)));

/* vas file prop i.e., wave data */
typedef struct 
{
   UINT32   inUse;                   /* vas file prop struct in use */
   SINT32   cnxId;                   /* cnxId */
   UINT32   lineId;                  /* lineId */
   FMTCHUNK fmtChunk;                /* format subchunk */
   UINT32   bufLen;                  /* data subchunk length */
   UINT8    *pBuf;                   /* buffer pointe to data subchunk in malloc memory */

} VASFILEPROP __attribute__ ((aligned (8)));

/* vas prop struct */
typedef struct
{
   VASFILEPROP vasFileProp[DESC_COUNT];      /* vas file prop array */
   BOS_MUTEX   vasFilePropMutex;             /* vas file prop Mutex */

} VASPROP;

/* Variable Externs */

/* Function Prototypes */

VASSTATUS vasInit( );
VASSTATUS vasOpen(const char *fname, UINT32 lineId, SINT32 cnxId);
VASSTATUS vasPlay(ENDPT_STATE endptObjState[], SINT32 cnxId);
VASSTATUS vasPause(SINT32 cnxId);
VASSTATUS vasResume(SINT32 cnxId);
VASSTATUS vasStop(SINT32 cnxId);
VASSTATUS vasClose(SINT32 cnxId);
VASSTATUS vasRepeat(SINT32 cnxId, SINT32 count, SINT32 msec);
void      vasDeinit( void );
SINT32    isCnxIdinUse( SINT32 cnxId );

#ifdef __cplusplus
}
#endif

#endif /* VAS_H */

