/***********************************************************************
 *
 *  Copyright (c) 2006-2007  Broadcom Corporation
 *  All Rights Reserved
 *
 * <:label-BRCM:2006:DUAL/GPL:standard
 * 
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 * 
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 * 
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 * 
 * :>
 *
 ************************************************************************/


/* OS dependent messaging functions go here */

#include <sys/socket.h>
#include <sys/un.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <fcntl.h>
#include <errno.h>
#include <inttypes.h>
#include "../oal.h"
#include "cms_util.h"
#include "bcm_ulog.h"
#include "bcm_fsutils.h"
#include "sysutil.h"


static CmsRet waitForReadWriteAvailable(SINT32 fd, int mode, UINT32 timeout);
static UBOOL8 retrieveFdFromControlMsg(struct msghdr *msg, SINT32 *received_fd);

SINT32 oalMsg_initCommClientSocket(const char *msgBusName)
{
   struct sockaddr_un serverAddr;
   SINT32 fd, rc;

   /*
    * Create a unix domain socket.
    */
   fd = socket(AF_LOCAL, SOCK_STREAM, 0);
   if (fd < 0)
   {
      cmsLog_error("Could not create comm socket");
      return fd;
   }

   /*
    * Set close-on-exec, even though all apps should close their
    * fd's before fork and exec.
    */
   if ((rc = fcntl(fd, F_SETFD, FD_CLOEXEC)) != 0)
   {
      cmsLog_error("set close-on-exec failed for comm socket, rc=%d errno=%d", rc, errno);
      close(fd);
      return -1;
   }

   /*
    * Connect to the socket server.
    */
   memset(&serverAddr, 0, sizeof(serverAddr));
   serverAddr.sun_family = AF_LOCAL;
   cmsUtl_strncpy(serverAddr.sun_path, msgBusName, sizeof(serverAddr.sun_path)-1);
   serverAddr.sun_path[sizeof(serverAddr.sun_path)-1] = '\0';

   rc = connect(fd, (struct sockaddr *) &serverAddr, sizeof(serverAddr));
   if (rc != 0)
   {
      cmsLog_debug("connect to comm socket %s failed, rc=%d errno=%d", msgBusName, rc, errno);
      close(fd);
      return -1;
   }
   else
   {
      cmsLog_debug("commFd=%d connected to comm message router", fd);
   }

   return fd;
}

CmsRet oalMsg_initClientSockets(CmsEntityId eid, UINT32 flags, const char *busName,
                                void **msgHandle)
{
   CmsMsgHandle *handle;
   SINT32 argThreadId = THREAD_ID_IN_EID(eid);
   SINT32 actualThreadId = sysUtl_getThreadId();

   if (flags & EIF_MULTIPLE_INSTANCES_OR_THREADS)
   {
      if ((argThreadId != 0) && (argThreadId != actualThreadId))
      {
         // This function will generate a specific EID if appropriate.  But
         // some existing code may pass in the threadId, so make sure it is
         // correct.
         cmsLog_error("Only the generic EID should be used, eid=0x%" PRIx64, eid);
         return CMSRET_INVALID_ARGUMENTS;
      }
   }
   else
   {
      if (argThreadId != 0)
      {
         cmsLog_error("This is a single instance/thread app, so no threadId should be passed in");
         return CMSRET_INVALID_ARGUMENTS;
      }
   }

   if ((handle = (CmsMsgHandle *) cmsMem_alloc(sizeof(CmsMsgHandle), ALLOC_ZEROIZE)) == NULL)
   {
      cmsLog_error("could not allocate storage for msg handle");
      return CMSRET_RESOURCE_EXCEEDED;
   }

   /* store caller's eid in the msgHandle */
   if (flags & EIF_MULTIPLE_INSTANCES_OR_THREADS)
   {
      /* this entity can have multiple instances or threads.
       * Set handle->eid to the specific eid.
       * Note that sysUtl_getThreadId returns the caller's thread id. In a
       * single-threaded process, the thread id is equal to the
       * process id as returned by getpid. In a multithreaded process,
       * all threads have the same pid, but each one has a unique threadId.
       */
      handle->eid = MAKE_SPECIFIC_EID(actualThreadId, eid);
   }
   else
   {
      /* this is a single instance, single thread entity.
       * set handle->eid to the generic eid.
       */
      handle->eid = eid;
   }

   cmsUtl_strncpy(handle->busName, busName, sizeof(handle->busName)-1);


    /* Initialize commFd for asynchronous communication */
    handle->commFd = oalMsg_initCommClientSocket(handle->busName);
    if (handle->commFd < 0)
    {
       cmsLog_debug("commFd initialization failed, rc=%d", handle->commFd);
       cmsMem_free(handle);
       return CMSRET_INTERNAL_ERROR;
    }

    /* Create an anonymous socket pair for the response channel */
    int fds[2];
    if (socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, fds) < 0)
    {
       cmsLog_error("socketpair failed! errno=%d", errno);
       close(handle->commFd);
       cmsMem_free(handle);
       return CMSRET_INTERNAL_ERROR;
    }

    handle->responseFd = fds[0];

    /* send a launched message to smd/bcm_msgd via commFd, passing fds[1] */
    CmsMsgHeader launchMsg = EMPTY_MSG_HEADER;

    launchMsg.type = CMS_MSG_APP_LAUNCHED;
    launchMsg.src = handle->eid;
    launchMsg.dst = EID_SMD;
    launchMsg.flags_event = 1;
    launchMsg.wordData = getpid();

    if (oalMsg_send_with_fd(handle->commFd, &launchMsg, fds[1]) != CMSRET_SUCCESS)
    {
       cmsLog_error("Failed to send APP_LAUNCHED via commFd with fd passing!");
       close(fds[0]);
       close(fds[1]);
       close(handle->commFd);
       cmsMem_free(handle);
       return CMSRET_INTERNAL_ERROR;
    }
    else
    {
       cmsLog_debug("sent LAUNCHED message to smd via commFd");
    }

    /* Close the server's end of the pipe in the client */
    close(fds[1]);

   /* successful, set handle pointer */
   *msgHandle = (void *) handle;

   return CMSRET_SUCCESS;
}


void oalMsg_cleanup(void **msgHandle)
{
   CmsMsgHandle *handle = (CmsMsgHandle *) *msgHandle;

   if (handle->commFd != CMS_INVALID_FD)
   {
      cmsLog_notice("closing commFd for eid 0x%" PRIx64, handle->eid);
      close(handle->commFd);
   }

   if (handle->responseFd != CMS_INVALID_FD)
   {
      cmsLog_notice("closing responseFd for eid 0x%" PRIx64, handle->eid);
      close(handle->responseFd);
   }

   CMSMEM_FREE_BUF_AND_NULL_PTR((*msgHandle));

   return;
}


CmsRet oalMsg_getEventHandle(const CmsMsgHandle *msgHandle, void *eventHandle)
{
   SINT32 *fdPtr = (SINT32 *) eventHandle;

   *fdPtr = msgHandle->commFd;

   return CMSRET_SUCCESS;
}


CmsRet oalMsg_send(SINT32 fd, const CmsMsgHeader *buf)
{
   return oalMsg_send_with_fd(fd, buf, -1);
}

CmsRet oalMsg_send_with_fd(SINT32 fd, const CmsMsgHeader *buf, SINT32 fd_to_send)
{
   UINT32 totalLen;
   SINT32 rc;
   CmsRet ret = CMSRET_SUCCESS;
   UINT32 totalWriteSoFar = 0;
   SINT32 totalRemaining = 0;
   char *outBuf = (char *)buf;

   if (cmsMsg_isLengthAboveMax(buf->dataLength))
   {
      return CMSRET_INVALID_ARGUMENTS;
   }

   {
      CmsMsgHeader *wrBuf = (CmsMsgHeader *) buf;
      wrBuf->magicCookie = CMS_MSG_MAGIC_COOKIE;
      wrBuf->dataLengthXOR = buf->dataLength ^ 0xffffffff;
   }

   totalLen = sizeof(CmsMsgHeader) + buf->dataLength;
   totalRemaining = (SINT32)totalLen;

   struct msghdr msg = {0};
   struct iovec iov[1];
   union {
      char buf[CMSG_SPACE(sizeof(int))];
      struct cmsghdr align;
   } u;

   msg.msg_name = NULL;
   msg.msg_namelen = 0;
   msg.msg_iov = iov;
   msg.msg_iovlen = 1;

   if (fd_to_send >= 0)
   {
      msg.msg_control = u.buf;
      msg.msg_controllen = sizeof(u.buf);
      struct cmsghdr *cmsg = CMSG_FIRSTHDR(&msg);
      cmsg->cmsg_level = SOL_SOCKET;
      cmsg->cmsg_type = SCM_RIGHTS;
      cmsg->cmsg_len = CMSG_LEN(sizeof(int));
      *((int *) CMSG_DATA(cmsg)) = fd_to_send;
   }
   else
   {
      msg.msg_control = NULL;
      msg.msg_controllen = 0;
   }

   while (totalWriteSoFar < totalLen)
   {
      iov[0].iov_base = outBuf;
      iov[0].iov_len = totalRemaining;

      rc = sendmsg(fd, &msg, 0);
      if (rc < 0)
      {
         if (errno == EPIPE)
         {
            cmsLog_debug("got EPIPE, dest app is dead");
            return CMSRET_DISCONNECTED;
         }
         else if ((errno == EAGAIN) || (errno == EWOULDBLOCK))
         {
            cmsLog_debug("got EAGAIN or EWOULDBLOCK, will retry!!!");
            if ((ret = waitForReadWriteAvailable(fd, 1, 5000)) != CMSRET_SUCCESS)
            {
               cmsLog_error("timeout!!!");
               return ret;
            }
            continue;
         }
         else
         {
            cmsLog_error("write failed, errno=%d", errno);
            return CMSRET_INTERNAL_ERROR;
         }
      }
      else
      {
         outBuf += rc;
         totalWriteSoFar += rc;
         totalRemaining -= rc;

         /* After the first successful sendmsg, clear the control message
          * so we don't send the file descriptor multiple times on partial writes. */
         msg.msg_control = NULL;
         msg.msg_controllen = 0;
      }
   }

   return ret;
}


// Validate the fields in the CMS Message header before using.  Since this
// is transmitted via a Unix Domain Socket, there is very little chance of
// data corruption.  However, Coverity considers any data read from the network
// as "tainted", so do some checking (especially the dataLength) to make Coverity happy.
static UBOOL8 isValidHeaderGetLength(const CmsMsgHeader *msg, UINT32 *dataLength)
{
   if (msg->magicCookie != CMS_MSG_MAGIC_COOKIE)
   {
      cmsLog_error("header has wrong magic cookie value! got 0x%x expected 0x%x", msg->magicCookie, CMS_MSG_MAGIC_COOKIE);
      return FALSE;
   }
   else if (msg->dataLength != (msg->dataLengthXOR ^ 0xffffffff))
   {
      cmsLog_error("dataLength mismatch! dataLength=0x%x XOR=0x%x", msg->dataLength, msg->dataLengthXOR);
      return FALSE;
   }
   else if (cmsMsg_isLengthAboveMax(msg->dataLength))
   {
      cmsLog_error("dataLength too long! got %d expected %d", msg->dataLength, CMS_MSG_MAX_LENGTH);
      return FALSE;
   }
   else if (!cmsMsg_isValidMsgType(msg->type))
   {
      return FALSE;
   }

   // TODO: check for valid srcEid, dstEid

   // In theory, every CMS Message must have 1 and only 1 of these bits set:
   // event, request, and response.  But in practice, there might be messages
   // where these bits are not set correctly.  Print an error, but do not
   // mark the header is invalid since it has already passed the other tests above.
   {
      UINT32 numBits=0;
      if (msg->flags_event)
         numBits++;
      if (msg->flags_request)
         numBits++;
      if (msg->flags_response)
         numBits++;

      if (numBits != 1)
      {
         cmsLog_error("Msg 0x%x from 0x%" PRIx64 " to 0x%" PRIx64 " has wrong bits set (event=%d req=%d resp=%d)",
                       msg->type, msg->src, msg->dst, 
                       msg->flags_event, msg->flags_request, msg->flags_response);
      }
   }

   if (dataLength != NULL)
   {
      *dataLength = msg->dataLength;
   }
   return TRUE;
}


static CmsRet waitForReadWriteAvailable(SINT32 fd, int mode, UINT32 timeout)
{
   struct timeval tv;
   fd_set fds;
   SINT32 rc;

   FD_ZERO(&fds);
   FD_SET(fd, &fds);

   tv.tv_sec = timeout / MSECS_IN_SEC;
   tv.tv_usec = (timeout % MSECS_IN_SEC) * USECS_IN_MSEC;

   if (mode == 0) // read
   {
      rc = select(fd+1, &fds, NULL, NULL, &tv);
   }
   else // write
   {
      rc = select(fd+1, NULL, &fds, NULL, &tv);
   }
   if ((rc == 1) && (FD_ISSET(fd, &fds)))
   {
      return CMSRET_SUCCESS;
   }
   else
   {
      return CMSRET_TIMED_OUT;
   }
}


CmsRet oalMsg_receive(SINT32 fd, CmsMsgHeader **buf, UINT32 *timeout)
{
   return oalMsg_receive_with_fd(fd, buf, NULL, timeout);
}


static UBOOL8 retrieveFdFromControlMsg(struct msghdr *msg, SINT32 *received_fd)
{
   struct cmsghdr *cmsg;
   UBOOL8 valid_fd_extracted = FALSE;
   UBOOL8 is_malformed = FALSE;

   for (cmsg = CMSG_FIRSTHDR(msg); cmsg != NULL; cmsg = CMSG_NXTHDR(msg, cmsg))
   {
      if (cmsg->cmsg_level == SOL_SOCKET && cmsg->cmsg_type == SCM_RIGHTS)
      {
         int num_fds = 0;
         /* CMSG_LEN(0) returns the header length including alignment padding */
         if (cmsg->cmsg_len >= CMSG_LEN(0))
         {
            num_fds = (cmsg->cmsg_len - CMSG_LEN(0)) / sizeof(int);
         }
         int *fds = (int *) CMSG_DATA(cmsg);

         /* We expect exactly one SCM_RIGHTS block with exactly one FD, and no truncation. */
         if (!valid_fd_extracted && !is_malformed && 
             num_fds == 1 && !(msg->msg_flags & MSG_CTRUNC))
         {
            int fd_in_msg = fds[0];
            if (received_fd)
            {
               *received_fd = fd_in_msg;
            }
            else
            {
               /* Caller didn't ask for the FD, but we received one. Close it to prevent leak. */
               close(fd_in_msg);
            }
            valid_fd_extracted = TRUE;
         }
         else
         {
            /* Malformed or malicious message containing multiple FDs, truncated FDs, 
             * or multiple SCM_RIGHTS blocks. Close all received FDs in this block. */
            cmsLog_error("SCM_RIGHTS msg has unexpected FDs (num_fds: %d, truncated: %d, valid_extracted: %d). Closing all.", 
                         num_fds, (msg->msg_flags & MSG_CTRUNC) != 0, valid_fd_extracted);
            int i;
            for (i = 0; i < num_fds; i++)
            {
               if (fds[i] >= 0)
               {
                  close(fds[i]);
               }
            }
            
            /* If we previously extracted a valid FD from an earlier block, revoke it 
             * because the overall message is malicious/malformed. */
            if (valid_fd_extracted && received_fd && *received_fd >= 0)
            {
               close(*received_fd);
               *received_fd = CMS_INVALID_FD;
            }
            valid_fd_extracted = FALSE;
            is_malformed = TRUE;
         }
      }
   }

   return valid_fd_extracted;
}


CmsRet oalMsg_receive_with_fd(SINT32 fd, CmsMsgHeader **buf, SINT32 *received_fd, UINT32 *timeout)
{
   CmsMsgHeader *msg_hdr;
   SINT32 rc;
   CmsRet ret;

   if (buf == NULL)
   {
      cmsLog_error("buf is NULL!");
      return CMSRET_INVALID_ARGUMENTS;
   }
   else
   {
      *buf = NULL;
   }

   if (received_fd)
   {
      *received_fd = CMS_INVALID_FD;
   }

   if (timeout)
   {
      if ((ret = waitForReadWriteAvailable(fd, 0, *timeout)) != CMSRET_SUCCESS)
      {
         return ret;
      }
   }

   msg_hdr = (CmsMsgHeader *) cmsMem_alloc(sizeof(CmsMsgHeader), ALLOC_ZEROIZE);
   if (msg_hdr == NULL)
   {
      cmsLog_error("alloc of msg header failed");
      return CMSRET_RESOURCE_EXCEEDED;
   }

   struct msghdr msg = {0};
   struct iovec iov[1];
   union {
      /* Allocate enough space to catch a malicious client sending multiple FDs.
       * If they send more than this, the kernel truncates and closes the rest. */
      char buf[CMSG_SPACE(sizeof(int) * 16)];
      struct cmsghdr align;
   } u;

   iov[0].iov_base = msg_hdr;
   iov[0].iov_len = sizeof(CmsMsgHeader);

   msg.msg_name = NULL;
   msg.msg_namelen = 0;
   msg.msg_iov = iov;
   msg.msg_iovlen = 1;
   msg.msg_control = u.buf;
   msg.msg_controllen = sizeof(u.buf);

   rc = recvmsg(fd, &msg, MSG_CMSG_CLOEXEC);
   if ((rc == 0) ||
       ((rc == -1) && ((errno == 131) || (errno == ECONNRESET))))  /* new 2.6.21 kernel seems to give us this before rc==0 */
   {
      /* broken connection */
      cmsMem_free(msg_hdr);
      return CMSRET_DISCONNECTED;
   }
   else if (rc < 0)
   {
      if (!bcmUtl_isShutdownInProgress())
      {
         cmsLog_error("bad read, rc=%d errno=%d", rc, errno);
      }
      cmsMem_free(msg_hdr);
      return CMSRET_INTERNAL_ERROR;
   }

   retrieveFdFromControlMsg(&msg, received_fd);

   if (rc != sizeof(CmsMsgHeader))
   {
      if (!bcmUtl_isShutdownInProgress())
      {
         cmsLog_error("bad read, rc=%d expected=%zu", rc, sizeof(CmsMsgHeader));
      }
      /* Note: If a valid FD was extracted, it is left in *received_fd.
       * The caller is responsible for closing it upon error return. */
      cmsMem_free(msg_hdr);
      return CMSRET_INTERNAL_ERROR;
   }

   UINT32 dataLength=0;

   if (!isValidHeaderGetLength(msg_hdr, &dataLength))
   {
      // This is really bad.  We have lost the message boundary on this message pipe, or
      // data is corrupted.  All reads after this will be bad also.
      /* Note: The caller is responsible for closing *received_fd on error. */
      cmsMem_free(msg_hdr);
      *buf = NULL;
      return CMSRET_INTERNAL_ERROR;
   }

   if (dataLength > 0)
   {
      UINT32 totalReadSoFar=0;
      SINT32 totalRemaining=dataLength;
      char *inBuf;
      CmsMsgHeader *newMsg;

      /* there is additional data in the message */
      newMsg = (CmsMsgHeader *) cmsMem_realloc(msg_hdr, sizeof(CmsMsgHeader) + dataLength);
      if (newMsg == NULL)
      {
         cmsLog_error("realloc to %zu bytes failed", (size_t)(sizeof(CmsMsgHeader) + dataLength));
         cmsMem_free(msg_hdr);
         *buf = NULL;
         return CMSRET_RESOURCE_EXCEEDED;
      }

      /* orig msg was freed by cmsMem_realloc, so now msg can point to newMsg */
      msg_hdr = newMsg;
      newMsg = NULL;

      inBuf = (char *) (msg_hdr + 1);
      while (totalReadSoFar < dataLength)
      {
         cmsLog_debug("reading segment: soFar=%u total=%d", totalReadSoFar, totalRemaining);
         /*
          * DO NOT apply caller's timeout here. Once the header is read and validated,
          * we MUST read the full message body to preserve message framing.
          *
          * Problem: If timeout expires mid-body (e.g., 1ms timeout with 116KB payload),
          * the unread body bytes remain in the socket buffer. The next oalMsg_receive()
          * call will read those bytes as a new message header, causing "wrong magic
          * cookie" errors and permanent stream corruption.
          *
          * Solution: Block on read() until all body data arrives. The socket is
          * blocking mode, so read() will return when data is available or on error.
          * The sender is expected to complete the transmission; if it crashes,
          * we will get rc<=0 (ECONNRESET or EOF) and return CMSRET_INTERNAL_ERROR.
          */

         /* coverity[tainted_data_argument][overflow_assign][overflow_sink] */
         /* coverity[tainted_data][remediation] */
         rc = read(fd, inBuf, totalRemaining);
         if (rc <= 0)
         {
            if (!bcmUtl_isShutdownInProgress())
            {
               cmsLog_error("bad data read, rc=%d errno=%d readSoFar=%d remaining=%d", rc, errno, totalReadSoFar, totalRemaining);
            }
            /* Note: The caller is responsible for closing *received_fd on error. */
            cmsMem_free(msg_hdr);
            *buf = NULL;
            return CMSRET_INTERNAL_ERROR;
         }
         else
         {
            inBuf += rc;
            totalReadSoFar += rc;
            totalRemaining -= rc;
         }
      }
   }

   *buf = msg_hdr;
   return CMSRET_SUCCESS;
}


SINT32 oalMsg_initCommServerSocket(const char *msgBusName, SINT32 backlog)
{
   struct sockaddr_un serverAddr;
   SINT32 fd, rc;

   // Delete socket name in case previous instance exited without cleanup.
   unlink(msgBusName);

   if ((fd = socket(AF_LOCAL, SOCK_STREAM, 0)) < 0)
   {
      bcmuLog_error("Could not create comm socket");
      return fd;
   }
   /*
    * Set close-on-exec, even though all apps should close their
    * fd's before fork and exec.
    */
   if ((rc = fcntl(fd, F_SETFD, FD_CLOEXEC)) != 0)
   {
      bcmuLog_error("set close-on-exec failed for comm socket, rc=%d errno=%d", rc, errno);
      close(fd);
      return -1;
   }

   memset(&serverAddr, 0, sizeof(serverAddr));
   serverAddr.sun_family = AF_LOCAL;
   cmsUtl_strncpy(serverAddr.sun_path, msgBusName, sizeof(serverAddr.sun_path)-1);
   serverAddr.sun_path[sizeof(serverAddr.sun_path)-1] = '\0';

   rc = bind(fd, (struct sockaddr *) &serverAddr, sizeof(serverAddr));
   if (rc != 0)
   {
      bcmuLog_error("bind to %s failed, rc=%d errno=%d", msgBusName, rc, errno);
      close(fd);
      return -1;
   }

   rc = listen(fd, backlog);
   if (rc != 0)
   {
      bcmuLog_error("listen to %s failed, rc=%d errno=%d", msgBusName, rc, errno);
      close(fd);
      return -1;
   }

   bcmuLog_notice("comm message bus socket (%s) opened (fd=%d)", msgBusName, fd);

   return fd;
}
