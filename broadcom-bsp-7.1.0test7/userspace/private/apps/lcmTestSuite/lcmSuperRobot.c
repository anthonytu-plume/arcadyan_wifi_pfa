/***********************************************************************
 *
 *  Copyright (c) 2023  Broadcom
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

#include <stdlib.h>
#include <string.h>
#include <poll.h>
#include <signal.h>
#include <pthread.h>
#include <errno.h>
#include <fcntl.h>

#include "beep_common.h"
#include "lcmTestSuite.h"
#include "lcm.h"
#include "cms_msg_modsw.h"
#include "cms_eid.h"
#include "cms.h"
#include "bcm_ulog.h"
#include "cms_util.h"

int errno;
SINT32 busFd=-1;
void *msgHandle = NULL;
void *tmrHandle = NULL;
pthread_t tid=0;

static int isCalculating = 0;
static unsigned long long do_math_counts = 0;

static unsigned int memSize = 0;
static unsigned long totalMemSize = 0;
static unsigned int flashSize = 0;
static char *steal_mem_ptr = NULL;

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

   ret = (BcmRet)cmsMsg_initOnBus(EID_LCMSUPERROBOT, 0, busName, &msgHandle);

   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("msg initialization failed, ret=%d", ret);
      goto out;
   }

   ret = (BcmRet)cmsMsg_receiveWithTimeout(msgHandle, &buf, 1000);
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

static void cleanupRobot(void)
{
   cmsTmr_cleanup(&tmrHandle);
   cmsMsg_cleanup(&msgHandle);
}

static int echo_handler(const CmsMsgHeader *msg)
{
   int rv = 0;
   char *str = (char *)(msg+1);

   if (!str)
   {
      bcmuLog_error("NULL string");
      rv = -1;
      goto out;
   }

   printf("SuperROBOT: Echo String <%s>\n", str);

out:
   return rv;
}

static void crash_handler(void)
{
   char *ptr = NULL;
   *ptr = 'a';
}

static void memory_handler(const CmsMsgHeader *msg)
{
   char *ptr = NULL;
   CmsMsgHeader msgout;

   memSize = msg->wordData;
   ptr = (char *)realloc(steal_mem_ptr, (totalMemSize+memSize) * 1024);
   if (ptr != NULL)
   {
      totalMemSize += memSize;
      bzero(ptr, totalMemSize * 1024);
      printf("  Success! (ptr:%p)\n", ptr);
      steal_mem_ptr = ptr;
   }
   else
      bcmuLog_error("Failed!");

   printf("Total %lu KB memory allocated\n", totalMemSize);

   memset(&msgout, 0, sizeof(msgout));
   msgout.src = EID_LCMSUPERROBOT;
   msgout.dst = EID_LCMMASTER;
   msgout.type = CMS_MSG_LCM_TEST_ROBOT_CONSUME_MEMORY;
   msgout.wordData = totalMemSize;

   if ((BcmRet)cmsMsg_send(msgHandle, &msgout) != BCMRET_SUCCESS)
   {
      bcmuLog_error("msg send failed");
   }
}

static void flash2_handler(const CmsMsgHeader *msg)
{
   CmsMsgHeader msgout;
   unsigned long i = 0;
   int fd;
   ssize_t s = 0;
   char data[1024] = {[0 ... 1023] = 5};
   int errnum = 0;
   unsigned int rc = 0;

   flashSize = msg->wordData;

   fd = open(SPROBOT_TEST_FILE, O_CREAT | O_WRONLY | O_APPEND, S_IRUSR);
   if(fd != -1)
   {
      for(i = 0 ; i < flashSize ; i++)
      {
         s = write(fd, data, 1024);
         if(s == -1)
         {
            errnum = errno;
            break;
         }
      }
      close(fd);

      if(s == -1)
      {
         printf("lcmSuperRobot: Error: %s\n", strerror( errnum ));
         if(errnum == ENOSPC)
          rc = 1; /* No space left on device */
         else
          rc = 2; /* the other errors */
      }
      else
      {
         printf("lcmSuperRobot: %lu KB stolen successfully.\n", i);
         errnum = 0;
      }
   }
   else
   {
      printf ("lcmSuperRobot: could not open %s\n", SPROBOT_TEST_FILE);
      rc = 2;
   }

   memset(&msgout, 0, sizeof(msgout));
   msgout.src = EID_LCMSUPERROBOT;
   msgout.dst = EID_LCMMASTER;
   msgout.type = CMS_MSG_LCM_TEST_ROBOT_CONSUME_FLASH;
   msgout.wordData = rc;

   if ((BcmRet)cmsMsg_send(msgHandle, &msgout) != BCMRET_SUCCESS)
   {
      bcmuLog_error("msg send failed");
   }
}

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

void *math_thread(void *parm __attribute__ ((unused)))
{
   int tmp;
   tid = pthread_self();

   pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, NULL);
   pthread_setcanceltype(PTHREAD_CANCEL_ASYNCHRONOUS, &tmp);
   while (isCalculating)
   {
      int i = 0;
      long double result = 1.0f;

      for (i = 0 ; i < 99 ; i++)
          result = result * 15.0f;
      pthread_mutex_lock(&mutex);
      do_math_counts++;
      pthread_mutex_unlock(&mutex);
   }
   pthread_exit(&tmp);

   return NULL;
}

int math_process(UBOOL8 start)
{
   int ret=0;

   if (start == FALSE)
   {
      /* if previous thread is active, kill it */
      if (tid)
      {
         pthread_cancel(tid);
         ret = pthread_join(tid, NULL);
      }
   }
   else if (tid == 0)
   {
      ret = pthread_create(&tid, NULL, math_thread, NULL);

      if (ret != 0)
      {
         bcmuLog_error("thread creation failed");
      }
   }

   return ret;
}

static void math_handler(UBOOL8 start)
{

   if (start)
   {
      if (tid == 0)
      {
         pthread_mutex_lock(&mutex);
         isCalculating = 1;
         do_math_counts=0;
         pthread_mutex_unlock(&mutex);

         math_process(start);
      }
      else
      {
         bcmuLog_error("lcmSuperRobot: Another calculation is on-going!");
      }
   }
   else
   {
      char *buf = NULL;
      CmsMsgHeader *msgout;
      unsigned long long *ptr;


      if (tid == 0)
      {
         return;
      }

      pthread_mutex_lock(&mutex);
      isCalculating = 0;
      pthread_mutex_unlock(&mutex);
      math_process(start);

      tid = 0;

      buf = (char *)calloc(1, sizeof(CmsMsgHeader) + sizeof(do_math_counts));
      if (buf == NULL)
      {
         bcmuLog_error("malloc failed");
         return;
      }

      msgout = (CmsMsgHeader *)buf;
      msgout->src = EID_LCMSUPERROBOT;
      msgout->dst = EID_LCMMASTER;
      msgout->type = CMS_MSG_LCM_TEST_ROBOT_CONSUME_COMPUTATION;
      msgout->dataLength = sizeof(do_math_counts);

      ptr = (unsigned long long *)(msgout+1);
      /* the math counts needs to be devided by 50 to make sure it fits the bbc client scale 
       * on the demo graph.   In baseshell, the computation result is much higher 
       */      
      *ptr = (unsigned long long)(do_math_counts/50);

      if ((BcmRet)cmsMsg_send(msgHandle, msgout) != BCMRET_SUCCESS)
      {
         bcmuLog_error("msg send failed");
      }

      free((void *)buf);
   }
}

static void get_computation_cnt_handler(const CmsMsgHeader *msg)
{
   char replyBuf[sizeof(CmsMsgHeader)+sizeof(do_math_counts)]={0};
   CmsMsgHeader *reply = (CmsMsgHeader *)replyBuf;
   unsigned long long *ptr = (unsigned long long *)(reply+1);

   reply->src = msg->dst;
   reply->dst = msg->src;
   reply->flags_response = 1;
   reply->type = CMS_MSG_LCM_TEST_ROBOT_GET_COMPUTATION_CNT;
   reply->dataLength = sizeof(do_math_counts);

   *ptr = (unsigned long long)(do_math_counts/50);

   if ((BcmRet)cmsMsg_send(msgHandle, reply) != BCMRET_SUCCESS)
   {
      bcmuLog_error("msg send failed");
   }
}

static int msgHandler(const CmsMsgHeader *msg)
{
   int rv = 0;

   if (msg->src != EID_LCMMASTER)
   {
      bcmuLog_error("Request not from lcmMaster, ignore it");
      goto out;
   }

   switch ((unsigned int)msg->type)
   {
      case CMS_MSG_SET_LOG_LEVEL:
         if ((BcmRet)cmsMsg_sendReply(msgHandle, msg, BCMRET_SUCCESS) != BCMRET_SUCCESS)
         {
            bcmuLog_error("send response for msg 0x%x failed", msg->type);
         }
         rv = 0;
         break;

      case CMS_MSG_SET_LOG_DESTINATION:
         cmsLog_setDestination(msg->wordData);
         if ((BcmRet)cmsMsg_sendReply(msgHandle, msg, BCMRET_SUCCESS) != BCMRET_SUCCESS)
         {
            bcmuLog_error("send response for msg 0x%x failed", msg->type);
         }
         rv = 0;
         break;

      case CMS_MSG_LCM_TEST_METHOD_ECHO:
         rv = echo_handler(msg);
         break;

      case CMS_MSG_LCM_TEST_METHOD_MEMORY:
         memory_handler(msg);
         break;

      case CMS_MSG_LCM_TEST_METHOD_FLASH2:
         flash2_handler(msg);
         break;

      case CMS_MSG_LCM_TEST_METHOD_CRASH:
         crash_handler();
         break;

      case CMS_MSG_LCM_TEST_METHOD_DOMATH:
         math_handler(TRUE);
         break;

      case CMS_MSG_LCM_TEST_METHOD_STOPMATH:
         math_handler(FALSE);
         break;

      case CMS_MSG_LCM_TEST_METHOD_FREERESOURCE:
         {
            unlink(SPROBOT_TEST_FILE);
            unlink(DEFAULT_CORE_DUMP_FILE);

            /* free allocated memory for stealing memory */
            free(steal_mem_ptr);
            steal_mem_ptr = NULL;
            totalMemSize = 0;

            pthread_mutex_lock(&mutex);
            do_math_counts=0;
            pthread_mutex_unlock(&mutex);
         }
         break;

      case CMS_MSG_LCM_TEST_ROBOT_GET_COMPUTATION_CNT:
         get_computation_cnt_handler(msg);
         break;

      default:
         bcmuLog_notice("Invalid message type (0x%x)", (unsigned int)msg->type);
         rv = 0;
    }

out:
    return rv;
}

static int messageLoop(void)
{
   struct pollfd fds[TEST_MAX_POLL_ELEMENTS];
   int i, nfds;
   int rv = 0;
   BcmRet ret;

   memset(fds, 0 , sizeof(fds));

   fds[0].fd = busFd;
   fds[0].events = POLLIN;
   nfds = 1;

   while (1)
   {
      cmsTmr_executeExpiredEvents(tmrHandle);

      rv = poll(fds, (nfds_t)nfds, 1000);
      if (rv <= 0)
         continue;

      for (i=0; i<nfds; i++)
      {
         if(fds[i].revents == 0)
           continue;

         if (fds[i].fd == busFd && fds[i].events & POLLIN)
         {
            CmsMsgHeader *msg = NULL;

            ret = (BcmRet)cmsMsg_receiveWithTimeout(msgHandle, &msg, 1000);
            if (ret != BCMRET_SUCCESS)
            {
               bcmuLog_error("Failed to receive message (ret=%d)", ret);
               goto out;
            }
            else
            {
               rv = msgHandler(msg);
               CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
               if(rv)
                  break;
            }            
         }
      }
   }

out:
   return rv;
}

int main(int argc, char **argv)
{
   SINT32 c, logLevelNum;
   UBOOL8 useConfiguredLogLevel=TRUE;
   BcmuLogLevel logLevel=BCMULOG_DEFAULT_LEVEL;
   BcmRet ret = BCMRET_SUCCESS;
   int rv;

   while ((c = getopt(argc, argv, "v:")) != -1)
   {
      switch(c)
      {
      case 'v':
         logLevelNum = atoi(optarg);
         if (logLevelNum == 0)
         {
            bcmuLog_setLevel(BCMULOG_LEVEL_ERR);
         }
         else if (logLevelNum == 1)
         {
            bcmuLog_setLevel(BCMULOG_LEVEL_NOTICE);
         }
         else
         {
            bcmuLog_setLevel(BCMULOG_LEVEL_DEBUG);
         }
         useConfiguredLogLevel = FALSE;
         break;

      default:
         bcmuLog_error("bad arguments, exit");
         exit(-1);
      }
   }

   if (useConfiguredLogLevel)
   {
      bcmuLog_setLevel(logLevel);
   }

   bcmuLog_setName("lcmSuperRobot");
   signal(SIGPIPE, SIG_IGN);

   if ((ret = initMsgBus()) != BCMRET_SUCCESS)
   {
      bcmuLog_error("Msg bus initialization of lcmSuperRobot failed");
      exit(-1);
   }

   rv = messageLoop();

   cleanupRobot();

   return rv;   
}
