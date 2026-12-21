/******************************************************************************
*
* <:copyright-BRCM:2016:proprietary:voice
* 
*    Copyright (c) 2016 Broadcom 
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
*
******************************************************************************/

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/epoll.h>
#include <sys/prctl.h>

#include <endpoint_api.h>
#include <voiceLog.h>

#include "rtp.h"
#include "rtcpprivate.h"
#ifdef BRCM_IQCTL
#include <iqctl_common.h> /* For ingress QOS */
#include <iqctl_api.h>    /* For ingress QOS */
#endif /* BRCM_IQCTL */

/* --- Constants, types and macros ----------------------------------------- */
#define POLL_DELAY_MS           10
#define EPOLL_NUM_EVTS          5
#define PKT_BUFFER_SIZE         2048

#define RET_ON_ERR(status, arg, retval)   do {                         \
      status = arg;                                                    \
      if (status) {                                                    \
         rtpLogErr("[%d]: Error - %s", __LINE__, strerror(errno));     \
         return retval;                                                \
      }                                                                \
   } while (0)

#define VALIDATE_HANDLE(handle, retval)   do {                         \
      if ((handle) < 0 || (handle) >= ARRAY_SIZE(cfgs)) {              \
         rtpLogErr("Invalid handle '%d'", (handle));                   \
         return retval;                                                \
      }                                                                \
   } while (0)

#define VALIDATE_ENABLED(handle, retval)   do {                        \
      VALIDATE_HANDLE(handle, retval);                                 \
      if (!cfgs[(handle)].enabled) {                                   \
         rtpLogInfo("Session '%d' is not enabled", (handle));          \
         return retval;                                                \
      }                                                                \
   } while (0)

#define VALIDATE_SOCKET(stream, retval)   do {                         \
      if ((stream)->fd < 0) {                                          \
         rtpLogInfo("No socket for session %d", (stream)->handle);     \
         return retval;                                                \
      }                                                                \
   } while (0)

typedef union 
{
   struct sockaddr_in  v4addr;
   struct sockaddr_in6 v6addr;
} addr_t;

typedef enum 
{
   RTPTYPE=1,
   RTCPTYPE
}socket_type_t;

struct stream_cfg
{
   int             handle;

   int             fd;
   unsigned char   tos;
   unsigned int    ssrc;
   void            (*data_cb)(int handle, void *packet, int length);

   addr_t          local_addr;
   int             port;
   socklen_t       local_addr_len;

   addr_t          remote_addr;   
   socklen_t       remote_addr_len;
   socket_type_t   socket_type;
#ifdef BRCM_TC
   unsigned int    tc_handle;
#endif
};

struct session_cfg
{
   int                 enabled;
   struct stream_cfg   rtp;
   struct stream_cfg   rtcp;
   rtcpstats_t         rtcpstats;
};


/* --- Function Declarations ----------------------------------------------- */
static void *rtp_main(void *arg);
static int stream_allocate(int *handle);
static int stream_open(struct stream_cfg *stream, int port,
                       BOS_IP_ADDRESS *addr, RTPRECVCB cb, unsigned char tos);
static void stream_close(struct stream_cfg *stream);
static void stream_send(struct stream_cfg *stream, void *buf, int length);
static socklen_t stream_set_addr(addr_t *addr,
                                 BOS_IP_ADDRESS *bos_addr, int port);

/* --- Variables ----------------------------------------------------------- */
static struct session_cfg cfgs[VOICE_MAX_CNX] = {{ 0 }};
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_t rtp_tid;
static int stop = 1;
static int pfd;

/* --- Functions ----------------------------------------------------------- */
void rtpInit(void)
{
   pthread_attr_t attributes;
   int status;
   int i;

   pthread_mutex_lock(&lock);
   if (!stop)
   {
      rtpLogErr("Already running");
      pthread_mutex_unlock(&lock);
      return;
   }

   /* Initialize config structure */
   memset(&cfgs, 0, sizeof(cfgs));
   for (i = 0; i < ARRAY_SIZE(cfgs); i++)
   {
      cfgs[i].rtp.handle = i;
      cfgs[i].rtcp.handle = i;
      cfgs[i].rtp.fd = -1;
      cfgs[i].rtcp.fd = -1;
      cfgs[i].rtp.socket_type = RTPTYPE;
      cfgs[i].rtcp.socket_type = RTCPTYPE;
      memset(&cfgs[i].rtcpstats, 0, sizeof(cfgs[i].rtcpstats));
   }

   stop = 0;
   pthread_mutex_unlock(&lock);

   /* Start the RTP thread */
   RET_ON_ERR(status, pthread_attr_init(&attributes), );
   RET_ON_ERR(status, pthread_attr_setinheritsched(&attributes, 0), );
   RET_ON_ERR(status, pthread_create(&rtp_tid, &attributes, &rtp_main, NULL), );
}

void rtpDeinit(void)
{
   int i;

   /* Stop the main thread and wait for it to close */
   pthread_mutex_lock(&lock);
   stop = 1;
   pthread_mutex_unlock(&lock);
   pthread_join(rtp_tid, NULL);

   /* Cleanup any outstanding sockets */
   for (i = 0; i < ARRAY_SIZE(cfgs); i++)
   {
      rtpClose(&i);
   }
}

int rtpOpen(int rtp_port, int rtcp_port, BOS_IP_ADDRESS *local_addr,
            RTPRECVCB rtp_cb, RTPRECVCB rtcp_cb, unsigned char tos,
            int *handle)
{
   int ret;

   pthread_mutex_lock(&lock);

   /* Allocate an empty session */
   ret = stream_allocate(handle);
   if (ret)
   {
      pthread_mutex_unlock(&lock);
      rtpLogErr("Error while allocating new session on local port RTP=%u, RTCP=%u",
         rtp_port, rtcp_port);
      return ret;
   }

   /* If the callback is defined, open the RTP stream */
   if (rtp_cb && rtp_port > 0)
   {
      ret = stream_open(&cfgs[*handle].rtp, rtp_port, local_addr, rtp_cb, tos);
      if (ret)
      {
         pthread_mutex_unlock(&lock);
         rtpLogErr("Error while opening RTP stream on local port %u", rtp_port);
         rtpClose(handle);
         return ret;
      }
   }

   /* If the callback is defined, open the RTCP stream */
   if (rtcp_cb && rtcp_port > 0)
   {
      ret = stream_open(&cfgs[*handle].rtcp, rtcp_port, local_addr, rtcp_cb, tos);
      if (ret)
      {
         pthread_mutex_unlock(&lock);
         rtpLogErr("Error while opening RTCP stream on local port %u", rtcp_port);
         rtpClose(handle);
         return ret;
      }
   }

   if (cfgs[*handle].rtp.fd < 0 && cfgs[*handle].rtcp.fd < 0)
   {
      rtpLogErr("No callbacks defined for both RTP and RTCP");
   }

   memset(&cfgs[*handle].rtcpstats, 0, sizeof(cfgs[*handle].rtcpstats));
   
   pthread_mutex_unlock(&lock);
   return ret;
}

int rtpUpdate(int rtp_port, int rtcp_port, BOS_IP_ADDRESS *local_addr,
              RTPRECVCB rtp_cb, RTPRECVCB rtcp_cb, unsigned char tos,
              int handle)
{
   struct session_cfg *cfg = &cfgs[handle];
   VALIDATE_ENABLED(handle, -1);

   pthread_mutex_lock(&lock);
   /* If the rtp port or the callback function changes, close and reopen the
    * stream for both RTP and RTCP */
   if (cfg->rtp.port != rtp_port || cfg->rtp.data_cb != rtp_cb)
   {
      if (cfg->rtp.port > 0 && cfg->rtp.data_cb )
      {
         stream_close(&cfg->rtp);
      }
      if( rtp_port > 0 && rtp_cb )
      {
         stream_open(&cfg->rtp, rtp_port, local_addr, rtp_cb, tos);
      }
   }
   if (cfg->rtcp.port != rtcp_port || cfg->rtcp.data_cb != rtcp_cb)
   {
      if (cfg->rtcp.port > 0 && cfg->rtcp.data_cb )
      {
         stream_close(&cfg->rtcp);
      }
      if( rtcp_port > 0 && rtcp_cb )
      {
         stream_open(&cfg->rtcp, rtcp_port, local_addr, rtcp_cb, tos);
      }
   }
   pthread_mutex_unlock(&lock);

   return RTP_SUCCESS;
}

void rtpSetRTPRemote(int handle, BOS_IP_ADDRESS *addr, int port)
{
   VALIDATE_ENABLED(handle, );
   /* Save the remote address and port in the stream */
   pthread_mutex_lock(&lock);
   cfgs[handle].rtp.remote_addr_len =
      stream_set_addr(&cfgs[handle].rtp.remote_addr, addr, port);
   pthread_mutex_unlock(&lock);
}

void rtpSetRTCPRemote(int handle, BOS_IP_ADDRESS *addr, int port)
{
   VALIDATE_ENABLED(handle, );
   /* Save the remote address and port in the stream */
   pthread_mutex_lock(&lock);
   cfgs[handle].rtcp.remote_addr_len =
      stream_set_addr(&cfgs[handle].rtcp.remote_addr, addr, port);
   pthread_mutex_unlock(&lock);
}

void rtpSend(int handle, RTPPACKET *rtpPacket, int length, unsigned char tos)
{
   VALIDATE_ENABLED(handle, );
 
   /* Send the packet */
   stream_send(&cfgs[handle].rtp, rtpPacket, length);
}

void rtpClose(int* handle)
{
   VALIDATE_HANDLE(*handle, );

   pthread_mutex_lock(&lock);
   if (cfgs[*handle].enabled)
   {
      /* Close any active streams and disable the session */
      stream_close(&cfgs[*handle].rtp);
      stream_close(&cfgs[*handle].rtcp);
      cfgs[*handle].enabled = 0;
      pthread_mutex_unlock(&lock);
      return;
   }
   pthread_mutex_unlock(&lock);
}

void rtcpSend(int handle, RTPPACKET* packet, int length)
{
   VALIDATE_ENABLED(handle, );
   if ( length < 0 )
   {
      return;
   }
   rtcppacket_t *rtcpbuf = (rtcppacket_t *)packet;
   /* Send the packet */
   stream_send(&cfgs[handle].rtcp, packet, length);
   
   /* Update local packet loss rate */
   if ( (rtcpbuf->common.pt == RTCP_SR || rtcpbuf->common.pt == RTCP_RR) &&
        (rtcpbuf->common.version == RTP_VERSION) )
   {
      switch (rtcpbuf->common.pt)
      {
         case RTCP_SR:
         {
            if ( (ntohs(rtcpbuf->common.length) >= (MIN_RTCPSR / 4 - 1)) &&
                 (length >= MIN_RTCPSR) )
            {
               /* Clamp the RC field to the number of RR blocks that actually
               ** fit in the bytes being sent. length is already known
               ** non-negative (checked at function entry) and >= MIN_RTCPSR
               ** (checked above), so maxrr cannot be negative here.
               */
               int maxrr = (length - (int)MIN_RTCPSR) / (int)sizeof(rtcprr_t);
               if ((int)rtcpbuf->common.count > maxrr)
               {
                  rtcpbuf->common.count = (unsigned int)maxrr;
               }

               rtcpProcessSR(&cfgs[handle].rtcpstats, rtcpbuf, FALSE);
         }
         }
         break;
         case RTCP_RR:
         {
            if ( (ntohs(rtcpbuf->common.length) >= (MIN_RTCPRR / 4 - 1)) &&
                 (length >= MIN_RTCPRR) )
            {
               /* Clamp the RC field to the number of RR blocks that actually
               ** fit in the bytes being sent. length is already known
               ** non-negative (checked at function entry) and >= MIN_RTCPRR
               ** (checked above), so maxrr cannot be negative here.
               */
               int maxrr = (length - (int)MIN_RTCPRR) / (int)sizeof(rtcprr_t);
               if ((int)rtcpbuf->common.count > maxrr)
               {
                  rtcpbuf->common.count = (unsigned int)maxrr;
               }

               rtcpProcessRR(&cfgs[handle].rtcpstats, rtcpbuf, FALSE);
            }
         }
        
         default:
         break;
      }
   }

   rtpLogDebug("Outgoing RTCP stats for session %d", handle);
   dumpSessionRtcpStats(&cfgs[handle].rtcpstats);
}

/*
*****************************************************************************
** FUNCTION:   rtpCompareSSRC
**
** PURPOSE:    This function returns TRUE if current SSRC for the
**             ingress / egress session matches the expected value
**
** PARAMETERS: handle    - [IN] RTP session handle
**             ssrc      - [IN] ssrc to match
**             ingress   - [IN] 0 - egress, 1 - ingress
**
** RETURNS:    None
**
** NOTE:       This function is used specifically for classifying a packet
**             as a T.38 or RTP packet.  If SSRC match, we return TRUE, the
**             packet will be interpreted as an RTP packet.  If SSRC mismatch,
**             we re-init the SSRC and return FALSE, the packet will be
**             interpreted as a T.38 packet.
*****************************************************************************
*/
bool rtpCompareSSRC(int handle, unsigned int ssrc)
{
   unsigned int savedSSRC;
   bool retVal = true;
   /* Acquire the mutex */
   pthread_mutex_lock(&lock);

   savedSSRC = cfgs[handle].rtp.ssrc;
   /* Release the mutex */
   pthread_mutex_unlock(&lock);

   if (( savedSSRC != ssrc ) && (savedSSRC))
   {
      rtpLogInfo("rtpCompareSSRC, savedSSRC = %d, passinSSRC = %d", savedSSRC, ssrc);
      retVal = false;
   }

   return retVal;
}

/*
*****************************************************************************
** FUNCTION:   rtpGetRtcpStats
**
** PURPOSE:    This function returns RTCP statistics for the session of interest
**
** PARAMETERS: handle - handle to the session for which to return statistics
**             rtcpStats - pointer to the caller-supplied stats structure to populate
**
** RETURNS:    None
**
** NOTE:       
*****************************************************************************
*/
void rtpGetRtcpStats(int handle, rtcpstats_t *rtcpStats)
{
   if (rtcpStats == NULL)
   {
      return;
   }

   /* Acquire the mutex */
   pthread_mutex_lock(&lock);

   memcpy(rtcpStats, &cfgs[handle].rtcpstats, sizeof(rtcpstats_t));

   /* Release the mutex */
   pthread_mutex_unlock(&lock);

   dumpSessionRtcpStats(rtcpStats);   
}

/* --- Local Functions ----------------------------------------------------- */

/******************************************************************************
** FUNCTION:   rtp_main
**
** PURPOSE:    Main RTP read thread which handles receiving data for all
**             sockets.
**
** PARAMETERS: arg - not used
**
** RETURNS:    thread return data - unused
*******************************************************************************/
static void *rtp_main(void *arg)
{
   struct sched_param param;
   struct epoll_event evts[EPOLL_NUM_EVTS];
   struct stream_cfg *stream;
   int status, i, n, fd, handle;
   char buf[PKT_BUFFER_SIZE];
   struct sockaddr_storage rem_addr;
   socklen_t       rem_addr_len = sizeof(struct sockaddr_storage);
   RTPRECVCB       cb;

   (void)arg;

   /* Setup the task name and make sure we are the max priority */
   prctl(PR_SET_NAME, "voice-RTP", 0, 0, 0);
   param.sched_priority = sched_get_priority_max(SCHED_FIFO);
   pthread_setschedparam(pthread_self(), SCHED_FIFO, &param);

   /* Open our epoll fd */
   pfd = epoll_create1(0);
   if (pfd < 0)
   {
      rtpLogErr("Unable to create epoll fd");
      return NULL;
   }

   while(!stop)
   {
      status = epoll_wait(pfd, evts, EPOLL_NUM_EVTS, POLL_DELAY_MS * 100);
      if (status <= 0)
      {
         continue;
      }

      /* Iterate through all detected events */
      for (i = 0; i < status; i++)
      {
         if (!(evts[i].events & EPOLLIN))
         {
            continue;
         }

         stream = (struct stream_cfg*)evts[i].data.ptr;
         if (!stream)
         {
            rtpLogErr("No stream associated with event!");
            continue;
         }

         /* Get data from the socket */
         pthread_mutex_lock(&lock);
         if (stream->fd < 0)
         {
            pthread_mutex_unlock(&lock);
            /* Error is caused due to obscure race condition in close() socket and there is no adverse effect observed */
            rtpLogInfo("File desc. is not valid");
            continue;
         }  
         fd = stream->fd;
         handle = stream->handle;
         cb = stream->data_cb;
         pthread_mutex_unlock(&lock);

         n = recvfrom(fd, buf, sizeof(buf), 0, (struct sockaddr *)&rem_addr,
                      &rem_addr_len);

         /* Handle the case where the socket is closing */
         if (n == 0)
         {
            rtpLogErr("Socket is closing on session %d error:%s socket_type=%d",
                        handle, strerror(errno), stream->socket_type);
            pthread_mutex_lock(&lock);
            stream_close(stream);
            pthread_mutex_unlock(&lock);
            continue;
         }
         else if (n < 0)
         {
            rtpLogErr("Error while reading from socket on session %d errno:%s",
                       handle, strerror(errno));
            pthread_mutex_lock(&lock);
            stream_close(stream);
            pthread_mutex_unlock(&lock);
            continue;
         }

         /* If we received a packet on RTCP socket, record the stats locally */
         if (fd == cfgs[handle].rtcp.fd)
         {
            /* validate rtcp header, discard packet if not match to
             * minimum rtcp requirement
             *
             * this check will prevent corrupted rtcp packet causing
             * internal memory overrun when unencrypt srtp payload
             */
            rtcpcommon_t *rtcphead = (rtcpcommon_t *)buf;

            /* this cast only works for octect oriented bit flags, for
             * rtcp length (16 bits long), needs ntohs() conversion
             *
             * we can't check rtp/rtcp length to validate the packet
             * because the SRTP/SRTCP packet would not using length
             * field
             */
            if ((rtcphead->pt == RTCP_SR || 
                 rtcphead->pt == RTCP_RR ||
                 rtcphead->pt == RTCP_SDES ||
                 rtcphead->pt == RTCP_BYE ||
                 rtcphead->pt == RTCP_APP) &&
                (rtcphead->version == RTP_VERSION) )
            {
                rtpLogInfo("Incoming RTCP stats for session %d", handle);
                rtcpProcess(&cfgs[handle].rtcpstats, buf, n);
            }
            else
            {
                rtpLogErr("invalid rtcp header received on session (%d)", handle );
                continue; /* drop the packet */
            }
         }

         /* Otherwise, call the data callback to deliver the packet. */
         if (cb)
         {
            cb(handle, buf, n);
         }
      }
   }

   close(pfd);
   return NULL;
}

/******************************************************************************
** FUNCTION:   stream_allocate
**
** PURPOSE:    Finds the first unused stream and allocates it for a new session
**
** PARAMETERS: handle - pointer to handle to fill in
**
** RETURNS:    rtp status
*******************************************************************************/
static int stream_allocate(int *handle)
{
   int i;
   /* Iterate through our list of sessions to find an empty one */
   for (i = 0; i < ARRAY_SIZE(cfgs); i++)
   {
      if (!cfgs[i].enabled)
      {
         cfgs[i].enabled = 1;
         *handle = i;
         return RTP_SUCCESS;
      }
   }

   rtpLogErr("No room in table to allocate new session");
   return RTP_NORSC;
}

#ifdef BRCM_TC

/******************************************************************************
** FUNCTION:   tc_run_cmd
**
** PURPOSE:    Executes a shell command using popen, logs its output, and
**             extracts a tc filter handle if present in the output.
**
** PARAMETERS: cmd - the shell command string to execute
**
** RETURNS:    The extracted handle (unsigned int), or 0 on failure/not found.
*******************************************************************************/
static unsigned int tc_run_cmd(const char *cmd)
{
    FILE *fp = NULL;
    char line[256]= {0};
    int pst = 0;
    unsigned int handle = 0;

    fp = popen(cmd, "r");
    if (fp == NULL)
    {
        rtpLogErr("tc: popen failed (%s): %s", strerror(errno), cmd);
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        const char *hp = strstr(line, "handle ");
        if (hp != NULL && sscanf(hp, "handle %x", &handle) == 1)
        {
            rtpLogInfo("tc: handle %x", handle);
        }
    }

    pst = pclose(fp);
    if (pst == -1 && errno != ECHILD)
        rtpLogErr("tc: pclose failed (%s): %s", strerror(errno), cmd);
    else if (pst != 0 && pst != -1)
        rtpLogErr("tc: pclose status %d: %s", pst, cmd);

    return handle;
}

/******************************************************************************
** FUNCTION:   tc_add_port
**
** PURPOSE:    Adds a tc filter rule for the specified UDP port on the bcmsw
**             ingress interface to prioritize voice traffic.
**
** PARAMETERS: ip_proto - IP protocol string (e.g., "udp")
**             port     - the destination port to match
**             iq_prio  - the ingress QoS priority (e.g., "high")
**
** RETURNS:    The handle of the created tc rule, or 0 on failure.
*******************************************************************************/
static unsigned int tc_add_port(const char *ip_proto, unsigned short port, const char *iq_prio)
{
    char cmd[256] = {0};

    snprintf(cmd, sizeof(cmd),
        "/bin/tc -echo filter add dev bcmsw ingress protocol ip prio 1 chain 3 "
        "flower ip_proto %s dst_port %u skip_sw action iq_prio %s action rtrap 0 2>&1",
        ip_proto, (unsigned int)port, iq_prio);
    return tc_run_cmd(cmd);
}

/******************************************************************************
** FUNCTION:   tc_del_handle
**
** PURPOSE:    Deletes a specific tc filter rule using its handle. This is
**             required because deleting by match can inadvertently remove
**             multiple rules on the same chain/priority.
**
** PARAMETERS: handle - the handle of the tc rule to delete
**
** RETURNS:    Nothing.
*******************************************************************************/
static void tc_del_handle(unsigned int handle)
{
    char cmd[256] = {0};

    if (handle == 0)
        return;

    snprintf(cmd, sizeof(cmd),
        "/bin/tc filter del dev bcmsw ingress protocol ip prio 1 chain 3 "
        "handle %#x flower 2>&1",
        handle);
    (void)tc_run_cmd(cmd);
}
#endif

/******************************************************************************
** FUNCTION:   stream_open
**
** PURPOSE:    Opens a socket and adds it to the epoll list
**
** PARAMETERS: stream - pointer to stream config struct
**             port   - local socket port
**             addr   - local IP address
**             cb     - callback function for data received
**             tos    - type of service field (use 0 to skip)
**
** RETURNS:    RTP_SUCCESS on success, -1 otherwise
*******************************************************************************/
static int stream_open(struct stream_cfg *stream, int port,
                       BOS_IP_ADDRESS *addr, RTPRECVCB cb, unsigned char tos)
{
   struct epoll_event evt;
   int opt, status;
   struct sockaddr *sa = (struct sockaddr *) &stream->local_addr;

   /* Make sure the socket doesn't already exist for this stream */
   if (stream->fd >= 0)
   {
      rtpLogErr("Socket already exists!");
      return -1;
   }

   /* Configure the stream */
   stream->data_cb  = cb;
   stream->tos      = tos;
   stream->ssrc     = 0;
   stream->port     = port;
   stream->local_addr_len = stream_set_addr(&stream->local_addr, addr, port);
   
   /* Need to open a non-blocking socket, as the sendto() is called from the HTSK task context.
    *  Opening a non-blocking socket prevents the HTSK task from being blocked if packets
    *  cannot be sent for some reason */
   stream->fd = socket(sa->sa_family, SOCK_DGRAM | SOCK_NONBLOCK, 0);
   if (stream->fd < 0)
   {
      rtpLogErr("Error creating socket: %s", strerror(errno));
      return -1;
   }

   /* Set the socket options and bind to our local address */
   opt = 1;
   RET_ON_ERR(status, setsockopt(stream->fd, SOL_SOCKET, SO_REUSEADDR, &opt,
              sizeof(opt)), -1);
   RET_ON_ERR(status, setsockopt(stream->fd, SOL_SOCKET, SO_REUSEPORT, &opt,
              sizeof(opt)), -1);
   RET_ON_ERR(status, bind(stream->fd, (struct sockaddr *)&stream->local_addr, stream->local_addr_len),
              -1);
   if (stream->tos)
   {
      if (sa->sa_family == AF_INET)
      {
         RET_ON_ERR(status, setsockopt(stream->fd, SOL_IP, IP_TOS, &stream->tos,
                    sizeof(stream->tos)), -1);
      }
      else
      {
         int nOptVal = stream->tos;
         RET_ON_ERR(status, setsockopt(stream->fd, SOL_IPV6, IPV6_TCLASS,
                    &nOptVal, sizeof(nOptVal)), -1);
      }
   }

   /* Add our new socket to the epoll list */
   evt.events   = EPOLLIN;
   evt.data.ptr = stream;
   epoll_ctl(pfd, EPOLL_CTL_ADD, stream->fd, &evt);
#ifdef BRCM_TC
   stream->tc_handle = tc_add_port("udp", (unsigned short)port, "high");
#endif
#ifdef BRCM_IQCTL
   /* Register RTP port with the ingress QOS module */
   bcm_iqctl_add_port( IQCTL_PROTO_UDP, stream->port, IQCTL_ENT_DYN, IQCTL_PRIO_HIGH );
#endif /* BRCM_IQCTL */
   rtpLogInfo("Opened socket %d on port %d", stream->fd, stream->port);

   return RTP_SUCCESS;
}

/******************************************************************************
** FUNCTION:   stream_close
**
** PURPOSE:    Closes a socket and removes it from the epoll list
**
** PARAMETERS: stream - pointer to stream config struct
**
** RETURNS:    Nothing.
*******************************************************************************/
static void stream_close(struct stream_cfg *stream)
{
   int handle;
   socket_type_t socket_type;

   /* Remove from our polling list and close the socket */
   if (stream->fd >= 0)
   {
#ifdef BRCM_TC
      if (stream->tc_handle != 0)
      {
         tc_del_handle(stream->tc_handle);
         stream->tc_handle = 0;
      }
#endif
#ifdef BRCM_IQCTL
      /* Unregister RTP port from the ingress QOS module */
      bcm_iqctl_rem_port( IQCTL_PROTO_UDP, stream->port, IQCTL_ENT_DYN );
#endif /* BRCM_IQCTL */
      rtpLogInfo("Closed socket %d on port %d", stream->fd, stream->port);

      epoll_ctl(pfd, EPOLL_CTL_DEL, stream->fd, NULL);
      close(stream->fd);
   }

   /* Clear the stream data, saving the necessary data */
   handle = stream->handle;
   socket_type = stream->socket_type;
   memset(stream, 0, sizeof(*stream));
   stream->fd      = -1;
   stream->handle  = handle;
   stream->socket_type = socket_type;
}

/******************************************************************************
** FUNCTION:   stream_send
**
** PURPOSE:    Send an arbitrary packet on the socket
**
** PARAMETERS: stream - pointer to stream config struct
**             buf    - buffer containing packet
**             length - length of packet to send, in bytes
**
** RETURNS:    Nothing.
*******************************************************************************/
static void stream_send(struct stream_cfg *stream, void *buf, int length)
{
   int retval;
   VALIDATE_SOCKET(stream, );
   retval=sendto(stream->fd, buf, length, 0, (struct sockaddr *)&stream->remote_addr,
          stream->remote_addr_len);
   if( retval < 0 )
   {
      rtpLogErr("Send packet failed( %s ). socket_type=%d", strerror(errno), stream->socket_type);
   }
}

/******************************************************************************
** FUNCTION:   stream_set_addr
**
** PURPOSE:    Set the sockaddr value converted from a BOS address
**
** PARAMETERS: addr     - sockaddr struct to fill in
**             bos_addr - BOS address to convert
**             port     - remote port
**
** RETURNS:    size of new address
*******************************************************************************/
static socklen_t stream_set_addr(addr_t *addr,
                                 BOS_IP_ADDRESS *bos_addr, int port)
{
   socklen_t ret = 0;
   struct sockaddr_in  *sin  = (struct sockaddr_in*)  &addr->v4addr;
   struct sockaddr_in6 *sin6 = (struct sockaddr_in6*) &addr->v6addr;
   
   if (bos_addr->ipType == BOS_IPADDRESS_TYPE_V4)
   {
      memset(sin, 0, sizeof(*sin));
      sin->sin_family = AF_INET;
      sin->sin_port   = htons(port);
      sin->sin_addr.s_addr = bos_addr->u.ipv4Address.u.u32;
      ret = sizeof(*sin);
   }
   else
   {
      memset(sin6, 0, sizeof(*sin6));
      sin6->sin6_family = AF_INET6;
      sin6->sin6_port   = htons(port);
      memcpy(&sin6->sin6_addr, bos_addr->u.ipv6Address.u.u32,
             sizeof(sin6->sin6_addr));
      ret = sizeof(*sin6);
   }

   return ret;
}
