/***********************************************************************
 *
 *
<:copyright-BRCM:2021:proprietary:standard

   Copyright (c) 2021 Broadcom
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
#include "sysutil.h"
#include "cms_msg.h"
#include "cms_msg_pubsub.h"
#include "cms_mdm.h"  // for UNINITIALIZED_SHM_ID
#include "cms_util.h"
#include "mdm_cli.h"
#include "bcm_ulog.h"
#include "bcm_comp_md.h"
#include "bdk_dbus.h"
#include "bcm_zbus_intf.h"


void *msgHandle=NULL;
SINT32 shmId=UNINITIALIZED_SHM_ID;
CompMdProcessMsgConfig mdMsgConfig;  // passed into ZBus, cannot be on stack.

const char *myNamespaces[] = {"Device.IP.Diagnostics.",
#ifdef DMP_X_BROADCOM_COM_SPDSVC_1
                              "Device.X_BROADCOM_COM_SpeedService.",
#endif
                              "Device.X_BROADCOM_COM_AppCfg.DiagMdCfg.",
                              "Device.X_BROADCOM_COM_AppCfg.DiagSskCfg.",
                              ""};


/* forward declarations */
static BcmRet init_zbus();
static SINT32 diag_md_main();
static SINT32 diag_cli_main();

static void usage()
{
   printf("usage: diag_md [-f] [-v num]\n");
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
   SINT32 r, c, verbosity=0;
   UBOOL8 useConfiguredLogLevel=TRUE;
   BcmuLogLevel logLevel=BCMULOG_DEFAULT_LEVEL;
   UBOOL8 foreground=FALSE;
   BcmRet ret;

   bcmuLog_notice("Entered: argv[0]=%s", argv[0]);

   /* parse command line args */
   while ((c = getopt(argc, argv, "fv:")) != -1)
   {
      switch(c)
      {
      case 'f':
         foreground = TRUE;
         break;

      case 'v':
         verbosity = atoi(optarg);
         if (verbosity == 0)
         {
            logLevel = BCMULOG_LEVEL_ERR;
         }
         else if (verbosity == 1)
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
      // TODO: read saved logLevel from MDM.
   }
   else
   {
      bcmuLog_setLevel(logLevel);
   }

   if (compMd_launchedAsCli(argv[0]))
   {
      ret = compMd_initCli(DIAG_KEY_OFFSET, (void *) MDM_SHM_ATTACH_ADDR_DIAG,
                           DIAG_MSG_BUS, &msgHandle, &shmId);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("diag_mdmcli init failed ret=%d", ret);
         exit(-1);
      }
      r = diag_cli_main();
   }
   else
   {
      ret = compMd_initDiag(myNamespaces, &msgHandle, &shmId);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("diag_md init failed ret=%d", ret);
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

      r = diag_md_main();
   }

   return r;
}



/** Handler for CMS Messages not handled by the common message handler in
  * the bcm_comp_md lib.
  */
int diagMd_processSpecificCmsMessage(CmsMsgHeader *msg)
{
   int msgProcessed = 0;

   bcmuLog_notice("got msg type=0x%x src=%d dst=%d",
                  msg->type, msg->src, msg->dst);

   // So far, diag_md does not need to handle any specific messages, but put
   // a handler in now so it will be easy to add support in the future.
   switch(msg->type)
   {
      case CMS_MSG_APP_LAUNCHED:
         bcmuLog_notice("Got APP_LAUNCHED from %d (0x%d)", msg->src, msg->src);
         msgProcessed = 1;
         break;

      case CMS_MSG_APP_TERMINATED:
         bcmuLog_notice("Got APP_TERMINATED from %d (0x%d)", msg->src, msg->src);
         msgProcessed = 1;
         break;

      case CMS_MSG_CONFIG_WRITTEN:
         bcmuLog_notice("Got CONFIG_WRITTEN from %d (0x%d)", msg->src, msg->src);
         msgProcessed = 1;
         break;

      default:
         // Leave msgProcessed at 0 so the common message processing function
         // will try to process this message.
         break;
   }

   // compMd_processMsg will free the msg buf, so don't do it here.
   return msgProcessed;
}


void diagMd_processNotifyEvent(void *arg, CmsMsgHeader *msg)
{
   CompMdProcessMsgConfig *config = (CompMdProcessMsgConfig *) arg;

   // Sanity check inputs
   if (config == NULL)
   {
      bcmuLog_error("callback context is NULL");
      return;
   }
   if (config->msgHandle == NULL)
   {
      bcmuLog_error("msgHandle is NULL");
      return;
   }
   if (msg == NULL)
   {
      bcmuLog_error("msg is NULL");
      return;
   }

   bcmuLog_notice("Entered: msg type=0x%x wordData=%d len=%d dst=%d",
                   msg->type, msg->wordData, msg->dataLength, msg->dst);

   if (msg->wordData == PUBSUB_EVENT_KEY_VALUE)
   {
      PubSubKeyValueMsgBody *keyBody = (PubSubKeyValueMsgBody *) (msg+1);
      char *value = (char *)(keyBody+1);
      if (msg->dataLength >= sizeof(PubSubKeyValueMsgBody))
      {
         // Value is guaranteed to be a string, even if it is just a null
         // termination char.
         bcmuLog_debug("value=%s", value);
         // XXX_is_this_needed_hal_notifyKeyValueChange(keyBody->key, value);
      }
      else
      {
         bcmuLog_error("Malformed msg, length too short %d", msg->dataLength);
      }
   }
   else
   {
      bcmuLog_error("Unhandled msg type %d", msg->wordData);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
   return;
}

/** Initialize the generic zbus, must do it here instead of compMd_initDiag
  * because bus init is only needed by the BDK management daemon and not by
  */
BcmRet init_zbus()
{
   int msgFd=0;
   ZbusConfig busConfig;
   ZbusMethodContext *methodCtx=NULL;

   bcmuLog_notice("Entered:");

   memset(&mdMsgConfig, 0, sizeof(mdMsgConfig));
   cmsMsg_getEventHandle(msgHandle, &msgFd);
   mdMsgConfig.msgHandle = msgHandle;
   // mdMsgConfig.shmIdPtr = &shmId;  should be ok to leave this blank
   mdMsgConfig.processSpecificCmsMessageFp = diagMd_processSpecificCmsMessage;
   mdMsgConfig.zbusConfig.processPublishEventFp = zbus_out_publishEvent;
   mdMsgConfig.zbusConfig.processSubscribeEventFp = zbus_out_subscribeEvent;
   mdMsgConfig.zbusConfig.processGetEventStatusFp = zbus_out_getEventStatus;
   mdMsgConfig.zbusConfig.processQueryEventStatusFp = zbus_out_queryEventStatus;

   memset(&busConfig, 0, sizeof(busConfig));
   busConfig.msgFd = msgFd;
   busConfig.processBcmMsgFp = compMd_processMsgWith35msTimeout;  //common compMd msg handler
   busConfig.msgData = &mdMsgConfig;
   busConfig.processNotifyEventFp = diagMd_processNotifyEvent;
   snprintf(busConfig.busName, sizeof(busConfig.busName), "%s", DIAG_MD_BUS_NAME);
   snprintf(busConfig.objPath, sizeof(busConfig.objPath), "%s", DIAG_MD_OBJECT_PATH);
   snprintf(busConfig.intfName, sizeof(busConfig.intfName), "%s", DIAG_MD_INTERFACE_NAME);

   // Get the standard list of inbound methods.
   // We can also add our own methods to this list later.
   zbusIntf_getMethodBuilder(&methodCtx);
   zbusIntf_addCompMdMethods(methodCtx);
   zbusIntf_init(&busConfig, methodCtx);

   return BCMRET_SUCCESS;
}


/** This is the main loop of the diag MDM CLI.
 */
SINT32 diag_cli_main()
{
   printf("\n\nEntering diag MDM CLI:\n");
   while (mdmCli_keepLooping())
   {
      mdmCli_processCliInput();
   }
   return 0;
}


/** This is the main loop of the diag management daemon.
 */
SINT32 diag_md_main()
{
   int rv = 0;

   bcmuLog_notice("Entered: going into Z-Bus mainLoop");

   rv = zbusIntf_mainLoop();

   cmsMdm_cleanup();
   cmsLog_cleanup();

   cmsLog_notice("exiting with rv=%d", rv);
   return rv;
}
