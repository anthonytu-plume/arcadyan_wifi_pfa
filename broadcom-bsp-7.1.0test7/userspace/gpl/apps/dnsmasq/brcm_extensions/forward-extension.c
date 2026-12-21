/*
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
 */


/*
 * forward-extension.c - the forward extensions.
 * To support some customized features, e.g. routing local DNS queries per app/process name.
 *
 * This part is ported from gpl software dproxy-nexgen.
 *
 */


#include "dnsmasq.h"

#ifdef BRCM_CMS_BDK_BUILD
/*
 * Now, only enable this feature in CMS/BDK builds.
 * If also need to enable it in non-CMS/BDK builds, may need to implement some 
 * APIs() by self, e.g. API prctl_getPidByName(), and replace cmsUtl_strncpy, cmsLog_xyz
 * with safe_strncpy, my_syslog.
 */

#include "prctl.h"
#include "cms_util.h"


#define debug cmsLog_debug


/* Brcm app domain format: prefix + process name.
 * For exmaple: "@app:tr69c".
 * Please see the descripton of lookup_process() for use examples.
 */
#define BRCM_APP_DOMAIN_PREFIX    "@app:"


static UBOOL8 IsValidEphemeralPort(int srcPort)
{
   static int portBegin = 0;
   static int portEnd = 0;
   UBOOL8 found = FALSE;
   
   /* For IPv4, ephemeral port range is in /proc/sys/net/ipv4/ip_local_port_range: should be 32768 to 61000
   * and this is also shared by IPv6.
   */

   if (!portBegin)
   {
      char filename[BUFLEN_128];
      FILE *fp;

      cmsUtl_strncpy(filename, "/proc/sys/net/ipv4/ip_local_port_range", sizeof(filename)-1);
      
      if ((fp = fopen(filename, "r")) == NULL)
      {
        cmsLog_error("could not open %s", filename);
        return found;
      }

      if (fscanf(fp, "%d   %d", &portBegin, &portEnd) < 1)
        cmsLog_error("could not get port range %s", filename);
      fclose(fp);
      debug("port range [%d-%d]", portBegin, portEnd);
   }
   
   if (srcPort < portBegin || srcPort > portEnd)
   {
      cmsLog_error("Invalid src port %d. Should be in range[%d-%d]", srcPort, portBegin, portEnd);
   }
   else
   {
      found = TRUE;
   }

   return found;

}

static UBOOL8 isProcessMatchInode(const char *processName, unsigned long long inode)
{
   int pid = 0;
   UBOOL8 found = FALSE;
   struct dirent  *dp;
   struct stat statbuf;
   DIR *dir;   
   char fileName[BUFLEN_512]={0};
   char processFdDir[BUFLEN_128]={0};

   debug("%s", processName);
    
   if ((pid = prctl_getPidByName(processName)) == 0)
   {
      debug("Process %s is not in the system", processName);
      return found;
   }

   snprintf(processFdDir, sizeof(processFdDir), "/proc/%d/fd", pid);
   
   dir = opendir(processFdDir);

   /* Need to go over socket with a symbolic link file descriptor
   * to find the related source port
   */
   while (!found && (dp = readdir(dir)) != NULL) 
   {
      /* Get entry's information. */
      snprintf(fileName, sizeof(fileName),  "%s/%s", processFdDir, dp->d_name);

      /* use stat to get file stat buffer for later processing */
      if (stat(fileName, &statbuf) == -1)
      {
          perror("opendir");
          continue;
      }

      /* Only interested in symbolly link and socket */           
      if (dp->d_type == DT_LNK && S_ISSOCK(statbuf.st_mode))
      {
         if ((unsigned long long)statbuf.st_ino == inode)
         {
            debug("inode match");
            found = TRUE;
         }
      }
   }   

   closedir(dir);       

   debug("Found=%d", found);
   
   return found;
   
}


/* To Find the inode from udp src port in IPV4:
*
* cat /proc/net/udp, the following will be displayed:
* sl    local_address rem_address   st tx_queue rx_queue tr tm->when retrnsmt      uid  timeout   inode ref pointer drops
* 15: 7F000001:E492 7F000001:0035 01 00000000:00000000 00:00000000 00000000     0        0 18143 2 8fa4e5b0 0
*
* Need to find the match with the local_address which is ip:7F00001 (127.0.0.1) and srcPort E492 here and get inode 18143
* from this line.
*/


/* To Find the inode from udp src port in IPV6:
*
* cat /proc/net/udp6, the following will be displayed:
*   sl  local_address                                                 remote_address                                             st  tx_queue  rx_queue   tr  tm->when retrnsmt   uid  timeout inode    ref pointer    drops
* 16: 00000000000000000000000000000001:A310 00000000000000000000000000000001:0035 01 00000000:00000000 00:00000000  00000000 0        0       101264 2   8cf3c050 0
*
* Need to find the match with the local_address which is ip:1 (::1) and srcPort A310 here and get inode 101264
* from this line.
*/
static unsigned long long getInodeFromSrcPort(int srcPort, UBOOL8 isIpv4)
{
   char filename[BUFLEN_128];
   UBOOL8 found = FALSE;
   FILE *fp = NULL;
   unsigned long long inode = 0;
   char line[BUFLEN_256];
   char scanfFormat[BUFLEN_128];
   SINT32 loopbackAddr = 0;
   UBOOL8 isSkippedFirstLine = FALSE;
   
   if (isIpv4)
   {
      snprintf(filename, sizeof(filename), "/proc/net/udp");
      cmsUtl_strncpy(scanfFormat, "%d: %08X:%04X %08X:%04X %02X %08X:%08X %02X:%08X %08X %05X %08X %llu", sizeof(scanfFormat)-1);
      loopbackAddr = htonl(INADDR_LOOPBACK);
   }
   else
   {
      snprintf(filename, sizeof(filename), "/proc/net/udp6");
      cmsUtl_strncpy(scanfFormat, "%d: %32d:%04X %32d:%04X %02X %08X:%08X %02X:%08X %08X %05X %08X %llu", sizeof(scanfFormat)-1);
#if __BYTE_ORDER == __LITTLE_ENDIAN
      loopbackAddr = 0xf4240;
#else
      loopbackAddr = 1;
#endif
   }

  debug("open file %s to find src port %X, loopback=%x", filename, srcPort, loopbackAddr);

   
   if ((fp = fopen(filename, "r")) == NULL)
   {
      cmsLog_error("could not open %s", filename);
      return found;
   }

   while (!found && (fgets(line,sizeof(line), fp) != NULL))
   {
      if (isSkippedFirstLine) // skip the first line as it is title.
      {
         int sl, udp_ip, udp_srcport, rem_addr1, rem_addr2, st, txq, rxq, tr, tm, retrn, uid, timeout;
   
         sscanf(line, scanfFormat, &sl, &udp_ip, &udp_srcport, &rem_addr1, &rem_addr2, &st, &txq, &rxq, &tr, &tm, &retrn, &uid, &timeout, &inode);
         if (udp_ip == loopbackAddr && udp_srcport == srcPort)
         {
            found = TRUE;
            debug("FOUND in line=%s", line);         
         }
      }
      else
      {
         isSkippedFirstLine = TRUE;
      }
   }

   fclose(fp);
   
   debug("Found =%d, inode=%llu", found, inode);

   if (found ) 
       return inode;
   else 
       return 0; 
   
}                


/* Check if the query domain is ended with a local domain.
* For example: example.com.Home
*
* dnsmasq.conf:
* local=/Home/
*/
static UBOOL8 is_local_domain(char *qdomain)
{
   struct server *server;

   if (!qdomain)
      return FALSE;

   for (server = daemon->local_domains; server; server = server->next)
   {
      if (hostname_issubdomain(server->domain, qdomain))
         return TRUE;
   }

   return FALSE;
}


/* We're looking for the server whose domain exact matches 
 * the process of the local query (loopback from 127.0.0.1 or  ::1).
 * This lookup takes precedence over lookup_domain() and filter_servers(),
 * i.e. the forward_query() should bypass them if this lookup returns found.
 *
 * Return 0: nothing found, 1: found.
 *
 * The dnsmasq.conf configuration examples:
 *
 * server=/@app:tr69c/1.1.1.1
 * server=/@app:tr69c/1.0.0.1
 * server=/@app:tr69c/2606:4700:4700::1111
 * server=/@app:tr69c_2/8.8.8.8
 * server=/@app:tr69c_2/2001:4860:4860::8888
 * server=/@app:iperf3/8.8.8.8
 */
int lookup_process(union mysockaddr *srcAddr, char *domain, int flags, int *lowout, int *highout)
{
#define is4sFound (cnt4s != 0)
#define is6sFound (cnt6s != 0)

   u64 inode = 0;
   int srcPort = 0;
   char *srcProcessName = NULL; /* the source query's process name if have */
   UBOOL8 isIpv4 = TRUE;
   int isFound = 0;
   int idx4sLow = 0, idx6sLow = 0;
   int cnt4s = 0, cnt6s = 0;
   int i;

   /* may be no configured servers or paramters invalid */
   if ((daemon->serverarraysz == 0) || !srcAddr || !domain || (strlen(domain) == 0))
      return 0;

   if (srcAddr->sa.sa_family == AF_INET)
   {
      if (srcAddr->in.sin_addr.s_addr != htonl(INADDR_LOOPBACK))
         return 0; /* no need to lookup for non-loopback queries */
   
      srcPort = ntohs(srcAddr->in.sin_port);
      isIpv4 = TRUE;
   }
   else /* AF_INET6 */
   {
      if (!IN6_IS_ADDR_LOOPBACK(&srcAddr->in6.sin6_addr))
         return 0; /* no need to lookup for non-loopback queries */
   
      srcPort = ntohs(srcAddr->in6.sin6_port);
      isIpv4 = FALSE;
   }

   /* If the query domain is local, no need to forward to upstream servers, 
   * so skip this lookup and go back to standard lookup.
   */
   if (is_local_domain(domain))
   {
      cmsLog_debug("Skip! The query domain is local, domain: %s", domain);
      return 0;
   }

   if (!IsValidEphemeralPort(srcPort))
   {
      cmsLog_error("Invalid source port %d", srcPort);
      return 0;
   }

   /* Try to find the inode from udp source port */
   if ((inode = getInodeFromSrcPort(srcPort, isIpv4)) == 0)
   {
      cmsLog_notice("Cannot find the indoe for this srcPort=%d", srcPort);
      return 0;
   }

   for (i = 0; i < daemon->serverarraysz; i++)
   {
      struct server *server = daemon->serverarray[i];
      char *processName = NULL;

      if ((server->domain_len != 0) && 
         ((processName = strstr(server->domain, BRCM_APP_DOMAIN_PREFIX)) != NULL))
      {
         processName += strlen(BRCM_APP_DOMAIN_PREFIX);
         if ((srcProcessName && !cmsUtl_strcmp(srcProcessName, processName))
            || (!srcProcessName && isProcessMatchInode(processName, inode)))
         {
            /* match: the source query matches the process name in the domain */

            if (!srcProcessName)
            {
               /* Once indentify source ProcessName via inode, we can save it and compare to it instead of inode
               * in the next loop to get a good performance.
               */
               srcProcessName = processName;
            }

            if (server->addr.sa.sa_family == AF_INET)
            {
               if (!is4sFound)
               {
                  idx4sLow = i;
               }
               cnt4s++;
            }
            else if (server->addr.sa.sa_family == AF_INET6)
            {
               if (!is6sFound)
               {
                  idx6sLow = i;
               }
               cnt6s++;
            }
         }
         else if (is4sFound || is6sFound)
         {
            /* match -> mismatch. 
            * Because the domain is strictly ordered in daemon->serverarray[], we can break once a match becomes a mismatch.
            * About the strict order, please see build_server_array(): qsort.
            */
            break;
         }
      }
   }

   if (flags & F_IPV4)
   {
      /*
      * A query: If IPv4 DNS server exists, return the IPv4 DNS 
      * server address. Otherwise, return the IPv6 DNS server 
      * address if available.
      */
      if (is4sFound)
      {
         isFound = 1;
         *lowout = idx4sLow;
         *highout = idx4sLow + cnt4s;
      }
      else if (is6sFound)
      {
         isFound = 1;
         *lowout = idx6sLow;
         *highout = idx6sLow + cnt6s;
      }
   }
   else if (flags & F_IPV6)
   {
      /*
      * AAAA query: If IPv6 DNS server exists, return the IPv6 DNS
      * server address. Otherwise, return the IPv4 DNS server 
      * address if available.
      */
      if (is6sFound)
      {
         isFound = 1;
         *lowout = idx6sLow;
         *highout = idx6sLow + cnt6s;
      }
      else if (is4sFound)
      {
         isFound = 1;
         *lowout = idx4sLow;
         *highout = idx4sLow + cnt4s;
      }
   }

   return isFound;
}

#else // Not BRCM_CMS_BDK_BUILD
int lookup_process(union mysockaddr *srcAddr, char *domain, int flags, int *lowout, int *highout)
{
   (void)(srcAddr); /* unused */
   (void)(flags);
   (void)(lowout);
   (void)(highout);

   return 0;
}
#endif // BRCM_CMS_BDK_BUILD

