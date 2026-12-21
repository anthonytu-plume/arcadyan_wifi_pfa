/*
* <:copyright-BRCM:2021:proprietary:standard
*
*    Copyright (c) 2021 Broadcom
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

/*!\file diag_ssk.c
 * \brief This daemon runs in the BDK diag component.  It is responsible for
 *        initializing the MDM and handling async diag complete messages.
 */

#include <sys/socket.h>
#include <sys/select.h>
#include <sys/ioctl.h>
#include <signal.h>
#include <time.h>
#include <errno.h>

#include "cms.h"
#include "cms_util.h"
#include "cms_core.h"
#include "cms_msg.h"
#include "cms_msg_pubsub.h"
#include "cms_qdm.h"
#include "bcm_ulog.h"
#include "bcm_retcodes.h"
#include "ssk_util.h"
#include "bcm_comp_md.h"


/* globals */
UBOOL8   keepLooping=TRUE;
void *   msgHandle=NULL;
SINT32   shmId=UNINITIALIZED_SHM_ID;
const CmsEntityId myEid=EID_DIAG_SSK;
UBOOL8 useConfiguredLogLevel=TRUE;
static UBOOL8   mdmInitDoneOnce=FALSE;


/* forward function declarations */
static SINT32 diag_ssk_main(void);
static CmsRet diag_ssk_init();
static void processPeriodicTask(void);
static void processSubscribeEventMsg(const CmsMsgHeader *msg);
static void processNotifyEventMsg(const CmsMsgHeader *msg);


void usage(char *progName)
{
   printf("usage: %s [-v num]\n", progName);
   printf("       v: set verbosity, where num==0 is LOG_ERROR, 1 is LOG_NOTICE, all others is LOG_DEBUG\n");
}


SINT32 main(SINT32 argc, char *argv[])
{
   SINT32 c, verbosity;
   UBOOL8 useConfiguredLogLevel=TRUE;
   BcmuLogLevel logLevel=DEFAULT_LOG_LEVEL;
   CmsRet ret;
   SINT32 exitCode=0;

   bcmuLog_notice("Entered: argv[0]=%s", argv[0]);

   /* parse command line args */
   while ((c = getopt(argc, argv, "v:")) != -1)
   {
      switch(c)
      {
      case 'v':
         verbosity = atoi(optarg);
         if (verbosity == 0)
         {
            logLevel = LOG_LEVEL_ERR;
         }
         else if (verbosity == 1)
         {
            logLevel = LOG_LEVEL_NOTICE;
         }
         else
         {
            logLevel = LOG_LEVEL_DEBUG;
         }
         bcmuLog_setLevel(logLevel);
         useConfiguredLogLevel = FALSE;
         break;

      default:
         usage(argv[0]);
         bcmuLog_error("bad arguments, exit");
         exit(-1);
      }
   }

   if (useConfiguredLogLevel)
   {
      // TODO: read saved logLevel from MDM
      bcmuLog_setLevel(logLevel);
   }

   if ((ret = diag_ssk_init()) != CMSRET_SUCCESS)
   {
      bcmuLog_error("initialization failed (%d), exit.", ret);
      return -1;
   }

   /* jump into main loop */
   exitCode = diag_ssk_main();

   bcmuLog_notice("exiting with code %d", exitCode);

   cmsMsg_cleanup(&msgHandle);

   return exitCode;
}


CmsRet diag_ssk_init()
{
   CmsRet ret;
   SINT32 sessionPid;
   const char *busName=DIAG_MSG_BUS;
   MdmInitConfig mdmConfig;

   cmsTms_get(&bootTimestamp);

   /*
    * Detach myself from the terminal so I don't get any control-c/sigint.
    */
   if ((sessionPid = setsid()) == -1)
   {
      bcmuLog_error("Could not detach from terminal");
   }
   else
   {
      bcmuLog_debug("detached from terminal");
   }
   
   signal(SIGPIPE, SIG_IGN);

   sskUtil_setMyAppInfo(BDK_COMP_DIAG, "diag_ssk", EID_DIAG_SSK);

   // Connect to the "CMS message bus" inside of this DSL component.
   bcmuLog_notice("connecting to msg bus %s", busName);
   ret = cmsMsg_initOnBus(myEid, 0, busName, &msgHandle);
   if (ret != CMSRET_SUCCESS)
   {
      bcmuLog_error("msg initialization on %s failed, ret=%d", busName, ret);
      return ret;
   }

   // set myself as the bus manager
   compMd_setBusManager(msgHandle, myEid);

   // diag_ssk initializes the Distributed MDM in the diag component.
   memset(&mdmConfig, 0, sizeof(MdmInitConfig));
   mdmConfig.mdmLibName = "libmdm2_diag.so";
   mdmConfig.shmSize = MAX_MDM_SHM_SIZE_DIAG;
   mdmConfig.shmAttachAddr = (void *) MDM_SHM_ATTACH_ADDR_DIAG;
   mdmConfig.lockKeyOffset = DIAG_KEY_OFFSET;
   mdmConfig.eid = EID_DIAG_SSK;
   mdmConfig.intfStackEid = EID_DIAG_SSK;
   mdmConfig.mgmtEid = EID_DIAG_MD;
   ret = cmsMdm_initWithConfig(&mdmConfig, msgHandle, &shmId);
   if (ret != CMSRET_SUCCESS)
   {
      bcmuLog_error("MdmInit failed, ret=%d", ret);
      return ret;
   }
   bcmuLog_notice("MDM initialized, shmId=%d", shmId);

   bcmuLog_notice("done, ret=%d", ret);
   return ret;
}


SINT32 diag_ssk_main()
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


   cmsTms_get(&nowTs);

   lastPeriodicTaskTs.sec = nowTs.sec;
   lastPeriodicTaskTs.nsec = nowTs.nsec;


   /* set up all the fd stuff for select */
   FD_ZERO(&readFdsMaster);
   FD_ZERO(&errorFdsMaster);

   cmsMsg_getEventHandle(msgHandle, &commFd);
   FD_SET(commFd, &readFdsMaster);
   maxFd = commFd;

   while (keepLooping)
   {
      readFds = readFdsMaster;
      errorFds = errorFdsMaster;

      cmsTms_get(&nowTs);

      expireTs.sec = lastPeriodicTaskTs.sec + PERIODIC_TASK_INTERVAL;
      expireTs.nsec = lastPeriodicTaskTs.nsec;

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
         bcmuLog_debug("Rollover detected. tv.tv_sec =%d", tv.tv_sec);
         bcmuLog_debug("nowTS=%u.%u lastPeriodicTs=%u.%u expireTS=%u.%u",
                      nowTs.sec, nowTs.nsec,
                      lastPeriodicTaskTs.sec, lastPeriodicTaskTs.nsec,
                      expireTs.sec, expireTs.nsec);
         tv.tv_sec = 0;
         tv.tv_usec = 0;
      }

      bcmuLog_debug("calling select with tv=%d.%d", tv.tv_sec, tv.tv_usec);
      n = select(maxFd+1, &readFds, NULL, &errorFds, &tv);

      if (n < 0)
      {
         /* interrupted by signal or something, continue */
         continue;
      }

      if ( 0 == n )
      {
         cmsTms_get(&nowTs);
         cmsTms_delta(&nowTs,&lastPeriodicTaskTs,&deltaPeriodicTaskTs);
         bcmuLog_debug("nowTS=%u.%u lastPeriodicTs=%u.%u deltaTS=%u.%u",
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
               bcmuLog_error("hopelessly behind: "
                            "nowTs=%u.%u lastPeriodicTs=%u.%u deltaTS=%u.%u",
                            nowTs.sec, nowTs.nsec,
                            lastPeriodicTaskTs.sec, lastPeriodicTaskTs.nsec,
                            deltaPeriodicTaskTs.sec, deltaPeriodicTaskTs.nsec);
               cmsTms_get(&nowTs);
               lastPeriodicTaskTs.sec = nowTs.sec + PERIODIC_TASK_INTERVAL;
               lastPeriodicTaskTs.nsec = 0;
               bcmuLog_error("catch up, jump to lastPeriodicTs=%u.%u",
                            lastPeriodicTaskTs.sec, lastPeriodicTaskTs.nsec);
            }
         }
      }

      if (FD_ISSET(commFd, &readFds))
      {
         if ((ret = cmsMsg_receive(msgHandle, &msg)) != CMSRET_SUCCESS)
         {
            if (ret == CMSRET_DISCONNECTED)
            {
               if (cmsFil_isFilePresent(SMD_SHUTDOWN_IN_PROGRESS))
               {
                  /* smd is shutting down, I should quietly exit too */
                  return 0;
               }
               else
               {
                  bcmuLog_error("detected bcm_msgd shutdown, diag_ssk will also exit");
                  return -1;
               }
            }
            else
            {
               struct timespec sleep_ts={0, 100*NSECS_IN_MSEC};

               /* try to keep running after a 100ms pause */
               bcmuLog_error("error during cmsMsg_receive, ret=%d", ret);
               nanosleep(&sleep_ts, NULL);
               continue;
            }
         }

         bcmuLog_debug("got msg 0x%x from %d to %d", msg->type, msg->src, msg->dst);
         switch(msg->type)
         {
         case CMS_MSG_SET_LOG_LEVEL:
            bcmuLog_setLevel(msg->wordData);
            if ((ret = cmsMsg_sendReply(msgHandle, msg, CMSRET_SUCCESS)) != CMSRET_SUCCESS)
            {
               bcmuLog_error("send response for msg 0x%x failed, ret=%d", msg->type, ret);
            }
            break;

         case CMS_MSG_SET_LOG_DESTINATION:
            bcmuLog_error("SET_LOG_DESTINATION not supported.  Use SET_LOG_DESTINATION_MASK instead.");
            if ((ret = cmsMsg_sendReply(msgHandle, msg, CMSRET_INVALID_ARGUMENTS)) != CMSRET_SUCCESS)
            {
               bcmuLog_error("send response for msg 0x%x failed, ret=%d", msg->type, ret);
            }
            break;

         case CMS_MSG_SET_LOG_DESTINATION_MASK:
            bcmuLog_setDestMask(msg->wordData);
            if ((ret = cmsMsg_sendReply(msgHandle, msg, CMSRET_SUCCESS)) != CMSRET_SUCCESS)
            {
               bcmuLog_error("send response for msg 0x%x failed, ret=%d", msg->type, ret);
            }
            break;

         case CMS_MSG_TERMINATE:
            if ((ret = cmsMsg_sendReply(msgHandle, msg, CMSRET_SUCCESS)) != CMSRET_SUCCESS)
            {
               bcmuLog_error("send response for msg 0x%x failed, ret=%d", msg->type, ret);
            }
            keepLooping = FALSE;
            break;

         case CMS_MSG_GET_SHMID:
            if ((ret = cmsMsg_sendReply(msgHandle, msg, shmId)) != CMSRET_SUCCESS)
            {
               bcmuLog_error("send response for msg 0x%x failed, ret=%d", msg->type, ret);
            }
            break;

         case CMS_MSG_MDM_INIT_DONE:
            // mdm_init.c sends this message out after full init is done (all
            // intf stack messages have been sent out).
            if (!mdmInitDoneOnce)
            {
               processMdmInitDone(msgHandle, EID_DIAG_SSK, EID_DIAG_MD, 0);
               mdmInitDoneOnce = TRUE;
            }
            break;

         case CMS_MSG_START_PING_DIAG:
            processStartPingDiag_dev2(msgHandle, msg);
            break;

         case CMS_MSG_PING_STATE_CHANGED:
         {
            PingDataMsgBody *pingInfo = (PingDataMsgBody *) (msg + 1);
            // Update MDM with data from ping.
            processPingStateChanged_dev2(msg);
            if (cmsUtl_strcmp(pingInfo->diagnosticsState, MDMVS_PING_INPROGRESS))
            {
               // ping is finished, publish an update to sys_directory, which
               // will cause tr69c to be notified).
               publishDiagCompleteMsg(msgHandle, msg->type);
            }
            break;
         }

         case CMS_MSG_STOP_PING_DIAG:
            processStopPingDiag_dev2();
            break;

         case CMS_MSG_START_TRACERT_DIAG:
            processStartTracertDiag_dev2(msgHandle, msg);
            break;

         case CMS_MSG_TRACERT_STATE_CHANGED:
         {
            TracertDataMsgBody *tracertInfo = (TracertDataMsgBody *)(msg + 1);
            // Update MDM with data from traceroute.
            processTracertStateChanged_dev2(msg);
            // traceroute uses MDMVS_REQUESTED to mean in_progress.
            if (cmsUtl_strcmp(tracertInfo->diagnosticsState, MDMVS_REQUESTED))
            {
               // traceroute is finished, publish an update to sys_directory,
               // which will cause tr69c to be notified.
               publishDiagCompleteMsg(msgHandle, msg->type);
            }
            break;
         }

         case CMS_MSG_STOP_TRACERT_DIAG:
            processStopTracertDiag_dev2();
            break;

         case CMS_MSG_START_DOWNLOAD_DIAG:
            processStartDownloadDiag_dev2(msgHandle, msg);
            break;

         case CMS_MSG_DOWNLOAD_DIAG_COMPLETE:
            processDownloadDiagComplete_dev2();
            // publish an update to sys_directory, which will cause tr69c
            // to be notified.
            publishDiagCompleteMsg(msgHandle, msg->type);
            break;

         case CMS_MSG_STOP_DOWNLOAD_DIAG:
            processStopDownloadDiag_dev2();
            break;

         case CMS_MSG_START_UPLOAD_DIAG:
            processStartUploadDiag_dev2(msgHandle, msg);
            break;

         case CMS_MSG_UPLOAD_DIAG_COMPLETE:
            processUploadDiagComplete_dev2();
            // publish an update to sys_directory, which will cause tr69c
            // to be notified.
            publishDiagCompleteMsg(msgHandle, msg->type);
            break;

         case CMS_MSG_STOP_UPLOAD_DIAG:
            processStopUploadDiag_dev2();
            break;

         case CMS_MSG_START_UDPECHO:
            processStartUdpecho_dev2(msg);
            break;

         case CMS_MSG_STOP_UDPECHO:
            processStopUdpecho_dev2();
            break;

         case CMS_MSG_START_UDPECHO_DIAG:
            processStartUdpechoDiag_dev2(msgHandle, msg);
            break;

         case CMS_MSG_UDPECHO_DIAG_COMPLETE:
            processUdpechoDiagComplete_dev2();
            // publish an update to sys_directory, which will cause tr69c
            // to be notified.
            publishDiagCompleteMsg(msgHandle, msg->type);
            break;

         case CMS_MSG_STOP_UDPECHO_DIAG:
            processStopUdpechoDiag_dev2();
            break;

         case CMS_MSG_SPDSVC_DIAG_EVENT:
            // Publish this key to sys_directory, which will cause websockd
            // to be notified.
            publishDiagCompleteMsg(msgHandle, msg->type);
            break;

         case CMS_MSG_SPDSVC_DIAG_COMPLETE:
            processSpeedServiceComplete();
            // Actually, nobody subscribes to this key right now, but
            // publish it anyways in case someone does in the future.
            publishDiagCompleteMsg(msgHandle, msg->type);
            break;

#ifdef DMP_DEVICE2_IPLAYERCAPACITYTEST_1
         case CMS_MSG_START_OBUDPST:
            processStartUdpst_dev2(msg);
            break;
            
         case CMS_MSG_STOP_OBUDPST:
            processStopUdpst_dev2();
            break;

         case CMS_MSG_OBUDPST_DIAG_COMPLETE:
            processUdpstDiagComplete_dev2();
            publishDiagCompleteMsg(msgHandle, msg->type);
            break;
#endif

#ifdef DMP_DEVICE2_SERVERSELECTIONDIAG_1
         case CMS_MSG_START_SERVERSELECTION_DIAG:
            processStartServerSelection_dev2(msg);
            break;

         case CMS_MSG_STOP_SERVERSELECTION_DIAG:
            processStopServerSelection_dev2();
            break;

         case CMS_MSG_SERVERSELECTION_DIAG_COMPLETE:
            processServerSelectionDiagComplete_dev2();
            publishDiagCompleteMsg(msgHandle, msg->type);
            break;
#endif

         case CMS_MSG_SUBSCRIBE_EVENT:
            // dsl_md will subscribe to PPPXTM lock inside interface stack,
            // but the reply/response will come here.
            processSubscribeEventMsg(msg);
            break;

         case CMS_MSG_NOTIFY_EVENT:
            processNotifyEventMsg(msg);
            break;

         case CMS_MSG_APP_LAUNCHED:
         case CMS_MSG_APP_TERMINATED:
         case CMS_MSG_CONFIG_WRITTEN:
            break;

         default:
            bcmuLog_error("cannot handle msg type 0x%x from %d (flags=0x%x)",
                         msg->type, msg->src, msg->flags.all);
            break;
         }

         CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
      }  /* end of if (FD_ISSET(commFd, &readFds)) */
   }

   return exitCode;
}


/* Process any periodic tasks needed by dsl_ssk.
 */
void processPeriodicTask()
{
   /* nothing needed right now, but probably will in the future. */
   return;
}


void processSubscribeEventMsg(const CmsMsgHeader *msg)
{
   bcmuLog_notice("Entered: src=%d req=%d resp=%d event=%d wordData=%d dataLength=%d",
                 msg->src, msg->flags_request, msg->flags_response,
                 msg->flags_event, msg->wordData, msg->dataLength);
                 
   if ((msg->flags_response == 1) &&
       (msg->wordData == BCMRET_METHOD_NOT_SUPPORTED))
   {
      // This happens in RDK environment where the json_hal_server does not
      // provide a subscribeEvent callback.  Just ignore it.
      return;
   }

   // The only time it makes sense for us to recieve this message is a
   // response to a subscribe of KeyValue event type from dsl_hal_thread or
   // dsl_md.  Reject everything else.
   if ((msg->flags_response == 0) ||
       (msg->wordData != PUBSUB_EVENT_KEY_VALUE))
   {
     bcmuLog_error("failed entry check! flags_response=%d wordData=%d",
                   msg->flags_response, msg->wordData);
     // caller will free msg.
     return;
   }
   
   if ((msg->src != EID_DSL_HAL_THREAD) && (msg->src != EID_DSL_MD))
   {
      bcmuLog_error("Unexpected msg src, got %d", msg->src);
      // caller will free msg.
      return;
   }

   processKeyValueEvent(msgHandle, msg);
   return;
}


void processNotifyEventMsg(const CmsMsgHeader *msg)
{
   bcmuLog_notice("Entered: wordData=%d dataLength=%d",
                  msg->wordData, msg->dataLength);

   if (msg->wordData != PUBSUB_EVENT_KEY_VALUE)
   {
      bcmuLog_error("Unsupported event type %d", msg->wordData);
      // caller will free msg.
      return;
   }

   processKeyValueEvent(msgHandle, msg);
   return;
}


void updateLinkStatus_dev2(const char *intfName __attribute__((unused)))
{
   // diag_ssk does not have any link status to update, but need to provide
   // this stub for libssk_util.so
   return;
}

