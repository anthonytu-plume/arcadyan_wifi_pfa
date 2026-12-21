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
 * ethoam_common.c -- helpers shared by ethoamd and ethoamctl: instance names,
 * MAC and integer parsing, timestamps, the console line formatter and the
 * fixed-size pool allocator.
 */
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#include "ethoam_common.h"
#include "ethoam_output.h"
#include "ethoam_ipc.h"

#if defined(HAVE_BCM_FSBUILD)
#include "genutil_validate.h"
#endif

int ethoam_debug_level = 0;
int ethoam_ts_mode     = ETHOAM_TS_MODE_REALTIME;

int ethoam_lock_open(void)
{
    struct stat st;
    int dirfd;
    int fd;
    int saved;

    if (mkdir(ETHOAM_RUNTIME_DIR, 0700) != 0 && errno != EEXIST) {
        return -1;
    }
    dirfd = open(ETHOAM_RUNTIME_DIR,
                 O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (dirfd < 0) {
        return -1;
    }
    if (fstat(dirfd, &st) != 0) {
        goto fail_dir;
    }
    if (!S_ISDIR(st.st_mode) || st.st_uid != 0 || (st.st_mode & 0077) != 0) {
        errno = EACCES;
        goto fail_dir;
    }
    fd = openat(dirfd, ETHOAM_LOCK_NAME,
                O_RDWR | O_CREAT | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC, 0600);
    saved = errno;
    close(dirfd);
    errno = saved;
    if (fd < 0) {
        return -1;
    }
    if (fstat(fd, &st) == 0) {
        if (S_ISREG(st.st_mode) && st.st_uid == 0 && st.st_nlink == 1 &&
            (st.st_mode & 0077) == 0) {
            return fd;
        }
        errno = EACCES;
    }
    saved = errno;
    close(fd);
    errno = saved;
    return -1;

fail_dir:
    saved = errno;
    close(dirfd);
    errno = saved;
    return -1;
}

const uint8_t ethoam_mac_slow[6]     = { 0x01, 0x80, 0xC2, 0x00, 0x00, 0x02 };
const uint8_t ethoam_oui_ieee8023[3] = { 0x00, 0x10, 0x18 };

static const char *const ethoam_inst_names[ETHOAM_INST_MAX] = {
    "3ah", "1ag", "1ag-2", "1731", "1731-2"
};

const char *ethoam_inst_name(int inst)
{
    if (inst < 0 || inst >= ETHOAM_INST_MAX) {
        return "cli";
    }
    return ethoam_inst_names[inst];
}

int ethoam_inst_from_name(const char *name)
{
    int i;

    if (name == NULL) {
        return -1;
    }
    for (i = 0; i < ETHOAM_INST_MAX; i++) {
        if (strcmp(name, ethoam_inst_names[i]) == 0) {
            return i;
        }
    }
    return -1;
}

void ethoam_cfm_mcast(uint8_t level, uint8_t out[6])
{
    out[0] = 0x01;
    out[1] = 0x80;
    out[2] = 0xC2;
    out[3] = 0x00;
    out[4] = 0x00;
    out[5] = (uint8_t)(0x30 + (level & 0x07));
}

void ethoam_cfm_mcast_ltm(uint8_t level, uint8_t out[6])
{
    ethoam_cfm_mcast(level, out);
    out[5] = (uint8_t)(0x38 + (level & 0x07));
}

/* -t encoding from specification section 4.2. */
uint64_t ethoam_ccm_interval_ns(int code)
{
    switch (code) {
    case 1: return 3333333ULL;          /* 3.3 ms */
    case 2: return 10000000ULL;         /* 10 ms  */
    case 3: return 100000000ULL;        /* 100 ms */
    case 4: return 1000000000ULL;       /* 1 s    */
    case 5: return 10000000000ULL;      /* 10 s   */
    case 6: return 60000000000ULL;      /* 1 m    */
    case 7: return 600000000000ULL;     /* 10 m   */
    default: return 1000000000ULL;
    }
}

const char *ethoam_ccm_interval_str(int code)
{
    switch (code) {
    case 1: return "3.3ms";
    case 2: return "10ms";
    case 3: return "100ms";
    case 4: return "1s";
    case 5: return "10s";
    case 6: return "1m";
    case 7: return "10m";
    default: return "-";
    }
}

static int hexval(int c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

int ethoam_mac_parse(const char *s, uint8_t out[6])
{
    int i;

    if (s == NULL) {
        return -1;
    }
    for (i = 0; i < 6; i++) {
        int hi, lo;

        hi = hexval((unsigned char)s[0]);
        lo = hexval((unsigned char)s[1]);
        if (hi < 0 || lo < 0) {
            return -1;
        }
        out[i] = (uint8_t)((hi << 4) | lo);
        s += 2;
        if (i < 5) {
            if (*s != ':' && *s != '-') {
                return -1;
            }
            s++;
        }
    }
    return (*s == '\0') ? 0 : -1;
}

const char *ethoam_mac_str(const uint8_t mac[6], char *buf, size_t len)
{
    snprintf(buf, len, "%02x:%02x:%02x:%02x:%02x:%02x",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    return buf;
}

int ethoam_mac_is_mcast(const uint8_t mac[6])
{
    return (mac[0] & 0x01) ? 1 : 0;
}

int ethoam_parse_int(const char *s, long lo, long hi, long *out)
{
    char *end = NULL;
    long  v;

    if (s == NULL || *s == '\0') {
        return -1;
    }
    errno = 0;
    v = strtol(s, &end, 10);
    if (errno != 0 || end == NULL || *end != '\0') {
        return -1;
    }
    if (v < lo || v > hi) {
        return -1;
    }
    *out = v;
    return 0;
}

int ethoam_validate_ifname(const char *ifname)
{
#if defined(HAVE_BCM_FSBUILD)
    return genutil_validateIfname(ifname) ? 0 : -1;
#else
    size_t len = 0;
    const char *p;

    if (ifname == NULL || *ifname == '\0') {
        return -1;
    }
    for (p = ifname; *p != '\0'; p++) {
        char c = *p;
        len++;
        if (!isalnum((unsigned char)c) && c != '.' && c != '_' &&
            c != '-' && c != ':' && c != '@') {
            return -1;
        }
    }
    if (len > 15) {
        return -1;
    }
    return 0;
#endif
}

void ethoam_ts_realtime(char *buf, size_t len)
{
    struct timespec ts;
    struct tm       tm;

    if (clock_gettime(CLOCK_REALTIME, &ts) != 0) {
        snprintf(buf, len, "0000-00-00T00:00:00.000");
        return;
    }
    if (localtime_r(&ts.tv_sec, &tm) == NULL) {
        snprintf(buf, len, "0000-00-00T00:00:00.000");
        return;
    }
    snprintf(buf, len, "%04d-%02d-%02dT%02d:%02d:%02d.%03ld",
             tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
             tm.tm_hour, tm.tm_min, tm.tm_sec,
             (long)(ts.tv_nsec / 1000000));
}

void ethoam_ts_mono(char *buf, size_t len)
{
    struct timespec ts;

    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        snprintf(buf, len, "0.000");
        return;
    }
    snprintf(buf, len, "%lld.%03ld",
             (long long)ts.tv_sec, (long)(ts.tv_nsec / 1000000));
}

uint64_t ethoam_now_ns(void)
{
    struct timespec ts;

    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0;
    }
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

void ethoam_ns_to_ts(uint64_t ns, struct timespec *ts)
{
    uint64_t sec;

    if (ts == NULL) {
        return;
    }

    sec = ns / 1000000000ULL;
    if (sizeof(ts->tv_sec) <= 4 && sec > 0x7FFFFFFFULL) {
        ts->tv_sec = 0x7FFFFFFFL;
    } else {
        ts->tv_sec = (int64_t)sec;
    }
    ts->tv_nsec = (long)(ns % 1000000000ULL);
}

/* ------------------------------------------------------------------------- */
/* Console line formatter -- specification section 4.4                       */
/* ------------------------------------------------------------------------- */

int ethoam_vformat_line(char *buf, size_t len, int inst, const char *fmt,
                        va_list ap)
{
    char ts[ETHOAM_TS_LEN];
    char tag[16];
    int  n;

    if (ethoam_ts_mode == ETHOAM_TS_MODE_MONO) {
        ethoam_ts_mono(ts, sizeof(ts));
    } else {
        ethoam_ts_realtime(ts, sizeof(ts));
    }
    snprintf(tag, sizeof(tag), "%s:", ethoam_inst_name(inst));

    n = snprintf(buf, len, "%s [ethoam] %-8s", ts, tag);
    if (n < 0 || (size_t)n >= len) {
        return -1;
    }
    return n + vsnprintf(buf + n, len - (size_t)n, fmt, ap);
}

int ethoam_format_line(char *buf, size_t len, int inst, const char *fmt, ...)
{
    va_list ap;
    int     n;

    va_start(ap, fmt);
    n = ethoam_vformat_line(buf, len, inst, fmt, ap);
    va_end(ap);
    return n;
}

/* ------------------------------------------------------------------------- */
/* Fixed-size pool allocator                                                 */
/* ------------------------------------------------------------------------- */

int __maybe_unused ethoam_pool_init(ethoam_pool_t *p, size_t obj_size, int count)
{
    memset(p, 0, sizeof(*p));
    if (obj_size == 0 || count <= 0) {
        return -1;
    }
    p->base = calloc((size_t)count, obj_size);
    if (p->base == NULL) {
        return -1;
    }
    p->inuse = calloc((size_t)count, 1);
    if (p->inuse == NULL) {
        free(p->base);
        p->base = NULL;
        return -1;
    }
    p->obj_size = obj_size;
    p->count    = count;
    return 0;
}

void __maybe_unused *ethoam_pool_get(ethoam_pool_t *p)
{
    int i;

    for (i = 0; i < p->count; i++) {
        if (p->inuse[i] == 0) {
            p->inuse[i] = 1;
            p->used++;
            return (uint8_t *)p->base + (size_t)i * p->obj_size;
        }
    }
    return NULL;
}

void __maybe_unused ethoam_pool_put(ethoam_pool_t *p, void *obj)
{
    size_t off;
    int    idx;

    if (obj == NULL || p->base == NULL) {
        return;
    }
    off = (size_t)((uint8_t *)obj - (uint8_t *)p->base);
    if (off % p->obj_size != 0) {
        return;
    }
    idx = (int)(off / p->obj_size);
    if (idx < 0 || idx >= p->count || p->inuse[idx] == 0) {
        return;
    }
    memset(obj, 0, p->obj_size);
    p->inuse[idx] = 0;
    p->used--;
}

void __maybe_unused ethoam_pool_fini(ethoam_pool_t *p)
{
    free(p->base);
    free(p->inuse);
    memset(p, 0, sizeof(*p));
}
