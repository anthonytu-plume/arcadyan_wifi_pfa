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
 * nvramodl.c - ODL (Ambiorix) backend implementation for nvxlate
 *
 * This file implements the NvxlateBackendOps interface for the ODL backend
 * and provides the registration function. It communicates with tr181-wifi
 * via UBUS using the Ambiorix (amxb) library.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include <nvxlate/nvxlate_backend.h>

#include "nvramodl.h"
#include "nvramodl_special.h"
#include "nvramodl_mapping.h"
#include "nvramodl_unmapped.h"
#include "nvramodl_unset.h"
#include "nvramodl_amxb.h"
#include "bcm_ulog.h"

/*=============================================================================
 * Backend init/cleanup
 *============================================================================*/

static NvxlateRet nvramodl_be_init(void)
{
    NvxlateRet ret;

    bcmuLog_debug("nvramodl_be_init: Initializing ODL backend");

    /* Initialize special handlers (compile regex patterns) */
    ret = nvramodl_special_init();
    if (ret != NVXLATE_OK) {
        bcmuLog_error("nvramodl_be_init: Failed to initialize special handlers");
        return ret;
    }

    return NVXLATE_OK;
}

static void nvramodl_be_cleanup(void)
{
    bcmuLog_debug("nvramodl_be_cleanup: Cleaning up ODL backend");
    nvramodl_special_cleanup();
    nvramodl_amxb_cleanup();
}

/*=============================================================================
 * Commit and reload
 *============================================================================*/

/**
 * Commit all changes to persistent storage.
 *
 * For the ODL backend, tr181-wifi uses dm-save-on-changed, so each
 * amxb_set() already persists the change. The commit is a no-op.
 */
static NvxlateRet nvramodl_commit(void)
{
    bcmuLog_debug("nvramodl_commit: No-op (dm-save-on-changed handles persistence)");
    return NVXLATE_OK;
}

/**
 * Reload backend context if needed.
 *
 * For the ODL backend, each read goes through UBUS to tr181-wifi,
 * so the data is always fresh. No reload needed.
 */
static NvxlateRet nvramodl_reload_if_needed(void)
{
    /* UBUS reads are always live - no caching to invalidate */
    return NVXLATE_OK;
}

/*=============================================================================
 * Backend Operations Structure
 *============================================================================*/

static const NvxlateBackendOps nvramodl_backend_ops = {
    /* Initialization */
    .init               = nvramodl_be_init,
    .cleanup            = nvramodl_be_cleanup,

    /* Special handlers */
    .special_get        = nvramodl_special_get,
    .special_set        = nvramodl_special_set,
    .special_unset      = nvramodl_special_unset,
    .special_foreach    = nvramodl_special_foreach,

    /* Mapped parameters */
    .mapped_get         = nvramodl_mapping_get,
    .mapped_set         = nvramodl_mapping_set,
    .mapped_unset       = NULL,  /* ODL data model does not support unset */
    .mapped_is_mapped   = nvramodl_mapping_is_mapped,
    .mapped_foreach     = nvramodl_mapping_foreach,

    /* Unmapped storage */
    .unmapped_load      = nvramodl_unmapped_load,
    .unmapped_save      = nvramodl_unmapped_save,
    .unmapped_get       = nvramodl_unmapped_get,
    .unmapped_set       = nvramodl_unmapped_set,
    .unmapped_unset     = nvramodl_unmapped_unset,
    .unmapped_foreach   = nvramodl_unmapped_foreach,

    /* Unset list */
    .unset_load         = nvramodl_unset_load,
    .unset_save         = nvramodl_unset_save,
    .unset_get          = nvramodl_unset_get,
    .unset_add          = nvramodl_unset_add,
    .unset_del          = nvramodl_unset_del,

    /* Backend-specific */
    .commit             = nvramodl_commit,
    .reload_if_needed   = nvramodl_reload_if_needed,
};

/*=============================================================================
 * Backend Registration
 *============================================================================*/

/**
 * @brief Register the ODL backend with nvxlate
 *
 * Can be called explicitly before nvxlate_init(), or is called
 * automatically when libnvramodl.so is loaded (via constructor).
 */
void nvramodl_register_backend(void)
{
    nvxlate_register_backend(&nvramodl_backend_ops);
}

/**
 * @brief Auto-register when the library is loaded
 *
 * When libnvramodl.so is linked (directly or via dlopen), the
 * constructor runs before main() and registers the ODL backend
 * with nvxlate. This allows nvram_api_nvxlate.c to be completely
 * backend-agnostic -- it only needs to call nvxlate_init().
 */
static void __attribute__((constructor))
_nvramodl_auto_register(void)
{
    nvramodl_register_backend();
}
