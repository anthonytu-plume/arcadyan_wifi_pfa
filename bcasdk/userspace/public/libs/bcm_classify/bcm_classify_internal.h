/***********************************************************************
 *
 * Copyright (c) 2026  Broadcom
 * All Rights Reserved
 *
 * <:label-BRCM:2026:DUAL/GPL:standard
 *
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 *
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 *
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 *
 * :>
 *
 ************************************************************************/

//#define _BCM_CLASSIFY_DUMP_MSG

#include <stdint.h>
#include <stdio.h>
#include <linux/bcm_classify.h>
#include <bcm_classify_api.h> /* enum bcm_classify_grp, BCM_CLASSIFY_GRP_BIT() */

#define BCM_CLASSIFY_GENL_NAME "bcm-classify"
#define BCM_CLASSIFY_GENL_VERSION 1

#ifndef ARRAY_SIZE
#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))
#endif

/*
 * Publishers address a group through the 32-bit sockaddr_nl.nl_groups mask,
 * and the kernel only reports groups 1..32 back in recvmsg(), so bcm-classify
 * groups must fall in that range. Returns 0 for an unusable group id.
 */
static inline uint32_t bcm_classify_grp_mask(int grp)
{
    return (grp >= 1 && grp <= 32) ? 1U << (grp - 1) : 0;
}

int bcm_classify_resolve_ids(int *family_id, int grp_ids[BCM_CLASSIFY_GRP_MAX]);
const char *bcm_classify_grp_name(enum bcm_classify_grp grp);

/*
 * Tracing of bcm-classify IPC on stderr is compiled out by default. To use it,
 * build with -DBCM_CLASSIFY_DEBUG (or uncomment the define below) and also set
 * BCM_CLASSIFY_DEBUG in the environment of the process at run time.
 */
#define BCM_CLASSIFY_DEBUG
#if defined(BCM_CLASSIFY_DEBUG)
int bcm_classify_debug_enabled(void);
#define bcm_classify_dbg(fmt, ...) \
    do { \
        if (bcm_classify_debug_enabled()) \
            fprintf(stderr, "[bcm_classify] %s: " fmt, __func__, ##__VA_ARGS__); \
    } while (0)
#else
#define bcm_classify_dbg(fmt, ...) do {} while (0)
#endif

