/******************************************************************************
 * <:copyright-BRCM:2018:proprietary:sip
 * 
 *    Copyright (c) 2018 Broadcom 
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
 *****************************************************************************/
#include <sys/socket.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <semaphore.h>
#include <sys/epoll.h>
#include <sys/prctl.h>
#include <voiceLog.h>

#define NUMBER_DIALLED_EVENT 101
#define EVENT_SENDER_ID      0x01
#define NOTIFY_HANDLER_ID    0x02
#define POLL_DELAY_MS        10
#define EPOLL_NUM_EVTS       5
#define PKT_BUFFER_SIZE      2048

typedef enum {

  UNINITIALIZED = 1,
  IDLE,
  WAKE_WORD_DETECTED,
  SENT_WAKE_WORD_DETECTED,
  WAKE_WORD_PAUSED_REQUESTED,
  WAKE_WORD_PAUSED,
  WAKE_WORD_RESUME_REQUESTED

} STATE;

static STATE g_state;
static int stop=0;
static pthread_t notify_handler;
static int pfd = 0;
static int listfd = 0;

static void *stateRecv(void *id)
{
  int n;
  int connfd = 0;
  int sfd = 0;
  struct epoll_event evts[EPOLL_NUM_EVTS];
  struct epoll_event evt;
  char eventBuff[1025];
  struct sockaddr_in host_addr;
  STATE event = UNINITIALIZED;

  /* Open our epoll fd */
  pfd = epoll_create1(0);
  if (pfd < 0)
  {
     voiceLogErr("%s: unable to create epoll fd\n", __func__ );
     pthread_exit(NULL);
  }

  listfd = socket(AF_INET, SOCK_STREAM, 0);
  if(listfd == -1) {
     voiceLogErr("%s: failed to create socket\n", __func__ );
     pthread_exit(NULL);
  }

  memset(&host_addr, 0, sizeof(host_addr));

  host_addr.sin_family = AF_INET;
  host_addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  host_addr.sin_port = htons(5001);

  if( bind(listfd, (struct sockaddr*)&host_addr, sizeof(host_addr)) == -1) {
     voiceLogErr("%s: failed to bind socket\n", __func__ );
     pthread_exit(NULL);
  }

  if(listen(listfd, 10) == -1){
     voiceLogErr("%s: failed to listen socket\n", __func__ );
     pthread_exit(NULL);
  }

  evt.events   = EPOLLIN;
  evt.data.ptr = (void*)listfd;
  epoll_ctl(pfd, EPOLL_CTL_ADD, listfd, &evt);

  while(!stop)
  {
     int status = epoll_wait(pfd, evts, EPOLL_NUM_EVTS, POLL_DELAY_MS );
     if (status <= 0)
     {
        continue;
     }

     /* Iterate through all detected events */
     for (int i = 0; i < status; i++)
     {
        if (!(evts[i].events & EPOLLIN))
        {
           continue;
        }

        sfd = (int)evts[i].data.ptr;
        if( sfd == listfd ){
            connfd = accept(sfd, (struct sockaddr*)NULL ,NULL);
            if( connfd > 0 ){
                evt.events   = EPOLLIN;
                evt.data.ptr = (void*)connfd;
                epoll_ctl(pfd, EPOLL_CTL_ADD, connfd, &evt);
                continue;
            }
        }

        memset(eventBuff, '0', sizeof(eventBuff));

        while ((n = read(sfd, eventBuff, sizeof(eventBuff)-1))> 0) {

            eventBuff[n] = 0;
            event = atoi(eventBuff);
            switch (event) {

            case IDLE:
                voiceLogInfo("%s: State set to IDLE\n", __func__ );
                g_state = IDLE;
                break;
            case WAKE_WORD_DETECTED:
                voiceLogInfo("%s: State set to WAKE_WORD_DETECTED \n", __func__);
                g_state = WAKE_WORD_DETECTED;
                break;
            case SENT_WAKE_WORD_DETECTED:
                voiceLogInfo("%s: State set to SENT_WAKE_WORD_DETECTED \n", __func__);
                g_state = SENT_WAKE_WORD_DETECTED;
                break;
            case WAKE_WORD_PAUSED_REQUESTED:
                voiceLogInfo("%s: State set to WAKE_WORD_PAUSED_REQUESTED \n", __func__);
                g_state = WAKE_WORD_PAUSED_REQUESTED;
                break;
            case WAKE_WORD_PAUSED:
                voiceLogInfo("%s: State set to WAKE_WORD_PAUSED \n", __func__);
                g_state = WAKE_WORD_PAUSED;
                break;
            case WAKE_WORD_RESUME_REQUESTED:
                voiceLogInfo("%s: State set to WAKE_WORD_RESUME_REQUESTED \n",__func__);
                g_state = WAKE_WORD_RESUME_REQUESTED;
                break;
            default :
                voiceLogErr("%s: Invalid state \n", __func__);
            }
        }
        close(sfd);
      }
   }
   close(listfd);
   close(pfd);

   pthread_exit(NULL);
}

void AvsKwdEventSend(void)
{
  int sockfd = 0;
  int event;
  char eventBuff[1024];
  struct sockaddr_in serv_addr;

    if((sockfd = socket(AF_INET, SOCK_STREAM, 0))< 0) {
        voiceLogErr("%s: Could not create socket\n", __func__ );
        return;
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(34854);
    serv_addr.sin_addr.s_addr = htonl(IPADDR_LOOPBACK);

    if(connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        voiceLogErr("%s: Connection failed\n", __func__ );
        return;
    }

    // Send event to container
    event = NUMBER_DIALLED_EVENT;
    memset(eventBuff, '0', sizeof(eventBuff));
    snprintf(eventBuff, sizeof(eventBuff), "%d", event);

    write (sockfd, eventBuff, strlen(eventBuff));

    close(sockfd);
    return;
}

int wakeWordEngineInit(void)
{
    int ret;

    voiceLogInfo("%s: create event handler thread...\n", __func__ );
    ret = pthread_create(&notify_handler, NULL, stateRecv, (void *)(NOTIFY_HANDLER_ID));
    if (ret){
        voiceLogErr("%s: create event handler failed...\n", __func__ );
        return(-1);
    }

    return 0;
}

int wakeWordEngineDeinit()
{
   stop = 1;
   return(pthread_join(notify_handler, NULL));
}
