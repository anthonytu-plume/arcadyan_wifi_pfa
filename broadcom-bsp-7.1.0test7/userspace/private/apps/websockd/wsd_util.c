/***********************************************************************
 *
 *  Copyright (c) 2014  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2014:proprietary:standard 

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
 ************************************************************************/

#ifdef SUPPORT_WEB_SOCKETS
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <ctype.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <strings.h>
#include <fcntl.h>
#include <errno.h>

#include "libwebsockets.h"


#include "wsd_main.h"
#include "genutil_validate.h"

#define IS_LOOPBACK(ip) (strcmp((ip), "127.0.0.1") == 0 || strcmp((ip), "::1") == 0)

/* Note: pure_dest_ip must be already normalized (no brackets, no Scope ID) */
static UBOOL8 wsd_is_safe_origin_host(const char *hostname, const char *pure_dest_ip)
{
    static char *host_cache = NULL;
    static size_t host_cache_len = 0;
    static struct statx last_statx = { 0 };
    static UINT64 last_check_time = 0;
    static UBOOL8 cache_is_complete = FALSE;
    struct statx stx = { 0 };
    const char *hosts_path = "/var/hosts";
    UBOOL8 found = FALSE;

    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    UINT64 now = (UINT64)ts.tv_sec;

    if (!hostname || hostname[0] == '\0' || !pure_dest_ip || pure_dest_ip[0] == '\0') return FALSE;

    /* 1. Fast path: Try existing cache if it's fresh (within 60s) to avoid stat() syscall */
    if (host_cache && cache_is_complete && (now >= last_check_time) && (now - last_check_time) < 60)
    {
        goto search_cache;
    }

    FILE* fp = fopen(hosts_path, "r");
    if(fp)
    {
        if (statx(fileno(fp), "", AT_EMPTY_PATH, STATX_INO | STATX_MTIME | STATX_SIZE, &stx) == 0)
        { 
            /* If file metadata hasn't changed and cache is complete, refresh timer and search existing cache */
            if (host_cache && cache_is_complete &&
                ((stx.stx_mask & (STATX_INO | STATX_MTIME | STATX_SIZE)) == (STATX_INO | STATX_MTIME | STATX_SIZE)) &&
                stx.stx_ino == last_statx.stx_ino &&
                stx.stx_mtime.tv_sec == last_statx.stx_mtime.tv_sec && 
                stx.stx_mtime.tv_nsec == last_statx.stx_mtime.tv_nsec && 
                stx.stx_size == last_statx.stx_size)
            {
                fclose(fp);
                last_check_time = now;
                goto search_cache;
            }

            char line[BUFLEN_512] = {0};
            char *new_cache = NULL;
            size_t new_len = 0;
            size_t alloc_size = ((stx.stx_mask & STATX_SIZE) && stx.stx_size > 0) ? (size_t)stx.stx_size * 2 : 1024;
            UBOOL8 parse_incomplete = FALSE;

            new_cache = calloc(1, alloc_size);
            if (new_cache)
            {
                while (fgets(line, sizeof(line), fp))
                {
                    /* Strip inline comments: '#' comments out the rest of the line per hosts(5) */
                    char *comment = strchr(line, '#');
                    if (comment) *comment = '\0';

                    char *p = line;
                    char *saveptr = NULL;
                    while (*p && isspace((unsigned char)*p)) p++;
                    if (*p == '\0') continue;

                    char *line_ip = strtok_r(p, " \t\r\n", &saveptr);
                    if (!line_ip) continue;

                    char *entry_name = NULL;
                    while ((entry_name = strtok_r(NULL, " \t\r\n", &saveptr)))
                    {
                        if (entry_name[0] == '\0') continue;

                        /* Symmetric IP matching (exact match or bidirectional loopback) */
                        UBOOL8 ip_matched = (strcasecmp(line_ip, pure_dest_ip) == 0) ||
                                            (IS_LOOPBACK(line_ip) && IS_LOOPBACK(pure_dest_ip));

                        if (!found && ip_matched && strcasecmp(entry_name, hostname) == 0)
                        {
                            found = TRUE;
                        }

                        size_t ip_len = strlen(line_ip);
                        size_t name_len = strlen(entry_name);
                        
                        /* Dynamic growth to prevent truncation */
                        if (new_len + ip_len + name_len + 2 > alloc_size)
                        {
                            size_t next_size = (new_len + ip_len + name_len + 1024 > alloc_size * 2) ? 
                                               (new_len + ip_len + name_len + 1024) : (alloc_size * 2);
                            char *next_cache = realloc(new_cache, next_size);
                            if (!next_cache)
                            {
                                parse_incomplete = TRUE;
                                goto parse_done;
                            }
                            memset(next_cache + alloc_size, 0, next_size - alloc_size);
                            new_cache = next_cache;
                            alloc_size = next_size;
                        }

                        memcpy(new_cache + new_len, line_ip, ip_len + 1);
                        new_len += ip_len + 1;
                        memcpy(new_cache + new_len, entry_name, name_len + 1);
                        new_len += name_len + 1;
                    }
                }
            parse_done:
                if (host_cache) { free(host_cache); host_cache = NULL; }

                if (!parse_incomplete)
                {
                    host_cache = new_cache;
                    host_cache_len = new_len;
                    cache_is_complete = TRUE;
                    last_statx = stx;
                    last_check_time = now;
                }
                else
                {
                    /* Memory allocation failure during parse:
                     * Current match is already preserved in 'found'.
                     * Free truncated cache to relieve memory pressure, and ensure
                     * the next call will re-parse /var/hosts from scratch.
                     */
                    free(new_cache);
                    host_cache = NULL;
                    host_cache_len = 0;
                    cache_is_complete = FALSE;
                    memset(&last_statx, 0, sizeof(last_statx));
                    last_check_time = 0;
                }
            }
            else
            {
                /* Memory allocation failure (calloc) */
                if (host_cache) { free(host_cache); host_cache = NULL; }
                host_cache_len = 0;
                cache_is_complete = FALSE;
                memset(&last_statx, 0, sizeof(last_statx));
                last_check_time = 0;
                fclose(fp);
                return FALSE;
            }
            fclose(fp);
            if (found) return TRUE;
            /* If not found in fresh parse, no need to search cache again */
            goto binding_failed;
        }
        else
        {
            lwsl_err("%s: statx failed on %s (errno=%d), clearing cache and rejecting\n", 
                     __FUNCTION__, hosts_path, errno);
            if (host_cache) { free(host_cache); host_cache = NULL; }
            host_cache_len = 0;
            cache_is_complete = FALSE;
            memset(&last_statx, 0, sizeof(last_statx));
            last_check_time = 0;
            fclose(fp);
            return FALSE;
        }
    }
    else
    {
        /* fopen failed (e.g. file missing): invalidate cache and fail */
        if (host_cache) { free(host_cache); host_cache = NULL; }
        host_cache_len = 0;
        cache_is_complete = FALSE;
        memset(&last_statx, 0, sizeof(last_statx));
        last_check_time = 0;
        return FALSE;
    }

search_cache:
    if (host_cache)
    {
        char *ptr = host_cache;
        char *end = host_cache + host_cache_len;
        while (ptr < end)
        {
            char *ip_entry = ptr;
            char *ip_null = memchr(ip_entry, '\0', end - ip_entry);
            if (!ip_null) break;

            char *name_entry = ip_null + 1;
            if (name_entry >= end) break;
            char *name_null = memchr(name_entry, '\0', end - name_entry);
            if (!name_null) break;

            UBOOL8 ip_matched = (strcasecmp(ip_entry, pure_dest_ip) == 0) ||
                                (IS_LOOPBACK(ip_entry) && IS_LOOPBACK(pure_dest_ip));

            if (ip_matched && strcasecmp(name_entry, hostname) == 0)
            {
                return TRUE;
            }
            ptr = name_null + 1;
        }
    }

binding_failed:
    lwsl_notice("%s: IP Strong Binding failed for '%s'. PureDestIP '%s'\n", __FUNCTION__, hostname, pure_dest_ip);
    return FALSE;
}


static UBOOL8 wsd_validate_origin_internal(const char *origin, const char *dest_ip)
{
    char clean_auth[BUFLEN_256] = {0};
    const char *auth_start = NULL;
    const char *cp = NULL;
    UBOOL8 is_valid_local = FALSE;

    if (origin == NULL || origin[0] == '\0')
    {
        lwsl_err("%s: Origin header is missing or empty\n", __FUNCTION__);
        return FALSE;
    }

    /* 1. Normalize Origin host (strip scheme, userinfo, path, and port) */
    cp = strstr(origin, "://");
    auth_start = (cp != NULL) ? cp + 3 : origin;

    strncpy(clean_auth, auth_start, sizeof(clean_auth) - 1);
    clean_auth[sizeof(clean_auth) - 1] = '\0';

    /* 1.1 Strip path/query/fragment FIRST to isolate authority.
     * This prevents '@' characters in the path from being misidentified as UserInfo.
     */
    char *auth_path = strpbrk(clean_auth, "/?#");
    if (auth_path != NULL) *auth_path = '\0';

    /* 1.2 Strip UserInfo (@) from Authority.
     * Use strrchr to find the LAST '@' in the authority section.
     */
    char *at_ptr = strrchr(clean_auth, '@');
    if (at_ptr != NULL)
    {
        /* Move the host part (after '@') to the beginning of clean_auth */
        memmove(clean_auth, at_ptr + 1, strlen(at_ptr + 1) + 1);
    }

    /* 1.3 Strip port from Origin authority, handling IPv6 [addr]:port */
    char *auth_port = NULL;
    char *auth_ipv6_end = strchr(clean_auth, ']');
    if (auth_ipv6_end != NULL) {
        /* Only strip if ':' follows the closing bracket ']' */
        if (auth_ipv6_end[1] == ':') {
            auth_port = auth_ipv6_end + 1;
        }
    } else {
        auth_port = strrchr(clean_auth, ':');
    }
    if (auth_port != NULL) *auth_port = '\0';

    /* 2. Format & Sanity Check (Anti-injection/Malformed characters) */
    char genutil_buf[BUFLEN_256] = {0};
    strncpy(genutil_buf, clean_auth, sizeof(genutil_buf) - 1);
    genutil_buf[sizeof(genutil_buf) - 1] = '\0';

    if (genutil_buf[0] == '[')
    {
        char *pEnd = strchr(genutil_buf, ']');
        if (pEnd)
        {
            *pEnd = '\0';
            /* Move string after '[' forward to strip brackets.
             * Note: (pEnd - genutil_buf) includes the newly set '\0' terminator at pEnd. 
             */
            memmove(genutil_buf, genutil_buf + 1, (pEnd - genutil_buf));
        }
    }

    if (!genutil_validateServerAddress(genutil_buf))
    {
        lwsl_err("Security Alert: Malformed host characters in Origin: %s\n", clean_auth);
        return FALSE;
    }

    /* 3. DNS REBINDING DEFENSE */
    if (dest_ip != NULL && dest_ip[0] != '\0')
    {
        /* 3.1 Normalize Destination IP once (Handle IPv6 brackets and Scope ID) */
        char dest_ip_pure[BUFLEN_256] = {0};
        strncpy(dest_ip_pure, dest_ip, sizeof(dest_ip_pure) - 1);
        if (dest_ip_pure[0] == '[')
        {
            char *pEnd = strchr(dest_ip_pure, ']');
            if (pEnd)
            {
                *pEnd = '\0';
                /* Move string after '[' forward to strip brackets.
                 * Note: (pEnd - dest_ip_pure) includes the newly set '\0' terminator at pEnd. 
                 */
                memmove(dest_ip_pure, dest_ip_pure + 1, (pEnd - dest_ip_pure));
            }
        }
        /* Also strip IPv6 Scope ID (e.g., %br-lan) for comparison */
        char *pScope = strchr(dest_ip_pure, '%');
        if (pScope) *pScope = '\0';

        /* Compare normalized Origin host with normalized Destination IP */
        if (strcasecmp(clean_auth, dest_ip) == 0 || 
            strcasecmp(genutil_buf, dest_ip_pure) == 0 ||
            (IS_LOOPBACK(genutil_buf) && IS_LOOPBACK(dest_ip_pure)))
        {
            is_valid_local = TRUE;
        }

        /* 3.2 Allow confirmed local domains via IP Strong Binding.
         * Only allow hostnames defined in /var/hosts that match our pure Destination IP.
         */
        if (!is_valid_local)
        {
            if (wsd_is_safe_origin_host(clean_auth, dest_ip_pure))
            {
                is_valid_local = TRUE;
            }
        }
    }

    if (!is_valid_local)
    {
        lwsl_notice("Security Alert: Unauthorized Origin rejected! Origin: %s (Clean: %s), DestIP: %s\n", 
                  origin, clean_auth, dest_ip ? dest_ip : "unknown");
        return FALSE;
    }

    return TRUE;
}


UBOOL8 wsd_validate_origin(struct lws *wsi)
{
    char origin_buf[BUFLEN_512] = {0};
    char dest_ip[128] = {0};
    int fd = lws_get_socket_fd(wsi);
    struct sockaddr_storage addr = {0};
    socklen_t addr_len = sizeof(addr);

    /* 1. Get Destination IP - Hard failure if socket state is invalid */
    if (fd < 0 || getsockname(fd, (struct sockaddr *)&addr, &addr_len) != 0)
    {
        lwsl_err("%s: Security Alert: Cannot identify Destination IP, rejecting connection\n", __FUNCTION__);
        return FALSE;
    }

    /* Extract IP (v4, v6, or v4-mapped) */
    if (addr.ss_family == AF_INET)
    {
        struct sockaddr_in *s = (struct sockaddr_in *)&addr;
        inet_ntop(AF_INET, &s->sin_addr, dest_ip, sizeof(dest_ip));
    }
    else if (addr.ss_family == AF_INET6)
    {
        struct sockaddr_in6 *s = (struct sockaddr_in6 *)&addr;
        if (IN6_IS_ADDR_V4MAPPED(&s->sin6_addr))
        {
            struct in_addr v4_addr;
            memcpy(&v4_addr, &s->sin6_addr.s6_addr[12], 4);
            inet_ntop(AF_INET, &v4_addr, dest_ip, sizeof(dest_ip));
        }
        else
        {
            char tmp_ip[64] = {0};
            inet_ntop(AF_INET6, &s->sin6_addr, tmp_ip, sizeof(tmp_ip));
            snprintf(dest_ip, sizeof(dest_ip), "[%s]", tmp_ip);
        }
    }

    /* 2. Validate Origin Header */
    int origin_len = lws_hdr_total_length(wsi, WSI_TOKEN_ORIGIN);
    
    if (origin_len > 0 && origin_len < (int)sizeof(origin_buf))
    {
        lws_hdr_copy(wsi, origin_buf, sizeof(origin_buf), WSI_TOKEN_ORIGIN);
    }

    if (origin_buf[0] == '\0' || wsd_validate_origin_internal(origin_buf, dest_ip) == FALSE)
    {
        lwsl_err("%s: Access denied for Origin: %s\n", __FUNCTION__,
                  origin_buf[0] != '\0' ? origin_buf : "(missing)");
        return FALSE;
    }

    return TRUE;
}



#endif   // SUPPORT_WEB_SOCKETS
