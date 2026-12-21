/***********************************************************************
 *
 * Copyright (c) 2026  Broadcom Corporation
 * All Rights Reserved
 *
 * <:label-BRCM:2026:DUAL/GPL:standard
 *
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 *
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 *
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 *
 * :>
 *
 ************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <linux/if_ether.h>
#include <linux/pkt_cls.h>

#include "vlan_subif_netlink.h"
#include "vlan_subif.h"
#include "sysutil_net.h"

/* Helper to add nested attribute start */
struct rtattr *vlanSubif_addAttrNest(struct nlmsghdr *nlh, int maxlen, int type)
{
    struct rtattr *nest;
    int new_len = NLMSG_ALIGN(nlh->nlmsg_len) + RTA_LENGTH(0);

    /* Check buffer overflow */
    if (new_len > maxlen)
        return NULL;

    nest = (struct rtattr *)((char *)nlh + NLMSG_ALIGN(nlh->nlmsg_len));
    nest->rta_type = type;
    nest->rta_len = RTA_LENGTH(0);
    nlh->nlmsg_len = new_len;
    return nest;
}

/* Helper to end nested attribute */
void vlanSubif_addAttrNestEnd(struct nlmsghdr *nlh, struct rtattr *nest)
{
    nest->rta_len = (char *)nlh + NLMSG_ALIGN(nlh->nlmsg_len) - (char *)nest;
}

/* Helper to add attribute to netlink message */
int vlanSubif_addAttr(struct nlmsghdr *nlh, int maxlen, int type,
                             const void *data, int datalen)
{
    int len = RTA_LENGTH(datalen);
    struct rtattr *rta;

    if (NLMSG_ALIGN(nlh->nlmsg_len) + RTA_ALIGN(len) > (unsigned int)maxlen)
    {
        VLANSUBIF_LOG_ERROR("addAttr: message exceeded bound of %d\n", maxlen);
        return -EMSGSIZE;
    }

    rta = (struct rtattr *)((char *)nlh + NLMSG_ALIGN(nlh->nlmsg_len));
    rta->rta_type = type;
    rta->rta_len = len;
    if (datalen)
        memcpy(RTA_DATA(rta), data, datalen);
    nlh->nlmsg_len = NLMSG_ALIGN(nlh->nlmsg_len) + RTA_ALIGN(len);
    return 0;
}

/* Helper to add string attribute */
int vlanSubif_addAttrStr(struct nlmsghdr *nlh, int maxlen, int type, const char *str)
{
    return vlanSubif_addAttr(nlh, maxlen, type, str, strlen(str) + 1);
}

/* Helper to add 32-bit attribute */
int vlanSubif_addAttr32(struct nlmsghdr *nlh, int maxlen, int type, uint32_t data)
{
    return vlanSubif_addAttr(nlh, maxlen, type, &data, sizeof(uint32_t));
}

/* Helper to add 16-bit attribute */
int vlanSubif_addAttr16(struct nlmsghdr *nlh, int maxlen, int type, uint16_t data)
{
    return vlanSubif_addAttr(nlh, maxlen, type, &data, sizeof(uint16_t));
}

/* Open netlink socket */
int vlanSubif_netlinkOpen(void)
{
    int fd;
    struct sockaddr_nl local;

    fd = socket(AF_NETLINK, SOCK_RAW | SOCK_CLOEXEC, NETLINK_ROUTE);
    if (fd < 0)
    {
        VLANSUBIF_LOG_ERROR("Cannot open netlink socket: %s\n", strerror(errno));
        return -errno;
    }

    memset(&local, 0, sizeof(local));
    local.nl_family = AF_NETLINK;
    local.nl_pid = 0;
    local.nl_groups = 0;

    if (bind(fd, (struct sockaddr *)&local, sizeof(local)) < 0)
    {
        VLANSUBIF_LOG_ERROR("Cannot bind netlink socket: %s\n", strerror(errno));
        close(fd);
        return -errno;
    }

    return fd;
}

/**
 * Initialize netlink message (link or TC family).
 * Returns fd on success, negative error code on failure.
 */
int vlanSubif_netlinkInit(char *buf, int bufsize, int msgType, int msgFlags,
                                 int ifindex, struct nlmsghdr **nlh_out, struct tcmsg **tcm_out)
{
    struct nlmsghdr *nlh;
    int fd;

    fd = vlanSubif_netlinkOpen();
    if (fd < 0)
        return fd;

    memset(buf, 0, bufsize);
    nlh = (struct nlmsghdr *)buf;
    nlh->nlmsg_type = msgType;
    nlh->nlmsg_flags = msgFlags;
    nlh->nlmsg_seq = 1;

    if (tcm_out != NULL)
    {
        struct tcmsg *tcm;

        nlh->nlmsg_len = NLMSG_LENGTH(sizeof(struct tcmsg));
        nlh->nlmsg_pid = 0;

        tcm = (struct tcmsg *)NLMSG_DATA(nlh);
        tcm->tcm_family = AF_UNSPEC;
        tcm->tcm_ifindex = ifindex;
        tcm->tcm_handle = 0;
        tcm->tcm_parent = 0;
        tcm->tcm_info = 0;

        *tcm_out = tcm;
    }
    else
    {
        struct ifinfomsg *ifi;

        nlh->nlmsg_len = NLMSG_LENGTH(sizeof(struct ifinfomsg));

        ifi = (struct ifinfomsg *)NLMSG_DATA(nlh);
        ifi->ifi_family = AF_UNSPEC;
    }

    *nlh_out = nlh;
    return fd;
}

/* Send netlink message and wait for response */
int vlanSubif_netlinkTalk(int fd, struct nlmsghdr *nlh)
{
    struct sockaddr_nl nladdr = {.nl_family = AF_NETLINK};
    struct iovec iov = {.iov_base = nlh, .iov_len = nlh->nlmsg_len};
    struct msghdr msg = {
        .msg_name = &nladdr,
        .msg_namelen = sizeof(nladdr),
        .msg_iov = &iov,
        .msg_iovlen = 1,
    };
    char buf[NETLINK_BUFSIZE] = {0};
    struct nlmsghdr *resp;
    int ret;

    /* Send request */
    ret = sendmsg(fd, &msg, 0);
    if (ret < 0)
    {
        VLANSUBIF_LOG_ERROR("sendmsg failed: %s\n", strerror(errno));
        return -errno;
    }

    /* Receive response */
    iov.iov_base = buf;
    iov.iov_len = sizeof(buf);
    ret = recvmsg(fd, &msg, 0);
    if (ret < 0)
    {
        VLANSUBIF_LOG_ERROR("recvmsg failed: %s\n", strerror(errno));
        return -errno;
    }

    /* Parse response */
    resp = (struct nlmsghdr *)buf;
    if (!NLMSG_OK(resp, (unsigned int)ret))
    {
        VLANSUBIF_LOG_ERROR("Invalid netlink response\n");
        return -EINVAL;
    }

    if (resp->nlmsg_type == NLMSG_ERROR)
    {
        struct nlmsgerr *err = (struct nlmsgerr *)NLMSG_DATA(resp);
        if (err->error)
        {
            VLANSUBIF_LOG_ERROR("Netlink error: %s\n", strerror(-err->error));
            return err->error;
        }
    }

    return 0;
}

/**
 * Create VLAN interface using netlink
 */
int vlanSubif_netlinkCreateVlan(const char *lowerDevName,
                                       const char *vlanDevName,
                                       int vlanId,
                                       int tpid,
                                       const struct vlan_qos_mapping *qosMap,
                                       int qosMapCount)
{
    char buf[NETLINK_BUFSIZE] = {0};
    struct nlmsghdr *nlh;
    struct rtattr *linkinfo, *data, *qos;
    uint16_t vlanProto;
    int fd, parentIfindex, ret, i;

    VLANSUBIF_LOG_DEBUG("netlinkCreateVlan: %s over %s, vid=%d, tpid=0x%x\n",
                        vlanDevName, lowerDevName, vlanId, tpid);

    /* Get parent interface index */
    parentIfindex = if_nametoindex(lowerDevName);
    if (parentIfindex == 0)
    {
        VLANSUBIF_LOG_ERROR("Interface %s not found\n", lowerDevName);
        return -ENODEV;
    }

    /* Initialize netlink message for creating new interface */
    fd = vlanSubif_netlinkInit(buf, sizeof(buf), RTM_NEWLINK, NETLINK_FLAGS_CREATE, 0, &nlh, NULL);
    if (fd < 0)
        return fd;

    /* Set interface name and link to parent interface */
    if (vlanSubif_addAttrStr(nlh, sizeof(buf), IFLA_IFNAME, vlanDevName) < 0 ||
        vlanSubif_addAttr32(nlh, sizeof(buf), IFLA_LINK, parentIfindex) < 0)
    {
        close(fd);
        return -EMSGSIZE;
    }

    /* Start LINKINFO section - describes the type of virtual interface */
    linkinfo = vlanSubif_addAttrNest(nlh, sizeof(buf), IFLA_LINKINFO);
    if (!linkinfo || vlanSubif_addAttrStr(nlh, sizeof(buf), IFLA_INFO_KIND, "vlan") < 0)
    {
        close(fd);
        return -EMSGSIZE;
    }

    /* Start INFO_DATA section - VLAN-specific configuration */
    data = vlanSubif_addAttrNest(nlh, sizeof(buf), IFLA_INFO_DATA);
    if (!data ||
        vlanSubif_addAttr16(nlh, sizeof(buf), IFLA_VLAN_ID, (uint16_t)vlanId) < 0)
    {
        close(fd);
        return -EMSGSIZE;
    }

    vlanProto = htons((uint16_t)tpid);
    if (vlanSubif_addAttr16(nlh, sizeof(buf), IFLA_VLAN_PROTOCOL, vlanProto) < 0)
    {
        close(fd);
        return -EMSGSIZE;
    }

    /* Add QoS mappings if provided */
    if (qosMap && qosMapCount > 0)
    {
        qos = vlanSubif_addAttrNest(nlh, sizeof(buf), IFLA_VLAN_EGRESS_QOS);
        if (!qos)
        {
            close(fd);
            return -EMSGSIZE;
        }

        for (i = 0; i < qosMapCount; i++)
        {
            if (vlanSubif_addAttr(nlh, sizeof(buf), IFLA_VLAN_QOS_MAPPING,
                                  &qosMap[i], sizeof(struct vlan_qos_mapping)) < 0)
            {
                close(fd);
                return -EMSGSIZE;
            }
        }
        vlanSubif_addAttrNestEnd(nlh, qos);
    }

    /* Close INFO_DATA and LINKINFO sections */
    vlanSubif_addAttrNestEnd(nlh, data);
    vlanSubif_addAttrNestEnd(nlh, linkinfo);

    /* Send netlink message and close socket */
    ret = vlanSubif_netlinkTalk(fd, nlh);
    close(fd);

    if (ret == 0)
        VLANSUBIF_LOG_DEBUG("netlinkCreateVlan: %s created successfully\n", vlanDevName);

    return ret;
}

/**
 * Create macvlan interface using netlink
 */
int vlanSubif_netlinkCreateMacvlan(const char *lowerDevName,
                                          const char *macvlanName,
                                          int mode)
{
    char buf[NETLINK_BUFSIZE] = {0};
    struct nlmsghdr *nlh;
    struct rtattr *linkinfo, *data;
    int fd, parentIfindex, ret;

    VLANSUBIF_LOG_DEBUG("netlinkCreateMacvlan: %s over %s, mode=%d\n",
                        macvlanName, lowerDevName, mode);

    /* Get parent interface index */
    parentIfindex = if_nametoindex(lowerDevName);
    if (parentIfindex == 0)
    {
        VLANSUBIF_LOG_ERROR("Interface %s not found\n", lowerDevName);
        return -ENODEV;
    }

    /* Initialize netlink message for creating new interface */
    fd = vlanSubif_netlinkInit(buf, sizeof(buf), RTM_NEWLINK, NETLINK_FLAGS_CREATE, 0, &nlh, NULL);
    if (fd < 0)
        return fd;

    /* Set interface name and link to parent interface */
    if (vlanSubif_addAttrStr(nlh, sizeof(buf), IFLA_IFNAME, macvlanName) < 0 ||
        vlanSubif_addAttr32(nlh, sizeof(buf), IFLA_LINK, parentIfindex) < 0)
    {
        close(fd);
        return -EMSGSIZE;
    }

    /* Start LINKINFO section - describes the type of virtual interface */
    linkinfo = vlanSubif_addAttrNest(nlh, sizeof(buf), IFLA_LINKINFO);
    if (!linkinfo || vlanSubif_addAttrStr(nlh, sizeof(buf), IFLA_INFO_KIND, "macvlan") < 0)
    {
        close(fd);
        return -EMSGSIZE;
    }

    /* Start INFO_DATA section - macvlan-specific configuration */
    data = vlanSubif_addAttrNest(nlh, sizeof(buf), IFLA_INFO_DATA);
    if (!data || vlanSubif_addAttr32(nlh, sizeof(buf), IFLA_MACVLAN_MODE, (uint32_t)mode) < 0)
    {
        close(fd);
        return -EMSGSIZE;
    }

    /* Close INFO_DATA and LINKINFO sections */
    vlanSubif_addAttrNestEnd(nlh, data);
    vlanSubif_addAttrNestEnd(nlh, linkinfo);

    /* Send netlink message and close socket */
    ret = vlanSubif_netlinkTalk(fd, nlh);
    close(fd);

    if (ret == 0)
        VLANSUBIF_LOG_DEBUG("netlinkCreateMacvlan: %s created successfully\n", macvlanName);

    return ret;
}

/**
 * Create vfrwd (virtual forward) interface using netlink
 */
int vlanSubif_netlinkCreateVfrwd(const char *lowerDevName, const char *vfrwdName)
{
    char buf[NETLINK_BUFSIZE] = {0};
    struct nlmsghdr *nlh;
    struct rtattr *linkinfo;
    int fd, parentIfindex, ret;

    VLANSUBIF_LOG_DEBUG("netlinkCreateVfrwd: %s over %s\n", vfrwdName, lowerDevName);

    /* Get parent interface index */
    parentIfindex = if_nametoindex(lowerDevName);
    if (parentIfindex == 0)
    {
        VLANSUBIF_LOG_ERROR("Interface %s not found\n", lowerDevName);
        return -ENODEV;
    }

    /* Initialize netlink message for creating new interface */
    fd = vlanSubif_netlinkInit(buf, sizeof(buf), RTM_NEWLINK, NETLINK_FLAGS_CREATE, 0, &nlh, NULL);
    if (fd < 0)
        return fd;

    /* Set interface name and link to parent interface */
    if (vlanSubif_addAttrStr(nlh, sizeof(buf), IFLA_IFNAME, vfrwdName) < 0 ||
        vlanSubif_addAttr32(nlh, sizeof(buf), IFLA_LINK, parentIfindex) < 0)
    {
        close(fd);
        return -EMSGSIZE;
    }

    /* Start LINKINFO section - describes the type of virtual interface */
    linkinfo = vlanSubif_addAttrNest(nlh, sizeof(buf), IFLA_LINKINFO);
    if (!linkinfo || vlanSubif_addAttrStr(nlh, sizeof(buf), IFLA_INFO_KIND, "vfrwd") < 0)
    {
        close(fd);
        return -EMSGSIZE;
    }

    /* Close LINKINFO section (vfrwd has no specific data) */
    vlanSubif_addAttrNestEnd(nlh, linkinfo);

    /* Send netlink message and close socket */
    ret = vlanSubif_netlinkTalk(fd, nlh);
    close(fd);

    if (ret == 0)
        VLANSUBIF_LOG_DEBUG("netlinkCreateVfrwd: %s created successfully\n", vfrwdName);

    return ret;
}

/**
 * Delete interface using netlink
 */
int vlanSubif_netlinkDeleteIf(const char *ifName)
{
    char buf[NETLINK_BUFSIZE] = {0};
    struct nlmsghdr *nlh;
    struct ifinfomsg *ifi;
    int fd, ret, ifindex;

    VLANSUBIF_LOG_DEBUG("netlinkDeleteIf: %s\n", ifName);

    ifindex = if_nametoindex(ifName);
    if (ifindex == 0)
    {
        VLANSUBIF_LOG_ERROR("Interface %s not found\n", ifName);
        return -ENODEV;
    }

    fd = vlanSubif_netlinkInit(buf, sizeof(buf), RTM_DELLINK, NETLINK_FLAGS_MODIFY, 0, &nlh, NULL);
    if (fd < 0)
        return fd;

    ifi = (struct ifinfomsg *)NLMSG_DATA(nlh);
    ifi->ifi_index = ifindex;

    ret = vlanSubif_netlinkTalk(fd, nlh);
    close(fd);

    if (ret == 0)
        VLANSUBIF_LOG_DEBUG("netlinkDeleteIf: %s deleted successfully\n", ifName);

    return ret;
}

/**
 * Bring interface up
 */
int vlanSubif_netlinkIfUp(const char *ifName)
{
    return sysUtl_setInterfaceFlags(ifName, IFF_UP, 0);
}

/**
 * Bring interface down
 */
int vlanSubif_netlinkIfDown(const char *ifName)
{
    return sysUtl_setInterfaceFlags(ifName, 0, IFF_UP);
}

/**
 * Check if clsact qdisc exists on a network interface using raw netlink
 */
int vlanSubif_qdiscExist(const char *ifName)
{
    int ifindex;
    int found = 0;
    int sockfd;
    int attrlen;
    int len;
    char req_buf[NLMSG_LENGTH(sizeof(struct tcmsg))];
    char buf[NETLINK_BUFSIZE];
    struct nlmsghdr *req_nlh;
    struct nlmsghdr *nh;
    struct tcmsg *tcm;
    struct rtattr *rta;
    const char *kind;
    struct iovec iov = {
        .iov_base = buf,
        .iov_len = sizeof(buf)
    };
    struct iovec siov;
    struct sockaddr_nl sa = {
        .nl_family = AF_NETLINK
    };
    struct msghdr msg = {
        .msg_name = &sa,
        .msg_namelen = sizeof(sa),
        .msg_iov = &iov,
        .msg_iovlen = 1,
    };
    struct msghdr smsg;
    struct timeval tv = {
        .tv_sec = QDISC_EXIST_RECV_TIMEOUT_SEC,
        .tv_usec = 0
    };

    ifindex = if_nametoindex(ifName);
    if (ifindex == 0)
    {
        VLANSUBIF_LOG_ERROR("Invalid interface name: %s", ifName);
        return 0;
    }

    sockfd = vlanSubif_netlinkInit(req_buf, sizeof(req_buf), RTM_GETQDISC,
                                   NETLINK_FLAGS_DUMP, ifindex, &req_nlh, &tcm);
    if (sockfd < 0)
    {
        VLANSUBIF_LOG_ERROR("Failed to initialize netlink TC: %s", ifName);
        return 0;
    }

    if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0)
    {
        VLANSUBIF_LOG_ERROR("Failed to set recv timeout: %s", strerror(errno));
        close(sockfd);
        return 0;
    }

    siov = (struct iovec){
        .iov_base = req_buf,
        .iov_len = req_nlh->nlmsg_len
    };
    smsg = (struct msghdr){
        .msg_name = &sa,
        .msg_namelen = sizeof(sa),
        .msg_iov = &siov,
        .msg_iovlen = 1,
    };
    if (sendmsg(sockfd, &smsg, 0) < 0)
    {
        int save_errno = errno;
        VLANSUBIF_LOG_ERROR("Failed to send netlink message: %s", strerror(save_errno));
        close(sockfd);
        return 0;
    }

    while (1)
    {
        /* Reset value-result fields before each recvmsg (kernel may have updated them). */
        msg.msg_namelen = sizeof(sa);
        msg.msg_controllen = 0;
        msg.msg_flags = 0;

        len = recvmsg(sockfd, &msg, 0);
        if (len < 0)
        {
            if (errno == EINTR)
                continue;
            if (errno == EAGAIN || errno == EWOULDBLOCK)
            {
                VLANSUBIF_LOG_ERROR("Netlink recv timeout");
                close(sockfd);
                return 0;
            }
            VLANSUBIF_LOG_ERROR("Failed to receive netlink response: %s", strerror(errno));
            close(sockfd);
            return 0;
        }

        for (nh = (struct nlmsghdr *)buf; NLMSG_OK(nh, len); nh = NLMSG_NEXT(nh, len))
        {
            if (nh->nlmsg_type == NLMSG_DONE)
                goto done;

            if (nh->nlmsg_type == NLMSG_ERROR)
            {
                struct nlmsgerr *err = (struct nlmsgerr *)NLMSG_DATA(nh);
                /* err->error == 0: ack for dump request, continue; != 0: real error or NXIO/ENOENT */
                if (err->error == 0)
                    continue;
                if (err->error == -ENOENT)
                {
                    found = 0;
                    goto done;
                }
                VLANSUBIF_LOG_ERROR("Netlink error: %s", strerror(-err->error));
                close(sockfd);
                return 0;
            }

            if (nh->nlmsg_type != RTM_NEWQDISC)
                continue;
            tcm = (struct tcmsg *)NLMSG_DATA(nh);
            if (tcm->tcm_ifindex != ifindex)
                continue;
            attrlen = nh->nlmsg_len - NLMSG_LENGTH(sizeof(*tcm));
            for (rta = (struct rtattr *)(tcm + 1); RTA_OK(rta, attrlen); rta = RTA_NEXT(rta, attrlen))
            {
                if (rta->rta_type != TCA_KIND)
                    continue;
                kind = (const char *)RTA_DATA(rta);
                if (strcmp(kind, "clsact") == 0)
                {
                    found = 1;
                    goto done;
                }
            }
        }
    }

done:
    close(sockfd);
    return found;
}

/**
 * Add clsact qdisc to a network interface using raw netlink
 */
int vlanSubif_qdiscAdd(const char *ifName)
{
    int sock;
    char buf[NETLINK_BUFSIZE];
    struct nlmsghdr *nlh;
    struct tcmsg *tcm;
    int ifindex;
    int ret;

    ifindex = if_nametoindex(ifName);
    if (ifindex == 0)
        return -ENODEV;

    VLANSUBIF_LOG_DEBUG("tc qdisc add dev %s ingress clsact", ifName);
    sock = vlanSubif_netlinkInit(buf, sizeof(buf), RTM_NEWQDISC,
                                 NETLINK_FLAGS_CREATE, ifindex, &nlh, &tcm);
    if (sock < 0)
        return sock;

    tcm->tcm_parent = TC_H_INGRESS;

    if (vlanSubif_addAttrStr(nlh, sizeof(buf), TCA_KIND, "clsact") < 0)
    {
        ret = -ENOMEM;
        goto out;
    }
    nlh->nlmsg_len = NLMSG_ALIGN(nlh->nlmsg_len);

    ret = vlanSubif_netlinkTalk(sock, nlh);
out:
    close(sock);
    return ret;
}

/**
 * Delete tc filter from a network interface using raw netlink
 */
int vlanSubif_deleteTcFilterByPriority(const char *ifName, int isIngress, int prio)
{
    int ifindex;
    int sock;
    int ret;
    char buf[NLMSG_LENGTH(sizeof(struct tcmsg))];
    struct nlmsghdr *nlh;
    struct tcmsg *tcm;

    ifindex = if_nametoindex(ifName);
    if (ifindex == 0)
        return -ENODEV;

    VLANSUBIF_LOG_DEBUG("tc filter del dev %s %s pri %d", ifName, isIngress? "ingress" : "egress", prio);
    sock = vlanSubif_netlinkInit(buf, sizeof(buf), RTM_DELTFILTER,
                                 NETLINK_FLAGS_MODIFY, ifindex, &nlh, &tcm);
    if (sock < 0)
        return sock;

    tcm->tcm_handle = 0;
    tcm->tcm_info = (uint32_t)prio << 16;
    tcm->tcm_parent = TC_H_MAKE(TC_H_CLSACT, isIngress ? TC_H_MIN_INGRESS : TC_H_MIN_EGRESS);

    ret = vlanSubif_netlinkTalk(sock, nlh);
    close(sock);
    return ret;
}

/**
 * Check if a tc filter exists on a network interface using raw netlink
 */
int vlanSubif_tcRuleExists(const char *ifName, int isIngress, int prio)
{
    int ifindex;
    int found = 0;
    uint32_t want_parent;
    unsigned int filter_prio;
    struct timeval tv = {
        .tv_sec = QDISC_EXIST_RECV_TIMEOUT_SEC,
        .tv_usec = 0
    };
    size_t bufsize;
    static const size_t VLANSUBIF_TC_DUMP_MAX_BUFSIZE = 262144; /* 256KB safety cap */

    ifindex = if_nametoindex(ifName);
    if (ifindex == 0)
    {
        VLANSUBIF_LOG_ERROR("Invalid interface name: %s", ifName);
        return 0;
    }

    want_parent = TC_H_MAKE(TC_H_CLSACT, isIngress ? TC_H_MIN_INGRESS : TC_H_MIN_EGRESS);

    for (bufsize = NETLINK_BUFSIZE; bufsize <= VLANSUBIF_TC_DUMP_MAX_BUFSIZE; bufsize *= 2)
    {
        char req_buf[NLMSG_LENGTH(sizeof(struct tcmsg)) + 64];
        char *buf;
        int sockfd;
        int len;
        int truncated = 0;
        struct nlmsghdr *req_nlh;
        struct nlmsghdr *nh;
        struct tcmsg *req_tcm;
        struct tcmsg *tcm;
        struct iovec iov;
        struct iovec siov;
        struct sockaddr_nl sa = {
            .nl_family = AF_NETLINK
        };
        struct msghdr msg;
        struct msghdr smsg;

        buf = calloc(1, bufsize);
        if (!buf)
        {
            VLANSUBIF_LOG_ERROR("Failed to allocate %zu-byte netlink recv buffer", bufsize);
            return 0;
        }

        sockfd = vlanSubif_netlinkInit(req_buf, sizeof(req_buf), RTM_GETTFILTER,
                                       NETLINK_FLAGS_DUMP, ifindex, &req_nlh, &req_tcm);
        if (sockfd < 0)
        {
            VLANSUBIF_LOG_ERROR("Failed to initialize netlink TC: %s", ifName);
            free(buf);
            return 0;
        }

        if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0)
        {
            VLANSUBIF_LOG_ERROR("Failed to set recv timeout: %s", strerror(errno));
            close(sockfd);
            free(buf);
            return 0;
        }

        req_tcm->tcm_parent = want_parent;
        if (vlanSubif_addAttr32(req_nlh, sizeof(req_buf), TCA_CHAIN, 0) < 0)
        {
            VLANSUBIF_LOG_ERROR("Failed to add TCA_CHAIN attribute");
            close(sockfd);
            free(buf);
            return 0;
        }

        siov = (struct iovec){
            .iov_base = req_buf,
            .iov_len = req_nlh->nlmsg_len
        };
        smsg = (struct msghdr){
            .msg_name = &sa,
            .msg_namelen = sizeof(sa),
            .msg_iov = &siov,
            .msg_iovlen = 1,
        };
        if (sendmsg(sockfd, &smsg, 0) < 0)
        {
            int save_errno = errno;
            VLANSUBIF_LOG_ERROR("Failed to send netlink message: %s", strerror(save_errno));
            close(sockfd);
            free(buf);
            return 0;
        }

        iov = (struct iovec){
            .iov_base = buf,
            .iov_len = bufsize
        };
        msg = (struct msghdr){
            .msg_name = &sa,
            .msg_namelen = sizeof(sa),
            .msg_iov = &iov,
            .msg_iovlen = 1,
        };

        found = 0;
        while (1)
        {
            /* Reset value-result fields before each recvmsg (kernel may have updated them). */
            msg.msg_namelen = sizeof(sa);
            msg.msg_controllen = 0;
            msg.msg_flags = 0;

            len = recvmsg(sockfd, &msg, 0);
            if (len < 0)
            {
                if (errno == EINTR)
                    continue;
                if (errno == EAGAIN || errno == EWOULDBLOCK)
                {
                    VLANSUBIF_LOG_ERROR("Netlink recv timeout");
                    close(sockfd);
                    free(buf);
                    return 0;
                }

                VLANSUBIF_LOG_ERROR("Failed to receive netlink response: %s", strerror(errno));
                close(sockfd);
                free(buf);
                return 0;
            }

            if (msg.msg_flags & MSG_TRUNC)
            {
                truncated = 1;
                break;
            }

            for (nh = (struct nlmsghdr *)buf; NLMSG_OK(nh, len); nh = NLMSG_NEXT(nh, len))
            {
                if (nh->nlmsg_type == NLMSG_DONE)
                    goto done_attempt;

                if (nh->nlmsg_type == NLMSG_ERROR)
                {
                    struct nlmsgerr *err = (struct nlmsgerr *)NLMSG_DATA(nh);
                    /* err->error == 0: ack for dump request, continue; != 0: real error or ENOENT */
                    if (err->error == 0)
                    {
                        continue;
                    }
                    if (err->error == -ENOENT)
                    {
                        found = 0;
                        goto done_attempt;
                    }
                    VLANSUBIF_LOG_ERROR("Netlink error: %s", strerror(-err->error));
                    close(sockfd);
                    free(buf);
                    return 0;
                }

                if (nh->nlmsg_type != RTM_NEWTFILTER)
                {
                    continue;
                }
                tcm = (struct tcmsg *)NLMSG_DATA(nh);
                filter_prio = (tcm->tcm_info >> 16) & 0xFFFF;
                if (tcm->tcm_ifindex == ifindex &&
                    tcm->tcm_parent == want_parent &&
                    filter_prio == (unsigned int)prio)
                {
                    found = 1;
                    goto done_attempt;
                }
            }
        }

done_attempt:
        close(sockfd);
        free(buf);

        if (!truncated)
        {
            return found;
        }
        /* truncated: loop and retry the whole dump with a doubled buffer */
    }

    VLANSUBIF_LOG_ERROR("vlanSubif_tcRuleExists: dump still truncated at max buffer size %zu bytes, giving up",
                         VLANSUBIF_TC_DUMP_MAX_BUFSIZE);
    return 0;
}

/** Add one action (gact/mirred/vlan) to the current act nest; returns 0 on success. */
static int vlanSubif_addOneAction(struct nlmsghdr *nlh, int maxlen, int act_index, const tc_action_spec_t *act)
{
    struct rtattr *act_nest, *act_opt_nest;
    struct tc_gact gact_parm;
    struct tc_mirred mirred_parm;
    struct tc_vlan vlan_parm;

    act_nest = vlanSubif_addAttrNest(nlh, maxlen, act_index);
    if (!act_nest)
        return -1;

    switch (act->type)
    {
        case TC_ACT_PASS:
            if (vlanSubif_addAttrStr(nlh, maxlen, TCA_ACT_KIND, "gact") < 0)
                return -1;
            if (vlanSubif_addAttr32(nlh, maxlen, TCA_ACT_INDEX, (uint32_t)(act_index - 1)) < 0)
                return -1;
            act_opt_nest = vlanSubif_addAttrNest(nlh, maxlen, TCA_ACT_OPTIONS);
            if (!act_opt_nest)
                return -1;
            memset(&gact_parm, 0, sizeof(gact_parm));
            gact_parm.action = TC_ACT_OK;
            if (vlanSubif_addAttr(nlh, maxlen, TCA_GACT_PARMS, &gact_parm, sizeof(gact_parm)) < 0)
                return -1;
            vlanSubif_addAttrNestEnd(nlh, act_opt_nest);
            break;
        case TC_ACT_DROP:
            if (vlanSubif_addAttrStr(nlh, maxlen, TCA_ACT_KIND, "gact") < 0)
                return -1;
            if (vlanSubif_addAttr32(nlh, maxlen, TCA_ACT_INDEX, (uint32_t)(act_index - 1)) < 0)
                return -1;
            act_opt_nest = vlanSubif_addAttrNest(nlh, maxlen, TCA_ACT_OPTIONS);
            if (!act_opt_nest)
                return -1;
            memset(&gact_parm, 0, sizeof(gact_parm));
            gact_parm.action = TC_ACT_SHOT;
            if (vlanSubif_addAttr(nlh, maxlen, TCA_GACT_PARMS, &gact_parm, sizeof(gact_parm)) < 0)
                return -1;
            vlanSubif_addAttrNestEnd(nlh, act_opt_nest);
            break;
        case TC_ACT_CONTINUE:
            if (vlanSubif_addAttrStr(nlh, maxlen, TCA_ACT_KIND, "gact") < 0)
                return -1;
            if (vlanSubif_addAttr32(nlh, maxlen, TCA_ACT_INDEX, (uint32_t)(act_index - 1)) < 0)
                return -1;
            act_opt_nest = vlanSubif_addAttrNest(nlh, maxlen, TCA_ACT_OPTIONS);
            if (!act_opt_nest)
                return -1;
            memset(&gact_parm, 0, sizeof(gact_parm));
            gact_parm.action = TC_ACT_UNSPEC;
            if (vlanSubif_addAttr(nlh, maxlen, TCA_GACT_PARMS, &gact_parm, sizeof(gact_parm)) < 0)
                return -1;
            vlanSubif_addAttrNestEnd(nlh, act_opt_nest);
            break;
        case TC_ACT_MIRRED_MIRROR:
        case TC_ACT_MIRRED_REDIRECT:
            if (vlanSubif_addAttrStr(nlh, maxlen, TCA_ACT_KIND, "mirred") < 0)
                return -1;
            if (vlanSubif_addAttr32(nlh, maxlen, TCA_ACT_INDEX, (uint32_t)(act_index - 1)) < 0)
                return -1;
            act_opt_nest = vlanSubif_addAttrNest(nlh, maxlen, TCA_ACT_OPTIONS);
            if (!act_opt_nest)
                return -1;
            memset(&mirred_parm, 0, sizeof(mirred_parm));
            mirred_parm.ifindex = (__u32)act->target_ifindex;
            mirred_parm.action = (act->type == TC_ACT_MIRRED_MIRROR) ? TC_ACT_UNSPEC : TC_ACT_STOLEN;
            mirred_parm.eaction = (act->type == TC_ACT_MIRRED_MIRROR) ? TCA_EGRESS_MIRROR : TCA_EGRESS_REDIR;
            if (vlanSubif_addAttr(nlh, maxlen, TCA_MIRRED_PARMS, &mirred_parm, sizeof(mirred_parm)) < 0)
                return -1;
            vlanSubif_addAttrNestEnd(nlh, act_opt_nest);
            break;
        case TC_ACT_VLAN_SAVE:
            if (vlanSubif_addAttrStr(nlh, maxlen, TCA_ACT_KIND, "vlan") < 0)
                return -1;
            if (vlanSubif_addAttr32(nlh, maxlen, TCA_ACT_INDEX, (uint32_t)(act_index - 1)) < 0)
                return -1;
            act_opt_nest = vlanSubif_addAttrNest(nlh, maxlen, TCA_ACT_OPTIONS);
            if (!act_opt_nest)
                return -1;
            memset(&vlan_parm, 0, sizeof(vlan_parm));
            vlan_parm.action = TC_ACT_PIPE;
            vlan_parm.v_action = TCA_VLAN_ACT_SAVE;
            if (vlanSubif_addAttr(nlh, maxlen, TCA_VLAN_PARMS, &vlan_parm, sizeof(vlan_parm)) < 0)
                return -1;
            vlanSubif_addAttrNestEnd(nlh, act_opt_nest);
            break;
        default:
            return -1;
    }
    vlanSubif_addAttrNestEnd(nlh, act_nest);
    return 0;
}

/** Add flower match keys from spec to nlh (TCA_OPTIONS already open). */
static int vlanSubif_addFlowerMatches(struct nlmsghdr *nlh, int maxlen, const tc_flower_match_t *flower)
{
    static const uint8_t mac_mask_full[ETH_ALEN] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
    const uint8_t *dst, *mask;
    uint8_t num_vlans_u8;
    uint16_t eth_type_be, vlan_id_val;

    if (flower->dst_mac)
    {
        dst = flower->dst_mac;
        mask = flower->dst_mac_mask ? flower->dst_mac_mask : mac_mask_full;
        if (vlanSubif_addAttr(nlh, maxlen, TCA_FLOWER_KEY_ETH_DST, dst, ETH_ALEN) < 0)
            return -1;
        if (vlanSubif_addAttr(nlh, maxlen, TCA_FLOWER_KEY_ETH_DST_MASK, mask, ETH_ALEN) < 0)
            return -1;
    }
    if (flower->num_vlans >= 0)
    {
        num_vlans_u8 = (uint8_t)(flower->num_vlans > 255 ? 255 : flower->num_vlans);
        if (vlanSubif_addAttr(nlh, maxlen, TCA_FLOWER_KEY_NUM_OF_VLANS, &num_vlans_u8, sizeof(num_vlans_u8)) < 0)
            return -1;
    }
    if (flower->vlan_eth_type != 0)
    {
        eth_type_be = htons(flower->vlan_eth_type);
        if (vlanSubif_addAttr16(nlh, maxlen, TCA_FLOWER_KEY_ETH_TYPE, eth_type_be) < 0)
            return -1;
    }
    if (flower->vlan_id >= 0)
    {
        vlan_id_val = (uint16_t)(flower->vlan_id & 0xFFF);
        if (vlanSubif_addAttr16(nlh, maxlen, TCA_FLOWER_KEY_VLAN_ID, vlan_id_val) < 0)
            return -1;
    }
    return 0;
}

/** Add u32 match attributes (TCA_U32_SEL) to nlh (TCA_OPTIONS already open). */
static int vlanSubif_addU32Matches(struct nlmsghdr *nlh, int maxlen, const tc_u32_match_t *u32)
{
    char sel_buf[sizeof(struct tc_u32_sel) + sizeof(struct tc_u32_key)];
    struct tc_u32_sel *sel = (struct tc_u32_sel *)sel_buf;
    uint32_t val_be, mask_be;
    int32_t word_off;

    memset(sel_buf, 0, sizeof(sel_buf));
    sel->flags = TC_U32_TERMINAL;
    sel->nkeys = 1;
    switch (u32->key_type)
    {
        case U32_KEY_U8:
            /* u8 at byte offset: 32-bit word offset is 4-byte aligned; byte in high 8 bits when off%4==0, etc. */
            word_off = u32->key_off & ~3;
            sel->keys[0].off = word_off;
            sel->keys[0].offmask = 0;
            if ((u32->key_off & 3) == 0)
            {
                val_be = htonl((u32->key_val32 & 0xffu) << 24);
                mask_be = htonl((u32->key_mask32 & 0xffu) << 24);
            }
            else if ((u32->key_off & 3) == 1)
            {
                val_be = htonl((u32->key_val32 & 0xffu) << 16);
                mask_be = htonl((u32->key_mask32 & 0xffu) << 16);
            }
            else if ((u32->key_off & 3) == 2)
            {
                val_be = htonl((u32->key_val32 & 0xffu) << 8);
                mask_be = htonl((u32->key_mask32 & 0xffu) << 8);
            }
            else
            {
                val_be = htonl(u32->key_val32 & 0xffu);
                mask_be = htonl(u32->key_mask32 & 0xffu);
            }
            break;
        case U32_KEY_U16:
            /* u16 at byte offset: kernel uses 4-byte word offset; value in low 16 bits when off%4==2, high when off%4==0 */
            word_off = u32->key_off & ~3;
            sel->keys[0].off = word_off;
            sel->keys[0].offmask = 0;
            if ((u32->key_off & 2) != 0)
            {
                /* 16-bit at bytes [word_off+2, word_off+3] = low 16 bits of 32-bit word */
                val_be = htonl(u32->key_val32 & 0xffffu);
                mask_be = htonl(u32->key_mask32 & 0xffffu);
            }
            else
            {
                /* 16-bit at bytes [word_off, word_off+1] = high 16 bits */
                val_be = htonl((u32->key_val32 & 0xffffu) << 16);
                mask_be = htonl((u32->key_mask32 & 0xffffu) << 16);
            }
            break;
        case U32_KEY_U32:
            sel->keys[0].off = u32->key_off;
            sel->keys[0].offmask = 0;
            val_be = htonl(u32->key_val32);
            mask_be = htonl(u32->key_mask32);
            break;
        default:
            return -1;
    }
    sel->keys[0].val = val_be;
    sel->keys[0].mask = mask_be;
    if (vlanSubif_addAttr(nlh, maxlen, TCA_U32_SEL, sel_buf, (int)sizeof(sel_buf)) < 0)
        return -1;
    return 0;
}

/**
 * Common implementation: add one ingress TC filter from a rule spec.
 */
int vlanSubif_addTcFilterRule_impl(const char *lowerDevName, int prio, const tc_rule_spec_t *spec)
{
    int sock = -1;
    int ret = -EINVAL;
    int ifindex;
    int i;
    const char *kind_str;
    char buf[NETLINK_BUFSIZE];
    struct nlmsghdr *nlh;
    struct tcmsg *tcm;
    struct rtattr *options_nest, *act_nest;

    if (!lowerDevName || !spec)
        return -EINVAL;
    if (spec->num_actions < 1 || spec->num_actions > TC_MAX_ACTIONS)
        return -EINVAL;

    ifindex = if_nametoindex(lowerDevName);
    if (ifindex == 0)
        return -ENODEV;

    sock = vlanSubif_netlinkInit(buf, sizeof(buf), RTM_NEWTFILTER,
                                 NETLINK_FLAGS_CREATE, ifindex, &nlh, &tcm);
    if (sock < 0)
        return sock;

    tcm->tcm_handle = (spec->filter_type == TC_FILTER_U32) ? 0 : 1;
    tcm->tcm_info = (uint32_t)((prio << 16) | (htons(spec->protocol) & 0xFFFF));
    tcm->tcm_parent = TC_H_MAKE(TC_H_CLSACT, (spec->is_ingress != 0) ? TC_H_MIN_INGRESS : TC_H_MIN_EGRESS);

    switch (spec->filter_type)
    {
        case TC_FILTER_FLOWER:
            kind_str = "flower";
            break;
        case TC_FILTER_U32:
            kind_str = "u32";
            break;
        case TC_FILTER_MATCHALL:
            kind_str = "matchall";
            break;
        default:
            ret = -EINVAL;
            goto out;
    }

    if (vlanSubif_addAttrStr(nlh, (int)sizeof(buf), TCA_KIND, kind_str) < 0)
        goto out;
    options_nest = vlanSubif_addAttrNest(nlh, sizeof(buf), TCA_OPTIONS);
    if (!options_nest)
        goto out;

    if (spec->filter_type == TC_FILTER_FLOWER)
    {
        if (vlanSubif_addFlowerMatches(nlh, (int)sizeof(buf), &spec->flower) < 0)
            goto out;
        act_nest = vlanSubif_addAttrNest(nlh, sizeof(buf), TCA_FLOWER_ACT);
        if (!act_nest)
            goto out;
    }
    else if (spec->filter_type == TC_FILTER_U32)
    {
        if (vlanSubif_addU32Matches(nlh, (int)sizeof(buf), &spec->u32) < 0)
            goto out;
        act_nest = vlanSubif_addAttrNest(nlh, sizeof(buf), TCA_U32_ACT);
        if (!act_nest)
            goto out;
    }
    else
    {
        act_nest = vlanSubif_addAttrNest(nlh, sizeof(buf), TCA_MATCHALL_ACT);
        if (!act_nest)
            goto out;
    }

    for (i = 0; i < spec->num_actions; i++)
    {
        if (vlanSubif_addOneAction(nlh, (int)sizeof(buf), i + 1, &spec->actions[i]) < 0)
            goto out;
    }

    vlanSubif_addAttrNestEnd(nlh, act_nest);
    vlanSubif_addAttrNestEnd(nlh, options_nest);

    ret = vlanSubif_netlinkTalk(sock, nlh);

out:
    if (sock >= 0)
        close(sock);
    return ret;
}

/**
 * Add ingress tc filter (matchall, mirror to target) using raw netlink
 */
int vlanSubif_addMatchallMirrorTcRule(const char *lowerDevName, int prio, const char *targetDevName)
{
    unsigned int target_ifindex;
    tc_rule_spec_t spec = {0};

    if (!lowerDevName || !targetDevName)
        return -EINVAL;
    target_ifindex = if_nametoindex(targetDevName);
    if (target_ifindex == 0)
        return -ENODEV;

    VLANSUBIF_LOG_DEBUG("tc filter add dev %s ingress pri %d matchall action mirred egress mirror dev %s continue", lowerDevName, prio, targetDevName);
    spec.protocol = ETH_P_ALL;
    spec.is_ingress = 1;
    spec.filter_type = TC_FILTER_MATCHALL;
    spec.actions[0].type = TC_ACT_MIRRED_MIRROR;
    spec.actions[0].target_ifindex = target_ifindex;
    spec.num_actions = 1;
    return vlanSubif_addTcFilterRule_impl(lowerDevName, prio, &spec);
}

/**
 * Add ingress tc filter (matchall, redirect to target) using raw netlink
 */
int vlanSubif_addMatchallRedirectTcRule(const char *lowerDevName, int prio, const char *targetDevName)
{
    unsigned int target_ifindex;
    tc_rule_spec_t spec = {0};

    if (!lowerDevName || !targetDevName)
        return -EINVAL;
    target_ifindex = if_nametoindex(targetDevName);
    if (target_ifindex == 0)
        return -ENODEV;

    VLANSUBIF_LOG_DEBUG("tc filter add dev %s ingress pri %d matchall action mirred egress redirect dev %s", lowerDevName, prio, targetDevName);
    spec.protocol = ETH_P_ALL;
    spec.is_ingress = 1;
    spec.filter_type = TC_FILTER_MATCHALL;
    spec.actions[0].type = TC_ACT_MIRRED_REDIRECT;
    spec.actions[0].target_ifindex = target_ifindex;
    spec.num_actions = 1;
    return vlanSubif_addTcFilterRule_impl(lowerDevName, prio, &spec);
}

/**
 * Add ingress tc filter (flower dst + num_of_vlans, pass) using raw netlink
 */
int vlanSubif_addFlowerMacPassTcRule(const char *lowerDevName, int prio, const uint8_t *macAddr, int isTagged)
{
    tc_rule_spec_t spec = {0};

    if (!lowerDevName || !macAddr)
        return -EINVAL;

    spec.protocol = ETH_P_ALL;
    spec.is_ingress = 1;
    spec.filter_type = TC_FILTER_FLOWER;
    spec.flower.dst_mac = macAddr;
    spec.flower.num_vlans = isTagged? -1 : 0;
    spec.actions[0].type = TC_ACT_PASS;
    spec.num_actions = 1;
    return vlanSubif_addTcFilterRule_impl(lowerDevName, prio, &spec);
}

/**
 * Add ingress tc filter (flower unicast drop) using raw netlink
 */
int vlanSubif_addFlowerDropUnicastTcRule(const char *lowerDevName, int prio)
{
    static const uint8_t mac_zero[ETH_ALEN] = {0, 0, 0, 0, 0, 0};
    static const uint8_t mac_mask_unicast[ETH_ALEN] = {0x01, 0, 0, 0, 0, 0};
    tc_rule_spec_t spec = {0};

    if (!lowerDevName)
        return -EINVAL;

    VLANSUBIF_LOG_DEBUG("tc filter add dev %s ingress pri %d flower dst 00:00:00:00:00:00/01:00:00:00:00:00 action drop", lowerDevName, prio);
    spec.protocol = ETH_P_ALL;
    spec.is_ingress = 1;
    spec.filter_type = TC_FILTER_FLOWER;
    spec.flower.dst_mac = mac_zero;
    spec.flower.dst_mac_mask = mac_mask_unicast;
    spec.flower.num_vlans = -1;
    spec.actions[0].type = TC_ACT_DROP;
    spec.num_actions = 1;
    return vlanSubif_addTcFilterRule_impl(lowerDevName, prio, &spec);
}

/**
 * Add ingress tc filter (matchall protocol, redirect to target) using raw netlink
 */
int vlanSubif_addMatchallProtocolRedirectTcRule(const char *lowerDevName, int prio, uint16_t protocol, const char *targetDevName)
{
    unsigned int target_ifindex;
    tc_rule_spec_t spec = {0};

    if (!lowerDevName || !targetDevName)
        return -EINVAL;
    target_ifindex = if_nametoindex(targetDevName);
    if (target_ifindex == 0)
        return -ENODEV;

    VLANSUBIF_LOG_DEBUG("tc filter add dev %s ingress pri %d protocol 0x%x matchall action mirred egress redirect dev %s", lowerDevName, prio, protocol, targetDevName);
    spec.protocol = protocol;
    spec.is_ingress = 1;
    spec.filter_type = TC_FILTER_MATCHALL;
    spec.actions[0].type = TC_ACT_MIRRED_REDIRECT;
    spec.actions[0].target_ifindex = target_ifindex;
    spec.num_actions = 1;
    return vlanSubif_addTcFilterRule_impl(lowerDevName, prio, &spec);
}

/**
 * Add ingress tc filter (flower vlan_id, vlan save then pass) using raw netlink
 */
int vlanSubif_addLowerVlanTagTcRuleFlowerWithSave(const char *lowerDevName, int prio, int vlanId, int tpid)
{
    tc_rule_spec_t spec = {0};

    if (!lowerDevName)
        return -EINVAL;

    VLANSUBIF_LOG_DEBUG("tc filter add dev %s ingress pri %d protocol 0x%x flower vlan_id %d action vlan save pipe pass", lowerDevName, prio, tpid, vlanId);
    spec.protocol = tpid;
    spec.is_ingress = 1;
    spec.filter_type = TC_FILTER_FLOWER;
    spec.flower.vlan_id = vlanId;
    spec.flower.vlan_eth_type = tpid;
    spec.flower.num_vlans = -1;
    spec.actions[0].type = TC_ACT_VLAN_SAVE;
    spec.actions[1].type = TC_ACT_PASS;
    spec.num_actions = 2;
    return vlanSubif_addTcFilterRule_impl(lowerDevName, prio, &spec);
}

/**
 * Add ingress tc filter (flower vlan_id, pass) using raw netlink
 */
int vlanSubif_addFlowerVlanPassTcRule(const char *lowerDevName, int prio, int vlanId, int tpid)
{
    tc_rule_spec_t spec = {0};

    if (!lowerDevName)
        return -EINVAL;

    VLANSUBIF_LOG_DEBUG("tc filter add dev %s ingress pri %d protocol 0x%x flower vlan_id %d action pass", lowerDevName, prio, tpid, vlanId);
    spec.protocol = tpid;
    spec.is_ingress = 1;
    spec.filter_type = TC_FILTER_FLOWER;
    spec.flower.vlan_id = vlanId;
    spec.flower.vlan_eth_type = tpid;
    spec.flower.num_vlans = -1;
    spec.actions[0].type = TC_ACT_PASS;
    spec.num_actions = 1;
    return vlanSubif_addTcFilterRule_impl(lowerDevName, prio, &spec);
}
