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
#include <signal.h>

#include "cms_core.h"
#include "cms_mdm.h"
#include "cms_msg_modsw.h"
#include "cms_util.h"
#include "bcm_comp_md.h"
#include "bcm_zbus_intf.h"
#include "bas_openplat.h"

void *msgHandle = NULL;
SINT32 shmId=UNINITIALIZED_SHM_ID;
const ZbusAddr *zbusAddr = NULL;

void exit_handler(void)
{
   opsClient_stop();

   cmsMsg_cleanup(&msgHandle);
   cmsLog_cleanup();
}

void process_eu_state_change_event(const CmsMsgHeader *msg)
{
   EuStateChangedMsgBody *body = (EuStateChangedMsgBody *)(msg+1);

   if (msg->dataLength < sizeof(EuStateChangedMsgBody))
   {
      cmsLog_error("dataLength %u too short for EuStateChangedMsgBody", msg->dataLength);
      return;
   }
   opsClient_sendEUStateChangeEvent(body->name, body->reason, body->time);

   return;
}

void process_du_exceed_event(const CmsMsgHeader *msg)
{
   DUExceedEventMsgBody *body = (DUExceedEventMsgBody *)(msg+1);

   if (msg->dataLength < sizeof(DUExceedEventMsgBody))
   {
      cmsLog_error("dataLength %u too short for DUExceedEventMsgBody", msg->dataLength);
      return;
   }
   opsClient_sendDUExceedEvent(body->duMaxNum);

   return;
}

int processCmsMsg(void *arg)
{
   CompMdProcessMsgConfig *config = (CompMdProcessMsgConfig *) arg;
   CmsEntityId myEid;
   CmsMsgHeader *msg=NULL;
   BcmRet ret = BCMRET_INTERNAL_ERROR;

   if (config == NULL)
   {
      cmsLog_error("Cannot handle msg: no CompMdProcessMsgConfig set yet");
      return BCMRET_INVALID_ARGUMENTS;
   }
   else if (config->msgHandle == NULL)
   {
      cmsLog_error("Cannot handle msg: no msgHandle");
      return BCMRET_INVALID_ARGUMENTS;
   }
   myEid = cmsMsg_getHandleEid(config->msgHandle);

   ret = (BcmRet) cmsMsg_receive(config->msgHandle, &msg);

   if (ret == BCMRET_TIMED_OUT)
   {
      cmsLog_notice("msg receive timeout");
      return ret;
   }
   else if (ret == BCMRET_DISCONNECTED)
   {
      exit_handler();
      exit(0);
   }
   else if (ret != BCMRET_SUCCESS)
   {
      cmsLog_error("msg receive failed, ret=%d", ret);
      return ret;
   }

   cmsLog_debug("[eid=%d] got type=0x%x src=%d dst=%d wordData=%d",
                myEid, msg->type, msg->src, msg->dst, msg->wordData);

   if (msg->dst == myEid)
   {
      switch((UINT32)msg->type)
      {
         case CMS_MSG_EU_STATE_CHANGE_EVENT:
            process_eu_state_change_event(msg);
            break;

         case CMS_MSG_DU_MAX_EXCEED_EVENT:
            process_du_exceed_event(msg);
            break;

         default:
            break;
      }
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
   return BCMRET_SUCCESS;
}

BcmRet opsClient_sys_init(int argc, char **argv)
{
   CmsEntityId entityId = EID_BAS_CLIENT_OPENPLAT;
   UINT32 timeoutMs = 5000;
   SINT32 c, logLevelNum;
   UBOOL8 useConfiguredLogLevel=TRUE;
   BcmRet ret = BCMRET_SUCCESS;
   CmsLogLevel logLevel=DEFAULT_LOG_LEVEL;

   cmsLog_initWithName(entityId, argv[0]);

   while ((c = getopt(argc, argv, "v:m:")) != -1)
   {
      switch(c)
      {
       case 'v':
       {
          logLevelNum = atoi(optarg);
          if (logLevelNum == 0)
          {
             logLevel = LOG_LEVEL_ERR;
          }
          else if (logLevelNum == 1)
          {
             logLevel = LOG_LEVEL_NOTICE;
          }
          else
          {
             logLevel = LOG_LEVEL_DEBUG;
          }
          cmsLog_setLevel(logLevel);
          useConfiguredLogLevel = FALSE;
          break;
       }

       default:
          break;
      }
   }

   if (useConfiguredLogLevel)
   {
      cmsLog_setLevel(logLevel);
   }

   signal(SIGPIPE, SIG_IGN);

   if (setsid() == -1)
   {
      cmsLog_error("Could not detach from terminal");
   }
   else
   {
      cmsLog_debug("Detached from terminal");
   }

   ret = cmsMsg_initOnBusWithTimeout(entityId, 0, OPENPLAT_MSG_BUS,
                                     timeoutMs, &msgHandle);
   if (ret != BCMRET_SUCCESS)
   {
      cmsLog_error("msg initialization failed, ret<%d>", ret);
      cmsLog_cleanup();
      return ret;
   }

   return ret;
}

static BcmRet init_zbus(int msgFd, void *user_data)
{
   ZbusConfig busConfig;

   memset(&busConfig, 0, sizeof(busConfig));
   busConfig.msgFd = msgFd;
   busConfig.processBcmMsgFp = processCmsMsg;
   busConfig.msgData = user_data;

   zbusIntf_init(&busConfig, NULL);

   zbusAddr = zbusIntf_componentNameToZbusAddr(BDK_COMP_OPENPLAT);
   return BCMRET_SUCCESS;
}

int opsClient_mainLoop(int msgFd, void *user_data)
{
   BcmRet ret = BCMRET_SUCCESS;
   int rv = 0;

   ret = init_zbus(msgFd, user_data);

   if (ret != BCMRET_SUCCESS)
   {
      cmsLog_error("init_zbus failed");
      return BCMRET_INTERNAL_ERROR;
   }

   rv = zbusIntf_mainLoop();

   return rv;
}

int opsClient_sys_main()
{
   int rv = 0;
   int msgFd=0;
   CompMdProcessMsgConfig msgConfig;

   cmsMsg_getEventHandle(msgHandle, &msgFd);

   if (msgFd == CMS_INVALID_FD)
   {
      cmsLog_error("comm_fd is invalid.");
      return BCMRET_INTERNAL_ERROR;
   }

   memset(&msgConfig, 0, sizeof(msgConfig));
   msgConfig.msgHandle = msgHandle;
   msgConfig.shmIdPtr = &shmId;
   msgConfig.zbusConfig.processPublishEventFp = zbus_out_publishEvent;
   msgConfig.zbusConfig.processSubscribeEventFp = zbus_out_subscribeEvent;
   msgConfig.zbusConfig.processGetEventStatusFp = zbus_out_getEventStatus;

   rv = opsClient_mainLoop(msgFd, (void *) &msgConfig);

   cmsLog_debug("exiting with rv<%d>", rv);

   cmsMsg_cleanup(&msgHandle);
   cmsLog_cleanup();

   return rv;
}

