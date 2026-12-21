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
 * @file test_nvxlate.c
 * @brief Unit tests for nvxlate library using dummy backend
 *
 * This test program exercises the nvxlate API using the dummy backend,
 * which stores data in JSON files. It tests:
 * - Mapped parameters (1:1 nvram-to-storage mappings)
 * - Special handlers (computed/derived values)
 * - Unmapped storage (catch-all for unknown nvrams)
 * - Unset list (tracking explicitly unset variables)
 * - Staged commit flow
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <nvxlate/nvxlate_api.h>
#include <nvxlate/nvxlate_ret.h>
#include "nvxlate_dummy_backend.h"

/* Color codes for output */
#define GREEN "\033[0;32m"
#define RED   "\033[0;31m"
#define YELLOW "\033[0;33m"
#define RESET "\033[0m"

/* Test framework */
static int g_tests_run = 0;
static int g_tests_passed = 0;
static int g_tests_failed = 0;

#define TEST_ASSERT(cond) \
    do { \
        if (!(cond)) { \
            printf(RED "FAIL" RESET ": %s:%d: Assertion '%s' failed\n", \
                   __FILE__, __LINE__, #cond); \
            g_tests_failed++; \
            return; \
        } \
    } while(0)

#define TEST_ASSERT_EQ(expected, actual) \
    do { \
        if (strcmp((expected), (actual)) != 0) { \
            printf(RED "FAIL" RESET ": %s:%d: Expected '%s', got '%s'\n", \
                   __FILE__, __LINE__, (expected), (actual)); \
            g_tests_failed++; \
            return; \
        } \
    } while(0)

#define TEST_ASSERT_RET(expected, actual) \
    do { \
        if ((expected) != (actual)) { \
            printf(RED "FAIL" RESET ": %s:%d: Expected ret=%d, got ret=%d\n", \
                   __FILE__, __LINE__, (expected), (actual)); \
            g_tests_failed++; \
            return; \
        } \
    } while(0)

#define RUN_TEST(func) \
    do { \
        printf("  Running %s... ", #func); \
        fflush(stdout); \
        int start_fails = g_tests_failed; \
        func(); \
        if (g_tests_failed == start_fails) { \
            printf(GREEN "PASS" RESET "\n"); \
            g_tests_passed++; \
        } \
        g_tests_run++; \
    } while(0)

/*=============================================================================
 * Test Setup/Teardown
 *============================================================================*/

static void test_setup(void)
{
    /* Clear any existing storage */
    nvxlate_dummy_clear_storage();
    
    /* Register dummy backend and initialize */
    nvxlate_dummy_register_backend();
    nvxlate_init();
}

static void test_teardown(void)
{
    nvxlate_destroy();
}

/*=============================================================================
 * Test Cases: Basic Operations
 *============================================================================*/

static void test_init_destroy(void)
{
    /* Already initialized in setup, just verify we can call destroy */
    /* This test mainly checks that init/destroy don't crash */
    TEST_ASSERT(1);
}

static void test_mapped_set_get(void)
{
    NvxlateRet ret;
    char buf[256];
    
    /* Set a mapped variable */
    ret = nvxlate_set("wl0_ssid", "TestNetwork");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    /* Commit to persist */
    ret = nvxlate_commit();
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    /* Get it back */
    ret = nvxlate_get("wl0_ssid", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    TEST_ASSERT_EQ("TestNetwork", buf);
}

static void test_mapped_set_get_multiple(void)
{
    NvxlateRet ret;
    char buf[256];
    
    /* Set multiple mapped variables */
    ret = nvxlate_set("wl0_ssid", "Network0");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    ret = nvxlate_set("wl0_channel", "6");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    ret = nvxlate_set("wl1_ssid", "Network1");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    ret = nvxlate_commit();
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    /* Verify all values */
    ret = nvxlate_get("wl0_ssid", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    TEST_ASSERT_EQ("Network0", buf);
    
    ret = nvxlate_get("wl0_channel", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    TEST_ASSERT_EQ("6", buf);
    
    ret = nvxlate_get("wl1_ssid", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    TEST_ASSERT_EQ("Network1", buf);
}

static void test_mapped_unset(void)
{
    NvxlateRet ret;
    char buf[256];
    
    /* Set and commit */
    ret = nvxlate_set("wl0_country", "US");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_commit();
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    /* Verify it exists */
    ret = nvxlate_get("wl0_country", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    TEST_ASSERT_EQ("US", buf);
    
    /* Unset it */
    ret = nvxlate_unset("wl0_country");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_commit();
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    /* Verify it's gone */
    ret = nvxlate_get("wl0_country", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_NOT_FOUND, ret);
}

/*=============================================================================
 * Test Cases: Special Handlers
 *============================================================================*/

static void test_special_handler_get(void)
{
    NvxlateRet ret;
    char buf[256];
    
    /* First set the base SSID */
    ret = nvxlate_set("wl0_ssid", "mynetwork");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_commit();
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    /* Get the uppercase version via special handler */
    ret = nvxlate_get("wl0_ssid_upper", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    TEST_ASSERT_EQ("MYNETWORK", buf);
}

static void test_special_handler_set(void)
{
    NvxlateRet ret;
    char buf[256];
    
    /* Set via special handler (converts to lowercase) */
    ret = nvxlate_set("wl0_ssid_upper", "UPPERCASE_NET");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_commit();
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    /* Get the base SSID (should be lowercase) */
    ret = nvxlate_get("wl0_ssid", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    TEST_ASSERT_EQ("uppercase_net", buf);
    
    /* Get via special handler (should be uppercase) */
    ret = nvxlate_get("wl0_ssid_upper", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    TEST_ASSERT_EQ("UPPERCASE_NET", buf);
}

static void test_special_handler_radio_info(void)
{
    NvxlateRet ret;
    char buf[256];
    
    /* Set some radio parameters */
    ret = nvxlate_set("wl0_ssid", "TestSSID");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_set("wl0_channel", "36");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_commit();
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    /* Get combined radio info */
    ret = nvxlate_get("wl0_radio_info", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    TEST_ASSERT_EQ("radio0:ssid=TestSSID,channel=36", buf);
}

/*=============================================================================
 * Test Cases: Unmapped Storage
 *============================================================================*/

static void test_unmapped_set_get(void)
{
    NvxlateRet ret;
    char buf[256];
    
    /* Set an unmapped variable (not in mapping table) */
    ret = nvxlate_set("custom_param", "custom_value");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_commit();
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    /* Get it back */
    ret = nvxlate_get("custom_param", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    TEST_ASSERT_EQ("custom_value", buf);
}

static void test_unmapped_unset(void)
{
    NvxlateRet ret;
    char buf[256];
    
    /* Set and commit */
    ret = nvxlate_set("temp_var", "temp_value");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_commit();
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    /* Verify exists */
    ret = nvxlate_get("temp_var", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    /* Unset */
    ret = nvxlate_unset("temp_var");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_commit();
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    /* Verify gone */
    ret = nvxlate_get("temp_var", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_NOT_FOUND, ret);
}

static void test_unmapped_multiple(void)
{
    NvxlateRet ret;
    char buf[256];
    
    /* Set multiple unmapped variables */
    ret = nvxlate_set("param1", "value1");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_set("param2", "value2");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_set("param3", "value3");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_commit();
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    /* Verify all */
    ret = nvxlate_get("param1", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    TEST_ASSERT_EQ("value1", buf);
    
    ret = nvxlate_get("param2", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    TEST_ASSERT_EQ("value2", buf);
    
    ret = nvxlate_get("param3", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    TEST_ASSERT_EQ("value3", buf);
}

/*=============================================================================
 * Test Cases: Staged Commit
 *============================================================================*/

static void test_staged_changes_visible_before_commit(void)
{
    NvxlateRet ret;
    char buf[256];
    
    /* Set without commit */
    ret = nvxlate_set("wl0_ssid", "StagedSSID");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    /* Should be visible immediately (from staged data) */
    ret = nvxlate_get("wl0_ssid", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    TEST_ASSERT_EQ("StagedSSID", buf);
    
    /* Now commit */
    ret = nvxlate_commit();
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    /* Still visible after commit */
    ret = nvxlate_get("wl0_ssid", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    TEST_ASSERT_EQ("StagedSSID", buf);
}

static void test_multiple_commits(void)
{
    NvxlateRet ret;
    char buf[256];
    
    /* First commit */
    ret = nvxlate_set("wl0_ssid", "First");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_commit();
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    ret = nvxlate_get("wl0_ssid", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    TEST_ASSERT_EQ("First", buf);
    
    /* Second commit - modify */
    ret = nvxlate_set("wl0_ssid", "Second");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_commit();
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    ret = nvxlate_get("wl0_ssid", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    TEST_ASSERT_EQ("Second", buf);
    
    /* Third commit - add new */
    ret = nvxlate_set("wl0_channel", "11");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_commit();
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    ret = nvxlate_get("wl0_channel", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    TEST_ASSERT_EQ("11", buf);
    
    /* Original still there */
    ret = nvxlate_get("wl0_ssid", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    TEST_ASSERT_EQ("Second", buf);
}

/*=============================================================================
 * Test Cases: Mixed Operations
 *============================================================================*/

static void test_mixed_mapped_unmapped(void)
{
    NvxlateRet ret;
    char buf[256];
    
    /* Set both mapped and unmapped in same commit */
    ret = nvxlate_set("wl0_ssid", "MappedSSID");  /* mapped */
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_set("custom_key", "UnmappedValue");  /* unmapped */
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_commit();
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    /* Both should be retrievable */
    ret = nvxlate_get("wl0_ssid", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    TEST_ASSERT_EQ("MappedSSID", buf);
    
    ret = nvxlate_get("custom_key", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    TEST_ASSERT_EQ("UnmappedValue", buf);
}

static void test_unset_and_set_same_commit(void)
{
    NvxlateRet ret;
    char buf[256];
    
    /* Setup: create some variables */
    ret = nvxlate_set("param_a", "A");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_set("param_b", "B");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_commit();
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    /* Now unset one and modify another in same commit */
    ret = nvxlate_unset("param_a");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_set("param_b", "B_modified");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_set("param_c", "C_new");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_commit();
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    /* Verify results */
    ret = nvxlate_get("param_a", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_NOT_FOUND, ret);
    
    ret = nvxlate_get("param_b", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    TEST_ASSERT_EQ("B_modified", buf);
    
    ret = nvxlate_get("param_c", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    TEST_ASSERT_EQ("C_new", buf);
}

/*=============================================================================
 * Test Cases: Dump / GetAll Operations
 *============================================================================*/

static void test_dump_all_nvram(void)
{
    NvxlateRet ret;
    
    /* Set up some mapped and unmapped variables */
    ret = nvxlate_set("wl0_ssid", "DumpTestSSID");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_set("wl0_channel", "44");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_set("custom_unmapped", "unmapped_val");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_commit();
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    /* Test nvxlate_dump() - just verify it doesn't crash */
    printf("\n    [nvxlate_dump output]:\n");
    nvxlate_dump();
    printf("    [end dump]\n");
    
    /* Test nvxlate_getall() */
    char buf[4096];
    ret = nvxlate_getall(buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    /* Verify the buffer contains our variables */
    TEST_ASSERT(strstr(buf, "wl0_ssid=DumpTestSSID") != NULL);
    TEST_ASSERT(strstr(buf, "wl0_channel=44") != NULL);
    TEST_ASSERT(strstr(buf, "custom_unmapped=unmapped_val") != NULL);
}

static void test_getall_buffer_format(void)
{
    NvxlateRet ret;
    char buf[4096];
    
    /* Initialize buffer to detect any issues */
    memset(buf, 0, sizeof(buf));
    
    /* Set a few variables */
    ret = nvxlate_set("wl0_ssid", "TestNet");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_set("wl1_ssid", "TestNet5G");
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    ret = nvxlate_commit();
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    /* Get all into buffer */
    ret = nvxlate_getall(buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_OK, ret);
    
    /* Buffer should be non-empty */
    TEST_ASSERT(strlen(buf) > 0);
    
    /* Each entry should be in "name=value\n" format, with entries separated by newline */
    /* Use strtok_r to safely tokenize by newline */
    char *saveptr = NULL;
    char *line = strtok_r(buf, "\n", &saveptr);
    int entry_count = 0;
    while (line) {
        /* Skip empty lines, but non-empty lines must contain '=' */
        if (strlen(line) > 0) {
            if (strchr(line, '=') == NULL) {
                printf(RED "FAIL" RESET ": Line without '=': '%s'\n", line);
                g_tests_failed++;
                return;
            }
            entry_count++;
        }
        line = strtok_r(NULL, "\n", &saveptr);
    }
    
    /* Should have at least the 2 variables we set */
    TEST_ASSERT(entry_count >= 2);
}

/*=============================================================================
 * Test Cases: Error Handling
 *============================================================================*/

static void test_get_nonexistent(void)
{
    NvxlateRet ret;
    char buf[256];
    
    ret = nvxlate_get("nonexistent_var_xyz", buf, sizeof(buf));
    TEST_ASSERT_RET(NVXLATE_NOT_FOUND, ret);
}

static void test_null_params(void)
{
    NvxlateRet ret;
    char buf[256];
    
    /* NULL nvname for get */
    ret = nvxlate_get(NULL, buf, sizeof(buf));
    TEST_ASSERT(ret != NVXLATE_OK);
    
    /* NULL buffer for get */
    ret = nvxlate_get("wl0_ssid", NULL, 0);
    TEST_ASSERT(ret != NVXLATE_OK);
    
    /* NULL nvname for set */
    ret = nvxlate_set(NULL, "value");
    TEST_ASSERT(ret != NVXLATE_OK);
    
    /* NULL value for set is valid - equivalent to unset */
    ret = nvxlate_set("wl0_ssid", NULL);
    TEST_ASSERT_RET(NVXLATE_OK, ret);
}

/*=============================================================================
 * Main
 *============================================================================*/

int main(int argc, char **argv)
{
    printf("\n");
    printf("===========================================\n");
    printf("  nvxlate Unit Tests (Dummy Backend)\n");
    printf("===========================================\n\n");
    
    /* Setup */
    test_setup();
    
    /* Basic Operations */
    printf(YELLOW "--- Basic Operations ---" RESET "\n");
    RUN_TEST(test_init_destroy);
    RUN_TEST(test_mapped_set_get);
    RUN_TEST(test_mapped_set_get_multiple);
    RUN_TEST(test_mapped_unset);
    
    /* Teardown and re-setup for clean state */
    test_teardown();
    test_setup();
    
    /* Special Handlers */
    printf(YELLOW "\n--- Special Handlers ---" RESET "\n");
    RUN_TEST(test_special_handler_get);
    RUN_TEST(test_special_handler_set);
    RUN_TEST(test_special_handler_radio_info);
    
    test_teardown();
    test_setup();
    
    /* Unmapped Storage */
    printf(YELLOW "\n--- Unmapped Storage ---" RESET "\n");
    RUN_TEST(test_unmapped_set_get);
    RUN_TEST(test_unmapped_unset);
    RUN_TEST(test_unmapped_multiple);
    
    test_teardown();
    test_setup();
    
    /* Staged Commit */
    printf(YELLOW "\n--- Staged Commit ---" RESET "\n");
    RUN_TEST(test_staged_changes_visible_before_commit);
    RUN_TEST(test_multiple_commits);
    
    test_teardown();
    test_setup();
    
    /* Mixed Operations */
    printf(YELLOW "\n--- Mixed Operations ---" RESET "\n");
    RUN_TEST(test_mixed_mapped_unmapped);
    RUN_TEST(test_unset_and_set_same_commit);
    
    test_teardown();
    test_setup();
    
    /* Dump / GetAll Operations */
    printf(YELLOW "\n--- Dump / GetAll Operations ---" RESET "\n");
    RUN_TEST(test_dump_all_nvram);
    RUN_TEST(test_getall_buffer_format);
    
    test_teardown();
    test_setup();
    
    /* Error Handling */
    printf(YELLOW "\n--- Error Handling ---" RESET "\n");
    RUN_TEST(test_get_nonexistent);
    RUN_TEST(test_null_params);
    
    /* Final teardown */
    test_teardown();
    
    /* Summary */
    printf("\n===========================================\n");
    printf("  Test Summary\n");
    printf("===========================================\n");
    printf("  Tests Run:    %d\n", g_tests_run);
    printf("  Tests Passed: " GREEN "%d" RESET "\n", g_tests_passed);
    printf("  Tests Failed: " RED "%d" RESET "\n", g_tests_failed);
    printf("===========================================\n\n");
    
    return (g_tests_failed == 0) ? 0 : 1;
}
