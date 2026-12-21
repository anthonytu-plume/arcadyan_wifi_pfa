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

#ifndef __NVXLATE_BACKEND_H__
#define __NVXLATE_BACKEND_H__

/**
 * @file nvxlate_backend.h
 * @brief Backend interface for NVRAM translation
 *
 * This header defines the interface that each backend (MDM, UCI, ODL)
 * must implement to provide database-specific operations.
 */

#include <json-c/json_object.h>

#include "nvxlate_ret.h"
#include "nvxlate_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Backend operations interface
 *
 * Each backend (MDM, UCI, ODL) implements these functions to provide
 * database-specific operations. The upper layer (nvxlate_conv.c) calls
 * these functions through the registered backend.
 *
 * Function pointers may be NULL if the backend doesn't support that
 * operation. The upper layer will handle NULL gracefully.
 */
typedef struct nvxlate_backend_ops {
    /*=========================================================================
     * Initialization
     *========================================================================*/

    /**
     * @brief Initialize the backend
     * @return NVXLATE_OK on success
     */
    NvxlateRet (*init)(void);

    /**
     * @brief Cleanup the backend
     */
    void (*cleanup)(void);

    /*=========================================================================
     * Special Handlers
     *
     * Special handlers deal with complex multi-field mappings that require
     * custom logic (e.g., chanspec which maps to multiple UCI options).
     *========================================================================*/

    /**
     * @brief Get value via special handler
     * @param nvname  NVRAM variable name
     * @param value   Output buffer for value
     * @param size    Size of output buffer
     * @return NVXLATE_OK on success, NVXLATE_NOT_FOUND if the handler decides that
     * the variable is not a special var or need further processing in lower 
     * priority levels (e.g., mapped parameters or unmapped storage).
     */
    NvxlateRet (*special_get)(const char *nvname, char *value, size_t size);

    /**
     * @brief Set value via special handler
     * @param nvname  NVRAM variable name
     * @param value   Value to set
     * @return NVXLATE_OK on success, NVXLATE_NOT_FOUND if the handler decides that
     * the variable is not a special var or need further processing in lower 
     * priority levels (e.g., mapped parameters or unmapped storage).
     */
    NvxlateRet (*special_set)(const char *nvname, const char *value);

    /**
     * @brief Unset value via special handler
     * @param nvname  NVRAM variable name
     * @return NVXLATE_OK on success, NVXLATE_NOT_FOUND if the handler decides that
     * the variable is not a special var or need further processing in lower 
     * priority levels (e.g., mapped parameters or unmapped storage).
     */
    NvxlateRet (*special_unset)(const char *nvname);

    /**
     * @brief Iterate over all special handler variables and call the callback function for each variable.
     * @param func  Callback function that will be called for each variable.
     * The callback function should return NVXLATE_OK on success, error code on failure.
     * @param data  User context data
     * @return NVXLATE_OK on success, error code on failure
     */
    NvxlateRet (*special_foreach)(nvxlate_foreach_func func, void *data);

    /*=========================================================================
     * Mapped Parameters
     *
     * Mapped parameters have 1:1 nvram-to-backend mappings defined in
     * a mapping table. The mapping tables are managed by each backend implementation,
     * and are not part of the nvxlate library.
     *========================================================================*/

    /**
     * @brief Get value from mapped parameter
     * @param nvname  NVRAM variable name
     * @param value   Output buffer for value
     * @param size    Size of output buffer
     * @return NVXLATE_OK on success, NVXLATE_NOT_FOUND if the backend decides that
     * the variable is not mapped or need further processing in lower priority levels
     * (unmapped storage).
     */
    NvxlateRet (*mapped_get)(const char *nvname, char *value, size_t size);

    /**
     * @brief Set value to mapped parameter
     * @param nvname  NVRAM variable name
     * @param value   Value to set
     * @return NVXLATE_OK on success, NVXLATE_NOT_FOUND if the backend decides that
     * the variable is not mapped or need further processing in lower priority levels
     * (unmapped storage).
     */
    NvxlateRet (*mapped_set)(const char *nvname, const char *value);

    /**
     * @brief Unset mapped parameter
     * @param nvname  NVRAM variable name
     * @return NVXLATE_OK on success, NVXLATE_NOT_FOUND if the backend decides that
     * the variable is not mapped or need further processing in lower priority levels
     * (unmapped storage).
     */
    NvxlateRet (*mapped_unset)(const char *nvname);

    /**
     * @brief Check if nvname has a mapping
     * @param nvname  NVRAM variable name
     * @return true if mapped, false otherwise
     */
    bool (*mapped_is_mapped)(const char *nvname);

    /**
     * @brief Iterate over all mapped parameters and call the callback function for each variable.
     * @param func  Callback function that will be called for each variable.
     * The callback function should return NVXLATE_OK on success, error code on failure.
     * @param data  User context data
     * @return NVXLATE_OK on success, error code on failure
     */
    NvxlateRet (*mapped_foreach)(nvxlate_foreach_func func, void *data);

    /*=========================================================================
     * Unmapped Storage
     *
     * Unmapped storage is a catch-all for NVRAM variables that don't have
     * special handlers or mappings. They are stored as-is in the backend.
     * The unmapped storage is managed by each backend implementation,
     * and is not part of the nvxlate library.
     * The unmapped data is a parsed JSON object, with the keys being
     * the variable names and the values being the values.
     * For example:
     * {"nvname1": "value1", "nvname2": "value2"}
     *
     * The upper layer (nvxlate_conv.c) loads this once per commit and
     * mutates it in place across every staged nvram in that commit, so
     * only unmapped_load/unmapped_save pay for a JSON parse/serialize --
     * unmapped_get/unmapped_set/unmapped_unset operate on the already-parsed
     * object directly (see nvc_list_get_from_jlist()/nvc_list_update_from_jlist()/
     * nvc_list_delete_from_jlist() in nvc.h). Mutation happens on the object's
     * internal hash table, not by replacing the object, so unmapped_set/
     * unmapped_unset take a plain (non-NULL) pointer -- the upper layer
     * guarantees the object exists (lazily allocating on first write) before
     * calling them. Only unmapped_load is a true out-param, since it must
     * hand back a newly parsed object.
     *========================================================================*/

    /**
     * @brief Load unmapped list from backend
     * @param list  Output: parsed JSON object (caller must json_object_put())
     * @return NVXLATE_OK on success
     */
    NvxlateRet (*unmapped_load)(json_object **list);

    /**
     * @brief Save unmapped list to backend
     * @param list  Parsed JSON object to save
     * @return NVXLATE_OK on success
     */
    NvxlateRet (*unmapped_save)(json_object *list);

    /**
     * @brief Get value of a nvram from unmapped list
     * @param list    Unmapped list (parsed JSON object)
     * @param nvname  NVRAM variable name
     * @param value   Output buffer for value
     * @param size    Size of output buffer
     * @return NVXLATE_OK on success, NVXLATE_NOT_FOUND if not in list
     */
    NvxlateRet (*unmapped_get)(json_object *list, const char *nvname,
                               char *value, size_t size);

    /**
     * @brief Set value of a nvram in unmapped list
     * @param list    Unmapped list (mutated in place; never NULL -- caller allocates)
     * @param nvname  NVRAM variable name
     * @param value   Value to set
     * @return NVXLATE_OK on success
     */
    NvxlateRet (*unmapped_set)(json_object *list, const char *nvname, const char *value);

    /**
     * @brief Unset value of a nvram from unmapped list
     * @param list    Unmapped list (mutated in place; never NULL -- caller allocates)
     * @param nvname  NVRAM variable name
     * @return NVXLATE_OK on success
     */
    NvxlateRet (*unmapped_unset)(json_object *list, const char *nvname);

    /**
     * @brief Iterate over all unmapped variables and call the callback function for each variable.
     * @param func  Callback function
     * @param data  User context data
     * @return NVXLATE_OK on success, error code on failure
     */
    NvxlateRet (*unmapped_foreach)(nvxlate_foreach_func func, void *data);

    /*=========================================================================
     * Unset List
     *
     * The unset list tracks variables that have been explicitly unset.
     * This is needed for nvrams where the variable can't be
     * easily deleted from the backend due to special handlers or other constraints.
     * The unset list is managed by each backend implementation,
     * and is not part of the nvxlate library.
     * The unset list is a parsed JSON object, with the keys being the
     * unset variable names and the values always null.
     * For example:
     * {"nvname1": null, "nvname2": null}
     *
     * As with unmapped storage above, the upper layer loads this once per
     * commit and mutates it in place -- only unset_load/unset_save pay for a
     * JSON parse/serialize. unset_add/unset_del take a plain (non-NULL)
     * pointer for the same reason unmapped_set/unmapped_unset do above.
     *========================================================================*/

    /**
     * @brief Load unset list from backend
     * @param list  Output: parsed JSON object (caller must json_object_put())
     * @return NVXLATE_OK on success
     */
    NvxlateRet (*unset_load)(json_object **list);

    /**
     * @brief Save unset list to backend
     * @param list  Parsed JSON object to save
     * @return NVXLATE_OK on success
     */
    NvxlateRet (*unset_save)(json_object *list);

    /**
     * @brief Check if nvname is in unset list
     * @param list    Unset list (parsed JSON object)
     * @param nvname  NVRAM variable name
     * @return NVXLATE_OK if in list, NVXLATE_NOT_FOUND if not
     */
    NvxlateRet (*unset_get)(json_object *list, const char *nvname);

    /**
     * @brief Add nvname to unset list
     * @param list    Unset list (mutated in place; never NULL -- caller allocates)
     * @param nvname  NVRAM variable name
     * @return NVXLATE_OK on success
     */
    NvxlateRet (*unset_add)(json_object *list, const char *nvname);

    /**
     * @brief Remove nvname from unset list
     * @param list    Unset list (mutated in place; never NULL -- caller allocates)
     * @param nvname  NVRAM variable name
     * @return NVXLATE_OK on success
     */
    NvxlateRet (*unset_del)(json_object *list, const char *nvname);

    /*=========================================================================
     * Backend-Specific Operations
     *========================================================================*/

    /**
     * @brief Commit all changes to persistent storage, including special handlers,
     * mapped parameters, unmapped storage, and unset list.
     * @return NVXLATE_OK on success
     */
    NvxlateRet (*commit)(void);

    /**
     * @brief Reload backend context if needed
     *
     * This is called before read operations to ensure the backend
     * context is up-to-date (e.g., reload UCI packages if modified when the backend is nvramuci).
     *
     * @return NVXLATE_OK on success
     */
    NvxlateRet (*reload_if_needed)(void);

} NvxlateBackendOps;

/**
 * @brief Register backend operations
 *
 * Called at library init time based on build configuration.
 * Only one backend can be registered at a time.
 *
 * @param ops  Pointer to backend operations structure
 */
void nvxlate_register_backend(const NvxlateBackendOps *ops);

/**
 * @brief Get current backend operations
 * @return Pointer to registered backend ops, or NULL if none registered
 */
const NvxlateBackendOps *nvxlate_get_backend(void);

#ifdef __cplusplus
}
#endif

#endif /* __NVXLATE_BACKEND_H__ */
