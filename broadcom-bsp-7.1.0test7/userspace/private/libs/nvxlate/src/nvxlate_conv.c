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
 * @file nvxlate_conv.c
 * @brief Common conversion layer implementation
 *
 * This module implements the priority-based conversion logic:
 *
 * GET priority:
 *   0. Unset list (return NOT_FOUND if present)
 *   1. Special handlers (complex multi-field mappings)
 *   2. Mapped parameters (1:1 mappings)
 *   3. Unmapped storage (catch-all)
 *
 * SET priority:
 *   0. Remove from unset list (re-enable)
 *   1. Special handlers
 *   2. Mapped parameters
 *   3. Unmapped storage
 *
 * UNSET behavior:
 *   - Special handlers: Add to unset list
 *   - Mapped parameters: Delete from backend or add to unset list
 *   - Unmapped: Delete from unmapped storage
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nvxlate_conv.h"
#include "nvxlate_backend.h"
#include "nvc.h"
#include "bcm_ulog.h"

/*
 * In-memory lists (loaded on prepare, mutated in place for every staged
 * nvram in the commit, saved/freed on commit -- see nvxlate_conv_prepare_save()/
 * nvxlate_conv_apply_save()/nvxlate_conv_cleanup_save()), so that committing
 * N staged nvram changes costs one parse + one serialize instead of N.
 */
static json_object *g_unmapped_list = NULL;
static json_object *g_unset_list = NULL;

/*=============================================================================
 * Get Operation
 *============================================================================*/

NvxlateRet nvxlate_conv_get(const char *nvname, char *value, size_t size)
{
    const NvxlateBackendOps *be = nvxlate_get_backend();
    NvxlateRet ret = NVXLATE_NOT_FOUND;
    json_object *unset_list = NULL;
    json_object *unmapped_list = NULL;

    if (!be)
    {
        bcmuLog_error("%s: no backend registered", __FUNCTION__);
        return NVXLATE_GENERIC_ERROR;
    }

    /* Reload backend context if needed */
    if (be->reload_if_needed)
    {
        ret = be->reload_if_needed();
        if (ret != NVXLATE_OK)
        {
            bcmuLog_error("%s: reload_if_needed failed for nvname=%s, ret=%d", __FUNCTION__, nvname, ret);
            return ret;
        }
    }

    /* Load unset list for checking */
    if (be->unset_load)
    {
        ret = be->unset_load(&unset_list);
        if (ret != NVXLATE_OK)
        {
            goto exit;
        }
    }

    /* PRIORITY 0: Check unset list */
    if (be->unset_get && unset_list)
    {
        ret = be->unset_get(unset_list, nvname);
        if (ret == NVXLATE_OK)
        {
            /* Variable is in unset list, return NOT_FOUND */
            ret = NVXLATE_NOT_FOUND;
            goto exit;
        }
    }

    /* PRIORITY 1: Special handlers */
    if (be->special_get)
    {
        ret = be->special_get(nvname, value, size);
        if (ret != NVXLATE_NOT_FOUND)
        {
            goto exit;
        }
    }

    /* PRIORITY 2: Mapped parameters */
    if (be->mapped_get)
    {
        ret = be->mapped_get(nvname, value, size);
        if (ret != NVXLATE_NOT_FOUND)
        {
            goto exit;
        }
    }

    /* PRIORITY 3: Unmapped storage */
    if (be->unmapped_load && be->unmapped_get)
    {
        ret = be->unmapped_load(&unmapped_list);
        if (ret == NVXLATE_OK && unmapped_list)
        {
            ret = be->unmapped_get(unmapped_list, nvname, value, size);
        }
    }

exit:
    if (unset_list)
    {
        json_object_put(unset_list);
    }
    if (unmapped_list)
    {
        json_object_put(unmapped_list);
    }
    return ret;
}

/*=============================================================================
 * Set Operation
 *============================================================================*/

NvxlateRet nvxlate_conv_set(const char *nvname, const char *value)
{
    const NvxlateBackendOps *be = nvxlate_get_backend();
    NvxlateRet ret;

    if (!be)
    {
        bcmuLog_error("%s: no backend registered", __FUNCTION__);
        return NVXLATE_GENERIC_ERROR;
    }

    /* STEP 0: Remove from unset list if present (re-enable) */
    if (be->unset_del && g_unset_list)
    {
        be->unset_del(g_unset_list, nvname);
    }

    /* PRIORITY 1: Special handlers */
    if (be->special_set)
    {
        ret = be->special_set(nvname, value);
        if (ret != NVXLATE_NOT_FOUND)
        {
            if (ret != NVXLATE_OK)
            {
                bcmuLog_error("%s: Failed to set %s=%s, ret=%d", __FUNCTION__, nvname, value, ret);
            }
            return ret;
        }
        /* Fall through */
    }

    /* PRIORITY 2: Mapped parameters */
    if (be->mapped_set)
    {
        ret = be->mapped_set(nvname, value);
        if (ret != NVXLATE_NOT_FOUND)
        {
            if (ret != NVXLATE_OK)
            {
                bcmuLog_error("%s: Failed to set %s=%s, ret=%d", __FUNCTION__, nvname, value, ret);
            }
            return ret;
        }
        /* Fall through */
    }

    /* PRIORITY 3: Unmapped storage */
    if (be->unmapped_set)
    {
        /* g_unmapped_list should be prepared in nvxlate_conv_prepare_save();
         * create it lazily if this is the first unmapped entry of the commit. */
        if (!g_unmapped_list)
        {
            g_unmapped_list = json_object_new_object();
        }
        ret = be->unmapped_set(g_unmapped_list, nvname, value);
        if (ret != NVXLATE_OK)
        {
            bcmuLog_error("%s: unmapped_set failed for nvname=%s, ret=%d", __FUNCTION__, nvname, ret);
        }
        return ret;
    }

    bcmuLog_error("%s: no handler found for nvname=%s", __FUNCTION__, nvname);
    return NVXLATE_GENERIC_ERROR;
}

/* Unset Operation. This function should only be called after nvxlate_conv_prepare_save() has been called.
 * Because this function will assume the g_unmapped_list and g_unset_list have been properly loaded.
 */

NvxlateRet nvxlate_conv_unset(const char *nvname)
{
    const NvxlateBackendOps *be = nvxlate_get_backend();
    NvxlateRet ret;

    if (!be)
    {
        bcmuLog_error("%s: no backend registered", __FUNCTION__);
        return NVXLATE_GENERIC_ERROR;
    }

    /* PRIORITY 1: Check if it's a special handler */
    if (be->special_unset)
    {
        ret = be->special_unset(nvname);
        if (ret != NVXLATE_NOT_FOUND)
        {
            bcmuLog_notice("special_unset %s returns %d", nvname, ret);
            return ret;
        }
    }

    /* PRIORITY 2: Check if it has a normal mapping */
    if (be->mapped_is_mapped && be->mapped_is_mapped(nvname))
    {
        /* Mapped: Delete from backend or add to unset list */
        if (be->mapped_unset)
        {
            ret = be->mapped_unset(nvname);
            if (ret == NVXLATE_OK)
            {
                return NVXLATE_OK;
            }
        }
        /* If mapped_unset failed or doesn't exist, add to unset list */
        if (be->unset_add && g_unset_list)
        {
            be->unset_add(g_unset_list, nvname);
        }
        return NVXLATE_OK;
    }

    /* PRIORITY 3: Unmapped - delete from unmapped storage */
    if (be->unmapped_unset)
    {
        /* g_unmapped_list should be prepared in nvxlate_conv_prepare_save(), but it could be NULL */
        if (!g_unmapped_list)
        {
            return NVXLATE_OK;
        }
        ret = be->unmapped_unset(g_unmapped_list, nvname);
        return ret;
    }

    return NVXLATE_OK;
}

/*=============================================================================
 * Transaction Operations
 *============================================================================*/

NvxlateRet nvxlate_conv_prepare_save(void)
{
    const NvxlateBackendOps *be = nvxlate_get_backend();
    NvxlateRet ret;

    if (!be)
    {
        bcmuLog_error("%s: no backend registered", __FUNCTION__);
        return NVXLATE_GENERIC_ERROR;
    }

    /* Reload backend context if needed */
    if (be->reload_if_needed)
    {
        ret = be->reload_if_needed();
        if (ret != NVXLATE_OK)
        {
            bcmuLog_error("%s: reload_if_needed failed, ret=%d", __FUNCTION__, ret);
            goto error;
        }
    }

    /* Load unmapped list */
    if (be->unmapped_load)
    {
        ret = be->unmapped_load(&g_unmapped_list);
        if (ret != NVXLATE_OK)
        {
            bcmuLog_error("%s: unmapped_load failed, ret=%d", __FUNCTION__, ret);
            goto error;
        }
    }

    /* Load unset list */
    if (be->unset_load)
    {
        ret = be->unset_load(&g_unset_list);
        if (ret != NVXLATE_OK)
        {
            bcmuLog_error("%s: unset_load failed, ret=%d", __FUNCTION__, ret);
            goto error;
        }
    }

    return NVXLATE_OK;

error:
    if (g_unmapped_list)
    {
        json_object_put(g_unmapped_list);
        g_unmapped_list = NULL;
    }
    if (g_unset_list)
    {
        json_object_put(g_unset_list);
        g_unset_list = NULL;
    }
    return ret;
}

/*
 * Commit the staged changes to the backend. Does not free g_unmapped_list/
 * g_unset_list -- see nvxlate_conv_cleanup_save(), which always runs after
 * this regardless of the result and must be called exactly once per
 * nvxlate_conv_prepare_save().
 */
NvxlateRet nvxlate_conv_apply_save(void)
{
    const NvxlateBackendOps *be = nvxlate_get_backend();
    NvxlateRet ret = NVXLATE_OK;

    if (!be)
    {
        bcmuLog_error("%s: no backend registered", __FUNCTION__);
        return NVXLATE_GENERIC_ERROR;
    }

    /* Save unmapped list */
    if (be->unmapped_save && g_unmapped_list)
    {
        ret = be->unmapped_save(g_unmapped_list);
        if (ret != NVXLATE_OK)
        {
            bcmuLog_error("%s: unmapped_save failed, ret=%d", __FUNCTION__, ret);
            return ret;
        }
    }

    /* Save unset list */
    if (be->unset_save && g_unset_list)
    {
        ret = be->unset_save(g_unset_list);
        if (ret != NVXLATE_OK)
        {
            bcmuLog_error("%s: unset_save failed, ret=%d", __FUNCTION__, ret);
            return ret;
        }
    }

    /* Commit to backend */
    if (be->commit)
    {
        ret = be->commit();
        if (ret != NVXLATE_OK)
        {
            bcmuLog_error("%s: commit failed, ret=%d", __FUNCTION__, ret);
            return ret;
        }
    }

    return ret;
}

/*
 * Release whatever nvxlate_conv_prepare_save() allocated (g_unmapped_list,
 * g_unset_list). Never talks to the backend, so it's safe to call whether or
 * not nvxlate_conv_apply_save() ran or succeeded.
 */
NvxlateRet nvxlate_conv_cleanup_save(void)
{
    if (g_unmapped_list)
    {
        json_object_put(g_unmapped_list);
        g_unmapped_list = NULL;
    }
    if (g_unset_list)
    {
        json_object_put(g_unset_list);
        g_unset_list = NULL;
    }

    return NVXLATE_OK;
}

/*=============================================================================
 * Iteration
 *============================================================================*/

NvxlateRet nvxlate_conv_foreach(nvxlate_foreach_func func, void *data)
{
    const NvxlateBackendOps *be = nvxlate_get_backend();
    NvxlateRet ret;

    if (!be)
    {
        bcmuLog_error("%s: no backend registered", __FUNCTION__);
        return NVXLATE_GENERIC_ERROR;
    }

    /* Reload backend context if needed */
    if (be->reload_if_needed)
    {
        ret = be->reload_if_needed();
        if (ret != NVXLATE_OK)
        {
            bcmuLog_error("%s: reload_if_needed failed, ret=%d", __FUNCTION__, ret);
            return ret;
        }
    }

    /* Iterate special handlers */
    if (be->special_foreach)
    {
        ret = be->special_foreach(func, data);
        if (ret != NVXLATE_OK)
        {
            bcmuLog_error("%s: special_foreach failed with error %d", __FUNCTION__, ret);
            return ret;
        }
    }

    /* Iterate mapped parameters */
    if (be->mapped_foreach)
    {
        ret = be->mapped_foreach(func, data);
        if (ret != NVXLATE_OK)
        {
            bcmuLog_error("%s: mapped_foreach failed with error %d", __FUNCTION__, ret);
            return ret;
        }
    }

    /* Iterate unmapped storage */
    if (be->unmapped_foreach)
    {
        ret = be->unmapped_foreach(func, data);
        if (ret != NVXLATE_OK)
        {
            bcmuLog_error("%s: unmapped_foreach failed with error %d", __FUNCTION__, ret);
            return ret;
        }
    }

    return NVXLATE_OK;
}

/*=============================================================================
 * Migration
 *============================================================================*/

struct migrate_ctx {
    const NvxlateBackendOps *be;
    json_object *nlist;     /* working copy of the unmapped JSON list */
    bool migrated;          /* set true when at least one entry was migrated */
};

static int conv_migrate_entry(const char *nvname, const char *value, void *data)
{
    struct migrate_ctx *ctx = (struct migrate_ctx *)data;

    if (nvname == NULL || value == NULL)
        return 0;

    if (!ctx->be->mapped_is_mapped(nvname))
        return 0;

    NvxlateRet ret = ctx->be->mapped_set(nvname, value);
    if (ret != NVXLATE_OK)
    {
        bcmuLog_notice("Skipping migration of %s: ret=%d", nvname, ret);
        return 0;
    }

    bcmuLog_notice("Migrated unmapped nvram [%s] to mapped parameter", nvname);

    nvc_list_delete_from_jlist(ctx->nlist, nvname);
    ctx->migrated = true;

    return 0;
}

NvxlateRet nvxlate_conv_migrate(void)
{
    const NvxlateBackendOps *be = nvxlate_get_backend();
    NvxlateRet ret = NVXLATE_OK;

    if (!be)
    {
        bcmuLog_error("%s: no backend registered", __FUNCTION__);
        return NVXLATE_GENERIC_ERROR;
    }

    if (!be->unmapped_load || !be->mapped_is_mapped || !be->mapped_set || !be->unmapped_save || !be->commit)
        return NVXLATE_OK;

    if (be->reload_if_needed)
    {
        ret = be->reload_if_needed();
        if (ret != NVXLATE_OK)
            return ret;
    }

    struct migrate_ctx ctx = { .be = be, .nlist = NULL, .migrated = false };

    ret = be->unmapped_load(&ctx.nlist);
    if (ret != NVXLATE_OK)
    {
        bcmuLog_error("%s: unmapped_load failed, ret=%d", __FUNCTION__, ret);
        return ret;
    }

    if (ctx.nlist == NULL)
        return NVXLATE_OK;

    nvc_list_for_each_jlist(ctx.nlist, conv_migrate_entry, &ctx);

    if (ctx.migrated)
    {
        ret = be->unmapped_save(ctx.nlist);
        if (ret != NVXLATE_OK)
        {
            bcmuLog_error("%s: unmapped_save failed, ret=%d", __FUNCTION__, ret);
            goto exit;
        }

        ret = be->commit();
        if (ret != NVXLATE_OK)
        {
            bcmuLog_error("%s: commit failed, ret=%d", __FUNCTION__, ret);
            goto exit;
        }
    }

exit:
    json_object_put(ctx.nlist);
    return ret;
}

/*=============================================================================
 * Unset List Access
 *============================================================================*/

void nvxlate_conv_add_to_unset_list(const char *nvname)
{
    const NvxlateBackendOps *be = nvxlate_get_backend();

    if (!be || !be->unset_add)
    {
        bcmuLog_error("%s: no backend or unset_add not supported", __FUNCTION__);
        return;
    }

    /* Initialize unset list if needed */
    if (!g_unset_list)
    {
        g_unset_list = json_object_new_object();
        if (!g_unset_list)
        {
            bcmuLog_error("%s: failed to allocate unset_list for nvname=%s", __FUNCTION__, nvname);
            return;
        }
    }

    be->unset_add(g_unset_list, nvname);
}
