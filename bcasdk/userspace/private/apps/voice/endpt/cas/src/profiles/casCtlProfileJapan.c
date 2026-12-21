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
****************************************************************************
*
*    Filename: casCtlProfileJapan.c
*
****************************************************************************
*    Description:
*
*      This module contains the static Japanese ring profiles
*
****************************************************************************/

/* ---- Include Files ---------------------------------------- */
#include "casCtlProfiles.h"

/* ---- Private Constants and Types -------------------------- */
#if VRG_COUNTRY_CFG_JAPAN
const CASSTM gCasCtlRingPatterns_JAPAN[] =
{
   /*************************************************
   **        Profile[0]: RING - JAPAN IR           **
   *************************************************/
   {
      /* Loop Counter */
      /* Not used for this pattern */
      0,0,

      {
         /* State 0 */
         /* Polarity reversal 100ms before ring */
         {( FXOBITS_JAPAN_ALERTING | CAS_NEXTSTATE_1 | CASEVENT_RINGOFF | CASBITS_RLCF), 100},
         /* State 1 */
         /* Ring on for 1000 ms (1 second), generate a "ring on" event at start of state */
         {( FXOBITS_JAPAN_ALERTING | CAS_NEXTSTATE_2 | CASEVENT_RINGON | CASBITS_RINGING), 1000},

         /* State 2 */
         /* Ring off for 2 seconds, generate a "ring off" event, loopback to state 0 */
         {( FXOBITS_JAPAN_ALERTING | CAS_NEXTSTATE_1 | CASEVENT_RINGOFF | CASBITS_RLCF ), 2000},

         /* State 2 - Not Used */
         {0,0},
         /* State 3 - Not Used */
         {0,0},
         /* State 4 - Not Used */
         {0,0},
         /* State 5 - Not Used */
         {0,0},
         /* State 6 - Not Used */
         {0,0},
         /* State 7 - Not Used */
         {0,0},
         /* State 8 - Not Used */
         {0,0},
         /* State 9 - Not Used */
         {0,0},
         /* State 10 - Not Used */
         {0,0},
         /* State 11 - Not Used */
         {0,0}
      }
   },
   /***************************************************************************
   **      Profile [6]: Polarity inversion and CAR Ringing for Japanese caller-id.
   **                   The loop polarity must be inverted for 250ms prior to the
   **                   start of CAR ringing. The CAR ring pattern consists of
   **                   a 500ms on, 500ms off pattern. The CAR ring signal must
   **                   not exceed 6 seconds from the start of polarity inversion.
   **
   **                   Note that we don't support the loop-count; therefore,
   **                   we need to unroll the ring on-off loop.
   ****************************************************************************/
   {
      /* Loop Counter */
      /* Not used for this pattern */
      0,0,

      {
         /* State 0 */
         /* Reverse loop polarity for 250ms */
         {( FXOBITS_JAPAN_ALERTING | CAS_NEXTSTATE_1 | CASEVENT_RINGON | CASBITS_RINGING ), 500},

         /* State 1 */
         /* Send event to client informing of timer expiry */
         {( FXOBITS_JAPAN_ALERTING | CAS_NEXTSTATE_2 | CASEVENT_RINGOFF | CASBITS_RLCF ), 500},

         /* State 2 */
         /* Ring on for 500 ms (0.5 second), generate a "ring on" event at start of state */
         {( FXOBITS_JAPAN_ALERTING_CLID | CAS_NEXTSTATE_3 | CASEVENT_RINGON | CASBITS_RINGING), 500},

         /* State 3 */
         /* Ring off for 0.5 seconds, generate a "ring off" event. Note that we don't
         ** have loop-count support, so we need to unroll the ringing loop. */
         {( FXOBITS_JAPAN_ALERTING_CLID | CAS_NEXTSTATE_4 | CASEVENT_RINGOFF | CASBITS_RLCF ), 500},

         /* State 4 */
         /* Ring on for 500 ms (0.5 second), generate a "ring on" event at start of state */
         {( FXOBITS_JAPAN_ALERTING_CLID | CAS_NEXTSTATE_5 | CASEVENT_RINGON | CASBITS_RINGING), 500},

         /* State 5 */
         /* Ring off for 0.5 seconds, generate a "ring off" event */
         {( FXOBITS_JAPAN_ALERTING_CLID | CAS_NEXTSTATE_6 | CASEVENT_RINGOFF | CASBITS_RLCF ), 500},

         /* State 6 */
         /* Ring on for 500 ms (0.5 second), generate a "ring on" event at start of state */
         {( FXOBITS_JAPAN_ALERTING_CLID | CAS_NEXTSTATE_7 | CASEVENT_RINGON | CASBITS_RINGING), 500},

         /* State 7 */
         /* Ring off for 0.5 seconds, generate a "ring off" event */
         {( FXOBITS_JAPAN_ALERTING_CLID | CAS_NEXTSTATE_8 | CASEVENT_RINGOFF | CASBITS_RLCF ), 500},

         /* State 8 */
         /* Ring on for 500 ms (0.5 second), generate a "ring on" event at start of state */
         {( FXOBITS_JAPAN_ALERTING_CLID | CAS_NEXTSTATE_9 | CASEVENT_RINGON | CASBITS_RINGING), 500},

         /* State 9 */
         /* Ring off for 0.5 seconds, generate a "ring off" event */
         {( FXOBITS_JAPAN_ALERTING_CLID | CAS_NEXTSTATE_10 | CASEVENT_RINGOFF | CASBITS_RLCF ), 500},

         /* State 10 */
         /* Ring on for 500 ms (0.5 second), generate a "ring on" event at start of state */
         {( FXOBITS_JAPAN_ALERTING_CLID | CAS_NEXTSTATE_11 | CASEVENT_RINGON | CASBITS_RINGING), 500},

         /* State 11 */
         /* Ring off for 0.4 seconds, generate a "ring off" event */
         {( FXOBITS_JAPAN_ALERTING_CLID | CAS_NEXTSTATE_12 | CASEVENT_RINGOFF | CASBITS_RLCF ), 400},

         /* State 12 */
         /* Ring on for 10 ms (0.5 second), generate a "ring on" event at start of state 
          The whole ring is about 6s.
         */
         {( FXOBITS_JAPAN_ALERTING_CLID | CAS_ENDING_STATE | CASEVENT_TIMER_EXPIRE | CASBITS_RLCF), 10},

         /* State 13 */
         /* Ring off for 0.25 seconds, generate a "ring off" event */
         {0, 0},

         /* State 14 */
         /* 6s from line-reversal expired, generate a "timer expiry" event */
         {0, 0},

      }
   }
};
#endif
