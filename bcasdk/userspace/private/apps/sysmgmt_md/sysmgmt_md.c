/***********************************************************************
 *
 *
<:copyright-BRCM:2019:proprietary:standard

   Copyright (c) 2019 Broadcom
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

#include <stdio.h>
#include <signal.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/time.h>
#include <errno.h>
#include "bcm_retcodes.h"
#include "cms_msg.h"
#include "cms_mdm.h"  // for UNINITIALIZED_SHM_ID
#include "cms_util.h"
#include "mdm_cli.h"
#include "bcm_ulog.h"
#include "bcm_fsutils.h"
#include "bcm_comp_md.h"
#include "bdk_dbus.h"
#include "bcm_zbus_intf.h"

#include "cms_msg_pubsub.h"
#include "cms_msg_modsw.h"

SINT32 shmId=UNINITIALIZED_SHM_ID;
void *msgHandle=NULL;
CompMdProcessMsgConfig msgConfig;
const char *myNamespaces[] = {"Device.",
                              ""};

static BcmRet init_zbus();
static SINT32 sysmgmt_cli_main();
static SINT32 sysmgmt_md_main();



static void usage()
{
   printf("usage: sysmgmt_md [-f] [-v num]\n");
   return;
}


// Used by daemonization code (!foreground)
static SINT32 parent_pid = -1;
static SINT32 parent_got_hup = 0;
void sighup_catcher(int sig __attribute__((unused)))
{
   parent_got_hup=1;
}


int main(int argc, char **argv)
{
   SINT32 r, c, logLevelNum;
   UBOOL8 useConfiguredLogLevel=TRUE;
   BcmuLogLevel logLevel=BCMULOG_DEFAULT_LEVEL;
   UBOOL8 foreground=FALSE;
   BcmRet ret;

   /* parse command line args */
   while ((c = getopt(argc, argv, "fv:")) != -1)
   {
      switch(c)
      {
      case 'f':
         foreground = TRUE;
         break;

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
         useConfiguredLogLevel = FALSE;
         break;

      default:
         usage();
         printf("%s: bad arguments, exit\n", argv[0]);
         exit(-1);
      }
   }

   // if launched as CLI, always run in foreground.
   if (compMd_launchedAsCli(argv[0]))
   {
      foreground = TRUE;
   }

   /*
    * If not running in foreground, create a child that will run as the
    * daemon.  The parent will keep SYSV init from continuing until it gets
    * a signal from the child (SIGHUP) that everything is read.
    */
   if (!foreground)
   {
      SINT32 pid;

      parent_pid = getpid();
      pid = fork();
      if (pid < 0)
      {
         printf("%s: could not fork!  Startup failed.\n", argv[0]);
         exit(-1);
      }

      if (pid  > 0)
      {
         /* this is the parent */
         signal(SIGHUP, sighup_catcher);
         signal(SIGCHLD, sighup_catcher);  // in case child dies
         while (parent_got_hup == 0)
         {
            sleep(30);
         }
         if (!parent_got_hup)
         {
            printf("%s: child daemon process not initialized!\n", argv[0]);
            exit(-1);
         }
         exit(0);
      }

      // Child process calls this to cleanup and setup its environment.
      compMd_initDaemon();
   }

   if (useConfiguredLogLevel)
   {
      // TODO: read saved logLevel from MDM and set it.
   }
   else
   {
      bcmuLog_setLevel(logLevel);
   }

   if (compMd_launchedAsCli(argv[0]))
   {
      ret = compMd_initCli(SYSMGMT_KEY_OFFSET, (void *) MDM_SHM_ATTACH_ADDR_SYSMGMT,
                           SYSMGMT_MSG_BUS, &msgHandle, &shmId);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("sysmgmt_cli init failed ret=%d", ret);
         exit(-1);
      }
      r = sysmgmt_cli_main();
    }
    else
    {
      ret = compMd_initSysmgmt(myNamespaces, &msgHandle, &shmId);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("sysmgmt_md init failed ret=%d.  must EXIT NOW!!", ret);
         exit(-1);
      }

      ret = init_zbus();
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("init zbus failed ret=%d", ret);
         exit(-1);
      }
      if (parent_pid != -1)
      {
         // Let parent know iniialization is done.
         kill(parent_pid, SIGHUP);
      }

#ifdef SUPPORT_WEB_SOCKETS
      // I am sending this msg to myself, this is not a bug.  The msg will
      // be processed by bcm_comp_md common msg handler when it starts running.
      compMd_subscribeKey(msgHandle, 1, EID_SYSMGMT_MD, EID_SYSMGMT_MD,
                          PUBSUB_KEY_SPDSVC_DIAG_EVENT);
#endif

      r = sysmgmt_md_main();
    }

    return r;
}


/** This is the main loop of the sysmgmt CLI.  It is probably better to just
 *  use consoled, which is the main system CLI.
 */
SINT32 sysmgmt_cli_main()
{
   printf("\n\nEntering sysmgmt CLI:\n");
   while (mdmCli_keepLooping())
   {
      mdmCli_processCliInput();
   }
   return 0;
}

void processNotifyEvent(void *arg, CmsMsgHeader *msg)
{
   CompMdProcessMsgConfig *config = (CompMdProcessMsgConfig *) arg;
   BcmRet ret;

   // Sanity check inputs
   if (config == NULL)
   {
      bcmuLog_error("callback context is NULL");
      goto exit;
   }
   if (config->msgHandle == NULL)
   {
      bcmuLog_error("msgHandle is NULL");
      goto exit;
   }
   if (msg == NULL)
   {
      bcmuLog_error("msg is NULL");
      goto exit;
   }
   if (arg == NULL || msg == NULL)
   {
      bcmuLog_error("one arg is null!");
      goto exit;
   }

   bcmuLog_notice("Entered: msg type=0x%x wordData=%d len=%d src=0x%" PRIx64 " dst=0x%" PRIx64,
                   msg->type, msg->wordData, msg->dataLength, msg->src, msg->dst);

   // Ugh!  Too dangerous to fix the code below now, but check for my
   // specific scenario only.
   if ((msg->wordData == PUBSUB_EVENT_KEY_VALUE) &&
       (msg->dst == EID_SSK))
   {
      // Just forward to ssk
      cmsLog_notice("Forward EVENT_KEY_VALUE to ssk!");
      ret = (BcmRet) cmsMsg_send(config->msgHandle, msg);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("msg send failed, ret=%d", ret);
      }
      goto exit;
   }

   if (msg->wordData == PUBSUB_EVENT_KEY_VALUE)
   {
      PubSubKeyValueMsgBody *body = (PubSubKeyValueMsgBody *)(msg+1);
      CmsMsgHeader eventMsg=EMPTY_MSG_HEADER;

      /* send these messages to SMD to forwards subscribers of this msg */
      if (strstr(body->key, PUBSUB_KEY_MDM_NOTIFICATION_PREFIX))
      {
         // XXX TODO: now that tr69c is out of sysmgmt, this can be removed.
         eventMsg.dst = EID_SMD;
         eventMsg.type = CMS_MSG_TR69_ACTIVE_NOTIFICATION;
      }
      else if (strstr(body->key, "DSL_LOOP_DIAG_COMPLETE"))
      {
         eventMsg.dst = EID_SMD;
         eventMsg.type = CMS_MSG_DSL_LOOP_DIAG_COMPLETE;
      }
      else if (strstr(body->key, "DSL_SELT_DIAG_COMPLETE" ))
      {
         eventMsg.dst = EID_SMD;
         eventMsg.type = CMS_MSG_DSL_SELT_DIAG_COMPLETE;
      }
      else if (strstr(body->key,"DUSTATECHANGE_RESPONSE" ))
      {
         eventMsg.dst = EID_SMD;
         eventMsg.type = (CmsMsgType) CMS_MSG_RESPONSE_DU_STATE_CHANGE;
      }
#ifdef SUPPORT_WEB_SOCKETS
      else if (strstr(body->key, PUBSUB_KEY_SPDSVC_DIAG_EVENT))
      {
         eventMsg.dst = EID_WEBSOCKD;
         eventMsg.type = CMS_MSG_SPDSVC_DIAG_EVENT;
      }
#endif
      else
      {
         bcmuLog_error("Unsupported key %s, ignore it.", body->key);
      }

      if (eventMsg.dst != EID_INVALID)  // send if dst is set
      {
         eventMsg.src = cmsMsg_getHandleEid(config->msgHandle);
         eventMsg.flags_event = 1;
         cmsLog_notice("Forward modified msg 0x%x src=0x%" PRIx64 " dst=0x%" PRIx64,
                       eventMsg.type, eventMsg.src, eventMsg.dst);
         ret = (BcmRet) cmsMsg_send(config->msgHandle, &eventMsg);
         if (ret != BCMRET_SUCCESS)
         {
            bcmuLog_error("failed to send msg type 0x%x to 0x%" PRIx64 ", ret %d",
                          eventMsg.type, eventMsg.dst, ret);
         }
      }
   }
   else
   {
      cmsLog_notice("Forward msg 0x%x to 0x%" PRIx64, msg->type, msg->dst);
      ret = (BcmRet) cmsMsg_send(config->msgHandle, msg);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("msg send failed, ret=%d", ret);
      }
   }

exit:
   CMSMEM_FREE_BUF_AND_NULL_PTR(msg);

   cmsLog_notice("Exit");
   return;
}


/** Handler for CMS Messages not handled by the common message handler in
  * the bcm_comp_md lib.
  */
int processSpecificCmsMessage(CmsMsgHeader *msg)
{
   int msgProcessed = 0;

   bcmuLog_notice("got msg type=0x%x src=0x%" PRIx64 " dst=0x%" PRIx64,
                  msg->type, msg->src, msg->dst);

   switch(msg->type)
   {
      case CMS_MSG_APP_LAUNCHED:
         bcmuLog_notice("Got APP_LAUNCHED from 0x%" PRIx64, msg->src);
         msgProcessed = 1;
         break;

      case CMS_MSG_SUBSCRIBE_EVENT:
         if (msg->flags_response)
         {
            // this is the response to our subscribe of SPDSVC_DIAG_EVENT,
            // consume it here so common msg processing does not need to handle it.
            msgProcessed = 1;
         }
         break;

      case CMS_MSG_TERMINATE:
      {
         cmsLog_notice("got CMS_MSG_TERMINATE, shutdownInProgress=%d", bcmUtl_isShutdownInProgress());
         compMd_cleanupSysmgmt(msgHandle);

         // Even though we handled the message here, leave msgProcessed = 0
         // so that the common handler for CMS_MSG_TERMINATE in bcm_comp_md.c
         // will get executed.
         msgProcessed = 0;
         break;
      }

      default:
         // Leave msgProcessed at 0 so the common message processing function
         // will try to process this message.
         break;
   }

   // Do not free the msg here; it will be done by the caller.
   return msgProcessed;
}


/** Initialize the generic zbus.
  */
BcmRet init_zbus()
{
   int msgFd=0;
   ZbusConfig busConfig;
   ZbusMethodContext *methodCtx=NULL;

   memset(&msgConfig, 0, sizeof(msgConfig));
   cmsMsg_getEventHandle(msgHandle, &msgFd);
   msgConfig.msgHandle = msgHandle;
   msgConfig.shmIdPtr = &shmId;
   msgConfig.processSpecificCmsMessageFp = processSpecificCmsMessage;
   msgConfig.zbusConfig.processPublishEventFp = zbus_out_publishEvent;
   msgConfig.zbusConfig.processSubscribeEventFp = zbus_out_subscribeEvent;
   msgConfig.zbusConfig.processGetEventStatusFp = zbus_out_getEventStatus;
   msgConfig.zbusConfig.processQueryEventStatusFp = zbus_out_queryEventStatus;

   memset(&busConfig, 0, sizeof(busConfig));
   busConfig.msgFd = msgFd;
   busConfig.processBcmMsgFp = compMd_processMsgWith35msTimeout;  //common compMd msg handler
   busConfig.msgData = &msgConfig;
   busConfig.processNotifyEventFp = processNotifyEvent; // get notified of subscribed event changes
   snprintf(busConfig.busName, sizeof(busConfig.busName), "%s", SYSMGMT_MD_BUS_NAME);
   snprintf(busConfig.objPath, sizeof(busConfig.objPath), "%s", SYSMGMT_MD_OBJECT_PATH);
   snprintf(busConfig.intfName, sizeof(busConfig.intfName), "%s", SYSMGMT_MD_INTERFACE_NAME);

   // Get the standard list of inbound methods.
   zbusIntf_getMethodBuilder(&methodCtx);
   zbusIntf_addCompMdMethods(methodCtx);

   zbusIntf_init(&busConfig, methodCtx);

   return BCMRET_SUCCESS;
}


/** This is the main loop of sysmgmt management daemon.
 */
SINT32 sysmgmt_md_main()
{
   int rv=0;

   bcmuLog_notice("going into Z-Bus mainLoop with shmId %d", shmId);
   rv = zbusIntf_mainLoop();

   cmsMdm_cleanup();
   cmsMsg_cleanup(&msgHandle);
   cmsLog_cleanup();

   cmsLog_notice("exiting with rv=%d", rv);
   return rv;
}
