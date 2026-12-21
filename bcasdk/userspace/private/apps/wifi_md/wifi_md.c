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
#include "bcm_comp_md.h"
#include "bdk_dbus.h"
#include "bcm_zbus_intf.h"

#if !defined(BUILD_RDKWIFI) && !defined(BUILD_NEO_BDK)
#include "nvram_zbus_in.h"
#endif

#include "wifi_md_zbus.h"
#ifdef BUILD_NEO_BDK
#include "wifi_md_amxb.h"
#endif

SINT32 shmId=UNINITIALIZED_SHM_ID;
void *msgHandle=NULL;
CompMdProcessMsgConfig msgConfig;
const char *myNamespaces[] = {"Device.WiFi.",
                              "Device.QoS.Queue."COMP_WIFI_INST_RANGE".",
                              "Device.QoS.QueueStats."COMP_WIFI_INST_RANGE".",
                              "Device.QoS.Shaper."COMP_WIFI_INST_RANGE".",
                              "Device.InterfaceStack."COMP_WIFI_INST_RANGE".",
                              "Device.X_BROADCOM_COM_AppCfg.WiFiMdCfg.",
                              "Device.X_BROADCOM_COM_AppCfg.WlsskCfg.",
                              ""};


#ifndef BUILD_NEO_BDK
static SINT32 wifi_cli_main();
#endif
static SINT32 wifi_md_main();
static BcmRet init_zbus();


static void usage()
{
   printf("usage: wifi_md [-v num]\n");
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
   SINT32 r, c, logLevelNum=0;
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

#ifndef BUILD_NEO_BDK
   // if launched as CLI, always run in foreground.
   if (compMd_launchedAsCli(argv[0]))
   {
      foreground = TRUE;
   }
#endif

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

#ifndef BUILD_NEO_BDK
   if (compMd_launchedAsCli(argv[0]))
   {
      ret = compMd_initCli(WIFI_KEY_OFFSET, (void *) MDM_SHM_ATTACH_ADDR_WIFI,
                           WIFI_MSG_BUS, &msgHandle, &shmId);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("wifi_cli init failed ret=%d", ret);
         exit(-1);
      }
      r = wifi_cli_main();
   }
   else
#endif
   {
      /* pass the log level number to wlssk, wifi_msg too */
      ret = compMd_initWiFi(myNamespaces,
                            &msgHandle, &shmId, logLevelNum);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("wifi_md init failed ret=%d", ret);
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

      r = wifi_md_main();
   }

   return r;

}  /* End of main() */


#ifndef BUILD_NEO_BDK
/** This is the main loop of the wifi CLI.
 */
SINT32 wifi_cli_main()
{
   printf("\n\nEntering wifi CLI:\n");
   while (mdmCli_keepLooping())
   {
      mdmCli_processCliInput();
   }
   return 0;
}
#endif


/** Handler for CMS Messages not handled by the common message handler in
  * the bcm_comp_md lib.
  */
static int processSpecificCmsMessage(CmsMsgHeader *msg)
{
   int msgProcessed = 0;

   bcmuLog_notice("got msg type=0x%x src=0x%" PRIx64 " dst=0x%" PRIx64,
                  msg->type, msg->src, msg->dst);

   switch(msg->type)
   {
      case CMS_MSG_APP_TERMINATED:
      case CMS_MSG_CONFIG_WRITTEN:
         msgProcessed = 1;
         break;

      case CMS_MSG_APP_LAUNCHED:
         bcmuLog_notice("Got APP_LAUNCHED from %d (0x%d)", msg->src, msg->src);
         msgProcessed = 1;
         break;

      //TODO: These two message should publish to bbcd or other applications
      case CMS_MSG_WIFI_LINK_UP:
         bcmuLog_notice("Got WIFI_LINK_UP from (0x%d)", msg->src);
         msgProcessed = 1;
         break;

      case CMS_MSG_WIFI_LINK_DOWN:
         bcmuLog_notice("Got WIFI_LINK_DOWN from (0x%d)", msg->src);
         msgProcessed = 1;
         break;

      case CMS_MSG_WLAN_CHANGED:
         bcmuLog_notice("Got WLAN_CHANGED from (0x%d)", msg->src);
         msgProcessed = 1;
         break;

      case CMS_MSG_TERMINATE:
         bcmuLog_notice("Got CMS_MSG_TERMINATE from %d (0x%x)",
                        msg->src, msg->src);
         compMd_cleanupWiFi();

         // Even though we handled the message here, leave msgProcessed = 0
         // so that the common handler for CMS_MSG_TERMINATE in bcm_comp_md.c
         // will get executed.
         msgProcessed = 0;
         break;

      default:
         // Leave msgProcessed at 0 so the common message processing function
         // will try to process this message.
         break;
   }

   // compMd_processMsg will free the msg buf, so don't do it here.
   return msgProcessed;
}

/** Initialize the generic zbus, must do it here instead of compMd_initWifi
  * because bus init is only needed by the BDK management daemon and not by
  * RDK HAL.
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
   msgConfig.zbusConfig.processProxyGetParamFp = zbus_out_proxyGetParameterValues;

   memset(&busConfig, 0, sizeof(busConfig));
   busConfig.msgFd = msgFd;
   busConfig.processBcmMsgFp = compMd_processMsgWith35msTimeout;  //common compMd msg handler
   busConfig.msgData = &msgConfig;
   busConfig.processNotifyEventFp = compMd_processNotifyEvent; // get notified of subscribed event changes
   snprintf(busConfig.busName, sizeof(busConfig.busName), "%s", WIFI_MD_BUS_NAME);
   snprintf(busConfig.objPath, sizeof(busConfig.objPath), "%s", WIFI_MD_OBJECT_PATH);
   snprintf(busConfig.intfName, sizeof(busConfig.intfName), "%s", WIFI_MD_INTERFACE_NAME);
#if defined(MESSAGE_BUS_UBUS)
   bus_initConfig(&busConfig);
#endif
   // Get the standard list of inbound methods.
   // We can also add our own methods to this list later.
   zbusIntf_getMethodBuilder(&methodCtx);
#if defined(MESSAGE_BUS_UBUS)
   bus_addIntfMethods(methodCtx);
#endif

#ifndef BUILD_NEO_BDK
   zbusIntf_addCompMdMethods(methodCtx);
#else
   wmd_amxb_add_methods(methodCtx);
#endif

#if !defined(BUILD_RDKWIFI) && !defined(BUILD_NEO_BDK)
   nvram_zbus_in_addMethods(methodCtx);
#endif

   zbusIntf_init(&busConfig, methodCtx);

   return BCMRET_SUCCESS;
}


/** This is the main loop of the wifi management daemon.
 */
SINT32 wifi_md_main()
{
   int rv = 0;

   bcmuLog_notice("==>Entered:");

   bcmuLog_notice("going into Z-Bus mainLoop with shmId %d", shmId);
   rv = zbusIntf_mainLoop();

#ifndef BUILD_NEO_BDK
   cmsMdm_cleanup();
#endif
   cmsMsg_cleanup(&msgHandle);
   cmsLog_cleanup();

   cmsLog_notice("exiting with rv=%d", rv);
   return rv;
}
