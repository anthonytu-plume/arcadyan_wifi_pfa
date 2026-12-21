/***********************************************************************
 *
 *  Copyright (c) 2022  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2022:proprietary:standard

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

#include <stdlib.h>		/* for exit() */
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>		/* memset() */
#include <sys/time.h>		/* select() */
#include <time.h>
#include <signal.h>
#include <stdbool.h>

#include "tr143_defs.h"
#include "cms.h"
#include "cms_core.h"
#include "cms_qdm.h"
#include "cms_msg.h"
#include "genutil_bcmstdlib_s.h"

#define MAX_MSG 100

#define SOCKET_ERROR -1

void *msgHandle=NULL;
int isBdkMode=0;

struct UdpEchoPlus {
   unsigned  int TestGenSN;
   unsigned  int TestRespSN;
   unsigned  int TestRespRecvTimeStamp;
   unsigned  int TestRespReplyTimeStamp;
   unsigned  int TestRespReplyFailureCount;
   unsigned  int TestIterationNumber;
};

/* define the global variable for udpecho plus */
struct UdpEchoPlus g_uep;
bool forceStop = false;

void signalHandler(int num  __attribute__((unused)))
{
   forceStop = true;
}

static int getXSIDateTimeMicroseconds(unsigned int t, unsigned t_ms,
                                      char *buf, unsigned bufLen)
{
   int c;
   struct tm *tmp;
   struct timeval tv;
   char *format;

   if (t == 0 && t_ms == 0)
   {
      gettimeofday(&tv, NULL);
   }
   else
   {
      tv.tv_sec = t;
      tv.tv_usec = t_ms;
   }

   tmp = localtime(&tv.tv_sec);
   format = (char *) malloc(bufLen);
   if (!format)
      return -1;

   memset(buf, 0, bufLen);
   memset(format, 0, bufLen);
    c = strftime(format, bufLen, "%Y-%m-%dT%H:%M:%S.%%06u", tmp);
   snprintf(buf, bufLen, format, tv.tv_usec);
   free(format);
   if ((c == 0) || (c+1 > (int) bufLen))
   {
      /* buf was not long enough */
      return -1;
   }

   return 0;
}

int isReadable(int sd, int *error, int timeOut)
{
   fd_set socketReadSet;
   FD_ZERO(&socketReadSet);
   FD_SET(sd, &socketReadSet);
   struct timeval tv;

   if (timeOut)
   {
      tv.tv_sec = timeOut / 1000;
      tv.tv_usec = (timeOut % 1000) * 1000;
   }
   else
   {
      tv.tv_sec = 0;
      tv.tv_usec = 0;
   }

   if (select(sd + 1, &socketReadSet, 0, 0, &tv) <= 0)
   {
      *error = 1;
      return 0;
   }
   *error = 0;

   return FD_ISSET(sd, &socketReadSet) != 0;
}

static void updateResultFile(const char *status, const char *ipAddr,
                             unsigned int successCnt, unsigned int failCnt,
                             unsigned int minT, unsigned int maxT,
                             unsigned int allT)
{
   FILE *fp = NULL;
   char line[1026] = {0};
   char addrStr[64]={0};

   if (*ipAddr == '\0')
   {
      strlcpy(addrStr, "NA", sizeof(addrStr));
   }
   else
   {
      strlcpy(addrStr, ipAddr, sizeof(addrStr));
   }

   fp = fopen(TR143_UDPECHO_RESULT_FILE, "w");
   if (!fp)
   {
      printf("cannot open file<%s>\n", TR143_UDPECHO_RESULT_FILE);
      return;
   }

   if (strcmp(status, "Complete") == 0)
   {
      if (successCnt)
      {
         snprintf(line, 1026, "%s %s %u %u %u %u %u %u",
             status, addrStr, successCnt, failCnt, minT, maxT,
             allT/successCnt, forceStop);
      }
      else
      {
         snprintf(line, 1026, "%s %s %u %u %u %u 0 %u",
              status, addrStr, successCnt, failCnt, minT, maxT, forceStop);
      }
   }
   else
   {
      snprintf(line, 1026, "%s %u", status, forceStop);
   }

   fputs(line, fp);
   fclose(fp);
}

static void updateIncrFile(int iter, int success,
                           struct timeval *tv1, struct timeval *tv2)
{
   FILE *fp = NULL;
   char line[256] = {0};

   fp = fopen(TR143_UDPECHO_INCREMENTAL_FILE, "a");
   if (!fp)
   {
      printf("cannot open file<%s>\n", TR143_UDPECHO_INCREMENTAL_FILE);
      return;
   }

   if (success)
   {
      char timeStr1[64]={0};
      char timeStr2[64]={0};

      getXSIDateTimeMicroseconds(tv1->tv_sec, tv1->tv_usec,
                                 timeStr1, sizeof(timeStr1));
      getXSIDateTimeMicroseconds(tv2->tv_sec, tv2->tv_usec,
                                 timeStr2, sizeof(timeStr2));

      snprintf(line, 256, "%d %d %lld %lld %s %lld %lld %s\n", iter,
               1, (long long)tv1->tv_sec, (long long)tv1->tv_usec, timeStr1,
               (long long)tv2->tv_sec, (long long)tv2->tv_usec, timeStr2);
   }
   else
   {
      snprintf(line, 256, "%d %d %u %u %s %u %u %s\n",
               iter, 0, 0, 0, "NA", 0, 0, "NA");
   }

   fputs(line, fp);
   fclose(fp);
}

void notify_system(void)
{
   CmsMsgHeader msg = EMPTY_MSG_HEADER;
   CmsMsgType msgType = CMS_MSG_UDPECHO_DIAG_COMPLETE;

   if (msgHandle == NULL)
   {
      cmsLog_error("No msgHandle to send!");
      return;
   }
   else
   {
      msg.type = msgType;
      msg.src =  EID_UDPECHO_DIAG;
      msg.dst = EID_SSK;
      msg.flags_event = 1;
      if (cmsMsg_send(msgHandle, &msg) != CMSRET_SUCCESS)
         cmsLog_error("could not send out 0x%x event msg", msgType);
   }
}

int main(int argc, char *argv[])
{
   int sd, rc, i, n, error, ch, val, isPlus;
   struct sockaddr_in cliAddr, remoteServAddr;
   struct hostent *h;
   char msg[MAX_MSG];
   char ipAddr[64]={0};
   char *server=NULL;
   const char optstring[] = "s:p:n:t:i:PN::";
   int number, timeout, delay, port;
   unsigned int successCnt, failCnt, minT, maxT, allT;
   SINT32 shmId=UNINITIALIZED_SHM_ID;
   int ret;

   cmsLog_init(EID_UDPECHO_DIAG);

   number = timeout = delay = port = isPlus = 0;
   successCnt = failCnt = minT = maxT = allT = 0;

   signal(SIGUSR2, signalHandler);

   while ((ch = getopt(argc, argv, optstring)) != -1)
   {
      switch (ch) {
      case 'n':
         if ( optarg )
            number = atoi(optarg);
         break;
      case 's':
         if ( optarg )
            server = optarg;
         break;
      case 'p':
         if ( optarg )
            port = atoi(optarg);
         break;
      case 't':
         if ( optarg )
            timeout = atoi(optarg);
         break;
      case 'i':
         if ( optarg )
            delay = atoi(optarg);
         break;
      case 'P':
         isPlus = 1;
         break;
      case 'N':
         isBdkMode = 1;
         break;
      default:
         printf("Unknown option: %c", optopt);
         break;
      }
   }

   if (!server || !port || !timeout)
   {
      printf("udpEchoClient requires server, port, and timeout info\n");
      printf("usage : %s -s server -p port -n numberOfRepetitions -t timeout \
              -i interTransmissionTime\n", argv[0]);
      exit(1);
   }

   unlink(TR143_UDPECHO_INCREMENTAL_FILE);
   unlink(TR143_UDPECHO_RESULT_FILE);

   if (isBdkMode)
   {
      ret = cmsMsg_initOnBus(EID_UDPECHO_DIAG, 0, DIAG_MSG_BUS, &msgHandle);
   }
   else
   {
      ret = cmsMsg_init(EID_UDPECHO_DIAG, &msgHandle);
   }

   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not initialize CMS msg bus, ret=%d", ret);
      goto errOut3;
   }

   // Get shmId by sending a CMS msg.
   {
      CmsMsgHeader msg = EMPTY_MSG_HEADER;
      msg.src = EID_UDPECHO_DIAG;
      msg.dst = (isBdkMode) ? EID_DIAG_SSK : EID_SMD;
      msg.type = CMS_MSG_GET_SHMID;
      msg.flags_request = 1;

      shmId = (SINT32) cmsMsg_sendAndGetReplyWithTimeout(msgHandle, &msg, 5000);
      if (shmId == (SINT32) CMSRET_TIMED_OUT)
      {
         cmsLog_error("could not get shmId (shmId=%d)", shmId);
         goto errOut2;
      }
   }

   cmsLog_notice("calling cmsMdm_init with shmId=%d msgHandle=0x%p bdkMode=%d",
                 shmId, msgHandle, isBdkMode);
   if (isBdkMode)
   {
      // Attach to existing MDM (it was created by diag_ssk)
      MdmInitConfig mdmConfig;
      memset(&mdmConfig, 0, sizeof(mdmConfig));
      mdmConfig.eid = EID_UDPECHO_DIAG;
      mdmConfig.accessBit = NDA_ACCESS_BDK_MD;  // actually udpecho has fullWriteAccess, see mdm_binaryhelper.c
      mdmConfig.shmAttachAddr = (void *) MDM_SHM_ATTACH_ADDR_DIAG;
      mdmConfig.lockKeyOffset = DIAG_KEY_OFFSET;
      ret = cmsMdm_initWithConfig(&mdmConfig, msgHandle, &shmId);
   }
   else
   {
      ret = cmsMdm_init(EID_UDPECHO_DIAG, msgHandle, &shmId);
   }

   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsMdm_init error ret=%d", ret);
      goto errOut2;
   }

   /* get server IP address (no check if input is IP address or DNS name */
   h = gethostbyname(server);
   if (h == NULL)
   {
      printf("%s: unknown host\n", argv[0]);
      updateResultFile(MDMVS_ERROR_CANNOTRESOLVEHOSTNAME, "NA", 0, 0, 0, 0, 0);
      goto errOut1;
   }

   updateResultFile("Requested", "NA", 0, 0, 0, 0, 0);

#if 0
   printf ("%s: sending data to '%s' (IP : %s) \n", argv[0], h->h_name,
           inet_ntoa(*(struct in_addr *) h->h_addr_list[0]));
#endif

   remoteServAddr.sin_family = h->h_addrtype;
   memcpy((char *) &remoteServAddr.sin_addr.s_addr, h->h_addr_list[0],
          h->h_length);
   remoteServAddr.sin_port = htons(port);

   memset(&g_uep, 0, sizeof(struct UdpEchoPlus));

   sd = socket(AF_INET, SOCK_DGRAM, 0);
   if (sd < 0)
   {
      printf ("%s: cannot open socket \n", argv[0]);
      updateResultFile(MDMVS_ERROR_INITCONNECTIONFAILED, "NA", 0, 0, 0, 0, 0);
      goto errOut1;
   }

   val = 1;
   if (setsockopt(sd, IPPROTO_IP, IP_PKTINFO, &val, sizeof(val)) < 0)
   {
      printf("could not set option\n");
      close(sd);
      updateResultFile(MDMVS_ERROR_INITCONNECTIONFAILED, "NA", 0, 0, 0, 0, 0);
      goto errOut1;
   }

   /* bind any port */
   cliAddr.sin_family = AF_INET;
   cliAddr.sin_addr.s_addr = htonl(INADDR_ANY);
   cliAddr.sin_port = htons(0);

   rc = bind(sd, (struct sockaddr *)&cliAddr, sizeof(cliAddr));
   if (rc < 0)
   {
      printf("%s: cannot bind port\n", argv[0]);
      close(sd);
      updateResultFile(MDMVS_ERROR_INITCONNECTIONFAILED, "NA", 0, 0, 0, 0, 0);
      goto errOut1;
   }

   for (i = 0; i < number; i++)
   {
      struct iovec iov;
      struct msghdr msgHeader;
      struct cmsghdr *cmsgp;
      char ancbuf[1024];
      struct in_pktinfo *pktinfo = NULL;
      struct timeval tv1, tv2;
      unsigned long int respTime = 0;

      if (forceStop)
         break;

      gettimeofday(&tv1, NULL);
      rc = sendto(sd, &g_uep, sizeof(struct UdpEchoPlus) + 1, 0,
                  (struct sockaddr *)&remoteServAddr, sizeof(remoteServAddr));

      if (rc < 0)
      {
         printf("%s: cannot send pkt<%d> \n", argv[0], i);
         close(sd);
         updateResultFile(MDMVS_ERROR_TRANSFERFAILED, "NA", 0, 0, 0, 0, 0);
         goto errOut1;
      }

      memset(msg, 0x0, MAX_MSG);
      error = 0;

      while (!isReadable(sd, &error, timeout) && (error == 0))
         printf (".");

      if (error != 0)
      {
//         printf ("%s: cannot receive pkt\n", argv[0]);
         updateIncrFile(i, 0, NULL, NULL);
         failCnt++;

         if (delay)
         {
            usleep(delay*1000);
         }
         continue;
      }

      iov.iov_len = sizeof(msg);
      iov.iov_base = (void *)msg;

      memset(&msgHeader, 0, sizeof(msgHeader));
      msgHeader.msg_name = NULL;
      msgHeader.msg_namelen = 0;
      msgHeader.msg_iov = &iov;
      msgHeader.msg_iovlen = 1;
      msgHeader.msg_control = (void *)ancbuf;
      msgHeader.msg_controllen = sizeof(ancbuf);

      n = recvmsg(sd, &msgHeader, 0);

      if (ipAddr[0] == '\0')
      {
         for (cmsgp = CMSG_FIRSTHDR(&msgHeader); cmsgp != NULL;
              cmsgp = CMSG_NXTHDR(&msgHeader, cmsgp))
         {
            if (cmsgp->cmsg_len == 0)
            {
               printf("ancillary data with zero length\n");
               close(sd);
               updateResultFile(MDMVS_ERROR_TRANSFERFAILED, "NA", 0, 0, 0, 0,0);
               goto errOut1;
            }

            if ((cmsgp->cmsg_level == IPPROTO_IP) &&
                (cmsgp->cmsg_type == IP_PKTINFO))
            {
               pktinfo = (struct in_pktinfo *)CMSG_DATA(cmsgp);
               strlcpy(ipAddr, inet_ntoa(pktinfo->ipi_addr), sizeof(ipAddr));
            }
         }
      }

      if (n < 0)
      {
         printf ("%s: cannot receive pkt\n", argv[0]);
         updateIncrFile(i, 0, NULL, NULL);
         failCnt++;

         if (delay)
         {
            usleep(delay*1000);
         }
         continue;
      }

      gettimeofday(&tv2, NULL);

      updateIncrFile(i, 1, &tv1, &tv2);

      if (tv2.tv_sec - tv1.tv_sec > 0)
      {
         respTime = tv2.tv_usec - tv1.tv_usec;
         respTime = respTime + ((tv2.tv_sec - tv1.tv_sec)*1000000);
      }
      else
      {
         respTime = tv2.tv_usec - tv1.tv_usec;
      }

      if (respTime)
      {
         allT = allT + respTime;

         if (respTime < minT || minT == 0)
         {
            minT = respTime;
         }

         if (respTime > maxT)
         {
            maxT = respTime;
         }
      }

      successCnt++;

      if (delay)
      {
         usleep(delay*1000);
      }
   }

   updateResultFile("Complete", ipAddr, successCnt, failCnt, minT, maxT, allT);

errOut1:
   notify_system();
   cmsMdm_cleanup();
errOut2:
   cmsMsg_cleanup(&msgHandle);
errOut3:
   cmsLog_cleanup();
   return 0;
}
