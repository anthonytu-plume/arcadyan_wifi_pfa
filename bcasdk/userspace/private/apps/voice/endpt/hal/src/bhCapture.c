/***************************************************************************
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
****************************************************************************/

/* ---- Include Files ---------------------------------------------------- */
#define _GNU_SOURCE
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/epoll.h>
#include <sys/ioctl.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <net/if.h>
#include <bosTask.h>
#include <env.h>
#include <endpoint_api.h>
#include <boardhal.h>
#include <vrgLog.h>

#include "halcap.h"

/* ---- Private Constants and Types -------------------------------------- */
#define DSPCAP_SUPPORT              0

#define HAL_CAP_TASK              "voice-cap"
#define HAL_CAP_STACKSIZE       ( 1024 * 8 )

#define POLL_DELAY_MS               100
#define DSPCAP_BUFSIZE              8 * 1024

#define HALCAP_INPUT_PATH           "/sys/kernel/debug/dsphal"
#define HALCAP_LOG_BUF_SIZE         4096
#define HALCAP_READ_BUF_SIZE        2048

#define RET_ON_ERR(status, arg)     do {                               \
      status = arg;                                                    \
      if(status) {                                                     \
         bhLogInfo("%s [%d]: Error - %s\n", __func__, __LINE__,        \
                   strerror(errno));                                   \
         return -1;                                                    \
      }                                                                \
   } while (0)

#define OPEN_OR_ERR(filename, flags, fp, err_label)    do {            \
      fp = open(filename, flags, S_IRUSR|S_IWUSR );                    \
      if(fp < 0) {                                                     \
         bhLogErr("%s: Couldn't open %s - %s\n", __func__, filename,   \
                   strerror(errno));                                   \
         goto err_label;                                               \
      }                                                                \
   } while (0)

#define ARRAY_SIZE(x)               (sizeof(x)/sizeof(*(x)))

struct halcap_in
{
   int                fd;
   struct halcap_cfg *parent;
};

struct dspcap_in
{
   char              buf[DSPCAP_BUFSIZE];
   int               size;
   struct halcap_cfg *parent;
};

struct halcap_cfg
{
   unsigned int     enabled;
   unsigned int     line_id;

   struct halcap_in egress;
   struct halcap_in ingress;
#if DSPCAP_SUPPORT
   struct dspcap_in dsp_egress;
   struct dspcap_in dsp_ingress;
#endif /* DSPCAP_SUPPORT */
};

/* ---- Private Variables ------------------------------------------------ */
static struct halcap_cfg halcap[VOICE_MAX_PHYS_ENDPT] = {{ 0 }};
static int  halcap_fd = -1;
static char halcap_logbuf[HALCAP_LOG_BUF_SIZE];
static char halcap_readbuf[HALCAP_READ_BUF_SIZE];

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t write_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_t halcap_tid;
static int stop = 0;
static int pfd = -1;
#if DSPCAP_SUPPORT
static pthread_mutex_t media_lock = PTHREAD_MUTEX_INITIALIZER;
#endif
#ifdef BRCM_VOICE_HALCAP_NETWORK_SUPPORT
static int listen_fd;
#endif

/* ---- Private Functions ------------------------------------------------ */
#if DSPCAP_SUPPORT
static void dspcap_flush(struct dspcap_in *in, int direction);
static void dspcap_handle_read(struct dspcap_in *in, char *buf, int size);
#endif /* DSPCAP_SUPPORT */
static void halcap_handle_read(struct halcap_in *in, int direction);
static void halcap_handle_events(struct epoll_event *evts, int num);
#ifdef BRCM_VOICE_HALCAP_NETWORK_SUPPORT
static void halcap_handle_server_evt(struct epoll_event *evt);
static void halcap_handle_client_cmd(int fd);
static int  halcap_open_input(unsigned int line, int direction);
static int  halcap_open_inputs(unsigned int line);
static void halcap_close_input(unsigned int line, int direction);
static void halcap_close_inputs(unsigned int line);
#endif
static void halcap_write(int cmd, int line, void *data, int length, int op,
                         struct timeval *tm);
static void halcap_main(void* arg);
static void halcap_cleanup(void* arg);


/****************************************************************************
** FUNCTION:   boardHalCapInit
**
** PURPOSE:    Initializes the HAL capture module
**
** PARAMETERS: None
**
** RETURNS:    0 on success, -1 otherwise
**
****************************************************************************/
int boardHalCapInit(void)
{
   int status;
   int i;

   stop = 0;

   status = bosTaskCreateEx( HAL_CAP_TASK,
                          HAL_CAP_STACKSIZE,
                          BOS_TASK_CLASS_MED, /*   TASK PRIORITY,*/
                          NULL,
                          halcap_main,
                          NULL,
                          0,
                          &halcap_tid );
   if ( status != BOS_STATUS_OK ) return ( -1 );

   for(i = 0; i < ARRAY_SIZE(halcap); i++) 
   {
      halcap[i].line_id        = i;
      halcap[i].egress.parent  = &halcap[i];
      halcap[i].ingress.parent = &halcap[i];
#if DSPCAP_SUPPORT
      halcap[i].dsp_egress.parent  = &halcap[i];
      halcap[i].dsp_ingress.parent = &halcap[i];
#endif /* DSPCAP_SUPPORT */
   }

   bhLogNotice("halcap_tid(0x%X)", halcap_tid);

   return 0;
}

/****************************************************************************
** FUNCTION:   boardHalCapDeinit
**
** PURPOSE:    Deinitializes the HAL capture module
**
** PARAMETERS: None
**
** RETURNS:    Nothing
**
****************************************************************************/
void boardHalCapDeinit(void)
{
   bhLogNotice("halcap_tid(0x%X)", halcap_tid);

   stop = 1;
   /* Shutdown task */
   if ( halcap_tid != 0 ) 
   {   
      /* Currently, the task should be blocked in the reset-acknowledgement state.
       * Advance the task to the reset-active state. This will cause the task to
       * resume operation. In this state, the task should perform any operations
       * required for proper shutdown before exiting from its main task function. */
      bosTaskProceedToShutdown( &halcap_tid );

      /* Wait for the task to complete de-initialization */
      bosTaskWaitForDone( &halcap_tid );

      /* Cleanup task */
      bosTaskDestroy( &halcap_tid );

      /* Reset task ID */
      halcap_tid = 0;
   }   
   else
   {
      bhLogErr("%s: Hal cap event task is not initialized.\n", __func__);
   }
}


void halcap_log(int module, int level, struct timeval *tm, const char *fmt,
                va_list vargs)
{
   if(halcap_fd < 0)
      return;

   vsnprintf(halcap_logbuf, sizeof(halcap_logbuf) - 1, fmt, vargs);

   halcap_write(HC_MSG_LOG, module, halcap_logbuf, strlen(halcap_logbuf) + 1, level, tm);
}

#if DSPCAP_SUPPORT
void dspcap_egress(unsigned int line, char *buf, int size)
{
   if(line < boardHalGetNumEndpoints() && halcap[line].enabled & HC_DSP_EGRESS_MASK)
      dspcap_handle_read(&halcap[line].dsp_egress, buf, size);
}

void dspcap_ingress(unsigned int line, char *buf, int size)
{
   if(line < boardHalGetNumEndpoints() && halcap[line].enabled & HC_DSP_INGRESS_MASK)
      dspcap_handle_read(&halcap[line].dsp_ingress, buf, size);
}
#else
void dspcap_egress(unsigned int line, char *buf, int size) { }
void dspcap_ingress(unsigned int line, char *buf, int size) { }
#endif /* DSPCAP_SUPPORT */



/* ---- Local Functions -------------------------------------------------- */
#ifdef BRCM_VOICE_HALCAP_NETWORK_SUPPORT
static int halcap_open_input(unsigned int line, int direction)
{
   char filename[40];
   char *name;
   struct halcap_in *in;
   struct epoll_event evt;

   if(direction == HC_OP_EGRESS) {
      name = "egress";
      in = &halcap[line].egress;
   }
   else if(direction == HC_OP_INGRESS) {
      name = "ingress";
      in = &halcap[line].ingress;
   }
   else {
      bhLogErr("%s: Invalid direction %d\n", __func__, direction);
      goto err;
   }

   sprintf(filename, HALCAP_INPUT_PATH "/%s%u", name, line);
   OPEN_OR_ERR(filename, O_RDONLY, in->fd, err);

   evt.events = EPOLLIN;
   evt.data.fd = in->fd;
   if(epoll_ctl(pfd, EPOLL_CTL_ADD, in->fd, &evt)) {
      bhLogErr("%s: Couldn't add %s fd to epoll", __func__, name);
      goto cleanup;
   }
   return 0;

cleanup:
   close(in->fd);
   in->fd = -1;
err:
   return -1;
}

static int halcap_open_inputs(unsigned int line)
{
   if(halcap_open_input(line, HC_OP_EGRESS))
      goto err;
   else if(halcap_open_input(line, HC_OP_INGRESS))
      goto err_cleanup_eg;
   return 0;

err_cleanup_eg:
   halcap_close_input(line, HC_OP_EGRESS);
err:
   return -1;
}

static void halcap_close_input(unsigned int line, int direction)
{
   struct halcap_in *in;
   if(direction == HC_OP_EGRESS)
      in = &halcap[line].egress;
   else if(direction == HC_OP_INGRESS)
      in = &halcap[line].ingress;
   else {
      bhLogErr("%s: Invalid direction %d\n", __func__, direction);
      return;
   }

   epoll_ctl(pfd, EPOLL_CTL_DEL, in->fd, NULL);
   close(in->fd);
   in->fd = -1;
}

static void halcap_close_inputs(unsigned int line)
{
   halcap_close_input(line, HC_OP_EGRESS);
   halcap_close_input(line, HC_OP_INGRESS);
}
#endif /* BRCM_VOICE_HALCAP_NETWORK_SUPPORT */

#if DSPCAP_SUPPORT
static void dspcap_flush(struct dspcap_in *in, int direction)
{
   struct timeval tm;
   int size = in->size;
   char tmp[sizeof(in->buf)];

   if(!in->size)
      return;

   gettimeofday(&tm, NULL);

   memcpy(tmp, in->buf, size);

   pthread_mutex_lock(&media_lock);
   memcpy(in->buf, &in->buf[size], (in->size - size));
   in->size -= size;
   pthread_mutex_unlock(&media_lock);

   halcap_write(HC_MSG_DATA, in->parent->line_id, tmp, size, direction, &tm);
}

static void dspcap_handle_read(struct dspcap_in *in, char *buf, int size)
{
   pthread_mutex_lock(&media_lock);
   size = MIN(in->size + sizeof(in->buf), size);
   memcpy(&in->buf[in->size], buf, size);
   in->size += size;
   pthread_mutex_unlock(&media_lock);
}
#endif /* DSPCAP_SUPPORT */

static void halcap_handle_read(struct halcap_in *in, int direction)
{
   struct timeval tm;
   int ret;

   if(!in->parent->enabled)
      return;

   /* Read data into a temporary buffer and write it back to the HAL capture
    * file */
   while(1) {
      ret = read(in->fd, halcap_readbuf, sizeof(halcap_readbuf));
      if(ret <= 0)
         return;


      /* Write out the new data */
      if(in->parent->enabled & (1 << direction)) {
         gettimeofday(&tm, NULL);
         halcap_write(HC_MSG_DATA, in->parent->line_id, halcap_readbuf, ret,
               direction, &tm);
      }

      if(ret != sizeof(halcap_readbuf))
         break;
   }
}

static void halcap_handle_events(struct epoll_event *evts, int num)
{
   int i, j, fd;

   pthread_mutex_lock(&lock);
   /* Loop through the list of returned events */
   for(i = 0; i < num; i++)
   {
#ifdef BRCM_VOICE_HALCAP_NETWORK_SUPPORT
      /* Handle server socket connections */
      if(evts[i].data.fd == listen_fd)
         halcap_handle_server_evt(&evts[i]);
      else if(evts[i].data.fd == halcap_fd)
         halcap_handle_client_cmd(halcap_fd);
      else
#endif /* BRCM_VOICE_HALCAP_NETWORK_SUPPORT */
      if(evts[i].events & EPOLLIN) {
         fd = evts[i].data.fd;
         /* Search for the fd on which the event occurred */
         for(j = 0; j < boardHalGetNumEndpoints(); j++) {
            if(fd == halcap[j].egress.fd)
               halcap_handle_read(&halcap[j].egress,  HC_OP_EGRESS);
            else if(fd == halcap[j].ingress.fd)
               halcap_handle_read(&halcap[j].ingress, HC_OP_INGRESS);
            else
               continue;
            break;
         }
      }
   }

#if DSPCAP_SUPPORT
   /* Flush buffers for any pending DSP captures */
   for(i = 0; i < boardHalGetNumEndpoints(); i++)
   {
      if(!halcap[i].enabled)
         continue;
      dspcap_flush(&halcap[i].dsp_egress,  HC_OP_DSP_EGRESS);
      dspcap_flush(&halcap[i].dsp_ingress, HC_OP_DSP_INGRESS);
   }
#endif

   pthread_mutex_unlock(&lock);
}

#ifdef BRCM_VOICE_HALCAP_NETWORK_SUPPORT
static void halcap_handle_server_evt(struct epoll_event *evt)
{
   if(evt->events & EPOLLERR) {
      close(listen_fd);
      epoll_ctl(pfd, EPOLL_CTL_DEL, listen_fd, NULL);
      bhLogErr("%s: Server socket error!\n", __func__);
   }
   else if(evt->events & EPOLLIN) {
      struct epoll_event new_evt;
      struct sockaddr in_addr;
      socklen_t in_len;
      int infd;

      in_len = sizeof(in_addr);
      infd   = accept(listen_fd, &in_addr, &in_len);
      if(infd < 0) {
         bhLogErr("%s: error accepting connection\n", __func__);
         return;
      }

      if(halcap_fd >= 0) {
         bhLogErr("%s: HAL capture output already opened\n", __func__);
         close(infd);
         return;
      }

      bhLogNotice("%s: accepted client - socket %d\n", __func__, infd);
      halcap_fd       = infd;
      new_evt.data.fd = infd;
      new_evt.events  = EPOLLIN;
      if(epoll_ctl(pfd, EPOLL_CTL_ADD, infd, &new_evt) < 0)
         bhLogErr("%s: error adding to epoll\n", __func__);
   }
}

static void halcap_handle_client_cmd(int fd)
{
   struct halcap_cmd cmd = {0};
   int ret, i;

   ret = read(fd, &cmd, sizeof(cmd));
   if(ret < 0) {
      bhLogErr("%s: No data from socket %d - %s\n", __func__, fd,
            strerror(errno));
      return;
   }
   if(ret == 0) {
      bhLogNotice("%s: client closed socket %d\n", __func__, fd);

      epoll_ctl(pfd, EPOLL_CTL_DEL, fd, NULL);
      close(fd);
      halcap_fd = -1;
      return;
   }
   if(ret < sizeof(cmd)) {
      bhLogWarning("%s: Invalid message '%x' from socket %d\n", __func__,
                   *((unsigned int*)&cmd), fd);
      return;
   }

   if(cmd.line >= boardHalGetNumEndpoints() || cmd.line >= ARRAY_SIZE(halcap)) {
      bhLogWarning("%s: line %d outside range\n", __func__, cmd.line);
      halcap_write(HC_MSG_ACK, cmd.line, NULL, 0, -1, NULL);
      return;
   }

   switch(cmd.cmd)
   {
      case HC_CMD_START:
      case HC_CMD_STOP:
      {
         /* Enable or disable a channel direction */
         if(cmd.op > 4) {
            ret = -1;
            break;
         }

         if(cmd.cmd == HC_CMD_START) {
            if(!halcap_open_input(cmd.line, cmd.op))
               halcap[cmd.line].enabled |= (1 << cmd.op);
         }
         else {
            halcap_close_input(cmd.line, cmd.op);
            halcap[cmd.line].enabled &= ~(1 << cmd.op);
         }

         bhLogInfo("%s: %sable chan %d (socket %d)\n", __func__,
               cmd.cmd == HC_CMD_START ? "en" : "dis", cmd.line, fd);
         halcap_write(HC_MSG_ACK, cmd.line, NULL, 0, 0, NULL);
      }
      break;

      case HC_CMD_LINE_STATUS:
      {
         struct halcap_status status[ARRAY_SIZE(halcap)] = {0};
         for(i = 0; i < boardHalGetNumEndpoints(); i++) {
            status[i].dirs_supported  = HC_EGRESS_MASK     | HC_INGRESS_MASK |
                                        HC_DSP_EGRESS_MASK | HC_DSP_INGRESS_MASK;
            status[i].dirs_supported  = htonl(status[i].dirs_supported);
            status[i].dirs_enabled    = htonl(halcap[i].enabled);
            status[i].rate_khz        = boardHalGetChannelRate(i);
#ifdef __mips__
            status[i].big_endian      = 1;
#endif
         }
         halcap_write(HC_MSG_STATUS, 0, status,
                      boardHalGetNumEndpoints() * sizeof(status[0]), 0, NULL);
      }
      break;

      default:
        ret = -1;
        break;
   }

   if(ret < 0) {
      bhLogWarning("%s: unknown input '%x' from client fd %d\n", __func__,
                   *((unsigned int*)&cmd), fd);
      halcap_write(HC_MSG_ACK, cmd.line, NULL, 0, -1, NULL);
   }
}
#endif /* BRCM_VOICE_HALCAP_NETWORK_SUPPORT */

static void halcap_write(int cmd, int line, void *data, int length, int op,
                         struct timeval *tm)
{
   char buf[sizeof(struct halcap_msg) + sizeof(struct halcap_time)];
   struct halcap_msg *msg = (struct halcap_msg *) &buf[0];
   struct halcap_time *time = (struct halcap_time *) &buf[sizeof(*msg)];
   ssize_t n = 0, m, hdrlen;

   if(halcap_fd < 0)
      return;

   msg->msg    = cmd;
   msg->line   = line;
   msg->length = htons(length);
   msg->op     = op;
   hdrlen      = sizeof(*msg);
   if(tm) {
      time->tv_sec   = htonl(tm->tv_sec);
      time->tv_usec  = htonl(tm->tv_usec);
      msg->length    = htons(length + sizeof(*time));
      hdrlen        += sizeof(*time);
   }

   pthread_mutex_lock(&write_lock);
   while(n < hdrlen) {
      m = write(halcap_fd, buf + n, hdrlen - n);
      if(m < 0)
         goto out;
      n += m;
   }
   n = 0;
   while(n < length) {
      m = write(halcap_fd, data + n, length - n);
      if(m < 0)
         goto out;
      n += m;
   }
out:
   pthread_mutex_unlock(&write_lock);
}

/* Clean up main thread for HAL capture */
static void halcap_cleanup(void* arg)
{
#ifdef BRCM_VOICE_HALCAP_NETWORK_SUPPORT
   bhLogNotice("Closing server socket (%d)\n", listen_fd);
   if( listen_fd >= 0 ) close(listen_fd);
#endif
   if( pfd >= 0 ) close(pfd);
}

/* Main thread for HAL capture */
static void halcap_main(void* arg)
{
   struct epoll_event evts[10];
   int status;
   int cleanup_pop_arg = 0;

#ifdef BRCM_VOICE_HALCAP_NETWORK_SUPPORT
   struct sockaddr_in server;
   struct epoll_event evt;
   struct ifreq       ifr;
   struct sockaddr_in *ifr_in;
#endif

   (void)arg;

   pfd = epoll_create1(0);
   if(pfd < 0) {
      bhLogErr("%s: unable to create epoll fd\n", __func__);
      return;
   }

#ifdef BRCM_VOICE_HALCAP_NETWORK_SUPPORT
   /* Create and bind the server, and add to epoll */
   listen_fd = socket(AF_INET, SOCK_STREAM, 0);
   if(listen_fd == -1)
      bhLogErr("%s: Could not create server socket. Error: %s \n", __func__, strerror(errno));

   ifr.ifr_addr.sa_family = AF_INET;
   sprintf(ifr.ifr_name, HALCAP_NETWORK_INTF);
   ioctl(listen_fd, SIOCGIFADDR, &ifr);
   ifr_in = (struct sockaddr_in*) &ifr.ifr_addr;

   server.sin_family = AF_INET;
   server.sin_addr   = ifr_in->sin_addr;
   server.sin_port   = htons(HALCAP_NETWORK_PORT);
   if(bind(listen_fd, (struct sockaddr *)&server, sizeof(server)) < 0)
      bhLogErr("%s: bind failed. Error:%s \n", __func__, strerror(errno));

   listen(listen_fd, 1);

   evt.data.fd = listen_fd;
   evt.events  = EPOLLIN;
   if(epoll_ctl(pfd, EPOLL_CTL_ADD, listen_fd, &evt) < 0)
      bhLogErr("%s: error adding server to epoll. Error: %s \n", __func__, strerror(errno));
#endif /* BRCM_VOICE_HALCAP_NETWORK_SUPPORT */

   /* Setup cleanup function */
   pthread_cleanup_push(halcap_cleanup, NULL);

   /* Loop until the thread is requested to stop */
   while(!stop) {
      status = epoll_wait(pfd, evts, 10, POLL_DELAY_MS);

      if(status == -1)
         usleep(POLL_DELAY_MS * 1000);
      else if(status == 0)
         continue;

      /* Iterate through all detected events */
      halcap_handle_events(evts, status);
   }

   /* Cleanup done in halcap_cleanup */
   pthread_cleanup_pop(cleanup_pop_arg);
}

