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

#ifndef __NVXLATE_API_H__
#define __NVXLATE_API_H__

/**
 * @file nvxlate_api.h
 * @brief Common API for NVRAM translation
 *
 * This header defines the upper layer API that is common across all
 * backends (MDM, UCI, ODL).
 */

#include <stddef.h>
#include <stdbool.h>
#include "nvxlate_ret.h"
#include "nvxlate_types.h"
#include "staged.h"

#ifdef __cplusplus
extern "C" {
#endif

/*=============================================================================
 * Initialization / Cleanup
 *============================================================================*/

/**
 * @brief Initialize the nvxlate library
 *
 * If no backend has been registered yet, attempts to load one by
 * dlopen-ing "libnvram_backend.so" (a symlink to the real backend).
 * Then initializes the staged file (/tmp/nvm_staged) and the backend.
 *
 * @return NVXLATE_OK on success
 */
NvxlateRet nvxlate_init(void);

/**
 * @brief Cleanup the nvxlate library
 *
 * Frees resources and cleans up the backend.
 */
void nvxlate_destroy(void);

/*=============================================================================
 * Set / Get / Unset Operations
 *============================================================================*/

/**
 * @brief Set an NVRAM variable
 *
 * Stages the change for later commit. The change is not written to
 * the backend until nvxlate_commit() is called.
 *
 * @param nvname  NVRAM variable name
 * @param value   Value to set
 * @return NVXLATE_OK on success
 */
NvxlateRet nvxlate_set(const char *nvname, const char *value);

/**
 * @brief Set multiple NVRAM variables
 *
 * Stages the changes for later commit in a single bulk operation.
 *
 * @param tuples  Array of nvram tuples
 * @param count   Number of tuples
 * @return NVXLATE_OK on success
 */
NvxlateRet nvxlate_set_multi(const staged_tuple_t *tuples, int count);

/**
 * @brief Unset an NVRAM variable
 *
 * Stages the unset for later commit.
 *
 * @param nvname  NVRAM variable name
 * @return NVXLATE_OK on success
 */
NvxlateRet nvxlate_unset(const char *nvname);

/**
 * @brief Get an NVRAM variable value
 *
 * First checks staged changes, then queries the backend.
 *
 * @param nvname  NVRAM variable name
 * @param value   Output buffer for value
 * @param size    Size of output buffer
 * @return NVXLATE_OK on success, NVXLATE_NOT_FOUND if not found
 */
NvxlateRet nvxlate_get(const char *nvname, char *value, size_t size);

/*=============================================================================
 * Commit Operations
 *============================================================================*/

/**
 * @brief Commit all staged changes to the backend
 *
 * Writes all staged changes to the backend database.
 *
 * @return NVXLATE_OK on success
 */
NvxlateRet nvxlate_commit(void);

/**
 * @brief Check if there are pending (uncommitted) changes
 *
 * @param pending  Output: true if there are pending changes
 * @return NVXLATE_OK on success
 */
NvxlateRet nvxlate_pending(bool *pending);

/*=============================================================================
 * Migration
 *============================================================================*/

/**
 * @brief Migrate unmapped NVRAM entries to their newly-mapped backend parameters
 *
 * Called once during boot on image-upgrade path.  Walks the unmapped
 * storage and moves any entry that now has a backend mapping into the
 * mapped layer, then commits the result.
 *
 * @return NVXLATE_OK on success
 */
NvxlateRet nvxlate_migrate(void);

/*=============================================================================
 * Dump / GetAll Operations
 *============================================================================*/

/**
 * @brief Dump all NVRAM variables to stdout
 *
 * Prints all staged and backend variables in "name=value" format.
 */
void nvxlate_dump(void);

/**
 * @brief Get all NVRAM variables into a buffer
 *
 * @param buf   Output buffer
 * @param size  Size of output buffer
 * @return NVXLATE_OK on success
 */
NvxlateRet nvxlate_getall(char *buf, size_t size);

/*=============================================================================
 * Internal Access (for backends)
 *============================================================================*/

/**
 * @brief Get the staged info structure
 *
 * This is for backends that need direct access to staged info.
 *
 * @return Pointer to StagedInfo, or NULL if not initialized
 */
StagedInfo *nvxlate_get_staged_info(void);

#ifdef __cplusplus
}
#endif

#endif /* __NVXLATE_API_H__ */
