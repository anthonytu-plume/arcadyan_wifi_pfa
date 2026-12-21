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
 * nvramodl_mapping.c - Mapped parameter handlers
 *
 * Handles 1:1 NVRAM-to-TR-181 parameter mappings. Each NVRAM short name
 * maps to exactly one TR-181 object + parameter. This is the direct
 * equivalent of wlmdm's table.c + conv_get_mapped()/conv_set_mapped(),
 * but using TR-181 path strings instead of numeric OIDs and Ambiorix
 * UBUS calls instead of CMS/PHL APIs.
 *
 * GET pipeline: name parse -> table lookup -> instance resolve -> UBUS read -> value map
 * SET pipeline: name parse -> table lookup -> value map -> instance resolve -> UBUS write
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include <nvxlate/nvxlate_nvn.h>
#include <nvxlate/nvxlate_types.h>

#include "nvramodl_mapping.h"
#include "nvramodl_amxb.h"
#include "nvramodl_instance_resolver.h"
#include "gen_nvramodl_mapping.h"
#include "gen_value_mappers.h"
#include "bcm_ulog.h"

/*=============================================================================
 * Binary Search on Mapping Table
 *============================================================================*/

/**
 * Binary search for a mapping entry by nvram_short_name.
 * Uses the sorted pointer array (gen_nvramodl_mapping.c) for O(log N) lookup.
 */
static const NvramodlMapping *mapping_table_lookup(const char *short_name)
{
    int low = 0;
    int high = nvramodl_mapping_sorted_size - 1;

    while (low <= high) {
        int mid = (low + high) / 2;
        int cmp = strcmp(short_name, nvramodl_mapping_sorted_by_nvram[mid]->nvram_short_name);
        if (cmp == 0) {
            return nvramodl_mapping_sorted_by_nvram[mid];
        } else if (cmp < 0) {
            high = mid - 1;
        } else {
            low = mid + 1;
        }
    }

    return NULL;
}

/*=============================================================================
 * Value Mapping Helpers
 *============================================================================*/

NvxlateRet nvramodl_value_mapping_generic_lookup(const NvramodlValueMapPair *table,
                                                  const char *src, char *dst,
                                                  size_t dst_size, int direction)
{
    if (!src || !dst || dst_size == 0) {
        return NVXLATE_INVALID_PARAM;
    }

    for (const NvramodlValueMapPair *p = table; p->tr181_value != NULL; p++) {
        const char *match  = (direction == NVRAM_TO_TR181) ? p->nvram_value : p->tr181_value;
        const char *result = (direction == NVRAM_TO_TR181) ? p->tr181_value : p->nvram_value;
        if (strcmp(src, match) == 0) {
            snprintf(dst, dst_size, "%s", result);
            return NVXLATE_OK;
        }
    }

    /* No match -- pass through unchanged */
    bcmuLog_error("can't locate value mapping entry for %s:%s",
            (direction == NVRAM_TO_TR181) ? "nvram->tr181" : "tr181->nvram", src);
    return NVXLATE_GENERIC_ERROR;
}

/**
 * Map a value using the value mapper function.
 *
 * @param mapping    Mapping entry (contains value_mapper function pointer)
 * @param src        Source value
 * @param dst        Destination buffer
 * @param dst_size   Destination buffer size
 * @param direction  TR181_TO_NVRAM or NVRAM_TO_TR181
 * @return NVXLATE_OK on success
 */
static NvxlateRet apply_value_mapping(const NvramodlMapping *mapping,
                                       const char *src, char *dst,
                                       size_t dst_size, int direction)
{
    if (mapping->value_mapper == NULL) {
        /* No mapper - pass through */
        snprintf(dst, dst_size, "%s", src);
        return NVXLATE_OK;
    }

    return mapping->value_mapper(src, dst, dst_size, direction);
}

/*=============================================================================
 * Public API
 *============================================================================*/

NvxlateRet nvramodl_mapping_get(const char *nvname, char *value, size_t size)
{
    int radio_idx = 0;
    int vif_idx = 0;
    char conf_name[NVXLATE_MAX_CONFNAME_SIZE];
    const NvramodlMapping *mapping;
    NvxlateRet ret;
    char tr181_path[NVRAMODL_MAX_TR181_PATH];
    char raw_value[512];

    /* Step 1: Static mapping lookup */
    ret = nvxlate_nvn_disassemble(nvname, &radio_idx, &vif_idx, conf_name, sizeof(conf_name));
    if (ret == NVXLATE_OK) {
        mapping = mapping_table_lookup(conf_name);
    } else {
        bcmuLog_debug("%s: failed to disassemble nvname %s (expected for global params)", __FUNCTION__, nvname);
        mapping = mapping_table_lookup(nvname);
    }

    if (mapping == NULL) {
        bcmuLog_notice("%s: Can't find static mapping for %s", __FUNCTION__, nvname);
        return NVXLATE_NOT_FOUND;
    }

    /* Step 2: Instance resolution */
    if (mapping->instance_resolver != NULL) {
        ret = mapping->instance_resolver->resolve(mapping->tr181_object,
                                                   radio_idx, vif_idx,
                                                   tr181_path, sizeof(tr181_path));
        if (ret != NVXLATE_OK) {
            bcmuLog_notice("%s: instance resolve failed for %s", __FUNCTION__, nvname);
            return ret;
        }
    } else {
        /* Global object - no instance resolution needed */
        snprintf(tr181_path, sizeof(tr181_path), "%s.", mapping->tr181_object);
    }

    /* Step 3: Get the corresponding TR-181 value from the ODL database. */
    ret = nvramodl_amxb_get_param(tr181_path, mapping->tr181_param,
                                   raw_value, sizeof(raw_value));
    if (ret != NVXLATE_OK) {
        return ret;
    }

    /* Step 4: Value mapping (TR-181 -> NVRAM direction) */
    ret = apply_value_mapping(mapping, raw_value, value, size, TR181_TO_NVRAM);
    if (ret != NVXLATE_OK) {
        bcmuLog_error("%s: value mapping failed for nvram=%s tr181=%s%s raw_value='%s'",
                      __FUNCTION__, nvname, tr181_path, mapping->tr181_param, raw_value);
    }

    return ret;
}

NvxlateRet nvramodl_mapping_set(const char *nvname, const char *value)
{
    NvxlateRet ret;
    int radio_idx = 0;
    int vif_idx = 0;
    char conf_name[NVXLATE_MAX_CONFNAME_SIZE];
    char tr181_path[NVRAMODL_MAX_TR181_PATH];
    char mapped_value[512];
    const NvramodlMapping *mapping;

    /* Step 1: Static mapping lookup */
    ret = nvxlate_nvn_disassemble(nvname, &radio_idx, &vif_idx, conf_name, sizeof(conf_name));
    if (ret == NVXLATE_OK) {
        mapping = mapping_table_lookup(conf_name);
    } else {
        bcmuLog_debug("%s: failed to disassemble nvname %s (expected for global params)", __FUNCTION__, nvname);
        mapping = mapping_table_lookup(nvname);
    }

    if (mapping == NULL) {
        bcmuLog_notice("%s: Can't find static mapping for %s", __FUNCTION__, nvname);
        return NVXLATE_NOT_FOUND;
    }

    /* Step 2: Value mapping (NVRAM -> TR-181 direction) */
    ret = apply_value_mapping(mapping, value, mapped_value,
                               sizeof(mapped_value), NVRAM_TO_TR181);
    if (ret != NVXLATE_OK) {
        bcmuLog_error("%s: value mapping failed for nvram=%s tr181=%s.%s value='%s'",
                      __FUNCTION__, nvname, mapping->tr181_object, mapping->tr181_param, value);
        return ret;
    }

    /* Step 3: Instance resolution */
    if (mapping->instance_resolver != NULL) {
        ret = mapping->instance_resolver->resolve(mapping->tr181_object,
                                                   radio_idx, vif_idx,
                                                   tr181_path, sizeof(tr181_path));
        if (ret != NVXLATE_OK) {
            bcmuLog_notice("%s: instance resolve failed for %s", __FUNCTION__, nvname);
            return ret;
        }
    } else {
        /* Global object - no instance resolution needed */
        snprintf(tr181_path, sizeof(tr181_path), "%s.", mapping->tr181_object);
    }

    /* Step 4: UBUS write */
    ret = nvramodl_amxb_set_param(tr181_path, mapping->tr181_param, mapped_value);
    if (ret != NVXLATE_OK) {
        bcmuLog_error("%s: failed to set param %s%s=%s", __FUNCTION__, tr181_path, mapping->tr181_param, mapped_value);
        return ret;
    }

    return ret;
}

bool nvramodl_mapping_is_mapped(const char *nvname)
{
    int radio_idx = 0;
    int vif_idx = 0;
    char conf_name[NVXLATE_MAX_CONFNAME_SIZE];
    NvxlateRet ret;

    ret = nvxlate_nvn_disassemble(nvname, &radio_idx, &vif_idx, conf_name, sizeof(conf_name));
    if (ret == NVXLATE_OK) {
        return (mapping_table_lookup(conf_name) != NULL);
    }

    bcmuLog_debug("%s: nvname %s not in wl%%d format, checking global mapping", __FUNCTION__, nvname);
    return (mapping_table_lookup(nvname) != NULL);
}

/*=============================================================================
 * Foreach: wildcard-based iteration over all mapped parameters
 *============================================================================*/

typedef struct {
    const NvramodlMapping  *mapping;
    nvxlate_foreach_func    user_func;
    void                   *user_data;
    int                     stop;
} mapping_foreach_ctx_t;

/**
 * Build a wildcard object path from a template by replacing {i} with *.
 * E.g., "Device.WiFi.AccessPoint.{i}.Security" -> "Device.WiFi.AccessPoint.*.Security."
 */
static NvxlateRet build_wildcard_path(const char *tr181_object,
                                       char *path, size_t path_size)
{
    const char *placeholder = strstr(tr181_object, ".{i}");
    if (placeholder == NULL) {
        snprintf(path, path_size, "%s.", tr181_object);
        return NVXLATE_OK;
    }

    size_t prefix_len = (size_t)(placeholder - tr181_object);
    const char *suffix = placeholder + 4;  /* skip ".{i}" */

    if (suffix[0] != '\0') {
        snprintf(path, path_size, "%.*s.*%s.",
                 (int)prefix_len, tr181_object, suffix);
    } else {
        snprintf(path, path_size, "%.*s.*.",
                 (int)prefix_len, tr181_object);
    }
    return NVXLATE_OK;
}

/**
 * Callback from nvramodl_amxb_wildcard_param_foreach().
 *
 * For each instance returned by the wildcard UBUS query:
 *   1. Reverse-resolve the instance path to (radio_idx, vif_idx)
 *   2. Generate the NVRAM name from the mapping's short name + indices
 *   3. Apply value mapping (TR-181 -> NVRAM)
 *   4. Call the user's foreach callback
 */
static void mapping_wildcard_cb(const char *instance_path,
                                 const char *raw_value,
                                 void *ctx)
{
    mapping_foreach_ctx_t *mctx = (mapping_foreach_ctx_t *)ctx;
    const NvramodlMapping *m = mctx->mapping;
    int radio_idx = 0;
    int vif_idx = -1;
    char nvname[NVXLATE_MAX_NVNAME_SIZE];
    char mapped_value[512];
    NvxlateRet ret;

    if (mctx->stop) {
        return;
    }

    if (m->instance_resolver != NULL) {
        ret = m->instance_resolver->reverse_resolve(m->tr181_object,
                                                     instance_path,
                                                     &radio_idx, &vif_idx);
        if (ret != NVXLATE_OK) {
            bcmuLog_debug("%s: reverse resolve failed for %s, skipping",
                         __FUNCTION__, instance_path);
            return;
        }
    }

    ret = nvxlate_nvn_generate(m->nvram_short_name, radio_idx, vif_idx,
                                nvname, sizeof(nvname));
    if (ret != NVXLATE_OK) {
        bcmuLog_error("%s: nvn_generate failed for %s radio=%d vif=%d",
                     __FUNCTION__, m->nvram_short_name, radio_idx, vif_idx);
        return;
    }

    ret = apply_value_mapping(m, raw_value, mapped_value,
                               sizeof(mapped_value), TR181_TO_NVRAM);
    if (ret != NVXLATE_OK) {
        bcmuLog_error("%s: value mapping failed for %s raw='%s'",
                     __FUNCTION__, nvname, raw_value);
        return;
    }

    if (mctx->user_func(nvname, mapped_value, mctx->user_data) != 0) {
        mctx->stop = 1;
    }
}

NvxlateRet nvramodl_mapping_foreach(nvxlate_foreach_func func, void *data)
{
    mapping_foreach_ctx_t ctx;
    char wildcard_path[NVRAMODL_MAX_TR181_PATH];

    if (func == NULL) {
        return NVXLATE_INVALID_PARAM;
    }

    ctx.user_func = func;
    ctx.user_data = data;
    ctx.stop = 0;

    for (int i = 0; i < nvramodl_mapping_table_size && !ctx.stop; i++) {
        const NvramodlMapping *m = &nvramodl_mapping_table[i];

        ctx.mapping = m;

        build_wildcard_path(m->tr181_object, wildcard_path,
                            sizeof(wildcard_path));

        NvxlateRet ret = nvramodl_amxb_wildcard_param_foreach(
                              wildcard_path, m->tr181_param,
                              mapping_wildcard_cb, &ctx);
        if (ret != NVXLATE_OK && ret != NVXLATE_NOT_FOUND) {
            bcmuLog_error("%s: wildcard query failed for %s%s: %d",
                         __FUNCTION__, wildcard_path, m->tr181_param, ret);
        }
    }

    return NVXLATE_OK;
}
