/***********************************************************************
 *
 *
<:copyright-BRCM:2026:proprietary:standard

   Copyright (c) 2026 Broadcom
   All Rights Reserved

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

/**
 * @file ddns_inadyn.c
 * @brief DDNS inadyn process management
 *
 * Implements functions to start and stop inadyn processes by generating
 * configuration files and managing child processes.
 *
 * Copyright (c) 2026 Broadcom. All Rights Reserved.
 */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <regex.h>

#include <debug/sahtrace.h>

#include "ddns_inadyn.h"

#define ME "ddns-inadyn"
/* Private to this component: the legacy CMS DDNS path (rut_ddns.c) owns
 * /var/inadyn.conf<n> and /var/inadyn.pid<n> with per-interface indexing,
 * while these are per-Client-instance. Sharing the directory made the two
 * clobber each other's config and kill each other's daemons. */
#define INADYN_CONF_DIR "/var/tr181-ddns"
#define INADYN_BIN "/bin/inadyn"

/* iface is written unescaped into the generated inadyn.conf's
 * checkip-command line, which inadyn shell-executes, so shell
 * metacharacters must be rejected before any file is written. */
#define DDNS_IFACE_NAME_REGEX "^[A-Za-z0-9_.:@-]{1,15}$"

static int ddns_iface_is_valid(const char *iface)
{
    regex_t re;
    int match;

    if (!iface) {
        return 0;
    }

    if (regcomp(&re, DDNS_IFACE_NAME_REGEX, REG_EXTENDED | REG_NOSUB) != 0) {
        SAH_TRACEZ_ERROR(ME, "Failed to compile interface name regex");
        return 0;
    }

    match = (regexec(&re, iface, 0, NULL, 0) == 0);
    regfree(&re);

    return match;
}

/**
 * @brief Start an inadyn process for a DDNS client entry
 *
 * Writes the inadyn configuration file and spawns the inadyn daemon.
 *
 * @param idx Client instance index (0-7)
 * @param domain Fully qualified domain name
 * @param username Username for DDNS provider
 * @param password Password for DDNS provider
 * @param iface Interface name (e.g., "eth0")
 * @param server Provider name ("tzo", "dyndns", "noip")
 * @return 0 on success, -1 on failure
 */
int ddns_inadyn_start(int idx, const char *domain, const char *username,
                      const char *password, const char *iface, const char *server) {
    FILE *conf_fp = NULL;
    char conf_path[256];
    char pidfile_path[256];
    pid_t pid;

    if (!domain || !username || !password || !iface || !server) {
        SAH_TRACEZ_ERROR(ME, "Invalid parameters");
        return -1;
    }

    if (!ddns_iface_is_valid(iface)) {
        SAH_TRACEZ_ERROR(ME, "Invalid interface name '%s'", iface);
        return -1;
    }

    if (idx < 0 || idx > 7) {
        SAH_TRACEZ_ERROR(ME, "Invalid index %d (must be 0-7)", idx);
        return -1;
    }

    if (mkdir(INADYN_CONF_DIR, 0755) != 0 && errno != EEXIST) {
        SAH_TRACEZ_ERROR(ME, "Failed to create %s", INADYN_CONF_DIR);
        return -1;
    }

    /* Generate config file path */
    snprintf(conf_path, sizeof(conf_path), "%s/inadyn.conf%d", INADYN_CONF_DIR, idx);
    snprintf(pidfile_path, sizeof(pidfile_path), "%s/inadyn.pid%d", INADYN_CONF_DIR, idx);

    /* Write configuration file */
    conf_fp = fopen(conf_path, "w");
    if (!conf_fp) {
        SAH_TRACEZ_ERROR(ME, "Failed to open %s for writing", conf_path);
        return -1;
    }

    /* Write config following inadyn format (matching rut_ddns.c) */
    fprintf(conf_fp, "period          = 20\n");
    fprintf(conf_fp, "user-agent      = Mozilla/5.0\n");

    /* Check for SSL certificate */
    if (access("/etc/ssl/certs/cert.pem", F_OK) == 0) {
        fprintf(conf_fp, "secure-ssl      = false\n");
        fprintf(conf_fp, "ca-trust-file   = /etc/ssl/certs/cert.pem\n");
    }

    fprintf(conf_fp, "\nprovider %s {\n", server);

    /* SSL based on cert presence */
    if (access("/etc/ssl/certs/cert.pem", F_OK) == 0) {
        fprintf(conf_fp, "    ssl      = true\n");
    } else {
        fprintf(conf_fp, "    ssl      = false\n");
    }

    fprintf(conf_fp, "    wildcard = true\n");
    fprintf(conf_fp, "    username = %s\n", username);
    fprintf(conf_fp, "    password = %s\n", password);
    fprintf(conf_fp, "    hostname = {%s}\n", domain);
    fprintf(conf_fp, "    checkip-command = \"ifconfig %s | grep 'inet addr'\"\n", iface);
    fprintf(conf_fp, "}\n");

    fclose(conf_fp);
    SAH_TRACEZ_INFO(ME, "Created config: %s", conf_path);

    /* Fork and exec inadyn */
    pid = fork();
    if (pid < 0) {
        SAH_TRACEZ_ERROR(ME, "fork() failed");
        unlink(conf_path);
        return -1;
    }

    if (pid == 0) {
        /* Child process - exec inadyn */
        execl(INADYN_BIN, "inadyn", "-C", "-l", "debug", "-f", conf_path,
              "-i", iface, "--pidfile", pidfile_path, NULL);

        /* If we reach here, exec failed */
        SAH_TRACEZ_ERROR(ME, "execl() failed for %s", INADYN_BIN);
        exit(1);
    }

    /* Parent - child should be running now */
    SAH_TRACEZ_INFO(ME, "Started inadyn (idx=%d, pid=%d) for %s on %s",
                    idx, pid, domain, iface);

    return 0;
}

/**
 * @brief Stop an inadyn process for a DDNS client entry
 *
 * Kills the process and removes its configuration files.
 *
 * @param idx Client instance index (0-7)
 * @return 0 on success, -1 on failure
 */
int ddns_inadyn_stop(int idx) {
    char pidfile_path[256];
    char conf_path[256];
    FILE *pf = NULL;
    pid_t pid;

    if (idx < 0 || idx > 7) {
        SAH_TRACEZ_ERROR(ME, "Invalid index %d (must be 0-7)", idx);
        return -1;
    }

    snprintf(pidfile_path, sizeof(pidfile_path), "%s/inadyn.pid%d", INADYN_CONF_DIR, idx);
    snprintf(conf_path, sizeof(conf_path), "%s/inadyn.conf%d", INADYN_CONF_DIR, idx);

    /* Read PID from pidfile and kill process */
    pf = fopen(pidfile_path, "r");
    if (pf) {
        if (fscanf(pf, "%d", &pid) == 1) {
            if (pid > 0) {
                SAH_TRACEZ_INFO(ME, "Killing inadyn (pid=%d, idx=%d)", pid, idx);
                kill(pid, SIGTERM);
                usleep(100000); /* Give it 100ms to exit gracefully */
                if (kill(pid, 0) == 0) {
                    SAH_TRACEZ_INFO(ME, "Process still running, sending SIGKILL");
                    kill(pid, SIGKILL);
                }
            }
        }
        fclose(pf);
    }

    /* Clean up files */
    unlink(pidfile_path);
    unlink(conf_path);

    SAH_TRACEZ_INFO(ME, "Stopped inadyn (idx=%d)", idx);
    return 0;
}
