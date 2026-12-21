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
 * ethoam_main.c -- ethoamd entry point and epoll event loop.
 *
 * The loop watches the IPC listening socket, every CLI connection, the shared
 * per-interface AF_PACKET sockets, the rtnetlink monitor, one timerfd and a
 * signalfd.  Nothing in the loop ever blocks, which is what lets a pending
 * send_* transaction coexist with 3.3 ms CCM timers.
 */
#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <sys/epoll.h>
#include <sys/mman.h>
#include <sys/signalfd.h>

#include "ethoam_1ag.h"
#include "ethoam_3ah.h"
#include "ethoam_common.h"
#include "ethoam_daemon.h"
#include "ethoam_netlink.h"
#include "ethoam_output.h"
#include "ethoam_socket.h"
#include "ethoam_timer.h"

#define ETHOAM_EPOLL_EVENTS  32

static int g_epfd    = -1;
static int g_running = 1;

int ethoam_loop_watch(int fd)
{
    struct epoll_event ev;

    if (g_epfd < 0 || fd < 0) {
        return -1;
    }
    memset(&ev, 0, sizeof(ev));
    ev.events  = EPOLLIN;
    ev.data.fd = fd;
    if (epoll_ctl(g_epfd, EPOLL_CTL_ADD, fd, &ev) != 0) {
        if (errno != EEXIST) {
            ETHOAM_ERR("epoll add %d: %s", fd, strerror(errno));
            return -1;
        }
    }
    return 0;
}

int ethoam_loop_watch_write(int fd, int enable)
{
    struct epoll_event ev;

    memset(&ev, 0, sizeof(ev));
    ev.events = EPOLLIN | (enable ? EPOLLOUT : 0);
    ev.data.fd = fd;
    return epoll_ctl(g_epfd, EPOLL_CTL_MOD, fd, &ev);
}

void ethoam_loop_unwatch(int fd)
{
    if (g_epfd >= 0 && fd >= 0) {
        (void)epoll_ctl(g_epfd, EPOLL_CTL_DEL, fd, NULL);
    }
}

void ethoam_loop_stop(void)
{
    g_running = 0;
}

/*
 * Sockets are created and destroyed as instances come and go, so the epoll
 * set is reconciled once per iteration rather than from inside the socket
 * layer.  EPOLL_CTL_ADD on an already registered fd returns EEXIST, which
 * ethoam_loop_watch treats as success.
 */
static void loop_sync_packet_sockets(void)
{
    int i;

    for (i = 0; i < ethoam_sock_count(); i++) {
        ethoam_sock_t *s = ethoam_sock_by_index(i);

        if (s != NULL && s->fd >= 0) {
            (void)ethoam_loop_watch(s->fd);
        }
    }
}

static void loop_rx(ethoam_sock_t *s)
{
    ethoam_rxpkt_t pkt;
    int            guard;

    for (guard = 0; guard < 64; guard++) {
        int rc = ethoam_sock_recv(s, &pkt);

        if (rc <= 0) {
            return;
        }

        /* With the user-space reflector the OAM filter is detached, so data
         * frames arrive here and are reflected before any OAM parsing. */
        if (ethoam_3ah_lb_reflect(s, pkt.raw, pkt.raw_len)) {
            continue;
        }

        if (pkt.l2.ethertype == ETHOAM_ETH_P_SLOW) {
            ethoam_3ah_rx(s, &pkt);
        } else if (pkt.l2.ethertype == ETHOAM_ETH_P_CFM) {
            (void)ethoam_cfm_rx(s, &pkt);
        }
    }
}

/*
 * Signal delivery into the epoll set.
 *
 * signalfd is preferred, but it is compiled out of some kernels
 * (CONFIG_SIGNALFD off), where it fails with ENOSYS.  Falling back to a
 * self-pipe keeps the dying-gasp-on-SIGTERM path of specification section 6.4
 * working there instead of losing it silently; the handler only writes one
 * byte, so it stays async-signal-safe and the loop does the real work.
 */
static int g_selfpipe[2] = { -1, -1 };

static void loop_signal_handler(int signo)
{
    unsigned char b = (unsigned char)signo;

    if (g_selfpipe[1] >= 0) {
        ssize_t n = write(g_selfpipe[1], &b, 1);

        (void)n;                /* nothing useful to do if the pipe is full */
    }
}

static int loop_selfpipe(void)
{
    struct sigaction sa;

    if (pipe(g_selfpipe) != 0) {
        ETHOAM_ERR("pipe: %s", strerror(errno));
        return -1;
    }
    (void)fcntl(g_selfpipe[0], F_SETFL, O_NONBLOCK);
    (void)fcntl(g_selfpipe[1], F_SETFL, O_NONBLOCK);
    (void)fcntl(g_selfpipe[0], F_SETFD, FD_CLOEXEC);
    (void)fcntl(g_selfpipe[1], F_SETFD, FD_CLOEXEC);

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = loop_signal_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    if (sigaction(SIGTERM, &sa, NULL) != 0 ||
        sigaction(SIGINT, &sa, NULL) != 0 ||
        sigaction(SIGHUP, &sa, NULL) != 0) {
        ETHOAM_ERR("sigaction: %s", strerror(errno));
        close(g_selfpipe[0]);
        close(g_selfpipe[1]);
        g_selfpipe[0] = -1;
        g_selfpipe[1] = -1;
        return -1;
    }
    return g_selfpipe[0];
}

/* Returns the readable fd; *is_signalfd tells the loop how to drain it. */
static int loop_signal_fd(int *is_signalfd)
{
    sigset_t mask;
    int      fd;

    *is_signalfd = 0;

    sigemptyset(&mask);
    sigaddset(&mask, SIGTERM);
    sigaddset(&mask, SIGINT);
    sigaddset(&mask, SIGHUP);
    if (sigprocmask(SIG_BLOCK, &mask, NULL) == 0) {
        fd = signalfd(-1, &mask, SFD_NONBLOCK | SFD_CLOEXEC);
        if (fd >= 0) {
            *is_signalfd = 1;
            return fd;
        }
        ETHOAM_WARN("signalfd unavailable (%s), using a self-pipe",
                    strerror(errno));
        /* The handlers below can only run with the signals unblocked. */
        (void)sigprocmask(SIG_UNBLOCK, &mask, NULL);
    } else {
        ETHOAM_WARN("sigprocmask: %s", strerror(errno));
    }
    return loop_selfpipe();
}

static void usage(const char *prog)
{
    fprintf(stderr,
            "Usage: %s [-d] [-f] [-v] [--ts mono]\n"
            "  -d             increase debug verbosity (repeatable)\n"
            "  -f             stay in the foreground\n"
            "  -v, --version  print software version and build timestamp\n"
            "  -h, --help     print this help message\n"
            "  --ts mono      timestamp events as seconds since boot\n",
            prog);
}

/*
 * Fork the invoking process into the background only after every fallible
 * init step (epoll, timer, signal, rtnetlink, IPC listen socket) has already
 * succeeded in it.  glibc's daemon() forks first and lets the original
 * process exit(0) immediately, which is too early: a later failure -- such
 * as ethoam_ipc_server_init() finding another live ethoamd -- would then run
 * in the detached child, with no way left to report a non-zero exit status
 * to whoever launched ethoamd. Doing the fork here instead means a failed
 * caller-visible exit(1) never happens after this point, only setsid/chdir
 * and closing the standard streams remain, none of which carry a meaningful
 * failure the caller needs to see.
 *
 * noclose keeps stdout/stderr attached when debug logging is enabled, same
 * as the "nochdir, noclose" pair daemon() takes.
 */
static int ethoam_daemonize(int noclose)
{
    pid_t pid = fork();

    if (pid < 0) {
        return -1;
    }
    if (pid > 0) {
        _exit(0);                   /* caller-visible success already decided */
    }

    if (setsid() < 0) {
        return -1;
    }
    (void)chdir("/");

    if (!noclose) {
        int fd = open("/dev/null", O_RDWR);

        if (fd >= 0) {
            (void)dup2(fd, STDIN_FILENO);
            (void)dup2(fd, STDOUT_FILENO);
            (void)dup2(fd, STDERR_FILENO);
            if (fd > STDERR_FILENO) {
                close(fd);
            }
        }
    }
    return 0;
}

int main(int argc, char **argv)
{
    int  timer_fd;
    int  sig_fd;
    int  sig_is_signalfd = 0;
    int  nl_fd;
    int  listen_fd;
    int  foreground = 0;
    int  ret = 0;
    int  i;
    struct sigaction child_action;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-d") == 0) {
            ethoam_debug_level++;
        } else if (strcmp(argv[i], "-f") == 0) {
            foreground = 1;
        } else if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--version") == 0) {
            printf("ethoamd version %s (%s %s)\n", ETHOAM_VERSION, __DATE__, __TIME__);
            return ETHOAM_RC_OK;
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            usage(argv[0]);
            return ETHOAM_RC_OK;
        } else if (strcmp(argv[i], "--ts") == 0 && i + 1 < argc) {
            if (strcmp(argv[++i], "mono") == 0) {
                ethoam_ts_mode = ETHOAM_TS_MODE_MONO;
            }
        } else {
            usage(argv[0]);
            return ETHOAM_RC_USAGE;
        }
    }

    /* The loopback worker must remain waitable even when our launcher
     * ignored SIGCHLD or used SA_NOCLDWAIT. Polling reaps each worker. */
    memset(&child_action, 0, sizeof(child_action));
    child_action.sa_handler = SIG_DFL;
    sigemptyset(&child_action.sa_mask);
    if (sigaction(SIGCHLD, &child_action, NULL) != 0) {
        ETHOAM_ERR("sigaction SIGCHLD: %s", strerror(errno));
        return 1;
    }

    g_epfd = epoll_create1(EPOLL_CLOEXEC);
    if (g_epfd < 0) {
        ETHOAM_ERR("epoll_create1: %s", strerror(errno));
        return 1;
    }

    timer_fd = ethoam_timer_init();
    sig_fd   = loop_signal_fd(&sig_is_signalfd);
    nl_fd    = ethoam_netlink_init();
    listen_fd = ethoam_ipc_server_init();
    if (timer_fd < 0 || listen_fd < 0) {
        ETHOAM_ERR("initialisation failed");
        ret = 1;
        goto out_cleanup;
    }

    if (!foreground) {
        if (ethoam_daemonize(ethoam_debug_level > 0 ? 1 : 0) != 0) {
            ETHOAM_ERR("daemonize: %s", strerror(errno));
            ret = 1;
            goto out_cleanup;
        }
    }

    /*
     * MCL_CURRENT only, and only after daemonizing: memory locks are not
     * inherited across fork, so locking before ethoam_daemonize() would lock
     * pages in a process that is about to exit and lock nothing in the one
     * that keeps running.  A blanket MCL_FUTURE on a 128-256 MB CPE risks
     * runtime allocation failure; packet buffers and per-MEP state are
     * pre-allocated at start instead.
     */
    if (mlockall(MCL_CURRENT) != 0) {
        ETHOAM_WARN("mlockall: %s", strerror(errno));
    }

    (void)ethoam_loop_watch(timer_fd);
    (void)ethoam_loop_watch(listen_fd);
    if (sig_fd >= 0) {
        (void)ethoam_loop_watch(sig_fd);
    }
    if (nl_fd >= 0) {
        (void)ethoam_loop_watch(nl_fd);
    }

    ETHOAM_INFO("ethoamd %s ready, outputVersion=%d",
                ETHOAM_DAEMON_VERSION, ETHOAM_OUTPUT_VERSION);

    while (g_running) {
        struct epoll_event evs[ETHOAM_EPOLL_EVENTS];
        int                n;
        int                k;

        loop_sync_packet_sockets();

        n = epoll_wait(g_epfd, evs, ETHOAM_EPOLL_EVENTS, 1000);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            ETHOAM_ERR("epoll_wait: %s", strerror(errno));
            break;
        }

        for (k = 0; k < n; k++) {
            int            fd = evs[k].data.fd;
            ethoam_sock_t *s;

            if (fd == timer_fd) {
                ethoam_timer_dispatch();
                continue;
            }
            /*
             * Queried rather than compared against the fd captured at init:
             * the IPC server re-binds, and so changes fd, if its socket file
             * is removed underneath it.
             */
            if (fd == ethoam_ipc_server_fd()) {
                int cfd = ethoam_ipc_server_accept();

                if (cfd >= 0) {
                    (void)ethoam_loop_watch(cfd);
                }
                continue;
            }
            if (sig_fd >= 0 && fd == sig_fd) {
                if (sig_is_signalfd) {
                    struct signalfd_siginfo si;

                    while (read(sig_fd, &si, sizeof(si)) ==
                           (ssize_t)sizeof(si)) {
                        if (si.ssi_signo == SIGTERM ||
                            si.ssi_signo == SIGINT) {
                            /* Best-effort gasp before the process leaves. */
                            ethoam_3ah_shutdown_gasp();
                            g_running = 0;
                        }
                    }
                } else {
                    unsigned char b;

                    while (read(sig_fd, &b, 1) == 1) {
                        if (b == SIGTERM || b == SIGINT) {
                            ethoam_3ah_shutdown_gasp();
                            g_running = 0;
                        }
                    }
                }
                continue;
            }
            if (nl_fd >= 0 && fd == nl_fd) {
                ethoam_netlink_read();
                continue;
            }

            s = ethoam_sock_by_fd(fd);
            if (s != NULL) {
                loop_rx(s);
                continue;
            }

            /* Anything left is a CLI connection. */
            if ((evs[k].events & (EPOLLERR | EPOLLHUP)) != 0 ||
                ((evs[k].events & EPOLLOUT) != 0 &&
                 ethoam_ipc_server_flush(fd) != 0) ||
                ((evs[k].events & EPOLLIN) != 0 &&
                 ethoam_ipc_server_read(fd) != 0)) {
                ethoam_ipc_client_close(fd);
            }
        }

        /* Timers whose deadline passed while the loop was busy elsewhere. */
        ethoam_timer_dispatch();
    }

    /*
     * Release instances explicitly: a 3ah port that a peer has looped back
     * owns tc reflection rules in the kernel, and leaving them behind turns
     * an orderly SIGTERM into a dead interface.
     */
    (void)ethoam_3ah_stop();
    for (i = ETHOAM_INST_3AH + 1; i < ETHOAM_INST_MAX; i++) {
        (void)ethoam_cfm_stop(i);
    }

    /* Only shutdown waits for the final cleanup; all instances are stopped.
     * During normal operation tc transitions never block the event loop. */
    while (ethoam_3ah_lb_busy()) {
        ethoam_timer_dispatch();
        usleep(10000);
    }

out_cleanup:
    /*
     * ethoam_ipc_server_fini() unlinks the socket path, so it must only run
     * when this process owns the listener: a failed init may be caused by
     * another live ethoamd that owns it.
     */
    if (listen_fd >= 0) {
        ethoam_ipc_server_fini();
    }
    ethoam_netlink_fini();
    ethoam_timer_fini();
    if (sig_fd >= 0) {
        close(sig_fd);
    }
    if (g_selfpipe[0] >= 0) {
        close(g_selfpipe[0]);
        g_selfpipe[0] = -1;
    }
    if (g_selfpipe[1] >= 0) {
        close(g_selfpipe[1]);
        g_selfpipe[1] = -1;
    }
    close(g_epfd);
    g_epfd = -1;
    return ret;
}
