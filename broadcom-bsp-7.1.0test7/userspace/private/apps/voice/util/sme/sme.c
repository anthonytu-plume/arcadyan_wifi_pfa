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
*    Filename: sme.c
*
****************************************************************************
*    Description:
*
*     This file contains the implementation of all global functions
*     provided by the State Machine Engine.
*
****************************************************************************/


/* ---- Include Files ---------------------------------------- */
#include <stddef.h>
#include <assert.h>
#include "sme.h"  /* include local header file */


/* ---- Public Variables ------------------------------------- */
/* ---- Private Constants and Types -------------------------- */

/* Maximum number of internal events */
#define MAX_INT_EVENTS  50


/* ---- Private Variables ------------------------------------ */
/* ---- Private Function Prototypes -------------------------- */

static SME_EVENT smeActions (const SME_STATE *statep, void *datap);


/* ---- Functions -------------------------------------------- */

/***********************************************************************
*
*  smeProcess - process an event for a state machine
*
*  PARAMETERS:
*     statep      - [IN] pointer to current state's table
*     datap       - [IN] pointer to user data to be passed to action
*                        functions
*     event       - [IN] event which triggered the state machine
*     transitions - [OUT] number of state transitions
*
*  RETURNS:
*     SME_STATE * - pointer to new state's events table
*
***********************************************************************/
const SME_STATE *smeProcess
(
   const SME_STATE  *statep,
   void             *datap,
   SME_EVENT         event,
   int              *transitions
)
{
   const SME_STATE *curstatep;   /* pointer to current state */
   const SME_STATE *cureventp;   /* pointer to current event entry */

   curstatep = statep;
   cureventp = curstatep;
   *transitions = 0;

   /* keep processing until no more events */
   while (event != SME_EVENT_NULL)
   {
      /* try to find the event in the list of specified events accepted by
       * the current state
       */
      while (cureventp->event != SME_EVENT_NULL)
      {
         if (cureventp->event == event)
         {  /* match found */
            break;
         }  /* if */
         /* advance to next event */
         cureventp++;
      }  /* while */

      /* was match found? */
      if (cureventp->event != SME_EVENT_NULL)
      {  /* match found */

         /* perform actions, get local event, and advance state */
         event = smeActions (cureventp, datap);
         curstatep = cureventp->nextstatep;
         cureventp = curstatep;

         /* check for excessive number of internal events */
         (*transitions)++;
         assert((*transitions) < MAX_INT_EVENTS);
      }  /* if */
      else
      {  /* no match was found */
         break;
      }  /* else */
   }  /* while */

   /* return the new state */
   return (curstatep);
}  /* smeProcess */


/* Private functions */

/***********************************************************************
*
*  smeActions - perform actions specified in state table
*
*  PARAMETERS:
*     statep      - [IN] pointer to current state's table
*     datap       - [IN] pointer to user data to be passed to action
*                        functions
*
*  RETURNS:
*     int - local event generated, SME_EV_NULL if no local events
*
***********************************************************************/
static SME_EVENT smeActions( const SME_STATE *statep, void *datap )
{
   int   i;          /* action counter */

   /* perform all actions */
   for (i = 0; i < SME_MAX_FUNC; i++)
   {
      int   event;      /* loacl event */

      /* check for any more action */
      if (statep->action[i] == NULL)
      {
         break;
      }  /* if */

      /* perform action and get local event */
      event = (*statep->action[i]) (datap);

      /* stop processing if there is a local event */
      if (event != SME_EVENT_NULL)
      {
         return (event);
      }  /* if */

   }  /* for */

   /* no local event */
   return SME_EVENT_NULL;

}  /* smeActions */
