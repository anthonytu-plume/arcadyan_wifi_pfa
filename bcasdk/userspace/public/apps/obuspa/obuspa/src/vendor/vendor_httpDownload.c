/* 
 * <:copyright-BRCM:2025:proprietary:standard
 * 
 *    Copyright (c) 2025 Broadcom 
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
 * :>
 */

/* http and https download code, ported from BCM tr69c httpDownloadCms.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <ctype.h>
#include <sys/utsname.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <time.h>

#include "cms_util.h"

#include "bcm_webproto.h"
#include "usp_err_codes.h"
#include "vendor_op_firmware.h"


// Global var for holding any faults when talking to Controller, needed by
// libbcm_webproto
CmsRet downloadFault = CMSRET_SUCCESS;

char downloadUrl[1024];
char downloadRedirectUrl[1024];

// from vendor_op_firmware.c
extern VendorDownloadState gDownloadState;

const char *webproto_getAcsUrl(void)
{
   return downloadUrl;
}

const char *webproto_getRedirectUrl(void)
{
   return downloadRedirectUrl;
}

CmsRet webproto_getFault(void)
{
   return downloadFault;
}

void webproto_setFault(CmsRet fault)
{
   downloadFault = fault;
   return;
}

eWanState getWanState(void)
{
   return eWAN_ACTIVE;
}

UBOOL8 isTimeSynchronized(void)
{
   return TRUE;
}


// Copied from tr69c/webproto/www.c.  Need local obuspa version.  tr69c
// version has some GPON and CMS code in it.
int www_EstablishConnection(struct sockaddr_storage host_addr, int *sock_fd)
{
  int fd;
  long flags;
  int  saLen;

  if (host_addr.ss_family == AF_INET)
  {
      saLen = sizeof(struct sockaddr_in);
  }
  else if (host_addr.ss_family == AF_INET6)
  {
      saLen = sizeof(struct sockaddr_in6);
  }
  else
  {
     cmsLog_error("neither af_inet nor af_inet6!");
     return -1;
  }

  if ((fd = socket(host_addr.ss_family, SOCK_STREAM, 0)) < 0) {
    return -1;
  }

  /* set non-blocking */
  flags = (long) fcntl(fd, F_GETFL);
  flags |= O_NONBLOCK;
  if (fcntl(fd, F_SETFL, flags) == -1)
  {
    /* set non-blocking failed */
    close(fd);
    return -1;
  }

  errno = 0;
  if (connect(fd, (struct sockaddr *)&host_addr, saLen) < 0) {
    if (errno != EINPROGRESS) {
      /* connect failed */
      close(fd);
      return -2;
    }
  }

   cmsLog_notice("start non-blocking connect to server on fd=%d", fd);
   *sock_fd = fd;
   return 0;
}



// All of these ddownload* funcs aree from httpDownloadCms.c
// obuspa uses own copy not shared with tr69c

static SessionAuth getSessionAuth;
static HttpTask    httpDownload;

static void downloadConnected(void *a);

void setInformState(eInformState state)
{
   // XXXTODO: do we need to track this in obuspa?
   cmsLog_debug("ignore for now informState=%d", state);
   return;
}

UINT32 addInformEventToList(UINT8 event)
{
   // XXXTODO: do we need to track this in obuspa?
   cmsLog_debug("entered with event=%d", event);
   return 0;
}

void saveTR69StatusItems(void)
{
   // XXXTODO: not clear what obuspa should do
   return;
}

void sendDownloadFault(void)
{
   // XXXTODO: not clear what obuspa should do
   return;
}

void downloadStop(VendorDownloadState *dlState, char *msg, int status)
{
    cmsLog_notice("Entered: status=%d downloadFault=%d msg=%s",
                 status, downloadFault, msg);

    if (dlState->magicId != WEBPROTO_MAGICID_VENDOR_DLSTATE)
    {
       cmsLog_error("Bad magicId, expected 0x%x got 0x%x",
                    WEBPROTO_MAGICID_VENDOR_DLSTATE, dlState->magicId);
       return;
    }

    if (httpDownload.wio)
    {
        wget_Disconnect(httpDownload.wio);
        httpDownload.wio = NULL;
    }
    if ( httpDownload.authHdr != NULL )
    {       
        CMSMEM_FREE_BUF_AND_NULL_PTR(httpDownload.authHdr);
    }   
    if ( httpDownload.postMsg != NULL )
    {
        CMSMEM_FREE_BUF_AND_NULL_PTR(httpDownload.postMsg);
        httpDownload.postLth = 0;
    }
    httpDownload.xfrStatus  = eDownloadDone;
    httpDownload.eHttpState = eClosed;
    httpDownload.eAuthState = sIdle;   
    httpDownload.callback = NULL;   

    dlState->uspErr = status;
    if (dlState->uspErr == USP_ERR_OK)
    {
        // should be a NULL msg
        if (msg)
        {
           cmsLog_error("status=0, but got msg %s", msg);
        }
        // should be no downloadfault
        if (downloadFault != 0)
        {
           cmsLog_error("status=0, but got downloadfault=%d", downloadFault);
        }
        memset(dlState->errMsg, 0, sizeof(dlState->errMsg));
    }
    else
    {
       cmsLog_error("status=%d downloadfault=%d msg=%s",
                    dlState->uspErr, downloadFault, msg);
       strncpy(dlState->errMsg, msg, sizeof(dlState->errMsg)-1);
    }

    downloadFault = 0;
    dlState->status = 2;  // done, tell eventLoop to break out

    return;
}

// This is a "unified" GetData and GetAuth handler.  (in original tr69c code,
// these were 2 separate functions.)  The way it works here: we send a GET
// with no authentication header.  If that works, get the data and we are done.
// If we get a 401 auth required, then we generate an auth header.  Now there
// are 2 possible paths from this point:
// (a) if the server told us to close this connection, we will and start a
//     new connection and do a new GET which includes the auth header.
// (b) if the server did not tell us to close this connection, we will send
//     another GET with the auth header on this existing connection.  This
//     path is not tested.
static void downloadGetDataAuth(void *a)
{
    tWget *wg = (tWget *) a;
    HttpTask *ht = &httpDownload;
    SessionAuth *sa = &getSessionAuth;
    VendorDownloadState *dlState = (VendorDownloadState *) ht->callback;

    if (wg->magicId != WEBPROTO_MAGICID_WGEXT)
    {
       cmsLog_error("Bad magicId, expected 0x%x got 0x%x",
                    WEBPROTO_MAGICID_WGEXT, wg->magicId);
       return;
    }

    cmsLog_notice("Entered: wg->status=%d", wg->status);

    if (wg->status == iWgetStatus_Ok)
    {
        cmsLog_notice("status_code=%d content_length=%d transferEncoding=%s",
                     wg->hdrs->status_code, wg->hdrs->content_length, wg->hdrs->TransferEncoding);

        if (wg->hdrs->status_code == 200 && 
            ((wg->hdrs->content_length > 0) ||
             (wg->hdrs->TransferEncoding && streq(wg->hdrs->TransferEncoding,"chunked"))))
        {
            int mlth = 0;
            UBOOL8 currLoggingSOAP = loggingSOAP;

            cmsLog_debug("Starting download from %s", dlState->body.url);
            loggingSOAP = FALSE; // disable SOAP log so that image is not printed out at console

            dlState->imgBuf = readResponse(wg, &mlth, 0);

            cmsLog_notice("return download rambuf %p with length %d", dlState->imgBuf, mlth);
            if (mlth == 0) {
               /* if control falls thru to here send a fault status to ACS */
               cmsLog_error("Download from %s failed, mlth=0", dlState->body.url);
               downloadStop(dlState, "Unable to connect to download server", USP_ERR_COMMAND_FAILURE);
            } 
            else if((dlState->imgBuf != NULL) && (mlth > 0))
            {
                dlState->actualFileSize = (UINT32) mlth;
                downloadStop(dlState, NULL, USP_ERR_OK);
            }
            // restore loggingSOAP to previous value
            loggingSOAP = currLoggingSOAP;
        }
        else if (wg->hdrs->status_code == 401)
        {
            cmsLog_error("Server sent us 401, authHdr=%p", ht->authHdr);
            if (ht->authHdr == NULL)
            {
                // We have not sent out an authHdr yet, so if a username/passwd is configured,
                // we can send one out now.
                if (IS_EMPTY_STRING(dlState->body.username) ||
                    IS_EMPTY_STRING(dlState->body.password))
                {
                   cmsLog_error("server requires auth but no username/password configured");
                   downloadStop(dlState, "server requires authentication", USP_ERR_COMMAND_FAILURE);
                   return;
                }

                // Server requires auth, and we have not sent out an
                // authHdr before, and we have username/password.  So send
                // it out.  This code was previously in downloadGetAuth
                   
                // read and discard any body in the 401 response.
                if (wg->hdrs->content_length > 0)
                {
                   int mlth = 0;
                   char *tmpBuf = readResponse(wg, &mlth, 0);
                   CMSMEM_FREE_BUF_AND_NULL_PTR(tmpBuf);
                }

                cmsLog_notice("Got 401: Generating auth header %s/%s", 
                             dlState->body.username,
                             dlState->body.password);
                ht->authHdr = generateAuthorizationHdrValue(sa,
                                               wg->hdrs->wwwAuthenticate,
                                               "GET",
                                               ht->wio->uri,
                                               dlState->body.username,
                                               dlState->body.password);
                if (ht->authHdr == NULL)
                {
                   downloadStop(dlState, "Download server has unknow authentication header format", USP_ERR_COMMAND_FAILURE);
                   return;
                }

                if ((ht->wio->hdrs->Connection != NULL) &&
                    !strcasecmp(ht->wio->hdrs->Connection,"close"))
                {
                   cmsLog_notice("close connection and reconnect with Authorization header");
                   ht->wio->cbActive = 0;  // make sure wio is freed since we allocate another one next line.
                   wget_Disconnect(ht->wio);

                   // Start new connection
                   ht->wio = wget_Connect(dlState->body.url, downloadConnected, dlState);
                   if (ht->wio == NULL) {
                      downloadStop(dlState, "Failed to connect download server", USP_ERR_COMMAND_FAILURE);
                   } else {
                      cmsLog_notice("Add authHdr for next time");
                      wget_AddPostHdr(ht->wio,"Authorization", ht->authHdr);
                   }
               }
               else
               {
                  // Do not close existing connection.  Just resend with the
                  // Authorization header
                  wget_AddPostHdr(ht->wio,"Authorization", ht->authHdr);

                  cmsLog_debug("Send GET request again with auth header");
                  wget_GetData(ht->wio, downloadGetDataAuth, (void *)ht);
               }
            }
            else
            {
               // ht->authHdr is not NULL, which means we have sent out our
               // auth header.  If we get 401 again that means our
               // username/passwd was not accepted by server
               cmsLog_error("server authentication failure from %s failed. Status = %d",
                         dlState->body.url, wg->hdrs->status_code);
               downloadStop(dlState, "File transfer server authentication failure", USP_ERR_COMMAND_FAILURE);
            }
        }
        else if (wg->hdrs->status_code == 404)
        {
            cmsLog_error("Download file cannot be found from %s failed. Status = %d",
                         dlState->body.url, wg->hdrs->status_code);
            downloadStop(dlState, "Download file cannot be found", USP_ERR_COMMAND_FAILURE);
        }
        else if (wg->hdrs->status_code >= 100 && wg->hdrs->status_code <= 199)
        {
            // 100-199 are "informational", so ignore them.
            return;
        }
        else if (wg->hdrs->status_code >= 200 && wg->hdrs->status_code <= 299)
        {
            cmsLog_error("got unexpected success status_code=%d", wg->hdrs->status_code);
            // 200-299 are "success", with 200 == OK.  Normally, we should not
            // fall into this block.  Should be handled by first block 
            // which checked for status_code == 200.
            return;
        }
        else
        {
            cmsLog_error("Download from %s failed. Status = %d\n",
                         dlState->body.url, wg->hdrs->status_code);
            downloadStop(dlState, "Download failed", USP_ERR_COMMAND_FAILURE);
        }
    }
    else
    {
        /* if control falls thru to here send a fault status to ACS */
        cmsLog_error("Download from %s failed. Status = %d %s\n", dlState->body.url, wg->status, wg->msg);
        downloadStop(dlState, "Unable to connect to download server", USP_ERR_COMMAND_FAILURE);
    }
}

// called via fd to server is connected/writable, listener callback do_connect,
// which calls report_status, which calls tWgetInternal->cb
static void downloadConnected(void *a)
{
    tWget *wg = (tWget *) a;
    VendorDownloadState *dlState = (VendorDownloadState *) wg->handle;
    HttpTask *ht = &httpDownload;

    if (wg->magicId != WEBPROTO_MAGICID_WGEXT)
    {
       cmsLog_error("Bad magicId, expected 0x%x got 0x%x",
                    WEBPROTO_MAGICID_WGEXT, wg->magicId);
       return;
    }

    if (dlState->magicId != WEBPROTO_MAGICID_VENDOR_DLSTATE)
    {
       cmsLog_error("Bad magicId, expected 0x%x got 0x%x",
                    WEBPROTO_MAGICID_VENDOR_DLSTATE, dlState->magicId);
       return;
    }

    cmsLog_notice("Entered: wg->status=%d", wg->status);

    if (wg->status != 0)
    {
        downloadStop(dlState, "Unable to connect to download server", USP_ERR_COMMAND_FAILURE);
        return;      
    }

    // This is not a callback, it is a pointer to gDownloadState
    ht->callback = (CallBack) wg->handle;

    wget_GetData(ht->wio, downloadGetDataAuth,(void *)ht);

    return;
}

/* this callback is called from eventLoop, scheduled via cmsTmr_set in startSownload_child
 * we have to use wget_Connect in case of authentication in which case
 * we need to control the connection 
 */
void downloadStart(void *handle)
{
    VendorDownloadState *dlState = (VendorDownloadState *) handle;
    HttpTask    *ht = &httpDownload;

    cmsLog_notice("Entered:");

    if (dlState->magicId != WEBPROTO_MAGICID_VENDOR_DLSTATE)
    {
       cmsLog_error("Bad magicId, expected 0x%x got 0x%x",
                    WEBPROTO_MAGICID_VENDOR_DLSTATE, dlState->magicId);
       return;
    }

    // Start of new download, init state
    memset(ht, 0, sizeof(struct HttpTask));
    memset(&getSessionAuth,0, sizeof(struct SessionAuth));

    if (strstr(dlState->body.url, "http:") == NULL &&
        strstr(dlState->body.url, "https:") == NULL)
    {
        cmsLog_error("Unsupported protocol in url %s", dlState->body.url);
        downloadStop(dlState, "Protocol not supported", USP_ERR_COMMAND_FAILURE);
        return;
    }

    // clear any authHdr left from previous connection.
    CMSMEM_FREE_BUF_AND_NULL_PTR(ht->authHdr);

    // If successful, wget_Connect will set a callback to do_connect, which will
    // be called by eventLoop when we actually connect to server.
    ht->wio = wget_Connect(dlState->body.url, downloadConnected, dlState);
    if (ht->wio == NULL)
    {
        cmsLog_error("wget_Connect to download server failed: %s", wget_LastErrorMsg());
        downloadStop(dlState, "Connect to download server failed", USP_ERR_COMMAND_FAILURE);
    }
    else
    {
        wget_ClearPostHdrs(ht->wio);
    }

    return;
}


// Thiis is copied from tr69c/main/eventCms.c, customized for obuspa.
// This event loop is used by both vendor_op_firmware.c for download and
// vendor_op_configfile.c for upload.  It must not reference any global
// variables so that (in theory) we can support simultaneous upload and
// download (although in real life, that should be very rare).
void vendor_up_down_eventLoop(WebprotoCB *appCB, int *childStatusPtr)
{
   int            i, n;
   int            res;
   fd_set         rfds, wfds, efds;
   struct timeval tm;
   Listener       *l;
   UINT32         nextEventMs;  /* number of milli-seconds until next event */
   UBOOL8         keepLooping=TRUE;
   CmsRet         ret;

   while (keepLooping)
   {
      /*
       * Set the select fds structures based on the registered listeners.
       */
      n = 0;
      FD_ZERO(&rfds);
      FD_ZERO(&wfds);
      FD_ZERO(&efds);
      for (l = appCB->listeners; l != NULL; l = l->next)
      {
         /* paranoid check */
         if ((l->fd < MIN_LISTENER_FD) || (l->fd > MAX_LISTENER_FD))
         {
            cmsLog_error("Don't set fd=%d", l->fd);
            continue;
         }

         switch (l->type)
         {
            case iListener_Read:
               FD_SET(l->fd, &rfds);
               break;
            case iListener_Write:
               FD_SET(l->fd, &wfds);
               break;
            case iListener_ReadWrite:
               FD_SET(l->fd, &rfds);
               FD_SET(l->fd, &wfds);
               break;
            case iListener_Except:
               FD_SET(l->fd, &efds);
               break;
            default:
               cmsLog_error("Impossible error: illegal listener type (%d)", l->type);
               break;
         }
         if (n <= l->fd)
         {
            n = l->fd + 1;
         }
      }

      /*
       * Set our select timeout based on time to next event in our timer handle.
       * Periodic inform is also inside of the timer handle.
       */
      if ((ret = cmsTmr_getTimeToNextEvent(appCB->tmrHandle, &nextEventMs)) == CMSRET_NO_MORE_INSTANCES)
      {
         cmsLog_debug("no more events, set timeout to %d", EVENTLOOP_MAX_SLEEP_SECS);
         tm.tv_sec  = EVENTLOOP_MAX_SLEEP_SECS;
         tm.tv_usec = 0;
      }
      else
      {
         const UINT32 sched_lag_time=10;

         /* stole this little piece of code from oal_event.c */
         /* add another 10ms to the next scheduled event so that by the time
          * we wake up, it will definately be time for that event to execute. */
         if (nextEventMs < UINT32_MAX - sched_lag_time)
         {
            nextEventMs += sched_lag_time;
         }

         tm.tv_sec = nextEventMs / MSECS_IN_SEC;
         tm.tv_sec = (tm.tv_sec > EVENTLOOP_MAX_SLEEP_SECS) ? EVENTLOOP_MAX_SLEEP_SECS : tm.tv_sec;
         tm.tv_usec = (nextEventMs % MSECS_IN_SEC) * USECS_IN_MSEC;
      }

      /*
       * Now call select() using the info we constructed in the two
       * previous blocks of code.
       */
      cmsLog_debug("calling select with timeout %ld.%03ld secs",
                      tm.tv_sec, (tm.tv_usec / USECS_IN_MSEC));
      res = select(n, &rfds, &wfds, &efds, &tm);

      if (res < 0 && errno != EINTR)
      {
         cmsLog_error("Error in select (%d=%s)", errno, strerror(errno));
         continue;
      }
      else if (res < 0 && errno == EINTR)
      {
         /* interrupted by some signal, just go do select again. */
         continue;
      }

      /*
       * service all timer events that are due (there may be no events due
       * if we woke up from select because of activity on the fds).
       */
      cmsTmr_executeExpiredEvents(appCB->tmrHandle);


      /* Now service the listener events, if any (res may be 0) */
      for (i = 0; i < res; ++i)
      {
         /* this is to keep trying until the number of fd returned from*/
         /* the select are processed */
         for (l = appCB->listeners; l; l = l->next)
         {
            if (FD_ISSET(l->fd, &rfds) || FD_ISSET(l->fd, &wfds) || FD_ISSET(l->fd, &efds))
            {
               /* Clear the fd in the fdset so we don't call the func again */
               FD_CLR(l->fd, &rfds);
               FD_CLR(l->fd, &wfds);
               FD_CLR(l->fd, &efds);

               l->func(l->handle);    /* l is invalid following this call */
               break;
            }
         }
      }

      cmsLog_debug("dlState status=%d", *childStatusPtr);
      if (*childStatusPtr == 2)
         keepLooping = FALSE;
   }   /* end of while (keepLooping) */

   cmsLog_notice("Exit: status=%d", *childStatusPtr);

   return;
}

