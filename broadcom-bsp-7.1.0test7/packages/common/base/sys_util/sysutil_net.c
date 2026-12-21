/***********************************************************************
 *
 *  Copyright (c) 2019  Broadcom Ltd
 *  All Rights Reserved
 *
<:label-BRCM:2019:DUAL/GPL:standard

Unless you and Broadcom execute a separate written software license
agreement governing use of this software, this software is licensed
to you under the terms of the GNU General Public License version 2
(the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
with the following added to such license:

   As a special exception, the copyright holders of this software give
   you permission to link this software with independent modules, and
   to copy and distribute the resulting executable under terms of your
   choice, provided that you also meet, for each linked independent
   module, the terms and conditions of the license of that module.
   An independent module is a module which is not derived from this
   software.  The special exception does not apply to any modifications
   of the software.

Not withstanding the above, under no circumstances may you combine
this software in any way with any other Broadcom software provided
under a license other than the GPL, without Broadcom's express prior
written consent.

:>
 *
 ************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <net/if.h>
#include <linux/if_addr.h>
#include <linux/if_arp.h>
#include <linux/rtnetlink.h>
#include <ifaddrs.h>
#include "sysutil_net.h"
#include "sysutil.h"

#define NLMSG_BUF_SIZE 4096

struct route_req
{
    struct nlmsghdr header;
    struct ifinfomsg msg;
};

typedef enum
{
    LINK_REQ_GET_LOWER_DEVICE = (1 << 0), /* Request the lower device (parent) ifindex */
    LINK_REQ_GET_VLAN_ID      = (1 << 1), /* Request the VLAN ID */
    LINK_REQ_GET_INFO_KIND    = (1 << 2), /* Request the interface kind (e.g., vlan, bridge) */
    LINK_REQ_GET_UPPER_COUNT  = (1 << 3)  /* Request the count of upper devices (children) */
} link_req_type_t;

struct link_req
{
    link_req_type_t type;    /* Bitmask of requested information types */
    int request_all;         /* Flag indicating if we need to request all interfaces (0 = specific interface, 1 = all interfaces) */
    int lower_ifindex;       /* Result: ifindex of the lower/parent device */
    int vlanid;              /* Result: VLAN ID of the interface */
    int upper_count;         /* Result: Number of upper/child devices */
    char *kind;              /* Buffer to store the interface kind string */
    size_t kind_len;         /* Size of the kind buffer */
};

int sysUtl_openNetlinkSocket(int protocol __attribute__((unused)),
                             unsigned int pid __attribute__((unused)),
                             unsigned int groups __attribute__((unused)))
{
   int fd;
   struct sockaddr_nl addr;

   /* Open a socket for generic Linux link status monitoring */
    fd = socket(AF_NETLINK, SOCK_RAW, protocol);
    if (fd < 0)
    {
       fprintf(stderr, "openNetlinkSocket: Could not open netlink socket!\n");
       return -1;
    }

    memset(&addr, 0, sizeof(addr));
    addr.nl_family = AF_NETLINK;
    addr.nl_pid = pid;
    addr.nl_groups = groups;
    if (0 > bind(fd, (struct sockaddr *) &addr, sizeof(addr)))
    {
       fprintf(stderr, "openNetlinkSocket: Could not bind netlink socket!\n");
       close(fd);
       return -1;
    }
    return fd;
}

int sysUtl_getIfindexByIfname(const char *ifname)
{
   int sockfd;
   int ifindex = -1;
   struct ifreq ifr;

   if (ifname == NULL)
   {
      return -1;
   }

   /* open socket to get INET info */
   if ((sockfd = socket(PF_INET, SOCK_DGRAM, 0)) < 0)
   {
      fprintf(stderr, "getIfindexByIfname: could not create socket!\n");
      return -1;
   }

   memset(&ifr, 0, sizeof(ifr));
   strncpy(ifr.ifr_name, ifname, sizeof(ifr.ifr_name)-1);

   if (ioctl(sockfd, SIOCGIFINDEX, &ifr) >= 0)
   {
      ifindex = ifr.ifr_ifindex;
   }

   close(sockfd);

   return ifindex;
}

int sysUtl_getIfnameByIndex(int index, char *intfName)
{
   struct ifreq ifr;
   int s = 0;

   memset(&ifr, 0, sizeof(ifr));
   ifr.ifr_ifindex = index;

   if ((s = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
   {
      fprintf(stderr, "getIfnameByIndex: could not create socket!\n");
      return -1;
   }

   if (ioctl(s, SIOCGIFNAME, &ifr) < 0)
   {
      close(s);
      return -1;
   }
   close(s);

   strcpy(intfName, ifr.ifr_name);

   return 0;
}

int sysUtl_getInterfaceMacAddr(const char *ifName, uint8_t *macAddr)
{
   struct ifreq ifr;
   int sockfd;

   if (ifName == NULL || macAddr == NULL)
   {
      return -1;
   }

   /* open socket to get interface info */
   if ((sockfd = socket(PF_INET, SOCK_DGRAM, 0)) < 0)
   {
      fprintf(stderr, "getInterfaceMacAddr: could not create socket!\n");
      return -1;
   }

   memset(&ifr, 0, sizeof(ifr));
   strncpy(ifr.ifr_name, ifName, sizeof(ifr.ifr_name)-1);

   if (ioctl(sockfd, SIOCGIFHWADDR, &ifr) < 0)
   {
      fprintf(stderr, "getInterfaceMacAddr: SIOCGIFHWADDR failed for %s: %s\n",
              ifName, strerror(errno));
      close(sockfd);
      return -1;
   }

   memcpy(macAddr, (uint8_t *)ifr.ifr_hwaddr.sa_data, MAC_ADDR_LEN);

   close(sockfd);

   return 0;
}

int sysUtl_setInterfaceMacAddr(const char *ifName, const uint8_t *macAddr)
{
   struct ifreq ifr;
   int sockfd;

   if (ifName == NULL || macAddr == NULL)
   {
      return -1;
   }

   /* open socket to set interface info */
   if ((sockfd = socket(PF_INET, SOCK_DGRAM, 0)) < 0)
   {
      fprintf(stderr, "setInterfaceMacAddr: could not create socket!\n");
      return -1;
   }

   memset(&ifr, 0, sizeof(ifr));
   strncpy(ifr.ifr_name, ifName, sizeof(ifr.ifr_name)-1);

   /* set hardware address type and copy MAC address */
   ifr.ifr_hwaddr.sa_family = ARPHRD_ETHER;
   memcpy(ifr.ifr_hwaddr.sa_data, macAddr, MAC_ADDR_LEN);

   if (ioctl(sockfd, SIOCSIFHWADDR, &ifr) < 0)
   {
      fprintf(stderr, "setInterfaceMacAddr: SIOCSIFHWADDR failed for %s: %s\n", 
              ifName, strerror(errno));
      close(sockfd);
      return -1;
   }

   close(sockfd);

   return 0;
}

int sysUtl_isInterfaceLinkUp(const char *ifname)
{
   int  skfd;
   struct ifreq intf;
   int isUp = 0;

   if(ifname == NULL)
   {
      return 0;
   }

   if ((skfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
   {
      return 0;
   }

   memset(&intf, 0, sizeof(intf));
   strncpy(intf.ifr_name, ifname, sizeof(intf.ifr_name)-1);

   if (ioctl(skfd, SIOCGIFFLAGS, &intf) == -1)
   {
      isUp = 0;
   }
   else
   {
      isUp = (intf.ifr_flags & IFF_RUNNING) ? 1 : 0;
   }

   close(skfd);

#ifdef alt_method
   /* there is also some old code which uses SIOCGLINKSTATE.  Don't know
    * which way is better...  Should look in kernel: maybe the info comes
    * from the same place.
    */
   if (ioctl(socketFd, SIOCGLINKSTATE, &intf) != -1)
   {
      status = *(int*)(intf.ifr_data);
      if (status) { /* link is up */ }
   }
#endif /* alt_method */

   return isUp;
}

int sysUtl_isInterfaceConfigedUp(const char *ifname)
{
   int  skfd;
   struct ifreq intf;
   int isUp = 0;

   if(ifname == NULL)
   {
      return 0;
   }

   if ((skfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
   {
      return 0;
   }

   memset(&intf, 0, sizeof(intf));
   strncpy(intf.ifr_name, ifname, sizeof(intf.ifr_name)-1);

   if (ioctl(skfd, SIOCGIFFLAGS, &intf) == -1)
   {
      isUp = 0;
   }
   else
   {
      isUp = (intf.ifr_flags & IFF_UP) ? 1 : 0;
   }

   close(skfd);

   return isUp;
}

/* This function was originally in private/libs/ethswctl/ethswctl_api.c */
/* get interface statistics based on device name.  struct with long longs, allocated by caller
   Basic Statistics                                                                                     |   Extended Statistics
Inter-|   Receive                                       |  Transmit                                     |multicast           |unicast    |broadcast  |unkn
 face |  bytes    pckts errs drop fifo frame  comp multi|  bytes    pckts errs drop fifo coll carr  comp|txpckt rxbyte txbyte|   rx    tx|   rx    tx|rxerr
eth4.0:     632       7    0    0    0     0     0     0    23066     323    0  996    0    0    0     0      0      0      0     7   323     0     0     0
*/
int sysUtl_getIntfStats(const char *devName, struct SysUtl_IntfStats_s *s)
{
    int devNameLen, ret = -1;
    char *pcDevNameStart;
    FILE *fs;
    char line[1024]={0};

    if ((devName == NULL) || (s == NULL))
    {
        return -2;
    }
    memset(s, 0, sizeof(*s));
    devNameLen = strlen(devName);

    fs = fopen("/proc/net/dev_extstats", "r");
    if (fs == NULL)
    {
        return -3;
    }

    while (fgets(line, sizeof(line), fs))
    {
        pcDevNameStart = strstr(line, devName);
        if ((pcDevNameStart != NULL) && (*(pcDevNameStart + devNameLen) == ':'))
        {
            sscanf(pcDevNameStart + devNameLen + 1,
                " %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu %llu",
                &s->byteRx, &s->packetRx, &s->packetErrRx, &s->packetDropRx, &s->packetFifoRx, &s->packetFrameRx, &s->packetCompRx, &s->packetMultiRx,
                &s->byteTx, &s->packetTx, &s->packetErrTx, &s->packetDropTx, &s->packetFifoTx, &s->packetCollTx, &s->packetCarrTx, &s->packetCompTx,
                &s->packetMultiTx, &s->byteMultiRx, &s->byteMultiTx, &s->packetUniRx, &s->packetUniTx, &s->packetBcastRx, &s->packetBcastTx, &s->packetUnknownerrRx);
            ret = 0;
            break;
        }
    }
    fclose(fs);
    return ret;
}

int sysUtl_isInterfaceUnderBridge(const char *brName, const char *intfName)
{
   char path[1024]={0};
   DIR *dir;
   struct dirent *d;
   int found=0;

   if (brName == NULL || intfName == NULL)
      return 0;

   snprintf(path, sizeof(path), "/sys/devices/virtual/net/%s/brif", brName);
   dir = opendir(path);
   if (dir == NULL)
      return 0;

   while ((d = readdir(dir)) != NULL)
   {
      if (!strcmp(d->d_name, intfName))
      {
         found = 1;
         break;
      }
   }
   closedir(dir);

   return found;
}

int sysUtl_interfaceExists(const char *ifname)
{
    struct ifaddrs *ifaddr, *ifa;
    int ret = 0;

    if (getifaddrs(&ifaddr) == -1)
    {
        perror("getifaddrs");
        return 0;
    }

    /* Walk through linked list, maintaining head pointer so we
        can free list later */
    for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next)
    {
        if (ifa->ifa_addr == NULL ||
            ifa->ifa_addr->sa_family != AF_PACKET)
            continue;
        if (!strcmp(ifa->ifa_name, ifname))
        {
            ret = 1;
            break;
        }
    }

    freeifaddrs(ifaddr);
    return ret;
}

// See also isIntf_USB in rut_util.c
// This version of the func works on 5.15 kernel.
// Note that the USB device must be plugged in for this function to return 1.
int sysUtl_isInterfaceUsbNet(const char *ifName)
{
   FILE *fp = NULL;
   int ret = 0;
   char cmd[256] = { 0 };

   if (ifName == NULL)
      return 0;

   snprintf(cmd, sizeof(cmd), "ls /sys/bus/usb/devices/*/net 2>/dev/null");
   fp = popen(cmd, "r");
   if (fp)
   {
        char line_buff[256] = { 0 };

        /* There might be multiple USB ethernet, use a while loop */
        while (fgets(line_buff, sizeof(line_buff), fp) != NULL)
        {
            /* We only care ethX, skip the line less than 4 chars */
            if (strlen(line_buff) >= 4) 
            {
                line_buff[strlen(line_buff)-1] = '\0'; // Strip out the ending \n
            }
            else
            {
                continue;
            }
            if ((strlen(line_buff)==strlen(ifName)) && !strncmp(line_buff, ifName, strlen(ifName)))
            {
               ret = 1;
               break;
            }
        }
        pclose(fp);
   }

   return ret;
}

static char* sysUtl_getNestedRta(struct rtattr *rta_in, int len_in, int rta_type, int *rta_len)
{
    struct rtattr *rta = rta_in;
    int len = len_in;
    for (; RTA_OK(rta, len); rta = RTA_NEXT(rta, len))
    {
        if (rta->rta_type == rta_type)
        {
            *rta_len = rta->rta_len;
            return (char *)RTA_DATA(rta);
        }
    }
    return NULL;
}

static int sysUtl_parseVlan(struct rtattr *rta_in)
{
#define LINK_KIND_VLAN "vlan"

    char* linkinfo = NULL;
    char* linkkind = NULL;
    char* datainfo = NULL;
    char* vlaninfo = NULL;
    int linkkind_len = 0;
    int datainfo_len = 0;
    int vlaninfo_len = 0;
    int vlan = INVALID_VLANID;
    struct rtattr *rta = rta_in;

    linkinfo = (char *)((char *) rta + NLA_HDRLEN);

    // if this is not a vlan device, just return INVALID_VLANID
    linkkind = sysUtl_getNestedRta((struct rtattr *)linkinfo, rta->rta_len, IFLA_INFO_KIND, &linkkind_len);
    if ((linkkind == NULL) || strcmp(linkkind, LINK_KIND_VLAN))
        return INVALID_VLANID;

    // get the vlan id
    datainfo = sysUtl_getNestedRta((struct rtattr *)linkinfo, rta->rta_len, IFLA_INFO_DATA, &datainfo_len);
    if (datainfo)
    {
        vlaninfo = sysUtl_getNestedRta((struct rtattr *)datainfo, datainfo_len, IFLA_VLAN_ID, &vlaninfo_len);
        if (vlaninfo)
        {
            vlan = *(unsigned short *)vlaninfo;
        }
    }

    return vlan;
}

static int sysUtl_parseKind(struct rtattr *rta_in, char *kind, size_t kind_len)
{
    char* linkinfo = NULL;
    char* linkkind = NULL;
    int linkkind_len = 0;
    struct rtattr *rta = rta_in;

    if (!kind || kind_len == 0)
        return -1;

    kind[0] = '\0';

    linkinfo = (char *)((char *) rta + NLA_HDRLEN);

    // get the interface kind (e.g., "vlan", "macvlan", "vfrwd")
    linkkind = sysUtl_getNestedRta((struct rtattr *)linkinfo, rta->rta_len, IFLA_INFO_KIND, &linkkind_len);
    if (linkkind == NULL)
        return -1;

    snprintf(kind, kind_len, "%s", linkkind);
    return 0;
}

static int sysUtl_getLink(const char *ifname, struct link_req *link_req) 
{
    char buf[NLMSG_BUF_SIZE] = {0};
    size_t seq_num = 0;
    struct sockaddr_nl sa = {0};
    struct iovec iov = {0};
    struct msghdr msg = {0};
    struct nlmsghdr *nh;
    struct route_req req;
    int ifi_index = 0;
    int fd;
    int ret = 0;

    if (!link_req || !ifname)
    {
        perror("invalid link_req or ifname");
        return -1;
    }

    fd = socket(AF_NETLINK, SOCK_RAW, NETLINK_ROUTE);
    if (fd < 0)
    {
        perror("socket():");
        return -1;
    }

    memset(&req, 0, sizeof(req));
    req.header.nlmsg_len = NLMSG_LENGTH(sizeof(struct ifinfomsg));
    req.header.nlmsg_type = RTM_GETLINK;
    req.header.nlmsg_seq = ++seq_num;
    req.msg.ifi_family = AF_UNSPEC;
    req.msg.ifi_change = 0xFFFFFFFF;

    ifi_index = if_nametoindex(ifname);
    if (ifi_index == INVALID_IFINDEX || ifi_index == 0)
    {
        perror("invalid ifindex");
        ret = -1;
        goto exit;
    }

    if (link_req->request_all)
    {
        /* Request all interfaces */
        req.header.nlmsg_flags = NLM_F_ROOT|NLM_F_MATCH|NLM_F_REQUEST;
    }
    else
    {
        /* Interface specified, request specific interface info */
        req.msg.ifi_index = ifi_index;
        req.header.nlmsg_flags = NLM_F_REQUEST;
    }

    sa.nl_family = AF_NETLINK;
    iov.iov_base = &req;
    iov.iov_len = req.header.nlmsg_len;
    msg.msg_name = &sa;
    msg.msg_namelen = sizeof(sa);
    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;

    if (sendmsg(fd, &msg, 0) < 0)
    {
        perror("sendmsg():");
        ret = -1;
        goto exit;
    }

    iov.iov_base = buf;
    iov.iov_len = sizeof(buf);

    for (;;)
    {
        // wait for a message(block)
        int msg_len = recvmsg(fd, &msg, 0);
        if (msg_len < 0)
        {
            perror("recvmsg():");
            ret = -1;
            goto exit;
        }

        for (nh = (struct nlmsghdr *)buf; NLMSG_OK(nh, msg_len); nh = NLMSG_NEXT(nh, msg_len))
        {
            int len;
            struct ifinfomsg *infomsg;
            struct rtattr *rta;
            int lower_ifindex = 0;
            char msg_kind[IFNAMSIZ] = {0};

            /* If the message type is NLMSG_DONE, exit */
            if (nh->nlmsg_type == NLMSG_DONE)
                goto exit;
            
            if (nh->nlmsg_type == NLMSG_ERROR)
            {
                ret = -1;
                goto exit;
            }

            if (nh->nlmsg_type != RTM_BASE)
                continue;

            /* Message payload */
            infomsg = (struct ifinfomsg *)NLMSG_DATA(nh); 
            /* Message attribute */
            rta = IFLA_RTA(infomsg);
            /* Attribute length */
            len = nh->nlmsg_len - NLMSG_LENGTH(sizeof(*infomsg));

            /* Parse the message attributes */
            for (; RTA_OK(rta, len); rta = RTA_NEXT(rta, len))
            {
                if (rta->rta_type == IFLA_LINK)
                {
                    lower_ifindex = *(int *)RTA_DATA(rta);

                    /* Handle request to get the lower device (parent) ifindex */
                    if (link_req->type & LINK_REQ_GET_LOWER_DEVICE)
                    {
                        /* If we requested all interfaces (e.g., during a dump), verify the message matches our target interface */
                        if (link_req->request_all)
                        {
                            if (infomsg->ifi_index == ifi_index)
                            {
                                link_req->lower_ifindex = lower_ifindex;
                            }
                        }
                        /* Otherwise, a specific interface was requested, so the response is exactly for that interface */
                        else
                        {
                            link_req->lower_ifindex = lower_ifindex;
                        }
                    }
                    /* Handle request to count the number of upper devices (children) */
                    if (link_req->type & LINK_REQ_GET_UPPER_COUNT)
                    {
                        if (lower_ifindex == ifi_index)
                        {
                            link_req->upper_count++;
                        }
                    }
                }
                else if (rta->rta_type == IFLA_LINKINFO)
                {
                    /* Handle request to get the VLAN ID */
                    if (link_req->type & LINK_REQ_GET_VLAN_ID)
                    {
                        /* If we requested all interfaces (e.g., during a dump), verify the message matches our target interface */
                        if (link_req->request_all)
                        {
                            if (infomsg->ifi_index == ifi_index)
                            {
                                link_req->vlanid = sysUtl_parseVlan(rta);
                            }
                        }
                        /* Otherwise, a specific interface was requested, so the response is exactly for that interface */
                        else
                        {
                            link_req->vlanid = sysUtl_parseVlan(rta);
                        }
                    }
                    
                    /* Handle request to get the interface kind (e.g., vlan, bridge) */
                    if (link_req->type & LINK_REQ_GET_INFO_KIND)
                    {
                        if (!link_req->kind || link_req->kind_len == 0)
                        {
                            ret = -1;
                            goto exit;
                        }

                        sysUtl_parseKind(rta, msg_kind, sizeof(msg_kind));
                        
                        /* If we requested all interfaces (e.g., during a dump), verify the message matches our target interface */
                        if (link_req->request_all)
                        {
                            if (infomsg->ifi_index == ifi_index)
                            {
                                snprintf(link_req->kind, link_req->kind_len, "%s", msg_kind);
                            }
                        }
                        /* Otherwise, a specific interface was requested, so the response is exactly for that interface */
                        else
                        {
                            snprintf(link_req->kind, link_req->kind_len, "%s", msg_kind);
                        }
                    }
                }
            }
        }

        if (!link_req->request_all)
        {
            /* Specific request, do not wait for the next message. */
            break;
        }
    }

exit:
    close(fd);
    return ret;
}

int sysUtl_getLowerDeviceIfindex(const char *ifname) 
{
    struct link_req link_req;

    if (!ifname)
        return -EINVAL;

    memset(&link_req, 0, sizeof(struct link_req));
    link_req.type = LINK_REQ_GET_LOWER_DEVICE;
    link_req.lower_ifindex = INVALID_IFINDEX;
    sysUtl_getLink(ifname, &link_req);

    return link_req.lower_ifindex;
}

int sysUtl_upperDeviceExists(const char *ifname) 
{
    struct link_req link_req;
    char kind[IFNAMSIZ] = {0};
    
    if (!ifname)
        return -EINVAL;

    memset(&link_req, 0, sizeof(struct link_req));
    link_req.type = LINK_REQ_GET_UPPER_COUNT | LINK_REQ_GET_INFO_KIND;
    link_req.request_all = 1; /* We need to request all interfaces to count children */
    link_req.upper_count = 0;
    link_req.kind = kind;
    link_req.kind_len = sizeof(kind);
    sysUtl_getLink(ifname, &link_req);

    /* We exclude "veth" devices because veth interfaces always appear in pairs,
     * and one end is inevitably the parent of the other. These automatically
     * created child interfaces are not what we intend to count as upper devices.
     */
    if (strcmp(kind, "veth") == 0 && link_req.upper_count > 0)
    {
        link_req.upper_count--;
    }

    return (link_req.upper_count > 0) ? 1 : 0;
}

int sysUtl_getVlanId(const char *ifname)
{
    struct link_req link_req;

    if (!ifname)
        return -EINVAL;

    memset(&link_req, 0, sizeof(struct link_req));
    link_req.type = LINK_REQ_GET_VLAN_ID;
    link_req.vlanid = INVALID_VLANID;
    sysUtl_getLink(ifname, &link_req);

    return link_req.vlanid;
}

int sysUtl_getInterfaceKind(const char *ifname, char *kind, size_t kind_len)
{
    struct link_req link_req;

    if (!ifname || !kind || kind_len == 0)
        return -EINVAL;

    memset(&link_req, 0, sizeof(struct link_req));
    link_req.type = LINK_REQ_GET_INFO_KIND;
    link_req.kind = kind;
    link_req.kind_len = kind_len;
    kind[0] = '\0';
    
    sysUtl_getLink(ifname, &link_req);

    // Return 0 if kind was filled, -ENODATA otherwise
    return (kind[0] != '\0') ? 0 : -ENODATA;
}

/*
 * Set or clear interface flags using ioctl.
 *
 * This function provides a direct, efficient way to modify network interface
 * flags without using netlink or external commands. It uses the standard
 * SIOCGIFFLAGS/SIOCSIFFLAGS ioctl interface.
 *
 * Operation:
 *   1. Read current flags with SIOCGIFFLAGS
 *   2. Apply changes: new_flags = (old_flags | setFlags) & ~clrFlags
 *   3. Write new flags with SIOCSIFFLAGS
 *
 * Examples:
 *   // Bring interface up
 *   sysUtl_setInterfaceFlags("eth0", IFF_UP, 0);
 *   
 *   // Bring interface down
 *   sysUtl_setInterfaceFlags("eth0", 0, IFF_UP);
 *   
 *   // Enable multicast
 *   sysUtl_setInterfaceFlags("eth0", IFF_MULTICAST, 0);
 *   
 *   // Disable allmulticast
 *   sysUtl_setInterfaceFlags("eth0", 0, IFF_ALLMULTI);
 *   
 *   // Bring up and enable promiscuous mode simultaneously
 *   sysUtl_setInterfaceFlags("eth0", IFF_UP | IFF_PROMISC, 0);
 *   
 *   // Bring up but disable multicast
 *   sysUtl_setInterfaceFlags("eth0", IFF_UP, IFF_MULTICAST);
 *
 */
int sysUtl_setInterfaceFlags(const char *ifName, unsigned int setFlags, unsigned int clrFlags)
{
    struct ifreq ifr;
    int sockfd, ret = 0;

    if (!ifName)
        return -EINVAL;

    /* Open a datagram socket for ioctl operations */
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0)
    {
        fprintf(stderr, "Cannot open socket: %s\n", strerror(errno));
        return -errno;
    }

    /* Get current interface flags */
    memset(&ifr, 0, sizeof(ifr));
    strncpy(ifr.ifr_name, ifName, IFNAMSIZ - 1);
    
    if (ioctl(sockfd, SIOCGIFFLAGS, &ifr) < 0)
    {
        fprintf(stderr, "SIOCGIFFLAGS failed for %s: %s\n", ifName, strerror(errno));
        ret = -errno;
        goto out;
    }

    /* Modify flags: set specified bits, clear specified bits */
    ifr.ifr_flags |= setFlags;   /* Set bits in setFlags */
    ifr.ifr_flags &= ~clrFlags;  /* Clear bits in clrFlags */

    /* Apply modified flags to interface */
    if (ioctl(sockfd, SIOCSIFFLAGS, &ifr) < 0)
    {
        fprintf(stderr, "SIOCSIFFLAGS failed for %s: %s\n", ifName, strerror(errno));
        ret = -errno;
        goto out;
    }

out:
    close(sockfd);
    return ret;
}

