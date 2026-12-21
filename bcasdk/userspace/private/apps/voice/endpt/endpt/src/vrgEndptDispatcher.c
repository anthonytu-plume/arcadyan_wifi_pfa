/****************************************************************************
*
*  <:copyright-BRCM:2009:proprietary:voice
*  
*     Copyright (c) 2009 Broadcom 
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
*    Filename: vrgEndptDispatcher.c
*
****************************************************************************
*    Description:
*
*      This file contains the implementation endpoint command/event 
*      dispatcher task.
*
****************************************************************************/


/*
*****************************************************************************
** INCLUDE FILES
*****************************************************************************
*/

#include <env.h>
#include <boardhal.h>
#include <bosTask.h>
#include <bosSem.h>

#include <hapi_rtp.h>

#include <classStm.h>
#include <memCircBuf.h>

#include <istw.h>
#include <vrgEndptCfg.h>
#include <vrgLog.h>
#include <vrgRing.h>
#include <unistd.h>

#include "vrgEndptPrivate.h"


/*
*****************************************************************************
** CONSTANTS
*****************************************************************************
*/
#define DISP_SLEEP_DELAY_MS    500

/*
*****************************************************************************
** LOCAL VARIABLES
*****************************************************************************
*/
/* Binary semaphore for queues services by dispatcher */
static BOS_SEMLITE  vrgDispSem;
/*
*****************************************************************************
** LOCAL FUNCTION PROTOTYPES
*****************************************************************************
*/
static void          VrgDispatcherTaskMain(BOS_TASK_ARG taskArg);
static MEMCIRCBUFDRV VrgQueueCreate(UINT32 count, UINT32 size);


/****************************************************************************
*
*  VrgDispatcherProcessInit
*
*****************************************************************************
*
*  PURPOSE:
*     Launches a VRGDISP task to process the VRG Command and Events
*
*  PARAMETERS:
*
*  RETURNS:
*     HAPISUCCESS or HAPIFAILURE
*
*  NOTE:
*
****************************************************************************/
SINT16 VrgDispatcherProcessInit( void )
{
   BOS_TASK_CLASS tskPrio = VRG_ENDPT_CFG_DISP_TASK_PRIORITY;
   /* Create message queue to hold VRG endpoint commands */
   vrgEptCmdQ = VrgQueueCreate( 20, sizeof(VRG_EPT_CMD*) );
   if ( vrgEptCmdQ == -1 )
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_EPT, "Error creating vrgEptCmdQ"));
      return ( HAPIFAILURE );
   }

   /* Create message queue to hold VRG events */
   vrgEventQ = VrgQueueCreate( 250, sizeof(VRG_EVT) );
   if ( vrgEventQ == -1 )
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_EPT, "Error creating vrgEventQ"));
      return ( HAPIFAILURE );
   }

   /* Create semaphore for command queue */
   if ( bosSemLiteCreate("vrgDispSem", 0, 1, &vrgDispSem) != BOS_STATUS_OK )
   {
      VRG_LOG_ERROR((VRG_LOG_MOD_EPT, "Error creating vrgDispSem"));
      return ( HAPIFAILURE );
   }

   /*
   ** Create a thread "VRGDISP" from which to process the VRG Command and Events
   */
   bosTaskCreateEx( "VRGDISP",
                    (8 * 1024),
                    tskPrio,
                    NULL,
                    VrgDispatcherTaskMain,
                    NULL,
                    0,
                    &vrgDispProcessTaskId );

   if( !vrgDispProcessTaskId )
   {
      VRG_LOG_CRIT(( VRG_LOG_MOD_EPT, "Error creating VRGDISP task" ));
      return ( HAPIFAILURE );
   }

   return ( HAPISUCCESS );
}

/****************************************************************************
*
*  VrgDispatcherTaskMain - VRG Dispatcher Task
*
*  PURPOSE:
*     This is a task which processes all VRG endpoint API commands and
*     events posted by callback routines.
*
*  PARAMETERS:
*
*  RETURNS:
*
*  NOTE:       This function should not be called directly. It should be
*              registered with the OS and invoked indirectly.
*
****************************************************************************/
static void VrgDispatcherTaskMain( BOS_TASK_ARG taskArg )
{
   VRG_EVT evt;
   VRG_EPT_CMD *cmd;
   BOS_STATUS semStatus;
   int status;

   /* Process all events from the VRG event queue */
   while(1)
   {
      /* wait until there is something to process or shutdown to happen */
      semStatus = bosSemLiteTimedTake(&vrgDispSem, DISP_SLEEP_DELAY_MS);
      if ( semStatus == BOS_STATUS_EXIT )
      {
         VRG_LOG_NOTICE(( VRG_LOG_MOD_BOARDHAL, "Exiting task VRGDISP" ));
         return;
      }

      /* Process all endpoint events */
      while(1)
      {
         status = VrgQueueGet(vrgEventQ, &evt, sizeof(evt));
         if ( status != EPSTATUS_SUCCESS )
            break;
         VrgEventProcess( &evt );
      }

      /* Process just one console command before checking the event queue again */
      status = VrgQueueGet(vrgEptCmdQ, (void*)&cmd, sizeof(VRG_EPT_CMD*));
      if ( status == EPSTATUS_SUCCESS )
         VrgEptCmdProcess( cmd );

      /* Check if endpoint should enter low power state */
      vrgEndptProcessIdle();
   }
}

/****************************************************************************
*
*  VrgDispatcherProcessDeinit - VRGDISP module de-initialization
*
*****************************************************************************
*
*  PURPOSE:
*     VRG Dispatcher module deinit  - call once during system shutdown. This will
*                          shutdown the VRGDISP task and free all resources
*                          used by the VRGDISP module.
*
*  PARAMETERS: none
*
*  RETURNS:    HAPISUCCESS or HAPIFAILURE
*              This function should only return an error under catastrophic
*              circumstances. i.e. Something that cannot be fixed by re-invoking
*              the module initialization function.
*
*  NOTE:       It is assumed that this function is only called after the VRGEVPR
*              task has been notified of a pending application reset, and it
*              has acknowledged the notification. This implies that the VRGEVPR
*              task is currently blocked, waiting to be resumed so that they may
*              complete the shutdown procedure.
*
*              It is also assumed that no task is currently blocked on any OS
*              resource that was created in the module initialization function.
*
****************************************************************************/
SINT16 VrgDispatcherProcessDeinit( void )
{
   VRG_EPT_CMD *cmd;
   int status;
   if ( vrgDispProcessTaskId )
   {
      bosTaskProceedToShutdown(&vrgDispProcessTaskId);
      /* Wake dispatcher in case it is sleeping */
      bosSemLiteGive( &vrgDispSem );
      /* Wait for the VRGDISP task to complete de-initialization */
      bosTaskWaitForDone( &vrgDispProcessTaskId );
      /* Cleanup task */
      bosTaskDestroy(&vrgDispProcessTaskId);
      bosSemLiteDestroy( &vrgDispSem );
   }
   while(1)
   {
      /* Release all console commands before exit */
      status = VrgQueueGet(vrgEptCmdQ, (void*)&cmd, sizeof(VRG_EPT_CMD*));
      if ( status == EPSTATUS_SUCCESS )
         //Release the semaphore and Fail the command
         bosSemLiteGive(&cmd->cmd_sem );
      else 
         break;
   }

   /* Release the message queue */
   if ( memCircBufFree(&vrgEptCmdQ) != BUF_STATUS_OK || memCircBufFree(&vrgEventQ) != BUF_STATUS_OK )
   {
      return ( HAPIFAILURE );
   }

   VRG_LOG_NOTICE(( VRG_LOG_MOD_EPT, "VRGDISP shutdown complete!" ));
   return ( HAPISUCCESS );
}

/*
*****************************************************************************
** FUNCTION:    VrgQueuePost
**
** PURPOSE:     Post an item to a VRG queue
**
** PARAMETERS:  queue - Queue ID
**              item  - Pointer to the memory in which item is stored
**              size  - Size of item to be retrieved
**
** RETURNS:     status - 0 == EPSTATUS_SUCCESS
**
*****************************************************************************
*/
BUF_STATUS VrgQueuePost(MEMCIRCBUFDRV queue, void* item, unsigned int size )
{
   BUF_STATUS status = BUF_STATUS_OK;

   if ( (status = memCircBufWrite(queue, item, size)) == BUF_STATUS_OK )
   {
      bosSemLiteGive( &vrgDispSem );
   }
   else
   {
      VRG_LOG_DBG((VRG_LOG_MOD_EPT,  "%s: Could not write item to queue %d", __FUNCTION__, queue ));
   }

   return status;
}

/*
*****************************************************************************
** FUNCTION:    VrgQueueGet
**
** PURPOSE:     Get an item from the VRG queue
**
** PARAMETERS:  queue - Queue ID
**              item  - Pointer to the memory in which item is stored
**              size  - Size of item to be retrieved
**              
**
** RETURNS:     pointer to the item retrieved, NULL if queue empty
**
*****************************************************************************
*/
BUF_STATUS VrgQueueGet(MEMCIRCBUFDRV queue, void *item, unsigned int size )
{
   return memCircBufRead(queue, item, size);
}

/*
*****************************************************************************
** FUNCTION:    VrgQueueCreate
**
** PURPOSE:     Create a VRG queue
**
** PARAMETERS:  Number of items in queue
**              Size of each item
**
** RETURNS:     queue Id
**
** NOTE:
*****************************************************************************
*/
static MEMCIRCBUFDRV VrgQueueCreate( UINT32 count, UINT32 size )
{
   MEMCIRCBUFDRV bufDrv = -1;

   if ( memCircBufAlloc(&bufDrv, (count*size)) != BUF_STATUS_OK )
   {
      VRG_LOG_DBG((VRG_LOG_MOD_EPT,  "Exit VrgQueueCreate bad" ));
      return (-1);
   }

   return bufDrv;
}
