/***********************************************************************
 *
 *  Copyright (c) 2026  Broadcom
 *  All Rights Reserved
 *
<:label-BRCM:2026:proprietary:standard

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

/*
 * NVRAM variable manipulation (backend-agnostic nvxlate implementation)
 *
 * Copyright Open Broadcom Corporation
 *
 * This file implements the NVRAM API using only the nvxlate upper layer.
 * It is completely backend-agnostic: the actual backend (nvramuci, nvramodl,
 * etc.) is determined at link time. The backend library self-registers with
 * nvxlate via a __attribute__((constructor)) when loaded, so this file
 * never references any backend-specific symbols.
 *
 * Build configuration:
 *   - Link with -lnvxlate and exactly one backend library (-lnvramodl or -lnvramuci)
 *   - The backend .so constructor calls nvxlate_register_backend() automatically
 *   - This file calls nvxlate_init() which invokes the registered backend's init()
 */
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <stdbool.h>

#include <bcmnvram.h>
#include "nvram_debug.h"
#include <nvxlate/nvxlate_api.h>
#include <nvxlate/nvxlate_ret.h>
#include "nvram_common.h"
#include "nvram_file.h"
#include "nvram_hash.h"
#include "nvram_api.h"
#include "nvram_netlink.h"
#include "bcm_retcodes.h"
#include "bcm_ulog.h"

int isNvramCmd = 0;

pthread_mutex_t nvram_op_mutex;
#define nvram_op_unlock()  pthread_mutex_unlock(&nvram_op_mutex)
#define nvram_op_lock()    pthread_mutex_lock(&nvram_op_mutex)

static char *_nvram_get(const char *name, UBOOL8 use_hash);
static char *_nvram_kget(const char *name, UBOOL8 use_hash);

/*
 * =============================================================================
 * Kernel NVRAM helpers
 * =============================================================================
 */

static int print_nvram_entry(const char *entry, void *data)
{
	if (entry == NULL)
	{
		log_error("invalid parameter!");
	}
	else
	{
		if (strchr(entry, '\n') || strchr(entry, '\r'))
		{
			log_error("invalid nvram entry '%s': line-break not allowed", entry);
			return 0;
		}
		if (data)
		{
			FILE *stream = (FILE *)data;
			fprintf(stream, "%s\n", entry);
		}
		else
		{
			printf("%s\n", entry);
		}
	}
	return 0;
}

static int kernel_nvrams_dump(void *to_where)
{
	int ret = -1;
	char *buf, *entry;

	buf = calloc(MAX_NVRAM_SPACE, sizeof(char));
	if (!buf) {
		log_error("Could not allocate memory");
		return ret;
	}

	nvram_op_lock();
	if ((ret = common_nvram_kernel_getall(buf, MAX_NVRAM_SPACE)) == 0)
	{
		for (entry = buf; *entry; entry += strlen(entry) + 1)
		{
			print_nvram_entry(entry, to_where);
		}
	}
	nvram_op_unlock();
	free(buf);
	return ret;
}

static int kernel_nvrams_save(const FILE *fp, void *data __attribute__ ((unused)))
{
	return kernel_nvrams_dump((void *)fp);
}

/*
 * =============================================================================
 * Kernel NVRAM commit
 * =============================================================================
 */

int nvram_kcommit(void)
{
	int ret = -1;

	if (nvram_file_init(KERNEL_NVRAM_FILE_NAME) == 0)
	{
		ret = nvram_file_save_raw(kernel_nvrams_save, NULL);
		nvram_file_deinit();
	}

	return ret;
}

/*
 * =============================================================================
 * Userspace NVRAM migrate (via nvxlate)
 * =============================================================================
 */

int nvram_migrate(void)
{
	int ret = -1;
	NvxlateRet xret;

	nvram_op_lock();
	xret = nvxlate_migrate();
	nvram_op_unlock();
	if (xret == NVXLATE_OK)
	{
		ret = 0;
	}
	else
	{
		log_error("nvxlate_migrate() failed: %s", nvxlate_ret_str(xret));
	}

	return ret;
}

/*
 * =============================================================================
 * Userspace NVRAM commit (via nvxlate)
 * =============================================================================
 */

int nvram_commit(void)
{
	int ret = -1;
	NvxlateRet xret;

	nvram_op_lock();
	xret = nvxlate_commit();
	nvram_op_unlock();
	if (xret == NVXLATE_OK)
	{
		ret = 0;
	}
	else
	{
		log_error("nvxlate_commit() failed: %s", nvxlate_ret_str(xret));
	}

#ifdef KERNEL_NVRAM_AUTO_SET
	ret = nvram_kcommit();
#endif

	return ret;
}

/*
 * =============================================================================
 * Userspace NVRAM get (via nvxlate)
 * =============================================================================
 */

char *nvram_get(const char *name)
{
	return _nvram_get(name, TRUE);
}

char *nvram_unf_get(const char *name)
{
	return _nvram_get(name, FALSE);
}

static char *_nvram_get(const char *name, UBOOL8 use_hash)
{
	int ret = -1;
	NvxlateRet xret;
	char value[MAX_NVRAM_VALUE_SIZE] = {0};
	char *result = NULL;

	if (name == NULL)
	{
		log_error("Invalid parameter!");
		return result;
	}

#ifdef KERNEL_NVRAM_AUTO_SET
	if (match_kernel_nvram(name) == 1)
	{
		return _nvram_kget(name, use_hash);
	}
#endif

	nvram_op_lock();
	xret = nvxlate_get(name, (char *)&value, sizeof(value));
	if (xret == NVXLATE_OK)
	{
		ret = 0;
	}
	else if (xret == NVXLATE_NOT_FOUND)
	{
		log_debug("#### nvname not found in nvram file. ####");
	}
	else
	{
		log_error("nvxlate_get() failed: %s", nvxlate_ret_str(xret));
	}

	if (ret == 0)
	{
		if (use_hash == TRUE)
		{
			nvram_hash_init();
			result = nvram_hash_get(name);
			if ((result == NULL) || (strcmp(result, (char *)&value) != 0))
			{
				nvram_hash_update(name, (const char *)&value);
				result = nvram_hash_get(name);
			}
		}
		else
		{
			result = strdup((char *)&value);
		}
	}
	nvram_op_unlock();

	return result;
}

/*
 * =============================================================================
 * Userspace NVRAM set (via nvxlate)
 * =============================================================================
 */

char *nvram_get_bitflag(const char *name, const int bit)
{
	return common_nvram_get_bitflag(name, bit);
}

int nvram_set_bitflag(const char *name, const int bit, const int value)
{
	return common_nvram_set_bitflag(name, bit, value);
}

int _nvram_set(const char *name, const char *value)
{
	int ret = -1;
	NvxlateRet xret;

	if (name == NULL)
	{
		log_error("Invalid parameter!");
		return -1;
	}

#ifdef KERNEL_NVRAM_AUTO_SET
	if (match_kernel_nvram(name) == 1)
	{
		return nvram_kset(name, value);
	}
#endif

#ifdef BTEST
	nvram_op_lock();
	common_nvram_kernel_set(name, value);
	nvram_op_unlock();
#endif

	nvram_op_lock();
	xret = nvxlate_set(name, value);
	nvram_op_unlock();
	if (xret == NVXLATE_OK)
	{
		ret = 0;
	}
	else
	{
		log_error("nvxlate_set() failed: %s", nvxlate_ret_str(xret));
		ret = -1;
	}

	return ret;
}

int _nvram_set_multi(const nvram_tuple_t *tuples, int count)
{
	int ret = 0;
	NvxlateRet xret;
#if defined(KERNEL_NVRAM_AUTO_SET) || defined(BTEST)
	int i;
#endif
#ifdef KERNEL_NVRAM_AUTO_SET
	int *is_kernel_nvram = NULL;
	int staged_count = 0;
	staged_tuple_t *staged_tuples = NULL;
#endif

	if (tuples == NULL || count <= 0)
	{
		log_error("Invalid parameter!");
		return -1;
	}

#ifdef KERNEL_NVRAM_AUTO_SET
	is_kernel_nvram = calloc(count, sizeof(int));
	if (!is_kernel_nvram)
		return -1;

	for (i = 0; i < count; i++) {
		if (match_kernel_nvram(tuples[i].name) == 1)
		{
			is_kernel_nvram[i] = 1;
			if (nvram_kset(tuples[i].name, tuples[i].value) != 0)
				ret = -1;
		}
	}
#endif

#ifdef BTEST
	nvram_op_lock();
	for (i = 0; i < count; i++) {
#ifdef KERNEL_NVRAM_AUTO_SET
		if (is_kernel_nvram[i])
			continue;
#endif
		common_nvram_kernel_set(tuples[i].name, tuples[i].value);
	}
	nvram_op_unlock();
#endif /* BTEST */

#ifdef KERNEL_NVRAM_AUTO_SET
	staged_tuples = malloc(count * sizeof(staged_tuple_t));
	if (!staged_tuples) {
		if (is_kernel_nvram) free(is_kernel_nvram);
		return -1;
	}

	for (i = 0; i < count; i++) {
		if (is_kernel_nvram[i])
			continue;
		staged_tuples[staged_count].name = tuples[i].name;
		staged_tuples[staged_count].value = tuples[i].value;
		staged_count++;
	}

	if (staged_count > 0) {
		nvram_op_lock();
		xret = nvxlate_set_multi(staged_tuples, staged_count);
		nvram_op_unlock();
		if (xret != NVXLATE_OK) {
			log_error("nvxlate_set_multi() failed: %s", nvxlate_ret_str(xret));
			ret = -1;
		}
	}
	free(staged_tuples);
	if (is_kernel_nvram) free(is_kernel_nvram);
#else
	nvram_op_lock();
	xret = nvxlate_set_multi((const staged_tuple_t *)tuples, count);
	nvram_op_unlock();
	if (xret != NVXLATE_OK)
	{
		log_error("nvxlate_set_multi() failed: %s", nvxlate_ret_str(xret));
		ret = -1;
	}
#endif /* KERNEL_NVRAM_AUTO_SET */

	return ret;
}

int __attribute__ ((weak))
nvram_set(const char *name, const char *value)
{
	return _nvram_set(name, value);
}

int __attribute__ ((weak))
nvram_set_multi(const nvram_tuple_t *tuples, int count)
{
	return _nvram_set_multi(tuples, count);
}

/*
 * =============================================================================
 * Userspace NVRAM getall (via nvxlate)
 * =============================================================================
 */

int nvram_getall(char *buf, int count)
{
	int ret = 0;
	FILE *stream = NULL;
	size_t buff_size = 0;
	char *buff_ptr = NULL;

	if (buf == NULL || count <= 0)
	{
		log_error("Invalid parameter!");
		return -1;
	}

	memset(buf, 0, count);

	nvxlate_getall(buf, (size_t)count);

	stream = open_memstream(&buff_ptr, &buff_size);
	if (stream != NULL)
	{
		ret = kernel_nvrams_dump((void *)stream);
		fflush(stream);
		fclose(stream);

		if (ret == 0 && buff_ptr != NULL)
		{
			int size_used = strlen(buf);
			int size_remain = count - size_used - 1;

			if (size_remain > 0 && buff_size > 0)
			{
				int append_len = (buff_size > (size_t)size_remain)
					? size_remain : (int)buff_size;
				strncat(buf, buff_ptr, append_len);
				buf[count - 1] = '\0';
			}
		}
		free(buff_ptr);
	}

	log_debug("count=%d, final_size=%lu", count, (unsigned long)strlen(buf));

	return ret;
}

/*
 * =============================================================================
 * Userspace NVRAM unset (via nvxlate)
 * =============================================================================
 */

int nvram_unset(const char *name)
{
	int ret = -1;
	NvxlateRet xret;

	if (name == NULL)
	{
		log_error("Invalid parameter!");
		return -1;
	}

#ifdef KERNEL_NVRAM_AUTO_SET
	if (match_kernel_nvram(name) == 1)
	{
		return nvram_kunset(name);
	}
#endif

	nvram_op_lock();
	xret = nvxlate_unset(name);
	nvram_op_unlock();
	if (xret == NVXLATE_OK)
	{
		ret = 0;
	}
	else
	{
		log_error("nvxlate_unset() failed: %s", nvxlate_ret_str(xret));
		ret = -1;
	}

	return ret;
}

int nvram_ugetall(char *buf, int count)
{
	return nvram_getall(buf, count);
}

/*
 * =============================================================================
 * Dump
 * =============================================================================
 */

int nvram_dump(void)
{
	int ret = 0;

	printf("/---------------------------------/\n");
	printf("/|       UserSpace NVRAMs        |/\n");
	printf("/---------------------------------/\n");
	nvxlate_dump();

	ret = nvram_kdump();

	return ret;
}

int nvram_kdump(void)
{
	int ret = -1;

	printf("\n/---------------------------------/\n");
	printf("/|      KernelSpace NVRAMs       |/\n");
	printf("/---------------------------------/\n");
	ret = kernel_nvrams_dump(NULL);

	return ret;
}

/*
 * =============================================================================
 * Kernel NVRAM operations
 * =============================================================================
 */

int nvram_kset(const char *name, const char *value)
{
	int ret = -1;

	if (name == NULL)
	{
		log_error("Invalid parameter!");
		return ret;
	}

	nvram_op_lock();
	ret = common_nvram_kernel_set(name, value);
	nvram_op_unlock();

	return ret;
}

int nvram_kunset(const char *name)
{
	return nvram_kset(name, NULL);
}

char *nvram_kget(const char *name)
{
	return _nvram_kget(name, TRUE);
}

char *nvram_unf_kget(const char *name)
{
	return _nvram_kget(name, FALSE);
}

static char *_nvram_kget(const char *name, UBOOL8 use_hash)
{
	int ret = -1;
	char value[MAX_NVRAM_VALUE_SIZE] = {0};
	char *result = NULL;

	nvram_op_lock();
	ret = common_nvram_kernel_get(name, (char *)&value, sizeof(value));

	if (ret == 0)
	{
		if (use_hash)
		{
			nvram_hash_init();
			result = nvram_hash_get(name);
			if ((result == NULL) || (strcmp(result, (char *)&value) != 0))
			{
				nvram_hash_update(name, (char *)&value);
				result = nvram_hash_get(name);
			}
		}
		else
		{
			result = strdup((char *)&value);
		}
	}

	nvram_op_unlock();
	return result;
}

/*
 * =============================================================================
 * Pending check
 * =============================================================================
 */

#if !defined(CUSTOMER_BUILD) && !defined(BASESHELL_BUILD)
int nvram_pending(void)
{
	bool pending = false;
	NvxlateRet xret;

	xret = nvxlate_pending(&pending);
	if (xret == NVXLATE_OK)
	{
		return pending ? 1 : 0;
	}

	log_error("nvxlate_pending() failed: %s", nvxlate_ret_str(xret));
	return -1;
}
#endif /* !CUSTOMER_BUILD && !BASESHELL_BUILD */

/*
 * =============================================================================
 * Library constructor / destructor
 *
 * The backend library (libnvramodl.so or libnvramuci.so) is linked at
 * build time. Its own constructor calls nvxlate_register_backend()
 * automatically, so by the time _libnvram_init() runs, the backend
 * is already registered. We only need to call nvxlate_init().
 * =============================================================================
 */

extern char *__progname;

void __attribute__ ((constructor))
_libnvram_init(void)
{
	pthread_mutexattr_t attr;
	NvxlateRet xret;

	if (pthread_mutexattr_init(&attr))
		exit(-1);

	pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
	pthread_mutexattr_setprotocol(&attr, PTHREAD_PRIO_INHERIT);

	if (pthread_mutex_init(&nvram_op_mutex, &attr))
		exit(-2);

	pthread_mutexattr_destroy(&attr);

	if (nvram_netlink_init() != 0)
		printf("%s: pid %d %s failed!\n", __progname, getpid(), __FUNCTION__);

	if (FALSE == nvram_hash_init())
		exit(-1);

	/*
	 * The backend library's constructor has already called
	 * nvxlate_register_backend() by this point.
	 * Just initialize nvxlate -- it will invoke the registered
	 * backend's init() function.
	 */
	xret = nvxlate_init();
	if (xret != NVXLATE_OK)
		log_error("nvxlate_init() failed: %s", nvxlate_ret_str(xret));
}

void __attribute__ ((destructor))
_libnvram_fini(void)
{
	nvxlate_destroy();
	nvram_hash_destroy();
	nvram_netlink_deinit();
	pthread_mutex_destroy(&nvram_op_mutex);
}
