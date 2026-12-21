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
 * ethoam_socket.c -- AF_PACKET receive/transmit path.
 *
 * This is the only module that converts between ethoam_l2_ctx_t and wire
 * bytes, so every protocol engine sees a tag-agnostic PDU pointer regardless
 * of whether the frame was untagged, 802.1Q or QinQ, and regardless of
 * whether the tag arrived in band or out of band.
 */
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <arpa/inet.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>

#include <linux/filter.h>
#include <linux/if_ether.h>
#include <linux/if_packet.h>
#include <linux/net_tstamp.h>
#include <linux/sockios.h>

#include "ethoam_common.h"
#include "ethoam_socket.h"

#ifndef PACKET_AUXDATA
#define PACKET_AUXDATA 8
#endif
#ifndef TP_STATUS_VLAN_VALID
#define TP_STATUS_VLAN_VALID (1 << 4)
#endif
#ifndef TP_STATUS_VLAN_TPID_VALID
#define TP_STATUS_VLAN_TPID_VALID (1 << 6)
#endif

/*
 * jt/jf are relative to the next instruction: target = index + 1 + offset.
 * PASS = 13, DROP = 14.
 *
 * The program inspects frame bytes only.  That is sufficient for both tag
 * models: when the kernel or the netdev strips the VLAN tag, the tag is
 * delivered out of band and offset 12 already holds the inner EtherType, so
 * the untagged arm matches; when the tag is in band, offset 12 holds the TPID
 * and the tagged arms reload the accumulator at offsets 16 and 20.
 */
struct sock_filter ethoam_bpf_qinq_code[] = {
    /* 00 */ BPF_STMT(BPF_LD  | BPF_H   | BPF_ABS, 12),          /* outer EtherType/TPID */
    /* 01 */ BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, 0x8809, 11, 0), /* -> PASS */
    /* 02 */ BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, 0x8902, 10, 0), /* -> PASS */
    /* 03 */ BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, 0x8100,  1, 0), /* -> 05 */
    /* 04 */ BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, 0x88A8,  0, 9), /* -> 05 / DROP */
    /* 05 */ BPF_STMT(BPF_LD  | BPF_H   | BPF_ABS, 16),          /* after one tag */
    /* 06 */ BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, 0x8809,  6, 0), /* -> PASS */
    /* 07 */ BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, 0x8902,  5, 0), /* -> PASS */
    /* 08 */ BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, 0x8100,  1, 0), /* -> 10 */
    /* 09 */ BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, 0x88A8,  0, 4), /* -> 10 / DROP */
    /* 10 */ BPF_STMT(BPF_LD  | BPF_H   | BPF_ABS, 20),          /* after two tags */
    /* 11 */ BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, 0x8809,  1, 0), /* -> PASS */
    /* 12 */ BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, 0x8902,  0, 1), /* -> PASS / DROP */
    /* 13 */ BPF_STMT(BPF_RET | BPF_K, 0xFFFFFFFFu),             /* PASS whole frame */
    /* 14 */ BPF_STMT(BPF_RET | BPF_K, 0)                        /* DROP */
};

const int ethoam_bpf_qinq_len =
    (int)(sizeof(ethoam_bpf_qinq_code) / sizeof(ethoam_bpf_qinq_code[0]));

static ethoam_sock_t g_sock[ETHOAM_MAX_SOCK];

/* ------------------------------------------------------------------------- */
/* Setup helpers                                                             */
/* ------------------------------------------------------------------------- */

static int sock_mr(ethoam_sock_t *s, int cmd, int type, const uint8_t *addr)
{
    struct packet_mreq mr;

    memset(&mr, 0, sizeof(mr));
    mr.mr_ifindex = s->ifindex;
    mr.mr_type    = (unsigned short)type;
    if (addr != NULL) {
        mr.mr_alen = 6;
        (void)memcpy_s(mr.mr_address, sizeof(mr.mr_address), addr, 6);
    }
    return setsockopt(s->fd, SOL_PACKET, cmd, &mr, sizeof(mr));
}

/*
 * When ifname is a VLAN sub-interface the kernel has already consumed one tag
 * level.  Discovering that VLAN lets start() reject a -v or -w value that
 * would double-tag the frame (specification section 6.2).
 */
static int sock_detect_subif_vlan(const char *ifname)
{
    const char *dot = strrchr(ifname, '.');
    long        v;

    if (dot == NULL || dot[1] == '\0') {
        return -1;
    }
    if (ethoam_parse_int(dot + 1, 0, 4094, &v) != 0) {
        return -1;
    }
    return (int)v;
}

static int sock_open(ethoam_sock_t *s, const char *ifname)
{
    struct sockaddr_ll sll;
    struct ifreq       ifr;
    struct sock_fprog  prog;
    int                on = 1;
    int                tsflags;

    memset(s, 0, sizeof(*s));
    s->fd = -1;

    s->fd = socket(AF_PACKET, SOCK_RAW | SOCK_CLOEXEC, 0);
    if (s->fd < 0) {
        ETHOAM_ERR("socket(AF_PACKET): %s", strerror(errno));
        return -1;
    }
    (void)fcntl(s->fd, F_SETFD, FD_CLOEXEC);

    memset(&ifr, 0, sizeof(ifr));
    snprintf(ifr.ifr_name, IFNAMSIZ, "%s", ifname);
    if (ioctl(s->fd, SIOCGIFINDEX, &ifr) != 0) {
        ETHOAM_ERR("SIOCGIFINDEX %s: %s", ifname, strerror(errno));
        close(s->fd);
        s->fd = -1;
        return -1;
    }
    s->ifindex = ifr.ifr_ifindex;

    memset(&ifr, 0, sizeof(ifr));
    snprintf(ifr.ifr_name, IFNAMSIZ, "%s", ifname);
    if (ioctl(s->fd, SIOCGIFHWADDR, &ifr) == 0) {
        (void)memcpy_s(s->mac, sizeof(s->mac), ifr.ifr_hwaddr.sa_data, 6);
    }

    /*
     * Attach the filter before binding so frames that arrive between the two
     * calls cannot slip past it.
     */
    prog.len    = (unsigned short)ethoam_bpf_qinq_len;
    prog.filter = ethoam_bpf_qinq_code;
    if (setsockopt(s->fd, SOL_SOCKET, SO_ATTACH_FILTER,
                   &prog, sizeof(prog)) != 0) {
        /* Without the filter every frame on the wire reaches user space. */
        ETHOAM_ERR("SO_ATTACH_FILTER: %s", strerror(errno));
        close(s->fd);
        s->fd = -1;
        return -1;
    }

    memset(&sll, 0, sizeof(sll));
    sll.sll_family   = AF_PACKET;
    sll.sll_protocol = htons(ETH_P_ALL);
    sll.sll_ifindex  = s->ifindex;
    if (bind(s->fd, (struct sockaddr *)&sll, sizeof(sll)) != 0) {
        ETHOAM_ERR("bind %s: %s", ifname, strerror(errno));
        close(s->fd);
        s->fd = -1;
        return -1;
    }

    if (setsockopt(s->fd, SOL_PACKET, PACKET_AUXDATA, &on, sizeof(on)) != 0) {
        ETHOAM_WARN("PACKET_AUXDATA unavailable: %s", strerror(errno));
    }
    if (setsockopt(s->fd, SOL_SOCKET, SO_TIMESTAMPNS, &on, sizeof(on)) != 0) {
        ETHOAM_WARN("SO_TIMESTAMPNS unavailable: %s", strerror(errno));
    }

    /*
     * Reading the clock inside the daemon adds far more jitter than the delay
     * being measured, so transmit timestamps are taken by the kernel and read
     * back from the error queue.  Failure here is not fatal: the delay result
     * is then reported with ts=sw.
     */
    tsflags = SOF_TIMESTAMPING_TX_SOFTWARE | SOF_TIMESTAMPING_SOFTWARE |
              SOF_TIMESTAMPING_OPT_ID | SOF_TIMESTAMPING_OPT_TSONLY;
    if (setsockopt(s->fd, SOL_SOCKET, SO_TIMESTAMPING,
                   &tsflags, sizeof(tsflags)) == 0) {
        s->ts_tx_ok = 1;
    } else {
        ETHOAM_WARN("SO_TIMESTAMPING unavailable: %s", strerror(errno));
    }

    /* Normal operation needs no promiscuous mode: join the reserved groups. */
    (void)sock_mr(s, PACKET_ADD_MEMBERSHIP, PACKET_MR_MULTICAST,
                  ethoam_mac_slow);

    if (fcntl(s->fd, F_SETFL, O_NONBLOCK) != 0) {
        ETHOAM_WARN("O_NONBLOCK: %s", strerror(errno));
    }

    snprintf(s->ifname, sizeof(s->ifname), "%s", ifname);
    s->subif_vlan = sock_detect_subif_vlan(ifname);
    s->in_use     = 1;
    s->refcnt     = 0;
    return 0;
}

ethoam_sock_t *ethoam_sock_acquire(const char *ifname)
{
    int i;
    int free_slot = -1;

    for (i = 0; i < ETHOAM_MAX_SOCK; i++) {
        if (g_sock[i].in_use &&
            strcmp(g_sock[i].ifname, ifname) == 0) {
            g_sock[i].refcnt++;
            return &g_sock[i];
        }
        if (!g_sock[i].in_use && free_slot < 0) {
            free_slot = i;
        }
    }
    if (free_slot < 0) {
        ETHOAM_ERR("no free socket slot for %s", ifname);
        return NULL;
    }
    if (sock_open(&g_sock[free_slot], ifname) != 0) {
        return NULL;
    }
    g_sock[free_slot].refcnt = 1;
    return &g_sock[free_slot];
}

void ethoam_sock_release(ethoam_sock_t *s)
{
    if (s == NULL || !s->in_use) {
        return;
    }
    if (--s->refcnt > 0) {
        return;
    }
    if (s->fd >= 0) {
        close(s->fd);
    }
    memset(s, 0, sizeof(*s));
    s->fd = -1;
}

int ethoam_sock_count(void)
{
    return ETHOAM_MAX_SOCK;
}

ethoam_sock_t *ethoam_sock_by_index(int idx)
{
    if (idx < 0 || idx >= ETHOAM_MAX_SOCK || !g_sock[idx].in_use) {
        return NULL;
    }
    return &g_sock[idx];
}

ethoam_sock_t *ethoam_sock_by_fd(int fd)
{
    int i;

    for (i = 0; i < ETHOAM_MAX_SOCK; i++) {
        if (g_sock[i].in_use && g_sock[i].fd == fd) {
            return &g_sock[i];
        }
    }
    return NULL;
}

int __maybe_unused ethoam_sock_filter(ethoam_sock_t *s, int on)
{
    struct sock_fprog prog;
    int               dummy = 0;

    if (s == NULL || s->fd < 0) {
        return -1;
    }
    if (!on) {
        return setsockopt(s->fd, SOL_SOCKET, SO_DETACH_FILTER,
                          &dummy, sizeof(dummy));
    }
    prog.len    = (unsigned short)ethoam_bpf_qinq_len;
    prog.filter = ethoam_bpf_qinq_code;
    return setsockopt(s->fd, SOL_SOCKET, SO_ATTACH_FILTER,
                      &prog, sizeof(prog));
}

int ethoam_sock_join_cfm_level(ethoam_sock_t *s, uint8_t level)
{
    uint8_t mac[6];
    int     rc;

    /* Class 1 (CCM, LBM) and class 2 (LTM) are separate group addresses; both
     * must be joined or the NIC filter drops inbound LTM. */
    ethoam_cfm_mcast(level, mac);
    rc = sock_mr(s, PACKET_ADD_MEMBERSHIP, PACKET_MR_MULTICAST, mac);

    ethoam_cfm_mcast_ltm(level, mac);
    if (sock_mr(s, PACKET_ADD_MEMBERSHIP, PACKET_MR_MULTICAST, mac) != 0) {
        rc = -1;
    }
    return rc;
}

int __maybe_unused ethoam_sock_promisc(ethoam_sock_t *s, int on)
{
    if (s == NULL) {
        return -1;
    }
    if (on) {
        if (s->promisc_refs++ == 0) {
            return sock_mr(s, PACKET_ADD_MEMBERSHIP, PACKET_MR_PROMISC, NULL);
        }
        return 0;
    }
    if (s->promisc_refs > 0 && --s->promisc_refs == 0) {
        return sock_mr(s, PACKET_DROP_MEMBERSHIP, PACKET_MR_PROMISC, NULL);
    }
    return 0;
}

/* ------------------------------------------------------------------------- */
/* Receive                                                                   */
/* ------------------------------------------------------------------------- */

static int l2_parse(ethoam_rxpkt_t *pkt, int oob_valid, uint16_t oob_tpid,
                    uint16_t oob_tci)
{
    ethoam_l2_ctx_t *l2  = &pkt->l2;
    const uint8_t   *f   = pkt->raw;
    int              len = pkt->raw_len;
    int              off = 14;

    if (len < 14) {
        return -1;
    }
    (void)memcpy_s(l2->dest_mac, sizeof(l2->dest_mac), f, 6);
    (void)memcpy_s(l2->src_mac, sizeof(l2->src_mac), f + 6, 6);
    l2->ntags = 0;

    /* An out-of-band tag is always the outermost one. */
    if (oob_valid) {
        l2->tag[0].tpid = oob_tpid;
        l2->tag[0].tci  = oob_tci;
        l2->ntags       = 1;
    }

    for (;;) {
        uint16_t et = (uint16_t)((f[off - 2] << 8) | f[off - 1]);

        if (et == ETHOAM_TPID_8100 || et == ETHOAM_TPID_88A8) {
            if (l2->ntags >= 2 || off + 4 > len) {
                /* Triple tagging is out of scope; drop rather than guess. */
                return -1;
            }
            l2->tag[l2->ntags].tpid = et;
            l2->tag[l2->ntags].tci  = (uint16_t)((f[off] << 8) | f[off + 1]);
            l2->ntags++;
            off += 4;
            continue;
        }
        l2->ethertype = et;
        break;
    }

    pkt->pdu     = pkt->raw + off;
    pkt->pdu_len = len - off;
    return (pkt->pdu_len > 0) ? 0 : -1;
}

int ethoam_sock_recv(ethoam_sock_t *s, ethoam_rxpkt_t *pkt)
{
    struct msghdr        msg;
    struct iovec         iov;
    struct cmsghdr      *cm;
    struct sockaddr_ll   sll;
    uint8_t              cbuf[256];
    ssize_t              n;
    int                  oob_valid = 0;
    uint16_t             oob_tpid  = ETHOAM_TPID_8100;
    uint16_t             oob_tci   = 0;

    memset(pkt, 0, sizeof(*pkt));

    iov.iov_base = pkt->raw;
    iov.iov_len  = sizeof(pkt->raw);

    memset(&msg, 0, sizeof(msg));
    msg.msg_name       = &sll;
    msg.msg_namelen    = sizeof(sll);
    msg.msg_iov        = &iov;
    msg.msg_iovlen     = 1;
    msg.msg_control    = cbuf;
    msg.msg_controllen = sizeof(cbuf);

    n = recvmsg(s->fd, &msg, 0);
    if (n < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) {
            return 0;
        }
        return -1;
    }
    if (n == 0) {
        return 0;
    }
    /* Ignore the copy of our own outbound frames. */
    if (sll.sll_pkttype == PACKET_OUTGOING) {
        return 0;
    }
    /* Seen only because the interface is promiscuous; the frame is not ours
     * and answering it would reply on behalf of another station. */
    if (sll.sll_pkttype == PACKET_OTHERHOST) {
        return 0;
    }
    pkt->raw_len = (int)n;

    for (cm = CMSG_FIRSTHDR(&msg); cm != NULL; cm = CMSG_NXTHDR(&msg, cm)) {
        if (cm->cmsg_level == SOL_PACKET && cm->cmsg_type == PACKET_AUXDATA) {
            struct tpacket_auxdata aux;

            (void)memcpy_s(&aux, sizeof(aux), CMSG_DATA(cm), sizeof(aux));
            if ((aux.tp_status & TP_STATUS_VLAN_VALID) != 0) {
                oob_valid = 1;
                oob_tci   = (uint16_t)aux.tp_vlan_tci;
                if ((aux.tp_status & TP_STATUS_VLAN_TPID_VALID) != 0) {
                    oob_tpid = (uint16_t)aux.tp_vlan_tpid;
                }
            }
        } else if (cm->cmsg_level == SOL_SOCKET &&
                   cm->cmsg_type == SO_TIMESTAMPNS) {
            struct timespec ts;

            (void)memcpy_s(&ts, sizeof(ts), CMSG_DATA(cm), sizeof(ts));
            pkt->rx_ts_ns = (uint64_t)ts.tv_sec * 1000000000ULL +
                            (uint64_t)ts.tv_nsec;
            pkt->rx_ts_kernel = 1;
        }
    }
    if (!pkt->rx_ts_kernel) {
        struct timespec ts;

        if (clock_gettime(CLOCK_REALTIME, &ts) == 0) {
            pkt->rx_ts_ns = (uint64_t)ts.tv_sec * 1000000000ULL +
                            (uint64_t)ts.tv_nsec;
        }
    }

    if (l2_parse(pkt, oob_valid, oob_tpid, oob_tci) != 0) {
        return 0;
    }
    return 1;
}

/* ------------------------------------------------------------------------- */
/* Transmit                                                                  */
/* ------------------------------------------------------------------------- */

/* Drain the error queue, returning the newest software transmit timestamp. */
static int sock_read_tx_ts(ethoam_sock_t *s, uint64_t *ts_ns)
{
    uint8_t         cbuf[256];
    struct msghdr   msg;
    struct cmsghdr *cm;
    int             got = 0;
    int             i;

    for (i = 0; i < 8; i++) {
        memset(&msg, 0, sizeof(msg));
        msg.msg_control    = cbuf;
        msg.msg_controllen = sizeof(cbuf);

        if (recvmsg(s->fd, &msg, MSG_ERRQUEUE | MSG_DONTWAIT) < 0) {
            break;
        }
        for (cm = CMSG_FIRSTHDR(&msg); cm != NULL; cm = CMSG_NXTHDR(&msg, cm)) {
            if (cm->cmsg_level == SOL_SOCKET &&
                cm->cmsg_type == SO_TIMESTAMPING) {
                struct timespec tss[3];

                (void)memcpy_s(tss, sizeof(tss), CMSG_DATA(cm), sizeof(tss));
                if (tss[0].tv_sec != 0 || tss[0].tv_nsec != 0) {
                    *ts_ns = (uint64_t)tss[0].tv_sec * 1000000000ULL +
                             (uint64_t)tss[0].tv_nsec;
                    got = 1;
                }
            }
        }
    }
    return got;
}

static int l2_build(const ethoam_l2_ctx_t *l2, uint8_t *buf, int cap)
{
    int off = 0;
    int i;

    if (cap < 14) {
        return -1;
    }
    (void)memcpy_s(buf, (size_t)cap, l2->dest_mac, sizeof(l2->dest_mac));
    (void)memcpy_s(buf + 6, (size_t)(cap - 6), l2->src_mac, sizeof(l2->src_mac));
    off = 12;

    for (i = 0; i < l2->ntags && i < 2; i++) {
        if (off + 4 > cap) {
            return -1;
        }
        buf[off++] = (uint8_t)(l2->tag[i].tpid >> 8);
        buf[off++] = (uint8_t)(l2->tag[i].tpid & 0xFF);
        buf[off++] = (uint8_t)(l2->tag[i].tci >> 8);
        buf[off++] = (uint8_t)(l2->tag[i].tci & 0xFF);
    }
    if (off + 2 > cap) {
        return -1;
    }
    buf[off++] = (uint8_t)(l2->ethertype >> 8);
    buf[off++] = (uint8_t)(l2->ethertype & 0xFF);
    return off;
}

int ethoam_sock_send(ethoam_sock_t *s, const ethoam_l2_ctx_t *l2,
                     const void *pdu, int pdu_len,
                     uint64_t *tx_ts_ns, int *ts_kernel)
{
    uint8_t         frame[ETHOAM_MAX_FRAME];
    struct timespec ts;
    int             hdr;
    int             len;
    ssize_t         n;

    if (s == NULL || s->fd < 0) {
        return -1;
    }
    hdr = l2_build(l2, frame, (int)sizeof(frame));
    if (hdr < 0 || pdu_len < 0 || hdr + pdu_len > (int)sizeof(frame)) {
        return -1;
    }
    (void)memcpy_s(frame + hdr, sizeof(frame) - (size_t)hdr, pdu, (size_t)pdu_len);
    len = hdr + pdu_len;

    /*
     * Pad to the 60-octet minimum here rather than in the PDU structs: the
     * required pad length depends on how many VLAN tags are present.
     */
    if (len < ETHOAM_MIN_FRAME) {
        memset(frame + len, 0, (size_t)(ETHOAM_MIN_FRAME - len));
        len = ETHOAM_MIN_FRAME;
    }

    if (tx_ts_ns != NULL) {
        if (clock_gettime(CLOCK_REALTIME, &ts) == 0) {
            *tx_ts_ns = (uint64_t)ts.tv_sec * 1000000000ULL +
                        (uint64_t)ts.tv_nsec;
        } else {
            *tx_ts_ns = 0;
        }
    }
    if (ts_kernel != NULL) {
        *ts_kernel = 0;
    }

    n = send(s->fd, frame, (size_t)len, 0);
    if (n < 0) {
        ETHOAM_WARN("send on %s: %s", s->ifname, strerror(errno));
        return -1;
    }

    if (s->ts_tx_ok) {
        uint64_t kts = 0;

        if (sock_read_tx_ts(s, &kts) && kts != 0) {
            if (tx_ts_ns != NULL) {
                *tx_ts_ns = kts;
            }
            if (ts_kernel != NULL) {
                *ts_kernel = 1;
            }
        }
    }
    return (int)n;
}

int ethoam_sock_send_raw(ethoam_sock_t *s, const void *frame, int len)
{
    ssize_t n;

    if (s == NULL || s->fd < 0 || len <= 0) {
        return -1;
    }
    n = send(s->fd, frame, (size_t)len, 0);
    return (n < 0) ? -1 : (int)n;
}
