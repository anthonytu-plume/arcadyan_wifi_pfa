/*
<:copyright-BRCM:2022:proprietary:standard

   Copyright (c) 2022 Broadcom
   All Rights Reserved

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
NOTES:
 (1a) Here is an example where the host client listens for multicast UDP pkts on the WAN interface with IP 192.168.2.50.
      Following iptables rule must be provisioned on the CPE to allow multicast packets from IPoE WAN service to be delivered to Host.
         #iptables -t filter -I INPUT 1 -i eth0.1 -d 224.0.0.0/4 -j ACCEPT
      Following ip6tables rule must be provisioned on the CPE to allow multicast packets for group ff1e::1 from IPoE
      V6 WAN service to be delivered to Host.
         #ip6tables -t filter -I INPUT 1 -i eth0.1 -d ff1e::1/128 -j ACCEPT 
 
      ****** IGMP v4 Example *****
      # hmc -v 4 -g 225.0.0.1 -i 192.168.2.50 -n 10 -t 30 &
      #
      Group:          225.0.0.1
      Version:        4
      Interface addr: 192.168.2.50
      Print every 10 pkts
      Timeout: 30 secs
      WAN interface(s) read from mcpd.conf:
         ifname/ifidx: eth0.1/25
      Starting timer for 30 secs... parent pid 6861 child pid 6862
      Receiving pkts version 4...
      Proto 0x11 Dst 225.0.0.1 Src 192.168.3.51 Udp dstport 5000 srcport 5000
       10 20 30 40 50 60 70 80 90 100
       110 120 130 140 150 160 170 180 190 200
       210 220 230 240 250 260 270 280 290 300
      timecount 30 timeout 30
      WAN interface(s) read from mcpd.conf:
         ifname/ifidx: eth0.1/25
      terminating child process pid 6862...

      ****** MLD v6 Example *****
      # hmc -v 6 -g ff1e::1 -i 2002::1 -n 10 -t 30 &
      #
      Group:          ff1e::1
      Version:        6
      Interface addr: 2002::1
      Print every 10 pkts
      Timeout: 30 secs
      WAN interface(s) read from mcpd.conf:
         ifname/ifidx: eth0.1/24
      Starting timer for 30 secs... parent pid 5675 child pid 5676
      Receiving pkts version 6...
      Udp dstport 1024 srcport 1024
       10 20 30 40 50 60 70 80 90 100
       110 120 130 140 150 160 170 180 190 200
       210 220 230 240 250 260 270 280 290 300
      timecount 30 timeout 30
      WAN interface(s) read from mcpd.conf:
         ifname/ifidx: eth0.1/24
      terminating child process pid 5676... 
 
 (1b) Multicast group membership on the interface can be viewed using the "ip maddress" command.
 (1c) To view the host client table, use the "cat /proc/net/igmp_snooping" or the
      "cat /proc/net/mld_snooping" command
 (1d) To view the host client status in fcache check the flags field in
      "cat /proc/fcache/misc/mcast_group_info" command. Bit position 2(0x2) would indicate the presence
      of a host client. Note that a group entry would exist only if there is a non-host client
      present for that group (for eg: LAN/WLAN client)
 (1e) The tool automatically sends a leave and terminates after the timeout.
*/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <asm/types.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <net/ethernet.h>
#include <netinet/in.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <arpa/inet.h>
#include <netinet/ip.h>
#include <netinet/udp.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <netinet/ip6.h>
#include "bcm_mcast_api.h"

int sd;
struct ip_mreqn mreq;
struct ipv6_mreq mreq6;
struct in_addr grp;
struct in6_addr grp6;
int gversion = -1;
static int *gpktcnt=NULL;

#define MCPD_CONFIG_FILE  "/var/mcpd.conf"

int hmc_ifname_to_index(unsigned int *ifindex, const char *ifname )
{
    struct ifreq ifr;

    if (NULL == ifname)
        return -1;

    memset(&ifr, 0, sizeof(struct ifreq));
    strncpy(ifr.ifr_name, ifname, IFNAMSIZ-1);
    ifr.ifr_name[IFNAMSIZ-1] = '\0';
    if (ioctl(sd, SIOCGIFINDEX, &ifr) < 0)
    {
        return -1;
    }

    *ifindex = ifr.ifr_ifindex;
    return 0;
}

int hmc_mcpd_config_read(t_BCM_MCAST_WAN_INFO_ARRAY *waninfo, int isigmp)
{
    FILE *fp = NULL;
    char buffer[1024], *token, *line;
    char *ptr1 = NULL;
    char *ptr2 = NULL;
    int i = 0;
    int rc;
    struct stat statbuf;
    char *config_file = MCPD_CONFIG_FILE;
    unsigned int ifidx;
    t_BCM_MCAST_WAN_INFO *wan_info_entry = (t_BCM_MCAST_WAN_INFO *)waninfo;
    int max_ifs = sizeof(t_BCM_MCAST_WAN_INFO_ARRAY)/sizeof(t_BCM_MCAST_WAN_INFO);

    /* coverity[fs_check_call] */
    rc = stat(config_file, &statbuf);
    if (rc == 0 && statbuf.st_size == 0)
    {
       return 0;
    }
    
    /* coverity[toctou] */
    fp = fopen(config_file, "r");
    if (fp == NULL)
    {
       printf("MCPD can't open file mcpd.conf error = %d\n", errno);
       return -1;
    }

    if (flock(fileno(fp), LOCK_EX )) 
    {
       printf("MCPD can't get file lock for mcpd.conf error = %d\n", errno);
       fclose(fp);
       return -1;
    }

    while(fgets(buffer, sizeof(buffer), fp))
    {
        if(strchr(buffer, '\n'))
            *(strchr(buffer, '\n')) = '\0';

        if(strchr(buffer, '#'))
            *(strchr(buffer, '#')) = '\0';

        token = buffer + strspn(buffer, " \t");
        if (*token == '\0') continue;

        line = token + strcspn(token, " \t=");
        if (*line == '\0') continue;

        *line = '\0';
        line++;

        line = line + strspn(line, " \t=");
        if (*line == '\0') continue;

        if(isigmp && strcasecmp(token, "igmp-mcast-interfaces") == 0)
        {
            i = 0;
            ptr1 = strtok_r(line, " ", &ptr2);
            while((ptr1) && (i < max_ifs))
            {
                if (hmc_ifname_to_index(&ifidx, ptr1) == 0)
                {
                    wan_info_entry[i].ifi = ifidx;
                    wan_info_entry[i].mcast_vlan = BCM_MCAST_INVALID_VID;

                    /* Routed/Bridged does not matter for host clients
                       Just set if_ops to 1 */
                    wan_info_entry[i].if_ops = 1;
                    if (i == 0)
                    {
                        printf("WAN interface(s) read from mcpd.conf: \n");
                    }
                    printf("   ifname/ifidx: %s/%d\n", ptr1, ifidx);
                }
                else
                {
                    printf("%s ifname to index conversion error for %s\n", __func__, ptr1);
                }
                i++;
                ptr1 = strtok_r(NULL, " ", &ptr2);
                if(!ptr1) break;
            }
        }
        else if(!isigmp && strcasecmp(token, "mld-mcast-interfaces") == 0)
        {
            i = 0;
            ptr1 = strtok_r(line, " ", &ptr2);
            while((ptr1) && (i < max_ifs))
            {
                if (hmc_ifname_to_index(&ifidx, ptr1) == 0)
                {
                    wan_info_entry[i].ifi = ifidx;
                    wan_info_entry[i].mcast_vlan = BCM_MCAST_INVALID_VID;

                    /* Routed/Bridged does not matter for host clients
                       Just set if_ops to 1 */
                    wan_info_entry[i].if_ops = 1;
                    if (i == 0)
                    {
                        printf("WAN interface(s) read from mcpd.conf: \n");
                    }
                    printf("   ifname/ifidx: %s/%d\n", ptr1, ifidx);                }
                else
                {
                    printf("%s ifname to index conversion error for %s\n", __func__, ptr1);
                }
                i++;
                ptr1 = strtok_r(NULL, " ", &ptr2);
                if(!ptr1) break;
            }
        }
    }
    fclose(fp);

    return 0;
}

void hmc_sendnlmsg(struct in_addr *grp_p, int isAdd)
{
    int nl_sock;
    int ret;
    t_BCM_MCAST_WAN_INFO_ARRAY waninfo = {0};

    hmc_mcpd_config_read(&waninfo, 1/*igmp*/);

    ret = bcm_mcast_api_socket_create(&nl_sock, 0);
    if ( ret < 0 )
    {
        printf("%s netlink socket creation failure\n", __func__);
        return;
    }

    ret = bcm_mcast_api_update_igmp_host_client(nl_sock, 
                                                grp_p, 
                                                NULL, 
                                                isAdd, 
                                                &waninfo);
    if ( ret < 0 )
    {
        printf("%s netlink send msg failed\n", __func__);
        close(nl_sock);
        return;
    }
    close(nl_sock);
    return;
}

void hmc_sendnlmsg6(struct in6_addr *grp_p, int isAdd)
{
    int nl_sock;
    int ret;
    t_BCM_MCAST_WAN_INFO_ARRAY waninfo = {0};

    hmc_mcpd_config_read(&waninfo, 0/*mld*/);

    ret = bcm_mcast_api_socket_create(&nl_sock, 0);
    if ( ret < 0 )
    {
        printf("%s netlink socket creation failure\n", __func__);
        return;
    }

    ret = bcm_mcast_api_update_mld_host_client(nl_sock, 
                                               grp_p, 
                                               NULL, 
                                               isAdd, 
                                               &waninfo);
    if ( ret < 0 )
    {
        printf("%s netlink send msg failed\n", __func__);
        close(nl_sock);
        return;
    }
    close(nl_sock);
    return;
}

void usage()
{
    printf("Usage: hmc -v [ip version] -g [group addr] -i [interface addr] -n [print every n pkts] -t [run for t secs]\n");
}

void hmc_drop_membership(void)
{
    if (gversion == 4)
    {
        /* Send drop membership message to multicast driver
           to update hostclient table */
        hmc_sendnlmsg(&grp, 0);

        if(setsockopt(sd, IPPROTO_IP, IP_DROP_MEMBERSHIP,
                      (void*)&mreq, sizeof(mreq)) < 0)
        {
            printf("IP_DROP_MEMBERSHIP fails\n");
        }
    }
    else
    {
        /* Send drop membership message to multicast driver
           to update hostclient table */
        hmc_sendnlmsg6(&grp6, 0);

        if(setsockopt(sd, IPPROTO_IPV6, IPV6_DROP_MEMBERSHIP,
                      (void*)&mreq6, sizeof(mreq6)) < 0)
        {
            printf("IPV6_DROP_MEMBERSHIP fails\n");
        }
    }
}

void hmc_signal(int sig __attribute__((unused)))
{
    hmc_drop_membership();
    close(sd);
    printf("hostclient terminated\n");
}

void hmc_dumppkt(char *buf)
{
    int i = 0;

    for (i = 0; i < 64; i++)
    {
        printf(" %x", buf[i]);
        if (i%16 == 0)
        {
            printf("\n");
        }
    }
}

#define _HMC_PATH_PROCNET_IFINET6  "/proc/net/if_inet6"
int hmc_get_ipv6_addr_by_ifidx(unsigned int *if_index, struct in6_addr *saddr6)
{
    FILE *f;
    char addr6p[8][5];
    char addr6[40], devname[20];
    struct in6_addr procaddr6;
    int if_idx, scope, plen, dad_status;
    int status = -1;

    f = fopen(_HMC_PATH_PROCNET_IFINET6, "r");
    if (f != NULL)
    {
        while(fscanf(f, "%4s%4s%4s%4s%4s%4s%4s%4s %x %x %x %x %19s\n",
                      addr6p[0], addr6p[1], addr6p[2], addr6p[3], addr6p[4],
                      addr6p[5], addr6p[6], addr6p[7], &if_idx, &plen, &scope,
                      &dad_status, devname) != EOF)
        {
            sprintf(addr6, "%s:%s:%s:%s:%s:%s:%s:%s",
                    addr6p[0], addr6p[1], addr6p[2], addr6p[3],
                    addr6p[4], addr6p[5], addr6p[6], addr6p[7]);

            memset(&procaddr6, 0, sizeof(procaddr6));
            if ( inet_pton(AF_INET6, addr6, &procaddr6) <= 0 )
                printf("Invalid addr6=%s", addr6);

            //printf("%s v6addr %s\n", __func__, addr6);
            if ( (BCM_MCAST_IN6_ARE_ADDR_EQUAL(saddr6, &procaddr6)) )
            {
                *if_index = if_idx;
                status = 0;
                break;
            }
        }
        fclose(f);
    }

    return status;
} /* mcpd_get_ipv6_addr_by_ifidx */

#define IP_ADDR_STR_LEN 40
int main(int argc, char *argv[])
{
    struct in_addr ifaddr;
    struct in6_addr ifaddr6;
    char grpstr[IP_ADDR_STR_LEN] ={0};
    char ifaddrstr[IP_ADDR_STR_LEN]={0};
    int print_thres = 10;
    int opt;
    int       optval = 1;
    socklen_t optlen = sizeof(optval);
    struct sockaddr_in sockAddr;
    struct sockaddr_in6 sock6Addr;
    ssize_t rcvlen;
    char buf[4096];
    int buflen = sizeof(buf);
    int timeout = 60; //seconds
    pid_t pid;
    pid_t parentpid;

    if (argc <= 6)
    {
        usage();
        return -1;
    }

    grp.s_addr = 0;
    ifaddr.s_addr = 0;

    gpktcnt = mmap(NULL, sizeof *gpktcnt, PROT_READ | PROT_WRITE, 
                   MAP_SHARED | MAP_ANONYMOUS, -1, 0);

    signal(SIGUSR1, hmc_signal);
    signal(SIGKILL, hmc_signal);
    signal(SIGABRT, hmc_signal);
    signal(SIGTERM, hmc_signal);
    signal(SIGHUP, hmc_signal);

    while ((opt = getopt(argc, argv, "v:g:i:n:t:")) != -1)
    {
        switch (opt) 
        {
            case 'g': strncpy(grpstr, optarg, sizeof(grpstr)-1);
                      grpstr[sizeof(grpstr)-1] = '\0';
                      if (gversion == 4)
                      {
                          inet_aton(optarg, &grp);
                      }
                      else
                      {
                          inet_pton(AF_INET6, grpstr, &grp6);
                      }
                      break;
            case 'v': gversion = strtoul(optarg, NULL, 10);
                      break;
            case 'i': strncpy(ifaddrstr, optarg, sizeof(ifaddrstr)-1);
                      ifaddrstr[sizeof(ifaddrstr)-1] = '\0';
                      if (gversion == 4)
                      {
                          inet_aton(optarg, &ifaddr);
                      }
                      else
                      {
                          inet_pton(AF_INET6, ifaddrstr, &ifaddr6);
                      }
                      break;
            case 'n': print_thres = strtoul(optarg, NULL, 10);
                      break;
            case 't': timeout = strtoul(optarg, NULL, 10);
                      break;
            default:
                      usage();
                      return -EINVAL;
        }
    }

    if (gversion != 4 && gversion != 6)
    {
        printf("Invalid version\n");
        usage();
        return -EINVAL;
    }

    printf("\n");
    printf("Group:          %s\n", grpstr);
    printf("Version:        %d\n", gversion);
    printf("Interface addr: %s\n", ifaddrstr);
    printf("Print every %d pkts\n", print_thres);
    printf("Timeout: %d secs\n", timeout);
    
    if (gversion == 4)
    {
        if ((sd = socket(AF_INET, SOCK_RAW, IPPROTO_UDP)) < 0)
        {
            printf("socket() error, %s", strerror(errno));
            return -1;
        }

        /* Allow reusing the socket immediately when application is restarted */
        if (setsockopt(sd, SOL_SOCKET, SO_REUSEADDR, &optval, optlen))
        {
            printf("setsockopt error %s", strerror(errno));
            close(sd);
            return -1;
        }

        mreq.imr_ifindex = 0;
        mreq.imr_address.s_addr = ifaddr.s_addr;
        mreq.imr_multiaddr.s_addr = grp.s_addr;
        if(setsockopt(sd, IPPROTO_IP, IP_ADD_MEMBERSHIP,
                      (void*)&mreq, sizeof(mreq)) < 0)
        {
            printf("IP_ADD_MEMBERSHIP fails\n");
            close(sd);
            return -1;
        }

        /* Send add membership message to multicast driver
           to update hostclient table */
        hmc_sendnlmsg(&grp, 1/*Add membership*/);
    }
    else
    {
        if ((sd = socket(AF_INET6, SOCK_RAW, IPPROTO_UDP)) < 0)
        {
            printf("socket() error, %s", strerror(errno));
            return -1;
        }

        /* Allow reusing the socket immediately when application is restarted */
        if (setsockopt(sd, SOL_SOCKET, SO_REUSEADDR, &optval, optlen))
        {
            printf("setsockopt error %s", strerror(errno));
            close(sd);
            return -1;
        }

        mreq6.ipv6mr_interface = 0;
        if (hmc_get_ipv6_addr_by_ifidx(&mreq6.ipv6mr_interface, &ifaddr6) != 0)
        {
            printf("Invalid interface address %s\n", ifaddrstr);
            close(sd);
            return -1;
        }
        memcpy(&mreq6.ipv6mr_multiaddr, &grp6, sizeof(grp6));
        if(setsockopt(sd, IPPROTO_IPV6, IPV6_ADD_MEMBERSHIP,
                      (void*)&mreq6, sizeof(mreq6)) < 0)
        {
            printf("IP6_ADD_MEMBERSHIP fails\n");
            close(sd);
            return -1;
        }

        /* Send add membership message to multicast driver
           to update hostclient table */
        hmc_sendnlmsg6(&grp6, 1/*Add membership*/);
    }

    parentpid = getpid();
    pid = fork();
    
    if (pid < 0)
    {
        printf("fork() error\n");
        close(sd);
        return 0;
    }

    if (pid > 0) /* parent process */
    {
        int timecount = 0;
        int printslice = 0;
        int currpkts = 0;
        int prevpkts = 0;

        signal(SIGUSR1, hmc_signal);
        signal(SIGKILL, hmc_signal);
        signal(SIGABRT, hmc_signal);
        signal(SIGTERM, hmc_signal);
        signal(SIGHUP, hmc_signal);
        signal(SIGCHLD, hmc_signal);

        printslice = print_thres;
        if (print_thres > timeout)
        {
            printslice = print_thres;
        }
        printf("Starting timer for %d secs... parent pid %d child pid %d\n", timeout, parentpid, pid);
        while (1)
        {
            sleep(printslice);
            timecount += printslice;
            currpkts = *gpktcnt - prevpkts;
            prevpkts = *gpktcnt;

            printf("%d sec(s): %d pkts received, rate: %dfps\n", timecount, *gpktcnt, currpkts/printslice);
            if (timecount >= timeout)
            {
                printf("Pkts Total: %d, Avg rate: %dfps\n", *gpktcnt, (*gpktcnt)/timecount);
                hmc_drop_membership();
                munmap(gpktcnt, sizeof *gpktcnt);
                printf("terminating child process pid %d...\n", pid);
                kill(pid, SIGKILL);
                break;
            }
        }
    }
    else /* pid == 0 child process */
    {
        struct ip *pip = (struct ip *)buf;
        struct udphdr *pudp;
        unsigned int sock_len;

        printf("Receiving pkts ip version %d...\n", gversion);
        while (1)
        {
            if (gversion == 4)
            {
                sock_len = sizeof(sockAddr);
                if ((rcvlen = recvfrom(sd, buf, buflen, 0, (struct sockaddr *)&sockAddr, &sock_len)) > 0) 
                {
                    if (pip->ip_dst.s_addr == grp.s_addr &&
                        pip->ip_p == IPPROTO_UDP)
                    {
                        pudp = (struct udphdr *)(buf + (pip->ip_hl*4));
                        if (*gpktcnt == 0)
                        {
                            printf("Proto 0x%x Dst %s ", 
                                   pip->ip_p, inet_ntoa(pip->ip_dst));
                            printf("Src %s Udp dstport %d srcport %d rcv ip pkt len %ld\n", inet_ntoa(pip->ip_src), 
                                   ntohs(pudp->uh_dport), ntohs(pudp->uh_sport), (long)rcvlen);
                        }
                        (*gpktcnt)++;
                    }
                }
            }
            else
            {
                sock_len = sizeof(sock6Addr);
                if ((rcvlen = recvfrom(sd, buf, buflen, 0, (struct sockaddr *)&sock6Addr, &sock_len)) > 0)
                {
                    pudp = (struct udphdr *)buf;
                    if (*gpktcnt == 0)
                    {
                        printf("Udp dstport %d srcport %d rcv udp pkt len %ld\n", ntohs(pudp->uh_dport), ntohs(pudp->uh_sport), (long)rcvlen);
                    }
                    (*gpktcnt)++;
                }
            }
        }
    }

    close(sd);
    return 0;
}
