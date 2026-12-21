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
*
*
****************************************************************************
*
*    Description:
*
****************************************************************************/

#ifndef SND_H
#define SND_H

#ifdef __cplusplus
extern "C"
{
#endif

/* ---- Include Files ---------------------------------------- */
#include <endpt.h>
#include <env.h> /* include file for data-types like UINT8 etc. */

/* ---- Constants and Types ---------------------------------- */

/* Snd Status */
typedef enum
{
   SND_STATUS_SUCCESS = 0,
   SND_STATUS_FAIL,
   SND_STATUS_UNSUPPORTED_FORMAT,
   SND_STATUS_INPROGRESS,
} SNDSTATUS;

/* Wav Evt */
typedef enum
{
   SNDEVT_OUT_WRITEDONE = 0,
   SNDEVT_OUT_CLOSE
} SNDEVT;

typedef void ( *SNDCB )( int streamId, SNDEVT sndEvt, const UINT8 *buffer, int length );

typedef struct
{
   SNDCB sndCallBack;
   CODEC_TYPE eptCodec;
   UINT8 pktPeriod;
   UINT8 rtpCode;
   ENDPT_STATE* endptObjStatep;
} SNDOPENDESC;

/* ---- Variable Externs ------------------------------------- */

/* ---- Function Prototypes ---------------------------------- */

SNDSTATUS sndInit( );
SNDSTATUS sndOutPlay( ENDPT_STATE *endptState,
                      int streamId,
                      const UINT8 *buffer,
                      unsigned int length,
                      CODEC_TYPE   eptCodec,
                      UINT8        pktPeriod,
                      UINT8        rtpCode,
                      SNDCB        sndCallBack );
SNDSTATUS sndOutStop( int streamId );
SNDSTATUS sndOutPause( int streamId );
SNDSTATUS sndOutRestart( int streamId );
SNDSTATUS sndOutRepeat( int streamId, int cnt, int rTime );
void sndDeinit( void );

#ifdef __cplusplus
}
#endif

#endif /* SND_H */

