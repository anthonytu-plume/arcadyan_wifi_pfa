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

#ifndef __NVXLATE_CONV_H__
#define __NVXLATE_CONV_H__

/**
 * @file nvxlate_conv.h
 * @brief Common conversion layer for NVRAM translation
 *
 * This module implements the priority-based conversion logic that is
 * common across all backends. It calls backend-specific functions
 * through the NvxlateBackendOps interface.
 *
 * Priority order for GET:
 *   0. Unset list (return NOT_FOUND if present)
 *   1. Special handlers
 *   2. Mapped parameters
 *   3. Unmapped storage
 *
 * Priority order for SET:
 *   0. Remove from unset list
 *   1. Special handlers
 *   2. Mapped parameters
 *   3. Unmapped storage
 */

#include "nvxlate_ret.h"
#include "nvxlate_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*=============================================================================
 * Get / Set / Unset Operations
 *============================================================================*/

/**
 * @brief Get value from backend using priority order
 *
 * @param nvname  NVRAM variable name
 * @param value   Output buffer for value
 * @param size    Size of output buffer
 * @return NVXLATE_OK on success, NVXLATE_NOT_FOUND if not found
 */
NvxlateRet nvxlate_conv_get(const char *nvname, char *value, size_t size);

/**
 * @brief Set value to backend using priority order
 *
 * Called during commit for each staged entry.
 *
 * @param nvname  NVRAM variable name
 * @param value   Value to set
 * @return NVXLATE_OK on success
 */
NvxlateRet nvxlate_conv_set(const char *nvname, const char *value);

/**
 * @brief Unset value from backend
 *
 * Called during commit for each staged unset.
 *
 * @param nvname  NVRAM variable name
 * @return NVXLATE_OK on success
 */
NvxlateRet nvxlate_conv_unset(const char *nvname);

/*=============================================================================
 * Transaction Operations
 *============================================================================*/

/**
 * @brief Prepare for commit
 *
 * Loads unmapped and unset lists from backend.
 * Called before processing staged entries.
 *
 * @return NVXLATE_OK on success
 */
NvxlateRet nvxlate_conv_prepare_save(void);

/**
 * @brief Save changes to backend
 *
 * Saves unmapped and unset lists, then commits to backend. Does not free
 * g_unmapped_list/g_unset_list -- see nvxlate_conv_cleanup_save(), which
 * always runs after this regardless of the result.
 * Called after processing all staged entries.
 *
 * @return NVXLATE_OK on success
 */
NvxlateRet nvxlate_conv_apply_save(void);

/**
 * @brief Release resources loaded by nvxlate_conv_prepare_save()
 *
 * Frees g_unmapped_list/g_unset_list. Never talks to the backend, so it's
 * safe to call whether or not nvxlate_conv_apply_save() ran or succeeded.
 *
 * @return NVXLATE_OK
 */
NvxlateRet nvxlate_conv_cleanup_save(void);

/*=============================================================================
 * Iteration
 *============================================================================*/

/**
 * @brief Iterate over all backend entries
 *
 * Calls the callback for each entry from special handlers,
 * mapped parameters, and unmapped storage.
 *
 * @param func  Callback function
 * @param data  User context data
 * @return NVXLATE_OK on success
 */
NvxlateRet nvxlate_conv_foreach(nvxlate_foreach_func func, void *data);

/*=============================================================================
 * Migration
 *============================================================================*/

/**
 * @brief Migrate unmapped entries that now have backend mappings
 *
 * Iterates the unmapped list and moves any entry that is now
 * recognised by mapped_is_mapped() into the mapped backend via
 * mapped_set(), then removes it from unmapped storage.
 * If the backend provides its own migrate() hook it is called instead.
 *
 * @return NVXLATE_OK on success
 */
NvxlateRet nvxlate_conv_migrate(void);

/*=============================================================================
 * Unset List Access (for special handlers)
 *============================================================================*/

/**
 * @brief Add variable to unset list
 *
 * Used by special handlers that can't directly delete from backend.
 *
 * @param nvname  NVRAM variable name
 */
void nvxlate_conv_add_to_unset_list(const char *nvname);

#ifdef __cplusplus
}
#endif

#endif /* __NVXLATE_CONV_H__ */
