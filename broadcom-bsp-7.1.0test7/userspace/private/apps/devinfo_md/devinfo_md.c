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
#include "cms_retcodes.h"
#include "cms_msg.h"
#include "cms_mdm.h"  // for UNINITIALIZED_SHM_ID
#include "cms_util.h"
#include "mdm_cli.h"
#include "bcm_ulog.h"
#include "bcm_comp_md.h"
#include "bdk_dbus.h"
#include "bcm_zbus_intf.h"


void *msgHandle=NULL;
SINT32 shmId=UNINITIALIZED_SHM_ID;
CompMdProcessMsgConfig msgConfig;
const char *myNamespaces[] = {"Device.DeviceInfo.",
                              "Device.GatewayInfo.",
                              "Device.X_BROADCOM_COM_AppCfg.DevinfoMdCfg.",
                              ""};


static SINT32 devinfo_cli_main();
static SINT32 devinfo_md_main();
BcmRet init_zbus();

extern void rutMemMonitor_pump(void);
extern CmsRet rutMemMonitor_init(void);

int devinfoMd_periodicTimeoutFunc(void *ctxData __attribute__((unused)))
{
   rutMemMonitor_pump();
   return 1;  /* keep firing; this is just the pump tick for cmsTmr */
}

static void usage()
{
   printf("usage: devinfo_md [-f] [-v num]\n");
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
      ret = compMd_initCli(DEVINFO_KEY_OFFSET, (void *) MDM_SHM_ATTACH_ADDR_DEVINFO,
                           DEVINFO_MSG_BUS, &msgHandle, &shmId);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("devinfo_cli init failed ret=%d", ret);
         exit(-1);
      }
      r = devinfo_cli_main();
   }
   else
   {
      if (rutMemMonitor_init() != CMSRET_SUCCESS)
      {
         bcmuLog_error("rutMemMonitor_init failed");
         exit(-1);
      }

      ret = compMd_initDevinfo(myNamespaces, &msgHandle, &shmId);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("devinfo_md init failed ret=%d", ret);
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

      r = devinfo_md_main();
   }

    return r;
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

   memset(&msgConfig, 0, sizeof(msgConfig));
   cmsMsg_getEventHandle(msgHandle, &msgFd);
   msgConfig.msgHandle = msgHandle;
   msgConfig.shmIdPtr = &shmId;
   msgConfig.zbusConfig.processPublishEventFp = zbus_out_publishEvent;
   msgConfig.zbusConfig.processSubscribeEventFp = zbus_out_subscribeEvent;
   msgConfig.zbusConfig.processGetEventStatusFp = zbus_out_getEventStatus;

   memset(&busConfig, 0, sizeof(busConfig));
   busConfig.msgFd = msgFd;
   busConfig.processBcmMsgFp = compMd_processMsgWith35msTimeout;  //common compMd msg handler
   busConfig.msgData = &msgConfig;
   busConfig.processNotifyEventFp = compMd_processNotifyEvent; // get notified of subscribed event changes
   snprintf(busConfig.busName, sizeof(busConfig.busName), "%s", DEVINFO_MD_BUS_NAME);
   snprintf(busConfig.objPath, sizeof(busConfig.objPath), "%s", DEVINFO_MD_OBJECT_PATH);
   snprintf(busConfig.intfName, sizeof(busConfig.intfName), "%s", DEVINFO_MD_INTERFACE_NAME);
   busConfig.periodicTimeoutMs = 1 * MSECS_IN_SEC;
   busConfig.periodicTimeoutFp = devinfoMd_periodicTimeoutFunc;

   // Get the standard list of inbound methods.
   // We can also add our own methods to this list later.
   zbusIntf_getMethodBuilder(&methodCtx);
   zbusIntf_addCompMdMethods(methodCtx);
   zbusIntf_init(&busConfig, methodCtx);

   return BCMRET_SUCCESS;
}

/** This is the main loop of the devinfo CLI.
 */
SINT32 devinfo_cli_main()
{
   printf("\n\nEntering devinfo CLI:\n");
   while (mdmCli_keepLooping())
   {
      mdmCli_processCliInput();
   }
   return 0;
}


/** This is the main loop of devinfo management daemon.
 */
SINT32 devinfo_md_main()
{
   int rv = 0;

   bcmuLog_notice("==>Entered:");

   bcmuLog_notice("going into Z-Bus mainLoop with shmId %d", shmId);
   rv = zbusIntf_mainLoop();

   cmsMdm_cleanup();
   cmsMsg_cleanup(&msgHandle);
   cmsLog_cleanup();

   cmsLog_notice("exiting with rv=%d", rv);
   return rv;
}
