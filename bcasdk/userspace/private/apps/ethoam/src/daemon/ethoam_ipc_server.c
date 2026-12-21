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
 * ethoam_ipc_server.c -- Unix SOCK_SEQPACKET server, client subscriptions,
 * the pending-transaction table and the request dispatcher.
 *
 * The daemon never blocks on a transaction: a send_* request becomes a
 * pending transaction with its own timer while the blocked CLI waits for the
 * terminal message.  The event loop keeps servicing every other instance, so
 * an outstanding LBR cannot stall the CCM timers of other instances and
 * produce false LOC alarms.
 */
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <sys/socket.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/un.h>

#include "ethoam_1731.h"
#include "ethoam_1ag.h"
#include "ethoam_3ah.h"
#include "ethoam_daemon.h"
#include "ethoam_output.h"

/*
 * How often the daemon re-checks that the socket file bind() published is
 * still the node clients reach.  One second sits comfortably inside the two
 * seconds ethoamctl spends retrying a connect, so recovery completes within
 * the single CLI invocation that noticed the problem.
 */
#define ETHOAM_SOCK_GUARD_NS  1000000000ull

#define ETHOAM_CLIENT_QUEUE 64

typedef struct {
    int      in_use;
    int      fd;
    uint32_t mask;          /* subscribed instances */
    int      streaming;     /* holds the connection open for events */
    int      failed;
    unsigned head, queued;
    ethoam_ipc_msg_t queue[ETHOAM_CLIENT_QUEUE];
} ethoam_client_t;

static ethoam_client_t g_client[ETHOAM_MAX_CLIENT];
static ethoam_txn_t    g_txn[ETHOAM_MAX_TXN];
static int             g_listen_fd   = -1;
static int             g_liveness_fd = -1;
static dev_t           g_listen_dev;      /* identity of the socket file that */
static ino_t           g_listen_ino;      /* bind() published; 0 if unknown   */
static ethoam_timer_t  g_path_guard;
static int             g_status_client = -1;   /* slot answering a status */

static int ethoam_has_active_instances(void);
static int ethoam_has_clients(void);

/* ------------------------------------------------------------------------- */
/* Clients                                                                   */
/* ------------------------------------------------------------------------- */

int ethoam_ipc_client_slot(int fd)
{
    int i;

    for (i = 0; i < ETHOAM_MAX_CLIENT; i++) {
        if (g_client[i].in_use && g_client[i].fd == fd) {
            return i;
        }
    }
    return -1;
}

/* Defer close until the event loop regains control: closing here can cancel
 * the transaction whose result is currently being dispatched. */
static void client_fail(ethoam_client_t *c)
{
    c->failed = 1;
    (void)shutdown(c->fd, SHUT_RDWR);
}

static void client_send(int slot, const ethoam_ipc_msg_t *msg)
{
    ethoam_client_t *c;
    ssize_t n;

    if (slot < 0 || slot >= ETHOAM_MAX_CLIENT || !g_client[slot].in_use) {
        return;
    }
    c = &g_client[slot];
    if (c->failed) {
        return;
    }
    if (c->queued == 0) {
        n = send(c->fd, msg, sizeof(*msg), MSG_DONTWAIT | MSG_NOSIGNAL);
        if (n == (ssize_t)sizeof(*msg)) {
            return;
        }
        if (n >= 0 || (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)) {
            client_fail(c);
            return;
        }
    }
    if (c->queued == ETHOAM_CLIENT_QUEUE) {
        /* An EOF makes failure visible to the CLI; never silently lose DONE. */
        ETHOAM_WARN("client %d output queue exhausted, disconnecting", slot);
        client_fail(c);
        return;
    }
    c->queue[(c->head + c->queued) % ETHOAM_CLIENT_QUEUE] = *msg;
    c->queued++;
    if (ethoam_loop_watch_write(c->fd, 1) != 0) {
        client_fail(c);
    }
}

int ethoam_ipc_server_flush(int fd)
{
    int slot = ethoam_ipc_client_slot(fd);
    ethoam_client_t *c;
    unsigned budget;

    if (slot < 0 || g_client[slot].failed) {
        return -1;
    }
    c = &g_client[slot];
    for (budget = 0; c->queued != 0 && budget < 16; budget++) {
        ssize_t n = send(fd, &c->queue[c->head], sizeof(c->queue[0]),
                         MSG_DONTWAIT | MSG_NOSIGNAL);

        if (n != (ssize_t)sizeof(c->queue[0])) {
            if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)) {
                return 0;
            }
            return -1;
        }
        c->head = (c->head + 1) % ETHOAM_CLIENT_QUEUE;
        c->queued--;
    }
    if (c->queued == 0 && ethoam_loop_watch_write(fd, 0) != 0) {
        return -1;
    }
    return 0;
}

void ethoam_ipc_send_event(int slot, const char *line)
{
    ethoam_ipc_msg_t msg;

    memset(&msg, 0, sizeof(msg));
    msg.magic = ETHOAM_IPC_MAGIC;
    msg.kind  = ETHOAM_MSG_EVENT;
    snprintf(msg.text, sizeof(msg.text), "%s", line);
    client_send(slot, &msg);
}

void ethoam_ipc_done(int slot, int code, const char *text)
{
    ethoam_ipc_msg_t msg;

    memset(&msg, 0, sizeof(msg));
    msg.magic = ETHOAM_IPC_MAGIC;
    msg.kind  = ETHOAM_MSG_DONE;
    msg.code  = code;
    if (text != NULL) {
        snprintf(msg.text, sizeof(msg.text), "%s", text);
    }
    client_send(slot, &msg);
}

/* True when this client asked to receive the event stream of inst. */
static int client_subscribed(int slot, int inst)
{
    uint32_t bit = (inst >= 0 && inst < ETHOAM_INST_MAX)
                   ? (1u << inst) : ETHOAM_INST_MASK_ALL;

    if (slot < 0 || slot >= ETHOAM_MAX_CLIENT || !g_client[slot].in_use) {
        return 0;
    }
    return (g_client[slot].streaming && (g_client[slot].mask & bit) != 0);
}

void ethoam_ipc_broadcast(int inst, const char *line)
{
    uint32_t bit = (inst >= 0 && inst < ETHOAM_INST_MAX)
                   ? (1u << inst) : ETHOAM_INST_MASK_ALL;
    int      i;

    for (i = 0; i < ETHOAM_MAX_CLIENT; i++) {
        if (!g_client[i].in_use || !g_client[i].streaming) {
            continue;
        }
        if ((g_client[i].mask & bit) == 0) {
            continue;
        }
        ethoam_ipc_send_event(i, line);
    }
}

static void ipc_sink(int inst, const char *line, void *arg)
{
    (void)arg;
    /* A status dump belongs to whoever asked for it, not to every monitor. */
    if (g_status_client >= 0) {
        ethoam_ipc_send_event(g_status_client, line);
        return;
    }
    ethoam_ipc_broadcast(inst, line);
}

void ethoam_ipc_client_close(int fd)
{
    int slot = ethoam_ipc_client_slot(fd);

    if (slot < 0) {
        return;
    }
    ethoam_txn_client_gone(slot);
    ethoam_loop_unwatch(fd);
    close(fd);
    memset(&g_client[slot], 0, sizeof(g_client[slot]));

    /*
     * A client just went away with nothing running and nobody else
     * connected: there is no longer any reason for this daemon to exist.
     * status/monitor never go through the STOP check below (dispatch()'s
     * op is never STOP for them), so without this a daemon they spawned
     * would sit idle forever once they disconnect.
     */
    if (!ethoam_has_active_instances() && !ethoam_has_clients()) {
        ETHOAM_INFO("idle with no instances and no clients, shutting down");
        ethoam_loop_stop();
    }
}

/* ------------------------------------------------------------------------- */
/* Listening socket                                                          */
/* ------------------------------------------------------------------------- */

/* A filesystem lock in a root-only directory cannot be reserved by an
 * unprivileged abstract-socket bind. Do not unlink its inode on shutdown. */
static int ipc_liveness_acquire(void)
{
    int fd = ethoam_lock_open();
    int saved;

    if (fd < 0) {
        return -1;
    }
    if (flock(fd, LOCK_EX | LOCK_NB) != 0) {
        saved = errno;
        close(fd);
        errno = saved;
        return -1;
    }
    return fd;
}

/*
 * Create, permission and publish a listening socket, recording the identity
 * of the filesystem node bind() created so ipc_path_guard() can tell that
 * node apart from a replacement.  Returns the new fd, or -1 with the reason
 * already logged.
 */
static int ipc_listen_open(void)
{
    struct sockaddr_un sa;
    struct stat        st;
    int                fd;

    fd = socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0);
    if (fd < 0) {
        ETHOAM_ERR("unix socket: %s", strerror(errno));
        return -1;
    }
    /*
     * The liveness token, not this file, is what proves exclusivity, so a
     * leftover socket file is always safe to clear: at startup it is the
     * residue of an unclean shutdown, and on a re-bind it is whatever
     * replaced the node this daemon published.
     */
    (void)unlink(ETHOAM_SOCK_PATH);

    memset(&sa, 0, sizeof(sa));
    sa.sun_family = AF_UNIX;
    snprintf(sa.sun_path, sizeof(sa.sun_path), "%s", ETHOAM_SOCK_PATH);

    if (bind(fd, (struct sockaddr *)&sa, sizeof(sa)) != 0) {
        ETHOAM_ERR("bind %s: %s", ETHOAM_SOCK_PATH, strerror(errno));
        close(fd);
        return -1;
    }
    if (chmod(ETHOAM_SOCK_PATH, 0600) != 0) {
        ETHOAM_WARN("chmod %s: %s", ETHOAM_SOCK_PATH, strerror(errno));
    }
    if (listen(fd, ETHOAM_MAX_CLIENT) != 0) {
        ETHOAM_ERR("listen: %s", strerror(errno));
        close(fd);
        return -1;
    }
    if (fcntl(fd, F_SETFL, O_NONBLOCK) != 0) {
        ETHOAM_WARN("listen O_NONBLOCK: %s", strerror(errno));
    }

    if (stat(ETHOAM_SOCK_PATH, &st) == 0) {
        g_listen_dev = st.st_dev;
        g_listen_ino = st.st_ino;
    } else {
        /* Identity unknown, so the guard below has nothing to compare and
         * stands down rather than re-binding on every tick. */
        g_listen_dev = 0;
        g_listen_ino = 0;
        ETHOAM_WARN("stat %s: %s", ETHOAM_SOCK_PATH, strerror(errno));
    }
    return fd;
}

/*
 * bind() publishes the socket name once and the kernel never reports its
 * removal, so a daemon whose file is deleted keeps a listening socket no
 * client can name.  The auto-start in ethoamctl cannot repair that either:
 * the replacement ethoamd it launches finds the liveness token held and
 * exits without re-creating the file, leaving a daemon that still runs every
 * OAM instance yet accepts no stop, status or cmd.  Re-binding here is what
 * keeps the specification Section 4.3 item 7 guarantee true for a daemon
 * that is already running.  Client connections are accepted fds, independent
 * of the listening socket, so a streaming monitor or start is not disturbed.
 */
static void ipc_path_guard(void *arg)
{
    struct stat st;
    int         fd;

    (void)arg;

    if (g_listen_ino == 0) {
        return;                      /* nothing to compare against */
    }
    if (stat(ETHOAM_SOCK_PATH, &st) == 0 &&
        st.st_dev == g_listen_dev && st.st_ino == g_listen_ino) {
        return;                      /* still our node */
    }

    fd = ipc_listen_open();
    if (fd < 0) {
        ETHOAM_ERR("%s is gone and could not be re-created",
                   ETHOAM_SOCK_PATH);
        return;                      /* keep the old fd; retry next tick */
    }
    if (g_listen_fd >= 0) {
        ethoam_loop_unwatch(g_listen_fd);
        close(g_listen_fd);
    }
    g_listen_fd = fd;
    (void)ethoam_loop_watch(g_listen_fd);
    ETHOAM_WARN("%s was removed; listening socket re-created",
                ETHOAM_SOCK_PATH);
}

int ethoam_ipc_server_init(void)
{
    g_liveness_fd = ipc_liveness_acquire();
    if (g_liveness_fd < 0) {
        ETHOAM_ERR("cannot acquire daemon lock: %s", strerror(errno));
        return -1;
    }

    g_listen_fd = ipc_listen_open();
    if (g_listen_fd < 0) {
        close(g_liveness_fd);
        g_liveness_fd = -1;
        return -1;
    }

    ethoam_timer_arm(&g_path_guard, ETHOAM_SOCK_GUARD_NS,
                     ETHOAM_SOCK_GUARD_NS, ipc_path_guard, NULL);

    ethoam_output_set_sink(ipc_sink, NULL);
    return g_listen_fd;
}

int ethoam_ipc_server_fd(void)
{
    return g_listen_fd;
}

void ethoam_ipc_server_fini(void)
{
    int i;

    for (i = 0; i < ETHOAM_MAX_CLIENT; i++) {
        if (g_client[i].in_use) {
            close(g_client[i].fd);
            memset(&g_client[i], 0, sizeof(g_client[i]));
        }
    }
    ethoam_timer_cancel(&g_path_guard);
    if (g_listen_fd >= 0) {
        close(g_listen_fd);
        g_listen_fd = -1;
    }
    (void)unlink(ETHOAM_SOCK_PATH);
    if (g_liveness_fd >= 0) {
        close(g_liveness_fd);
        g_liveness_fd = -1;
    }
}

int ethoam_ipc_server_accept(void)
{
    int fd;
    int i;

    fd = accept(g_listen_fd, NULL, NULL);
    if (fd < 0) {
        return -1;
    }
    (void)fcntl(fd, F_SETFD, FD_CLOEXEC);
    for (i = 0; i < ETHOAM_MAX_CLIENT; i++) {
        if (!g_client[i].in_use) {
            g_client[i].in_use = 1;
            g_client[i].fd     = fd;
            g_client[i].mask   = 0;
            (void)fcntl(fd, F_SETFL, O_NONBLOCK);
            return fd;
        }
    }
    ETHOAM_WARN("client table full, rejecting connection");
    close(fd);
    return -1;
}

/*
 * A request arrives as raw bytes, so no string field can be trusted to be
 * terminated.  Terminating them here means every later strcmp and snprintf on
 * the request is bounded by construction.
 */
static void req_sanitise(ethoam_ipc_req_t *req)
{
    int i;

    req->ifname[sizeof(req->ifname) - 1] = '\0';
    req->md[sizeof(req->md) - 1]         = '\0';
    req->ma[sizeof(req->ma) - 1]         = '\0';
    req->sub[sizeof(req->sub) - 1]       = '\0';
    req->sub2[sizeof(req->sub2) - 1]     = '\0';
    req->path[sizeof(req->path) - 1]     = '\0';

    if (req->tlv_argc < 0 || req->tlv_argc > ETHOAM_TLV_ARGC_MAX) {
        req->tlv_argc = 0;
    }
    for (i = 0; i < ETHOAM_TLV_ARGC_MAX; i++) {
        req->tlv_argv[i][ETHOAM_TLV_ARG_LEN - 1] = '\0';
    }
}

int ethoam_ipc_server_read(int fd)
{
    ethoam_ipc_req_t req;
    ssize_t          n;
    int              slot = ethoam_ipc_client_slot(fd);

    if (slot < 0 || g_client[slot].failed) {
        return -1;
    }
    n = recv(fd, &req, sizeof(req), 0);
    if (n == 0) {
        return -1;                  /* peer closed */
    }
    if (n < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) {
            return 0;
        }
        return -1;
    }
    if (n != (ssize_t)sizeof(req) || req.magic != ETHOAM_IPC_MAGIC ||
        req.version != ETHOAM_IPC_VERSION) {
        ethoam_ipc_done(slot, ETHOAM_RC_USAGE, "malformed request");
        return 0;
    }
    /* ETHOAM_INST_ALL (== ETHOAM_INST_MAX) is the only value above the ids. */
    if (req.inst < 0 || req.inst > ETHOAM_INST_MAX) {
        ethoam_ipc_done(slot, ETHOAM_RC_USAGE, "invalid instance");
        return 0;
    }
    req_sanitise(&req);
    ethoam_dispatch(slot, &req);
    return 0;
}

/* ------------------------------------------------------------------------- */
/* Transactions                                                              */
/* ------------------------------------------------------------------------- */

ethoam_txn_t *ethoam_txn_alloc(void)
{
    int i;

    for (i = 0; i < ETHOAM_MAX_TXN; i++) {
        if (!g_txn[i].in_use) {
            memset(&g_txn[i], 0, sizeof(g_txn[i]));
            g_txn[i].in_use = 1;
            g_txn[i].client = ETHOAM_TXN_NO_CLIENT;
            return &g_txn[i];
        }
    }
    return NULL;
}

void ethoam_txn_free(ethoam_txn_t *t)
{
    if (t == NULL || !t->in_use) {
        return;
    }
    ethoam_timer_cancel(&t->tick);
    ethoam_timer_cancel(&t->deadline);
    free(t->reply_bits);
    memset(t, 0, sizeof(*t));
}

int ethoam_txn_prepare_replies(ethoam_txn_t *t)
{
    if (t->count < 0 || t->count > ETHOAM_TXN_MAX_PROBES) {
        return -1;
    }
    t->reply_slots = t->count ? (uint32_t)t->count : ETHOAM_TXN_WINDOW;
    t->reply_bits = calloc((t->reply_slots + 7u) / 8u, 1);
    return t->reply_bits != NULL ? 0 : -1;
}

void ethoam_txn_probe_sent(ethoam_txn_t *t)
{
    /* For an indefinite SLM, reuse a bounded sliding window. Delayed replies
     * outside this window are ignored rather than counted more than once. */
    if (t->count == 0 && t->reply_bits != NULL) {
        uint32_t bit = (uint32_t)(t->sent - 1) % t->reply_slots;
        t->reply_bits[bit / 8u] &= (uint8_t)~(1u << (bit % 8u));
    }
}

int ethoam_txn_accept_reply(ethoam_txn_t *t, uint32_t probe)
{
    uint32_t bit;
    uint8_t mask;

    if (t->reply_bits == NULL || probe >= (uint32_t)t->sent) {
        return 0;
    }
    if (t->count == 0 && (uint32_t)t->sent - probe > t->reply_slots) {
        return 0;
    }
    bit = probe % t->reply_slots;
    mask = (uint8_t)(1u << (bit % 8u));
    if ((t->reply_bits[bit / 8u] & mask) != 0) {
        return 0;
    }
    t->reply_bits[bit / 8u] |= mask;
    return 1;
}

int ethoam_txn_lmm_probe(ethoam_txn_t *t, uint32_t counter, int consume)
{
    uint32_t i;
    uint32_t n = (uint32_t)t->sent < ETHOAM_TXN_WINDOW ?
                 (uint32_t)t->sent : ETHOAM_TXN_WINDOW;

    for (i = 0; i < n; i++) {
        uint8_t mask = (uint8_t)(1u << (i % 8u));

        if ((t->lm_pending[i / 8u] & mask) && t->lm_probe[i] == counter) {
            if (consume) {
                t->lm_pending[i / 8u] &= (uint8_t)~mask;
            }
            return 1;
        }
    }
    return 0;
}

ethoam_txn_t *ethoam_txn_find(int inst, uint32_t op, uint32_t id,
                             const ethoam_mep_t *m, const uint8_t src[6])
{
    int i;

    for (i = 0; i < ETHOAM_MAX_TXN; i++) {
        ethoam_txn_t *t = &g_txn[i];

        if (!t->in_use || t->inst != inst || t->op != op || t->mep != m ||
            t->sent == 0 || memcmp(src, "\0\0\0\0\0\0", 6) == 0 ||
            ethoam_mac_is_mcast(src)) {
            continue;
        }
        /* Linktrace can report intermediate MIPs. Only a target RlyHit may
         * finish it; LBR and SLR must come from the requested peer. */
        if (op != ETHOAM_OP_SEND_LTM && !ethoam_mac_is_mcast(t->target) &&
            memcmp(t->target, src, 6) != 0) {
            continue;
        }
        if (op == ETHOAM_OP_SEND_SLM) {
            if (t->test_id == id) {
                return t;
            }
        } else if (op == ETHOAM_OP_SEND_LTM) {
            if (t->txn_id == id) {
                return t;
            }
        } else if ((uint32_t)(id - t->txn_id) < (uint32_t)t->sent) {
            /* Unsigned subtraction also handles a probe range wrapping at 0.
             * Zero is an exact wire ID here, never a wildcard. */
            return t;
        }
    }
    return NULL;
}

void ethoam_txn_cancel_inst(int inst)
{
    int i;

    for (i = 0; i < ETHOAM_MAX_TXN; i++) {
        ethoam_txn_t *t = &g_txn[i];

        if (!t->in_use || t->inst != inst) {
            continue;
        }
        if (t->client != ETHOAM_TXN_NO_CLIENT) {
            ethoam_ipc_done(t->client, ETHOAM_RC_NO_INSTANCE,
                            "instance stopped");
        }
        ethoam_txn_free(t);
    }
}

void ethoam_txn_cancel_mep(const ethoam_mep_t *m)
{
    int i;

    for (i = 0; i < ETHOAM_MAX_TXN; i++) {
        ethoam_txn_t *t = &g_txn[i];

        if (!t->in_use || t->mep != m) {
            continue;
        }
        if (t->client != ETHOAM_TXN_NO_CLIENT) {
            ethoam_ipc_done(t->client, ETHOAM_RC_NO_INSTANCE, "MEP deleted");
        }
        ethoam_txn_free(t);
    }
}

ethoam_txn_t *ethoam_txn_find_peer(int inst, uint32_t op,
                                   const ethoam_mep_t *m, const uint8_t src[6],
                                   uint32_t echo)
{
    int i;

    for (i = 0; i < ETHOAM_MAX_TXN; i++) {
        ethoam_txn_t *t = &g_txn[i];

        if (!t->in_use || t->inst != inst || t->op != op || t->mep != m ||
            t->sent == 0 || memcmp(src, "\0\0\0\0\0\0", 6) == 0 ||
            ethoam_mac_is_mcast(src) ||
            (t->reply_peer_set && memcmp(t->reply_peer, src, 6) != 0) ||
            (op == ETHOAM_OP_SEND_LMM && !ethoam_txn_lmm_probe(t, echo, 0))) {
            continue;
        }
        if (ethoam_mac_is_mcast(t->target) ||
            memcmp(t->target, src, 6) == 0) {
            return t;
        }
    }
    return NULL;
}

void ethoam_txn_client_gone(int client)
{
    int i;

    for (i = 0; i < ETHOAM_MAX_TXN; i++) {
        ethoam_txn_t *t = &g_txn[i];

        if (!t->in_use || t->client != client) {
            continue;
        }
        /*
         * "-c 0" sends until told to stop and has no result line to deliver,
         * so once its caller is gone nothing can ever stop it or read it.
         * Bounded transactions are left to finish and be broadcast.
         */
        if (t->count == 0) {
            ethoam_txn_free(t);
            continue;
        }
        t->client = ETHOAM_TXN_NO_CLIENT;
    }
}

void ethoam_txn_complete(ethoam_txn_t *t, int rc, const char *line)
{
    char out[ETHOAM_IPC_TEXT_LEN];
    int  client = t->client;
    int  inst   = t->inst;

    (void)ethoam_format_line(out, sizeof(out), inst, "%s", line);

    /* Subscribers see the outcome of somebody else's send_*. */
    ethoam_ipc_broadcast(inst, out);

    /*
     * The blocked CLI issued the transaction; it is the caller, not a stream
     * subscriber, so the broadcast above does not reach it.  Hand it the one
     * result line directly before releasing it -- that line is the sole
     * result channel (specification sections 4.3 and 4.4).  A caller that is
     * also subscribed, such as a chained command line that is streaming,
     * would otherwise be given the same line twice.
     */
    if (client != ETHOAM_TXN_NO_CLIENT) {
        if (!client_subscribed(client, inst)) {
            ethoam_ipc_send_event(client, out);
        }
        ethoam_ipc_done(client, rc, NULL);
    }
    ethoam_txn_free(t);
}

/* ------------------------------------------------------------------------- */
/* Dispatcher                                                                */
/* ------------------------------------------------------------------------- */

void ethoam_fail(int client, int code, const char *op, const char *reason)
{
    char line[ETHOAM_IPC_TEXT_LEN];

    (void)ethoam_format_line(line, sizeof(line), ETHOAM_INST_ALL,
                             "error op=%s code=%d reason=\"%s\"",
                             op, code, reason);
    ethoam_ipc_send_event(client, line);
    ethoam_ipc_done(client, code, reason);
}

static const char *op_name(uint32_t op)
{
    switch (op) {
    case ETHOAM_OP_START:    return "start";
    case ETHOAM_OP_STOP:     return "stop";
    case ETHOAM_OP_CMD:      return "cmd";
    case ETHOAM_OP_ADD:      return "add";
    case ETHOAM_OP_DELETE:   return "delete";
    case ETHOAM_OP_ENABLE:   return "enable";
    case ETHOAM_OP_DISABLE:  return "disable";
    case ETHOAM_OP_TLV:      return "tlv";
    case ETHOAM_OP_SEND_LBM: return "send_lbm";
    case ETHOAM_OP_SEND_LTM: return "send_ltm";
    case ETHOAM_OP_SEND_DMM: return "send_dmm";
    case ETHOAM_OP_SEND_LMM: return "send_lmm";
    case ETHOAM_OP_SEND_SLM: return "send_slm";
    case ETHOAM_OP_STATUS:   return "status";
    case ETHOAM_OP_MONITOR:  return "monitor";
    default:                 return "unknown";
    }
}

static void dispatch_status(int inst)
{
    int i;

    if (inst >= 0 && inst < ETHOAM_INST_MAX) {
        if (inst == ETHOAM_INST_3AH) {
            ethoam_3ah_status();
        } else {
            ethoam_cfm_status(inst);
        }
        return;
    }
    ethoam_3ah_status();
    for (i = ETHOAM_INST_3AH + 1; i < ETHOAM_INST_MAX; i++) {
        ethoam_cfm_status(i);
    }
}

static int ethoam_has_active_instances(void)
{
    ethoam_3ah_t *ah = ethoam_3ah_get();
    int i;

    if (ah != NULL && ah->started) {
        return 1;
    }
    for (i = ETHOAM_INST_3AH + 1; i < ETHOAM_INST_MAX; i++) {
        ethoam_cfm_t *c = ethoam_cfm_get(i);
        if (c != NULL && c->started) {
            return 1;
        }
    }
    return 0;
}

static int ethoam_has_clients(void)
{
    int i;

    for (i = 0; i < ETHOAM_MAX_CLIENT; i++) {
        if (g_client[i].in_use) {
            return 1;
        }
    }
    return 0;
}

void ethoam_dispatch(int client, const ethoam_ipc_req_t *req)
{
    char err[256];
    int  rc = ETHOAM_RC_OK;
    int  inst = req->inst;

    err[0] = '\0';

    /*
     * A status dump or an event stream must reach the caller even though the
     * engines emit through the broadcast sink, so the subscription is
     * installed before the command runs.
     */
    if (req->op == ETHOAM_OP_MONITOR ||
        req->op == ETHOAM_OP_START || (req->flags & ETHOAM_REQF_STREAM) != 0) {
        g_client[client].streaming = 1;
        g_client[client].mask |= (inst >= 0 && inst < ETHOAM_INST_MAX)
                                 ? (1u << inst) : ETHOAM_INST_MASK_ALL;
    }

    switch (req->op) {
    case ETHOAM_OP_START:
        if (inst == ETHOAM_INST_3AH) {
            rc = ethoam_3ah_start(req, err, sizeof(err));
        } else {
            rc = ethoam_cfm_start(req, err, sizeof(err));
        }
        break;

    case ETHOAM_OP_STOP:
        if (inst == ETHOAM_INST_3AH) {
            rc = ethoam_3ah_stop();
        } else {
            rc = ethoam_cfm_stop(inst);
        }
        break;

    case ETHOAM_OP_CMD:
        rc = ethoam_3ah_cmd(req, err, sizeof(err));
        break;

    case ETHOAM_OP_ADD:
        rc = ethoam_cfm_add(req, err, sizeof(err));
        break;

    case ETHOAM_OP_DELETE:
        rc = ethoam_cfm_delete(req, err, sizeof(err));
        break;

    case ETHOAM_OP_ENABLE:
        rc = ethoam_cfm_ccm_control(req, 1, err, sizeof(err));
        break;

    case ETHOAM_OP_DISABLE:
        rc = ethoam_cfm_ccm_control(req, 0, err, sizeof(err));
        break;

    case ETHOAM_OP_TLV:
        rc = ethoam_cfm_tlv(req, err, sizeof(err));
        break;

    case ETHOAM_OP_SEND_LBM:
        rc = ethoam_cfm_send_lbm(req, client, err, sizeof(err));
        if (rc == ETHOAM_RC_OK) {
            return;                 /* answered when the transaction ends */
        }
        break;

    case ETHOAM_OP_SEND_LTM:
        rc = ethoam_cfm_send_ltm(req, client, err, sizeof(err));
        if (rc == ETHOAM_RC_OK) {
            return;
        }
        break;

    case ETHOAM_OP_SEND_DMM:
        rc = ethoam_1731_send_dmm(req, client, err, sizeof(err));
        if (rc == ETHOAM_RC_OK) {
            return;
        }
        break;

    case ETHOAM_OP_SEND_LMM:
        rc = ethoam_1731_send_lmm(req, client, err, sizeof(err));
        if (rc == ETHOAM_RC_OK) {
            return;
        }
        break;

    case ETHOAM_OP_SEND_SLM:
        rc = ethoam_1731_send_slm(req, client, err, sizeof(err));
        if (rc == ETHOAM_RC_OK) {
            return;
        }
        break;

    case ETHOAM_OP_STATUS:
        g_status_client = client;
        dispatch_status(inst);
        g_status_client = -1;
        break;

    case ETHOAM_OP_MONITOR:
        /* Read-only: attaches to the event stream without owning anything.
         * The subscription above is the whole implementation. */
        break;

    default:
        rc = ETHOAM_RC_USAGE;
        snprintf(err, sizeof(err), "unknown operation");
        break;
    }

    if (rc != ETHOAM_RC_OK) {
        ethoam_fail(client, rc, op_name(req->op),
                    (err[0] != '\0') ? err : "failed");
        return;
    }

    /*
     * Every request is acknowledged, including a streaming start: the CLI may
     * have further sections of a chained command line to submit before it
     * settles into the event stream.  Only send_* defers its DONE, and it
     * returned above.
     */
    ethoam_ipc_done(client, ETHOAM_RC_OK, NULL);
    if (req->op != ETHOAM_OP_MONITOR && (req->flags & ETHOAM_REQF_STREAM) == 0) {
        g_client[client].streaming = 0;
    }

    /*
     * No shutdown here even after the last stop: the same connection may
     * still carry further sections of a chained command line (for example
     * "1ag stop 1ag start ..."), and a daemon that has already left its loop
     * would drop them.  ethoam_ipc_client_close() shuts the daemon down once
     * the caller disconnects with nothing running and nobody else attached.
     */
}
