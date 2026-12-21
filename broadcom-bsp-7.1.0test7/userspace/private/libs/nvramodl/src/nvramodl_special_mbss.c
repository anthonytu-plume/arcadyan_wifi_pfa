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
 * nvramodl_special_mbss.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <nvxlate/nvxlate_nvn.h>

#include "nvramodl.h"
#include "nvramodl_special_mbss.h"
#include "nvramodl_amxb.h"
#include "nvramodl_helper.h"
#include "bcm_ulog.h"
#include <regex.h>
#include <pthread.h>

#define MAX_PREFIX_ENTRIES 16
#define MAX_PREFIX_LEN 64

struct mbss_names_ctx {
    char value[NVXLATE_MAX_NVVALUE_SIZE];
    size_t size;
    const char *sep;
};

static void get_mbss_names_cb(const char *instance_path, const char *value, void *ctx)
{
    struct mbss_names_ctx *mctx = (struct mbss_names_ctx *)ctx;
    (void)instance_path;

    if (value && strlen(value) > 0) {
        if (strlen(mctx->value) + strlen(value) + strlen(mctx->sep) < mctx->size) {
            strcat(mctx->value, mctx->sep);
            strcat(mctx->value, value);
            mctx->sep = " ";
        } else {
            bcmuLog_error("Buffer size not enough!");
        }
    }
}

NvxlateRet nvramodl_special_mbss_names_get(const char *nvname, char *value, size_t size)
{
    NvxlateRet ret;
    struct mbss_names_ctx ctx;

    if (!nvname || !value || strcmp(nvname, "map_bss_names") != 0) {
        return NVXLATE_INVALID_PARAM;
    }

    ctx.value[0] = '\0';
    ctx.size = sizeof(ctx.value);
    ctx.sep = "";

    ret = nvramodl_amxb_wildcard_param_foreach("Device.WiFi." NVRAMODL_WIFI_VENDOR_SUBOBJ
                                               "WbdCfg.MapBss.*.", "Prefix",
                                               get_mbss_names_cb, &ctx);

    if (ret == NVXLATE_OK && strlen(ctx.value) > 0) {
        strncpy(value, ctx.value, size - 1);
        value[size - 1] = '\0';
        return NVXLATE_OK;
    }

    return NVXLATE_NOT_FOUND;
}

NvxlateRet nvramodl_special_mbss_names_foreach(nvxlate_foreach_func cb, void *data)
{
    char val[NVXLATE_MAX_NVVALUE_SIZE] = {0};

    if (!cb) {
        return NVXLATE_INVALID_PARAM;
    }

    if (nvramodl_special_mbss_names_get("map_bss_names", val, sizeof(val)) == NVXLATE_OK) {
        cb("map_bss_names", val, data);
    }

    return NVXLATE_OK;
}

struct mbss_entry {
    char prefix[MAX_PREFIX_LEN];
    uint32_t index;
    char instance_path[NVRAMODL_MAX_TR181_PATH];
};

struct mbss_list {
    struct mbss_entry entries[MAX_PREFIX_ENTRIES];
    int count;
};

static void collect_mbss_cb(const char *instance_path, const char *value, void *ctx)
{
    struct mbss_list *list = (struct mbss_list *)ctx;
    
    if (list->count < MAX_PREFIX_ENTRIES) {
        if (value && strlen(value) > 0) {
            strncpy(list->entries[list->count].prefix, value, MAX_PREFIX_LEN - 1);
            list->entries[list->count].prefix[MAX_PREFIX_LEN - 1] = '\0';
            
            strncpy(list->entries[list->count].instance_path, instance_path, NVRAMODL_MAX_TR181_PATH - 1);
            list->entries[list->count].instance_path[NVRAMODL_MAX_TR181_PATH - 1] = '\0';
            
            /* Extract index from instance_path, e.g., "Device.WiFi." NVRAMODL_WIFI_VENDOR_SUBOBJ "WbdCfg.MapBss.1." */
            const char *p = strrchr(instance_path, '.');
            if (p) {
                p--;
                while (p > instance_path && *p != '.') p--;
                if (*p == '.') {
                    list->entries[list->count].index = strtoul(p + 1, NULL, 10);
                }
            }
            list->count++;
        }
    }
}

/* Parse new string to array */
static int get_prefixList(const char *prefixStr, char res[][MAX_PREFIX_LEN])
{
    char *dup, *p, *t;
    char *next = NULL;
    int i = 0;

    if (!prefixStr || !res)
        return -1;

    dup = strdup(prefixStr);
    if (!dup)
        return -1;

    p = strtok_r(dup, " ", &next);
    while (p != NULL) {
        t = p;
        while (*t == ' ') t++;
        if (strlen(t) > 0) {
            snprintf(res[i++], MAX_PREFIX_LEN, "%s", t);
            if (i >= MAX_PREFIX_ENTRIES) {
                break;
            }
        }
        p = strtok_r(NULL, " ", &next);
    }
    free(dup);
    return i;
}

NvxlateRet nvramodl_special_mbss_names_set(const char *nvname, const char *value)
{
    NvxlateRet ret;
    struct mbss_list exist_list = {0};
    char new_prefixes[MAX_PREFIX_ENTRIES][MAX_PREFIX_LEN] = {0};
    int new_count = 0;
    int i, j;
    amxc_var_t params;
    amxc_var_t result;

    if (!nvname || !value || strcmp(nvname, "map_bss_names") != 0) {
        return NVXLATE_INVALID_PARAM;
    }

    new_count = get_prefixList(value, new_prefixes);
    if (new_count < 0) {
        return NVXLATE_GENERIC_ERROR;
    }

    /* 1. Get current list */
    ret = nvramodl_amxb_wildcard_param_foreach("Device.WiFi." NVRAMODL_WIFI_VENDOR_SUBOBJ
                                               "WbdCfg.MapBss.*.", "Prefix",
                                               collect_mbss_cb, &exist_list);
    if (ret != NVXLATE_OK && ret != NVXLATE_NOT_FOUND) {
        return ret;
    }

    /* 2. Compute del_list and execute deletion */
    /* Delete if existing prefix is not in new_prefixes */
    for (i = 0; i < exist_list.count; i++) {
        int found = 0;
        for (j = 0; j < new_count; j++) {
            if (strcmp(exist_list.entries[i].prefix, new_prefixes[j]) == 0) {
                found = 1;
                break;
            }
        }
        if (!found) {
            bcmuLog_notice("Deleting MBSS instance %d for prefix %s", exist_list.entries[i].index, exist_list.entries[i].prefix);
            nvramodl_amxb_del_instance("Device.WiFi." NVRAMODL_WIFI_VENDOR_SUBOBJ
                                       "WbdCfg.MapBss.", exist_list.entries[i].index, NULL);
        }
    }

    /* 3. Compute add_list and execute addition */
    /* Add if new prefix is not in existing list */
    for (i = 0; i < new_count; i++) {
        int found = 0;
        for (j = 0; j < exist_list.count; j++) {
            if (strcmp(new_prefixes[i], exist_list.entries[j].prefix) == 0) {
                found = 1;
                break;
            }
        }
        if (!found) {
            bcmuLog_notice("Adding MBSS instance for prefix %s", new_prefixes[i]);
            amxc_var_init(&params);
            amxc_var_set_type(&params, AMXC_VAR_ID_HTABLE);
            amxc_var_add_key(cstring_t, &params, "Prefix", new_prefixes[i]);
            
            amxc_var_init(&result);
            nvramodl_amxb_add_instance("Device.WiFi." NVRAMODL_WIFI_VENDOR_SUBOBJ
                                       "WbdCfg.MapBss.", 0, NULL, &params, &result);
            
            amxc_var_clean(&params);
            amxc_var_clean(&result);
        }
    }

    return NVXLATE_OK;
}

struct mapbss_param_map {
    const char *nvram_suffix;
    const char *tr181_param;
};

static const struct mapbss_param_map mapbss_params[] = {
    {"band_flag", "BandFlag"},
    {"ssid", "Ssid"},
    {"akm", "Akm"},
    {"crypto", "Crypto"},
    {"wpa_psk", "WpsPsk"},
    {"map", "Map"},
    {NULL, NULL}
};

static regex_t mapbss_regex;
static pthread_once_t mapbss_regex_once = PTHREAD_ONCE_INIT;
static int mapbss_regex_compiled = 0;

static void compile_mapbss_regex(void)
{
    regcomp(&mapbss_regex, "^(.*)_(band_flag|ssid|akm|crypto|wpa_psk|map)$", REG_EXTENDED);
    mapbss_regex_compiled = 1;
}

void nvramodl_special_mbss_param_cleanup(void)
{
    if (mapbss_regex_compiled) {
        regfree(&mapbss_regex);
        mapbss_regex_compiled = 0;
        mapbss_regex_once = (pthread_once_t)PTHREAD_ONCE_INIT;
    }
}

static int parse_mapbss_nvname(const char *nvname, char *prefix, size_t prefix_size, const struct mapbss_param_map **param_map)
{
    regmatch_t pmatch[3];
    int i;

    pthread_once(&mapbss_regex_once, compile_mapbss_regex);

    if (regexec(&mapbss_regex, nvname, 3, pmatch, 0) == 0) {
        int prefix_len = pmatch[1].rm_eo - pmatch[1].rm_so;
        int suffix_len = pmatch[2].rm_eo - pmatch[2].rm_so;
        char suffix[64];

        if (prefix_len >= prefix_size || suffix_len >= sizeof(suffix)) {
            return 0;
        }

        strncpy(prefix, nvname + pmatch[1].rm_so, prefix_len);
        prefix[prefix_len] = '\0';
        
        strncpy(suffix, nvname + pmatch[2].rm_so, suffix_len);
        suffix[suffix_len] = '\0';
        
        /* Ignore wl[0-9]* items */
        if (strncmp(prefix, "wl", 2) == 0 && prefix[2] >= '0' && prefix[2] <= '9') {
            return 0;
        }

        if (param_map != NULL) {
            for (i = 0; mapbss_params[i].nvram_suffix != NULL; i++) {
                if (strcmp(mapbss_params[i].nvram_suffix, suffix) == 0) {
                    *param_map = &mapbss_params[i];
                    break;
                }
            }
        }
        return 1;
    }
    return 0;
}

int nvramodl_special_mbss_param_match(const char *nvname)
{
    char prefix[MAX_PREFIX_LEN];
    return parse_mapbss_nvname(nvname, prefix, sizeof(prefix), NULL);
}

NvxlateRet nvramodl_special_mbss_param_get(const char *nvname, char *value, size_t size)
{
    char prefix[MAX_PREFIX_LEN];
    const struct mapbss_param_map *param_map = NULL;
    char search_path[NVRAMODL_MAX_TR181_PATH];

    if (!parse_mapbss_nvname(nvname, prefix, sizeof(prefix), &param_map) || !param_map) {
        return NVXLATE_INVALID_PARAM;
    }

    snprintf(search_path, sizeof(search_path), "Device.WiFi." NVRAMODL_WIFI_VENDOR_SUBOBJ "WbdCfg.MapBss.[Prefix == '%s'].", prefix);
    
    return nvramodl_amxb_get_param(search_path, param_map->tr181_param, value, size);
}

NvxlateRet nvramodl_special_mbss_param_set(const char *nvname, const char *value)
{
    char prefix[MAX_PREFIX_LEN];
    const struct mapbss_param_map *param_map = NULL;
    char search_path[NVRAMODL_MAX_TR181_PATH];

    if (!parse_mapbss_nvname(nvname, prefix, sizeof(prefix), &param_map) || !param_map) {
        return NVXLATE_INVALID_PARAM;
    }

    snprintf(search_path, sizeof(search_path), "Device.WiFi." NVRAMODL_WIFI_VENDOR_SUBOBJ "WbdCfg.MapBss.[Prefix == '%s'].", prefix);
    
    return nvramodl_amxb_set_param(search_path, param_map->tr181_param, value);
}

NvxlateRet nvramodl_special_mbss_param_foreach(nvxlate_foreach_func cb, void *data)
{
    struct mbss_list list = {0};
    int i, j;
    NvxlateRet ret;
    char value[NVXLATE_MAX_NVVALUE_SIZE];
    char name[MAX_PREFIX_LEN + 64];

    if (!cb) {
        return NVXLATE_INVALID_PARAM;
    }

    ret = nvramodl_amxb_wildcard_param_foreach("Device.WiFi." NVRAMODL_WIFI_VENDOR_SUBOBJ
                                               "WbdCfg.MapBss.*.", "Prefix",
                                               collect_mbss_cb, &list);
    if (ret != NVXLATE_OK && ret != NVXLATE_NOT_FOUND) {
        return ret;
    }

    for (i = 0; i < list.count; i++) {
        for (j = 0; mapbss_params[j].nvram_suffix != NULL; j++) {
            snprintf(name, sizeof(name), "%s_%s", list.entries[i].prefix,
                                                                    mapbss_params[j].nvram_suffix);
            if (nvramodl_amxb_get_param(list.entries[i].instance_path,
                                        mapbss_params[j].tr181_param,
                                        value,
                                        sizeof(value)) == NVXLATE_OK) {
                cb(name, value, data);
            }
        }
    }

    return NVXLATE_OK;
}