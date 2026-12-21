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
 * nvramodl_mapping.h - Normal NVRAM-to-TR181 mapping table
 *
 * Handles explicit NVRAM-to-TR-181 mappings with 3-step resolution:
 * Step 1: Static name mapping (NVRAM short name -> TR-181 object + param)
 * Step 2: Instance resolution (resolve correct TR-181 instance number)
 * Step 3: Value mapping (convert value format if needed)
 */

#ifndef __NVRAMODL_MAPPING_H__
#define __NVRAMODL_MAPPING_H__

#include <stdbool.h>
#include <nvxlate/nvxlate_ret.h>
#include <nvxlate/nvxlate_types.h>

/**
 * Forward instance resolver function pointer.
 *
 * Maps NVRAM indices to a fully qualified TR-181 path with instance number.
 * NULL means no instance resolution needed (global object).
 *
 * @param tr181_object  Base TR-181 object path (e.g., "Device.WiFi.Radio.{i}")
 * @param radio_idx     Radio index from NVRAM name (0-based)
 * @param vif_idx       VIF index from NVRAM name (0-based, -1 if N/A)
 * @param path          Output buffer for the resolved path
 * @param path_size     Size of the output buffer
 * @return NVXLATE_OK on success, error code otherwise
 */
typedef NvxlateRet (*nvramodl_instance_resolve_fn)(const char *tr181_object,
                                                    int radio_idx, int vif_idx,
                                                    char *path, size_t path_size);

/**
 * Reverse instance resolver function pointer.
 *
 * Extracts the TR-181 instance number from a resolved path and maps it
 * back to NVRAM (radio_idx, vif_idx) indices.
 *
 * @param tr181_object  Base TR-181 object template (e.g., "Device.WiFi.Radio.{i}")
 * @param instance_path Resolved TR-181 path (e.g., "Device.WiFi.Radio.2.")
 * @param radio_idx     Output: radio index (0-based)
 * @param vif_idx       Output: VIF index (0-based, -1 if N/A)
 * @return NVXLATE_OK on success, error code otherwise
 */
typedef NvxlateRet (*nvramodl_instance_reverse_fn)(const char *tr181_object,
                                                    const char *instance_path,
                                                    int *radio_idx, int *vif_idx);

/**
 * Instance resolver: pairs a forward and reverse resolver.
 *
 * The forward resolver maps (radio_idx, vif_idx) -> TR-181 instance path.
 * The reverse resolver maps TR-181 instance path -> (radio_idx, vif_idx).
 * A NULL pointer in the mapping table means no instance resolution (global object).
 */
typedef struct {
    nvramodl_instance_resolve_fn  resolve;
    nvramodl_instance_reverse_fn  reverse_resolve;
} NvramodlInstanceResolver;

/* Value mapping direction */
#define NVRAM_TO_TR181 0
#define TR181_TO_NVRAM 1

/**
 * Value map pair: one bidirectional mapping between TR-181 and NVRAM values.
 * Used by generated value mapper tables.
 */
typedef struct {
    const char *tr181_value;
    const char *nvram_value;
} NvramodlValueMapPair;

/**
 * Value mapper function pointer.
 *
 * Converts a value between NVRAM and TR-181 formats.
 * Generated from the value_mappers section of the JSON schema.
 *
 * @param mapping   The mapping entry (for context, e.g., logging)
 * @param src       Source value string
 * @param dst       Output buffer for the converted value
 * @param dst_size  Size of the output buffer
 * @param direction NVRAM_TO_TR181 or TR181_TO_NVRAM
 * @return NVXLATE_OK on success, error code otherwise
 */
typedef struct NvramodlMapping NvramodlMapping;
typedef NvxlateRet (*nvramodl_value_mapper_fn)(const char *src,
                                               char *dst, size_t dst_size,
                                               int direction);

/**
 * Shared table-driven value mapping lookup.
 *
 * Iterates a NULL-terminated NvramodlValueMapPair table to convert a value.
 * Used by generated value mapper functions as a common implementation.
 * If no match is found, the source value is passed through unchanged.
 *
 * @param table     NULL-terminated array of {tr181_value, nvram_value} pairs
 * @param src       Source value string
 * @param dst       Output buffer for the converted value
 * @param dst_size  Size of the output buffer
 * @param direction NVRAM_TO_TR181 or TR181_TO_NVRAM
 * @return NVXLATE_OK on success, error code otherwise
 */
NvxlateRet nvramodl_value_mapping_generic_lookup(const NvramodlValueMapPair *table,
                                                  const char *src, char *dst,
                                                  size_t dst_size, int direction);

/* Static mapping table entry (generated from JSON schema) */
struct NvramodlMapping {
    const char *nvram_short_name;   /* e.g., "ssid" (key for binary search) */
    const char *tr181_object;       /* e.g., "Device.WiFi.SSID.{i}" */
    const char *tr181_param;        /* e.g., "SSID" */
    const NvramodlInstanceResolver *instance_resolver; /* NULL for global objects */
    nvramodl_value_mapper_fn value_mapper; /* NULL means pass-through */
};

/**
 * Get NVRAM variable using normal mapping.
 *
 * Pipeline: name parse -> table lookup -> instance resolve -> UBUS read -> value map
 *
 * @param nvname  NVRAM variable name (e.g., "wl0_ssid")
 * @param value   Output buffer for the value
 * @param size    Size of the output buffer
 * @return NVXLATE_OK on success, NVXLATE_NOT_FOUND if not mapped
 */
NvxlateRet nvramodl_mapping_get(const char *nvname, char *value, size_t size);

/**
 * Set NVRAM variable using normal mapping.
 *
 * Pipeline: name parse -> table lookup -> value map -> instance resolve -> UBUS write
 *
 * @param nvname  NVRAM variable name
 * @param value   Value to set
 * @return NVXLATE_OK on success, NVXLATE_NOT_FOUND if not mapped
 */
NvxlateRet nvramodl_mapping_set(const char *nvname, const char *value);

/**
 * Check if NVRAM variable has a mapping.
 *
 * @param nvname  NVRAM variable name
 * @return true if mapped, false otherwise
 */
bool nvramodl_mapping_is_mapped(const char *nvname);

/**
 * Iterate over all mapped NVRAM variables.
 *
 * @param func  Callback function called for each variable
 * @param data  Context pointer passed to callback
 * @return NVXLATE_OK on success, error code on failure
 */
NvxlateRet nvramodl_mapping_foreach(nvxlate_foreach_func func, void *data);

#endif /* __NVRAMODL_MAPPING_H__ */
