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

#include "beep_common.h"
#include "lcmTestSuite.h"
#include "lcm.h"
#include "cms_msg_modsw.h"
#include "cms_eid.h"
#include "cms.h"
#include "bcm_ulog.h"
#include "cms_util.h"

#define SPMASTER_NAME SP_UNIQUE_NS"spMaster"
#define COMPUTATION_RESULT "/var/ComputationDone"
#define MEMORY_CONSUME_RESULT "/var/MemoryConsume"
#define FLASH_CONSUME_RESULT "/var/FlashConsume"

SINT32 busFd=-1;
void *msgHandle = NULL;
void *tmrHandle = NULL;

static int startCpuDemo = 0;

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

   ret = (BcmRet)cmsMsg_initOnBus(EID_LCMMASTER, 0, busName, &msgHandle);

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

static void cleanupMaster(void)
{
   cmsTmr_cleanup(&tmrHandle);
   cmsMsg_cleanup(&msgHandle);
}

static int fwd_handler(const CmsMsgHeader *msg)
{
   int rv = 0;
   char *buf = NULL;
   CmsMsgHeader *msgout;

   buf = (char *)calloc(1, sizeof(CmsMsgHeader) + msg->dataLength);
   if (buf == NULL)
   {
      bcmuLog_error("malloc failed");
      rv = -1;
      goto out;
   }

   memcpy(buf, msg, sizeof(CmsMsgHeader) + msg->dataLength);

   msgout = (CmsMsgHeader *)buf;
   msgout->src = EID_LCMMASTER;
   msgout->dst = EID_LCMROBOT;

   /* send to lcmRobot */
   if ((BcmRet)cmsMsg_send(msgHandle, msgout) != BCMRET_SUCCESS)
   {
      bcmuLog_error("msg send failed");
   }

   /* send to lcmSuperRobot */
   msgout->dst = EID_LCMSUPERROBOT;
   if ((BcmRet)cmsMsg_send(msgHandle, msgout) != BCMRET_SUCCESS)
   {
      bcmuLog_error("msg send failed");
   }

   free((void *)buf);
out:
   return rv;
}

static void cpu_demo_timer_handler(void *ctx __attribute__((unused)))
{
   if (startCpuDemo == 1)
   {
      CmsMsgHeader msgout;

      memset(&msgout, 0, sizeof(msgout));

      msgout.src = EID_LCMMASTER;
      msgout.dst = EID_LCMROBOT;
      msgout.type = CMS_MSG_LCM_TEST_METHOD_STOPMATH;

      /* send to lcmRobot */
      if ((BcmRet)cmsMsg_send(msgHandle, &msgout) != BCMRET_SUCCESS)
      {
         bcmuLog_error("msg send failed");
      }

      /* send to lcmSuperRobot */
      msgout.dst = EID_LCMSUPERROBOT;
      if ((BcmRet)cmsMsg_send(msgHandle, &msgout) != BCMRET_SUCCESS)
      {
         bcmuLog_error("msg send failed");
      }
   }

   startCpuDemo = 0;
}

static int startCpuDemo_handler(UINT32 duration)
{
   int rv = 0;

   if (startCpuDemo == 0)
   {
      CmsMsgHeader msgout;

      memset(&msgout, 0, sizeof(msgout));

      msgout.src = EID_LCMMASTER;
      msgout.dst = EID_LCMROBOT;
      msgout.type = CMS_MSG_LCM_TEST_METHOD_DOMATH;

      /* send to lcmRobot */
      if ((BcmRet)cmsMsg_send(msgHandle, &msgout) != BCMRET_SUCCESS)
      {
         bcmuLog_error("msg send failed");
         goto out;
      }

      /* send to lcmSuperRobot */
      msgout.dst = EID_LCMSUPERROBOT;
      if ((BcmRet)cmsMsg_send(msgHandle, &msgout) != BCMRET_SUCCESS)
      {
         bcmuLog_error("msg send failed");
      }

      unlink(COMPUTATION_RESULT);
      startCpuDemo = 1;

      /* duration is second based. Times 1000 to be milli-second for cmsTmr */
      cmsTmr_set(tmrHandle, cpu_demo_timer_handler, NULL, duration*1000, "cpuDemo");
   }
   else
   {
      bcmuLog_error("StartCpuDemo is on-going!");
   }

out:
   return rv;
}

static int getCpuDemo_handler(const CmsMsgHeader *msg)
{
   int rv = 0;
   char *buf = NULL;
   char *tmp = NULL;
   CmsMsgHeader *msgResponse;
   unsigned long long cnt[2];
   CmsMsgHeader msgout;
   CmsMsgHeader *reply = NULL;
   unsigned long long *result = NULL;

   cnt[0] = cnt[1] = 0;
   buf = (char *)calloc(1, sizeof(CmsMsgHeader) + sizeof(cnt));
   if (buf == NULL)
   {
      bcmuLog_error("malloc failed");
      rv = -1;
      goto out;
   }

   memset(&msgout, 0, sizeof(msgout));

   msgout.src = EID_LCMMASTER;
   msgout.dst = EID_LCMROBOT;
   msgout.flags_request = 1;
   msgout.type = CMS_MSG_LCM_TEST_ROBOT_GET_COMPUTATION_CNT;

   if ((BcmRet)cmsMsg_sendAndGetReplyBufWithTimeout(msgHandle, &msgout,
                                        &reply, MSECS_IN_SEC) == BCMRET_SUCCESS)
   {
      if (reply->dataLength < sizeof(unsigned long long))
      {
         bcmuLog_error("reply dataLength %u too small", reply->dataLength);
      }
      else
      {
         result = (unsigned long long *)(reply+1);
         cnt[0] = *result;
      }
      CMSMEM_FREE_BUF_AND_NULL_PTR(reply);
   }
   else
   {
      bcmuLog_error("msg send failed");
   }

   msgout.dst = EID_LCMSUPERROBOT;
   if ((BcmRet)cmsMsg_sendAndGetReplyBufWithTimeout(msgHandle, &msgout,
                                        &reply, MSECS_IN_SEC) == BCMRET_SUCCESS)
   {
      if (reply->dataLength < sizeof(unsigned long long))
      {
         bcmuLog_error("reply dataLength %u too small", reply->dataLength);
      }
      else
      {
         result = (unsigned long long *)(reply+1);
         cnt[1] = *result;
      }
      CMSMEM_FREE_BUF_AND_NULL_PTR(reply);
   }
   else
   {
      bcmuLog_error("msg send failed");
   }

   msgResponse = (CmsMsgHeader *)buf;
   msgResponse->src = msg->dst;
   msgResponse->dst = msg->src;
   msgResponse->type = msg->type;
   msgResponse->flags_response = 1;
   msgResponse->dataLength = sizeof(cnt);
   tmp = (char *)(msgResponse + 1);
   memcpy(tmp, cnt, sizeof(cnt));

   if ((BcmRet)cmsMsg_send(msgHandle, msgResponse) != BCMRET_SUCCESS)
   {
      bcmuLog_error("msg send failed");
   }

   free((void *)buf);
out:
   return rv;
}

static int getMemoryResult_handler(const CmsMsgHeader *msg)
{
   int rv = 0;
   char *buf = NULL;
   CmsMsgHeader *msgResponse;
   FILE * fp = NULL;
   MemoryResultEntry_t result[TEST_MAX_MEMORY_RESULT_ENTRIES] = {0};
   int i=0, *tmp;

   fp = fopen (MEMORY_CONSUME_RESULT, "r");
   if (fp != NULL)
   {
      while(i < TEST_MAX_MEMORY_RESULT_ENTRIES &&
            fscanf(fp, "%31s %lu", result[i].name, &result[i].bytes) == 2)
      {
         i++;
      }
      fclose(fp);
   }

   if (i >= TEST_MAX_MEMORY_RESULT_ENTRIES)
   {
      bcmuLog_error("malloc failed");
      rv = -1;
      goto out;
   }

   buf = (char *)calloc(1, sizeof(CmsMsgHeader) + sizeof(int) +
                           i * sizeof(MemoryResultEntry_t));
   if (buf == NULL)
   {
      bcmuLog_error("malloc failed");
      rv = -1;
      goto out;
   }

   msgResponse = (CmsMsgHeader *)buf;
   msgResponse->src = msg->dst;
   msgResponse->dst = msg->src;
   msgResponse->type = msg->type;
   msgResponse->flags_response = 1;
   msgResponse->dataLength = sizeof(int) + i * sizeof(MemoryResultEntry_t);
   tmp = (int *)(msgResponse + 1);

   *tmp = i;
   tmp++;

   memcpy((char *)tmp, (char *)result, i * sizeof(MemoryResultEntry_t));

   if ((BcmRet)cmsMsg_send(msgHandle, msgResponse) != BCMRET_SUCCESS)
   {
      bcmuLog_error("msg send failed");
   }

   free((void *)buf);
out:
   return rv;
}

static int getFlashResult_handler(const CmsMsgHeader *msg)
{
   int rv = 0;

   return rv;
}

static int msgHandler(const CmsMsgHeader *msg)
{
   int rv = 0;

   switch ((unsigned int)msg->type)
   {
      case CMS_MSG_SET_LOG_LEVEL:
         if ((BcmRet)cmsMsg_sendReply(msgHandle, msg, BCMRET_SUCCESS) !=
                                                                 BCMRET_SUCCESS)
         {
            bcmuLog_error("send response for msg 0x%x failed", msg->type);
         }
         rv = 0;
         break;

      case CMS_MSG_SET_LOG_DESTINATION:
         cmsLog_setDestination(msg->wordData);
         if ((BcmRet)cmsMsg_sendReply(msgHandle, msg, BCMRET_SUCCESS) !=
                                                                 BCMRET_SUCCESS)
         {
            bcmuLog_error("send response for msg 0x%x failed", msg->type);
         }
         rv = 0;
         break;

      case CMS_MSG_LCM_TEST_METHOD_ECHO:
         rv = fwd_handler(msg);
         break;

      case CMS_MSG_LCM_TEST_METHOD_MEMORY:
         unlink(MEMORY_CONSUME_RESULT);
         rv = fwd_handler(msg);
         break;

      case CMS_MSG_LCM_TEST_METHOD_FLASH:
         rv = fwd_handler(msg);
         break;

      case CMS_MSG_LCM_TEST_METHOD_FLASH2:
         unlink(FLASH_CONSUME_RESULT);
         rv = fwd_handler(msg);
         break;

      case CMS_MSG_LCM_TEST_METHOD_CRASH:
         rv = fwd_handler(msg);
         break;

      case CMS_MSG_LCM_TEST_METHOD_DOMATH:
         rv = fwd_handler(msg);
         break;

      case CMS_MSG_LCM_TEST_METHOD_STOPMATH:
         rv = fwd_handler(msg);
         break;

      case CMS_MSG_LCM_TEST_METHOD_STARTCPUDEMO:
         rv = startCpuDemo_handler(msg->wordData);
         break;

      case CMS_MSG_LCM_TEST_METHOD_GETCPUDEMO:
         rv = getCpuDemo_handler(msg);
         break;

      case CMS_MSG_LCM_TEST_METHOD_GETMEMORYRESULT:
         rv = getMemoryResult_handler(msg);
         break;

      case CMS_MSG_LCM_TEST_METHOD_GETFLASHRESULT:
         rv = getFlashResult_handler(msg);
         break;

      case CMS_MSG_LCM_TEST_METHOD_CLEANTEST:
         unlink(COMPUTATION_RESULT);
         unlink(MEMORY_CONSUME_RESULT);
         unlink(FLASH_CONSUME_RESULT);
         break;

      case CMS_MSG_LCM_TEST_METHOD_FREERESOURCE:
         rv = fwd_handler(msg);
         break;

      case CMS_MSG_LCM_TEST_ROBOT_CONSUME_MEMORY:
         {
            FILE * fp;

            if (msg->src != EID_LCMROBOT && msg->src != EID_LCMSUPERROBOT)
            {
               bcmuLog_error("memory info not from known clients, ignore it");
               break;
            }

            fp = fopen (MEMORY_CONSUME_RESULT, "a+");

            if (fp != NULL)
            {
                fprintf(fp, "%s %u\n",
                        msg->src==EID_LCMROBOT?"lcmRobot":"lcmSuperRobot",
                        msg->wordData);
                fclose(fp);
            }
         }
         break;

      case CMS_MSG_LCM_TEST_ROBOT_CONSUME_FLASH:
         {
            FILE * fp;

            if (msg->src != EID_LCMROBOT && msg->src != EID_LCMSUPERROBOT)
            {
               bcmuLog_error("flash info not from known clients, ignore it");
               break;
            }

            fp = fopen (FLASH_CONSUME_RESULT, "a+");

            if (fp != NULL)
            {
                fprintf(fp, "%s %u\n",
                        msg->src==EID_LCMROBOT?"lcmRobot":"lcmSuperRobot",
                        msg->wordData);
                fclose(fp);
            }
         }
         break;

      case CMS_MSG_LCM_TEST_ROBOT_CONSUME_COMPUTATION:
         {
            unsigned long long *computations;
            FILE * fp;

            if ((msg->src != EID_LCMROBOT && msg->src != EID_LCMSUPERROBOT) ||
                msg->dataLength != sizeof(unsigned long long))
            {
               bcmuLog_error("computation not from known clients or invalid");
               break;
            }

            computations = (unsigned long long *)(msg+1);

            fp = fopen(COMPUTATION_RESULT, "a+");

            if (fp != NULL)
            {
               fprintf(fp, "%s %llu\n",
                       msg->src==EID_LCMROBOT?"lcmRobot":"lcmSuperRobot",
                       *computations);
               fclose(fp);
            }
         }
         break;

      default:
         bcmuLog_notice("Invalid message type (0x%x)", (unsigned int)msg->type);
         rv = 0;
    }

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

   bcmuLog_setName("lcmMaster");
   signal(SIGPIPE, SIG_IGN);

   if ((ret = initMsgBus()) != BCMRET_SUCCESS)
   {
      bcmuLog_error("Msg bus initialization of lcmMaster failed");
      exit(-1);
   }

   rv = messageLoop();

   cleanupMaster();

   return rv;   
}

