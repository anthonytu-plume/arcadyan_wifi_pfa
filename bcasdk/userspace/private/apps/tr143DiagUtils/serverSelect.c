/***********************************************************************
 *
 *  Copyright (c) 2020  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2020:proprietary:standard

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
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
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

#define PACKET_SIZE     4096
#define SEND_INTERVAL   1
#define MAX_MSG 100
#define MAX_HOSTS 10
#define DEFAULT_UDPECHO_PORT 30006

enum {
   ENUM_ICMP = 1,
   ENUM_UDPECHO = 2
};

struct UdpEchoPlus {
   unsigned  int TestGenSN;
   unsigned  int TestRespSN;
   unsigned  int TestRespRecvTimeStamp;
   unsigned  int TestRespReplyTimeStamp;
   unsigned  int TestRespReplyFailureCount;
   unsigned  int TestIterationNumber;
};


void *msgHandle=NULL;
int isBdkMode=0;
bool forceStop = false;

int protocol = ENUM_ICMP, numberOfhosts = 0;

void signalHandler(int num  __attribute__((unused)))
{
   forceStop = true;
}


int packets_sent = 0;
pid_t pid;
char send_buf[PACKET_SIZE];
char recv_buf[PACKET_SIZE];

int number=1, timeout, delay, port;

typedef struct
{
   char hostName[256];
   char ipAddr[32];
   struct sockaddr_in dest_addr;
   int sock_fd;
   unsigned long minT;
   unsigned long maxT;
   unsigned long avgT;
} HOST_INFO;

static long time_diff(struct timeval x, struct timeval y)
{
   long x_usec = x.tv_sec * 1000000 + x.tv_usec;
   long y_usec = y.tv_sec * 1000000 + y.tv_usec;
   return y_usec - x_usec;
}


static void updateResultFile(const char *status, HOST_INFO *fastHost)
{
   FILE *fp = NULL;
   char line[1026] = {0};
   char hostName[64] = {0};
   char addrUsed[64]={0};

   fp = fopen(TR143_SERVERSELECT_RESULT_FILE, "w");
   if (!fp)
   {
      printf("cannot open file<%s>\n", TR143_SERVERSELECT_RESULT_FILE);
      return;
   }

   if (fastHost)
   {
      if (IS_EMPTY_STRING(fastHost->hostName))
         strlcpy(hostName, "NA", sizeof(hostName));
      else
         strlcpy(hostName, fastHost->hostName, sizeof(hostName));

      if (IS_EMPTY_STRING(fastHost->ipAddr))
         strlcpy(addrUsed, "NA", sizeof(addrUsed));
      else
         strlcpy(addrUsed, fastHost->ipAddr, sizeof(addrUsed));

      snprintf(line, 1026, "%s %s %lu %lu %lu %s %u",
            status, hostName, fastHost->minT, fastHost->maxT,
            fastHost->avgT, addrUsed, forceStop);
   }
   else
      snprintf(line, 1026, "%s NA 0 0 0 NA %d", status, forceStop);

   fputs(line, fp);
   fclose(fp);
}

/* RFC1071 */
static unsigned short cal_chksum(unsigned short *addr, int len)
{
   unsigned short sum16 = 0;
   unsigned int sum32 = 0;
   while (len > 1)
   {
      sum32 += *addr++;
      len -= 2;
   }
   if (len == 1)
   {
      sum32 += *(unsigned char *) addr;
   }
   while (sum32 >> 16)
   {
      sum32 = (sum32 >> 16) + (sum32 & 0xFFFF);
   }
   sum16 = (unsigned short) (sum32 & 0xFFFF);
   return ~sum16;
}

static unsigned int parseHostList(const char* hostNames, HOST_INFO *host, unsigned int size)
{
   unsigned int i;
   char hostBuf[257] = {0};
   char *token, *str, *saveptr;

   if (!hostNames)
      return 0;

   strlcpy(hostBuf, hostNames, sizeof(hostBuf));

   for (i = 0, str = hostBuf; i < size ; i++, str = NULL)
   {
      // Comma-separated list of strings
      token = strtok_r(str, ",", &saveptr);
      if (token == NULL)
         break;
      strlcpy(host[i].hostName, token, sizeof(host[i].hostName));
   }

   return i;
}

int ping(HOST_INFO *host, struct timeval *t1, struct timeval *t2)
{
   int pack_size;
   struct icmp *icmp = NULL;
   int n, rc, icmpPacketSize;
   struct timeval tv;
   struct sockaddr *dest_addr = NULL;
   fd_set read_set;

   pack_size = sizeof(struct icmp) + sizeof(struct timeval);
   icmp = (struct icmp *) send_buf;
   icmp->icmp_type = ICMP_ECHO;
   icmp->icmp_code = 0;
   icmp->icmp_cksum = 0;
   icmp->icmp_id = pid;
   icmp->icmp_seq = packets_sent++;
   gettimeofday((struct timeval *) icmp->icmp_data, NULL);
   icmp->icmp_cksum = cal_chksum((unsigned short *) icmp, pack_size);
   dest_addr = (struct sockaddr *) &(host->dest_addr);
   gettimeofday(t1, NULL);
   rc = sendto(host->sock_fd, send_buf, pack_size, 0, dest_addr, sizeof(host->dest_addr));
   if (rc < 0)
   {
      fprintf(stderr, "cannot send pkt\n");
      return -1;
   }

   FD_ZERO(&read_set);
   FD_SET(host->sock_fd, &read_set);
   tv.tv_sec = timeout / 1000;
   tv.tv_usec = (timeout%1000)*1000;
   n = select(host->sock_fd + 1, &read_set, NULL, NULL, &tv);
   if (n <= 0) {
      return -1;
   }

   n = recv(host->sock_fd, recv_buf, sizeof(recv_buf), 0);
   if (n <= 0)
      return -1;
   gettimeofday(t2, NULL);

   icmpPacketSize = sizeof(struct iphdr) + sizeof(struct icmp);

   if (n >= icmpPacketSize)
   {
      struct in_addr srcAddr, destAddr;
      struct iphdr *iphdr = (struct iphdr*)recv_buf;
      memcpy(&srcAddr, &(iphdr->saddr), sizeof(srcAddr));
      memcpy(&destAddr, &(iphdr->daddr), sizeof(destAddr));
      icmp = (struct icmp *)(recv_buf + (iphdr->ihl << 2));  //skip ip header
      if (icmp->icmp_type == ICMP_ECHOREPLY && icmp->icmp_id == pid)
      {
         printf("Receive %d bytes from %s", n, inet_ntoa(srcAddr));
         printf(" to %s", inet_ntoa(destAddr));
         printf(": icmp_seq=%d time=%.1f ms\n", icmp->icmp_seq, time_diff(*t1,*t2) / 1000.0);
         strlcpy(host->ipAddr, inet_ntoa(destAddr), sizeof(host->ipAddr)); // IP Address Used
         return 0;
      }
   }
   return -1;
}

static struct sockaddr_in cliAddr;

int udpecho(HOST_INFO *host, struct timeval *t1, struct timeval *t2)
{
   int n, rc;
   struct timeval tv;
   struct sockaddr *dest_addr = NULL;
   fd_set read_set;
   char msg[100] = {0};
   struct iovec iov;
   struct msghdr msgHeader;
   struct cmsghdr *cmsgp;
   char ancbuf[1024];
   struct in_pktinfo *pktinfo = NULL;
   char buf[sizeof(struct UdpEchoPlus)+1] = {0};

   host->dest_addr.sin_port = htons(port);
   dest_addr = (struct sockaddr *) &(host->dest_addr);

   gettimeofday(t1, NULL);
   rc = sendto(host->sock_fd, buf, sizeof(buf), 0, dest_addr, sizeof(host->dest_addr));
   if (rc < 0)
   {
      fprintf(stderr, "cannot send pkt\n");
      return -1;
   }

   FD_ZERO(&read_set);
   FD_SET(host->sock_fd, &read_set);
   tv.tv_sec = timeout / 1000;
   tv.tv_usec = (timeout%1000)*1000;
   n = select(host->sock_fd + 1, &read_set, NULL, NULL, &tv);
   if (n <= 0) {
      return -1;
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

   n = recvmsg(host->sock_fd, &msgHeader, 0);
   if (n <= 0)
      return -1;

   gettimeofday(t2, NULL);

   for (cmsgp = CMSG_FIRSTHDR(&msgHeader); cmsgp != NULL; cmsgp = CMSG_NXTHDR(&msgHeader, cmsgp))
   {
      if (cmsgp->cmsg_len == 0)
      {
         fprintf(stderr, "ancillary data with zero length\n");
         return -1;
      }

      if ((cmsgp->cmsg_level == IPPROTO_IP) && (cmsgp->cmsg_type == IP_PKTINFO))
      {
         pktinfo = (struct in_pktinfo *)CMSG_DATA(cmsgp);
         printf("Receive %d bytes from %s", n, inet_ntoa(pktinfo->ipi_spec_dst));
         printf(" to %s", inet_ntoa(pktinfo->ipi_addr));
         printf(": time=%.1f ms\n", time_diff(*t1,*t2) / 1000.0);
         strlcpy(host->ipAddr, inet_ntoa(pktinfo->ipi_addr), sizeof(host->ipAddr)); // IP Address Used
      }
   }
   return 0;
}

int serverSelect_run(HOST_INFO *host)
{
   int i, rc, successCnt = 0;
   unsigned long minT, maxT, avgT, respT;

   if (host == NULL)
      return -1;

   printf("server selection run on %s (%s).\n", host->hostName, inet_ntoa(host->dest_addr.sin_addr));
   minT = maxT = avgT = respT = 0;

   if (protocol == ENUM_ICMP)
   {
      struct protoent *protocol;
      protocol = getprotobyname("icmp");
      if ((host->sock_fd = socket(AF_INET, SOCK_RAW, protocol->p_proto)) < 0)
      {
         fprintf (stderr, "%s: cannot open socket \n", host->hostName);
         updateResultFile(MDMVS_ERROR_INTERNAL, NULL);
         return -1;
      }
   }
   else
   {
      int val = 1, sd;
      if ((sd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
      {
         fprintf (stderr, "%s: cannot open socket \n", host->hostName);
         updateResultFile(MDMVS_ERROR_INTERNAL, NULL);
         return -1;
      }

      if (setsockopt(sd, IPPROTO_IP, IP_PKTINFO, &val, sizeof(val)) < 0)
      {
         fprintf(stderr, "could not set option\n");
         close(sd);
         updateResultFile(MDMVS_ERROR_INTERNAL, NULL);
         return -1;
      }

      /* bind any port */
      cliAddr.sin_family = AF_INET;
      cliAddr.sin_addr.s_addr = htonl(INADDR_ANY);
      cliAddr.sin_port = htons(0);

      if (bind(sd, (struct sockaddr *)&cliAddr, sizeof(cliAddr)) < 0)
      {
         fprintf(stderr, "cannot bind port\n");
         close(sd);
         updateResultFile(MDMVS_ERROR_INTERNAL, NULL);
         return -1;
      }
      if (port == 0)
         port = DEFAULT_UDPECHO_PORT;
      host->sock_fd = sd;
   }

   for (i = 0 ; i < number; i++)
   {
      struct timeval startT, endT;

      if (forceStop)
         break;

      if (protocol == ENUM_ICMP)
         rc = ping(host, &startT,  &endT);
      else
      {
         rc = udpecho(host, &startT,  &endT);
      }

      if (!rc)
      {
         successCnt ++;
         respT = (unsigned long) time_diff(startT, endT);
         if (respT)
         {
            avgT += respT;

            if (respT < minT || minT == 0)
               minT = respT;

            if (respT > maxT)
               maxT = respT;
         }
      }

      if (delay)
         usleep(delay*1000);
   }

   close(host->sock_fd);

   if (successCnt)
   {
      avgT = avgT / successCnt;
      cmsLog_error("SuccessCnt:%d Average Time:%lu", successCnt, avgT);
   }
   else
   {
      return -1;
   }

   host->minT = minT;
   host->maxT = maxT;
   host->avgT = avgT;

   return 0;
}

void notify_system(void)
{
   CmsMsgHeader msg = EMPTY_MSG_HEADER;
   CmsMsgType msgType = CMS_MSG_SERVERSELECTION_DIAG_COMPLETE;

   if (msgHandle == NULL)
   {
      cmsLog_error("No msgHandle to send!");
      return;
   }
   else
   {
      msg.type = msgType;
      msg.src =  EID_SERVERSELECTION_DIAG;
      msg.dst = EID_SSK;
      msg.flags_event = 1;
      if (cmsMsg_send(msgHandle, &msg) != CMSRET_SUCCESS)
         cmsLog_error("could not send out 0x%x event msg", msgType);
   }
}

int main(int argc, char *argv[])
{
   int ch, i, fastIdx=-1;
   unsigned long fastT = 0;
   char *servers=NULL;
   HOST_INFO hostList[MAX_HOSTS];
   const char optstring[] = "S:c:t:P:N::";
   SINT32 shmId=UNINITIALIZED_SHM_ID;
   int ret;

   cmsLog_init(EID_UDPECHO_DIAG);

   number = timeout = port = 0;
   delay = SEND_INTERVAL;

   signal(SIGUSR2, signalHandler);

   while ((ch = getopt(argc, argv, optstring)) != -1)
   {
      switch (ch) {
         case 'c':
            if ( optarg )
               number = atoi(optarg);
            break;
         case 'p':
            if ( optarg )
               port = atoi(optarg);
            break;
         case 't':
            if ( optarg )
               timeout = atoi(optarg);
            break;
         case 'S':
            if ( optarg )
               servers = optarg;
            break;
         case 'P':
            if ( optarg )
            {
               if (strncasecmp(optarg, "icmp", strlen(optarg)) == 0)
                  protocol = ENUM_ICMP;
               else if (strncasecmp(optarg, "udp echo", strlen(optarg)) == 0)
                  protocol = ENUM_UDPECHO;
               else
                  protocol = 0;
            }
            break;
         case 'N':
            isBdkMode = 1;
            break;
         default:
            fprintf(stderr, "Unknown option: %c", optopt);
            break;
      }
   }

   if (!servers || !timeout || !protocol)
   {
      printf("ServerSelection requires hostList, and timeout info\n");
      printf("usage : %s -S hostList -c numberOfRepetitions -t timeout\n", argv[0]);
      exit(1);
   }


   unlink(TR143_SERVERSELECT_RESULT_FILE);

   if (isBdkMode)
      ret = cmsMsg_initOnBus(EID_SERVERSELECTION_DIAG, 0, DIAG_MSG_BUS, &msgHandle);
   else
      ret = cmsMsg_init(EID_SERVERSELECTION_DIAG, &msgHandle);

   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("Could not initialize CMS msg bus, ret=%d", ret);
      goto errOut3;
   }

   // Get shmId by sending a CMS msg.
   {
      CmsMsgHeader msg = EMPTY_MSG_HEADER;
      msg.src = EID_SERVERSELECTION_DIAG;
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
      mdmConfig.eid = EID_SERVERSELECTION_DIAG;
      mdmConfig.accessBit = NDA_ACCESS_BDK_MD;  // actually udpecho has fullWriteAccess, see mdm_binaryhelper.c
      mdmConfig.shmAttachAddr = (void *) MDM_SHM_ATTACH_ADDR_DIAG;
      mdmConfig.lockKeyOffset = DIAG_KEY_OFFSET;
      ret = cmsMdm_initWithConfig(&mdmConfig, msgHandle, &shmId);
   }
   else
   {
      ret = cmsMdm_init(EID_SERVERSELECTION_DIAG, msgHandle, &shmId);
   }

   if (ret != CMSRET_SUCCESS)
   {
      cmsLog_error("cmsMdm_init error ret=%d", ret);
      goto errOut2;
   }

   pid = getpid();
   memset(hostList, 0, sizeof(HOST_INFO)*MAX_HOSTS);

   numberOfhosts = parseHostList(servers, hostList, MAX_HOSTS);
   if (numberOfhosts == 0)
   {
      fprintf(stderr, "%s: unknown hosts", argv[0]);
      updateResultFile(MDMVS_ERROR_CANNOTRESOLVEHOSTNAME, NULL);
      goto errOut1;

   }

   updateResultFile("Requested", NULL);

   for ( i = 0 ; i < MAX_HOSTS && !forceStop ; i ++)
   {
      struct hostent *h;
      HOST_INFO *host = &hostList[i];
      if (host->hostName[0] == '\0')
         continue;

      if ((h = gethostbyname(host->hostName)) == NULL)
      {
         fprintf(stderr, "Resolve (%s) failed\n", host->hostName);
         updateResultFile(MDMVS_ERROR_CANNOTRESOLVEHOSTNAME, NULL);
         goto errOut1;
      }
      memset(&(host->dest_addr), 0, sizeof(struct sockaddr_in));
      host->dest_addr.sin_family = h->h_addrtype;
      memcpy((char *) &(host->dest_addr.sin_addr.s_addr), h->h_addr_list[0], h->h_length);
      packets_sent = 0;

      if (serverSelect_run(host) < 0)
         continue;

      if (host->minT < fastT || fastT == 0)
      {
         fastT = host->minT;
         fastIdx = i;
      }
   }

   if (fastIdx >= 0)
      updateResultFile("Complete", &hostList[fastIdx]);
   else
      updateResultFile(MDMVS_ERROR_OTHER, NULL);

errOut1:
   notify_system();
   cmsMdm_cleanup();
errOut2:
   cmsMsg_cleanup(&msgHandle);
errOut3:
   cmsLog_cleanup();
   return 0;
}
