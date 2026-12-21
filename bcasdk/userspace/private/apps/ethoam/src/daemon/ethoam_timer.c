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
 * ethoam_timer.c -- one timerfd, many absolute deadlines.
 *
 * The timerfd is always armed to the earliest outstanding deadline using
 * TFD_TIMER_ABSTIME, and periodic timers advance their deadline by whole
 * intervals from the previous deadline rather than from "now", so scheduling
 * latency cannot accumulate into interval drift.
 */
#include <errno.h>
#include <string.h>
#include <sys/timerfd.h>
#include <unistd.h>

#include "ethoam_common.h"
#include "ethoam_timer.h"

static ethoam_timer_t *g_list;
static int             g_fd = -1;

int ethoam_timer_init(void)
{
    if (g_fd < 0) {
        g_fd = timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC);
    }
    return g_fd;
}

void ethoam_timer_fini(void)
{
    if (g_fd >= 0) {
        close(g_fd);
        g_fd = -1;
    }
    g_list = NULL;
}

static void timer_unlink(ethoam_timer_t *t)
{
    ethoam_timer_t **pp = &g_list;

    while (*pp != NULL) {
        if (*pp == t) {
            *pp = t->next;
            t->next = NULL;
            return;
        }
        pp = &(*pp)->next;
    }
}

/* Arm the timerfd for the earliest outstanding deadline. */
static void timer_rearm(void)
{
    struct itimerspec its;
    ethoam_timer_t   *t;
    uint64_t          best = 0;
    int               have = 0;

    if (g_fd < 0) {
        return;
    }
    for (t = g_list; t != NULL; t = t->next) {
        if (!t->armed) {
            continue;
        }
        if (!have || t->deadline_ns < best) {
            best = t->deadline_ns;
            have = 1;
        }
    }

    memset(&its, 0, sizeof(its));
    if (have) {
        uint64_t now = ethoam_now_ns();

        /* An already expired deadline must still wake the loop once. */
        if (best <= now) {
            best = now + 1000ULL;
        }
        ethoam_ns_to_ts(best, &its.it_value);
    }
    if (timerfd_settime(g_fd, have ? TFD_TIMER_ABSTIME : 0, &its, NULL) != 0) {
        ETHOAM_ERR("timerfd_settime: %s", strerror(errno));
    }
}

void ethoam_timer_arm(ethoam_timer_t *t, uint64_t first_delay_ns,
                      uint64_t interval_ns, ethoam_timer_cb_t cb, void *arg)
{
    timer_unlink(t);

    t->deadline_ns = ethoam_now_ns() + first_delay_ns;
    t->interval_ns = interval_ns;
    t->cb          = cb;
    t->arg         = arg;
    t->armed       = 1;
    t->next        = g_list;
    g_list         = t;

    timer_rearm();
}

void ethoam_timer_cancel(ethoam_timer_t *t)
{
    t->armed = 0;
    timer_unlink(t);
    timer_rearm();
}

void ethoam_timer_dispatch(void)
{
    uint64_t buf;
    uint64_t now;
    int      guard;

    if (g_fd >= 0) {
        while (read(g_fd, &buf, sizeof(buf)) == (ssize_t)sizeof(buf)) {
            /* Drain every expiry notification. */
        }
    }

    /*
     * A callback may cancel or arm timers, including its own, so the list is
     * re-scanned from the head after every dispatch.  The guard bounds one
     * dispatch round in case a periodic timer keeps re-expiring.
     */
    for (guard = 0; guard < 256; guard++) {
        ethoam_timer_t *t;
        ethoam_timer_t *fire = NULL;

        now = ethoam_now_ns();
        for (t = g_list; t != NULL; t = t->next) {
            if (t->armed && t->deadline_ns <= now) {
                if (fire == NULL || t->deadline_ns < fire->deadline_ns) {
                    fire = t;
                }
            }
        }
        if (fire == NULL) {
            break;
        }

        if (fire->interval_ns != 0) {
            /* Absolute re-arming: advance by whole intervals. */
            do {
                fire->deadline_ns += fire->interval_ns;
            } while (fire->deadline_ns <= now);
        } else {
            fire->armed = 0;
            timer_unlink(fire);
        }

        if (fire->cb != NULL) {
            fire->cb(fire->arg);
        }
    }

    timer_rearm();
}
