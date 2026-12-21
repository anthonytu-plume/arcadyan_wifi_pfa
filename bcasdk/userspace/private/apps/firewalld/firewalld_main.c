/***********************************************************************
 *
 *  Copyright (c) 2022  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard 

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

#include "cms_core.h"
#include "cms_mdm.h"
#include "cms_msg.h"
#include "cms_util.h"
#include "genutil_bcmstdlib_s.h"
#include "bcm_comp_md.h"
#include "bcm_zbus_intf.h"
#include "firewalld.h"
#include "firewalld_zbus.h"
#include <signal.h>

/* global variables */
void *firewalld_cms_msg_hndl = NULL;
SINT32 shmId=UNINITIALIZED_SHM_ID;


static void usage(char *progName)
{
   printf("usage: %s [-v num] [-m shmId] \n", progName);
   printf("       v: set verbosity, where num==0 is LOG_ERROR, 1 is LOG_NOTICE, all others is LOG_DEBUG\n");
   printf("       m: shared memory id, -1 if standalone or not using shared mem.\n");
   exit(1);
}

int processSpecificCmsMessage(CmsMsgHeader *msg)
{
   int msgProcessed = 0;
   CmsRet ret;

   cmsLog_debug("msg type=0x%x src=0x%" PRIx64 " dst=0x%" PRIx64, msg->type, msg->src, msg->dst);

   switch ((UINT32)msg->type)
   {
      case CMS_MSG_WAN_CONNECTION_UP:
         cmsLog_debug("got CMS_MSG_WAN_CONNECTION_UP");
         msgProcessed = 1;
         break;

      case CMS_MSG_WAN_CONNECTION_DOWN:
         cmsLog_debug("got CMS_MSG_WAN_CONNECTION_DOWN");
         msgProcessed = 1;
         break;

      case CMS_MSG_SET_LOG_LEVEL:
         cmsLog_debug("got set log level to %d", msg->wordData);
         cmsLog_setLevel(msg->wordData);
         ret = cmsMsg_sendReply(firewalld_cms_msg_hndl, msg, CMSRET_SUCCESS);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("response msg 0x%x failed, ret<%d>",
                         msg->type, ret);
         }
         msgProcessed = 1;
         break;

      case CMS_MSG_SET_LOG_DESTINATION:
         cmsLog_debug("got set log destination to %d", msg->wordData);
         cmsLog_setDestination(msg->wordData);
         ret = cmsMsg_sendReply(firewalld_cms_msg_hndl, msg, CMSRET_SUCCESS);
         if (ret != CMSRET_SUCCESS)
         {
            cmsLog_error("response msg 0x%x failed, ret<%d>",
                         msg->type, ret);
         }
         msgProcessed = 1;
         break;

      default:
         // Leave msgProcessed at 0 so the common message processing function
         // will try to process this message.
         break;
   }

   return msgProcessed;
}

static CmsRet firewalld_cms_init(int argc, char **argv)
{
   CmsEntityId entityId = EID_FIREWALLD;
   SINT32 c, logLevelNum;
   UBOOL8 useConfiguredLogLevel=TRUE;
   CmsRet ret = CMSRET_SUCCESS;
   MdmInitConfig mdmConfig;
   CmsLogLevel logLevel=DEFAULT_LOG_LEVEL;

   /* initialize CMS logging */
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
       
       case 'm':
         shmId = atoi(optarg);
         break;

       default:
          usage(argv[0]);
          break;
      }
   }

   if (useConfiguredLogLevel)
   {
      cmsLog_setLevel(logLevel);
   }
   
   /* Ignore broken pipes */
   signal(SIGPIPE, SIG_IGN);

   /* Detach from the terminal for not getting any control-c/sigint. */
   if (setsid() == -1)
   {
      cmsLog_error("Could not detach from terminal");
   }
   else
   {
      cmsLog_debug("Detached from terminal");
   }

   if ((ret = cmsMsg_initWithFlags(entityId, 0,
                                   &firewalld_cms_msg_hndl)) != CMSRET_SUCCESS)
   {
      cmsLog_error("msg initialization failed, ret<%d>", ret);
      cmsLog_cleanup();
      return ret;
   }

   cmsLog_debug("cmsMsg_init successful");

   if (shmId == UNINITIALIZED_SHM_ID)
   {
      UINT32 timeoutMs=5000;
      CmsRet r2;
      CmsMsgHeader msg = EMPTY_MSG_HEADER;
      msg.src = EID_FIREWALLD;
      msg.dst = EID_SMD;
      msg.type = CMS_MSG_GET_SHMID;
      msg.flags_request = 1;

      r2 = cmsMsg_sendAndGetReplyWithTimeout(firewalld_cms_msg_hndl, &msg,
                                             timeoutMs);
      if (r2 == CMSRET_TIMED_OUT)
      {
         cmsLog_error("could not get shmId from smd (r2=%d)!", r2);
      }
      else
      {
         shmId = (SINT32) r2;
      }

      cmsLog_debug("got smdId=%d", shmId);
      if (shmId == UNINITIALIZED_SHM_ID)
      {
          cmsLog_error("Still got UNINITIALIZED_SHM_ID! Must EXIT NOW!");
          exit(-1);
      }
   }

   memset(&mdmConfig, 0, sizeof(MdmInitConfig));
   mdmConfig.eid = EID_FIREWALLD;
   mdmConfig.shmAttachAddr = (void *) MDM_SHM_ATTACH_ADDR_SYSMGMT;
   mdmConfig.lockKeyOffset = SYSMGMT_KEY_OFFSET;

   printf("firewalld[%d] attaching to shmId=%d addr=%p", getpid(), shmId, mdmConfig.shmAttachAddr);
   if ((ret = cmsMdm_initWithConfig(&mdmConfig, firewalld_cms_msg_hndl,
                                    &shmId)) != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsMdm_init failed, ret=%d", ret);
      cmsMsg_cleanup(&firewalld_cms_msg_hndl);
      cmsLog_cleanup();
      return ret;
   }

   return ret;
}

static void initFirewallObj(void)
{
   Dev2FirewallObject *obj;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;

   if ((ret = cmsLck_acquireLockWithTimeout(FIREWALLD_LOCK_TIMEOUT)) !=
        CMSRET_SUCCESS)
   {
      cmsLog_error("failed to get lock, ret=%d", ret);
      cmsLck_dumpInfo();
      return;
   }

   if ((ret = cmsObj_get(MDMOID_DEV2_FIREWALL, &iidStack, 0,
                         (void **) &obj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("get Dev2FirewallObject failed, ret=%d", ret);
   }
   else
   {
      obj->enable = TRUE;
      if (cmsObj_set(obj, &iidStack) != CMSRET_SUCCESS)
      {
         cmsLog_error("fail to enable firewall object");
      }
      cmsObj_free((void **) &obj);
   }

   cmsLck_releaseLock();
}

static void firewalldd_register_event(CmsMsgType msgType, UBOOL8 positive,
                                      void *msgData, UINT32 msgDataLen)
{
   CmsMsgHeader *msg = NULL;
   char *data = NULL;
   void *msgBuf = NULL;
   char *action __attribute__ ((unused)) = (positive)?"REGISTER" : "UNREGISTER";
   CmsRet ret = CMSRET_SUCCESS;

   if (msgData != NULL && msgDataLen != 0)
   {
      /* for msg with user data */
      if (msgDataLen > CMS_EVENT_INTEREST_MATCH_DATA_MAX_LENGTH)
      {
         cmsLog_error("%s_EVENT_INTEREST for 0x%x invalid dataLen %u",
                      action, msgType, msgDataLen);
         // should also check for NULL termination, but smd checks it before processing.
         return;
      }
      msgBuf = cmsMem_alloc(sizeof(CmsMsgHeader) + msgDataLen, ALLOC_ZEROIZE);
   } 
   else
   {
      msgBuf = cmsMem_alloc(sizeof(CmsMsgHeader), ALLOC_ZEROIZE);
   }

   msg = (CmsMsgHeader *)msgBuf;

   /* fill in the msg header */
   msg->type = (positive) ? CMS_MSG_REGISTER_EVENT_INTEREST : CMS_MSG_UNREGISTER_EVENT_INTEREST;
   msg->src = EID_FIREWALLD;
   msg->dst = EID_SMD;
   msg->flags_request = 1;
   msg->wordData = msgType;

   if (msgData != NULL && msgDataLen != 0)
   {
      data = (char *) (msg + 1);
      msg->dataLength = msgDataLen;
      (void)memcpy_s(data, msgDataLen, (char *)msgData, msgDataLen);
   }      

   /* coverity[tainted_data] Coverity is worried about dataLength, but it is either 0 or sanity checked */
   ret = cmsMsg_sendAndGetReply(firewalld_cms_msg_hndl, msg);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("%s_EVENT_INTEREST for 0x%x failed, ret<%d>", action,
                   msgType, ret);
   }

   cmsMem_free(msgBuf);
}

static SINT32 firewalld_main()
{
   int rv = 0;
   int msgFd=0;
   CompMdProcessMsgConfig msgConfig;

   cmsMsg_getEventHandle(firewalld_cms_msg_hndl, &msgFd);

   if (msgFd == CMS_INVALID_FD)
   {
      cmsLog_error("comm_fd is invalid.");
      return CMSRET_INTERNAL_ERROR;
   }

   memset(&msgConfig, 0, sizeof(msgConfig));
   msgConfig.msgHandle = firewalld_cms_msg_hndl;
   msgConfig.shmIdPtr = &shmId;
   msgConfig.processSpecificCmsMessageFp = processSpecificCmsMessage;
   msgConfig.zbusConfig.processPublishEventFp = zbus_out_publishEvent;
   msgConfig.zbusConfig.processSubscribeEventFp = zbus_out_subscribeEvent;
   msgConfig.zbusConfig.processGetEventStatusFp = zbus_out_getEventStatus;

   firewalldd_register_event(CMS_MSG_WAN_CONNECTION_UP, TRUE, NULL, 0);
   firewalldd_register_event(CMS_MSG_WAN_CONNECTION_DOWN, TRUE, NULL, 0);

   rv = firewalld_mainLoop(msgFd, (void *) &msgConfig);

   cmsLog_debug("exiting with rv=%d", rv);

   firewalldd_register_event(CMS_MSG_WAN_CONNECTION_UP, FALSE, NULL, 0);
   firewalldd_register_event(CMS_MSG_WAN_CONNECTION_DOWN, FALSE, NULL, 0);

   cmsMsg_cleanup(&firewalld_cms_msg_hndl);
   cmsLog_cleanup();
   cmsMdm_cleanup();

   return rv;
}

SINT32 main(SINT32 argc, char **argv)
{
   CmsRet ret;
   SINT32 rv = 0;

   if ((ret = firewalld_cms_init(argc, argv)) != CMSRET_SUCCESS)
   {
      cmsLog_error("firewalld cms init failed, ret<%d>", ret);
      return -1;
   }

   initFirewallObj();

   rv = firewalld_main();

   return rv;
}
