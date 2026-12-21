/***********************************************************************
 *
 *
<:copyright-BRCM:2020:proprietary:standard

   Copyright (c) 2020 Broadcom
   All Rights Reserved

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


/*!\file sysdir_notifier.c
 * \brief A helper app for the sys_directory server.  When sys_directory wants
 *        to notify subscribers of an event change, sys_directory will
 *        ask sysdir_notify to send out the messages on the Z-Bus.  Splitting
 *        the work prevents loops and delays in case a notification call
 *        triggers another call to sys_directory.
 */

#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/time.h>
#include <errno.h>

#include "bcm_retcodes.h"
#include "cms_util.h"
#include "bcm_ulog.h"
#include "bcm_fsutils.h"
#include "cms_msg_pubsub.h"
#include "sys_directory.h"
#include "bcm_zbus_intf.h"


/* forward declarations */
static BcmRet init_msgBus();
static SINT32 notifier_mainLoop();

void *msgHandle=NULL;


static void usage()
{
   printf("usage: sysdir_notifier [-v num]\n");
   return;
}


int main(int argc, char **argv)
{
   SINT32 r, c, logLevelNum;
   BcmuLogLevel logLevel=BCMULOG_DEFAULT_LEVEL;
   BcmRet ret;

   /* parse command line args */
   while ((c = getopt(argc, argv, "v:")) != -1)
   {
      switch(c)
      {
      case 'v':
         logLevelNum = atoi(optarg);
         if (logLevelNum == 0)
         {
            logLevel = BCMULOG_LEVEL_ERR;
         }
         else if (logLevelNum == 1)
         {
            logLevel = BCMULOG_LEVEL_NOTICE;
         }
         else
         {
            logLevel = BCMULOG_LEVEL_DEBUG;
         }
         break;

      default:
         usage();
         printf("%s: bad arguments, exit\n", argv[0]);
         exit(-1);
      }
   }

   bcmuLog_setLevel(logLevel);

   ret = init_msgBus();
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("init msgBus failed ret=%d", ret);
      exit(-1);
   }

   bcmuLog_notice("calling notifier_mainLoop()");
   r = notifier_mainLoop();

   return r;
}


/** connect to my local msg bus.
 */
BcmRet init_msgBus()
{
   CmsEntityId eid=EID_SYSDIR_NOTIFIER;
   const char *busName=SYS_DIRECTORY_MSG_BUS;
   BcmRet ret;

   ret = (BcmRet) cmsMsg_initOnBus(eid, 0, busName, &msgHandle);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("Could not init connection to %s, ret=%d", busName, ret);
      return ret;
   }

   bcmuLog_notice("Connected to sys_directory msg bus");
   return ret;
}


static UBOOL8 firstNotifyToSysmgmt = TRUE;
static UBOOL8 firstNotifyToTr69 = TRUE;
static UBOOL8 firstNotifyToUsp = TRUE;

void processCmsMessage(CmsMsgHeader *msg)
{
   bcmuLog_notice("got msg type=0x%x wordData=%d src=%d dst=%d",
                  msg->type, msg->wordData, msg->src, msg->dst);

   switch (msg->type)
   {
      case CMS_MSG_NOTIFY_EVENT:
         {
            // Extract the data from msg and send out on ZBus
            const SysDirSubscriber *sub=(SysDirSubscriber *) (msg+1);
            const char *strData = (const char *) (sub+1);

            // DBus seems to take a long time to process a component's
            // registration of the notify method.  During system startup,
            // if we need to send a namespace notification to a component,
            // sometimes the call to the notify method would fail.
            // Should this be generalized to all components?  or retry on error?
            if (!strcmp(sub->compName, BDK_COMP_SYSMGMT) &&
                firstNotifyToSysmgmt)
            {
               // Give sysmgmt_md extra time to register its methods on bus.
               bcmuLog_notice("First notify to sysmgmt, sleep(2)...");
               sleep(2);
               firstNotifyToSysmgmt = FALSE;
            }
            else if (!strcmp(sub->compName, BDK_COMP_TR69) &&
                     firstNotifyToTr69)
            {
               bcmuLog_notice("First notify to tr69, sleep(2)...");
               sleep(2);
               firstNotifyToTr69 = FALSE;
            }
            else if (!strcmp(sub->compName, BDK_COMP_USP) &&
                     firstNotifyToUsp)
            {
               bcmuLog_notice("First notify to USP, sleep(2)...");
               sleep(2);
               firstNotifyToUsp = FALSE;
            }

#ifdef TODO_IN_DEVEL_506L01
            // Re-direct all sysmgmt event messages to sysmgmt_nb_svr to avoid
            // lockup and delays.
            if (!strcmp(sub->compName, BDK_COMP_SYSMGMT))
            {
               snprintf(sub->compName, sizeof(sub->compName), BDK_APP_SYSMGMT_NB);
               bcmuLog_notice("redirect namespace event to %s", sub->compName);
            }
#endif

            zbus_out_notifyEvent(sub->compName, msg->wordData, sub->eid,
                                 strData);
         }
         break;

      default:
         bcmuLog_error("Unrecognized msg 0x%x from %d to %d",
                       msg->type, msg->src, msg->dst);
         break;
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
   return;
}


SINT32 notifier_mainLoop()
{
   UBOOL8 keepLooping=TRUE;
   fd_set readFdsMaster, readFds;
   fd_set errorFdsMaster, errorFds;
   SINT32 commFd;
   SINT32 n, maxFd;
   BcmRet ret;
   CmsMsgHeader *msg=NULL;

   /* set up all the fd stuff for select */
   FD_ZERO(&readFdsMaster);
   FD_ZERO(&errorFdsMaster);

   cmsMsg_getEventHandle(msgHandle, &commFd);
   FD_SET(commFd, &readFdsMaster);
   maxFd = commFd;

   while (keepLooping)
   {
      readFds = readFdsMaster;
      errorFds = errorFdsMaster;
      n = select(maxFd+1, &readFds, NULL, &errorFds, NULL);

      if (bcmUtl_isShutdownInProgress())
      {
         // Don't send any notifications if we are shutting down, target MD's
         // might have already exited.
         cmsLog_notice("shutdown_in_progress detected, exit");
         return 0;
      }

      if (n <= 0)
      {
         /* interrupted by signal or something, continue */
         continue;
      }

      if (FD_ISSET(commFd, &readFds))
      {
         if ((ret = (BcmRet) cmsMsg_receive(msgHandle, &msg)) != BCMRET_SUCCESS)
         {
            if (ret == BCMRET_DISCONNECTED)
            {
               bcmuLog_notice("detected exit of msgBus, sysdir_notifier will also exit");
               return -1;
            }
            else
            {
               /* try to keep running after a 100ms pause */
               bcmuLog_error("error during cmsMsg_receive, ret=%d", ret);
               usleep(100 * USECS_IN_MSEC);
               continue;
            }
         }

         // callee will free the msg after it is done with it.
         processCmsMessage(msg);
      }
   }

   return 0;
}



