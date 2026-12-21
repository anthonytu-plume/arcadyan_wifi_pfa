/***********************************************************************
 *
 *  Copyright (c) 2023  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:standard 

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

#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <sys/stat.h>
#include <errno.h>
#include <pthread.h>

#include "libwebsockets.h"

#include "log.h"
#include "config.h"
#include "server.h"
#include "protocol.h"
#include "client.h"
#include "targets.h"
#include "util.h"

#include "cms_msg_modsw.h"
#include "bcm_ulog.h"
#include "beep_common.h"
#include "lcm.h"

#define TEST_MAX_POLL_ELEMENTS 8

SINT32 busFd = -1;
void *msgHandle = NULL;
void *tmrHandle = NULL;

void *msgHandleTask = NULL;

static void *websockets_task(void *data  __attribute__((unused)))
{
   BcmRet ret = BCMRET_SUCCESS;

   ret = (BcmRet)cmsMsg_initOnBusWithTimeout
      (EID_BBCD, EIF_MULTIPLE_THREADS, OPENPLAT_MSG_BUS,
       3 * MSECS_IN_SEC, &msgHandleTask);

   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("msgHandleTask initialization failed, ret=%d", ret);
      goto out;
   }

   while (1)
   {
      util_sleep(MSECS_IN_SEC);
      /* start websockets server */
      server_stack();
   }

   cmsMsg_cleanup(&msgHandleTask);

out:

   pthread_exit(NULL);

   return NULL;
}

BcmRet initMsgBus(void)
{
   BcmRet ret = BCMRET_SUCCESS;
   int sessionPid = 0;
   CmsMsgHeader *buf = NULL;
   const char *busName = OPENPLAT_MSG_BUS;

   if ((sessionPid = setsid()) == -1)
   {
      bcmuLog_error("Could not detach from terminal");
   }
   else
   {
      bcmuLog_debug("Detached from terminal");
   }

   ret = (BcmRet)cmsMsg_initOnBusWithTimeout
      (EID_BBCD, EIF_MULTIPLE_THREADS, busName,
       3 * MSECS_IN_SEC, &msgHandle);

   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("msg initialization failed, ret=%d", ret);
      goto out;
   }

   ret = (BcmRet)cmsMsg_receiveWithTimeout(msgHandle, &buf, MSECS_IN_SEC);
   if (ret == BCMRET_SUCCESS)
   {
      CMSMEM_FREE_BUF_AND_NULL_PTR(buf);
   }

   cmsMsg_getEventHandle(msgHandle, &busFd);
   if (busFd < 0)
   {
      ret = BCMRET_INTERNAL_ERROR;
      goto out;
   }

   if ((ret = (BcmRet)cmsTmr_init(&tmrHandle)) != BCMRET_SUCCESS)
   {
      bcmuLog_error("cmsTmr_init failed, ret=%d", ret);
   }

out:

   return ret;
}

static void usage(char *progName)
{
   printf("usage: %s [-v num] \n", progName);
   printf("       v: set verbosity, where num==0 is LOG_ERROR, 1 is LOG_NOTICE, all others is LOG_DEBUG\n");
   exit(1);
}

static void bbcd_init(int argc, char *argv[])
{
   BcmRet ret = BCMRET_SUCCESS;
   /* parse command line args */
   int c = 0, logLevelNum = 0;
   LOG_LEVEL logLevel = BBC_LOG_ERROR;

   bbcLog_info("===>Entered: argv[0]=%s", argv[0]);

   /* parse command line args */
   while ((c = getopt(argc, argv, "v:")) != -1)
   {
      switch(c)
      {
         case 'v':
            logLevelNum = atoi(optarg);

            switch (logLevelNum)
            {
               case 1:
                  logLevel = BBC_LOG_INFO;
                  break;
               case 2:
                  logLevel = BBC_LOG_DEBUG;
                  break;
               case 3:
                  logLevel = BBC_LOG_VERBOSE;
                  break;
               default:
                  logLevel = BBC_LOG_ERROR;
                  break;
            }

            bbc_log_set(logLevel);

            break;

         default:
            usage(argv[0]);
            bbcLog_error("bad arguments, exit");
            exit(-1);
      }
   }

   bcmuLog_setName("bbcd");
   signal(SIGPIPE, SIG_IGN);

   if ((ret = initMsgBus()) != BCMRET_SUCCESS)
   {
      bcmuLog_error("Msg bus initialization of bbcd failed");
      exit(-1);
   }
}

static int msgHandler(const CmsMsgHeader *msg)
{
   int rv = 0;

   switch ((unsigned int)msg->type)
   {
      case CMS_MSG_SET_LOG_LEVEL:
         if ((BcmRet)cmsMsg_sendReply(msgHandle,
                                      msg,
                                      BCMRET_SUCCESS) != BCMRET_SUCCESS)
         {
            bcmuLog_error("send response for msg 0x%x failed", msg->type);
         }
         rv = 0;
         break;

      case CMS_MSG_SET_LOG_DESTINATION:
         cmsLog_setDestination(msg->wordData);
         if ((BcmRet)cmsMsg_sendReply(msgHandle,
                                      msg,
                                      BCMRET_SUCCESS) != BCMRET_SUCCESS)
         {
            bcmuLog_error("send response for msg 0x%x failed", msg->type);
         }
         rv = 0;
         break;

      default:
         bcmuLog_notice("Invalid message type (0x%x)", (unsigned int)msg->type);
         rv = 0;
    }

    return rv;
}

static void bbcd_clean(void)
{
   cmsTmr_cleanup(&tmrHandle);
   cmsMsg_cleanup(&msgHandle);
}

static void bbcd_sigHandler(int sig)
{
   if (sig == SIGSEGV || sig == SIGBUS || sig == SIGILL ||
       sig == SIGFPE || sig == SIGABRT)
   {
      /* Fatal synchronous signal: process state may be corrupt. AS-safe only. */
      signal(sig, SIG_DFL);
      raise(sig);
      return;
   }

   bcmuLog_error("bbcd: Caught signal %d\n", sig);

   server_exit();

   client_exit();

   bbcd_clean();

   pthread_exit(NULL);

   exit(0);
}

static int bbcd_main_loop(void)
{
   int i = 0, nfds = 0;
   int rv = 0;
   pthread_t tid_websockets = 0;
   struct pollfd fds[TEST_MAX_POLL_ELEMENTS];
   struct sigaction sigIntHandler;
   BcmRet ret = BCMRET_SUCCESS;

   rv = pthread_create(&tid_websockets, NULL, &websockets_task, NULL);
   if (rv != 0)
   {
      bcmuLog_error("\nCan't create websockets thread :[%s]", strerror(rv));
      return rv;
   }

   // SigHandler Init
   sigIntHandler.sa_handler = bbcd_sigHandler;
   sigemptyset(&sigIntHandler.sa_mask);
   sigIntHandler.sa_flags = 0;

   sigaction(SIGINT, &sigIntHandler, NULL);
   sigaction(SIGQUIT, &sigIntHandler, NULL);
   sigaction(SIGTERM, &sigIntHandler, NULL);
   sigaction(SIGILL, &sigIntHandler, NULL);
   sigaction(SIGABRT, &sigIntHandler, NULL);
   sigaction(SIGFPE, &sigIntHandler, NULL);
   sigaction(SIGSEGV, &sigIntHandler, NULL);
   sigaction(SIGPIPE, &sigIntHandler, NULL);        
   sigaction(SIGBUS, &sigIntHandler, NULL);
   sigaction(SIGXCPU, &sigIntHandler, NULL);
   sigaction(SIGXFSZ, &sigIntHandler, NULL);


   memset(fds, 0 , sizeof(fds));

   fds[0].fd = busFd;
   fds[0].events = POLLIN;
   nfds = 1;

   while (1)
   {
      cmsTmr_executeExpiredEvents(tmrHandle);

      rv = poll(fds, (nfds_t)nfds, MSECS_IN_SEC);
      if (rv <= 0)
         continue;

      for (i = 0; i < nfds; i++)
      {
         if (fds[i].revents == 0)
           continue;

         if (fds[i].fd == busFd && fds[i].events & POLLIN)
         {
            CmsMsgHeader *msg = NULL;

            ret = (BcmRet)cmsMsg_receiveWithTimeout(msgHandle, &msg, MSECS_IN_SEC);
            if (ret != BCMRET_SUCCESS)
            {
               if (!cmsFil_isFilePresent(SMD_SHUTDOWN_IN_PROGRESS))
                  bcmuLog_error("Failed to receive message (ret=%d)", ret);
               break;
            }
            else
            {
               rv = msgHandler(msg);
               CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
               if (rv)
                  break;
            }
         }
      }
   }

   return rv;
}

int main(int argc, char *argv[])
{
   int rv = 0;
   char bbcdWorkDir[BUFLEN_128] = {0};
   const char *dataDirName = NULL;

   bbcd_init(argc, argv);

   beepParam_getPersistentDirName(&dataDirName);
   sprintf(bbcdWorkDir, "%s%s/", dataDirName, BBCD_DIR);

   if (mkdir(bbcdWorkDir, 0755) && (errno != EEXIST))
   {
      cmsLog_debug("  Warning: Failed to make work dir %s. errno=%d",
                   bbcdWorkDir, errno);
      return -1;
   }

   protocol_init();

   targets_init();

   if(0 != server_init())
   {
      cmsLog_debug("Failed to initialize BBCD server\n");
      return -1;
   }

   rv = bbcd_main_loop();

   server_exit();

   client_exit();

   bbcd_clean();

   pthread_exit(NULL);

   return rv;
}
