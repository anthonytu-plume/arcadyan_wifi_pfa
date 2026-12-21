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
#include "sysutil.h"
#include "cms_msg.h"
#include "cms_mdm.h"  // for UNINITIALIZED_SHM_ID
#include "cms_obj.h"
#include "cms_lck.h"
#include "cms_util.h"
#include "mdm_cli.h"
#include "mdm_cli_epon.h"
#include "mdm_object.h"
#include "bcm_ulog.h"
#include "bcm_comp_md.h"
#include "bdk_dbus.h"
#include "bcm_zbus_intf.h"
#include "bcm_generic_epon_hal.h"
#include "epon_md_private.h"


/* callback functions needed by EPON HAL. Implemented in epon_hal_callbacks.c */
extern int epon_hal_publishInterfaceCallback(int pub,
  const BcmEponHalInterfaceStatus *status);
extern int epon_hal_publishKeyValueCallback(int pub,
  const char *key, const char *value);
extern int epon_hal_subscribeKeyCallback(int sub, const char *key,
  char *value, int *valueLen);
extern int epon_hal_configMessageCallback(void *msg);

extern SINT32 _bcmEponHalShmId;      // from generic_epon_hal.c
SINT32 shmId=UNINITIALIZED_SHM_ID;   // also used in epon_zbus.c
BcmEponHalConfig halConfig;
CompMdProcessMsgConfig msgConfig;


const char *myNamespaces[] = {"Device.X_BROADCOM_COM_EPON.",
#ifdef DMP_X_BROADCOM_COM_DPOE_1
                              "Device.X_BROADCOM_COM_DPoE.",
#endif                            
#ifdef DMP_X_RDK_EPON_1
                              "Device.X_RDK_EPON.",
#endif
                              "Device.X_BROADCOM_COM_AppCfg.EponMdCfg.",
                              "Device.X_BROADCOM_COM_AppCfg.EponappCfg.",
                              "Device.X_BROADCOM_COM_AppCfg.EponHalThreadCfg.",
                              ""};

static SINT32 epon_md_main();
static BcmRet init_zbus();

#define EPONMD_LOCK_TIMEOUT (15*MSECS_IN_SEC)
static int initLoggingFromConfig(UBOOL8 useConfiguredLogLevel)
{
    CmsRet ret = CMSRET_SUCCESS;
    EponMdCfgObject *obj = NULL;
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;

    if ((ret = cmsLck_acquireLockWithTimeout(EPONMD_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
    {
        cmsLog_error("could not get lock, ret=%d", ret);
        cmsLck_dumpInfo();
        return ret;
    }

    memset(&iidStack, 0, sizeof(iidStack));
    if ((ret = cmsObj_get(MDMOID_EPON_MD_CFG, &iidStack, 0, (void **) &obj)) != CMSRET_SUCCESS)
    {
        cmsLog_error("get of MDMOID_EPON_MD object failed, ret=%d", ret);
    }
    else
    {
        if (useConfiguredLogLevel)
        {
            bcmuLog_setLevel(cmsUtl_logLevelStringToEnum(obj->loggingLevel));
        }
        bcmuLog_setDestMask(obj->loggingDestinationMask);
        cmsObj_free((void **) &obj);
    }

    cmsLck_releaseLock();
    return ret;
}

static void usage()
{
   printf("usage: epon_md [-f] [-v num]\n");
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
      compMd_initDaemon();
   }

   // Since this is a multi-threaded app, add threadId to log lines.
   bcmuLog_setHdrMask(BCMULOG_DEFAULT_HDRMASK|BCMULOG_HDRMASK_THREAD_ID);
   if (!useConfiguredLogLevel)
   {
      bcmuLog_setLevel(logLevel);
   }

   // Set logLevel for all threads.
   bcmuLog_setLevel(logLevel);
   // Set my per-thread logLevel and create EID to threadId mapping.
   bcmuLog_setLevelEx(logLevel, sysUtl_getThreadId(), EID_EPON_MD);

   // First init the EPON HAL (southbound), which will init the eponapp stack.
   {
      int rc;

      memset(&halConfig, 0, sizeof(halConfig));
      halConfig.publishInterfaceStatusFp = epon_hal_publishInterfaceCallback;
      halConfig.publishKeyValueFp = epon_hal_publishKeyValueCallback;
      halConfig.subscribeKeyFp = epon_hal_subscribeKeyCallback;
      halConfig.configMessageFp = epon_hal_configMessageCallback;
      halConfig.serverEid = EID_EPON_MD;

      rc = bcm_epon_hal_init(&halConfig);
      if (rc != RETURN_OK)
      {
         bcmuLog_error("epon_hal_init failed!");
         exit(-1);
      }

      shmId = _bcmEponHalShmId;
   }

   // Now init the northbound interface, which registers my namespace
   {
      ret = compMd_initEponNorth(myNamespaces, halConfig.serverMsgHandle);
      if (ret != BCMRET_SUCCESS)
      {
         bcmuLog_error("compMd_initEponNorth failed ret=%d", ret);
         exit(-1);
      }
      initLoggingFromConfig(useConfiguredLogLevel);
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

   r = epon_md_main();
   return r;
}


/** Initialize the generic zbus, must do it here instead of compMd_initEpon
  * because bus init is only needed by the BDK management daemon and not by
  * RDK HAL.
  */
BcmRet init_zbus()
{
   int msgFd=0;
   ZbusConfig busConfig;
   ZbusMethodContext *methodCtx=NULL;
   ZbusMethodInfo customMethod;

   memset(&msgConfig, 0, sizeof(msgConfig));
   cmsMsg_getEventHandle(halConfig.serverMsgHandle, &msgFd);
   msgConfig.msgHandle = halConfig.serverMsgHandle;
   msgConfig.shmIdPtr = &shmId;
   msgConfig.processSpecificCmsMessageFp = epon_md_outboundMdmOps;
   msgConfig.zbusConfig.processPublishEventFp = zbus_out_publishEvent;
   msgConfig.zbusConfig.processSubscribeEventFp = zbus_out_subscribeEvent;
   msgConfig.zbusConfig.processGetEventStatusFp = zbus_out_getEventStatus;

   memset(&busConfig, 0, sizeof(busConfig));
   busConfig.msgFd = msgFd;
   busConfig.processBcmMsgFp = compMd_processMsgWith35msTimeout;  //common compMd msg handler
   busConfig.msgData = &msgConfig;
   busConfig.processNotifyEventFp = compMd_processNotifyEvent; // get notified of subscribed event changes
   snprintf(busConfig.busName, sizeof(busConfig.busName), "%s", EPON_MD_BUS_NAME);
   snprintf(busConfig.objPath, sizeof(busConfig.objPath), "%s", EPON_MD_OBJECT_PATH);
   snprintf(busConfig.intfName, sizeof(busConfig.intfName), "%s", EPON_MD_INTERFACE_NAME);

   // Get the standard list of inbound methods.
   zbusIntf_getMethodBuilder(&methodCtx);
   zbusIntf_addCompMdMethods(methodCtx);

   // Add our epon specific method(s) to the builder.
   memset(&customMethod, 0, sizeof(customMethod));
   bus_addCustomMethod(&customMethod);
   zbusIntf_addMethod(methodCtx, &customMethod);

   zbusIntf_init(&busConfig, methodCtx);

   return BCMRET_SUCCESS;
}

/** This is the main loop of the epon management daemon.
 */
SINT32 epon_md_main()
{
   SINT32 rv;

   bcmuLog_notice("Entered:");

   bcmuLog_error("going into Z-Bus mainLoop with shmId %d", shmId);
   rv = zbusIntf_mainLoop();

   freeWanEntryFullpathSaved();
   cmsMdm_cleanup();
   cmsLog_cleanup();

   cmsLog_notice("exiting with rv=%d", rv);
   return rv;
}
