/*
* <:copyright-BRCM:2011:proprietary:standard
*
*    Copyright (c) 2011 Broadcom
*    All Rights Reserved
*
*  This program is the proprietary software of Broadcom and/or its
*  licensors, and may only be used, duplicated, modified or distributed pursuant
*  to the terms and conditions of a separate, written license agreement executed
*  between you and Broadcom (an "Authorized License").  Except as set forth in
*  an Authorized License, Broadcom grants no license (express or implied), right
*  to use, or waiver of any kind with respect to the Software, and Broadcom
*  expressly reserves all rights in and to the Software and all intellectual
*  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*
*  Except as expressly set forth in the Authorized License,
*
*  1. This program, including its structure, sequence and organization,
*     constitutes the valuable trade secrets of Broadcom, and you shall use
*     all reasonable efforts to protect the confidentiality thereof, and to
*     use this information only in connection with your use of Broadcom
*     integrated circuit products.
*
*  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*     PERFORMANCE OF THE SOFTWARE.
*
*  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*     LIMITED REMEDY.
:>
*/

#include "cms.h"
#include "cms_tmr.h"
#include "cms_core.h"
#include "cms_dal.h"
#include "cms_msg.h"
#include "cms_msg_pubsub.h"
#include "cms_qdm.h"
#include "sysutil_net.h"
#include "bcm_ulog.h"
#include "bcm_fsutils.h"
#include "bcm_generic_hal_utils.h"
#include "prctl.h"
#include "bcmnet.h"
#include "ssk.h"
#include "ssk_util.h"
#include "genutil_bcmstdlib_s.h"
#include "ethswctl_api.h"
#include "rut_wan.h"

#ifdef SUPPORT_DSL
#include "AdslMibDef.h"
#include "devctl_adsl.h"
#endif

#include "bcmnetlink.h"
#include <errno.h>

#include <sys/socket.h>
#include <sys/select.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <linux/if_addr.h>
#include <linux/netlink.h>
#include <linux/rtnetlink.h>
#include <time.h>
#include <signal.h>

#if defined (DMP_TIME_1) || defined (DMP_DEVICE2_TIME_1)
#include "ssk_time.h"
#endif

#ifdef DMP_DEVICE2_WIFIRADIO_1
#include "rut2_wifi.h"
//DMP_DEVICE2_BRIDGE_1 must be enabled.
#include "rut2_bridging.h"
#endif

#ifdef DMP_X_BROADCOM_COM_DSL_1
#include "rut_pmirror.h"
#endif

#if defined(DMP_DEVICE2_LOCALAGENT_1) && defined(DMP_DNS_SD_1)
#include "dnssd2.h"
#endif

#include "bcm_ethswutils.h"

/* globals */
SINT32   shmId = UNINITIALIZED_SHM_ID;
SINT32   kernelMonitorFd = CMS_INVALID_FD;  /* BRCM proprietary way to report events -- only really needed for DSL */
SINT32   stdNetlinkMonitorFd = CMS_INVALID_FD;  /* standard way to get link events */
UBOOL8     keepLooping=TRUE;
void *   msgHandle=NULL;
static void *sskTmrHandle = NULL;
const CmsEntityId myEid=EID_SSK;
UBOOL8 useConfiguredLogLevel=TRUE;


// During bootup, delay processing Eth msgs from mdev_eth.sh until after
// intfStack is fully built.
static UBOOL8 delayProcessEthMsg = TRUE;
static CmsMsgHeader *delayedEthMsgHead = 0;
static void processDelayedEthMsg_dev2();
static void processEthMsg_dev2(CmsMsgHeader *msg);


// See also SMD_SHUTDOWN_SLEEP_SECS.
#define SSK_SHUTDOWN_SLEEP_SECS  10


#ifdef DMP_DSLDIAGNOSTICS_1
extern dslLoopDiag dslLoopDiagInfo;
#endif
#ifdef DMP_X_BROADCOM_COM_SELT_1
extern dslDiag dslDiagInfo;
#endif

// Special debug variable in ssk_util.c
extern int _doXtmLock;

#ifdef DMP_X_BROADCOM_COM_AUTODETECTION_1
/* This is flag initialied when ssk starts and updated when it is
* changed by user.  It is also used in connstatus.c
*/
UBOOL8 isAutoDetectionEnabled=FALSE;
#endif

/* forward function declarations */
static SINT32 ssk_main(void);
static CmsRet ssk_init(void);
static CmsRet ssk_processReceivedMessage(CmsMsgHeader *msg);
static void initLoggingFromConfig(void);
static UINT32 getSmdLogSettingsFromConfig(void);
static void updateLinkStatusWrapper(const char *intfName);
static void processPeriodicTask(void);
static void processGetDeviceInfo(CmsMsgHeader *msg);
#ifdef SUPPORT_DSL
static void processXdslCfgSaveMessageWrapper(unsigned int msgId);
static void xdslDriverCallbackWrapper(unsigned char lineId);
#endif

static void processReloadMcpd(CmsMsgHeader *msg);

#ifdef DMP_X_BROADCOM_COM_GPONWAN_1
static void processGponWanEventIntf(PubSubInterfaceMsgBody *intfData);
#endif
#ifdef DMP_X_BROADCOM_COM_EPONWAN_1
static void processEponWanEventIntf(PubSubInterfaceMsgBody *intfData);
#endif
static void processNotifyEventMsg(CmsMsgHeader *msg);
static void processGetEventStatusMsg(CmsMsgHeader *msg);

#if defined(DMP_DEVICE2_LOCALAGENT_1) && defined(DMP_DNS_SD_1)
static void subscribeMtpMdnsChanged(void);
#endif

#ifdef DMP_DEVICE2_GATEWAYINFO_1
static void processDhcpcGatewayInfo(CmsMsgHeader *msg);
#endif

static void registerInterestInEvent(CmsMsgType msgType, UBOOL8 positive, void *msgData, UINT32 msgDataLen);

#ifdef DMP_X_BROADCOM_COM_EPON_1
static void processEponSetAcs(CmsMsgHeader *msg);
static void processEponGetWanConfig(CmsMsgHeader *msg);
static void processEponSetWanConfig(CmsMsgHeader *msg);
#endif

static void processGetConfigFile(CmsMsgHeader *msg);

static void processValidateConfigFile(CmsMsgHeader *msg);
static void processWriteConfigFile(CmsMsgHeader *msg);
static CmsRet forwardMsgToRemoteObj(CmsMsgHeader *msg);
static void processMsgSimpleFooter(void *msgHandle, CmsRet rv, CmsMsgHeader *msg);

static UBOOL8 initLinkCheckDone = FALSE;

void dumpLockInfo(void);

void usage(char *progName)
{
   printf("usage: %s [-v num]\n", progName);
   printf("       v: set verbosity, where num==0 is LOG_ERROR, 1 is LOG_NOTICE, all others is LOG_DEBUG\n");
}


SINT32 main(SINT32 argc, char *argv[])
{
   SINT32 c, logLevelNum;
   CmsLogLevel logLevel=DEFAULT_LOG_LEVEL;
   CmsRet ret;
   SINT32 exitCode=0;


   cmsLog_initWithName(myEid, argv[0]);

#ifdef CMS_STARTUP_DEBUG
   logLevel=LOG_LEVEL_DEBUG;
   cmsLog_setLevel(logLevel);
   useConfiguredLogLevel = FALSE;
#endif

   /* parse command line args */
   while ((c = getopt(argc, argv, "v:")) != -1)
   {
      switch(c)
      {
      case 'v':
         logLevelNum = atoi(optarg);
         if (logLevelNum == 0)
         {
            logLevel = LOG_LEVEL_ERR;
         }
         else if (logLevelNum == 1)
         {
            logLevel = LOG_LEVEL_NOTICE;
         }
         else
         {
            logLevel = LOG_LEVEL_DEBUG;
         }
         cmsLog_setLevel(logLevel);
         useConfiguredLogLevel = FALSE;
         break;

      default:
         usage(argv[0]);
         cmsLog_error("bad arguments, exit");
         exit(-1);
      }
   }

   if ((ret = ssk_init()) != CMSRET_SUCCESS)
   {
      cmsLog_error("initialization failed (%d), exit.", ret);
      return -1;
   }

   /*
    * Main body of code here.
    */
   exitCode = ssk_main();


   cmsLog_notice("exiting with code %d", exitCode);

   if (kernelMonitorFd != CMS_INVALID_FD)
   {
      close(kernelMonitorFd);
   }

   if (stdNetlinkMonitorFd != CMS_INVALID_FD)
   {
      close(stdNetlinkMonitorFd);
   }

   cmsTmr_cleanup(&sskTmrHandle);
   sskUtil_setTmrHandle(NULL);
   cmsMsg_cleanup(&msgHandle);
   cmsLog_cleanup();

   freeWanLinkInfoList();
   cleanupLinkStatusRecords();

   return exitCode;
}



#ifdef DMP_DEVICE2_QOS_1
extern void rutQos_reconfigTcpPureAckRulesLayer2_dev2(const char *l2FullPath);
#endif

/** This is the main loop of ssk.
 *
 * Just read messages and events and process them.
 * The DSL link-up, link-down detection should be done here and
 * not in smd.
 */
SINT32 ssk_main()
{
   CmsRet ret;
   CmsMsgHeader *msg=NULL;
   SINT32 exitCode=0;
   SINT32 commFd;
   SINT32 n, maxFd;
   fd_set readFdsMaster, readFds;
   fd_set errorFdsMaster, errorFds;
   struct timeval tv;
   CmsTimestamp nowTs, expireTs, deltaTs;
   CmsTimestamp lastPeriodicTaskTs, deltaPeriodicTaskTs;
   CmsTimestamp start_tms1, end_tms1;
   UINT32 deltaMs1 = 0;
#ifdef BRCM_WATCHDOG_TIMER
   FILE *fptr = fopen("/proc/watchdog", "w");
#endif

   cmsTms_get(&nowTs);

   lastPeriodicTaskTs.sec = nowTs.sec;
   lastPeriodicTaskTs.nsec = nowTs.nsec;


   /* set up all the fd stuff for select */
   FD_ZERO(&readFdsMaster);
   FD_ZERO(&errorFdsMaster);

   cmsMsg_getEventHandle(msgHandle, &commFd);
   FD_SET(commFd, &readFdsMaster);
   maxFd = commFd;

   if (kernelMonitorFd != CMS_INVALID_FD)
   {
      FD_SET(kernelMonitorFd, &readFdsMaster);
      maxFd = (maxFd > kernelMonitorFd) ? maxFd : kernelMonitorFd;
   }

   if (stdNetlinkMonitorFd != CMS_INVALID_FD)
   {
      FD_SET(stdNetlinkMonitorFd, &readFdsMaster);
      maxFd = (maxFd > stdNetlinkMonitorFd) ? maxFd : stdNetlinkMonitorFd;
   }

#ifdef BRCM_WATCHDOG_TIMER
   /*  enable watchdog timer
    *  1st param: enable watchdog timer (0/1)
    *  2nd param: timer period, unit is microsecond
    *  3rd param: enable user mode watchdog timer (0/1)
    *  4th param: user mode watchdog timer threshold
    *  When enable user mode WD, write "ok" to
    *  /proc/watchdog to reset user mode WD timer.
    */
   if (fptr)
   {
       fprintf(fptr, "1 5000000 0 0");
       fclose(fptr);
   }
#endif

   while (keepLooping)
   {
      readFds = readFdsMaster;
      errorFds = errorFdsMaster;

      cmsTms_get(&nowTs);

#if defined(DMP_DSLDIAGNOSTICS_1) || defined(DMP_X_BROADCOM_COM_SELT_1)
      if (dslDiagInProgress == TRUE)
      {
         /* we need to check the result every 2 seconds */
         expireTs.sec = nowTs.sec + 2;
         expireTs.nsec = nowTs.nsec;
         cmsLog_debug("diag in progress, go to fast monitor loop mode");
      }
      else
#endif
      {
         expireTs.sec = lastPeriodicTaskTs.sec + PERIODIC_TASK_INTERVAL;
         expireTs.nsec = lastPeriodicTaskTs.nsec;
      }


      /* calculate how long we should sleep */
      cmsTms_delta(&expireTs, &nowTs, &deltaTs);
      tv.tv_sec = deltaTs.sec;
      tv.tv_usec = deltaTs.nsec / NSECS_IN_USEC;

      /* If we spent too much time processing the message
      * nowTs will be greater than the expireTs and we will have
      * rollover.  Force timeout to 0
      */
      if (tv.tv_sec > PERIODIC_TASK_INTERVAL * 2 || tv.tv_sec < 0)
      {
         cmsLog_debug("Rollover detected. tv.tv_sec =%lld", (long long)tv.tv_sec);
         cmsLog_debug("nowTS=%u.%u lastPeriodicTs=%u.%u expireTS=%u.%u",
                      nowTs.sec, nowTs.nsec,
                      lastPeriodicTaskTs.sec, lastPeriodicTaskTs.nsec,
                      expireTs.sec, expireTs.nsec);
         tv.tv_sec = 0;
         tv.tv_usec = 0;
      }
      else
      {
         /*
          * Wake on whichever is sooner: the next processPeriodicTask() deadline or the
          * next cmsTmr event. Otherwise one of those two is delayed incorrectly.
          * Timer-only select timeout: with no cmsTmr events, getTimeToNextEvent reports
          * a very long wait (NO_MORE_INSTANCES / MAX_UINT32), so periodic work would
          * stall unless you add another wakeup path or duplicate the period in cmsTmr.
          * Periodic-only timeout: a short timer (e.g. debounced stack save) could wait
          * until the next multi-second period before executeExpiredEvents runs.
          */
         UINT32 periodicMs = (UINT32)(tv.tv_sec * MSECS_IN_SEC +
                                      tv.tv_usec / USECS_IN_MSEC);
         UINT32 nextEventMs = MAX_UINT32;

         (void)cmsTmr_getTimeToNextEvent(sskTmrHandle, &nextEventMs);
         {
            UINT32 waitMs = (periodicMs < nextEventMs) ? periodicMs : nextEventMs;

            tv.tv_sec = waitMs / MSECS_IN_SEC;
            tv.tv_usec = (waitMs % MSECS_IN_SEC) * USECS_IN_MSEC;
         }
      }

      cmsLog_debug("calling select with tv=%lld.%lld", (long long)tv.tv_sec, (long long)tv.tv_usec);
      n = select(maxFd+1, &readFds, NULL, &errorFds, &tv);

      if (bcmUtl_isShutdownInProgress())
      {
         // in BDK, the network, e.g. DSL, GPON, will shutdown before sysmgmt.
         // Don't try to do any processing because it will cause error messages.
         cmsLog_notice("shutdown_in_progress detected, sleep and exit");
         sleep(SSK_SHUTDOWN_SLEEP_SECS);
         exit(0);
      }

      if (n < 0)
      {
         /* interrupted by signal or something, continue */
         continue;
      }

      cmsTmr_executeExpiredEvents(sskTmrHandle);

      if ( 0 == n )
      {
         cmsTms_get(&nowTs);
         cmsTms_delta(&nowTs,&lastPeriodicTaskTs,&deltaPeriodicTaskTs);
         cmsLog_debug("nowTS=%u.%u lastPeriodicTs=%u.%u deltaTS=%u.%u",
                      nowTs.sec, nowTs.nsec,
                      lastPeriodicTaskTs.sec, lastPeriodicTaskTs.nsec,
                      deltaPeriodicTaskTs.sec, deltaPeriodicTaskTs.nsec);

         if (deltaPeriodicTaskTs.sec >= PERIODIC_TASK_INTERVAL)
         {
            processPeriodicTask();

            /*
             * Update lastPeriodicTaskTs based on when it SHOULD have been called,
             * rather than when it WAS called.  This will eliminate drifting of when
             * the periodic tasks are run due to other scheduling/locking delays.
             */
            lastPeriodicTaskTs.sec += PERIODIC_TASK_INTERVAL;

            /*
             * On the other hand, if we are running hopelessly behind, then
             * don't try to catch up and start at the next periodic interval.
             */
            if (deltaPeriodicTaskTs.sec > (20* PERIODIC_TASK_INTERVAL))
            {
               cmsLog_error("hopelessly behind: "
                            "nowTs=%u.%u lastPeriodicTs=%u.%u deltaTS=%u.%u",
                            nowTs.sec, nowTs.nsec,
                            lastPeriodicTaskTs.sec, lastPeriodicTaskTs.nsec,
                            deltaPeriodicTaskTs.sec, deltaPeriodicTaskTs.nsec);
               cmsTms_get(&nowTs);
               lastPeriodicTaskTs.sec = nowTs.sec + PERIODIC_TASK_INTERVAL;
               lastPeriodicTaskTs.nsec = 0;
               cmsLog_error("catch up, jump to lastPeriodicTs=%u.%u",
                            lastPeriodicTaskTs.sec, lastPeriodicTaskTs.nsec);
            }
         }
      }

      if ((kernelMonitorFd != CMS_INVALID_FD) &&
          FD_ISSET(kernelMonitorFd, &readFds))
      {
         BcmNetlinkCallbacks callbacks;
         memset((void *) &callbacks, 0, sizeof(callbacks));
         callbacks.updateLinkStatus = updateLinkStatusWrapper;
#ifdef SUPPORT_DSL
         callbacks.processXdslCfgSaveMsg = processXdslCfgSaveMessageWrapper;
         callbacks.xdslDriverCallback = xdslDriverCallbackWrapper;
#endif
         processBcmNetlinkMonitor(kernelMonitorFd, &callbacks);
      }

      if ((stdNetlinkMonitorFd != CMS_INVALID_FD) &&
          FD_ISSET(stdNetlinkMonitorFd, &readFds))
      {
         BcmNetlinkCallbacks callbacks;
         memset((void *) &callbacks, 0, sizeof(callbacks));
         callbacks.updateLinkStatus = updateLinkStatusWrapper;

         cmsLog_debug("Detected Linux netlink event!");
         processStdNetlinkMonitor(stdNetlinkMonitorFd, &callbacks);
      }
      if (FD_ISSET(commFd, &readFds))
      {
         if ((ret = cmsMsg_receive(msgHandle, &msg)) != CMSRET_SUCCESS)
         {
            if (ret == CMSRET_DISCONNECTED)
            {
               if (bcmUtl_isShutdownInProgress())
               {
                  /* smd is shutting down, I should quietly exit too */
                  cmsLog_notice("fd to smd is closed, shutdown_in_progress, exit");
                  return 0;
               }
               else
               {
                  cmsLog_error("detected exit of smd, ssk will also exit");
                  /* unexpectedly lost connection to smd, maybe I should
                   * reboot the system here to recover.... */
                  return -1;
               }
            }
            else
            {
               struct timespec sleep_ts={0, 100*NSECS_IN_MSEC};

               /* try to keep running after a 100ms pause */
               cmsLog_error("error during cmsMsg_receive, ret=%d", ret);
               nanosleep(&sleep_ts, NULL);
               continue;
            }
         }

         cmsTms_get(&start_tms1);

         ret = ssk_processReceivedMessage(msg);

         cmsTms_get(&end_tms1);
         deltaMs1 = cmsTms_deltaInMilliSeconds(&end_tms1, &start_tms1);
         if (deltaMs1 >= (2 * MSECS_IN_SEC))
         {
             cmsLog_notice("Long SSK processing time %d ms, type=0x%x",
               deltaMs1, msg->type);
         }

         CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
      }  /* end of if (FD_ISSET(commFd, &readFds)) */

#if defined(DMP_DSLDIAGNOSTICS_1) || defined(DMP_X_BROADCOM_COM_SELT_1)
      if (dslDiagInProgress == TRUE)
      {
         getDslDiagResults(msgHandle);
      }
#endif /* DMP_DSLDIAGNOSTICS_1 */

   }

   return exitCode;
}


CmsRet ssk_init(void)
{
   CmsRet ret;
   CmsMsgHeader *msg=NULL;
   SINT32 sessionPid;


   cmsTms_get(&bootTimestamp);

   /*
    * Detach myself from the terminal so I don't get any control-c/sigint.
    * On the desktop, it is smd's job to catch control-c and exit.
    * When ssk detects that smd has exited, ssk will also exit.
    */
   if ((sessionPid = setsid()) == -1)
   {
      cmsLog_error("Could not detach from terminal");
   }
   else
   {
      cmsLog_debug("detached from terminal");
   }

   signal(SIGPIPE, SIG_IGN);

   if ((ret = cmsMsg_initWithFlags(myEid, 0, &msgHandle)) != CMSRET_SUCCESS)
   {
      cmsLog_error("msg initialization failed, ret=%d", ret);
      return ret;
   }

   if ((ret = cmsTmr_init(&sskTmrHandle)) != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsTmr_init failed, ret=%d", ret);
      cmsMsg_cleanup(&msgHandle);
      return ret;
   }

   sskUtil_setTmrHandle(sskTmrHandle);

#ifdef BRCM_BDK_BUILD
   sskUtil_setMyAppInfo(BDK_COMP_SYSMGMT, "ssk", EID_SSK);
#else
   sskUtil_setMyAppInfo(BDK_COMP_CMS_CLASSIC, "ssk", EID_SSK);
#endif

   /*
    * ssk will get an event message on system boot.
    */
   if ((ret = cmsMsg_receive(msgHandle, &msg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("could not receive initial msg, ret=%d", ret);
      return ret;
   }

   if (msg->type != CMS_MSG_SYSTEM_BOOT)
   {
      cmsLog_error("Unexpected initial msg, got 0x%x", msg->type);
      cmsMem_free(msg);
      return CMSRET_INTERNAL_ERROR;
   }


#if defined(SUPPORT_SAMBA)
   registerInterestInEvent(CMS_MSG_STORAGE_ADD_PHYSICAL_MEDIUM, TRUE, NULL, 0);
   registerInterestInEvent(CMS_MSG_STORAGE_REMOVE_PHYSICAL_MEDIUM, TRUE, NULL, 0);
#endif
   registerInterestInEvent(CMS_MSG_STORAGE_ADD_LOGICAL_VOLUME, TRUE, NULL, 0);
   registerInterestInEvent(CMS_MSG_STORAGE_REMOVE_LOGICAL_VOLUME, TRUE, NULL, 0);

#ifdef BRCM_BDK_BUILD
   {
#ifdef __LP64__
      SINT32 numBits=64;
#else
      SINT32 numBits=32;
#endif
      // BDK initialization of sysmgmt Distributed MDM
      MdmInitConfig mdmConfig;
      memset(&mdmConfig, 0, sizeof(MdmInitConfig));
      mdmConfig.mdmLibName = "libmdm2_sysmgmt.so";
      mdmConfig.remoteMdmLibName = "libmdm2.so";
      mdmConfig.shmSize = MAX_MDM_SHM_SIZE_SYSMGMT;
      mdmConfig.shmAttachAddr = (void *) MDM_SHM_ATTACH_ADDR_SYSMGMT;
      mdmConfig.lockKeyOffset = SYSMGMT_KEY_OFFSET;
      mdmConfig.eid = myEid;
      mdmConfig.mgmtEid = EID_SMD;
      mdmConfig.intfStackEid = EID_SSK;
      mdmConfig.multiCompFirstInstanceId = COMP_SYSMGMT_FIRST_INSTANCE_ID;
      mdmConfig.multiCompLastInstanceId = COMP_SYSMGMT_LAST_INSTANCE_ID;
      mdmConfig.accessBit = 0;
      mdmConfig.useClassicConfigFile = FALSE;
      bcmuLog_knotice("Initializing Distributed MDM (BDK sysmgmt) in %d bit mode\n", numBits);
      ret = cmsMdm_initWithConfig(&mdmConfig, msgHandle, &shmId);
   }
#else
   // CMS Classic MDM initialization
#if defined(SUPPORT_DM_LEGACY98)
   bcmuLog_knotice("Initializing CMS MDM in Legacy98 mode\n");
#elif defined(SUPPORT_DM_HYBRID)
   bcmuLog_knotice("Initializing CMS MDM in Hybrid98+181 mode\n");
#elif defined(SUPPORT_DM_PURE181)
   bcmuLog_knotice("Initializing CMS MDM in Pure181 mode\n");
#elif defined(SUPPORT_DM_DETECT)
   bcmuLog_knotice("Initializing CMS MDM in Data Model Detect mode\n");
#endif

   ret = cmsMdm_initWithAcc(myEid, 0, msgHandle, &shmId);
#endif
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsMdm_init failed, ret=%d", ret);
      cmsMem_free(msg);
      return ret;
   }


#ifdef SUPPORT_DM_DETECT
   printf("CMS MDM initialized in %s mode\n",
           cmsMdm_isDataModelDevice2() ? "Pure181" : "Hybrid98+181");
#endif

   cmsLog_debug("cmsMdm_init successful, shmId=%d", shmId);


   initLoggingFromConfig();

#ifndef BRCM_BDK_BUILD
   // TODO: convert these BDK ifdefs to runtime checks
   // In BDK mode, dsl_ssk will handle dsl netlink messages.  Cannot have two
   // apps open the BcmNetlinkMonitorFd, message only gets sent to one.
   /*
    * Initialize special netlink socket to kernel to receive proprietary
    * link-up, link-down, and link status change events.  We are migrating
    * away from this mechanism, although it is still needed for DSL.
    */
   if ((kernelMonitorFd = initBcmNetlinkMonitorFd()) < 0)
   {
      return ret;
   }
#endif

   /* initialize standard netlink socket to receive link up/down events */
   stdNetlinkMonitorFd = sysUtl_openNetlinkSocket(NETLINK_ROUTE, 0, RTMGRP_LINK);
   if (stdNetlinkMonitorFd < 0)
   {
      return CMSRET_INTERNAL_ERROR;
   }

#ifdef SUPPORT_IPV6
   /*
    * Register interest for the CMS_MSG_DHCP6C_STATE_CHANGED event msg.
    * mwang: this needs to change, dhcpc should send event change directly
    * to ssk, ssk then sends event change to smd for general broadcast.
    */
   cmsLog_debug("registering interest for DHCP6C_STATE_CHANGED event msg");
   registerInterestInEvent(CMS_MSG_DHCP6C_STATE_CHANGED, TRUE, NULL, 0);
#endif

#if defined (DMP_TIME_1) || defined (DMP_DEVICE2_TIME_1)
   /*
    * Register interest for the CMS_MSG_TIME_STATE_CHANGED event msg.
    */
   cmsLog_debug("registering interest for TIME_STATE_CHANGED event msg");
   registerInterestInEvent(CMS_MSG_TIME_STATE_CHANGED, TRUE, NULL, 0);
#endif /* DMP_TIME_1 or DMP_DEVICE2_TIME_1 */

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg);


#ifdef BRCM_VOICE_SUPPORT
   /*
    * Initialize ssk_voice state
    */
   initializeVoice();
#endif

#ifdef DMP_STORAGESERVICE_1
   initStorageService();
#endif

   cmsLog_notice("done, ret=%d", ret);

   return ret;
}


static CmsRet ssk_processReceivedMessage(CmsMsgHeader *msg)
{
   CmsRet ret = CMSRET_SUCCESS;
#ifdef SUPPORT_TR69C
   int notifyTr69c = 0;
#endif 

   switch(msg->type)
   {
      case CMS_MSG_DHCPC_STATE_CHANGED:
         processDhcpcStateChanged(msg);
         break;

#ifdef DMP_DEVICE2_GATEWAYINFO_1
      case CMS_MSG_DHCPC_GATEWAY_INFO:
         processDhcpcGatewayInfo(msg);
         break;
#endif

      case CMS_MSG_DHCPC_REQ_OPTION_REPORT:
         processDhcpcReqOptionReport(msg);
         break;

      case CMS_MSG_DHCPD_HOST_INFO:
         processLanHostInfoMsg(msg);
         break;

      case CMS_MSG_PPPOE_STATE_CHANGED:
         processPppStateChanged(msg);
         break;

      case CMS_MSG_GET_WAN_LINK_STATUS:
         processGetWanLinkStatus(msg);
         break;

      case CMS_MSG_GET_LAN_LINK_STATUS:
         processGetLanLinkStatus(msg);
         break;
      case CMS_MSG_GET_WAN_CONN_STATUS:
         processGetWanConnStatus(msg);
         break;

      case CMS_MSG_SET_LOG_LEVEL:
         cmsLog_setLevel(msg->wordData);
         if ((ret = cmsMsg_sendReply(msgHandle, msg, CMSRET_SUCCESS)) != CMSRET_SUCCESS)
         {
            cmsLog_error("send response for msg 0x%x failed, ret=%d", msg->type, ret);
         }
         break;

      case CMS_MSG_SET_LOG_DESTINATION:
         cmsLog_setDestination(msg->wordData);
         if ((ret = cmsMsg_sendReply(msgHandle, msg, CMSRET_SUCCESS)) != CMSRET_SUCCESS)
         {
            cmsLog_error("send response for msg 0x%x failed, ret=%d", msg->type, ret);
         }
         break;

      case CMS_MSG_DOXTMLOCK:
         cmsLog_error("DEBUG mode: Setting doXtmLock to %d", msg->wordData);
         _doXtmLock = (int) msg->wordData;
         if ((ret = cmsMsg_sendReply(msgHandle, msg, CMSRET_SUCCESS)) != CMSRET_SUCCESS)
         {
            cmsLog_error("send response for msg 0x%x failed, ret=%d", msg->type, ret);
         }
         break;

      case CMS_MSG_TERMINATE:
         cmsLog_notice("got TERMINATE msg (req=%d event=%d) shutdownInProgress=%d",
               msg->flags_request, msg->flags_event,
               bcmUtl_isShutdownInProgress());
         // Newer code will terminate ssk with a TERMINATE event, so only
         // reply if the message is a TERMINATE request.
         if (msg->flags_request)
         {
            (void)cmsMsg_sendReply(msgHandle, msg, CMSRET_SUCCESS);
         }
         keepLooping = FALSE;
         sleep(SSK_SHUTDOWN_SLEEP_SECS);
         exit(0);
         break;

#ifdef DMP_DEVICE2_IPPING_1
      case CMS_MSG_START_PING_DIAG:
         processStartPingDiag_dev2(msgHandle, msg);
         break;

      case CMS_MSG_PING_STATE_CHANGED:
         {
#ifdef SUPPORT_TR69C
            PingDataMsgBody *pingInfo = (PingDataMsgBody *) (msg + 1);
#endif
            // Update MDM with data from ping.
            processPingStateChanged(msg);
#ifdef SUPPORT_TR69C
            if (cmsUtl_strcmp(pingInfo->diagnosticsState, MDMVS_PING_INPROGRESS))
            {
               // ping is finished, let tr69c know in case it requested the
               // diag.  tr69c does not need the msg body, just the msg header.
               msg->dataLength = 0;
               notifyTr69c = 1;
            }
#endif
            break;
         }

      case CMS_MSG_STOP_PING_DIAG:
         processStopPingDiag_dev2();
         break;
#endif

#ifdef DMP_DEVICE2_TRACEROUTE_1
      case CMS_MSG_START_TRACERT_DIAG:
         processStartTracertDiag_dev2(msgHandle, msg);
         break;

      case CMS_MSG_TRACERT_STATE_CHANGED:
         {
#ifdef SUPPORT_TR69C
            TracertDataMsgBody *tracertInfo = (TracertDataMsgBody *)(msg + 1);
#endif
            // Update MDM with data from traceroute.
            processTracertStateChanged_dev2(msg);
#ifdef SUPPORT_TR69C
            // traceroute uses MDMVS_REQUESTED to mean in_progress.
            if (cmsUtl_strcmp(tracertInfo->diagnosticsState, MDMVS_REQUESTED))
            {
               // traceroute is finished, let tr69c know in case it requested
               // the diag.  tr69c does not need the msg body, just the header.
               msg->dataLength = 0;
               notifyTr69c = 1;
            }
#endif
            break;
         }

      case CMS_MSG_STOP_TRACERT_DIAG:
         processStopTracertDiag_dev2();
         break;
#endif

#if defined (DMP_DOWNLOAD_1) || defined (DMP_DEVICE2_DOWNLOAD_1)
      case CMS_MSG_DOWNLOAD_DIAG_COMPLETE:
         processDownloadDiagComplete();
#ifdef SUPPORT_TR69C
         notifyTr69c = 1;
#endif
         break;
#ifdef DMP_DEVICE2_DOWNLOAD_1
      case CMS_MSG_START_DOWNLOAD_DIAG:
         processStartDownloadDiag_dev2(msgHandle, msg);
         break;

      case CMS_MSG_STOP_DOWNLOAD_DIAG:
         processStopDownloadDiag_dev2();
         break;
#endif  /* DMP_DEVICE2_DOWNLOAD_1 */
#endif  /* DOWNLOAD */

#if defined (DMP_UPLOAD_1) || defined (DMP_DEVICE2_UPLOAD_1)
      case CMS_MSG_UPLOAD_DIAG_COMPLETE:
         processUploadDiagComplete();
#ifdef SUPPORT_TR69C
         notifyTr69c = 1;
#endif
         break;
#ifdef DMP_DEVICE2_UPLOAD_1
      case CMS_MSG_START_UPLOAD_DIAG:
         processStartUploadDiag_dev2(msgHandle, msg);
         break;

      case CMS_MSG_STOP_UPLOAD_DIAG:
         processStopUploadDiag_dev2();
         break;
#endif /* DMP_DEVICE2_UPLOAD_1 */
#endif  /* UPLOAD */

#ifdef DMP_DEVICE2_UDPECHO_1
      case CMS_MSG_START_UDPECHO:
         processStartUdpecho_dev2(msg);
         break;

      case CMS_MSG_STOP_UDPECHO:
         processStopUdpecho_dev2();
         break;
#endif  /* DMP_DEVICE2_UDPECHO_1 */

#ifdef DMP_X_BROADCOM_COM_SPDSVC_1
      case CMS_MSG_SPDSVC_DIAG_EVENT:
         cmsLog_error("SPDSVC_DIAG_EVENT should not be sent to ssk, send to websockd");
         break;

      case CMS_MSG_SPDSVC_DIAG_COMPLETE:
         processSpeedServiceComplete();
         break;
#endif  /* DMP_X_BROADCOM_COM_SPDSVC_1 */

#ifdef DMP_DEVICE2_IPLAYERCAPACITYTEST_1
      case CMS_MSG_START_OBUDPST:
         processStartUdpst_dev2(msg);
         break;

      case CMS_MSG_STOP_OBUDPST:
         processStopUdpst_dev2();
         break;

      case CMS_MSG_OBUDPST_DIAG_COMPLETE:
         processUdpstDiagComplete_dev2();
         break;
#endif  /* DMP_DEVICE2_IPLAYERCAPACITYTEST_1 */


#ifdef DMP_X_BROADCOM_COM_CABLEDIAGNOSTICS_1
      case CMS_MSG_ETHCABLE_DIAG_COMPLETE:
         processEthCableDiagComplete_dev2();
#ifdef SUPPORT_TR69C
         notifyTr69c = 1;
#endif
         break;
#endif /* DMP_X_BROADCOM_COM_CABLEDIAGNOSTICS_1 */

      case CMS_MSG_WATCH_WAN_CONNECTION:
         processWatchWanConnectionMsg(msg);
         break;

#ifdef DMP_DEVICE2_QOS_1
      case CMS_MSG_TCP_PURE_ACK_CONFIG_CHANGED:
         // CMS classic and BDK sysmgmt would send msg directly to ssk.
         // intfName follows the header.
         cmsLog_debug("Got TCP PURE ack config changed for %s",
               (char *)(msg+1));

         /*
          * ssk may exceed the lock wait timeout (CMSLCK_MAX_HOLDTIME:5s) while waiting for zone lock 0 here
          * during the process of creating an ETH WAN from WEBUI and httpd is executing RCL with holding zone lock 0.
          * So we configure a longer timeout value (SSK_LOCK_TIMEOUT) to wait for lock release.
          * (See JIRA#45686 for more detail)
          */
         if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
         {
            cmsLog_error("could not get lock, ret=%d", ret);
         }
         else
         { // call rut function to reconfig iptables rules.
            char *intfName = (char *)(msg+1);
            char *fullpath = NULL;
            if (qdmIntf_intfnameToFullPathLocked_dev2(intfName, TRUE, &fullpath) == CMSRET_SUCCESS)
            {
               rutQos_reconfigTcpPureAckRulesLayer2_dev2(fullpath);
               CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);
            }
            cmsLck_releaseLock();
         }
         break;
#endif /* DMP_DEVICE2_QOS_1 */

#ifdef SUPPORT_IPV6
      case CMS_MSG_DHCP6C_STATE_CHANGED:
         processDhcp6cStateChanged(msg);
         break;

      case CMS_MSG_RASTATUS6_INFO:
         processRAStatus6Info(msg);
         break;

#ifdef DMP_DEVICE2_HOSTS_2
      case CMS_MSG_RASTATUS6_HOST6_INFO:
         processLanHostInfoMsg(msg);
         break;
#endif /* DMP_DEVICE2_HOSTS_2 */
#endif

#ifdef DMP_X_BROADCOM_COM_EPON_1
      case CMS_MSG_EPONMAC_BOOT_COMPLETE:
#ifdef BRCM_VOICE_SUPPORT
         processEponMacBootInd();
#endif /* BRCM_VOICE_SUPPORT */
         break;
      case CMS_MSG_EPON_SET_ACS:
         processEponSetAcs(msg);
         break;
      case CMS_MSG_EPON_GET_WAN_CONFIG:
         processEponGetWanConfig(msg);
         break;
      case CMS_MSG_EPON_SET_WAN_CONFIG:
         processEponSetWanConfig(msg);
         break;
#endif /* DMP_X_BROADCOM_COM_EPON_1 */


#ifdef DMP_STORAGESERVICE_1
      case CMS_MSG_STORAGE_ADD_PHYSICAL_MEDIUM:
         processAddPhysicalMediumMsg(msg);
         break;
      case CMS_MSG_STORAGE_REMOVE_PHYSICAL_MEDIUM:
         processRemovePhysicalMediumMsg(msg);
         break;
      case CMS_MSG_STORAGE_ADD_LOGICAL_VOLUME:
         processAddLogicalVolumeMsg(msg);
         break;
      case CMS_MSG_STORAGE_REMOVE_LOGICAL_VOLUME:
         processRemoveLogicalVolumeMsg(msg);
         break;
#endif

#ifdef DMP_DEVICE2_USBHOSTSBASIC_1
      case CMS_MSG_USB_DEVICE_STATE_CHANGE:
         processUsbDeviceStateChange(msg);
         break;
#endif

      case CMS_MSG_GET_DEVICE_INFO:
         processGetDeviceInfo(msg);
         break;

#if defined (DMP_BRIDGING_1) || defined (DMP_DEVICE2_BRIDGE_1)
      case CMS_MSG_DHCPD_DENY_VENDOR_ID:
         processDhcpdDenyVendorId(msg);
         break;
#endif
      case CMS_MSG_REQUEST_FOR_PPP_CHANGE:
         processRequestPppChange(msg);
         break;

#ifdef DMP_DSLDIAGNOSTICS_1
      case CMS_MSG_WATCH_DSL_LOOP_DIAG:
         processWatchDslLoopDiag(msg);
         break;
#endif
#ifdef DMP_X_BROADCOM_COM_SELT_1
      case CMS_MSG_WATCH_DSL_SELT_DIAG:
         processWatchDslSeltDiag(msg);
         break;
#endif

#if defined (DMP_TIME_1) || defined (DMP_DEVICE2_TIME_1)
      case CMS_MSG_TIME_STATE_CHANGED:
         processTimeStateChanged(msg->wordData);
         break;
#endif

      case CMS_MSG_VENDOR_CONFIG_UPDATE:
         processVendorConfigUpdate(msg);
         break;

#ifdef SUPPORT_DEBUG_TOOLS
      case CMS_MSG_MEM_DUMP_STATS:
         cmsMem_dumpMemStats();
         break;
#endif

#ifdef CMS_MEM_LEAK_TRACING
      case CMS_MSG_MEM_DUMP_TRACEALL:
         cmsMem_dumpTraceAll();
         break;

      case CMS_MSG_MEM_DUMP_TRACE50:
         cmsMem_dumpTrace50();
         break;

      case CMS_MSG_MEM_DUMP_TRACECLONES:
         cmsMem_dumpTraceClones();
         break;
#endif

#ifdef DMP_X_BROADCOM_COM_GPONWAN_1
      case CMS_MSG_OMCI_GPON_WAN_SERVICE_STATUS_CHANGE:
         processGponWanServiceStatusChange(msg);
         break;
#endif /* DMP_X_BROADCOM_COM_GPONWAN_1 */

#ifdef DMP_X_BROADCOM_COM_EPONWAN_1
      case CMS_MSG_EPON_LINK_STATUS_CHANGED:
         processEponWanLinkChange(msg);
         break;
#endif /* DMP_X_BROADCOM_COM_EPONWAN_1 */

#if defined (DMP_X_BROADCOM_COM_GPONWAN_1) || defined (DMP_X_BROADCOM_COM_EPONWAN_1) || defined (DMP_DEVICE2_OPTICAL_1)
      case CMS_MSG_WAN_PORT_SET_OPSTATE:
         processWanPortSetOpstate(msg);
         break;
#endif /* (DMP_X_BROADCOM_COM_GPONWAN_1) || (DMP_X_BROADCOM_COM_EPONWAN_1) || || defined (DMP_DEVICE2_OPTICAL_1) */

      case CMS_MSG_MDM_INIT_DONE:
         // When we get this msg, all the intfStack msgs have been processed.
         if (!initLinkCheckDone)
         {
            UINT32 wordData = 0;

            // Now we can processEthEvents.
            delayProcessEthMsg = FALSE;
            processDelayedEthMsg_dev2();

            wordData = getSmdLogSettingsFromConfig();
            processMdmInitDone(msgHandle, EID_SSK, EID_SMD, wordData);

#if defined(DMP_DEVICE2_LOCALAGENT_1) && defined(DMP_DNS_SD_1)
            subscribeMtpMdnsChanged();
#endif

            initLinkCheckDone = TRUE;
         }
         break;

      case CMS_MSG_ETHERNET_STATE_CHANGE:
         processEthMsg_dev2(msg);

         // This is a request/response msg, so send reply
         if ((ret = cmsMsg_sendReply(msgHandle, msg, CMSRET_SUCCESS)) != CMSRET_SUCCESS)
         {
            cmsLog_error("send response for msg 0x%x failed, ret=%d", msg->type, ret);
         }
         break;

#ifdef DMP_DEVICE2_BASELINE_1
      case CMS_MSG_INTFSTACK_LOWERLAYERS_CHANGED:
         processIntfStackLowerLayersChangedMsg(msgHandle, msg);
         break;

      case CMS_MSG_INTFSTACK_OBJECT_DELETED:
         processIntfStackObjectDeletedMsg(msgHandle, msg);
         break;

      case CMS_MSG_INTFSTACK_ALIAS_CHANGED:
         processIntfStackAliasChangedMsg(msg);
         break;

      case CMS_MSG_INTFSTACK_PROPAGATE_STATUS:
         processIntfStackPropagateMsg(msgHandle, msg);
         break;

      case CMS_MSG_INTFSTACK_PROPAGATE_STATUS_EX:
         processIntfStackPropagateMsgEx(msgHandle, msg);
         break;

      case CMS_MSG_INTFSTACK_STATIC_ADDRESS_CONFIG:
         processIntfStackStaticAddressConfigdMsg(msgHandle, msg);
         break;
#endif /* DMP_DEVICE2_BASELINE_1 */

#if defined(DMP_PERIODICSTATSADV_1) || defined(DMP_DEVICE2_PERIODICSTATSADV_1)
      case CMS_MSG_PERIODICSTAT_STATUS_CHANGE:
         processSampleSetStatusChanged(msg);
         break;
#endif

#if defined(BUILD_BRCM_UNFWLCFG) && defined (DMP_DEVICE2_WIFIACCESSPOINT_1)
      case CMS_MSG_WIFI_UPDATE_ASSOCIATEDDEVICE:
         processUpdateHostDevice_dev2(msg);
         break;
#endif

      case CMS_MSG_MCPD_RELOAD:
         processReloadMcpd(msg);
         break;

      case CMS_MSG_NOTIFY_EVENT:
         processNotifyEventMsg(msg);
         break;

      case CMS_MSG_GET_EVENT_STATUS:
         processGetEventStatusMsg(msg);
         break;

      case CMS_MSG_GET_CONFIG_FILE:
         processGetConfigFile(msg);
         break;

      case CMS_MSG_VALIDATE_CONFIG_FILE:
         if (msg->flags_request)
         {
            processValidateConfigFile(msg);
         }
         else
         {
            cmsLog_error("dropping msg 0x%x src=0x%" PRIx64 " dst=0x%" PRIx64 " flags=%d/%d/%d wordData=%d len=%d",
                         msg->type, msg->src, msg->dst,
                         msg->flags_request, msg->flags_response,
                         msg->flags_event,
                         msg->wordData, msg->dataLength);
         }
         break;
         
      case CMS_MSG_WRITE_CONFIG_FILE:
         if (msg->flags_request)
         {
            processWriteConfigFile(msg);
         }
         else
         {
            cmsLog_error("dropping msg 0x%x src=0x%" PRIx64 " dst=0x%" PRIx64 " flags=%d/%d/%d wordData=%d len=%d",
                         msg->type, msg->src, msg->dst,
                         msg->flags_request, msg->flags_response,
                         msg->flags_event,
                         msg->wordData, msg->dataLength);
         }
         break;

      default:
         cmsLog_error("cannot handle msg type 0x%x from 0x%" PRIx64 " (flags=0x%x)",
               msg->type, msg->src, msg->flags.all);
         break;
   }

#ifdef SUPPORT_TR69C
   if (notifyTr69c)
   {
      msg->src = EID_SSK;
      msg->dst = EID_TR69C;
      if (cmsMsg_send(msgHandle, msg) != CMSRET_SUCCESS) 
      { 
         cmsLog_error("ssk_main : cmsMsg_send failed."); 
      } 
   }
#endif

   return ret;
}



static void initLoggingFromConfig()
{
   SskCfgObject *obj;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;

   if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("failed to get lock, ret=%d", ret);
      cmsLck_dumpInfo();
      return;
   }

   if ((ret = cmsObj_get(MDMOID_SSK_CFG, &iidStack, 0, (void **) &obj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("get of SSK_CFG object failed, ret=%d", ret);
   }
   else
   {
      if (useConfiguredLogLevel)
      {
         cmsLog_setLevel(cmsUtl_logLevelStringToEnum(obj->loggingLevel));
      }

      cmsLog_setDestination(cmsUtl_logDestinationStringToEnum(obj->loggingDestination));

      cmsObj_free((void **) &obj);
   }

   cmsLck_releaseLock();
}


/** Get the SMD log settings from the MDM so that it can be sent to smd.
 *
 * We do this so smd does not have to acquire the CMS lock to get its log
 * settings.  Smd should avoid getting the CMS lock to avoid deadlock
 * situations.
 */
UINT32 getSmdLogSettingsFromConfig()
{
   SmdCfgObject *obj;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;
   UINT32 logSettings=0;

   if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("failed to get lock, ret=%d", ret);
      cmsLck_dumpInfo();
      return logSettings;
   }

   if ((ret = cmsObj_get(MDMOID_SMD_CFG, &iidStack, 0, (void **) &obj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("get of SMD_CFG object failed, ret=%d", ret);
   }
   else
   {
      UINT32 level;
      UINT32 dest;

      level = cmsUtl_logLevelStringToEnum(obj->loggingLevel);
      dest = cmsUtl_logDestinationStringToEnum(obj->loggingDestination);
      logSettings = (dest & 0xffff) << 16;
      logSettings |= (level & 0xffff);

      cmsObj_free((void **) &obj);
   }

   cmsLck_releaseLock();

   return logSettings;
}


static void registerInterestInEvent(CmsMsgType msgType, UBOOL8 positive, void *msgData, UINT32 msgDataLen)
{
   CmsMsgHeader *msg = NULL;
   char *data = NULL;
   void *msgBuf = NULL;
   CmsRet ret;

   if (msgData != NULL && msgDataLen != 0)
   {
      /* for msg with user data */
      if (msgDataLen > CMS_EVENT_INTEREST_MATCH_DATA_MAX_LENGTH)
      {
         cmsLog_error("%s_EVENT_INTEREST for 0x%x invalid dataLen %u",
                      (positive) ? "REGISTER" : "UNREGISTER", msgType,
                      msgDataLen);
         // should also check for NULL termination, but smd checks it before processing.
         return;
      }
      msgBuf = cmsMem_alloc(sizeof(CmsMsgHeader) + msgDataLen, ALLOC_ZEROIZE);
   }
   else
   {
      msgBuf = cmsMem_alloc(sizeof(CmsMsgHeader), ALLOC_ZEROIZE);
   }

   msg = (CmsMsgHeader *)msgBuf;

   /* fill in the msg header */
   msg->type = (positive) ? CMS_MSG_REGISTER_EVENT_INTEREST : CMS_MSG_UNREGISTER_EVENT_INTEREST;
   msg->src = myEid;
   msg->dst = EID_SMD;
   msg->flags_request = 1;
   msg->wordData = msgType;

   if (msgData != NULL && msgDataLen != 0)
   {
      data = (char *) (msg + 1);
      msg->dataLength = msgDataLen;
      (void)memcpy_s(data, msgDataLen, (char *)msgData, msgDataLen);
   }

   /* coverity[tainted_data] Coverity is worried about dataLength, but it is either 0 or sanity checked */
   ret = cmsMsg_sendAndGetReply(msgHandle, msg);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("%s_EVENT_INTEREST for 0x%x failed, ret=%d", (positive) ? "REGISTER" : "UNREGISTER", msgType, ret);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msgBuf);

   return;
}


/** Just a little wrapper function to make the callback and data model
  * ifdefs work correctly.
 */
void updateLinkStatusWrapper(const char *intfName)
{
   updateLinkStatus(intfName);
}

#ifdef SUPPORT_DSL
void processXdslCfgSaveMessageWrapper(unsigned int msgId)
{
   processXdslCfgSaveMessage(msgId);
}

void xdslDriverCallbackWrapper(unsigned char lineId)
{
   xdslCtl_CallBackDrv(lineId);
}
#endif

#ifdef DMP_BASELINE_1
void updateLinkStatus_igd(const char *intfName)
{
   UBOOL8 found;
   UBOOL8 gotLock=FALSE;
   CmsRet ret;

   cmsLog_debug("Entered: intfName=%s", intfName);

   /*
    * Very bad if we lose a link status change event.  Keep looping until
    * we get the lock.
    */
   while (!gotLock)
   {
      ret = cmsLck_acquireAllZoneLocksWithBackoff(0, SSK_LOCK_TIMEOUT);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("could not get lock, ret=%d, sleep 1 and try again...", ret);
         cmsLck_dumpInfo();         
         sleep(1);
      }
      else
      {
         gotLock = TRUE;
      }
   }
   // Link status changes can take longer to process.
   cmsLck_setHoldTimeWarnThresh(SSK_LINK_LOCK_WARNTHRESH);

   /* Check WAN side interfaces */
   found = checkWanLinkStatusLocked_igd(intfName);
   if (!found)
   {
      /* Check LAN side interfaces */
      checkLanLinkStatusLocked_igd(intfName);
   }

   cmsLck_releaseAllZoneLocks();
   return;
}
#endif  /* DMP_BASELINE_1 */

void processPingStateChanged_igd(CmsMsgHeader *msg)
{
   PingDataMsgBody *pingInfo = (PingDataMsgBody *) (msg + 1);
   IPPingDiagObject *ipPingObj= NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;

   cmsLog_debug("dataLength=%d state=%s",msg->dataLength, pingInfo->diagnosticsState);
   if (pingInfo->interface[0] != '\0')
   {
      cmsLog_debug("interface %s",pingInfo->interface);
   }
   if (pingInfo->host[0] != '\0')
   {
      cmsLog_debug("host %s",pingInfo->host);
   }
   cmsLog_debug("success %d, fail %d, avg/min/max %d/%d/%d requestId %d",pingInfo->successCount,
                pingInfo->failureCount,pingInfo->averageResponseTime,pingInfo->minimumResponseTime,
                pingInfo->maximumResponseTime,(int)pingInfo->requesterId);


   if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get lock, ret=%d", ret);
      cmsLck_dumpInfo();
      return;
   }

   cmsLog_debug("calling cmsObjGet");

   if ((ret = cmsObj_get(MDMOID_IP_PING_DIAG, &iidStack, 0, (void **) &ipPingObj)) == CMSRET_SUCCESS)
   {
      cmsLog_debug("cmsObj_get, MDMOID_IP_PING_DIAG success");

      CMSMEM_FREE_BUF_AND_NULL_PTR(ipPingObj->diagnosticsState);
      CMSMEM_FREE_BUF_AND_NULL_PTR(ipPingObj->host);
      ipPingObj->diagnosticsState = cmsMem_strdup(pingInfo->diagnosticsState);
      ipPingObj->host = cmsMem_strdup(pingInfo->host);
      ipPingObj->successCount = pingInfo->successCount;
      ipPingObj->failureCount = pingInfo->failureCount;
      ipPingObj->averageResponseTime = pingInfo->averageResponseTime;
      ipPingObj->maximumResponseTime = pingInfo->maximumResponseTime;
      ipPingObj->minimumResponseTime = pingInfo->minimumResponseTime;

      if ((ret = cmsObj_set(ipPingObj, &iidStack)) != CMSRET_SUCCESS)
      {
         cmsLog_error("set of ipPingObj failed, ret=%d", ret);
      }
      else
      {
         cmsLog_debug("set ipPingObj OK, successCount %d, failCount %d",
                      ipPingObj->successCount,ipPingObj->failureCount);
      }

      cmsObj_free((void **) &ipPingObj);
   }
   else
   {
      cmsLog_debug("cmsObj_get, MDMOID_IP_PING_DIAG ret %d",ret);
   }

   cmsLck_releaseLock();

   return;
}


void processDownloadDiagComplete_igd()
{
   DlDiagObject *downloadObj= NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;

   // use auto-locking
   // Doing a get will trigger the STL handler function to read the results
   // file and update the object.
   if ((ret = cmsObj_get(MDMOID_DL_DIAG, &iidStack, 0,
                         (void **) &downloadObj)) == CMSRET_SUCCESS)
   {
      cmsLog_notice("status=%s", downloadObj->diagnosticsState);
      cmsObj_free((void **) &downloadObj);
   }

   return;
}

void processUploadDiagComplete_igd()
{
   UlDiagObject *uploadObj= NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;

   // use auto-locking
   // Doing a get will trigger the STL handler function to read the results
   // file and update the object.
   if ((ret = cmsObj_get(MDMOID_UL_DIAG, &iidStack, 0,
                         (void **) &uploadObj)) == CMSRET_SUCCESS)
   {
      cmsLog_notice("status=%s", uploadObj->diagnosticsState);
      cmsObj_free((void **) &uploadObj);
   }

   return;
}

/* For period task you need to handle in ssk, please put it into
 * this routine
 */
void processPeriodicTask()
{
   CmsRet ret;

   if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("failed to get lock, ret=%d", ret);
      cmsLck_dumpInfo();
      return;
   }

#ifdef DMP_X_BROADCOM_COM_AUTODETECTION_1
   isAutoDetectionEnabled = dalAutoDetect_isAutoDetectEnabled();
   if (isAutoDetectionEnabled)
   {
      processAutoDetectTask(msgHandle);
   }
#endif

   /*
    * The reason we call cmsObj_get on the DEVICE_INFO object is to
    * is force the stl_igdDeviceInfoObject() to update the upTime field
    * in the DeviceInfo object in the MDM.
    * If ssk does not periodically call cmsObj_get on this object,
    * then the field would never be updated and when a user types
    * dumpMdm, the uptime will be a very old one.  If this feature
    * is not important to your product, you can simply delete this
    * call to cmsObj_get.
    * A getParameterValues from tr69c will always trigger an update
    * to the upTime field and return the latest value.
    */
   sskPeriodic_updateUptime();

   /*update lease Times of portmapping entries */
   sskPeriodic_expirePortMappings();

   cmsLck_releaseLock();
}


void processGetDeviceInfo(CmsMsgHeader *msg)
{
   char buf[sizeof(CmsMsgHeader) + sizeof(GetDeviceInfoMsgBody)]={0};
   CmsMsgHeader *replyMsg=(CmsMsgHeader *) buf;
   GetDeviceInfoMsgBody *body = (GetDeviceInfoMsgBody*) (replyMsg+1);
   CmsRet ret;

   replyMsg->type = msg->type;
   replyMsg->src = EID_SSK;
   replyMsg->dst = msg->src;
   replyMsg->flags_request = 0;
   replyMsg->flags_response = 1;
   replyMsg->dataLength = sizeof(GetDeviceInfoMsgBody);

   if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get lock, ret=%d", ret);
      cmsLck_dumpInfo();
      return;
   }

   qdmSystem_getDeviceInfoLocked(body->oui,body->serialNum,body->productClass);
   cmsLck_releaseLock();

   if ((ret = cmsMsg_send(msgHandle, replyMsg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("sending msg to 0x%" PRIx64 " failed, ret=%d", msg->dst, ret);
   }
   else
   {
      cmsLog_debug("sending msg to 0x%" PRIx64 " done, ret=%d", msg->dst, ret);
   }
} /* processGetDeviceInfo */

static int ethMsgParse(CmsMsgHeader *msg, UBOOL8 *isPlug, char **intfName)
{
   char *data = (char *)(msg+1);

   if ((msg->flags_request == 0) || (msg->dataLength < 7))
   {
      cmsLog_error("Bad Eth msg, req=%d dataLength=%d, ignored.",
                   msg->flags_request, msg->dataLength);
      return -1;
   }

   cmsLog_notice("Entered: msg req=%d dataLen=%d msg=%s",
                 msg->flags_request, msg->dataLength, (char *)(msg+1));

   if (!strncmp(data, "PLUG", 4))
   {
      *isPlug = TRUE;
      *intfName = data+5;
   }
   else if (!strncmp(data, "UNPLUG", 6))
   {
      *isPlug = FALSE;
      *intfName = data+7;
   }
   else
   {
      cmsLog_error("Unrecognized cmd %s, ignored.", data);
      return -1;
   }

   return 0;
}


#ifdef DMP_DEVICE2_BASELINE_1

// Find and return the first bridge object in the MDM, it should be the default br0.
static CmsRet findDefaultBridgeObj(InstanceIdStack *iidStack)
{
   Dev2BridgeObject *bridgeObj=NULL;
   CmsRet ret;

   ret = cmsObj_getNextFlags(MDMOID_DEV2_BRIDGE, iidStack,
                             OGF_NO_VALUE_UPDATE, (void **) &bridgeObj);
   if (ret == CMSRET_SUCCESS)
   {
      cmsLog_notice("Returing %s as default bridge", bridgeObj->X_BROADCOM_COM_IfName);
      cmsObj_free((void **)&bridgeObj);
   }
   else
   {
      // This should be impossible.
      cmsLog_error("No bridge object found!");
   }

   return ret;
}

static CmsRet findEthObj(const char *intfName, InstanceIdStack *iidStack, int is_usb)
{
   UBOOL8 found = FALSE;
   Dev2EthernetInterfaceObject *ethIntfObj=NULL;

   while (!found &&
          (CMSRET_SUCCESS == cmsObj_getNextFlags(MDMOID_DEV2_ETHERNET_INTERFACE,
                                                 iidStack, OGF_NO_VALUE_UPDATE,
                                                 (void **) &ethIntfObj)))
   {
      if (!cmsUtl_strcmp(intfName, ethIntfObj->name))
      {
         found = TRUE;
      }
      cmsObj_free((void **) &ethIntfObj);
   }

   cmsLog_notice("Exit: intfName=%s found=%d", intfName, found);
   return (found ? CMSRET_SUCCESS : CMSRET_NO_MORE_INSTANCES);
}

static CmsRet addUsbEthObj_dev2(const char *intfName, MdmPathDescriptor *pathDesc)
{
   Dev2EthernetInterfaceObject *ethIntfObj=NULL;
   CmsRet ret;

   cmsLog_notice("Entered:intfName=%s", intfName);

   /* create the Ethernet.Interface object */
   pathDesc->oid = MDMOID_DEV2_ETHERNET_INTERFACE;
   if ((ret = cmsObj_addInstance(pathDesc->oid, &(pathDesc->iidStack))) != CMSRET_SUCCESS)
   {
      cmsLog_error("addObjectInstance for DEV2_ETHERNET_INTERFACE failed, ret=%d", ret);
      return ret;
   }

   if ((ret = cmsObj_get(pathDesc->oid, &pathDesc->iidStack, OGF_NO_VALUE_UPDATE, (void **) &ethIntfObj)) != CMSRET_SUCCESS)
   {
      cmsLog_error("failed to get ethIntfObj object, ret=%d", ret);
      return ret;
   }

   /* set the params in the newly created object */
   ethIntfObj->enable = TRUE;
   ethIntfObj->X_BROADCOM_COM_Removable = TRUE;
   CMSMEM_REPLACE_STRING(ethIntfObj->name, intfName);
   CMSMEM_REPLACE_STRING(ethIntfObj->status, MDMVS_UNKNOWN);

   ret = cmsObj_set(ethIntfObj, &pathDesc->iidStack);
   cmsObj_free((void **)&ethIntfObj);

   cmsLog_debug("Exit: ret=%d", ret);
   return ret;
}

// in mdm2_init.c
extern CmsRet mdmInit_addBridgePortObject_dev2(const MdmPathDescriptor *brPathDesc,
                                        const char *ifname,
                                        UBOOL8 isManagementPort,
                                        const char *lowerLayers,
                                        MdmPathDescriptor *pathDesc);
// in ssk2_linkstatus.c
extern void checkEthLinkStatusLocked_dev2(const char *intfName);


extern
CmsRet mdm_addLanEthernetInterfaceObject_dev2(const char *ifNameBuf, const MdmPathDescriptor *brPathDesc, int is_removable);

UBOOL8 rutBridge_enable_port(const char *brPortName);
static void createEth_dev2(char *intfName)
{
   MdmPathDescriptor brPathDesc = EMPTY_PATH_DESCRIPTOR;

   brPathDesc.oid = MDMOID_DEV2_BRIDGE;
   findDefaultBridgeObj(&(brPathDesc.iidStack));

   /* This creates a bridge port object, but since it uses mdm* api, it does not
    * call rcl that adds the port to the bridge, so we'll do it afterwards */
   mdm_addLanEthernetInterfaceObject_dev2(intfName, &brPathDesc, 1);
   rutBridge_enable_port(intfName);
}

static void createEthUsb_dev2(char *intfName)
{
   char *ethIntfFullPath = NULL;
   MdmPathDescriptor portPathDesc = EMPTY_PATH_DESCRIPTOR;  // not used
   MdmPathDescriptor brPathDesc = EMPTY_PATH_DESCRIPTOR;
   MdmPathDescriptor ethIntfPathDesc = EMPTY_PATH_DESCRIPTOR;

   ethIntfPathDesc.oid = MDMOID_DEV2_ETHERNET_INTERFACE;
   memset(&(ethIntfPathDesc.iidStack), 0, sizeof(ethIntfPathDesc.iidStack));
   addUsbEthObj_dev2(intfName, &ethIntfPathDesc);

   // make lowerLayerPath to ethIntf obj.
   cmsMdm_pathDescriptorToFullPathNoEndDot(&ethIntfPathDesc, &ethIntfFullPath);

   brPathDesc.oid = MDMOID_DEV2_BRIDGE;
   findDefaultBridgeObj(&(brPathDesc.iidStack));

   mdmInit_addBridgePortObject_dev2(&brPathDesc, intfName, FALSE,
           ethIntfFullPath, &portPathDesc);

   CMSMEM_FREE_BUF_AND_NULL_PTR(ethIntfFullPath);
}

UBOOL8 rutBridge_enable_port(const char *brPortName)
{
   InstanceIdStack brIidStack = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack brPortIidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2BridgeObject *brObj=NULL;
   Dev2BridgePortObject *brPortObj=NULL;
   UBOOL8 found = FALSE;

   /* Check if the bridge port already exists in the bridge. */
   /* Loop thru all the bridge non-management ports to find all vlan interface
    * index that are in used.
    */
   while (!found &&
          cmsObj_getNextFlags(MDMOID_DEV2_BRIDGE,
                              &brIidStack,
                              OGF_NO_VALUE_UPDATE,
                              (void **)&brObj) == CMSRET_SUCCESS)
   {
      INIT_INSTANCE_ID_STACK(&brPortIidStack);
      while (!found &&
             cmsObj_getNextInSubTreeFlags(MDMOID_DEV2_BRIDGE_PORT,
                                          &brIidStack,
                                          &brPortIidStack,
                                          OGF_NO_VALUE_UPDATE,
                                          (void **)&brPortObj) == CMSRET_SUCCESS)
      {
         if (!cmsUtl_strcmp(brPortObj->name, brPortName))
         {
            found = TRUE;
            if (brPortObj->enable)
            {
               brPortObj->enable = FALSE;
               cmsObj_set(brPortObj, &brPortIidStack);
               brPortObj->enable = TRUE;
               cmsObj_set(brPortObj, &brPortIidStack);
            }
         }
         cmsObj_free((void **) &brPortObj);
      }
      cmsObj_free((void **) &brObj);
   }

   return found;
}

static CmsRet hasOpticalInterface(const char *ifName)
{
    if (rutOptical_getIntfByIfName(ifName, NULL, NULL) == FALSE)
        return 0;

    return 1;
}

static void handleEthPlug(CmsMsgHeader *msg)
{
   CmsRet ret = CMSRET_SUCCESS;
   MdmPathDescriptor ethIntfPathDesc = EMPTY_PATH_DESCRIPTOR;
   UBOOL8 isPlug = FALSE;
   char *intfName = NULL;
   int is_usb, is_bcmenet;

   if (ethMsgParse(msg, &isPlug, &intfName))
       return;

   is_usb = sysUtl_isInterfaceUsbNet(intfName);
   is_bcmenet = bcm_enet_drive_isBcmInterface(intfName);
   if (!is_usb && !is_bcmenet)
       return;

   // check if we already added this removable device to MDM.
   ethIntfPathDesc.oid = MDMOID_DEV2_ETHERNET_INTERFACE;
   ret = findEthObj(intfName, &(ethIntfPathDesc.iidStack), is_usb);
   if (ret != CMSRET_SUCCESS)
   {
       cmsLog_notice("not found %s", intfName);
      // This Eth not found in MDM.  Add it and attach to default bridge.
      if (is_usb)
          createEthUsb_dev2(intfName);
      else
          createEth_dev2(intfName);

      cmsMgm_saveConfigToFlash();
   }
   else
   {
       cmsLog_notice("found %s", intfName);
      // The Eth is already in the MDM, but when it is plugged in, we still
      // need to do a set to cause the MDM to do ifconfig up.
      // (brctl add to bridge is done when link is UP).
      if (isPlug)
      {
         Dev2EthernetInterfaceObject *ethIntfObj=NULL;
         if ((ret = cmsObj_get(ethIntfPathDesc.oid, &ethIntfPathDesc.iidStack,
                 OGF_NO_VALUE_UPDATE, (void **) &ethIntfObj)) != CMSRET_SUCCESS)
         {
            cmsLog_error("failed to get ethIntfObj object, ret=%d", ret);
            return;
         }

         if (!ethIntfObj->X_BROADCOM_COM_Removable)
         {
             cmsLog_debug("Inconsistency detected: eth %s is found in MDM, but not removable!", intfName);
             if (!is_usb && !hasOpticalInterface(intfName))
             {
                 cmsObj_free((void **)&ethIntfObj);
                 return;
             }

             cmsLog_debug("Adding X_BROADCOM_COM_Removable");
             ethIntfObj->X_BROADCOM_COM_Removable = TRUE;
         }

         cmsLog_notice("do set on %s to trigger action", intfName);
         cmsObj_set(ethIntfObj, &ethIntfPathDesc.iidStack);

         /* USB dynamic ports and ethernet ports are bridging will be handled by
          * checkEthLinkStatusLocked_dev2 below */
         if (!is_usb && !ethIntfObj->upstream)
         {
             rutBridge_enable_port(intfName);
             cmsObj_free((void **)&ethIntfObj);
             return;
         }

         cmsObj_free((void **)&ethIntfObj);
      }
   }

   // check status and propagate
   checkEthLinkStatusLocked_dev2(intfName);
   cmsLog_notice("Exit");
}
#else
#include <rut_lan.h>
#include <rut_pmap.h>
extern UBOOL8 rutEth_getEthIntfByIfName(char *ifName, InstanceIdStack *iidStack, WanEthIntfObject **ethIntfCfg);

static void findObj(char *ifName, LanEthIntfObject **lanEthObj, WanEthIntfObject **wanEthObj,
        InstanceIdStack *iidStackl, InstanceIdStack *iidStackw __attribute__((unused)))
{
    *lanEthObj = NULL;
    *wanEthObj = NULL;

    rutLan_getEthInterface(ifName, iidStackl, lanEthObj);
#ifdef DMP_ETHERNETWAN_1
    rutEth_getEthIntfByIfName(ifName, iidStackw, wanEthObj);
#endif
}

#include "rut_util.h"

static int findAndEnableObj(char *intfName, int isPlug)
{
   CmsRet ret = CMSRET_SUCCESS;
   LanEthIntfObject *lanEthObj;
   WanEthIntfObject *wanEthObj;
   InstanceIdStack iidStackl = EMPTY_INSTANCE_ID_STACK;
   InstanceIdStack iidStackw = EMPTY_INSTANCE_ID_STACK;

   findObj(intfName, &lanEthObj, &wanEthObj, &iidStackl, &iidStackw);
   if (!lanEthObj && !wanEthObj)
       return CMSRET_OBJECT_NOT_FOUND;

   cmsLog_debug("Found existing %s %p %p %d", intfName, lanEthObj, wanEthObj, isPlug);

   if (!isPlug)
   {
       ret = CMSRET_SUCCESS;
       goto Exit;
   }

   if (lanEthObj)
   {
       if (!lanEthObj->X_BROADCOM_COM_Removable)
       {
           cmsLog_debug("Inconsistency detected: eth %s is found in MDM, but not removable!", intfName);
           goto Exit;
       }

       if (lanEthObj->enable)
       {
           /* Create a vlan interface, then enable interface so it's added to bridge */
           rutLan_enableInterface(intfName);
           lanEthObj->enable = FALSE;
           ret = cmsObj_set(lanEthObj, &iidStackl);
           if (ret != CMSRET_SUCCESS)
           {
               cmsLog_error("Failed to disable LanEthIntfObject, ret = %d", ret);
               goto Exit;
           }
           rutLan_enableInterface(intfName);
           lanEthObj->enable = TRUE;
           ret = cmsObj_set(lanEthObj, &iidStackl);
           if (ret != CMSRET_SUCCESS)
           {
               cmsLog_error("Failed to enable LanEthIntfObject, ret = %d", ret);
               goto Exit;
           }
       }
   }
   else if (wanEthObj)
   {
       if (!wanEthObj->X_BROADCOM_COM_Removable)
       {
           cmsLog_debug("Inconsistency detected: eth %s is found in MDM, but not removable!", intfName);
           goto Exit;
       }

       if (wanEthObj->enable)
       {
           /* This is just so interface is up; then if a service exists, it will
            * create vlan and added to bridge */
           rutLan_enableInterface(intfName);
       }
   }

Exit:
   cmsObj_free((void **) &lanEthObj);
   cmsObj_free((void **) &wanEthObj);

   return ret;
}

static void handleEthPlug(CmsMsgHeader *msg)
{
   CmsRet ret = CMSRET_SUCCESS;
   UBOOL8 isPlug = FALSE;
   char *intfName = NULL;
   int is_bcmenet;
   LanEthIntfObject *lanEthObj;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
#ifdef DMP_BRIDGING_1
   UINT32 bridgeRef = 0;
#endif

   if (ethMsgParse(msg, &isPlug, &intfName))
       return;

   is_bcmenet = bcm_enet_drive_isBcmInterface(intfName);
   if (!is_bcmenet)
       return;

   if ((ret = findAndEnableObj(intfName, isPlug)) != CMSRET_OBJECT_NOT_FOUND)
       return;

   if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
       cmsLog_error("cmsLck_acquireLockWithTimeout() failed. ret=%d\n", ret);
       return;
   }

   cmsLog_debug("Create interface: %s", intfName);
   if ((ret = rutLan_addEthInterfaceRemovable(intfName)) != CMSRET_SUCCESS)
   {
       cmsLog_error("Failed to add new LAN eth interface, ret=%d", ret);
       return;
   }

   INIT_INSTANCE_ID_STACK(&iidStack);
   rutLan_getEthInterface(intfName, &iidStack, &lanEthObj);
   ret = cmsObj_set(lanEthObj, &iidStack);

   cmsObj_free((void **) &lanEthObj);

   if (ret != CMSRET_SUCCESS)
   {
       cmsLog_error("Failed to set LanEthIntfObject, ret = %d", ret);
       return;
   }

#ifdef DMP_BRIDGING_1
   /*
    * Now that the interface is back on the LAN side, add it as an
    * available interface.  Also add corresponding filter entry.
    */
   rutPMap_addAvailableInterface(intfName, 0);
   rutPMap_addFilter(intfName, 0, bridgeRef);
#endif /* DMP_BRIDGING_1 */

   cmsMgm_saveConfigToFlash();  // always save the config so we have consistent behavior

   cmsLck_releaseLock();
}
#endif  /* DMP_DEVICE2_BASELINE_1 */

static void processDelayedEthMsg_dev2()
{
   CmsMsgHeader *msg;
   int count=0;

   cmsLog_notice("Entered:");

   while ((msg = delayedEthMsgHead) != NULL)
   {
      delayedEthMsgHead = (CmsMsgHeader *)msg->next;
      msg->next = 0;
      count++;
      cmsLog_notice("Delayed msg %d", count);
      processEthMsg_dev2(msg);
      CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
   }

   cmsLog_notice("Exit");
   return;
}

static void processEthMsg_dev2(CmsMsgHeader *msg)
{
   if (delayProcessEthMsg)
   {
      int count=1;
      // ssk not ready yet, make a copy of msg, put at tail of list
      CmsMsgHeader *dupMsg = cmsMsg_duplicate(msg);

      dupMsg->next = 0;
      if (delayedEthMsgHead == NULL)
      {
         delayedEthMsgHead = dupMsg;
      }
      else
      {
         CmsMsgHeader *m = delayedEthMsgHead;
         count++;
         while (m->next != 0)
         {
            m = (CmsMsgHeader *)m->next;
            count++;
         }
         m->next = (UINT64)dupMsg;
      }
      cmsLog_notice("ssk not ready, queue and return (count=%d)", count);
      return;
   }

   handleEthPlug(msg);
}

void processReloadMcpd(CmsMsgHeader *msg __attribute__((unused)))
{
    InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
    /* For both IgmpCfgObject and MldCfgObject. */
    IgmpCfgObject *mcastObjP = NULL;
    UINT32 mcastOid = 0;
    CmsRet ret;

    cmsLog_notice("Entered:");

#if defined(DMP_X_BROADCOM_COM_MLD_1)
    mcastOid = MDMOID_MLD_CFG;
#endif /* DMP_X_BROADCOM_COM_MLD_1 */

#ifdef DMP_X_BROADCOM_COM_IGMP_1
    mcastOid = MDMOID_IGMP_CFG;
#endif /* DMP_X_BROADCOM_COM_IGMP_1 */

    if (mcastOid == 0)
    {
        cmsLog_notice("Multicast function is not enabled");
        return;
    }

    /* Recreate the MCPD configuration file and reload MCPD. */
    if ((ret = cmsLck_acquireAllZoneLocksWithBackoff(0, SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
    {
        cmsLog_error("could not get lock, ret=%d", ret);
        cmsLck_dumpInfo();
        return;
    }

    /* The rutMulti_reloadMcpd() implementation uses both flock() and
     * cmsLck(), it is not safe for multi-process access and should not be
     * called directly, instead do a set on IgmpCfgObject/MldCfgObject
     * without changing the parameters, and let the RCL handler trigger
     * rutMulti_reloadMcpd().
     */
    if ((ret = cmsObj_get(mcastOid, &iidStack, 0,
      (void**)&mcastObjP)) != CMSRET_SUCCESS)
    {
        cmsLog_error("could not get %d, ret=%d", mcastOid, ret);
    }
    else
    {
        ret = cmsObj_set(mcastObjP, &iidStack);
        if (ret != CMSRET_SUCCESS)
        {
            cmsLog_error("cmsObj_set() failed, oid=%d, ret=%d", mcastOid, ret);
        }
        cmsObj_free((void**)&mcastObjP);
    }

    cmsLck_releaseAllZoneLocks();
    cmsLog_notice("Exit");
}

#ifdef DMP_X_BROADCOM_COM_GPONWAN_1
/* Map the interface event to the existing CMS message. */
static void processGponWanEventIntf(PubSubInterfaceMsgBody *intfData)
{
   UINT32 msgDataLen = sizeof(OmciServiceMsgBody);
   char buf[sizeof(CmsMsgHeader) + sizeof(OmciServiceMsgBody)] = {0};
   CmsMsgHeader *msgHdr = (CmsMsgHeader*)buf;
   OmciServiceMsgBody *info = (OmciServiceMsgBody*)&(buf[sizeof(CmsMsgHeader)]);

   msgHdr->type = CMS_MSG_OMCI_GPON_WAN_SERVICE_STATUS_CHANGE;
   msgHdr->src = EID_OMCID;
   msgHdr->dst = EID_SSK;
   msgHdr->flags_response = 0;
   msgHdr->dataLength = msgDataLen;

   cmsUtl_strncpy(info->l2Ifname, GPON_WAN_IF_NAME, CMS_IFNAME_LENGTH);
   info->serviceParams.serviceStatus = intfData->isLinkUp;
   info->serviceParams.pbits = -1;
   info->serviceParams.vlanId = -1;

   processGponWanServiceStatusChange(msgHdr);
}
#endif

#ifdef DMP_X_BROADCOM_COM_EPONWAN_1
/* Map the interface event to the existing CMS message. */
static void processEponWanEventIntf(PubSubInterfaceMsgBody *intfData)
{
   char buf[sizeof(CmsMsgHeader) + sizeof(EponLinkStatusMsgBody) + EPON_LINK_MAX_ADD_DATA_LEN] = {0};
   CmsMsgHeader *msgHdr = (CmsMsgHeader *)buf;
   EponLinkStatusMsgBody *msgBody = (EponLinkStatusMsgBody *)(msgHdr + 1);   
   UINT32 dataLen = (EPON_LINK_MAX_ADD_DATA_LEN < intfData->additionalDataLen)?
                    EPON_LINK_MAX_ADD_DATA_LEN : intfData->additionalDataLen;

   cmsLog_debug("pubCompName %s, intfName=%s, isUpstream=%d, isLayer3=%d, isLayer2=%d, isLinkUp=%d, fullpath=%s, DataLen=%d",
               intfData->pubCompName,
               intfData->intfName, intfData->isUpstream,
               intfData->isLayer3, intfData->isLayer2,
               intfData->isLinkUp, intfData->fullpath,
               intfData->additionalDataLen);
   
   msgHdr->dst = EID_SSK;
   msgHdr->src = EID_EPON_APP;
   msgHdr->type = CMS_MSG_EPON_LINK_STATUS_CHANGED;
   msgHdr->flags_event = 0;
   msgHdr->flags_request = 0;
   msgHdr->dataLength = sizeof(EponLinkStatusMsgBody) + dataLen;
   
   strncpy(msgBody->l2Ifname, EPON_WAN_IF_NAME, CMS_IFNAME_LENGTH-1);
   msgBody->l2Ifname[CMS_IFNAME_LENGTH-1] = '\0';
   
   msgBody->linkStatus = intfData->isLinkUp?EPON_LINK_STATUS_UP:EPON_LINK_STATUS_DOWN;
   msgBody->link = 0;
   msgBody->vlanId = -1;
   msgBody->pbits = -1;
   msgBody->additionalDataLen = dataLen;   
   if (dataLen > 0)
      cmsUtl_strncpy((char*)(msgBody + 1), (char*)(intfData + 1), EPON_LINK_MAX_ADD_DATA_LEN);

   processEponWanLinkChange(msgHdr);
}
#endif

#ifdef DMP_DEVICE2_BASELINE_1
static void subscribeTcpPureAck(const char *intfName)
{
   char msgBuf[sizeof(CmsMsgHeader) + sizeof(PubSubKeyValueMsgBody)] = {0};
   CmsMsgHeader *msgHdr = (CmsMsgHeader *) msgBuf;
   PubSubKeyValueMsgBody *kvBody = (PubSubKeyValueMsgBody *)(msgHdr+1);
   CmsMsgHeader *respMsg = NULL;
   CmsRet ret;

   if (IS_EMPTY_STRING(intfName))
   {
      cmsLog_error("Empty intfName");
      return;
   }

   msgHdr->src = EID_SSK;
   msgHdr->dst = EID_SYSMGMT_MD;
   msgHdr->type = CMS_MSG_SUBSCRIBE_EVENT;
   msgHdr->wordData = PUBSUB_EVENT_KEY_VALUE;
   msgHdr->flags_request = 1;
   msgHdr->dataLength = sizeof(PubSubKeyValueMsgBody);

   snprintf(kvBody->key, sizeof(kvBody->key), "%s:%s",
            BDK_KEY_TCP_PURE_ACK_CONFIG_CHANGED_PREFIX, intfName);
            
   ret = cmsMsg_sendAndGetReplyBufWithTimeout(msgHandle, msgHdr, &respMsg,
                                              10 * MSECS_IN_SEC);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("sendAndGetReply failed, ret=%d", ret);
   }
   else
   {
      // On success, respMsg contains the current value of the key.
      // We probably do not need to do anything with it here.  Only
      // interesting if the key value changes outside the context of a
      // interface change.
      CMSMEM_FREE_BUF_AND_NULL_PTR(respMsg);
   }

   return;
}
#endif /* DMP_DEVICE2_BASELINE_1 */


#ifdef DMP_DEVICE2_WIFIRADIO_1
static void subscribeApClientAssoc(const char *intfName)
{
   char msgBuf[sizeof(CmsMsgHeader) + sizeof(PubSubKeyValueMsgBody)] = {0};
   CmsMsgHeader *msgHdr = (CmsMsgHeader *) msgBuf;
   PubSubKeyValueMsgBody *kvBody = (PubSubKeyValueMsgBody *)(msgHdr+1);
   CmsMsgHeader *respMsg = NULL;
   CmsRet ret;

   if (IS_EMPTY_STRING(intfName))
   {
      cmsLog_error("Empty intfName");
      return;
   }

   msgHdr->src = EID_SSK;
   msgHdr->dst = EID_SYSMGMT_MD;
   msgHdr->type = CMS_MSG_SUBSCRIBE_EVENT;
   msgHdr->wordData = PUBSUB_EVENT_KEY_VALUE;
   msgHdr->flags_request = 1;
   msgHdr->dataLength = sizeof(PubSubKeyValueMsgBody);

   snprintf(kvBody->key, sizeof(kvBody->key), "%s:%s",
            BDK_KEY_AP_CLIENT_ASSOC_CHANGED_PREFIX, intfName);
            
   ret = cmsMsg_sendAndGetReplyBufWithTimeout(msgHandle, msgHdr, &respMsg,
                                              10 * MSECS_IN_SEC);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("sendAndGetReply failed, ret=%d", ret);
   }
   else
   {
      // On success, respMsg contains the current value of the key.
      // We probably do not need to do anything with it here.  Only
      // interesting if the key value changes outside the context of a
      // interface change.
      CMSMEM_FREE_BUF_AND_NULL_PTR(respMsg);
   }

   return;
}
#endif /* DMP_DEVICE2_WIFIRADIO_1 */


#if defined(DMP_DEVICE2_LOCALAGENT_1) && defined(DMP_DNS_SD_1)
static void subscribeMtpMdnsChanged(void)
{
   char msgBuf[sizeof(CmsMsgHeader) + sizeof(PubSubKeyValueMsgBody)] = {0};
   CmsMsgHeader *msgHdr = (CmsMsgHeader *) msgBuf;
   PubSubKeyValueMsgBody *kvBody = (PubSubKeyValueMsgBody *)(msgHdr+1);
   CmsMsgHeader *respMsg = NULL;
   CmsRet ret;

   msgHdr->src = EID_SSK;
   msgHdr->dst = EID_SYSMGMT_MD;
   msgHdr->type = CMS_MSG_SUBSCRIBE_EVENT;
   msgHdr->wordData = PUBSUB_EVENT_KEY_VALUE;
   msgHdr->flags_request = 1;
   msgHdr->dataLength = sizeof(PubSubKeyValueMsgBody);

   snprintf(kvBody->key, sizeof(kvBody->key), "%s", BDK_KEY_MTP_MDNS_CHANGED_PREFIX);

   ret = cmsMsg_sendAndGetReplyBufWithTimeout(msgHandle, msgHdr, &respMsg,
                                              10 * MSECS_IN_SEC);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("sendAndGetReply failed, ret=%d", ret);
   }
   else
   {
      CMSMEM_FREE_BUF_AND_NULL_PTR(respMsg);
   }

   return;
}
#endif /* defined(DMP_DEVICE2_LOCALAGENT_1) && defined(DMP_DNS_SD_1) */


static void processNotifyEventMsg(CmsMsgHeader *msg)
{
   UBOOL8 l2EventProcessed = FALSE;

   cmsLog_notice("Entered: eventType=%d", msg->wordData);

   if (msg->wordData == PUBSUB_EVENT_INTERFACE)
   {
       PubSubInterfaceMsgBody *intfData = (PubSubInterfaceMsgBody*)(msg + 1);

       cmsLog_debug("pubCompName %s, intfName=%s, isUpstream=%d, isLayer3=%d, isLayer2=%d, isLinkUp=%d, fullpath=%s, addDataLen(%d)=%s",
                   intfData->pubCompName,
                   intfData->intfName, intfData->isUpstream,
                   intfData->isLayer3, intfData->isLayer2,
                   intfData->isLinkUp, intfData->fullpath,
                   intfData->additionalDataLen,
                   intfData->additionalDataLen > 0?(char *)(intfData + 1) : "NULL");

        /* Use component name to distinguish between veip0 status event from EPON or from GPON. */
#ifdef DMP_X_BROADCOM_COM_GPONWAN_1
        if (!cmsUtl_strncmp(intfData->pubCompName, BDK_COMP_GPON,
                            strlen(intfData->pubCompName)))
        {
            if(!cmsUtl_strncmp(intfData->intfName, GPON_WAN_IF_NAME,
                            strlen(GPON_WAN_IF_NAME)))
            {
                // Propagate on intfStack is handled inside the function below.
                processGponWanEventIntf(intfData);
                l2EventProcessed = TRUE;
            }
        }
#endif
#ifdef DMP_X_BROADCOM_COM_EPONWAN_1
        if (!cmsUtl_strncmp(intfData->pubCompName, BDK_COMP_EPON,
                            strlen(intfData->pubCompName)))
        {
            if (!cmsUtl_strncmp(intfData->intfName, EPON_WAN_IF_NAME,
                strlen(EPON_WAN_IF_NAME)))
            {
                // Propagate on intfStack is handled inside the function below.
                processEponWanEventIntf(intfData);
                l2EventProcessed = TRUE;
            }
        }
#endif
#ifdef DMP_DEVICE2_WIFIRADIO_1
        // Uses this path to do Wifi bridge moves and update host entries.
        if (!cmsUtl_strcmp(intfData->pubCompName, BDK_COMP_WIFI) ||
            !cmsUtl_strcmp(intfData->pubCompName, BDK_COMP_CMS_CLASSIC))
        {
            if (!strncmp(intfData->intfName, WLAN_IFC_STR, strlen(WLAN_IFC_STR)))
            {
                CmsRet ret = CMSRET_SUCCESS;
                char brIntfName[BUFLEN_64] = {0};

                if ((ret = cmsLck_acquireAllZoneLocksWithBackoff(0, SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
                {
                    cmsLog_error("could not get lock, ret=%d", ret);
                    cmsLck_dumpInfo();
                    return;
                }
                updateLanHostEntryActiveStatus_dev2(intfData->intfName,
                                                    intfData->isLinkUp);
                // Also do bridge processing for wifi
                cmsLog_debug("%s requested wl bridgeIndex=%d (linkup=%d)",
                             intfData->intfName, intfData->wlBrIndex,
                             intfData->isLinkUp);

                if (intfData->wlBrIndex >= 0)
                {
                    ret = rutBridge_getBridgeNameByIndex_dev2(intfData->wlBrIndex,
                                                          (char *)&brIntfName,
                                                          sizeof(brIntfName));
                    if (ret != CMSRET_SUCCESS)
                    {
                        cmsLog_error("Failed to find bridge name for index %d", 
                                      intfData->wlBrIndex);
                    }
                }

                if (ret == CMSRET_SUCCESS)
                {
                    processWifiBridgeRequest_dev2(intfData->intfName, brIntfName);
                }

                cmsLck_releaseAllZoneLocks();

                if (intfData->isLinkUp)
                {
                    if (!cmsUtl_strcmp(intfData->pubCompName, BDK_COMP_WIFI))
                    {
                       subscribeApClientAssoc(intfData->intfName);
                    }
                }
            }
        }
#endif
#ifdef DMP_X_BROADCOM_COM_DSL_1
        if (!cmsUtl_strncmp(intfData->pubCompName, BDK_COMP_DSL,
                            strlen(intfData->pubCompName)) && intfData->isLinkUp)
        {
            rutPMirror_enablePortMirrorIfUsed(intfData->intfName);        
        }
#endif

        // propagate on intfStack
        if ((intfData->isLayer2) && (l2EventProcessed != TRUE))
        {
#ifdef DMP_DEVICE2_BASELINE_1
           cmsLog_notice("propagating layer 2 %s !!", intfData->fullpath);
           intfStack_propagateStatusByFullPathLocked(msgHandle, 
                            intfData->fullpath,
                            (intfData->isLinkUp ? MDMVS_UP : MDMVS_DOWN));
#endif
        }
        
#ifdef DMP_DEVICE2_BASELINE_1
        if (!cmsUtl_strcmp(intfData->pubCompName, BDK_COMP_DSL))
        {
           // So far, only DSL and sysmgmt supports TCP Pure Ack.
           // sysmgmt (ethernet) is all handled inside sysmgmt, but DSL config
           // changes go through sys_directory.
           subscribeTcpPureAck(intfData->intfName);
        }
#endif
   }
   else if (msg->wordData == PUBSUB_EVENT_KEY_VALUE)
   {
      PubSubKeyValueMsgBody *kvBody = (PubSubKeyValueMsgBody *)(msg+1);
      // chnages to the Pure TCP ack key would come here;
      if (!strncmp(kvBody->key, BDK_KEY_TCP_PURE_ACK_CONFIG_CHANGED_PREFIX,
                         strlen(BDK_KEY_TCP_PURE_ACK_CONFIG_CHANGED_PREFIX)))
      {
#ifdef DMP_DEVICE2_QOS_1
         cmsLog_debug("Detected change in Pure TCP ack key %s", kvBody->key);
         
         // Parse the intfName out of the key, then call rut function to reconfig iptables rules.
         char *p = kvBody->key + strlen(BDK_KEY_TCP_PURE_ACK_CONFIG_CHANGED_PREFIX);
         if (strlen(p) > 2 && *p == ':')
         {
            char *intfName = p+1;
            char *fullpath = NULL;
            if (qdmIntf_intfnameToFullPathLocked_dev2(intfName, TRUE, &fullpath) == CMSRET_SUCCESS)
            {
               rutQos_reconfigTcpPureAckRulesLayer2_dev2(fullpath);
               CMSMEM_FREE_BUF_AND_NULL_PTR(fullpath);
            }
         }
#endif /* DMP_DEVICE2_QOS_1 */
      }
      else if (!strncmp(kvBody->key, BDK_KEY_AP_CLIENT_ASSOC_CHANGED_PREFIX,
                        strlen(BDK_KEY_AP_CLIENT_ASSOC_CHANGED_PREFIX)))
      {
#ifdef DMP_DEVICE2_WIFIRADIO_1
         cmsLog_debug("Detected change in WIFI AP associated client %s", kvBody->key);
         // Parse the intfName out of the key, then call rut function to reconfig iptables rules.
         char *p = kvBody->key + strlen(BDK_KEY_AP_CLIENT_ASSOC_CHANGED_PREFIX);
         if (strlen(p) > 2 && *p == ':')
         {
            char *str, *saveptr, *token;
            char *intfName = p+1;
            char *value = (char *)(kvBody+1);
            for (str = value; ; str = NULL)
            {
               unsigned int sta_instance = 0, op = 0;
               char mac[18] = {0};
               token = strtok_r(str, ",", &saveptr);
               if (token == NULL)
                  break;
               sscanf(token, "%u:%u:%s", &sta_instance, &op, mac);
               cmsLog_debug("instance:%u op:%u mac:%s", sta_instance, op, mac);

               rutWifi_updateSTAHostEntry(intfName, mac, sta_instance, op);
            }
         }
#endif /* DMP_DEVICE2_WIFIRADIO_1 */
      }
      else if (!strncmp(kvBody->key, BDK_KEY_MTP_MDNS_CHANGED_PREFIX,
                        strlen(BDK_KEY_MTP_MDNS_CHANGED_PREFIX)))
      {
#if defined(DMP_DEVICE2_LOCALAGENT_1) && defined(DMP_DNS_SD_1)
         CmsRet lockRet;
         char *value = (char *)(kvBody+1);

         cmsLog_debug("Detected MTP mDNS change: %s", value);

         // cmsObj_add/set/cmsObj_deleteInstance, so it must hold the CMS lock
         // itself (matching the PUBSUB_EVENT_INTERFACE wifi branch above).
         if ((lockRet = cmsLck_acquireAllZoneLocksWithBackoff(0, SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
         {
            cmsLog_error("could not get lock, ret=%d", lockRet);
            cmsLck_dumpInfo();
         }
         else
         {
            processMtpMdnsChangedMsg_dev2(value);
            cmsLck_releaseAllZoneLocks();
            // Signal mdns_srvc only after releasing the lock - it forks/execs
            // a shell to run `kill`, which touches no CMS state and would
            // otherwise needlessly extend how long this process holds the
            // top-level MDM zone lock.
            dnssd_signalMdnsSrvc_dev2();
         }
#endif /* defined(DMP_DEVICE2_LOCALAGENT_1) && defined(DMP_DNS_SD_1) */
      }
      else
      {
         cmsLog_error("got notified of change to unsupported key %s", kvBody->key);
      }
   }
   else
   {
      cmsLog_error("Unhandled eventType %d", msg->wordData);
   }
}

static void processGetEventStatusMsg(CmsMsgHeader *msg __attribute__((unused)))
{
#ifdef DMP_DEVICE2_WIFIRADIO_1
   cmsLog_notice("Entered: eventType=%d", msg->wordData);
   char msgBuf[sizeof(CmsMsgHeader)+sizeof(PubSubInterfaceMsgBody)] = {0};
   PubSubInterfaceMsgBody *intfData = (PubSubInterfaceMsgBody*)(msg + 1);
   CmsMsgHeader *msgResp= (CmsMsgHeader *) msgBuf;
   PubSubInterfaceMsgBody *respBody = (PubSubInterfaceMsgBody *)(msgResp+1);

   if (msg->wordData == PUBSUB_EVENT_INTERFACE)
   {
       CmsRet ret = CMSRET_SUCCESS;

       cmsLog_debug("pubCompName %s, intfName=%s", intfData->pubCompName, intfData->intfName);
       
       if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
       {
           cmsLog_error("could not get lock, ret=%d", ret);
           cmsLck_dumpInfo();
           return;
       }
       
       processBridgeGetStatus_dev2(intfData->intfName, respBody->childrenIntfNames);

       cmsLck_releaseLock();

   }
   else
   {
      cmsLog_error("Unhandled eventType %d", msg->wordData);
   }

   // Flip src and dest around in the response msg header
   msgResp->type = msg->type;
   /* Manipulate response src as EID_WIFI_MD (the original destination)
    * Otherwise, this message would be discarded.
    */
   msgResp->src = EID_WIFI_MD;
   msgResp->dst = msg->src;
   msgResp->flags_response = 1;
   msgResp->wordData = msg->wordData;
   msgResp->dataLength = sizeof(PubSubInterfaceMsgBody);
   if (cmsMsg_send(msgHandle, msgResp) != CMSRET_SUCCESS) 
   { 
      cmsLog_error("processGetEventStatusMsg : cmsMsg_send failed."); 
   } 

#endif /* DMP_DEVICE2_WIFIRADIO_1 */
}
#ifdef DMP_DEVICE2_GATEWAYINFO_1

void processDhcpcGatewayInfo(CmsMsgHeader *msg)
{
   Dev2GatewayInfoObject *pGatewayInfoObj=NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;
   DhcpcGatewayInfoMsgBody *gatewayInfo = (DhcpcGatewayInfoMsgBody *) (msg + 1);

   ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT);
   if (ret != CMSRET_SUCCESS)
   {
      return;
   }
   if (cmsObj_get(MDMOID_DEV2_GATEWAY_INFO, &iidStack, 0, (void **) &pGatewayInfoObj) != CMSRET_SUCCESS)
   {
      cmsLck_releaseLock();
      return;
   }

   CMSMEM_REPLACE_STRING(pGatewayInfoObj->manufacturerOUI, gatewayInfo->ManufacturerOUI);
   CMSMEM_REPLACE_STRING(pGatewayInfoObj->serialNumber, gatewayInfo->SerialNumber);
   CMSMEM_REPLACE_STRING(pGatewayInfoObj->productClass, gatewayInfo->ProductClass);

   ret = cmsObj_set(pGatewayInfoObj, &iidStack);
   if (ret != CMSRET_SUCCESS)
   {
        cmsLog_error("cmsObj_set() failed, ret=%d", ret);
   }
   cmsObj_free((void **) &pGatewayInfoObj);

   cmsLck_releaseLock();

} /* processDhcpcGatewayInfo */

#endif  /* DMP_DEVICE2_GATEWAYINFO_1 */


void processVendorConfigUpdate_igd(CmsMsgHeader *msg)
{
   VendorConfigFileObject *pVendorConfigObj=NULL;
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   CmsRet ret;
   IGDDeviceInfoObject *pDevInfo;
   int found = 0;
   char fileName[BUFLEN_64];
   int instance=0;
   int numberOfVendorFiles;
   vendorConfigUpdateMsgBody *vendorConfig = (vendorConfigUpdateMsgBody *) (msg + 1);
   CmsMsgHeader replyMsg = EMPTY_MSG_HEADER;

   replyMsg.type = msg->type;
   replyMsg.src = EID_SSK;
   replyMsg.dst = msg->src;
   replyMsg.flags_request = 0;
   replyMsg.flags_response = 1;

   ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT);
   if (ret != CMSRET_SUCCESS)
   {
      return;
   }
   if (cmsObj_get(MDMOID_IGD_DEVICE_INFO, &iidStack, 0, (void **) &pDevInfo) != CMSRET_SUCCESS)
   {
      cmsLck_releaseLock();
      return;
   }
   numberOfVendorFiles = pDevInfo->vendorConfigFileNumberOfEntries;

   cmsLog_debug("numberOfVendorFiles %d",numberOfVendorFiles);

   cmsObj_free((void **) &pDevInfo);

   /* first look for instance of existing file */
   if (numberOfVendorFiles > 0)
   {
      if (vendorConfig->name[0] != '\0')
      {
         INIT_INSTANCE_ID_STACK(&iidStack);
         while (!found && (cmsObj_getNext(MDMOID_VENDOR_CONFIG_FILE,&iidStack, (void **) &pVendorConfigObj)) == CMSRET_SUCCESS)
         {
            if ((cmsUtl_strcmp(pVendorConfigObj->name,vendorConfig->name) == 0))
            {
               cmsLog_debug("Same entry found, update vendor config entry");
               CMSMEM_REPLACE_STRING(pVendorConfigObj->version,vendorConfig->version);
               CMSMEM_REPLACE_STRING(pVendorConfigObj->date,vendorConfig->date);
               CMSMEM_REPLACE_STRING(pVendorConfigObj->description,vendorConfig->description);
               found = 1;
               cmsObj_set(pVendorConfigObj,&iidStack);
            }
            cmsObj_free((void **) &pVendorConfigObj);
         } /* while */
      } /* vendorConfig->name is not empty */
   }
   if (!found)
   {
      /* the MAX_NUMBER_OF_VENDOR_CONFIG_RECORD is defined in tr69c/inc/tr69cdefs.h.  This code is only here for legacy TR98
       * handling of vendor config file.   It will probably be removed eventually */
      if (numberOfVendorFiles == 16)
      {
         INIT_INSTANCE_ID_STACK(&iidStack);
         while ((cmsObj_getNext(MDMOID_VENDOR_CONFIG_FILE,&iidStack, (void **) &pVendorConfigObj)) == CMSRET_SUCCESS)
         {
            /* if the list is full, we delete the first instance, and add another */
            cmsLog_debug("numberOfVendorFiles has reached %d. Deleteing vendor config entry",numberOfVendorFiles);
            cmsObj_deleteInstance(MDMOID_VENDOR_CONFIG_FILE, &iidStack);
            cmsObj_free((void **) &pVendorConfigObj);
            break;
         }
      }
      /* add the instance */
      INIT_INSTANCE_ID_STACK(&iidStack);
      if ((ret = cmsObj_addInstance(MDMOID_VENDOR_CONFIG_FILE,&iidStack)) != CMSRET_SUCCESS)
      {
         cmsLog_error("add instance of vendor config file returned %d", ret);
      }
      else
      {
         if ((ret = cmsObj_get(MDMOID_VENDOR_CONFIG_FILE, &iidStack, 0, (void **) &pVendorConfigObj)) == CMSRET_SUCCESS)
         {
            if (vendorConfig->name[0] == '\0')
            {
               cmsUtl_strcpy(fileName,"ConfigFile");
               instance = iidStack.instance[iidStack.currentDepth-1];
               sprintf(pVendorConfigObj->name,"%s%d",fileName,instance);
            }
            else
            {
               CMSMEM_REPLACE_STRING(pVendorConfigObj->name,vendorConfig->name);
            }
            CMSMEM_REPLACE_STRING(pVendorConfigObj->version,vendorConfig->version);
            CMSMEM_REPLACE_STRING(pVendorConfigObj->date,vendorConfig->date);
            CMSMEM_REPLACE_STRING(pVendorConfigObj->description,vendorConfig->description);

            if ((ret = cmsObj_set(pVendorConfigObj, &iidStack)) != CMSRET_SUCCESS)
            {
               cmsLog_error("set of vendor config object failed, ret=%d", ret);
            }
            else
            {
               cmsLog_debug("vendor config entry added");
            }
            cmsObj_free((void **) &pVendorConfigObj);
         }
         else
         {
            cmsLog_error("get of vendor config object failed, ret=%d", ret);
            cmsObj_deleteInstance(MDMOID_VENDOR_CONFIG_FILE, &iidStack);
         }
      } /* add instance, ok */
   } /* !found */
   cmsMgm_saveConfigToFlash();
   cmsLck_releaseLock();

   if ((ret = cmsMsg_send(msgHandle, &replyMsg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("msg send failed, ret=%d",ret);
   }

} /* processVendorConfigUpdate */

#ifdef DMP_X_BROADCOM_COM_EPON_1
void processEponSetAcs(CmsMsgHeader *msg)
{
   CmsMsgHeader replyMsg = EMPTY_MSG_HEADER;
   CmsRet ret;

#if defined(SUPPORT_TR69C)
   EponSetAcsMsgBody *acsConfig = (EponSetAcsMsgBody *)(msg + 1);
   if (msg->src != EID_EPON_APP || msg->dataLength < sizeof(EponSetAcsMsgBody))
   {
      cmsLog_error("rejecting EponSetAcs: unauthorized src=0x%x or bad dataLength=%u",
                   (unsigned)msg->src, (unsigned)msg->dataLength);
      return;
   }

   replyMsg.wordData = CMSRET_INTERNAL_ERROR;

   if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      cmsLog_error("could not get lock, ret=%d", ret);
      cmsLck_dumpInfo();
      return;
   }

   setAcsParams(acsConfig->acsURL, acsConfig->acsProvisioningCode,
                   acsConfig->cwmpRetryMinimumWaitInterval,
                   acsConfig->cwmpRetryIntervalMultiplier);

   replyMsg.wordData = ret;
   cmsLck_releaseLock();
#else
   replyMsg.wordData = CMSRET_METHOD_NOT_SUPPORTED;
#endif

   replyMsg.type = msg->type;
   replyMsg.src = EID_SSK;
   replyMsg.dst = msg->src;
   replyMsg.flags_request = 0;
   replyMsg.flags_response = 1;

   if ((ret = cmsMsg_send(msgHandle, &replyMsg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("sending msg to 0x%" PRIx64 " failed, ret=%d", msg->dst, ret);
   }
   else
   {
      cmsLog_debug("sending msg to 0x%" PRIx64 " done, ret=%d", msg->dst, ret);
   }
}

void processEponGetWanConfig(CmsMsgHeader *msg)
{
   CmsRet ret = CMSRET_SUCCESS;
   EponWanIntfCfgMsgBody *wanCfgMsg = (EponWanIntfCfgMsgBody *)(msg + 1);
   UBOOL8 isIPv4EnabledCur;
   UBOOL8 isIPv6EnabledCur;
   UBOOL8 isBridge;

   UINT32 msgDataLen = sizeof(EponWanIntfCfgMsgBody);
   char buf[sizeof(CmsMsgHeader) + sizeof(EponWanIntfCfgMsgBody)] = {0};
   CmsMsgHeader *replyMsg = (CmsMsgHeader*)buf;
   EponWanIntfCfgMsgBody *info = (EponWanIntfCfgMsgBody*)&(buf[sizeof(CmsMsgHeader)]);


   if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS )
   {
      cmsLog_error("could not acquire cmsLck");
      cmsLck_dumpInfo();
      return;
   }

   if ((ret = dalWan_getWanConByIntfName(wanCfgMsg->ifName, &isBridge, &isIPv4EnabledCur, 
                              &isIPv6EnabledCur)) != CMSRET_SUCCESS )
   {
      cmsLog_error("could not get eSafe protocol stack");
   }
   cmsLck_releaseLock();

   replyMsg->type = msg->type;
   replyMsg->src = EID_SSK;
   replyMsg->dst = msg->src;
   replyMsg->flags_request = 0;
   replyMsg->flags_response = 1;
   replyMsg->dataLength = msgDataLen;
   replyMsg->wordData = ret;

   cmsUtl_strncpy(info->ifName, wanCfgMsg->ifName, sizeof(info->ifName));
   info->IPv4Enable = (int)isIPv4EnabledCur;
   info->IPv6Enable = (int)isIPv6EnabledCur;
   info->isBridge = (int)isBridge;

   if ((ret = cmsMsg_send(msgHandle, replyMsg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("sending msg to 0x%" PRIx64 " failed, ret=%d", msg->dst, ret);
   }
   else
   {
      cmsLog_debug("sending msg to 0x%" PRIx64 " done, ret=%d", msg->dst, ret);
   }
   return;
}

void processEponSetWanConfig(CmsMsgHeader *msg)
{
   CmsRet ret = CMSRET_SUCCESS;
   EponWanIntfCfgMsgBody *wanCfgMsg = NULL;
   CmsMsgHeader replyMsg = EMPTY_MSG_HEADER;
   UBOOL8 isBridge;
   UBOOL8 IPv4Enable;
   UBOOL8 IPv6Enable;

   if (msg == NULL || msg->dataLength < sizeof(EponWanIntfCfgMsgBody))
   {
      cmsLog_error("Invalid dataLength %u for EponWanIntfCfgMsgBody",
                   msg ? msg->dataLength : 0);
      return;
   }

   wanCfgMsg = (EponWanIntfCfgMsgBody *)(msg + 1);
   wanCfgMsg->ifName[sizeof(wanCfgMsg->ifName) - 1] = '\0';
   wanCfgMsg->alias[sizeof(wanCfgMsg->alias) - 1] = '\0';

   if ((ret = cmsLck_acquireLockWithTimeout(SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS )
   {
      cmsLog_error("could not acquire cmsLck");
      cmsLck_dumpInfo();
      return;
   }

   isBridge = (UBOOL8)wanCfgMsg->isBridge;
   IPv4Enable = (UBOOL8)wanCfgMsg->IPv4Enable;
   IPv6Enable = (UBOOL8)wanCfgMsg->IPv6Enable;

   if ((ret = dalWan_setWanConByIntfName(wanCfgMsg->ifName,
                              IS_EMPTY_STRING(wanCfgMsg->alias)? NULL : wanCfgMsg->alias,
                              (wanCfgMsg->isBridge == -1)? NULL : &isBridge,
                              (wanCfgMsg->IPv4Enable == -1)? NULL : &IPv4Enable,
                              (wanCfgMsg->IPv6Enable == -1)? NULL : &IPv6Enable)) != CMSRET_SUCCESS )
   {
      cmsLog_error("could not set eSafe protocol stack");
   }

   cmsLck_releaseLock();

   replyMsg.type = msg->type;
   replyMsg.src = EID_SSK;
   replyMsg.dst = msg->src;
   replyMsg.flags_request = 0;
   replyMsg.flags_response = 1;
   replyMsg.wordData = ret;

   if ((ret = cmsMsg_send(msgHandle, &replyMsg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("sending msg to 0x%" PRIx64 " failed, ret=%d", msg->dst, ret);
   }
   else
   {
      cmsLog_debug("sending msg to 0x%" PRIx64 " done, ret=%d", msg->dst, ret);
   }
   return;
}
#endif  //DMP_X_BROADCOM_COM_EPON_1

static UBOOL8 ssk_isConfigOpAuthorized(CmsEntityId src)
{
   CmsEntityId genericEid = GENERIC_EID(src);

   switch (genericEid)
   {
      case EID_HTTPD:
      case EID_TR69C:
      case EID_TR69C_2:
      case EID_CONSOLED:
      case EID_OBUSPA:
      case EID_OBUSPA_DOWNLOAD_THREAD:
      case EID_OPENWRTD:
      case EID_SNMPD:
      case EID_FTPD:
      case EID_TFTPD:
      case EID_FTP:
      case EID_TFTP:
         return TRUE;

      default:
         return FALSE;
   }
}

void processGetConfigFile(CmsMsgHeader *msg)
{
   char *buf = NULL;
   char *cfgBuf = NULL;
   CmsMsgHeader *replyMsg = msg;
   UINT32 wordData = 0;
   UINT32 cfgLen = 0;
   CmsRet ret;

   // Use full auto-lock
   ret = cmsMgm_readConfigFlashToBufEx(&cfgBuf, 0);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("read config failed, ret=%d", ret);
      wordData = ret;
   }
   else
   {
      cfgLen = cmsUtl_strlen(cfgBuf) + 1;

      if ((buf = cmsMem_alloc(sizeof(CmsMsgHeader) + cfgLen, ALLOC_ZEROIZE)) == NULL)
      {
         cmsLog_error("could not allocate %zu bytes to hold config file", sizeof(CmsMsgHeader) + cfgLen);
         wordData = CMSRET_RESOURCE_EXCEEDED;
         cfgLen = 0;
      }
      else
      {
         replyMsg = (CmsMsgHeader *) buf;
         memcpy((char *)(replyMsg + 1), cfgBuf, cfgLen);
         wordData = CMSRET_SUCCESS;
      }
   }

   replyMsg->type = CMS_MSG_GET_CONFIG_FILE;
   replyMsg->dst = msg->src;  // switch src to dst first
   replyMsg->src = EID_SSK;
   replyMsg->flags_request = 0;
   replyMsg->flags_response = 1;
   replyMsg->flags_event = 0;
   replyMsg->wordData = wordData;
   replyMsg->dataLength = cfgLen;

   if ((ret = cmsMsg_send(msgHandle, replyMsg)) != CMSRET_SUCCESS)
   {
      cmsLog_error("sending msg to 0x%" PRIx64 " failed, ret=%d", replyMsg->dst, ret);
   }
   else
   {
      cmsLog_debug("sending msg to 0x%" PRIx64 " done, ret=%d", replyMsg->dst, ret);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(buf);
   CMSMEM_FREE_BUF_AND_NULL_PTR(cfgBuf);
   return;
}

/** Utility function to forward a msg to remote_objd.  See also remote_sendAndGetReply
 *  for a similar function.
 *  This version is only used for config file validate and write, so only
 *  returns an error code and not the response msg.
 */
CmsRet forwardMsgToRemoteObj(CmsMsgHeader *msg)
{
   CmsRet ret = CMSRET_INTERNAL_ERROR;
   CmsEntityId orgSrc, orgDst;

   orgSrc = msg->src;
   orgDst = msg->dst;
   msg->src = EID_SSK;
   msg->dst = EID_REMOTE_OBJD;
   if (CMSRET_SUCCESS == cmsMsg_sendRequest(msgHandle, msg))
   {
      CmsMsgHeader *response = NULL;
      UINT32 timeout = 5000; // 5 secs
      SINT32 tries = 2;

      while (tries-- > 0)
      {
         if (CMSRET_SUCCESS == cmsMsg_getReplyBufWithTimeout(msgHandle, msg, &response, timeout))
         {
             ret = response->wordData;
             CMSMEM_FREE_BUF_AND_NULL_PTR(response);
             break;
         }
         else
         {
            cmsLog_error("Could not get response from remote_objd, ret=%d tries=%d", ret, tries);
            ret = CMSRET_INTERNAL_ERROR;
         }
      }
   }
   else
   {
      cmsLog_error("Could not send to remote_objd");
      ret = CMSRET_INTERNAL_ERROR;
   }

   msg->src = orgSrc;
   msg->dst = orgDst;
   return (ret);
}


// in cms_core/management.c
extern void cmsMgm_deleteAllCmsConfigFiles(void);
extern void cmsMgm_deleteAllBdkConfigFiles(void);

// in cms_core/linux/oal_config.c
extern void oal_deleteNextbootDir(void);
extern void oal_makeNextbootDir(void);

static CmsRet writeCmsMonolithicConfigAndDeleteBdkConfigs(const char *buf, UINT32 len,
                                                          const char *compName)
{
   CmsRet ret;

   cmsLog_notice("Entered: len=%d", len);

   // Even though apps are supposed to validate a config file before writing it,
   // validate again to make sure it is valid.
   ret = cmsMgm_validateConfigBuf(buf, len);
   if (ret == CMSRET_SUCCESS)
   {
      cmsMgm_deleteAllBdkConfigFiles();

      // Write the CMS monolithic config file
      // In CMS mode, we would write it to /data/nextboot/psi
      // In BDK mode. we would write it to /data/nextboot/psi_sysmgmt
      ret = cmsMgm_writeValidatedBufToConfigFlashCompName(buf, len, compName);
      cmsLog_notice("wrote config file and deleted BDK psi_* files, ret=%d", ret);
   }

   return ret;
}

typedef enum
{
    SSK_CONFIG_OP_VALIDATE=1,
    SSK_CONFIG_OP_WRITE=2
} SSK_CONFIG_OP;

static void processConfigOpCommon(CmsMsgHeader *msg, SSK_CONFIG_OP op)
{
   const char *compName;
   CmsRet ret = CMSRET_SUCCESS;

   cmsLog_notice("Entered: op=%s", (op == SSK_CONFIG_OP_VALIDATE) ? "VALIDATE" : "WRITE");

   if (op == SSK_CONFIG_OP_WRITE)
   {
      // This must be the start of a system wide config file upload operation.
      // Use this opportunity to clean up the nextboot dir.
      oal_deleteNextbootDir();
      oal_makeNextbootDir();
   }

   if (cmsMdm_isCmsClassic())
   {
      if (op == SSK_CONFIG_OP_VALIDATE)
      {
         ret = cmsMgm_validateConfigBuf((char *) (msg + 1), msg->dataLength);
      }
      else
      {
         ret = writeCmsMonolithicConfigAndDeleteBdkConfigs((char *)(msg + 1), msg->dataLength,
                                                           NULL);
      }
      processMsgSimpleFooter(msgHandle, ret, msg);
      return;
   }

   // Everything past this point is BDK mode
   compName = cmsImg_configTagToComponentName((char *)(msg + 1));
   if (!cmsUtl_strcmp(compName, BDK_COMP_CMS_CLASSIC))
   {
       // BDK mode also supports receiving a CMS Classic monolithic config file.
      cmsLog_notice("BDK mode, process CMS monolithic config file");

      // Even in BDK mode, if we receive a monolithic CMS config file, we need
      // to tell every component and have them write it to /data/nextboot/psi_compname
      // first do local operation, then send to remote_objd, which will forward to each component
      if (op == SSK_CONFIG_OP_VALIDATE)
      {
         ret = cmsMgm_validateConfigBuf((char *) (msg + 1), msg->dataLength);
      }
      else
      {
         ret = writeCmsMonolithicConfigAndDeleteBdkConfigs((char *)(msg + 1), msg->dataLength,
                                                           BDK_COMP_SYSMGMT);
      }

      // Send it to remote_objd
      if (ret == CMSRET_SUCCESS)
      {
         // Get all MDM locks to prevent other apps from going into the
         // MDM and trying to get a remote MDM object.  We need to use
         // remote_objd exclusively right now.
         if ((ret = cmsLck_acquireAllZoneLocksWithBackoff(0, SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
         {
            cmsLog_error("could not get lock, ret=%d", ret);
            cmsLck_dumpInfo();
         }
         else
         {
            cmsLog_debug("Sending config buf to remote_obj");
            ret = forwardMsgToRemoteObj(msg);
            cmsLog_debug("remote_objd returned %d", ret);
            cmsLck_releaseAllZoneLocks();
         }
      }
   }
   else if (!cmsUtl_strcmp(compName, BDK_COMP_SYSMGMT))
   {
      // This should not happen.  Nobody should be sending us just the
      // SYSMGMT section of a config file.  Log error and ignore it.
      cmsLog_error("Unexpected receive of SYSMGMT section of config file!  ignore.");
      ret = CMSRET_INTERNAL_ERROR;
   }
   else if (!cmsUtl_strcmp(compName, BDK_CONCAT_CONFIG))
   {
      char **sectionArray = NULL;
      UINT32 sectionCount = 0;
      UINT32 i;

      ret = cmsImg_parseConfigBufIntoSections((char *)(msg + 1),
                                              &sectionArray, &sectionCount);
      if (ret == CMSRET_SUCCESS)
      {
         for (i=0; i < sectionCount; i++)
         {
            // Handle the SYSMGMT section locally.
            compName = cmsImg_configTagToComponentName(sectionArray[i]);
            if (!cmsUtl_strcmp(compName, BDK_COMP_SYSMGMT))
            {
               if (op == SSK_CONFIG_OP_VALIDATE)
               {
                  ret = cmsMgm_validateConfigBuf(sectionArray[i],
                                                 strlen(sectionArray[i])+1);
               }
               else
               {
                  ret = cmsMgm_validateConfigBuf(sectionArray[i],
                                                 strlen(sectionArray[i])+1);
                  if (ret != CMSRET_SUCCESS)
                  {
                     cmsLog_error("SYSMGMT config section failed validation, ret=%d", ret);
                     break;
                  }
                  ret = cmsMgm_writeValidatedBufToConfigFlashCompName(
                                           sectionArray[i],
                                           strlen(sectionArray[i])+1,
                                           compName);
               }
               break;
            }
         }
         cmsUtl_freeArrayOfStrings(&sectionArray, sectionCount);

         if (ret == CMSRET_SUCCESS)
         {
            // Get all MDM locks to prevent other apps from going into the
            // MDM and trying to get a remote MDM object.  We need to use
            // remote_objd exclusively right now.
            if ((ret = cmsLck_acquireAllZoneLocksWithBackoff(0, SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
            {
               cmsLog_error("could not get lock, ret=%d", ret);
               cmsLck_dumpInfo();
            }
            else
            {
               cmsLog_debug("Sending config buf to remote_obj");
               // Send entire config file to remote_objd, but it will ignore
               // the SYSMGMT section.
               ret = forwardMsgToRemoteObj(msg);
               cmsLog_debug("remote_objd returned %d", ret);
               cmsLck_releaseAllZoneLocks();
            }
         }

         // To be consistent with behavior above, when we write a BDK
         // concatenated config file, delete the CMS classic monolithic
         // config file.  See similar code in cmsMgm_saveLocalConfigToFlash() for system
         // startup.  Technically, we should only do this if all config sections
         // were written successfully, but it is too hard to undo a partial write,
         // so just delete it anyways.
         if (op == SSK_CONFIG_OP_WRITE)
         {
            cmsMgm_deleteAllCmsConfigFiles();
         }
      }
   }
   else
   {
         cmsLog_error("Invalid config file compName=%s (msg=0x%x src=0x%" PRIx64 " dst=0x%" PRIx64 " wordData=%d len=%d)",
                      compName,
                      msg->type, msg->src, msg->dst,
                      msg->wordData, msg->dataLength);
         ret = CMSRET_INVALID_ARGUMENTS;
   }

   processMsgSimpleFooter(msgHandle, ret, msg);
   return;
}

void processValidateConfigFile(CmsMsgHeader *msg)
{
   if (!ssk_isConfigOpAuthorized(msg->src))
   {
      cmsLog_error("VALIDATE_CONFIG_FILE denied: unauthorized src=0x%" PRIx64, msg->src);
      processMsgSimpleFooter(msgHandle, CMSRET_REQUEST_DENIED, msg);
      return;
   }
   return (processConfigOpCommon(msg, SSK_CONFIG_OP_VALIDATE));
}

void processWriteConfigFile(CmsMsgHeader *msg)
{
   if (!ssk_isConfigOpAuthorized(msg->src))
   {
      cmsLog_error("WRITE_CONFIG_FILE denied: unauthorized src=0x%" PRIx64, msg->src);
      processMsgSimpleFooter(msgHandle, CMSRET_REQUEST_DENIED, msg);
      return;
   }
   return (processConfigOpCommon(msg, SSK_CONFIG_OP_WRITE));
}


void processMsgSimpleFooter(void *msgHandle, CmsRet rv, CmsMsgHeader *msg)
{
   CmsRet ret;
   CmsEntityId tmpSrc;

   tmpSrc = msg->src;
   msg->src = msg->dst;
   msg->dst = tmpSrc;

   msg->flags_request = 0;
   msg->flags_response = 1;
   msg->dataLength = 0;
   msg->wordData = rv;

   ret = cmsMsg_send(msgHandle, msg);
   if (ret != CMSRET_SUCCESS)
   {
      if (!bcmUtl_isShutdownInProgress())
      {
         cmsLog_error("send response for msg 0x%x failed, ret=%d", msg->type, ret);
      }
   }
   else
   {
      cmsLog_debug("sent response for msg 0x%x dst=0x%" PRIx64 " data=0x%x",
                   msg->type, msg->dst, msg->wordData);
   }

    return;
}

