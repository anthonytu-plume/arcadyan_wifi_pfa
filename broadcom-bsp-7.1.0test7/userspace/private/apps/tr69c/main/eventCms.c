/***********************************************************************
 *
 *  Copyright (c) 2017  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2017:proprietary:standard

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <errno.h>
/*#ifdef linux */
#include <sys/select.h>
/*#endif  */
/* #ifdef __NetBSD__  */
#include <sys/types.h>
#include <unistd.h>
/* #endif   */
#include <sys/time.h>
#include <string.h>

/* #define USE_SYSINFO */
#if defined(linux) && defined(USE_SYSINFO)
#include <sys/sysinfo.h>
#endif
#include <syslog.h>

#include "cms_util.h"
#include "bcm_webproto.h"
#include "informer_public.h"


extern ACSState       acsState;

extern int tr69cTerm;            /* defined in main.c */


/*#define DEBUG*/
#undef DEBUG
/*#define DEBUG_TIMER */
/*#define DEBUG_LISTENER*/
/*#define DEBUG_IDLE*/
/*#define DEBUG_CALLBACK */

#ifdef DEBUG
#ifndef DEBUG_TIMER
#define DEBUG_TIMER
#endif
#ifndef DEBUG_LISTENER
#define DEBUG_LISTENER
#endif
#ifndef DEBUG_CALLBACK
#define DEBUG_CALLBACK
#endif
#ifndef DEBUG_IDLE
#define DEBUG_IDLE
#endif
#endif

UBOOL8 keepLooping=TRUE;

void eventLoop(void)
{
   int            i, n;
   int            res;
   fd_set         rfds, wfds, efds;
   struct timeval tm;
   Listener       *l;
   UINT32         numEvents;
   UINT32         nextEventMs;  /* number of milli-seconds until next event */
   CmsRet         ret;

   numEvents = cmsTmr_getNumberOfEvents(webprotoAppCB.tmrHandle);
   cmsLog_notice("entering eventLoop with %u events, listeners=%p",
                 numEvents, webprotoAppCB.listeners);

   if (numEvents > 0)
   {
      cmsTmr_dumpEvents(webprotoAppCB.tmrHandle);
   }

   
   while (keepLooping)
   {
      /*
       * Set the select fds structures based on the registered listeners.
       */
      n = 0;
      FD_ZERO(&rfds);
      FD_ZERO(&wfds);
      FD_ZERO(&efds);
      for (l = webprotoAppCB.listeners; l; l = l->next)
      {
         /* paranoid check */
         if ((l->fd < MIN_LISTENER_FD) || (l->fd > MAX_LISTENER_FD))
         {
            cmsLog_error("Don't set fd=%d", l->fd);
            continue;
         }

         switch (l->type)
         {
            case iListener_Read:
               FD_SET(l->fd, &rfds);
               break;
            case iListener_Write:
               FD_SET(l->fd, &wfds);
               break;
            case iListener_ReadWrite:
               FD_SET(l->fd, &rfds);
               FD_SET(l->fd, &wfds);
               break;
            case iListener_Except:
               FD_SET(l->fd, &efds);
               break;
            default:
               cmsLog_error("Impossible error: illegal listener type (%d)", l->type);
               break;
         }
         if (n <= l->fd)
         {
            n = l->fd + 1;
         }
      }


      /*
       * Set our select timeout based on time to next event in our timer handle.
       * Periodic inform is also inside of the timer handle.
       */
      if ((ret = cmsTmr_getTimeToNextEvent(webprotoAppCB.tmrHandle, &nextEventMs)) == CMSRET_NO_MORE_INSTANCES)
      {
         cmsLog_debug("no more events, set timeout to %d", EVENTLOOP_MAX_SLEEP_SECS);
         tm.tv_sec  = EVENTLOOP_MAX_SLEEP_SECS;
         tm.tv_usec = 0;
      }
      else
      {
         const UINT32 sched_lag_time=10;

         /* stole this little piece of code from oal_event.c */
         /* add another 10ms to the next scheduled event so that by the time
          * we wake up, it will definately be time for that event to execute. */
         if (nextEventMs < UINT32_MAX - sched_lag_time)
         {
            nextEventMs += sched_lag_time;
         }

         tm.tv_sec = nextEventMs / MSECS_IN_SEC;
         tm.tv_sec = (tm.tv_sec > EVENTLOOP_MAX_SLEEP_SECS) ? EVENTLOOP_MAX_SLEEP_SECS : tm.tv_sec;
         tm.tv_usec = (nextEventMs % MSECS_IN_SEC) * USECS_IN_MSEC;
      }

      // This tr69cTerm var is a bit odd.  When tr69c receives a SIGTERM or
      // a CMS shutdown message, tr69c wants to go through 2 additional timer
      // firings (delayedTermFunc, sendInform) before it is ready to shut
      // down.  But it also set tr69cTerm to 1, but we don't want to act on
      // that until the timer firings are done.  Seems like this variable
      // needs to be a state machine, going through a sequence of steps,
      // instead of just a 0/1 boolean.  Anyways, leave the logic as is for
      // now, and revisit later.  (tr69c probably does not have enough 
      // time to go through all the steps of a shutdown sequence).
      if (tr69cTerm)
      {
         cmsLog_notice("tr69cTerm is set, break out of eventLoop");
         keepLooping = FALSE;
         break;
      }

      /*
       * Now call select() using the info we constructed in the two
       * previous blocks of code.
       */
      cmsLog_debug("calling select with timeout %ld.%03ld secs",
                      tm.tv_sec, (tm.tv_usec / USECS_IN_MSEC));
      res = select(n, &rfds, &wfds, &efds, &tm);

      if (res < 0 && errno != EINTR)
      {
         cmsLog_error("Error in select (%d=%s)", errno, strerror(errno));
         continue;
      }
      else if (res < 0 && errno == EINTR)
      {
         /* interrupted by some signal, just go do select again. */
         continue;
      }

      // Check tr69cTerm one more time before doing any processing.
      if (tr69cTerm)
      {
         cmsLog_notice("tr69cTerm is set after select, break out of eventLoop");
         keepLooping = FALSE;
         break;
      }


      /*
       * service all timer events that are due (there may be no events due
       * if we woke up from select because of activity on the fds).
       */
      cmsTmr_executeExpiredEvents(webprotoAppCB.tmrHandle);


      /* Now service the listener events, if any (res may be 0) */
      for (i = 0; i < res; ++i)
      {
         /* this is to keep trying until the number of fd returned from*/
         /* the select are processed */
         for (l = webprotoAppCB.listeners; l; l = l->next)
         {
            if (FD_ISSET(l->fd, &rfds) || FD_ISSET(l->fd, &wfds) || FD_ISSET(l->fd, &efds))
            {
               /* Clear the fd in the fdset so we don't call the func again */
               FD_CLR(l->fd, &rfds);
               FD_CLR(l->fd, &wfds);
               FD_CLR(l->fd, &efds);

               l->func(l->handle);    /* l is invalid following this call */
               break;
            }
         }
      }
   }   /* end of while (keepLooping) */

   cmsLog_notice("exiting from bottom of function");

   return;
}

void eventLoop_stop(void)
{
   keepLooping = FALSE;
}

