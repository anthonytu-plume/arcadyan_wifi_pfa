/***********************************************************************
 *
 *
<:copyright-BRCM:2026:proprietary:standard

   Copyright (c) 2026 Broadcom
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
 *
 ************************************************************************/

#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <net/if.h>
#include <linux/netlink.h>
#include <linux/rtnetlink.h>

#include <amxc/amxc.h>
#include <amxc/amxc_macros.h>

#include "wifi_link.h"
#include "debug.h"
#include "keys.h"
#include "sysutil_net.h"

static int netlink_fd = -1;

int wifi_link_init(void)
{
    int rc = -1;
    struct sockaddr_nl addr;

    netlink_fd = socket(AF_NETLINK, SOCK_RAW, NETLINK_ROUTE);
    when_true_trace(netlink_fd < 0, cleanup, ERROR, "Failed to create netlink socket");

    memset(&addr, 0, sizeof(addr));
    addr.nl_family = AF_NETLINK;
    addr.nl_groups = RTMGRP_LINK;
    addr.nl_pid = getpid();
    if (0 > bind(netlink_fd, (struct sockaddr *)&addr, sizeof(addr))) {
        SAH_TRACE_ERROR("Failed to bind netlink socket");
        goto cleanup;
    }

    return 0;

cleanup:
    if (netlink_fd >= 0) {
        close(netlink_fd);
        netlink_fd = -1;
    }
    return rc;
}

int wifi_link_cleanup(void)
{
    if (netlink_fd >= 0) {
        close(netlink_fd);
        netlink_fd = -1;
    }

    return 0;
}

int wifi_link_get_netlink_fd(void)
{
    return netlink_fd;
}

void wifi_link_handle_netlink_event(int fd, cb_wifi_link_changed callback)
{
    int recv_len = 0;
    char buf[4096] = {0};

    struct iovec iov = { buf, sizeof(buf) };
    struct sockaddr_nl nl_srcAddr;
    struct msghdr msg;
    struct nlmsghdr *nl_msgHdr;

    when_false_trace(fd >= 0, exit, ERROR, "Invalid fd [%d]", fd);

    memset(&msg, 0, sizeof(struct msghdr));
    msg.msg_name = (void*)&nl_srcAddr;
    msg.msg_namelen = sizeof(nl_srcAddr);
    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;

    recv_len = recvmsg(fd, &msg, 0);
    when_false_trace(recv_len > 0, exit, ERROR, "Failed to receive netlink message");

    for (nl_msgHdr = (struct nlmsghdr*)buf; NLMSG_OK(nl_msgHdr, (unsigned int)recv_len); nl_msgHdr = NLMSG_NEXT(nl_msgHdr, recv_len))
    {
        char intfNameBuf[32];
        uint32_t flags = 0;
        memset(intfNameBuf, 0, sizeof(intfNameBuf));

        if (nl_msgHdr->nlmsg_type == NLMSG_DONE) {
            SAH_TRACEZ_INFO(ME, "Netlink message done");
            goto exit;
        }

        if (nl_msgHdr->nlmsg_type == NLMSG_ERROR) {
            SAH_TRACEZ_ERROR(ME, "Netlink message error");
            goto exit;
        }

        switch (nl_msgHdr->nlmsg_type) {
            case RTM_NEWLINK: {
                struct ifinfomsg *info = (struct ifinfomsg *) NLMSG_DATA(nl_msgHdr);
                when_failed_trace(sysUtl_getIfnameByIndex(info->ifi_index, intfNameBuf), exit, ERROR, 
                            "Failed to get interface name by index [%d]", info->ifi_index);

                flags = info->ifi_flags;
                break;
            }
            case RTM_DELLINK: {
                struct ifinfomsg *del_info = (struct ifinfomsg *) NLMSG_DATA(nl_msgHdr);
                when_failed_trace(sysUtl_getIfnameByIndex(del_info->ifi_index, intfNameBuf), exit, ERROR, 
                            "Failed to get interface name by index [%d]", del_info->ifi_index);
                flags = del_info->ifi_flags;
                break;
            }
            default:
                SAH_TRACEZ_ERROR(ME, "Got unexpected netlink message type [%d, len=%d]", nl_msgHdr->nlmsg_type, nl_msgHdr->nlmsg_len);
                break;
        }

        if (strncmp(intfNameBuf, "wl", 2) == 0 && flags != 0) {
            if (callback != NULL) {
                callback(intfNameBuf, flags & IFF_RUNNING);
            }
        }
    }

exit:
    return;
}
