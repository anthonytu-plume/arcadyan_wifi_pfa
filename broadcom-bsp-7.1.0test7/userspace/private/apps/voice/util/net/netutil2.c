/***************************************************************************
*
* <:copyright-BRCM:2000:proprietary:voice
* 
*    Copyright (c) 2000 Broadcom 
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
****************************************************************************
*
*    Filename: net.c
*    Creation Date: 18 Aug 2000 (v0.00)
*    VSS Info:
*        $Revision: 1.0 $
*        $Date: 2001-10-26 14:21:44-07 $
*
****************************************************************************
*    Description:
*
*      Network utility functions
*
****************************************************************************/

/*
*****************************************************************************
** INCLUDE FILES
*****************************************************************************
*/

#if VOICE_IPV6_SUPPORT
#include <cms.h>
#include <cms_util.h>
#include <dal_voice.h>
#include <bosTypes.h>
#include <bosIpAddr.h>
#include <bosSleep.h>
#include <cmslock.h>
#include <errno.h>
#include <stdio.h>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <linux/netlink.h>
#include <linux/rtnetlink.h>	   
#endif

#include <env.h>
#include <voiceLog.h>

#include <net.h>
#include <string.h>
#include <stdlib.h>

#include <netdb.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <ctype.h>

/*
*****************************************************************************
** LOCAL FUNCTIONS
*****************************************************************************
*/
#if VOICE_IPV6_SUPPORT
static int isBr0InterfaceUpIPv6Helper(int fd, BOS_IP_ADDRESS bosIpAddr);

#define MAX_STR 127

#define NIP6(addr) \
        ntohs((addr).s6_addr16[0]), \
        ntohs((addr).s6_addr16[1]), \
        ntohs((addr).s6_addr16[2]), \
        ntohs((addr).s6_addr16[3]), \
        ntohs((addr).s6_addr16[4]), \
        ntohs((addr).s6_addr16[5]), \
        ntohs((addr).s6_addr16[6]), \
        ntohs((addr).s6_addr16[7])

#define NIP6_FMT "%04x:%04x:%04x:%04x:%04x:%04x:%04x:%04x"
#endif

#if VOICE_IPV6_SUPPORT       
/*****************************************************************************
* FUNCTION:    isBr0InterfaceUpIPv6
*
* PURPOSE:     Checks if voice's IPv6 interface is up and running.
*
* PARAMETERS:  none
*
* RETURNS:     1 on success and 0 on failure
*
* NOTE:
*****************************************************************************/
int isBr0InterfaceUpIPv6(void)
{
   char tempObj[MAX_STR];
   BOS_IP_ADDRESS bosIpAddr;
   int fd = -1;
   int ret = 0;
   DAL_VOICE_PARMS parms;
   
   memset( tempObj, 0, MAX_STR * sizeof( char ) );
   
   /* Aquire Lock */
   voiceCmsAcquireLock();

#if defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD)
   dalVoice_mapSpNumToSvcInst( 0, &parms.op[0] );   
   /* If not IPv6 return success */
   dalVoice_GetIpFamily( &parms, (char*)tempObj, MAX_STR);
   if ( strcmp( tempObj, MDMVS_IPV6 ) != 0 )
   {
      VOICE_LOGNOTICE(("%s: Voice not running in IPv6 mode", __FUNCTION__));
      voiceCmsReleaseLock();
      return 1;
   }
   
   /* Get the bound interface name */
   if ( dalVoice_GetBoundIfName(&parms, tempObj, MAX_STR) != CMSRET_SUCCESS ) 
   {
      VOICE_LOGERROR(("%s: Unable to get bound interface name", __FUNCTION__));
      voiceCmsReleaseLock();
      return 0;   
   }
   
   /* If voice not bound to lan return success */
   if ( strcmp(tempObj, MDMVS_LAN) != 0 )
   {
      VOICE_LOGNOTICE(("%s: Voice not bound to LAN", __FUNCTION__));
      voiceCmsReleaseLock();
      return 1;
   }
   
   /* Get the bound IP address */
   if ( (dalVoice_GetBoundIPAddr(&parms, tempObj, MAX_STR) != CMSRET_SUCCESS) ||
        (strlen(tempObj) == 0) )
   {
      VOICE_LOGERROR(("%s: Unable to get bound IP!", __FUNCTION__ ));
      voiceCmsReleaseLock();
      return 0;
   }
#endif /* defined(BRCM_CMS_BUILD) || defined(BRCM_BDK_BUILD) */

   /* Release Lock */
   voiceCmsReleaseLock();
   
   /* Convert IP address from string to BOS IP address format */
   if( bosIpAddrCreateFromStr( tempObj, &bosIpAddr ) != BOS_STATUS_OK )
   {
      VOICE_LOGERROR(("%s: Unable to get bound IP!", __FUNCTION__ ));
      return 0;
   }
  
   /* Call the helper to do most of the heavy work */
   fd = socket(PF_NETLINK, SOCK_DGRAM, NETLINK_ROUTE);
   if (fd < 0)
   {
      VOICE_LOGERROR(("%s: cannot open netlink socket (errno = %d)",
         __FUNCTION__, errno));
      return 0;
   }

   ret = isBr0InterfaceUpIPv6Helper(fd, bosIpAddr);
   close(fd);

   return ret;
}

/*****************************************************************************
* FUNCTION:    isBr0InterfaceUpIPv6Helper
*
* PURPOSE:     Helper for isBr0InterfaceUpIPv6. Uses RTNETLINK sockets to 
*              fetch network address information and checks if the BR0 
*              interface has finished DAD.
*
* PARAMETERS:  none
*
* RETURNS:     1 on success and 0 on failure
*
* NOTE:
*****************************************************************************/
static int isBr0InterfaceUpIPv6Helper(int fd, BOS_IP_ADDRESS bosIpAddr)
{
   struct 
   {
      struct nlmsghdr n;
      struct ifaddrmsg r;
   } 
   req;

   int status;
   char buf[16384];
   struct nlmsghdr *nlmp;
   struct ifaddrmsg *rtmp;
   struct rtattr *rtatp;
   int rtattrlen;
   struct in6_addr *in6p;
   int retryCount = 0;

   while( retryCount++ <= 60 )
   {
      /* 
      ** We use RTM_GETADDR to fetch the ip address from the kernel interface table
      ** So what we do here is pretty simple, we populate the msg structure (req)
      ** the size of the message buffer is specified to netlink message header, and
      ** flags values are set as NLM_F_ROOT | NLM_F_REQUEST. The request flag must
      ** be set for all messages requesting the data from kernel. The root flag is
      ** used to notify the kernel to return the full tabel. Another flag (not used)
      ** is NLM_F_MATCH. This is used to get only speficed entried in the table.
      ** At the time of writing this program this flag is not implemented in kernel 
      */
      memset(&req, 0, sizeof(req));
      req.n.nlmsg_len = NLMSG_LENGTH(sizeof(struct ifaddrmsg));
      req.n.nlmsg_flags = NLM_F_REQUEST | NLM_F_ROOT;
      req.n.nlmsg_type = RTM_GETADDR;

      /*
      ** AF_INET6 is used to signify the kernel to fetch only ipv6 entires.
      ** Replacing this with AF_INET will fetch ipv4 address table.                
      */
      req.r.ifa_family = AF_INET6;

      /* Time to send and recv the message from kernel */
      status = send(fd, &req, req.n.nlmsg_len, 0);

      if (status < 0) 
      {
         VOICE_LOGERROR(("%s: Send failed (errno = %d)", __FUNCTION__, errno));
         return 0;
      }

      status = recv(fd, buf, sizeof(buf), 0);
      if (status < 0) 
      {
         VOICE_LOGERROR(("%s: Receive failed (errno = %d)", __FUNCTION__, errno));
         return 0;
      }

      if (status == 0)
      {
         VOICE_LOGERROR(("%s: EOF", __FUNCTION__));
         return 0;
      }

      /* 
      ** Typically the message is stored in buf, so we need to parse the message to
      ** get the required data for our display. 
      */
      for(nlmp = (struct nlmsghdr *)buf; status > sizeof(*nlmp);)
      {
         int len = nlmp->nlmsg_len;
         int req_len = len - sizeof(*nlmp);

         if (req_len<0 || len>status) 
         {
            VOICE_LOGERROR(("%s: Error", __FUNCTION__));
            return 0;
         }

         if (!NLMSG_OK(nlmp, status)) 
         {
            VOICE_LOGERROR(("%s: NLMSG not OK", __FUNCTION__));
            return 0;
         }

         rtmp = (struct ifaddrmsg *)NLMSG_DATA(nlmp);
         rtatp = (struct rtattr *)IFA_RTA(rtmp);

         /* Start displaying the index of the interface */
         VOICE_LOGDEBUG(("%s: Index Of Iface= %d, Flags= %d", __FUNCTION__, rtmp->ifa_index, rtmp->ifa_flags));

         rtattrlen = IFA_PAYLOAD(nlmp);

         for (; RTA_OK(rtatp, rtattrlen); rtatp = RTA_NEXT(rtatp, rtattrlen)) 
         {
            if(rtatp->rta_type == IFA_ADDRESS)
            {
               BOS_IP_ADDRESS bosIp;
               in6p = (struct in6_addr *)RTA_DATA(rtatp);
               VOICE_LOGDEBUG(("addr0: " NIP6_FMT "\n",NIP6(*in6p)));
               
               if ( bosIpAddrCreateFromNumU8(in6p->s6_addr, sizeof(in6p->s6_addr), &bosIp) != BOS_STATUS_OK )
               {
                  return 0;
               }
 
               if ( (bosIpAddrIsEqual(&bosIpAddr, &bosIp) == BOS_TRUE) && 
                    !(rtmp->ifa_flags&IFA_F_TENTATIVE) )
               {
                  return 1;
               }
            }
          }
          status -= NLMSG_ALIGN(len);
          nlmp = (struct nlmsghdr*)((char*)nlmp + NLMSG_ALIGN(len));
      }
      
      /* Sleep for a second */
      bosSleep(1000);
   }

   return 0;
} 
#endif
