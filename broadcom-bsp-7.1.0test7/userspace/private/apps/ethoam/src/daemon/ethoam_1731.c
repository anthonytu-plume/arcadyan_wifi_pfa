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
 * ethoam_1731.c -- ITU-T Y.1731 performance monitoring.
 *
 * Two-way frame delay (DMM/DMR), frame loss (LMM/LMR), synthetic loss
 * (SLM/SLR) and the AIS/LCK receive paths.
 *
 * Delay is computed as (T4 - T1) - (T3 - T2).  T2 and T4 come from
 * SCM_TIMESTAMPNS, so each side only ever subtracts two of its own clock
 * readings and a constant offset between the two nodes cancels out.
 */
#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>

#include "ethoam_1731.h"
#include "ethoam_daemon.h"
#include "ethoam_output.h"
#include "ethoam_tlv.h"

/* Grace period added to the caller's -t before a transaction is written off. */
#define ETHOAM_PM_GRACE_MS   200

static void pm_ts_write(uint32_t *sec, uint32_t *nsec, uint64_t ns)
{
    *sec  = htonl((uint32_t)(ns / 1000000000ULL));
    *nsec = htonl((uint32_t)(ns % 1000000000ULL));
}

static uint64_t pm_ts_read(uint32_t sec, uint32_t nsec)
{
    return (uint64_t)ntohl(sec) * 1000000000ULL + (uint64_t)ntohl(nsec);
}

/* ------------------------------------------------------------------------- */
/* Result lines                                                              */
/* ------------------------------------------------------------------------- */

static void pm_dmm_done(void *arg)
{
    ethoam_txn_t *t = (ethoam_txn_t *)arg;
    char          line[384];

    if (t->recv > 0) {
        uint64_t avg = t->delay_sum / (uint64_t)t->recv;
        uint64_t fdv = (t->fdv_n > 0) ? (t->fdv_sum / (uint64_t)t->fdv_n) : 0;

        snprintf(line, sizeof(line),
                 "dmm mep=%u sent=%d recv=%d delayMin=%lluus delayAvg=%lluus "
                 "delayMax=%lluus fdvAvg=%lluus ts=%s",
                 t->mep->mep_id, t->sent, t->recv,
                 (unsigned long long)(t->delay_min / 1000ULL),
                 (unsigned long long)(avg / 1000ULL),
                 (unsigned long long)(t->delay_max / 1000ULL),
                 (unsigned long long)(fdv / 1000ULL),
                 t->ts_kernel ? "hw" : "sw");
    } else {
        snprintf(line, sizeof(line),
                 "dmm mep=%u sent=%d recv=0 result=timeout ts=%s",
                 t->mep->mep_id, t->sent, t->ts_kernel ? "hw" : "sw");
    }
    ethoam_txn_complete(t, (t->recv >= t->sent && t->sent > 0)
                        ? ETHOAM_RC_OK : ETHOAM_RC_TIMEOUT, line);
}

/* Loss ratio in hundredths of a percent, to avoid floating point. */
static unsigned pm_ratio_x100(uint32_t lost, uint32_t total)
{
    if (total == 0) {
        return 0;
    }
    return (unsigned)(((uint64_t)lost * 10000ULL) / (uint64_t)total);
}

static void pm_lmm_done(void *arg)
{
    ethoam_txn_t *t = (ethoam_txn_t *)arg;
    char          line[384];
    unsigned      ne = pm_ratio_x100(t->lm_near_loss, t->lm_near_tx);
    unsigned      fe = pm_ratio_x100(t->lm_far_loss, t->lm_far_tx);

    if (t->recv < 2) {
        snprintf(line, sizeof(line),
                 "lmm mep=%u sent=%d recv=%d result=insufficient_samples",
                 t->mep->mep_id, t->sent, t->recv);
        ethoam_txn_complete(t, ETHOAM_RC_TIMEOUT, line);
        return;
    }
    snprintf(line, sizeof(line),
             "lmm mep=%u sent=%d recv=%d nearEndLoss=%u.%02u%% "
             "farEndLoss=%u.%02u%%",
             t->mep->mep_id, t->sent, t->recv,
             ne / 100, ne % 100, fe / 100, fe % 100);
    ethoam_txn_complete(t, ETHOAM_RC_OK, line);
}

static void pm_slm_done(void *arg)
{
    ethoam_txn_t *t = (ethoam_txn_t *)arg;
    char          line[384];
    uint32_t      lost = (t->sent > t->recv)
                         ? (uint32_t)(t->sent - t->recv) : 0;
    unsigned      flr  = pm_ratio_x100(lost, (uint32_t)t->sent);

    snprintf(line, sizeof(line),
             "slm mep=%u testId=%u sent=%d recv=%d flr=%u.%02u%%",
             t->mep->mep_id, t->test_id, t->sent, t->recv,
             flr / 100, flr % 100);
    ethoam_txn_complete(t, (t->recv > 0) ? ETHOAM_RC_OK : ETHOAM_RC_TIMEOUT,
                        line);
}

/* ------------------------------------------------------------------------- */
/* Transmit                                                                  */
/* ------------------------------------------------------------------------- */

static void pm_send_dmm(ethoam_txn_t *t)
{
    ethoam_mep_t            *m = t->mep;
    ethoam_cfm_t            *c = m->cfm;
    uint8_t                  buf[ETHOAM_MAX_FRAME];
    ethoam_y1731_dmm_pdu_t  *p = (ethoam_y1731_dmm_pdu_t *)buf;
    ethoam_l2_ctx_t          l2;
    uint64_t                 tx_ns = 0;
    int                      kernel = 0;
    int                      off;

    memset(buf, 0, sizeof(*p));
    p->hdr.lvl_ver          = ETHOAM_LVL_VER_V(c->level,
                                  ethoam_pdu_version(ETHOAM_OPCODE_DMM));
    p->hdr.opcode           = ETHOAM_OPCODE_DMM;
    p->hdr.first_tlv_offset = ETHOAM_FTO_DMM;

    /* TxTimeStampf must be in the frame before it goes out, so it is taken
     * here; a kernel transmit timestamp, when available, then refines the
     * locally recorded T1 that the delay computation actually uses. */
    {
        struct timespec ts;

        if (clock_gettime(CLOCK_REALTIME, &ts) == 0) {
            tx_ns = (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
        }
    }
    pm_ts_write(&p->tx_ts_f_sec, &p->tx_ts_f_nsec, tx_ns);

    off = (int)sizeof(*p);
    off = ethoam_tlv_terminate(buf, off, (int)sizeof(buf));
    if (off < 0) {
        return;
    }

    ethoam_cfm_l2(m, t->target, t->cos, &l2);
    if (ethoam_sock_send(m->sock, &l2, buf, off, &tx_ns, &kernel) > 0) {
        m->tx_fc++;
        t->sent++;
        t->t1_ns     = tx_ns;
        t->ts_kernel = kernel;
    }
}

static void pm_send_lmm(ethoam_txn_t *t)
{
    ethoam_mep_t            *m = t->mep;
    ethoam_cfm_t            *c = m->cfm;
    uint8_t                  buf[ETHOAM_MAX_FRAME];
    ethoam_y1731_lmm_pdu_t  *p = (ethoam_y1731_lmm_pdu_t *)buf;
    ethoam_l2_ctx_t          l2;
    int                      off;

    memset(buf, 0, sizeof(*p));
    p->hdr.lvl_ver          = ETHOAM_LVL_VER_V(c->level,
                                  ethoam_pdu_version(ETHOAM_OPCODE_LMM));
    p->hdr.opcode           = ETHOAM_OPCODE_LMM;
    p->hdr.first_tlv_offset = ETHOAM_FTO_LMM;
    p->tx_fc_f              = htonl(m->tx_fc);

    off = (int)sizeof(*p);
    off = ethoam_tlv_terminate(buf, off, (int)sizeof(buf));
    if (off < 0) {
        return;
    }

    ethoam_cfm_l2(m, t->target, t->cos, &l2);
    if (ethoam_sock_send(m->sock, &l2, buf, off, NULL, NULL) > 0) {
        uint32_t slot = (uint32_t)t->sent % ETHOAM_TXN_WINDOW;

        t->lm_probe[slot] = ntohl(p->tx_fc_f);
        t->lm_pending[slot / 8u] |= (uint8_t)(1u << (slot % 8u));
        m->tx_fc++;
        t->sent++;
    }
}

static void pm_send_slm(ethoam_txn_t *t)
{
    ethoam_mep_t            *m = t->mep;
    ethoam_cfm_t            *c = m->cfm;
    uint8_t                  buf[ETHOAM_MAX_FRAME];
    ethoam_y1731_slm_pdu_t  *p = (ethoam_y1731_slm_pdu_t *)buf;
    ethoam_l2_ctx_t          l2;
    int                      off;

    memset(buf, 0, sizeof(*p));
    p->hdr.lvl_ver          = ETHOAM_LVL_VER(c->level);
    p->hdr.opcode           = ETHOAM_OPCODE_SLM;
    p->hdr.first_tlv_offset = ETHOAM_FTO_SLM;
    p->src_mep_id           = htons((uint16_t)(m->mep_id & 0x1FFF));
    p->test_id              = htonl(t->test_id);
    p->tx_fc_f              = htonl((uint32_t)(t->sent + 1));

    off = (int)sizeof(*p);
    off = ethoam_tlv_terminate(buf, off, (int)sizeof(buf));
    if (off < 0) {
        return;
    }

    ethoam_cfm_l2(m, t->target, t->cos, &l2);
    if (ethoam_sock_send(m->sock, &l2, buf, off, NULL, NULL) > 0) {
        m->tx_fc++;
        t->sent++;
        ethoam_txn_probe_sent(t);
    }
}

static void pm_tick(void *arg)
{
    ethoam_txn_t *t = (ethoam_txn_t *)arg;

    if (t->count > 0 && t->sent >= t->count) {
        ethoam_timer_cancel(&t->tick);
        return;
    }
    switch (t->op) {
    case ETHOAM_OP_SEND_DMM: pm_send_dmm(t); break;
    case ETHOAM_OP_SEND_LMM: pm_send_lmm(t); break;
    case ETHOAM_OP_SEND_SLM: pm_send_slm(t); break;
    default: break;
    }
    if (t->count > 0 && t->sent >= t->count) {
        ethoam_timer_cancel(&t->tick);
    }
}

/*
 * "-i 0 means no wait": every probe is emitted in one pass instead of being
 * paced by a timer.
 */
static void pm_burst(ethoam_txn_t *t)
{
    int i;

    for (i = 0; t->count == 0 || i < t->count; i++) {
        switch (t->op) {
        case ETHOAM_OP_SEND_DMM: pm_send_dmm(t); break;
        case ETHOAM_OP_SEND_LMM: pm_send_lmm(t); break;
        case ETHOAM_OP_SEND_SLM: pm_send_slm(t); break;
        default: return;
        }
        if (t->count == 0) {
            break;              /* "send forever" is still paced by the tick */
        }
    }
}

static int pm_start(const ethoam_ipc_req_t *req, int client, uint32_t op,
                    ethoam_timer_cb_t done, char *err, size_t errlen)
{
    ethoam_cfm_t *c = ethoam_cfm_get(req->inst);
    ethoam_mep_t *m;
    ethoam_txn_t *t;

    if (c == NULL || !c->started) {
        snprintf(err, errlen, "no such instance %s",
                 ethoam_inst_name(req->inst));
        return ETHOAM_RC_NO_INSTANCE;
    }
    if (!ETHOAM_INST_IS_1731(req->inst)) {
        snprintf(err, errlen, "performance measurement is defined only for "
                 "1731 and 1731-2");
        return ETHOAM_RC_USAGE;
    }
    m = (req->mep_id > 0) ? ethoam_cfm_find_mep(c, req->mep_id) : &c->mep[0];
    if (m == NULL || !m->in_use) {
        snprintf(err, errlen, "no local MEP %d", req->mep_id);
        return ETHOAM_RC_NO_INSTANCE;
    }
    if (!req->has_target) {
        snprintf(err, errlen, "<target_mac> is required");
        return ETHOAM_RC_USAGE;
    }

    t = ethoam_txn_alloc();
    if (t == NULL) {
        snprintf(err, errlen, "transaction table full");
        return ETHOAM_RC_USAGE;
    }
    t->op          = op;
    t->inst        = req->inst;
    t->client      = client;
    t->mep         = m;
    t->cos         = req->cos;
    t->count       = (req->count >= 0) ? req->count :
                      ((op == ETHOAM_OP_SEND_LMM) ? 2 : 1);
    if (t->count > ETHOAM_TXN_MAX_PROBES ||
        (op == ETHOAM_OP_SEND_LMM && t->count == 1)) {
        ethoam_txn_free(t);
        snprintf(err, errlen, "invalid count: maximum %d; LMM requires 0 or >=2",
                 ETHOAM_TXN_MAX_PROBES);
        return ETHOAM_RC_USAGE;
    }
    if (op == ETHOAM_OP_SEND_SLM && ethoam_txn_prepare_replies(t) != 0) {
        ethoam_txn_free(t);
        snprintf(err, errlen, "cannot allocate reply tracking");
        return ETHOAM_RC_USAGE;
    }
    t->interval_ms = (req->interval_ms >= 0) ? req->interval_ms : 0;
    t->timeout_ms  = (req->timeout_ms > 0) ? req->timeout_ms : 5000;
    t->test_id     = c->next_test_id++;
    t->delay_min   = ~0ULL;
    (void)memcpy_s(t->target, sizeof(t->target), req->target_mac, sizeof(req->target_mac));

    /* "-c 0 means send forever", which cannot be a single burst. */
    if (t->count == 0 && t->interval_ms == 0) {
        t->interval_ms = 100;
    }

    if (t->interval_ms == 0) {
        pm_burst(t);
    } else {
        ethoam_timer_arm(&t->tick, 0,
                         (uint64_t)t->interval_ms * 1000000ULL, pm_tick, t);
    }

    if (t->count > 0) {
        uint64_t span = (uint64_t)t->count * (uint64_t)t->interval_ms +
                        (uint64_t)t->timeout_ms + ETHOAM_PM_GRACE_MS;

        ethoam_timer_arm(&t->deadline, span * 1000000ULL, 0, done, t);
    }
    return ETHOAM_RC_OK;
}

int ethoam_1731_send_dmm(const ethoam_ipc_req_t *req, int client,
                         char *err, size_t errlen)
{
    return pm_start(req, client, ETHOAM_OP_SEND_DMM, pm_dmm_done, err, errlen);
}

int ethoam_1731_send_lmm(const ethoam_ipc_req_t *req, int client,
                         char *err, size_t errlen)
{
    return pm_start(req, client, ETHOAM_OP_SEND_LMM, pm_lmm_done, err, errlen);
}

int ethoam_1731_send_slm(const ethoam_ipc_req_t *req, int client,
                         char *err, size_t errlen)
{
    return pm_start(req, client, ETHOAM_OP_SEND_SLM, pm_slm_done, err, errlen);
}

/* ------------------------------------------------------------------------- */
/* Responder and initiator receive paths                                     */
/* ------------------------------------------------------------------------- */

static void pm_rx_dmm(ethoam_cfm_t *c, ethoam_mep_t *m,
                      const ethoam_rxpkt_t *pkt, const uint8_t *pdu, int len)
{
    const ethoam_y1731_dmm_pdu_t *in = (const ethoam_y1731_dmm_pdu_t *)pdu;
    uint8_t                       buf[ETHOAM_MAX_FRAME];
    ethoam_y1731_dmm_pdu_t       *out = (ethoam_y1731_dmm_pdu_t *)buf;
    ethoam_l2_ctx_t               l2;
    struct timespec               ts;
    uint64_t                      t3 = 0;
    int                           off;
    int                           cos;

    if (len < (int)sizeof(*in)) {
        return;
    }
    memset(buf, 0, sizeof(*out));
    /* A reply carries the version of the request it answers. */
    out->hdr.lvl_ver          = ETHOAM_LVL_VER_V(c->level,
                                    ETHOAM_VER_OF(in->hdr.lvl_ver));
    out->hdr.opcode           = ETHOAM_OPCODE_DMR;
    out->hdr.first_tlv_offset = ETHOAM_FTO_DMM;
    out->tx_ts_f_sec          = in->tx_ts_f_sec;
    out->tx_ts_f_nsec         = in->tx_ts_f_nsec;
    pm_ts_write(&out->rx_ts_f_sec, &out->rx_ts_f_nsec, pkt->rx_ts_ns);

    if (clock_gettime(CLOCK_REALTIME, &ts) == 0) {
        t3 = (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
    }
    pm_ts_write(&out->tx_ts_b_sec, &out->tx_ts_b_nsec, t3);

    off = (int)sizeof(*out);
    off = ethoam_tlv_terminate(buf, off, (int)sizeof(buf));
    if (off < 0) {
        return;
    }
    cos = (pkt->l2.ntags > 0) ? (int)((pkt->l2.tag[0].tci >> 13) & 0x07) : -1;
    ethoam_cfm_l2(m, pkt->l2.src_mac, cos, &l2);
    if (ethoam_sock_send(m->sock, &l2, buf, off, NULL, NULL) > 0) {
        m->tx_fc++;
    }
}

static void pm_rx_dmr(ethoam_cfm_t *c, ethoam_mep_t *m,
                      const ethoam_rxpkt_t *pkt, const uint8_t *pdu, int len)
{
    const ethoam_y1731_dmm_pdu_t *p = (const ethoam_y1731_dmm_pdu_t *)pdu;
    ethoam_txn_t                 *t;
    uint64_t                      t1, t2, t3, t4;
    uint64_t                      rt, pt, delay;

    if (len < (int)sizeof(*p)) {
        return;
    }
    t = ethoam_txn_find_peer(c->inst, ETHOAM_OP_SEND_DMM, m, pkt->l2.src_mac, 0);
    if (t == NULL) {
        return;
    }

    t1 = pm_ts_read(p->tx_ts_f_sec, p->tx_ts_f_nsec);
    t2 = pm_ts_read(p->rx_ts_f_sec, p->rx_ts_f_nsec);
    t3 = pm_ts_read(p->tx_ts_b_sec, p->tx_ts_b_nsec);
    t4 = pkt->rx_ts_ns;

    /* Out-of-order or replayed DMR: a non-monotonic pair yields no sample. */
    if (t4 <= t1 || t3 < t2) {
        return;
    }
    rt = t4 - t1;
    pt = t3 - t2;
    if (pt > rt) {
        return;
    }
    delay = rt - pt;

    t->recv++;
    if (delay < t->delay_min) {
        t->delay_min = delay;
    }
    if (delay > t->delay_max) {
        t->delay_max = delay;
    }
    t->delay_sum += delay;
    if (t->last_delay != 0) {
        t->fdv_sum += (delay > t->last_delay) ? (delay - t->last_delay)
                                              : (t->last_delay - delay);
        t->fdv_n++;
    }
    t->last_delay = delay;

    if (t->count > 0 && t->recv >= t->count) {
        ethoam_timer_cancel(&t->tick);
        ethoam_timer_cancel(&t->deadline);
        pm_dmm_done(t);
    }
}

static void pm_rx_lmm(ethoam_cfm_t *c, ethoam_mep_t *m,
                      const ethoam_rxpkt_t *pkt, const uint8_t *pdu, int len)
{
    const ethoam_y1731_lmm_pdu_t *in = (const ethoam_y1731_lmm_pdu_t *)pdu;
    uint8_t                       buf[ETHOAM_MAX_FRAME];
    ethoam_y1731_lmm_pdu_t       *out = (ethoam_y1731_lmm_pdu_t *)buf;
    ethoam_l2_ctx_t               l2;
    int                           off;
    int                           cos;

    if (len < (int)sizeof(*in)) {
        return;
    }
    memset(buf, 0, sizeof(*out));
    /* A reply carries the version of the request it answers. */
    out->hdr.lvl_ver          = ETHOAM_LVL_VER_V(c->level,
                                    ETHOAM_VER_OF(in->hdr.lvl_ver));
    out->hdr.opcode           = ETHOAM_OPCODE_LMR;
    out->hdr.first_tlv_offset = ETHOAM_FTO_LMM;
    out->tx_fc_f              = in->tx_fc_f;      /* echoed unchanged */
    out->rx_fc_f              = htonl(m->rx_fc);  /* frames we have received */
    out->tx_fc_b              = htonl(m->tx_fc);  /* frames we have sent      */

    off = (int)sizeof(*out);
    off = ethoam_tlv_terminate(buf, off, (int)sizeof(buf));
    if (off < 0) {
        return;
    }
    cos = (pkt->l2.ntags > 0) ? (int)((pkt->l2.tag[0].tci >> 13) & 0x07) : -1;
    ethoam_cfm_l2(m, pkt->l2.src_mac, cos, &l2);
    if (ethoam_sock_send(m->sock, &l2, buf, off, NULL, NULL) > 0) {
        m->tx_fc++;
    }
}

static void pm_rx_lmr(ethoam_cfm_t *c, ethoam_mep_t *m,
                      const ethoam_rxpkt_t *pkt, const uint8_t *pdu, int len)
{
    const ethoam_y1731_lmm_pdu_t *p = (const ethoam_y1731_lmm_pdu_t *)pdu;
    ethoam_txn_t                 *t;
    uint32_t                      tx_f, rx_f, tx_b, rx_b;

    if (len < (int)sizeof(*p)) {
        return;
    }
    t = ethoam_txn_find_peer(c->inst, ETHOAM_OP_SEND_LMM, m, pkt->l2.src_mac,
                              ntohl(p->tx_fc_f));
    if (t == NULL || memcmp(pkt->l2.dest_mac, m->sock->mac, 6) != 0) {
        return;
    }

    tx_f = ntohl(p->tx_fc_f);
    rx_f = ntohl(p->rx_fc_f);
    tx_b = ntohl(p->tx_fc_b);
    rx_b = m->rx_fc;

    /* Echoed forward counters must advance. Replayed or reordered samples
     * cannot manufacture the second sample needed for a measurement. */
    if (t->sent == 0 || (t->lm_have_base &&
        (uint32_t)(tx_f - t->lm_last_tx_f) >= 0x80000000u) ||
        (t->lm_have_base && tx_f == t->lm_last_tx_f)) {
        return;
    }
    if (!ethoam_txn_lmm_probe(t, tx_f, 1)) {
        return;
    }
    if (!t->reply_peer_set) {
        (void)memcpy_s(t->reply_peer, sizeof(t->reply_peer), pkt->l2.src_mac, 6);
        t->reply_peer_set = 1;
    }
    t->lm_last_tx_f = tx_f;
    t->recv++;
    if (!t->lm_have_base) {
        t->lm_have_base = 1;
        t->lm_tx_f_base = tx_f;
        t->lm_rx_f_base = rx_f;
        t->lm_tx_b_base = tx_b;
        t->lm_rx_b_base = rx_b;
        return;
    }

    /* Y.1731 clause 8.1: far-end loss uses the forward counters, near-end
     * loss the backward ones; each is a difference of differences. */
    {
        uint32_t dtx_f = tx_f - t->lm_tx_f_base;
        uint32_t drx_f = rx_f - t->lm_rx_f_base;
        uint32_t dtx_b = tx_b - t->lm_tx_b_base;
        uint32_t drx_b = rx_b - t->lm_rx_b_base;

        t->lm_far_tx    = dtx_f;
        t->lm_far_loss  = (dtx_f > drx_f) ? (dtx_f - drx_f) : 0;
        t->lm_near_tx   = dtx_b;
        t->lm_near_loss = (dtx_b > drx_b) ? (dtx_b - drx_b) : 0;
    }

    if (t->count > 0 && t->recv >= t->count) {
        ethoam_timer_cancel(&t->tick);
        ethoam_timer_cancel(&t->deadline);
        pm_lmm_done(t);
    }
}

static void pm_rx_slm(ethoam_cfm_t *c, ethoam_mep_t *m,
                      const ethoam_rxpkt_t *pkt, const uint8_t *pdu, int len)
{
    const ethoam_y1731_slm_pdu_t *in = (const ethoam_y1731_slm_pdu_t *)pdu;
    uint8_t                       buf[ETHOAM_MAX_FRAME];
    ethoam_y1731_slm_pdu_t       *out = (ethoam_y1731_slm_pdu_t *)buf;
    ethoam_l2_ctx_t               l2;
    int                           off;
    int                           cos;

    if (len < (int)sizeof(*in)) {
        return;
    }
    memset(buf, 0, sizeof(*out));
    /* A reply carries the version of the request it answers. */
    out->hdr.lvl_ver          = ETHOAM_LVL_VER_V(c->level,
                                    ETHOAM_VER_OF(in->hdr.lvl_ver));
    out->hdr.opcode           = ETHOAM_OPCODE_SLR;
    out->hdr.first_tlv_offset = ETHOAM_FTO_SLM;
    out->src_mep_id           = in->src_mep_id;
    out->rsp_mep_id           = htons((uint16_t)(m->mep_id & 0x1FFF));
    out->test_id              = in->test_id;
    out->tx_fc_f              = in->tx_fc_f;
    out->tx_fc_b              = htonl(m->tx_fc);

    off = (int)sizeof(*out);
    off = ethoam_tlv_terminate(buf, off, (int)sizeof(buf));
    if (off < 0) {
        return;
    }
    cos = (pkt->l2.ntags > 0) ? (int)((pkt->l2.tag[0].tci >> 13) & 0x07) : -1;
    ethoam_cfm_l2(m, pkt->l2.src_mac, cos, &l2);
    if (ethoam_sock_send(m->sock, &l2, buf, off, NULL, NULL) > 0) {
        m->tx_fc++;
    }
}

static void pm_rx_slr(ethoam_cfm_t *c, ethoam_mep_t *m,
                      const ethoam_rxpkt_t *pkt, const uint8_t *pdu, int len)
{
    const ethoam_y1731_slm_pdu_t *p = (const ethoam_y1731_slm_pdu_t *)pdu;
    ethoam_txn_t                 *t;

    if (len < (int)sizeof(*p)) {
        return;
    }
    t = ethoam_txn_find(c->inst, ETHOAM_OP_SEND_SLM, ntohl(p->test_id),
                         m, pkt->l2.src_mac);
    if (t == NULL || memcmp(pkt->l2.dest_mac, m->sock->mac, 6) != 0 ||
        ntohs(p->src_mep_id) != m->mep_id ||
        ntohs(p->rsp_mep_id) < ETHOAM_MEPID_MIN ||
        ntohs(p->rsp_mep_id) > ETHOAM_MEPID_MAX ||
        !ethoam_txn_accept_reply(t, ntohl(p->tx_fc_f) - 1u)) {
        return;
    }
    t->recv++;
    if (t->count > 0 && t->recv >= t->count) {
        ethoam_timer_cancel(&t->tick);
        ethoam_timer_cancel(&t->deadline);
        pm_slm_done(t);
    }
}

/* AIS and LCK are cleared when the injection stops; 3.5 periods without a
 * further PDU is the same detection rule CCM uses. */
static void pm_ais_expiry(void *arg)
{
    ethoam_cfm_t *c = (ethoam_cfm_t *)arg;

    if (c->ais_state) {
        c->ais_state = 0;
        ethoam_emit(c->inst, "ais state=CLR");
    }
}

static void pm_lck_expiry(void *arg)
{
    ethoam_cfm_t *c = (ethoam_cfm_t *)arg;

    if (c->lck_state) {
        c->lck_state = 0;
        ethoam_emit(c->inst, "lck state=CLR");
    }
}

static void pm_rx_ais(ethoam_cfm_t *c, const uint8_t *pdu, int len)
{
    const ethoam_y1731_ais_pdu_t *p = (const ethoam_y1731_ais_pdu_t *)pdu;
    int                           period;
    uint64_t                      win;

    if (len < (int)sizeof(*p)) {
        return;
    }
    /* Y.1731 encodes the AIS transmit period in flag bits 2-0: 4 = 1 s,
     * 6 = 1 min.  Anything else is treated as 1 s for the clear timer. */
    period = (ETHOAM_CCM_PERIOD(p->hdr.flags) == 6) ? 60 : 1;
    if (!c->ais_state || c->ais_period != period) {
        c->ais_state  = 1;
        c->ais_period = period;
        ethoam_emit(c->inst, "ais state=SET period=%ds", period);
    }
    win = (uint64_t)period * 1000000000ULL * 7ULL / 2ULL;
    ethoam_timer_arm(&c->ais_timer, win, 0, pm_ais_expiry, c);
}

static void pm_rx_lck(ethoam_cfm_t *c, const uint8_t *pdu, int len)
{
    const ethoam_y1731_ais_pdu_t *p = (const ethoam_y1731_ais_pdu_t *)pdu;
    int                           period;
    uint64_t                      win;

    if (len < (int)sizeof(*p)) {
        return;
    }
    period = (ETHOAM_CCM_PERIOD(p->hdr.flags) == 6) ? 60 : 1;
    if (!c->lck_state) {
        c->lck_state = 1;
        ethoam_emit(c->inst, "lck state=SET");
    }
    win = (uint64_t)period * 1000000000ULL * 7ULL / 2ULL;
    ethoam_timer_arm(&c->lck_timer, win, 0, pm_lck_expiry, c);
}

int ethoam_1731_rx(ethoam_cfm_t *c, ethoam_mep_t *m,
                   const ethoam_rxpkt_t *pkt, const uint8_t *pdu, int len)
{
    const ethoam_1ag_common_hdr_t *h = (const ethoam_1ag_common_hdr_t *)pdu;

    switch (h->opcode) {
    case ETHOAM_OPCODE_DMM: pm_rx_dmm(c, m, pkt, pdu, len); return 1;
    case ETHOAM_OPCODE_DMR: pm_rx_dmr(c, m, pkt, pdu, len);  return 1;
    case ETHOAM_OPCODE_LMM: pm_rx_lmm(c, m, pkt, pdu, len); return 1;
    case ETHOAM_OPCODE_LMR: pm_rx_lmr(c, m, pkt, pdu, len);  return 1;
    case ETHOAM_OPCODE_SLM: pm_rx_slm(c, m, pkt, pdu, len); return 1;
    case ETHOAM_OPCODE_SLR: pm_rx_slr(c, m, pkt, pdu, len);         return 1;
    case ETHOAM_OPCODE_AIS: pm_rx_ais(c, pdu, len);         return 1;
    case ETHOAM_OPCODE_LCK: pm_rx_lck(c, pdu, len);         return 1;
    default:
        /* Invalid or reserved opcodes are discarded, not relayed. */
        return 0;
    }
}

void __maybe_unused ethoam_1731_cancel_inst(int inst)
{
    ethoam_txn_cancel_inst(inst);
}
