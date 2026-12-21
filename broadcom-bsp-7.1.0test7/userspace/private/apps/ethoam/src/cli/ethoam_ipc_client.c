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
 * ethoam_ipc_client.c -- client side of the ethoamctl <-> ethoamd protocol.
 *
 * If /var/run/ethoam.sock is unreachable the CLI starts ethoamd when none is
 * running and retries the connect, so no init-script ordering dependency is
 * introduced.
 */
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <sys/socket.h>
#include <sys/file.h>
#include <sys/un.h>
#include <sys/wait.h>

#include "ethoam_common.h"
#include "ethoam_ipc.h"
#include "ethoamctl_output.h"

void ethoam_req_init(ethoam_ipc_req_t *req, ethoam_op_t op, int inst)
{
    memset(req, 0, sizeof(*req));
    req->magic        = ETHOAM_IPC_MAGIC;
    req->version      = ETHOAM_IPC_VERSION;
    req->op           = (uint32_t)op;
    req->inst         = inst;
    req->level        = -1;
    req->mep_id       = -1;
    req->rmep_id      = -1;
    req->vlan         = -1;
    req->vlan2        = -1;
    req->cos          = -1;
    req->ccm_interval = -1;
    req->count        = -1;
    req->ttl          = -1;
    req->interval_ms  = -1;
    req->timeout_ms   = -1;
    req->oam_id       = -1;
}

static int ipc_try_connect(void)
{
    struct sockaddr_un sa;
    int                fd;

    fd = socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0);
    if (fd < 0) {
        return -1;
    }
    memset(&sa, 0, sizeof(sa));
    sa.sun_family = AF_UNIX;
    snprintf(sa.sun_path, sizeof(sa.sun_path), "%s", ETHOAM_SOCK_PATH);

    if (connect(fd, (struct sockaddr *)&sa, sizeof(sa)) != 0) {
        close(fd);
        return -1;
    }
    return fd;
}

/*
 * Probe the daemon liveness token: non-zero when an ethoamd is running.  The
 * distinction matters because the two causes of an unreachable socket need
 * opposite responses.  With no daemon at all, one has to be started.  With a
 * daemon alive but its socket file removed, the daemon re-creates the file
 * itself and retrying the connect is the entire recovery -- starting another
 * ethoamd would only produce a process that exits on the singleton check,
 * having re-created nothing and logged a misleading "already running".
 */
static int ipc_daemon_alive(void)
{
    int alive;
    int fd = ethoam_lock_open();

    if (fd < 0) {
        return -1;
    }
    if (flock(fd, LOCK_EX | LOCK_NB) == 0) {
        alive = 0;
    } else {
        alive = (errno == EWOULDBLOCK || errno == EAGAIN) ? 1 : -1;
    }
    close(fd);
    return alive;
}

static void ipc_spawn_daemon(void)
{
    pid_t pid = fork();

    if (pid < 0) {
        return;
    }
    if (pid == 0) {
        /* Primary: Broadcom CPE standard installation path (/bin/ethoamd) */
        execl(ETHOAM_DAEMON_PATH, "ethoamd", (char *)NULL);
        /* Fallback: standard Linux FHS paths (/usr/local/bin, /usr/bin) */
        execl("/usr/local/bin/ethoamd", "ethoamd", (char *)NULL);
        execl("/usr/bin/ethoamd", "ethoamd", (char *)NULL);
        _exit(127);
    }
    /* ethoamd detaches itself, so the direct child exits immediately. */
    (void)waitpid(pid, NULL, 0);
}

int ethoam_ipc_connect(int allow_spawn)
{
    struct timespec ts;
    int             fd;
    int             i;
    int             alive;

    fd = ipc_try_connect();
    if (fd >= 0) {
        return fd;
    }

    alive = ipc_daemon_alive();
    if (alive < 0) {
        return -1;
    }
    if (!alive) {
        if (!allow_spawn) {
            /* Nothing is running and the caller has nothing that needs a
             * daemon to exist (see ethoam_ipc.h). Skip the spawn: it would
             * only come up, find nothing to do, and self-shutdown again. */
            return -1;
        }
        ipc_spawn_daemon();
    }

    /*
     * Sampled often enough that the common case stays fast, and for long
     * enough to cover both a daemon still completing its startup and a live
     * daemon re-binding a socket file that was removed underneath it.
     */
    for (i = 0; i < 40; i++) {
        ts.tv_sec  = 0;
        ts.tv_nsec = 50000000L;         /* 50 ms */
        (void)nanosleep(&ts, NULL);

        fd = ipc_try_connect();
        if (fd >= 0) {
            return fd;
        }
    }
    return -1;
}

int ethoam_ipc_transact(int fd, const ethoam_ipc_req_t *req)
{
    ethoam_ipc_msg_t msg;

    if (send(fd, req, sizeof(*req), 0) != (ssize_t)sizeof(*req)) {
        ethoamctl_error("ipc", ETHOAM_RC_NO_DAEMON, "cannot send request");
        return ETHOAM_RC_NO_DAEMON;
    }

    for (;;) {
        ssize_t n = recv(fd, &msg, sizeof(msg), 0);

        if (n <= 0) {
            if (n < 0 && errno == EINTR) {
                continue;
            }
            ethoamctl_error("ipc", ETHOAM_RC_NO_DAEMON, "daemon closed the "
                            "connection");
            return ETHOAM_RC_NO_DAEMON;
        }
        if (n != (ssize_t)sizeof(msg) || msg.magic != ETHOAM_IPC_MAGIC) {
            continue;                   /* ignore anything unrecognised */
        }
        if (msg.kind == ETHOAM_MSG_EVENT) {
            ethoamctl_raw(msg.text);
            continue;
        }
        if (msg.kind == ETHOAM_MSG_DONE) {
            return msg.code;
        }
    }
}

/* Print events until the connection drops; used by start and monitor. */
int ethoam_ipc_stream(int fd)
{
    ethoam_ipc_msg_t msg;

    for (;;) {
        ssize_t n = recv(fd, &msg, sizeof(msg), 0);

        if (n <= 0) {
            if (n < 0 && errno == EINTR) {
                continue;
            }
            return ETHOAM_RC_OK;
        }
        if (n != (ssize_t)sizeof(msg) || msg.magic != ETHOAM_IPC_MAGIC) {
            continue;
        }
        if (msg.kind == ETHOAM_MSG_EVENT) {
            ethoamctl_raw(msg.text);
        }
    }
}
