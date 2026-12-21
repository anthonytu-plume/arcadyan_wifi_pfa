/*
* <:copyright-BRCM:2007-2010:proprietary:standard
* 
*    Copyright (c) 2007-2010 Broadcom 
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

#include "genutil_bcmstdlib_s.h"
#include "cms.h"
#include "cms_util.h"
#include "cms_msg.h"
#include "bcm_fsutils.h"

#include <netinet/ip6.h>
#include <netinet/icmp6.h>
#include <net/if.h>
#include <signal.h>
#include <errno.h>
#include <sys/types.h>
#include <unistd.h>

#ifdef DMP_DEVICE2_HOSTS_2
#include <sys/queue.h>
#include <sys/stat.h>
#include <sys/timerfd.h>
#include <fcntl.h>
#include <time.h>
#include "cms_obj.h"
#include "cms_qdm.h"
#include "mdm.h"
#include "rut_wan.h"
#include "ssk_util.h"  // FOR SSK_LOCK_TIMEOUT

#define PER_CHECK_FILE "/tmp/check"

//#define DPRINTF

#ifdef DPRINTF
 #define DISC_DEBUG(str, args...) do {printf("%s:%d: " str "\n", __FUNCTION__, __LINE__, ##args); fflush(stdout);} while (0)
 #define DISC_ERROR(str, args...) DISC_DEBUG(str, ##args)
 #define DISC_NOTICE(str, args...) DISC_DEBUG(str, ##args)
#else
 #define DISC_DEBUG cmsLog_debug
 #define DISC_ERROR cmsLog_error
 #define DISC_NOTICE cmsLog_notice
#endif

SINT32 host6DiscFd;

struct discOfHost6 {
     /* link-layer address */
     char host[MAC_STR_LEN+1];

     /* global-unicast address */
     char addr[BUFLEN_48];

     char iface[BUFLEN_32];
     char state[BUFLEN_16];
};

typedef enum {
     ACTION_LAUNCH = 1,
     ACTION_RENEW,
     ACTION_HALT
} action_t;

#endif  /* DMP_DEVICE2_HOSTS_2 */

#define ND_OPT_RDNSS  25 /* RFC 6106 */
#define ND_OPT_DNSSL 31 /* RFC 6106 */

#define ND_RA_FLAG_RTPREF_MASK 0x18

SINT32 raMonitorFd;
static volatile int sigterm_received = 0;
void * msgHandle = NULL;

// brcm
#ifdef __linux__
#if defined(__GLIBC__)
/* from linux/ipv6.h */
struct in6_pktinfo {
     struct in6_addr ipi6_addr;
     int ipi6_ifindex;
};
#endif
#endif


static CmsRet parsepio(struct nd_opt_prefix_info *pio, UINT8 len __attribute__((unused)), 
                       RAStatus6MsgBody *ramsg)
{
   if (inet_ntop(AF_INET6, &pio->nd_opt_pi_prefix, ramsg->pio_prefix,
                  CMS_IPADDR_LENGTH) == NULL)
   {
      return CMSRET_INVALID_PARAM_VALUE;
   }

   ramsg->pio_prefixLen = pio->nd_opt_pi_prefix_len;
   ramsg->pio_L_flag = pio->nd_opt_pi_flags_reserved & ND_OPT_PI_FLAG_ONLINK;
   ramsg->pio_A_flag = pio->nd_opt_pi_flags_reserved & ND_OPT_PI_FLAG_AUTO;
   ramsg->pio_plt = ntohl(pio->nd_opt_pi_preferred_time);
   ramsg->pio_vlt = ntohl(pio->nd_opt_pi_valid_time);

   return CMSRET_SUCCESS;
}

static CmsRet parserdnss(const UINT8 *dns, UINT8 len, RAStatus6MsgBody *ramsg)
{
   /*
      0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
     +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
     |     Type      |     Length    |           Reserved            |
     +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
     |                           Lifetime                            |
     +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
     |                                                               |
     :            Addresses of IPv6 Recursive DNS Servers            :
     |                                                               |
     +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
    */
   int num;
   char *msgptr;
   const UINT8 *pktptr;

   pktptr = dns;
   cmsLog_debug("rdnss: len<%d>", len);

   /* number of addresses in the message is (len-1)/2 */
   num = (len -1)/2;
   if (num < 1)
   {
      cmsLog_debug("there must be at least one DNS server in dnss msg");
      return CMSRET_INVALID_PARAM_VALUE;
   }

   pktptr += 8;
   msgptr = ramsg->dns_servers;
   /* TODO: we only support at most two dns servers */
   if (num > 2)
   {
      cmsLog_debug("more than 2 dns servers in dnss msg");
      num = 2;
   }

   do
   {
      size_t remaining = sizeof(ramsg->dns_servers) - (size_t)(msgptr - ramsg->dns_servers);

      if (remaining < CMS_IPADDR_LENGTH)
      {
         return CMSRET_INTERNAL_ERROR;
      }

      if (inet_ntop(AF_INET6, pktptr, msgptr, remaining) == NULL)
      {
         return CMSRET_INVALID_PARAM_VALUE;
      }
      
      num--;
      pktptr += sizeof (struct in6_addr);
      msgptr += strlen(msgptr);

      if (num == 1)
      {
         if ((size_t)(msgptr - ramsg->dns_servers) + 1 >= sizeof(ramsg->dns_servers))
         {
            return CMSRET_INTERNAL_ERROR;
         }
         *(msgptr++) = ',';
      }

   } while(num);

   ramsg->dns_lifetime = *((uint32_t *)dns + 1);

   return CMSRET_SUCCESS;
}

#if 0 //TODO
static CmsRet parserdnssl(const UINT8 *domain, UINT8 len, RAStatus6MsgBody *ramsg)
{
   /*
      0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
     +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
     |     Type      |     Length    |           Reserved            |
     +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
     |                           Lifetime                            |
     +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
     |                                                               |
     :                Domain Names of DNS Search List                :
     |                                                               |
     +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
    */
   int num;
   char *msgptr;
   const UINT8 *pktptr;

   pktptr = domain;
   cmsLog_debug("dnssl: len<%d>", len);

   if (len < 2)
   {
      cmsLog_debug("there must be at least one domain in dnssl msg");
      return CMSRET_INVALID_PARAM_VALUE;
   }

   pktptr += 8;
   msgptr = ramsg->domainName;
   /* TODO: we only support one domain name up to 32 characters */




   return CMSRET_SUCCESS;
}
#endif

#ifdef DMP_DEVICE2_HOSTS_2
/*
 * hash_table_init() and
 * hash_table_cleanup() and
 * hash_table_find() and
 * hash_table_add() and
 * hash_table_remove() 
 * are copyrights as follows:
 *
 * Copyright (C) 1998 and 1999 WIDE Project.
 * All rights reserved.
 * 
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the project nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 * 
 * THIS SOFTWARE IS PROVIDED BY THE PROJECT AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE PROJECT OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */
struct hash_entry {
	LIST_ENTRY(hash_entry) list;
	char *val;
	time_t base; // brcm
};

LIST_HEAD(hash_head, hash_entry);

typedef unsigned int (*pfn_hash_t)(void *val) ;
typedef int (*pfh_hash_match_t)(void *val1, void *val2); 

struct hash_table {
	struct hash_head *table;
	unsigned int size;
	unsigned int num; // brcm
	pfn_hash_t hash;
	pfh_hash_match_t match;
};

#define HOST6_DISC_TABLE_SIZE 256
#define HOST6_DISC_ENTRY_MAX 128

/* defaults from ndisc6(8) - Linux man page */
#define NDISC6_ATTEMPTS 3
#define NDISC6_WIAT_MSECS 1000

/* as web page reload interval defined in dhcpinfo.html */
#define PERIODIC_HOST6_CHECK_INTERVAL 20

/* 5 minutes for each host - one ndisc6 till next ndisc6 */
#define TIMEOUT_BETWEEN_TWO_HOST6_DISC (PERIODIC_HOST6_CHECK_INTERVAL * 15)

/* A local cache to buffer MDM I/O. */
static struct hash_table host6_disc_table;

// brcm
static unsigned int
lladdr_hash(void *val)
{
	u_int8_t *addr = val;
	unsigned int hash = 0;
	int i;

	for (i = 0; i < MAC_ADDR_LEN; i++) {
		hash += addr[i];
	}

	return (hash);
}

// brcm
static int
lladdr_match(void *val1, void *val2)
{
	u_int8_t * addr1 = val1;
	u_int8_t * addr2 = val2;

	return (memcmp(addr1, addr2, MAC_ADDR_LEN) == 0);
}

static int
hash_table_init(struct hash_table *table, unsigned int size,
	pfn_hash_t hash, pfh_hash_match_t match)
{
	unsigned int i;

	if (!table || !hash || !match) {
		return (-1);
	}

	if ((table->table = malloc(sizeof(*table->table) * size)) == NULL) {
		return (-1);
	}

	for (i = 0; i < size; i++)
		LIST_INIT(&table->table[i]);

	table->size = size;
	table->num = 0; // brcm
	table->hash = hash;
	table->match = match;

	return (0);
}

static void
hash_table_cleanup(struct hash_table *table)
{
	unsigned int i;
	char macStr[MAC_STR_LEN+1]; // brcm

	if (!table) {
		return;
	}

	for (i = 0; i < table->size; i++) {
		while (!LIST_EMPTY(&table->table[i])) {
			struct hash_entry *entry = LIST_FIRST(&table->table[i]);
			LIST_REMOVE(entry, list);
			if (entry->val) {
				cmsUtl_macNumToStr((u_int8_t *)entry->val, macStr); // brcm
				DISC_DEBUG("table[%d]: entry->val=%s", i, macStr);
				free(entry->val);
			}
			free(entry);
		}
	}
	free(table->table);
	memset(table, 0, sizeof(*table));
}

static struct hash_entry *
hash_table_find(struct hash_table *table, void *val)
{
	struct hash_entry *entry;
	int i;

	if (!table || !val) {
		return (NULL);
	}

	i = table->hash(val) % table->size;
	LIST_FOREACH(entry, &table->table[i], list)
	{
		if (table->match(val, entry->val)) {
			return (entry);
		}
	}

	return (NULL);
}

static int
hash_table_add(struct hash_table *table, void *val, unsigned int size, char *flag) // brcm
{
	struct hash_entry *entry = NULL;
	time_t now = time(NULL); // brcm
	int i = 0;

	if (!table || !val || !flag) { // brcm
		return (-1);
	}
	*flag = 0; // brcm

	// brcm
	if (table->num == HOST6_DISC_ENTRY_MAX) {
		return (HOST6_DISC_ENTRY_MAX);
	}

	// brcm
	if ((entry = hash_table_find(table, val)) != NULL) {
		unsigned int diff = now - entry->base;

		if (diff >= TIMEOUT_BETWEEN_TWO_HOST6_DISC) {
			*flag = 1;
			entry->base = now;
		}
		return (2);
	}

	if ((entry = malloc(sizeof(*entry))) == NULL) {
		return (-1);
	}
	memset(entry, 0, sizeof(*entry));

	if ((entry->val = malloc(size)) == NULL) {
		free(entry); // brcm
		return (-1);
	}
	(void)memcpy_s(entry->val, size, val, size);
	entry->base = now; // brcm

	table->num++; // brcm
	i = table->hash(val) % table->size;
	LIST_INSERT_HEAD(&table->table[i], entry, list);

	return (0);
}

static int
hash_table_remove(struct hash_table *table, void *val)
{
	struct hash_entry *entry;

	if (!table || !val) {
		return (-1);
	}

	// brcm
	if (table->num == 0) {
		return (1);
	}

	if ((entry = hash_table_find(table, val)) == NULL) {
		return (2); // brcm
	}

	LIST_REMOVE(entry, list);
	if (entry->val)
		free(entry->val);
	free(entry);
	table->num--; // brcm

	return (0);
}

// brcm
static int
hash_entry_count(struct hash_table *table)
{
	return (!table ? -1 : (int) table->num);
}
#endif

CmsRet initRAMonitorFd()
{
   struct icmp6_filter filter;
   int val;

   if ( (raMonitorFd = socket(AF_INET6, SOCK_RAW, IPPROTO_ICMPV6)) < 0 )
   {
       cmsLog_error("Could not open socket for RA monitor");
       return CMSRET_INTERNAL_ERROR;
   }

   /*
    * Ask for ancillary data with each ICMPv6 packet so we can get
    * the incoming interface name.
    */
   val = 1;
   if ( setsockopt(raMonitorFd, IPPROTO_IPV6, IPV6_RECVPKTINFO, &val,
                   sizeof(val)) < 0 )
   {
       cmsLog_error("could not set option to get ifname");
       close(raMonitorFd);
       raMonitorFd = CMS_INVALID_FD;
       return CMSRET_INTERNAL_ERROR;
   }

   /* fetch router advertisement only */
   ICMP6_FILTER_SETBLOCKALL(&filter);
   ICMP6_FILTER_SETPASS(ND_ROUTER_ADVERT, &filter);

   if ( setsockopt(raMonitorFd, IPPROTO_ICMPV6, ICMP6_FILTER, &filter,
                   sizeof(filter)) < 0 )
   {
       cmsLog_error("could not set filter for RA");
       close(raMonitorFd);
       raMonitorFd = CMS_INVALID_FD;
       return CMSRET_INTERNAL_ERROR;
   }

   return CMSRET_SUCCESS;
}


void cleanupRAMonitorFd()
{
   if ( raMonitorFd != CMS_INVALID_FD )
   {
      close(raMonitorFd);
   }
}


CmsRet processRAMonitor(RAStatus6MsgBody *ramsg)
{
   char buf[BUFLEN_1024], ifName[BUFLEN_32];
   int buflen;
   char ancbuf[CMSG_SPACE(sizeof (struct in6_pktinfo)) ];
   struct iovec iov;
   struct msghdr msg;
   struct cmsghdr *cmsgp;
   struct in6_pktinfo *pktinfo = NULL;
   struct sockaddr_in6 src;
   char gwAddr[CMS_IPADDR_LENGTH];          
   struct nd_router_advert *ra;
   UINT8 *data_p;
   int len, m_flag, o_flag, prf_flag, router_lifetime;
   CmsRet ret = CMSRET_SUCCESS;
    
   iov.iov_len = sizeof(buf);
   iov.iov_base = (void *)buf;

   memset(&msg, 0, sizeof(msg));
   msg.msg_name = (void *)&src;
   msg.msg_namelen = sizeof(src);
   msg.msg_iov = &iov;
   msg.msg_iovlen = 1;
   msg.msg_control = (void *)ancbuf;
   msg.msg_controllen = sizeof(ancbuf);

   if ( (buflen = recvmsg(raMonitorFd, &msg, 0)) < 0 )
   {
      cmsLog_error("read error on raw socket");
      return CMSRET_INTERNAL_ERROR;
   }

   for (cmsgp = CMSG_FIRSTHDR(&msg); cmsgp != NULL;
        cmsgp = CMSG_NXTHDR(&msg, cmsgp))
   {
      if (cmsgp->cmsg_len == 0)
      {
         cmsLog_error("ancillary data with zero length");
         return CMSRET_INTERNAL_ERROR;
      }

      if ((cmsgp->cmsg_level == IPPROTO_IPV6) && 
          (cmsgp->cmsg_type == IPV6_PKTINFO))
      {
         pktinfo = (struct in6_pktinfo *)CMSG_DATA(cmsgp);
      }
   }

   if ( pktinfo != NULL )
   {
      if ( if_indextoname(pktinfo->ipi6_ifindex, ifName) == NULL )
      {
         cmsLog_error("couldn't find interface name: index %d", 
                      pktinfo->ipi6_ifindex);
         return CMSRET_INTERNAL_ERROR;
      }
   }
   else
   {
      cmsLog_error("couldn't get ancillary data for packet");
      return CMSRET_INTERNAL_ERROR;
   }

   if (inet_ntop(AF_INET6, &src.sin6_addr, gwAddr, CMS_IPADDR_LENGTH)==NULL)
   {
      cmsLog_error("invalid IPv6 address??");
      return CMSRET_INTERNAL_ERROR;
   }

   /* parse the RA for detailed info */
   data_p = (UINT8 *)buf;
   len = buflen;
    
   ra = (struct nd_router_advert *)data_p;

   if (ra->nd_ra_type != ND_ROUTER_ADVERT)
   {
      cmsLog_debug("Not RA");
      return CMSRET_INTERNAL_ERROR;
   }

   m_flag = ra->nd_ra_flags_reserved & ND_RA_FLAG_MANAGED;
   o_flag = ra->nd_ra_flags_reserved & ND_RA_FLAG_OTHER;
   prf_flag = (ra->nd_ra_flags_reserved & ND_RA_FLAG_RTPREF_MASK) >> 3;

   router_lifetime = ntohs(ra->nd_ra_router_lifetime);

   cmsLog_debug("RA with M<%d> O<%d> p<%d> lifetime<%d> from<%s> at <%s>", 
                m_flag, o_flag, prf_flag, router_lifetime, gwAddr, ifName);
    
   /* fetch prefix info */
   data_p += sizeof (struct nd_router_advert);
   len -= sizeof (struct nd_router_advert);

   /* RFC 4861: options will be always at 64-bit boundaries */
   /* coverity[tainted_data] */
   while (len >= 8)
   {
      UINT8 optlen;
      UINT8 pio_cnt = 0;

      optlen = data_p[1];
      if ( optlen == 0 )
      {
         cmsLog_debug("option with zero length");
         break;
      }
      if ( (optlen*8) > len )
      {
         cmsLog_debug("option length %d exceeds remaining packet %d", optlen*8, len);
         break;
      }

      switch (data_p[0])
      {
         case ND_OPT_PREFIX_INFORMATION:
            if (pio_cnt != 0)
            {
               cmsLog_debug("Do not support 2nd PIO in RA");
               break;
            }

            if ((optlen*8) < sizeof(struct nd_opt_prefix_info))
            {
               cmsLog_debug("PIO option too short: optlen %d", optlen);
               break;
            }

            if ((ret = parsepio((struct nd_opt_prefix_info *)data_p, 
                           optlen, ramsg)) != CMSRET_SUCCESS)
            {
               cmsLog_error("Cannot parse prefix option");
               return ret;
            }
            else
            {
               pio_cnt++;
            }

            break;

         case ND_OPT_RDNSS:
            if (router_lifetime)
            {
               if ((ret = parserdnss(data_p, 
                              optlen, ramsg)) != CMSRET_SUCCESS)
               {
                  cmsLog_error("Cannot parse rdnss option");
                  return ret;
               }
            }
            break;

#if 0 //TODO
         case ND_OPT_DNSSL:
            if (router_lifetime)
            {
               if ((ret = parserdnssl(data_p, 
                              optlen, ramsg)) != CMSRET_SUCCESS)
               {
                  cmsLog_error("Cannot parse rdnss option");
                  return ret;
               }
            }
            break;
#endif

         default:
               cmsLog_debug("option type<%d>", data_p[0]);
               break;
      }

      data_p += (optlen*8);
      len -= (optlen*8);
   }

   cmsLog_debug("PIO with L<%d> A<%d> plt<%u> vlt<%u> prefix<%s/%u>", 
                ramsg->pio_L_flag, ramsg->pio_A_flag, ramsg->pio_plt, 
                ramsg->pio_vlt, ramsg->pio_prefix, ramsg->pio_prefixLen);

   cmsUtl_strncpy(ramsg->router, gwAddr, BUFLEN_40);
   ramsg->router_lifetime = router_lifetime;
   ramsg->router_M_flags = m_flag;
   ramsg->router_O_flags = o_flag;
   ramsg->router_P_flags = prf_flag;
   cmsUtl_strncpy(ramsg->ifName, ifName, sizeof(ramsg->ifName));

   return ret;
}

void sendRAInfoEventMessage(RAStatus6MsgBody *raInfo)
{
   char buf[sizeof(CmsMsgHeader) + sizeof(RAStatus6MsgBody)]={0};
   CmsMsgHeader *msg=(CmsMsgHeader *) buf;
   RAStatus6MsgBody *raStatus6MsgBody = (RAStatus6MsgBody *) (msg+1);
   CmsRet ret;

   msg->type = CMS_MSG_RASTATUS6_INFO;
   msg->src = MAKE_SPECIFIC_EID(getpid(), EID_RASTATUS6);
   msg->dst = EID_SSK;
   msg->flags_event = 1;
   msg->dataLength = sizeof(RAStatus6MsgBody);

   (void)memcpy_s(raStatus6MsgBody, sizeof(RAStatus6MsgBody), raInfo, sizeof(RAStatus6MsgBody));

   if ((ret = cmsMsg_send(msgHandle, msg)) != CMSRET_SUCCESS)
   {
      if (bcmUtl_isShutdownInProgress() == FALSE)
      {
         cmsLog_error("could not send out CMS_MSG_RASTATUS6_INFO, ret=%d", ret);
      }
   }
   else
   {
      cmsLog_notice("sent out CMS_MSG_RASTATUS6_INFO");
   }

   return;
}

#ifdef DMP_DEVICE2_HOSTS_2
int initTimerFd(unsigned int secs)
{
    int fd;
    struct itimerspec newtimespec;

    memset(&newtimespec, 0, sizeof(newtimespec));
    
    fd = timerfd_create(CLOCK_MONOTONIC, 0);
     
    if( fd != -1 )
    {
        newtimespec.it_value.tv_sec = secs;
        newtimespec.it_interval.tv_sec = secs;
        if (0 == timerfd_settime(fd, 0, &newtimespec, NULL))
        {
            return fd;
        }
        close(fd);
    }
    return -1;
}

void cleanupTimerFd(int fd)
{
    close(fd);
}

void cleanupHost6DiscFd()
{
   if ( host6DiscFd != CMS_INVALID_FD )
   {
      close(host6DiscFd);
   }
}

void send_one_info(UBOOL8 isDelete, const struct discOfHost6 *one)
{
   char buf[sizeof(CmsMsgHeader) + sizeof(DhcpdHostInfoMsgBody)] = {0};
   CmsMsgHeader *hdr = (CmsMsgHeader *) buf;
   DhcpdHostInfoMsgBody *body = (DhcpdHostInfoMsgBody *) (hdr+1);
   CmsRet ret;

   DISC_DEBUG("sending ONE info update msg, isDelete=%d", isDelete);
   DISC_DEBUG("assigned addr = %s", one->addr);

   hdr->type = CMS_MSG_RASTATUS6_HOST6_INFO;
   hdr->src = EID_RASTATUS6;
   hdr->dst = EID_SSK;
   hdr->flags_event = 1;
   hdr->dataLength = sizeof(DhcpdHostInfoMsgBody);

   body->deleteHost = isDelete;

   /* No query of time remaining for SLAAC or DHCPv6 address */
   body->leaseTimeRemaining = 0;

   cmsUtl_strncpy(body->ifName, one->iface, sizeof(body->ifName));
   cmsUtl_strncpy(body->ipAddr, one->addr, sizeof(body->ipAddr));

   /* No query of host name */
   cmsUtl_strncpy(body->hostName, "", sizeof(body->hostName));

   cmsUtl_strncpy(body->macAddr, one->host, sizeof(body->macAddr));

   cmsUtl_strncpy(body->addressSource, MDMVS_DHCP, sizeof(body->addressSource));
   cmsUtl_strncpy(body->interfaceType, MDMVS_ETHERNET, sizeof(body->interfaceType));

   if ((ret = cmsMsg_send(msgHandle, hdr)) != CMSRET_SUCCESS)
   {
      DISC_DEBUG("could not send out CMS_MSG_RASTATUS6_HOST6_INFO, ret=%d", ret);
   }
}


/*
 * Link-layer address changed dynamically on host side is not supported.
 */
CmsRet processHost6Disc_perInterface(const action_t act, const char *ifName,
                                     const char *subnetCidr6)
{
   char f_all[BUFLEN_64];
   char f_all0[BUFLEN_64];
   int  fd, r;
   FILE *fp_all;
   char buf[BUFLEN_32];
   char cmd[BUFLEN_512];
   struct stat st;
   struct discOfHost6 one;
   UBOOL8 isRerun = FALSE;
   CmsRet ret = CMSRET_SUCCESS;

   if (!ifName || (act < ACTION_LAUNCH) || (act > ACTION_HALT))
   {
      return CMSRET_INVALID_PARAM_VALUE;
   }

   DISC_DEBUG("ifName=%s, act=%d", ifName, act);

   snprintf(buf, sizeof(buf), "ip -6 neigh show dev %s", ifName);
   snprintf(f_all, sizeof(f_all), HOST6_ACTIVES_FILE "_%s", ifName);
   snprintf(f_all0, sizeof(f_all0), HOST6_ACTIVES_FILE "_%s~", ifName);

   if ((fd = open(HOST6_ACTIVES_DIR, O_DIRECTORY)) == -1)
   {
      DISC_DEBUG("No such directory %s", HOST6_ACTIVES_DIR);
      ret = CMSRET_INTERNAL_ERROR;
      return ret;
   }

   r = fstatat(fd, f_all0, &st, 0);
   if ((r == 0) && S_ISREG(st.st_mode))
   {
      if (act == ACTION_HALT)
      {
         close(fd);
         return ret;
      }
      else
      {
         DISC_DEBUG("rename %s", f_all0);
         renameat(fd, f_all0, fd, f_all);
         isRerun = TRUE;
      }
   }

   if (act == ACTION_LAUNCH)
   {
      if (isRerun)
      {
         /* manually stop program and run it again in testing */
         DISC_DEBUG("Come back from previous halt");
      }
      else if (subnetCidr6 != NULL && subnetCidr6[0] != '\0')
      {
         char *tmp = "-v -e FAILED -e INCOMPLETE";

         snprintf(cmd, sizeof(cmd), "test -n \"`%s`\" && (test -n \"`%s | grep %s | grep %s`\" && %s | grep %s | grep %s > %s || rm -f %s)",
                  buf, buf, tmp, subnetCidr6, buf, tmp, subnetCidr6, f_all, f_all);
         rut_doSystemAction("processHost6Disc", cmd);
         DISC_DEBUG("cmd<%s>", cmd);
      }
      else
      {
         close(fd);
         return ret;
      }
   }
   else if (act == ACTION_HALT)
   {
      /*
       * Leave hosts info untouched so we can get
       * the last status when program halts.
       */
      DISC_DEBUG("rename %s", f_all);
      renameat(fd, f_all, fd, f_all0);
      close(fd);
      return ret;
   }

   r = fstatat(fd, f_all, &st, 0);
   close(fd);

   if ((r == -1) || !S_ISREG(st.st_mode))
   {
      ret = CMSRET_OPEN_FILE_ERROR;
      return ret;
   }

   if ((fp_all = fopen(f_all, "r")) == NULL)
   {
      DISC_ERROR("Could not open %s", f_all);
      ret = CMSRET_OPEN_FILE_ERROR;
      return ret;
   }

   cmsUtl_strncpy(one.iface, ifName, sizeof(one.iface));

   while ((ret == CMSRET_SUCCESS) && (3 == fscanf(fp_all, "%39s lladdr %17s %10s", one.addr, one.host, one.state)))
   {
      UINT8 macNum[MAC_ADDR_LEN];
      UBOOL8 isDelete = FALSE;

      DISC_DEBUG("ONE with host<%s> addr<%s> iface<%s>", one.host, one.addr, one.iface);
      cmsUtl_macStrToNum(one.host, macNum);

      if (act == ACTION_LAUNCH)
      {
         if (isRerun)
         {
            isDelete = TRUE;
         }
         else
         {
            UBOOL8 timeo;

            /*
             * Evaluate local cache to see if host is already there:
             * - If true, check and update host timestamp according to TIMEOUT_BETWEEN_TWO_HOST6_DISC.
             * - If false, add cache for host with setting up per host timestamp.
             */
            r = hash_table_add(&host6_disc_table, macNum, sizeof(macNum), (char*)&timeo);
            DISC_NOTICE("ADD hash entry<%s>, timeo=%d", one.addr, timeo);

            if (r == 0)
            {
               DISC_NOTICE("# of hash entries<%d>", hash_entry_count(&host6_disc_table));
               send_one_info(FALSE, &one);
            }
            else
            {
               char f_each[BUFLEN_64];
               FILE *fp_each;

               DISC_NOTICE("hash entry<%s> likely existed, r=%d", one.addr, r);

               /* do nothing except time out */
               if (!timeo)
               {
                  continue;
               }

               snprintf(f_each, sizeof(f_each), PER_CHECK_FILE "_%s_%s", one.addr, ifName);
               snprintf(cmd, sizeof(cmd), "ndisc6 -r %d -qw %d %s %s > %s", NDISC6_ATTEMPTS, NDISC6_WIAT_MSECS, one.addr, ifName, f_each);
               rut_doSystemAction("processHost6Disc", cmd);

               if ((fp_each = fopen(f_each, "r")) == NULL)
               {
                  DISC_ERROR("Could not open %s", f_each);
                  ret = CMSRET_OPEN_FILE_ERROR;
                  continue;
               }

               if ((fseek(fp_each, 0, SEEK_END) == 0) && (ftell(fp_each) == 0))
               {
                  isDelete = TRUE;
               }

               fclose(fp_each);
               unlink(f_each);
            }
         }
      }
      else if (act == ACTION_RENEW)
      {
         /* re-track newest addresses attached to each host */
         isDelete = TRUE;
      }

      if (isDelete)
      {
         UBOOL8 done = FALSE;

         if (isRerun)
         {
            done = TRUE;
         }
         else
         {
            DISC_NOTICE("DEL hash entry<%s>, act=%d", one.addr, act);
            r = hash_table_remove(&host6_disc_table, macNum);

            if (r == 0)
            {
               DISC_NOTICE("# of hash entries<%d>", hash_entry_count(&host6_disc_table));
               done = TRUE;
            }
            else
            {
               /*
                * FIXME: Data inconsistency may need further review since we expected
                * 1-to-1 mapping between HOST6_ACTIVES_FILE and host6_disc_table.
                */
               DISC_NOTICE("hash entry<%s> not found, r=%d", one.addr, r);
            }
         }

         if (done)
         {
            snprintf(cmd, sizeof(cmd), "ip -6 neigh del %s lladdr %s dev %s 2>/dev/null", one.addr, one.host, ifName);
            rut_doSystemAction("processHost6Disc", cmd);
            send_one_info(TRUE, &one);
         }
      }
   }

   fclose(fp_all);
#ifdef DPRINTF
   DISC_DEBUG("cmd<%s>", buf);
   rut_doSystemAction("processHost6Disc", buf);
   DISC_DEBUG("cmd<cat %s>", f_all);
   snprintf(cmd, sizeof(cmd), "cat %s 2>/dev/null", f_all);
   rut_doSystemAction("processHost6Disc", cmd);
#endif

   if ((act == ACTION_LAUNCH) && (ret == CMSRET_SUCCESS))
   {
      /* take same action as for ACTION_RENEW */
      if (isRerun)
      {
         DISC_DEBUG("delete %s", f_all);
         unlink(f_all);
      }
   }
   else if (act == ACTION_RENEW)
   {
      /* in response to radvd restarting */
      DISC_DEBUG("delete %s", f_all);
      unlink(f_all);
   }

   return ret;
}

CmsRet processHost6Disc(const action_t act)
{
   char ifName[CMS_IFNAME_LENGTH]={0};
   InstanceIdStack iidStack = EMPTY_INSTANCE_ID_STACK;
   Dev2RouterAdvertisementInterfaceSettingObject *raIntfObj = NULL;
   Dev2IpInterfaceObject *ipIntfObj = NULL;
   MdmPathDescriptor pathDesc;
   char subnetCidr6[CMS_IPADDR_LENGTH]={0};
   CmsRet ret;

   cmsLog_notice("Entered:");

   // cmsLck_acquireAllZoneLocksWithBackoff works on both BDK and CMS, so
   // no need to use ifdefs to call different locking functions.
   // rastatus6 is probably going to contend with ssk for the MDM locks.
   // ssk also uses cmsLck_acquireAllZoneLocksWithBackoff when it does
   // WAN and InterfaceStack operations, so if both apps use this same locking
   // API, that is good because they will both back off if there is contention.
   if ((ret = cmsLck_acquireAllZoneLocksWithBackoff(0, SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
   {
      DISC_ERROR("failed to get all zone locks, ret=%d", ret);
      cmsLck_dumpInfo();
      return ret;
   }

   if (!rutWan_findFirstIpvxRoutedAndConnected_dev2(CMS_AF_SELECT_IPV6, ifName))
   {
      DISC_DEBUG("No IPv6 wan connection available, give up discovering");
      if (act == ACTION_LAUNCH)
      {
         cmsLck_releaseAllZoneLocks();
         cmsLog_debug("no IPv6 wan connection avail, unlock and return");
         return CMSRET_SUCCESS;
      }
   }

   //For each IPv6 enabled LAN interface, execute the related functions.
   //For now we define the IPv6 enabled LAN interfaces are bridge interfaces
   //which have radvd enabled. 
   while (cmsObj_getNext(MDMOID_DEV2_ROUTER_ADVERTISEMENT_INTERFACE_SETTING,
                   &iidStack, (void **) &raIntfObj) == CMSRET_SUCCESS)
   {
      if (raIntfObj->interface == NULL)
      {
         cmsObj_free((void **) &raIntfObj);
         continue;
      }

      INIT_PATH_DESCRIPTOR(&pathDesc);
      ret = cmsMdm_fullPathToPathDescriptor(raIntfObj->interface, &pathDesc);
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("cmsMdm_fullPathToPathDescriptor failed for %s, ret=%d",
                       raIntfObj->interface, ret);
         cmsObj_free((void **) &raIntfObj);
         continue;
      }

      ret = cmsObj_get(pathDesc.oid, &(pathDesc.iidStack), 0, (void **) &ipIntfObj); 
      if (ret != CMSRET_SUCCESS)
      {
         cmsLog_error("Failed to get the IpInterfaceObject, ret=%d", ret);
         cmsObj_free((void **) &raIntfObj);
         continue;
      }

      if (qdmIpIntf_getIpv6DelegatedPrefixByNameLocked_dev2(ipIntfObj->name, subnetCidr6))
      {
         char *saveptr = NULL;
         char *token = strtok_r(subnetCidr6, "/", &saveptr);

         if (token != NULL)
         {
            cmsUtl_strlcpy(subnetCidr6, token, sizeof(subnetCidr6));
         }
      }
      else
      {
         memset(subnetCidr6, 0x00, sizeof(subnetCidr6));
      }

      cmsUtl_strlcpy(ifName, ipIntfObj->name, sizeof(ifName));
      cmsObj_free((void **) &ipIntfObj);
      cmsObj_free((void **) &raIntfObj);

      // Technically, we should not release the lock here because ifName and
      // subnetCidr6 might get changed by some other app.  But in practice, it
      // probably does not matter, and by releasing the locks, we don't have to
      // worry about how long processHost6Disc_perInterface() takes.
      cmsLck_releaseAllZoneLocks();
      processHost6Disc_perInterface(act, ifName, (char *)&subnetCidr6);
      if ((ret = cmsLck_acquireAllZoneLocksWithBackoff(0, SSK_LOCK_TIMEOUT)) != CMSRET_SUCCESS)
      {
         DISC_ERROR("failed to get all zone locks, ret=%d", ret);
         cmsLck_dumpInfo();
         return ret;
      }
   }

   cmsLck_releaseAllZoneLocks();

   return CMSRET_SUCCESS;
}

#endif

void sigterm_handler(int sig)
{
   (void)sig; /* unused parameter */
   sigterm_received = 1;
}

SINT32 main(SINT32 argc __attribute__((unused)), char *argv[] __attribute__((unused)))
{
   CmsRet ret;
   SINT32 n;
   fd_set readFds;
   RAStatus6MsgBody raStatus6MsgBody;
   int maxFd;
#ifdef DMP_DEVICE2_HOSTS_2
   SINT32 c;
   CmsLogLevel logLevel = DEFAULT_LOG_LEVEL;
   SINT32 shmId=UNINITIALIZED_SHM_ID;
   SINT32 timerFd;
#endif
   sigset_t origset, blockset;
   struct sigaction sa;

   cmsLog_init(EID_RASTATUS6);

#ifdef DMP_DEVICE2_HOSTS_2
   while ((c = getopt(argc, argv, "m:v:")) != -1)
   {
      switch(c)
      {
      case 'm':
         shmId = atoi(optarg);
         break;

      case 'v':
         n = atoi(optarg);
         if (n == 0)
         {
             logLevel = LOG_LEVEL_ERR;
         }
         else if (n == 1)
         {
             logLevel = LOG_LEVEL_NOTICE;
         }
         else
         {
             logLevel = LOG_LEVEL_DEBUG;
         }
         cmsLog_setLevel(logLevel);
         break;

      default:
         cmsLog_error("Unsupported cmd line opt %d", c);
         break;
      }
   }
#endif

   if ((ret = cmsMsg_init(EID_RASTATUS6, &msgHandle)) != CMSRET_SUCCESS)
   {
      cmsLog_error("msg initialization failed, ret=%d", ret);
      return -1;
   }

#ifdef DMP_DEVICE2_HOSTS_2
#ifdef BRCM_BDK_BUILD
   {
      MdmInitConfig mdmConfig;
      memset(&mdmConfig, 0, sizeof(MdmInitConfig));
      mdmConfig.eid = EID_RASTATUS6;
      mdmConfig.shmAttachAddr = (void *) MDM_SHM_ATTACH_ADDR_SYSMGMT;
      printf("rastatus6[%d] attaching to shmId=%d addr=%p", getpid(), shmId, mdmConfig.shmAttachAddr);
      ret = cmsMdm_initWithConfig(&mdmConfig, msgHandle, &shmId);
    }
#else
   // CMS Classic MDM init
   ret = cmsMdm_init(EID_RASTATUS6, msgHandle, &shmId);
#endif
   if (ret != CMSRET_SUCCESS)
   {
      DISC_ERROR("cmsMdm_init failed, ret=%d", ret);
      cmsMsg_cleanup(&msgHandle);
      return -1;
   }
#endif  /* DMP_DEVICE2_HOSTS_2 */

   raMonitorFd = CMS_INVALID_FD;

   if ((initRAMonitorFd() != CMSRET_SUCCESS) || (raMonitorFd == CMS_INVALID_FD))
   {
      cmsLog_error("initRAMonitorFd failed");
      cleanupRAMonitorFd();
#ifdef DMP_DEVICE2_HOSTS_2
      cmsMdm_cleanup();
      cmsMsg_cleanup(&msgHandle);
#endif
      return -1;
   }

#ifdef DMP_DEVICE2_HOSTS_2
   host6DiscFd = CMS_INVALID_FD;

   if ((cmsMsg_getEventHandle(msgHandle, &host6DiscFd) != CMSRET_SUCCESS) || (host6DiscFd == CMS_INVALID_FD))
   {
      DISC_ERROR("cmsMsg_getEventHandle failed");
      cleanupHost6DiscFd();
      cleanupRAMonitorFd();
      cmsMdm_cleanup();
      cmsMsg_cleanup(&msgHandle);
      return -1;
   }

   timerFd = initTimerFd(PERIODIC_HOST6_CHECK_INTERVAL);
   if (timerFd == -1)
   {
      DISC_ERROR("Failed to create timer fd!");
      cleanupHost6DiscFd();
      cleanupRAMonitorFd();
      cmsMdm_cleanup();
      cmsMsg_cleanup(&msgHandle);
      return -1;
   }

   if (hash_table_init(&host6_disc_table, HOST6_DISC_TABLE_SIZE, lladdr_hash, lladdr_match) != 0)
   {
      cleanupHost6DiscFd();
      cleanupRAMonitorFd();
      cmsMdm_cleanup();
      cmsMsg_cleanup(&msgHandle);
      return -1;
   }
#endif

   signal(SIGHUP, SIG_IGN);
   signal(SIGPIPE, SIG_IGN);
   signal(SIGINT, SIG_IGN);

   /* Establish signal handler for SIGTERM */
   sa.sa_handler = sigterm_handler;
   sa.sa_flags = 0;
   sigemptyset(&sa.sa_mask);
   if (0 != sigaction(SIGTERM, &sa, NULL))
   {
       cmsLog_error("Failed to setup handler for SIGTERM");
       return -1;
   }

   /* Block SIGTERM */
   sigemptyset(&blockset);
   sigaddset(&blockset, SIGTERM);
   if (sigprocmask(SIG_BLOCK, &blockset, &origset) < 0)
   {
       cmsLog_error("sigprocmask error!");
       return -1;
   }

   while (!sigterm_received)
   {
      FD_ZERO(&readFds);

      FD_SET(raMonitorFd, &readFds);
      maxFd = raMonitorFd;
#ifdef DMP_DEVICE2_HOSTS_2
      FD_SET(host6DiscFd, &readFds);
      maxFd = (host6DiscFd > maxFd) ? host6DiscFd : maxFd;

      FD_SET(timerFd, &readFds);
      maxFd = (timerFd > maxFd) ? timerFd : maxFd;
#endif
      /* We need to use pselect to avoid race condition of signal handling. */
      n = pselect(maxFd+1, &readFds, NULL, NULL, NULL, &origset);

      if (bcmUtl_isShutdownInProgress())
      {
         // Stop processing if shutdown, prevent extra error messages.
         cmsLog_notice("shutdown_in_progress detected, exit");
         break;
      }

      if (n < 0 && errno != EINTR && errno != ENOENT)
      {
          // in BDK, ENOENT may occur while rebooting from WebUI firmware upgrade.
          // Don't do anything for ENOENT because filesystem is certainly unmounted.
          cmsLog_error("error on pselect, errno=%d", errno);
          break;
      }
      else if (sigterm_received)
      {
          cmsLog_notice("sigterm received!");
          break;
      }
      else if (n == 0)
      {
          continue;
      }

      if (FD_ISSET(raMonitorFd, &readFds))
      {
         memset(&raStatus6MsgBody, 0, sizeof(RAStatus6MsgBody));
         ret = processRAMonitor(&raStatus6MsgBody);

         if (ret == CMSRET_SUCCESS)
         {
            /* 
             * - Send message to advertise RA info 
             * - TODO: Timeout according to router lifetime for each ifName?
             */
            sendRAInfoEventMessage(&raStatus6MsgBody);
//            tv. = raStatus6MsgBody.router_lifetime;
         }
         else
         {
            cmsLog_notice("processRAMonitor error!");
         }
      }

#ifdef DMP_DEVICE2_HOSTS_2
      if (FD_ISSET(host6DiscFd, &readFds))
      {
         CmsMsgHeader *msg = NULL;

         ret = cmsMsg_receive(msgHandle, &msg);
         if (ret == CMSRET_SUCCESS)
         {
            switch (msg->type)
            {
               case CMS_MSG_RASTATUS6_HOST6_RENEW:
                  ret = processHost6Disc(ACTION_RENEW);
                  if (ret != CMSRET_SUCCESS)
                  {
                     DISC_NOTICE("processHost6Disc error!");
                  }
                  break;

               default:
                  DISC_NOTICE("unrecognized msg, type=0x%x dataLength=%d",
                              msg->type, msg->dataLength);
                  break;
            }
            CMSMEM_FREE_BUF_AND_NULL_PTR(msg);
         }
      }

      if (FD_ISSET(timerFd, &readFds))
      {
          uint64_t expire_count;
          int s = 0;

          s = read(timerFd, &expire_count, sizeof(uint64_t));
          if (s != sizeof(uint64_t))
          {
              continue;
          }

          ret = processHost6Disc(ACTION_LAUNCH);

          if (ret != CMSRET_SUCCESS)
          {
             DISC_NOTICE("processHost6Disc error!");
          }
      }
#endif
   }

#ifdef DMP_DEVICE2_HOSTS_2
#ifdef DPRINTF
   /* This section should only be enabled in debug mode.
    * If a process tries to terminate rastatus6 by calling RCL handler,
    * processHost6Disc would try to grab cms lock which is still held by the sending process.
    * This will result in a temporary dead lock.
    */
   ret = processHost6Disc(ACTION_HALT);

   if (ret != CMSRET_SUCCESS)
   {
      DISC_NOTICE("processHost6Disc error!");
   }
#endif

   hash_table_cleanup(&host6_disc_table);
   cleanupTimerFd(timerFd);
   cleanupHost6DiscFd();
   cleanupRAMonitorFd();
   cmsMdm_cleanup();
#else
   cleanupRAMonitorFd();
#endif
   cmsMsg_cleanup(&msgHandle);
   exit(0);
}
