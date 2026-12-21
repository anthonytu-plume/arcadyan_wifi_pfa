/******************************************************************************
 *
 * <:copyright-BRCM:2026:proprietary:standard
 *
 *    Copyright (c) 2026 Broadcom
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
 *****************************************************************************/

/*
 * ethoam_netlink.c -- rtnetlink link-state monitor.
 *
 * Link fault and dying gasp cannot be derived from the raw socket alone, so a
 * NETLINK_ROUTE socket subscribed to RTNLGRP_LINK joins the epoll set and
 * RTM_NEWLINK / RTM_DELLINK drive the link fault flag and re-arm discovery.
 */
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>

#include <linux/netlink.h>
#include <linux/rtnetlink.h>
#include <net/if.h>
#include <sys/socket.h>

#include "ethoam_3ah.h"
#include "ethoam_common.h"
#include "ethoam_netlink.h"

static int g_nl_fd = -1;

int ethoam_netlink_init(void)
{
    struct sockaddr_nl sa;

    if (g_nl_fd >= 0) {
        return g_nl_fd;
    }
    g_nl_fd = socket(AF_NETLINK, SOCK_RAW | SOCK_CLOEXEC, NETLINK_ROUTE);
    if (g_nl_fd < 0) {
        ETHOAM_ERR("netlink socket: %s", strerror(errno));
        return -1;
    }

    memset(&sa, 0, sizeof(sa));
    sa.nl_family = AF_NETLINK;
    sa.nl_groups = RTMGRP_LINK;
    if (bind(g_nl_fd, (struct sockaddr *)&sa, sizeof(sa)) != 0) {
        ETHOAM_ERR("netlink bind: %s", strerror(errno));
        close(g_nl_fd);
        g_nl_fd = -1;
        return -1;
    }
    if (fcntl(g_nl_fd, F_SETFL, O_NONBLOCK) != 0) {
        ETHOAM_WARN("netlink O_NONBLOCK: %s", strerror(errno));
    }
    return g_nl_fd;
}

int ethoam_netlink_fd(void)
{
    return g_nl_fd;
}

void ethoam_netlink_fini(void)
{
    if (g_nl_fd >= 0) {
        close(g_nl_fd);
        g_nl_fd = -1;
    }
}

static void nl_handle_link(const struct nlmsghdr *nh)
{
    const struct ifinfomsg *ifi = (const struct ifinfomsg *)NLMSG_DATA(nh);
    const struct rtattr    *rta;
    int                     rlen;
    const char             *name = NULL;
    char                    ifname[IFNAMSIZ];
    int                     up;

    rlen = (int)(nh->nlmsg_len - NLMSG_LENGTH(sizeof(*ifi)));
    for (rta = IFLA_RTA(ifi); RTA_OK(rta, rlen);
         rta = RTA_NEXT(rta, rlen)) {
        if (rta->rta_type == IFLA_IFNAME) {
            size_t plen = RTA_PAYLOAD(rta);

            /* Do not trust the attribute to be NUL terminated. */
            if (plen >= sizeof(ifname)) {
                plen = sizeof(ifname) - 1;
            }
            memset(ifname, 0, sizeof(ifname));
            (void)memcpy_s(ifname, sizeof(ifname), RTA_DATA(rta), plen);
            name = ifname;
        }
    }
    if (name == NULL) {
        return;
    }

    /* IFF_RUNNING is the carrier state; IFF_UP alone only means administered
     * up, which does not clear a link fault. */
    up = (nh->nlmsg_type == RTM_NEWLINK &&
          (ifi->ifi_flags & IFF_RUNNING) != 0) ? 1 : 0;
    ethoam_3ah_link_change(name, up);
}

void ethoam_netlink_read(void)
{
    uint8_t buf[8192];

    for (;;) {
        struct nlmsghdr *nh;
        ssize_t          got;
        int              len;

        got = recv(g_nl_fd, buf, sizeof(buf), 0);
        if (got <= 0) {
            return;
        }
        len = (int)got;
        for (nh = (struct nlmsghdr *)buf; NLMSG_OK(nh, (unsigned)len);
             nh = NLMSG_NEXT(nh, len)) {
            if (nh->nlmsg_type == NLMSG_DONE) {
                return;
            }
            if (nh->nlmsg_type == RTM_NEWLINK ||
                nh->nlmsg_type == RTM_DELLINK) {
                nl_handle_link(nh);
            }
        }
    }
}
