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


/*!\file sys_directory.c
 * \brief BDK System Directory Server.  This server sits on the bus (D-Bus or
 *        U-Bus and acts as one of the main repositories for info on the 
 *        system, including interface status, which components own which parts
 *        of the data model, etc.
 */

#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#include "bcm_retcodes.h"
#include "genutil_rbtree.h"
#include "cms_util.h"
#include "prctl.h"
#include "bcm_ulog.h"
#include "bcm_comp_md.h"
#include "bdk_dbus.h"
#include "bcm_zbus_intf.h"
#include "sys_directory.h"
#include "sysdir_zbus.h"
#include "bcm_fsutils.h"


#ifdef MESSAGE_BUS_DBUS
#include "bcm_dbus_intf.h"  
#else
#include "bcm_ubus_intf.h"  
extern int bus_addIntfMethods(void *methodCtx);
#endif


/* forward declarations */
static BcmRet init_msgBus();
static BcmRet launch_sysdir_notifier();
static BcmRet init_zbus();

void *msgHandle=NULL;
CompMdProcessMsgConfig msgConfig;

static void usage()
{
   printf("usage: sys_directory [-f] [-v num]\n");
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
      prctl_initDaemon();
   }

   if (useConfiguredLogLevel)
   {
      // TODO: read saved logLevel from MDM and set it.
   }
   else
   {
      bcmuLog_setLevel(logLevel);
   }

   // On Openwrt builds, stdout is not connected to /dev/console.
   // Reconnect it so commands like dumpnamespaces from sysdircli will come
   // out on console.
   if (bcmUtl_isOpenwrtSystem())
   {
      int consoleFd;
      consoleFd = open("/dev/console", O_RDWR);
      if (consoleFd != -1)
      {
         // consoleFd was succesfully opened.  Assign it to stdout (fd 1).
         //(If fd 1 was previously open, dup2 will close it.)
         dup2(consoleFd, 1);    // stdout for printf
         // dup2(consoleFd, 2); // stderr for bcmuLog_error, notice, debug
      }
   }

   // Initialize the sysdir lib (owner of the RB Trees).
   sysdir_init();

   {
      // Launched as daemon.
      ret = init_msgBus();
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("init msgBus failed ret=%d", ret);
         exit(-1);
      }

      ret = launch_sysdir_notifier();
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("could not launch sysdir_notifier ret=%d", ret);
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

      bcmuLog_notice("calling zbusIntf_mainLoop()");
      r = zbusIntf_mainLoop();
   }

   return r;
}


void sysdir_sendReply(void *msgHandle, CmsMsgHeader *msg, CmsRet rv)
{
   CmsEntityId tmpSrc;

   tmpSrc = msg->src;
   msg->src = msg->dst;
   msg->dst = tmpSrc;
   msg->flags_request = 0;
   msg->flags_response = 1;
   msg->dataLength = 0;
   msg->wordData = rv;

   cmsMsg_send(msgHandle, msg);
   return;
}

// This is basically a local copy of compMd_processMsg().  sys_directory cannot
// link with bcm_comp_md because it needs to link with a MDM but sys_directory
// does not have a MDM.  Most of the messages handled in compMd_processMd()
// do not apply to sys_directory.  So this function only handles messages
// for sys_directory.
int sysdir_processMsg(void *arg)
{
   CompMdProcessMsgConfig *config = (CompMdProcessMsgConfig *) arg;
   CmsMsgHeader *msg=NULL;
   BcmRet ret = BCMRET_INTERNAL_ERROR;

   if (config == NULL)
   {
      bcmuLog_error("Cannot handle msg: no CompMdProcessMsgConfig set yet");
      return BCMRET_INVALID_ARGUMENTS;
   }
   else if (config->msgHandle == NULL)
   {
      bcmuLog_error("Cannot handle msg: no msgHandle");
      return BCMRET_INVALID_ARGUMENTS;
   }

   ret = (BcmRet) cmsMsg_receive(config->msgHandle, &msg);
   if (ret == BCMRET_TIMED_OUT)
   {
      bcmuLog_notice("msg receive timeout");
      return ret;
   }
   else if (ret == BCMRET_DISCONNECTED)
   {
      if (cmsFil_isFilePresent(SMD_SHUTDOWN_IN_PROGRESS))
      {
         /* system is shutting down, I should quietly exit too */
         exit(0);
      }
      else
      {
         bcmuLog_error("detected exit of bcm_msgd, this app will also exit.");
         exit(0);
      }
   }
   else if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("msg receive failed, ret=%d", ret);
      return ret;
   }

   bcmuLog_notice("got type=0x%x src=%d (0x%x) dst=%d (0x%x) wordData=%d",
                  msg->type, msg->src, msg->src,
                  msg->dst, msg->dst, msg->wordData);

   switch (msg->type)
   {
      case CMS_MSG_DUMP_SYSDIR:
         if (msg->wordData == PUBSUB_EVENT_KEY_VALUE)
         {
            sysdir_dumpKeyValues();
         }
         else if (msg->wordData == PUBSUB_EVENT_NAMESPACE)
         {
            sysdir_dumpNamespaces();
         }
         else if (msg->wordData == PUBSUB_EVENT_INTERFACE)
         {
            sysdir_dumpInterfaces();
         }
         else if (msg->wordData == PUBSUB_EVENT_MDM_OWNER)
         {
            sysdir_dumpMdmOwners();
         }
         else
         {
            bcmuLog_error("Unsupported eventType %d", msg->wordData);
         }
         break;

      case CMS_MSG_APP_LAUNCHED:
         bcmuLog_debug("Got APP_LAUNCHED from %d (0x%x)", msg->src, msg->src);
         break;

      case CMS_MSG_APP_TERMINATED:
         bcmuLog_debug("Got APP_TERMINATED from %d (0x%x)", msg->src, msg->src);
         break;

      case CMS_MSG_TERMINATE:
         bcmuLog_notice("got terminate msg!");
         // This msg is sent by send_cms_msg in the rc3.d/Kxx scripts.
         // Send a reply and exit.
         sysdir_sendReply(config->msgHandle, msg, (CmsRet) BCMRET_SUCCESS);
         exit(0);
         break;

      case CMS_MSG_SET_LOG_LEVEL:
         bcmuLog_setLevel(msg->wordData);
         sysdir_sendReply(config->msgHandle, msg, (CmsRet) BCMRET_SUCCESS);
         break;

         case CMS_MSG_SET_LOG_LEVEL_EX:
         {
            if (msg->dataLength < sizeof(BcmUlogExMsgBody))
            {
               bcmuLog_error("Invalid dataLength %u for SET_LOG_LEVEL_EX", msg->dataLength);
               sysdir_sendReply(config->msgHandle, msg, (CmsRet) BCMRET_INVALID_ARGUMENTS);
               break;
            }
            BcmUlogExMsgBody *body = (BcmUlogExMsgBody *) (msg+1);
            bcmuLog_setLevelEx(msg->wordData, body->threadId, body->eid);
            sysdir_sendReply(config->msgHandle, msg, (CmsRet) BCMRET_SUCCESS);
            break;
         }

         case CMS_MSG_SET_LOG_DESTINATION:
            bcmuLog_error("SET_LOG_DESTINATION not supported.  Use SET_LOG_DESTINATION_MASK instead.");
            sysdir_sendReply(config->msgHandle, msg, (CmsRet) BCMRET_INVALID_ARGUMENTS);
            break;

         case CMS_MSG_SET_LOG_DESTINATION_MASK:
            bcmuLog_setDestMask(msg->wordData);
            sysdir_sendReply(config->msgHandle, msg, (CmsRet) BCMRET_SUCCESS);
            break;

         case CMS_MSG_SET_LOG_DESTINATION_MASK_EX:
         {
            if (msg->dataLength < sizeof(BcmUlogExMsgBody))
            {
               bcmuLog_error("Invalid dataLength %u for SET_LOG_DESTINATION_MASK_EX", msg->dataLength);
               sysdir_sendReply(config->msgHandle, msg, (CmsRet) BCMRET_INVALID_ARGUMENTS);
               break;
            }
            BcmUlogExMsgBody *body = (BcmUlogExMsgBody *) (msg+1);
            bcmuLog_setDestMaskEx(msg->wordData, body->threadId, body->eid);
            sysdir_sendReply(config->msgHandle, msg, (CmsRet) BCMRET_SUCCESS);
            break;
         }

      default:
         bcmuLog_error("Unsupported msg 0x%x from %d (0x%x)",
                       msg->type, msg->src, msg->src);
         break;
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
   return BCMRET_SUCCESS;
}


/** Initialize the msg bus and my connection to it.
 */
BcmRet init_msgBus()
{
   CmsEntityId eid=EID_SYS_DIRECTORY;
   const char *busName=SYS_DIRECTORY_MSG_BUS;
   const char *args="-c sys_directory";
   UINT32 timeoutMs=5000;
   CmsRet ret;

   bcmuLog_notice("Starting CMS msg bus for sys_directory...");
   ret = prctl_launchApp("/bin", "bcm_msgd", args, NULL);
   if (ret != CMSRET_SUCCESS)
   {
      bcmuLog_error("could not launch bcm_msgd! ret=%d", ret);
      return ((BcmRet) ret);
   }

   // Connect to message bus and set myself as bus manager.
   bcmuLog_notice("Connecting to sys_directory msg bus...");
   ret = cmsMsg_initOnBusWithTimeout(eid, 0, busName, timeoutMs, &msgHandle);
   if (ret == CMSRET_SUCCESS)
   {
      bcmuLog_debug("Connected to sys_directory msg bus!");
      ret = cmsMsg_setBusManager(msgHandle, eid);
      bcmuLog_notice("Exit: ret=%d", ret);
      return ((BcmRet) ret);
   }

   bcmuLog_error("Could not init connection to %s, ret=%d", busName, ret);
   return BCMRET_INTERNAL_ERROR;
}


/** Launch sysdir_notifier helper app.
 */
BcmRet launch_sysdir_notifier()
{
   const char *args=NULL;
   CmsRet ret;

   ret = prctl_launchApp("/bin", "sysdir_notifier", args, NULL);

   return ((BcmRet) ret);
}

/** Initialize the Z-Bus interface.
  */
BcmRet init_zbus()
{
   ZbusConfig busConfig;
   ZbusMethodContext *methodCtx=NULL;
#ifdef MESSAGE_BUS_DBUS
   ZbusMethodInfo customMethod;
#endif

   bcmuLog_notice("Entered:");

   memset(&msgConfig, 0, sizeof(msgConfig));
   msgConfig.msgHandle = msgHandle;

   memset(&busConfig, 0, sizeof(busConfig));
   cmsMsg_getEventHandle(msgHandle, &(busConfig.msgFd));
   busConfig.processBcmMsgFp = sysdir_processMsg;
   busConfig.msgData = &msgConfig;
   snprintf(busConfig.busName, sizeof(busConfig.busName), "%s", SYS_DIRECTORY_BUS_NAME);
   snprintf(busConfig.objPath, sizeof(busConfig.objPath), "%s", SYS_DIRECTORY_OBJECT_PATH);
   snprintf(busConfig.intfName, sizeof(busConfig.intfName), "%s", SYS_DIRECTORY_INTERFACE_NAME);

   // sys_directory does not use the standard set of inbound methods.
   // add custom inbound methods.
   zbusIntf_getMethodBuilder(&methodCtx);
#ifdef MESSAGE_BUS_DBUS
   memset(&customMethod, 0, sizeof(customMethod));
   snprintf(customMethod.name, sizeof(customMethod.name), "publishEvent");
   customMethod.handler = dbus_in_publishEvent;
   customMethod.introspection = DBUS_INTROSPECTION_PUBLISH_EVENT;
   zbusIntf_addMethod(methodCtx, &customMethod);

   memset(&customMethod, 0, sizeof(customMethod));
   snprintf(customMethod.name, sizeof(customMethod.name), "subscribeEvent");
   customMethod.handler = dbus_in_subscribeEvent;
   customMethod.introspection = DBUS_INTROSPECTION_SUBSCRIBE_EVENT;
   zbusIntf_addMethod(methodCtx, &customMethod);

   memset(&customMethod, 0, sizeof(customMethod));
   snprintf(customMethod.name, sizeof(customMethod.name), "getEventStatus");
   customMethod.handler = dbus_in_getEventStatus;
   customMethod.introspection = DBUS_INTROSPECTION_GET_EVENT_STATUS;
   zbusIntf_addMethod(methodCtx, &customMethod);

   memset(&customMethod, 0, sizeof(customMethod));
   snprintf(customMethod.name, sizeof(customMethod.name), "queryEventStatus");
   customMethod.handler = dbus_in_queryEventStatus;
   customMethod.introspection = DBUS_INTROSPECTION_QUERY_EVENT_STATUS;
   zbusIntf_addMethod(methodCtx, &customMethod);
#else
   bus_addIntfMethods(methodCtx);   
#endif

   // Now that we have filled in busConfig and methodCtx, do full init.
   zbusIntf_init(&busConfig, methodCtx);

   return BCMRET_SUCCESS;
}

