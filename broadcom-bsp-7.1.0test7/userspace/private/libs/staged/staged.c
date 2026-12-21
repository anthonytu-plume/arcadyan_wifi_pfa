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
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>

#include "debug.h"
#include "staged.h"
#include "nvc.h"

static int internal_fallocate(int fd)
{
    char buf[MAX_STAGED_FILE_LEN] = { 0 };
    ssize_t __unused_wr __attribute__((unused));
    __unused_wr = write(fd, buf, MAX_STAGED_FILE_LEN);
    return lseek(fd, 0, SEEK_SET);
}

static int acquire_file_lock(int fd, UBOOL8 write_lock)
{
    int ret, result;
    struct flock lock;

trylock:
    lock.l_type    = write_lock ? F_WRLCK : F_RDLCK;
    lock.l_start   = 0;
    lock.l_whence  = SEEK_SET;
    lock.l_len     = 0;
    ret = fcntl(fd, F_SETLKW, &lock);
    if (ret == -1)
    {
        if (errno == EINTR)
        {
            log_debug("fcntl() failed to set %s lock due to EINTR, so redo fcntl()!",
                    write_lock ? "write" : "read");
            goto trylock;
        }
        else
        {
            log_error("fcntl() failed to lock! error=%s", strerror(errno));
            result = -1;
        }
    }
    else
    {
        result = 0;
    }
    return result;
}

static int release_file_lock(int fd)
{
    int ret;
    struct flock lock;

    lock.l_type    = F_UNLCK;
    lock.l_start   = 0;
    lock.l_whence  = SEEK_SET;
    lock.l_len     = 0;
    ret = fcntl(fd, F_SETLK, &lock);
    if (ret == -1)
    {
        log_error("fcntl() failed to release! error=%s",
                                        strerror(errno));
        return -1;
    }
    return 0;
}

StagedInfo* staged_init(const char* staged_file)
{
    int fd;
    int ret;
    StagedInfo *si = NULL;
    struct stat st;
    static int fallocated = 0;

    if ((staged_file == NULL) || (strlen(staged_file) == 0))
    {
        log_error("Invalid parameter");
        return NULL;
    }

    si = (StagedInfo *) malloc(sizeof(StagedInfo));
    if (si == NULL)
    {
        log_error("Failed to allocate StagedInfo");
        return NULL;
    }
    memset(si, 0, sizeof(StagedInfo));

    fd = open(staged_file, O_CREAT | O_RDWR, S_IRUSR | S_IWUSR);
    if (fd == -1)
    {
        log_error("Failed to open temporary staged file %s", staged_file);
        staged_free(si);
        return NULL;
    }
    si->fd = fd;

    if (fstat(fd, &st) == -1)
    {
        log_error("Failed to get info about staged file, error=%s", strerror(errno));
        close(fd);
        staged_free(si);
        return NULL;
    }

    if (st.st_size != MAX_STAGED_FILE_LEN)
    {
        if (acquire_file_lock(si->fd, TRUE) == -1)
        {
            close(fd);
            staged_free(si);
            return NULL;
        }
        ret = posix_fallocate(fd, 0, MAX_STAGED_FILE_LEN);
        if (ret != 0)
        {
            if (!fallocated)
            {
                /*
                 * internal_fallocate should return 0 (lseek to the
                 * beginning of the file) when successful
                 */
                fallocated = !internal_fallocate(fd);
            }
        }
        release_file_lock(si->fd);
    }

    si->mapped_region = mmap(NULL, MAX_STAGED_FILE_LEN, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (si->mapped_region == (void *) -1)
    {
        log_error("Failed to mmap to staged file! Error=%s", strerror(errno));
        si->mapped_region = NULL;
        close(fd);
        staged_free(si);
        return NULL;
    }

    return si;
}

StagedRet staged_free(StagedInfo *si)
{
    StagedRet result = STAGED_OK;
    int ret;

    if (si == NULL)
        return result;

    if (si->mapped_region != NULL)
    {
        ret = munmap(si->mapped_region, MAX_STAGED_FILE_LEN);
        if (ret != 0)
        {
            result = STAGED_GENERIC_ERROR;
            log_error("Failed to munmap staged file! Error=%s", strerror(errno));
        }
        else
        {
            si->mapped_region = NULL;
        }
    }
    close(si->fd);
    free(si);
    return result;
}

StagedRet staged_set(StagedInfo *si, const char *nvname, const char *value)
{
    StagedRet result = STAGED_OK;
    char *staged_str, *buf;
    json_object *jlist;

    log_debug("nvname=%s, value=%s", nvname, value);

    if (acquire_file_lock(si->fd, TRUE) == -1)
    {
        result = STAGED_GENERIC_ERROR;
    }
    else
    {
        staged_str = (char *) si->mapped_region;

        log_debug("processing mapped string");
        /* an empty region (never staged before) starts as a fresh object;
         * anything else must already be valid JSON. */
        jlist = (strlen(staged_str) == 0) ? json_object_new_object() : nvc_list_parse(staged_str);
        if (jlist == NULL)
        {
            result = STAGED_GENERIC_ERROR;
        }
        else
        {
            nvc_list_update_from_jlist(jlist, nvname, value);
            buf = nvc_list_object_to_string(jlist);
            json_object_put(jlist);
            if (buf != NULL)
            {
                if (strlen(buf) > MAX_STAGED_FILE_LEN - 1)
                {
                    log_error("Failed to write the staged file due to exceeding the MAX_STAGED_FILE_LEN!!!");
                    result = STAGED_RESOURCE_EXCEEDED;
                }
                else
                {
                    log_debug("updating mapped string");
                    memset(staged_str, 0x00, MAX_STAGED_FILE_LEN);
                    strncpy(staged_str, buf, MAX_STAGED_FILE_LEN - 1);
                    msync(si->mapped_region, MAX_STAGED_FILE_LEN, MS_SYNC);
                    log_debug("done updating mapped string");
                }
                free(buf);
            }
            else
            {
                result = STAGED_GENERIC_ERROR;
            }
        }
        release_file_lock(si->fd);
    }
    return result;
}

StagedRet staged_delete(StagedInfo *si, const char *nvname)
{
    StagedRet result = STAGED_OK;
    char *staged_str, *buf;
    json_object *jlist;

    log_debug("nvname=%s", nvname);

    if (acquire_file_lock(si->fd, TRUE) == -1)
    {
        result = STAGED_GENERIC_ERROR;
    }
    else
    {
        staged_str = (char *) si->mapped_region;
        jlist = nvc_list_parse(staged_str);
        if (jlist == NULL)
        {
            result = STAGED_GENERIC_ERROR;
        }
        else
        {
            nvc_list_delete_from_jlist(jlist, nvname);
            buf = nvc_list_object_to_string(jlist);
            json_object_put(jlist);
            if (buf != NULL)
            {
                memset(staged_str, 0x00, MAX_STAGED_FILE_LEN);
                strncpy(staged_str, buf, MAX_STAGED_FILE_LEN-1);
                free(buf);
                msync(si->mapped_region, MAX_STAGED_FILE_LEN, MS_SYNC);
            }
            else
            {
                result = STAGED_GENERIC_ERROR;
            }
        }
        release_file_lock(si->fd);
    }
    return result;
}

/*
 * returns STAGED_OK if we found the value for the given nvname in the mapped list.
 * returns STAGED_NOT_FOUND if if nvname isn't found in mapped list.
 * returns STAGED_NULL_ENTRY if the nvname is found in mapped list, but with a null value
 * returns STAGED_GENERIC_ERROR if there is any error.
 */
StagedRet staged_get(StagedInfo *si, const char *nvname, char *value, size_t size)
{
    StagedRet result;
    char *staged_str, *buf;
    UBOOL8 exist = FALSE;
    json_object *jlist;

    log_debug("nvname=%s", nvname);

    if (acquire_file_lock(si->fd, FALSE) == -1)
    {
        result = STAGED_GENERIC_ERROR;
    }
    else
    {
        staged_str = (char *)(si->mapped_region);

        /* an unparseable (e.g. empty, never-staged) region has no entries,
         * same as the previous nvc_list_get()-on-parse-failure behavior. */
        jlist = nvc_list_parse(staged_str);
        buf = (jlist != NULL) ? nvc_list_get_from_jlist(jlist, nvname, &exist) : NULL;
        if (jlist != NULL)
        {
            json_object_put(jlist);
        }

        if (buf != NULL)
        {
            result = STAGED_OK;
            if (strlen(buf) < size)
            {
                strncpy(value, buf, size);
            }
            free(buf);
        }
        else if (exist == FALSE)
        {
            result = STAGED_NOT_FOUND;
        }
        else
        {
            result = STAGED_NULL_ENTRY;
        }
        release_file_lock(si->fd);
    }
    return result;
}

StagedRet staged_pending(StagedInfo *si, UBOOL8 *pending)
{
    StagedRet result = STAGED_OK;
    char *staged_str;

    if (acquire_file_lock(si->fd, FALSE) == -1)
    {
        result = STAGED_GENERIC_ERROR;
    }
    else
    {
        staged_str = (char *)(si->mapped_region);

        if (strcmp(staged_str, "{}") == 0 ||
            strcmp(staged_str, "") == 0)
        {
            *pending = FALSE;
        }
        else
        {
            *pending = TRUE;
        }
        release_file_lock(si->fd);
    }
    return result;
}

StagedRet staged_set_multi(StagedInfo *si, const staged_tuple_t *tuples, int count)
{
    StagedRet result = STAGED_OK;
    char *staged_str, *buf;
    json_object *jlist;
    int i;

    if (si == NULL || tuples == NULL || count <= 0)
        return STAGED_INVALID_PARAM;

    log_debug("staged_set_multi count=%d", count);

    if (acquire_file_lock(si->fd, TRUE) == -1)
    {
        result = STAGED_GENERIC_ERROR;
    }
    else
    {
        staged_str = (char *) si->mapped_region;

        log_debug("processing mapped string for multi set");
        jlist = (strlen(staged_str) == 0) ? json_object_new_object() : nvc_list_parse(staged_str);
        if (jlist == NULL)
        {
            result = STAGED_GENERIC_ERROR;
        }
        else
        {
            for (i = 0; i < count; i++) {
                if (tuples[i].name == NULL) {
                    log_error("staged_set_multi: tuple[%d] name is NULL, skipping", i);
                    continue;
                }
                nvc_list_update_from_jlist(jlist, tuples[i].name, tuples[i].value);
            }

            buf = nvc_list_object_to_string(jlist);
            json_object_put(jlist);
            if (buf != NULL)
            {
                if (strlen(buf) > MAX_STAGED_FILE_LEN - 1)
                {
                    log_error("Failed to write the staged file due to exceeding the MAX_STAGED_FILE_LEN!!!");
                    result = STAGED_RESOURCE_EXCEEDED;
                }
                else
                {
                    log_debug("updating mapped string");
                    memset(staged_str, 0x00, MAX_STAGED_FILE_LEN);
                    strncpy(staged_str, buf, MAX_STAGED_FILE_LEN - 1);
                    msync(si->mapped_region, MAX_STAGED_FILE_LEN, MS_SYNC);
                    log_debug("done updating mapped string");
                }
                free(buf);
            }
            else
            {
                result = STAGED_GENERIC_ERROR;
            }
        }

        release_file_lock(si->fd);
    }
    return result;
}

StagedRet staged_commit(StagedInfo *si,
                        prepare_staged_commit_func prepare,
                        nvc_for_each_func foreach_func,
                        apply_staged_commit_func apply_to_db,
                        cleanup_staged_commit_func cleanup,
                        void *data)
{
    StagedRet result = STAGED_OK;
    int ret;
    char *staged_str;

    if (acquire_file_lock(si->fd, TRUE) == -1)
    {
        result = STAGED_GENERIC_ERROR;
        return result;
    }

     staged_str = (char *) si->mapped_region;

    /* no need to go through commit process if stage list is empty */
    if (strncmp(staged_str, "{}", 2) == 0)
    {
        goto out;
    } 

    if (prepare != NULL)
    {  
        ret = prepare(data);
        if (ret != 0)
        {
            result = STAGED_GENERIC_ERROR;
            goto out;
        }
    }

    {
        json_object *staged_jlist = nvc_list_parse(staged_str);
        if (staged_jlist != NULL)
        {
            ret = nvc_list_for_each_jlist(staged_jlist, foreach_func, data);
            json_object_put(staged_jlist);
        }
        else
        {
            ret = -1;
        }
    }
    if (ret != 0)
    {
        result = STAGED_GENERIC_ERROR;
        /* foreach_func was never invoked (the staged data itself failed to
         * parse), so there's nothing to commit -- skip apply_to_db and just
         * release whatever prepare() allocated. */
        if (cleanup != NULL)
        {
            cleanup(data);
        }
        goto out;
    }

    if (apply_to_db != NULL)
    {
        ret = apply_to_db(data);
    }

    /* Always release what prepare() allocated, whether or not apply_to_db
     * succeeded -- cleanup() must not write anything back on its own. */
    if (cleanup != NULL)
    {
        cleanup(data);
    }

    if (ret == 0)
    {
        memset(staged_str, 0x00, MAX_STAGED_FILE_LEN);
        strcpy(staged_str, "{}");
        msync(si->mapped_region, MAX_STAGED_FILE_LEN, MS_SYNC);
    }
    else
    {
        result = STAGED_GENERIC_ERROR;
    }

out:
    release_file_lock(si->fd);
    return result;
}

StagedRet staged_dump(StagedInfo *si, nvc_for_each_func dump_func, void *data)
{
    StagedRet result = STAGED_OK;
    char *staged_str;
    json_object *jlist;

    if (acquire_file_lock(si->fd, FALSE) == -1)
    {
        result = STAGED_GENERIC_ERROR;
    }
    else
    {
        staged_str = (char *)(si->mapped_region);
        jlist = nvc_list_parse(staged_str);
        if (jlist == NULL)
        {
            result = STAGED_GENERIC_ERROR;
        }
        else
        {
            nvc_list_for_each_jlist(jlist, dump_func, data);
            json_object_put(jlist);
        }
        release_file_lock(si->fd);
    }
    return result;
}

UBOOL8 staged_name_exist(StagedInfo *si, const char *nvname)
{
    UBOOL8 result = FALSE;
    char *staged_str;
    json_object *jlist;

    if (acquire_file_lock(si->fd, FALSE) == -1)
    {
        result = FALSE;
    }
    else
    {
        staged_str = (char *) si->mapped_region;
        jlist = nvc_list_parse(staged_str);
        if (jlist != NULL)
        {
            char *val = nvc_list_get_from_jlist(jlist, nvname, &result);
            if (val != NULL)
            {
                free(val);
            }
            json_object_put(jlist);
        }
        release_file_lock(si->fd);
    }
    return result;
}

StagedRet staged_raw_execute(StagedInfo *si, staged_raw_func raw_func, void *data)
{
    StagedRet result = STAGED_OK;
    char *staged_str;

    if (acquire_file_lock(si->fd, TRUE) == -1)
    {
        result = STAGED_GENERIC_ERROR;
    }
    else
    {
        staged_str = (char *) si->mapped_region;
        result = raw_func(staged_str, data);
        release_file_lock(si->fd);
    }
    return result;
}

