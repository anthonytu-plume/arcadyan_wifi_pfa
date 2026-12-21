/***********************************************************************
 *
 *
<:copyright-BRCM:2023:proprietary:standard

   Copyright (c) 2023 Broadcom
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
#include "cms_util.h"
#include "bcm_ulog.h"
#include "bcm_fsutils.h"
#include "bcm_comp_md.h"
#include "bdk_dbus.h"
#include "bcm_zbus_intf.h"

#ifdef MESSAGE_BUS_DBUS
#include "bcm_dbus_intf.h"
#endif

#include "sysmgmt_md_private.h"


/**
 *   This app will be launched on boot by smd.
 *   Need to connect to smd and try to get shmId.
 */

void *msgHandle=NULL;
CompMdProcessMsgConfig msgConfig;

static BcmRet init_zbus();
static SINT32 sysmgmt_nb_bus_svr_main();


static void usage()
{
   printf("usage: sysmgmt_nb_bus_svr [-v num]\n");
   return;
}



int main(int argc, char **argv)
{
   SINT32 r, c, logLevelNum;
   UBOOL8 useConfiguredLogLevel=TRUE;
   BcmuLogLevel logLevel=BCMULOG_DEFAULT_LEVEL;
   BcmRet ret;

   /* parse command line args */
   while ((c = getopt(argc, argv, "v:")) != -1)
   {
      switch(c)
      {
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

   if (useConfiguredLogLevel)
   {
      // TODO: read saved logLevel from MDM and set it.
   }
   else
   {
      bcmuLog_setLevel(logLevel);
   }

   bcmuLog_notice("Connecting to sysmgmt msg bus...");
   ret = (BcmRet) cmsMsg_initOnBusWithTimeout(EID_SYSMGMT_NB_BUS_SVR, 0,
                                     SYSMGMT_MSG_BUS, 20000, &msgHandle);
   if (ret == BCMRET_SUCCESS)
   {
      bcmuLog_notice("Connected to sysmgmt msg bus!");
   }
   else
   {
      bcmuLog_error("Could not connect to sysmgmt msg bus, ret=%d, exit!", ret);
      exit(-1);
   }

   ret = init_zbus();
   if (ret != BCMRET_SUCCESS)
   {
      bcmuLog_error("init zbus failed ret=%d", ret);
      exit(-1);
   }

   r = sysmgmt_nb_bus_svr_main();

    return r;
}


int nb_bus_svr_processMsg(void *arg)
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

   bcmuLog_notice("got msg type=0x%x src=%d dst=%d",
                  msg->type, msg->src, msg->dst);

   switch(msg->type)
   {
      case CMS_MSG_TERMINATE:
      {
         cmsLog_notice("got CMS_MSG_TERMINATE, shutdownInProgress=%d", bcmUtl_isShutdownInProgress());
         exit(0);
         break;
      }

      case CMS_MSG_SYSTEM_BOOT:
         // no action needed.
         break;

      default:
         bcmuLog_error("Unsupported msg 0x%x from %d (0x%x)",
                       msg->type, msg->src, msg->src);
         break;
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
   return BCMRET_SUCCESS;
}


/** Initialize the generic zbus.
  */
BcmRet init_zbus()
{
   ZbusConfig busConfig;
   ZbusMethodContext *methodCtx=NULL;

   memset(&msgConfig, 0, sizeof(msgConfig));
   msgConfig.msgHandle = msgHandle;

   memset(&busConfig, 0, sizeof(busConfig));
   cmsMsg_getEventHandle(msgHandle, &(busConfig.msgFd));
   busConfig.processBcmMsgFp = nb_bus_svr_processMsg;
   busConfig.msgData = &msgConfig;
   busConfig.processNotifyEventFp = NULL;
   snprintf(busConfig.busName, sizeof(busConfig.busName), "%s", SYSMGMT_NB_BUS_SVR_BUS_NAME);
   snprintf(busConfig.objPath, sizeof(busConfig.objPath), "%s", SYSMGMT_NB_BUS_SVR_OBJECT_PATH);
   snprintf(busConfig.intfName, sizeof(busConfig.intfName), "%s", SYSMGMT_NB_BUS_SVR_INTERFACE_NAME);

   // Get an empty method struct.
   zbusIntf_getMethodBuilder(&methodCtx);

#ifdef MESSAGE_BUS_DBUS
   {
   // Add our sysmgmt specific method(s) to the builder.
   ZbusMethodInfo customMethod;
   memset(&customMethod, 0, sizeof(customMethod));
   snprintf(customMethod.name, sizeof(customMethod.name), "wanConf");
   customMethod.handler = dbus_in_wanConf;
   customMethod.introspection = DBUS_WANCONF_METHOD_INTROSPECTION;
   zbusIntf_addMethod(methodCtx, &customMethod);

   memset(&customMethod, 0, sizeof(customMethod));
   snprintf(customMethod.name, sizeof(customMethod.name), "reloadMcastCtrl");
   customMethod.handler = dbus_in_reloadMcastCtrl;
   customMethod.introspection = DBUS_RELOADMCASTCTRL_METHOD_INTROSPECTION;
   zbusIntf_addMethod(methodCtx, &customMethod);
   }
#endif

#ifdef MESSAGE_BUS_UBUS
   ubus_installCallback(&busConfig);
   ubus_addMethods(methodCtx);
#endif

   // Now that we have filled in busConfig and methodCtx, do full init.
   zbusIntf_init(&busConfig, methodCtx);

   return BCMRET_SUCCESS;
}


/** This is the main loop of sysmgmt non-blocking bus server.
 */
SINT32 sysmgmt_nb_bus_svr_main()
{
   int rv=0;

   bcmuLog_notice("going into Z-Bus mainLoop");
   rv = zbusIntf_mainLoop();

   cmsMsg_cleanup(&msgHandle);

   bcmuLog_notice("exiting with rv=%d", rv);
   return rv;
}
