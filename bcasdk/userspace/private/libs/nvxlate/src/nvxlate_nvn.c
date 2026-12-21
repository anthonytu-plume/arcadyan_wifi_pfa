/***********************************************************************
 *
 *  Copyright (c) 2026  Broadcom
 *  All Rights Reserved
 *
 * <:label-BRCM:2026:proprietary:standard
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
 * :>
 *
 ************************************************************************/

#include <string.h>
#include <stdio.h>
#include "nvxlate_nvn.h"
#include "nvxlate_types.h"

/*
 * This module handles nvram name convention processing.
 *
 * NVRAM variable names follow Broadcom convention:
 *   case format == "wl%d.%d_XXXX"
 *   {
 *       The first number: radio index;
 *       The second number: vif/bssid index.
 *   }
 *   case format == "wl%d_XXXX"
 *   {
 *       The first number: radio index;
 *       vif/bssid index set to -1
 *   }
 *   all other cases
 *   {
 *       fail
 *   }
 */

NvxlateRet nvxlate_nvn_disassemble(const char *nvname,
                                    int *radio_index,
                                    int *vif_index,
                                    char *conf_name,
                                    size_t size)
{
    int ret;
    size_t len;
    char buf[NVXLATE_MAX_CONFNAME_SIZE] = {0};
    const char nvname_format_0[] = "wl%d.%d_%47s";
    const char nvname_format_1[] = "wl%d_%47s";

    if (!nvname || !radio_index || !vif_index || !conf_name || size == 0)
    {
        return NVXLATE_INVALID_PARAM;
    }

    len = strlen(nvname);
    if (len <= 3)
    {
        /* Name too short to be valid wl format */
        return NVXLATE_PARSE_ERROR;
    }

    /* Try format with VIF index: wl%d.%d_XXXX */
    ret = sscanf(nvname, nvname_format_0, radio_index, vif_index, buf);
    if (ret == 3)
    {
        strncpy(conf_name, buf, size - 1);
        conf_name[size - 1] = '\0';
        return NVXLATE_OK;
    }

    /* Try format without VIF index: wl%d_XXXX */
    ret = sscanf(nvname, nvname_format_1, radio_index, buf);
    if (ret == 2)
    {
        *vif_index = -1;
        strncpy(conf_name, buf, size - 1);
        conf_name[size - 1] = '\0';
        return NVXLATE_OK;
    }

    return NVXLATE_PARSE_ERROR;
}

NvxlateRet nvxlate_nvn_generate(const char *pattern,
                                 int radio_index,
                                 int vif_index,
                                 char *nvname,
                                 size_t size)
{
    char fmt_full[NVXLATE_MAX_NVNAME_SIZE];
    char fmt_short[NVXLATE_MAX_NVNAME_SIZE];
    const char *src;
    int inside_opt = 0;
    int written;

    if (!pattern || !nvname || size == 0)
    {
        return NVXLATE_INVALID_PARAM;
    }

    /* Check if pattern contains format specifiers */
    if (strstr(pattern, "%d") == NULL)
    {
        /* Simple config name without format specifiers
         * Generate full nvram name: wl%d[.%d]_confname
         */
        if (radio_index < 0)
        {
            /* No radio index, just return the pattern as-is */
            strncpy(nvname, pattern, size - 1);
            nvname[size - 1] = '\0';
            return NVXLATE_OK;
        }

        if (vif_index > 0)
        {
            written = snprintf(nvname, size, "wl%d.%d_%s",
                               radio_index, vif_index, pattern);
        }
        else
        {
            written = snprintf(nvname, size, "wl%d_%s",
                               radio_index, pattern);
        }

        if (written < 0 || (size_t)written >= size)
        {
            return NVXLATE_BUFFER_TOO_SMALL;
        }
        return NVXLATE_OK;
    }

    /*
     * Pattern contains format specifiers.
     * Support optional sections using [...] syntax:
     *   "wl%d[.%d]_ssid" with vif_index > 0 -> "wl0.1_ssid"
     *   "wl%d[.%d]_ssid" with vif_index <= 0 -> "wl0_ssid"
     *
     * Build two format strings:
     *   fmt_full: copies everything except '[' and ']'
     *   fmt_short: copies everything except '[...]'
     */
    char *ff = fmt_full;
    char *fs = fmt_short;
    src = pattern;

    while (*src &&
           (size_t)(ff - fmt_full) < sizeof(fmt_full) - 1 &&
           (size_t)(fs - fmt_short) < sizeof(fmt_short) - 1)
    {
        if (*src == '[')
        {
            inside_opt = 1;
            src++;
            continue;
        }
        if (*src == ']')
        {
            inside_opt = 0;
            src++;
            continue;
        }

        *ff++ = *src;
        if (!inside_opt)
        {
            *fs++ = *src;
        }
        src++;
    }
    *ff = '\0';
    *fs = '\0';

    /* Count %d in fmt_full to determine which format to use */
    int full_args = 0;
    const char *p = fmt_full;
    while ((p = strstr(p, "%d")) != NULL)
    {
        full_args++;
        p += 2;
    }

    if (full_args == 2)
    {
        /* Two arguments: radio_index and vif_index */
        if (vif_index > 0)
        {
            written = snprintf(nvname, size, fmt_full, radio_index, vif_index);
        }
        else
        {
            /* Use short format (1 arg) */
            written = snprintf(nvname, size, fmt_short, radio_index);
        }
    }
    else if (full_args == 1)
    {
        /* One argument: radio_index only */
        written = snprintf(nvname, size, fmt_full, radio_index);
    }
    else
    {
        /* No arguments: just copy the pattern */
        strncpy(nvname, fmt_full, size - 1);
        nvname[size - 1] = '\0';
        return NVXLATE_OK;
    }

    if (written < 0 || (size_t)written >= size)
    {
        return NVXLATE_BUFFER_TOO_SMALL;
    }

    return NVXLATE_OK;
}

bool nvxlate_nvn_is_wl_format(const char *nvname)
{
    int radio, vif;
    char conf[NVXLATE_MAX_CONFNAME_SIZE];

    if (!nvname)
    {
        return false;
    }

    return (nvxlate_nvn_disassemble(nvname, &radio, &vif, conf, sizeof(conf))
            == NVXLATE_OK);
}

NvxlateRet nvxlate_nvn_get_conf_name(const char *nvname,
                                      char *conf_name,
                                      size_t size)
{
    int radio, vif;
    NvxlateRet ret;

    if (!nvname || !conf_name || size == 0)
    {
        return NVXLATE_INVALID_PARAM;
    }

    ret = nvxlate_nvn_disassemble(nvname, &radio, &vif, conf_name, size);
    if (ret != NVXLATE_OK)
    {
        /* Not wl format, return original name */
        strncpy(conf_name, nvname, size - 1);
        conf_name[size - 1] = '\0';
    }

    return NVXLATE_OK;
}

NvxlateRet nvxlate_nvn_parse_lan_bridge_index(const char *nvname,
                                               const char *prefix,
                                               const char *suffix,
                                               int *bridge_index)
{
    int prefix_len, suffix_len, name_len, index_len;
    char index_str[16] = {0};

    if (!nvname || !prefix || !suffix || !bridge_index)
    {
        return NVXLATE_INVALID_PARAM;
    }

    *bridge_index = 0;

    prefix_len = (int)strlen(prefix);
    suffix_len = (int)strlen(suffix);
    name_len = (int)strlen(nvname);

    if (strncmp(nvname, prefix, prefix_len) != 0)
    {
        return NVXLATE_PARSE_ERROR;
    }

    if (name_len < suffix_len ||
        strcmp(nvname + name_len - suffix_len, suffix) != 0)
    {
        return NVXLATE_PARSE_ERROR;
    }

    index_len = name_len - prefix_len - suffix_len;
    if (index_len < 0)
    {
        return NVXLATE_PARSE_ERROR;
    }

    if (index_len == 0)
    {
        *bridge_index = 0;
        return NVXLATE_OK;
    }

    if (index_len >= (int)sizeof(index_str))
    {
        return NVXLATE_PARSE_ERROR;
    }

    memcpy(index_str, nvname + prefix_len, index_len);
    index_str[index_len] = '\0';

    if (sscanf(index_str, "%d", bridge_index) == 1)
    {
        return NVXLATE_OK;
    }

    /* Single hex digit: a-f / A-F for bridge indices 10-15 */
    if (index_len == 1)
    {
        char c = index_str[0];
        if (c >= 'a' && c <= 'f')
        {
            *bridge_index = 10 + (c - 'a');
            return NVXLATE_OK;
        }
        if (c >= 'A' && c <= 'F')
        {
            *bridge_index = 10 + (c - 'A');
            return NVXLATE_OK;
        }
    }

    return NVXLATE_PARSE_ERROR;
}
