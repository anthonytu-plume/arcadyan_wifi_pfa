/***************************************************************************
*    <:copyright-BRCM:2000:proprietary:voice
*    
*       Copyright (c) 2000 Broadcom 
*       All Rights Reserved
*    
*     This program is the proprietary software of Broadcom and/or its
*     licensors, and may only be used, duplicated, modified or distributed pursuant
*     to the terms and conditions of a separate, written license agreement executed
*     between you and Broadcom (an "Authorized License").  Except as set forth in
*     an Authorized License, Broadcom grants no license (express or implied), right
*     to use, or waiver of any kind with respect to the Software, and Broadcom
*     expressly reserves all rights in and to the Software and all intellectual
*     property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*     NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*     BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*    
*     Except as expressly set forth in the Authorized License,
*    
*     1. This program, including its structure, sequence and organization,
*        constitutes the valuable trade secrets of Broadcom, and you shall use
*        all reasonable efforts to protect the confidentiality thereof, and to
*        use this information only in connection with your use of Broadcom
*        integrated circuit products.
*    
*     2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*        AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*        WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*        RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*        ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*        FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*        COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*        TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*        PERFORMANCE OF THE SOFTWARE.
*    
*     3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*        ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*        INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*        WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*        IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*        OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*        SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*        SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*        LIMITED REMEDY.
*    :>
****************************************************************************/

/* ---- Include Files ---------------------------------------------------- */
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <stdio.h> 
#include <vrgLog.h>
#include <fcntl.h>


#include <bosTime.h>

#include <hapi.h>
#include <lhapi.h>


/* ---- Private Constants ------------------------------------------------- */
/* ---- Private Variables ------------------------------------------------- */
/* ---- Public Variables ------------------------------------------------- */
/* ---- Private Function Prototypes -------------------------------------- */
static HAPI_UINT32 net_random(void);

/* ---- Functions -------------------------------------------------------- */

static int firsttime = 1;
static HAPI_UINT32 lasttime_sec;
static HAPI_UINT32 lasttime_usec;
static BOS_TIME_MS prevTime;

static HAPI_UINT32 net_random(void)
{
   HAPI_UINT32 buf_impl=0;
   int fd=0;
   fd = open("/dev/urandom", O_RDONLY);
   if ( fd == -1 )
      VRG_LOG_ERROR(( VRG_LOG_MOD_LHAPI, "Opening /dev/urandom failed" ));
   else
   {
      read(fd, &buf_impl, sizeof(HAPI_UINT32));
      close(fd);
   }
   return buf_impl;
}
/****************************************************************************
*
****************************************************************************/
int lhapiRtpTimeGet( HAPI_UINT32 *sec, HAPI_UINT32 *uSec )
{
   BOS_TIME_MS curTime;
   BOS_TIME_MS deltaBosTimeMs;

   HAPI_UINT32 deltaTimeMs;

   if (firsttime)
   {
      bosTimeGetMs(&prevTime);
      firsttime = 0;
      lasttime_sec = net_random();
      lasttime_usec = net_random();
   }

   bosTimeGetMs(&curTime);
   bosTimeCalcDeltaMs(&prevTime, &curTime, &deltaBosTimeMs);

   /*
   ** Need a "better" (correct) way to convert between BOS_TIME and an integer
   */
   deltaTimeMs =  (HAPI_UINT32)deltaBosTimeMs;

   *sec  = (lasttime_sec  + (deltaTimeMs / 1000));
   *uSec = (lasttime_usec + (deltaTimeMs % 1000) * 1000) % 1000000;

   /* Handle overflow */
   if (lasttime_usec >= *uSec)
   {
      /*
      ** If deltaTimeMs is exactly 1sec or 0 then we will get to here
      */
      if( deltaTimeMs != 0 )
      {
         (*sec)++;
      }
   }

   /* Remember last entry */
   prevTime = curTime;

   lasttime_sec  = *sec;
   lasttime_usec = *uSec;

   return( 0 );
}


/****************************************************************************
*
****************************************************************************/
int lhapiRtpNtpTimeGet( HAPI_UINT32 *sec, HAPI_UINT32 *uSec )
{
   const unsigned long long EPOCH = 2208988800ULL;

   struct timeval tv;

   gettimeofday(&tv, NULL);
   *sec = tv.tv_sec + EPOCH;
   *uSec = tv.tv_usec;
   return( 0 );    
}

/*
*****************************************************************************
** FUNCTION:   lhapiRtpTimeGet
**
** PURPOSE:    Calculates the elapsed time in seconds and microseconds since
**             the last invocation of this function.
**
** PARAMETERS: sec  - Pointer to the elapsed time in seconds.
**             uSec - Poitner to the elapsed time in microseconds.
**
** RETURNS:    none
**
*****************************************************************************
*/
void lhapiRtpTimeSet( HAPI_UINT32 sec, HAPI_UINT32 uSec )
{
   lasttime_sec = sec;
   lasttime_usec = uSec;
}

/****************************************************************************
*
****************************************************************************/
HAPI_UINT16 lhapiRtpRand16(void)
{
   return (HAPI_UINT16)(net_random() & 0xFFFF);
}

