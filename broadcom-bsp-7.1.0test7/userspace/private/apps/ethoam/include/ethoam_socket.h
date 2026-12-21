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
 * ethoam_socket.h -- AF_PACKET receive/transmit, BPF attachment, VLAN and
 * QinQ handling, and kernel timestamping.
 *
 * One socket per distinct interface, reference counted across instances, so
 * five instances on eth2 share a single socket and each OAM frame is copied
 * to user space once (specification section 6.1).
 */
#ifndef _ETHOAM_SOCKET_H_
#define _ETHOAM_SOCKET_H_

#include <stdint.h>
#include <linux/filter.h>

#include "ethoam_common.h"
#include "ethoam_wire.h"

typedef struct ethoam_sock {
    char     ifname[ETHOAM_IFNAME_LEN];
    int      fd;
    int      ifindex;
    uint8_t  mac[6];
    int      refcnt;
    int      promisc_refs;
    int      subif_vlan;        /* VLAN consumed by the netdev, -1 if none */
    int      ts_tx_ok;          /* transmit timestamping negotiated */
    int      in_use;
} ethoam_sock_t;

typedef struct {
    ethoam_l2_ctx_t l2;
    uint8_t        *pdu;        /* points into raw[] */
    int             pdu_len;
    uint64_t        rx_ts_ns;   /* CLOCK_REALTIME, from SCM_TIMESTAMPNS */
    int             rx_ts_kernel;
    int             raw_len;
    uint8_t         raw[ETHOAM_MAX_FRAME];
} ethoam_rxpkt_t;

/* Acquire (creating if needed) the shared socket for ifname. */
ethoam_sock_t *ethoam_sock_acquire(const char *ifname);
void           ethoam_sock_release(ethoam_sock_t *s);

/* Iterate over the live sockets so the event loop can add them to epoll. */
int            ethoam_sock_count(void);
ethoam_sock_t *ethoam_sock_by_index(int idx);
ethoam_sock_t *ethoam_sock_by_fd(int fd);

/* Reference-counted promiscuous mode; only 802.3ah loopback needs it. */
int __maybe_unused ethoam_sock_promisc(ethoam_sock_t *s, int on);

/* Receive one frame.  Returns 1 on success, 0 if nothing was available,
 * -1 on a hard error.  Frames too short to hold an OAM PDU are dropped. */
int ethoam_sock_recv(ethoam_sock_t *s, ethoam_rxpkt_t *pkt);

/*
 * Transmit one PDU.  The L2 header, the VLAN tags described by l2 and the
 * pad to the 60-octet minimum are added here; the engines never see tags.
 *
 * tx_ts_ns, when non-NULL, is filled with a CLOCK_REALTIME transmit
 * timestamp.  *ts_kernel is set to 1 when the value came back from the
 * socket error queue and 0 when it is the pre-sendmsg fallback reading.
 */
int ethoam_sock_send(ethoam_sock_t *s, const ethoam_l2_ctx_t *l2,
                     const void *pdu, int pdu_len,
                     uint64_t *tx_ts_ns, int *ts_kernel);

/* Re-transmit a complete frame unmodified (user-space loopback reflector). */
int ethoam_sock_send_raw(ethoam_sock_t *s, const void *frame, int len);

/*
 * Attach (on) or detach (off) the OAM EtherType filter.  The user-space
 * loopback reflector must see the data frames the filter hides.
 */
int __maybe_unused ethoam_sock_filter(ethoam_sock_t *s, int on);

/* Join/leave the OAM reserved multicast groups. */
int ethoam_sock_join_cfm_level(ethoam_sock_t *s, uint8_t level);

/* Exposed for tests/test_bpf.c. */
extern struct sock_filter ethoam_bpf_qinq_code[];
extern const int          ethoam_bpf_qinq_len;

#endif /* _ETHOAM_SOCKET_H_ */
