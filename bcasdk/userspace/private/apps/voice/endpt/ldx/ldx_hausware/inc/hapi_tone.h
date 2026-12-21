/****************************************************************************
*
*  <:copyright-BRCM:2015:proprietary:voice
*  
*     Copyright (c) 2015 Broadcom 
*     All Rights Reserved
*  
*   This program is the proprietary software of Broadcom and/or its
*   licensors, and may only be used, duplicated, modified or distributed pursuant
*   to the terms and conditions of a separate, written license agreement executed
*   between you and Broadcom (an "Authorized License").  Except as set forth in
*   an Authorized License, Broadcom grants no license (express or implied), right
*   to use, or waiver of any kind with respect to the Software, and Broadcom
*   expressly reserves all rights in and to the Software and all intellectual
*   property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*   NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*   BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*  
*   Except as expressly set forth in the Authorized License,
*  
*   1. This program, including its structure, sequence and organization,
*      constitutes the valuable trade secrets of Broadcom, and you shall use
*      all reasonable efforts to protect the confidentiality thereof, and to
*      use this information only in connection with your use of Broadcom
*      integrated circuit products.
*  
*   2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*      AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*      WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*      RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*      ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*      FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*      COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*      TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*      PERFORMANCE OF THE SOFTWARE.
*  
*   3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*      ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*      INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*      WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*      IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*      OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*      SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*      SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*      LIMITED REMEDY.
*  :>
****************************************************************************
*
*  HAPI_TONE.H - HausWare Tone Generation and Detection Global Definitions
*
*  PURPOSE:
*     This file contains the HAUS Global definitions for tone detection
*
**********************************************************************/

#ifndef HAPI_TONE_H                       /* Prevents multiple includes */
#define HAPI_TONE_H

#ifndef HAPI_TYPES_H
#include <hapi_types.h>
#endif

/*
*****************************************************************************
** GLOBAL CONSTANTS
*****************************************************************************
*/

/*
** Edge detection type.  Defines which edge of a signal that detection should
** begin on.
*/
typedef enum
{
   HSRISINGEDGE = 0,
   HSFALLINGEDGE,
   HSBOTHEDGES

}  HSETRIGGER;

/* DTMF Digit Button */
typedef enum
{
   DTMFDDGT0 = 0,
   DTMFDDGT1 = 1,
   DTMFDDGT2 = 2,
   DTMFDDGT3 = 3,
   DTMFDDGT4 = 4,
   DTMFDDGT5 = 5,
   DTMFDDGT6 = 6,
   DTMFDDGT7 = 7,
   DTMFDDGT8 = 8,
   DTMFDDGT9 = 9,
   DTMFDDGTSTR = 10,
   DTMFDDGTPND = 11,
   DTMFDDGTA   = 12,
   DTMFDDGTB   = 13,
   DTMFDDGTC   = 14,
   DTMFDDGTD   = 15,
   HSDTMFDMAXDGT = 16

}  HSEDTMFDDGT;

/* CPR Indexes to Profiles defined in pteprofc.c  */
typedef enum
{
   CPRDIALTONE = 0,       /* Continuous dial tone */
   CPRSTUTTERDIALTONE,    /* 350&440 100 ms on, 100ms off, contionus on */
   CPRMWITONE,            /* 350&440 100 ms on, 100 ms off, continous on */
   CPRCONFIRMATION,       /* 350&440 100 ms on 100ms off 5 times  */
   CPRAUDIBLERING1,       /* 440&480 1s on 3s off */
   CPRAUDIBLERING2,       /* 440&480 2s on 4s off */
   CPRBUSY,               /* 480&620 500ms on 500ms off */
   CPRREORDER,            /* 480&620 250ms on 250ms off */
   CPRROH                /* 1400, 2060, 2450, 2600 100ms on, 100ms off*/
} HSECPRINDEX;


#endif      /* if HAPI_TONE_H not defined */


