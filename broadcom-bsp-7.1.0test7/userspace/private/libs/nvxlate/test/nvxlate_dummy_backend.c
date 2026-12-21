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

/**
 * @file nvxlate_dummy_backend.c
 * @brief Dummy backend implementation for nvxlate unit testing
 *
 * This backend uses JSON files for storage and provides:
 * - Simple mapped parameters (hardcoded mapping table)
 * - Simple special handlers (e.g., wl%d_ssid_computed)
 * - Unmapped storage
 * - Unset list
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <json-c/json.h>

#include <nvxlate/nvxlate_backend.h>
#include "nvxlate_dummy_backend.h"
#include "nvc.h"
#include "os_defs.h"

/*=============================================================================
 * Configuration
 *============================================================================*/

static char g_storage_path[256] = "/tmp/";

#define MAPPED_FILE   "nvxlate_dummy_mapped.json"
#define UNMAPPED_FILE "nvxlate_dummy_unmapped.json"
#define UNSET_FILE    "nvxlate_dummy_unset.json"

/*=============================================================================
 * Fake Mapping Table
 *
 * Simple 1:1 mappings for testing. No instance resolution needed.
 * Format: { nvram_name, storage_key }
 *============================================================================*/

typedef struct {
    const char *nvname;
    const char *storage_key;
} DummyMapping;

static const DummyMapping g_mapping_table[] = {
    /* Radio parameters */
    { "wl0_ssid",       "radio0.ssid" },
    { "wl0_channel",    "radio0.channel" },
    { "wl0_country",    "radio0.country" },
    { "wl0_txpower",    "radio0.txpower" },
    { "wl0_closed",     "radio0.hidden" },
    { "wl1_ssid",       "radio1.ssid" },
    { "wl1_channel",    "radio1.channel" },
    { "wl1_country",    "radio1.country" },
    /* VIF parameters */
    { "wl0.1_ssid",     "vif0_1.ssid" },
    { "wl0.1_closed",   "vif0_1.hidden" },
    /* Network parameters */
    { "lan_ipaddr",     "network.lan.ipaddr" },
    { "lan_netmask",    "network.lan.netmask" },
    { "wan_proto",      "network.wan.proto" },
    /* Sentinel */
    { NULL, NULL }
};

/*=============================================================================
 * Special Handler Table
 *
 * Special handlers for computed/derived values.
 * Format: { nvram_pattern, get_handler, set_handler }
 *============================================================================*/

/* Forward declarations */
static NvxlateRet special_get_ssid_upper(const char *nvname, char *value, size_t size);
static NvxlateRet special_set_ssid_upper(const char *nvname, const char *value);
static NvxlateRet special_foreach_ssid_upper(nvxlate_foreach_func func, void *data);
static NvxlateRet special_get_radio_info(const char *nvname, char *value, size_t size);
static NvxlateRet special_foreach_radio_info(nvxlate_foreach_func func, void *data);

typedef struct {
    const char *pattern;
    NvxlateRet (*get)(const char *nvname, char *value, size_t size);
    NvxlateRet (*set)(const char *nvname, const char *value);
    NvxlateRet (*foreach)(nvxlate_foreach_func func, void *data);
} DummySpecialHandler;

static const DummySpecialHandler g_special_handlers[] = {
    /* wl%d_ssid_upper - returns SSID in uppercase (computed) */
    { "wl%d_ssid_upper", special_get_ssid_upper, special_set_ssid_upper, special_foreach_ssid_upper },
    /* wl%d_radio_info - returns combined radio info (read-only) */
    { "wl%d_radio_info", special_get_radio_info, NULL, special_foreach_radio_info },
    /* Sentinel */
    { NULL, NULL, NULL, NULL }
};

/*=============================================================================
 * JSON File Helpers
 *============================================================================*/

static void get_file_path(const char *filename, char *path, size_t size)
{
    snprintf(path, size, "%s%s", g_storage_path, filename);
}

static json_object *load_json_file(const char *filename)
{
    char path[512];
    get_file_path(filename, path, sizeof(path));
    
    FILE *f = fopen(path, "r");
    if (!f) return NULL;
    
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    
    if (len <= 0) {
        fclose(f);
        return NULL;
    }
    
    char *buf = malloc(len + 1);
    if (!buf) {
        fclose(f);
        return NULL;
    }
    
    size_t read_len = fread(buf, 1, len, f);
    fclose(f);
    buf[read_len] = '\0';
    
    json_object *obj = json_tokener_parse(buf);
    free(buf);
    return obj;
}

static NvxlateRet save_json_file(const char *filename, json_object *obj)
{
    char path[512];
    get_file_path(filename, path, sizeof(path));
    
    FILE *f = fopen(path, "w");
    if (!f) return NVXLATE_GENERIC_ERROR;
    
    const char *str = json_object_to_json_string_ext(obj, JSON_C_TO_STRING_PRETTY);
    if (!str) {
        fclose(f);
        return NVXLATE_GENERIC_ERROR;
    }
    fprintf(f, "%s\n", str);
    fclose(f);
    return NVXLATE_OK;
}

static json_object *get_or_create_json_object(const char *filename)
{
    json_object *obj = load_json_file(filename);
    if (!obj) {
        obj = json_object_new_object();
    }
    return obj;
}

/*=============================================================================
 * Mapping Helpers
 *============================================================================*/

static const DummyMapping *find_mapping(const char *nvname)
{
    for (int i = 0; g_mapping_table[i].nvname != NULL; i++) {
        if (strcmp(g_mapping_table[i].nvname, nvname) == 0) {
            return &g_mapping_table[i];
        }
    }
    return NULL;
}

/*=============================================================================
 * Special Handler Helpers
 *============================================================================*/

static int match_pattern(const char *pattern, const char *nvname, int *index)
{
    /* Simple pattern matching for wl%d_xxx format */
    int idx;
    char suffix[64];
    
    /* Extract pattern prefix and suffix */
    const char *pct = strchr(pattern, '%');
    if (!pct) return 0;
    
    size_t prefix_len = pct - pattern;
    const char *suffix_pattern = pct + 2; /* Skip %d */
    
    /* Check prefix matches */
    if (strncmp(pattern, nvname, prefix_len) != 0) return 0;
    
    /* Try to parse index */
    if (sscanf(nvname + prefix_len, "%d%63s", &idx, suffix) != 2) return 0;
    
    /* Check suffix matches */
    if (strcmp(suffix, suffix_pattern) != 0) return 0;
    
    if (index) *index = idx;
    return 1;
}

static const DummySpecialHandler *find_special_handler(const char *nvname, int *index)
{
    for (int i = 0; g_special_handlers[i].pattern != NULL; i++) {
        if (match_pattern(g_special_handlers[i].pattern, nvname, index)) {
            return &g_special_handlers[i];
        }
    }
    return NULL;
}

/*=============================================================================
 * Special Handler Implementations
 *============================================================================*/

/* wl%d_ssid_upper - returns SSID in uppercase */
static NvxlateRet special_get_ssid_upper(const char *nvname, char *value, size_t size)
{
    int idx = 0;
    if (!match_pattern("wl%d_ssid_upper", nvname, &idx)) {
        return NVXLATE_NOT_FOUND;
    }
    
    /* Get the base SSID from mapped storage */
    char ssid_nvname[64];
    snprintf(ssid_nvname, sizeof(ssid_nvname), "wl%d_ssid", idx);
    
    const DummyMapping *mapping = find_mapping(ssid_nvname);
    if (!mapping) return NVXLATE_NOT_FOUND;
    
    json_object *obj = load_json_file(MAPPED_FILE);
    if (!obj) return NVXLATE_NOT_FOUND;
    
    json_object *val_obj;
    if (!json_object_object_get_ex(obj, mapping->storage_key, &val_obj)) {
        json_object_put(obj);
        return NVXLATE_NOT_FOUND;
    }
    
    const char *ssid = json_object_get_string(val_obj);
    if (!ssid) {
        json_object_put(obj);
        return NVXLATE_NOT_FOUND;
    }
    
    /* Convert to uppercase */
    size_t i;
    for (i = 0; ssid[i] && i < size - 1; i++) {
        value[i] = (ssid[i] >= 'a' && ssid[i] <= 'z') ? ssid[i] - 32 : ssid[i];
    }
    value[i] = '\0';
    
    json_object_put(obj);
    return NVXLATE_OK;
}

static NvxlateRet special_set_ssid_upper(const char *nvname, const char *value)
{
    /* This is a computed value, setting it sets the base SSID in lowercase */
    int idx = 0;
    if (!match_pattern("wl%d_ssid_upper", nvname, &idx)) {
        return NVXLATE_NOT_FOUND;
    }
    
    char ssid_nvname[64];
    snprintf(ssid_nvname, sizeof(ssid_nvname), "wl%d_ssid", idx);
    
    const DummyMapping *mapping = find_mapping(ssid_nvname);
    if (!mapping) return NVXLATE_NOT_FOUND;
    
    /* Convert to lowercase and store */
    char lower[256];
    size_t i;
    for (i = 0; value[i] && i < sizeof(lower) - 1; i++) {
        lower[i] = (value[i] >= 'A' && value[i] <= 'Z') ? value[i] + 32 : value[i];
    }
    lower[i] = '\0';
    
    json_object *obj = get_or_create_json_object(MAPPED_FILE);
    json_object_object_add(obj, mapping->storage_key, json_object_new_string(lower));
    save_json_file(MAPPED_FILE, obj);
    json_object_put(obj);
    
    return NVXLATE_OK;
}

static NvxlateRet special_foreach_ssid_upper(nvxlate_foreach_func func, void *data)
{
    json_object *obj = load_json_file(MAPPED_FILE);
    if (!obj) {
        return NVXLATE_OK;
    }
    
    /* Iterate through all radio indices and check for wl%d_ssid */
    for (int idx = 0; idx < 16; idx++) {  /* Reasonable upper limit for radio indices */
        char ssid_nvname[64];
        char upper_nvname[64];
        char key[64];
        
        snprintf(ssid_nvname, sizeof(ssid_nvname), "wl%d_ssid", idx);
        snprintf(upper_nvname, sizeof(upper_nvname), "wl%d_ssid_upper", idx);
        
        const DummyMapping *mapping = find_mapping(ssid_nvname);
        if (!mapping) continue;
        
        snprintf(key, sizeof(key), "%s", mapping->storage_key);
        
        json_object *val_obj;
        if (json_object_object_get_ex(obj, key, &val_obj)) {
            const char *ssid = json_object_get_string(val_obj);
            if (ssid) {
                /* Convert to uppercase */
                char upper[256];
                size_t i;
                for (i = 0; ssid[i] && i < sizeof(upper) - 1; i++) {
                    upper[i] = (ssid[i] >= 'a' && ssid[i] <= 'z') ? ssid[i] - 32 : ssid[i];
                }
                upper[i] = '\0';
                
                /* Call the callback with the upper case nvram name and value */
                if (func(upper_nvname, upper, data) != NVXLATE_OK) {
                    break;
                }
            }
        }
    }
    
    json_object_put(obj);
    return NVXLATE_NOT_FOUND;
}

/* wl%d_radio_info - returns combined radio info (read-only) */
static NvxlateRet special_get_radio_info(const char *nvname, char *value, size_t size)
{
    int idx = 0;
    if (!match_pattern("wl%d_radio_info", nvname, &idx)) {
        return NVXLATE_NOT_FOUND;
    }
    
    json_object *obj = load_json_file(MAPPED_FILE);
    if (!obj) {
        snprintf(value, size, "radio%d:unknown", idx);
        return NVXLATE_OK;
    }
    
    char key[64];
    const char *ssid = "unknown";
    const char *channel = "auto";
    
    snprintf(key, sizeof(key), "radio%d.ssid", idx);
    json_object *val_obj;
    if (json_object_object_get_ex(obj, key, &val_obj)) {
        ssid = json_object_get_string(val_obj);
    }
    
    snprintf(key, sizeof(key), "radio%d.channel", idx);
    if (json_object_object_get_ex(obj, key, &val_obj)) {
        channel = json_object_get_string(val_obj);
    }
    
    snprintf(value, size, "radio%d:ssid=%s,channel=%s", idx, ssid ? ssid : "unknown", channel ? channel : "auto");
    json_object_put(obj);
    return NVXLATE_OK;
}

static NvxlateRet special_foreach_radio_info(nvxlate_foreach_func func, void *data)
{
    /* Iterate through all radio indices and check for wl%d_radio_info */
    for (int idx = 0; idx < 16; idx++) {  /* Reasonable upper limit for radio indices */
        char radio_nvname[64];
        char value[256];
        
        snprintf(radio_nvname, sizeof(radio_nvname), "wl%d_radio_info", idx);
        NvxlateRet ret = special_get_radio_info(radio_nvname, value, sizeof(value));
        if (ret != NVXLATE_OK) {
            return ret;
        }
        func(radio_nvname, value, data);
    }
    
    return NVXLATE_OK;
}

/*=============================================================================
 * Backend Operations: Initialization
 *============================================================================*/

static NvxlateRet dummy_init(void)
{
    /* Nothing to initialize */
    return NVXLATE_OK;
}

static void dummy_cleanup(void)
{
    /* Nothing to cleanup */
}

/*=============================================================================
 * Backend Operations: Special Handlers
 *============================================================================*/

static NvxlateRet dummy_special_get(const char *nvname, char *value, size_t size)
{
    int idx;
    const DummySpecialHandler *handler = find_special_handler(nvname, &idx);
    if (!handler || !handler->get) {
        return NVXLATE_NOT_FOUND;
    }
    return handler->get(nvname, value, size);
}

static NvxlateRet dummy_special_set(const char *nvname, const char *value)
{
    int idx;
    const DummySpecialHandler *handler = find_special_handler(nvname, &idx);
    if (!handler || !handler->set) {
        return NVXLATE_NOT_FOUND;
    }
    return handler->set(nvname, value);
}

static NvxlateRet dummy_special_unset(const char *nvname)
{
    /* Special handlers don't support unset in this dummy backend */
    return NVXLATE_NOT_FOUND;
}

static NvxlateRet dummy_special_foreach(nvxlate_foreach_func func, void *data)
{
    /* Iterate through all special handlers and call the foreach function */
    for (int i = 0; g_special_handlers[i].pattern != NULL; i++) {
        const DummySpecialHandler *handler = &g_special_handlers[i];
        if (handler->foreach) {
            NvxlateRet ret = handler->foreach(func, data);
            if (ret != NVXLATE_OK && ret != NVXLATE_NOT_FOUND) {
                return ret;
            }
        }
    }
    return NVXLATE_OK;
}

/*=============================================================================
 * Backend Operations: Mapped Parameters
 *============================================================================*/

static NvxlateRet dummy_mapped_get(const char *nvname, char *value, size_t size)
{
    const DummyMapping *mapping = find_mapping(nvname);
    if (!mapping) return NVXLATE_NOT_FOUND;
    
    json_object *obj = load_json_file(MAPPED_FILE);
    if (!obj) return NVXLATE_NOT_FOUND;
    
    json_object *val_obj;
    if (!json_object_object_get_ex(obj, mapping->storage_key, &val_obj)) {
        json_object_put(obj);
        return NVXLATE_NOT_FOUND;
    }
    
    const char *str = json_object_get_string(val_obj);
    if (!str) {
        json_object_put(obj);
        return NVXLATE_NOT_FOUND;
    }
    
    snprintf(value, size, "%s", str);
    json_object_put(obj);
    return NVXLATE_OK;
}

static NvxlateRet dummy_mapped_set(const char *nvname, const char *value)
{
    const DummyMapping *mapping = find_mapping(nvname);
    if (!mapping) return NVXLATE_NOT_FOUND;
    
    json_object *obj = get_or_create_json_object(MAPPED_FILE);
    json_object_object_add(obj, mapping->storage_key, json_object_new_string(value));
    save_json_file(MAPPED_FILE, obj);
    json_object_put(obj);
    return NVXLATE_OK;
}

static NvxlateRet dummy_mapped_unset(const char *nvname)
{
    const DummyMapping *mapping = find_mapping(nvname);
    if (!mapping) return NVXLATE_NOT_FOUND;
    
    json_object *obj = load_json_file(MAPPED_FILE);
    if (!obj) return NVXLATE_OK;
    
    json_object_object_del(obj, mapping->storage_key);
    save_json_file(MAPPED_FILE, obj);
    json_object_put(obj);
    return NVXLATE_OK;
}

static bool dummy_mapped_is_mapped(const char *nvname)
{
    return find_mapping(nvname) != NULL;
}

static NvxlateRet dummy_mapped_foreach(nvxlate_foreach_func func, void *data)
{
    json_object *obj = load_json_file(MAPPED_FILE);
    if (!obj) return NVXLATE_OK;
    
    /* Iterate through mapping table and get values */
    for (int i = 0; g_mapping_table[i].nvname != NULL; i++) {
        json_object *val_obj;
        if (json_object_object_get_ex(obj, g_mapping_table[i].storage_key, &val_obj)) {
            const char *str_val = json_object_get_string(val_obj);
            if (func(g_mapping_table[i].nvname, str_val, data) != 0) break;
        }
    }
    
    json_object_put(obj);
    return NVXLATE_OK;
}

/*=============================================================================
 * Backend Operations: Unmapped Storage
 *============================================================================*/

static NvxlateRet dummy_unmapped_load(json_object **list)
{
    json_object *obj = load_json_file(UNMAPPED_FILE);
    *list = obj ? obj : json_object_new_object();
    return NVXLATE_OK;
}

static NvxlateRet dummy_unmapped_save(json_object *list)
{
    return save_json_file(UNMAPPED_FILE, list);
}

static NvxlateRet dummy_unmapped_get(json_object *list, const char *nvname,
                                     char *value, size_t size)
{
    json_object *val_obj;

    if (!list || !json_object_object_get_ex(list, nvname, &val_obj)) {
        return NVXLATE_NOT_FOUND;
    }

    const char *str = json_object_get_string(val_obj);
    if (!str) {
        return NVXLATE_NOT_FOUND;
    }

    snprintf(value, size, "%s", str);
    return NVXLATE_OK;
}

static NvxlateRet dummy_unmapped_set(json_object *list, const char *nvname, const char *value)
{
    if (!list) return NVXLATE_GENERIC_ERROR;

    json_object_object_add(list, nvname, json_object_new_string(value));
    return NVXLATE_OK;
}

static NvxlateRet dummy_unmapped_unset(json_object *list, const char *nvname)
{
    if (!list) return NVXLATE_OK;

    json_object_object_del(list, nvname);
    return NVXLATE_OK;
}

static NvxlateRet dummy_unmapped_foreach(nvxlate_foreach_func func, void *data)
{
    json_object *obj = load_json_file(UNMAPPED_FILE);
    if (!obj) return NVXLATE_OK;
    
    json_object_object_foreach(obj, key, val) {
        const char *str_val = json_object_get_string(val);
        if (func(key, str_val, data) != 0) break;
    }
    
    json_object_put(obj);
    return NVXLATE_OK;
}

/*=============================================================================
 * Backend Operations: Unset List
 *============================================================================*/

/*
 * Unset list format: JSON object, keys are unset nvram names, values are
 * always null -- {"nvname1": null, "nvname2": null}. Matches the real
 * nvramodl/nvramuci backends (both use nvc_list_* on this same shape).
 */

static NvxlateRet dummy_unset_load(json_object **list)
{
    json_object *obj = load_json_file(UNSET_FILE);
    if (!obj || !json_object_is_type(obj, json_type_object)) {
        if (obj) json_object_put(obj);
        obj = json_object_new_object();
    }
    *list = obj;
    return NVXLATE_OK;
}

static NvxlateRet dummy_unset_save(json_object *list)
{
    return save_json_file(UNSET_FILE, list);
}

static NvxlateRet dummy_unset_get(json_object *list, const char *nvname)
{
    UBOOL8 exist = FALSE;
    char *val;

    if (!list) return NVXLATE_NOT_FOUND;

    val = nvc_list_get_from_jlist(list, nvname, &exist);
    if (val) free(val);

    return exist ? NVXLATE_OK : NVXLATE_NOT_FOUND;
}

static NvxlateRet dummy_unset_add(json_object *list, const char *nvname)
{
    if (!list) return NVXLATE_GENERIC_ERROR;

    nvc_list_update_from_jlist(list, nvname, NULL);
    return NVXLATE_OK;
}

static NvxlateRet dummy_unset_del(json_object *list, const char *nvname)
{
    if (!list) return NVXLATE_OK;

    nvc_list_delete_from_jlist(list, nvname);
    return NVXLATE_OK;
}

/*=============================================================================
 * Backend Operations: Commit and Reload
 *============================================================================*/

static NvxlateRet dummy_commit(void)
{
    /* All writes are immediate in this dummy backend */
    return NVXLATE_OK;
}

static NvxlateRet dummy_reload_if_needed(void)
{
    /* No caching in this dummy backend */
    return NVXLATE_OK;
}

/*=============================================================================
 * Backend Operations Structure
 *============================================================================*/

static const NvxlateBackendOps dummy_backend_ops = {
    /* Initialization */
    .init = dummy_init,
    .cleanup = dummy_cleanup,

    /* Special handlers */
    .special_get = dummy_special_get,
    .special_set = dummy_special_set,
    .special_unset = dummy_special_unset,
    .special_foreach = dummy_special_foreach,

    /* Mapped parameters */
    .mapped_get = dummy_mapped_get,
    .mapped_set = dummy_mapped_set,
    .mapped_unset = dummy_mapped_unset,
    .mapped_is_mapped = dummy_mapped_is_mapped,
    .mapped_foreach = dummy_mapped_foreach,

    /* Unmapped storage */
    .unmapped_load = dummy_unmapped_load,
    .unmapped_save = dummy_unmapped_save,
    .unmapped_get = dummy_unmapped_get,
    .unmapped_set = dummy_unmapped_set,
    .unmapped_unset = dummy_unmapped_unset,
    .unmapped_foreach = dummy_unmapped_foreach,

    /* Unset list */
    .unset_load = dummy_unset_load,
    .unset_save = dummy_unset_save,
    .unset_get = dummy_unset_get,
    .unset_add = dummy_unset_add,
    .unset_del = dummy_unset_del,

    /* Backend-specific */
    .commit = dummy_commit,
    .reload_if_needed = dummy_reload_if_needed,
};

/*=============================================================================
 * Public API
 *============================================================================*/

void nvxlate_dummy_register_backend(void)
{
    nvxlate_register_backend(&dummy_backend_ops);
}

void nvxlate_dummy_set_storage_path(const char *path)
{
    if (path) {
        snprintf(g_storage_path, sizeof(g_storage_path), "%s", path);
    }
}

void nvxlate_dummy_clear_storage(void)
{
    char path[512];
    
    get_file_path(MAPPED_FILE, path, sizeof(path));
    unlink(path);
    
    get_file_path(UNMAPPED_FILE, path, sizeof(path));
    unlink(path);
    
    get_file_path(UNSET_FILE, path, sizeof(path));
    unlink(path);
}
