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

/* White-box regression tests exercise the production handlers with fake
 * packet I/O and a fake loopback backend. No raw sockets or tc are used. */
#include <arpa/inet.h>
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "ethoam_daemon.h"
#include "ethoam_3ah.h"

static int enables, disables, sends;
static ethoam_l2_ctx_t last_l2;
static ethoam_sock_t test_sock;
static const uint8_t local_mac[6] = {2, 0, 0, 0, 0, 1};
static const uint8_t peer_mac[6] = {2, 0, 0, 0, 0, 2};
static const uint8_t other_mac[6] = {2, 0, 0, 0, 0, 3};

int ethoam_loop_watch(int fd) { (void)fd; return 0; }
int ethoam_loop_watch_write(int fd, int enable)
{ (void)fd; (void)enable; return 0; }
void ethoam_loop_unwatch(int fd) { (void)fd; }
void ethoam_loop_stop(void) { }
ethoam_sock_t *ethoam_sock_acquire(const char *name)
{ (void)name; return &test_sock; }
void ethoam_sock_release(ethoam_sock_t *s) { (void)s; }
int ethoam_sock_join_cfm_level(ethoam_sock_t *s, uint8_t level)
{ (void)s; (void)level; return 0; }
int ethoam_sock_send(ethoam_sock_t *s, const ethoam_l2_ctx_t *l2,
                    const void *pdu, int len, uint64_t *ts, int *kernel)
{
    (void)s; (void)pdu;
    last_l2 = *l2;
    sends++;
    if (ts) { *ts = 1000000000ULL; }
    if (kernel) { *kernel = 0; }
    return len;
}
int ethoam_3ah_lb_busy(void) { return 0; }
int ethoam_3ah_lb_enable(ethoam_3ah_t *o)
{ enables++; o->lb_pending = 1; o->lb_requested = 1; return 0; }
void ethoam_3ah_lb_disable(ethoam_3ah_t *o)
{ disables++; o->lb_pending = 1; o->lb_requested = 0; }
int ethoam_3ah_lb_cleanup(const char *name) { (void)name; return 0; }

#include "../src/daemon/ethoam_3ah.c"
#include "../src/daemon/ethoam_1ag.c"
#include "../src/daemon/ethoam_1731.c"
#include "../src/daemon/ethoam_ipc_server.c"

static void reset_state(void)
{
    int i;

    for (i = 0; i < ETHOAM_MAX_TXN; i++) {
        ethoam_txn_free(&g_txn[i]);
    }
    ethoam_timer_fini();
    memset(&g_3ah, 0, sizeof(g_3ah));
    memset(g_cfm, 0, sizeof(g_cfm));
    memset(g_client, 0, sizeof(g_client));
    memset(&test_sock, 0, sizeof(test_sock));
    (void)memcpy_s(test_sock.mac, 6, local_mac, 6);
    enables = disables = sends = 0;
}

static ethoam_rxpkt_t packet(void *pdu, int len, const uint8_t *dest)
{
    ethoam_rxpkt_t pkt;

    memset(&pkt, 0, sizeof(pkt));
    pkt.pdu = pdu;
    pkt.pdu_len = len;
    (void)memcpy_s(pkt.l2.src_mac, 6, peer_mac, 6);
    (void)memcpy_s(pkt.l2.dest_mac, 6, dest, 6);
    return pkt;
}

static void test_loopback_gates(void)
{
    ethoam_3ah_t *o = &g_3ah;
    ethoam_3ah_loopback_pdu_t ctl;
    ethoam_rxpkt_t pkt;
    uint8_t info[sizeof(ethoam_3ah_hdr_t) + 2 * sizeof(ethoam_3ah_info_tlv_t) + 1];
    ethoam_3ah_hdr_t *h = (void *)info;
    ethoam_3ah_info_tlv_t *tlv = (void *)(info + sizeof(*h));

    reset_state();
    o->started = 1; o->sock = &test_sock;
    o->oam_config = ETHOAM_3AH_CFG_LOOPBACK;
    o->peer_config = ETHOAM_3AH_CFG_ACTIVE;
    o->peer_seen = 1;
    (void)memcpy_s(o->peer_mac, 6, peer_mac, 6);
    memset(&ctl, 0, sizeof(ctl));
    ctl.hdr.subtype = ETHOAM_3AH_SUBTYPE;
    ctl.hdr.code = ETHOAM_3AH_CODE_LOOPBACK;
    ctl.command = 1;
    pkt = packet(&ctl, sizeof(ctl), ethoam_mac_slow);
    ethoam_3ah_rx(&test_sock, &pkt);
    assert(enables == 0);                 /* pre-discovery */
    o->state = ETHOAM_3AH_COMPLETE;
    pkt.l2.ntags = 1;
    ethoam_3ah_rx(&test_sock, &pkt);
    assert(enables == 0);
    pkt.l2.ntags = 0;
    (void)memcpy_s(pkt.l2.dest_mac, 6, local_mac, 6);
    ethoam_3ah_rx(&test_sock, &pkt);
    assert(enables == 0);
    (void)memcpy_s(pkt.l2.dest_mac, 6, ethoam_mac_slow, 6);
    (void)memcpy_s(pkt.l2.src_mac, 6, other_mac, 6);
    ethoam_3ah_rx(&test_sock, &pkt);
    assert(enables == 0);
    (void)memcpy_s(pkt.l2.src_mac, 6, peer_mac, 6);
    o->peer_config = 0;
    ethoam_3ah_rx(&test_sock, &pkt);
    assert(enables == 0);
    o->peer_config = ETHOAM_3AH_CFG_ACTIVE;
    o->oam_config = 0;
    ethoam_3ah_rx(&test_sock, &pkt);
    assert(enables == 0);
    o->oam_config = ETHOAM_3AH_CFG_LOOPBACK;
    ctl.command = 3;
    ethoam_3ah_rx(&test_sock, &pkt);
    assert(enables == 0);
    ctl.command = 1;
    ethoam_3ah_rx(&test_sock, &pkt);
    assert(enables == 1 && o->lb_pending && !o->lb_local);
    ethoam_3ah_lb_result(1, 1);
    assert(o->lb_local);
    {
        ethoam_ipc_req_t req;
        char err[128];

        memset(&req, 0, sizeof(req));
        snprintf(req.sub, sizeof(req.sub), "loopback");
        req.onoff = 1;
        req.flags = ETHOAM_REQF_STRICT;
        o->oam_config |= ETHOAM_3AH_CFG_ACTIVE;
        o->lb_pending = 1;
        assert(ethoam_3ah_cmd(&req, err, sizeof(err)) == ETHOAM_RC_USAGE);
        o->lb_pending = 0;
        assert(ethoam_3ah_cmd(&req, err, sizeof(err)) == ETHOAM_RC_OK);
        assert(!o->lb_remote && o->lb_pending && o->lb_strict);
        ethoam_3ah_lb_result(1, 1);
        o->lb_strict = 0;
    }
    o->lb_deadman.deadline_ns = 1;
    ctl.hdr.code = 0x80;
    ethoam_3ah_rx(&test_sock, &pkt);
    assert(o->lb_deadman.deadline_ns == 1);
    ctl.hdr.code = ETHOAM_3AH_CODE_INFO; /* malformed body */
    ethoam_3ah_rx(&test_sock, &pkt);
    assert(o->lb_deadman.deadline_ns == 1);

    memset(info, 0, sizeof(info));
    h->subtype = ETHOAM_3AH_SUBTYPE;
    h->code = ETHOAM_3AH_CODE_INFO;
    tlv->tlv_type = ETHOAM_3AH_TLV_LOCAL;
    tlv->length = sizeof(*tlv);
    tlv->oam_version = 1;
    tlv->oam_config = ETHOAM_3AH_CFG_ACTIVE;
    ah_fill_info_tlv(o, tlv + 1, ETHOAM_3AH_TLV_REMOTE, o->oam_config);
    pkt = packet(info, sizeof(info), ethoam_mac_slow);
    ethoam_3ah_rx(&test_sock, &pkt);
    assert(o->lb_deadman.deadline_ns > 1);
    h->flags = htons(0x8000);           /* reserved bits must be ignored */
    tlv->state |= 0xf8;
    tlv->oam_config |= 0xe0;
    (tlv + 1)->oam_config |= 0xe0;
    o->lb_deadman.deadline_ns = 1;
    ethoam_3ah_rx(&test_sock, &pkt);
    assert(o->lb_deadman.deadline_ns > 1);
    assert((o->peer_flags & 0xff80) == 0);
    assert((o->peer_info.state & 0xf8) == 0);
    assert((o->peer_config & 0xe0) == 0);
    o->lb_deadman.deadline_ns = 1;
    info[sizeof(info) - 1] = 0xff;       /* missing End TLV */
    ethoam_3ah_rx(&test_sock, &pkt);
    assert(o->lb_deadman.deadline_ns == 1);
    ctl.hdr.code = ETHOAM_3AH_CODE_LOOPBACK;
    ctl.command = 2;
    pkt = packet(&ctl, sizeof(ctl), ethoam_mac_slow);
    ethoam_3ah_rx(&test_sock, &pkt);
    assert(disables == 1);
    ethoam_3ah_lb_result(0, 1);
    assert(!o->lb_local && !o->lb_deadman.armed);
    o->lb_pending = 1;
    ethoam_3ah_stop();
    ethoam_3ah_lb_result(1, 1);          /* completion after stop */
    assert(!o->started && !o->lb_local);
}

static ethoam_txn_t *transaction(int op, int count)
{
    ethoam_txn_t *t = ethoam_txn_alloc();
    ethoam_cfm_t *c = &g_cfm[ETHOAM_INST_1731];
    ethoam_mep_t *m = &c->mep[0];

    assert(t);
    c->inst = ETHOAM_INST_1731; c->started = 1;
    m->in_use = 1; m->cfm = c; m->sock = &test_sock; m->mep_id = 10;
    t->op = op; t->inst = c->inst; t->mep = m;
    t->count = count;
    (void)memcpy_s(t->target, 6, peer_mac, 6);
    return t;
}

static void test_reply_correlation(void)
{
    ethoam_txn_t *t;
    ethoam_1ag_lbm_pdu_t lbr;
    ethoam_y1731_slm_pdu_t slr;
    ethoam_rxpkt_t pkt;

    reset_state();
    t = transaction(ETHOAM_OP_SEND_LBM, 3);
    t->txn_id = UINT32_MAX;
    assert(ethoam_txn_prepare_replies(t) == 0);
    assert(!ethoam_txn_find(t->inst, t->op, UINT32_MAX, t->mep, peer_mac));
    t->sent = 2;
    assert(ethoam_txn_find(t->inst, t->op, 0, t->mep, peer_mac) == t);
    assert(!ethoam_txn_find(t->inst, t->op, 1, t->mep, peer_mac));
    assert(!ethoam_txn_find(t->inst, t->op, 0, t->mep, other_mac));
    assert(!ethoam_txn_find(t->inst, t->op, 0, &g_cfm[t->inst].mep[1], peer_mac));
    memset(&lbr, 0, sizeof(lbr));
    lbr.transaction_id = htonl(0);
    pkt = packet(&lbr, sizeof(lbr), local_mac);
    cfm_rx_lbr(t->mep->cfm, t->mep, &pkt, pkt.pdu, pkt.pdu_len);
    cfm_rx_lbr(t->mep->cfm, t->mep, &pkt, pkt.pdu, pkt.pdu_len);
    assert(t->recv == 1);              /* duplicate rejected */
    lbr.transaction_id = htonl(1);     /* not sent yet */
    cfm_rx_lbr(t->mep->cfm, t->mep, &pkt, pkt.pdu, pkt.pdu_len);
    assert(t->recv == 1);
    t->txn_id = 100;
    assert(!ethoam_txn_find(t->inst, t->op, 0, t->mep, peer_mac));
    ethoam_txn_free(t);

    t = transaction(ETHOAM_OP_SEND_SLM, 3);
    t->test_id = 17; t->sent = 2;
    assert(ethoam_txn_prepare_replies(t) == 0);
    memset(&slr, 0, sizeof(slr));
    slr.test_id = htonl(17); slr.src_mep_id = htons(10);
    slr.rsp_mep_id = htons(20); slr.tx_fc_f = htonl(1);
    pkt = packet(&slr, sizeof(slr), local_mac);
    pm_rx_slr(t->mep->cfm, t->mep, &pkt, pkt.pdu, pkt.pdu_len);
    pm_rx_slr(t->mep->cfm, t->mep, &pkt, pkt.pdu, pkt.pdu_len);
    assert(t->recv == 1);
    slr.tx_fc_f = htonl(3);
    pm_rx_slr(t->mep->cfm, t->mep, &pkt, pkt.pdu, pkt.pdu_len);
    assert(t->recv == 1);
    slr.tx_fc_f = htonl(2); slr.src_mep_id = htons(11);
    pm_rx_slr(t->mep->cfm, t->mep, &pkt, pkt.pdu, pkt.pdu_len);
    assert(t->recv == 1);
    ethoam_txn_free(t);

    t = transaction(ETHOAM_OP_SEND_LBM, 1);
    t->txn_id = 77; t->sent = 1;
    (void)memcpy_s(t->target, 6, ethoam_mac_slow, 6);
    assert(ethoam_txn_find(t->inst, t->op, 77, t->mep, other_mac) == t);
    ethoam_txn_free(t);
    t = transaction(ETHOAM_OP_SEND_SLM, 0);
    assert(ethoam_txn_prepare_replies(t) == 0);
    t->sent = 1; ethoam_txn_probe_sent(t);
    assert(ethoam_txn_accept_reply(t, 0));
    assert(!ethoam_txn_accept_reply(t, 0));
    t->sent = ETHOAM_TXN_WINDOW + 1; ethoam_txn_probe_sent(t);
    assert(!ethoam_txn_accept_reply(t, 0));
    assert(ethoam_txn_accept_reply(t, ETHOAM_TXN_WINDOW));
    ethoam_txn_free(t);
}

static void test_linktrace(void)
{
    ethoam_txn_t *t;
    ethoam_1ag_ltm_pdu_t ltm;
    ethoam_1ag_ltr_pdu_t ltr;
    ethoam_rxpkt_t pkt;

    reset_state();
    t = transaction(ETHOAM_OP_SEND_LTM, 1);
    t->txn_id = 31; t->sent = 1; t->ttl = 64;
    memset(&ltm, 0, sizeof(ltm));
    ltm.ttl = 64;
    (void)memcpy_s(ltm.target_mac, 6, local_mac, 6);
    (void)memcpy_s(ltm.orig_mac, 6, other_mac, 6);
    pkt = packet(&ltm, sizeof(ltm), ethoam_mac_slow);
    cfm_rx_ltm(t->mep->cfm, t->mep, &pkt, pkt.pdu, pkt.pdu_len);
    assert(sends == 1 && memcmp(last_l2.dest_mac, other_mac, 6) == 0);
    ltm.orig_mac[0] |= 1;
    cfm_rx_ltm(t->mep->cfm, t->mep, &pkt, pkt.pdu, pkt.pdu_len);
    assert(sends == 1);
    memset(&ltr, 0, sizeof(ltr));
    ltr.transaction_id = htonl(31); ltr.ttl = 63; ltr.relay_action = 2;
    pkt = packet(&ltr, sizeof(ltr), local_mac);
    (void)memcpy_s(pkt.l2.src_mac, 6, other_mac, 6);
    cfm_rx_ltr(t->mep->cfm, t->mep, &pkt, pkt.pdu, pkt.pdu_len);
    assert(t->in_use && t->ltr_n == 1);
    ltr.relay_action = 1;             /* wrong MIP cannot claim target hit */
    cfm_rx_ltr(t->mep->cfm, t->mep, &pkt, pkt.pdu, pkt.pdu_len);
    assert(t->in_use && t->ltr_n == 1);
    (void)memcpy_s(pkt.l2.src_mac, 6, peer_mac, 6);
    cfm_rx_ltr(t->mep->cfm, t->mep, &pkt, pkt.pdu, pkt.pdu_len);
    assert(!t->in_use);
}

static void test_lmm_samples(void)
{
    ethoam_txn_t *t;
    ethoam_y1731_lmm_pdu_t lmr;
    ethoam_rxpkt_t pkt;
    ethoam_ipc_req_t req;
    char err[128];

    reset_state();
    t = transaction(ETHOAM_OP_SEND_LMM, 2);
    t->sent = 2; t->lm_probe[0] = 100; t->lm_probe[1] = 101;
    t->lm_pending[0] = 3;
    memset(&lmr, 0, sizeof(lmr));
    lmr.tx_fc_f = htonl(999);          /* no such transmitted sample */
    pkt = packet(&lmr, sizeof(lmr), local_mac);
    pm_rx_lmr(t->mep->cfm, t->mep, &pkt, pkt.pdu, pkt.pdu_len);
    assert(t->recv == 0);
    lmr.tx_fc_f = htonl(100);
    pm_rx_lmr(t->mep->cfm, t->mep, &pkt, pkt.pdu, pkt.pdu_len);
    pm_rx_lmr(t->mep->cfm, t->mep, &pkt, pkt.pdu, pkt.pdu_len);
    assert(t->recv == 1 && t->in_use);
    lmr.tx_fc_f = htonl(101);
    pm_rx_lmr(t->mep->cfm, t->mep, &pkt, pkt.pdu, pkt.pdu_len);
    assert(!t->in_use);

    memset(&req, 0, sizeof(req));
    req.inst = ETHOAM_INST_1731; req.mep_id = 10; req.has_target = 1;
    req.interval_ms = 100; req.count = 1;
    (void)memcpy_s(req.target_mac, 6, peer_mac, 6);
    assert(ethoam_1731_send_lmm(&req, -1, err, sizeof(err)) == ETHOAM_RC_USAGE);
    req.count = -1;
    assert(ethoam_1731_send_lmm(&req, -1, err, sizeof(err)) == ETHOAM_RC_OK);
    assert(g_txn[0].count == 2);
    ethoam_txn_free(&g_txn[0]);
    {
        int sv[2];
        ethoam_ipc_msg_t msg;

        assert(socketpair(AF_UNIX, SOCK_SEQPACKET, 0, sv) == 0);
        g_client[0].in_use = 1; g_client[0].fd = sv[0];
        t = transaction(ETHOAM_OP_SEND_LMM, 2);
        t->client = 0; t->sent = 2; t->recv = 1; t->lm_have_base = 1;
        pm_lmm_done(t);                  /* second response was lost */
        assert(recv(sv[1], &msg, sizeof(msg), 0) == sizeof(msg));
        assert(strstr(msg.text, "insufficient_samples") != NULL);
        assert(strstr(msg.text, "0.00%") == NULL);
        assert(recv(sv[1], &msg, sizeof(msg), 0) == sizeof(msg));
        assert(msg.kind == ETHOAM_MSG_DONE && msg.code == ETHOAM_RC_TIMEOUT);
        close(sv[0]); close(sv[1]);
        memset(&g_client[0], 0, sizeof(g_client[0]));
    }
}

static void test_ipc_backpressure(void)
{
    int sv[2];
    int size = 1024;
    int flags;
    unsigned i;
    ethoam_ipc_msg_t msg;

    reset_state();
    assert(socketpair(AF_UNIX, SOCK_SEQPACKET, 0, sv) == 0);
    assert(setsockopt(sv[0], SOL_SOCKET, SO_SNDBUF, &size, sizeof(size)) == 0);
    flags = fcntl(sv[1], F_GETFL);
    assert(fcntl(sv[1], F_SETFL, flags | O_NONBLOCK) == 0);
    g_client[0].in_use = 1; g_client[0].fd = sv[0];
    for (i = 0; i < 40; i++) { ethoam_ipc_send_event(0, "ordered-result"); }
    ethoam_ipc_done(0, ETHOAM_RC_OK, NULL);
    assert(g_client[0].queued > 0 && !g_client[0].failed);
    for (i = 0; i < 41; ) {
        ssize_t n = recv(sv[1], &msg, sizeof(msg), 0);
        if (n < 0) {
            assert(errno == EAGAIN || errno == EWOULDBLOCK);
            assert(ethoam_ipc_server_flush(sv[0]) == 0);
            continue;
        }
        assert(n == sizeof(msg));
        assert(msg.kind == (i == 40 ? ETHOAM_MSG_DONE : ETHOAM_MSG_EVENT));
        i++;
    }
    assert(g_client[0].queued == 0);
    assert(signal(SIGPIPE, SIG_DFL) != SIG_ERR);
    close(sv[1]);
    ethoam_ipc_send_event(0, "peer-closed");
    assert(g_client[0].failed);        /* process survived default SIGPIPE */
    close(sv[0]);
    memset(&g_client[0], 0, sizeof(g_client[0]));

    assert(socketpair(AF_UNIX, SOCK_SEQPACKET, 0, sv) == 0);
    assert(setsockopt(sv[0], SOL_SOCKET, SO_SNDBUF, &size, sizeof(size)) == 0);
    g_client[0].in_use = 1; g_client[0].fd = sv[0];
    for (i = 0; i < 1000 && !g_client[0].failed; i++) {
        ethoam_ipc_send_event(0, "slow-reader");
    }
    assert(g_client[0].failed && g_client[0].queued <= ETHOAM_CLIENT_QUEUE);
    close(sv[0]); close(sv[1]);
    memset(&g_client[0], 0, sizeof(g_client[0]));
}

int main(void)
{
    test_loopback_gates();
    test_reply_correlation();
    test_linktrace();
    test_lmm_samples();
    test_ipc_backpressure();
    reset_state();
    puts("EthOAM vulnerability regressions: PASS");
    return 0;
}
