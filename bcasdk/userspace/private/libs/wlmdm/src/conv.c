/***********************************************************************
 *
 *  Copyright (c) 2018  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2018:proprietary:standard

 This program is the proprietary software of Broadcom and/or its
 licensors, and may only be used, duplicated, modified or distributed pursuant
 to the terms and conditions of a separate, written license agreement executed
 between you and Broadcom (an "Authorized License").  Except as set forth in
 an Authorized License, Broadcom grants no license (express or implied), right
 to use, or waiver of any kind with respect to the Software, and Broadcom
 expressly reserves all rights in and to the Software and all intellectual
 property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
 NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
 BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

 Except as expressly set forth in the Authorized License,

 1. This program, including its structure, sequence and organization,
    constitutes the valuable trade secrets of Broadcom, and you shall use
    all reasonable efforts to protect the confidentiality thereof, and to
    use this information only in connection with your use of Broadcom
    integrated circuit products.

 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
    AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
    WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
    RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
    ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
    FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
    COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
    TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
    PERFORMANCE OF THE SOFTWARE.

 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
    ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
    INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
    WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
    IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
    OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
    SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
    SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
    LIMITED REMEDY.
:>
 *
 ************************************************************************/

#include <string.h>
#include <stdio.h>
#include <assert.h>

#include "cms_util.h"
#include "cms_phl.h"
#include "cms_lck.h"
#include "cms_mdm.h"
#include "cms_obj.h"
#include "cms_mgm.h"
#include "os_defs.h"
#include "table.h"
#include "wlmdm.h"
#include "nvn.h"
#include "nvc.h"
#include "conv.h"
#include "vmap.h"
#include "scache.h"
#include "cms_helper.h"
#include "special.h"
#include "gen_wlmdm_mapping.h"
#include "genutil_bcmstdlib_s.h"

static UBOOL8 conv_is_mapped(const char *nvname);
static WlmdmRet conv_unset_unmapped(const char *name);
static WlmdmRet conv_unmapped_foreach(nvc_for_each_func for_each_func, void *data);
static WlmdmRet conv_mapped_foreach(nvc_for_each_func instance_func, void *data);
static WlmdmRet conv_get_unset(const char *nvname);
static WlmdmRet conv_add_unset(const char *nvname);
static WlmdmRet conv_del_unset(const char *nvname);

static WlmdmRet fetch_unmapped_list(char **unmapped_list);
static WlmdmRet set_unmapped_list(const char *nlist);
static char* convert_value(MdmParamTypes from, MdmParamTypes to, const char *value);
static WlmdmRet get_nvram_from_pathDesc(const MdmPathDescriptor *pathDesc, const NvmParamMapping *p,
                                     char *value, size_t size);
static WlmdmRet set_unset_list(const char *nlist);
static WlmdmRet fetch_unset_list(char **unset_list);

static ParamTable scache_value_table;
/*
 * Parsed once in conv_prepare_save() and mutated in place by conv_set_unmapped()/
 * conv_unset_unmapped()/conv_add_unset()/conv_del_unset() during a commit, so that
 * committing N staged nvram changes costs one parse + one serialize instead of N.
 * NULL means "not yet fetched from MDM" or "was empty and never touched this commit".
 */
static json_object *unmapped_jlist = NULL;
static json_object *unset_jlist = NULL;

WlmdmRet conv_get(const char *nvname, char *value, size_t size)
{
    WlmdmRet ret;

    ret = conv_get_unset(nvname);
    if (ret == WLMDM_NOT_FOUND)
    {
        ret = special_get(nvname, value, size);
        if (ret == WLMDM_NOT_FOUND)
        {
            ret = conv_get_mapped(nvname, value, size);
            if (ret == WLMDM_NOT_FOUND)
            {
                ret = conv_get_unmapped(nvname, value, size);
            }
        }
    }
    return ret;
}

WlmdmRet conv_set(const char *nvname, const char *value)
{
    WlmdmRet ret;

    conv_del_unset(nvname);

    ret = special_set(nvname, value);
    if (ret == WLMDM_NOT_FOUND)
    {
        ret = conv_set_mapped(nvname, value);
        if (ret == WLMDM_NOT_FOUND)
        {
            ret = conv_set_unmapped(nvname, value);
        }
    }

    return ret;
}

WlmdmRet conv_unset(const char *nvname)
{
    if (special_is_special(nvname) || conv_is_mapped(nvname))
    {
        /* Special and mapped names always compute/read back some value
         * (special_get()/conv_get_mapped() never return NOT_FOUND for a
         * name their table recognizes, and there's no special_unset() to
         * clear the underlying state directly). The unset-list entry is
         * the only way to signal "treat as absent" for either. */
        return conv_add_unset(nvname);
    }

    /* Unmapped: deleting straight from the unmapped-region blob already
     * makes conv_get() fall through to NOT_FOUND, so skip the persistent
     * unset list. Also clean up any stale entry left over from before this
     * fix (or from a prior mapped/special state), so wlssk's defaults.c
     * re-running set_nvram_defaults() every boot self-heals existing
     * devices. */
    conv_del_unset(nvname);
    return conv_unset_unmapped(nvname);
}

WlmdmRet conv_foreach(nvc_for_each_func for_each_func, void *data)
{
    special_foreach(for_each_func, data);
    conv_mapped_foreach(for_each_func, data);
    conv_unmapped_foreach(for_each_func, data);
    return WLMDM_OK;
}

WlmdmRet conv_prepare_save()
{
    WlmdmRet ret;
    char *raw = NULL;

    scache_init(&scache_value_table);

    ret = fetch_unmapped_list(&raw);
    if (ret != WLMDM_OK)
    {
        cmsLog_error("Failed to get unmapped list!");
        return ret;
    }

    cmsLog_debug("unmapped_list=%s", raw ? raw : "NULL");

    if (raw != NULL)
    {
        unmapped_jlist = nvc_list_parse(raw);
        free(raw);
        raw = NULL;
        if (unmapped_jlist == NULL)
        {
            cmsLog_error("Failed to validate unmapped nvlist!");
            return WLMDM_GENERIC_ERROR;
        }
    }

    ret = fetch_unset_list(&raw);
    if (ret != WLMDM_OK)
    {
        cmsLog_error("Failed to get unset list!");
        if (unmapped_jlist != NULL)
        {
            json_object_put(unmapped_jlist);
            unmapped_jlist = NULL;
        }
        return ret;
    }

    if (raw != NULL)
    {
        unset_jlist = nvc_list_parse(raw);
        free(raw);
        if (unset_jlist == NULL)
        {
            cmsLog_error("Failed to validate unset nvlist!");
            if (unmapped_jlist != NULL)
            {
                json_object_put(unmapped_jlist);
                unmapped_jlist = NULL;
            }
            return WLMDM_GENERIC_ERROR;
        }
    }

    return WLMDM_OK;
}

static WlmdmRet apply_scache(PhlSetParamValue_t *list, unsigned int size)
{
    WlmdmRet ret = WLMDM_OK;
    CmsRet cret;
    int retry = 0;

    if (size == 0)
        return ret;

    while ((cret = cmsLck_acquireAllZoneLocksWithBackoffTraced(0, WLMDM_ALL_ZONE_LOCK_TIMEOUT, __FUNCTION__)) != CMSRET_SUCCESS)
    {
        cmsLck_dumpInfo();
        if (++retry > 1)
        {
            cmsLog_error("Failed to acquire MDM zone locks! cret=%d", cret);
            return WLMDM_GENERIC_ERROR;
        }
        sleep(1);
    }

    cret = cmsPhl_setParameterValues(list, size);

    if (cret != CMSRET_SUCCESS)
    {
        ret = WLMDM_GENERIC_ERROR;
        cmsLog_error("failed to apply scache table! cret=%d", cret);
    }
    cmsLck_releaseAllZoneLocksTraced(__FUNCTION__);

    return ret;
}

/*
 * Commit the staged changes to the real backing store (MDM + flash).
 * Does not touch scache_value_table/unmapped_jlist/unset_jlist -- see
 * conv_cleanup_save(), which always runs after this regardless of the
 * result and must be called exactly once per conv_prepare_save().
 */
WlmdmRet conv_apply_save()
{
    WlmdmRet ret = WLMDM_OK;
    CmsRet cret;
    char *unmapped_str = NULL;
    char *unset_str = NULL;

    ret = scache_apply(&scache_value_table, apply_scache);
    if (ret != WLMDM_OK)
    {
        cmsLog_error("Failed to apply all changes to MDM!");
        goto exit;
    }

    if (unmapped_jlist != NULL)
    {
        unmapped_str = nvc_list_object_to_string(unmapped_jlist);
        if (unmapped_str == NULL)
        {
            /* set_unmapped_list(NULL) would be silently treated as "nothing
             * to write" -- don't let a serialize failure masquerade as that. */
            cmsLog_error("Failed to serialize unmapped list!");
            ret = WLMDM_GENERIC_ERROR;
            goto exit;
        }
    }
    ret = set_unmapped_list(unmapped_str);
    if (ret != WLMDM_OK)
    {
        cmsLog_error("Failed to apply unmapped list!");
        goto exit;
    }

    if (unset_jlist != NULL)
    {
        unset_str = nvc_list_object_to_string(unset_jlist);
        if (unset_str == NULL)
        {
            /* set_unset_list(NULL) would be silently treated as "nothing to
             * write" -- don't let a serialize failure masquerade as that. */
            cmsLog_error("Failed to serialize unset list!");
            ret = WLMDM_GENERIC_ERROR;
            goto exit;
        }
    }
    ret = set_unset_list(unset_str);
    if (ret != WLMDM_OK)
    {
        cmsLog_error("Failed to apply unset list!");
        goto exit;
    }

    if ((cret = cmsMgm_saveConfigToFlash()) != CMSRET_SUCCESS)
    {
        cmsLog_error("saveConfigToFlash failed, cret=%d", cret);
        ret = WLMDM_GENERIC_ERROR;
    }

exit:
    free(unmapped_str);
    free(unset_str);
    return ret;
}

/*
 * Release whatever conv_prepare_save() allocated (scache_value_table,
 * unmapped_jlist, unset_jlist). Never writes to the backing store, so it's
 * safe to call whether or not conv_apply_save() ran or succeeded.
 */
WlmdmRet conv_cleanup_save()
{
    scache_free(&scache_value_table);
    if (unmapped_jlist != NULL)
    {
        json_object_put(unmapped_jlist);
        unmapped_jlist = NULL;
    }

    if (unset_jlist != NULL)
    {
        json_object_put(unset_jlist);
        unset_jlist = NULL;
    }
    return WLMDM_OK;
}

static WlmdmRet conv_unmapped_foreach(nvc_for_each_func for_each_func, void *data)
{
    WlmdmRet ret = WLMDM_OK;
    char *nlist = NULL;

    ret = fetch_unmapped_list(&nlist);
    if (ret == WLMDM_OK && nlist != NULL)
    {
        json_object *jlist = nvc_list_parse(nlist);
        if (jlist != NULL)
        {
            nvc_list_for_each_jlist(jlist, for_each_func, data);
            json_object_put(jlist);
        }
        free(nlist);
    }

    return ret;
}

static WlmdmRet mapped_conf_func(const NvmParamMapping *p, nvc_for_each_func instance_func, void *data)
{
    WlmdmRet ret = WLMDM_OK;
    char value[MAX_NVRAM_VALUE_SIZE] = {0};
    char nvname[MAX_NVRAM_NAME_SIZE] = {0};
    int first_index, second_index;
    MdmPathDescriptor pathDesc = {0};
    void *cms_obj;
    CmsRet cret = CMSRET_SUCCESS;
    UBOOL8 need_instances = FALSE;

    assert(p);

    pathDesc.oid = p->pv.oid;
    cmsUtl_strlcpy((char *)&(pathDesc.paramName), p->pv.name, sizeof(pathDesc.paramName));
    INIT_INSTANCE_ID_STACK(&pathDesc.iidStack);
    need_instances = cmsMdm_isPathDescriptorExist(&pathDesc) ? FALSE : TRUE;
    if (need_instances == TRUE)
    {
        /* We need to get all instances for each oid found in the table */
        while (cret == CMSRET_SUCCESS)
        {
            cret = cmsObj_getNextFlags(pathDesc.oid, &pathDesc.iidStack, OGF_NO_VALUE_UPDATE, &cms_obj);
            if (cret != CMSRET_SUCCESS)
            {
                break;
            }
            /* We only need the iidStack here. So free cms_obj immediately. */
            cmsObj_free((void **)&cms_obj);
            ret = get_nvram_from_pathDesc(&pathDesc, p, (char *)&value, sizeof(value));
            if (ret != WLMDM_OK)
            {
                cmsLog_error("Failed to get nvram value for oid[%d]", p->pv.oid);
                break;
            }

            get_nvram_index(p->pv.oid, &pathDesc.iidStack, &first_index, &second_index);
            ret = nvn_gen(p->nv.name, first_index, second_index, (char *)&nvname, sizeof(nvname));
            instance_func((char *)&nvname, (char *)&value, data);
        }
    }
    else
    {
        ret = get_nvram_from_pathDesc(&pathDesc, p, (char *)&value, sizeof(value));
        if (ret != WLMDM_OK)
        {
            cmsLog_error("Failed to get nvram value for oid[%d]", p->pv.oid);
            return ret;
        }
        first_index = -1;
        second_index = -1;
        nvn_gen(p->nv.name, first_index, second_index, (char *)&nvname, sizeof(nvname));
        instance_func((char *)&nvname, (char *)&value, data);
    }
    return ret;
}

static WlmdmRet conv_mapped_foreach(nvc_for_each_func instance_func, void *data)
{
    return table_foreach(&mapped_conf_func, instance_func, data);
}

/* Given a nvram name, find the static mapping entry in the generated mapped table. */
static const NvmParamMapping* conv_mapped_do_static_mapping(const char *nvname)
{
    WlmdmRet ret = WLMDM_OK;
    const NvmParamMapping *p;
    char subname[MAX_NVRAM_NAME_SIZE] = {0};
    int first_index, second_index;

    ret = nvn_disassemble(nvname, &first_index, &second_index,
                         (char *)&subname, sizeof(subname));
    if (ret == WLMDM_OK)
    {
        p = table_search_conf_name(subname);
        return p;
    }

    cmsLog_notice("Failed to disassemble %s", nvname);
    p = table_search_conf_name(nvname);

    return p;
}

/* Given the MDM OID and the nvname, infer the correct iidStack */
static WlmdmRet conv_mapped_do_instance_mapping(MdmObjectId oid, const char *nvname,
                                                InstanceIdStack *iidStack)
{
    WlmdmRet ret = WLMDM_OK;
    int first_index = -1, second_index = -1;
    char subname[MAX_NVRAM_NAME_SIZE] = {0};

    ret = nvn_disassemble(nvname, &first_index, &second_index,
                         (char *)&subname, sizeof(subname));
    if (ret != WLMDM_OK)
    {
        cmsLog_notice("Couldn't disassemble nvname[%s], but we continue nontheless.", nvname);
    }

    ret = get_iidStack(oid, first_index, second_index, iidStack);
    if (ret != WLMDM_OK)
    {
        cmsLog_notice("Failed to get iidStack for oid[%d], nvname=%s, first_index[%d], second_index[%d]",
                     oid, nvname, first_index, second_index);
    }
    return ret;
}

static char* conv_mapped_do_value_mapping(const NvmParamMapping *p, const char *value,
                                          UBOOL8 param_to_nvm)
{
    char *s = NULL;

    if (param_to_nvm)
    {
        if (p->mapper == NULL)
        {
            s = convert_value(p->pv.type, p->nv.type, value);
        }
        else
        {
            /* We need to do data value conversion using nvm_string_mapper_xxx */
            s = vmap_param_to_nvram(p, value);
        }
    }
    else
    {
        if (p->mapper == NULL)
        {
            /* Just do the default value conversion. */
            s = convert_value(p->nv.type, p->pv.type, value);
        }
        else
        {
            /* We need to do data value conversion using nvm_string_mapper_xxx */
            s = vmap_nvram_to_param(p, value);
        }
    }
    return s;
}

WlmdmRet conv_get_mapped(const char *nvname, char *value, size_t size)
{
    WlmdmRet ret = WLMDM_OK;
    const NvmParamMapping *p;
    const MdmParamInfo *param_info;
    MdmPathDescriptor pathDesc;

    assert(nvname);
    INIT_PATH_DESCRIPTOR(&pathDesc);

    cmsLog_debug("nvname=%s", nvname);
    p = conv_mapped_do_static_mapping(nvname);    
    if (p == NULL)
    {
        cmsLog_notice("Couldn't find parameter information for nvram: %s", nvname);
        return WLMDM_NOT_FOUND;
    }

    param_info = &(p->pv);
    ret = conv_mapped_do_instance_mapping(param_info->oid, nvname, &pathDesc.iidStack);
    if (ret != WLMDM_OK)
    {
        cmsLog_notice("Couldn't find instance mapping inormation for nvram: %s", nvname);
        return ret;
    }

    pathDesc.oid = param_info->oid;
    cmsUtl_strlcpy((char *)&(pathDesc.paramName), param_info->name, sizeof(pathDesc.paramName));
    ret = get_nvram_from_pathDesc(&pathDesc, p, value, size);
    return ret;
}

static UBOOL8 conv_is_mapped(const char *nvname)
{
    const NvmParamMapping *p;

    assert(nvname);

    p = conv_mapped_do_static_mapping(nvname);    
    if (p == NULL)
    {
        cmsLog_notice("Couldn't find parameter information for nvram: %s", nvname);
        return FALSE;
    }

    return TRUE;
}

WlmdmRet conv_set_mapped(const char *nvname, const char *value)
{
    WlmdmRet ret = WLMDM_OK;
    const NvmParamMapping *p;
    MdmPathDescriptor pathDesc;
    const MdmParamInfo *param_info;
    PhlSetParamValue_t *param = NULL;

    assert(nvname);
    assert(value);

    INIT_PATH_DESCRIPTOR(&pathDesc);

    p = conv_mapped_do_static_mapping(nvname);    
    if (p == NULL)
    {
        cmsLog_notice("Couldn't find parameter information for nvram: %s", nvname);
        return WLMDM_NOT_FOUND;
    }

    param_info = &(p->pv);
    ret = conv_mapped_do_instance_mapping(param_info->oid, nvname, &pathDesc.iidStack);
    if (ret != WLMDM_OK)
    {
        return ret;
    }

    pathDesc.oid = param_info->oid;
    cmsUtl_strlcpy((char *)&pathDesc.paramName, param_info->name, sizeof(pathDesc.paramName));
    param = cmsMem_alloc(sizeof(PhlSetParamValue_t), ALLOC_ZEROIZE);
    if (param == NULL)
    {
        cmsLog_error("Unable to allocate PhlSetParamValue_t!");
        return WLMDM_GENERIC_ERROR;
    }

    memcpy(&(param->pathDesc), &pathDesc, sizeof(MdmPathDescriptor));
    param->pParamType = cmsMem_strdup((char *)cmsMdm_paramTypeToString(param_info->type));
    param->pValue = conv_mapped_do_value_mapping(p, value, FALSE);
    if (param->pValue == NULL)
    {
        cmsLog_error("Failed to calculate param value from %s!", value);
        ret = WLMDM_GENERIC_ERROR;
    }
    else
    {
        ret = scache_update(&scache_value_table, param);
        if (ret != WLMDM_OK)
        {
            cmsLog_error("Failed to update scache list!");
        }
    }

    cmsMem_free(param);
    return ret;
}

struct migrate_ctx {
    json_object *nlist; /* working copy of the unmapped list; entries are removed as they migrate */
    UBOOL8 migrated;    /* set TRUE when at least one entry was migrated */
};

/*
 * nvc_list_for_each_jlist callback: if @nvname now exists in the mapping
 * table, stage it into scache via conv_set_mapped() and remove it from the
 * unmapped list.  Failures are non-fatal -- the entry stays unmapped.
 */
static int conv_migrate_entry(const char *nvname, const char *value, void *data)
{
    struct migrate_ctx *ctx = (struct migrate_ctx *)data;
    WlmdmRet ret;

    if (nvname == NULL || value == NULL)
        return 0;

    if (!conv_is_mapped(nvname))
        return 0;

    ret = conv_set_mapped(nvname, value);
    if (ret != WLMDM_OK)
    {
        cmsLog_notice("Skipping migration of %s: ret=%d", nvname, ret);
        return 0;
    }

    cmsLog_notice("Migrated unmapped nvram [%s] to mapped parameter", nvname);

    nvc_list_delete_from_jlist(ctx->nlist, nvname);
    ctx->migrated = TRUE;

    return 0;
}

/*
 * Migrate unmapped NVRAM entries that now have mapped MDM parameters.
 *
 * On image upgrade, previously unmapped parameters may gain entries in
 * nvm_param_mapping_table.  Without migration the mapped MDM default would
 * shadow the real value still sitting in the unmapped blob.
 *
 * Flow:
 *   1. Read the unmapped list from MDM.
 *   2. Init scache and iterate entries -- conv_migrate_entry() stages each
 *      newly-mapped value via conv_set_mapped() and removes it from the list.
 *   3. Flush scache to MDM in a single batched cmsPhl_setParameterValues().
 *   4. Write back the pruned unmapped list and save config to flash.
 */
WlmdmRet conv_migrate(void)
{
    WlmdmRet ret;
    struct migrate_ctx ctx = { .nlist = NULL, .migrated = FALSE };
    CmsRet cret;
    char *raw = NULL;

    ret = fetch_unmapped_list(&raw);
    if (ret != WLMDM_OK)
    {
        cmsLog_error("Failed to get unmapped list for migration!");
        return ret;
    }

    if (raw == NULL)
        return WLMDM_OK;

    ctx.nlist = nvc_list_parse(raw);
    free(raw);
    if (ctx.nlist == NULL)
    {
        cmsLog_error("Failed to validate nvlist for migration!");
        return WLMDM_GENERIC_ERROR;
    }

    scache_init(&scache_value_table);

    nvc_list_for_each_jlist(ctx.nlist, conv_migrate_entry, &ctx);

    if (ctx.migrated)
    {
        char *new_raw;

        ret = scache_apply(&scache_value_table, apply_scache);
        if (ret != WLMDM_OK)
        {
            cmsLog_error("Failed to apply migrated parameters to MDM!");
            goto exit;
        }

        new_raw = nvc_list_object_to_string(ctx.nlist);
        ret = set_unmapped_list(new_raw);
        free(new_raw);
        if (ret != WLMDM_OK)
        {
            cmsLog_error("Failed to write back unmapped list after migration!");
            goto exit;
        }

        if ((cret = cmsMgm_saveConfigToFlash()) != CMSRET_SUCCESS)
        {
            cmsLog_error("saveConfigToFlash failed after migration, cret=%d", cret);
            ret = WLMDM_GENERIC_ERROR;
        }
    }

exit:
    scache_free(&scache_value_table);
    json_object_put(ctx.nlist);
    return ret;
}

/*
 * All unmapped NVRAM configurations are stored into parameter node:
 * Device.Wifi.X_BROADCOM_COM_WlNvram
 */
WlmdmRet conv_set_unmapped(const char *name, const char *value)
{
    /* unmapped_jlist should be prepared in conv_prepare_save(); create it
     * lazily if this is the first unmapped entry of the commit. */
    if (unmapped_jlist == NULL)
    {
        unmapped_jlist = json_object_new_object();
    }
    nvc_list_update_from_jlist(unmapped_jlist, name, value);

    return WLMDM_OK;
}

/*
 * Search Device.Wifi.X_BROADCOM_COM_WlNvram for unmapped configurations.
 * If found, delete the entry. Otherwise do nothing.
 */
static WlmdmRet conv_unset_unmapped(const char *name)
{
    /* unmapped_jlist should be prepared in conv_prepare_save(), but it could be NULL */
    if (unmapped_jlist == NULL)
    {
        return WLMDM_OK;
    }

    nvc_list_delete_from_jlist(unmapped_jlist, name);

    return WLMDM_OK;
}

/*
 * Add or Update the given nvram configuration into 
 * Device.Wifi.X_BROADCOM_COM_WlUnsetNvram.
 */
static WlmdmRet conv_add_unset(const char *nvname)
{
    /* unset_jlist should be prepared in conv_prepare_save(); create it
     * lazily if this is the first unset entry of the commit. */
    if (unset_jlist == NULL)
    {
        unset_jlist = json_object_new_object();
    }
    nvc_list_update_from_jlist(unset_jlist, nvname, NULL);

    return WLMDM_OK;
}

/*
 * Search Device.Wifi.X_BROADCOM_COM_WlUnsetNvram for the specified nvname.
 * If found, delete the entry. Otherwise do nothing.
 */
static WlmdmRet conv_del_unset(const char *nvname)
{
    /* unset_jlist should be prepared in conv_prepare_save(), but it could be NULL */
    if (unset_jlist == NULL)
    {
        return WLMDM_OK;
    }

    nvc_list_delete_from_jlist(unset_jlist, nvname);

    return WLMDM_OK;
}

/* Fetch the raw Device.Wifi.X_BROADCOM_COM_WlUnsetNvram string, unvalidated. */
static WlmdmRet fetch_unset_list(char **p_unset_list)
{
    WlmdmRet ret = WLMDM_OK;
    MdmPathDescriptor pathDesc;
    PhlGetParamValue_t  *pParamValue = NULL;
    char *nlist = NULL;
    CmsRet cret;

    get_wlUnsetNvram_pathDesc(&pathDesc);

    if ((cret = cmsLck_acquireZoneLockWithTimeoutTraced(4, WLMDM_LOCK_TIMEOUT, __FUNCTION__)) != CMSRET_SUCCESS)
    {
        cmsLog_error("Failed to acquire MDM zone lock 4, cret=%d", cret);
        return WLMDM_GENERIC_ERROR;
    }

    cret = cmsPhl_getParamValueFlags(&pathDesc, OGF_NO_VALUE_UPDATE, &pParamValue);
    if (cret != CMSRET_SUCCESS)
    {
        cmsLog_error("cmsPhl_getParamValue error: %d", cret);
        ret = WLMDM_GENERIC_ERROR;
    }
    else
    {
        if (cmsUtl_strlen(pParamValue->pValue) > 0)
        {
            nlist = strdup(pParamValue->pValue);
        }
        cmsPhl_freeGetParamValueBuf(pParamValue, 1);
    }
    cmsLck_releaseZoneLockTraced(4, __FUNCTION__);
    *p_unset_list = nlist;
    return ret;
}

/* save back to Device.Wifi.X_BROADCOM_COM_WlUnsetNvram */
static WlmdmRet set_unset_list(const char *nlist)
{
    WlmdmRet ret = WLMDM_OK;
    PhlSetParamValue_t paramValue = {0};
    MdmPathDescriptor pathDesc;
    CmsRet cret;

    if (nlist == NULL)
    {
        return WLMDM_OK;
    }

    get_wlUnsetNvram_pathDesc(&pathDesc);

    memcpy(&paramValue.pathDesc, &pathDesc, sizeof(MdmPathDescriptor));
    paramValue.pParamType = "string";
    paramValue.pValue = strdup(nlist);
    paramValue.status = CMSRET_SUCCESS;

    cret = cmsPhl_setParameterValues(&paramValue, 1);
    if (cret != CMSRET_SUCCESS)
    {
        cmsLog_error("Failed to set parameter node: %d", cret);
        ret = WLMDM_GENERIC_ERROR;
    }

    free(paramValue.pValue);
    return ret;
}

UBOOL8 conv_unset_name_exist(const char *nvname)
{
    WlmdmRet ret;
    UBOOL8 result = FALSE;
    char *nlist = NULL;

    ret = fetch_unset_list(&nlist);
    if (ret == WLMDM_OK && nlist != NULL)
    {
        json_object *jlist = nvc_list_parse(nlist);
        if (jlist != NULL)
        {
            char *val = nvc_list_get_from_jlist(jlist, nvname, &result);
            if (val != NULL)
            {
                free(val);
            }
            json_object_put(jlist);
        }
        free(nlist);
    }
    return result;
}

/* Fetch the raw Device.Wifi.X_BROADCOM_COM_WlNvram string, unvalidated. */
static WlmdmRet fetch_unmapped_list(char **p_unmapped_list)
{
    WlmdmRet ret = WLMDM_OK;
    MdmPathDescriptor pathDesc;
    PhlGetParamValue_t  *pParamValue = NULL;
    char *nlist = NULL;
    CmsRet cret;
    int retry = 0;

    get_wlnvram_pathDesc(&pathDesc);

    while ((cret = cmsLck_acquireZoneLockWithTimeoutTraced(4, WLMDM_LOCK_TIMEOUT, __FUNCTION__)) != CMSRET_SUCCESS)
    {
        cmsLog_error("Failed to acquire mdm zone lock 4, cret=%d\n", cret);
        cmsLck_dumpInfo();
        if (++retry > 1)
        {
            cmsLog_error("retry locking failed, return NULL");
            return WLMDM_GENERIC_ERROR;
        }
        sleep(1);
        cmsLog_error("retry locking...");
    }

    cret = cmsPhl_getParamValueFlags(&pathDesc, OGF_NO_VALUE_UPDATE, &pParamValue);
    if (cret != CMSRET_SUCCESS)
    {
        cmsLog_error("cmsPhl_getParamValue error: %d", cret);
        ret = WLMDM_GENERIC_ERROR;
    }
    else
    {
        if (cmsUtl_strlen(pParamValue->pValue) > 0)
        {
            nlist = strdup(pParamValue->pValue);
        }
        cmsPhl_freeGetParamValueBuf(pParamValue, 1);
    }
    cmsLck_releaseZoneLockTraced(4, __FUNCTION__);
    *p_unmapped_list = nlist;
    return ret;
}

static WlmdmRet set_unmapped_list(const char *nlist)
{
    WlmdmRet ret = WLMDM_OK;
    PhlSetParamValue_t paramValue = {0};
    MdmPathDescriptor pathDesc;
    CmsRet cret;

    if (nlist == NULL)
    {
        return WLMDM_OK;
    }

    get_wlnvram_pathDesc(&pathDesc);

    memcpy(&paramValue.pathDesc, &pathDesc, sizeof(MdmPathDescriptor));
    paramValue.pParamType = "string";
    paramValue.pValue = strdup(nlist);
    paramValue.status = CMSRET_SUCCESS;

    cmsLog_debug("setting unmapped list: %s\n", paramValue.pValue);

    cret = cmsPhl_setParameterValues(&paramValue, 1);
    if (cret != CMSRET_SUCCESS)
    {
        cmsLog_error("Failed to set parameter node: %d", cret);
        ret = WLMDM_GENERIC_ERROR;
    }

    free(paramValue.pValue);
    return ret;
}

/* Search MDM data model's parameter node:
 *    Device.Wifi.X_BROADCOM_COM_WlNvram
 * for the specified nvname.
 * Input:  const char *nvname
 *         size_t size
 * Output: value
 */
WlmdmRet conv_get_unmapped(const char *nvname, char *value, size_t value_len)
{
   WlmdmRet ret;
   char *nlist = NULL;
   UBOOL8 exist;

   cmsLog_notice("getting %s from unmapped list", nvname);
   ret = fetch_unmapped_list(&nlist);
   if (ret == WLMDM_OK)
   {
       char *val;
       ret = WLMDM_NOT_FOUND;
       if (nlist != NULL)
       {
           json_object *jlist = nvc_list_parse(nlist);
           if (jlist == NULL)
           {
               cmsLog_error("Failed to validate nvlist: %s", nlist);
               ret = WLMDM_GENERIC_ERROR;
           }
           else
           {
               val = nvc_list_get_from_jlist(jlist, nvname, &exist);
               if (val != NULL)
               {
                   strncpy(value, val, value_len);
                   free(val);
                   ret = WLMDM_OK;
               }
               json_object_put(jlist);
           }
           free(nlist);
       }
   }
   else
   {
       cmsLog_error("Failed to get unmapped list!");
   }
   return ret;
}

/* Search MDM data model's parameter node:
 *    Device.Wifi.X_BROADCOM_COM_WlUnsetNvram
 * for the specified nvname.
 * Input:  const char *nvname
 *         size_t size
 * Output: value
 */
static WlmdmRet conv_get_unset(const char *nvname)
{
    WlmdmRet ret;
    char *nlist = NULL;
    UBOOL8 exist;

    ret = fetch_unset_list(&nlist);
    if (ret == WLMDM_OK)
    {
        char *val;
        ret = WLMDM_NOT_FOUND;
        if (nlist != NULL)
        {
            json_object *jlist = nvc_list_parse(nlist);
            if (jlist == NULL)
            {
                cmsLog_error("Failed to validate nvlist: %s", nlist);
                ret = WLMDM_GENERIC_ERROR;
            }
            else
            {
                val = nvc_list_get_from_jlist(jlist, nvname, &exist);
                if (val != NULL)
                {
                    /* the val should be NULL for the unset nvrams */
                    ret = WLMDM_GENERIC_ERROR;
                    free(val);
                }
                else if (exist == FALSE)
                {
                    ret = WLMDM_NOT_FOUND;
                }
                else
                {
                    ret = WLMDM_NULL_ENTRY;
                }
                json_object_put(jlist);
            }
            free(nlist);
        }
    }
    return ret;
}

static char* convert_value(MdmParamTypes from, MdmParamTypes to, const char *value)
{
    char *buf = NULL;
    char *result = NULL;
    unsigned int len;

    assert(value);

    if ((from == MPT_STRING) && (to == MPT_HEX_BINARY))
    {
        /* We are treating the normal string as a binary array of ascii value,
         * and convert it into hexbinary format.
         */
        if (CMSRET_SUCCESS != cmsUtl_binaryBufToHexString((const UINT8 *)value, strlen(value), &result))
        {
            cmsLog_error("Failed to convert %s from MPT_STRING to MPT_HEX_BINARY!", value);
        }
    }
    else if ((from == MPT_HEX_BINARY) && (to == MPT_STRING))
    {
        if (CMSRET_SUCCESS != cmsUtl_hexStringToBinaryBuf(value, (UINT8 **)&buf, &len))
        {
            cmsLog_error("Failed to convert %s from MPT_STRING to MPT_HEX_BINARY!", value);
        }
        else
        {
            result = (char *) cmsMem_alloc(len + 1, ALLOC_ZEROIZE);
            if (result == NULL)
            {
                cmsLog_error("Failed to calloc memory!");
            }
            else
            {
                memcpy(result, buf, len);
            }
            cmsMem_free(buf);
        }
    }
    else if (from == to)
    {
        result = cmsMem_strdup(value);
    }
    else
    {
        cmsLog_error("Don't know how to convert data from type[%s] to type[%s]",
                                                   cmsMdm_paramTypeToString(from),
                                                   cmsMdm_paramTypeToString(to));
    }

    return result;
}

static WlmdmRet get_nvram_from_pathDesc(const MdmPathDescriptor *pathDesc, const NvmParamMapping *p,
                                        char *value, size_t size)
{
    WlmdmRet ret;
    char *s = NULL;

    ret = scache_get(&scache_value_table, pathDesc, value, size);
    if (ret != WLMDM_OK)
    {
        ret = get_param_from_pathDesc(pathDesc, value, size);
        if (ret != WLMDM_OK)
        {
            cmsLog_error("Failed to get param value for oid[%d]", p->pv.oid);
            return WLMDM_GENERIC_ERROR;
        }
    }

    s = conv_mapped_do_value_mapping(p, value, TRUE);
    if (s != NULL)
    {
        strncpy(value, s, size - 1);
        cmsMem_free(s);
    }
    else
    {
        cmsLog_error("Failed to convert param value to nvram value!");
        ret = WLMDM_GENERIC_ERROR;
    }

    return ret;
}
