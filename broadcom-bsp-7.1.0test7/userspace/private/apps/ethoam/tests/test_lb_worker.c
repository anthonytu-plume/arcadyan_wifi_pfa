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

/* Run the real worker state machine with fake tc/fcctl operations. */
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/prctl.h>
#include <unistd.h>

#include "ethoam_3ah.h"

static int fake_failure;
static int fake_hang;
static int callbacks;
static int last_enable, last_success;
static int inherited_fd = -1;
static int inherited_peer = -1;

static int fake_stat(const char *path, struct stat *st)
{
    if (strncmp(path, "/sbin/tc", sizeof("/sbin/tc")) == 0) {
        memset(st, 0, sizeof(*st));
        st->st_mode = S_IFREG | 0755;
        return 0;
    }
    errno = ENOENT;
    return -1;
}

static int fake_system(const char *command)
{
    int death_signal = 0;

    if (prctl(PR_GET_PDEATHSIG, &death_signal) != 0 || death_signal != SIGTERM) {
        _exit(91);
    }
    /* Child helpers must not keep the daemon's IPC sockets/lock alive. */
    if (fcntl(inherited_fd, F_GETFD) >= 0 || errno != EBADF ||
        fcntl(inherited_peer, F_GETFD) >= 0 || errno != EBADF) {
        _exit(90);
    }
    if (fake_hang) {
        for (;;) { pause(); }
    }
    usleep(10000);
    return fake_failure && strstr(command, "filter add") != NULL ? 1 : 0;
}

static FILE *fake_popen(const char *command, const char *mode)
{
    (void)command; (void)mode;
    return tmpfile();                 /* no filters remain after fake delete */
}
static int fake_pclose(FILE *fp) { return fclose(fp); }

void ethoam_3ah_lb_result(int enable, int success)
{
    callbacks++;
    last_enable = enable;
    last_success = success;
}

#define stat(path, st) fake_stat(path, st)
#define system(command) fake_system(command)
#define popen(command, mode) fake_popen(command, mode)
#define pclose(fp) fake_pclose(fp)
#include "../src/daemon/ethoam_3ah_lb.c"
#undef stat
#undef system
#undef popen
#undef pclose

static int timer_ticks;
static void progress(void *arg) { (void)arg; timer_ticks++; }

static void drain(void)
{
    uint64_t deadline = ethoam_now_ns() + 3000000000ULL;

    while (ethoam_3ah_lb_busy() && ethoam_now_ns() < deadline) {
        ethoam_timer_dispatch();
        usleep(1000);
    }
    assert(!ethoam_3ah_lb_busy());
}

int main(void)
{
    ethoam_3ah_t o;
    ethoam_timer_t heartbeat;
    int fds[2];
    uint64_t before;

    memset(&o, 0, sizeof(o));
    memset(&heartbeat, 0, sizeof(heartbeat));
    snprintf(o.ifname, sizeof(o.ifname), "eth0");
    assert(pipe(fds) == 0);
    inherited_fd = fds[0]; inherited_peer = fds[1];
    ethoam_timer_arm(&heartbeat, 1000000ULL, 1000000ULL, progress, NULL);
    before = ethoam_now_ns();
    assert(ethoam_3ah_lb_enable(&o) == 0);
    assert(ethoam_now_ns() - before < 500000000ULL);
    assert(ethoam_3ah_lb_enable(&o) == -1); /* one worker only */
    drain();
    assert(callbacks == 1 && last_enable == 1 && last_success == 1);
    assert(timer_ticks > 1);           /* timers run while the tools wait */
    assert(ethoam_3ah_lb_enable(&o) == -1); /* post-transition rate limit */
    ethoam_3ah_lb_disable(&o);
    drain();
    assert(last_enable == 0 && last_success == 1);

    callbacks = 0;
    g_lb_job.next_enable = 0;
    assert(ethoam_3ah_lb_enable(&o) == 0);
    ethoam_3ah_lb_disable(&o);          /* disable arrives during enable */
    drain();
    assert(callbacks == 1 && last_enable == 0 && last_success == 1);

    fake_failure = 1;
    callbacks = 0;
    g_lb_job.next_enable = 0;
    assert(ethoam_3ah_lb_enable(&o) == 0);
    drain();
    assert(callbacks == 1 && last_enable == 0 && last_success == 1);
    fake_failure = 0;

    fake_hang = 1;
    callbacks = 0;
    ethoam_3ah_lb_disable(&o);
    g_lb_job.deadline = ethoam_now_ns() + 100000000ULL;
    drain();
    assert(callbacks == 1 && last_enable == 0 && last_success == 0);
    assert(g_lb_job.dirty);
    fake_hang = 0;
    assert(ethoam_3ah_lb_cleanup("eth1") == -1);
    drain();
    assert(!g_lb_job.dirty && strncmp(g_lb_job.ifname, "eth0", 5) == 0);
    assert(ethoam_3ah_lb_cleanup("eth1") == 1);
    drain();
    assert(!g_lb_job.dirty);
    ethoam_timer_cancel(&heartbeat);
    ethoam_timer_fini();
    close(fds[0]); close(fds[1]);
    puts("EthOAM loopback worker regressions: PASS");
    return 0;
}
