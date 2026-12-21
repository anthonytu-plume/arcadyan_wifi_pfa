/***********************************************************************
 *
 *
<:copyright-BRCM:2019:proprietary:gpon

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
#include "sysutil.h"
#include "cms_msg.h"
#include "cms_msg_pubsub.h"
#include "cms_mdm.h"  // for UNINITIALIZED_SHM_ID
#include "cms_util.h"
#include "bcm_ulog.h"
#include "bcm_comp_md.h"
#include "bcm_fsutils.h"
#include "bdk_dbus.h"
#include "bcm_zbus_intf.h"
#ifdef MESSAGE_BUS_DBUS
#include "bcm_dbus_intf.h"
#endif /* MESSAGE_BUS_DBUS */
#include "bcm_generic_hal.h"
#include "bcm_generic_gpon_hal.h"
#include "gpon_md_private.h"


/* callback functions needed by GPON HAL. Implemented in gpon_hal_callbacks.c */
extern int gpon_hal_publishInterfaceCallback(int pub,
  const BcmGponHalInterfaceStatus *status);
extern int gpon_hal_publishKeyValueCallback(int pub,
  const char *key, const char *value);
extern int gpon_hal_subscribeKeyCallback(int sub, const char *key,
  char *value, int *valueLen);


extern SINT32 _bcmGponHalShmId;    // from generic_gpon_hal.c
SINT32 shmId=UNINITIALIZED_SHM_ID; // also used in gpon_zbus.c
BcmGponHalConfig halConfig;
CompMdProcessMsgConfig mdMsgConfig;  // passed into ZBus, cannot be on stack.


const char *myNamespaces[] = {"Device.X_BROADCOM_COM_OMCI.",
#ifdef DMP_X_RDK_ONT_1
                              "Device.X_RDK_ONT.",
#endif
#ifdef DMP_DEVICE2_XPON_1
                              "Device.XPON.",
#endif
                              "Device.X_BROADCOM_COM_AppCfg.OmcidCfg.",
                              "Device.X_BROADCOM_COM_AppCfg.GponMdCfg.",
                              "Device.X_BROADCOM_COM_AppCfg.GponHalThreadCfg.",			      
                              ""};

/* Static function prototypes. */
static BcmRet init_zbus();
static SINT32 gpon_md_main();
static void getGponMcastCfg(GponMcastParams *mcastData);


static void usage()
{
   printf("usage: gpon_md [-f] [-v num]\n");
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
      // TODO: read saved logLevel from MDM and set it.
   }

   // Set logLevel for all threads.
   bcmuLog_setLevel(logLevel);
   // Set my per-thread logLevel and create EID to threadId mapping.
   bcmuLog_setLevelEx(logLevel, sysUtl_getThreadId(), EID_GPON_MD);

   // First init the GPON HAL (southbound), which will init the GPON/OMCI stack.
   {
      int rc;

      memset(&halConfig, 0, sizeof(halConfig));
      halConfig.publishInterfaceStatusFp = gpon_hal_publishInterfaceCallback;
      halConfig.publishKeyValueFp = gpon_hal_publishKeyValueCallback;
      halConfig.subscribeKeyFp = gpon_hal_subscribeKeyCallback;
      halConfig.serverEid = EID_GPON_MD;

      rc = bcm_gpon_hal_init(&halConfig);
      if (rc != RETURN_OK)
      {
         bcmuLog_error("gpon_hal_init failed!");
         exit(-1);
      }

      shmId = _bcmGponHalShmId;
   }

   // Now init the northbound interface, which registers my namespace
   {
      ret = compMd_initGponNorth(myNamespaces, halConfig.serverMsgHandle);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("compMd_initGponNorth failed ret=%d", ret);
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

   r = gpon_md_main();
   return r;
}

/** Handler for CMS Messages not handled by the common message handler in
  * the bcm_comp_md lib.
  */
int processSpecificCmsMessage(CmsMsgHeader *msg)
{
   int msgProcessed = 0;

   bcmuLog_notice("got msg type=0x%x src=0x%" PRIx64 " dst=0x%" PRIx64 ,
                  msg->type, msg->src, msg->dst);

   switch (msg->type)
   {
      case CMS_MSG_MDM_INIT_DONE:
         /* Ignore. */
         msgProcessed = 1;
         break;

      case CMS_MSG_MCPD_RELOAD:
      {
         GponMcastParams mcastData;

         bcmuLog_debug("Got CMS_MSG_MCPD_RELOAD");

         getGponMcastCfg(&mcastData);

#if defined(SUPPORT_BDK_SYSTEM_MANAGEMENT)
         zbus_out_reloadMcastCtrl("sysmgmt_nb", "GPON", &mcastData);
#endif /* SUPPORT_BDK_SYSTEM_MANAGEMENT */
#if defined(SUPPORT_BRCM_OPENWRT)
         zbus_out_reloadMcastCtrl("wrtgponagt", "GPON", &mcastData);
#endif /* SUPPORT_BRCM_OPENWRT */
         msgProcessed = 1;
         break;
      }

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
         compMd_cleanupGpon(halConfig.serverMsgHandle);

         // Even though we handled the message here, set msgProcessed = 0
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

/** Initialize the generic zbus, must do it here instead of compMd_initGpon
  * because bus init is only needed by the BDK management daemon and not by
  * RDK HAL.
  */
BcmRet init_zbus()
{
   int msgFd=0;
   ZbusConfig busConfig;
   ZbusMethodContext *methodCtx=NULL;
   ZbusMethodInfo customMethod;

   memset(&mdMsgConfig, 0, sizeof(mdMsgConfig));
   cmsMsg_getEventHandle(halConfig.serverMsgHandle, &msgFd);
   mdMsgConfig.msgHandle = halConfig.serverMsgHandle;
   mdMsgConfig.shmIdPtr = &shmId;
   mdMsgConfig.processSpecificCmsMessageFp = processSpecificCmsMessage;
   mdMsgConfig.zbusConfig.processPublishEventFp = zbus_out_publishEvent;
   mdMsgConfig.zbusConfig.processSubscribeEventFp = zbus_out_subscribeEvent;
   mdMsgConfig.zbusConfig.processGetEventStatusFp = zbus_out_getEventStatus;

   memset(&busConfig, 0, sizeof(busConfig));
   busConfig.msgFd = msgFd;
   busConfig.processBcmMsgFp = compMd_processMsgWith35msTimeout;  //common compMd msg handler
   busConfig.msgData = &mdMsgConfig;
   busConfig.processNotifyEventFp = compMd_processNotifyEvent; // get notified of subscribed event changes
   snprintf(busConfig.busName, sizeof(busConfig.busName), "%s", GPON_MD_BUS_NAME);
   snprintf(busConfig.objPath, sizeof(busConfig.objPath), "%s", GPON_MD_OBJECT_PATH);
   snprintf(busConfig.intfName, sizeof(busConfig.intfName), "%s", GPON_MD_INTERFACE_NAME);

   // Get the standard list of inbound methods.
   zbusIntf_getMethodBuilder(&methodCtx);
   zbusIntf_addCompMdMethods(methodCtx);

   // Add our gpon specific method(s) to the builder.
   memset(&customMethod, 0, sizeof(customMethod));
   bus_addCustomMethod(&customMethod);
   zbusIntf_addMethod(methodCtx, &customMethod);

   zbusIntf_init(&busConfig, methodCtx);

   return BCMRET_SUCCESS;
}


/** This is the main loop of the gpon management daemon.
 */
SINT32 gpon_md_main()
{
   SINT32 rv;

   bcmuLog_notice("Entered: going into Z-Bus mainLoop");
   rv = zbusIntf_mainLoop();

   cmsMdm_cleanup();
   cmsLog_cleanup();

   cmsLog_notice("exiting with rv=%d", rv);
   return rv;
}

// Get GPON multicast configuration parameters.
static void getGponMcastCfg(GponMcastParams *mcastData)
{
   char fullpath[1024] = {0};
   char *fullpathArray[1] = {};
   BcmGenericParamInfo *paramInfoArray = NULL;
   char *dotPtr = NULL;
   UINT32 numParamInfos = 0;
   UINT32 i;
   BcmRet ret = BCMRET_INVALID_ARGUMENTS;

   bcmuLog_debug("Enter");

   snprintf(fullpath, 1024, "%s", MDMFP_DEV_OMCI_MCAST_CFG);
   fullpathArray[0] = fullpath;

   ret = bcm_generic_getParameterValues((const char**)fullpathArray, 1,
                                        FALSE, 0, &paramInfoArray, &numParamInfos);
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("getParameterValues(%s,1,true), ret=%d", fullpath, ret);
      return;
   }

   memset(mcastData, 0x0, sizeof(GponMcastParams));
   bcmuLog_debug("getParameterValues('%s',1,true), ret=%d", fullpath, ret);
   for (i = 0; i < numParamInfos; i++)
   {
      if (strcmp(paramInfoArray[i].type, "OBJECT") != 0)
      {
         bcmuLog_debug("i=%d,%s=%s\n",
                        i, paramInfoArray[i].fullpath,
                        paramInfoArray[i].value);

         if ((paramInfoArray[i].fullpath == NULL) ||
             (paramInfoArray[i].value == NULL))
         {
            continue;
         }

         if ((dotPtr = strrchr(paramInfoArray[i].fullpath, '.')) == NULL)
         {
            continue;
         }

         if (strcmp(dotPtr, ".IgmpAdmission") == 0)
         {
            mcastData->igmpAdmission = atoi(paramInfoArray[i].value);
         }
         else if (strcmp(dotPtr, ".JoinForceForward") == 0)
         {
            mcastData->joinForceForward = atoi(paramInfoArray[i].value);
         }
         else if ((strcmp(dotPtr, ".IgmpMcastIfNames") == 0) &&
           (strlen(paramInfoArray[i].value) > 0))
         {
            snprintf(mcastData->igmpMcastIfNames, BUFLEN_128,
                     "%s", paramInfoArray[i].value);
         }
         else if ((strcmp(dotPtr, ".McastBridgeIfNames") == 0) &&
           (strlen(paramInfoArray[i].value) > 0))
         {
            snprintf(mcastData->mcastBridgeIfNames, BUFLEN_128,
                    "%s", paramInfoArray[i].value);
         }
      }
   }

   bcm_generic_freeParamInfoArray(&paramInfoArray, numParamInfos);
}
