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
#include "bcm_fsutils.h"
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
#include "bcm_generic_dsl_hal.h"


/* callback funcx needed by DSL HAL  Implemented in dsl_hal_callbacks.c */
extern int dsl_hal_publishInterfaceCallback(int pub,
                                        const DslHalInterfaceStatus *status);
extern int dsl_hal_publishKeyValueCallback(int pub,
                                        const char *key, const char *value);
extern int dsl_hal_subscribeKeyCallback(int sub, const char *key,
                                        char *value, int *valueLen);
extern int dsl_hal_queryInterfaceCallback(const char *queryStr,
                                          char *value, int *valueLen);

DslHalConfig halConfig;
CompMdProcessMsgConfig mdMsgConfig;  // passed into ZBus, cannot be on stack.

const char *myNamespaces[] = {"Device.DSL.",
                              "Device.PTM.",
                              "Device.ATM.",
                              "Device.FAST.",
                              "Device.X_BROADCOM_COM_AppCfg.DslMdCfg.",
                              "Device.X_BROADCOM_COM_AppCfg.DslHalThreadCfg.",
                              "Device.X_BROADCOM_COM_AppCfg.DslSskCfg.",
                              "Device.QoS.Queue."COMP_DSL_INST_RANGE".",
                              "Device.QoS.QueueStats."COMP_DSL_INST_RANGE".",
                              "Device.QoS.Shaper."COMP_DSL_INST_RANGE".",
                              "Device.InterfaceStack."COMP_DSL_INST_RANGE".",
                              ""};


/* forward declarations */
BcmRet init_zbus();
static SINT32 dsl_md_main();


static void usage()
{
   printf("usage: dsl_md [-f] [-v num]\n");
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

   // Since this is a multi-threaded app, add threadId to log lines.
   bcmuLog_setHdrMask(BCMULOG_DEFAULT_HDRMASK|BCMULOG_HDRMASK_THREAD_ID);
   if (useConfiguredLogLevel)
   {
      // TODO: read saved logLevel from MDM.
   }

   // Set logLevel for all threads.
   bcmuLog_setLevel(logLevel);
   // Set my per-thread logLevel and create EID to threadId mapping.
   bcmuLog_setLevelEx(logLevel, sysUtl_getThreadId(), EID_DSL_MD);


   // First init the DSL HAL (southbound), which will init the DSL stack.
   {
      int rc;

      memset(&halConfig, 0, sizeof(halConfig));
      halConfig.publishInterfaceStatusFp = dsl_hal_publishInterfaceCallback;
      halConfig.publishKeyValueFp = dsl_hal_publishKeyValueCallback;
      halConfig.subscribeKeyFp = dsl_hal_subscribeKeyCallback;
      halConfig.queryInterfaceFp = dsl_hal_queryInterfaceCallback;
      halConfig.serverEid = EID_DSL_MD;
      rc = dsl_hal_init(&halConfig, verbosity);
      if (rc != RETURN_OK)
      {
         bcmuLog_error("dsl_hal_init failed!");
         exit(-1);
      }
   }

   // Now init the northbound interface, which registers my namespace
   {
      ret = compMd_initDslNorth(myNamespaces, halConfig.serverMsgHandle);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("compMd_initDslNorth failed ret=%d", ret);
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
   }

   r = dsl_md_main();
   return r;
}



/** Handler for CMS Messages not handled by the common message handler in
  * the bcm_comp_md lib.
  */
int dslMd_processSpecificCmsMessage(CmsMsgHeader *msg)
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

      case CMS_MSG_APP_TERMINATED:
         bcmuLog_notice("Got APP_TERMINATED from 0x%" PRIx64, msg->src);
         msgProcessed = 1;
         break;

      case CMS_MSG_CONFIG_WRITTEN:
         bcmuLog_notice("Got CONFIG_WRITTEN from 0x%" PRIx64, msg->src);
         msgProcessed = 1;
         break;

      case CMS_MSG_TERMINATE:
      {
         cmsLog_notice("got CMS_MSG_TERMINATE from 0x%" PRIx64 " shutdownInProgress=%d",
                       msg->src, bcmUtl_isShutdownInProgress());
         compMd_cleanupDsl(halConfig.serverMsgHandle);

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

   // compMd_processMsg will free the msg buf, so don't do it here.
   return msgProcessed;
}


void dslMd_processNotifyEvent(void *arg, CmsMsgHeader *msg)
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

   bcmuLog_notice("Entered: msg type=0x%x wordData=%d len=%d dst=0x%" PRIx64,
                   msg->type, msg->wordData, msg->dataLength, msg->dst);

   if (msg->wordData == PUBSUB_EVENT_KEY_VALUE)
   {
      PubSubKeyValueMsgBody *keyBody = (PubSubKeyValueMsgBody *) (msg+1);
      char *value = (char *)(keyBody+1);
      if (msg->dataLength >= sizeof(PubSubKeyValueMsgBody))
      {
         // Value is guaranteed to be a string, even if it is just a null
         // termination char.
         dsl_hal_notifyKeyValueChange(keyBody->key, value);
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

/** Initialize the generic zbus, must do it here instead of compMd_initDsl
  * because bus init is only needed by the BDK management daemon and not by
  * RDK HAL.
  */
BcmRet init_zbus()
{
   int msgFd=0;
   ZbusConfig busConfig;
   ZbusMethodContext *methodCtx=NULL;

   bcmuLog_notice("Entered:");

   memset(&mdMsgConfig, 0, sizeof(mdMsgConfig));
   cmsMsg_getEventHandle(halConfig.serverMsgHandle, &msgFd);
   mdMsgConfig.msgHandle = halConfig.serverMsgHandle;
   // mdMsgConfig.shmIdPtr = &shmId;  should be ok to leave this blank
   mdMsgConfig.processSpecificCmsMessageFp = dslMd_processSpecificCmsMessage;
   mdMsgConfig.zbusConfig.processPublishEventFp = zbus_out_publishEvent;
   mdMsgConfig.zbusConfig.processSubscribeEventFp = zbus_out_subscribeEvent;
   mdMsgConfig.zbusConfig.processGetEventStatusFp = zbus_out_getEventStatus;
   mdMsgConfig.zbusConfig.processQueryEventStatusFp = zbus_out_queryEventStatus;

   memset(&busConfig, 0, sizeof(busConfig));
   busConfig.msgFd = msgFd;
   busConfig.processBcmMsgFp = compMd_processMsgWith35msTimeout;  //common compMd msg handler
   busConfig.msgData = &mdMsgConfig;
   busConfig.processNotifyEventFp = dslMd_processNotifyEvent; // use custom handler for notify so we can call into HAL
   snprintf(busConfig.busName, sizeof(busConfig.busName), "%s", DSL_MD_BUS_NAME);
   snprintf(busConfig.objPath, sizeof(busConfig.objPath), "%s", DSL_MD_OBJECT_PATH);
   snprintf(busConfig.intfName, sizeof(busConfig.intfName), "%s", DSL_MD_INTERFACE_NAME);

   // Get the standard list of inbound methods.
   // We can also add our own methods to this list later.
   zbusIntf_getMethodBuilder(&methodCtx);
   zbusIntf_addCompMdMethods(methodCtx);
   zbusIntf_init(&busConfig, methodCtx);

   return BCMRET_SUCCESS;
}


/** This is the main loop of the dsl management daemon.
 */
SINT32 dsl_md_main()
{
   int rv = 0;

   bcmuLog_notice("Entered: going into Z-Bus mainLoop");

   rv = zbusIntf_mainLoop();

   cmsMdm_cleanup();
   cmsLog_cleanup();

   cmsLog_notice("exiting with rv=%d", rv);
   return rv;
}
