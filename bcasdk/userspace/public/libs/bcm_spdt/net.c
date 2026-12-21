/*
<:copyright-BRCM:2026:DUAL/GPL:standard

   Copyright (c) 2026 Broadcom
   All Rights Reserved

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
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "genutil_bcmstdlib_s.h"
#include <errno.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <dirent.h>
#include <linux/rtnetlink.h>
#include <linux/neighbour.h>
#include <spdt_defs.h>
#include <tcpspdtest_defs.h>
#include "spdt_int.h"

#ifndef AF_BRIDGE
#define AF_BRIDGE 7
#endif

/* ================================================================
 * Physical egress NIC derivation via Netlink (RTNETLINK + bridge FDB)
 *
 * Algorithm:
 *   1. RTM_GETROUTE  → logical egress ifindex + optional gateway IP
 *   2. RTM_GETNEIGH  → MAC of the next-hop (gateway or server itself)
 *   3. Per-virtual-layer loop:
 *        a. If device is a bridge  → RTM_GETNEIGH AF_BRIDGE dump to find
 *           the exact bridge port that carries the gateway MAC (FDB lookup)
 *        b. Otherwise             → sysfs lower_* first entry (VLAN, bond …)
 *        Repeat until a leaf device with no lower_* entries is reached.
 *   If ARP is not yet populated the MAC lookup returns -1; the loop then
 *   falls back to "first lower_*" at every virtual level (old behaviour).
 * ================================================================ */

#define SPDT_NL_BUFSZ (32 * 1024)

#ifdef SPDT_DBG_PRINT
#define SPDT_IFNAME_DBG(fmt, ...) printf("spdt_ifname: " fmt "\n", ##__VA_ARGS__)
#else
#define SPDT_IFNAME_DBG(fmt, ...)
#endif

static const char *spdt_fmt_ip(const struct sockaddr_storage *ss, char *buf, size_t len)
{
    if (ss->ss_family == AF_INET)
        inet_ntop(AF_INET,  &((const struct sockaddr_in  *)ss)->sin_addr,  buf, len);
    else if (ss->ss_family == AF_INET6)
        inet_ntop(AF_INET6, &((const struct sockaddr_in6 *)ss)->sin6_addr, buf, len);
    else
        snprintf(buf, len, "<unknown af %d>", ss->ss_family);
    return buf;
}

/* Append a Netlink attribute to message nlh (buffer of total size bufsz). */
static void spdt_addattr(struct nlmsghdr *nlh, size_t bufsz,
                          int type, const void *data, int dlen)
{
    struct rtattr *rta;
    int rta_len = RTA_LENGTH(dlen);

    if (NLMSG_ALIGN(nlh->nlmsg_len) + RTA_ALIGN(rta_len) > bufsz)
        return;
    rta = (struct rtattr *)((char *)nlh + NLMSG_ALIGN(nlh->nlmsg_len));
    rta->rta_type = type;
    rta->rta_len  = rta_len;
    if (dlen)
        (void)memcpy_s(RTA_DATA(rta), (size_t)RTA_PAYLOAD(rta), data, (size_t)dlen);
    nlh->nlmsg_len = NLMSG_ALIGN(nlh->nlmsg_len) + RTA_ALIGN(rta_len);
}

/* Open and bind a NETLINK_ROUTE socket. Returns fd or -1. */
static int spdt_nl_open(void)
{
    struct sockaddr_nl sa = {};
    int fd;

    sa.nl_family = AF_NETLINK;
    fd = socket(AF_NETLINK, SOCK_RAW | SOCK_CLOEXEC, NETLINK_ROUTE);
    if (fd < 0)
        return -1;
    if (bind(fd, (struct sockaddr *)&sa, sizeof(sa)) < 0)
    {
        close(fd);
        return -1;
    }
    return fd;
}

/* Receive one Netlink response datagram. Returns byte count or -1. */
static int spdt_nl_recv_one(int fd, char *buf, size_t buf_len)
{
    int n = recv(fd, buf, buf_len, 0);
    return (n < 0) ? -1 : n;
}

/* Receive all Netlink dump responses until NLMSG_DONE / NLMSG_ERROR.
 * Returns total bytes buffered or -1. */
static int spdt_nl_recv_dump(int fd, char *buf, size_t buf_len)
{
    int total = 0;

    while ((size_t)total < buf_len)
    {
        int n = recv(fd, buf + total, buf_len - total, 0);
        if (n <= 0)
            return (total > 0) ? total : -1;
        total += n;

        /* Scan this chunk for a terminal marker */
        struct nlmsghdr *h = (struct nlmsghdr *)(buf + total - n);
        int rem = n;
        while (NLMSG_OK(h, (unsigned)rem))
        {
            if (h->nlmsg_type == NLMSG_DONE || h->nlmsg_type == NLMSG_ERROR)
                return total;
            h = NLMSG_NEXT(h, rem);
        }
    }
    return total;
}

/* ---- L3: RTM_GETROUTE ---- */

static int spdt_route_get(int fd, const struct sockaddr_storage *dst,
                           int *oif_out, struct sockaddr_storage *gw_out)
{
    char reqbuf[128] = {};
    char *respbuf;
    struct nlmsghdr *nlh = (struct nlmsghdr *)reqbuf;
    struct rtmsg    *rtm;
    int af       = dst->ss_family;
    int addr_len = (af == AF_INET6) ? 16 : 4;
    const void *addr = (af == AF_INET6)
        ? (const void *)&((const struct sockaddr_in6 *)dst)->sin6_addr
        : (const void *)&((const struct sockaddr_in  *)dst)->sin_addr;
    int n;
    int ret = -1;

    respbuf = malloc(SPDT_NL_BUFSZ);
    if (!respbuf)
        return -1;

    nlh->nlmsg_type  = RTM_GETROUTE;
    nlh->nlmsg_flags = NLM_F_REQUEST;
    nlh->nlmsg_seq   = 1;
    nlh->nlmsg_len   = NLMSG_LENGTH(sizeof(struct rtmsg));
    rtm = NLMSG_DATA(nlh);
    rtm->rtm_family  = af;
    rtm->rtm_dst_len = (af == AF_INET6) ? 128 : 32;
    spdt_addattr(nlh, sizeof(reqbuf), RTA_DST, addr, addr_len);

    if (send(fd, reqbuf, nlh->nlmsg_len, 0) < 0)
    {
        SPDT_IFNAME_DBG("route_get: send failed errno=%d", errno);
        goto out;
    }
    n = spdt_nl_recv_one(fd, respbuf, SPDT_NL_BUFSZ);
    if (n < (int)sizeof(struct nlmsghdr))
    {
        SPDT_IFNAME_DBG("route_get: recv failed n=%d errno=%d", n, errno);
        goto out;
    }

    *oif_out = 0;
    if (gw_out)
        memset(gw_out, 0, sizeof(*gw_out));

    nlh = (struct nlmsghdr *)respbuf;
    while (NLMSG_OK(nlh, (unsigned)n))
    {
        struct rtmsg  *r;
        struct rtattr *rta;
        int            rlen;

        if (nlh->nlmsg_type == NLMSG_ERROR || nlh->nlmsg_type == NLMSG_DONE)
        {
            SPDT_IFNAME_DBG("route_get: got NLMSG_ERROR/DONE");
            break;
        }
        if (nlh->nlmsg_type != RTM_NEWROUTE)
        {
            nlh = NLMSG_NEXT(nlh, n);
            continue;
        }
        r    = NLMSG_DATA(nlh);
        rta  = (struct rtattr *)((char *)r + NLMSG_ALIGN(sizeof(*r)));
        rlen = nlh->nlmsg_len - NLMSG_SPACE(sizeof(*r));

        for (; RTA_OK(rta, rlen); rta = RTA_NEXT(rta, rlen))
        {
            if (rta->rta_type == RTA_OIF)
                *oif_out = *(int *)RTA_DATA(rta);
            if (rta->rta_type == RTA_GATEWAY && gw_out)
            {
                if (af == AF_INET)
                {
                    struct sockaddr_in *g = (struct sockaddr_in *)gw_out;
                    g->sin_family = AF_INET;
                    (void)memcpy_s(&g->sin_addr, sizeof(g->sin_addr), RTA_DATA(rta), 4);
                }
                else
                {
                    struct sockaddr_in6 *g = (struct sockaddr_in6 *)gw_out;
                    g->sin6_family = AF_INET6;
                    (void)memcpy_s(&g->sin6_addr, sizeof(g->sin6_addr), RTA_DATA(rta), 16);
                }
            }
        }
        if (*oif_out > 0)
        {
            char oif_name[IFNAMSIZ] = "<unknown>";
            char gw_str[INET6_ADDRSTRLEN] = "none";
            if_indextoname(*oif_out, oif_name);
            if (gw_out && gw_out->ss_family != AF_UNSPEC)
                spdt_fmt_ip(gw_out, gw_str, sizeof(gw_str));
            SPDT_IFNAME_DBG("route_get: oif=%s (idx=%d) gateway=%s",
                            oif_name, *oif_out, gw_str);
            ret = 0;
            goto out;
        }
        goto out;
    }
    SPDT_IFNAME_DBG("route_get: no RTM_NEWROUTE in response");
out:
    free(respbuf);
    return ret;
}

/* ---- L2: RTM_GETNEIGH (ARP/NDP) ---- */

static int spdt_neigh_get_mac(int fd, int ifidx,
                               const struct sockaddr_storage *ip,
                               uint8_t mac_out[6])
{
    char reqbuf[128] = {};
    char *respbuf;
    struct nlmsghdr *nlh = (struct nlmsghdr *)reqbuf;
    struct ndmsg    *ndm;
    int af       = ip->ss_family;
    int addr_len = (af == AF_INET6) ? 16 : 4;
    const void *addr = (af == AF_INET6)
        ? (const void *)&((const struct sockaddr_in6 *)ip)->sin6_addr
        : (const void *)&((const struct sockaddr_in  *)ip)->sin_addr;
    int n;
    int ret = -1;

    respbuf = malloc(SPDT_NL_BUFSZ);
    if (!respbuf)
        return -1;

    {
        char ip_str[INET6_ADDRSTRLEN];
        char ifname[IFNAMSIZ] = "<unknown>";
        if_indextoname(ifidx, ifname);
        SPDT_IFNAME_DBG("neigh_get_mac: looking up %s on %s (ifidx=%d)",
                        spdt_fmt_ip(ip, ip_str, sizeof(ip_str)), ifname, ifidx);
    }

    nlh->nlmsg_type  = RTM_GETNEIGH;
    nlh->nlmsg_flags = NLM_F_REQUEST;
    nlh->nlmsg_seq   = 2;
    nlh->nlmsg_len   = NLMSG_LENGTH(sizeof(struct ndmsg));
    ndm = NLMSG_DATA(nlh);
    ndm->ndm_family  = af;
    ndm->ndm_ifindex = ifidx;
    spdt_addattr(nlh, sizeof(reqbuf), NDA_DST, addr, addr_len);

    if (send(fd, reqbuf, nlh->nlmsg_len, 0) < 0)
    {
        SPDT_IFNAME_DBG("neigh_get_mac: send failed errno=%d", errno);
        goto out;
    }
    n = spdt_nl_recv_one(fd, respbuf, SPDT_NL_BUFSZ);
    if (n < (int)sizeof(struct nlmsghdr))
    {
        SPDT_IFNAME_DBG("neigh_get_mac: recv failed n=%d errno=%d", n, errno);
        goto out;
    }

    nlh = (struct nlmsghdr *)respbuf;
    while (NLMSG_OK(nlh, (unsigned)n))
    {
        struct ndmsg  *r;
        struct rtattr *rta;
        int            rlen;

        if (nlh->nlmsg_type == NLMSG_ERROR || nlh->nlmsg_type == NLMSG_DONE)
        {
            SPDT_IFNAME_DBG("neigh_get_mac: got NLMSG_ERROR/DONE (ARP not cached?)");
            break;
        }
        if (nlh->nlmsg_type != RTM_NEWNEIGH)
        {
            nlh = NLMSG_NEXT(nlh, n);
            continue;
        }
        r    = NLMSG_DATA(nlh);
        rta  = (struct rtattr *)((char *)r + NLMSG_ALIGN(sizeof(*r)));
        rlen = nlh->nlmsg_len - NLMSG_SPACE(sizeof(*r));

        for (; RTA_OK(rta, rlen); rta = RTA_NEXT(rta, rlen))
        {
            if (rta->rta_type == NDA_LLADDR && RTA_PAYLOAD(rta) == 6)
            {
                (void)memcpy_s(mac_out, 6, RTA_DATA(rta), 6);
                SPDT_IFNAME_DBG("neigh_get_mac: MAC=%02x:%02x:%02x:%02x:%02x:%02x",
                                mac_out[0], mac_out[1], mac_out[2],
                                mac_out[3], mac_out[4], mac_out[5]);
                ret = 0;
                goto out;
            }
        }
        nlh = NLMSG_NEXT(nlh, n);
    }
    SPDT_IFNAME_DBG("neigh_get_mac: MAC not found");
out:
    free(respbuf);
    return ret;
}

/* ---- Bridge helpers ---- */

/* Return 1 if ifname has a /sys/class/net/<ifname>/bridge directory. */
static int spdt_is_bridge(const char *ifname)
{
    char path[256];
    struct stat st;

    snprintf(path, sizeof(path), "/sys/class/net/%s/bridge", ifname);
    return (stat(path, &st) == 0 && S_ISDIR(st.st_mode));
}

/* Dump the AF_BRIDGE FDB and return the ifindex of the port that has 'mac'.
 * Returns > 0 on success, -1 if not found. */
static int spdt_bridge_fdb_find_port(int fd, int bridge_ifidx, const uint8_t mac[6])
{
    char reqbuf[64] = {};
    char *respbuf;
    struct nlmsghdr *nlh = (struct nlmsghdr *)reqbuf;
    struct ndmsg    *ndm;
    int n, port_ifidx = -1;

    {
        char br_name[IFNAMSIZ] = "<unknown>";
        if_indextoname(bridge_ifidx, br_name);
        SPDT_IFNAME_DBG("fdb_find_port: bridge=%s (ifidx=%d) looking for MAC=%02x:%02x:%02x:%02x:%02x:%02x",
                        br_name, bridge_ifidx,
                        mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    }

    respbuf = malloc(SPDT_NL_BUFSZ);
    if (!respbuf)
        return -1;

    nlh->nlmsg_type  = RTM_GETNEIGH;
    nlh->nlmsg_flags = NLM_F_REQUEST | NLM_F_DUMP;
    nlh->nlmsg_seq   = 3;
    nlh->nlmsg_len   = NLMSG_LENGTH(sizeof(struct ndmsg));
    ndm = NLMSG_DATA(nlh);
    ndm->ndm_family  = AF_BRIDGE;
    ndm->ndm_ifindex = bridge_ifidx;

    if (send(fd, reqbuf, nlh->nlmsg_len, 0) < 0)
    {
        SPDT_IFNAME_DBG("fdb_find_port: send failed errno=%d", errno);
        goto out;
    }
    n = spdt_nl_recv_dump(fd, respbuf, SPDT_NL_BUFSZ);
    if (n < (int)sizeof(struct nlmsghdr))
    {
        SPDT_IFNAME_DBG("fdb_find_port: recv_dump failed n=%d errno=%d", n, errno);
        goto out;
    }

    nlh = (struct nlmsghdr *)respbuf;
    while (NLMSG_OK(nlh, (unsigned)n) && port_ifidx < 0)
    {
        struct ndmsg  *r;
        struct rtattr *rta;
        int            rlen;
        uint8_t        emac[6] = {};

        if (nlh->nlmsg_type == NLMSG_DONE || nlh->nlmsg_type == NLMSG_ERROR)
            break;
        if (nlh->nlmsg_type != RTM_NEWNEIGH)
        {
            nlh = NLMSG_NEXT(nlh, n);
            continue;
        }
        r    = NLMSG_DATA(nlh);
        rta  = (struct rtattr *)((char *)r + NLMSG_ALIGN(sizeof(*r)));
        rlen = nlh->nlmsg_len - NLMSG_SPACE(sizeof(*r));

        for (; RTA_OK(rta, rlen); rta = RTA_NEXT(rta, rlen))
        {
            if (rta->rta_type == NDA_LLADDR && RTA_PAYLOAD(rta) == 6)
                (void)memcpy_s(emac, sizeof(emac), RTA_DATA(rta), 6);
        }

        {
            char port_name[IFNAMSIZ] = "<unknown>";
            if_indextoname(r->ndm_ifindex, port_name);
            SPDT_IFNAME_DBG("fdb_find_port:   entry port=%s MAC=%02x:%02x:%02x:%02x:%02x:%02x%s",
                            port_name,
                            emac[0], emac[1], emac[2], emac[3], emac[4], emac[5],
                            (memcmp(emac, mac, 6) == 0) ? " <-- MATCH" : "");
        }

        /* Match MAC; skip the bridge's own entry (ifidx == bridge_ifidx) */
        if (memcmp(emac, mac, 6) == 0 && r->ndm_ifindex != bridge_ifidx &&
            r->ndm_ifindex != 0)
            port_ifidx = r->ndm_ifindex;

        nlh = NLMSG_NEXT(nlh, n);
    }

    if (port_ifidx > 0)
    {
        char port_name[IFNAMSIZ] = "<unknown>";
        if_indextoname(port_ifidx, port_name);
        SPDT_IFNAME_DBG("fdb_find_port: result port=%s (ifidx=%d)", port_name, port_ifidx);
    }
    else
    {
        SPDT_IFNAME_DBG("fdb_find_port: MAC not found in FDB");
    }

out:
    free(respbuf);
    return port_ifidx;
}

/* ---- sysfs lower_* (VLAN, bond, …) ---- */

/* Return the first lower_* device name for ifname, or empty string. */
static void spdt_sysfs_first_lower(const char *ifname, char *out, size_t out_len)
{
    char path[256];
    DIR *dir;
    struct dirent *e;

    out[0] = '\0';
    snprintf(path, sizeof(path), "/sys/class/net/%s", ifname);
    dir = opendir(path);
    if (!dir)
        return;
    while ((e = readdir(dir)) != NULL)
    {
        if (strncmp(e->d_name, "lower_", 6) == 0)
        {
            (void)strlcpy(out, e->d_name + 6, out_len);
            break;
        }
    }
    closedir(dir);
}

/* ---- Public entry point ---- */

/* Derive the physical egress interface name for server_addr and write it
 * into if_name[0..if_name_len-1].
 * No-op if if_name is already set, so the kernel fallback still fires
 * when userspace has no routing information yet (e.g. server-side flows). */
void net_get_lowest_ifname(const struct sockaddr_storage *server_addr,
                            char *if_name, size_t if_name_len)
{
    int nl_fd = -1;
    int oif_idx = 0;
    struct sockaddr_storage gw = {};
    uint8_t peer_mac[6] = {};
    int have_mac = 0;
    char cur_if[IFNAMSIZ] = {};
    int depth;

    if (!if_name || if_name[0])
        return;
    if (!server_addr || server_addr->ss_family == AF_UNSPEC)
        return;

    {
        char srv_str[INET6_ADDRSTRLEN];
        SPDT_IFNAME_DBG("fill_ifname: server_addr=%s",
                        spdt_fmt_ip(server_addr, srv_str, sizeof(srv_str)));
    }

    nl_fd = spdt_nl_open();
    if (nl_fd < 0)
    {
        SPDT_IFNAME_DBG("fill_ifname: failed to open netlink socket errno=%d", errno);
        return;
    }

    /* Step 1: L3 — find egress interface and gateway */
    if (spdt_route_get(nl_fd, server_addr, &oif_idx, &gw) < 0 || oif_idx <= 0)
    {
        SPDT_IFNAME_DBG("fill_ifname: route lookup failed");
        goto out;
    }
    if (!if_indextoname(oif_idx, cur_if))
    {
        SPDT_IFNAME_DBG("fill_ifname: if_indextoname(%d) failed", oif_idx);
        goto out;
    }
    SPDT_IFNAME_DBG("fill_ifname: step1 logical egress='%s'", cur_if);

    /* Step 2: L2 — resolve next-hop MAC (gateway if routed, else server) */
    {
        const struct sockaddr_storage *peer_ip =
            (gw.ss_family != AF_UNSPEC) ? &gw : server_addr;
        have_mac = (spdt_neigh_get_mac(nl_fd, oif_idx, peer_ip, peer_mac) == 0);
        SPDT_IFNAME_DBG("fill_ifname: step2 have_mac=%d", have_mac);
    }

    /* Steps 3 & 4: descend through virtual layers */
    for (depth = 0; depth < 8; depth++)
    {
        char lower[IFNAMSIZ] = {};

        SPDT_IFNAME_DBG("fill_ifname: step3+4 depth=%d cur_if='%s' is_bridge=%d",
                        depth, cur_if, spdt_is_bridge(cur_if));

        if (have_mac && spdt_is_bridge(cur_if))
        {
            /* Bridge: use FDB to identify the exact egress port */
            int port = spdt_bridge_fdb_find_port(nl_fd, if_nametoindex(cur_if),
                                                  peer_mac);
            if (port > 0 && if_indextoname(port, cur_if))
            {
                SPDT_IFNAME_DBG("fill_ifname: bridge FDB hit -> port='%s'", cur_if);
                continue; /* port may itself be a VLAN/bond, keep descending */
            }
            SPDT_IFNAME_DBG("fill_ifname: bridge FDB miss, falling back to sysfs lower");
        }

        /* VLAN, bond, PPPoE, or bridge-with-no-FDB-hit: take first lower_* */
        spdt_sysfs_first_lower(cur_if, lower, sizeof(lower));
        if (!lower[0])
        {
            SPDT_IFNAME_DBG("fill_ifname: no lower_* -> '%s' is physical leaf", cur_if);
            break;
        }
        SPDT_IFNAME_DBG("fill_ifname: sysfs lower '%s' -> '%s'", cur_if, lower);
        (void)strlcpy(cur_if, lower, sizeof(cur_if));
    }

    (void)strlcpy(if_name, cur_if, if_name_len);
    SPDT_IFNAME_DBG("fill_ifname: result if_name='%s'", if_name);

out:
    if (nl_fd >= 0)
        close(nl_fd);
}
