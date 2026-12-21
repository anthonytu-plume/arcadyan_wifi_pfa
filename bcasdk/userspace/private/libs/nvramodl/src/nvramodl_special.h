/*
 * Copyright (c) 2026 Broadcom Corporation
 * All Rights Reserved
 *
 *<:label-BRCM:2026:proprietary:standard
 *
 * This program is the proprietary software of Broadcom and/or its
 * licensors, and may only be used, duplicated, modified or distributed pursuant
 * to the terms and conditions of a separate, written license agreement executed
 * between you and Broadcom (an "Authorized License").  Except as set forth in
 * an Authorized License, Broadcom grants no license (express or implied), right
 * to use, or waiver of any kind with respect to the Software, and Broadcom
 * expressly reserves all rights in and to the Software and all intellectual
 * property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 * NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 * BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 *    constitutes the valuable trade secrets of Broadcom, and you shall use
 *    all reasonable efforts to protect the confidentiality thereof, and to
 *    use this information only in connection with your use of Broadcom
 *    integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
 *    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
 *    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
 *    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
 *    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
 *    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
 *    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
 *    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
 *    PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
 *    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
 *    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
 *    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 *    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
 *    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
 *    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
 *    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
 *    LIMITED REMEDY.
 *:>
 *
 * nvramodl_special.h - Special handlers for complex NVRAM variables
 *
 * Special handlers for NVRAM variables that require custom logic
 * and cannot be expressed as simple 1:1 mappings. Examples:
 * - chanspec: encodes channel, band, bandwidth, sideband
 * - nctrlsb: control sideband with auto-calculation
 * - lan_ifnames: bridge interface lists
 * - lan_wps_oob: WPS out-of-band config
 * - ap_friendly_name, ap_serial_number, ap_vendor: DeviceInfo reads
 */

#ifndef __NVRAMODL_SPECIAL_H__
#define __NVRAMODL_SPECIAL_H__

#include <regex.h>
#include <nvxlate/nvxlate_ret.h>
#include <nvxlate/nvxlate_types.h>

/* Special handler function types */
typedef NvxlateRet (*nvramodl_special_get_fn)(const char *nvname,
                                               char *value, size_t size);
typedef NvxlateRet (*nvramodl_special_set_fn)(const char *nvname,
                                               const char *value);
typedef NvxlateRet (*nvramodl_special_foreach_fn)(nvxlate_foreach_func cb,
                                                   void *data);
typedef int (*nvramodl_special_match_fn)(const char *nvname);
typedef void (*nvramodl_special_cleanup_fn)(void);

/* Special handler entry */
typedef struct {
    const char *pattern;                    /* POSIX regex pattern (NULL if using match_func) */
    regex_t regex;                          /* Compiled POSIX regex */
    int is_compiled;                        /* Flag: regex compiled successfully */
    nvramodl_special_match_fn match_func;   /* Custom match function (NULL if using regex) */
    nvramodl_special_get_fn get;            /* GET handler */
    nvramodl_special_set_fn set;            /* SET handler */
    nvramodl_special_foreach_fn foreach;    /* FOREACH handler */
    nvramodl_special_cleanup_fn cleanup;    /* Optional: free handler-owned static resources (e.g. its own regex), NULL if none */
    const char *description;                /* Human-readable description */
} NvramodlSpecialHandler;

/**
 * Initialize special handlers (compile regex patterns).
 *
 * @return NVXLATE_OK on success
 */
NvxlateRet nvramodl_special_init(void);

/**
 * Cleanup special handlers (free compiled regex).
 */
void nvramodl_special_cleanup(void);

/**
 * Get NVRAM variable using special handler.
 *
 * @param nvname  NVRAM variable name
 * @param value   Output buffer for value
 * @param size    Size of output buffer
 * @return NVXLATE_OK if handled, NVXLATE_NOT_FOUND if not a special variable
 */
NvxlateRet nvramodl_special_get(const char *nvname, char *value, size_t size);

/**
 * Set NVRAM variable using special handler.
 *
 * @param nvname  NVRAM variable name
 * @param value   Value to set
 * @return NVXLATE_OK if handled, NVXLATE_NOT_FOUND if not a special variable
 */
NvxlateRet nvramodl_special_set(const char *nvname, const char *value);

/**
 * Unset NVRAM variable using special handler.
 *
 * @param nvname  NVRAM variable name
 * @return NVXLATE_OK if handled, NVXLATE_NOT_FOUND if not a special variable
 */
NvxlateRet nvramodl_special_unset(const char *nvname);

/**
 * Iterate over all special handler variables.
 *
 * @param func  Callback function called for each variable
 * @param data  User data passed to callback
 * @return NVXLATE_OK on success, error code on failure
 */
NvxlateRet nvramodl_special_foreach(nvxlate_foreach_func func, void *data);

#endif /* __NVRAMODL_SPECIAL_H__ */
