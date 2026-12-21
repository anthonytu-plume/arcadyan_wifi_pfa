/***********************************************************************
 *
 *
<:copyright-BRCM:2020:proprietary:standard

   Copyright (c) 2020 Broadcom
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

#include "cms_util.h"
#include "bcm_ulog.h"
#include "bdk.h"
#include "bdk_dbus.h"
#include "bcm_zbus_intf.h"
#include "bcm_ubus_intf.h"

#include <libubus.h>
#include <libubox/md5.h>
#include <libubox/uloop.h>
#include <libubox/blobmsg_json.h>
#include <uci.h>

#include "uci_intf.h"


typedef struct
{
   UINT8 igmpAdmission;
   UINT8 joinForceForward;
   char igmpMcastIfNames[BUFLEN_128];
   char mcastBridgeIfNames[BUFLEN_128];
} GponMcastParams;


static SINT32 openwrt_agent_main();
static void init_daemon();
static BcmRet init_zbus();
static void setUciGponMcastCfg(GponMcastParams *mcastData);
static void send_config_change_event(const char *config);


static const struct blobmsg_policy policy_reloadMcastCtrl[] =
{
   [0] = { .name = "cmd",                .type = BLOBMSG_TYPE_STRING },
   [1] = { .name = "igmpadmission",      .type = BLOBMSG_TYPE_BOOL },
   [2] = { .name = "joinforceforward",   .type = BLOBMSG_TYPE_BOOL },
   [3] = { .name = "igmpmcastifnames",   .type = BLOBMSG_TYPE_STRING },
   [4] = { .name = "mcastbridgeifnames", .type = BLOBMSG_TYPE_STRING },
};


static void usage()
{
   printf("usage: openwrt_agent_main [-f] [-v num]\n");
}

// Used by daemonization code (!foreground)
static SINT32 parent_pid = -1;
static SINT32 parent_got_hup = 0;
void sighup_catcher(int sig __attribute__((unused)))
{
   parent_got_hup = 1;
}

static void init_daemon()
{
   int i;

   /*
    * man 7 daemon has a lot of recommended actions, but this should be good
    * enough.
    */

   // Close extra file descriptors
   for (i = 3; i < 30; i++)
      close(i);

   // detach from terminal
   setsid();
}

int main(int argc, char **argv)
{
   SINT32 r, c, logLevelNum;
   UBOOL8 useConfiguredLogLevel = TRUE;
   BcmuLogLevel logLevel = BCMULOG_DEFAULT_LEVEL;
   UBOOL8 foreground = FALSE;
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
      init_daemon();
   }

   if (useConfiguredLogLevel)
   {
      // TODO: read saved logLevel from MDM and set it.
   }
   else
   {
      bcmuLog_setLevel(logLevel);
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

   r = openwrt_agent_main();

   return r;
}

void processNotifyEvent(void *ctxData __attribute__((unused)), CmsMsgHeader *msg)
{
   PubSubKeyValueMsgBody *keyValueBody = (PubSubKeyValueMsgBody *)(msg+1);

   printf("Received notifyEvent callback!!\n");
   printf("key=%s valueLen=%d value=%s\n\n",
          keyValueBody->key, keyValueBody->valueLen, (char *)(keyValueBody+1));
   CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
}

static void ubus_in_reloadMcastCtrl(const void *ctx, const void *req, void *method, void *msg)
{
   GponMcastParams mcastData;
   struct blob_attr *blogMsg = (struct blob_attr *)msg;
   struct blob_attr *argsTable[ARRAY_SIZE(policy_reloadMcastCtrl)] = {};
   char *strArg;

   bcmuLog_debug("%p, %p, %p, %p", ctx, req, method, msg);

   if (0 != blobmsg_parse(policy_reloadMcastCtrl, ARRAY_SIZE(policy_reloadMcastCtrl),
            argsTable,
            blob_data(blogMsg),
            blob_len(blogMsg)))
   {
      bcmuLog_error("Failed to parse paramList");
      return;
   }

   mcastData.igmpAdmission = blobmsg_get_u8(argsTable[1]);
   mcastData.joinForceForward = blobmsg_get_u8(argsTable[2]);
   strArg = blobmsg_get_string(argsTable[3]);
   bcmuLog_debug("[3]=%s", strArg);
   snprintf(mcastData.igmpMcastIfNames, BUFLEN_128, "%s", strArg);
   strArg = blobmsg_get_string(argsTable[4]);
   bcmuLog_debug("[4]=%s", strArg);
   snprintf(mcastData.mcastBridgeIfNames, BUFLEN_128, "%s", strArg);

   setUciGponMcastCfg(&mcastData);
   send_config_change_event("mcast");
}

static void bus_addCustomMethod(ZbusMethodInfo *customMethodP)
{
   snprintf(customMethodP->name, sizeof(customMethodP->name), "reloadMcastCtrl");
   customMethodP->intfHandler = ubus_in_reloadMcastCtrl;
   customMethodP->policy = policy_reloadMcastCtrl;
   customMethodP->policyEntries = ARRAY_SIZE(policy_reloadMcastCtrl);
}

/* Initialize the generic zbus. */
static BcmRet init_zbus()
{
   ZbusConfig busConfig;
   ZbusMethodContext *methodCtx = NULL;
   ZbusMethodInfo customMethod;

   memset(&busConfig, 0, sizeof(busConfig));
   snprintf(busConfig.busName, sizeof(busConfig.busName), "%s", WRT_GPONAGT_BUS_NAME);
   snprintf(busConfig.objPath, sizeof(busConfig.objPath), "%s", WRT_GPONAGT_OBJECT_PATH);
   snprintf(busConfig.intfName, sizeof(busConfig.intfName), "%s", WRT_GPONAGT_INTERFACE_NAME);

   busConfig.msgFd = -1;
   // get notified of subscribed event changes
   busConfig.processNotifyEventFp = processNotifyEvent;

   // gpon_agent does not use the standard set of inbound methods
   zbusIntf_getMethodBuilder(&methodCtx);
   zbusIntf_addNotifyMethod(methodCtx);

   // Add gpon specific method(s) to the builder
   memset(&customMethod, 0, sizeof(customMethod));
   bus_addCustomMethod(&customMethod);
   zbusIntf_addMethod(methodCtx, &customMethod);

   zbusIntf_init(&busConfig, methodCtx);

   return BCMRET_SUCCESS;
}

/** This is the main loop of gpon agent.
 */
SINT32 openwrt_agent_main()
{
   int rv = 0;

   bcmuLog_notice("==>Entered:");

   bcmuLog_notice("going into Z-Bus mainLoop");
   rv = zbusIntf_mainLoop();

   cmsLog_cleanup();

   cmsLog_notice("exiting with rv=%d", rv);
   return rv;
}

void send_config_change_event(const char *config)
{
   UbusOutboundHandle *handle;
   ZbusAddr serviceAddr;
   void *c;
   int ret;

   snprintf(serviceAddr.busName, ZBUS_INTF_NAME_LEN - 1, "%s", "service");
   handle = ubusIntf_getOutboundHandle(&serviceAddr);
   if (NULL == handle)
   {
      bcmuLog_error("%s offline", serviceAddr.busName);
      return;
   }

   blobmsg_add_string(handle->buf, "type", "config.change");
   c = blobmsg_open_table(handle->buf, "data");
   blobmsg_add_string(handle->buf, "package", config);
   blobmsg_close_table(handle->buf, c);

   ret = ubus_invoke(handle->ctx, handle->id, "event",
                     handle->buf->head,
                     NULL, NULL,
                     TIMEOUT_DEFAULT_METHOD_CALL);
   if (UBUS_STATUS_OK == ret)
   {
      bcmuLog_debug("event invoked");
   }
   else
   {
      bcmuLog_error("event invoked [%s]", ubus_strerror(ret));
   }

    ubusIntf_freeOutboundHandle(handle);
}

static void setUciGponMcastCfg(GponMcastParams *mcastData)
{
   struct uci_package *pkg = NULL;
   char val[4];
   int ret = 0;

   ret = uci_cfg_init(&pkg, "mcast");
   if (ret < 0)
   {
      bcmuLog_error("Failed to init uci.\n");
      return;
   }

   // Configure IGMP section.

   snprintf(val, sizeof(val), "%1d", mcastData->igmpAdmission);
   ret = uci_cfg_set(pkg, "igmp", "admission_required", val);
   if (ret < 0)
   {
      bcmuLog_error("uci_cfg_set() failed, mcast/igmp/admission_required, ret=%d", ret);
   }

   /*
    * joinForceForward = 1 -> igmp-admission-bridging-filter = 0,
    * joinForceForward = 0 -> igmp-admission-bridging-filter = 1.
    */
   snprintf(val, sizeof(val), "%1d", (mcastData->joinForceForward ? 0 : 1));
   ret = uci_cfg_set(pkg, "igmp", "admission_bridging_filter", val);
   if (ret < 0)
   {
      bcmuLog_error("uci_cfg_set() failed, mcast/igmp/admission_bridging_filter, ret=%d", ret);
   }

   // Configure MLD section.

   snprintf(val, sizeof(val), "%1d", mcastData->igmpAdmission);
   ret = uci_cfg_set(pkg, "mld", "admission_required", val);
   if (ret < 0)
   {
      bcmuLog_error("uci_cfg_set() failed, mcast/mld/admission_required, ret=%d", ret);
   }

   /*
    * joinForceForward = 1 -> mld-admission-bridging-filter = 0,
    * joinForceForward = 0 -> mld-admission-bridging-filter = 1.
    */
   snprintf(val, sizeof(val), "%1d", (mcastData->joinForceForward ? 0 : 1));
   ret = uci_cfg_set(pkg, "mld", "admission_bridging_filter", val);
   if (ret < 0)
   {
      bcmuLog_error("uci_cfg_set() failed, mcast/mld/admission_bridging_filter, ret=%d", ret);
   }

   // Add OMCI section if it does not exist.
   ret = uci_cfg_check_and_add_section(pkg, "omci");
   if (ret < 0)
   {
      bcmuLog_error("uci_cfg_check_and_add_section() failed, ret=%d", ret);
   }

   if (strlen(mcastData->mcastBridgeIfNames) == 0)
   {
      ret = uci_cfg_set(pkg, "omci", "bridge_interfaces", " ");
   }
   else
   {
      ret = uci_cfg_set(pkg, "omci", "bridge_interfaces", mcastData->mcastBridgeIfNames);
   }
   if (ret < 0)
   {
      bcmuLog_error("uci_cfg_set() failed, mcast/omci/bridge_interfaces, ret=%d", ret);
   }

   if (strlen(mcastData->igmpMcastIfNames) == 0)
   {
      ret = uci_cfg_set(pkg, "omci", "mcast_interfaces", " ");
   }
   else
   {
      ret = uci_cfg_set(pkg, "omci", "mcast_interfaces", mcastData->igmpMcastIfNames);
   }
   if (ret < 0)
   {
      bcmuLog_error("uci_cfg_set() failed, mcast/omci/mcast_interfaces, ret=%d", ret);
   }

   uci_cfg_commit(&pkg);

   uci_cfg_deinit(pkg);
   pkg = NULL;
}
