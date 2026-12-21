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
 * ethoam_daemon.h -- daemon-internal glue: the pending-transaction table, the
 * IPC server surface and the event-loop registration helpers.
 *
 * Not used by ethoamctl; the CLI only ever sees ethoam_ipc.h.
 */
#ifndef _ETHOAM_DAEMON_H_
#define _ETHOAM_DAEMON_H_

#include <stdint.h>
#include "ethoam_common.h"
#include "ethoam_ipc.h"
#include "ethoam_socket.h"
#include "ethoam_timer.h"
#include "ethoam_1ag.h"

/* ---- pending transactions ---------------------------------------------- */

#define ETHOAM_TXN_NO_CLIENT  (-1)
#define ETHOAM_TXN_MAX_PROBES 1000000
#define ETHOAM_TXN_WINDOW     1024u

typedef struct ethoam_txn {
    int              in_use;
    uint32_t         op;              /* ETHOAM_OP_SEND_* */
    int              inst;
    int              client;          /* IPC client slot to answer */
    ethoam_mep_t    *mep;

    uint8_t          target[6];
    uint8_t          reply_peer[6];
    int              reply_peer_set;
    int              cos;
    uint32_t         txn_id;          /* LBM / LTM transaction identifier */
    uint32_t         test_id;         /* SLM test identifier */
    int              ttl;

    int              count;           /* 0 = send forever */
    int              sent;
    int              recv;
    int              interval_ms;
    int              timeout_ms;
    uint8_t         *reply_bits;      /* bounded per-probe duplicate tracking */
    uint32_t         reply_slots;

    /* Two-way delay, all values in nanoseconds. */
    uint64_t         t1_ns;
    uint64_t         delay_min;
    uint64_t         delay_max;
    uint64_t         delay_sum;
    uint64_t         last_delay;
    uint64_t         fdv_sum;
    int              fdv_n;
    int              ts_kernel;

    /* Frame-loss baselines (Y.1731 clause 8.1). */
    int              lm_have_base;
    uint32_t         lm_last_tx_f;
    uint32_t         lm_probe[ETHOAM_TXN_WINDOW];
    uint8_t          lm_pending[ETHOAM_TXN_WINDOW / 8u];
    uint32_t         lm_tx_f_base, lm_rx_f_base, lm_tx_b_base, lm_rx_b_base;
    uint32_t         lm_near_loss, lm_far_loss;
    uint32_t         lm_near_tx, lm_far_tx;

    /* Linktrace replies. */
    int              ltr_n;
    uint8_t          ltr_mac[ETHOAM_MAX_LTR][6];

    ethoam_timer_t   tick;            /* next transmit          */
    ethoam_timer_t   deadline;        /* overall timeout        */
} ethoam_txn_t;

ethoam_txn_t *ethoam_txn_alloc(void);
void          ethoam_txn_free(ethoam_txn_t *t);
int           ethoam_txn_prepare_replies(ethoam_txn_t *t);
void          ethoam_txn_probe_sent(ethoam_txn_t *t);
int           ethoam_txn_accept_reply(ethoam_txn_t *t, uint32_t probe);
int           ethoam_txn_lmm_probe(ethoam_txn_t *t, uint32_t counter, int consume);
ethoam_txn_t *ethoam_txn_find(int inst, uint32_t op, uint32_t id,
                             const ethoam_mep_t *m, const uint8_t src[6]);
void          ethoam_txn_cancel_inst(int inst);
void          ethoam_txn_cancel_mep(const ethoam_mep_t *m);
/* Find a pending transaction of op owned by mep whose target is src (or a
 * multicast target). DMR carries no transaction ID. LMR additionally matches
 * echo against the forward counter of a successfully transmitted probe. */
ethoam_txn_t *ethoam_txn_find_peer(int inst, uint32_t op,
                                   const ethoam_mep_t *m, const uint8_t src[6],
                                   uint32_t echo);
void          ethoam_txn_client_gone(int client);

/*
 * Finish a transaction: emit the single result line, answer the blocked CLI
 * with rc, and release the slot.
 */
void ethoam_txn_complete(ethoam_txn_t *t, int rc, const char *line);

/* ---- IPC server -------------------------------------------------------- */

int  ethoam_ipc_server_init(void);
int  ethoam_ipc_server_fd(void);
void ethoam_ipc_server_fini(void);

/* Accept a connection; returns the new client fd or -1. */
int  ethoam_ipc_server_accept(void);

/* Service a readable client fd.  Returns 0 to keep it, -1 to close it. */
int  ethoam_ipc_server_read(int fd);
int  ethoam_ipc_server_flush(int fd);

/* Send one already formatted event line to every subscriber of inst. */
void ethoam_ipc_broadcast(int inst, const char *line);

/* Send an event line to one client only (used for status dumps). */
void ethoam_ipc_send_event(int client, const char *line);

/* Terminate a client's command with an exit code and an optional reason. */
void ethoam_ipc_done(int client, int code, const char *text);

void ethoam_ipc_client_close(int fd);
int  ethoam_ipc_client_slot(int fd);

/* ---- request dispatcher ------------------------------------------------ */

void ethoam_dispatch(int client, const ethoam_ipc_req_t *req);

/* ---- event loop -------------------------------------------------------- */

int  ethoam_loop_watch(int fd);
int  ethoam_loop_watch_write(int fd, int enable);
void ethoam_loop_unwatch(int fd);
void ethoam_loop_stop(void);

/* Emit a "cli: error" line to one client and terminate its command. */
void ethoam_fail(int client, int code, const char *op, const char *reason);

#endif /* _ETHOAM_DAEMON_H_ */
