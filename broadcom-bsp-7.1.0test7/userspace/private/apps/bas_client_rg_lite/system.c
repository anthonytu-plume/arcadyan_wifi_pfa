/*****************************************************************************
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
*********************************************************************/
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <sys/stat.h>
#include <errno.h>
#include <poll.h>

#include "bcm_ulog.h"
#include "cms_msg_modsw.h"
#include "cms_util.h"
#include "lcm.h"

#include "bas_rg.h"

#define TEST_MAX_POLL_ELEMENTS 8

extern BAS_ClientHandle client;

SINT32 busFd = -1;
void *msgHandle = NULL;
void *tmrHandle = NULL;

static int msgHandler(const CmsMsgHeader *msg)
{
   int rv = 0;
   BcmRet ret;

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

      case CMS_MSG_APP_LAUNCHED:
         /* content of data is the appName */
         ret = rg_client_status_handler((char *)(msg+1), 0 /* no use */,
                                        TRUE);
         if (ret != BCMRET_SUCCESS)
         {
            bcmuLog_error("fail to update app<%s> up status", (char *)(msg+1));
         }
         break;

      case CMS_MSG_APP_TERMINATED:
         /* appName and signal are received in the message */
         ret = rg_client_status_handler((char *)(msg+1), msg->wordData, FALSE);
         if (ret != BCMRET_SUCCESS)
         {
            bcmuLog_error("fail to update app<%s> dn status", (char *)(msg+1));
         }
         break;

      default:
         bcmuLog_notice("Invalid message type (0x%x)", (unsigned int)msg->type);
         rv = 0;
    }

    return rv;
}

static int rg_mainLoop(void)
{
   BcmRet ret = BCMRET_SUCCESS;
   int i = 0, nfds = 0;
   int rv = 0;
   struct pollfd fds[TEST_MAX_POLL_ELEMENTS];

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

int rg_sys_main(void)
{
   int rv = rg_mainLoop();

   cmsLog_debug("exiting with rv<%d>", rv);

   cmsMsg_cleanup(&msgHandle);
   cmsTmr_cleanup(&tmrHandle);
   cmsLog_cleanup();

   return rv;
}

BcmRet rg_sys_init(void)
{
   BcmRet ret = BCMRET_SUCCESS;
   int sessionPid = 0;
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
      (EID_BAS_CLIENT_RG_BDK, 0, busName,
       3 * MSECS_IN_SEC, &msgHandle);

   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("msg initialization failed, ret=%d", ret);
      goto out;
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

void exit_handler(void)
{
   rg_client_stop();

   cmsMsg_cleanup(&msgHandle);
   cmsTmr_cleanup(&tmrHandle);
}
