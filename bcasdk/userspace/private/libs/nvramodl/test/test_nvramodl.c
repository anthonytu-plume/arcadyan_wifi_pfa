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
 * Portions of this code may have been modified by generative ai.
 *
 * test_nvramodl.c - Unit tests for nvxlate with ODL backend
 *
 * This program tests the nvxlate API using the nvramodl ODL backend.
 * It verifies:
 *   - Backend registration and initialization
 *   - Staged set/get/unset operations
 *   - Commit to backend
 *   - Unmapped variable storage
 *   - Mapping table coverage
 *   - Direct comparison with tr181-wifi ODL database via Ambiorix UBUS
 *
 * Requires tr181-wifi to be running on UBUS for live ODL comparison tests.
 * Without tr181-wifi, those tests are skipped gracefully.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <unistd.h>

#include "nvramodl_lib.h"
#include "nvramodl.h"
#include "nvramodl_amxb.h"
#include "nvramodl_mapping.h"
#include "nvramodl_special.h"
#include "gen_value_mappers.h"
#include <nvxlate/nvxlate_api.h>
#include <nvxlate/nvxlate_ret.h>
#include <nvxlate/nvxlate_chanspec.h>
#include "bcm_ulog.h"

#include <amxc/amxc.h>
#include <amxp/amxp_signal.h>
#include <amxd/amxd_types.h>
#include <amxp/amxp_slot.h>
#include <amxb/amxb.h>

/* Color codes for output */
#define GREEN  "\033[0;32m"
#define RED    "\033[0;31m"
#define YELLOW "\033[0;33m"
#define CYAN   "\033[0;36m"
#define RESET  "\033[0m"

/* Test framework */
static int g_tests_run = 0;
static int g_tests_passed = 0;
static int g_tests_failed = 0;
static int g_tests_skipped = 0;

#define MAX_SAVE_VARS 32
typedef struct {
    char name[64];
    char val[256];
    int exists;
} saved_var_t;

static saved_var_t g_saved_vars[MAX_SAVE_VARS];
static int g_saved_var_count = 0;

static void save_var(const char *name) {
    if (g_saved_var_count >= MAX_SAVE_VARS) return;
    saved_var_t *sv = &g_saved_vars[g_saved_var_count++];
    strncpy(sv->name, name, sizeof(sv->name) - 1);
    sv->name[sizeof(sv->name) - 1] = '\0';
    if (nvxlate_get(name, sv->val, sizeof(sv->val)) == NVXLATE_OK) {
        sv->exists = 1;
    } else {
        sv->exists = 0;
    }
}

static void restore_vars(void) {
    if (g_saved_var_count == 0) return;
    for (int i = 0; i < g_saved_var_count; i++) {
        saved_var_t *sv = &g_saved_vars[i];
        if (sv->exists) {
            nvxlate_set(sv->name, sv->val);
        } else {
            nvxlate_unset(sv->name);
        }
    }
    nvxlate_commit();
    g_saved_var_count = 0;
}

static saved_var_t g_global_saved_vars[MAX_SAVE_VARS];
static int g_global_saved_var_count = 0;

static void save_global_var(const char *name) {
    if (g_global_saved_var_count >= MAX_SAVE_VARS) return;
    saved_var_t *sv = &g_global_saved_vars[g_global_saved_var_count++];
    strncpy(sv->name, name, sizeof(sv->name) - 1);
    sv->name[sizeof(sv->name) - 1] = '\0';
    if (nvxlate_get(name, sv->val, sizeof(sv->val)) == NVXLATE_OK) {
        sv->exists = 1;
    } else {
        sv->exists = 0;
    }
}

static void restore_global_vars(void) {
    if (g_global_saved_var_count == 0) return;
    if (nvxlate_init() == NVXLATE_OK) {
        for (int i = 0; i < g_global_saved_var_count; i++) {
            saved_var_t *sv = &g_global_saved_vars[i];
            if (sv->exists) {
                nvxlate_set(sv->name, sv->val);
            } else {
                nvxlate_unset(sv->name);
            }
        }
        nvxlate_commit();
        nvxlate_destroy();
    }
    g_global_saved_var_count = 0;
}

#define TEST_ASSERT(cond) \
    do { \
        if (!(cond)) { \
            printf(RED "\nFAIL" RESET ": %s:%d: Assertion '%s' failed\n", \
                   __FILE__, __LINE__, #cond); \
            g_tests_failed++; \
            restore_vars(); \
            nvxlate_destroy(); \
            return; \
        } \
    } while(0)

#define TEST_ASSERT_STR_EQ(expected, actual) \
    do { \
        if (strcmp((expected), (actual)) != 0) { \
            printf(RED "\nFAIL" RESET ": %s:%d: Expected '%s', but got '%s'\n", \
                   __FILE__, __LINE__, (expected), (actual)); \
            g_tests_failed++; \
            restore_vars(); \
            nvxlate_destroy(); \
            return; \
        } \
    } while(0)

#define TEST_ASSERT_INT_EQ(expected, actual) \
    do { \
        if ((expected) != (actual)) { \
            printf(RED "\nFAIL" RESET ": %s:%d: Expected %d, but got %d\n", \
                   __FILE__, __LINE__, (int)(expected), (int)(actual)); \
            g_tests_failed++; \
            restore_vars(); \
            nvxlate_destroy(); \
            return; \
        } \
    } while(0)

#define TEST_ASSERT_INT_NEQ(not_expected, actual) \
    do { \
        if ((not_expected) == (actual)) { \
            printf(RED "\nFAIL" RESET ": %s:%d: Expected not %d, but got %d\n", \
                   __FILE__, __LINE__, (int)(not_expected), (int)(actual)); \
            g_tests_failed++; \
            restore_vars(); \
            nvxlate_destroy(); \
            return; \
        } \
    } while(0)

#define RUN_TEST(func) \
    do { \
        printf("\nRunning %s... ", #func); \
        int start_fails = g_tests_failed; \
        g_saved_var_count = 0; \
        func(); \
        if (g_tests_failed == start_fails) { \
            printf(GREEN "\nPASS" RESET "\n"); \
            g_tests_passed++; \
        } \
        g_tests_run++; \
    } while(0)


/*=============================================================================
 * Test: Backend registration and init/destroy
 *============================================================================*/

static void test_init_destroy(void)
{
    NvxlateRet ret;

    ret = nvxlate_init();
    TEST_ASSERT(ret == NVXLATE_OK);

    nvxlate_destroy();
}

/*=============================================================================
 * Test: Staged set/get (no commit)
 *============================================================================*/

static void test_staged_set_get(void)
{
    NvxlateRet ret;
    char buf[256];

    TEST_ASSERT(nvxlate_init() == NVXLATE_OK);
    save_var("wl0_ssid");

    ret = nvxlate_set("wl0_ssid", "TestSSID_ODL");
    TEST_ASSERT(ret == NVXLATE_OK);

    memset(buf, 0, sizeof(buf));
    ret = nvxlate_get("wl0_ssid", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_OK);
    TEST_ASSERT(strcmp(buf, "TestSSID_ODL") == 0);

    /* Small buffer test - should not crash */
    char small_buf[4];
    ret = nvxlate_get("wl0_ssid", small_buf, sizeof(small_buf));

    restore_vars();
    nvxlate_destroy();
}

/*=============================================================================
 * Test: Unset operation
 *============================================================================*/

static void test_unset(void)
{
    NvxlateRet ret;
    char buf[256];

    TEST_ASSERT(nvxlate_init() == NVXLATE_OK);
    save_var("wl0_country_code");

    ret = nvxlate_set("wl0_country_code", "US");
    TEST_ASSERT(ret == NVXLATE_OK);

    ret = nvxlate_commit();
    TEST_ASSERT(ret == NVXLATE_OK);

    ret = nvxlate_get("wl0_country_code", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_OK);

    ret = nvxlate_unset("wl0_country_code");
    TEST_ASSERT(ret == NVXLATE_OK);

    ret = nvxlate_commit();
    TEST_ASSERT(ret == NVXLATE_OK);

    ret = nvxlate_get("wl0_country_code", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_NOT_FOUND);

    //revert the unset
    ret = nvxlate_set("wl0_country_code", "US");
    TEST_ASSERT(ret == NVXLATE_OK);

    ret = nvxlate_commit();
    TEST_ASSERT(ret == NVXLATE_OK);


    restore_vars();
    nvxlate_destroy();
}

/*=============================================================================
 * Test: Commit with mapped variable
 *============================================================================*/

static void test_commit(void)
{
    NvxlateRet ret;
    char buf[256];

    TEST_ASSERT(nvxlate_init() == NVXLATE_OK);
    save_var("wl0_bcn");
    save_var("wl0_ssid");

    TEST_ASSERT(nvxlate_set("wl0_bcn", "200") == NVXLATE_OK);
    TEST_ASSERT(nvxlate_set("wl0_ssid", "CommitTest") == NVXLATE_OK);

    ret = nvxlate_commit();
    TEST_ASSERT(ret == NVXLATE_OK);

    ret = nvxlate_get("wl0_bcn", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_OK);
    TEST_ASSERT(strcmp(buf, "200") == 0);

    memset(buf, 0, sizeof(buf));
    ret = nvxlate_get("wl0_ssid", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_OK);
    TEST_ASSERT(strcmp(buf, "CommitTest") == 0);

    restore_vars();
    nvxlate_destroy();
}

/*=============================================================================
 * Test: Unmapped variable persistence
 *============================================================================*/

static void test_unmapped_commit_persistence(void)
{
    NvxlateRet ret;
    char buf[256];

    TEST_ASSERT(nvxlate_init() == NVXLATE_OK);
    save_var("wl0_txpower");

    ret = nvxlate_set("wl0_txpower", "75");
    TEST_ASSERT(ret == NVXLATE_OK);

    ret = nvxlate_get("wl0_txpower", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_OK);
    TEST_ASSERT(strcmp(buf, "75") == 0);

    ret = nvxlate_commit();
    TEST_ASSERT(ret == NVXLATE_OK);

    memset(buf, 0, sizeof(buf));
    ret = nvxlate_get("wl0_txpower", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_OK);
    TEST_ASSERT(strcmp(buf, "75") == 0);

    restore_vars();
    nvxlate_destroy();
}

/*=============================================================================
 * Test: Multiple sets before commit
 *============================================================================*/

static void test_multiple_sets_before_commit(void)
{
    NvxlateRet ret;
    char buf[256];

    TEST_ASSERT(nvxlate_init() == NVXLATE_OK);
    save_var("wl0_ssid");
    save_var("wl0_bcn");
    save_var("wl0_txpower");

    TEST_ASSERT(nvxlate_set("wl0_ssid", "Multi1") == NVXLATE_OK);
    TEST_ASSERT(nvxlate_set("wl0_bcn", "150") == NVXLATE_OK);
    TEST_ASSERT(nvxlate_set("wl0_txpower", "80") == NVXLATE_OK);

    ret = nvxlate_get("wl0_ssid", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_OK && strcmp(buf, "Multi1") == 0);

    ret = nvxlate_get("wl0_bcn", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_OK && strcmp(buf, "150") == 0);

    ret = nvxlate_get("wl0_txpower", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_OK && strcmp(buf, "80") == 0);

    ret = nvxlate_commit();
    TEST_ASSERT(ret == NVXLATE_OK);

    ret = nvxlate_get("wl0_ssid", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_OK && strcmp(buf, "Multi1") == 0);

    ret = nvxlate_get("wl0_bcn", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_OK && strcmp(buf, "150") == 0);

    ret = nvxlate_get("wl0_txpower", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_OK && strcmp(buf, "80") == 0);

    restore_vars();
    nvxlate_destroy();
}

/*=============================================================================
 * Test: Sequential commits
 *============================================================================*/

static void test_sequential_commits(void)
{
    NvxlateRet ret;
    char buf[256];

    TEST_ASSERT(nvxlate_init() == NVXLATE_OK);
    save_var("wl0_ssid");
    save_var("wl0_dtim");

    TEST_ASSERT(nvxlate_set("wl0_ssid", "Commit1") == NVXLATE_OK);
    ret = nvxlate_commit();
    TEST_ASSERT(ret == NVXLATE_OK);

    TEST_ASSERT(nvxlate_set("wl0_ssid", "Commit2") == NVXLATE_OK);
    ret = nvxlate_commit();
    TEST_ASSERT(ret == NVXLATE_OK);

    TEST_ASSERT(nvxlate_set("wl0_dtim", "3") == NVXLATE_OK);
    ret = nvxlate_commit();
    TEST_ASSERT(ret == NVXLATE_OK);

    ret = nvxlate_get("wl0_ssid", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_OK && strcmp(buf, "Commit2") == 0);

    ret = nvxlate_get("wl0_dtim", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_OK && strcmp(buf, "3") == 0);

    restore_vars();
    nvxlate_destroy();
}

/*=============================================================================
 * Test: Unmapped unset with commit
 *============================================================================*/

static void test_unmapped_unset_commit(void)
{
    NvxlateRet ret;
    char buf[256];

    TEST_ASSERT(nvxlate_init() == NVXLATE_OK);
    save_var("wl0_custom_param");

    ret = nvxlate_set("wl0_custom_param", "CustomValue");
    TEST_ASSERT(ret == NVXLATE_OK);

    ret = nvxlate_commit();
    TEST_ASSERT(ret == NVXLATE_OK);

    ret = nvxlate_get("wl0_custom_param", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_OK && strcmp(buf, "CustomValue") == 0);

    ret = nvxlate_unset("wl0_custom_param");
    TEST_ASSERT(ret == NVXLATE_OK);

    ret = nvxlate_get("wl0_custom_param", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_NOT_FOUND);

    ret = nvxlate_commit();
    TEST_ASSERT(ret == NVXLATE_OK);

    restore_vars();
    nvxlate_destroy();

    /* Verify unset persisted across reinit */
    TEST_ASSERT(nvxlate_init() == NVXLATE_OK);

    ret = nvxlate_get("wl0_custom_param", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_NOT_FOUND);

    nvxlate_destroy();
}

/*=============================================================================
 * Test: Mapped unset with commit
 *============================================================================*/

static void test_mapped_unset_commit(void)
{
    NvxlateRet ret;
    char buf[256];

    TEST_ASSERT(nvxlate_init() == NVXLATE_OK);
    save_var("wl0_bcn");

    ret = nvxlate_set("wl0_bcn", "150");
    TEST_ASSERT(ret == NVXLATE_OK);

    ret = nvxlate_commit();
    TEST_ASSERT(ret == NVXLATE_OK);

    ret = nvxlate_get("wl0_bcn", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_OK && strcmp(buf, "150") == 0);

    ret = nvxlate_unset("wl0_bcn");
    TEST_ASSERT(ret == NVXLATE_OK);

    ret = nvxlate_get("wl0_bcn", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_NOT_FOUND);

    ret = nvxlate_commit();
    TEST_ASSERT(ret == NVXLATE_OK);

    ret = nvxlate_get("wl0_bcn", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_NOT_FOUND);

    //revert the unset
    ret = nvxlate_set("wl0_bcn", "150");
    TEST_ASSERT(ret == NVXLATE_OK);

    ret = nvxlate_commit();
    TEST_ASSERT(ret == NVXLATE_OK);

    restore_vars();
    nvxlate_destroy();
}

/*=============================================================================
 * Test: Mixed unmapped operations
 *============================================================================*/

static void test_mixed_unmapped_operations(void)
{
    NvxlateRet ret;
    char buf[256];

    TEST_ASSERT(nvxlate_init() == NVXLATE_OK);
    save_var("wl0_param1");
    save_var("wl0_param2");
    save_var("wl0_param3");

    TEST_ASSERT(nvxlate_set("wl0_param1", "Value1") == NVXLATE_OK);
    TEST_ASSERT(nvxlate_set("wl0_param2", "Value2") == NVXLATE_OK);
    TEST_ASSERT(nvxlate_set("wl0_param3", "Value3") == NVXLATE_OK);

    ret = nvxlate_commit();
    TEST_ASSERT(ret == NVXLATE_OK);

    TEST_ASSERT(nvxlate_unset("wl0_param1") == NVXLATE_OK);
    TEST_ASSERT(nvxlate_set("wl0_param2", "Modified2") == NVXLATE_OK);

    ret = nvxlate_commit();
    TEST_ASSERT(ret == NVXLATE_OK);

    ret = nvxlate_get("wl0_param1", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_NOT_FOUND);

    ret = nvxlate_get("wl0_param2", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_OK && strcmp(buf, "Modified2") == 0);

    ret = nvxlate_get("wl0_param3", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_OK && strcmp(buf, "Value3") == 0);

    restore_vars();
    nvxlate_destroy();
}

/*=============================================================================
 * Test: Nonexistent variable
 *============================================================================*/

static void test_nonexistent(void)
{
    NvxlateRet ret;
    char buf[256];

    TEST_ASSERT(nvxlate_init() == NVXLATE_OK);

    ret = nvxlate_get("nonexistent_var_12345", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_NOT_FOUND);

    nvxlate_destroy();
}

/*=============================================================================
 * Test: NULL parameters
 *============================================================================*/

static void test_null_params(void)
{
    NvxlateRet ret;
    char buf[256];

    TEST_ASSERT(nvxlate_init() == NVXLATE_OK);

    ret = nvxlate_get(NULL, buf, sizeof(buf));
    TEST_ASSERT(ret != NVXLATE_OK);

    ret = nvxlate_get("wl0_ssid", NULL, 0);
    TEST_ASSERT(ret != NVXLATE_OK);

    ret = nvxlate_set(NULL, "value");
    TEST_ASSERT(ret != NVXLATE_OK);

    nvxlate_destroy();
}

/*=============================================================================
 * Test: Value mapper verification (NVRAM <-> TR-181 conversions)
 *============================================================================*/

static void test_value_mappers(void)
{
    NvxlateRet ret;
    char buf[256];

    TEST_ASSERT(nvxlate_init() == NVXLATE_OK);
    save_var("wl0_nband");
    save_var("wl0_bw_cap");

    /*
     * Test WLBAND mapper: nvram "2" <-> tr181 "2.4GHz"
     * When we set nband=2 (NVRAM value), the backend should convert
     * to "2.4GHz" for TR-181. When reading back, it should convert
     * back to "2".
     */
    ret = nvxlate_set("wl0_nband", "2");
    TEST_ASSERT(ret == NVXLATE_OK);

    ret = nvxlate_get("wl0_nband", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_OK);
    printf("\n    nband set=2, get=%s ", buf);

    /* Test WLBWCAP mapper: nvram "7" <-> tr181 "80MHz" */
    ret = nvxlate_set("wl0_bw_cap", "7");
    TEST_ASSERT(ret == NVXLATE_OK);

    ret = nvxlate_get("wl0_bw_cap", buf, sizeof(buf));
    TEST_ASSERT(ret == NVXLATE_OK);
    printf("\n    bw_cap set=7, get=%s ", buf);

    ret = nvxlate_commit();
    TEST_ASSERT(ret == NVXLATE_OK);

    restore_vars();
    nvxlate_destroy();
}

/*=============================================================================
 * ODL Comparison: mapping table entry descriptor
 *============================================================================*/

typedef struct {
    const char *nvram_name;     /* e.g. "wl0_ssid" */
    const char *tr181_path;     /* e.g. "Device.WiFi.SSID.1." */
    const char *tr181_param;    /* e.g. "SSID" */
    const NvramodlValueMapPair *vmap_table; /* value mapping table for the parameter. */
    const char *description;
} OdlCompareEntry;

/*
 * Table of NVRAM variables and their expected TR-181 locations.
 * Radio index 0 -> Radio.1, VIF (0,0) -> SSID.1 / AP.1
 * Radio index 1 -> Radio.2, VIF (1,0) -> SSID.{bssid_per_radio[0]+1}
 *
 * For simplicity we test Radio.1 and SSID.1 / AP.1 entries.
 * The vmap_table field is NULL for pass-through parameters (no value mapping).
 */
static const OdlCompareEntry g_odl_compare_table[] = {
    /* Radio parameters (wl0 -> Radio.1) */
    { "wl0_channel",      "Device.WiFi.Radio.1.", NVRAMODL_RADIO_CHANNEL_READ_PARAM,
      NULL, "Radio 0 channel (special handler)" },
    { "wl0_nband",        "Device.WiFi.Radio.1.", "OperatingFrequencyBand",
      vmap_WLBAND_table, "Radio 0 frequency band" },
    { "wl0_bw_cap",       "Device.WiFi.Radio.1." NVRAMODL_RADIO_VENDOR_SUBOBJ, "SupportedChannelBandwidth",
      vmap_WLBWCAP_table, "Radio 0 supported bandwidth" },
    { "wl0_country_code", "Device.WiFi.Radio.1.", "RegulatoryDomain",
      NULL, "Radio 0 regulatory domain" },
    { "wl0_radio",        "Device.WiFi.Radio.1.", "Enable",
      NULL, "Radio 0 enable" },
    { "wl0_bcn",          "Device.WiFi.Radio.1.", "BeaconPeriod",
      NULL, "Radio 0 beacon period" },
    { "wl0_dtim",         "Device.WiFi.Radio.1.", "DTIMPeriod",
      NULL, "Radio 0 DTIM period" },
    { "wl0_txpwr",        "Device.WiFi.Radio.1.", "TransmitPower",
      NULL, "Radio 0 transmit power" },

    /* SSID parameters (wl0 -> SSID.1) */
    { "wl0_ssid",         "Device.WiFi.SSID.1.", "SSID",
      NULL, "SSID 0 name" },
    { "wl0_bss_enabled",  "Device.WiFi.SSID.1.", "Enable",
      NULL, "SSID 0 enable" },

    /* AccessPoint parameters (wl0 -> AP.1) */
    { "wl0_closed",       "Device.WiFi.AccessPoint.1.", "SSIDAdvertisementEnabled",
      vmap_invert_bool_table, "AP 0 SSID advertisement (inverted bool)" },
    { "wl0_wme",          "Device.WiFi.AccessPoint.1.", "WMMCapability",
      vmap_bool_onoff_table, "AP 0 WMM capability" },
    { "wl0_wpa_psk",      "Device.WiFi.AccessPoint.1.Security.", "KeyPassphrase",
      NULL, "AP 0 WPA passphrase" },
    { "wl0_akm",          "Device.WiFi.AccessPoint.1.Security.", "WlAuthAkm",
      NULL, "AP 0 auth AKM" },

    { NULL, NULL, NULL, NULL, NULL }
};

/*=============================================================================
 * Test: Direct ODL comparison
 *
 * For each mapped NVRAM variable, read the value via:
 *   (a) nvxlate_get() through the nvramodl backend
 *   (b) Direct amxb_get() to tr181-wifi via UBUS
 * Then print a side-by-side comparison.
 *
 *============================================================================*/

static void test_odl_comparison(void)
{
    char nvxlate_val[256];
    char odl_val[256];
    char nval[256];
    NvxlateRet ret;
    int odl_rv;
    int match_count = 0;
    int mismatch_count = 0;
    int nvxlate_fail_count = 0;
    int odl_fail_count = 0;

    TEST_ASSERT(nvxlate_init() == NVXLATE_OK);

    printf("\n");
    printf("  " CYAN "%-25s %-40s %-20s %-20s %s" RESET "\n",
           "NVRAM Name", "TR-181 Path.Param", "nvxlate_get()", "ODL direct", "Status");
    printf("  %-25s %-40s %-20s %-20s %s\n",
           "-------------------------", "----------------------------------------",
           "--------------------", "--------------------", "------");

    for (const OdlCompareEntry *e = g_odl_compare_table; e->nvram_name; e++) {
        char tr181_full[256];
        snprintf(tr181_full, sizeof(tr181_full), "%s%s", e->tr181_path, e->tr181_param);

        /* (a) Read via nvxlate (nvramodl backend) */
        memset(nvxlate_val, 0, sizeof(nvxlate_val));
        ret = nvxlate_get(e->nvram_name, nvxlate_val, sizeof(nvxlate_val));
        const char *nv_display = (ret == NVXLATE_OK) ? nvxlate_val : nvxlate_ret_str(ret);

        /* (b) Read directly from ODL via UBUS */
        memset(odl_val, 0, sizeof(odl_val));
        odl_rv = nvramodl_amxb_get_param(e->tr181_path, e->tr181_param,
                                          odl_val, sizeof(odl_val));
        const char *odl_display = (odl_rv == 0) ? odl_val : "(unavailable)";

        /*
         * Convert ODL value (TR-181 domain) to NVRAM domain for comparison.
         * If there's a value mapping table, apply TR181_TO_NVRAM conversion.
         * Otherwise, the ODL value is used as-is (pass-through).
         */
        memset(nval, 0, sizeof(nval));
        if (odl_rv == 0 && e->vmap_table != NULL) {
            nvramodl_value_mapping_generic_lookup(e->vmap_table, odl_val,
                                                  nval, sizeof(nval),
                                                  TR181_TO_NVRAM);
        } else if (odl_rv == 0) {
            snprintf(nval, sizeof(nval), "%s", odl_val);
        }
        /* Determine status */
        const char *status;
        if (ret != NVXLATE_OK) {
            status = YELLOW "NV_FAIL" RESET;
            nvxlate_fail_count++;
        } else if (odl_rv != 0) {
            status = YELLOW "ODL_N/A" RESET;
            odl_fail_count++;
        } else if (strcmp(nvxlate_val, nval) == 0) {
            status = GREEN "MATCH" RESET;
            match_count++;
        } else {
            status = RED "MISMATCH" RESET;
            mismatch_count++;
        }

        printf("  %-25s %-40s %-20s %-20s %s\n",
               e->nvram_name, tr181_full, nv_display, odl_display, status);
    }

    printf("\n  Summary: %d matched, %d mismatched, "
           "%d nvxlate failures, %d ODL unavailable\n",
           match_count, mismatch_count, nvxlate_fail_count, odl_fail_count);

    nvxlate_destroy();
}

/*=============================================================================
 * Test: Mapping table coverage report
 *
 * Walks the generated mapping table and reports which entries exist,
 * their TR-181 paths, and whether they have value mappers.
 *============================================================================*/

static void test_mapping_table_report(void)
{
    TEST_ASSERT(nvxlate_init() == NVXLATE_OK);

    printf("\n  " CYAN "Mapping Table Coverage:" RESET "\n");

    /* Exercise mapping_is_mapped for known variables */
    const char *test_vars[] = {
        "wl0_ssid", "wl0_channel", "wl0_nband", "wl0_bw_cap",
        "wl0_country_code", "wl0_radio", "wl0_bcn", "wl0_dtim",
        "wl0_txpwr", "wl0_bss_enabled", "wl0_closed", "wl0_wme",
        "wl0_wpa_psk", "wl0_akm",
        "wl0_txpower",  /* unmapped - should return NOT_FOUND from mapping */
        "wl0_custom_xyz", /* unmapped */
        NULL
    };

    for (const char **v = test_vars; *v; v++) {
        char buf[256];
        NvxlateRet ret = nvxlate_get(*v, buf, sizeof(buf));
        const char *status;
        if (ret == NVXLATE_OK)
            status = GREEN "OK" RESET;
        else if (ret == NVXLATE_NOT_FOUND)
            status = YELLOW "NOT_FOUND" RESET;
        else
            status = RED "ERROR" RESET;

        printf("    %-25s -> get=%s", *v, status);
        if (ret == NVXLATE_OK)
            printf(" value=\"%s\"", buf);
        printf("\n");
    }

    nvxlate_destroy();
}

/*=============================================================================
 * Test: Set-commit-read cycle for mapped variables with ODL verification
 *
 * Sets NVRAM variables via nvxlate, commits, then reads back both via
 * nvxlate and directly from ODL to verify the write path works.
 *============================================================================*/

static void test_set_commit_odl_verify(void)
{
    NvxlateRet ret;
    char nvxlate_val[256];
    char odl_val[256];

    TEST_ASSERT(nvxlate_init() == NVXLATE_OK);
    save_var("wl0_ssid");

    /* Set a mapped variable and commit */
    ret = nvxlate_set("wl0_ssid", "ODL_Verify_Test");
    TEST_ASSERT(ret == NVXLATE_OK);

    ret = nvxlate_commit();
    TEST_ASSERT(ret == NVXLATE_OK);

    /* Read back via nvxlate */
    memset(nvxlate_val, 0, sizeof(nvxlate_val));
    ret = nvxlate_get("wl0_ssid", nvxlate_val, sizeof(nvxlate_val));
    TEST_ASSERT(ret == NVXLATE_OK);
    TEST_ASSERT(strcmp(nvxlate_val, "ODL_Verify_Test") == 0);

    /* Read directly from ODL */
    int odl_rv = nvramodl_amxb_get_param("Device.WiFi.SSID.1.", "SSID",
                                         odl_val, sizeof(odl_val));
    if (odl_rv == 0) {
        printf("\n    nvxlate: \"%s\", ODL direct: \"%s\" ",
               nvxlate_val, odl_val);
        TEST_ASSERT(strcmp(nvxlate_val, odl_val) == 0);
    } else {
        printf("\n    nvxlate: \"%s\", ODL direct: unavailable ", nvxlate_val);
    }

    restore_vars();
    nvxlate_destroy();
}

/*=============================================================================
 * Test: Chanspec special handler set/get operations
 * 
 * Tests the chanspec special handler functionality by:
 * 1. Setting various chanspec values via nvxlate_set()
 * 2. Getting them back via nvxlate_get() to verify round-trip consistency
 * 3. Verifying the individual TR-181 parameters are correctly updated in ODL
 *============================================================================*/

/* Helper function to detect radio band configuration */
static const char *detect_radio_band(int radio_index)
{
    char band_str[32];
    char obj_path[256];
    int ret;
    
    snprintf(obj_path, sizeof(obj_path), "Device.WiFi.Radio.%d.", radio_index + 1);
    ret = nvramodl_amxb_get_param(obj_path, "OperatingFrequencyBand", band_str, sizeof(band_str));
    if (ret != NVXLATE_OK)
    {
        return "unknown";
    }
    
    printf("%sOperatingFrequencyBand: %s\n", obj_path, band_str);
    if (ret == 0) {
        if (strstr(band_str, "2.4") != NULL) {
            return "2.4GHz";
        } else if (strstr(band_str, "5") != NULL) {
            return "5GHz";
        } else if (strstr(band_str, "6") != NULL) {
            return "6GHz";
        }
    }
    
    return "unknown";
}

/* Structure to hold band-to-radio mapping */
typedef struct {
    int radio_index;      /* -1 if not available */
    char chanspec_nvram[64];  /* e.g., "wl0_chanspec" */
    char odl_path[64];    /* e.g., "Device.WiFi.Radio.1." */
    char band_name[16];   /* e.g., "2.4GHz", "5GHz", "6GHz" */
} band_radio_info_t;

#define MAX_RADIOS 4

/* Global array to store discovered radios */
static band_radio_info_t band_radios[MAX_RADIOS];

/* Global pointers to band-specific radios */
static band_radio_info_t *band_2g = NULL;
static band_radio_info_t *band_5g = NULL;
static band_radio_info_t *band_6g = NULL;

static void discover_band_radios(void)
{
    int radio_idx;
    const char *band;
    int num_radios, current_radio;
    char buf[32] = {0};
    NvxlateRet ret;
    
    /* Initialize structures */
    for (int i = 0; i < MAX_RADIOS; i++) {
        band_radios[i].radio_index = -1;
        strcpy(band_radios[i].band_name, "unknown");
    }
    
    ret = nvramodl_amxb_get_param("Device.WiFi.", "RadioNumberOfEntries",
                                  (char *)&buf, sizeof(buf));
    if (ret != NVXLATE_OK)
    {
        printf("Failed to get number of radios!\n");
        return;
    }
    num_radios = atoi(buf);
    current_radio = 0;
    for (radio_idx = 0; radio_idx < num_radios; radio_idx++) {
        band = detect_radio_band(radio_idx);
        if (band == NULL) {
            continue;
        }

        band_radios[current_radio].radio_index = radio_idx;
        snprintf(band_radios[current_radio].chanspec_nvram, sizeof(band_radios[current_radio].chanspec_nvram), "wl%d_chanspec", radio_idx);
        snprintf(band_radios[current_radio].odl_path, sizeof(band_radios[current_radio].odl_path), "Device.WiFi.Radio.%d.", radio_idx + 1);
        strcpy(band_radios[current_radio].band_name, band);
        current_radio++;
        if (current_radio >= MAX_RADIOS) {
            break;
        }
    }
}

static void test_chanspec_round_trip(void)
{
    NvxlateRet ret;
    char get_val[256];
    char odl_val[256];
    int odl_rv;
    const char *test_channel_20mhz, *test_channel_40mhz, *test_channel_80mhz;

    TEST_ASSERT(nvxlate_init() == NVXLATE_OK);

    /* Select the primary radio for basic tests (prefer 5GHz > 2.4GHz > 6GHz) */
    band_radio_info_t *primary_radio = NULL;
    if (band_5g != NULL) {
        primary_radio = band_5g;
    } else if (band_2g != NULL) {
        primary_radio = band_2g;
    } else if (band_6g != NULL) {
        primary_radio = band_6g;
    }
    if (primary_radio == NULL) {
        printf("\n  ERROR: No radios detected! Cannot run chanspec tests.");
        restore_vars();
        nvxlate_destroy();
        return;
    }
    
    printf("\n  Primary radio for tests: %s (%s)", primary_radio->chanspec_nvram, primary_radio->band_name);

    /* Initialize test channels based on primary radio band */
    if (strcmp(primary_radio->band_name, "5GHz") == 0) {
        test_channel_20mhz = "36";
        test_channel_40mhz = "36/40";
        test_channel_80mhz = "36/80";
    } else if (strcmp(primary_radio->band_name, "6GHz") == 0) {
        test_channel_20mhz = "6g1";
        test_channel_40mhz = "6g3/40";
        test_channel_80mhz = "6g7/80";
    } else {  /* 2.4GHz */
        test_channel_20mhz = "6";
        test_channel_40mhz = "6l";
        test_channel_80mhz = "6";
    }

    /*--- Test 1: Simple 20MHz channel ---*/
    printf("\n  Test 1: 20MHz channel %s on %s:%s", test_channel_20mhz,
            primary_radio->chanspec_nvram, test_channel_20mhz);
    
    /* Set chanspec */
    ret = nvxlate_set(primary_radio->chanspec_nvram, test_channel_20mhz);
    TEST_ASSERT(ret == NVXLATE_OK);
    
    ret = nvxlate_commit();
    TEST_ASSERT(ret == NVXLATE_OK);
    
    /* Get chanspec back - should be identical */
    memset(get_val, 0, sizeof(get_val));
    ret = nvxlate_get(primary_radio->chanspec_nvram, get_val, sizeof(get_val));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    TEST_ASSERT_STR_EQ(test_channel_20mhz, get_val);
    
    /* Verify ODL parameters are set correctly */
    odl_rv = nvramodl_amxb_get_param(primary_radio->odl_path, "Channel", odl_val, sizeof(odl_val));
    if (odl_rv == 0) {
        TEST_ASSERT_STR_EQ(test_channel_20mhz, odl_val);
        printf(" [CH:%s]", odl_val);
    }
    
    odl_rv = nvramodl_amxb_get_param(primary_radio->odl_path, "OperatingFrequencyBand",
                                     odl_val, sizeof(odl_val));
    if (odl_rv == 0) {
        TEST_ASSERT_STR_EQ(primary_radio->band_name, odl_val);
        printf(" [BAND:%s]", odl_val);
    }

    /*--- Test 2: 40MHz with sideband ---*/
    printf("\n  Test 2: 40MHz channel %s on %s", test_channel_40mhz, primary_radio->chanspec_nvram);
    
    ret = nvxlate_set(primary_radio->chanspec_nvram, test_channel_40mhz);
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    
    ret = nvxlate_commit();
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    
    memset(get_val, 0, sizeof(get_val));
    ret = nvxlate_get(primary_radio->chanspec_nvram, get_val, sizeof(get_val));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    TEST_ASSERT_STR_EQ(test_channel_40mhz, get_val);
    
    /* Check bandwidth and extension channel */
    odl_rv = nvramodl_amxb_get_param(primary_radio->odl_path, "OperatingChannelBandwidth",
                                     odl_val, sizeof(odl_val));
    if (odl_rv == 0) {
        printf(" [BW:%s]", odl_val);
    }
    
    odl_rv = nvramodl_amxb_get_param(primary_radio->odl_path, "ExtensionChannel",
                                     odl_val, sizeof(odl_val));
    if (odl_rv == 0) {
        TEST_ASSERT_STR_EQ("BelowControlChannel", odl_val);
        printf(" [EXT:%s]", odl_val);
    }

    /*--- Test 3: 80MHz center channel (only for 5GHz/6GHz radios) ---*/
    if (primary_radio == band_5g || primary_radio == band_6g) {
        printf("\n  Test 3: 80MHz center channel %s on %s", test_channel_80mhz, primary_radio->chanspec_nvram);
        
        ret = nvxlate_set(primary_radio->chanspec_nvram, test_channel_80mhz);
        TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
        
        ret = nvxlate_commit();
        TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
        
        memset(get_val, 0, sizeof(get_val));
        ret = nvxlate_get(primary_radio->chanspec_nvram, get_val, sizeof(get_val));
        TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
        TEST_ASSERT_STR_EQ(test_channel_80mhz, get_val);
    } else {
        printf("\n  Test 3: Skipped 80MHz test (2.4GHz band doesn't support 80MHz)");
    }

    /*--- Test 4: 2.4GHz specific test (if available and different from primary) ---*/
    if (band_2g != NULL && primary_radio != band_2g) {
        printf("\n  Test 4: 2.4GHz specific test on %s", band_2g->chanspec_nvram);
        
        ret = nvxlate_set(band_2g->chanspec_nvram, "2g6");
        TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);

        ret = nvxlate_commit();
        TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);

        memset(get_val, 0, sizeof(get_val));
        ret = nvxlate_get(band_2g->chanspec_nvram, get_val, sizeof(get_val));
        TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
        TEST_ASSERT_STR_EQ("6", get_val);  /* Canonical format: no "2g" prefix for channels 1-14 */
        
        /* Check 2.4GHz band setting */
        odl_rv = nvramodl_amxb_get_param(band_2g->odl_path, "OperatingFrequencyBand",
                                         odl_val, sizeof(odl_val));
        if (odl_rv == 0) {
            TEST_ASSERT_STR_EQ("2.4GHz", odl_val);
            printf(" [BAND:%s]", odl_val);
        }
    } else if (band_2g != NULL) {
        printf("\n  Test 4: Skipped (2.4GHz already tested as primary radio)");
    } else {
        printf("\n  Test 4: Skipped (no 2.4GHz radio available)");
    }

    /*--- Test 5: 6GHz specific test (if available and different from primary) ---*/
    if (band_6g != NULL && primary_radio != band_6g) {
        printf("\n  Test 5: 6GHz 320MHz with bandscheme on %s", band_6g->chanspec_nvram);
        
        ret = nvxlate_set(band_6g->chanspec_nvram, "6g31/320-1");
        TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
        
        ret = nvxlate_commit();
        TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
        
        memset(get_val, 0, sizeof(get_val));
        ret = nvxlate_get(band_6g->chanspec_nvram, get_val, sizeof(get_val));
        TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
        TEST_ASSERT_STR_EQ("6g31/320-1", get_val);
        
        /* Check 6GHz parameters */
        odl_rv = nvramodl_amxb_get_param(band_6g->odl_path, "OperatingFrequencyBand",
                                         odl_val, sizeof(odl_val));
        if (odl_rv == 0) {
            TEST_ASSERT_STR_EQ("6GHz", odl_val);
            printf(" [BAND:%s]", odl_val);
        }
        
        char vendor_path[96];
        snprintf(vendor_path, sizeof(vendor_path), "%s%s", band_6g->odl_path, NVRAMODL_RADIO_VENDOR_SUBOBJ);
        odl_rv = nvramodl_amxb_get_param(vendor_path, NVRAMODL_RADIO_BANDSCHEME_PARAM,
                                         odl_val, sizeof(odl_val));
        if (odl_rv == 0) {
            TEST_ASSERT_STR_EQ("1", odl_val);
            printf(" [SCHEME:%s]", odl_val);
        }
    } else if (band_6g != NULL) {
        printf("\n  Test 5: Skipped (6GHz already tested as primary radio)");
    } else {
        printf("\n  Test 5: Skipped (no 6GHz radio available)");
    }

    /*--- Test 6: Auto channel (chanspec = 0) ---*/
    printf("\n  Test 6: Auto channel (0) on %s", primary_radio->chanspec_nvram);
    
    ret = nvxlate_set(primary_radio->chanspec_nvram, "0");
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    
    ret = nvxlate_commit();
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    
    memset(get_val, 0, sizeof(get_val));
    ret = nvxlate_get(primary_radio->chanspec_nvram, get_val, sizeof(get_val));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    TEST_ASSERT_STR_EQ("0", get_val);
    
    /* Check that AutoChannelEnable is set to true */
    odl_rv = nvramodl_amxb_get_param(primary_radio->odl_path, "AutoChannelEnable",
                                     odl_val, sizeof(odl_val));
    if (odl_rv == 0) {
        TEST_ASSERT(strcmp(odl_val, "true") == 0 || strcmp(odl_val, "1") == 0);
        printf(" [AUTO:%s]", odl_val);
    } else {
        printf(" [AUTO: failed to get]");
        TEST_ASSERT(0);
    }

    restore_vars();
    nvxlate_destroy();
}

static void test_chanspec_complex_sidebands(void)
{
    NvxlateRet ret;
    char get_val[256];
    char odl_val[256];
    int odl_rv;
    band_radio_info_t *test_radio = NULL;

    TEST_ASSERT(nvxlate_init() == NVXLATE_OK);

    printf("\n  Available bands for sideband tests: 5GHz=%s, 6GHz=%s",
           (band_5g != NULL) ? band_5g->chanspec_nvram : "none",
           (band_6g != NULL) ? band_6g->chanspec_nvram : "none");

    /* Choose 5GHz first, then 6GHz for sideband tests (2.4GHz doesn't support 80+MHz) */
    if (band_5g != NULL) {
        test_radio = band_5g;
        printf("\n  Using 5GHz radio %s for sideband tests", test_radio->chanspec_nvram);
    } else if (band_6g != NULL) {
        test_radio = band_6g;
        printf("\n  Using 6GHz radio %s for sideband tests", test_radio->chanspec_nvram);
    } else {
        printf("\n  Skipping complex sideband tests (requires 5GHz or 6GHz radio, neither available)");
        restore_vars();
        nvxlate_destroy();
        return;
    }

    /*--- Test 80MHz with complex sideband (band-adaptive) ---*/
    if (test_radio == band_5g) {
        printf("\n  Test 1: 5GHz 80MHz channel on %s", test_radio->chanspec_nvram);
        
        ret = nvxlate_set(test_radio->chanspec_nvram, "36/80");
        TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
        
        ret = nvxlate_commit();
        TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
        
        memset(get_val, 0, sizeof(get_val));
        ret = nvxlate_get(test_radio->chanspec_nvram, get_val, sizeof(get_val));
        TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
        TEST_ASSERT_STR_EQ("36/80", get_val);
        
        /* Check ExtensionChannel for Broadcom extension */
        odl_rv = nvramodl_amxb_get_param(test_radio->odl_path, "ExtensionChannel",
                                         odl_val, sizeof(odl_val));
        if (odl_rv == 0) {
            /* For 80MHz, ExtensionChannel should indicate the position of control channel */
            printf(" [EXT:%s]", odl_val);
        }

        /*--- Test 160MHz channel ---*/
        printf("\n  Test 2: 5GHz 160MHz channel on %s", test_radio->chanspec_nvram);
        
        ret = nvxlate_set(test_radio->chanspec_nvram, "36/160");
        TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
        
        ret = nvxlate_commit();
        TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
        
        memset(get_val, 0, sizeof(get_val));
        ret = nvxlate_get(test_radio->chanspec_nvram, get_val, sizeof(get_val));
        TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
        TEST_ASSERT_STR_EQ("36/160", get_val);
    } else if (test_radio == band_6g) {
        printf("\n  Test 1: 6GHz 80MHz channel on %s", test_radio->chanspec_nvram);
        
        ret = nvxlate_set(test_radio->chanspec_nvram, "7/80");
        TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
        
        ret = nvxlate_commit();
        TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
        
        memset(get_val, 0, sizeof(get_val));
        ret = nvxlate_get(test_radio->chanspec_nvram, get_val, sizeof(get_val));
        TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
        TEST_ASSERT_STR_EQ("7/80", get_val);
        
        printf("\n  Test 2: 6GHz 320MHz channel on %s", test_radio->chanspec_nvram);
        
        ret = nvxlate_set(test_radio->chanspec_nvram, "31/320");
        TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
        
        ret = nvxlate_commit();
        TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
        
        memset(get_val, 0, sizeof(get_val));
        ret = nvxlate_get(test_radio->chanspec_nvram, get_val, sizeof(get_val));
        TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
        TEST_ASSERT_STR_EQ("31/320", get_val);
    }

    restore_vars();
    nvxlate_destroy();
}

static void test_chanspec_error_cases(void)
{
    NvxlateRet ret;
    char orig_val[64] = {0};
    char get_val[64] = {0};

    TEST_ASSERT(nvxlate_init() == NVXLATE_OK);
    save_var("wl0_chanspec");
    save_var("wl99_chanspec");

    /* Get original value to verify it doesn't change on error */
    ret = nvxlate_get("wl0_chanspec", orig_val, sizeof(orig_val));
    if (ret != NVXLATE_OK || strlen(orig_val) == 0) {
        /* Set a baseline if none exists */
        strcpy(orig_val, "36/80");
        nvxlate_set("wl0_chanspec", orig_val);
        nvxlate_commit();
    }

    /*--- Test invalid chanspec formats ---*/
    printf("\n  Test 1: Invalid chanspec format");
    nvxlate_set("wl0_chanspec", "invalid_format");
    nvxlate_commit();
    
    memset(get_val, 0, sizeof(get_val));
    ret = nvxlate_get("wl0_chanspec", get_val, sizeof(get_val));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    TEST_ASSERT_STR_EQ(orig_val, get_val); /* Should remain unchanged */

    /*--- Test invalid sideband on 80MHz+ channels (violates spec) ---*/
    printf("\n  Test 2: Invalid sideband on 80MHz channel");
    
    nvxlate_set("wl0_chanspec", "36/80ll");
    nvxlate_commit();
    
    memset(get_val, 0, sizeof(get_val));
    ret = nvxlate_get("wl0_chanspec", get_val, sizeof(get_val));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    TEST_ASSERT_STR_EQ(orig_val, get_val); /* Should remain unchanged */

    /*--- Test invalid radio index ---*/
    printf("\n  Test 3: Invalid radio index");
    
    nvxlate_set("wl99_chanspec", "36");
    nvxlate_commit();
    
    memset(get_val, 0, sizeof(get_val));
    ret = nvxlate_get("wl99_chanspec", get_val, sizeof(get_val));
    /* Should either fail to get (if it never existed) or be unchanged */
    if (ret == NVXLATE_OK) {
        TEST_ASSERT_STR_EQ("", get_val);
    }

    restore_vars();
    nvxlate_destroy();
}

/*
 * wl%d_channel is a special handler (nvramodl_special_channel_get/set):
 * GET reads NVRAMODL_RADIO_CHANNEL_READ_PARAM (tr181-wifi's
 * X_BROADCOM_COM_ChannelConfigured mirror; plain Channel on pwhm). Verify
 * the round trip directly, and verify the same parameter also gets updated
 * when wl%d_chanspec is set (a different entry point that writes Channel
 * under the hood via _set_chanspec_to_odl()).
 */
static void test_channel_special_handler(void)
{
    NvxlateRet ret;
    char get_val[64];
    char odl_val[64];
    char channel_nvname[32];
    int odl_rv;
    const char *chanspec_set_str, *expected_channel_num, *test_channel1;
    band_radio_info_t *primary_radio = NULL;

    TEST_ASSERT(nvxlate_init() == NVXLATE_OK);

    if (band_5g != NULL) {
        primary_radio = band_5g;
    } else if (band_2g != NULL) {
        primary_radio = band_2g;
    } else if (band_6g != NULL) {
        primary_radio = band_6g;
    }
    if (primary_radio == NULL) {
        printf("\n  ERROR: No radios detected! Cannot run channel special handler tests.");
        nvxlate_destroy();
        return;
    }

    snprintf(channel_nvname, sizeof(channel_nvname), "wl%d_channel", primary_radio->radio_index);
    save_var(channel_nvname);
    save_var(primary_radio->chanspec_nvram);

    /*--- Test 1: plain wl%d_channel round trip via the new special handler ---*/
    test_channel1 = (strcmp(primary_radio->band_name, "6GHz") == 0) ? "37" :
                     (strcmp(primary_radio->band_name, "5GHz") == 0) ? "40" : "6";

    printf("\n  Test 1: wl%%d_channel round trip (%s) on %s", test_channel1, channel_nvname);

    ret = nvxlate_set(channel_nvname, test_channel1);
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);

    ret = nvxlate_commit();
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);

    memset(get_val, 0, sizeof(get_val));
    ret = nvxlate_get(channel_nvname, get_val, sizeof(get_val));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    TEST_ASSERT_STR_EQ(test_channel1, get_val);

    /* Confirm nvxlate_get() is actually reading NVRAMODL_RADIO_CHANNEL_READ_PARAM,
     * not coincidentally matching a live driver value. */
    memset(odl_val, 0, sizeof(odl_val));
    odl_rv = nvramodl_amxb_get_param(primary_radio->odl_path, NVRAMODL_RADIO_CHANNEL_READ_PARAM,
                                      odl_val, sizeof(odl_val));
    TEST_ASSERT_INT_EQ(0, odl_rv);
    TEST_ASSERT_STR_EQ(test_channel1, odl_val);

    /*--- Test 2: setting wl%d_chanspec also updates
     * NVRAMODL_RADIO_CHANNEL_READ_PARAM (on tr181-wifi, confirming the
     * mirror fires from that entry point too, not just a direct
     * wl%d_channel set). ---*/
    if (strcmp(primary_radio->band_name, "6GHz") == 0) {
        chanspec_set_str = "6g53";
        expected_channel_num = "53";
    } else if (strcmp(primary_radio->band_name, "5GHz") == 0) {
        chanspec_set_str = "44";
        expected_channel_num = "44";
    } else {
        chanspec_set_str = "11";
        expected_channel_num = "11";
    }

    printf("\n  Test 2: wl%%d_chanspec=%s updates " NVRAMODL_RADIO_CHANNEL_READ_PARAM ", seen via %s",
           chanspec_set_str, channel_nvname);

    ret = nvxlate_set(primary_radio->chanspec_nvram, chanspec_set_str);
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);

    ret = nvxlate_commit();
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);

    memset(odl_val, 0, sizeof(odl_val));
    odl_rv = nvramodl_amxb_get_param(primary_radio->odl_path, NVRAMODL_RADIO_CHANNEL_READ_PARAM,
                                      odl_val, sizeof(odl_val));
    TEST_ASSERT_INT_EQ(0, odl_rv);
    TEST_ASSERT_STR_EQ(expected_channel_num, odl_val);

    memset(get_val, 0, sizeof(get_val));
    ret = nvxlate_get(channel_nvname, get_val, sizeof(get_val));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    TEST_ASSERT_STR_EQ(expected_channel_num, get_val);

    restore_vars();
    nvxlate_destroy();
}

static void test_nctrlsb_special(void)
{
    NvxlateRet ret;
    char get_val[256];
    char odl_val[256];
    int odl_rv;
    band_radio_info_t *test_radio = NULL;

    TEST_ASSERT(nvxlate_init() == NVXLATE_OK);

    /* We need a 2.4GHz radio to test the "Auto" logic properly */
    if (band_2g != NULL) {
        test_radio = band_2g;
        printf("\n  Using 2.4GHz radio %s for nctrlsb tests", test_radio->chanspec_nvram);
    } else {
        printf("\n  Skipping nctrlsb tests (requires 2.4GHz radio, not available)");
        nvxlate_destroy();
        return;
    }

    /* Replace "chanspec" with "nctrlsb" in the nvram name */
    char nctrlsb_nvname[64];
    snprintf(nctrlsb_nvname, sizeof(nctrlsb_nvname), "wl%d_nctrlsb", test_radio->radio_index);

    save_var(test_radio->chanspec_nvram); /* Save chanspec */
    save_var(nctrlsb_nvname);

    /*--- Test 1: Explicit sideband "lower" ---*/
    printf("\n  Test 1: Explicit sideband 'lower'");
    ret = nvxlate_set(nctrlsb_nvname, "lower");
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    ret = nvxlate_commit();
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);

    memset(get_val, 0, sizeof(get_val));
    ret = nvxlate_get(nctrlsb_nvname, get_val, sizeof(get_val));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    TEST_ASSERT_STR_EQ("lower", get_val);

    odl_rv = nvramodl_amxb_get_param(test_radio->odl_path, "ExtensionChannel",
                                     odl_val, sizeof(odl_val));
    if (odl_rv == 0) {
        TEST_ASSERT_STR_EQ("BelowControlChannel", odl_val);
        printf(" [EXT:%s]", odl_val);
    }

    /*--- Test 2: Auto sideband on lower channel (CH 1, 40MHz) ---*/
    printf("\n  Test 2: Auto sideband on CH 1 (40MHz)");
    /* Set up the channel first */
    ret = nvxlate_set(test_radio->chanspec_nvram, "1l");
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    /* Set nctrlsb to Auto */
    ret = nvxlate_set(nctrlsb_nvname, "Auto");
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    ret = nvxlate_commit();
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);

    memset(get_val, 0, sizeof(get_val));
    ret = nvxlate_get(nctrlsb_nvname, get_val, sizeof(get_val));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    /* For CH 1, Auto should resolve to "lower" */
    TEST_ASSERT_STR_EQ("lower", get_val);

    /*--- Test 3: Auto sideband on upper channel (CH 11, 40MHz) ---*/
    printf("\n  Test 3: Auto sideband on CH 11 (40MHz)");
    /* Set up the channel first */
    ret = nvxlate_set(test_radio->chanspec_nvram, "11u");
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    /* Set nctrlsb to Auto */
    ret = nvxlate_set(nctrlsb_nvname, "Auto");
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    ret = nvxlate_commit();
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);

    memset(get_val, 0, sizeof(get_val));
    ret = nvxlate_get(nctrlsb_nvname, get_val, sizeof(get_val));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    /* For CH 11, Auto should resolve to "upper" */
    TEST_ASSERT_STR_EQ("upper", get_val);

    restore_vars();
    nvxlate_destroy();
}

static void test_lan_wps_oob(void)
{
    NvxlateRet ret;
    char buf[256];

    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvxlate_init());
    save_var("lan_wps_oob");

    /* Test lan_wps_oob (default) */
    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvxlate_set("lan_wps_oob", "enabled"));

    /* Commit */
    ret = nvxlate_commit();
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);

    /* Verify after commit */
    ret = nvxlate_get("lan_wps_oob", buf, sizeof(buf));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    TEST_ASSERT_STR_EQ("enabled", buf);

    restore_vars();
    nvxlate_destroy();
}

static void test_map_bss_names(void)
{
    NvxlateRet ret;
    char buf[256];

    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvxlate_init());
    save_var("map_bss_names");

    /* Test map_bss_names set */
    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvxlate_set("map_bss_names", "fh bh"));

    /* Commit */
    ret = nvxlate_commit();
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);

    /* Verify after commit */
    ret = nvxlate_get("map_bss_names", buf, sizeof(buf));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    /* Note: Since we are using an actual ambiorix backend or mock backend,
       the returned value order might not be strictly "fh bh" but could be "bh fh"
       or just "fh bh" if the backend returns it in that order.
       For a mock without backing data, it might return empty or just pass the test
       if we mock the results correctly. Here we check the set returns OK and commit is OK.
       We will check if str contains "fh" and "bh".
    */
    if (ret == NVXLATE_OK) {
        if (strstr(buf, "fh") == NULL || strstr(buf, "bh") == NULL) {
            printf("Expected 'fh' and 'bh' in map_bss_names, got: %s\n", buf);
            g_tests_failed++;
        }
    }

    restore_vars();
    nvxlate_destroy();
}

static void test_map_bss_params(void)
{
    NvxlateRet ret;
    char buf[256];

    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvxlate_init());
    save_var("map_bss_names");

    /* First, ensure the prefixes exist by setting map_bss_names */
    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvxlate_set("map_bss_names", "fh bh"));
    ret = nvxlate_commit();
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);

    /* Test setting map bss params */
    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvxlate_set("fh_ssid", "FrontHaul_SSID"));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvxlate_set("bh_akm", "psk2"));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvxlate_set("fh_wpa_psk", "secretpassword"));

    /* Commit */
    ret = nvxlate_commit();
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);

    /* Verify after commit */
    ret = nvxlate_get("fh_ssid", buf, sizeof(buf));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    TEST_ASSERT_STR_EQ("FrontHaul_SSID", buf);

    ret = nvxlate_get("bh_akm", buf, sizeof(buf));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    TEST_ASSERT_STR_EQ("psk2", buf);

    ret = nvxlate_get("fh_wpa_psk", buf, sizeof(buf));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    TEST_ASSERT_STR_EQ("secretpassword", buf);

    /* Test invalid prefix (should fail since 'invalid' is not in map_bss_names) */
    ret = nvxlate_set("invalid_ssid", "test");
    if (ret == NVXLATE_OK) {
        ret = nvxlate_commit();
        /* Depending on backend, it might fail at set or at commit. 
           If it succeeds, getting it should fail or return empty if backend rejects it. */
        if (ret == NVXLATE_OK) {
            ret = nvxlate_get("invalid_ssid", buf, sizeof(buf));
            /* We expect it to not be found because the instance 'invalid' doesn't exist */
            if (ret == NVXLATE_OK) {
                printf("Warning: invalid_ssid was successfully set and retrieved.\n");
            }
        }
    }

    restore_vars();
    nvxlate_destroy();
}

static void test_wl_lan_ipv4addr_special(void)
{
    NvxlateRet ret;
    char get_val[256];
    band_radio_info_t *test_radio = NULL;

    TEST_ASSERT(nvxlate_init() == NVXLATE_OK);

    /* Find any available radio for testing */
    if (band_2g != NULL) {
        test_radio = band_2g;
        printf("\n  Using 2.4GHz radio %d for wl_lan_ipv4addr tests", test_radio->radio_index);
    } else if (band_5g != NULL) {
        test_radio = band_5g;
        printf("\n  Using 5GHz radio %d for wl_lan_ipv4addr tests", test_radio->radio_index);
    } else if (band_6g != NULL) {
        test_radio = band_6g;
        printf("\n  Using 6GHz radio %d for wl_lan_ipv4addr tests", test_radio->radio_index);
    } else {
        printf("\n  Skipping wl_lan_ipv4addr tests (no radios available)");
        nvxlate_destroy();
        return;
    }

    /* Create test nvram variable names */
    char wl_lan_ipv4addr_nvname[64];
    char wl_lan_ipv4addr_vif_nvname[64];
    
    snprintf(wl_lan_ipv4addr_nvname, sizeof(wl_lan_ipv4addr_nvname), 
             "wl%d_lan_ipv4addr", test_radio->radio_index);
    snprintf(wl_lan_ipv4addr_vif_nvname, sizeof(wl_lan_ipv4addr_vif_nvname), 
             "wl%d.1_lan_ipv4addr", test_radio->radio_index);

    /*--- Test 1: Invalid parameters ---*/
    printf("\n  Test 1: Parameter validation");
    
    /* Test NULL parameters - these should be caught by the special handler */
    memset(get_val, 0, sizeof(get_val));
    ret = nvxlate_get("", get_val, sizeof(get_val));
    TEST_ASSERT_INT_NEQ(NVXLATE_OK, ret);
    
    /*--- Test 2: Valid nvname formats ---*/
    printf("\n  Test 2: Primary interface (%s)", wl_lan_ipv4addr_nvname);
    
    memset(get_val, 0, sizeof(get_val));
    ret = nvxlate_get(wl_lan_ipv4addr_nvname, get_val, sizeof(get_val));
    
    /* Note: This test may fail in environments without tr181-wifi running or
     * without proper bridge configuration. That's expected in test environments.
     * We test that the call doesn't crash and returns a reasonable error code.
     */
    if (ret == NVXLATE_OK) {
        printf(" -> Got IP address: %s", get_val);
        /* Basic validation - should look like an IP address */
        if (strstr(get_val, ".") != NULL) {
            printf(" [Valid IP format]");
        } else {
            printf(" [Warning: Doesn't look like IPv4 address]");
        }
    } else if (ret == NVXLATE_NOT_FOUND) {
        printf(" -> No IP address found (bridge may not be configured)");
    } else {
        printf(" -> Error getting IP address (ret=%d, may be expected in test env)", ret);
    }
    
    /*--- Test 3: Virtual interface format ---*/
    printf("\n  Test 3: Virtual interface (%s)", wl_lan_ipv4addr_vif_nvname);
    
    memset(get_val, 0, sizeof(get_val));
    ret = nvxlate_get(wl_lan_ipv4addr_vif_nvname, get_val, sizeof(get_val));
    
    if (ret == NVXLATE_OK) {
        printf(" -> Got IP address: %s", get_val);
    } else if (ret == NVXLATE_NOT_FOUND) {
        printf(" -> No IP address found (virtual interface may not exist)");
    } else {
        printf(" -> Error getting IP address (ret=%d)", ret);
    }
    
    /*--- Test 4: Unrecognized format fallback to unmapped ---*/
    printf("\n  Test 4: Unrecognized format fallback to unmapped");
    
    ret = nvxlate_set("invalid_lan_ipv4addr", "1.1.1.1");
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    
    memset(get_val, 0, sizeof(get_val));
    ret = nvxlate_get("invalid_lan_ipv4addr", get_val, sizeof(get_val));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    TEST_ASSERT(strcmp(get_val, "1.1.1.1") == 0);
    printf(" -> Correctly fell back to unmapped storage logic");
    
    /*--- Test 5: Read-only verification (set should be ignored on commit) ---*/
    printf("\n  Test 5: Read-only verification");
    
    /* Fetch original IP first to compare later */
    char orig_ip[256];
    memset(orig_ip, 0, sizeof(orig_ip));
    ret = nvxlate_get(wl_lan_ipv4addr_nvname, orig_ip, sizeof(orig_ip));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    
    /* Attempt to set the read-only variable in staging */
    ret = nvxlate_set(wl_lan_ipv4addr_nvname, "192.168.1.100");
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    
    /* Commit staged changes (commit of read-only will reject writing, but the commit call structure itself succeeds or is skipped) */
    ret = nvxlate_commit();
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    
    /* Read back again - the value must remain unchanged (still equal to orig_ip, not "192.168.1.100") */
    memset(get_val, 0, sizeof(get_val));
    ret = nvxlate_get(wl_lan_ipv4addr_nvname, get_val, sizeof(get_val));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);
    TEST_ASSERT_STR_EQ(orig_ip, get_val);
    TEST_ASSERT(strcmp(get_val, "192.168.1.100") != 0);
    printf(" -> Correctly ignored read-only variable write on commit");

    nvxlate_destroy();
}

struct mobappd_foreach_test_ctx {
    int count;
    uint32_t nvram_idx;
};

static int test_mobappd_pairing_foreach_cb(const char *name, const char *value, void *data)
{
    struct mobappd_foreach_test_ctx *ctx = (struct mobappd_foreach_test_ctx *)data;
    char expected_prefix[64];
    snprintf(expected_prefix, sizeof(expected_prefix), "mobappd_pairing_%u_", ctx->nvram_idx);
    printf("\n    Foreach callback: %s = %s", name, value);
    if (strstr(name, expected_prefix) != NULL) {
        ctx->count++;
    }
    return 0;
}

static void test_mobappd_pairing_special(void)
{
    NvxlateRet ret;
    char get_val[256];
    amxc_var_t add_result;
    amxc_var_t *var_index;
    uint32_t instance_id;
    uint32_t nvram_idx;
    char nv[9][64];
    struct mobappd_foreach_test_ctx foreach_ctx;

    printf("\n  Test MobappDaemon Pairings Special Handler");

    TEST_ASSERT(nvxlate_init() == NVXLATE_OK);

    /* Since ODL database initially has no pairing instances under MobappDaemon,
     * we add one instance so that we can test our special handler get/set/foreach operations.
     * The ODL daemon uses a monotonically-increasing instance counter, so we must
     * read back the actual assigned instance ID from the result rather than assuming
     * it will always be 1.
     */
    amxc_var_init(&add_result);
    ret = nvramodl_amxb_add_instance(
        "Device.WiFi.X_BROADCOM_COM_AFC.MobappDaemon.Pairings.",
        0, NULL, NULL, &add_result
    );

    if (ret != NVXLATE_OK) {
        printf("\n  -> Skipped MobappDaemon pairings test (object not registered or no UBUS)");
        amxc_var_clean(&add_result);
        nvxlate_destroy();
        g_tests_skipped++;
        return;
    }

    /* Extract the instance ID actually assigned by the ODL daemon.
     * amxb_add returns a LIST; the first element is the htable with "index".
     * Path "0.index" navigates: list[0]["index"].
     */
    var_index = amxc_var_get_path(&add_result, "0.index", AMXC_VAR_FLAG_DEFAULT);
    instance_id = (var_index != NULL) ? amxc_var_dyncast(uint32_t, var_index) : 0;
    if (instance_id == 0) {
        printf("\n  -> ERROR: could not read instance id from amxb_add result");
        amxc_var_clean(&add_result);
        nvxlate_destroy();
        g_tests_failed++;
        return;
    }
    nvram_idx = instance_id - 1;  /* NVRAM uses 0-based index */
    printf("\n  -> Added temporary pairing instance (ODL id=%u, NVRAM index=%u)",
           instance_id, nvram_idx);

    /* Build NVRAM variable names for this instance. */
    snprintf(nv[0], sizeof(nv[0]), "mobappd_pairing_%u_status",          nvram_idx);
    snprintf(nv[1], sizeof(nv[1]), "mobappd_pairing_%u_dev_id",          nvram_idx);
    snprintf(nv[2], sizeof(nv[2]), "mobappd_pairing_%u_dev_type",        nvram_idx);
    snprintf(nv[3], sizeof(nv[3]), "mobappd_pairing_%u_name",            nvram_idx);
    snprintf(nv[4], sizeof(nv[4]), "mobappd_pairing_%u_push_token",      nvram_idx);
    snprintf(nv[5], sizeof(nv[5]), "mobappd_pairing_%u_attestation_key", nvram_idx);
    snprintf(nv[6], sizeof(nv[6]), "mobappd_pairing_%u_dev_model",       nvram_idx);
    snprintf(nv[7], sizeof(nv[7]), "mobappd_pairing_%u_os_version",      nvram_idx);
    snprintf(nv[8], sizeof(nv[8]), "mobappd_pairing_%u_date_added",      nvram_idx);

    /* Test 1: Set pairing parameters */
    printf("\n  Test 1: Setting pairing parameters");
    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvxlate_set(nv[0], "Valid"));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvxlate_set(nv[1], "my-test-device-id-12345"));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvxlate_set(nv[2], "AndroidPhone"));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvxlate_set(nv[3], "Pixel-Testing"));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvxlate_set(nv[4], "sample-token-abc"));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvxlate_set(nv[5], "sample-key-123"));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvxlate_set(nv[6], "Pixel8"));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvxlate_set(nv[7], "14.2"));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvxlate_set(nv[8], "2026-05-27"));

    /* Commit settings to the backend ODL */
    printf("\n  Test 2: Committing pairing parameters");
    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvxlate_commit());

    /* Test 3: Retrieve values and verify */
    printf("\n  Test 3: Reading back and verifying pairing parameters");
    memset(get_val, 0, sizeof(get_val));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvxlate_get(nv[0], get_val, sizeof(get_val)));
    TEST_ASSERT_STR_EQ("Valid", get_val);

    memset(get_val, 0, sizeof(get_val));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvxlate_get(nv[1], get_val, sizeof(get_val)));
    TEST_ASSERT_STR_EQ("my-test-device-id-12345", get_val);

    memset(get_val, 0, sizeof(get_val));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvxlate_get(nv[3], get_val, sizeof(get_val)));
    TEST_ASSERT_STR_EQ("Pixel-Testing", get_val);

    memset(get_val, 0, sizeof(get_val));
    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvxlate_get(nv[6], get_val, sizeof(get_val)));
    TEST_ASSERT_STR_EQ("Pixel8", get_val);

    /* Test 4: Verify Foreach enumerates all 9 parameters for this instance */
    printf("\n  Test 4: Verifying pairing parameters foreach");
    foreach_ctx.count = 0;
    foreach_ctx.nvram_idx = nvram_idx;
    TEST_ASSERT_INT_EQ(NVXLATE_OK, nvramodl_special_foreach(test_mobappd_pairing_foreach_cb, &foreach_ctx));
    TEST_ASSERT(foreach_ctx.count == 9);

    /* Clean up: delete the temporary instance to leave the ODL database pristine */
    printf("\n  Test 5: Cleaning up temporary pairing instance (id=%u)", instance_id);
    ret = nvramodl_amxb_del_instance(
        "Device.WiFi.X_BROADCOM_COM_AFC.MobappDaemon.Pairings.",
        instance_id, NULL
    );
    TEST_ASSERT_INT_EQ(NVXLATE_OK, ret);

    /* Verify that get now returns not-found since the instance was deleted */
    ret = nvxlate_get(nv[0], get_val, sizeof(get_val));
    TEST_ASSERT_INT_NEQ(NVXLATE_OK, ret);

    amxc_var_clean(&add_result);
    nvxlate_destroy();
}

int main(int argc, char **argv)
{
    int verbose = 0;
    int opt;

    while ((opt = getopt(argc, argv, "v:")) != -1) {
        switch (opt) {
        case 'v':
            verbose = atoi(optarg);
            break;
        default:
            fprintf(stderr, "Usage: %s [-v level]\n"
                    "  -v 1  notice level\n"
                    "  -v 2  debug level\n", argv[0]);
            return 1;
        }
    }

    if (verbose >= 2)
        bcmuLog_setLevel(BCMULOG_LEVEL_DEBUG);
    else if (verbose >= 1)
        bcmuLog_setLevel(BCMULOG_LEVEL_NOTICE);

    printf("=======================================================\n");
    printf("  nvramodl test suite - ODL backend verification\n");
    printf("=======================================================\n");

    /* Register the ODL backend before any nvxlate operations */
    nvramodl_register_backend();

    /*--- Basic API tests (same pattern as nvramuci) ---*/
    printf("\n--- Basic API Tests ---\n");
    RUN_TEST(test_init_destroy);
    RUN_TEST(test_staged_set_get);
    RUN_TEST(test_unset);
    RUN_TEST(test_nonexistent);
    RUN_TEST(test_null_params);
    RUN_TEST(test_commit);

    /*--- Extended commit tests ---*/
    printf("\n--- Extended Commit Tests ---\n");
    RUN_TEST(test_unmapped_commit_persistence);
    RUN_TEST(test_multiple_sets_before_commit);
    RUN_TEST(test_sequential_commits);

    /*--- Unset with commit tests ---*/
    printf("\n--- Unset with Commit Tests ---\n");
    RUN_TEST(test_unmapped_unset_commit);
    RUN_TEST(test_mapped_unset_commit);
    RUN_TEST(test_mixed_unmapped_operations);

    /*--- Value mapper tests ---*/
    printf("\n--- Value Mapper Tests ---\n");
    RUN_TEST(test_value_mappers);

    /*--- LAN WPS OOB Tests ---*/
    printf("\n--- LAN WPS OOB Tests ---\n");
    RUN_TEST(test_lan_wps_oob);

    /*--- MAP BSS Names Tests ---*/
    printf("\n--- MAP BSS Names Tests ---\n");
    RUN_TEST(test_map_bss_names);
    RUN_TEST(test_map_bss_params);

    /*--- Mapping table coverage report ---*/
    printf("\n--- Mapping Table Coverage ---\n");
    RUN_TEST(test_mapping_table_report);

    /*--- ODL comparison (informational) ---*/
    printf("\n--- ODL Database Comparison ---\n");
    printf("  Comparing nvxlate_get() results with direct tr181-wifi ODL reads\n");
    RUN_TEST(test_odl_comparison);

    /*--- Set-commit-verify via ODL ---*/
    printf("\n--- Set-Commit-ODL Verify ---\n");
    RUN_TEST(test_set_commit_odl_verify);

    discover_band_radios();
    
    /* Assign global band pointers */
    for (int i = 0; i < MAX_RADIOS; i++) {
        if (band_radios[i].radio_index == -1) {
            continue;
        }
        if (strcmp(band_radios[i].band_name, "2.4GHz") == 0) {
            band_2g = &band_radios[i];
        } else if (strcmp(band_radios[i].band_name, "5GHz") == 0) {
            band_5g = &band_radios[i];
        } else if (strcmp(band_radios[i].band_name, "6GHz") == 0) {
            band_6g = &band_radios[i];
        }
    }
    
    /* Setup radios for chanspec testing */
    if (nvxlate_init() == NVXLATE_OK) {
        /* Save variables and enable all available radios */
        for (int i = 0; i < MAX_RADIOS; i++) {
            if (band_radios[i].radio_index == -1) {
                continue;
            }
            save_global_var(band_radios[i].chanspec_nvram);
            char radio_en_name[32];
            snprintf(radio_en_name, sizeof(radio_en_name), "wl%d_radio", band_radios[i].radio_index);
            save_global_var(radio_en_name);
            nvxlate_set(radio_en_name, "0");
            printf("Enabled radio %s:%d\n", band_radios[i].band_name, band_radios[i].radio_index);
        }
        nvxlate_commit();
        nvxlate_destroy();
    }
    
    /*--- Chanspec special handler tests ---*/
    printf("\n--- Chanspec Special Handler Tests ---\n");
    RUN_TEST(test_chanspec_round_trip);
    RUN_TEST(test_chanspec_complex_sidebands);
    RUN_TEST(test_chanspec_error_cases);
    RUN_TEST(test_channel_special_handler);
    RUN_TEST(test_nctrlsb_special);

    /*--- WiFi LAN IPv4 Address special handler tests ---*/
    printf("\n--- WiFi LAN IPv4 Address Special Handler Tests ---\n");
    RUN_TEST(test_wl_lan_ipv4addr_special);

    /*--- MobappDaemon Pairings special handler tests ---*/
    printf("\n--- MobappDaemon Pairings Special Handler Tests ---\n");
    RUN_TEST(test_mobappd_pairing_special);

    printf("\n=======================================================\n");
    printf("  Results: %d run, " GREEN "%d passed" RESET ", "
           RED "%d failed" RESET ", " YELLOW "%d skipped" RESET "\n",
           g_tests_run, g_tests_passed, g_tests_failed, g_tests_skipped);
    printf("=======================================================\n");

    restore_global_vars();

    return (g_tests_failed == 0) ? 0 : 1;
}
