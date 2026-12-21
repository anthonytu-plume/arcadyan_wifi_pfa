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
 * @file nvxlate_api.c
 * @brief Common API implementation for NVRAM translation
 *
 * This module implements the upper layer API that is common across all
 * backends. It handles staged changes and delegates to the conversion
 * layer for backend-specific operations.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
#include "nvxlate_api.h"
#include "nvxlate_conv.h"
#include "nvxlate_backend.h"
#include "staged.h"
#include "bcm_ulog.h"

#define NVXLATE_BACKEND_LIB "libnvram_backend.so"

/* Global staged info */
static StagedInfo *g_staged_info = NULL;

/* Handle from dlopen of the backend plugin */
static void *g_backend_handle = NULL;

/* Default staged file path */
#define NVXLATE_DEFAULT_STAGED_FILE "/tmp/nvm_staged"

/**
 * Load the backend plugin via dlopen.  The backend shared library is
 * expected to be a symlink named NVXLATE_BACKEND_LIB that points to
 * the actual implementation (e.g. libnvramodl.so).  The library's
 * constructor calls nvxlate_register_backend() to register itself.
 */
static void nvxlate_load_backend_plugin(void)
{
    if (nvxlate_get_backend())
        return;

    g_backend_handle = dlopen(NVXLATE_BACKEND_LIB, RTLD_NOW | RTLD_GLOBAL);
    if (!g_backend_handle)
    {
        bcmuLog_notice("No backend plugin (%s): %s",
                       NVXLATE_BACKEND_LIB, dlerror());
        return;
    }

    if (!nvxlate_get_backend())
        bcmuLog_error("Backend plugin loaded but did not register!");
}

/*=============================================================================
 * Initialization / Cleanup
 *============================================================================*/

NvxlateRet nvxlate_init(void)
{
    const NvxlateBackendOps *be;
    NvxlateRet ret;

    /* Load backend plugin if no backend has been registered yet */
    nvxlate_load_backend_plugin();

    be = nvxlate_get_backend();

    /* Initialize staged file */
    if (g_staged_info == NULL)
    {
        g_staged_info = staged_init(NVXLATE_DEFAULT_STAGED_FILE);
        if (g_staged_info == NULL)
        {
            bcmuLog_error("Failed to initialize staged file %s", NVXLATE_DEFAULT_STAGED_FILE);
            return NVXLATE_GENERIC_ERROR;
        }
    }

    /* Initialize backend */
    if (be && be->init)
    {
        ret = be->init();
        if (ret != NVXLATE_OK)
        {
            bcmuLog_error("Failed to initialize backend");
            staged_free(g_staged_info);
            g_staged_info = NULL;
            return ret;
        }
    }

    return NVXLATE_OK;
}

void nvxlate_destroy(void)
{
    const NvxlateBackendOps *be = nvxlate_get_backend();

    if (g_staged_info != NULL)
    {
        staged_free(g_staged_info);
        g_staged_info = NULL;
    }

    /* Cleanup backend */
    if (be && be->cleanup)
    {
        be->cleanup();
    }

    if (g_backend_handle)
    {
        dlclose(g_backend_handle);
        g_backend_handle = NULL;
    }
}

/*=============================================================================
 * Set / Get / Unset Operations
 *============================================================================*/

NvxlateRet nvxlate_set(const char *nvname, const char *value)
{
    if (nvname == NULL)
    {
        bcmuLog_error("Invalid parameter!");
        return NVXLATE_INVALID_PARAM;
    }

    if (g_staged_info == NULL)
    {
        bcmuLog_error("Staged file not initialized!");
        return NVXLATE_GENERIC_ERROR;
    }

    StagedRet ret = staged_set(g_staged_info, nvname, value);
    return (ret == STAGED_OK) ? NVXLATE_OK : NVXLATE_GENERIC_ERROR;
}

NvxlateRet nvxlate_set_multi(const staged_tuple_t *tuples, int count)
{
    if (tuples == NULL || count <= 0)
    {
        bcmuLog_error("Invalid parameter!");
        return NVXLATE_INVALID_PARAM;
    }

    if (g_staged_info == NULL)
    {
        bcmuLog_error("Staged file not initialized!");
        return NVXLATE_GENERIC_ERROR;
    }

    StagedRet ret = staged_set_multi(g_staged_info, tuples, count);
    return (ret == STAGED_OK) ? NVXLATE_OK : NVXLATE_GENERIC_ERROR;
}

NvxlateRet nvxlate_unset(const char *nvname)
{
    /* Unset is implemented as set with NULL value */
    return nvxlate_set(nvname, NULL);
}

NvxlateRet nvxlate_get(const char *nvname, char *value, size_t size)
{
    StagedRet sr;

    if (!nvname || !value || size == 0)
    {
        bcmuLog_error("Invalid parameter!");
        return NVXLATE_INVALID_PARAM;
    }

    if (!g_staged_info)
    {
        bcmuLog_error("Staged file not initialized!");
        return NVXLATE_GENERIC_ERROR;
    }

    /* 1. Check staged (uncommitted changes) first */
    sr = staged_get(g_staged_info, nvname, value, size);
    if (sr == STAGED_OK)
    {
        return NVXLATE_OK;
    }
    if (sr == STAGED_NULL_ENTRY)
    {
        /* Variable was unset in staged */
        return NVXLATE_NOT_FOUND;
    }

    /* 2. Not in staged, query backend via conv layer */
    if (sr == STAGED_NOT_FOUND)
    {
        return nvxlate_conv_get(nvname, value, size);
    }

    return NVXLATE_GENERIC_ERROR;
}

/*=============================================================================
 * Commit Operations
 *============================================================================*/

/* Forward declarations for internal functions */
static int nvxlate_prepare_staged_commit(void *data __attribute__((unused)));
static int nvxlate_staged_foreach(const char *nvname, const char *value, void *data);
static int nvxlate_apply_staged_commit(void *data __attribute__((unused)));
static int nvxlate_cleanup_staged_commit(void *data __attribute__((unused)));

NvxlateRet nvxlate_commit(void)
{
    StagedRet ret;

    if (!g_staged_info)
    {
        bcmuLog_error("Staged file not initialized!");
        return NVXLATE_GENERIC_ERROR;
    }

    ret = staged_commit(g_staged_info,
                        &nvxlate_prepare_staged_commit,
                        &nvxlate_staged_foreach,
                        &nvxlate_apply_staged_commit,
                        &nvxlate_cleanup_staged_commit,
                        NULL);

    return (ret == STAGED_OK) ? NVXLATE_OK : NVXLATE_GENERIC_ERROR;
}

/* Prepare phase: load current state from backend */
static int nvxlate_prepare_staged_commit(void *data __attribute__((unused)))
{
    NvxlateRet ret = nvxlate_conv_prepare_save();
    return (ret == NVXLATE_OK) ? 0 : -1;
}

/* Apply phase: process each staged change */
static int nvxlate_staged_foreach(const char *nvname, const char *value, void *data __attribute__((unused)))
{
    NvxlateRet ret;

    if (value == NULL)
    {
        /* Unset operation */
        ret = nvxlate_conv_unset(nvname);
    }
    else
    {
        /* Set operation */
        ret = nvxlate_conv_set(nvname, value);
    }

    return (ret == NVXLATE_OK) ? 0 : -1;
}

/* Commit phase: write all changes to backend */
static int nvxlate_apply_staged_commit(void *data __attribute__((unused)))
{
    NvxlateRet ret = nvxlate_conv_apply_save();
    return (ret == NVXLATE_OK) ? 0 : -1;
}

/* Cleanup phase: release what prepare loaded, regardless of apply's result */
static int nvxlate_cleanup_staged_commit(void *data __attribute__((unused)))
{
    NvxlateRet ret = nvxlate_conv_cleanup_save();
    return (ret == NVXLATE_OK) ? 0 : -1;
}

/*=============================================================================
 * Migration
 *============================================================================*/

NvxlateRet nvxlate_migrate(void)
{
    if (!g_staged_info)
    {
        bcmuLog_error("Staged file not initialized!");
        return NVXLATE_GENERIC_ERROR;
    }

    return nvxlate_conv_migrate();
}

/*=============================================================================
 * Pending Check
 *============================================================================*/

NvxlateRet nvxlate_pending(bool *pending)
{
    StagedRet sr;
    unsigned char ubool_pending;

    if (!pending)
    {
        bcmuLog_error("Invalid parameter!");
        return NVXLATE_INVALID_PARAM;
    }

    if (!g_staged_info)
    {
        bcmuLog_error("g_staged_info is NULL!");
        return NVXLATE_GENERIC_ERROR;
    }

    sr = staged_pending(g_staged_info, &ubool_pending);
    if (sr == STAGED_OK)
    {
        *pending = (ubool_pending != 0);
        return NVXLATE_OK;
    }

    return NVXLATE_GENERIC_ERROR;
}

/*=============================================================================
 * Dump / GetAll Operations
 *============================================================================*/
typedef struct nvram_dump_context {
    json_object *unset_list;
    FILE *stream;
}NvramDumpContext;

/* Helper for print_nvram callback */
static int print_nvram(const char *nvname, const char *value, void *data)
{
    FILE *fp = (FILE *)data;
    if (nvname && value)
    {
        if (fp)
        {
            fprintf(fp, "%s=%s\n", nvname, value);
        }
        else
        {
            printf("%s=%s\n", nvname, value);
        }
    }
    return 0;
}

/* Helper for filter_print_nvram callback - skip staged entries */
static int filter_print_nvram(const char *nvname, const char *value, void *data)
{
    NvramDumpContext *context = (NvramDumpContext *)data;

    if (context == NULL)
    {
        return 0;
    }

    /* Skip if in staged list (already printed) */
    if (staged_name_exist(g_staged_info, nvname))
    {
        return 0;
    }

    /* Skip if in unset list */
    if (context->unset_list != NULL)
    {
        UBOOL8 exist = FALSE;
        char *val = nvc_list_get_from_jlist(context->unset_list, nvname, &exist);

        if (val != NULL)
        {
            free(val);
        }
        if (exist)
        {
            return 0;
        }
    }

    return print_nvram(nvname, value, context->stream);
}

void nvxlate_dump(void)
{
    NvxlateRet ret;
    NvramDumpContext context = {0};

    if (!g_staged_info)
    {
        bcmuLog_error("Staged file not initialized!");
        return;
    }

    /* Dump staged entries first */
    staged_dump(g_staged_info, &print_nvram, NULL);

    /* Load the unset_list here to avoid multiple load for each nvname. */
    const NvxlateBackendOps *be = nvxlate_get_backend();
    if (be && be->unset_load)
    {
        ret = be->unset_load(&context.unset_list);
        if (ret != NVXLATE_OK)
        {
            bcmuLog_error("Failed to load unset_list!");
        }
    }

    /* Dump backend entries (filtered using unset_list) */
    nvxlate_conv_foreach(&filter_print_nvram, &context);

    if (context.unset_list != NULL)
    {
        json_object_put(context.unset_list);
    }
}

NvxlateRet nvxlate_getall(char *buf, size_t size)
{
    NvramDumpContext context = {0};
    size_t buff_size;
    char *buff_ptr = NULL;

    if (!buf || size == 0)
    {
        bcmuLog_error("Invalid parameter!");
        return NVXLATE_INVALID_PARAM;
    }

    if (!g_staged_info)
    {
        bcmuLog_error("Staged file not initialized!");
        return NVXLATE_GENERIC_ERROR;
    }

    context.stream = open_memstream(&buff_ptr, &buff_size);
    if (context.stream == NULL)
    {
        bcmuLog_error("Failed to open memory stream!");
        return NVXLATE_GENERIC_ERROR;
    }

    /* Dump staged entries */
    staged_dump(g_staged_info, &print_nvram, (void *)context.stream);

    /* Load the unset_list here to avoid multiple load for each nvname. */
    const NvxlateBackendOps *be = nvxlate_get_backend();
    if (be && be->unset_load)
    {
        NvxlateRet ret;
        ret = be->unset_load(&context.unset_list);
        if (ret != NVXLATE_OK)
        {
            bcmuLog_error("Failed to load unset_list! ret=%d", ret);
        }
    }

    /* Dump backend entries (filtered) */
    nvxlate_conv_foreach(&filter_print_nvram, &context);

    if (context.unset_list != NULL)
    {
        json_object_put(context.unset_list);
    }

    fflush(context.stream);
    fclose(context.stream);

    if (buff_ptr)
    {
        strncpy(buf, buff_ptr, (buff_size > size) ? size : buff_size);
        buf[size - 1] = '\0';
        free(buff_ptr);
    }
    else
    {
        buf[0] = '\0';
    }

    return NVXLATE_OK;
}

/*=============================================================================
 * Staged Info Access (for backends that need it)
 *============================================================================*/

StagedInfo *nvxlate_get_staged_info(void)
{
    return g_staged_info;
}
