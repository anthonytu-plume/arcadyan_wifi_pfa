/***********************************************************************
 *
 *  Copyright (c) 2007  Broadcom Corporation
 *  All Rights Reserved
 *
 * <:label-BRCM:2007:proprietary:standard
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
 * :>
 *
 ************************************************************************/
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <pwd.h>
#include <stdarg.h>
#include <errno.h>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/select.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <netdb.h>
#include "cms.h"
#include "cms_util.h"
#include "cms_core.h"
#include "cms_msg.h"
#include "cms_msg_pubsub.h"
#include "prctl.h"
#include "cms_boardcmds.h"
#include "cms_boardioctl.h"
#include "bcm_flashutil.h"
#include "bcm_fsutils.h"
#include "bcm_boardutils.h"
#include "bcm_ulog.h"
#include "../oal.h"
#include "../event_interest.h"

/* from main.c */
extern UBOOL8 keepLooping;
extern SINT32 shmId;
extern UBOOL8 useConfiguredLogLevel;
extern SINT32 sync_smd_pid;


/* small hack, use the send and receive function in the oal layer of the msg lib. */
extern CmsRet oalMsg_send(SINT32 fd, const CmsMsgHeader *buf);
extern CmsRet oalMsg_receive(SINT32 fd, CmsMsgHeader **buf, UINT32 *timeout);
extern CmsRet oalMsg_receive_with_fd(SINT32 fd, CmsMsgHeader **buf, SINT32 *received_fd, UINT32 *timeout);



/** Max number of milliseconds between the communications socket connect and
 *  getting the APP_LAUNCHED message.
 */
#define CONNECT_TO_LAUNCH_MSG_TIMEOUT  200


/** Max number of milliseconds between the launch of the app and getting the
 *  APP_LAUNCHED message.
 */
#define LAUNCH_TO_LAUNCH_CONF_TIMEOUT  (2 * MSECS_IN_SEC)

/** Max time (in milliseconds) to wait for an app to terminate.
 */
#define SMD_TERMINATE_TIMEOUT   (5 * MSECS_IN_SEC)


/*!\enum DlsState
 * \brief States of a dynamically launched process, used in DlsInfo.state.
 */
typedef enum
{
   DLS_NOT_RUNNING=0,  /**< not running */
   DLS_LAUNCHED=1,     /**< launched, but waiting for confirmation */
   DLS_RUNNING=2,      /**< fully up and running. */
   DLS_TERMINATE_REQUESTED=3 /**< Requested termination, but waiting for confirmation. */

} DlsState;


/** Maximum length of optional arguments to a dynamically launched app. */
#define DLS_OPT_ARGS_LENGTH   256


/** Metadata for the linked list of messages queued for a destination that
 *  has not yet drained them (see queueMsg()).  Keeping head/tail/depth/bytes
 *  here lets queueMsg() enqueue and enforce its size cap in O(1) instead of
 *  walking the list on every call.
 */
typedef struct
{
   CmsMsgHeader  *head;   /**< first queued message, or NULL if the queue is empty. */
   CmsMsgHeader  *tail;   /**< last queued message, or NULL if the queue is empty. */
   UINT32         depth;  /**< number of messages currently queued. */
   UINT32         bytes;  /**< total bytes (sizeof(CmsMsgHeader)+dataLength of each
                            *   queued message) currently queued. */
} MsgQueueInfo;


/** This structure contains dynamic information about a dynamically
 *  launched process.  Static information is contained in the CmsEntityInfo
 *  structure.
 */
typedef struct
{
   DlistNode      dlist;    /** handle for doubly-linked list */
   const CmsEntityInfo *eInfo;    /**< Pointer to entity info entry */
   DlsState       state;    /**< Current state of this dynamically launched process. */
   SINT32         serverFd; /**< Server/listening socket fd */
   SINT32         serverFd2; /**< Server/listening socket fd for https connection */
   SINT32         commFd;   /**< Unix domain socket file
                             *   descriptor on the smd process for
                             * ipc of asynchnorous events with the
                             * application process.
                             */
   SINT32         responseFd; /**< Unix domain socket file
                             *   descriptor on the smd process for
                             * ipc of response messages with the
                             * application process.
                             */
   SINT32          pid;          /**< pid of the app */
   CmsEntityId     specificEid;  /**< if this app can have multiple instances, combined pid and eid */
   CmsMsgHeader    cachedRequest;  /**<cache the last cms request sent from this process, if both request and useResponseFd bit is set in that request. */
   SINT32          numEventInterestRequested; /**< number of event interests requested by this app */
   MsgQueueInfo    msgQueue; /**< queue of messages waiting to be delivered to this app. */
   char   optArgs[DLS_OPT_ARGS_LENGTH];  /**< additional dynamic args, usually sent in by restart msg */

} DlsInfo;



/** external data **/
extern SINT32        shmId;
extern SINT32        maxFd;

/** dlsInfoHead is the head of a doubly linked list of DlsInfo structs.
 * 
 * See cms_dlist.h
 */
DLIST_HEAD(dlsInfoHead);
static UINT32 lastMsgConnWarnThresh = BCM_MSG_CONN_WARNING_THRESHOLD;


SINT32   commFdServer = CMS_INVALID_FD;         /* SMD Unix domain IPC listening socket fd asynchronous events */
fd_set readFdsMaster;


/** private data **/

#define SMD_ZOMBIE_CHECK_INTERVAL       (30 * MSECS_IN_SEC)

DlsInfo *shutdownSourceDinfo=NULL;

// See also SSK_SHUTDOWN_SLEEP_SECS
#define SMD_SHUTDOWN_SLEEP_SECS  10

static UINT32 isDataModelDevice2=0;

/** private functions **/
static CmsRet initDls(UINT32 stage);
static void cleanupDls(void);
static DlsInfo *insertDlsInfoEntry(CmsEntityId eid);
SINT32 initInetServerSocket(SINT32 domain, SINT32 port, SINT32 type, SINT32 backlog);
static CmsRet initUnixDomainServerSocket(SINT32 *commFdServer);
static void initLoggingFromConfig(UINT32 logSettings);

static DlsInfo *validateAppLaunchedMsg(const CmsMsgHeader *msg, int fd);
static void processLaunchConfirmation(DlsInfo *dInfo);
static DlsInfo *getExistingDlsInfo(CmsEntityId eid);
static DlsInfo *getNewDlsInfo(CmsEntityId eid);
static DlsInfo *getDlsInfo(CmsEntityId eid);
static DlsInfo *getExistingDlsInfoByGenericEidAndPid(CmsEntityId genericEid, SINT32 pid);
static DlsInfo *getDlsInfoByServerFd(SINT32 serverFd);
static DlsInfo *getDlsInfoByCommFd(SINT32 commFd);

static CmsRet getPathToApp(const char *name, char *buf, UINT32 len);

static void launchApp(DlsInfo *appInfo);
static void terminateApp(DlsInfo **appInfo);
static void createAppTerminatedMsg(CmsEntityId eid, SINT32 sigNum, SINT32 exitCode);
CmsRet terminateAppWithMsg(DlsInfo *dInfo);
static void collectApp(DlsInfo **appInfo);
static void collectZombies(void);

static void sendMessageByState(DlsInfo *dInfo, CmsMsgHeader **msg);
static void routeMessage(CmsMsgHeader **msg);
static void distributeEventMessage(CmsMsgHeader **msg, const DlsInfo *srcDInfo);

static void processMessage(DlsInfo *dInfo, CmsMsgHeader **msg);
static void processRegisterEventInterest(DlsInfo *dInfo, CmsMsgHeader **msg, UBOOL8 positive);
static void stopApp(CmsEntityId specificEid);
static SINT32 startApp(CmsEntityId eid, const char *args, UINT32 argsLength);
static void processStartAppMsg(DlsInfo *dInfo, CmsMsgHeader **msg);
static void processRestartAppMsg(DlsInfo *dInfo, CmsMsgHeader **msg);
static void processStopAppMsg(DlsInfo *dInfo, CmsMsgHeader **msg);
static void processMsgSimpleFooter(DlsInfo *dInfo, CmsRet rv, CmsMsgHeader **msg);
static void processIsAppRunning(DlsInfo * dInfo, CmsMsgHeader **msg);
static void processIsAppActive(DlsInfo * dInfo, CmsMsgHeader **msg);
static void processGetShmId(DlsInfo * dInfo, CmsMsgHeader **msg);
static void processDumpEidInfo(DlsInfo * dInfo, CmsMsgHeader **msg);
static void processDumpMsgConnections(DlsInfo * dInfo, CmsMsgHeader **msg);
static void processTerminateMsg(DlsInfo * dInfo, CmsMsgHeader **msg);
static void queueMsg(DlsInfo *dInfo, CmsMsgHeader **msg);
static CmsRet sendResponse(DlsInfo *dInfo, const CmsMsgHeader *msg);

/* Helper functions for oal_processEvents */
static void handleServerSocketActivity(SINT32 fd);
static void handleCommFdSocketActivity(SINT32 fd);
static void handleCommFdServerAccept(void);
static void checkAndCollectZombies(void);



CmsRet oalEvent_init(void)
{
   UINT32 stage = 1;
   CmsRet ret;

   interest_init();

   FD_ZERO(&readFdsMaster);

   /*
    * initialize my own Unix domain listening sockets for other apps to connect
    * to me.
    */
   ret = initUnixDomainServerSocket(&commFdServer);
   if (ret != CMSRET_SUCCESS)
   {
      return ret;
   }

   FD_SET(commFdServer, &readFdsMaster);
   UPDATE_MAXFD(commFdServer);


   /*
    * Initialize dynamic launch entries for the stage 1 apps.
    */
   if ((ret = initDls(stage)) != CMSRET_SUCCESS)
   {
      close(commFdServer);
      commFdServer = CMS_INVALID_FD;
      return ret;
   }

   return CMSRET_SUCCESS;

}  /* End of oalEvent_init() */


CmsRet initDls(UINT32 stage)
{
   DlsInfo *dInfo=NULL;
   const CmsEntityInfo *eInfo;
   char fullPath[CMS_MAX_FULLPATH_LENGTH]={0};

   /*
    * Populate dlsInfo dlist in stages because a side effect of adding
    * an entry in the dlist is that we start monitoring the server fd
    * (if the app has one).  In stage 1, we only want to launch
    * ssk and let ssk finish initializing the MDM.  Once that is complete,
    * we can start monitoring server fd's and accepting connections from
    * other apps.  (This fixes a very small race condition where httpd may
    * connect to smd before ssk has finished initializing the MDM.)
    *
    * All apps which have server fd's or which are to be launched on boot
    * must be put into this list in this function.  Apps which are launched
    * via a request from the rcl handler functions will get an entry put in
    * for them on an as needed basis by smd.
    */


   /*
    * Go through the entire entityInfoArray from the first entity,
    * and look for entities that have the LAUNCH_IN_STAGE_1 flag set.
    * Doing it this way technically violates the information hiding of the
    * entityInfoArray, but now users do not have to modify this code when
    * they add a new entity.
    */
   eInfo = cmsEid_getFirstEntityInfo();

   if (stage == 1)
   {
      while (eInfo)
      {
         if ((eInfo->flags & EIF_LAUNCH_IN_STAGE_1) &&
             ((eInfo->path && cmsFil_isFilePresent(eInfo->path)) ||
              (CMSRET_SUCCESS == getPathToApp(eInfo->name, fullPath, sizeof(fullPath)-1))))
         {
            cmsLog_debug("inserting stage 1 entity: %s (0x%" PRIx64 ")", eInfo->name, eInfo->eid);
            dInfo = insertDlsInfoEntry(eInfo->eid);
            if (dInfo == NULL)
            {
               cmsLog_error("failed to initialize dInfo for %s", eInfo->name);
               return CMSRET_INTERNAL_ERROR;
            }
         }

         eInfo = cmsEid_getNextEntityInfo(eInfo);
      }
   }
   else
   {
      /* initialize stage 2 apps (which include the launch-on-boot apps) */
      while (eInfo)
      {
         if ((eInfo->flags & (EIF_LAUNCH_ON_BOOT|EIF_SERVER)) &&
             ((eInfo->path && cmsFil_isFilePresent(eInfo->path)) ||
              (CMSRET_SUCCESS == getPathToApp(eInfo->name, fullPath, sizeof(fullPath)-1)) ||
             ((eInfo->altPath && cmsFil_isFilePresent(eInfo->altPath))))) 
         {
            if ((dInfo = getExistingDlsInfo(eInfo->eid)) != NULL)
            {
               /*
                * A server app, such as tr69c, could have been launched
                * during ssk initialization of the MDM.  So if there is
                * a dInfo structure already, don't insert it again.
                */
               cmsLog_debug("dInfo entry for %s already inserted", eInfo->name);
            }
            else
            {
               cmsLog_debug("inserting stage 2 entity: %s (0x%" PRIx64 ")", eInfo->name, eInfo->eid);

               dInfo = insertDlsInfoEntry(eInfo->eid);
               if (dInfo == NULL)
               {
                  cmsLog_error("failed to initialize dInfo for %s", eInfo->name);
                  return CMSRET_INTERNAL_ERROR;
               }
            }
         }

         eInfo = cmsEid_getNextEntityInfo(eInfo);
      }
   
   } /* end of if (stage == 2) */

   return CMSRET_SUCCESS;
}


static void checkMsgConnWarnThresh()
{
   CmsTimestamp ts;
   DlsInfo *dInfo;
   UINT32 count=0;
   UINT32 newThresh;

   // Check 20% of the time
   cmsTms_get(&ts);
   if ((ts.sec % 5) != 0)
   {
      return;
   }

   dlist_for_each_entry(dInfo, &dlsInfoHead, dlist)
   {
      count++;
   }

   // print warning if we exceed the last warning threshold by 10%
   newThresh = lastMsgConnWarnThresh + (lastMsgConnWarnThresh / 10);
   if (count > newThresh)
   {
      bcmuLog_error("Possible msg conn (DlsInfo) leak, count=%d", count);
      processDumpMsgConnections(NULL, NULL);
      lastMsgConnWarnThresh = newThresh;
   }

   return;
}

/** Allocate a new DlsInfo entry for the given eid, initialize its
 *  fields, including creating server sockets if appropriate, and link it
 *  into the dlsInfo dlist.
 */
DlsInfo *insertDlsInfoEntry(CmsEntityId eid)
{
   SINT32 socketType;
   DlsInfo *dInfo;

   cmsLog_notice("Entered: eid=0x%" PRIx64, eid);

   if ((dInfo = cmsMem_alloc(sizeof(DlsInfo), ALLOC_ZEROIZE)) == NULL)
   {
      cmsLog_error("could not allocate DlsInfo for eid=0x%" PRIx64, eid);
      return NULL;
   }

   dInfo->eInfo = cmsEid_getEntityInfoAutoCreate(GENERIC_EID(eid));
   if (dInfo->eInfo == NULL)
   {
      cmsMem_free(dInfo);
      return NULL;
   }
   cmsLog_notice("new dInfo created at %p, generic eid=0x%" PRIx64 " flags=0x%x",
                dInfo, dInfo->eInfo->eid, dInfo->eInfo->flags);

   dInfo->state = DLS_NOT_RUNNING;
   dInfo->commFd = CMS_INVALID_FD;
   dInfo->responseFd = CMS_INVALID_FD;
   dInfo->serverFd = CMS_INVALID_FD;
   dInfo->serverFd2 = CMS_INVALID_FD;
   dInfo->pid = CMS_INVALID_PID;
   dInfo->cachedRequest.type = CMS_MSG_INVALID_TYPE;
   // Cannot set the specificEid yet because we do not know which thread in
   // a multi-threaded app will connect back to us..  When the app connects
   // to us, set specificEid in validateAppLaunchedMsg.

   if (dInfo->eInfo->flags & EIF_SERVER)
   {
      SINT32   domain;

      socketType = (dInfo->eInfo->flags & EIF_SERVER_TCP) ? SOCK_STREAM : SOCK_DGRAM;
      domain     = AF_INET;

#if defined(SUPPORT_IPV6)
      domain     = (dInfo->eInfo->flags & EIF_IPV6) ? AF_INET6 : AF_INET;
#endif
      dInfo->serverFd = initInetServerSocket(domain,
                                             dInfo->eInfo->port,
                                             socketType,
                                             dInfo->eInfo->backLog);
      if (dInfo->serverFd == CMS_INVALID_FD)
      {
         cmsMem_free(dInfo);
         return NULL;
      }
      else
      {
         cmsLog_debug("server socket for %s opened at port %d fd=%d",
                      dInfo->eInfo->name,
                      dInfo->eInfo->port,
                      dInfo->serverFd);

         FD_SET(dInfo->serverFd, &readFdsMaster);
         UPDATE_MAXFD(dInfo->serverFd);
      }

      if (eid == EID_HTTPD)
      {
         dInfo->serverFd2 = initInetServerSocket(domain,
                                                 HTTPD_PORT_SSL,
                                                 socketType,
                                                 dInfo->eInfo->backLog);
         if (dInfo->serverFd2 == CMS_INVALID_FD)
         {
            cmsMem_free(dInfo);
            return NULL;
         }
         else
         {
            cmsLog_debug("server socket for %s opened at port %d fd=%d",
                         dInfo->eInfo->name,
                         HTTPD_PORT_SSL,
                         dInfo->serverFd2);

            FD_SET(dInfo->serverFd2, &readFdsMaster);
            UPDATE_MAXFD(dInfo->serverFd2);
         }
      }
   }

   /* prepending to the head is equivalent to append to tail */
   dlist_prepend((DlistNode *) dInfo, &dlsInfoHead);

   /* make sure our DlsInfo list is not growing too much */
   checkMsgConnWarnThresh();

   return dInfo;
}


void oal_launchOnBoot(UINT32 stage)
{
   DlsInfo *dInfo;

   cmsLog_notice("stage=%d", stage);


   dlist_for_each_entry(dInfo, &dlsInfoHead, dlist)
   {
      if (((stage == 1) && (dInfo->eInfo->flags & EIF_LAUNCH_IN_STAGE_1)) ||
          ((stage == 2) && (dInfo->eInfo->flags & EIF_LAUNCH_ON_BOOT)))
      {
         CmsMsgHeader *msg;

         // Special case: tr69c and xmpp are launched using this mechanism only
         // in CMS mode.  In BDK mode, tr69c and xmpp are launched by tr69_md.
         if ((dInfo->eInfo->eid == EID_TR69C)   ||
             (dInfo->eInfo->eid == EID_TR69C_2) ||
             (dInfo->eInfo->eid == EID_XMPPC))
         {
            if (!cmsMdm_isCmsClassic())
            {
               cmsLog_notice("smd does not launch tr69c/xmpp in non-CMS mode.");
               continue;
            }
         }

         /*
          * queue a SYSTEM_BOOT message on the msg queue for the process.
          * this will be delivered to the process once is connects back to smd.
          */
         if (dInfo->eInfo->flags & EIF_MESSAGING_CAPABLE)
         {
            msg = (CmsMsgHeader *) cmsMem_alloc(sizeof(CmsMsgHeader), ALLOC_ZEROIZE);
            if (msg == NULL)
            {
               cmsLog_error("malloc of msg header failed.");
               break;
            }

            /* fill in the message */
            msg->type = CMS_MSG_SYSTEM_BOOT;
            msg->src = EID_SMD;
            msg->dst = dInfo->eInfo->eid;
            msg->flags_event = 1;

            /*
             * An app which was marked as launch-on-boot during stage 2 could
             * have been already launched during ssk's call to cmsMdm_init.
             * So must use sendMessageByState to deliver the message, which
             * will either queue or send the message depending on the app's state.
             */
            sendMessageByState(dInfo, &msg);
         }

         /* see comment above */
         if (dInfo->state == DLS_NOT_RUNNING)
         {
            launchApp(dInfo);
         }
         else if (dInfo->state == DLS_TERMINATE_REQUESTED)
         {
            /* Hmm, this is a weird situation.  Should we start another copy now? */
            cmsLog_error("app in terminate requested state.  launching app again?");
            launchApp(dInfo);
         }
      }
   }

   return;
}


void cleanupDls()
{
   DlsInfo *dInfo;

   while (dlist_empty(&dlsInfoHead) == 0)
   {
      dInfo = (DlsInfo *) dlsInfoHead.next;

      if (dInfo == shutdownSourceDinfo)
      {
         /* unlink it but don't close it since we need to send a response */
         dlist_unlink((DlistNode *) dInfo);
      }
      else if (dInfo->state == DLS_NOT_RUNNING)
      {
         dlist_unlink((DlistNode *) dInfo);

         if (dInfo->serverFd != CMS_INVALID_FD)
         {
            close(dInfo->serverFd);
            dInfo->serverFd = CMS_INVALID_FD;
         }

         if (dInfo->serverFd2 != CMS_INVALID_FD)
         {
            close(dInfo->serverFd2);
            dInfo->serverFd2 = CMS_INVALID_FD;
         }

         cmsMem_free(dInfo);
      }
      else
      {
         // App is running, terminate it, which will also free dInfo
         terminateApp(&dInfo);
      }
   }

   return;
}


void oalEvent_cleanup(void)
{
   cleanupDls();

   close(commFdServer);
   commFdServer = CMS_INVALID_FD;

   unlink(SMD_MESSAGE_ADDR);

   interest_cleanup();
}


void initLoggingFromConfig(UINT32 logSettings)
{
   CmsLogLevel level;
   CmsLogDestination dest;

   /* logSettings was constructed by getSmdLogSettingsFromConfig in ssk.c */
   level = (CmsLogLevel) (logSettings & 0xffff);
   dest = (CmsLogDestination) ((logSettings >> 16) & 0xffff);

   if (useConfiguredLogLevel)
   {
      cmsLog_setLevel(level);
   }

   cmsLog_setDestination(dest);
}


/**   This function contains the main select loop for smd.
 *
 */
CmsRet oal_processEvents(void)
{
   fd_set         readFds;
   SINT32         i;
   SINT32         rv;

   /* set our bit masks according to the master */
   readFds = readFdsMaster;

   /* pend, waiting for one or more fds to become ready */
   rv = select(maxFd+1, &readFds, NULL, NULL, NULL);

   // Ideally, we can just check for shutdown_in_progress here, but it would
   // be nice to handle CMS_MSG_TERMINATE so smd can try to shutdown
   // all the other apps gracefully.  (But maybe we don't have to do graceful
   // shutdown of all apps at all, not clear if it is really needed.)

   if (rv < 0)
   {
      if (errno != EINTR)
      {
         cmsLog_error("select returned %d errno=%d", rv, errno);
      }
      /* return success anyways, the main loop will call us again. */
      return CMSRET_SUCCESS;
   }
   else if (rv == 0)
   {
      /* timed out */
      return CMSRET_SUCCESS;
   }


   /* step through fds array and act on fds that are ready */
   for (i = 0; i < maxFd+1; i++)
   {
      if (!FD_ISSET(i, &readFds))
      {
         continue;
      }

      /* there is activity on fd 'i', now I need to figure out who owns fd 'i' */
      cmsLog_debug("fd %d is set", i);

      /* check for launching apps based on activity on server socket */
      handleServerSocketActivity(i);

      /* check for asynchronous messages on ipc comm sockets to the individual apps */
      handleCommFdSocketActivity(i);

      /* check for newly launched processes connecting back to smd */
      if (i == commFdServer)
      {
         handleCommFdServerAccept();
      }

      /* Check for and collect zombie processes */
      checkAndCollectZombies();

   }

   return CMSRET_SUCCESS;

}  /* End of oal_processEvents() */


/** Handle activity on server sockets (app launch requests).
 *
 * @param fd (IN) File descriptor that has activity
 */
static void handleServerSocketActivity(SINT32 fd)
{
   DlsInfo *dInfo = getDlsInfoByServerFd(fd);

   if (dInfo == NULL)
   {
      return;  /* Not a server socket we're tracking */
   }

   if (dInfo->state != DLS_NOT_RUNNING)
   {
      cmsLog_error("got activity on server socket while app %s is in state %d",
                   dInfo->eInfo->name, dInfo->state);
   }
   else
   {
      if (bcmUtl_isShutdownInProgress())
      {
         // stop inetd-style launch services if shutdown is in progress.
         cmsLog_notice("shutdownInProgress, do not launch %s and stop monitoring fd %d",
                       dInfo->eInfo->name, fd);
         FD_CLR(fd, &readFdsMaster);
      }
      else
      {
         /* launch the application process */
         cmsLog_debug("got activity on server socket %d for %s", dInfo->serverFd, dInfo->eInfo->name);
         launchApp(dInfo);
      }
   }
}


/** Handle activity on commFd sockets (asynchronous messages from apps).
 *
 * @param fd (IN) File descriptor that has activity
 */
static void handleCommFdSocketActivity(SINT32 fd)
{
   DlsInfo *dInfo = getDlsInfoByCommFd(fd);
   CmsMsgHeader *msg;
   CmsRet ret;

   if (dInfo == NULL)
   {
      return;  /* Not a comm socket we're tracking */
   }

   cmsLog_notice("detected message on fd %d from %s", dInfo->commFd, dInfo->eInfo->name);

   ret = oalMsg_receive(dInfo->commFd, &msg, NULL);
   if (ret == CMSRET_SUCCESS)
   {
      processMessage(dInfo, &msg);
   }
   else if (ret == CMSRET_DISCONNECTED)
   {
      CmsEntityId exitEid = dInfo->eInfo->eid;
      cmsLog_notice("detected exit of %s (pid=%d) on fd %d", dInfo->eInfo->name, dInfo->pid, dInfo->commFd);
      collectApp(&dInfo);
      if (exitEid == EID_SSK)
      {
         if (bcmUtl_isShutdownInProgress())
         {
            // normal system shutdown, just sleep here and wait for entire system to shut down.
            cmsLog_notice("ssk has died during system shutdown");
            sleep(SMD_SHUTDOWN_SLEEP_SECS);
            exit(0);
         }
         else
         {
            cmsLog_error("ssk has died unexpectedly!  smd must exit now!");
            exit(0);
         }
      }
   }
   else
   {
      if (bcmUtl_isShutdownInProgress())
      {
         // normal system shutdown, just sleep here and wait for entire system to shut down.
         sleep(SMD_SHUTDOWN_SLEEP_SECS);
         exit(0);
      }
      else
      {
         cmsLog_error("error on read from fd %d for %s", dInfo->commFd, dInfo->eInfo->name);
      }
   }
}



/** Handle new connections to commFdServer.
 */
static void handleCommFdServerAccept(void)
{
   struct sockaddr_un clientAddr;
   UINT32 sockAddrSize;
   SINT32 fd;
   SINT32 received_fd = CMS_INVALID_FD;
   CmsMsgHeader *msg=NULL;
   UINT32 timeout = CONNECT_TO_LAUNCH_MSG_TIMEOUT;
   CmsRet ret;
   DlsInfo *dInfo;

   sockAddrSize = sizeof(clientAddr);
   if ((fd = accept(commFdServer, (struct sockaddr *)&clientAddr, &sockAddrSize)) < 0)
   {
      cmsLog_error("accept IPC connection failed. errno=%d", errno);
      return;
   }

   cmsLog_notice("accepted new connection from app on fd %d", fd);

   /*
    * When a newly launched app calls cmsMsg_init(), that function will send
    * us an APP_LAUNCHED message to identify themselves and to confirm that my
    * launchApp really worked. At the same time, the app passes its responseFd
    * over this commFd using SCM_RIGHTS (ancillary data), establishing both the
    * general communication and response channels in a single connection step.
    * Apps which do not use the CMS messaging system, and therefore do not call
    * cmsMsg_init(), are marked as RUNNING immediately.
    */
   ret = oalMsg_receive_with_fd(fd, &msg, &received_fd, &timeout);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not receive launch msg, ret=%d", ret);
      goto error_cleanup;
   }

   dInfo = validateAppLaunchedMsg(msg, fd);
   if (NULL == dInfo)
   {
      goto error_cleanup;
   }

   cmsLog_notice("got APP_LAUNCHED from %s (generic eid=0x%" PRIx64 " specificEid=0x%" PRIx64 " pid=%d flags=0x%x) on fd=%d dInfo=%p",
                dInfo->eInfo->name, dInfo->eInfo->eid,
                dInfo->specificEid, dInfo->pid,
                dInfo->eInfo->flags, fd, dInfo);
   dInfo->commFd = fd;
   dInfo->responseFd = received_fd;

   cmsLog_notice("Both commFd=%d and responseFd=%d ready for %s, transitioning to RUNNING",
                dInfo->commFd, dInfo->responseFd, dInfo->eInfo->name);
   processLaunchConfirmation(dInfo);
   /* mwang_todo: stop launch conf timer */

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
   return;

error_cleanup:
   close(fd);
   if (received_fd >= 0) close(received_fd);
   CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
}


/** Check for and collect zombie processes.
 */
static void checkAndCollectZombies(void)
{
   static CmsTimestamp lastZombieCheckTs = {0, 0};
   CmsTimestamp nowTs;

   /*
    * Has it been SMD_ZOMBIE_CHECK_INTERVAL ms since we checked for Zombies?
    * Zombies occur when an app launched by smd does not create a
    * CMS Message handle/pipe back to smd.  As a result, smd does not
    * know if it exits.  I don't want to wake up smd just to check for
    * zombies because it will affect performance benchmarks, so only check
    * if smd is already awake doing other stuff.
    */
   cmsTms_get(&nowTs);
   if (SMD_ZOMBIE_CHECK_INTERVAL < cmsTms_deltaInMilliSeconds(&nowTs, &lastZombieCheckTs))
   {
      cmsTms_get(&lastZombieCheckTs);
      if (!bcmUtl_isShutdownInProgress())
      {
         collectZombies();
      }
   }
}


/** Verify that this message is a good APP_LAUNCHED message
 *
 * @return dlsInfo if the message is good.
 */
DlsInfo *validateAppLaunchedMsg(const CmsMsgHeader *msg, int fd)
{
   DlsInfo *dInfo;
   struct ucred peercred;
   socklen_t credlen = sizeof(peercred);
#ifdef SUPPORT_NETAPP_RESTRICT
   struct passwd *pwd = NULL;
#endif

   /* this must be the first message */
   if (msg->type != CMS_MSG_APP_LAUNCHED || msg->dst != EID_SMD)
   {
      cmsLog_error("wrong message type (0x%x) or dst eid (0x%" PRIx64 ")",
                   msg->type, msg->dst);
      return NULL;
   }

   /* Bind self-asserted EID/pid to kernel-verified peer credentials */
   if (getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &peercred, &credlen) != 0 ||
       (SINT32)peercred.pid != (SINT32)msg->wordData ||
#ifdef SUPPORT_NETAPP_RESTRICT
       (peercred.uid != 0 && 
         !((pwd = getpwnam("netuser")) != NULL && peercred.uid == pwd->pw_uid && 
         (GENERIC_EID(msg->src) == EID_DHCP6C || GENERIC_EID(msg->src) == EID_DNSMASQ))))
#else
       peercred.uid != 0)
#endif
   {
      cmsLog_error("SO_PEERCRED mismatch: claimed eid=0x%" PRIx64 " pid=%d",
                   msg->src, msg->wordData);
      return NULL;
   }

    cmsLog_notice("new connection from src=0x%" PRIx64 " (pid=%d)",
                  msg->src, msg->wordData);

    // If this app was launched by smd, there should be an existing dInfo
    // entry with this generic EID and pid.  Note that we cannot match
    // against a specificEid because we did not set the specificEid when we
    // created the dInfo.
    dInfo = getExistingDlsInfoByGenericEidAndPid(GENERIC_EID(msg->src),
                                                 (SINT32)msg->wordData);
    if (dInfo == NULL)
    {
       // This app was started by command line or something else (not smd),
       // so in most cases, we will create a new DlsInfo for it.  However,
       // there is a hacky special case for sysmgmt_md where we queued a
       // msg for sysmgmt_md in a DlsInfo because sysmgmt_md has not connected
       // to smd yet, so we also need to look in the existing DlsInfo entries.
       dInfo = getDlsInfo(GENERIC_EID(msg->src));

       // It would be nice to store the pid of this app even if it was not
       // launched by smd, but existing logic uses (dInfo->pid != 0) to
       // determine if the app was launched by smd or not.
       // dInfo->pid = (SINT32) msg->wordData;
    }

    if (dInfo == NULL)
    {
       cmsLog_error("Could not get DlsInfo struct for eid=0x%" PRIx64 " pid=%d",
                    msg->src, msg->wordData);
       return NULL;
    }

    // If this was not a pre-defined EID, then we don't know if it is
    // multi-instance/thread until now.  Set (or don't set) the
    // MULTI_INSTANCE_OR_THREAD flag and clear the NEW_AUTO_CREATE flag so we
    // "freeze" the setting.
    if (dInfo->eInfo->flags & EIF_NEW_AUTO_CREATE)
    {
       CmsEntityInfo *wr_eInfo = (CmsEntityInfo *) dInfo->eInfo;  // overcome const eInfo ptr
       wr_eInfo->flags &= ~EIF_NEW_AUTO_CREATE;  // clear the flag
       if (THREAD_ID_IN_EID(msg->src) != 0)
       {
          cmsLog_notice("EID 0x%" PRIx64 " is a MULTI_INSTANCE_OR_THREAD eid, got msg from 0x%" PRIx64,
                        GENERIC_EID(msg->src), msg->src);
          wr_eInfo->flags |= EIF_MULTIPLE_INSTANCES_OR_THREADS;
       }
    }

    // At this point, we know the MULTIPLE_INSTANCES_OR_THREADS flag has been
    // definitively set (or not set), check for consistency.
    if (dInfo->eInfo->flags & EIF_MULTIPLE_INSTANCES_OR_THREADS)
    {
       if (THREAD_ID_IN_EID(msg->src) == 0)
       {
          cmsLog_error("EID 0x%" PRIx64 " is a MULTI_INSTANCE_OR_THREAD eid, but got connection from 0x%" PRIx64,
                       dInfo->eInfo->eid, msg->src);
          return NULL;
       }
       dInfo->specificEid = msg->src;
    }
    else
    {
       if (THREAD_ID_IN_EID(msg->src) != 0)
       {
          cmsLog_error("EID 0x%" PRIx64 " is NOT a MULTI_INSTANCE_OR_THREAD eid, but got connection from 0x%" PRIx64,
                       dInfo->eInfo->eid, msg->src);
          return NULL;
       }
    }

   /* We should not already have a commfd to this app */
   if (dInfo->commFd != CMS_INVALID_FD)
   {
      // Check if old FD is still active in the select() set
      if (FD_ISSET(dInfo->commFd, &readFdsMaster))
      {
         // Old FD is still active, this is a real duplicate connection
         cmsLog_error("dInfo for %s already has active commFd %d, ignore this one",
                       dInfo->eInfo->name, dInfo->commFd);
         return NULL;
      }
      else
      {
         // Old FD is stale (not in select set), replace it with new connection
         cmsLog_notice("Replacing stale commFd=%d with new connection for %s (eid=0x%" PRIx64 ")",
                       dInfo->commFd, dInfo->eInfo->name, msg->src);
         close(dInfo->commFd);
         dInfo->commFd = CMS_INVALID_FD;  // Will be set by caller
         if (dInfo->responseFd != CMS_INVALID_FD)
         {
            close(dInfo->responseFd);
            dInfo->responseFd = CMS_INVALID_FD;
         }
      }
   }

   return dInfo;
}


/** Now that an app has confirmed its launch, send any queued messages we have
 *  waiting for it.
 */
void processLaunchConfirmation(DlsInfo *dInfo)
{
   CmsMsgHeader *msg;

   dInfo->state = DLS_RUNNING;
   cmsLog_notice("%s eid=0x%" PRIx64 " (specific eid=0x%" PRIx64 ") transitioning to state=%d",
                dInfo->eInfo->name, dInfo->eInfo->eid, dInfo->specificEid, dInfo->state);

   /* Start monitoring this fd. Note: This check is defensive programming.
    * processLaunchConfirmation() should only be called once per app, so the fd
    * should never already be in readFdsMaster, but we check anyway for safety.
    */
   if (!FD_ISSET(dInfo->commFd, &readFdsMaster))
   {
      FD_SET(dInfo->commFd, &readFdsMaster);
      UPDATE_MAXFD(dInfo->commFd);
      cmsLog_debug("Added commFd=%d to readFdsMaster for %s", dInfo->commFd, dInfo->eInfo->name);
   }
   else
   {
      cmsLog_error("UNEXPECTED: commFd=%d already in readFdsMaster for %s", dInfo->commFd, dInfo->eInfo->name);
   }

   while ((msg = dInfo->msgQueue.head) != NULL)
   {
      dInfo->msgQueue.head = (CmsMsgHeader *) msg->next;
      msg->next = 0L;
      cmsLog_debug("sending queued msg 0x%x", msg->type);
      oalMsg_send(dInfo->commFd, msg);

      CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
   }
   dInfo->msgQueue.tail = NULL;
   dInfo->msgQueue.depth = 0;
   dInfo->msgQueue.bytes = 0;
}


// validateAppLaunchedMsg calls this func to find a DlsInfo of an app
// launched by smd.
DlsInfo *getExistingDlsInfoByGenericEidAndPid(CmsEntityId genericEid, SINT32 pid)
{
   DlsInfo  *dInfo;

   dlist_for_each_entry(dInfo, &dlsInfoHead, dlist)
   {
      // Since the app was launched by smd, there will be a dInfo entry
      // with the pid and the generic EID that was launched.
      if ((dInfo->pid == pid) &&
          (dInfo->eInfo->eid == genericEid))
      {
         if (dInfo->eInfo->flags & EIF_MULTIPLE_INSTANCES_OR_THREADS)
         {
            // smd could have launched multiple instances of this app, so
            // only return the one that has not connected yet.
            if (dInfo->specificEid == 0)
            {
               return dInfo;
            }
         }
         else
         {
            return dInfo;
         }
      }
   }

   return NULL;
}


DlsInfo *getExistingDlsInfo(CmsEntityId eid)
{ 
   DlsInfo  *dInfo;

   dlist_for_each_entry(dInfo, &dlsInfoHead, dlist)
   {
      if (dInfo->eInfo->flags & (EIF_MULTIPLE_INSTANCES_OR_THREADS))
      {
         /*
          * This entity can have multiple instances or threads, so must 
          * match on the specificEid field (which includes the threadId).
          */
         if (dInfo->specificEid == eid)
         {
            return dInfo;
         }

         // check for special case where the multi-instance/thread app was
         // launched by smd, but has not connected yet, so we have not set the
         // specificEid yet, but some app wants to find it by pid+genericEid.
         if (((dInfo->state == DLS_LAUNCHED) || (dInfo->state == DLS_RUNNING)) &&
             (dInfo->pid != 0) &&
             (dInfo->pid == (SINT32) PID_IN_EID(eid)))
         {
            return dInfo;
         }
      }
      else
      {
         if (dInfo->eInfo->eid == eid)
         {
            return dInfo;
         }
      }
   }

   return NULL;
}

DlsInfo *getNewDlsInfo(CmsEntityId eid)
{ 
   cmsLog_notice("Creating dynamically allocated dlsInfo for eid=0x%" PRIx64, eid);
   return (insertDlsInfoEntry(eid));
}

DlsInfo *getDlsInfo(CmsEntityId eid)
{ 
   DlsInfo  *dInfo;

   if ((dInfo = getExistingDlsInfo(eid)) != NULL)
   {
      return dInfo;
   }

   /*
    * this eid does not have an entry created at startup.  No problem.
    * create one now and add it to the list.
    */
   return getNewDlsInfo(eid);
}

DlsInfo *getDlsInfoByServerFd(SINT32 serverFd)
{ 
   DlsInfo  *dInfo;

   dlist_for_each_entry(dInfo, &dlsInfoHead, dlist)
   {
      if (dInfo->serverFd == serverFd ||
          dInfo->serverFd2 == serverFd)
      {
         return dInfo;
      }
   }

   return NULL;
}

DlsInfo *getDlsInfoByCommFd(SINT32 commFd)
{ 
   DlsInfo  *dInfo;

   dlist_for_each_entry(dInfo, &dlsInfoHead, dlist)
   {
      if (dInfo->commFd == commFd)
      {
         return dInfo;
      }
   }

   return NULL;
}



CmsRet getPathToApp(const char *name, char *buf, UINT32 len)
{
   char envPathBuf[BUFLEN_1024]={0};
   char rootDirBuf[CMS_MAX_FULLPATH_LENGTH]={0};
   UINT32 i=0;
   UINT32 envPathLen;
   SINT32 rc;
   char *start;
   CmsRet ret;

   ret = cmsUtl_getRunTimeRootDir(rootDirBuf, sizeof(rootDirBuf));
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsUtl_getRunTimeRootDir returns error ret=%d", ret);
      return ret;
   }

   rc = snprintf(envPathBuf, sizeof(envPathBuf), "%s", getenv("PATH"));
   if (rc >= (SINT32) sizeof(envPathBuf))
   {
      cmsLog_error("envPathBuf (size=%zu) is too small to hold PATH env %s",
                   sizeof(envPathBuf), getenv("PATH"));
      return CMSRET_RESOURCE_EXCEEDED;
   }

   envPathLen = strlen(envPathBuf);
   start = envPathBuf;

   while (i <= envPathLen)
   {
      if (envPathBuf[i] == ':' || envPathBuf[i] == '\0')
      {
         envPathBuf[i] = 0;
         rc = snprintf(buf, len, "%s%s/%s", rootDirBuf, start, name);
         if (rc >= (SINT32) len)
         {
            cmsLog_error("CMS_MAX_FULLPATH_LENGTH (%d) exceeded on path %s",
                         CMS_MAX_FULLPATH_LENGTH, buf);
            return CMSRET_RESOURCE_EXCEEDED;
         }

         if (cmsFil_isFilePresent(buf))
         {
            return CMSRET_SUCCESS;
         }
         i++;
         start = &(envPathBuf[i]);
      }
      else
      {
         i++;
      }
   }

   cmsLog_debug("not found==>%s", name);
   return CMSRET_OBJECT_NOT_FOUND;
}


void launchApp(DlsInfo *dInfo)
{
   SpawnProcessInfo     spawnInfo;
   SpawnedProcessInfo   procInfo;
   char                 exeBuf[CMS_MAX_FULLPATH_LENGTH]={0};
   char                 argsBuf[BUFLEN_1024]={0};
   CmsRet               ret;

   // clear these fields in case we are re-using an existing one
   dInfo->pid = CMS_INVALID_PID;
   dInfo->specificEid = 0;

   // TODO: this is a hack! in BDK, during bootup, ssk might send out a
   // PUBSUB interface event to sys_directory, which will be initially handled
   // by sysmgmt_md.  But smd should not dynamically launch sysmgmt_md.  Smd
   // should just return here so the msg will be queued in sysmgmt_md's dInfo
   // struct and delivered to sysmgmt_md when it connects to smd.
   if (dInfo->eInfo->eid == EID_SYSMGMT_MD)
   {
      cmsLog_notice("do not launch 0x%" PRIx64 ", wait for it to connect (dInfo=%p)",
                   dInfo->eInfo->eid, dInfo);
      return;
   }

   if (isDataModelDevice2 &&
       (dInfo->eInfo->flags & EIF_USE_ALTPATH_FOR_TR181))
   {
      cmsLog_debug("Detected EIF_USE_ALTPATH_FOR_TR181 flag, altpath=%s",
                    dInfo->eInfo->altPath);
      if (dInfo->eInfo->altPath)
      {
         snprintf(exeBuf, sizeof(exeBuf), "%s", dInfo->eInfo->altPath);
      }
      else
      {
         cmsLog_error("altPath is NULL!  app %s not launched", dInfo->eInfo->name);
         return;
      }
   }
   else if (dInfo->eInfo->path)
   {
      snprintf(exeBuf, sizeof(exeBuf), "%s", dInfo->eInfo->path);
   }
   else
   {
      if (CMSRET_SUCCESS != getPathToApp(dInfo->eInfo->name, exeBuf, sizeof(exeBuf)-1))
      {
         cmsLog_error("Could not find requested app %s (eid=0x%" PRIx64 "), not launched!",
               dInfo->eInfo->name, dInfo->eInfo->eid);
         return;
      }
   }

   if (dInfo->eInfo->flags & EIF_MDM)
   {
      snprintf(argsBuf, sizeof(argsBuf), "-m %d", shmId);
   }

   if (dInfo->eInfo->runArgs)
   {
      UINT32 alen = strlen(argsBuf);
      if (alen > 0)
      {
         snprintf(&argsBuf[alen], sizeof(argsBuf)-alen, " %s", dInfo->eInfo->runArgs);
      }
      else
      {
         snprintf(argsBuf, sizeof(argsBuf), "%s", dInfo->eInfo->runArgs);
      }
   }
   
   if (dInfo->eInfo->eid == EID_PPP)
   {
      memset(argsBuf, 0, sizeof(argsBuf));
   }
   
   if (dInfo->optArgs[0] != 0)
   {
      UINT32 index, remaining, wrote;

      index = strlen(argsBuf);
      remaining = sizeof(argsBuf) - index;
      wrote = snprintf(&(argsBuf[index]), remaining, " %s", dInfo->optArgs);
      if (wrote >= remaining)
      {
         cmsLog_error("args buf overflow, wrote=%d remaining=%d (%s)", wrote, remaining, argsBuf);
         /* the app will probably not start correctly because the command line
          * is messed up.  All we can do is report it at this point.  */
      }
   }

   memset(&spawnInfo, 0, sizeof(spawnInfo));

   spawnInfo.exe = exeBuf;
   spawnInfo.args = argsBuf;
   spawnInfo.spawnMode = SPAWN_AND_RETURN;
   spawnInfo.stdinFd = 0;
   spawnInfo.stdoutFd = 1;
   spawnInfo.stderrFd = 2;
   spawnInfo.serverFd = dInfo->serverFd;
   spawnInfo.serverFd2 = dInfo->serverFd2;
   spawnInfo.maxFd = maxFd;
   spawnInfo.inheritSigint = TRUE;

   memset(&procInfo, 0, sizeof(procInfo));

   cmsLog_debug("spawning %s args %s", spawnInfo.exe, spawnInfo.args);
   ret = prctl_spawnProcess(&spawnInfo, &procInfo);
   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("could not spawn child %s args %s", exeBuf, argsBuf);
      /* smd timer will detect the child is not running */
   }
   else
   {
      dInfo->pid = procInfo.pid;
      // For multi-instance/thread apps, we cannot set specificEid yet because
      // we don't know which thread will connect back to us.  Must wait until
      // validateAppLaunchedMsg()

      /* why not set specificEid to the generic eid when the app does not support multiple instances?
       * It will reduce a lot of checking elsewhere in the code.
       */
       
      cmsLog_notice("%s launched, genericEid=0x%" PRIx64 " pid=%d (dInfo=%p)",
                    dInfo->eInfo->name, dInfo->eInfo->eid, dInfo->pid, dInfo);

      /* calling "rtpolicy" to config apps individually */
      snprintf(argsBuf, sizeof(argsBuf), "rtpolicy_bg auto proc %s 2>&1", dInfo->eInfo->name);
      prctl_runCommandInShellBlocking(argsBuf);
   }


   if (dInfo->eInfo->flags & EIF_MESSAGING_CAPABLE)
   {
      dInfo->state = DLS_LAUNCHED;
   }
   else
   {
      cmsLog_debug("%s is not message capable, mark it as RUNNING without conf.", dInfo->eInfo->name);
      dInfo->state = DLS_RUNNING;
   }

   /* once we launch an app, stop monitoring its fd */
   if (dInfo->eInfo->flags & EIF_SERVER)
   {
      FD_CLR(dInfo->serverFd, &readFdsMaster);
      if (dInfo->eInfo->eid == EID_HTTPD)
         FD_CLR(dInfo->serverFd2, &readFdsMaster);
   }

   return;
}


/** Terminate and collect the app.
 * 
 *  This is a synchronous function, meaning that it will not return until the app
 *  has been collected and data structures cleaned up.  This function must not
 *  return before everything has been cleaned up because the caller may immediately
 *  start the same app, so we could possibly have one app on the way out and
 *  the same app being launched, confusion could result.  So play it safe (at the
 *  expense of some lag time) and make sure the app is fully exited and cleaned
 *  up before returning from here.
 */
void terminateApp(DlsInfo **dInfo)
{
   CmsRet ret=CMSRET_TIMED_OUT;

   cmsLog_notice("name=%s pid=%d state=%d", (*dInfo)->eInfo->name, (*dInfo)->pid, (*dInfo)->state);

   if ((*dInfo)->state == DLS_NOT_RUNNING)
   {
      cmsLog_debug("app is not running, do nothing");
      return;
   }

   switch ( (*dInfo)->eInfo->eid )
   {
   case EID_PPP:
      /*
       * Special case for PPP.  SIGWINCH tells ppp to to erase its session info
       * from the persistent scratch pad.  Technically, we shouldn't do this
       * if the link goes down, but in practice, any impact on ppp reconnect
       * times will be overshadowed by DSL training.
       */
      prctl_signalProcess((*dInfo)->pid, SIGWINCH);
      break;

   case EID_VOICE:
      /*
       * Special case for voice. We want to reserve SIGTERM only
       * for case when voice is deinitilized through shell command
       * line (kill or reboot). For normal deinitialization we 
       * will apply other non-used signal.
       */
      prctl_signalProcess((*dInfo)->pid, SIGUSR1);
      break;

   default:
      /*
       * If app supports CMS_MSG_TERMINATE, send that message to it.
       * If that does not work, or app does not support that msg, then
       * terminate "forcefully", i.e. by signal.
       */
      if ((*dInfo)->eInfo->flags & EIF_MSG_TERMINATE)
      {
         ret = terminateAppWithMsg(*dInfo);
         if ((ret != CMSRET_SUCCESS) &&
             (bcmUtl_isShutdownInProgress() == FALSE))
         {
            cmsLog_error("%s returned error %d to CMS_MSG_TERMINATE.",
                  (*dInfo)->eInfo->name, ret);
         }
      }

      if (ret != CMSRET_SUCCESS)
      {
         if ((*dInfo)->pid != CMS_INVALID_PID)
         {
            cmsLog_notice("send SIGTERM to %s (pid=%d)",
                          (*dInfo)->eInfo->name, (*dInfo)->pid);
            prctl_terminateProcessForcefully((*dInfo)->pid);
         }
      }
      break;
   }

   collectApp(dInfo);

   return;
}


CmsRet terminateAppWithMsg(DlsInfo *dInfo)
{
   CmsMsgHeader msg = EMPTY_MSG_HEADER;
   CmsRet ret=CMSRET_TIMED_OUT;

   cmsLog_notice("Entered: eid=0x%" PRIx64 " name=%s", dInfo->eInfo->eid, dInfo->eInfo->name);

   msg.type = CMS_MSG_TERMINATE;
   msg.src = EID_SMD;
   msg.dst = (dInfo->eInfo->flags & (EIF_MULTIPLE_INSTANCES_OR_THREADS)) ?
                      dInfo->specificEid : dInfo->eInfo->eid;
   if (dInfo->eInfo->eid == EID_SSK)
   {
      // use an event to ssk so we don't have to wait for reply.
      msg.flags_event = 1;
      ret = CMSRET_SUCCESS;
   }
   else
   {
      msg.flags_request = 1;
   }

   if (CMSRET_SUCCESS == oalMsg_send(dInfo->commFd, &msg))
   {
      CmsMsgHeader *rxMsg=NULL;
      UINT32 timeout = SMD_TERMINATE_TIMEOUT;

      if (msg.flags_request)
      {
         if (CMSRET_SUCCESS == oalMsg_receive(dInfo->commFd, &rxMsg, &timeout))
         {
            ret = rxMsg->wordData;
            CMSMEM_FREE_BUF_AND_NULL_PTR(rxMsg);
         }
      }
   }

   return ret;
}


void createAppTerminatedMsg(CmsEntityId eid, SINT32 sigNum, SINT32 exitCode)
{
   CmsMsgHeader *msg;
   void *msgBuf;
   UINT32 msgDataLen = sizeof(appTermiatedMsgBody);
   appTermiatedMsgBody*appTerminatedMsg = NULL; 

   if (bcmUtl_isShutdownInProgress())
   {
      cmsLog_debug("shutdownInProgress, don't distribute msg for eid=0x%" PRIx64, eid);
      return;
   }

   cmsLog_debug("eid=0x%" PRIx64 ", signNum=%d, exitCode=%d", eid, sigNum, exitCode);

   if ((msgBuf = cmsMem_alloc(sizeof(CmsMsgHeader) + msgDataLen, ALLOC_ZEROIZE)) == NULL)
   {
      cmsLog_error("Could not allocate %zu bytes", sizeof(CmsMsgHeader) + msgDataLen);
      return;
   } 
   
   msg = (CmsMsgHeader *)msgBuf;
   msg->type = CMS_MSG_APP_TERMINATED;
   msg->flags_request = 0;
   msg->flags_response = 0;
   msg->flags_event = 1;
   msg->flags_bounceIfNotRunning = 1;
   msg->dataLength = msgDataLen;
   
   appTerminatedMsg = (appTermiatedMsgBody *) (msg + 1);
   appTerminatedMsg->eid = eid;
   appTerminatedMsg->sigNum = sigNum;
   appTerminatedMsg->exitCode = exitCode;
   

   distributeEventMessage(&msg, NULL);
   
   cmsLog_debug("Done distributeEventMessage CMS_MSG_APP_TERMINATED");

   return;
}


void collectApp(DlsInfo **dInfo)
{
   CollectProcessInfo collectInfo;
   SpawnedProcessInfo procInfo;
   CmsMsgHeader *msg;
   CmsRet ret;
   UBOOL8 done = FALSE;


   /*
    * Free any messages that are queued up for this app before
    * we (potentially) free the dInfo struct.
    */
   while ((msg = (*dInfo)->msgQueue.head) != NULL)
   {
      (*dInfo)->msgQueue.head = (CmsMsgHeader *) msg->next;
      msg->next = 0L;
      CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
   }
   (*dInfo)->msgQueue.tail = NULL;
   (*dInfo)->msgQueue.depth = 0;
   (*dInfo)->msgQueue.bytes = 0;


   if ((*dInfo)->commFd != CMS_INVALID_FD)
   {
      FD_CLR((*dInfo)->commFd, &readFdsMaster);
      close((*dInfo)->commFd);
      (*dInfo)->commFd = CMS_INVALID_FD;
   }

   if ((*dInfo)->responseFd != CMS_INVALID_FD)
   {
      /* No need to call FD_CLR on responseFd because it was never
       * added to readFdsMaster in the first place.
       */
      close((*dInfo)->responseFd);
      (*dInfo)->responseFd = CMS_INVALID_FD;
   }


   /*
    * Collect the process if smd was the one that launched it.
    * If the process started by itself (e.g. tftp), its pid will be 
    * CMS_INVALID_PID, so smd should not bother collecting it.
    */
   if ((*dInfo)->pid == CMS_INVALID_PID)
   {
      cmsLog_debug("Do not collect %s, it was not launched by smd", (*dInfo)->eInfo->name);
   }
   else
   {
      UINT32 terminateTimeout = SMD_TERMINATE_TIMEOUT;
      if (bcmUtl_isShutdownInProgress())
      {
         // shorten the timeout during shutdown so we can do all the shutdown
         // processing faster.
         terminateTimeout = 1000;  // in milliseconds

         // During shutdown, ssk will be "frozen", so the collectProcess below
         // will always fail, so shorten timeout to 10ms.
         if ((*dInfo)->eInfo->eid == EID_SSK)
         {
            terminateTimeout = 10;
         }
      }

      collectInfo.collectMode = COLLECT_PID_TIMEOUT;
      collectInfo.pid = (*dInfo)->pid;
      collectInfo.timeout = terminateTimeout;
      
      if ( (*dInfo)->eInfo->eid == EID_VOICE )
      {
         /* Voice can take much longer to shutdown. */
         collectInfo.timeout = 2 * terminateTimeout;
      }      

      if ( (*dInfo)->eInfo->eid == EID_PPP )
      { 
        /*
         * There have been issues with PPP not shutting down gracefully.
         * It should be fixed now, but just in case, use a shorter timeout.
         */
         collectInfo.timeout = 2 * MSECS_IN_SEC; 
      }

      if ( (*dInfo)->eInfo->eid == EID_RADVD || 
           (*dInfo)->eInfo->eid == EID_XL2TPD ||
           (*dInfo)->eInfo->eid == EID_XL2TPD6 )
      {
         collectInfo.timeout = 2 * MSECS_IN_SEC;

         if (prctl_collectProcess(&collectInfo, &procInfo) != CMSRET_SUCCESS)
         {
            /* One restart may not finish completely and the other comes. */
            prctl_terminateProcessForcefully((*dInfo)->pid);
            collectInfo.timeout = 3 * MSECS_IN_SEC;
         }
         else
         {
            done = TRUE;
         }
      }

      /* BAS RG client listens to APP_TERMINATED event, but when it is terminated by
       * SMD, it cannot send unregister request- terminateApp is sychronous.
       * The status of this app is changed from "running" to "not running" at the end of this function.
       * And createAppTerminatedMsg() is called to notify interested app, the event
       * will get sent to this client whose status is still "running". But this client has exited.
       * So must unregister event interest BEFORE we call createAppTerminatedMsg, otherwise
       * smd will try to send an APP TERMINATED msg to BAS_CLIENT_RG_BDK
       */
      if ((*dInfo)->eInfo->eid == EID_BAS_CLIENT_RG_BDK)
      {
          interest_unregisterAll((*dInfo)->eInfo->eid);
      }
      
      if (!done && (ret = prctl_collectProcess(&collectInfo, &procInfo)) != CMSRET_SUCCESS)
      {
         cmsLog_debug("Could not collect %s (pid=%d timeout=%dms), ret=%d.  Kill it with SIGKILL.",
                      (*dInfo)->eInfo->name, (*dInfo)->pid, collectInfo.timeout, ret);
         /*
          * Send SIGKILL and collect the process, otherwise,
          * we end up with a zombie process.
          */
         prctl_signalProcess((*dInfo)->pid, SIGKILL);
         if ((ret = prctl_collectProcess(&collectInfo, &procInfo)) != CMSRET_SUCCESS)
         {
            cmsLog_error("Still could not collect %s (pid=%d) after SIGKILL, ret=%d",
                         (*dInfo)->eInfo->name, (*dInfo)->pid, ret);
            /* this process is really stuck.  Not much I can do now.
             * Just leave it running I guess. */
         }
         else
         {
            cmsLog_notice("collected %s (pid %d) after SIGKILL", (*dInfo)->eInfo->name, (*dInfo)->pid);
            /* need create and distribute  the app termicated message to event registered applications */
            createAppTerminatedMsg((*dInfo)->eInfo->eid, procInfo.signalNumber, procInfo.exitCode);              
         }
      }
      else
      {
         cmsLog_notice("collected %s (pid %d) signalNum=%d", (*dInfo)->eInfo->name, (*dInfo)->pid, procInfo.signalNumber);

         /* need create and distribute  the app termicated message to event registered applications */
         createAppTerminatedMsg((*dInfo)->eInfo->eid, procInfo.signalNumber, procInfo.exitCode);  
         
         if (procInfo.signalNumber == SIGILL ||
             procInfo.signalNumber == SIGABRT ||
             procInfo.signalNumber == SIGFPE ||
             procInfo.signalNumber == SIGSEGV ||
             procInfo.signalNumber == SIGPIPE ||
             procInfo.signalNumber == SIGINT ||
             procInfo.signalNumber == SIGKILL ||
             procInfo.signalNumber == SIGBUS ||
             procInfo.signalNumber == SIGXCPU ||
             procInfo.signalNumber == SIGXFSZ)
         {
            cmsLog_error("%s (pid %d) exited due to uncaught signal number %d", 
                         (*dInfo)->eInfo->name,
                         (*dInfo)->pid,
                         procInfo.signalNumber);

            if (!bcmUtl_isShutdownInProgress() &&
                ((*dInfo)->eInfo->flags & EIF_AUTO_RELAUNCH))
            {
               printf("smd: auto relaunching %s", (*dInfo)->eInfo->name);
               launchApp(*dInfo);
               return;
            }
         }
      }
   }


   /* start monitoring server fd again (if this app is a server) */
   if ((*dInfo)->eInfo->flags & EIF_SERVER)
   {
      FD_SET((*dInfo)->serverFd, &readFdsMaster);
      if ((*dInfo)->eInfo->eid == EID_HTTPD)
         FD_SET((*dInfo)->serverFd2, &readFdsMaster);
   }


   /*
    * Free this dInfo if
    * - it does not monitor a server fd, and
    * - it is for a multiple instance or thread app or it cannot have multiple instances or threads
    *   and it currently has no registration for event interests.
    *
    * Multiple instance or thread apps cannot hold on to event interest
    * once they exit, so we always delete their dInfo structures.
    */
   if ((((*dInfo)->eInfo->flags & EIF_SERVER) == 0) &&
       (((*dInfo)->eInfo->flags & (EIF_MULTIPLE_INSTANCES_OR_THREADS)) ||
        ((*dInfo)->numEventInterestRequested == 0)))
   {
      CmsEntityId eid = ((*dInfo)->eInfo->flags & (EIF_MULTIPLE_INSTANCES_OR_THREADS)) ?
                        (*dInfo)->specificEid : (*dInfo)->eInfo->eid;
      cmsLog_debug("unlink and free dInfo structure at %p for %s eid=0x%" PRIx64, (*dInfo), (*dInfo)->eInfo->name, eid);
      interest_unregisterAll(eid);
      dlist_unlink((DlistNode *) (*dInfo));
      CMSMEM_FREE_BUF_AND_NULL_PTR((*dInfo));
   }
   else
   {
      /* we did not free dInfo, clear some key fields */
      (*dInfo)->state = DLS_NOT_RUNNING;
      (*dInfo)->pid = CMS_INVALID_PID;
      (*dInfo)->specificEid = 0;   
   }

#ifdef BRCM_VOICE_SUPPORT
   /* Unregister interest in all events when voice shuts down */
   if ( ((*dInfo) != NULL) && ((*dInfo)->eInfo->eid == EID_VOICE) )
   {
      interest_unregisterAll((*dInfo)->eInfo->eid);
   }
#endif /* BRCM_VOICE_SUPPORT */

   return;
}


void collectZombies()
{
   DlsInfo  *dInfo;
   int items;

   cmsLog_notice("Entered");

   dlist_for_each_entry(dInfo, &dlsInfoHead, dlist)
   {
      if ((dInfo->pid != 0) &&
          (dInfo->state == DLS_RUNNING || dInfo->state == DLS_LAUNCHED))
      {
         char filename[BUFLEN_128];
         char state[BUFLEN_128];
         char cmd[BUFLEN_256];
         int pid;
         FILE *fp;

         snprintf(filename, sizeof(filename)-1, "/proc/%d/stat", dInfo->pid);
         if (NULL == (fp = fopen(filename, "r")))
         {
            cmsLog_error("could not open %s", filename);
            continue;
         }
         /* The input file's format is fixed, no concern. */
         /* coverity[dont_call][remediation] */
         items = fscanf(fp, "%d %s %s", &pid, cmd, state);
         fclose(fp);
         cmsLog_debug("items=%d checking %s state=%s", items, filename, state);
         if (items >= 3 && state[0] == 'Z')
         {
            cmsLog_debug("found zombie: cmd=%s pid=%d", cmd, pid);
            collectApp(&dInfo);
            /*
             * collectApp probably changed the state of the DlsInfo
             * linked list, so it is better to just return now.
             * So this means we can collect at most 1 zombie per entry into
             * this function, but I don't expect to have that many zombies
             * to collect anyways.
             */
            return;
         }
      }
   }

   return;
}


/***************************************************************************
 * Function:
 *    static SINT32 initSocket(SINT32 side, SINT32 port, SINT32 type, SINT32 backlog)
 * Description:
 *    This function creates and initializes a TCP or UDP listening socket
 *    for an application.
 * Parameters:
 *    side     (IN) specifies whether it is a client-side socket or 
 *                  server-side socket.
 *    port     (IN) the application TCP or UDP port.
 *    type     (IN) the socket type, either SOCK_STREAM or SOCK_DGRAM.
 *    backlog  (IN) number of connections to queue. 
 * Returns:
 *    the socket file descriptor
 ***************************************************************************/
SINT32 initInetServerSocket(SINT32 domain, SINT32 port, SINT32 type, SINT32 backlog) 
{
   SINT32 sFd;
   SINT32 optVal;

   /* Create a TCP or UDP based socket */
   if ((sFd = socket(domain, type, 0)) < 0)
   {
      cmsLog_error("socket errno=%d port=%d", errno, port);
      return CMS_INVALID_FD;
   }

   /* Set socket options */
   optVal = 1;
   if (setsockopt(sFd, SOL_SOCKET, SO_REUSEADDR, &optVal, sizeof(optVal)) < 0)
   {
      cmsLog_error("setsockopt errno=%d port=%d fd=%d", errno, port, sFd);
      close(sFd);
      return CMS_INVALID_FD;
   }

   /* Set up the local address */
   if (domain == AF_INET)
   {
      struct sockaddr_in   serverAddr;
      
      if (type == SOCK_DGRAM)
      {
         /* set option for getting the to ip address. */
         if (setsockopt(sFd, IPPROTO_IP, IP_PKTINFO, &optVal, sizeof(optVal)) < 0)
         {
            cmsLog_error("setsockopt errno=%d port=%d fd=%d", errno, port, sFd);
            close(sFd);
            return CMS_INVALID_FD;
         }
      }

      memset(&serverAddr, 0, sizeof(serverAddr));
      serverAddr.sin_family = AF_INET;
      serverAddr.sin_port   = htons(port);
      serverAddr.sin_addr.s_addr  = htonl(INADDR_ANY);

      /* Bind socket to local address */
      if (bind(sFd, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) < 0)
      {
         cmsLog_error("bind errno=%d port=%d fd=%d", errno, port, sFd);
         close(sFd);
         return CMS_INVALID_FD;
      }
   }
   else
   {
      struct sockaddr_in6   serverAddr;

      if (type == SOCK_DGRAM)
      {
         /* set option for getting the to ip address. */
#ifdef IPV6_RECVPKTINFO
         if (setsockopt(sFd, IPPROTO_IPV6, IPV6_RECVPKTINFO, &optVal, sizeof(optVal)) < 0)
#else
         if (setsockopt(sFd, IPPROTO_IPV6, IPV6_PKTINFO, &optVal, sizeof(optVal)) < 0)
#endif
         {
            cmsLog_error("setsockopt errno=%d port=%d fd=%d", errno, port, sFd);
            close(sFd);
            return CMS_INVALID_FD;
         }
      }

      memset(&serverAddr, 0, sizeof(serverAddr));
      serverAddr.sin6_family = AF_INET6;
      serverAddr.sin6_port   = htons(port);
      serverAddr.sin6_addr   = in6addr_any;

      /* Bind socket to local address */
      if (bind(sFd, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) < 0)
      {
         cmsLog_error("bind errno=%d port=%d fd=%d", errno, port, sFd);
         close(sFd);
         return CMS_INVALID_FD;
      }
   }

   if (type == SOCK_STREAM)
   {
      /* Enable connection to SOCK_STREAM socket */
      if (listen(sFd, backlog) < 0)
      {
         cmsLog_error("listen errno=%d port=%d fd=%d", errno, port, sFd);
         close(sFd);
         return CMS_INVALID_FD;
      }
   }

   return (sFd);
}


CmsRet initUnixDomainServerSocket(SINT32 *commFdServer)
{
   /* remove this in case it is still present from last smd shutdown */
   unlink(SMD_SHUTDOWN_IN_PROGRESS);

   return cmsMsg_initServerSocket(SMD_MESSAGE_ADDR, SMD_MESSAGE_BACKLOG,
           commFdServer);
}


/** Send a message to the given dInfo structure.  
 *
 * How we send the message, and what actions we take are based on
 * the state of the receiving app, as indicated in the dInfo structure.
 *
 * @param dInfo (IN)  The dInfo structure for the receiving app.
 * @param msg   (IN)  The message that needs to be sent.  This function
 *                    will take ownership of this message, either queueing
 *                    it for freeing it.  So the caller must pass in a 
 *                    cmsMem_alloc'd buffer, not one from the stack.
 *
 */
void sendMessageByState(DlsInfo *dInfo, CmsMsgHeader **msg)
{
   CmsRet ret;

   switch (dInfo->state)
   {
   case DLS_NOT_RUNNING:
      if (bcmUtl_isShutdownInProgress())
      {
         cmsLog_debug("shutdownInProgress, do not launch %s", dInfo->eInfo->name);
         CMSMEM_FREE_BUF_AND_NULL_PTR(*msg);
      }
      else
      {
          if ((*msg)->flags_bounceIfNotRunning)
          {
              /* just drop the message */
              CMSMEM_FREE_BUF_AND_NULL_PTR(*msg);
          }
          else
          {
              cmsLog_notice("launching %s to receive msg 0x%x",
                            dInfo->eInfo->name, (*msg)->type);
              queueMsg(dInfo, msg);
              launchApp(dInfo);
          }
      }
      break;

   case DLS_LAUNCHED:
      cmsLog_notice("%s already launched but waiting for confirm, just queue msg 0x%x",
                    dInfo->eInfo->name, (*msg)->type);
      queueMsg(dInfo, msg);
      break;

   case DLS_RUNNING:
      cmsLog_notice("%s is already running, send message 0x%x now",
                    dInfo->eInfo->name, (*msg)->type);
      if ((*msg)->flags_response)
      {
          ret = sendResponse(dInfo, *msg);
          if (ret != CMSRET_SUCCESS)
              cmsLog_error("sendResponse to %s failed, ret=%d msg=0x%x seq=%d",
                           dInfo->eInfo->name, ret, (*msg)->type, (*msg)->sequenceNumber);
      }
      else
      {
          ret = oalMsg_send(dInfo->commFd, *msg);
          if (ret != CMSRET_SUCCESS)
              cmsLog_error("send to commFd of %s failed, ret=%d msg=0x%x",
                           dInfo->eInfo->name, ret, (*msg)->type);
      }
      CMSMEM_FREE_BUF_AND_NULL_PTR(*msg);
      break;

   case DLS_TERMINATE_REQUESTED:
      /* are we shutting down the system? No need to send event messages?
       * mwang_todo: No, actually, we should use an "ACK" mechanism to make sure
       * that the app receives the event message.  It could be something
       * important that the app needs to act upon. */
      if (bcmUtl_isShutdownInProgress())
      {
         cmsLog_debug("shutdownInProgress, ignore msg 0x%x to %s",
                      (*msg)->type, dInfo->eInfo->name);
      }
      else
      {
         cmsLog_error("%s is in terminate requested state, cannot deliver msg 0x%x lost!",
                      dInfo->eInfo->name, (*msg)->type);
      }
      CMSMEM_FREE_BUF_AND_NULL_PTR(*msg);
      break;
   }

   return;
}


/** Queue the message onto the dInfo structure of the specified app.
 *
 * @param dInfo (IN)  The dInfo structure for the receiving app.
 * @param msg   (IN)  The message to be queued.  Since the message is
 *                    queued for later delivery, this function
 *                    will take ownership of this message. So the caller
 *                    must pass in a cmsMem_alloc'd buffer, not one from
 *                    the stack.  On return, the caller must not touch
 *                    or free this message.
 *
 */
void queueMsg(DlsInfo *dInfo, CmsMsgHeader **msg)
{
   UINT32 msgBytes = sizeof(CmsMsgHeader) + (*msg)->dataLength;

   (*msg)->next = 0L;

   /* Bound the per-destination pending queue to prevent unbounded memory
    * growth when the target remains in DLS_LAUNCHED / never confirms launch
    * (local DoS via IPC flood from a lower-privileged bus client). depth/bytes
    * are maintained incrementally in dInfo->msgQueue, so this is O(1). */
   if (dInfo->msgQueue.depth >= 64 || dInfo->msgQueue.bytes + msgBytes > (256 * 1024))
   {
      cmsLog_error("msgQueue for %s full (depth=%u bytes=%u), dropping msg 0x%x",
                   dInfo->eInfo->name, dInfo->msgQueue.depth, dInfo->msgQueue.bytes,
                   (*msg)->type);
      CMSMEM_FREE_BUF_AND_NULL_PTR(*msg);
      return;
   }

   if (dInfo->msgQueue.tail == NULL)
   {
      /* This is the first msg in the queue */
      dInfo->msgQueue.head = (*msg);
   }
   else
   {
      dInfo->msgQueue.tail->next = (uint64_t)(*msg);
   }
   dInfo->msgQueue.tail = (*msg);
   dInfo->msgQueue.depth++;
   dInfo->msgQueue.bytes += msgBytes;

   *msg = NULL;

   return;
}


/** Process a message received on the communications link.
 *
 * @param dInfo (IN) The DlsInfo struct for the sender of the message.
 * @param msg   (IN) The received message.
 * 
 */
void processMessage(DlsInfo *dInfo, CmsMsgHeader **msg)
{
   cmsLog_notice("Got msg type 0x%x src=0x%" PRIx64 " dst=0x%" PRIx64,
                (*msg)->type, (*msg)->src, (*msg)->dst);

   /* Regardless of the dst, update the cachedRequest here. dInfo can't be NULL
    * as the caller already made sure of it.
    */
   if ((*msg)->flags_request && (*msg)->flags_useResponseFd)
   {
       dInfo->cachedRequest = **msg;
   }

   if ((*msg)->dst == EID_SMD)
   {
      if ((*msg)->flags_event)
      {
         /* this is an event message sent to smd */
         if ((*msg)->type == CMS_MSG_SHMID)
         {
            /*
             * Special case, ssk is telling smd the shmId.
             * This event msg is only intended for smd and is not distributed.
             * smd needs to get the shmId early in case activateObjects
             * causes rcl handler functions to request app launch.
             */
            if ((shmId = (*msg)->wordData) == UNINITIALIZED_SHM_ID)
            {
               cmsLog_error("ssk could not initialize MDM, smd must exit now.");
               keepLooping = FALSE;
            }
            else
            {
               cmsLog_notice("got shmId=%d from ssk", shmId);
            }

            CMSMEM_FREE_BUF_AND_NULL_PTR(*msg);
         }
         else if ((*msg)->type == CMS_MSG_MDM_INITIALIZED)
         {
            UINT32 stage=2;
            CmsRet ret;

            /*
             * Special case, ssk is telling me that it has
             * finished initializing the MDM.  Now I can
             * initialize my own MDM and launch the other processes.
             * This event msg is only intended for smd and is not distributed.
             * mwang_todo: should put a timeout on getting this message
             * in case ssk gets stuck in an infinite loop during startup.
             */
            cmsLog_debug("ssk has initialized MDM, do my own mdm_init and stage2 launch");
#ifdef BRCM_BDK_BUILD
            {
               MdmInitConfig mdmConfig;
               memset(&mdmConfig, 0, sizeof(MdmInitConfig));
               mdmConfig.eid = EID_SMD;
               mdmConfig.shmAttachAddr = (void *) MDM_SHM_ATTACH_ADDR_SYSMGMT;
               ret = cmsMdm_initWithConfig(&mdmConfig, NULL, &shmId);
            }
#else
            ret = cmsMdm_init(EID_SMD, NULL, &shmId);
#endif
            if (ret != CMSRET_SUCCESS)
            {
               cmsLog_error("cmsMdm_init failed, ret=%d", ret);
            }

            initLoggingFromConfig((*msg)->wordData);

            /*
             * I could get data model type by calling
             * cmsMdm_isDataModelDevice2() directly, but I am trying to
             * reduce (and eventually eliminate) smd access to MDM.
             */
            isDataModelDevice2 = *((UINT32 *)((*msg)+1));
            cmsLog_debug("isDataModelDevice2=%d", isDataModelDevice2);

            if ((ret = initDls(stage)) != CMSRET_SUCCESS)
            {
               cmsLog_error("initDls failed, ret=%d, smd must exit now", ret);
               keepLooping = FALSE;
            }

            oal_launchOnBoot(stage);

            CMSMEM_FREE_BUF_AND_NULL_PTR(*msg);

            /*
             * Now signal my parent (sync smd).  sync smd will exit,
             * which will allow the rest of the bootup sequence to proceed.
             */
            cmsLog_notice("send SIGHUP to sync smd (%d)", sync_smd_pid);
            prctl_signalProcess(sync_smd_pid, SIGHUP);
         }
         else if ((*msg)->type == CMS_MSG_TERMINATE)
         {
            processTerminateMsg(dInfo, msg);
         }
         else
         {
            distributeEventMessage(msg, dInfo);
         }
      }
      else
      {
         /* this is a request message sent to smd */
         // XXXTOD: should verify it is a request and not a reply.
         // For now, do it on a case by case basis.  Verify for all msg types
         // in 504L04.
         switch((*msg)->type)
         {
         case CMS_MSG_REGISTER_EVENT_INTEREST:
            processRegisterEventInterest(dInfo, msg, TRUE);
            break;

         case CMS_MSG_UNREGISTER_EVENT_INTEREST:
            processRegisterEventInterest(dInfo, msg, FALSE);
            break;

         case CMS_MSG_TERMINATE:
            processTerminateMsg(dInfo, msg);
            break;

         case CMS_MSG_START_APP:
            processStartAppMsg(dInfo, msg);
            break;

         case CMS_MSG_RESTART_APP:
            processRestartAppMsg(dInfo, msg);
            break;

         case CMS_MSG_STOP_APP:
            processStopAppMsg(dInfo, msg);
            break;

         case CMS_MSG_GET_CONFIG_FILE:
            cmsLog_error("CMS_MSG_GET_CONFIG_FILE is now handled by ssk");
            break;

         case CMS_MSG_VALIDATE_CONFIG_FILE:
            cmsLog_error("CMS_MSG_VALIDATE_CONFIG_FILE is now handled by ssk");

            break;

         case CMS_MSG_WRITE_CONFIG_FILE:
            cmsLog_error("CMS_MSG_WRITE_CONFIG_FILE is now handled by ssk");

            break;

         case CMS_MSG_SET_LOG_LEVEL:
            cmsLog_setLevel((*msg)->wordData);
            processMsgSimpleFooter(dInfo, CMSRET_SUCCESS, msg);
            break;

         case CMS_MSG_SET_LOG_DESTINATION:
            cmsLog_setDestination((*msg)->wordData);
            processMsgSimpleFooter(dInfo, CMSRET_SUCCESS, msg);
            break;

         case CMS_MSG_IS_APP_RUNNING:
            processIsAppRunning(dInfo, msg);
            break;

         case CMS_MSG_IS_APP_ACTIVE:
            processIsAppActive(dInfo, msg);
            break;

         case CMS_MSG_GET_SHMID:
            processGetShmId(dInfo, msg);
            break;

         case CMS_MSG_DUMP_EID_INFO:
            processDumpEidInfo(dInfo, msg);
            break;

         case CMS_MSG_DUMP_MSG_CONNECTIONS:
            processDumpMsgConnections(dInfo, msg);
            break;

         default:
            cmsLog_error("cannot handle request type 0x%x from 0x%" PRIx64 " (flags=0x%x)",
                         (*msg)->type, (*msg)->src, (*msg)->flags.all);
            processMsgSimpleFooter(dInfo, CMSRET_METHOD_NOT_SUPPORTED, msg);
            CMSMEM_FREE_BUF_AND_NULL_PTR(*msg);
            break;
         }
      }
   }
   else
   {
      /* this is a message intended for some other app.
       * now do the routing. */
      routeMessage(msg);
   }

   return;
}


/** Send a request/response message to another process.
 *
 * @param msg (IN) Message to route.  This function will steal the message
 *                 from the caller.  Caller does not need to deal with/free
 *                 the message after this.
 *
 */
void routeMessage(CmsMsgHeader **msg)
{
   CmsEntityId dstEid = (*msg)->dst;
   DlsInfo *dstDInfo;

   cmsLog_notice("routing msg 0x%x from 0x%" PRIx64 " to 0x%" PRIx64 " (req=%d resp=%d event=%d)",
                 (*msg)->type, (*msg)->src, (*msg)->dst,
                 (*msg)->flags_request, (*msg)->flags_response, (*msg)->flags_event);


   dstDInfo = getExistingDlsInfo(dstEid);
   if ((*msg)->flags_bounceIfNotRunning)
   {
      if ((dstDInfo == NULL) ||
          (dstDInfo->state == DLS_NOT_RUNNING) ||
          (dstDInfo->state == DLS_TERMINATE_REQUESTED))
      {
         /* sender does not want us to launch the app if not running */
         if ((*msg)->flags_event)
         {
            /*
             * The bounceIfNotRunning bit and the event bit are both set,
             * so sender does not want us to launch the app, and also does not
             * expect a response.  So just drop the message.
             */
            cmsLog_notice("bouncing event msg by dropping it");
            CMSMEM_FREE_BUF_AND_NULL_PTR(*msg);
         }
         else
         {
            DlsInfo *srcDinfo = getExistingDlsInfo((*msg)->src);
            if (NULL != srcDinfo)
            {
                cmsLog_notice("bouncing msg to eid=0x%" PRIx64 " back to %s",
                            dstEid, srcDinfo->eInfo->name);
                processMsgSimpleFooter(srcDinfo, CMSRET_MSG_BOUNCED, msg);
            }
            else
            {
                cmsLog_error("cannot find srcDinfo for eid 0x%" PRIx64 ", drop msg 0x%x",
                             (*msg)->src, (*msg)->type);
                CMSMEM_FREE_BUF_AND_NULL_PTR(*msg);
            }
         }
         return;
      }
   }

#ifndef BRCM_BDK_BUILD
   /*
    * Special case: in CMS classic builds, smd will intercept pub/sub
    * messages sent to sysmgmt_md (which does not exist in CMS classic)
    * and do some of the same processing so apps such as voice can use the
    * same code for CMS and BDK.
    * // TODO: should not need the BRCM_BDK_BUILD flag.
    */
   if ((dstDInfo == NULL) && ((*msg)->dst == EID_SYSMGMT_MD))
   {
       // TODO: eventually generalize for all BDK event messages?
      cmsLog_notice("Got BDK msgtype 0x%x wordData=%d len=%d",
                   (*msg)->type, (*msg)->wordData, (*msg)->dataLength);
      // for now, we will only forward wifi interface event messages.
      if (((*msg)->type == CMS_MSG_PUBLISH_EVENT) &&
          ((*msg)->wordData == PUBSUB_EVENT_INTERFACE))
      {
          PubSubInterfaceMsgBody *msgBody = (PubSubInterfaceMsgBody *) ((*msg)+1);
          if (!strncmp(msgBody->intfName, "wl", 2))
          {
             cmsLog_debug("Got message for Wifi %s 0x%x (fix dst and type and forward!!)",
                          msgBody->intfName, (*msg)->type);
             dstDInfo = getExistingDlsInfo(EID_SSK);
             (*msg)->type = CMS_MSG_NOTIFY_EVENT;
             (*msg)->dst = EID_SSK;
             // continue processing, which will forward this msg to ssk.
          }
          else
          {
             CMSMEM_FREE_BUF_AND_NULL_PTR(*msg);
             return;
          }
      }
      else
      {
         CMSMEM_FREE_BUF_AND_NULL_PTR(*msg);
         return;
      }
   }
   else if ((dstDInfo == NULL) && ((*msg)->dst == EID_WIFI_MD))
   {
      cmsLog_notice("Got BDK msgtype 0x%x wordData=%d len=%d",
                   (*msg)->type, (*msg)->wordData, (*msg)->dataLength);
      // for now, we will only forward bridge interface event messages.
      if (((*msg)->type == CMS_MSG_GET_EVENT_STATUS) &&
          ((*msg)->wordData == PUBSUB_EVENT_INTERFACE))
      {
          PubSubInterfaceMsgBody *msgBody = (PubSubInterfaceMsgBody *) ((*msg)+1);
          if (!strncmp(msgBody->intfName, "br", 2))
          {
             cmsLog_debug("Got message for %s 0x%x (fix dst and type and forward!!)",
                          msgBody->intfName, (*msg)->type);
             dstDInfo = getExistingDlsInfo(EID_SSK);
             (*msg)->dst = EID_SSK;
             // continue processing, which will forward this msg to ssk.
          }
          else
          {
             CMSMEM_FREE_BUF_AND_NULL_PTR(*msg);
             return;
          }
      }
      else
      {
          CMSMEM_FREE_BUF_AND_NULL_PTR(*msg);
          return;
      }

   }
#endif  // not BRCM_BDK_BUILD

   if (dstDInfo == NULL)
   {
      /*
       * we might need to dynamically create a dInfo for this msg dst.
       * This is the "launch app to receive message case".
       */
      if ((dstDInfo = getDlsInfo(dstEid)) == NULL)
      {
         cmsLog_error("Cannot find dest eid 0x%" PRIx64 ", drop msg 0x%x",
                       dstEid, (*msg)->type);
         CMSMEM_FREE_BUF_AND_NULL_PTR(*msg);
         return;
      }

      /* We successfully created a new dlsInfo struct, but
       * does it make sense to launch a multiple instance app to receive a msg?
       * print a warning if this condition is detected.
       */
      if (dstDInfo->eInfo->flags & EIF_MULTIPLE_INSTANCES_OR_THREADS)
      {
         cmsLog_notice("Won't launch multi-instance app (dst=0x%" PRIx64 ") to receive msg (src=0x%" PRIx64 ", msgType=0x%x)",
                 dstEid, (*msg)->src, (*msg)->type);

         if ((*msg)->flags_request)
         {
            DlsInfo *srcDinfo = getExistingDlsInfo((*msg)->src);
            if (srcDinfo)
            {
                processMsgSimpleFooter(srcDinfo, CMSRET_NO_MORE_INSTANCES, msg);
            }
         }
         else
         {
            CMSMEM_FREE_BUF_AND_NULL_PTR(*msg);
         }
         dlist_unlink((DlistNode *) (dstDInfo));
         CMSMEM_FREE_BUF_AND_NULL_PTR((dstDInfo));
         return;
      }
   }

   // coverity[tained_data] msg->dataLength was sanity checked when it was received in oal_msg.c
   sendMessageByState(dstDInfo, msg);

   return;
}



/** Given an event msg, send a copy of this event message to
 *  all apps which have registered an interest in this event msg.
 *
 * We do not send the same msg to the creator/sender of the initial event msg.
 *
 * @param msg      (IN) The received event msg.  This function will distribute
 *                      a copy of this msg to all interested parties and
 *                      also free the msg at the end of this function.
 * @param srcDInfo (IN) The sender of the msg.  srcDinfo may be NULL if
 *                      the event was generated by smd itself.
 */
void distributeEventMessage(CmsMsgHeader **msg, const DlsInfo *srcDInfo)
{
   CmsEntityId eventSrc;
   DlsInfo *targetDInfo;
   EvtInterest *evtInterest;
   EvtInterestInfo *evtInfo;
   CmsMsgHeader *newMsg = NULL;

   if (srcDInfo != NULL)
   {
      cmsLog_notice("eventType=0x%x from %s", (*msg)->type, srcDInfo->eInfo->name);
      eventSrc = (*msg)->src;
   }
   else
   {
      cmsLog_notice("eventType=0x%x from smd", (*msg)->type);
      eventSrc = EID_SMD;
   }


   /*
    * Look up evtInterest for this event msg type
    * loop through all interested parties,
    *  --if they are currently running, send it to them,
    *  --if they are not currently running, queue the message and launch them.
    * 
    */          
   evtInterest = interest_findType((*msg)->type);
   if (evtInterest != NULL)
   {
      dlist_for_each_entry(evtInfo, &(evtInterest->evtInfoHead), dlist)
      {
         targetDInfo = getDlsInfo(evtInfo->eid);

         if (targetDInfo == NULL)
         {
            cmsLog_error("cannot find targetDInfo for eid 0x%" PRIx64 ", skip it", evtInfo->eid);
         }
         else if (evtInfo->matchData && (((*msg)->dataLength == 0) ||
                                         cmsUtl_strcmp(evtInfo->matchData, ((char *) ((*msg)+1)))))
         {
            /* interested party specified additional match data, which this event did not match */
            cmsLog_debug("no match for eid 0x%" PRIx64 " matchData=%s", evtInfo->eid, evtInfo->matchData);
            cmsLog_debug("src event dataLen=%d", (*msg)->dataLength);
            if ((*msg)->dataLength > 0)
            {
               cmsLog_debug("src data=%s", (char *) ((*msg)+1));
            }
         }
         else
         {
            /* OK, we can send this event */
            cmsLog_debug("dup and send event msg");
            newMsg = cmsMsg_duplicate(*msg);
            if (newMsg == NULL)
            {
               cmsLog_error("could not allocate msg, dropping event");
            }
            else
            {
               newMsg->src = eventSrc;
               newMsg->dst = (targetDInfo->eInfo->flags & (EIF_MULTIPLE_INSTANCES_OR_THREADS)) ?
                           targetDInfo->specificEid : targetDInfo->eInfo->eid;

               // coverity[tainted_data] msg->dataLength was sanity checked when it was received in oal_msg.c
               sendMessageByState(targetDInfo, &newMsg);
            }
         }
      }
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(*msg);

   return;
}



void processRegisterEventInterest(DlsInfo *dInfo, CmsMsgHeader **msg, UBOOL8 positive)
{
   CmsRet ret;
   SINT32 delta = 0;
   char *matchData=NULL;

   // sanity check msg
   if ((*msg)->dataLength > 0)
   {
      matchData = (char *) ((*msg)+1);
      if (((*msg)->dataLength > CMS_EVENT_INTEREST_MATCH_DATA_MAX_LENGTH) ||
          (matchData[(*msg)->dataLength-1] != '\0'))
      {
         cmsLog_error("%s [0x%x] invalid msg len (%u) or not null terminated",
                      dInfo->eInfo->name, (*msg)->wordData, (*msg)->dataLength);
         processMsgSimpleFooter(dInfo, CMSRET_INVALID_ARGUMENTS, msg);
         return;
      }
   }

   if (positive)
   {
      cmsLog_notice("%s (eid=0x%" PRIx64 ") registering interest for event 0x%x",
                    dInfo->eInfo->name, (*msg)->src, (*msg)->wordData);

      if ((*msg)->dataLength > 0)
      {
         matchData = (char *) ((*msg)+1);
      }

      if ((ret = interest_register((*msg)->wordData, (*msg)->src, matchData)) == CMSRET_SUCCESS)
      {
         delta = 1;
      }
   }
   else
   {
      cmsLog_notice("%s (eid=0x%" PRIx64 ") unregistering interest for event 0x%x",
                    dInfo->eInfo->name, (*msg)->src, (*msg)->wordData);

      if ((ret = interest_unregister((*msg)->wordData, (*msg)->src)) == CMSRET_SUCCESS)
      {
        delta = -1;
      }
   }

  /* 
   * Let apps create duplicate registrations, we just ignore them.
   * So always return SUCCESS here.
   */
   processMsgSimpleFooter(dInfo, CMSRET_SUCCESS, msg);

   dInfo->numEventInterestRequested += delta;
   cmsAst_assert(dInfo->numEventInterestRequested >= 0);
   
   return;
}


/** Common function for processStopAppMsg and procesRestartAppMsg.
 * This function stops/terminates the specified app.
 *
 * @param specificEid (IN) If we want to stop a multi-instance app, then
 *             the specific eid (pid and eid) must be passed in.
 *             For apps that only have one instance, then only the eid needs
 *             to be passed in.
 *
 */
void stopApp(CmsEntityId specificEid)
{
   const CmsEntityInfo *eInfo;
   DlsInfo *targetDinfo;
   CmsEntityId eid;
   UINT32 pid;

   /*
    * Extract the generic EID and the pid from the specific EID.
    */
   eid = GENERIC_EID(specificEid);
   pid = (UINT32)PID_IN_EID(specificEid);


   eInfo = cmsEid_getEntityInfo(eid);
   if (eInfo == NULL)
   {
      cmsLog_error("invalid eid 0x%" PRIx64, eid);
      return;
   }

   targetDinfo = getExistingDlsInfo(specificEid);
   if (targetDinfo == NULL)
   {
      if ((eInfo->flags & EIF_MULTIPLE_INSTANCES_OR_THREADS) && (pid != CMS_INVALID_PID))
      {
         /* caller gave us a valid pid for a multiple-instance app,
          * if we don't have a dInfo structure for it, something is wrong. */
         cmsLog_error("could not find specificEid=0x%" PRIx64 " (pid=%d eid=0x%" PRIx64 ")", specificEid, pid, eid);
      }
      else if ((eInfo->flags & EIF_MULTIPLE_INSTANCES_OR_THREADS) == 0)
      {
         /* for single instance apps, this function could have been
          * called as part of restartApp, so this app may not be running. */
         cmsLog_debug("no dinfo for %s (eid=0x%" PRIx64 "), no need to stop it", eInfo->name, eid);
      }
   }
   else
   {
      /* Dont stop if app not running */
      if ( targetDinfo->state == DLS_NOT_RUNNING )
      {
         cmsLog_debug("dinfo found for %s, but already in DLS_NOT_RUNNING state", eInfo->name);
      }
      else
      {
         terminateApp(&targetDinfo);
      }
   }

   return;
}


/** Common function for processStartAppMsg and processRestartAppMsg.
 * This functions starts an app.
 *
 * @param eid (IN) The entity id to start.
 * @param args (IN) Pointer to optional args for the app.  If argsLength is 0,
 *                  this parameter is ignored.
 * @param argsLength (IN) Length of the args.  0 if no args are provided.
 *
 * @return pid of the app that was started, or CMS_INVALID_PID(0) on failure.
 */
SINT32 startApp(CmsEntityId eid, const char *args, UINT32 argsLength)
{
   const CmsEntityInfo *eInfo;
   DlsInfo *targetDinfo;

   cmsLog_notice("Entered: eid=0x%" PRIx64 " args=%s len=%d", eid, args, argsLength);

   // In order for smd to launch an app, it must have a pre-defined eInfo
   eInfo = cmsEid_getEntityInfo(eid);
   if (eInfo == NULL)
   {
      cmsLog_error("unknown eid 0x%" PRIx64, eid);
      return CMS_INVALID_PID;
   }

   if (eInfo->flags & EIF_MULTIPLE_INSTANCES_OR_THREADS)
   {
      /*
       * We must explicitly get a new DlsInfo in this case because
       * at this point, there cannot possibly be a dInfo in the 
       * dlsInfo dlist for this app.
       */
      targetDinfo = getNewDlsInfo(eid);
   }
   else
   {
      /*
       * getDlsInfo will return a dInfo structure if one already exists,
       * otherwise, it will create a new one.
       */
      targetDinfo = getDlsInfo(eid);
   }

   if (targetDinfo == NULL)
   {
      cmsLog_error("Could not create new DlsInfo");
      return CMS_INVALID_PID;
   }

   /*
    * OK, we are now ready to launch targetDinfo
    */
   if (argsLength > 0)
   {
      if (argsLength > DLS_OPT_ARGS_LENGTH)
      {
         cmsLog_error("optional args length %d is greater than max %d, ignored",
                      argsLength, DLS_OPT_ARGS_LENGTH);
      }
      else
      {
         cmsLog_debug("setting optional args %.*s", (int)argsLength, args);
         snprintf(targetDinfo->optArgs, sizeof(targetDinfo->optArgs), "%.*s", (int)argsLength, args);
      }
   }

   if ( targetDinfo->state == DLS_NOT_RUNNING )
   {
      launchApp(targetDinfo);
   }
   else
   {
      cmsLog_error("Target app in bad/unexpected state: eid=0x%" PRIx64 " state=%d pid=%d",
                    eid, targetDinfo->state, targetDinfo->pid);
      return CMS_INVALID_PID;
   }

   return targetDinfo->pid;
}


void processStartAppMsg(DlsInfo *dInfo, CmsMsgHeader **msg)
{
   SINT32 pid;
   char *args = (char *) ((*msg)+1);

   /*
    * The wordData in a CMS_MSG_START_APP should only contain the eid
    * (should not have pid in it).
    */
   pid = startApp((*msg)->wordData, args, (*msg)->dataLength);


   /* We return the pid of the process in this reply msg, not CmsRet code */
   processMsgSimpleFooter(dInfo, pid, msg);

   return;
}


void processRestartAppMsg(DlsInfo *dInfo, CmsMsgHeader **msg)
{
   SINT32 pid;
   RestartAppMsgBody *msgBody;
   CmsEntityId targetEid;
   char *args = NULL;
   UINT32 argsLength = 0;

   if ((*msg)->dataLength < sizeof(RestartAppMsgBody))
   {
      cmsLog_error("Invalid message length %d, expected %zu", 
                   (*msg)->dataLength, sizeof(RestartAppMsgBody));
      processMsgSimpleFooter(dInfo, CMSRET_INVALID_ARGUMENTS, msg);
      return;
   }

   msgBody = (RestartAppMsgBody *)((*msg) + 1);
   targetEid = msgBody->eid;

   /* Check if command line arguments are provided */
   if (strlen(msgBody->cmdline) > 0)
   {
      args = msgBody->cmdline;
      argsLength = strlen(args);
   }

   cmsLog_notice("Restarting app with EID 0x%" PRIx64 ", args: %s", 
                 targetEid, args ? args : "(none)");

   /*
    * First we have to possibly stop an existing instance of this app.
    */
   stopApp(targetEid);

   /*
    * Now start the app.  When starting an app, we just want the generic eid.
    * The pid (in the specific eid) was only needed to stop the app.
    */
   pid = startApp(GENERIC_EID(targetEid), args, argsLength);

   processMsgSimpleFooter(dInfo, pid, msg);

   return;
}


void processStopAppMsg(DlsInfo *dInfo, CmsMsgHeader **msg)
{
   StopAppMsgBody *msgBody;
   CmsEntityId targetEid;

   if ((*msg)->dataLength < sizeof(StopAppMsgBody))
   {
      cmsLog_error("Invalid message length %d, expected %zu", 
                   (*msg)->dataLength, sizeof(StopAppMsgBody));
      processMsgSimpleFooter(dInfo, CMSRET_INVALID_ARGUMENTS, msg);
      return;
   }

   msgBody = (StopAppMsgBody *)((*msg) + 1);
   targetEid = msgBody->eid;

   cmsLog_notice("Stopping app with EID 0x%" PRIx64, targetEid);
   stopApp(targetEid);

   /* always tell the caller that we stopped the APP */
   processMsgSimpleFooter(dInfo, CMSRET_SUCCESS, msg);

   return;
}


CmsRet sendResponse(DlsInfo *dInfo, const CmsMsgHeader *msg)
{
    CmsRet ret;
    if (msg->flags_response != 1)
    {
        cmsLog_error("Unexpected cms message! flags_reponse should be 1");
        return CMSRET_INTERNAL_ERROR;
    }
    if ((dInfo->cachedRequest.type == msg->type) &&
            (dInfo->cachedRequest.dst == msg->src) &&
            (dInfo->cachedRequest.sequenceNumber == msg->sequenceNumber))
    {
        /* cachedRequest matches: the original sender used flags_useResponseFd,
         * so deliver the response on responseFd where it is blocking. */
        cmsLog_debug("sending to responseFd of eid 0x%" PRIx64 ", msg type=0x%x src=0x%" PRIx64 " seq=%d",
                msg->dst, msg->type, msg->src, msg->sequenceNumber);
        ret = oalMsg_send(dInfo->responseFd, msg);
        memset((void *)&dInfo->cachedRequest, 0x00, sizeof(dInfo->cachedRequest));
        dInfo->cachedRequest.type = CMS_MSG_INVALID_TYPE;
    }
    else
    {
        /* Response does not match cachedRequest (or no cachedRequest).
         * Route to commFd for the app's main message loop to handle. */
        cmsLog_debug("sending response to commFd of eid 0x%" PRIx64 ","
                " msg type=0x%x src=0x%" PRIx64 " seq=%d",
                msg->dst, msg->type, msg->src, msg->sequenceNumber);
        ret = oalMsg_send(dInfo->commFd, msg);
    }
    return ret;
}

/** A common send response function used by various processXXX msg functions.
 *
 * Sends a reply using the same msg buffer that held the request and frees
 * the msg buffer.
 */
void processMsgSimpleFooter(DlsInfo *dInfo, CmsRet rv, CmsMsgHeader **msg)
{
   CmsRet ret;
   CmsEntityId tmpSrc;

   tmpSrc = (*msg)->src;
   (*msg)->src = (*msg)->dst;
   (*msg)->dst = tmpSrc;

   (*msg)->flags_request = 0;
   (*msg)->flags_response = 1;
   (*msg)->dataLength = 0;
   (*msg)->wordData = rv;

   /* The response message should always be sent to responseFd. */
   ret = sendResponse(dInfo, (*msg));
   if (ret != CMSRET_SUCCESS)
   {
      if (!bcmUtl_isShutdownInProgress())
      {
         cmsLog_error("send response for msg 0x%x failed, ret=%d", (*msg)->type, ret);
      }
   }
   else
   {
      cmsLog_debug("sent response for msg 0x%x dst=0x%" PRIx64 " data=0x%x",
                   (*msg)->type, (*msg)->dst, (*msg)->wordData);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(*msg);

   return;
}


void processIsAppRunning(DlsInfo *dInfo, CmsMsgHeader **msg)
{
   DlsInfo *targetDinfo;
   CmsEntityId targetEid;
   CmsRet rv;
   AppStatusQueryMsgBody *msgBody;

   rv = CMSRET_OBJECT_NOT_FOUND;

   msgBody = (AppStatusQueryMsgBody *)((*msg) + 1);
   targetEid = msgBody->eid;

   cmsLog_debug("targetEid = 0x%" PRIx64, targetEid);

   targetDinfo = getExistingDlsInfo(targetEid);

   if (targetDinfo && targetDinfo->state == DLS_RUNNING)
   {
      rv = CMSRET_SUCCESS;
   }

   cmsLog_debug("ret = %d -- if ret ==0, appl. is running.", rv);
   processMsgSimpleFooter(dInfo, rv, msg);

}


void processIsAppActive(DlsInfo *dInfo, CmsMsgHeader **msg)
{
   DlsInfo *targetDinfo;
   CmsEntityId targetEid;
   CmsRet rv;
   AppStatusQueryMsgBody *msgBody;

   rv = CMSRET_OBJECT_NOT_FOUND;

   msgBody = (AppStatusQueryMsgBody *)((*msg) + 1);
   targetEid = msgBody->eid;

   cmsLog_debug("targetEid = 0x%" PRIx64, targetEid);

   targetDinfo = getExistingDlsInfo(targetEid);

   if (targetDinfo)
   {
      if (targetDinfo->state == DLS_RUNNING || targetDinfo->state == DLS_LAUNCHED)
          rv = CMSRET_SUCCESS;
   }

   cmsLog_debug("ret = %d -- if ret ==0, appl. is running.", rv);
   processMsgSimpleFooter(dInfo, rv, msg);

}


void processGetShmId(DlsInfo *dInfo, CmsMsgHeader **msg)
{
   CmsMsgHeader *m = (*msg);

   if (m->flags_request)
   {
      cmsLog_notice("returning shmId=%d to eid=0x%" PRIx64, shmId, m->src);
      processMsgSimpleFooter(dInfo, shmId, msg);
   }
   else
   {
      cmsLog_debug("Ignoring GET_SHMID with bad flags (%d/%d/%d) "
                   "src=0x%" PRIx64 " dst=0x%" PRIx64,
                   m->flags_request, m->flags_response,
                   m->flags_event, m->src, m->dst);
      CMSMEM_FREE_BUF_AND_NULL_PTR(*msg);
   }
   return;
}


void processDumpEidInfo(DlsInfo *dInfo, CmsMsgHeader **msg)
{
   const CmsEntityInfo *eInfo;
   CmsRet ret=CMSRET_SUCCESS;

   if ((*msg)->wordData)
   {
      if (NULL == (eInfo = cmsEid_getEntityInfo((*msg)->wordData)))
      {
         printf("eInfo for %d (0x%x) not found!\n",
               (*msg)->wordData, (*msg)->wordData);
         ret = CMSRET_INVALID_PARAM_NAME;
      }
      else
      {
         cmsEid_dumpEntityInfo(eInfo);
      }
   }
   else
   {
      eInfo = cmsEid_getFirstEntityInfo();
      while (eInfo)
      {
         cmsEid_dumpEntityInfo(eInfo);
         eInfo = cmsEid_getNextEntityInfo(eInfo);
      }
   }

   processMsgSimpleFooter(dInfo, ret, msg);
}


void processDumpMsgConnections(DlsInfo *req_dInfo, CmsMsgHeader **msg)
{
   DlsInfo *dInfo;
   UINT32 count=0;

   printf("\nDumping all CMS msg connection info:\n\n");

   // This loop dumps a combination of dynamic conn info (dInfo) and
   // static EID info (eInfo)
   dlist_for_each_entry(dInfo, &dlsInfoHead, dlist)
   {
      printf("===== conn %p ====\n", dInfo);
      printf("   name   =%s\n", dInfo->eInfo->name);
      printf("   flags  =0x%x\n", dInfo->eInfo->flags);
      printf("   state  =%d\n", dInfo->state);
      printf("   commFd =%d\n", dInfo->commFd);
      if (dInfo->eInfo->flags & (EIF_SERVER|EIF_SERVER_TCP))
      {
         printf("   serverFd=%d\n", dInfo->serverFd);
      }
      printf("   pid    =%d\n", dInfo->pid);
      printf("   genericEid =0x%" PRIx64 "\n", dInfo->eInfo->eid);
      if (dInfo->eInfo->flags & EIF_MULTIPLE_INSTANCES_OR_THREADS)
      {
         printf("   specificEid=0x%" PRIx64 "\n", dInfo->specificEid);
      }
      printf("\n\n");
      count++;
   }
   printf("Total msg conn (DlsInfo) = %d\n\n", count);

   if (req_dInfo && msg)
   {
      processMsgSimpleFooter(req_dInfo, CMSRET_SUCCESS, msg);
   }
   return;
}


/*
 * Shutting down the system gracefully can prevent hangs (see Jira-10576)
 * and is also useful for modular software update.
 */
void processTerminateMsg(DlsInfo *dInfo, CmsMsgHeader **msg)
{
   bcmuLog_knotice("smd received TERMINATE msg! TERMINATE all CMS apps and exit.\n");

   // We probably came here due to busybox reboot, which calls bcm_boot_launcher
   // which calls K25smd which sends CMS_MSG_TERMINATE to smd.
   // If the app which requested the reboot did not declareShutdownInProgress,
   // do so here, eventhough it is not smd that requested the shutdown.
   if (!bcmUtl_isShutdownInProgress())
   {
      bcmUtl_declareShutdownInProgress("smd-terminated");
   }

   shutdownSourceDinfo = dInfo;

   /* send out TERMINATE messages to all running processes in the dInfo list.
    * Not clear if there is enough time for all these apps to receive the
    * TERMINATE msg and take action before busybox shuts everything down.
    * Maybe move this up to processRebootMsg() ?
    */
   cleanupDls();

   // Most of the time, CMS_MSG_TERMINATE is request/response, but in some
   // special cases, this message is sent as an event so no response is needed.
   if ((*msg)->flags_request)
   {
      processMsgSimpleFooter(dInfo, CMSRET_SUCCESS, msg);
      cmsLog_notice("all apps terminated, sent reply");
   }

   cmsMem_free(dInfo);

   keepLooping = FALSE;

   sleep(SMD_SHUTDOWN_SLEEP_SECS);
   exit(0);
}
