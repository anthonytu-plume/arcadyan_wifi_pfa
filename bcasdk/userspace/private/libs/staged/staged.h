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
#ifndef __STAGED_H__
#define __STAGED_H__

#include <semaphore.h>
#include "nvc.h"
#include "os_defs.h"

typedef struct
{
    void    *mapped_region; //mmaped region of the file pointed by fd.
    int     fd;             //the file descriptor of data.
} StagedInfo;

typedef enum staged_ret
{
    STAGED_OK,
    STAGED_NULL_ENTRY,
    STAGED_NOT_FOUND,
    STAGED_INVALID_PARAM,
    STAGED_GENERIC_ERROR,
    STAGED_RESOURCE_EXCEEDED
}StagedRet;

/* Function pointer prototype for function passed to staged_raw_execute(). */
typedef int (*staged_raw_func)(char *staged_str, void *data);

/* Function pointer prototype for prepare function passed to staged_commit().
 * this function will be called before the iterating staged nvrams with
 * foreach_func passed to staged_commit().
 */
typedef int (*prepare_staged_commit_func)(void *);

/* Function pointer prototype for the apply function passed to staged_commit().
 * Called after iterating staged nvrams with foreach_func, to commit the
 * staged changes to the real backing store (e.g. MDM/flash). Not called if
 * foreach_func couldn't be run at all (see cleanup_staged_commit_func).
 */
typedef int (*apply_staged_commit_func)(void *);

/* Function pointer prototype for the cleanup function passed to
 * staged_commit(). Always called exactly once after apply_to_db (regardless
 * of whether it ran or whether it succeeded), or in place of it when
 * foreach_func could not be run at all because the staged data itself failed
 * to parse. Must release whatever prepare() allocated; must not write
 * anything to the backing store.
 */
typedef int (*cleanup_staged_commit_func)(void *);

/* Allocate and initialize StagedInfo data structure.
 * Parameters: staged_file: the name of the file to be initialized.
 * On success, returns pointer to StagedInfo data. Otherwise returns NULL.
 */
StagedInfo* staged_init(const char* staged_file);

/* Free all resources associated with incomming StagedInfo, including StagedInfo itself.
 */
StagedRet staged_free(StagedInfo *si);

/*
 * Indicates if there is any pending changes contained in the staged file.
 * If there is any pending changes in the staged file, return pending as TRUE.
 * If there is no pending changes in the staged file, return pending as FALSE.
 * If there is any error, pending is untouched and StagedRet code is returned.
 */
StagedRet staged_pending(StagedInfo *si, UBOOL8 *pending);

/* Assuming the data being managed in mapped_region is in JSON format, this function
 * retrieves the value of the corresponding nvname.
 * returns STAGED_OK if we found the value for the given nvname in the mapped list.
 * returns STAGED_NOT_FOUND if if nvname isn't found in mapped list.
 * returns STAGED_NULL_ENTRY if the nvname is found in mapped list, but with a null value
 * returns STAGED_GENERIC_ERROR if there is any error.
 */
StagedRet staged_get(StagedInfo *si, const char *nvname, char *value, size_t size);

/* Assuming the data being managed in mapped_region is in JSON format, this function
 * updates the value of the corresponding nvname.
 */
StagedRet staged_set(StagedInfo *si, const char *nvname, const char *value);

/**
 * @brief Represents a single key-value pair for staged configuration updates.
 *
 * Used by staged_set_multi to pass multiple NVRAM parameters in a single array,
 * avoiding the overhead of making individual set calls for each parameter.
 */
typedef struct {
    const char *name;   /**< The name of the parameter to update */
    const char *value;  /**< The new value to set, or NULL to delete the parameter */
} staged_tuple_t;

/* Assuming the data being managed in mapped_region is in JSON format, this function
 * applies multiple updates in a single pass to minimize I/O and JSON parsing overhead.
 */
StagedRet staged_set_multi(StagedInfo *si, const staged_tuple_t *tuples, int count);

/* Assuming the data being managed in mapped_region is in JSON format, this function
 * calls the passed functions in below order:
 * 1. prepare function
 * 2. foreach_func for each of the JSON name:value pair;
 * 3. apply_to_db function, to commit the staged changes to the backing store;
 * 4. cleanup function, to release whatever prepare() allocated.
 * If foreach_func can't be run at all (the staged data fails to parse), apply_to_db
 * is skipped and cleanup is called directly instead.
 * On success, the data will be emptied in JSON format, and the function returns STAGED_OK.
 * On error, the data won't be emptied, and the function returns STAGED_GENERIC_ERROR.
 */
StagedRet staged_commit(StagedInfo *si,
                        prepare_staged_commit_func prepare,
                        nvc_for_each_func foreach_func,
                        apply_staged_commit_func apply_to_db,
                        cleanup_staged_commit_func cleanup,
                        void *data);

/* Assuming the data being managed in mapped_region is in JSON format, this function
 * calls dump_func for each of the JSON name:value pair.
 */
StagedRet staged_dump(StagedInfo *si, nvc_for_each_func dump_func, void *data);

/* Assuming the data being managed in mapped_region is in JSON format, this function
 * deletes the corresponding nvname pair from its managed data.
 */
StagedRet staged_delete(StagedInfo *si, const char *nvname);

/* Assuming the data being managed in mapped_region is in JSON format, this function
 * checks if nvname exists in its managed data.
 * Returns TRUE if found, FALSE if not found.
 */
UBOOL8 staged_name_exist(StagedInfo *si, const char *nvname);

/* this function have NO assumption about the format of managed data.
 * it just calles raw_func with a pointer to the manageged data, and raw_func should handle
 * whatever format it is expecting.
 */
StagedRet staged_raw_execute(StagedInfo *si, staged_raw_func raw_func, void *data);

/* The maximum data size StagedInfo will manage. */
enum { MAX_STAGED_FILE_LEN = MAX_NVRAM_VALUE_SIZE * 256 };

#endif
