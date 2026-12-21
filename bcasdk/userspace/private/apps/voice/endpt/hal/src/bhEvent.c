/***************************************************************************
*
* <:copyright-BRCM:2016:proprietary:voice
* 
*    Copyright (c) 2016 Broadcom 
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
****************************************************************************/

/* ---- Include Files ---------------------------------------------------- */

#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>
#include <linux/sched.h>
#include <string.h>
#include <sys/epoll.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <sys/prctl.h>
#include <unistd.h>
#include <bosTask.h>
#include <env.h>
#include <endpoint_api.h>
#include <boardhal.h>
#include <vrgLog.h>


/* ---- Private Constants and Types -------------------------------------- */
#define EVENT_THREAD_PRIORITY       75
#define EVENT_POLL_PERIOD_MS        100
#define MAX_EVENTS                  10
#define MAX_HDLRS                   10
#define EVENT_HAL_TASK              "voice-events"
#define HAL_TASK_STACKSIZE       ( 1024 * 8 )

#define RET_ON_ERR(status, arg)     do {                               \
      status = arg;                                                    \
      if(status) {                                                     \
         bhLogInfo("%s [%d]: Error - %s\n", __func__, __LINE__,        \
                   strerror(errno));                                   \
         return -1;                                                    \
      }                                                                \
   } while (0)


/* ---- Private Function Prototypes -------------------------------------- */
static void event_task(void *args);

/* ---- Private Variables ------------------------------------------------ */
static int                epfd;
static pthread_t          event_tid;
static int                halt_events;
static struct epoll_event evlist[MAX_EVENTS];


/* ---- Functions -------------------------------------------------------- */

/****************************************************************************
** FUNCTION:      boardHalEventInit
**
** PURPOSE:       Initialization of the Event processing task.
**
** PARAMETERS:    None.
**
** RETURNS:       0 on success, err on failure.
****************************************************************************/
int boardHalEventInit( void )
{
   int status;

   memset(evlist, 0, sizeof(evlist));
   halt_events = 0;

   /* Create epoll structures */
   epfd = epoll_create1(0);
   if(epfd == -1)
   {
      bhLogErr("%s: Couldn't create EPOLL FD!\n", __func__);
      return -1;
   }
   status = bosTaskCreateEx( EVENT_HAL_TASK,
                          HAL_TASK_STACKSIZE,
                          BOS_TASK_CLASS_MED_HIGH, /*   HAL_TASK_PRIORITY,*/
                          NULL,
                          event_task,
                          NULL,
                          0,
                          &event_tid );
   return ( status == BOS_STATUS_OK )? 0 : -1;
}


/****************************************************************************
** FUNCTION:   boardHalEventDeinit
**
** PURPOSE:    Event task deinit - call once during system shutdown.
**
** PARAMETERS: None.
**
** RETURNS:    Nothing.
****************************************************************************/
void boardHalEventDeinit( void )
{
   halt_events = 1;
   /* Shutdown task */
   if ( event_tid != 0 ) 
   {   
      /* Currently, the task should be blocked in the reset-acknowledgement state.
       * Advance the task to the reset-active state. This will cause the task to
       * resume operation. In this state, the task should perform any operations
       * required for proper shutdown before exiting from its main task function. */
      bosTaskProceedToShutdown( &event_tid );

      /* Wait for the task to complete de-initialization */
      bosTaskWaitForDone( &event_tid );

      /* Cleanup task */
      bosTaskDestroy( &event_tid );

      event_tid = 0;
   }   
   else
   {
      bhLogErr("%s: Board hal event task is not initialized.\n", __func__);
   }
}

/****************************************************************************
** FUNCTION:   bhEventPoll
**
** PURPOSE:    Register a new event handler for a given file descriptor. The
**             event task will poll for events on the given FD, invoking the
**             passed handler function for each event.
**
** PARAMETERS: fd      - file descriptor on which to poll
**             flags   - epoll event flags to listen for
**             handler - function pointer to call for each event
**
** RETURNS:    Nothing.
****************************************************************************/
void bhEventPoll(int fd, int flags, void (*hdlr)(struct epoll_event *evt))
{
   struct epoll_event ev;
   int ret;

   ev.events   = flags;
   ev.data.ptr = hdlr;

   ret = epoll_ctl(epfd, EPOLL_CTL_ADD, fd, &ev);
   if(ret)
   {
      bhLogErr("%s: epoll_ctl returned %d- %s\n", __func__, ret, strerror(errno) );
   }
}

/****************************************************************************
** FUNCTION:   bhEventPollUnReg
**
** PURPOSE:    Un-register a new event handler for a given file descriptor.
**
** PARAMETERS: fd      - file descriptor on which to poll
**
** RETURNS:    Nothing.
****************************************************************************/
void bhEventPollUnReg(int fd)
{
   int ret;
   ret = epoll_ctl(epfd, EPOLL_CTL_DEL, fd, NULL);
   if(ret)
   {
      bhLogErr("%s: epoll_ctl returned %d- %s\n", __func__, ret, strerror(errno) );
   }
}

/* Clean up file descriptor for HAL event */
static void halevent_cleanup(void* arg)
{
   if( epfd >= 0 )
   {
       close(epfd);
       epfd = -1;
   }
}

/*****************************************************************************
** FUNCTION:   event_task
**
** PURPOSE:    Board HAL event processing thread.
**
** PARAMETERS: arg - not used
**
** RETURNS:    none
*****************************************************************************/
static void event_task(void *arg)
{
   int ret, i;
   int cleanup_pop_arg = 1;

   bhLogNotice("%s: Enter\n", __func__);


   pthread_cleanup_push(halevent_cleanup, NULL);

   while(!halt_events)
   {
      ret = epoll_wait(epfd, evlist, MAX_EVENTS, EVENT_POLL_PERIOD_MS);
      if(ret < 0)
      {
         if(errno == EINTR)
            continue;
      }

      /* Handle all the events */
      for(i = 0; i < ret; i++)
      {
         void (*hdlr)(struct epoll_event *evt) = evlist[i].data.ptr;
         if(hdlr)
            hdlr(&evlist[i]);
      }
   }

   pthread_cleanup_pop(cleanup_pop_arg);
}
