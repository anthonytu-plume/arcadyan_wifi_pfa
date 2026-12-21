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
 * ethoam_3ah_lb.c -- data-frame reflection for 802.3ah remote loopback.
 *
 * Data-frame reflection runs in the kernel fast path via tc clsact plus mirred
 * at the netdev ingress point.  Both OAM EtherTypes are passed through before
 * the reflect rule: reflecting CFM would send every 1ag and 1731 instance on the
 * interface its own CCMs back and corrupt remote-MEP and LOC state for the
 * duration of the loopback.  A carrier test that needs the literal Clause 57
 * behaviour asks for it with "3ah cmd loopback 1 strict".
 *
 * A serialized child configures tc while the shared event loop keeps running.
 * Activation is reported only after successful completion. Failed or obsolete
 * enables are followed by cleanup; there is no userspace reflection fallback.
 */
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <unistd.h>

#include "ethoam_3ah.h"
#include "ethoam_output.h"

static int lb_exists(const char *path)
{
    struct stat st;

    return (stat(path, &st) == 0 && S_ISREG(st.st_mode)) ? 1 : 0;
}

static const char *lb_tc_path(void)
{
    static const char *const cand[] = { "/sbin/tc", "/bin/tc", "/usr/sbin/tc" };
    unsigned i;

    for (i = 0; i < sizeof(cand) / sizeof(cand[0]); i++) {
        if (lb_exists(cand[i])) {
            return cand[i];
        }
    }
    return NULL;
}

static int lb_run(const char *fmt, ...)
{
    char    argstr[448];
    char    cmd[512];
    va_list ap;
    int     rc;

    va_start(ap, fmt);
    vsnprintf(argstr, sizeof(argstr), fmt, ap);
    va_end(ap);

    /* Discard the tool's own diagnostics: the caller decides what to report. */
    snprintf(cmd, sizeof(cmd), "%s >/dev/null 2>&1", argstr);
    rc = system(cmd);
    return (rc == 0) ? 0 : -1;
}

/*
 * Flow cache acceleration can forward data frames without ever reaching
 * the ingress qdisc, which would make loopback silently reflect nothing.
 * Flush flow entries specifically for this interface on both entry and exit:
 * - On entry: ensures existing accelerated flows are redirected into Linux tc.
 * - On exit: removes any reflect-to-myself entries learned during loopback.
 * Only the specific interface is flushed to avoid disrupting global flow
 * acceleration on unrelated WAN/LAN ports.
 */
static void lb_accel_flush(const char *ifname)
{
    if (ethoam_validate_ifname(ifname) != 0) {
        return;
    }
    if (!lb_exists("/bin/fcctl")) {
        return;
    }
    (void)lb_run("/bin/fcctl flush --if %s", ifname);
}

/*
 * Ingress filter priorities allocated to ethoam per ethoam.md §6.3.
 * Priorities 6-8 are reserved; priorities >= 10 belong to other subsystems.
 */
enum {
    ETHOAM_TC_PRIO_3AH_PASS       = 1,
    ETHOAM_TC_PRIO_CFM_UNTAGGED   = 2,
    ETHOAM_TC_PRIO_CFM_TAGGED     = 3,
    ETHOAM_TC_PRIO_CFM_QINQ_8100  = 4,
    ETHOAM_TC_PRIO_CFM_QINQ_88A8  = 5,
    ETHOAM_TC_PRIO_REFLECT_ALL    = 9
};

static const int g_ethoam_tc_prios[] = {
    ETHOAM_TC_PRIO_REFLECT_ALL,
    ETHOAM_TC_PRIO_3AH_PASS,
    ETHOAM_TC_PRIO_CFM_UNTAGGED,
    ETHOAM_TC_PRIO_CFM_TAGGED,
    ETHOAM_TC_PRIO_CFM_QINQ_8100,
    ETHOAM_TC_PRIO_CFM_QINQ_88A8
};

/*
 * Pass CFM in all three tagging shapes.  flower's vlan_ethtype is the
 * EtherType following the outer tag; cvlan_ethtype is the one following the
 * inner tag, covering both QinQ TPID combinations.
 */
static int lb_pass_cfm(const char *tc, const char *ifn)
{
    int rc = 0;

    rc |= lb_run("%s filter add dev %s ingress prio %d protocol 0x8902 "
                 "matchall action pass", tc, ifn, ETHOAM_TC_PRIO_CFM_UNTAGGED);
    rc |= lb_run("%s filter add dev %s ingress prio %d protocol 802.1Q flower "
                 "vlan_ethtype 0x8902 action pass", tc, ifn, ETHOAM_TC_PRIO_CFM_TAGGED);
    rc |= lb_run("%s filter add dev %s ingress prio %d protocol 802.1Q flower "
                 "vlan_ethtype 802.1Q cvlan_ethtype 0x8902 action pass",
                 tc, ifn, ETHOAM_TC_PRIO_CFM_QINQ_8100);
    rc |= lb_run("%s filter add dev %s ingress prio %d protocol 802.1ad flower "
                 "vlan_ethtype 802.1Q cvlan_ethtype 0x8902 action pass",
                 tc, ifn, ETHOAM_TC_PRIO_CFM_QINQ_88A8);
    return rc;
}

/*
 * Clean up only ethoam's allocated filter priorities.
 * Never delete the shared clsact qdisc or touch external filters (KI-04).
 */
static int lb_tc_clean_filters(const char *tc, const char *ifn)
{
    unsigned i;

    for (i = 0; i < sizeof(g_ethoam_tc_prios) / sizeof(g_ethoam_tc_prios[0]); i++) {
        (void)lb_run("%s filter del dev %s ingress prio %d",
                     tc, ifn, g_ethoam_tc_prios[i]);
    }
    {
        char cmd[160];
        char line[256];
        FILE *fp;
        int remaining = 0;
        int status;

        snprintf(cmd, sizeof(cmd), "%s filter show dev %s ingress prio %d 2>/dev/null",
                 tc, ifn, ETHOAM_TC_PRIO_REFLECT_ALL);
        fp = popen(cmd, "r");
        if (fp == NULL) {
            return -1;
        }
        while (fgets(line, sizeof(line), fp) != NULL) {
            if (strspn(line, " \t\r\n") != strlen(line)) {
                remaining = 1;
            }
        }
        if (ferror(fp)) {
            remaining = 1;
        }
        status = pclose(fp);
        if (status == 0) {
            return remaining ? -1 : 0;
        }
        /* Some tc versions report an error when no ingress qdisc exists.
         * Confirm that case separately; a tool error is not an empty dump. */
        snprintf(cmd, sizeof(cmd), "%s qdisc show dev %s 2>/dev/null", tc, ifn);
        fp = popen(cmd, "r");
        if (fp == NULL) {
            return -1;
        }
        remaining = 0;
        while (fgets(line, sizeof(line), fp) != NULL) {
            if (strstr(line, "qdisc clsact ") || strstr(line, "qdisc ingress ")) {
                remaining = 1;
            }
        }
        if (ferror(fp)) {
            remaining = 1;
        }
        status = pclose(fp);
        return status == 0 && !remaining ? 0 : -1;
    }
}

static int lb_tc_enable(const ethoam_3ah_t *o, const char *tc)
{
    const char *ifn = o->ifname;

    /* Clean leftover ethoam filters without destroying the shared clsact qdisc. */
    if (lb_tc_clean_filters(tc, ifn) != 0) {
        return -1;
    }

    /* Ensure clsact qdisc is present; ignore error if already created. */
    (void)lb_run("%s qdisc add dev %s clsact", tc, ifn);

    /*
      * 802.3ah is a slow protocol carried untagged on the link itself, so the
      * bare EtherType match is sufficient for it.
      */
    if (lb_run("%s filter add dev %s ingress prio %d protocol 0x8809 "
               "matchall action pass", tc, ifn, ETHOAM_TC_PRIO_3AH_PASS) != 0) {
        lb_tc_clean_filters(tc, ifn);
        return -1;
    }
    /*
     * CFM is not: it is routinely tagged, and "protocol 0x8902" matches
     * skb->protocol, which for a tagged frame is the tag TPID and not the
     * encapsulated EtherType.  A bare-EtherType rule therefore misses every
     * tagged CFM frame, which falls through to the catch-all below and gets
     * reflected.  The damage is not one stray frame: a tagged MEP receives its
     * own CCMs, raises RDI and unexpected-MEP defects, and the peer's 802.3ah
     * discovery drops with them -- after which the peer's own "loopback 0" is
     * refused for want of discovery and the link stays looped until someone
     * intervenes on the local console.  The tagged forms are therefore matched
     * explicitly, and failure to install them is fatal to the tc path so that
     * loopback is refused (fail-fast) instead of installing a rule set that
     * silently breaks tagged CFM.
     */
    if (!o->lb_strict && lb_pass_cfm(tc, ifn) != 0) {
        ETHOAM_WARN("%s: cannot install tagged-CFM pass rules (flower "
                    "unavailable?), not using tc", ifn);
        lb_tc_clean_filters(tc, ifn);
        return -1;
    }
    if (lb_run("%s filter add dev %s ingress prio %d protocol all matchall "
               "action mirred egress redirect dev %s",
               tc, ifn, ETHOAM_TC_PRIO_REFLECT_ALL, ifn) != 0) {
        lb_tc_clean_filters(tc, ifn);
        return -1;
    }
    return 0;
}

/* All external commands run in one child. The shared packet/timer loop only
 * polls waitpid(WNOHANG); it never waits for tc, fcctl, or a shell. Keep this
 * job outside ethoam_3ah_t, which stop() clears before cleanup has finished. */
#define LB_POLL_NS       10000000ULL
#define LB_JOB_LIMIT_NS  5000000000ULL
#define LB_ENABLE_GAP_NS 1000000000ULL

static struct {
    pid_t pid;
    int enable;
    int release;
    int timed_out;
    int dirty;
    int failed_enable;
    char ifname[ETHOAM_IFNAME_LEN];
    uint64_t deadline;
    uint64_t next_enable;
    ethoam_timer_t poll;
} g_lb_job;

static void lb_child_close_fds(void)
{
    DIR *dir = opendir("/proc/self/fd");
    struct dirent *ent;

    if (dir != NULL) {
        while ((ent = readdir(dir)) != NULL) {
            char *end;
            long fd = strtol(ent->d_name, &end, 10);

            if (*end == '\0' && fd > STDERR_FILENO && fd != dirfd(dir)) {
                close((int)fd);
            }
        }
        closedir(dir);
    } else {
        long limit = sysconf(_SC_OPEN_MAX);
        long fd;

        if (limit < 0) {
            _exit(1);              /* never retain the daemon's lock/sockets */
        }
        for (fd = STDERR_FILENO + 1; fd < limit; fd++) {
            close((int)fd);
        }
    }
}

static void lb_job_poll(void *arg);

static void lb_child_abort(int signo)
{
    (void)signo;
    /* The worker is its own process-group leader. Terminate its shell and
     * tc descendants as well, including when the daemon was SIGKILLed. */
    (void)kill(0, SIGKILL);
}

static int lb_job_start(const ethoam_3ah_t *o, int enable)
{
    const char *tc = lb_tc_path();
    pid_t parent = getpid();
    pid_t pid;

    if (tc == NULL || ethoam_validate_ifname(o->ifname) != 0) {
        return -1;
    }
    pid = fork();
    if (pid < 0) {
        return -1;
    }
    if (pid == 0) {
        sigset_t mask;
        int rc;
        int nullfd;

        if (setpgid(0, 0) != 0) {
            _exit(1);
        }
        if (signal(SIGTERM, lb_child_abort) == SIG_ERR ||
            signal(SIGALRM, lb_child_abort) == SIG_ERR) {
            _exit(1);
        }
        (void)signal(SIGINT, SIG_DFL);
        (void)signal(SIGHUP, SIG_DFL);
        (void)signal(SIGCHLD, SIG_DFL);
        sigemptyset(&mask);
        if (sigprocmask(SIG_SETMASK, &mask, NULL) != 0) {
            _exit(1);
        }
        if (prctl(PR_SET_PDEATHSIG, SIGTERM) != 0 || getppid() != parent) {
            lb_child_abort(SIGTERM);
            _exit(1);
        }
        /* The child also has its own deadline, independent of parent timers. */
        (void)alarm((unsigned)(LB_JOB_LIMIT_NS / 1000000000ULL));
        lb_child_close_fds();
        nullfd = open("/dev/null", O_RDWR);
        if (nullfd < 0) {
            _exit(1);
        }
        (void)dup2(nullfd, STDIN_FILENO);
        (void)dup2(nullfd, STDOUT_FILENO);
        (void)dup2(nullfd, STDERR_FILENO);
        if (nullfd > STDERR_FILENO) {
            close(nullfd);
        }
        if (enable) {
            lb_accel_flush(o->ifname);
            rc = lb_tc_enable(o, tc);
        } else {
            rc = lb_tc_clean_filters(tc, o->ifname);
            lb_accel_flush(o->ifname);
        }
        _exit(rc == 0 ? 0 : 1);
    }
    (void)setpgid(pid, pid);
    g_lb_job.pid = pid;
    g_lb_job.enable = enable;
    g_lb_job.timed_out = 0;
    g_lb_job.dirty = 1;
    snprintf(g_lb_job.ifname, sizeof(g_lb_job.ifname), "%s", o->ifname);
    g_lb_job.deadline = ethoam_now_ns() + LB_JOB_LIMIT_NS;
    ethoam_timer_arm(&g_lb_job.poll, LB_POLL_NS, LB_POLL_NS, lb_job_poll, NULL);
    return 0;
}

static void lb_job_poll(void *arg)
{
    int status;
    int success;
    int enable = g_lb_job.enable;
    pid_t pid;
    ethoam_3ah_t cfg;

    (void)arg;
    pid = waitpid(g_lb_job.pid, &status, WNOHANG);
    if (pid == 0 || (pid < 0 && errno == EINTR)) {
        if (!g_lb_job.timed_out && ethoam_now_ns() >= g_lb_job.deadline) {
            /* The shell and every tool share this group. Never allow a timed
             * out enable to race a subsequent cleanup. Reap before cleanup. */
            (void)kill(-g_lb_job.pid, SIGKILL);
            (void)kill(g_lb_job.pid, SIGKILL);
            g_lb_job.timed_out = 1;
        }
        return;
    }
    success = pid > 0 && !g_lb_job.timed_out &&
              WIFEXITED(status) && WEXITSTATUS(status) == 0;
    if (!enable && success) {
        g_lb_job.dirty = 0;
    }
    if (enable && !success) {
        ETHOAM_ERR("loopback enable failed; removing partial tc rules");
        g_lb_job.failed_enable = 1;
    }
    g_lb_job.pid = 0;
    g_lb_job.next_enable = ethoam_now_ns() + LB_ENABLE_GAP_NS;
    ethoam_timer_cancel(&g_lb_job.poll);

    if (enable && (!success || g_lb_job.release)) {
        /* No enabled-state notification for an obsolete enable. Finish the
         * old job first, then remove any complete or partial rule set. */
        memset(&cfg, 0, sizeof(cfg));
        snprintf(cfg.ifname, sizeof(cfg.ifname), "%s", g_lb_job.ifname);
        g_lb_job.release = 0;
        if (lb_job_start(&cfg, 0) == 0) {
            return;
        }
        ethoam_3ah_lb_result(0, 0);
        return;
    }
    g_lb_job.release = 0;
    ethoam_3ah_lb_result(enable, success);
    if (!enable && success && g_lb_job.failed_enable) {
        ethoam_emit(ETHOAM_INST_3AH,
                    "loopback state=down role=local reason=tc_failed");
        g_lb_job.failed_enable = 0;
    }
}

int ethoam_3ah_lb_busy(void)
{
    return g_lb_job.pid > 0;
}

int ethoam_3ah_lb_enable(ethoam_3ah_t *o)
{
    if (o == NULL || ethoam_3ah_lb_busy() ||
        ethoam_now_ns() < g_lb_job.next_enable) {
        return -1;
    }
    g_lb_job.release = 0;
    if (lb_job_start(o, 1) != 0) {
        if (!o->lb_local && !o->lb_pending) {
            ethoam_emit(ETHOAM_INST_3AH,
                        "loopback state=down role=local reason=tc_failed");
        }
        return -1;
    }
    o->lb_pending = 1;
    o->lb_requested = 1;
    return 0;
}

void ethoam_3ah_lb_disable(ethoam_3ah_t *o)
{
    if (o == NULL) {
        return;
    }
    o->lb_pending = 1;
    o->lb_requested = 0;
    if (ethoam_3ah_lb_busy()) {
        g_lb_job.release = 1;
        return;
    }
    if (lb_job_start(o, 0) != 0) {
        ethoam_3ah_lb_result(0, 0);
    }
}

int ethoam_3ah_lb_cleanup(const char *ifname)
{
    ethoam_3ah_t cfg;
    int previous;

    if (lb_tc_path() == NULL) {
        return 0;
    }
    if (ifname == NULL || ethoam_3ah_lb_busy()) {
        return -1;
    }
    previous = g_lb_job.dirty &&
               strncmp(g_lb_job.ifname, ifname, sizeof(g_lb_job.ifname)) != 0;
    memset(&cfg, 0, sizeof(cfg));
    snprintf(cfg.ifname, sizeof(cfg.ifname), "%s",
             previous ? g_lb_job.ifname : ifname);
    if (lb_job_start(&cfg, 0) != 0) {
        return -1;
    }
    /* Recover the old port before permitting a start on a different port. */
    return previous ? -1 : 1;
}

int ethoam_3ah_lb_reflect(ethoam_sock_t *s, const uint8_t *frame, int len)
{
    (void)s;
    (void)frame;
    (void)len;
    return 0;
}
