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
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/select.h>

#include "cms_retcodes.h"
#include "bcm_retcodes.h"
#include "cms_params.h"
#include "cms_msg.h"
#include "cms_mem.h"
#include "cms_tms.h"
#include "bcm_ulog.h"
#include "bcm_fsutils.h"


/* small hack: need direct access to low level send and receive functions in
 * the CMS msg lib. */
extern CmsRet oalMsg_send(SINT32 fd, const CmsMsgHeader *buf);
extern CmsRet oalMsg_receive(SINT32 fd, CmsMsgHeader **buf, UINT32 *timeout);
extern CmsRet oalMsg_receive_with_fd(SINT32 fd, CmsMsgHeader **buf, SINT32 *received_fd, UINT32 *timeout);

/** Info about an app which has connected to the message bus.  Same idea as
 *  DlsInfo in smd/oal_event.c.
 */
typedef struct
{
   DlistNode      dlist;    /** handle for doubly-linked list */
   SINT32         commFd;   /**< Unix domain socket for events to this app. It is used in all cases except response msgs. */
   SINT32         responseFd; /**< Unix domain socket for synchronous incomming response messages to this app. */
   CmsEntityId    eid;      /**< EID of the app */
   CmsMsgHeader   cachedRequest;  /**<cache the last cms request sent from this process, if both request and useResponseFd bit is set in that request. */
} ConnInfo;

DLIST_HEAD(connInfoHead);
static UINT32 lastMsgConnWarnThresh = BCM_MSG_CONN_WARNING_THRESHOLD;
fd_set readFdsMaster;
SINT32 commFdServer = CMS_INVALID_FD;
SINT32 managerFd = CMS_INVALID_FD;
SINT32 maxFd = -1;


/* forward declarations */
static SINT32 routerLoop();
static ConnInfo *getConnInfoByCommFd(int fd);
static ConnInfo *getConnInfoByEid(CmsEntityId eid);
static ConnInfo *allocateConnInfo(CmsEntityId eid);
static void notifyManagerAppLaunched(CmsEntityId eid);
static void finalizeConnInfoSetup(ConnInfo *conn);
static BcmRet verifyEidConstraints(CmsEntityId eid);
static CmsRet sendResponse(ConnInfo *conn, const CmsMsgHeader *msg);
static void processDumpMsgConnections(void);
static void processAppTermination(int fd);
static void processMessage(int fd, CmsMsgHeader *msg);
static void processMsgSimpleFooter(ConnInfo *conn, CmsRet rv, CmsMsgHeader *msg);
static void checkMsgConnWarnThresh();

/* Helper functions for routerLoop */
static void handleExistingConnection(int fd);
static void handleCommFdServerAccept(void);


void initSystem()
{
   // Stay attached to the app that started me, usually xyz_md.  If it exits,
   // I will also exit.
   // setsid();
   // signal(SIGINT, SIG_IGN);

   signal(SIGPIPE, SIG_IGN);
}


CmsRet initMsgBus(const char *busName, SINT32 *commFdServer)
{
   bcmuLog_notice("entered: busName=%s", busName);
   return cmsMsg_initServerSocket(busName, BCM_MSG_BUS_MESSAGE_BACKLOG, commFdServer);
}


void usage()
{
   printf("usage: bcm_msgd -c component_name [-v num]\n");
   return;
}

int main(int argc, char **argv)
{
   SINT32 c, logLevelNum;
   UBOOL8 useConfiguredLogLevel=TRUE;
   BcmuLogLevel logLevel=BCMULOG_DEFAULT_LEVEL;
   char *compName=NULL;
   const char *busName=NULL;
   char uniqueName[256]={0};
   int rv;

   /* parse command line args */
   while ((c = getopt(argc, argv, "c:v:")) != -1)
   {
      switch(c)
      {
      case 'v':
         logLevelNum = atoi(optarg);
         if (logLevelNum == 0)
         {
            bcmuLog_setLevel(BCMULOG_LEVEL_ERR);
         }
         else if (logLevelNum == 1)
         {
            bcmuLog_setLevel(BCMULOG_LEVEL_NOTICE);
         }
         else
         {
            bcmuLog_setLevel(BCMULOG_LEVEL_DEBUG);
         }
         useConfiguredLogLevel = FALSE;
         break;

      case 'c':
         compName = optarg;
         break;

      default:
         usage();
         bcmuLog_error("bad arguments, exit");
         exit(-1);
      }
   }

   if (compName == NULL)
   {
      usage();
      exit(-1);
   }

   if (useConfiguredLogLevel)
   {
      // TODO: read saved logLevel from MDM?
      bcmuLog_setLevel(logLevel);
   }

   // There are multiple bcm_msgd, so add unique info to name for logging.
   snprintf(uniqueName, sizeof(uniqueName), "bcm_msgd[%s]", compName);
   bcmuLog_setName(uniqueName);

   busName = cmsMsg_componentNameToBusName(compName);
   if (busName == NULL)
   {
      bcmuLog_error("Unsupported component name %s", compName);
      exit(-1);
   }

   initSystem();

   CmsRet ret = initMsgBus(busName, &commFdServer);
   if (ret != CMSRET_SUCCESS)
   {
      bcmuLog_error("Msg bus initialization of %s failed", busName);
      exit(-1);
   }
   bcmuLog_notice("commFdServer=%d", commFdServer);

   rv = (int)routerLoop();

   return rv;
}


/** This is the main message routing loop of this message bus.
 */
SINT32 routerLoop()
{
   fd_set readFds;
   int rv, i;

   bcmuLog_notice("Entered:");

   FD_ZERO(&readFdsMaster);
   FD_SET(commFdServer, &readFdsMaster);
   UPDATE_MAXFD(commFdServer);
   while (1)
   {
      /* set our bit masks according to the master */
      readFds = readFdsMaster;

      bcmuLog_debug("Going into select loop....");
      /* wait for one or more fds to become ready */
      rv = select(maxFd+1, &readFds, NULL, NULL, NULL);
      if (rv < 0)
      {
         // we shouldn't be getting any signals, so just quit.
         bcmuLog_error("select returned %d errno=%d", rv, errno);
         return -1;
      }
      if (rv == 0)
      {
         // we did not set a timeout, so a return of 0 means something wrong.
         bcmuLog_error("select returned 0.  Just exit.");
         return -2;
      }

      // rc > 0, look through fds
      for (i = 0; i < maxFd+1; i++)
      {
          if (!FD_ISSET(i, &readFds))
          {
              continue;
          }

          bcmuLog_debug("fd %d is set", i);

          // Handle existing connections first, server sockets last
          if (i == commFdServer)
          {
              continue;
          }

          // Something happened on an existing connection
          handleExistingConnection(i);
      }  /* end of for loop through readFds */

      /* Handle new connections on server sockets */
      if (FD_ISSET(commFdServer, &readFds))
      {
          handleCommFdServerAccept();
      }
   }

   return 0;
}


/** Handle activity on an existing connection (message from app).
 *
 * @param fd (IN) File descriptor that has activity
 */
static void handleExistingConnection(int fd)
{
   CmsMsgHeader *msg = NULL;
   CmsRet ret;

   bcmuLog_debug("calling oalMsg_receive on fd %d", fd);
   ret = oalMsg_receive(fd, &msg, NULL);
   bcmuLog_debug("ret=%d", ret);

   if (ret == CMSRET_SUCCESS)
   {
       processMessage(fd, msg);
   }
   else if (ret == CMSRET_DISCONNECTED)
   {
       processAppTermination(fd);
       FD_CLR(fd, &readFdsMaster);
       close(fd);
       if (fd == managerFd)
       {
           if (bcmUtl_isShutdownInProgress())
           {
               /* system is shutting down, I should quietly exit too */
               exit(0);
           }
           else
           {
               bcmuLog_error("detected exit of bus manager app, bcm_msgd will also exit.");
               exit(-3);
           }
       }
   }
   else
   {
       bcmuLog_error("Unknown error %d on fd %i", ret, fd);
       // TODO: Should I close the fd?  count number of errors?  delay?
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
}


/** Handle new connection on commFdServer (async communication).
 */
static void handleCommFdServerAccept(void)
{
   struct sockaddr_un clientAddr;
   UINT32 sockAddrSize;
   SINT32 fd;
   SINT32 received_fd = CMS_INVALID_FD;
   CmsMsgHeader *msg = NULL;
   CmsRet ret;
   ConnInfo *conn = NULL;

   sockAddrSize = sizeof(clientAddr);
   if ((fd = accept(commFdServer, (struct sockaddr *)&clientAddr, &sockAddrSize)) < 0)
   {
       bcmuLog_error("accept IPC connection failed. errno=%d", errno);
       return;
   }

   bcmuLog_debug("accepted new connection from app on fd %d", fd);

   /*
    * When an app calls cmsMsg_init(), that function will send
    * us an APP_LAUNCHED message to identify itself. At the same time,
    * the app passes its responseFd over this commFd using SCM_RIGHTS
    * (ancillary data), establishing both channels in a single connection.
    */
   ret = oalMsg_receive_with_fd(fd, &msg, &received_fd, NULL);
   if (ret != CMSRET_SUCCESS)
   {
       bcmuLog_error("could not receive launch msg, ret=%d", ret);
       goto error_cleanup;
   }

   /* Validate message type */
   if (msg->type != CMS_MSG_APP_LAUNCHED)
   {
       bcmuLog_error("wrong message type (0x%x) expected CMS_MSG_APP_LAUNCHED", msg->type);
       goto error_cleanup;
   }

   /* Find or create ConnInfo */
   conn = getConnInfoByEid(msg->src);
   if (conn == NULL)
   {
       /* Validate EID constraints (checks for duplicate EID, multi-instance consistency) */
       if (verifyEidConstraints(msg->src) != BCMRET_SUCCESS)
       {
           bcmuLog_error("Failed to verify EID constraints for eid=0x%" PRIx64, msg->src);
           goto error_cleanup;
       }

       conn = allocateConnInfo(msg->src);
       if (conn == NULL)
       {
           goto error_cleanup;
       }
   }
   else
   {
       if (conn->commFd != CMS_INVALID_FD)
       {
           /*
            * Check if the old commFd is still valid by checking if it's in readFdsMaster.
            * If it is, the old connection is only a real duplicate for a singleton EID.
            * A multi-instance/thread EID carries a thread id in its upper 32 bits, and
            * the kernel never gives the same thread id to two live tasks, so a new
            * connection claiming this EID proves the previous owner has exited and its
            * id was recycled.  The old commFd is still open only because a forked child
            * inherited a copy, so we never saw EOF.  Treat it as stale.
            */
           if (FD_ISSET(conn->commFd, &readFdsMaster) && THREAD_ID_IN_EID(msg->src) == 0)
           {
               /* Old connection is still active - this is a real duplicate */
               bcmuLog_error("ConnInfo already has active commFd=%d for eid=0x%" PRIx64,
                            conn->commFd, msg->src);
               goto error_cleanup;
           }
           else
           {
               /* Old connection is stale (client closed it during retry, or its
                * thread id was recycled) - replace it */
               bcmuLog_notice("Replacing stale commFd=%d with new fd=%d for eid=0x%" PRIx64,
                              conn->commFd, fd, msg->src);
               if (FD_ISSET(conn->commFd, &readFdsMaster))
               {
                   FD_CLR(conn->commFd, &readFdsMaster);
               }
               close(conn->commFd);
               conn->commFd = CMS_INVALID_FD;
               if (conn->responseFd != CMS_INVALID_FD)
               {
                   close(conn->responseFd);
                   conn->responseFd = CMS_INVALID_FD;
               }
               memset((void *)&conn->cachedRequest, 0x00, sizeof(conn->cachedRequest));
               conn->cachedRequest.type = CMS_MSG_INVALID_TYPE;
           }
       }
   }

   /* Set the FDs */
   conn->commFd = fd;
   conn->responseFd = received_fd;
   bcmuLog_notice("set commFd=%d and responseFd=%d for eid=0x%" PRIx64, fd, received_fd, msg->src);

   /* Finalize the setup unconditionally since both FDs are acquired */
   finalizeConnInfoSetup(conn);

   CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
   return;

error_cleanup:
   close(fd);
   if (received_fd >= 0) close(received_fd);
   CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
}


ConnInfo *getConnInfoByEid(CmsEntityId eid)
{
   ConnInfo *conn;

   dlist_for_each_entry(conn, &connInfoHead, dlist)
   {
      if (conn->eid == eid)
      {
         return conn;
      }
   }

   return NULL;
}


/** Allocate and initialize a new ConnInfo structure.
 *  All FDs are set to invalid - caller must set them appropriately.
 */
static ConnInfo *allocateConnInfo(CmsEntityId eid)
{
   ConnInfo *conn;

   if ((conn = cmsMem_alloc(sizeof(ConnInfo), ALLOC_ZEROIZE)) == NULL)
   {
      bcmuLog_error("could not allocate ConnInfo for eid=0x%" PRIx64, eid);
      return NULL;
   }

   conn->commFd = CMS_INVALID_FD;
   conn->responseFd = CMS_INVALID_FD;
   conn->eid = eid;
   conn->cachedRequest.type = CMS_MSG_INVALID_TYPE;
   dlist_prepend((DlistNode *) conn, &connInfoHead);

   bcmuLog_notice("allocated ConnInfo for eid=0x%" PRIx64, eid);
   return conn;
}


/** Notify manager that a new app has fully connected to the message bus.
 *  This should only be called after both commFd and responseFd are set.
 */
static void notifyManagerAppLaunched(CmsEntityId eid)
{
   if (managerFd != CMS_INVALID_FD)
   {
      char msgBuf[sizeof(CmsMsgHeader)]={0};
      CmsMsgHeader *msg = (CmsMsgHeader *)msgBuf;
      msg->type = CMS_MSG_APP_LAUNCHED;
      msg->src = eid;
      msg->dst = EID_SMD;
      msg->flags_event = 1;
      oalMsg_send(managerFd, msg);
      bcmuLog_notice("notified manager about app eid=0x%" PRIx64, eid);
   }
}


/** Finalize ConnInfo setup once both commFd and responseFd are ready.
 *  Adds commFd to readFdsMaster and notifies manager.
 */
static void finalizeConnInfoSetup(ConnInfo *conn)
{
   if (conn->commFd == CMS_INVALID_FD || conn->responseFd == CMS_INVALID_FD)
   {
      bcmuLog_error("UNEXPECTED: finalizeConnInfoSetup called but commFd=%d responseFd=%d for eid=0x%" PRIx64,
                    conn->commFd, conn->responseFd, conn->eid);
      return;
   }

   /* Add commFd to readFdsMaster if not already added */
   if (!FD_ISSET(conn->commFd, &readFdsMaster))
   {
      bcmuLog_notice("Both FDs ready for eid=0x%" PRIx64 ", adding commFd=%d to readFdsMaster",
                     conn->eid, conn->commFd);
      FD_SET(conn->commFd, &readFdsMaster);
      UPDATE_MAXFD(conn->commFd);
   }

   checkMsgConnWarnThresh();
   notifyManagerAppLaunched(conn->eid);
}


ConnInfo *getMultiInstanceThreadConnEid(int genericEid)
{
   ConnInfo *conn;

   dlist_for_each_entry(conn, &connInfoHead, dlist)
   {
      // conn->eid contains a threadId __AND__ the generic portion of conn->eid
      // matches the genericEid that was passed in.
      if ((THREAD_ID_IN_EID(conn->eid) != 0) &&
          (GENERIC_EID(conn->eid) == (unsigned int)genericEid))
      {
         return conn;
      }
   }

   return NULL;
}


ConnInfo *getConnInfoByCommFd(int fd)
{
   ConnInfo *conn;

   dlist_for_each_entry(conn, &connInfoHead, dlist)
   {
      if (conn->commFd == fd)
      {
         return conn;
      }
   }

   return NULL;
}

static void checkMsgConnWarnThresh()
{
   CmsTimestamp ts;
   ConnInfo *conn;
   UINT32 count=0;
   UINT32 newThresh;

   // Check 20% of the time
   cmsTms_get(&ts);
   if ((ts.sec % 5) != 0)
   {
      return;
   }

   dlist_for_each_entry(conn, &connInfoHead, dlist)
   {
      count++;
   }

   // print warning if we exceed the last warning threshold by 10%
   newThresh = lastMsgConnWarnThresh + (lastMsgConnWarnThresh / 10);
   if (count > newThresh)
   {
      bcmuLog_error("Possible msg conn leak, count=%d", count);
      processDumpMsgConnections();
      lastMsgConnWarnThresh = newThresh;
   }

   return;
}


void processDumpMsgConnections()
{
   ConnInfo *conn;
   UINT32 count=0;

   printf("\nDumping all bcm_msgd connection info:\n\n");
   printf("bus manager fd=%d\n\n", managerFd);


   dlist_for_each_entry(conn, &connInfoHead, dlist)
   {
      printf("===== conn %p ====\n", conn);
      printf("      fd =%d\n", conn->commFd);
      printf("      eid=0x%" PRIx64 "\n", conn->eid);
      printf("\n\n");
      count++;
   }

   printf("Total msg conn = %d\n\n", count);
   return;
}


/** Verify EID constraints before creating a new ConnInfo.
 *  Checks for duplicate connections and multi-instance/thread consistency.
 */
static BcmRet verifyEidConstraints(CmsEntityId eid)
{
   ConnInfo *conn;

   bcmuLog_notice("validating eid=0x%" PRIx64, eid);

   // check for duplicate connections using the same EID
   conn = getConnInfoByEid(eid);
   if (conn != NULL)
   {
      bcmuLog_error("a connection from eid 0x%" PRIx64 " already exists!", eid);
      return BCMRET_OBJECT_ALREADY_EXISTS;
   }

   // check for multi-instance/thread consistency.
   if (THREAD_ID_IN_EID(eid) != 0)
   {
      // This connection is coming from a multi-instance/thread app, so there
      // must not be any existing connections from this EID that does not
      // have thread id (meaning it was a single instance/single thread)
      conn = getConnInfoByEid(GENERIC_EID(eid));
      if (conn != NULL)
      {
         bcmuLog_error("Got connection from 0x%" PRIx64 ", but there is an existing conn from 0x%" PRIx64,
                       eid, conn->eid);
         return BCMRET_INVALID_ARGUMENTS;
      }
   }
   else
   {
      // This connection is coming from a single instance/thread app, so there
      // must not be any connections from this generic eid that are
      // multi-instance/thread.
      conn = getMultiInstanceThreadConnEid(eid);
      if (conn != NULL)
      {
         bcmuLog_error("Got connection from 0x%" PRIx64 ", but there is an existing conn from 0x%" PRIx64,
                    eid, conn->eid);
         return BCMRET_INVALID_ARGUMENTS;
      }
   }
   return BCMRET_SUCCESS;
}

void processAppTermination(int fd)
{
   ConnInfo *conn;

   bcmuLog_notice("fd=%d", fd);

   if ((conn = getConnInfoByCommFd(fd)) == NULL)
   {
      bcmuLog_error("Could not find ConnInfo for fd %d", fd);
      return;
   }
   bcmuLog_notice("termination detected for eid 0x%x", conn->eid);

   // Let manager know about app termination
   if (managerFd != CMS_INVALID_FD)
   {
      char msgBuf[sizeof(CmsMsgHeader) + sizeof(appTermiatedMsgBody)]={0};
      CmsMsgHeader *msg = (CmsMsgHeader *)msgBuf;
      appTermiatedMsgBody *body = (appTermiatedMsgBody *) (msg + 1);
      msg->type = CMS_MSG_APP_TERMINATED;
      msg->src = EID_BCM_MSGD;
      msg->dst = EID_SMD;  // traditionally, smd handles app launch & terminations
      msg->flags_event = 1;
      msg->dataLength = sizeof(appTermiatedMsgBody);
      body->eid = conn->eid;
      oalMsg_send(managerFd, msg);
   }

   // Clean up my own state
   if (conn->responseFd != CMS_INVALID_FD)
   {
      /* No need to call FD_CLR for responseFd because it was never added
       * to readFdsMaster in the first place.
       */
      close(conn->responseFd);
   }
   dlist_unlink((DlistNode *) conn);
   cmsMem_free(conn);
   return;
}


void processMessage(int fd, CmsMsgHeader *msg)
{
   ConnInfo *srcConn = NULL;
   ConnInfo *dstConn = NULL;

   bcmuLog_notice("Got msg on fd %d type=0x%x src=0x%" PRIx64 " dst=0x%" PRIx64 " "
                 "(%d/%d/%d) wordData=0x%x dataLen=%d",
                  fd, msg->type, msg->src, msg->dst,
                  msg->flags_request, msg->flags_response, msg->flags_event,
                  msg->wordData, msg->dataLength);

   srcConn = getConnInfoByEid(msg->src);
   if (srcConn != NULL && msg->flags_request && msg->flags_useResponseFd)
   {
       srcConn->cachedRequest = *msg;
   }

   if (msg->dst == EID_BCM_MSGD)
   {
      // Message is for the msg bus daemon itself.  There should be only a few of these.
      switch(msg->type)
      {
      case CMS_MSG_SET_BUS_MANAGER:
         if (managerFd != CMS_INVALID_FD)
         {
            bcmuLog_error("Bus manager fd is already set! (%d)", managerFd);
         }
         else
         {
            bcmuLog_notice("set manager fd %d (eid 0x%" PRIx64 ")", fd, msg->src);
            managerFd = fd;
         }
         break;

      case CMS_MSG_SET_LOG_LEVEL:
         bcmuLog_setLevel(msg->wordData);
         processMsgSimpleFooter(srcConn, CMSRET_SUCCESS, msg);
         break;

      case CMS_MSG_SET_LOG_DESTINATION:
         bcmuLog_error("SET_LOG_DESTINATION not supported.  Use SET_LOG_DESTINATION_MASK instead.");
         processMsgSimpleFooter(srcConn, CMSRET_INVALID_ARGUMENTS, msg);
         break;

      case CMS_MSG_SET_LOG_DESTINATION_MASK:
         bcmuLog_setDestMask(msg->wordData);
         processMsgSimpleFooter(srcConn, CMSRET_SUCCESS, msg);
         break;

      case CMS_MSG_DUMP_MSG_CONNECTIONS:
         processDumpMsgConnections();
         processMsgSimpleFooter(srcConn, CMSRET_SUCCESS, msg);
         break;

      case CMS_MSG_TERMINATE:
         // This message should be sent as an event, bcm_msgd will not reply.
         bcmuLog_notice("got TERMINATE msg, exit now");
         exit(0);
         break;

      default:
         bcmuLog_error("Cannot handle msg_type 0x%x from 0x%" PRIx64 " fd %d",
                       msg->type, msg->src, fd);
         break;
      }
   }
   else
   {
      dstConn = getConnInfoByEid(msg->dst);
      if (dstConn != NULL)
      {
         bcmuLog_debug("normal routing msg 0x%x to 0x%" PRIx64 " msg->flags_response=%d",
                 msg->type, dstConn->eid, msg->flags_response);
         if (msg->flags_response == 1)
         {
            sendResponse(dstConn, msg);
         }
         else
         {
            oalMsg_send(dstConn->commFd, msg);
         }
      }
      else
      {
         /* Unknown dst eid; if it is a cms event or request, send it to manager
          * else it is a response message and we should drop it.  This can happen if
          * the destination app sent out a request and exited before getting the response.
          */
         if (msg->flags_response != 1 && managerFd != CMS_INVALID_FD)
         {
            bcmuLog_debug("forwarding non-response msg 0x%x src=0x%" PRIx64 " unknown dst=0x%" PRIx64 " "
                          "to managerFd %d",
                          msg->type, msg->src, msg->dst, managerFd);
            oalMsg_send(managerFd, msg);
         }
      }
   }

   return;
}

CmsRet sendResponse(ConnInfo *conn, const CmsMsgHeader *msg)
{
    CmsRet ret;
    if (msg->flags_response != 1)
    {
        bcmuLog_error("Unexpected cms message! flags_reponse should be 1");
        return CMSRET_INTERNAL_ERROR;
    }

    if ((conn->cachedRequest.type == msg->type) &&
            (conn->cachedRequest.dst == msg->src) &&
            (conn->cachedRequest.sequenceNumber == msg->sequenceNumber))
    {
        ret = oalMsg_send(conn->responseFd, msg);
        memset((void *)&conn->cachedRequest, 0x00, sizeof(conn->cachedRequest));
        conn->cachedRequest.type = CMS_MSG_INVALID_TYPE;
    }
    else
    {
        ret = oalMsg_send(conn->commFd, msg);
    }
    return ret;
}

void processMsgSimpleFooter(ConnInfo *conn, CmsRet rv, CmsMsgHeader *msg)
{
   CmsEntityId tmpSrc;

   if (conn == NULL)
   {
      bcmuLog_error("conn is NULL!");
      return;
   }

   tmpSrc = msg->src;
   msg->src = msg->dst;
   msg->dst = tmpSrc;
   msg->flags_request = 0;
   msg->flags_response = 1;
   msg->dataLength = 0;
   msg->wordData = rv;

   sendResponse(conn, msg);
   return;
}
